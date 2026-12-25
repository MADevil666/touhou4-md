"""Decode ST0x.STD de TH04 : sections de carte, vitesses, scripts d'ennemis, vagues.
Differences avec TH05 : pas de titres en tete, numeros de section non doubles, autres numeros d'instruction (ReC98 : th04/formats/std.cpp, sub_155DD)."""
# longueur de chaque instruction, operandes compris (table off_15B4D de th04_main.asm)
LEN={0:1,1:4,2:2,3:3,4:5,5:7,6:2,7:5,8:5,9:3,10:2,11:2,12:2,13:2,14:4,16:6,17:1,18:3,19:3,20:2,
     32:1,33:11,34:2,35:5,36:2,37:2,38:2,39:2,40:2,41:2,42:2,43:1,44:2,45:1,46:1,48:2,
     128:3,129:3,130:1,131:1,132:1,133:3,134:2,135:2,136:1,137:1,138:5,139:5,140:1,141:1,142:2,143:2}
def load(b):
    """-> sections, vitesses, scripts, vagues [(image, [(script, x, y, objet)])], reste"""
    p=2; n=b[p]; sec=list(b[p+1:p+1+n]); p+=1+n
    n=b[p]; spd=list(b[p+1:p+1+n]); p+=1+n
    n=b[p]; p+=1; sc=[]
    for i in range(n): l=b[p]; sc.append(b[p+1:p+1+l]); p+=1+l
    p+=1; w=[]
    while p+1<len(b):
        f=b[p]|b[p+1]<<8
        if f==0: p+=2; break
        k=b[p+2]; p+=3; g=[]
        for i in range(k): e=b[p:p+8]; s=lambda o:int.from_bytes(e[o:o+2],'little',signed=True); g.append((e[0],s(1),s(3),e[5])); p+=8
        w.append((f,g))
    return sec,spd,sc,w,b[p:]
def disasm(s):
    p=0; r=[]
    while p<len(s):
        n=LEN.get(s[p])
        if n is None: raise ValueError('instruction inconnue %d a %d'%(s[p],p))
        r.append((p,s[p],s[p+1:p+n])); p+=n
    return r,p-len(s)
