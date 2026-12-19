#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["numpy>=1.26,<3"]
# ///
"""Compare dry Surco measurements with the public aggregate table."""
from pathlib import Path
import argparse
import numpy as np
from benchmark import HEADER, SOURCES, cases

TABLE = Path(__file__).resolve().parents[1]/'docs/StrokeMetrics.csv'
EVAL = (24,48,72,96,120)
FAMILIES = {
    'Gourd double attacks': (0, range(60,78,3)),
    'Gourd single attacks': (0, [k for k in range(60,81) if k>=78 or k%3]),
    'Steel hit': (1, [67]), 'Tips': (1, range(68,72)), 'Cuts': (1, range(72,74)),
    'Short': (1, range(74,76)), 'Medium': (1, range(76,78)), 'Long': (1, range(78,80)),
    'Swishes': (1, range(80,83)), 'Turns': (1, range(83,86)),
}


def read(path):
    data = np.genfromtxt(path, names=True, delimiter=',')
    if data.dtype.names != HEADER:
        raise ValueError('Unexpected table columns')
    expected = np.array([row for i in range(len(SOURCES)) for row in cases(i)])
    if not np.array_equal(np.array([data[h] for h in HEADER[:4]]).T,expected):
        raise ValueError('Incomplete or reordered measurements')
    return data


def delta(rows, name, selector):
    # Subtract the 127 anchor of the same program and key.
    tops = rows[(rows['velocity']==127)&(rows['hold_ms']>300)]
    anchors = {(r['program'],r['key']):r[name] for r in tops}
    return np.array([r[name]-anchors[r['program'],r['key']] for r in rows[selector]])


def compare(data, per_note=False):
    ref = data[0]
    selected = np.isin(ref['velocity'],EVAL)&(ref['hold_ms']>300)
    prog, key = ref['program'], ref['key']

    def print_row(title,mask,metric='span_ms'):
        def values(d):
            if metric=='response':
                return delta(d,'energy_db',mask)
            if metric=='mute':
                opened = selected & np.isin(prog,[2,4])
                return d['energy_db'][mask]-d['energy_db'][opened]
            return d[metric][mask]
        cols = [values(d) for d in data]
        error = [np.median(abs(x-cols[0])) for x in cols[1:]]
        print('|',title,'|',len(cols[0]),'|',' | '.join(f'{x:.2f}' for x in error),'|')

    for label,metric in [('Energy span (ms)','span_ms'),('Attack (ms)','attack_ms'),
                         ('Late decay (ms)','tail_ms'),('Velocity response (dB)','response'),
                         ('Repeat level spread (dB)','spread_db'),('Repeat span spread (ms)','span_spread_ms'),
                         ('Middle energy (dB)','middle_db'),('Centroid (Hz)','centroid_hz')]:
        print_row(label,selected,metric)
    print_row('Muted minus open (dB)',selected&np.isin(prog,[1,3]),'mute')
    print_row('Short note lengths (ms)',ref['hold_ms']<=300)
    print_row('Gourd reversal middle energy (dB)',selected&(prog==0)&np.isin(key,range(60,78,3)),'middle_db')
    for name,(metal,keys) in FAMILIES.items():
        print_row(name+' (ms)', selected&((prog>0)==metal)&np.isin(key,keys))
    for program, label in enumerate(SOURCES):
        match = selected&(prog==program)
        print_row(label+' (ms)',match)
        print_row(label+' velocity (dB)',match,'response')
        if per_note:
            for n in np.unique(key[match]):
                print_row(f'{label} {n} (ms)',match&(key==n))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('results',nargs='+',type=Path)
    cli.add_argument('--per-note',action='store_true')
    args=cli.parse_args()
    compare([read(x) for x in [TABLE,*args.results]],args.per_note)
