"""python test/vitesses.py test/res/motifX.csv ... : vitesse des boulettes (pixels PC-98 par image, comme dans ReC98) selon leur age.
Relevés : bash test/run.sh motif:X:STADE=5,PHASE=4,TRACE=1. Suit chaque boulette d'une image a l'autre par sa position ; vitesse = deplacement reel, moyenne sur deux images (les boulettes a mouvement special avancent de deux pas toutes les deux images)."""
import sys,csv,math,collections
def lire(f):
    im=collections.OrderedDict()
    for m,n,bf,lag,l,x,y,vx,vy,tab in csv.reader(open(f)): im.setdefault((int(m),int(n)),[]).append((l,int(x),int(y),int(vx)&~1,int(vy),int(tab)))
    return im
for f in sys.argv[1:]:
    im=lire(f); print('==',f)
    prev={}; pn=None; res=collections.defaultdict(lambda:collections.defaultdict(list)); rebonds=0
    for (m,n),L in im.items():
        cur={}; grid=collections.defaultdict(list)
        for k,b in enumerate(L): grid[(b[1]>>9,b[2]>>9)].append(k)
        used=set(); suivi={}
        if pn==(m,n-1):
            for t in prev.values():
                best=None
                for ex,ey in ((t['x']+t['vx'],t['y']+t['vy']),(t['x'],t['y']),(t['x']+2*t['vx'],t['y']+2*t['vy'])):
                    for gx in range((ex>>9)-1,(ex>>9)+2):
                        for gy in range((ey>>9)-1,(ey>>9)+2):
                            for k in grid.get((gx,gy),()):
                                b=L[k]; d=abs(b[1]-ex)+abs(b[2]-ey)
                                if k not in used and (b[5]&0xFF80)==(t['tab']&0xFF80) and d<=24 and (best is None or d<best[0]): best=(d,k)
                if best: used.add(best[1]); suivi[best[1]]=t
        for k,b in enumerate(L):
            t=suivi.get(k); h=(t['h'] if t else [])+[(b[1],b[2])]; ne=t['ne'] if t else (m,n)
            if t and t['vx']*b[3]<0 and abs(t['vy']-b[4])<8: rebonds+=1
            cur[k]=dict(x=b[1],y=b[2],vx=b[3],vy=b[4],tab=b[5],h=h[-3:],ne=ne)
            if len(h)>=3 and ne[1]>1: res[(m,b[5]&0xFF80 if b[5]&0x8000 else b[5])][len(h) if False else n-ne[1]].append(math.hypot(h[-1][0]-h[-3][0],h[-1][1]-h[-3][1])/2*16/37.3125/16)
        prev=cur; pn=(m,n)
    for (m,tab),A in sorted(res.items()):
        s=' '.join(f'{a}:{sum(A[a])/len(A[a]):.2f}' for a in (2,4,8,16,24,32,48,64,80) if a in A)
        print(f'  motif {m} image {tab:04x}  age:vitesse  {s}   (max {max(max(v) for v in A.values()):.2f})')
    print('  rebonds sur les cotes :',rebonds)
