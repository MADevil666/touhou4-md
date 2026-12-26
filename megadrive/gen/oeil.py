"""Images de chargement (EYE0 a EYE4.CDG et EYE.RGB, 384x176 : une par difficulte, montree au centre du terrain noir avant chaque niveau) -> src/oeil_data.c/.h
Echelle 7/12 du jeu : 224x102, posee dans 28x13 cases a partir de la rangee 7. Palette 3, couleur 1 = noir. python gen/oeil.py [apercu.png]"""
from menu_commun import *
r=np.frombuffer(open(ROOT+'/../extraction/data/D2/EYE.RGB','rb').read(),np.uint8)[:48].reshape(16,3)*17.; T=[]; M=[]; P=[]; N=[]; vue=[]
for k in range(5):
    x=INV(reduce(LIN(r)[cdg('EYE%d.CDG'%k,'D2')[0][1]],103,224)); o=np.zeros((104,224,3)); o[:103]=x; qi,qa,qp=quant(o,1,fixed=[(0,0,0)],seed=3)
    b=Bank(); b.add(np.ones((8,8),int)); m=amap(b,np.where(qi==0,1,qi),np.zeros((13,28),int)); N+=[len(T),len(b.t)]; T+=b.t; M+=m; P+=PAL(qp[0]); vue.append(rendu(qi,qa,qp))
assert max(N[1::2])<=464; print('chargement :',N[1::2],'tuiles')
ecrire('oeil',[('u32','oeil_tiles',tw(T),'0x%08X',8),('u16','oeil_map',M,'%d',28),('u16','oeil_pal',P,'0x%04X'),('u16','oeil_n',N,'%d')])
if len(sys.argv)>1: Image.fromarray(np.concatenate(vue).astype(np.uint8)).resize((672,1560),0).save(sys.argv[1])
