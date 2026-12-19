#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Render the same two-second phrase on every profile through the stereo VST3."""
from pathlib import Path
import sys
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin

order=range(12)
vst=VST3Plugin(str(Path(sys.argv[1]).resolve()),initialization_timeout=0)
profile=vst._get_parameter('Profile')
vst._get_parameter('Room').raw_value=0
vst._get_parameter('Variation').raw_value=0
events=[]
for t,n,v in [(0,36,108),(.5,39,90),(.75,38,103),(1,48,108),(1.5,41,98),(1.75,44,105)]:
    events.append(mido.Message('note_on',note=n,velocity=v,time=t))
    events.append(mido.Message('note_off',note=n,velocity=0,time=t+.06))
def render(score,seconds):
    return vst(score,seconds,48000,num_channels=2,buffer_size=256,reset=False)
segments=[]
for index in order:
    profile.raw_value=index/11
    render([mido.Message('control_change',control=120,value=0,time=0)],.05)
    audio=render(events,2)
    assert np.isfinite(audio).all() and .05<abs(audio).max()<1
    assert np.allclose(audio[0],audio[1],atol=1.e-5)
    x=audio[0]
    p=abs(np.fft.rfft(x[:12000]))**2
    print(index,round((p@np.arange(len(p)))*4/p.sum()),round(float(abs(x).max()),3))
    segments.append((x*32767).astype('<i2').tobytes())
assert len(set(segments))==12
with wave.open(str(Path(__file__).with_name('Profiles.wav')),'wb') as out:
    out.setparams((1,2,48000,0,'NONE',''))
    out.writeframes(b''.join(segments))
