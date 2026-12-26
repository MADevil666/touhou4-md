"""python test/film.py sortie.png CAS ... : planche des images successives differentes d'un passage (menu_film), avec leur numero et leur duree."""
import sys,glob,os
import numpy as np
from PIL import Image,ImageDraw
D=os.path.join(os.path.dirname(os.path.abspath(__file__)),'res'); V=[]
for c in sys.argv[2:]:
    p=None
    for f in sorted(glob.glob(f'{D}/menu_film{c}_i*.png')):
        a=np.asarray(Image.open(f).convert('RGB')).astype(int)
        if p is None or a.shape!=p.shape or np.abs(a-p).max(2).__gt__(40).mean()>.02: V.append([a,f'{c} {f[-8:-4]}',1]); p=a
        else: V[-1][2]+=1
n=8; O=Image.new('RGB',(n*164,-(-len(V)//n)*126)); d=ImageDraw.Draw(O)
for i,(a,t,k) in enumerate(V):
    x,y=i%n*164,i//n*126; O.paste(Image.fromarray(a.astype('uint8')).resize((160,112)),(x,y)); d.text((x+2,y+112),f'{t} x{k}',fill=(255,255,0))
O.save(sys.argv[1]); print(len(V),'images')
# images isolees : pixels hors de l'intervalle forme par l'image d'avant et celle d'apres (un fondu ou une image fixe n'en a pas)
for c in sys.argv[2:]:
    F=sorted(glob.glob(f'{D}/menu_film{c}_i*.png')); I=[np.asarray(Image.open(f).convert('RGB')).astype(np.int16) for f in F]; r=[]
    for i in range(1,len(I)-1):
        if not I[i-1].shape==I[i].shape==I[i+1].shape: r.append((i+1,'taille')); continue
        lo,hi=np.minimum(I[i-1],I[i+1]),np.maximum(I[i-1],I[i+1]); m=((I[i]>hi+30)|(I[i]<lo-30)).any(2); n_=int(m.sum())
        if n_>150: ys,xs=np.where(m); r.append((i+1,n_,f'y{ys.min()}-{ys.max()} x{xs.min()}-{xs.max()}'))
    print(c,len(I),r)
