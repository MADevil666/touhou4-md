"""Textes du jeu -> src/lang_data.c/.h. Dialogues : gen/dialogues.py -> src/dlg_data.c. Lancer apres gen/th04.py et gen/menu_fins.py."""
import os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
UI=[('B_CLR','Clear Bonus!!'),('B_STG','Stage Bonus'),('B_POW','Power Level x 50'),('B_DREAM','Dream Bonus'),('B_GRZ','Graze Count x 50'),('B_PTS','Point Items Collected x'),
 ('B_TMO','Boss timed out: x 0.0'),('B_L4','4 Initial Lives: x 0.7'),('B_L5','5 Initial Lives: x 0.5'),('B_L6','6 Initial Lives: x 0.3'),('B_C1','1 Continue Used: x 0.8'),('B_C2','2 Continues Used: x 0.6'),('B_C3','3 Continues Used: x 0.4'),
 ('B_Q0','Easy Rank: x 0.5'),('B_Q1','Normal Rank: x 1.0'),('B_Q2','Hard Rank: x 1.2'),('B_Q3','Lunatic Rank: x 1.4'),('B_TOT','Bonus Total'),('B_BOMB','Bomb Extend!!'),
 ('K_CONT','Continue?'),('K_YES','Yes'),('K_NO','No'),('K_CRED','Credits left: '),('K_OVER','GAME OVER'),
 ('X_INN','Cute Devil ~ Innocence'),('X_ALL','All Clear!!'),('X_REM','Player Rem. x 30000'),('X_REM6','Player Rem. x 10000')]      # Extra
# titre du niveau, musique du niveau, musique du boss (gen/lang/titres.txt)
import dialogues
from menu_textes import construire,cs,wrap,LAT
TI=[l.split('|') for l in open(ROOT+'/gen/lang/titres.txt',encoding='utf8').read().splitlines() if l and l[0]!='#']; assert [q[0]+q[1] for q in TI]==['%d%s'%(n,c) for n in range(1,10) for c in 'NMB']
ST=[[tuple((q[2] if v=='=' else v).replace('/','\n') for v in q[2:]) for q in TI[n:n+3]] for n in range(0,27,3)]
for t in ST:
    for c,q in enumerate(t):
        for v in q: assert len(q)==5 and max(map(len,v.split('\n')))<=(28 if not c else 25),q
    assert len({c for q in t[:2] for c in q[4] if ord(c)>126})<=30,t                                   # places des signes japonais (ovTile)
DP,DX=dialogues.construire(wrap,LAT)
M=construire(UI,ST,DX)                                 # textes des menus, traductions, accents et signes japonais (gen/lang/menu_*.txt)
dialogues.ecrire(DP,{**M['enc'],'jp':M['j12']},cs)
open(ROOT+'/src/lang_data.h','w',encoding='utf8',newline='\n').write(f'''// GENERE par gen/textes.py
#pragma once
#include <genesis.h>
#include "gfx_data.h"
enum {{ EN, FR, ES, PT, JP, N_LANG }};
enum {{ {", ".join(k for k,_ in M['ui'])}, N_TX }};
typedef struct {{ u8 c; u32 t[8]; }} Accent;
#define N_JP8 {M['n8']}
#define N_JP12 {M['n12']}
extern const char* const stage_titles[N_LANG][{len(ST)}][3];
extern const char* const ui_text[N_LANG][N_TX];
extern const Accent* const lang_acc[N_LANG];
extern const Page* const lang_dlg[N_LANG][7][8];
extern const u8 jp8[N_JP8][8], jp12[N_JP12][12];
''')
open(ROOT+'/src/lang_data.c','w',encoding='utf8',newline='\n').write('// GENERE par gen/textes.py\n#include "lang_data.h"\n'+M['acc']+M['jp']+'const Accent* const lang_acc[N_LANG] = {0,acc0,acc1,acc2,0};\n'
 +'const char* const stage_titles[N_LANG][%d][3] = {'%len(ST)+','.join('{'+','.join('{'+','.join(map(cs,s))+'}' for s in L)+'}' for L in M['st'])+'};\n'
 +'const char* const ui_text[N_LANG][N_TX] = {'+',\n'.join('{'+','.join(cs(t[i]) for _,t in M['ui'])+'}' for i in range(5))+'};\n')
