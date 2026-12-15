"""Generate eleven short, original equipment cues at 32 kHz."""
import math
import random
from pathlib import Path

RATE = 32000
# Character, base pitch, duration. Variants follow the equipment slot order.
slots = [('spark',560,.30),('wood',185,.19),('steel',980,.23),
         ('steel',740,.26),('chime',654,.52),('bow',285,.25),
         ('bow',195,.32),('flame',510,.40),('chime',820,.35),
         ('bubble',315,.38),('ice',1190,.43)]
samples, offsets = [], [0]
for slot,(kind,pitch,duration) in enumerate(slots):
    rng = random.Random(142+slot)
    phase = smooth = previous = 0.
    wave = []
    for i in range(round(duration*RATE)):
        t = i/RATE
        s = t/duration
        noise = rng.uniform(-1,1)
        smooth += .13*(noise-smooth)
        edge = noise-previous
        previous = noise
        def tone(mult):
            return math.sin(phase*mult)
        phase += 2*math.pi*pitch*(1 + (.47*s if kind in ('spark','chime','bubble') else -.13*s))/RATE
        if kind in ('chime','spark','ice'):
            v = .47*tone(1)+.26*tone(1.5)+.19*math.sin(phase*2.503)*math.exp(-3*s)
            if t>.07:
                v += .20*math.sin(2*math.pi*pitch*2*(t-.07))*min(1,(t-.07)*140)
            if kind=='ice': v += .16*edge*math.exp(-14*s)
        elif kind=='steel' or kind=='flame':
            v = .44*edge*math.exp(-4*s)+.25*tone(1)+.22*tone(2.71)
            if kind=='flame': v += .8*smooth
        elif kind=='bow':
            v = .40*tone(1)+.32*tone(2)*math.exp(-3*s)+.3*edge*math.exp(-24*s)
            if t>.055: v += .65*edge*math.exp(-70*(t-.055))
        elif kind=='wood':
            v = (.5*tone(1)+.30*tone(1.77)+.32*noise)*math.exp(-8*s)
            if t>.065: v += .4*tone(1.3)*math.exp(-60*(t-.065))
        else:
            v = .6*math.sin(phase+.9*tone(.13))+.33*smooth
        envelope = min(1,t/.004,(duration-t)/.018)*math.exp(-2.8*s)
        wave.append(v*envelope)
    peak=max(abs(v) for v in wave)
    samples.extend(round(v/peak*14740) for v in wave)
    offsets.append(len(samples))
out=Path(__file__).with_name('equip_audio.inc')
with out.open('w') as f:
    f.write('static const unsigned equip_offsets[] = {'+','.join(map(str,offsets))+'};\n')
    f.write('static const int16_t equip_pcm[] = {\n')
    for i in range(0,len(samples),32): f.write(','.join(map(str,samples[i:i+32]))+',\n')
    f.write('};\n')
