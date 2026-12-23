#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Record the six new voices through the stereo VST3 at a shared gain."""
from pathlib import Path
import sys
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin

vst=VST3Plugin(str(Path(sys.argv[1]).resolve()),initialization_timeout=0)
voice=vst._get_parameter('Guiro voice')
# Long down soft and loud, short return, down, turn, tap.
score=[]
for t,n,v in [(0,36,30),(.5,36,118),(1,39,78),(1.25,38,99),(1.5,48,105),(2.25,44,115)]:
    score.append(mido.Message('note_on',note=n,velocity=v,time=t))
    score.append(mido.Message('note_off',note=n,velocity=0,time=t+.12))

def play(events,seconds):
    return vst(events,seconds,48000,num_channels=2,buffer_size=256,reset=False)

clips=[]
for i in range(1,7):
    voice.raw_value=i/6
    play([mido.Message('control_change',control=120,value=0,time=0)],.05)
    x=play(score,3)
    assert np.isfinite(x).all() and .001<abs(x).max()<1
    assert all(not np.array_equal(earlier,x) for earlier in clips)
    print(i,'peak',round(float(abs(x).max()),3),'RMS',round(float(np.sqrt(np.mean(x*x))),4))
    clips.append(x)
audio=np.concatenate(clips,axis=1)
audio*=.75/abs(audio).max()
with wave.open(str(Path(__file__).with_name('Guiros.wav')),'wb') as out:
    out.setparams((2,2,48000,0,'NONE',''))
    out.writeframes((audio.T*32767).astype('<i2').tobytes())
