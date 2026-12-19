#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["numpy>=1.26,<3"]
# ///
"""Measure or compare isolated scraper gestures. See docs/Articulations.md."""
from pathlib import Path
import argparse
import csv
import subprocess
import tempfile
import numpy as np

VELOCITIES = (12, 24, 36, 48, 60, 72, 84, 96, 108, 120, 127)
SOURCES = ('guiro', 'metal1', 'metal2', 'metal3', 'metal4')
# (Surco MIDI note, Speed %, Length %). No inference of undocumented direction.
METAL = (
    (44,100,100), (45,100,100), (46,100,100), (45,140,65), (46,140,65),
    (42,100,100), (43,100,100), (38,100,100), (39,100,100),
    (40,100,100), (41,100,100), (36,100,100), (37,100,100),
    (47,230,35), (47,100,100), (47,45,100),
    (55,100,100), (48,100,100), (56,100,100),
)
HEADER = ('program','key','velocity','hold_ms','span_ms','tail_ms','energy_db',
          'spread_db','middle_db','centroid_hz','span_spread_ms','attack_ms')


def matching(program, key):
    if program:
        return (2 if program<=2 else 3, 90 if program%2 else 0, *METAL[key-67])
    group, kind = divmod(key-60, 3)
    if kind == 0:
        # First six have separated attacks. The fastest has only one.
        return (0,0,48,(62,78,95,108,130,150)[group],100) if group<6 else (0,0,42,120,100)
    return (0,0,41+kind,(75,88,100,100,105,110,120)[group],100)


def cases(program):
    keys = range(67,86) if program else range(60,81)
    for key in keys:
        for velocity in VELOCITIES:
            yield program, key, velocity, 1800 if program else 1000
    for key in keys:
        for ms in (15,100,300):
            yield program, key, 96, ms


def metrics(audio):
    # Sum energy in 1 ms bins. Interpolate the energy crossing within a bin.
    power = np.square(audio).reshape(4,-1,48).sum(2, dtype='d')
    total = power.sum(1)
    if not (np.isfinite(total).all() and np.min(total)>1e-10 and
            np.max(abs(audio))<=1 and np.max(abs(audio[:,-48:]))<1e-5):
        raise ValueError('Nonfinite, silent, overloaded or truncated capture')
    db = 10*np.log10(total)
    times, middle, centroid = [], [], []
    for x, p, e in zip(audio, power, total):
        cdf = np.r_[0, p.cumsum()]/e
        start, end, tail = np.interp([.05,.95,.995],cdf,np.arange(len(cdf)))
        times.append((end-start,tail-end,start))
        mid = np.interp(start+(end-start)*np.array([.375,.625]), np.arange(len(cdf)),cdf)
        middle.append(10*np.log10(max(1e-8,(mid[1]-mid[0])/.225)))
        # Only trim literal trailing silence. Whole-event power centroid.
        segment = x[:48*(1+np.flatnonzero(p>0)[-1])]
        size = 1 << (len(segment)-1).bit_length()
        spectrum = abs(np.fft.rfft(segment.astype('d'),n=size))**2
        centroid.append((spectrum*np.arange(len(spectrum))).sum()/spectrum.sum()*48000/size)
    span, tail, attack = np.median(times,axis=0)
    values = [span, tail, np.median(db), np.std(db), np.median(middle),
              np.median(centroid), np.std(np.array(times)[:,0]), attack]
    return [round(float(x), 2) for x in values]


def generate(args):
    with args.output.open('w',newline='') as out:
        writer = csv.writer(out,lineterminator='\n')
        writer.writerow(HEADER)
        for program,name in enumerate(SOURCES):
            events = list(cases(program))
            if args.captures:
                frames = 96000 if program else 57600
                source = np.memmap(args.captures/(name+'.f32'),'<f4','r').reshape(len(events),4,frames)
                for row, group in zip(events,source):
                    writer.writerow((*row,*metrics(group)))
            else:
                with tempfile.TemporaryFile(mode='w+') as score:
                    for prog,key,velocity,hold in events:
                        print(*matching(prog,key),velocity,hold,file=score)
                    score.seek(0)
                    command = [args.probe.resolve()] + (['--shallow'] if args.shallow else [])
                    with subprocess.Popen(command,stdin=score,stdout=subprocess.PIPE) as run:
                        for row in events:
                            audio = np.frombuffer(run.stdout.read(4*96000*4),dtype='f').reshape(4,96000)
                            writer.writerow((*row,*metrics(audio)))
                        if run.wait()!=0:
                            raise RuntimeError('Probe failed')
            out.flush()


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    inputs = cli.add_mutually_exclusive_group(required=True)
    inputs.add_argument('--captures',type=Path,help='Private dry float captures in cases() order')
    inputs.add_argument('--probe',type=Path,help='Compiled tools/strokes.cpp')
    cli.add_argument('--shallow',action='store_true',help='Use shallow steel angles in the model')
    cli.add_argument('output',type=Path)
    generate(cli.parse_args())
