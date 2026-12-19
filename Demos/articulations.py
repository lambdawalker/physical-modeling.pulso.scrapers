#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.12,<3.13"
# dependencies = ["mido>=1.3,<2", "numpy>=1.26,<3", "pedalboard>=0.9.26,<1"]
# ///
"""Render six dry A/B pairs from a baseline and an updated Surco VST3."""
from pathlib import Path
import argparse
import wave
import mido
import numpy as np
from pedalboard import VST3Plugin


def cc(num, value, when=0):
    return mido.Message('control_change',control=num,value=value,time=when)


def capture(bundle):
    vst=VST3Plugin(str(bundle.resolve()),initialization_timeout=0)
    def play(events,seconds):
        return vst(events,seconds,48000,num_channels=2,buffer_size=256,reset=False)[0]

    def phrase(profile,angle,notes,controllers=(),tool=0,seconds=3):
        for name,value in [('Profile',profile/11),('Angle',(angle-5)/80),('Room',0),
                           ('Scraper type',tool/4),('Variation',.38)]:
            vst._get_parameter(name).raw_value=value
        play([cc(121,0),cc(120,0)],.06)
        score=list(controllers)
        for when,key,velocity,hold in notes:
            score.append(mido.Message('note_on',note=key,velocity=velocity,time=when))
            score.append(mido.Message('note_off',note=key,velocity=0,time=when+hold))
        return play(sorted(score,key=lambda e:e.time),seconds)

    yield phrase(0,45,[(.04,48,112,.35),(.5,42,88,.08),(.66,43,79,.08),
                       (1,56,116,.7),(1.86,48,95,.31),(2.30,55,103,.16),(2.55,48,107,.33)])
    yield phrase(2,45,[(.04+i*.32,42+i%2,v,.2) for i,v in enumerate((18,36,54,72,90,108,126,60,30))])
    yield phrase(2,27,[(.04,36,103,.94),(1.03,37,96,.8),(1.91,47,91,.6),(2.47,55,109,.4)])
    half=[(.04,45,113,.1),(.24,46,98,.1),(.44,42,103,.16),(.68,48,111,.7)]
    yield phrase(3,22,half+[(t+1.5,n,v,h) for t,n,v,h in half],[cc(22,114,1.46)])
    yield phrase(3,22,[(.04,36,109,.015),(.52,36,109,.1),(1.05,36,109,.3),
                       (1.75,36,109,.93)],[cc(24,127)])
    yield np.concatenate([phrase(2,27,[(.025,42,105,.15),(.25,39,93,.31)],
                                 tool=i,seconds=.6) for i in range(5)])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('before',type=Path)
    parser.add_argument('after',type=Path)
    args=parser.parse_args()
    old=list(capture(args.before))
    new=list(capture(args.after))
    assert len(old)==len(new)==6
    with wave.open(str(Path(__file__).with_name('Articulations.wav')),'wb') as out:
        out.setparams((1,2,48000,0,'NONE',''))
        for a,b in zip(old,new):
            assert a.shape==b.shape==(144000,) and not np.array_equal(a,b)
            pair=np.stack([a,b]).astype(float)
            assert np.isfinite(pair).all() and np.min(np.max(abs(pair),axis=1))>.005
            pair[:,-480:]*=np.linspace(1,0,480)
            # One gain per complete phrase preserves natural note dynamics.
            pair/=np.sqrt(np.mean(pair**2,axis=1,keepdims=True))
            pair*=min(.025,.90/np.max(abs(pair)))
            out.writeframes((pair*32767).astype('<i2').tobytes())
