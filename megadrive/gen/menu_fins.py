"""Fins de TH04 (scripts _ED*.TXT, images ED*.PI a l'echelle 1:1), generique, bilan et images de felicitations -> src/menu_fins_data.* et gen/lang/menu_scripts.json (textes, mis en page par menu_textes.py)."""
from menu_commun import *
import re,unicodedata,json,pickle,subprocess,tempfile
from pmd import Song
S_=os.environ.get('APERCU'); W,H=40,22; tiles=[]; idx={}; pics=[]; pid={}
def tile(t):
    k=t.astype(np.uint8).tobytes()
    if k not in idx: idx[k]=len(tiles); tiles.append(t)
    return idx[k]
def quart(name,q,d): im,p=pi(rd(name.upper()+'.PI',d)); return (im[64:240,160:480] if q is None else im[(q>>1)*200:(q>>1)*200+176,(q&1)*320:(q&1)*320+320]),p
def picture(name,q):                 # q : quart 0-3, None = zone du fond situee sous l'image
    k=('white',None) if name=='ed00' else (name,q)
    if k not in pid:
        x,p=quart(name,q,'D1')
        if name=='ed00': x=np.full((176,320),15)
        pid[k]=len(pics); pics.append((x,p))
    return pid[k]
# ---------- scripts : gaiji -> symboles 1 goutte, 2 coeur, 3 etoile, 4 colere, 6 notes, 7 fantome, 8 feux follets
GL={9:'\x01',6:'\x02',19:'\x03',5:'\x04',3:'\x06',14:'\x07',4:'\x08',7:'!',8:'?',10:'!!',11:'?!'}; GJ={**GL,7:'\uff01',8:'\uff1f',10:'\uff01\uff01',11:'\uff01\uff1f'}
NAME=re.compile(r'\s*(Reimu|Marisa):'); MUS={'end1':0,'end2':1}
def script(f,jp):
    t=rd(f,'JP/D1' if jp else 'D1').decode('cp932'); t=re.sub('[\r\n\x20]','',t).replace('\uf8f0',' '); i=0; ops=[]; col=15; paras=[]; seg=''; new=True; pic=None
    def arg(d):
        nonlocal i
        m=re.match(r'\d+',t[i:])
        if not m: return d
        i+=m.end(); return int(m[0])
    def endseg():
        nonlocal seg
        u=seg; seg=''
        if not u.strip('\u3000 '): return
        if jp:
            s=u.rstrip('\u3000 '); s='\u3000'*8+'\uff0d'*22 if '\uff0d\uff0d\uff0d' in s else s
            while s:                      # 38 colonnes ; suite alignee sous le texte, jamais de ponctuation en tete de ligne
                n=38
                while n<len(s) and s[n] in '\u3001\u3002\uff01\uff1f\u30fb\u30fc\uff5e\uff09\x01\x02\x03\x04\x06\x07\x08\u3063\u3083\u3085\u3087\u3041\u3043\u3045\u3047\u3049': n-=1
                paras.append([col,s[:n],1]); s=s[n:]; s=s and '\u3000'*4+s
            return
        s=''.join(c if ord(c)<32 else '.' if c=='\u30fb' else unicodedata.normalize('NFKC',c) for c in u).replace('\u2190',''); s=re.sub(' +',' ',re.sub(' +([\x01-\x08])',r'\1',s)).strip(); assert all(ord(q)<127 for q in s),s
        b='---' in s or ' ENDING #' in s or 'Congratulations' in s or '1CC' in s
        if '---' in s: s='-'*30
        if '1CC' in s: s='Try to 1CC on Normal or above!'
        if paras and not NAME.match(s) and not b and paras[-1][0]==col and not paras[-1][2] and s[0]!='(': paras[-1][1]+=' '+s
        else: paras.append([col,s,int(b)])
    def flush():
        nonlocal new,paras
        endseg()
        for co,s,b in paras: ops.append(['PARA',{15:0,11:1,14:2}[co],int(new),s,b]); new=False
        paras=[]
    while i<len(t):
        ch=t[i]; i+=1
        if ch!='\\': seg+=ch; continue
        o=t[i].lower(); i+=1
        if o=='n': endseg()
        elif o=='s':
            flush()
            if t[i]=='-': i+=1; ops.append(['PAGE',0,0])
            else: ops.append(['KEY',0,arg(0)])                         # duree en images, 0 = sans limite ; puis la boite se vide
            new=True
        elif o=='k': flush(); ops.append(['KEY',1,arg(0)])             # attente seule
        elif o=='c': endseg(); col=arg(15)
        elif o=='g': assert t[i]=='a'; i+=1; n=arg(0); seg=seg.rstrip(' ')+(GJ if jp else GL)[n]
        elif o in 'tb': arg(100)
        elif o=='v': flush(); ops.append(['SPEED',0,arg(2)])
        elif o=='m': flush(); m=re.match(r',(\w+)',t[i:]); i+=m.end(); ops.append(['MUSIC',MUS[m[1]],0])
        elif o=='p':
            if t[i]=='=': i+=1; flush(); ops.append(['CLEAR',0,0]); ops.append(['PIC',picture(pic,None),0] if pic=='ed00' else ['BACK',DECOR.index(pic),0]); new=True
            elif t[i] in '-p': i+=1
            else: m=re.match(r',(\w+)\.pi',t[i:]); i+=m.end(); pic=m[1]
        elif o=='=':
            flush(); sp=0; dbl=t[i]=='='; i+=dbl; q=arg(0)
            if t[i]==',': i+=1; sp=arg(1)
            ops.append(['PIC',picture(pic,q),sp if dbl else 0])
        elif o in 'fw':
            flush(); n=t[i].lower()
            if n in 'io': i+=1; ops.append(['FADE',(o=='w')*2+(n=='o'),arg(1)])
            elif n=='m': i+=1; arg(1); ops.append(['MUSOFF',0,0])
            else: ops.append(['WAIT',0,arg(64)])
        elif o=='$': break
        else: raise ValueError('commande \\'+o+repr(t[i-20:i+20]))
    flush(); ops.append(['END',0,0]); return ops
DECOR=['ed01','ed13']                                          # fonds d'ecran : seule la bande sous l'image se voit ici
F=['_ED%d%d%d.TXT'%(c,s,e) for e in(0,1) for c in(0,1) for s in(0,1)]        # 4 bonnes puis 4 mauvaises ; personnage * 2 + tir
S=[script(f,0) for f in F]; SJ=[script(f,1) for f in F]
# ---------- sequences : les images enchainees par un fondu partagent trois palettes
noms={n:k for k,n in pid.items()}; SEQ={}; vari={}
def seq(name,q,c):
    if q is None: return 0                                     # image 0 : ecran blanc, jamais affichee (menu_fins.h)
    if c>=4: return 3 if c<6 else 4
    if c>=2: return 5
    return 0 if name=='ed06' or name=='ed07' and q<3 else 2 if name=='ed12' and q>1 else 1
def variante(n,t):
    if (n,t) not in vari:
        if n in SEQ: pics.append(pics[n]); noms[len(pics)-1]=noms[n]; vari[n,t]=len(pics)-1
        else: vari[n,t]=n
        SEQ[vari[n,t]]=t
    return vari[n,t]
for L in(S,SJ):
    for c,ops in enumerate(L):
        cur=None; noir=True
        for o in ops:
            if o[0]=='FADE': noir=bool(o[1]&1)
            if o[0]=='PIC':
                n=variante(o[1],seq(*noms[o[1]],c)); o[1]=n
                if cur is not None and not noir and o[2] and SEQ[cur]!=SEQ[n]: print('fondu entre deux sequences',F[c],noms[cur],noms[n])
                cur=n
json.dump([S,SJ],open(ROOT+'/gen/lang/menu_scripts.json','w',encoding='utf-8'),ensure_ascii=False,indent=0)
nen=len(pics); pjp=list(range(nen))
for n in range(nen):
    name,q=noms[n]
    if name=='white' or rd(name.upper()+'.PI','D1')==rd(name.upper()+'.PI','JP/D1'): continue
    x,p=quart(name,q,'JP/D1')
    if (x!=pics[n][0]).any(): pjp[n]=len(pics); SEQ[len(pics)]=SEQ[n]; pics.append((x,p))
print(nen,'images,',len(pics)-nen,'japonaises en plus')
cut=lambda q:q.reshape(H,8,W,8,-1).transpose(0,2,1,3,4).reshape(H*W,8,8,-1); seen={}; L=[]; key=lambda n:(pics[n][0].tobytes(),str(pics[n][1]),SEQ[n])
for n,(x,p) in enumerate(pics):
    if n and key(n) not in seen: seen[key(n)]=len(L); L.append((x,p,SEQ[n]))
with tempfile.TemporaryDirectory() as d:
    a,b=os.path.join(d,'e.pkl'),os.path.join(d,'s.pkl'); pickle.dump(L,open(a,'wb')); subprocess.run([sys.executable,os.path.join(ROOT,'gen','degrades.py'),a,b],check=True)
    with open(b,'rb') as f: PE,R=pickle.load(f)
pals=[PAL(q) for q in PE]; SETS=len(pals)//3; maps=[]; cell=[]; attr=[]; assert SETS==6 and all(p[2]==0xEEE for p in pals)
assert noms[0][0]=='white'; R.append((np.zeros((W*H,8,8),int),np.zeros(W*H,int))); seen[key(0)]=len(R)-1
for n in range(len(pics)): ix,a=R[seen[key(n)]]; attr.append(SEQ[n]*3); cell+=a.tolist(); maps+=[tile(t) for t in ix]
print(len(tiles),'tuiles',len(tiles)*32//1024,'Ko'); assert len(tiles)<1<<16
if S_:
    O=Image.new('RGB',(320*6,176*-(-len(pics)//6)))
    for n in range(len(pics)): ix,a=R[seen[key(n)]]; v=np.array(PE)[SEQ[n]*3+a[:,None,None],ix].reshape(22,40,8,8,3).transpose(0,2,1,3,4).reshape(176,320,3).astype(np.uint8); O.paste(Image.fromarray(v),(n%6*320,n//6*176))
    O.save(S_+'fins.png')
G=['.....X..,....XX..,...XX..X,..XX..XX,......X.,...XXX..,..XX....,........','.XX.XX..,XXXXXXX.,XXXXXXX.,XXXXXXX.,.XXXXX..,..XXX...,...X....,........','...X....,..XXX...,XXXXXXX.,.XXXXX..,.XXXXX..,XX...XX.,........,........','...X.X..,...X.X..,.XXX.XXX,........,.XXX.XXX,...X.X..,...X.X..,........','........,XXXXXXX.,.XXXXX..,..XXX...,...X....,........,........,........',
 '...XXXX.,...X..X.,...X..X.,...X..X.,.XXX.XX.,XXXXXXX.,.XX..X..,........','..XXX...,.XXXXX..,.X.X.X..,.XXXXX..,.XX.XX..,.XXXXX..,.X.X.XX.,........','..X.....,..X...X.,.XX...X.,.XXX.XX.,XXXX.XXX,XXXX.XXX,.XX..XX.,........']
glyph=[np.array([[15 if q=='X' else 1 for q in r] for r in g.split(',')]) for g in G]
# ---------- fonds : les 48 lignes du bas, derriere le texte ; le logo, illisible a cette echelle sous les lignes de 38 lettres, est recouvert par le decor voisin
bande=[]; bpal=[]
for f in DECOR:
    x,_,_=ecran(f.upper()+'.PI'); x=x[176:].copy(); x[12:,208:320]=x[12:,96:208]; qi,_,qp=quant(x,1,fixed=[(0,0,0)],n=12); bande+=[qi[y:y+8,c:c+8] for y in range(0,48,8) for c in range(0,320,8)]; bpal+=PAL(qp[0])[1:13]
assert len(bande)==480 and len(bpal)==24
# ---------- felicitations : trois palettes par image, texte japonais seulement dans les cases qui different
cb=Bank(); cm=[]; cp=[]; cj=[]; ap=[]
for c in(0,1):
    for r in range(5):
        f='CONG%d%d.PI'%(c,r); x,_,_=ecran(f,'D1',26,2); qi,qa,qp=quant(x,3,fixed=[(255,255,255)],seed=3); cm+=amap(cb,qi,qa); cp+=fl([PAL(q) for q in qp]); ap.append(rendu(qi,qa,qp))
        y,_,_=ecran(f,'JP/D1',26,2); dif=np.abs(x-y).max(2).reshape(28,8,40,8).max((1,3))>12; ji,ja=near(y,qp); ji=np.where(dif.repeat(8,0).repeat(8,1),ji,qi); ja=np.where(dif,ja,qa); cj+=amap(cb,ji,ja); ap.append(rendu(ji,ja,qp)); print(f,int(dif.sum()),'cases differentes')
print('felicitations',len(cb.t),'tuiles',len(cb.t)*32//1024,'Ko'); assert len(cb.t)<1<<13 or print('trop de tuiles pour 13 bits')
if S_: O=Image.new('RGB',(1600,896)); [O.paste(Image.fromarray(v),((i//2)%5*320,(i&1)*224+i//10*448)) for i,v in enumerate(ap)]; O.save(S_+'felic.png')
# ---------- bilan et generique : fonds a deux palettes ; textes SFF poses a leur place (plan A) et quatre silhouettes de points blancs (sprites)
def fond(f): x,_,p=ecran(f,'D1',20,1); qi,qa,qp=quant(x,2,fixed=[(0,0,0)]); b=Bank(); return b.t,amap(b,qi,qa),fl([PAL(q) for q in qp]),p,rendu(qi,qa,qp)
bg=[fond(f) for f in('SFF1.PI','SFF2.PI','UDE.PI')]; print('fonds',[len(b[0]) for b in bg])
POS={1:(352,160),2:(192,128),3:(288,200),4:(32,112),5:(32,184),6:(32,184),7:(32,336),8:(64,184),9:(64,184)}; ims=[]; ms=[]
for n in range(1,10):
    a,c=cdg('SFF%d.CDG'%n)[0]; X,Y=POS[n]; h,w=c.shape; o=np.zeros((400,640,3)); m=np.zeros((400,640,1)); q=LIN(bg[0 if n<4 else 1][3])[c]; o[Y:Y+h,X:X+w]=q*a[...,None]; m[Y:Y+h,X:X+w,0]=a; M=reduce(m,224,320)[...,0]; ims.append(INV(reduce(o,224,320)/np.maximum(M,.01)[...,None])); ms.append(M>.45)
big=np.concatenate(ims); qi,_,qp=quant(big,1,mask=np.concatenate(ms),fixed=[(0,0,0)]); spal=PAL(qp[0]); st=[]; sm=[]; ss=[]; info=[]
for n in range(1,10):
    q=qi[(n-1)*224:n*224]; ys,xs=np.nonzero(q); y0,y1,x0,x1=ys.min()//8,ys.max()//8+1,xs.min()//8,xs.max()//8+1; b=Bank(); b.add(np.zeros((8,8),int)); mp=amap(b,q[y0*8:y1*8,x0*8:x1*8],np.zeros((y1-y0,x1-x0),int)); mp=[v-1 for v in mp]
    c=cdg('SFF%dB.CDG'%n)[0][1]; X,Y=POS[n]; h,w=c.shape; cov=[]
    for k in range(4): o=np.zeros((400,640,1)); o[Y:Y+h,X:X+w,0]=c>>k&1; cov.append(reduce(o,224,320)[...,0])
    cov=np.stack(cov); T=(cov.sum(0)>.45); z=cov.argmax(0); ys,xs=np.nonzero(T); sy,sx=ys.min(),xs.min(); sh,sw=-(-(ys.max()+1-sy)//8),-(-(xs.max()+1-sx)//8); si=[]
    for k in range(4):
        o=np.zeros((sh*8+8,sw*8+32),int); v=np.where(T&(z==k),15,0)[sy:sy+sh*8,sx:sx+sw*8]; o[:v.shape[0],:v.shape[1]]=v
        for ry in range(0,sh,4):
            for rx in range(0,sw,4): si+=[o[(ry+j)*8:(ry+j)*8+8,(rx+i)*8:(rx+i)*8+8] for i in range(min(4,sw-rx)) for j in range(min(4,sh-ry))]
    info.append((x0,y0,x1-x0,y1-y0,sum(len(v) for v in sm),len(st),len(b.t)-1,sx,sy,sw,sh,len(ss))); st+=b.t[1:]; sm.append(mp); ss+=si; print('texte',n,info[-1])
mus=ROOT+'/../extraction/data/D1/STAFF.'; MES=[96]; cmd0=Song.cmd
def cmd(s,p,a,tick):
    if s.d[a]==0xdf: MES[0]=s.d[a+1]                      # longueur de mesure
    return cmd0(s,p,a,tick)
Song.cmd=cmd; s=Song(mus+'M86' if os.path.exists(mus+'M86') else mus+'M26').run(); bars=[int(round(s.time[min(k*MES[0],len(s.time)-1)]*60)) for k in(3,7,11,19,23,27,31,35,39,43,48)]; print('mesures',MES,len(s.time),bars)
D=[('u32','end_tiles',tw(tiles),'0x%08X',8),('u16','end_maps',maps,'%d',40),('u8','end_cell',[cell[i]|cell[i+1]<<2|cell[i+2]<<4|cell[i+3]<<6 for i in range(0,len(cell),4)],'%d',40),('u8','end_picpal',attr,'%d',30),('u8','end_jp',pjp,'%d',30),('u16','end_pal',fl(pals),'0x%04X',16),('u32','end_glyphs',tw(glyph),'0x%08X',8),('u32','end_band',tw(bande),'0x%08X',8),('u16','end_bandpal',bpal,'0x%04X'),
 ('u32','cong_tiles',tw(cb.t),'0x%08X',8),('u16','cong_map',cm,'0x%04X'),('u16','cong_mapj',cj,'0x%04X'),('u16','cong_pal',cp,'0x%04X')]
for n,b in zip(('sff1','sff2','ude'),bg): D+=[('u32',n+'_tiles',tw(b[0]),'0x%08X',8),('u16',n+'_map',b[1],'0x%04X'),('u16',n+'_pal',b[2],'0x%04X')]
D+=[('u32','staff_tiles',tw(st),'0x%08X',8),('s16','staff_map',[v for m in sm for v in m],'%d',40),('u32','staff_spr',tw(ss),'0x%08X',8),('u16','staff_pal',spal,'0x%04X'),('u16','staff_bars',bars,'%d')]
ecrire('menu_fins',D,f'typedef struct {{ u8 x, y, w, h; u16 map, tile, nt, sx, sy, sw, sh, spr; }} StaffText;\n#define END_W {W}\n#define END_H {H}\n#define END_SETS {SETS}\n#define N_GLYPHS {len(glyph)}\n#define N_SFF1 {len(bg[0][0])}\n#define N_SFF2 {len(bg[1][0])}\n#define N_UDE {len(bg[2][0])}\nextern const StaffText staff_text[9];\n',
 'const StaffText staff_text[9] = {%s};\n'%','.join('{%s}'%','.join(map(str,q)) for q in info))
if S_: O=Image.new('RGB',(960,448)); [O.paste(Image.fromarray(b[4]),(i*320,0)) for i,b in enumerate(bg)]; [O.paste(Image.fromarray(rendu(qi[(n-1)*224:n*224],np.zeros((28,40),int),qp)[:]).crop((info[n-1][0]*8,info[n-1][1]*8,(info[n-1][0]+info[n-1][2])*8,(info[n-1][1]+info[n-1][3])*8)),((n-1)%3*320,230+(n-1)//3*50)) for n in range(1,10)]; O.resize((1920,896),0).save(S_+'staff.png')
