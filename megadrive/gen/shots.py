"""Tirs des quatre types (Reimu A, Reimu B, Marisa A, Marisa B), 10 niveaux de puissance, d'apres th04_main.asm (shot_reimu_*, shot_marisa_*) -> src/shots.h (vitesses converties en 10.6 MD : 1/16 px PC-98 x 7/3)."""
import math,os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
P3,S1,S2=4,2,1                            # declenchement : a chaque salve (6 images, trois par cycle), la premiere du cycle, la premiere et la troisieme
N,H,E=0,1,2                               # droit, vise la cible au depart (a 4 pres), vise exactement ; ensuite tout file droit
O=24                                      # ecart des options, pixels PC-98
def e(w,ty,dx,dmg,a=-0x40,r=0,sub=None,v=192):
    t=a*math.pi/128; sub=(ty!=N) if sub is None else sub
    return (w,ty|(8 if sub else 0),round(dx*7/12*64),a&255,r,dmg,round(v*math.cos(t)*7/3),round(v*math.sin(t)*7/3))
A=lambda d,*a:[e(P3,N,0,d,x) for x in a]
hom=lambda w,d,ty=H,l=-0x40,r=-0x40:[e(w,ty,-O,d,l),e(w,ty,O,d,r)]
opt=lambda d:[e(P3,N,-O,d,-0x48,sub=True),e(P3,N,O,d,-0x38,sub=True)]
F3=(-0x46,-0x40,-0x3A)
reimuA=[A(10,-0x40),[e(P3,N,0,10,-0x44,8)],[e(P3,N,0,10,-0x48,16)]+hom(S1,10),[e(P3,N,-8,9),e(P3,N,8,9)]+hom(S1,10),A(8,*F3)+hom(S1,9),A(8,-0x48,-0x40,-0x38)+hom(S2,9),A(7,-0x48,-0x40,-0x38)+hom(S2,8),
 A(7,*F3)+opt(7)+hom(S2,7),A(7,*F3)+opt(7)+hom(P3,7),A(6,*F3)+opt(7)+hom(P3,5,H,-0x4C,-0x34)+hom(S2,7,E)]
# Reimu B : eventail large, amulettes violettes depuis les options
o2=lambda w,d,l,r:[e(w,N,-O,d,l,sub=True),e(w,N,O,d,r,sub=True)]
large=o2(S2,9,-0x4E,-0x32)+o2(S2,9,-0x47,-0x39); F5=(-0x48,-0x44,-0x40,-0x3C,-0x38)
reimuB=reimuA[:2]+[[e(P3,N,0,10,-0x48,16)]+o2(S1,10,-0x48,-0x38),[e(P3,N,-8,9),e(P3,N,8,9)]+o2(S1,9,-0x48,-0x38),A(9,*F3)+o2(S2,9,-0x48,-0x38),A(8,-0x46,-0x3F,-0x38)+large,A(8,*F3)+large,A(8,*F3)+large,A(8,*F5)+large,
 A(8,*F5)+o2(P3,9,-0x4A,-0x36)+o2(S2,9,-0x54,-0x2C)+o2(S2,9,-0x40,-0x40)]
# Marisa A : lasers continus depuis les options (main.c), accompagnes d'anneaux
W3=(-0x48,-0x40,-0x38); W5=(-0x4C,-0x46,-0x40,-0x3A,-0x34); deux=[e(P3,N,-8,9),e(P3,N,8,9)]
marisaA=reimuA[:2]+[[e(P3,N,0,9,-0x44,8)],deux,deux]+[A(8,*W3)]*3+[A(7,*W5)]*2
# Marisa B : missiles a 16 px par image
def m(d,*x,r=0): return [q for k in x for dx in(-k,k) for q in[e(P3,N,dx,d,-0x44 if r else -0x40,r,sub=True,v=256)]]
M4=[e(P3,N,0,8,-0x4A),e(P3,N,-8,8),e(P3,N,8,8),e(P3,N,0,8,-0x36)]
marisaB=reimuA[:2]+[[e(P3,N,0,10,-0x44,8)]+m(6,24),deux+m(6,24),deux+m(6,24,r=8),A(9,*W3)+m(5,24,r=8),A(9,*W3)+m(5,16,32),A(8,-0x4A,-0x40,-0x36)+m(5,16,32),M4+m(5,16,32),M4+m(4,16,32,48)]
out='// GENERE par gen/shots.py\ntypedef struct { u8 when, type; s16 dx; u8 ang, rng, dmg; s16 vx, vy; } Vol;      // rng : angle au hasard entre ang et ang + rng\n#define NVOL 20\nstatic const Vol volley[4][10][NVOL + 1] = {\n'
for c in(reimuA,reimuB,marisaA,marisaB):
    assert len(c)==10; out+=' {\n'+''.join('  {'+','.join('{%d,%d,%d,0x%02X,%d,%d,%d,%d}'%q for q in l)+',{0,0,0,0,0,0,0,0}},\n' for l in c)+' },\n'
    print([len(l) for l in c]); assert max(map(len,c))<=20
open(ROOT+'/src/shots.h','w',newline='\n').write(out+'};\n')
