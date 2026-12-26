"""Logo ZUN Soft, titre glissant, ecran-titre, libelles du menu, choix du personnage et du tir, salle de musique (OP.EXE de TH04) -> src/menu_titre_data.*  ; python menu_titre.py [apercu.png]"""
from menu_commun import *
from PIL import ImageDraw,ImageFont
vue=[]
# ---------- ZUN Soft
im,p=pi(rd('ZUN00.PI','D1')); z=Bank(); qi,qa,qp=quant(lisse(INV(reduce(LIN(p)[im],224,320))),1,fixed=[(0,0,0)]); zmap=amap(z,qi,qa); zpal=[PAL(qp[0])]; vue.append(rendu(qi,qa,qp))
fire=[]
for names in(('ZUN02','ZUN04'),('ZUN01','ZUN03')):
    c=[]
    for n,(h,w,sz) in zip(names,((9,8,16),(18,16,24))):
        f,fp,_=bfnt(rd(n+'.BFT','D1'))
        for q in f:
            cov=reduce((q>0).astype(float)[...,None],h,w)[...,0]; col=INV(reduce(LIN(fp)[q]*(q>0)[...,None],h,w)/np.maximum(cov,.01)[...,None]); o=np.zeros((sz,sz,3)); m=np.zeros((sz,sz),bool); y0,x0=(sz-h)//2,(sz-w)//2; o[y0:y0+h,x0:x0+w]=col; m[y0:y0+h,x0:x0+w]=cov>.4; c.append((o,m,sz))
    big=np.zeros((24,24*len(c),3)); bm=np.zeros(big.shape[:2],bool)
    for i,(o,m,sz) in enumerate(c): big[:sz,i*24:i*24+sz]=o; bm[:sz,i*24:i*24+sz]=m
    qi,_,qp=quant(big,1,mask=bm); zpal.append(PAL(qp[0])); fire+=[qi[y:y+8,i*24+x:i*24+x+8] for i,(o,m,sz) in enumerate(c) for x in range(0,sz,8) for y in range(0,sz,8)]; print('etincelles',len(c),[q[2] for q in c])
# ---------- titre glissant : OP5B a OP0B, bande de 108 lignes a y=38, sur fond blanc ; rangees 2 a 10
R=[]
for k in range(5,-1,-1):
    im,p=pi(rd('OP%dB.PI'%k,'D1')); c=np.full((400,640,3),1.); c[38:146]=LIN(p)[im]; R.append(INV(reduce(c,224,320))[16:88])
x=np.concatenate(R); qi,qa,qp=quant(x,2,fixed=[(255,255,255)]); gb=Bank(); gmap=amap(gb,qi,qa); gpal=[PAL(q) for q in qp]; vue.append(rendu(qi,qa,qp)); nmax=max(len({t&0x1FFF for t in gmap[i*360:i*360+360]}) for i in range(6)); print('titre glissant',len(gb.t),'tuiles, au plus',nmax)
# ---------- ecran-titre : trois palettes (image japonaise : sans la mention du patch)
x,im,p=ecran('OP1.PI','JP/D1'); P1=np.array(p,float); print('OP1',[tuple(int(v) for v in c) for c in p])
w=np.ones((224,320)); qi,qa,qp=quant(grain(x,5),3,seed=3); ti=Bank(); tmap=amap(ti,qi,qa); tpal=[PAL(q) for q in qp]; vue.append(rendu(qi,qa,qp)); print('titre',len(ti.t),'tuiles',len({c for q in tpal for c in q}),'couleurs')
# ---------- libelles : 48x16, police etroite dessinee au pixel (gen/police.py) : lisible a 320 x 224, au contraire des lettres de l'original reduites de moitie (methode de MDT5 v1.3.1)
# contour clair en 2, lettre en 4 (normal) ; +3 choisi, +6 verrouille (label() de menu_titre.h) ; curseur en 11-14
import police,re
fond=x[125:215,112:160].mean((0,1)); BLANC=(255,255,255); etat=lambda c:[md(BLANC),md((np.array(c,float)+255)/2),md(c)]
mpal=[0,0]+etat(P1[1])+etat(P1[8])+etat((182,109,146))+[0]*4+[0x0EEE]; lab=[]
def ligne(t):
    o=np.zeros((8,sum(police.glyphe(c)[0]+1 for c in t)-1),bool); x_=0
    for c in t:
        w_,g=police.glyphe(c)
        for i in range(w_): o[:,x_+i]=[v>>(7-i)&1 for v in g]
        x_+=w_+1
    return o
def bord(m): q=np.pad(m,1); return np.any([q[1+a:1+a+m.shape[0],1+b:1+b+m.shape[1]] for a in(-1,0,1) for b in(-1,0,1)],0)
G12={chr(int(m[1])):[(10-int(m[5])-int(m[3])+i,int(l[:2],16)>>max(int(m[4]),0)) for i,l in enumerate(m[6].split())] for m in re.finditer(r'ENCODING (\d+)\n(?:.*\n){2}BBX (\d+) (\d+) (-?\d+) (-?\d+)\nBITMAP\n((?:[0-9A-F]+\n)*)ENDCHAR',open(ROOT+'/gen/fonts/k8x12.bdf').read())}
NOMS=['Start','Extra Start','HiScore','Music Room','Option','Quit','Rank','Player','Bomb','Music','S.E.','Easy','Normal','Hard','Lunatic','FM(26)','FM(86)','MIDI','off','Beep','FM','Reset','TurboMode','Slow Mode','']+list('0123456789')      # ordre de SFT2.CD2 puis SFT1.CD2
nl=len(NOMS); assert nl==len(cdg('SFT2.CD2')+cdg('SFT1.CD2')),nl
for t in NOMS+['Stage','Language','English','Fran\u00e7ais','Espa\u00f1ol','Portugu\u00eas','\u65e5\u672c\u8a9e']:       # les derniers sont absents de l'original
    m=np.zeros((16,48),bool)
    if t and ord(t[0])>255:
        for i,c in enumerate(t):
            for r_,v in G12[c]: m[2+r_,12+i*8:20+i*8]=[v>>(7-b_)&1 for b_ in range(8)]
    elif t: o=ligne(t); o=np.delete(o,sum(police.glyphe(c)[0]+1 for c in t[:t.index(' ')]),1) if o.shape[1]>46 and ' ' in t else o; assert o.shape[1]<=46,(t,o.shape); x0=(48-o.shape[1])//2; m[4:12,x0:x0+o.shape[1]]=o
    q=np.where(m,4,np.where(bord(m),2,0)); lab+=[q[y:y+8,x_:x_+8] for x_ in range(0,48,8) for y in(0,8)]
cur=np.zeros((16,32,3)); cm=np.zeros((16,32),bool); C=cdg('CAR.CD2'); print('libelles',nl,'curseurs',len(C),C[0][0].shape)
for i,(a,c) in enumerate((C[0],C[1])): cov=reduce(a.astype(float)[...,None],9,16)[...,0]; cur[3:12,i*16:i*16+16]=INV(reduce(LIN(p)[c]*a[...,None],9,16)/np.maximum(cov,.01)[...,None]); cm[3:12,i*16:i*16+16]=cov>.3
ci,_,cp=quant(cur,1,mask=cm,n=4); ci=np.where(ci>0,ci+10,0); mpal[11:15]=PAL(cp[0])[1:5]; ctiles=[ci[y:y+8,x_:x_+8] for i in(0,16) for x_ in(i,i+8) for y in(0,8)]
LP=np.array([fond]+[[((c>>s&14)*18.2) for s in(0,4,8)] for c in mpal[1:]]); O=np.zeros((16*12,48*8,3),np.uint8)+fond.astype(np.uint8)
for i in range(len(lab)//12):
    for k in range(12): O[i//8*16+(k&1)*8:i//8*16+(k&1)*8+8,i%8*48+(k>>1)*8:i%8*48+(k>>1)*8+8]=LP[lab[i*12+k]]
vue.append(O)
# ---------- choix : portraits 128x136 (une palette chacun) et fond SLB1 avec ses boites arrondies et leurs ombres
im,p=pi(rd('SLB1.PI','D1')); print('SLB1',[tuple(int(v) for v in c) for c in p]); base=INV(reduce(LIN(p)[im],224,320)); base=lisse(base,60,3)
port=[];ppal=[]
for a,c in cdg('SL.CD2'):
    y=lisse(INV(reduce(LIN(p)[c],136,128)),40,2); qi,_,qp=quant(grain(y,6),1); L_=[tuple(int(v) for v in c_) for c_ in qp[0]]; j=min(range(1,len(L_)),key=lambda n_:sum(L_[n_]))
    if len(L_)>14 and j!=14: L_[14],L_[j]=L_[j],L_[14]; qp=[L_]; t_=qi.copy(); qi[t_==14]=j; qi[t_==j]=14; print('couleur 14 du portrait',L_[14])      # la couleur 14 des sprites n'est jamais assombrie par le mode ombre : on y met la plus sombre
    ppal.append(PAL(qp[0])); vue.append(rendu(qi,np.zeros((17,16),int),qp))
    port+=[qi[y_:y_+8,x_:x_+8] for ry in(0,32,64,96) for rx in range(0,128,32) for x_ in range(rx,rx+32,8) for y_ in range(ry,ry+32,8)]+[qi[128:136,x_:x_+8] for x_ in range(0,128,8)]
def boite(im8,x0,y0,w,h,c,r=4):
    for y in range(h):
        for x_ in range(w):
            dx=max(r-.5-x_,x_-(w-r-.5),0); dy=max(r-.5-y,y-(h-r-.5),0)
            if dx*dx+dy*dy<=r*r: im8[y0+y,x0+x_]=c
def fondsel(boites,caches):
    u=base.copy()
    for d,c in((4,p[1]),(0,p[2])):
        for b in boites: boite(u,b[0]+d,b[1]+d,b[2],b[3],np.array(c,float))
    for x0,y0 in caches: u[y0:y0+136,x0:x0+128]=np.array(p[1],float)
    return u
BA=[(2,176,152,24),(162,176,152,24)]; BB=[(8,176,136,14),(156,176,156,14),(156,192,156,14)]; CA=[(24,32),(168,32)]; CB=[(92,24)]
ua,ub=fondsel(BA,CA),fondsel(BB,[]); ub[28:28+136,96:96+128]=np.array(p[1],float)       # image du tir a (92,24), ombre de 4 pixels a droite et en bas
qi,qa,qp=quant(np.concatenate([ua,ub]),1,fixed=[tuple(p[2]),tuple(p[1])],n=14); qp[0][15]=(255,182,255);      # texte non choisi : plus clair que p[3] de l'original, peu lisible sur les boites violettes
spal=PAL(qp[0]); sel=[]; vue.append(rendu(qi,qa,qp))
for k,(q,cache) in enumerate(((qi[:224],CA),(qi[224:],CB))):
    b=Bank(); b.add(np.full((8,8),2)); m=amap(b,q,np.zeros((28,40),int)); hid=np.zeros((28,40),bool)
    for x0,y0 in cache: hid[-(-y0//8):(y0+136)//8,-(-x0//8):(x0+128)//8]=True
    if k: b=Bank(); b.add(np.full((8,8),2)); m=[0 if hid[i//40,i%40] else b.add(q[i//40*8:i//40*8+8,i%40*8:i%40*8+8]) for i in range(1120)]
    m=[(0 if hid[i//40,i%40] else t|0x8000) for i,t in enumerate(m)]; sel.append((b.t,m)); print('fond du choix',len(b.t),'tuiles')
# ---------- salle de musique : l'image (plan A) et le ciel etoile qu'elle cache, visible dans les polygones (plan B, src/salle.h) ; dans l'original les polygones allument le bit 0 des couleurs
im,p=pi(rd('MUSIC.PI','D1')); demi=lambda m:reduce(m.astype(float)[...,None],200,320)[...,0]; assert not im[np.isin(im,(1,3,5,7,8,11,15))].size
def plan(a,vide):
    T=[vide]; cle={vide.tobytes():0}; m=[]
    for t in(a[y:y+8,x:x+8].copy() for y in range(0,224,8) for x in range(0,320,8)):
        if t.tobytes() not in cle: cle[t.tobytes()]=len(T); T.append(t)
        m.append(cle[t.tobytes()])
    return T,m
sky=np.ones((224,320),int); v=im.reshape(200,2,320,2); sky[12:212]=np.where((v==14).any((1,3)),4,np.where((v==12).any((1,3)),3,np.where((v==10).any((1,3)),2,1)))      # un point sur deux : la plus claire des quatre
A=np.zeros((224,320),int); c=demi(im==9); l=demi(im==13); q=np.where(c+l>.4,5,0); q[l>.25]=6; q[l>.6]=7; A[12:212]=q
SK,smap=plan(sky,np.ones((8,8),int)); SP,pmap=plan(A,np.zeros((8,8),int)); C=[p[0],p[1],p[11],p[13],p[15],p[9],(np.asarray(p[9],int)+p[13])//2,p[13]]; spal_=[md(c) for c in C]+[0]*8
print('salle de musique : ciel',len(SK),'tuiles, image',len(SP)); a=np.array(C,np.uint8); vue+=[a[A],a[np.where(A>0,A,sky)]]
# ---------- ecriture
D=[('u32','zun_tiles',tw(z.t),'0x%08X',8),('u16','zun_map',zmap,'0x%04X'),('u32','fire_tiles',tw(fire),'0x%08X',8),('u16','zun_pal',fl(zpal),'0x%04X'),
 ('u32','gl_tiles',tw(gb.t),'0x%08X',8),('u16','gl_map',gmap,'0x%04X'),('u16','gl_pal',fl(gpal),'0x%04X'),
 ('u32','ti_tiles',tw(ti.t),'0x%08X',8),('u16','ti_map',tmap,'0x%04X'),('u16','ti_pal',fl(tpal+[mpal]),'0x%04X'),('u32','menu_tiles',tw(lab),'0x%08X',8),('u32','cur_tiles',tw(ctiles),'0x%08X',8),
 ('u32','sel_tiles',tw(sel[0][0]),'0x%08X',8),('u16','sel_map',sel[0][1],'0x%04X'),('u32','selb_tiles',tw(sel[1][0]),'0x%08X',8),('u16','selb_map',sel[1][1],'0x%04X'),('u32','sel_pic',tw(port),'0x%08X',8),('u16','sel_pal',spal+fl(ppal),'0x%04X'),
 ('u32','sm_sky',tw(SK),'0x%08X',8),('u16','sm_skymap',[16+k for k in smap],'%d'),('u32','sm_pic',tw(SP),'0x%08X',8),('u16','sm_picmap',pmap,'%d'),('u16','sm_pal',spal_,'0x%04X'),('u16','sm_cols',[md(p[c]) for c in(3,5,7)],'0x%04X')]
ecrire('menu_titre',D,f'#define N_ZUN {len(z.t)}\n#define N_FIRE {len(fire)}\n#define N_GL {len(gb.t)}\n#define N_TITRE {len(ti.t)}\n#define N_SELA {len(sel[0][0])}\n#define N_SELB {len(sel[1][0])}\n#define N_SMSKY {len(SK)}\n#define N_SMPIC {len(SP)}\n#define N_LABELS {nl}\n')
if len(sys.argv)>1:
    W_=max(v.shape[1] for v in vue)*2+10; x0=y0=h=0; O=Image.new('RGB',(1320,3400),(60,60,60))
    for v in vue:
        if x0+v.shape[1]*2>1320: x0=0; y0+=h; h=0
        O.paste(Image.fromarray(v).resize((v.shape[1]*2,v.shape[0]*2),0),(x0,y0)); x0+=v.shape[1]*2+8; h=max(h,v.shape[0]*2+8)
    O.crop((0,0,1320,y0+h)).save(sys.argv[1])
