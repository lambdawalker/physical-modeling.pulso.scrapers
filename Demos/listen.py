#!/usr/bin/env -S uv run --script
# /// script
# requires-python = ">=3.10"
# dependencies = []
# ///
"""Make a self-contained listening page from the synthesized demo WAVs."""
import array
import base64
import io
from pathlib import Path
import re
import sys
import wave

root=Path(__file__).resolve().parents[1]
names=re.findall(r'\{"([^"]+)", Shape::',(root/'Source/Profiles.hpp').read_text())
out=root/'Downloads/Surco-Listening-Guide.html'
out.parent.mkdir(exist_ok=True)

def track(name,source,n,seconds):
    channels=source.getnchannels()
    rate=source.getframerate()
    assert source.getsampwidth()==2
    data=source.readframes(rate*seconds)
    assert len(data)==2*rate*seconds*channels
    clip=io.BytesIO()
    with wave.open(clip,'wb') as dest:
        dest.setparams(source.getparams())
        dest.writeframes(data)
    pcm=array.array('h',data)
    if sys.byteorder=='big':
        pcm.byteswap()
    bins=64 if n else 196
    frames=len(pcm)//bins
    peaks=[max(map(abs,pcm[i*frames:(i+1)*frames])) for i in range(bins)]
    shape=''
    for j,x in enumerate(peaks):
        y=1+26*(x/max(peaks))**.6
        shape+=f'M{j*4+2} {30-y:.1f}v{2*y:.1f}'
    audio=base64.b64encode(clip.getvalue()).decode('ascii')
    duration=n if isinstance(n,str) else (f'{n:02}' if n else '4 BARS')
    return f'''<button type="button" aria-label="Play {name} {duration}" aria-pressed="false">
        <span><i></i>{name}<small>{duration}</small></span>
        <svg viewBox="0 0 {bins*4} 60" preserveAspectRatio="none" aria-hidden="true">
        <path d="{shape}"/></svg>
        <audio preload="none" src="data:audio/wav;base64,{audio}"></audio></button>'''

with wave.open(str(root/'Demos/Surco.wav')) as demo:
    feature=track('Cuban Gourd',demo,0,8)
guiros=re.findall(r'\{"([^"]+)", Shape::',(root/'Source/Guiros.hpp').read_text())
with wave.open(str(root/'Demos/Guiros.wav')) as demo:
    assert demo.getnframes()==3*demo.getframerate()*len(guiros)
    voices=''.join(track(name,demo,i+1,3) for i,name in enumerate(guiros))
with wave.open(str(root/'Demos/Profiles.wav')) as demo:
    assert demo.getnframes()==2*demo.getframerate()*len(names)
    grid=''.join(track(name,demo,i+1,2) for i,name in enumerate(names))

pairs = ['Gourd return','Soft to loud','Down, up and swish','Open then muted','Key release','Five scrapers']
with wave.open(str(root/'Demos/Articulations.wav')) as demo:
    assert demo.getnframes()==6*demo.getframerate()*len(pairs)
    comparison=''.join(track(name,demo,label,3) for name in pairs for label in ('BEFORE','AFTER'))

page="""<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Surco · Listen to the scrapers</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#111619;color:#f4eede;font:16px system-ui,sans-serif}
main{width:min(94%,1040px);margin:32px auto}header,span,footer{display:flex;align-items:center;gap:12px}
header{padding:0 0 20px;border-bottom:1px solid #394448}small,header,footer{font:600 13px ui-monospace,monospace;letter-spacing:.08em;color:#9cb0b6}
b{font-size:20px;color:#ffb66a}a{color:#60e0c7}h1{font-size:clamp(24px,4vw,34px);margin:22px 0 6px}p{color:#bbc6c9;line-height:1.55;margin:0 0 18px}
section{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}button{color:inherit;cursor:pointer;font:600 16px system-ui;text-align:left;background:#1d262a;border:1px solid #354348;border-radius:10px;padding:15px 17px;min-width:0}
small,a{margin-left:auto}i{width:0;height:0;border:7px solid transparent;border-right:0;border-left:11px solid #62debf}
button[aria-pressed=true] i{width:11px;height:11px;border:0;background:#ffbd72}button:hover,button:focus-visible,button[aria-pressed=true]{border-color:#69dfc4;background:#213433}
svg{display:block;width:100%;height:42px;margin:10px 0 0;stroke-width:2.3;stroke-linecap:round;stroke:#63cdbb}
main>button{width:100%;padding:18px 24px;font-size:20px;background:#252921}main>button svg{stroke:#e7ad6a;height:60px}button[aria-pressed=true] svg{stroke:#ffce83}
footer{padding:20px 0;line-height:1.6}h2{font-size:20px;margin:24px 0 4px}
.pairs{grid-template-columns:repeat(2,1fr)}.pairs button:nth-child(odd) svg{stroke:#dba365}.pairs small{white-space:nowrap}
@media(max-width:760px){section{grid-template-columns:repeat(2,1fr)}button{font-size:14px;padding:12px 9px}span{gap:6px}small{font-size:11px}}
@media(max-width:400px){section,.pairs{grid-template-columns:1fr}}
@media(max-width:570px){.pairs{grid-template-columns:1fr}}
</style>
<main><header><b>SURCO</b> PULSO <a href="https://github.com/lambdawalker/physical-modeling.pulso.scrapers">Player guide</a></header>
<h1>Hear the scraper cross the ridges</h1>
<p>Play the four-bar demo at 120 BPM. Listen for the long drag, two short returns and the roll in the final bar.</p>
FEATURE
<h2>Six new güiros</h2>
<p>Listen to the first two strokes on each instrument. The same long scrape goes from soft to loud.
All six clips use the same gain. Try Claro and Metal to hear the stick and rake side by side.</p>
<section>VOICES</section>
<h2>Compare the revised strokes</h2>
<p>Each pair plays the same MIDI through two versions of Surco. The clips are matched in level.
Listen for the pause in the gourd return and the quiet steel strokes. In Key release,
each note lasts longer than the one before it. Five scrapers moves from Matched to wood, steel, wire and nylon.</p>
<section class="pairs">PAIRS</section>
<h2>Compare the twelve original profiles</h2>
<p>Each button plays the same two seconds with room and gesture variation off. Try Wood Fish, then Merengue Pro.</p>
<section>GRID</section>
<footer id="status" aria-live="polite">Choose a waveform to play. Press Escape to stop.</footer></main>
<script>
let current=null;
const statusText=document.querySelector('#status');
function end(){
    if(!current)return;
    const player=current.querySelector('audio');
    player.pause();player.currentTime=0;
    current.setAttribute('aria-pressed','false');
    current=null;statusText.textContent='Choose a waveform to play. Press Escape to stop.';
}
for(const button of document.querySelectorAll('button')){
    const player=button.querySelector('audio');
    player.onended=()=>{if(current===button)end()};
    button.onclick=()=>{
        const same=button===current;
        end();
        if(same)return;
        current=button;button.setAttribute('aria-pressed','true');
        statusText.textContent='Playing '+button.getAttribute('aria-label').slice(5)+' · Escape stops playback';
        player.play().catch(e=>{if(e.name!=='AbortError'&&button===current){end();statusText.textContent='Playback unavailable in this browser.'}});
    };
}
document.onkeydown=e=>{if(e.key==='Escape')end()};
</script></html>
"""
out.write_text(page.replace('FEATURE',feature).replace('VOICES',voices).replace('GRID',grid).replace('PAIRS',comparison),encoding='utf-8')
print(out)
