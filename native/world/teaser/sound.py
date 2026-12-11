"""The teaser's sound: stage 1's own CD track from its start, stopped on the beat at the end, with a few hits under the cuts.  sound.py OUT.wav"""
import sys,subprocess,os
import numpy as np
from scipy.signal import butter,sosfilt,fftconvolve
from scipy.io import wavfile
SR=48000; n=22*SR; HERE=os.path.dirname(os.path.abspath(__file__)); BAR=60/140.08*4; D=6.93
m=np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',HERE+'/../../rondo/assets/cdda/track08.flac','-t','23','-ar',str(SR),'-ac','2','-f','f32le','-'],capture_output=True,check=True).stdout,np.float32).reshape(-1,2).astype(np.float64)
print('track peak',abs(m).max())
m=m[:n+SR]; m/=abs(m).max()
end=D+8*BAR; e=int((end+.30)*SR); dry=m.copy(); f=int(.22*SR); dry[e-f:e]*=np.cos(np.linspace(0,np.pi/2,f))[:,None]; dry[e:]=0; dry=dry[:n]
r=np.random.default_rng(7); L=int(2.2*SR); t=np.arange(L)/SR
ir=np.stack([sosfilt(butter(2,[180,6500],'band',fs=SR,output='sos'),r.standard_normal(L))*np.exp(-t*3.2) for _ in (0,1)],1); ir/=np.sqrt((ir**2).sum(0))
send=dry.copy(); w=int((end-.9)*SR); send[:w]=0; send[w:w+9600]*=np.linspace(0,1,9600)[:,None]
wet=np.stack([fftconvolve(send[:,c],ir[:,c])[:n] for c in (0,1)],1)
env=np.interp(np.arange(n)/SR,[0,1.7,5.2,6.6,D,22],[1,1.05,1.35,1.15,1,1])      # the quiet opening, lifted
mix=dry*env[:,None]+wet*.5
def put(s,at,g):
    a=int(at*SR); s=s[:n-a]; mix[a:a+len(s)]+=g*(s if s.ndim==2 else s[:,None])
def boom(d,f0,f1):
    t=np.arange(int(d*SR))/SR; ph=2*np.pi*np.cumsum(f1+(f0-f1)*np.exp(-t*9))/SR; return np.sin(ph)*np.exp(-t*3.2/d*1.4)*np.minimum(1,t*400)
def noise(d,lo,hi,sh):
    k=int(d*SR); return np.stack([sosfilt(butter(2,[lo,hi],'band',fs=SR,output='sos'),r.standard_normal(k)) for _ in (0,1)],1)*sh(np.arange(k)/SR)[:,None]
F=D-3*BAR
put(noise(2.6,40,900,lambda t:np.exp(-t*2.1)*np.minimum(1,t*300)*(1+.5*np.sin(t*23)*np.exp(-t))),F,.30); put(boom(1.2,80,34),F,.35)      # the lightning
put(noise(1.3,300,7000,lambda t:(t/1.3)**3),D-1.3,.16); put(boom(1.1,95,38),D,.5)
put(noise(1.6,200,3000,lambda t:np.sin(np.pi*t/1.6)**2),D+3*BAR+.3,.10)                                                             # the pull back
put(noise(1.8,150,2200,lambda t:np.sin(np.pi*t/1.8)**2),D+3*BAR+2.9,.10)
put(boom(1.6,85,32),D+7*BAR,.55); put(boom(1.3,80,32),end,.45)
fade=int(.35*SR); mix[-fade:]*=np.linspace(1,0,fade)[:,None]
mix=np.tanh(mix*.9)/np.tanh(.9)*.8
wavfile.write(sys.argv[1],SR,mix.astype(np.float32))
