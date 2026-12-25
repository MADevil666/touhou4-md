# python test/mesure.py DOSSIER [extra.json] : resume des mesures de mesure.sh ; ecrit au besoin la courbe de l'Extra pour les pages
import sys,os,json
D=sys.argv[1]
def lire(t):
    r=[]
    for l in open(f'{D}/{t}.txt'):
        q=l.split()
        if l[0].isdigit(): r.append((int(q[1],16),0 if int(q[3])>60000 else int(q[3]),int(q[5])))
        elif l[:3]=='ERR': print(t,l)
    return r[1:]
def pc(r): p=sum(x[1] for x in r); return 100*p/max(1,len(r)+p),p,len(r)
S={'Normal':['1_1','2_1','3_1','4_1','4_1_2','5_1','6_1','7_1'],'Lunatic':['1_3','2_3','3_3','4_3','5_3','6_3']}
for n,L in S.items():
    P=N=0
    for t in L:
        if not os.path.exists(f'{D}/{t}.txt'): continue
        r=lire(t); a,p,k=pc(r); P+=p; N+=k; F={}
        for x in r: F.setdefault(x[0],[]).append(x)
        w=sorted(((pc(q)[0],k2,len(q)) for k2,q in F.items() if len(q)>200),reverse=True)[:4]
        print(f'{t:6} {a:5.2f} %  {p}/{k}  boulettes max {max(x[2] for x in r)} ',' '.join(f'{k2:x}:{b:.0f}%({q})' for b,k2,q in w))
    print(n,'%.2f %% (%d)'%(100*P/max(1,P+N),P))
if len(sys.argv)>2:
    r=lire('7_1'); B=[]
    for i in range(0,len(r),240):
        q=r[i:i+240]
        if len(q)<120: continue
        a,p,_=pc(q); B.append([round(sum(x[2] for x in q)/len(q)),max(x[2] for x in q),round(a,1)])
    m=[next(i for i,x in enumerate(r) if x[0]>>8==k)/240 for k in(1,9,10)]; json.dump(dict(b=B,m=m,n=len(r)),open(sys.argv[2],'w')); print(m,len(B),len(r),'pire',max(b[2] for b in B))
