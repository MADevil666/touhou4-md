"""Table des records de TH04 -> src/menu_records_data.* : fond HI01.PI (deux palettes), noms des rangs (HI_M.BFT) a l'echelle 1:1, symboles de l'alphabet."""
from menu_commun import *
import re
im,p=pi(rd('HI01.PI','JP/D1')); txt=np.zeros(im.shape,bool); txt[:84]=np.isin(im[:84],(6,7,8,1,2,3)); print('couleurs du haut',np.bincount(im[:84].ravel(),minlength=16)); u=LIN(p)[im]
r=[im[y,txt[y]] for y in range(84)]; fd=np.where(txt[...,None],np.nan,u); cn=np.nanmean(fd[:84],1); u[:84]=np.where(txt[:84,:,None],cn[:,None],u[:84]); x=lisse(INV(reduce(u,224,320)),26,2)
tit=txt.copy(); tit[44:]=False; cov=np.clip(reduce(tit.astype(float)[...,None],224,320)*2.2,0,1); x=x*(1-cov)+np.array(p[7],float)*cov          # titre a mi-taille, traits renforces ; noms a l'echelle 1:1
for cx,x0,x1 in((80,100,300),(240,380,600)):
    m=txt[44:84,x0:x1]; ys,xs=np.nonzero(m); m=m[ys.min():ys.max()+1,xs.min():xs.max()+1]; X=cx-m.shape[1]//2; x[27:27+m.shape[0],X:X+m.shape[1]]=np.where(m[...,None],np.array(p[8],float),x[27:27+m.shape[0],X:X+m.shape[1]])
w=np.ones((224,320)); w[:40]=4; qi,qa,qp=quant(grain(x,4),2,fixed=[tuple(p[7]),tuple(p[8])],seed=2); b=Bank(); m=amap(b,qi,qa)
rk,rp,_=bfnt(rd('HI_M.BFT','D1')); print('rangs',np.unique(rk),rp); rt=[]
for r in range(5):
    q=np.concatenate([rk[2*r],rk[2*r+1]],1); o=np.array([0,0,15]+[0]*4+[14]+[0]*6+[1,0])[q]; rt+=[o[y:y+8,x_:x_+8] for y in(0,8) for x_ in range(0,128,8)]
G="""
.##.##..|...####.|...#....|...#....|....#...|..####..|...##...
#######.|...#..#.|...#....|..##....|....##..|.####.#.|.######.
#######.|...#..#.|#######.|.######.|.######.|####..#.|.######.
#######.|...#..#.|.#####..|#######.|#######.|####.##.|########
.#####..|.###.##.|..###...|.######.|.######.|##.#..#.|.######.
..###...|####.##.|.##.##..|..##....|....##..|.#....#.|.######.
...#....|.##.....|.#...#..|...#....|....#...|..####..|...##...
........|........|........|........|........|........|........
""".strip().split('\n')
END=["####..........#.","#.............#.","#....####...###.","###..#..#..#..#.","#....#..#..#..#.","#....#..#..#..#.","####.#..#...###.","................"]
ALL=["..#....#..#.....","..#....#..#.....",".#.#...#..#.....",".#.#...#..#.....",".###...#..#.....","#...#..#..#.....","#...#..#..#.....","................"]
mis={chr(int(q[1])):q for q in re.finditer(r'ENCODING (\d+)\n(?:.*\n){2}BBX (\d+) (\d+) (-?\d+) (-?\d+)\nBITMAP\n((?:[0-9A-F]+\n)*)ENDCHAR',open(ROOT+'/gen/fonts/misaki_gothic.bdf').read())}
def kj(c): q=mis[c]; o=['........']*8; t=6-int(q[5])-int(q[3]); [o.__setitem__(t+i,format(int(l[:2],16)>>int(q[4]),'08b').replace('0','.').replace('1','#')) for i,l in enumerate(q[6].split())]; return o
bm=[[r.split('|')[i] for r in G] for i in range(7)]+[[r[:8] for r in END],[r[8:] for r in END],[r[:8] for r in ALL],[r[8:] for r in ALL]]+[kj(c) for c in '\u70b9\u5922\u5f3e']
def shadow(b):
    g=np.pad(np.array([[c=='#' for c in r] for r in b]),((1,0),(1,0))); return np.where(g[1:,1:],15,np.where(g[1:,:-1]|g[:-1,1:]|g[:-1,:-1],1,0))
gl=[shadow(q) for q in bm]+[np.full((8,8),2)]                    # le dernier : case pleine du curseur
P=[tuple(int(v) for v in c) for c in p]; print('HI01',P)
D=[('u32','hi_tiles',tw(b.t),'0x%08X',8),('u16','hi_map',m,'0x%04X'),('u16','hi_pal',fl([PAL(q) for q in qp]),'0x%04X'),('u32','hi_glyphs',tw(gl),'0x%08X',8),('u32','hi_rank',tw(rt),'0x%08X',8),('u16','hi_cols',PAL([P[2],P[7],P[14],P[8]]),'0x%04X')]
ecrire('menu_records',D,f'#define N_HITILES {len(b.t)}\n#define N_HIGLYPHS {len(gl)}\n'); assert 16+len(b.t)+len(gl)+32<1400
if len(sys.argv)>1: Image.fromarray(rendu(qi,qa,qp)).resize((960,672),0).save(sys.argv[1])
