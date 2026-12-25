"""Rendus de reference PC-98 a partir des releves du vrai pilote PMD (gen/journaux) : FM par Nuked OPN2 (gen/rendu/vgm.exe), SSG calcule, batterie de drums.json au niveau d'origine.
ref(morceau, secondes, masque) : 0x3f FM, 0x1c0 SSG, 0x200 batterie ; 44100 Hz mono, FM a fond = meme unite que vgm.exe. (MDT5 utilisait fmgen, absent ici : la batterie n'est donc pas une reference independante.)"""
import subprocess,wave,numpy as np,os,sys,struct,json
sys.dont_write_bytecode=True
from concurrent.futures import ThreadPoolExecutor
HERE=os.path.dirname(os.path.abspath(__file__)); GEN=os.path.dirname(HERE); W=os.path.dirname(GEN)+'/test/res/ref'; os.makedirs(W,exist_ok=True); sys.path.insert(0,GEN)
FNR=(7987200/144)/(7670454/144)
def load(f):
    w=wave.open(f); return np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).astype(float).mean(1)
def journal(m):                                    # -> (instant, registre, valeur)
    a=np.load(GEN+'/journaux/%s.npz'%m)['arr_0'].tolist(); t=0.; tb=200; L=[]; vu=False
    for r,v in a:
        if r==0xffff:
            if vu: t+=(256-tb)*1152/3993600
            vu=True
        elif r==0x26: tb=v
        else: L.append((t,r,v))
    return L,t
def vgm(ec,secs,o):                                # ec : (instant, registre, valeur)
    out=bytearray(); f=0
    for t,r,v in ec:
        if t>secs: break
        while f<int(t*60): out+=b'\x62'; f+=1
        out+=bytes([0x53 if r>255 else 0x52,r&255,v])
    out+=b'\x62'*(int(secs*60)-f+60)+b'\x66'; h=bytearray(0x80); h[:4]=b'Vgm '; P=lambda a,v:struct.pack_into('<I',h,a,v); P(8,0x160); P(4,0x80+len(out)-4); P(0xC,3579545); P(0x1C,0x64); P(0x2C,7670454); P(0x34,0x4C)
    open(o+'.vgm','wb').write(h+out); subprocess.run([GEN+'/rendu/vgm.exe',o+'.vgm',o,str(secs),'0x1f'],check=True,capture_output=True); os.remove(o+'.vgm'); x=load(o); return x-np.median(x[:200])
def sinus():                                       # sinus FM a fond, valeur efficace
    o=W+'/sinus%d.wav'%os.getpid(); e=[(0,0xB4,0xC0),(0,0xB0,7),(0,0xA4,0x22),(0,0xA0,0x69)]+[(0,r+4*k,v) for k in range(4) for r,v in((0x30,1),(0x40,0 if k==0 else 127),(0x50,31),(0x60,0),(0x70,0),(0x80,15))]+[(0,0x28,0xF0)]
    x=vgm(e,1,o); return x[8000:40000].std()
S0=sinus()
def ref(m,secs,mask):
    o='%s/%s_%x_%d.wav'%(W,os.path.basename(m),mask,secs); n=int(secs*44100)
    if os.path.exists(o+'.npy'): return np.load(o+'.npy').astype(float)
    J,T=journal(m); x=np.zeros(n)
    if mask==0x3f:
        ec=[(0,r,0xC0) for r in(0xB4,0xB5,0xB6,0x1B4,0x1B5,0x1B6)]; hi={}
        for t,r,v in J:
            if r==0x28: ec.append((t,r,v)); continue
            if r&255<0x30 or r>=0x200: continue
            q=r&0xFC
            if q in(0xA4,0xAC): hi[r]=v; continue
            if q in(0xA0,0xA8):
                h=hi.get(r+4,0); oc=h>>3&7; f=round(((h&7)<<8|v)*FNR)
                if f>2047: f>>=1; oc=min(7,oc+1)
                ec+=[(t,r+4,oc<<3|f>>8),(t,r,f&255)]; continue
            if q==0xB4: v=v&0xF7
            ec.append((t,r,v))
        x=vgm(ec,secs,o)[:n]; os.remove(o)
    elif mask==0x1c0:
        R=[0]*16; R[7]=0x38; cur=0.; ph=[0.]*3; A=S0*10**(-8.8/20)
        def tranche(a,b):
            a,b=int(a*44100),min(n,int(b*44100))
            if b<=a: return
            for c in range(3):
                d=R[2*c]|(R[2*c+1]&15)<<8; v=R[8+c]&15; k=np.arange(b-a); f=1996800/16/max(d,1)/44100; p=ph[c]+f*k; ph[c]=(ph[c]+f*(b-a))%1
                if v and not R[7]>>c&1 and f<.5: x[a:b]+=np.where(p%1<.5,1,-1)*A*10**(-3*(15-v)/20)
        for t,r,v in J:
            if t>cur: tranche(cur,t); cur=t
            if t>secs: break
            if r==0xfffc: R[10]=0
            elif r<16: R[r]=v
        tranche(cur,secs)
    else:
        import music; K=S0*10**(2.6/20)/127*2; rv=52                      # HIT est a -6 dB, en unites du DAC ; carre a fond (127) = sinus FM + 2,6 dB
        for t,r,v in J:
            if r==0x11: rv=v&63
            elif r==0xfffe:
                for b in range(11):
                    if v>>b&1 and t<secs:
                        h=music.HIT[b]; m_=int(len(h)*44100/music.SR); y=np.interp(np.arange(m_)*music.SR/44100,np.arange(len(h)),h)*K*10**(.75*(rv-52)/20); i=int(t*44100); y=y[:n-i]; x[i:i+len(y)]+=y
    np.save(o+'.npy',x.astype(np.float32)); return x
def par(fs):
    with ThreadPoolExecutor(8) as e: return [f.result() for f in [e.submit(f) for f in fs]]
