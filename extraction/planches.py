"""Planches de controle des sprites de TH04. Couleurs : palette du niveau (.MPN), pas celle des fichiers BFNT."""
import sys,os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from gfx98 import *
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'planches'); os.makedirs(OUT,exist_ok=True)
def sheet(files,out,W=960,bg=(70,40,90)):
    im=np.zeros((3000,W,3),np.uint8); im[:]=bg; y=h=0
    for f,st in files:
        a=bfnt(rd(f))[0]; p=mpn(rd('ST%02d.MPN'%st))[1]; x=0; y+=h; h=0
        for t in a:
            if x+t.shape[1]>W: x=0; y+=h; h=0
            m=t>0; im[y:y+t.shape[0],x:x+t.shape[1]][m]=p[t][m]; x+=t.shape[1]; h=max(h,t.shape[0])
    Image.fromarray(im[:y+h]).save(os.path.join(OUT,out))
if __name__=='__main__':
    sheet([(f,int(f[3])) for f in('ST00.BB1','ST00.BB2','ST01.BMT','ST02.BB2','ST03.BBT','ST03B21.BBT','ST04.BB2','ST05.BB1','ST06.BB1','ST06.BB2')],'boss.png')
    sheet([(f,0) for f in('MIKO.BFT','MARI.BFT','MIKO16.BFT','MIKO32.BFT')]+[('ST%02d.BFT'%i,i) for i in range(7)],'joueur_ennemis.png')
