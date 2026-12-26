"""Textes des menus dans les cinq langues, police accentuee et signes japonais. Appele par gen/textes.py : construire(UI, ST) -> tables a ecrire dans lang_data ; ecrit aussi src/menu_lang_data.* (fins, titres et commentaires de la salle de musique).
Repris de gen/lang.py de MDT5. Sources : gen/lang/menu_ui.txt, menu_fins.txt, menu_musiques.txt, menu_scripts.json (gen/menu_fins.py), _MUSIC.TXT et _UDE.TXT d'origine."""
import sys; sys.dont_write_bytecode=True
import police
import os,re,json,unicodedata
import numpy as np
from PIL import Image
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); GDK=os.environ.get('GDK') or os.path.join(os.path.expanduser('~'),'Touhou5','tools','sgdk')
rdl=lambda f:[l for l in open(os.path.join(ROOT,'gen','lang',f),encoding='utf-8').read().splitlines() if l and l[0]!='#']
don=lambda f,d:open(os.path.join(ROOT,'..','extraction','data',*d.split('/'),f),'rb').read().decode('cp932','replace')
LAT=('fr','es','pt'); SYM='①②③④⑤⑥⑦⑧'; NB='\u00a0'; err=[]; FREE='$&;<@[\\]`{|}#_"=+/'      # signes peu utiles de la police : places des lettres accentuees (seulement s'ils sont absents des textes de la langue) ; ^, ~ et * et % (affiches par le code) restent
def coupe(s):                                               # salle de musique : lignes de 156 pixels dans la police etroite
    s=re.sub(r' ([!?:;»])',NB+r'\1',s).replace('« ','«'+NB); r=[]; l=''
    for w in s.split(' '):
        if l and police.large((l+' '+w).replace(NB,' '))>156: r.append(l); l=w
        else: l=(l+' '+w) if l else w
    return [x.replace(NB,' ').replace('«','"').replace('»','"').replace('" ','" ') for x in r+[l]]
def wrap(s,n):
    s=re.sub(r' ([!?:»])',NB+r'\1',s).replace('« ','«'+NB); r=[]; l=''
    for w in s.split(' '):
        if l and len(l)+len(w)+1>n: r.append(l); l=w
        else: l=(l+' '+w).strip(' ')
    r.append(l)
    if max(map(len,r))>n: err.append(('trop long',n,s))
    return [q.replace(NB,' ') for q in r]
def ascii(s): return ''.join(c if ord(c)<127 else {'\u30fb':'.','\uff5e':'~','\u301c':'~'}.get(c) or unicodedata.normalize('NFKC',c) for c in s)
# ---------- lettres accentuees dans la police de SGDK
F=(np.asarray(Image.open(os.path.join(GDK,'res','image','font_default.png')).convert('L'))>100).astype(int); F=np.stack([F[y:y+8,x:x+8] for y in range(0,48,8) for x in range(0,128,8)])
ch=lambda c:F[ord(c)-32].copy(); pat=lambda s:np.array([[int(c=='X') for c in r] for r in s.split(',')])
ACC={'\u0301':'....XX..,...X....','\u0300':'..XX....,....X...','\u0302':'...XX...,..X..X..','\u0303':'..XX.X..,.X.XX...','\u0308':'.X...X..,........'}
SP={'Ú':'....X...,XX.X..XX,XX....XX,XX....XX,XX....XX,XX....XX,.XXXXXX.,........'}
def accent(c):
    if c in SP: return pat(SP[c])
    if c in '¿¡': return np.roll(ch({'¿':'?','¡':'!'}[c])[::-1,::-1],1 if ch('?')[7].sum()==0 else 0,0)
    b,m=unicodedata.normalize('NFD',c); g=ch(b)
    if m=='\u0327': g[7]=pat('...XX...')[0]; return g
    if b.islower():
        g[:2]=0
        if b=='i': g[2]=0
    else: g=np.vstack([np.zeros((2,8),int),g[[1,2,3,5,6]] if b=='A' else g[[1,2,3,4,6]],g[7:]])
    g[:2]=pat(ACC[m]); return g
# ---------- glyphes japonais
def bdf(f,n,base):
    g={}
    for m in re.finditer(r'ENCODING (\d+)\n(?:.*\n){2}BBX (\d+) (\d+) (-?\d+) (-?\d+)\nBITMAP\n((?:[0-9A-F]+\n)*)ENDCHAR',open(os.path.join(ROOT,'gen','fonts',f)).read()):
        w,h,x,y=map(int,m.groups()[1:5]); o=[0]*n; t=base-y-h
        for i,l in enumerate(m[6].split()):
            if 0<=t+i<n: o[t+i]=(int(l[:2],16)>>max(x,0))&255
        g[chr(int(m[1]))]=o
    return g
def symboles():
    s=open(ROOT+'/gen/menu_fins.py',encoding='utf8').read(); i=s.index("G=['"); return [[int(''.join('1' if x=='X' else '0' for x in r),2) for r in g.split(',')] for g in eval(s[i+2:s.index(']',i)+1])]
class Glyphs:
    def __init__(s,font,h): s.f,s.t,s.h,s.i=font,[],h,{}
    def enc(s,x):
        o=''
        for c in x.replace('〜','～'):
            if ord(c)<127: o+=c; continue
            if c not in s.i:
                if c not in s.f: err.append(('glyphe absent',c,x)); continue
                s.i[c]=len(s.t); s.t.append(s.f[c])
            k=s.i[c]; o+=chr(0x80|k>>6)+chr(0x40|k&63)
        return o
full=lambda s:''.join(chr(ord(c)+0xFEE0) if 33<=ord(c)<127 else '\u3000' if c==' ' else c for c in s)
def cs(q): return '0' if q is None else '"'+''.join('\\%03o'%ord(c) if ord(c)<32 or ord(c)>126 or c in '"\\?' else c for c in q)+'"'
def construire(UI,ST,extra=()):
    """UI : [(id, anglais) ou (id, en, fr, es, pt, jp)] ; ST : titres des niveaux (en) ou ((en, fr, es, pt, jp)...) ; extra : autres textes japonais ou latins a couvrir, sous la forme {langue: [chaines]}"""
    TR={q[0]:q[1:] for q in(l.split('|') for l in rdl('menu_ui.txt'))}; ui=[]
    ude=[[ascii(s).strip() if d=='D1' else s.strip(' \u3000') for s in don('_UDE.TXT',d).split('\r\n')] for d in('D1','JP/D1')]
    for q in UI: ui.append((q[0],q[1])+tuple(TR[q[0]][1:]) if q[0] in TR else tuple(q) if len(q)==6 else (q[0],)+(q[1],)*5)
    for k,v in TR.items():
        if k in [u[0] for u in ui]: continue
        v=list(v)
        if k[:2]=='U_': n=int(k[2:]); v[0]=ude[0][n]; v[4]=ude[1][n]
        ui.append((k,)+tuple(v))
    for q in ui:
        m=27 if q[0][0] in 'BK' else 39 if q[0][0] in 'DO' else 19 if q[0][:2]=='C_' else 38
        for t in q[1:]:
            if len(t)>m: err.append((q[0],len(t),t))
    st=[[s if isinstance(s,(tuple,list)) else (s,)*5 for s in t] for t in ST]
    # fins : paragraphes anglais numerotes dans l'ordre d'apparition
    S,SJ=json.load(open(ROOT+'/gen/lang/menu_scripts.json',encoding='utf-8')); KE={}
    for o in S:
        for q in o:
            if q[0]=='PARA': KE.setdefault(q[3],len(KE)+1)
    E={int(l.split('|')[0]):l.split('|')[1:] for l in rdl('menu_fins.txt')}; manque=[(k,s) for s,k in KE.items() if k not in E and re.search('[a-z]{3}',s.split(':')[-1])]; assert not manque,manque
    sym=lambda s:''.join(chr(SYM.index(c)+1) if c in SYM else c for c in s); usym=lambda s:''.join(SYM[ord(c)-1] if ord(c)<9 else c for c in s)
    def page(ops,l,n):                                      # paragraphes -> lignes ; pages de quatre lignes
        o=[]; i=0
        while i<len(ops):
            if ops[i][0]!='PARA': o.append(tuple(ops[i][:3])+(None,)); i+=1; continue
            L=[]; new=ops[i][2]
            while i<len(ops) and ops[i][0]=='PARA' and (not L or not ops[i][2]):
                _,a,_,s,b=ops[i]; t=E[KE[s]][n-1] if n and KE.get(s) in E else usym(s); i+=1; w=[t] if b else wrap(t,38) if l!='jp' else [t]
                if b and l!='jp': w=[' '*((38-len(w[0]))//2)+w[0]]
                L+=[(a,x) for x in w]
            if len(L)>4 and L[-1][1].strip().startswith('-'): L=L[:-1]
            per=-(-len(L)//-(-len(L)//4))
            for k,(a,x) in enumerate(L):
                if k and k%per==0: o.append(('KEY',0,0,None)); new=1
                o.append(('LINE',a,int(bool(new)),x)); new=0
        return o
    TX={L:[page(o,L,n) for o in(S if L!='jp' else SJ)] for n,L in enumerate(('en',)+LAT)}; TX['jp']=[page(o,'jp',0) for o in SJ]
    # salle de musique : titres et commentaires d'origine ; traductions repliees sur 38 colonnes
    def com(d):
        L=don('_MUSIC.TXT',d).split('\r\n'); r=[]
        for i in range(22):
            q=[('' if l[:1]==';' else l) for l in L[i*20+1:i*20+20]]; q=[ascii(l).rstrip() if d=='D1' else l.rstrip(' \u3000') for l in q]
            while q and not q[0]: q=q[1:]
            while q and not q[-1]: q=q[:-1]
            if d!='D1' and i==0: q=['\u30bf\u30a4\u30c8\u30eb\u306e\u66f2']+q      # le premier commentaire japonais n'a pas de ligne de titre
            r.append([q[0].strip(' \u3000')]+[l for l in q[1:] if l.strip(' \u3000')])
        return r
    CO={'en':com('D1'),'jp':com('JP/D1')}
    for q in CO['en']:                                      # lignes anglaises coupees a 38 lettres : phrases refaites, puis repliees comme les traductions
        p=[q[1]] if len(q)>1 else []
        for a,b in zip(q[1:],q[2:]):
            if len(a.rstrip())+1+len(b.split()[0])>38: p[-1]+=' '+b.strip()
            else: p.append(b.strip())
        q[1:]=[w for x in p for w in coupe(' '.join(x.split()))]
    for l in rdl('menu_musiques.txt'): n,g,t,c=l.split('|',3); CO.setdefault(g,[None]*22)[int(n)-1]=[t]+[w for p in c.split('/') for w in coupe(p)]
    TETE=[re.sub(r'^No\.\d+\s*','',l.strip(' \u3000')) for l in don('_MUSIC.TXT','JP/D1').split('\r\n')[0:440:20]]      # titres d'origine, affiches dans toutes les langues
    for g,v in CO.items():
        for i,q in enumerate(v):
            if len(q)>18 or max(map(police.large,q))>160 or g!='jp' and any(not police.etroit(c) for x in q for c in x): err.append(('commentaire',g,i+1,len(q),max(map(len,q))))
    NO=[l.split('|') for l in open(ROOT+'/gen/musiques.txt',encoding='utf8').read().split('\n') if l[:4]=='4|G_' and 'G_NG' not in l]; assert len(NO)==22
    # lettres accentuees
    code={}; fonts=[]
    for i,L in enumerate(LAT):
        a=''.join([q[3] for o in TX[L] for q in o if q[3]]+[q[2+i] for q in ui]+[s[1+i] for t in st for s in t]+list(dict(extra).get(L,()))); s=sorted({c for c in a if ord(c)>126}-set(SYM)-{NB}); lib=[c for c in FREE if c not in a]
        if len(s)>len(lib): err.append((L,len(s),'accents pour',len(lib),''.join(s)))
        code[L]=dict(zip(s,lib)); fonts.append([(lib[j],accent(c)) for j,c in enumerate(s) if j<len(lib)]); print(L,len(s),'lettres',''.join(s))
    lat=lambda L:lambda s:''.join(chr(SYM.index(c)+1) if c in SYM else code[L].get(c,c) if L in code else c for c in s)
    G12,G8=bdf('k8x12.bdf',12,10),bdf('misaki_gothic.bdf',8,6)
    for c,s in zip(SYM,symboles()): G12[c]=[0,0]+s+[0,0]
    J12,J8=Glyphs(G12,12),Glyphs(G8,8); J12.enc('\u3000'+SYM); j12=lambda s:J12.enc(full(s)); [j12(x) for x in dict(extra).get('jp',())]
    enc={'en':lat('en'),**{L:lat(L) for L in LAT},'jp':J8.enc}
    out=['// GENERE par gen/menu_textes.py - ne pas editer\n#include "menu_lang_data.h"\n']; LL=('en',)+LAT+('jp',)
    ACC=sorted({c for g,v in CO.items() if g!='jp' for q in v for x in q for c in x if ord(c)>126}); assert len(ACC)<=128; FONT=[police.glyphe(chr(c)) if police.etroit(chr(c)) else (0,[0]*8) for c in range(32,127)]+[police.glyphe(c) for c in ACC]
    sal=lambda L,q:'\n'.join(J8.enc(x) if L=='jp' else ''.join(chr(127+ACC.index(c)) if c in ACC else c for c in x) for x in q)
    for L in LL:
        f=enc[L] if L!='jp' else j12
        for k,o in enumerate(TX[L]): out.append('static const EndOp %se%d[] = {%s};\n'%(L,k,',\n'.join('{E_%s,%d,%d,%s}'%(a,b,c,cs(e if e is None else f(e))) for a,b,c,e in o)))
    out.append('const EndOp* const endings[5][8] = {%s};\n'%','.join('{'+','.join('%se%d'%(L,k) for k in range(8))+'}' for L in LL))
    out.append('const char* const mus_com[5][22] = {%s};\n'%',\n'.join('{'+',\n'.join(cs(sal(L,q)) for q in CO[L])+'}' for L in LL))
    out.append('const char* const mus_tete[22] = {%s};\nconst SmGlyph sm_font[] = {%s};\n'%(','.join(cs(J8.enc(t)) for t in TETE),','.join('{%d,{%s}}'%(w,','.join(map(str,b))) for w,b in FONT)))
    out.append('const char* const mus_nom[2][22] = {{%s},{%s}};\n'%tuple(','.join(cs(g('No.%-2d %s'%(k+1,q[c]))) for k,q in enumerate(NO)) for c,g in((2,str),(3,J8.enc))))
    px=lambda r:'0x%08X'%int(''.join('F' if v else '0' for v in r),16)
    R=dict(ui=[(q[0],[enc[L](q[1+i]) for i,L in enumerate(LL)]) for q in ui],st=[[[enc[L](s[i]) for s in t] for t in st] for i,L in enumerate(LL)],n12=len(J12.t),n8=len(J8.t),
     acc=''.join('static const Accent acc%d[] = {%s,{0,{0}}};\n'%(i,','.join('{%d,{%s}}'%(ord(c)-32,','.join(px(r) for r in g)) for c,g in f)) for i,f in enumerate(fonts)),
     jp='const u8 jp12[N_JP12][12] = {%s};\nconst u8 jp8[N_JP8][8] = {%s};\n'%tuple(',\n'.join('{'+','.join('%d'%v for v in g)+'}' for g in J.t) for J in(J12,J8)),enc=enc,j12=j12)
    assert not err,'\n'.join(map(str,list(dict.fromkeys(map(str,err)))[:60]))
    open(ROOT+'/src/menu_lang_data.c','w',encoding='ascii',newline='\n').write(''.join(out))
    open(ROOT+'/src/menu_lang_data.h','w',encoding='ascii',newline='\n').write('// GENERE par gen/menu_textes.py\n#pragma once\n#include <genesis.h>\nenum { E_END, E_PIC, E_LINE, E_KEY, E_CLEAR, E_MUSIC, E_MUSOFF, E_FADE, E_WAIT, E_SPEED, E_PAGE, E_BACK };\ntypedef struct { u8 op, a; u16 b; const char* s; } EndOp;\nextern const EndOp* const endings[5][8];\ntypedef struct { u8 w, b[8]; } SmGlyph;      // police etroite de la salle de musique : largeur, 8 lignes\nextern const SmGlyph sm_font[];      // ASCII, puis lettres accentuees a partir de 127\nextern const char* const mus_com[5][22];      // sous-titre, puis commentaire ; lignes de 160 pixels\nextern const char* const mus_tete[22];\nextern const char* const mus_nom[2][22];\n')
    print('japonais :',len(J12.t),'signes 8x12,',len(J8.t),'signes 8x8'); return R
