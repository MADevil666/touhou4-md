"""Trace des polygones de la salle de musique (src/salle.s) execute par un 68000 emule (unicorn), compare a un remplissage exact des memes bords. python test/polygones.py [nombre]"""
import os,re,sys,struct,math,random
import numpy as np
from unicorn import *; from unicorn.m68k_const import *
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); rom=open(R+'/out/rom.bin','rb').read(); sym={}
for l in open(R+'/out/symbol.txt'):
    p=l.split()
    if len(p)>2: sym.setdefault(p[2],int(p[0],16))
u=Uc(UC_ARCH_M68K,UC_MODE_BIG_ENDIAN); u.ctl_set_cpu_model(UC_CPU_M68K_M68000); n=(len(rom)+0xFFFF)&~0xFFFF
u.mem_map(0,n); u.mem_write(0,rom); u.mem_map(0xE0FF0000,0x10000); u.mem_map(0x10000000,0x10000)
V,S,F,B,X,P=(0x10000000+k for k in(0,0x100,0x400,0x1000,0x3000,0xF000)); STOP=0x10008000
def call(f,args):
    s=struct.pack('>I',STOP)+b''.join(struct.pack('>I',a&0xFFFFFFFF) for a in args); u.mem_write(P,s); u.reg_write(UC_M68K_REG_A7,P); u.emu_start(sym[f],STOP,count=200000)
random.seed(1); N=int(sys.argv[1]) if len(sys.argv)>1 else 6000; mal=0; pts=0; ex=[]
for t in range(N):
    k=random.randint(3,6); r=64+16*random.randint(0,3); a=random.randrange(256); cx=random.randint(0,319); cy=random.randint(-20,130); v=[]; e=[999,0,-999,0]
    for i in range(k):
        g=(a+(256*i)//k)&255; x=cx+(int(round(256*math.cos(g*math.pi/128)))*r>>9); y=cy+(int(round(256*math.sin(g*math.pi/128)))*r>>10); v+=[x,y]
        if x<e[0]: e[:2]=x,y
        if x>e[2]: e[2:]=x,y
    y0=max(0,min(v[1::2])); y1=min(112,max(v[1::2]))
    if y0>=y1 or e[0]>319 or e[2]<0: continue
    v+=v[:2]; u.mem_write(V,struct.pack('>%dh'%len(v),*v)); call('smEdges',[V,k,S]); s=np.frombuffer(bytes(u.mem_read(S,448)),'>i2').astype(int).reshape(112,2).copy(); s[y0:y1]=np.clip(s[y0:y1],[0,-999],[999,319]); e[0]=max(e[0],0); e[2]=min(e[2],319)
    u.mem_write(S,s.astype('>i2').tobytes()); u.mem_write(F,bytes(1120)); u.mem_write(B,bytes(4480)); u.mem_write(X,struct.pack('>4h',*e)); call('smBands',[S,F+(y0>>2)*40,B+y0*40,y0,y1,X])
    fl=np.frombuffer(bytes(u.mem_read(F,1120)),np.uint8).reshape(28,40); b=np.unpackbits(np.frombuffer(bytes(u.mem_read(B,4480)),np.uint8)).reshape(112,320); c=np.repeat(np.repeat(fl,4,0),8,1); got=np.where(c>=128,1,np.where(c>0,b,0))
    q=np.arange(320); ref=np.zeros((112,320),int); ref[y0:y1]=(q>=s[y0:y1,:1])&(q<=s[y0:y1,1:]); d=np.argwhere(got!=ref)
    if len(d): mal+=1; pts=max(pts,len(d)); len(ex)<6 and ex.append((k,r,a,cx,cy,len(d),'trop' if got[tuple(d[0])] else 'manque',d[0].tolist(),s[(d[0][0]&~3):(d[0][0]|3)+1].tolist(),e))
print(N,'polygones,',mal,'differents du remplissage exact, au plus',pts,'points'); [print(x) for x in ex]
