import numpy as np
from scipy.signal import butter,sosfilt,fftconvolve
from scipy.io import wavfile
D='../data/'; rng=np.random.default_rng(11)
SR=44100
def T(d,sr=SR): return np.arange(int(d*sr))/sr
def bell(f,d,dec,sr=SR,p=((1,1),(2,.22),(3.01,.07))):
    t=T(d,sr); return sum(a*np.sin(2*np.pi*f*k*t)*np.exp(-t*dec*(1+.5*(k-1))) for k,a in p)*np.minimum(1,t/.003)
def put(b,s,at,g=1,sr=SR):
    i=int(at*sr); n=min(len(s),len(b)-i); b[i:i+n]+=s[:n]*g
def lp(x,f,sr=SR,o=2): return sosfilt(butter(o,f,fs=sr,output='sos'),x)
def bp(x,a,b,sr=SR): return sosfilt(butter(2,[a,b],'band',fs=sr,output='sos'),x)
ir=rng.standard_normal(int(1.1*SR))*np.exp(-T(1.1)*5.5); ir=lp(ir,3800); ir/=np.sqrt((ir**2).sum())
def verb(x,w): return x+fftconvolve(x,ir)[:len(x)]*w
def fin(x,pk,name):
    n=int(.02*SR); x=x.copy(); x[-n:]*=np.linspace(1,0,n); x=x/np.abs(x).max()*pk; (x*32767).astype('<i2').tofile(D+name+'.raw'); wavfile.write('prev_'+name+'.wav',SR,(x*32767).astype('i2'))
D5,A5,E5,FS5,B5,D6,A4,B4,G4=587.33,880,659.26,739.99,987.77,1174.66,440,493.88,392
# move: tiny two-note tick
b=np.zeros(int(.22*SR)); put(b,bell(D5,.2,42),0,1); put(b,bell(A5,.2,48),.004,.8); put(b,bell(D6*2,.1,80),0,.12); fin(verb(b,.12),.36,'nav')
# confirm: soft low thump under an open fifth
def thump(f0,f1,d): t=T(d); f=f1+(f0-f1)*np.exp(-t*28); return np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-t*15)*np.minimum(1,t/.004)
b=np.zeros(int(.85*SR)); put(b,thump(170,78,.4),0,1.1); put(b,bell(A4,.6,11),0,.4); put(b,bell(E5,.6,10),.01,.45); put(b,bell(B5,.7,8),.045,.5); fin(verb(b,.3),.55,'ok')
b=np.zeros(int(.7*SR)); put(b,thump(140,70,.3),0,.8); put(b,bell(B4,.5,12),0,.5); put(b,bell(FS5,.4,14),0,.35); put(b,bell(A4*.75,.5,10),.05,.5); fin(verb(b,.25),.42,'back')
# boot: warm swell, then a bright bloom as the dust appears
b=np.zeros(int(4.6*SR)); t=T(4.6)
sw=np.clip(t/1.9,0,1)**2*np.exp(-np.clip(t-1.9,0,9)*1.0)
for f,a in((73.4,1),(110,.7),(146.8,.6),(220,.3),(293.7,.22),(369.99,.12)): b+=a*np.sin(2*np.pi*f*t+rng.random()*6)*sw*(1+.1*np.sin(2*np.pi*.7*t+f))
nz=bp(rng.standard_normal(len(t)),700,5200)*np.clip(t/1.9,0,1)**4*np.exp(-np.clip(t-1.9,0,9)*3.2); b+=nz*.5
for k,(f,at) in enumerate([(D5,1.88),(A5,1.95),(D6,2.05),(FS5*2,2.2),(A5*2,2.42),(B5,2.75)]): put(b,bell(f,2.0,2.6),at,.42/(1+.18*k))
fin(verb(b,.55),.72,'boot')
# enter home: whoosh into a wide chord
b=np.zeros(int(2.8*SR)); t=T(2.8)
b+=bp(rng.standard_normal(len(t)),350,2600)*np.exp(-((t-.42)/.2)**2)*.55
for k,(f,at) in enumerate([(146.83,.36),(220,.36),(293.66,.38),(D5,.46),(FS5,.60),(A5,.74),(E5*2,.92)]): put(b,bell(f,2.0,2.2+.25*k),at,.6/(1+.2*k))
put(b,thump(130,62,.5),.36,.7); fin(verb(b,.5),.62,'enter')
# tab / panel slide
b=np.zeros(int(.4*SR)); t=T(.4); b+=bp(rng.standard_normal(len(t)),900,4000)*np.exp(-((t-.07)/.04)**2)*.35; put(b,bell(E5,.3,20),.03,.5); put(b,bell(B5,.3,24),.06,.4); fin(verb(b,.2),.30,'tab')
# music: 32 s ambient loop; every partial completes whole cycles so the seam is silent
R=22050; L=32; n=L*R; t=np.arange(n)/R; out=np.zeros((2,n))
q=lambda f:round(f*L)/L
chords=[(73.42,[146.83,220,277.18,329.63,369.99]),(61.74,[123.47,185,220,293.66,369.99]),(98,[146.83,196,246.94,293.66,369.99]),(55,[164.81,220,246.94,293.66,329.63])]
for i,(bs,ns) in enumerate(chords):
    c=i*8+4; d=(t-c+16)%32-16; env=1/(1+np.exp((np.abs(d)-4.1)/.62))
    for j,f in enumerate([bs]+ns):
        for det in(-.12,.06,.17):
            f2=q(f*(1+det*.012)); 
            for h,a in((1,1),(2,.20),(3,.07)):
                ph=rng.random(2)*6.28; am=1+.25*np.sin(2*np.pi*q(.09+.03*j)*t+ph[0])
                g=a*env*am*(.62 if j==0 else .36/(1+.12*j)); pan=.5+.32*np.sin(j*2.1+det*9)
                s=np.sin(2*np.pi*f2*h*t+ph[1])*g; out[0]+=s*np.sqrt(1-pan); out[1]+=s*np.sqrt(pan)
mel=[(1.5,FS5),(3.5,A5),(6,E5),(9.6,D5),(12,FS5),(14.4,B5),(17.5,A5),(19,G4*2),(22.2,FS5),(25.4,E5),(28,B4*1.0),(30,E5)]
dry=np.zeros((2,n))
for k,(at,f) in enumerate(mel):
    s=bell(f,3.5,1.7,R,((1,1),(2,.12))); s*=np.minimum(1,np.arange(len(s))/R/.03); idx=(int(at*R)+np.arange(len(s)))%n; p=.5+.3*np.sin(k*1.9)
    dry[0,idx]+=s*np.sqrt(1-p); dry[1,idx]+=s*np.sqrt(p)
for ch in range(2):
    r=rng.standard_normal(4*R)*np.exp(-np.arange(4*R)/R*1.5); r=lp(r,2600,R); r/=np.sqrt((r**2).sum()); r=np.pad(r,(0,n-len(r)))
    out[ch]+=dry[ch]*.10+np.fft.irfft(np.fft.rfft(dry[ch])*np.fft.rfft(r),n)*.34
out=out/np.abs(out).max()*.62; m=(out.T*32767).astype('<i2'); m.tofile(D+'music.raw'); wavfile.write('prev_music.wav',R,m)
