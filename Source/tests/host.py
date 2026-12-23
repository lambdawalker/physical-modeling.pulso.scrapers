#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Check a built stereo VST3 in Pedalboard and optionally print a synthetic phrase."""
from pathlib import Path
import argparse
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin

cli=argparse.ArgumentParser(description=__doc__)
cli.add_argument('bundle',type=Path)
cli.add_argument('--demo',action='store_true')
args=cli.parse_args()
vst=VST3Plugin(str(args.bundle.resolve()),initialization_timeout=0)
assert vst.is_instrument

def play(note,t=0.01,v=108):
    return mido.Message('note_on' if v else 'note_off',note=note,velocity=v,time=t)
def cc(num,val,t):
    return mido.Message('control_change',control=num,value=val,time=t)
def render(score,rate=48000,duration=.5,size=113,reset=True):
    audio=vst(score,duration,rate,num_channels=2,buffer_size=size,reset=reset)
    assert np.isfinite(audio).all() and np.max(np.abs(audio))<=1
    return audio
def energy(x):
    return np.linalg.norm(x)
def demo():
    # Four bars at 120 BPM. One moving scraper with a muted return and roll.
    bars=[
      [(0,36,115),(4,39,85),(6,38,100),(8,36,110),(12,39,95),(14,38,87)],
      [(0,37,105),(4,42,94),(5,43,76),(6,48,92),(8,50,112),(10,44,72),(12,47,98),(15,46,89)],
      [(0,30,110,15)],
      [(0,51,98,7),(8,54,101),(13,48,113)]
    ]
    events=[]
    for bar,score in enumerate(bars):
        for step,note,velocity,*length in score:
            t=(bar*16+step)*.125
            events.extend([play(note,t,velocity),play(note,t+(length[0]*.125 if length else .06),0)])
    events.sort(key=lambda m:m.time)
    folder=Path(__file__).resolve().parents[2]/'Demos'
    folder.mkdir(exist_ok=True)
    song=mido.MidiFile(type=0,ticks_per_beat=480)
    track=song.add_track('Surco · Cuban Gourd')
    track.append(mido.MetaMessage('set_tempo',tempo=500000))
    last=0
    for evt in events:
        tick=round(evt.time*960)
        track.append(evt.copy(time=tick-last));last=tick
    track.append(mido.MetaMessage('end_of_track',time=7680-last))
    song.save(folder/'Surco.mid')
    audio=render(events,duration=8)
    with wave.open(str(folder/'Surco.wav'),'wb') as out:
        out.setparams((2,2,48000,0,'NONE',''))
        out.writeframes((audio.T*32766).astype('<i2').tobytes())
    print('Synthetic demo peak',abs(audio).max(),'RMS',np.sqrt(np.mean(audio*audio)))
if args.demo: demo()
# Measured with the default Gourd and studio path on f80c2b5. Check
# both excessive gain and loss instead of one threshold for all rates.
for sr,expected in ((44100,.03650),(48000,.05049),(96000,.04532)):
    score=[play(36),play(44,.165),play(42,.254),play(42,.408,0)]
    a=render(score,sr)
    b=render(score,sr,size=1024)
    assert not np.any(a[:,:sr//100])
    peak=np.max(abs(a[:,sr//100:sr//12]))
    assert np.isclose(peak,expected,rtol=.1),(sr,peak)
    assert np.array_equal(a,b),np.max(abs(a-b))
    print('Onset and 113/1024 frames matched at',sr)
a=render([play(36)])
b=render([play(36),cc(22,127,.035)])
assert np.array_equal(a,b), "Retired global damping CC must be inert"
one_shot=render([play(36),play(36,.09,0)])
gated=render([cc(24,127,0),play(36),play(36,.09,0)])
assert energy(one_shot[:,8000:])>4*energy(gated[:,8000:])
print('CC24 lifted the scraper on key release')
for event in (play(35,.07),cc(123,0,.07),cc(120,0,.07)):
    assert not np.any(render([play(36),event])[:,3360:])
for note in (51,30,33):
    a=render([play(note)],duration=1.2)
    b=render([play(note),play(note,.31,0)],duration=1.2)
    assert energy(a[:,36000:])>energy(b[:,36000:])*4
a=render([cc(1,0,.02),cc(1,120,.04),cc(1,10,.24)])
assert np.max(abs(a))>.025 and not np.any(a[:,:1600])
# Pedalboard recreates the processor during reset. Acquire the current
# parameter each time instead of retaining a stale native handle.
def profile():
    return vst._get_parameter('Profile')
def voice():
    return vst._get_parameter('Guiro voice')

profile().raw_value=7/11
render([play(36)],reset=False)
saved=vst.raw_state
profile().raw_value=0
render([play(36)],reset=False)
vst.raw_state=saved
assert abs(profile().raw_value-7/11)<1.e-4
print('Free scrape, retired CC, panic, roll and groove release, profile recall passed')

assert voice().raw_value==0
voice().raw_value=1
metal=render([play(36)])
assert abs(profile().raw_value-7/11)<1.e-4 and energy(metal)>.01
saved=vst.raw_state
voice().raw_value=1/6
claro=render([play(36)])
assert energy(claro-metal)>.01
vst.raw_state=saved
assert abs(profile().raw_value-7/11)<1.e-4 and voice().raw_value==1
assert np.array_equal(render([play(36)]),metal)
print('Guiro voice and original profile recalled together')
