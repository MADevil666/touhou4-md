# MDT4 - adaptation Megadrive de Touhou 4 (Lotus Land Story)

Même démarche que MDT5 (Touhou 5, terminé) : jeu réécrit en C et assembleur 68000, données converties depuis l'original. `sourcepc98` (patch anglais) et `sourcejp` (japonais) ne sont jamais modifiés.

## État au 2026-12-25
**Le jeu est complet, du logo au générique** : six niveaux, Extra, menus, records, salle de musique, neuf fins, démos avec les quatre types de tir (Reimu A et B, Marisa A et B) : ennemis, fleur (mini-boss) et Orange, Kurumi (mini-boss puis boss), le mini-boss du niveau 3 puis Elly et sa faux (`src/boss3.h`), dialogues, bombe, objets, bonus, continues, musiques. `build.bat` -> `mdt4.bin` (`build.bat data` régénère les données ; `bash mk.sh` compile en n'affichant que les erreurs). SGDK et BizHawk sont dans `%USERPROFILE%\Touhou5\tools` (variables `GDK`, `BIZHAWK`).

- `gen/th04.py` graphismes et niveaux, `shots.py` tirs, `bombs.py`, `hud.py`, `overlay.py`, `textes.py`, `music.py`.
- `src/main.c` moteur ; `danmaku.h` tirs ennemis et difficulté dynamique ; `boss1.h` et `boss2.h` niveaux 1 et 2 ; `items.h`, `bonus.h`, `bomb.h` ; `explosion.h` explosions des boss et mini-boss ; `dialogue.h` les deux boîtes de dialogue ; `oeil.h` écran de chargement (`gen/oeil.py`).
- `bash test/run.sh niveau mid boss bombe mort reel orange:0:PHASE=3` : essais BizHawk (six à la fois, huit au total avec les autres sessions) ; `test/planches.py` assemble les captures. Modes ajoutés : `tirs` (les dix puissances), `suite` (du mini-boss au boss) ; variables `STADE` (1 ou 2), `PERSO` (0 à 3), `PAS`.
- Menus : `src/menu.h` et `menu_*.h`, données par `gen/menu_*.py` (`menu_fins.py` avant `textes.py`) ; essais `menu_choix`, `menu_options`, `menu_musique` (`SUITE=1/3/9` : morceaux), `menu_fin`, `menu_oeil`, `menu_pause`, `menu_over`, `menu_perdu6`... dans `test/menus.lua`. Salle de musique : `src/salle.h` et `salle.s`, repris de MDT5 (polygones calculés en tâche de fond) ; `python test/polygones.py` compare le tracé à un remplissage exact (module `unicorn`). `SKIP=1` (par défaut) va droit au niveau, `SKIP=2` garde les fins, `SKIP=0` comme sur console.
- Boss : `src/boss1.h` à `boss6.h`, `bossx.h` (Extra). Essais `orange` (niveaux 1 à 6, avec `PHASE`), `extra` (`SOEUR=9` ou `10`), `finir`.
- Langues : `gen/dialogues.py` (dialogues, avec `gen/lang/dialogues.txt` : traductions par numéro de texte anglais, liste donnée par `python gen/dialogues.py`), `gen/lang/titres.txt` (niveaux et musiques), `gen/lang/menu_ui.txt` (menus, bonus, continue). Le japonais vient des fichiers d'origine. Essai : `bash test/run.sh texte:f3:STADE=3,LG=1` (une capture par page ; `dia` : l'ouverture et l'éclair ; `explo` : les explosions d'un boss, `midmort` : celles du mini-boss et du joueur ; LG 0 anglais, 1 français, 2 espagnol, 3 portugais, 4 japonais).
- Démos : `gen/demos.py`, `src/demo_data.h`, `test/demo.sh`, `test/demofix.sh`.
- Cadence : trois salves par cycle de 18 images (une toutes les 6), relu dans `th04_main.asm` ; le portage tirait deux fois trop vite avant le 2026-12-25.
- Reste à faire : partie complète jouée par une personne, écoute (basses PSG de Gengetsu et de Yuuka au niveau 6, générique, batterie du niveau 3), relecture des traductions, choix d'alléger ou non les deux dernières phases les plus lentes.
- Vitesse, mesurée le 2026-12-25 : une boulette coûte environ 400 cycles. `bullets.s` a deux boucles : la seconde, sans test de chevauchement, sert dès qu'il n'y a plus de sprite libre. Les ennemis courants sont traités dans `enemies.s`. Au plus 240 boulettes à partir du niveau 4 (et partout en Hard et Lunatic). Images perdues en Normal : dernière phase de Yuuka au niveau 6 et de Gengetsu 31 %, vagues denses de l'Extra jusqu'à 32 %, du niveau 4 jusqu'à 22 %, Reimu phase 4 18 %, Yuuka du niveau 5 14 %. Après une optimisation, les quatre démos doivent donner les mêmes morts et les mêmes scores (`test/demo.sh`).
- Vitesse, suite (2026-12-25), reprise de l'optimisation v1.2 de MDT5 : `xy_tab` (`bullets.s`, servie aussi à `shots.s`) donne case, décalage et coordonnée de sprite sans calcul ; effacement de carte déroulé ; `enHi`, `itHi`, `bmHi`, `pnK` évitent de parcourir les tableaux vides ; `divu` au lieu des divisions 32 bits. En plus ici : chemin court dans `youngUpdate`. Images perdues avant -> après, niveaux joués en entier (tir tenu, joueur immobile et invincible, puissance 128), chiffres qui remplacent ceux de la ligne précédente : Normal 2,3 -> 1,1 %, Lunatic 3,0 -> 1,6 % ; les plus lourds en Normal : niveau 6 5,8 -> 3,8 %, Extra 5,7 -> 2,6 % ; dernière phase de Yuuka (niveau 6) 32 -> 23 %, de Gengetsu 30 -> 20 %. `dbg[5]` repart de zéro à l'arrivée d'un boss : additionner image par image, pas fin moins début. Plan des boulettes, sprites et scores identiques image par image à l'ancienne version sur les 7 niveaux et leurs boss (étincelles à part : elles sont sautées quand l'image précédente est pleine, donc il y en a plus).
- Vitesse, troisième série (2026-12-25), reprise de MDT5 (état de 15 h 22) : boucle à part dans `bullets.s` (`.Mloop`) pour les kunais, croix et étoiles quand il n'y a plus de sprite, avec la table `ktab` tenue par `ktSet` ; `young_fast` (boulettes jeunes en assembleur ; ici `Young` fait 14 octets et les rebonds sont `turn` 2, 4 et 8) ; `cDotAt`/`DOT4` pour les cercles et anneaux. Images perdues avant -> après, niveaux entiers : Normal 1,10 -> 1,05 %, Lunatic 1,59 -> 1,48 % ; gain faible car MDT4 a peu de kunais. Images identiques à la version précédente sur 14 cas (niveaux et boss). **Mémoire vive** : `_bend` ne doit pas dépasser environ 0xFFE200 (à 0xFFE6F0 la ROM ne démarre plus) ; `ktab` et `slotMap` sont donc limités à `NDIRK` = 2 familles, à augmenter si une troisième famille de kunais sert un jour.
- Vitesse, quatrième série (2026-12-25), reprise de MDT5 (ROM de 15 h 47) : `enemies.s` (`en_run`) avance les ennemis dont l'instruction de script est déjà lancée et rend au C (`enemiesRun`) ceux qui lisent leur script, sont touchés ou tirent. Propre à MDT4 : virages (`run` = 4, instructions 4, 5, 13 et 14, avec `ax`, `ay`), images de mort, laser de Marisa (une image sur deux). `runScript` remplit `run`, `dur`, `len`, `ax`, `ay` : à compléter pour toute nouvelle instruction longue ; la disposition d'`Enemy` est vérifiée à la compilation. `drawEnemies` est à part. Images perdues avant -> après : Normal 1,05 -> 1,00 %, Lunatic 1,48 -> 1,47 % (niveau 6 : les motifs du décor dépendent de la charge et tirent au hasard, d'où un écart d'une mesure à l'autre) ; Extra 2,5 -> 2,4 %. Images identiques sur 18 passages, laser de Marisa compris.
- Palettes : la 3 est toute blanche (`pal3` dans `gen/th04.py`) ; un sprite de la palette 2 dessiné avec elle (`SILH`) devient la silhouette d'une cible touchée. Ses places 13 et 14 servent aux boules 60 à 62 aux niveaux 4, 6 et Extra. Tout le reste du jeu utilise les palettes 0 à 2. Essai image par image : `test/run.sh touche:x:STADE=3,IMG=900`
- Fidélité (2026-12-25, après la v1.0) : tirs et règles relus contre ReC98, puis corrigés. Moteur : tous les tirs du joueur avancent et touchent à chaque image (`shotHalf` ne règle plus que le dessin), un point de dégât vaut 10 points, vitesses d'ennemis négatives (192 et plus), plus de limite aux boulettes qui ralentissent, zone de frôlement et contact comme l'original (d'abord frôlée, puis touchée ; rien pendant l'invincibilité), un tir né sur le joueur le touche (`onPlayer`), anneaux exacts (`RINGN`), table des objets, difficulté dynamique selon les vies, plafond du bonus d'effacement selon le rang. Motifs : voir l'historique des `boss*.h`. Restent différents, exprès : au plus 240 boulettes (400 avant le niveau 4 en Easy et Normal), Yuuka (niveau 6) réapparaît sur des positions multiples de 8 pixels à cause des lasers en tuiles, les étoiles superposées de Marisa en Hard ne sont créées qu'une fois. Images perdues v1.0 -> v1.1, niveaux entiers (`bash test/mesure.sh`, moins de deux minutes) : Normal 0,98 -> 1,65 %, Lunatic 1,40 -> 2,28 % ; dernière phase de Yuuka (niveau 6) 23 -> 27 % en Normal, de Gengetsu 19 -> 23 %.
- Essai d'un motif précis : `bash test/run.sh motif:x:STADE=4,PHASE=2,MOTIFS=0.5,DUREES=100.260,PAS=20,RANG=3` (Extra : `SOEUR=9` ou `10`, `SEEN` = compteur de séries).
- Musique, contrôle note par note (2026-12-25) : `python gen/mesures/notes.py dossier nom:G_xxx` cherche chaque note de la partition dans un enregistrement de `test/son.sh`. Aucune voie FM ne perd de note, en salle de musique (22 morceaux) comme en jeu (5 passages chargés) ; les relevés contiennent toutes les notes FM des `.M86` (lecture indépendante). Les quelques notes PSG signalées sont surtout des battements entre les deux voies à l'unisson. Corrigé dans `music.py` : notes PSG très douces en montée (volume 4 ou 5) qui étaient muettes (niveau 6, générique). Écarts voulus : PSG 3 dB plus bas que la FM par rapport à l'original, basses PSG sous 109 Hz une octave plus haut (68 notes chez Yuuka au niveau 6), cymbales coupées par les bruitages.

## `../mdt5` : copie de référence
Version 1.0 de MDT5 (commit b6ec974, 24 décembre 2026), pour ne plus dépendre du dossier MDT5 qui continue d'évoluer. Ne pas la modifier ; elle se compile seule et redonne la ROM v1.0 à l'octet près. Elle contient aussi ReC98 (`extraction/ref/ReC98`) et les relevés PMD (`megadrive/gen/journaux`).

## Extraction
- `dat.py` : les deux archives (`...ED.DAT` -> `data/D1`, menus et fins ; `....郷` -> `data/D2`, niveaux) ; japonais dans `data/JP`. Dans l'archive japonaise, un « RLE douteux » : `MIKO.EFC`, 2 octets en trop après une taille correcte.
- `gfx98.py` : inchangé (BFNT, MPN, CDG, PI). Prendre la palette du `.MPN` ; celle des BFNT a ses couleurs dans un autre ordre.
- `std.py` : niveaux, 7 fichiers lus sans anomalie ; `disasm()` désassemble les scripts d'ennemis.
- `dialogue.py` : dialogues, anglais et japonais.
- `planches.py` : planches de contrôle.

## Différences avec Touhou 5
- 2 personnages (Reimu, Marisa), chacun avec 2 types de tir (A, B), au lieu de 4 personnages.
- `.STD` : pas de titres en tête, sections non doublées, autres numéros d'instruction (machine virtuelle : `sub_155DD` de `th04_main.asm`, table `off_15B4D`). Un seul opérande de groupe (`count`, `delta`) au lieu d'éventail et de pile.
- Dialogues en texte à commandes `\x` au lieu du format binaire.
- Musiques `.M26` / `.M86` au lieu de `.M` / `.M2`.
- Sprites plus grands : bosses 64x80, 96x48, 96x64 (48x48 sur Megadrive dans MDT5).

| Niveau | Vagues | Ennemis | Boss |
|---|---|---|---|
| 1 | 105 | 246 | Orange |
| 2 | 76 | 337 | Kurumi |
| 3 | 319 | 583 | Elly |
| 4 | 294 | 444 | Marisa (avec Reimu) ou Reimu (avec Marisa) |
| 5 | 108 | 184 | Yuuka |
| 6 | 122 | 192 | Yuuka |
| Extra | 164 | 321 | Mugetsu, puis Gengetsu |

Référence : ReC98 (`../mdt5/extraction/ref/ReC98`), surtout `th04_main.asm` (boss encore en assembleur).
Musiques : relevés PMD déjà faits pour la salle de musique de MDT5 (`../mdt5/megadrive/gen/journaux/G_*.npz`).

## Ordre prévu
1. (fait) `gen/th04.py`, puis niveau 1 jouable (Reimu A, Orange) avec sa musique, essayé dans BizHawk.
2. (fait) Tirs et bombes des 4 types, niveaux 2 à 6 et Extra.
3. (fait) Titre, sélection, fins, générique, records, salle de musique.
4. (fait) Langues (`gen/lang/dialogues.txt`, `titres.txt`, `menu_*.txt`), sons mesurés (`test/son.sh`, `gen/mesures/suivi.py`), vitesse.
5. (fait) Slow Mode : règle de TH04, `24 + playperf + 8 x rang` boulettes, gardée telle quelle car les salves ont leur nombre d'origine (MDT5, aux salves réduites, a baissé son seuil). Démos : trajectoires recalculées par `test/demofix.sh`, à refaire si les règles, les tirs ou les niveaux changent (la ROM doit rejouer les quatre sans mort).
