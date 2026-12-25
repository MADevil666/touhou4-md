"""Dialogues dans les cinq langues, appele par gen/textes.py. Anglais : _DMxx.TXT de la version traduite ; japonais : ceux d'origine, avec leur propre decoupage ;
francais, espagnol, portugais : gen/lang/dialogues.txt, par numero de texte anglais (python gen/dialogues.py en donne la liste). Memes parties que gen/th04.py, plus _DMx4B (niveau 5, mauvaise fin)."""
import sys; sys.dont_write_bytecode=True
import os,re,unicodedata
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0,os.path.join(ROOT,'..','extraction')); import dialogue
SYM='①②③④⑤⑥⑦⑧'                             # goutte, coeur, etoile, colere, -, notes, fantome, feux follets : memes signes que les fins
GE={3:'⑥',4:'⑧',5:'④',6:'②',7:'!',8:'?',9:'①',10:'!!',11:'?!',12:'...',14:'⑦',18:'⑥',19:'③'}; GJ={**GE,7:'！',8:'？',10:'！！',11:'！？',12:'…',18:'♪'}
def lignes(l,jp):                               # -> texte anglais d'un seul tenant ('/' : ligne imposee) ou lignes japonaises
    r=[]
    for t in l:
        t=re.sub(r'\{(\d+)\}',lambda m:(GJ if jp else GE)[int(m[1])],t)
        if not jp: t=re.sub(' +',' ',re.sub(' +([\ue000-\ue007])',r'\1',unicodedata.normalize('NFKC',re.sub(f'[{SYM}]',lambda m:chr(0xE000+SYM.index(m[0])),t))))
        r.append(re.sub('[\ue000-\ue007]',lambda m:SYM[ord(m[0])-0xE000],t).strip(' \u3000'))
    r=[t for t in r if t]; plein=not jp and any(ord(c)>0xFF00 for t in l for c in t); return r if jp else ('/' if plein else ' ').join(r)
def lire(f,jp): return dialogue.load(open(os.path.join(ROOT,'..','extraction','data',*(('JP',) if jp else ()),'D2',f),'rb').read())
def simple(f,jp):                               # avant le combat, apres
    out=[[],[]]
    for k,p in enumerate(lire(f,jp)):
        for q in p:
            if q[0]!='cmd' and (t:=lignes(q[2],jp)): out[min(k,1)].append((q[0],q[1] or 0,t))
    return out
def extra(f,jp):                                # avant Mugetsu, apres elle, avant Gengetsu, apres elle ; 0x40 : la musique du boss commence ici
    out=[[],[],[],[]]; fl=0; s=0
    for k,p in enumerate(lire(f,jp)):
        s=0 if k==0 else 3 if k>=4 else max(s,1)
        for q in p:
            if q[0]=='cmd':
                if q[1].startswith('m,'): fl=0x40; s=2 if k else 0
                continue
            if t:=lignes(q[2],jp): out[s].append((q[0]|fl,(q[1] or 0)+(0 if not q[0] else (0,1,1,4)[s]),t)); fl=0
    return out
def tout(jp):                                   # {(niveau, k): [(cote, visage, texte)]}
    D={}
    for n in range(6):
        d=[x for c in(0,1) for x in simple('_DM%d%d.TXT'%(c,n),jp)]
        if n==5: d=[x for i in(0,2) for x in(d[i]+d[i+1][-1:],[])]
        if n==4: d+=[simple('_DM%d4B.TXT'%c,jp)[1] for c in(0,1)]
        for k,p in enumerate(d): D[n,k]=p
    a,b=extra('_DM06.TXT',jp),extra('_DM16.TXT',jp)
    for k,p in enumerate([a[0],a[3],b[0],b[3],a[1],b[1],a[2],b[2]]): D[6,k]=p
    return D
def numeros(D):
    N={}
    for k in sorted(D):
        for _,_,t in D[k]:
            if re.search('[A-Za-z]',t): N.setdefault(t,len(N)+1)
    return N
def controle(D):                                # l'anglais doit suivre page a page les dialogues de gen/th04.py
    s=open(ROOT+'/src/gfx_data.c').read()
    for n in range(7):
        for k in range(8 if n==6 else 4):
            i=s.index('const Page dlg%d_%d[]'%(n+1,k)); p=[tuple(map(int,q)) for q in re.findall(r'\{(\d+),(\d+),\{',s[i:s.index('};',i)])]; assert p==[q[:2] for q in D[n,k] if re.search('[^%s]'%SYM,q[2])],(n,k,p,D[n,k])
def construire(wrap,LAT):
    """-> pages {langue: {(n,k): [(cote, visage, [lignes])]}}, textes a couvrir {langue: [chaines]}"""
    E,J=tout(0),tout(1); controle(E); N=numeros(E); T={}; err=[]
    for l in open(ROOT+'/gen/lang/dialogues.txt',encoding='utf8').read().splitlines():
        if l and l[0]!='#': q=l.split('|'); T[int(q[0])]=q[1:]; assert len(q)==4,l
    assert set(T)==set(N.values()),(set(N.values())^set(T))
    P={'jp':J}; X={}
    for i,L in enumerate(('en',)+LAT):
        P[L]={k:[(s,f,[x for u in(T[N[t]][i-1] if i and t in N else t).split('/') for x in wrap(u,26)]) for s,f,t in p] for k,p in E.items()}
    for L,D in P.items():
        X[L]=[x for p in D.values() for q in p for x in q[2]]
        for k,p in D.items():
            for s,f,l in p:
                if len(l)>4 or max(map(len,l))>(25 if L=='jp' else 26): err.append((L,k,l))
    assert not err,'\n'.join(map(str,err)); print('dialogues :',len(N),'textes'); return P,X
def ecrire(P,enc,cs):
    o=['// GENERE par gen/dialogues.py - ne pas editer\n#include "lang_data.h"\n']; LL=list(P)
    LL=['en','fr','es','pt','jp']
    for L in LL:
        for (n,k),p in sorted(P[L].items()): o.append('static const Page %s%d_%d[] = {%s{0xFF,0,{"","","",""}}};\n'%(L,n,k,''.join('{%d,%d,{%s}},\n'%(s,f,','.join(cs(enc[L](x)) for x in(l+['']*4)[:4])) for s,f,l in p)))
    o.append('const Page* const lang_dlg[5][7][8] = {%s};\n'%',\n'.join('{'+','.join('{'+','.join('%s%d_%d'%(L,n,k) if (n,k) in P[L] else '0' for k in range(8))+'}' for n in range(7))+'}' for L in LL))
    open(ROOT+'/src/dlg_data.c','w',encoding='ascii',newline='\n').write(''.join(o))
if __name__=='__main__':
    sys.stdout.reconfigure(encoding='utf8'); E=tout(0); controle(E)
    for t,n in numeros(E).items(): print('%d|%s'%(n,t))
