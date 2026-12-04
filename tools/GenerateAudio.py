"""Rebuild the original Opposite Ends sound pack (requires NumPy)."""
from pathlib import Path
import wave
import numpy as np

RATE = 24000
OUT = Path(__file__).resolve().parents[1] / 'Media' / 'Audio'
OUT.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(4210)

def time(seconds):
    return np.arange(round(seconds * RATE)) / RATE

def hz(note):
    return 440 * 2 ** ((note - 69) / 12)

def env(t, attack=.015, release=.15):
    return np.minimum(1, t / attack) * np.clip((len(t) / RATE - t) / release, 0, 1)

def tone(note, duration, kind='bell'):
    t = time(duration)
    f = hz(note)
    p = 2 * np.pi * f * t
    if kind == 'pad':
        return (.58*np.sin(p) + .18*np.sin(p*1.003) + .13*np.sin(p*2) + .07*np.sin(p*3)) * env(t, .65, .85)
    if kind == 'bass':
        return (.8*np.sin(p) + .16*np.sin(2*p)) * env(t, .04, .20)
    return (np.sin(p) + .25*np.sin(2*p)*np.exp(-t*8) + .11*np.sin(p*3.01)*np.exp(-t*12)) * env(t, .009, .12) * np.exp(-t*3.8)

def add_loop(buf, signal, offset, gain, pan=0):
    idx = (np.arange(len(signal)) + round(offset*RATE)) % len(buf)
    buf[idx, 0] += signal * gain * np.sqrt((1-pan)/2)
    buf[idx, 1] += signal * gain * np.sqrt((1+pan)/2)

def write(name, audio, peak=.75):
    audio = np.asarray(audio)
    audio = audio * peak / max(np.max(np.abs(audio)), 1e-8)
    with wave.open(str(OUT / (name + '.wav')), 'wb') as f:
        f.setnchannels(1 if audio.ndim == 1 else audio.shape[1])
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes(np.round(audio * 32767).astype('<i2').tobytes())

def music(name, bpm, chords, gameplay):
    beat = 60/bpm
    length = round(beat * 4 * len(chords) * RATE)
    buf = np.zeros((length, 2))
    for bar, chord in enumerate(chords):
        start = bar * 4 * beat
        for i, note in enumerate(chord):
            add_loop(buf, tone(note, 4*beat+.75, 'pad'), start-.15, .10, [-.55,.55,-.22,.22][i%4])
        for k in ([0,2.5] if gameplay else [0]):
            add_loop(buf, tone(chord[0]-12, beat*1.55, 'bass'), start+k*beat, .18)
        order = [1,2,3,2,1,3,2,3] if gameplay else [1,3,2,3]
        spacing = .5 if gameplay else 1
        for j, n in enumerate(order):
            note = chord[n]+12
            if (bar+j)%4 == 3: note += 12
            sig = tone(note, 1.25)
            pan = -.48 if j%2 == 0 else .48
            offset = start+j*spacing*beat
            add_loop(buf, sig, offset, .095 if gameplay else .13, pan)
            add_loop(buf, sig, offset+beat*.75, .025, -pan)
        if gameplay:
            for k in [0,2]:
                t=time(.16); kick=np.sin(2*np.pi*(48*t+4*(1-np.exp(-t*30))))*np.exp(-t*27)*env(t,.005,.04)
                add_loop(buf,kick,start+k*beat,.09)
            for k in [1,3]:
                t=time(.07); noise=rng.normal(0,1,len(t)); noise=np.diff(noise,prepend=0)*np.exp(-t*65)*env(t,.002,.02)
                add_loop(buf,noise,start+k*beat,.017,.35)
    # Circular delay keeps tails continuous across the loop boundary.
    buf += .12*np.roll(buf[:,::-1],round(.31*RATE),axis=0)
    write(name,buf,.72)

music('menu_music', 76, [[45,52,59,60],[41,48,55,57],[48,55,62,64],[43,50,57,59], [45,52,59,64],[41,48,55,60],[50,57,60,65],[43,50,57,62]], False)
music('gameplay_music', 92, [[45,52,55,60],[48,55,59,64],[41,48,52,57],[43,50,55,62], [45,52,59,60],[48,55,62,64],[50,57,60,65],[43,50,57,59]], True)

def sweep(duration, f0, f1, noise=0, attack=.006, release=.06):
    t=time(duration); phase=2*np.pi*(f0*t+(f1-f0)*t*t/(2*duration))
    return (np.sin(phase)+.18*np.sin(phase*2)+noise*rng.normal(0,1,len(t)))*env(t,attack,release)*np.exp(-t/(duration*.65))

def phrase(notes, spacing=.095, duration=.28):
    audio=np.zeros(round(((len(notes)-1)*spacing+duration)*RATE)+1)
    for i,n in enumerate(notes):
        sig=tone(n,duration); offset=round(i*spacing*RATE); audio[offset:offset+len(sig)]+=sig
    return audio

write('click',sweep(.075,850,1250,.06,release=.035),.60)
write('move',sweep(.105,180,105,.28,release=.045),.54)
write('blocked',sweep(.13,145,65,.24,release=.055),.53)
write('death',sweep(.85,520,54,.20,attack=.025,release=.30),.80)
write('win',phrase([60,64,67,72,76],.125,.58),.80)
write('reset',phrase([72,64,69],.075,.22),.62)
write('undo',phrase([74,69],.075,.20),.58)
write('crate',sweep(.23,105,55,.5,release=.10),.66)
write('portal',sweep(.42,230,1350,.06,attack=.025,release=.19),.65)
write('ice',sweep(.27,1250,650,.46,attack=.025,release=.13),.48)
write('goal',phrase([76,81],.09,.40),.70)
write('door',sweep(.26,290,140,.32,release=.10),.63)
