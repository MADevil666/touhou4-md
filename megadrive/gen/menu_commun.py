"""Outils partages par les generateurs des menus (menu_titre.py, menu_records.py, menu_fins.py). Repris de gen/title.py de MDT5."""
import sys; sys.dont_write_bytecode=True
import os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path[:0]=[os.path.join(ROOT,'gen'),os.path.join(ROOT,'..','extraction')]
from nuances import *
from gfx98 import *
from PIL import Image
words=lambda t:[int(''.join('%X'%v for v in r),16) for r in t]
tw=lambda T:[w for t in T for w in words(t)]
fl=lambda P:[v for q in P for v in q]
PAL=lambda p:[md(c) for c in p]
def cdg(f,d='D1'):
    b=rd(f,d); u=lambda o:b[o]|b[o+1]<<8; ps,w,h,n,l=u(0),u(2),u(4),b[10],b[11]; o=16; r=[]
    for i in range(n):
        a=c=None
        if l in(1,2): a=np.unpackbits(np.frombuffer(b[o:o+ps],np.uint8)).reshape(h,w)[::-1]; o+=ps
        if l in(0,1): c=planar(b[o:o+4*ps],w,h)[::-1]; o+=4*ps
        r.append((a,c))
    return r
class Bank:
    def __init__(s): s.t=[]; s.i={}
    def add(s,t):
        k=t.astype(np.uint8).tobytes()
        if k not in s.i: s.i[k]=len(s.t); s.t.append(t)
        return s.i[k]
def amap(b,im,a,k=13): return [b.add(im[y*8:y*8+8,x*8:x*8+8])|int(a[y,x])<<k for y in range(im.shape[0]//8) for x in range(im.shape[1]//8)]
def near(x,pals):                                              # palettes deja fixees : tuiles et palette de chaque case
    H,W=x.shape[0]//8,x.shape[1]//8; T=x.reshape(H,8,W,8,3).transpose(0,2,1,3,4)@MET.T; e=[((T[...,None,:]-p[1:]@MET.T)**2).sum(-1) for p in pals]
    a=np.stack([q.min(-1).sum((2,3)) for q in e]).argmin(0); im=np.zeros((H*8,W*8),int)
    for y in range(H):
        for x_ in range(W): im[y*8:y*8+8,x_*8:x_*8+8]=e[a[y,x_]][y,x_].argmin(-1)+1
    return im,a
def grain(x,amp=9,seuil=7):                                    # demi-paliers : damier tres leger, seulement la ou la teinte varie lentement
    p=np.pad(x,((3,3),(3,3),(0,0)),'edge'); v=np.stack([p[3+dy:p.shape[0]-3+dy,3+dx:p.shape[1]-3+dx] for dy in(-3,0,3) for dx in(-3,0,3)]); flat=(v.max(0)-v.min(0)).max(2)<seuil
    yy,xx=np.indices(flat.shape); return x+np.where(flat,np.where((yy+xx)&1,amp,-amp),0)[...,None]
def ecran(f,d='D1',t=34,n=2): im,p=pi(rd(f,d)); return lisse(INV(reduce(LIN(p)[im],224,320)),t,n),im,p
def ecrire(nom,D,entete='',fin='',hfin=''):
    def arr(t_,n,v,f,per=16): return f'const {t_} {n}[{len(v)}] = {{\n'+''.join('  '+','.join(f%q for q in v[i:i+per])+',\n' for i in range(0,len(v),per))+'};\n'
    with open(f'{ROOT}/src/{nom}_data.c','w',newline='\n') as f: f.write(f'// GENERE par gen/ - ne pas editer\n#include "{nom}_data.h"\n'+''.join(arr(*g) for g in D)+fin)
    with open(f'{ROOT}/src/{nom}_data.h','w',newline='\n') as f: f.write(f'// GENERE par gen/\n#pragma once\n#include <genesis.h>\n'+entete+''.join(f'extern const {g[0]} {g[1]}[{len(g[2])}];\n' for g in D)+hfin)
    print(nom,sum(len(g[2])*{'u32':4,'u16':2,'s16':2,'u8':1}[g[0]] for g in D)//1024,'Ko')
