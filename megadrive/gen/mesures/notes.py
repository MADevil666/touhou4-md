"""python notes.py dossier nom:G_xxx ... : cherche chaque note de la partition d'origine (FM et SSG) dans un enregistrement (test/son.sh), par l'energie a ses harmoniques, face au rendu PC-98.
Rend par voie le nombre de notes controlables, celles qui manquent (plus de 10 dB sous leur niveau habituel) et l'ecart median de la voie. DET=1 : liste des absentes."""
import sys,os; from rend import *; import music
H=441; N=4096
def spec(x):
    x=np.concatenate([np.zeros(N//2),x,np.zeros(N)]); n=(len(x)-N)//H; w=np.hanning(N); return np.array([np.abs(np.fft.rfft(x[i*H:i*H+N]*w)) for i in range(n)],np.float32)**2
def calage(x,y):                                   # decalage par tranche de 5 s, d'apres les attaques
    def att(v): e=np.sqrt(np.add.reduceat(v[:len(v)//220*220]**2,np.arange(0,len(v)//220*220,220))); d=np.maximum(0,np.diff(np.log(e+300))); return d-d.mean()
    a,b=att(x),att(y); L=2*max(len(a),len(b)); c=np.fft.irfft(np.fft.rfft(a,L)*np.conj(np.fft.rfft(b,L)),L)[:14000]; d0=int(np.argmax(c)); r=[]
    for i in range(0,len(b)-1000,1000): v=[(a[d0+i+e:d0+i+e+1000]*b[i:i+1000][:len(a[d0+i+e:d0+i+e+1000])]).sum() if d0+i+e>=0 else -9 for e in range(-12,13)]; r.append(d0+int(np.argmax(v))-12)
    return np.array(r or [d0])*220
def un(q):
    m,k=q.split(':')[:2]; w=f'{sys.argv[1]}/{m}/{m}.wav'; w=w if os.path.exists(w) else f'{sys.argv[1]}/{m}.wav'; x=load(w); ev,du,deb,L=music.releve(k); c0=np.concatenate([[0],np.cumsum(du)]); S=int(min(c0[-1],len(x)/44100-1))
    part=[10**(-3/20)*ref(k,S,0x3f),10**(-6/20)*ref(k,S,0x1c0),10**(-2/20)*ref(k,S,0x200)]; y=sum(part); d=calage(x,y); S=min(S,int((len(x)-d.max())/44100)-1,int(os.environ.get('SEC') or 999)); y=y[:S*44100]; x=x[:d.max()+(S+1)*44100]; part=[u[:S*44100] for u in part]; A,B=spec(x),spec(y); C=[spec(part[0]),spec(part[1]),spec(part[2])]; notes=[]
    cur={}
    for t in range(len(ev)):
        for g,p,v in ev[t]:
            if g=='on':
                e=v[0]; mul=min((e[o]&15 or .5) for o in range(4) if music.CARR[e[20]&7]&music.CAR[o]); f=(v[2]&2047)*2.**((v[2]>>11)-21)*7670454/144*mul
                if ('F',p) in cur: notes.append(cur.pop(('F',p))+(c0[t],))
                cur['F',p]=('FM%d'%(p+1),c0[t],f)
            elif g=='off' and ('F',p) in cur: notes.append(cur.pop(('F',p))+(c0[t],))
            elif g=='ssg':
                a=cur.get(('S',p)); f=music.CLK/16/max(1,v[1])
                if a and (v[0]==0 or abs(f/a[2]-1)>.04): notes.append(cur.pop(('S',p))+(c0[t],)); a=None
                if v[0] and not a: cur['S',p]=('PSG%d'%(p+1),c0[t],f)
    R={}
    for v,t,f,z in notes:
        if z-t<.03 or z>S-1 or f<60: continue
        s=int(d[min(len(d)-1,int(t//5))])/H; i=int((t+min(.04,(z-t)/2))*44100/H); n=max(1,min(12,int((z-t)*100)-3)); h=[f*j for j in range(1,9) if f*j<7000]; tot=pr=ri=0.
        for g in h:                                 # seulement les harmoniques ou cette famille (FM ou PSG) domine l'original
            b=int(round(g*N/44100)); w=slice(max(0,b-1),b+2); r=B[i:i+n,w].sum(); own=C[v[0]=='P'][i:i+n,w].sum()
            if own<.6*r: continue
            j=int(round(i+s)); q=max(A[j+e:j+e+n,w].sum() for e in(-1,0,1)) if j>1 else 0; tot+=r; pr+=q
        if tot>1e8*n: R.setdefault(v,[]).append((t,f,10*np.log10((pr+1)/tot)))
    for t in range(len(ev)):                        # batterie : energie des 60 ms qui suivent la frappe, dans les cases ou elle domine
        for g,p,v in ev[t]:
            if g!='bat' or c0[t]>S-1: continue
            i=int(c0[t]*44100/H)+2; s=int(d[min(len(d)-1,int(c0[t]//5))])/H; j=int(round(i+s)); r=B[i:i+5,3:600].sum(0); own=C[2][i:i+5,3:600].sum(0); k_=own>.7*r
            if k_.sum()<8: continue
            q=max(A[j+e:j+e+5,3:600].sum(0)[k_].sum() for e in(-1,0,1)); n_='+'.join(str(b) for b in range(11) if v[0]>>b&1); R.setdefault('BAT'+n_,[]).append((c0[t],0,10*np.log10((q+1)/r[k_].sum())))
    o=[]
    for v in sorted(R):
        a=np.array(R[v]); g=np.median(a[:,2]); k_=a[:,2]<(g-10 if v[0]!='B' else g-6); o.append('%s %d/%d (%+.1f dB)'%(v,k_.sum(),len(a),g))
        if os.environ.get('DET'): o.append('['+' '.join('%.2fs:%.0fHz:%+.0f'%tuple(u) for u in a[k_][:25])+']')
    return '%-9s %3ds calage %d a %d ms | absentes : '%(m,S,d.min()/44.1,d.max()/44.1)+' ; '.join(o)
if __name__=='__main__':
    with ThreadPoolExecutor(4) as e:
        for l in e.map(un,sys.argv[2:]): print(l,flush=True)
