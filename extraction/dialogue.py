"""Dialogues de TH04 (_DMxx.TXT) : texte a commandes \\x (th04/main/dialog/dialog.cpp). -> parties, chacune une liste de (cote, visage, lignes, commandes)"""
import re
def load(b):
    parts=[]; cur=[]; i=0; face=[None,None]
    while i<len(b):
        c=b[i]
        if c<=32 or c==0xA0: i+=1; continue
        if c==0x5C:
            m=re.match(rb'\\(#|\$|[a-zA-Z=][^\r\n\\]*)',b[i:]); t=m.group(1); i+=m.end()
            if t==b'#': parts.append(cur); cur=[]
            else: cur.append(('cmd',t.decode('cp932')))
            continue
        if c in b'01':
            side=c-48; i+=1; raw=b''; lines=[]; stop=False; end=False
            while i<len(b) and not stop:
                c=b[i]
                if c==0x5C:
                    k=b[i+1:i+2].lower(); i+=2
                    if k==b'n': lines.append(raw); raw=b''
                    elif k in(b'$',b'#'): stop=True; end=k==b'#'
                    elif k==b'=': m=re.match(rb'\d*',b[i:]); face[side]=int(m.group() or 1); i+=m.end()
                    elif k==b'g' and b[i:i+1]==b'a': m=re.match(rb'a(\d*)',b[i:]); raw+=b'{%d}'%int(m.group(1) or 0); i+=m.end()
                    else: m=re.match(rb'[^\r\n\\]*',b[i:]); cur.append(('cmd',(k+m.group()).decode('cp932'))); i+=m.end()
                elif c<=32: i+=1
                else: n=2 if 0x81<=c<=0x9F or 0xE0<=c<=0xFC else 1; raw+=b' ' if c==0xA0 else b[i:i+n]; i+=n
            lines.append(raw); cur.append((side,face[side],[l.decode('cp932').strip() for l in lines if l.strip()]))
            if end: parts.append(cur); cur=[]
            continue
        raise ValueError('octet inattendu %02x a %d'%(c,i))
    if cur: parts.append(cur)
    return parts
