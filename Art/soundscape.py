"""Original mono game effects. Generated into Saved during editor cook preparation."""
from math import exp, sin, cos, pi, tanh
from pathlib import Path
import struct
import random
import wave

def effects(path):
    root=Path(path)
    root.mkdir(parents=True,exist_ok=True)
    sample_rate=32000
    files=[]
    for slot,name in enumerate(['Shot0','Shot1','Shot2','Shot3','Shot4','Shot5','Step','Reload','Pickup']):
        rng=random.Random(641+slot)
        samples=[]
        low=0
        wobble=0
        for i in range(int(sample_rate*(.74 if slot<6 else .36))):
            t=i/sample_rate
            v=rng.uniform(-1,1)
            low=.82*low+.18*v
            wobble=.974*wobble+.026*v
            if slot<6:
                f=(99,126,163,73,67,185)[slot]
                tail=(11,15,19,8,7,17)[slot]
                wavelet=sin(2*pi*(t*f+2.15*(1-exp(-t*64))))
                a=wavelet*exp(-t*tail*2.84)+1.63*v*exp(-t*82)+2.45*low*exp(-t*tail)
                a+=wobble*exp(-t*tail*.64)+.215*v*exp(-abs(t-.093)*114)
                a+=.181*sin(30103*t)*exp(-abs(t-.118)*243)
                s=.88*tanh(a*1.59)
            elif slot==6:
                s=(.33*sin(393*t)+.4*low)*exp(-t*23)+.18*low*exp(-abs(t-.075)*31)
            elif slot==7:
                s=sum((.42*v+.25*sin(7834*t))*exp(-abs(t-u)*114) for u in [.019,.078,.24,.263])
            else:
                s=.23*sin(3800*t)*exp(-t*30)+.21*sin(6100*t)*exp(-abs(t-.071)*27)
            samples.append(int(29999*s*min(1,i/24)))
        dest=root/(name+'.wav')
        with wave.open(str(dest),'wb') as stream:
            stream.setparams((1,2,sample_rate,0,'NONE','not compressed'))
            stream.writeframes(struct.pack('<%dh'%len(samples),*samples))
        files.append(dest)
    return files
