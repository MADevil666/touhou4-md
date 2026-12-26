"""Convertit les donnees de TH04 (../extraction) -> src/gfx_data.* (pour l'instant : niveau 1). Adapte de gen/th05.py de MDT5."""
import numpy as np,sys,os
from PIL import Image
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); X=os.path.join(ROOT,'..','extraction'); sys.path.insert(0,X); sys.dont_write_bytecode=True
REC=os.environ.get('REC98') or os.path.join(ROOT,'..','mdt5','extraction','ref','ReC98')      # depot ReC98, lu seulement
from gfx98 import bfnt,mpn,rd
import std as stdmod,re
B=lambda n:bfnt(rd(n))[0]
mpnT,P98=mpn(rd('ST00.MPN')); RGB=P98.astype(float)
# ---------- palettes : chaque palette MD contient les 15 couleurs PC-98 ; les emplacements 13-15 servent aux boulettes
def perm(c13,c14,c15,first=1,ech=None):  # renvoie LUT[idx98]->idxMD et la liste idxMD->idx98 ; ech : deux couleurs echangees
    if c14 is None: raise ValueError
    rest=[i for i in range(1,16) if i not in(c13,c14,c15)]; rest.remove(first); rest=[ech[1-ech.index(i)] if ech and i in ech else i for i in rest]; order=[0,first]+rest+[c13,c14,c15]
    lut=[0]*16
    for md,c in enumerate(order): lut[c]=md
    return np.array(lut),order
L=[perm(4,5,15),perm(6,7,15),perm(8,9,15,ech=(11,12)),perm(9,13,15)]      # palette 2 : le jaune a la place 10, celle des nombres (blancs en palette 0) ; palette 3 : voir pal3
JA,JB=L[1][0][10],L[1][0][11]          # jaunes, memes places en palettes 0 et 1
def md(c): r,g,b=[int(round(int(v)*7/255)) for v in c]; return (b<<9)|(g<<5)|(r<<1)
pal=[md(P98[c]) for l,o in L for c in o]
# ---------- mise a l'echelle : moyenne ponderee puis couleur PC-98 la plus proche
W=np.array([.30,.59,.11])**.5
PEN=np.zeros(16)                      # penalite des couleurs interdites, voir propre()
def propre(im,h,w,**k):               # reduction limitee aux couleurs presentes dans l'image d'origine (pas de vert dans un tablier blanc)
    PEN[:]=1e9; PEN[np.unique(im[im>=0])]=0; r=scale(im,h,w,**k); PEN[:]=0; return r
def near(rgb): d=(((rgb[...,None,:]-RGB[None,None,1:])*W)**2).sum(-1)+PEN[1:]; return d.argmin(-1)+1
def scale(im,h,w,trans=True,cov=.45,allow0=False):
    H,Wd=im.shape; g=np.gcd(H,h); k=np.gcd(Wd,w); up=im.repeat(h//g,0).repeat(w//k,1); a=up.reshape(h,H//g,w,Wd//k).transpose(0,2,1,3).reshape(h,w,-1)
    m=(a>0) if trans else np.ones_like(a,bool); c=RGB[a]*m[...,None]; n=m.sum(-1); rgb=c.sum(2)/np.maximum(n,1)[...,None]
    if trans: r=near(rgb); r[n<cov*a.shape[-1]]=0; return r
    d=(((rgb[...,None,:]-RGB[None,None,:])*W)**2).sum(-1)+PEN; return d.argmin(-1)
def net(im,h,w,cov=.45):              # personnages : la couleur moyenne, mais choisie parmi celles de la zone reduite (sinon peau + trait noir = vert)
    H,Wd=im.shape; g=np.gcd(H,h); k=np.gcd(Wd,w); a=im.repeat(h//g,0).repeat(w//k,1).reshape(h,H//g,w,Wd//k).transpose(0,2,1,3).reshape(h,w,-1); m=a>0; n=m.sum(-1); rgb=(RGB[a]*m[...,None]).sum(2)/np.maximum(n,1)[...,None]
    d=np.where((a[...,None]==np.arange(1,16)).any(2),(((rgb[...,None,:]-RGB[None,None,1:])*W)**2).sum(-1),1e9); r=d.argmin(-1)+1; r[n<cov*a.shape[-1]]=0; return r
def center(im,h,w): o=np.zeros((h,w),int); y=(h-im.shape[0])//2; x=(w-im.shape[1])//2; o[y:y+im.shape[0],x:x+im.shape[1]]=im; return o
def grid(h,w): y,x=np.mgrid[0:h,0:w]; return x+.5-w/2,y+.5-h/2
def spr_tiles(im): return [im[y:y+8,x:x+8] for x in range(0,im.shape[1],8) for y in range(0,im.shape[0],8)]
def words(t): return [int(''.join('%X'%v for v in r),16) for r in t]
# ---------- boulettes pre-decalees (moteur inchange)
def bullet(k):
    x,y=grid(8,8); r=np.hypot(x,y); b=np.zeros((8,8),int)
    if k==0: b[r<2.75]=14; b[r<2.0]=15
    if k==1: b[r<3.7]=13; b[r<2.9]=14; b[r<2.3]=15
    if k==2: b[r<3.7]=14; b[r<2.6]=0; b[r<2.2]=15          # cerclee : anneau, vide, boule blanche
    if k==3: b[r<2.75]=JA; b[r<2.0]=JB; b[r<1.2]=15         # petite boule jaune (image 58)
    return b
BASE=16; tiles=[]; tidx={}
def add_tile(t,tidx=tidx,tiles=tiles):
    for hf in(0,1):
        for vf in(0,1):
            u=t[:,::-1] if hf else t; u=u[::-1] if vf else u; k=u.astype(np.uint8).tobytes()
            if k in tidx: return tidx[k],hf,vf
    tidx[t.astype(np.uint8).tobytes()]=len(tiles); tiles.append(t); return len(tiles)-1,0,0
tab=[]; nk=4
for k in range(nk):
    b=bullet(k); ent=[]
    for sy in range(8):
        for sx in range(8):
            c=np.zeros((16,16),int); c[sy:sy+8,sx:sx+8]=b
            for ty,tx in((0,0),(0,8),(8,0),(8,8)): t=c[ty:ty+8,tx:tx+8]; ent.append(add_tile(t) if t.any() else None)
    tab.append(ent)
table=[0 if e is None else 0x8000|(p<<13)|(e[2]<<12)|(e[1]<<11)|(BASE+e[0]) for k in range(nk) for p in range(4) for e in tab[k]]
cells=table; table=[]; NPLUS=len(tiles)-134; print('boulettes rondes :',len(tiles),'tuiles')
for i in range(0,len(cells),4):        # entrees de 8 mots, lues dans l'ordre par bullets.s : routine*40, quatre cases, attribut sprite, 0, 0
    c=[cells[i+j]!=0 for j in range(4)]; t,b,l,r=c[0]or c[1],c[2]or c[3],c[0]or c[2],c[1]or c[3]
    table+=[((1 if t and b else 0 if t else 2)*3+(1 if l and r else 0 if l else 2))*40]+cells[i:i+4]+[cells[i-i%256]&0x7FFF,0,0]
defs=[]; prev={}
def put(n,frames,p): defs.append((n,BASE+len(tiles),len(spr_tiles(frames[0])))); prev[n]=(frames,p); tiles.extend(L[p][0][t] for f in frames for t in spr_tiles(f))
# ---------- sprites residents
chars=['MIKO','MARI']; mk=B('MIKO16.BFT'); m32=B('MIKO32.BFT')
S16=lambda im:center(scale(im,12,12),16,16)
CHR=[[S16(mk[i]) for i in q] for q in((0,1,2,3,10),(0,1,4,5,10),(6,7,42,43,11),(6,7,8,9,11))]; put('SHOT',CHR[0][:4],1); put('POD',CHR[0][4:],1)      # tuiles du personnage choisi, rechargees au debut du niveau
DIR=[[scale(mk[b+i],8,8,cov=.3) for b in(48,64,48,64) for i in range(9)]]      # traits bleus et jaunes, 0 a 90 degres, le reste en miroir (les deux dernieres familles attendent les niveaux suivants)
def las(i):
    x,y=grid(16,16); a=i*np.pi/16; d=np.abs(y*np.cos(a)-x*np.sin(a)); l=np.abs(x*np.cos(a)+y*np.sin(a)); r=np.zeros((16,16),int); L=8.4; r[(d<2.1)&(l<L)]=13; r[(d<1.5)&(l<L)]=14; r[(d<.8)&(l<L)]=15; return r
put('DIR',DIR[0],2); LASB=BASE;      # troncons de laser de MDT5 : aucun dans TH04, leurs 36 tuiles servent aux boulettes rondes
T_DIR0=defs[-1][1]
dtab=[]
for k in range(8):
    for i in range(32):
        d=i&15 if k<4 else i; t,f=((d,0) if d<=8 else (16-d,0x800) if d<=16 else (d-16,0x1800) if d<=24 else (32-d,0x1000))
        pl,base=(2,T_DIR0+k*9) if k<4 else (k-4,LASB); dtab+=[0x8000|pl<<13|f|(base+(t if k<4 else t*4)),(k>3)|(((0 if k<4 else 1)<<2)|(2 if k in(0,2) else 3 if k in(1,3) else k-4))<<9]
# ---------- memes boulettes en tuiles du plan A, au pas de 4 pixels : quand il n'y a plus de sprite, elles gardent leur forme. Une famille = 75 tuiles au plus
def shift4(im,T,I):
    r=[]
    for oy in(0,4):
        for ox in(0,4):
            c=np.zeros((16,16),int); c[oy:oy+8,ox:ox+8]=im
            for y,x in((0,0),(0,8),(8,0),(8,8)):
                t=c[y:y+8,x:x+8]; r.append((lambda a:0x8000|a[2]<<12|a[1]<<11|a[0])(add_tile(t,I,T)) if (t>0).sum()>1 else 0)
    return r
orient=lambda im,f:im[::-1 if f&0x1000 else 1,::-1 if f&0x800 else 1]
def quart(d): return (d,0) if d<=8 else (16-d,0x800) if d<=16 else (d-16,0x1800) if d<=24 else (32-d,0x1000)
KT=[]; KM=[]
for q in DIR:
    for k in range(4):
        T=[]; I={}; M=[]; petits=0
        for i in range(32): t,f=quart(i&15); M+=shift4(orient(q[k*9+t],f),T,I)
        while len(T)>75:                                       # une tuile de trop : la plus vide disparait
            j=min(range(len(T)),key=lambda n:(T[n]>0).sum()); T.pop(j); M=[0 if v and v&0x7FF==j else v-1 if v and v&0x7FF>j else v for v in M]
        KT.append(T+[np.zeros((8,8),int)]*(75-len(T))); KM+=[v|2<<13 if v else 0 for v in M]
LM=[]                                                         # laser 16x16 : quatre tuiles par orientation
for k in range(4):
    for i in range(32):
        t,f=quart(i); c=[0,2,1,3]; c=[c[j^(1 if f&0x800 else 0)^(2 if f&0x1000 else 0)] for j in range(4)]; LM+=[0x8000|k<<13|f|(LASB+t*4+j) for j in c]
art=lambda t:np.array([[{'.':0,'j':L[2][0][11],'m':L[2][0][3],'X':15}[c] for c in l] for l in t.split()])
FIX=[art('...jj... ..jXXj.. .j.XX.j. jXXXXXXj jXXXXXXj .j.XX.j. ..jXXj.. ...jj...'),art('...XX... ..XmmX.. XXmmmmXX .XmmmmX. ..XmmX.. .XmmmmX. .XmXXmX. XX....XX')]; T=[]; I={}; FM=[]     # croix et etoile
for q,im in enumerate(FIX): FM+=[v|2<<13 if v else 0 for v in shift4(im,T,I)]
T_FIX=1998; FT=T; assert T_FIX+len(T)<=2008; FM=[v+T_FIX if v else 0 for v in FM]
dtab+=[v for q in(0,1) for v in [FM[q*16],0]*32]
print('boulettes orientees en tuiles :',[len({v&0x7FF for v in KM[k*512:k*512+512] if v}) for k in range(4)],'croix, etoile',len(T))
def hitbox(f):
    x,y=grid(16,16); r=np.hypot(x,y); im=np.zeros((16,16),int)
    if f==1: im[(r<8)&(r>=4.6)]=1; im[(r<7.4)&(r>=5.4)]=11
    if f==2: im[(r<6.8)&(r>=3.4)]=1; im[(r<6.2)&(r>=4.4)]=15
    im[r<3.7]=1; im[r<2.9]=7 if f<2 else 11; im[r<1.9]=15; return im
put('HITBOX',[hitbox(f) for f in range(3)],1)
put('ITEM',[S16(mk[i]) for i in range(16,23)],1)    # P, points, reve, S, bombe, 1UP, pleine puissance
# explosions d'origine : grand anneau (MIKOD, 48x48), petit anneau (16x16, image 68 : MIKO16 commence a 28) 
put('BOOM',[center(propre(B('MIKOD.BFT')[0],28,28),32,32)],1); tiles.extend(L[1][0][t] for t in spr_tiles(center(propre(mk[40],10,10,cov=.3),16,16))); tiles.extend([np.zeros((8,8),int)]*(80-NPLUS)); assert NPLUS<=80
# laser de Marisa A : cinq largeurs (SHOT_LASER_DOTS a 7/12), deux bleus en alternance ; tuile de 8x32 rechargee a chaque image
LASW=['...X....','...XX...','..XXX...','.X.XX.X.','..XXXXX.']; BEAMS=[np.array([[c if q=='X' else 0 for q in l]]*32) for l in LASW for c in(8,9)]; put('BEAM',[BEAMS[0]],1)
x,y=grid(8,8); r=np.hypot(x,y); dot=np.zeros((8,8),int); dot[r<3]=8; dot[r<2]=9; dot[r<1.1]=15; put('DOT',[dot],2)
E24=lambda f:net(f,24,24)
EN0=[E24(f) for f in m32[:16]]                                            # images 4 a 19 de l'original : ennemi qui meurt (8), fantome (8)
put('ENEMY',(EN0+[E24(f) for f in B('ST00.BFT')])[:28],2)                  # 28 images ; la zone sert aux portraits pendant le dialogue
# etoiles filantes du niveau 2 : une seule couleur, animee dans la palette 0
def star(f):
    x,y=grid(8,8); return np.where(np.hypot(x,y)<(1.2,1.6,2.4,3.4)[f],5,0)
put('STAR',[star(f) for f in range(4)],0)
resident=len(tiles)
# ---------- sprites charges a la volee
def crop(im,h,w): y=(im.shape[0]-h)//2; return im[y:y+h]
plr=[net(f,36,24)[2:34] for n in chars for f in B(n+'.BFT')]
CH=lambda f:center(net(f,f.shape[0]*3//4,f.shape[1]*3//4),64,64)          # boss : echelle 0,75 des personnages, dans un cadre de 64x64 (quatre sprites de 32x32)
def cdg(n):
    b=rd(n); w=lambda o:b[o]|b[o+1]<<8; ps,Wd,H,cnt,lay=w(0),w(2),w(4),b[10],b[11]; o=16; r=[]
    pl=lambda o:np.unpackbits(np.frombuffer(b[o:o+ps],np.uint8)).reshape(H,Wd)[::-1].astype(int)
    for k in range(cnt):
        al=np.ones((H,Wd),int)
        if lay==1: al=pl(o); o+=ps
        im=sum(pl(o+ps*i)<<i for i in range(4)); o+=4*ps; r.append(np.where(al>0,im,-1))
    return r
def face(im):                       # 128x128 -> 64x64 ; la couleur 0 opaque devient violet fonce
    im=np.where(im==0,2,im); return net(np.where(im<0,0,im),64,64)
kao=[[face(f) for f in cdg('KAO%d.CD2'%i)] for i in range(2)]; NF=max(map(len,kao))
def face_tiles(im,p): return [L[p][0][t] for (y,x) in((0,0),(0,32),(32,0),(32,32)) for t in spr_tiles(im[y:y+32,x:x+32])]
def quad(im,p): return face_tiles(im,p)
# ---------- effets : nuages d'apparition (bleus ; la palette 1 les rend rouges), etincelles, impacts des tirs. 47 tuiles, la place d'un ancien logo
E0=len(tiles)
def rond(im,n,w): y,x=np.nonzero(im); m=center(scale(im[y.min():y.max()+1,x.min():x.max()+1],n,n),w,w)>0; q=np.pad(m,1); d=q[:-2,1:-1]&q[2:,1:-1]&q[1:-1,:-2]&q[1:-1,2:]; return np.where(m&d,15,np.where(m,8,0))      # coeur blanc, bord net
CL=[rond(m32[16+i],n,w) for i,(n,w) in enumerate(((19,24),(16,16),(14,16),(10,16)))]+[rond(m32[19],n,8) for n in(8,7,6)]
put('CLOUD',[CL[0]],2)
for f in CL[1:]: tiles.extend(L[2][0][t] for t in spr_tiles(f))
sk=np.array(Image.open(REC+'/th02/sprites/sparks.bmp').convert('L'))>127
put('SPARK',[center(scale(np.where(sk[:,8*i:8*i+8],12,0),6,6,cov=.3),8,8) for i in(0,1,2,3,7)],1)      # les images 4 a 6 repetent 1 a 3
HIT=[[propre(mk[i],8,8,cov=.3) for i in(12,13,14,15)*2]]*2; put('HIT',HIT[0],1)
put('DECAY',[propre(mk[80+i],8,8,cov=.25) for i in range(4)],2)      # boulettes effacees : petites, puis grandes
for i in range(4): tiles.append(L[1][0][propre(mk[84+i],8,8,cov=.25)])
assert len(tiles)-E0<=47; tiles.extend([np.zeros((8,8),int)]*(47-(len(tiles)-E0)))
# ---------- niveaux
def bgidx(t): return L[0][0][t]
def sparse(im,h,w):                 # reduction pour les ciels etoiles : la moyenne effacerait les points isoles
    H,Wd=im.shape; o=np.ones((h,w),int); lum=RGB@np.array([.30,.59,.11])+RGB.max(1)*.3
    for y in range(h):
        for x in range(w):
            b=im[y*H//h:max(y*H//h+1,-(-(y+1)*H//h)),x*Wd//w:max(x*Wd//w+1,-(-(x+1)*Wd//w))].ravel(); v=b[b!=1]
            if len(v)>=2 or (len(v) and lum[v].max()>120) or (len(v) and (x*7+y*5)%4==0): o[y,x]=v[np.argmax(lum[v])]
    return o
VX0=72; TPC=25
def cel(v): y,xb=divmod(int(v),80); return (y//16)+((xb-VX0)//2)*TPC      # image n rangee en colonnes dans la VRAM hors champ
common=len(tiles)
def ici(n):
    try: rd(n); return True
    except FileNotFoundError: return False
def stage(n,bky,c0,haut=1,bkx=0,fond=None):                # bky : hauteur de l'image du boss dans le terrain PC-98 ; c0 : couleur 0 pendant le combat (rouge, vert, bleu)
    f='ST%02d'%n; mt,pn=mpn(rd(f+'.MPN')); RGB[:]=pn; ti=dict(tidx); tl=[]
    class Off(list):                # numerotation a la suite des tuiles communes
        def __init__(s,l): s.l=l
        def __len__(s): return common+len(s.l)
        def append(s,t): s.l.append(t)
    small=[scale(t,8,8,trans=False) for t in mt]
    def tent(i,hf): k,h,v=add_tile(bgidx(small[i]),ti,Off(tl)); return (v<<12)|((h^hf)<<11)|(BASE+k)
    m=np.frombuffer(rd(f+'.MAP')[8:],np.uint16).reshape(-1,5,32)[:,:,:24]; sec,spd,sc,waves,_=stdmod.load(rd(f+'.STD')); rows=[]
    for s in range(len(m)):
        for r in range(5):
            if s not in sec: rows.append([0]*32); continue
            c=[cel(v) for v in m[s,r]]; rows.append([tent(i,1) for i in(c[1],c[0])]+[tent(i,0) for i in c]+[tent(i,1) for i in(c[23],c[22])]+[0]*4)
    patch=[tent(i,0) for i in(40,41,56,57,42,43,58,59)] if n==0 else [tent(0,0)]*8        # niveau 1 : la graine qui remonte, puis eclot
    tapis=[]
    if n==3:                              # niveau 4 : rangee du tapis aux trois niveaux de lumiere (CARPET_TILE_IMAGE_VOS)
        for ext,a,b,c,d in(((0,0,0),48,49,0,0),((36,35,34),50,51,34,0),((39,38,37),52,53,37,0)):
            c=[c]*24; c[:3]=ext; c[21:]=ext[::-1]; c[3]=c[5]=a; c[18]=c[20]=b; tapis+=[tent(i,1) for i in(c[1],c[0])]+[tent(i,0) for i in c]+[tent(i,1) for i in(c[23],c[22])]+[0]*4
    bk=np.maximum(cdg(f+'BK.CDG')[0],0) if ici(f+'BK.CDG') else np.zeros((16,384),int); full=np.full((384,384),haut); full[bky:bky+bk.shape[0],bkx:bkx+bk.shape[1]]=bk; full[bky+bk.shape[0]:]=0; RGB[0]=c0; bs=scale(full,224,224,trans=False) if not fond else fond(full); RGB[0]=pn[0]
    bt={}; bl=[]; bmap=np.zeros((32,32),int)
    for ty in range(28):
        for tx in range(28):
            q=bgidx(bs[ty*8:ty*8+8,tx*8:tx*8+8]).astype(np.uint8); k=q.tobytes()
            if not q.any(): continue
            if k not in bt: bt[k]=len(bl); bl.append(q)
            bmap[ty,tx]=bt[k]+1
    j11=int(bgidx(np.full((8,8),11))[0,0]); clair=[np.where(t==0,j11,t) for t in tl] if n==0 else tl      # couleur 0 du niveau 1 : jaune des reflets ; couleur 11 a la place, pour garder un fond d'ecran noir
    bb=np.unpackbits(np.frombuffer(rd(f+'.BB'),np.uint8)[:2048].reshape(16,32,4),axis=2)[:,:23,:24]; msk=[sum(int(bb[k,min(22,y*23//28),x*24//28])<<(31-x) for x in range(28)) for k in range(16) for y in range(28)]
    code=[]; off=[]
    for q in sc: off.append(len(code)); code+=list(q)
    wv=[(fr,)+e+(0,) for fr,gr in waves for e in gr]
    return dict(n=n,tl=clair,alt=tl,msk=msk,rows=rows,bl=bl,bmap=bmap,code=code,off=off,wv=wv,sec=sec,spd=spd,pn=pn,pal0=0,faces=[face(q) for q in cdg('BSS%d.CD2'%(n if ici('BSS%d.CD2'%n) else 0))],small=small,bs=bs,m=m,patch=patch,tapis=tapis)
def fond5(full):                    # niveau 5 : le semis de points bleus en bas a droite devient un degrade ; les couleurs 4 a 6 de la palette 0, inutilisees pendant le combat, prennent les trois tons intermediaires (yPal dans boss5.h)
    H,Wd=full.shape; roue=np.zeros((H,Wd),bool); pile=[tuple(q) for q in np.argwhere(full==9)]
    while pile:
        y,x=pile.pop()
        if 0<=y<H and 0<=x<Wd and not roue[y,x] and full[y,x] in(8,9): roue[y,x]=True; pile+=[(y+1,x),(y-1,x),(y,x+1),(y,x-1)]
    pts=(full==8)&~roue; libre=(full!=1)&~roue; o=np.where(pts,0,full); r=scale(o,224,224,trans=False); C=[]
    for m in(pts,libre):
        a=np.zeros((224,224)); c=np.cumsum(np.cumsum(np.pad(m[:368].astype(float),((1,0),(1,0))),0),1)
        for y in range(224):
            for x in range(224): Y,X=min(int((y+.5)*12/7),367),int((x+.5)*12/7); y0,y1,x0,x1=max(0,Y-20),min(368,Y+21),max(0,X-20),min(384,X+21); a[y,x]=c[y1,x1]-c[y0,x1]-c[y1,x0]+c[y0,x0] if y1>y0 else 0
        C.append(a)
    d=C[0]/np.maximum(C[1],1); n=np.array([0,4,5,6,8])[np.clip((d*4.6+.35).astype(int),0,4)]; return np.where(r==0,n,r)
ST=[stage(0,120,(112,0,112)),stage(1,80,(96,0,0),0),stage(2,0,(0,0,0),0),
    stage(3,0,(0,0,0),0),   # niveau 4 : les deux fonds de boss sont poses plus bas
    stage(4,112,(64,64,64),0,96,fond5),   # niveau 5
    stage(5,0,(0,0,0),0),   # niveau 6
    stage(6,0,(0,0,0),0)]   # ebauche Extra
g=ST[0]; RGB[:]=g['pn']; g['boss']=[CH(f) for f in B('ST00.BB1')]+[CH(f) for f in B('ST00.BB2')]            # Orange : 4 images debout, 4 cercle rouge, 4 cercle bleu
bf,bm=B('ST00.BFT'),B('ST00.BMT'); hb=lambda im:center(im,64,64)
g['mid']=[CH(hb(bf[8+i]))for i in range(4)]+[CH(np.vstack([bm[a],bm[b]])) for a,b in[(0,1),(2,3),(4,5)]+[(7+k,6) for k in range(5)]]      # fleur : 4 images de l'eclosion, 3 de l'epanouissement, 5 ouverte
g['en']=EN0+[E24(f) for f in bf]
g=ST[1]; RGB[:]=g['pn']; g['boss']=[CH(f) for f in B('ST01.BMT')]; g['en']=EN0+[E24(f) for f in B('ST01.BFT')]      # Kurumi, mini-boss et boss : 4 images de face, 2 et 2 de cote, bras, cercle, 4 de l'attaque finale
g=ST[2]; RGB[:]=g['pn']; bb=list(B('ST02.BB2')); g['boss']=[CH(f) for f in bb[:8]]; g['mid']=[CH(f) for f in B('ST02.BMT')]; g['en']=EN0+[E24(f) for f in B('ST02.BFT')]      # Elly : 8 images, de la faux en main a la main vide
g['extra']=[L[2][0][t] for f in B('ST02.BB1') for t in spr_tiles(E24(f))]+[L[2][0][t] for f in bb[8:10] for a,b in((12,44),(44,52)) for t in spr_tiles(CH(f)[16:48,a:b])]      # dalles du lac (6 images), puis la faux (2 images de 40x32 ; les 2 autres en miroir)
# --- niveau 4
g=ST[3]; RGB[:]=g['pn']; g['boss']=[CH(f) for n in('ST03B21.BBT','ST03.BBT') for f in B(n)]; g['mid']=[CH(f) for f in B('ST03.BMT')]      # Marisa : 8 images, puis Reimu : 12
bf=B('ST03.BFT'); g['en']=EN0[:8]+[E24(f) for i in(range(16,28),range(6,10),(6,7),range(10,16)) for f in[bf[i_] for i_ in i]]      # 0-7 mort, 8-19 fille au chapeau, 20-25 fleurs, 26-31 panneau et scies ; les 6 disques, dans "extra", remplacent les fleurs au milieu du niveau, voir en4()
g['extra']=[L[2][0][t] for n,k in(('ST03.BFT',6),('ST03B22.BBT',4),('ST03B.BBT',8)) for f in list(B(n))[:k] for t in spr_tiles(E24(f))]      # 6 disques, 4 satellites de Marisa, 4 orbes bleus et 4 jaunes de Reimu
g['faces']=[face(q) for q in cdg('KAO3.CD2')]; NF3=len(g['faces']); g['faces']+=[face(q) for q in cdg('KAO2.CD2')]
def fond4(n,c0):                   # image de 256x256 a (64,56) du terrain, sur fond de couleur 1 ; c0 : valeur moyenne de la couleur 0, qui palpite
    full=np.full((368,384),1); full[56:312,64:320]=np.maximum(cdg(n)[0],0); RGB[0]=c0; bs=scale(np.pad(full,((0,16),(0,0)),constant_values=1),224,224,trans=False); RGB[0]=g['pn'][0]; bt={}; bl=[]; bm=np.zeros((32,32),int)
    for ty in range(28):
        for tx in range(28):
            q=bgidx(bs[ty*8:ty*8+8,tx*8:tx*8+8]).astype(np.uint8); k=q.tobytes()
            if k not in bt: bt[k]=len(bl); bl.append(q)
            bm[ty,tx]=bt[k]+1
    return bl+[bgidx(np.full((8,8),15)).astype(np.uint8)],bm,bs      # derniere tuile : blanche, pour la transition
g['bl'],g['bmap'],g['bs']=fond4('ST03BK.CDG',(152,0,224)); BK2=fond4('ST03BK2.CDG',(0,0,115))      # contre Reimu ; contre Marisa
# --- niveau 5 : Yuuka endormie (image d'entree 48x48, puis 4 images de 72x72 recadrees : seules des poussieres jaunes depassent), etoiles bleues, disque blanc, lasers epais
def moities(q): return [np.hstack([q[i],q[i+1]]) for i in range(0,len(q),2)]
def CG(f,y): return net(f,72,72)[y:y+64,4:68]
def rangs(im): return [L[0][0][im[y:y+8,x:x+8]] for x in range(0,im.shape[1],8) for y in range(0,im.shape[0],8)]
g=ST[4]; RGB[:]=g['pn']; g['boss']=[CH(f) for f in B('ST04.BB1')]+[CG(f,8) for f in moities(list(B('ST04.BB2')))]; g['en']=EN0+[E24(f) for f in B('ST04.BFT')]
et=np.pad((cdg('ST04.CDG')[0]>0).astype(int),((1,1),(0,0)))[:82]; q=np.zeros((48,56),int)
for y in range(48):
    for x in range(56): q[y,x]=8*(et[min(81,int((y+.5)*12/7)),int((x+.5)*12/7)]>0)
q=np.maximum(q,q[:,::-1]); T_ETOILE=len(g['tl']); g['tl']+=[t for a,b in((0,32),(32,48)) for t in rangs(np.pad(q[a:b,:28],((0,0),(4,0))))]; g['alt']=g['tl']      # demi-etoile de 32x48, l'autre en miroir
x,y=grid(24,24); rayon=np.hypot(x,y); g['extra']=[L[2][0][t] for t in spr_tiles(np.where(rayon<9.3,15,0))]      # Yuuka pendant ses vols
def lot(images):                    # images de n colonnes en tuiles : 0 vide, 1 pleine, puis les bords, propres a chaque taille
    T=[]; M=[]; H=[]
    for im,plein in images:
        d={}; m=[]; t0=len(T)
        for r in range(0,im.shape[0],8):
            for c in range(0,im.shape[1],8):
                t=im[r:r+8,c:c+8]; k=t.astype(np.uint8).tobytes()
                if not t.any(): m.append(0); continue
                if (t==plein).all(): m.append(1); continue
                if k not in d: d[k]=len(d)+2; T.append(t)
                m.append(d[k])
        H+=[t0,len(d),len(M)]; M+=m
    return T,M,H
def calotte(R):                     # moitie droite d'un laser epais de rayon R : demi-cercle, puis une rangee de la bande ; bord bleu en deux tons
    n=max(1,-(-R//8)); y,x=np.mgrid[0:8*(n+1),0:8*n]; r=np.where(y<R,np.hypot(x+.5,y+.5-R),x+.5); e=min(R/4,9.33)
    return np.where(r>=max(R,1),0,15 if not R else np.where(r>=R-e/2,8,np.where(r>=R-e,9,15))),15      # R = 0 : le trait d'annonce
def disque(R): n=-(-R//8); y,x=np.mgrid[0:8*n,0:8*n]; return np.where(np.hypot(x+.5,y+.5)<R,15,0),15
LT,LMP,LH=lot([calotte(R) for R in range(0,107,2)]); DT,DMP,DH=lot([disque(R) for R in range(1,77)])
print('lasers epais :',len(LT),'tuiles, au plus',max(LH[1::3]),'; disques :',len(DT),'au plus',max(DH[1::3]))
# --- niveau 6 : Yuuka et son ombrelle (27 images), damier qui defile, 56 formes mobiles
g=ST[5]; RGB[:]=g['pn']
g['boss']=[CG(f,6) for k in range(1,8) for f in moities(list(B('ST05.BB%d'%k)))]; g['en']=EN0+[E24(f) for f in B('ST05.BFT')]
b9=list(B('ST05.BB9')); g['extra']=[L[2][0][t] for f in b9[:3]+b9[4:] for t in spr_tiles(E24(f))]      # boule blanche (3 tailles), croix chercheuses (4 images)
DAM=[]; di={}; dl=[]                # 12 x 14 carres sur 224 x 256 pixels : le plan boucle, il suffit de le faire defiler
yy,xx=np.mgrid[0:256,0:224]; dam=((xx*12//224+yy*14//256)&1)
for r in range(32):
    for c in range(28):
        t=bgidx(dam[r*8:r*8+8,c*8:c*8+8]); k=t.astype(np.uint8).tobytes()
        if not t.any(): DAM.append(0); continue
        if k not in di: di[k]=len(dl); dl.append(t)
        DAM.append(1+di[k])
T_DAMIER=len(g['tl']); g['tl']+=dl; g['alt']=g['tl']; print('damier :',len(dl),'tuiles')
FORMES=[]; FMAP=[]                  # une forme de 8x8 a toutes les positions possibles : 225 tuiles, chargees quand la forme change
PETIT=['...XX... ...XX... XXXXXXXX .XXXXXX. ..XXXX.. .XXXXXX. .XX..XX. X......X','.XX..XX. X..XX..X X.X..X.X .X....X. .X....X. X.X..X.X X..XX..X .XX..XX.','...XX... ..X..X.. .X.XX.X. XXXXXXXX XXXXXXXX .X.XX.X. ..X..X.. ...XX...','..XXXX.. .X....X. X..XX..X X.XXXX.X X.XXXX.X X..XX..X .X....X. ..XXXX..']      # les quatre premieres, redessinees : la reduction les rendait illisibles
for f in range(92,98):
    im=np.where((art(PETIT[f-92]) if f<96 else net(np.where(mk[f]>0,15,0),8,8,cov=.4))>0,9 if f>=96 else 8,0); T=[]; M=[]
    for sy in range(8):
        for sx in range(8):
            c=np.zeros((16,16),int); c[sy:sy+8,sx:sx+8]=im
            for a,b in((0,0),(0,8),(8,0),(8,8)):
                if (a and not sy) or (b and not sx): M.append(0)
                else: T.append(bgidx(c[a:a+8,b:b+8])); M.append(len(T))
    FORMES+=T; FMAP=M
PLUS5=[('u32','cap_tiles',[w for t in LT for w in words(L[0][0][t])],'0x%08X',8),('u8','cap_map',LMP,'%d',32),('u16','cap_head',LH,'%d',18),('u32','disc_tiles',[w for t in DT for w in words(t)],'0x%08X',8),('u8','disc_map',DMP,'%d',32),('u16','disc_head',DH,'%d',18),('u8','chk_map',DAM,'%d',28),('u32','shape_tiles',[w for t in FORMES for w in words(t)],'0x%08X',8),('u8','shape_map',FMAP,'%d',16)]
# --- Extra
g=ST[6]; RGB[:]=g['pn']; bx=list(B('ST06.BFT')); g['en']=EN0+[E24(f) for f in bx[:20]]; g['boss']=[np.zeros((64,64),int)]; g['pal0']=md(g['pn'][0])      # images 128 a 147 ; 148 a 151 (mini-boss) dans la place du boss
def decoupe(im,l): return [L[2][0][t] for x,y,w,h in l for t in spr_tiles(im[y:y+h,x:x+w])]
def fondx(bk,bb):                         # fond de combat : l'image en haut, noir dessous ; la couleur 0 reste celle du niveau
    full=np.ones((384,384),int); q=np.maximum(cdg(bk)[0],0); full[:q.shape[0]]=q; bs=scale(full,224,224,trans=False); bt={}; bl=[]; bmap=np.zeros((32,32),int)
    for ty in range(28):
        for tx in range(28):
            q=bgidx(bs[ty*8:ty*8+8,tx*8:tx*8+8]).astype(np.uint8); k=q.tobytes()
            if not q.any(): continue
            if k not in bt: bt[k]=len(bl); bl.append(q)
            bmap[ty,tx]=bt[k]+1
    b=np.unpackbits(np.frombuffer(rd(bb),np.uint8)[:2048].reshape(16,32,4),axis=2)[:,:23,:24]
    return bl,bmap,[sum(int(b[k,min(22,y*23//28),x*24//28])<<(31-x) for x in range(28)) for k in range(16) for y in range(28)],bs
g['bl'],g['bmap'],g['msk'],g['bs']=fondx('ST06BK.CDG','ST06.BB'); bk2=fondx('ST06BK2.CDG','ST06B.BB')
MUG=[(0,0,32,32),(32,0,16,32),(0,32,32,32),(32,32,16,32),(0,64,32,8),(32,64,16,8)]; GEN=[(0,0,32,32),(32,0,32,32),(0,32,32,32),(32,32,32,32),(0,64,32,8),(32,64,32,8)]; OND=[(x,y,32,8) for y in range(0,72,8) for x in(0,32)]      # memes tables dans bossx.h ; OND : bandes de 8 lignes, pour l'ondulation
q=list(B('ST06.BB2')); gen=[net(np.hstack(q[k:k+2]),72,72)[:,6:70] for k in range(0,8,2)]; q=list(B('ST06.BB3')); bar=net(np.hstack(q),72,72)
def rayon(i):                             # moitie gauche du gros laser au rayon n° i : arrondi de 40 lignes, puis 32 lignes de fut
    r=min(6*i,64); y,x=np.mgrid[0:72,0:40]; R=r*7/12; e=min(r//4,16)*7/12; d=np.where(y<R,np.hypot(39.5-x,R-.5-y),39.5-x); return np.where(d<=R-e,15,np.where(d<=R-e/2,9,np.where(d<=R,8,0)))
trait=[np.where(np.arange(8)[None]==k,c,0).repeat(8,0) for c in(15,9) for k in range(4)]
X=[('X_MID',[L[2][0][t] for f in bx[20:24] for t in spr_tiles(E24(f))]),('X_MUG',[t for f in B('ST06.BB1') for t in decoupe(net(f,72,48),MUG)]),('X_GEN',[t for f in gen for t in decoupe(f,GEN)]),('X_OND',[t for f in gen for t in decoupe(f,OND)]),
   ('X_BAR',decoupe(bar,[(x,y,24,24) for y in(0,24,48) for x in(0,24,48)])),('X_LAS',[t for i in range(1,12) for t in decoupe(rayon(i),[(0,0,32,32),(32,0,8,32),(0,32,32,8),(32,32,8,8),(0,40,32,32),(32,40,8,32)])]),('X_TRAIT',[L[0][0][t] for t in trait]),('X_BK2',bk2[0])]
g['extra']=[]; hx='// GENERE par gen/th04.py\n'
for k,v in X: hx+=f'#define {k} {len(g["extra"])}\n'; g['extra']+=v
open(ROOT+'/src/bossx_data.h','w').write(hx+f'#define N_BK2 {len(bk2[0])}\n'); print('Extra :',{k:len(v) for k,v in X},'tuiles'); assert len(bk2[0])<=404
g['plus']=lambda:[('u16','bk2_map',[BB+v-1 if v else 0 for v in bk2[1].flatten().tolist()],'0x%04X',16),('u32','bk2_wipe',bk2[2],'0x%08X',8)]
g['faces']=[face(q) for n in(6,7,8) for q in cdg('BSS%d.CD2'%n)]
RGB[:]=P98; BOOMS=[CH(np.kron(f,np.ones((2,2),int))) for f in m32[:8]]; BOOM3=[center(net(f,56,56),64,64) for f in m32[:8]]      # grande explosion, commune
# rayons de Kurumi : morceaux de 32 pixels, inclines de 8 a 24 (sur 256), le reste en miroir ; couleur 9
RAYS=[]
for q in range(8,25):
    im=np.zeros((24,32),int)
    for x in range(32): im[int(x*np.tan(q*np.pi/128)),x]=9
    RAYS+=[L[2][0][t] for t in spr_tiles(im)]
T_STAGE=BASE+common; BB=T_STAGE+max(len(g['tl']) for g in ST); total=max(BB+max([len(g['bl']) for g in ST]+[len(BK2[0])]),T_STAGE+464)          # 464 : illustration des bombes, chargee par-dessus les decors
print(f'communes {T_STAGE}/1424, decors',[len(g['tl']) for g in ST],'fonds de boss',[len(g['bl']) for g in ST],'dynamique a',total)
# ---------- interface (zone libre de la memoire video) : valeurs a deux chiffres 3x5, barres, symboles
D35=['111101101101111','010110010010111','111001111100111','111001111001111','101101111001001','111100111001111','111100111101111','111001001001001','111101111101111','111101111001111']
def pair(a,b):
    g=np.zeros((8,8),int)
    for d,x in((a,0),(b,4)):
        if d is None: continue
        for i,c in enumerate(D35[d]):
            if c=='1': g[1+i//3,x+i%3]=10
    q=np.pad(g>0,1); near=q[:-2,1:-1]|q[2:,1:-1]|q[1:-1,:-2]|q[1:-1,2:]; return np.where(g>0,g,np.where(near,1,0))
pic=lambda s:np.array([[int(c,16) for c in l] for l in s.split()])
ui=[pair(n//10,n%10) for n in range(100)]+[pair(None,n) for n in range(10)]+[np.full((8,8),1)]*30+[pic('11FFFF11 1FFFFF51 FFF5FF55 FFFFF555 FFF55555 FF55F555 1F555551 11555511'),pic('11199111 11999911 99FFFF99 19F77F91 19F77F91 99FFFF99 11999911 11199111')]
# ---------- ecriture
def arr(t_,n,v,f,per=16): return f'const {t_} {n}[{len(v)}] = {{\n'+''.join('  '+','.join(f%q for q in v[i:i+per])+',\n' for i in range(0,len(v),per))+'};\n'
tw=lambda T:[w for t in T for w in words(t)]
sin=[int(round(256*np.sin(2*np.pi*i/256))) for i in range(320)]
# lasers pleins : troncons de 24 pixels, un quart de tour, epaisseur 5 (bord 13, coeur 15) puis trait fin, memes calculs que beam() dans main.c
SN=lambda a:int(round(256*np.sin(a*np.pi/128))); BT=[]; BO=[]
for W5,q in[(w,q) for w in(5,1) for q in range(65)]:
    c,s=SN(q+64),SN(q); st=q>=32; big,sm=(s,c) if st else (c,s); k=(sm<<8)//big; e=((W5<<8)+(big>>1))//big; n=(((24*k)>>8)+e+7)>>3; im=np.zeros((24,n*8),int); rim=0 if e<3 else 1 if e<7 else 2
    for y in range(24): x=(y*k)>>8; im[y,x:x+e]=15; im[y,x:x+rim]=13; im[y,x+e-rim:x+e]=13 if rim else 15
    BO.append(len(BT)); BT+=spr_tiles(im if st else im.T)
print('lasers :',len(BT)*32,'octets')
# palette 3 : toute blanche, un sprite dessine avec elle devient une silhouette (super_put_1plane) ; 13 et 14 : couleur 14 du niveau pour les boules 60 a 62 (niveaux 4, 6 et Extra)
pal3=lambda i,pn:[0xEEE]*13+[md(pn[14]) if i in(3,5,6) else 0xEEE,md(pn[14]) if i in(3,5) else 0xEEE,0xEEE]
G=[('u32','ui_tiles',tw(ui),'0x%08X',8),('u32','beam_tiles',tw(BT),'0x%08X',8),('u16','beam_off',BO,'%d',16),('u32','gfx_tiles',tw(tiles),'0x%08X',8),('u32','player_tiles',tw([L[1][0][t] for f in plr for t in spr_tiles(f)]),'0x%08X',8),
 ('u32','face_tiles',tw([t for k in kao for f in (k+[k[-1]]*NF)[:NF] for t in face_tiles(f,1)]),'0x%08X',8),
 ('u32','chr_tiles',tw([L[1][0][t] for c in CHR for f in c for t in spr_tiles(f)]),'0x%08X',8),('u32','beam_mari',tw([L[1][0][t] for f in BEAMS for t in spr_tiles(f)]),'0x%08X',8),('u32','hit_tiles',tw([L[1][0][f] for c in HIT for f in c]),'0x%08X',8),('u32','dir_tiles',tw([L[2][0][f] for q in DIR for f in q]),'0x%08X',8),('u16','dir_tab',dtab[:512]+[0]*64+dtab[512:],'0x%04X',16),('u32','dirk_tiles',tw([L[2][0][f] for q in KT for f in q]),'0x%08X',8),('u16','dirk_map',KM,'0x%04X',16),('u16','las_map',LM,'0x%04X',16),('u32','fix_tiles',tw(FT),'0x%08X',8),('u16','fix_map',FM,'0x%04X',16),
 ('u16','bullet_tab',table,'0x%04X',12),('s16','sin_tab',sin,'%d',16),('u32','boom_spr',tw([t for f in BOOMS for t in quad(f,2)]),'0x%08X',8),('u32','boom_spr3',tw([t for f in BOOM3 for t in quad(f,2)]),'0x%08X',8),('u32','ray_tiles',tw(RAYS),'0x%08X',8),
 ('u16','pal_all',[v for i,g in enumerate(ST) for v in [md(g['pn'][c]) for l,o in L[:3] for c in o]+pal3(i,g['pn'])],'0x%04X',16)]
for i,g in enumerate(ST):
    n=i+1; X8='0x%08X'; X4='0x%04X'
    G+=[('u32','bg_tiles%d'%n,tw(g['tl']),X8,8),('u32','boss_tiles%d'%n,tw(g['bl']),X8,8),('u32','boss_spr%d'%n,tw([t for f in g['boss'] for t in quad(f,2)]),X8,8),('u32','boss_face%d'%n,tw([t for f in g['faces'] for t in face_tiles(f,2)]),X8,8),
        ('u16','bg_rows%d'%n,[v for r in g['rows'] for v in r],X4,16),('u16','boss_map%d'%n,[BB+v-1 if v else 0 for v in g['bmap'].flatten().tolist()],X4,16),('u8','bg_sections%d'%n,g['sec'],'%d',20),('u8','bg_speeds%d'%n,g['spd'],'%d',21),('u8','en_code%d'%n,g['code'],'0x%02X',16),('u16','en_script%d'%n,g['off'],'%d',16),('u16','bg_patch%d'%n,g['patch'],X4,8),('u32','bg_alt%d'%n,tw(g['alt']),X8,8),('u32','bg_wipe%d'%n,g['msk'],X8,8)]
    if 'plus' in g: G+=g['plus']()
    if 'mid' in g: G+=[('u32','mid_spr%d'%n,tw([t for f in g['mid'] for t in quad(f,2)]),X8,8)]
    if 'extra' in g: G+=[('u32','extra_tiles%d'%n,tw(g['extra']),X8,8)]
    if 'en' in g: G+=[('u32','enemy_tiles%d'%n,tw([L[2][0][t] for f in g['en'] for t in spr_tiles(f)]),X8,8)]
G+=[('u32','boss_tiles4m',tw(BK2[0]),'0x%08X',8),('u16','boss_map4m',[BB+v-1 if v else 0 for v in BK2[1].flatten().tolist()],'0x%04X',16)]      # niveau 4 contre Marisa
G+=PLUS5      # niveaux 5 et 6
G+=[('u16','tapis_rows',ST[3]['tapis'],'0x%04X',16)]
# cercles fins (circles_add_*) : un quart de trait par rayon, centre au coin d'une case, les trois autres en miroir ; couleur 7 : bleu pale en palette 1, blanc en palette 3
AT=[]; AC=[]; AO=[0]; gy,gx=np.mgrid[0:80,0:80]+.5
for k in range(17):
    R=(4+8*k)*7/12; q=np.where(np.abs(np.hypot(gx,gy)-R)<=.58,7,0)
    for y in range(0,80,8):
        for x in range(0,80,8):
            t=q[y:y+8,x:x+8]
            if t.any(): AT.append(t); AC+=[x//8,y//8]
    AO.append(len(AT))
print('cercles :',len(AT),'tuiles,',max(b-a for a,b in zip(AO,AO[1:])),'au plus'); assert max(b-a for a,b in zip(AO,AO[1:]))<=20
x2=np.zeros((10,10),int)
for y,r in enumerate(['0000111','1010001','0100111','1010100','0000111']):
    for x,c in enumerate(r):
        if c=='1': x2[2+y,1+x]=10
v=x2>0; b=np.zeros_like(v); b[1:]|=v[:-1]; b[:-1]|=v[1:]; b[:,1:]|=v[:,:-1]; b[:,:-1]|=v[:,1:]; x2=np.where(v,10,np.where(b,1,0))[1:9,1:9]
G+=[('u32','arc_tiles',tw(AT),'0x%08X',8),('u8','arc_cell',AC,'%d',32),('u16','arc_off',AO,'%d',18),('u32','x2_tile',words(x2),'0x%08X',8)]
with open(ROOT+'/src/gfx_data.c','w') as f:
    f.write('// GENERE par gen/th04.py - ne pas editer\n#include "gfx_data.h"\n')
    for g in G: f.write(arr(*g))
    for n,g in enumerate(ST,1):
        f.write('static const Wave waves%d[] = {\n'%n+''.join('  {%d,%d,%d,%d,%d,%d},\n'%(w[0],w[2],w[3],w[1],w[4],w[5]) for w in g['wv'])+'  {0xFFFF,0,0,0,0,0}\n};\n')
    f.write('const StageData stages[%d] = {\n'%len(ST))
    for n,g in enumerate(ST,1): f.write(f"  {{bg_tiles{n}, boss_tiles{n}, boss_spr{n}, boss_face{n}, {'mid_spr%d'%n if 'mid' in g else '0'}, {'enemy_tiles%d'%n if 'en' in g else 'gfx_tiles + %d'%((dict((q[0],q[1]) for q in defs)['ENEMY']-BASE)*8)}, bg_rows{n}, boss_map{n}, bg_sections{n}, bg_speeds{n}, en_code{n}, en_script{n}, waves{n}, {len(g['tl'])}, {len(g['bl'])}, {len(g['en'])*9 if 'en' in g else len(en)*9}, {len(g['sec'])}, {'extra_tiles%d'%n if 'extra' in g else '0'}, {len(g.get('extra',[]))}, 0x{g['pal0']:04X}, bg_patch{n}, bg_alt{n}, bg_wipe{n}}},\n")
    f.write('};\n')
with open(ROOT+'/src/gfx_data.h','w') as f:
    f.write('// GENERE par gen/th04.py\n#pragma once\n#include <genesis.h>\ntypedef struct { u16 frame; s16 x, y; u8 script, item, sub; } Wave;\ntypedef struct { u8 side, face; const char* s; } Page;\n')
    f.write('typedef struct { const u32 *bg, *bossBg, *bossSpr, *bossFace, *midSpr, *enemy; const u16 *rows, *bossMap; const u8 *sections, *speeds, *code; const u16* script; const Wave* waves; u16 nBg, nBossBg, nEnemy, nSec; const u32* extra; u16 nExtra, pal0; const u16* patch; const u32 *alt, *wipe; } StageData;\n')
    f.write(f'#define N_UI {len(ui)}\n#define T_UI 1856\n#define T_NUM T_UI\n#define T_BAR (T_UI + 110)\n#define T_ICON (T_UI + 140)\n'); f.write(f'#define GFX_NUM_TILES {len(tiles)}\n#define T_STAGE {T_STAGE}\n#define T_BOSSBG {BB}\n#define PULSE_SLOT {L[0][0][5]}\n#define EDGE1 {L[0][0][9]}\n#define EDGE2 {L[0][0][2]}\n#define EDGE1_HIT 0x{md(P98[14]):04X}\n#define EDGE2_HIT 0x{md(P98[15]):04X}\n#define N_STAGES {len(ST)}\n#define NFACE3 {NF3}\n#define T_ETOILE {T_STAGE+T_ETOILE}\n#define T_DAMIER {T_STAGE+T_DAMIER}\n#define T_DYN {total}\n#define NFACE {NF}\n#define T_SLOT {total+12+64}\n#define NSLOT {min(3,(1424-total-76)//75)}\n')
    for n,b,c in defs: f.write(f'#define T_{n} {b}\n')
    for g in G: f.write(f'extern const {g[0]} {g[1]}[{len(g[2])}];\n')
    f.write('extern const StageData stages[];\n')
print('total VRAM',total+76,'places de boulettes orientees',(1424-total-76)//75); assert total+76<=1280 and total+76+75<=1424
# ---------- apercu
def rgbim(im): c=P98[im].copy(); return c
sheet=np.zeros((2600,560,3),np.uint8); sheet[:]=(70,40,90); cx=[0,0,0]
def blit(im):
    h,w=im.shape
    if cx[0]+w>560: cx[0]=0; cx[1]+=cx[2]+2; cx[2]=0
    r=sheet[cx[1]:cx[1]+h,cx[0]:cx[0]+w]; k=im>0; r[k]=rgbim(im)[k]; cx[0]+=w+2; cx[2]=max(cx[2],h)
for n,(fr,p) in prev.items():
    for f in fr: blit(f)
for f in plr+[q for k in kao for q in k]+[q for g in ST for q in g['boss']+g.get('mid',[])+g['en']+g['faces']]: blit(f)
yy=cx[1]+cx[2]+4; full=np.zeros((yy+560,max(560,280*len(ST)),3),np.uint8); full[:yy,:560]=sheet[:yy]
for i,g in enumerate(ST):
    for j,(q,r) in enumerate([(q,r) for q in range(min(8,len(g['m'])))[::-1] for r in range(5)]):
        for c in range(24): full[yy+j*8:yy+j*8+8,i*280+c*8:i*280+c*8+8]=rgbim(g['small'][cel(g['m'][q,r,c])])
    full[yy+330:yy+330+len(g['bs']),i*280:i*280+224]=rgbim(g['bs'])
Image.fromarray(full).resize((2*full.shape[1],2*len(full)),0).save(ROOT+'/gen/preview.png')
