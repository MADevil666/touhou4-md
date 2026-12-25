"""Extrait les archives de TH04 : python dat.py <dossier source> <sortie> ; D1 = menus et fins (ED.DAT), D2 = niveaux (.kyo)"""
import os,sys
src,out=sys.argv[1:3]
def unrle(b,n):                      # deux octets egaux sont suivis du nombre de repetitions supplementaires
    o=bytearray(b[:1]); i=1; prev=b[0]
    while i<len(b) and len(o)<n:
        c=b[i]; i+=1; o.append(c)
        if c==prev and i<len(b):
            o+=bytes([c])*b[i]; i+=1
            if i<len(b) and len(o)<n and NEXT: c=b[i]; i+=1; o.append(c)
        prev=c
    return bytes(o[:n]),i
NEXT=len(sys.argv)>3
for f in sorted(os.listdir(src)):
    ed=f.upper().endswith('ED.DAT')
    if not ed and not f.endswith(('\u90f7','\u2039\xbd')): continue      # nom correct, ou shift-jis lu en cp1252
    b=open(os.path.join(src,f),'rb').read(); size=b[0]|b[1]<<8; n=b[4]|b[5]<<8; key=b[6]
    d=bytearray(b[16:16+size])
    for i in range(len(d)): d[i]^=key; key=(key-d[i])&255
    tag='D1' if ed else 'D2'; os.makedirs(os.path.join(out,tag),exist_ok=True); bad=0; names=[]
    for i in range(n):
        e=d[i*32:i*32+32]; w=lambda o:e[o]|e[o+1]<<8
        nm=bytes(e[3:16]).split(b'\0')[0].decode('ascii','replace')
        if not nm: continue
        assert '/' not in nm and '\\' not in nm and '..' not in nm and ':' not in nm
        p=b[(w(20)|w(22)<<16):][:w(16)]; p=bytes(c^e[2] for c in p)
        if w(0)==0x9595:
            r,u=unrle(p,w(18))
            if len(r)!=w(18) or u!=len(p): bad+=1
        else: r=p
        open(os.path.join(out,tag,nm),'wb').write(r); names.append('%s:%d'%(nm,len(r)))
    print(ascii(f),tag,n,'fichiers, RLE douteux:',bad); print('  ',' '.join(names))
