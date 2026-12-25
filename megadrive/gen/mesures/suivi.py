"""python suivi.py dossier nom:G_xxx ... : suit un enregistrement complet (test/son.sh) face au rendu PC-98, reprise de boucle comprise, par tranches de 5 s : calage (ms), ecart de niveau (dB) et ressemblance du spectre (quart de ton) ; signale les tranches anormales.
Demi-tons : la bonne hauteur doit gagner partout."""
import sys; from rend import *; from scipy.signal import stft
H=882; N=4096; ED=55*2**(np.arange(0,24*6.3)/24)
def sp(x): f,t,Z=stft(x,44100,nperseg=N,noverlap=N-H,boundary=None); P=abs(Z)**2; ix=np.searchsorted(ED,f)-1; ok=(ix>=0)&(f<ED[-1]); M=np.zeros((len(ED),P.shape[1])); np.add.at(M,ix[ok],P[ok]); return M[M.sum(1)>0]
def un(q):
    m,k=q.split(':'); x=load(f'{sys.argv[1]}/{m}/{m}.wav'); T=journal(k)[1]; S=int(min(T,len(x)/44100)); y=10**(-3/20)*ref(k,S,0x3f)+10**(-6/20)*ref(k,S,0x1c0)+10**(-2/20)*ref(k,S,0x200)
    A,B=sp(x),sp(y); a,b=np.log(A+1e3),np.log(B+1e3); z=lambda v:v-v.mean(1,keepdims=True); L=a.shape[1]+1500; c=np.fft.irfft((np.fft.rfft(z(a),L)*np.conj(np.fft.rfft(z(b[:,:1500]),L))).sum(0),L)[:1500]; d=int(np.argmax(c)); n=min(a.shape[1]-d,b.shape[1])-60; W=250; r=[]
    for i in range(0,n-W,W):
        u=z(b[:,i:i+W]); v=[(z(a[:,max(0,d+i+e):max(0,d+i+e)+W])*u).sum() if d+i+e>=0 else -1e99 for e in range(-40,41)]; e=int(np.argmax(v))-40; p=a[:,d+i+e:d+i+e+W]; g=10*np.log10(A[:,d+i+e:d+i+e+W].sum()/max(1,B[:,i:i+W].sum()))
        pm,bm=p.mean(1),b[:,i:i+W].mean(1); sh=[np.corrcoef(np.roll(bm,2*s),pm)[0,1] for s in range(-6,7)]; r.append((i/50,e*20,g,np.corrcoef(p.ravel(),b[:,i:i+W].ravel())[0,1],int(np.argmax(sh))-6))
    r=np.array(r); g0=np.median(r[:,2]); mal=[t for t in r if abs(t[1]-np.median(r[:,1]))>60 or abs(t[2]-g0)>2 or t[3]<np.median(r[:,3])-.15 or t[4]]
    return '%-9s %3.0f s suivies (partition : %3.0f s, deux passages) | niveau %+.1f dB, de %+.1f a %+.1f | ressemblance %.2f, mini %.2f | calage %+d a %+d ms | tranches anormales : %s'%(m,n/50,T,g0,(r[:,2]-g0).min(),(r[:,2]-g0).max(),np.median(r[:,3]),r[:,3].min(),r[:,1].min(),r[:,1].max(),' '.join('%ds(%+dms %+.1fdB %.2f %+d)'%(t[0],t[1],t[2]-g0,t[3],t[4]) for t in mal) or 'aucune')
with ThreadPoolExecutor(4) as e:
    for l in e.map(un,sys.argv[2:]): print(l,flush=True)
