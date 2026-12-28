# Touhou 4: Lotus Land Story — Mega Drive port

*[Version française plus bas](#touhou-4--lotus-land-story--portage-mega-drive).*

Unofficial Mega Drive / Genesis port of **Touhou Gensokyo ~ Lotus Land Story** (東方幻想郷), the fourth Touhou game, made by
**ZUN** for the NEC PC-98 (1998). Hobby project, non-commercial.

The whole game is here: six stages, the Extra stage, Reimu and Marisa with two shot types each, four difficulty levels, all nine
endings, the 22-tune music room, the title screen demos and **five languages** (English, French, Spanish, Brazilian Portuguese, Japanese).

The ROM is available in the repository's [*Releases*](https://github.com/MADevil666/touhou4-md/releases/latest)
and on [itch.io](https://madevil666.itch.io/touhou-4). Version 1.2.2 has been
tested in the BizHawk emulator, at 60 Hz, and tried on a real Wondermega. 50 Hz has not been tested.

**[Illustrated guide](https://claude.ai/artifact/PoT7LByNV59UkPAMQwYE6i)**: the game, how to play, languages, charts, how the port works, and what had to be adapted
(also [in French](https://claude.ai/artifact/XJpaA5SMYH1c4nsBCeQXUW)).

This repository contains **only the port's tools and source code**, plus its French, Spanish and Portuguese translations: no
file, graphics or music from the original game. To build it, you need the original game and to regenerate the data (see below).

See also the port of the fifth game: [touhou5-md](https://github.com/MADevil666/touhou5-md), whose engine this one is based on.

## Version history

### v1.2.2 (28 December 2026)

- Hidden bullets: when too many bullets overlapped, some stayed invisible but could still hit you. Bullets close to your character now have display priority: almost none are hidden around it any more
- Farther away, when the console runs out of sprites, overlapping bullets are shown one frame out of two, so they may flicker a little
- Same patterns, no bullets removed. In exchange, a little more slowdown: 1.7% of frames dropped on Normal and 2.5% on Lunatic (1.3% and 2.0% in v1.2.1)

### v1.2.1 (27 December 2026)

- Menus, options and character select: text redrawn to be readable; unselected portraits fully dimmed
- Screen changes: no more garbage frames when a game or a demo starts, and no more white flash when returning to the title
- ZUN Soft logo: appears after 1.7 seconds of music as on PC-98, instead of 6

### v1.2 (26 December 2026)

- Bullets of Yuuka, Marisa and Reimu that were too fast or too slow: fixed. Original shapes and colours
- Bosses: original explosions, white flash when hit, entrance effects
- Two-box dialogue, with text appearing progressively
- Loading, pause and game over screens, endings with their scenery, ZUN Soft logo music
- Music room: all 22 titles at once, the sixteen polygons and the starry sky
- End-of-game bonuses, Skill Verdict and the way to the bad ending as on PC-98
- Less slowdown: 1.3% of frames dropped on Normal and 2.1% on Lunatic

### v1.1 (25 December 2026)

- Patterns of almost every boss fixed: aim, speeds, angles and rings
- Bosses last longer: the player's shots did too much damage when many were on screen
- Scoring, grazing and rising difficulty as on PC-98
- Title screen demos recalculated
- In exchange, a little more slowdown: 1.7% on Normal and 2.3% on Lunatic (1.0% and 1.4% in v1.0)

### v1.0 (25 December 2026)

- First public version, with the whole game

## Credits

- Original game, graphics and music: **ZUN** (Amusement Makers, 1998). All rights to the game belong to its author.
- English texts: from the English fan translation patch of the PC-98 game.
- Mega Drive port, French, Spanish and Portuguese texts: MADevil, with the help of an AI assistant (Claude).
- [ReC98](https://github.com/nmlgc/ReC98) (nmlgc), the reconstructed source code of the PC-98 games: the reference for patterns, speeds, hitboxes and scoring.
- [SGDK](https://github.com/Stephane-D/SGDK) (Stephane Dallongeville). `src/drv_xgm2.s` and `gen/pilote/` are a modified version of its XGM2 sound driver.
- PMDWin (C60, based on PMD by M. Kajihara), used to log the music.
- Fonts: k8x12 and Misaki (Num Kadoma, [littlelimit.net](https://littlelimit.net/)).
- SEGA and Mega Drive are trademarks of SEGA.

## How it works

The PC-98 has an x86 processor and the Mega Drive a 68000, so the original program cannot run on the console. The game was rewritten in C and
68000 assembly. Its logic works in the original's own units, and the display is scaled to 7/12 at the last moment. Graphics, stage scripts, music
and texts are converted from the original files by Python scripts.

| Folder | Contents |
|---|---|
| `extraction/` | readers for the original archives and formats (`.DAT`, BFNT, MPN, CDG, PI, stage scripts, dialogue) |
| `megadrive/gen/` | converters: graphics, endings, texts, music (PMD → XGM2), sound effects, demos |
| `megadrive/gen/lang/` | French, Spanish and Portuguese translations |
| `megadrive/gen/pilote/` | modified XGM2 sound driver |
| `megadrive/src/` | the game (SGDK): `main.c`, bullets `bullets.s`, enemies `enemies.s`, player shots `shots.s`, bosses `boss*.h`, menus and endings `menu*.h` |
| `megadrive/test/` | automated tests in BizHawk (stages, bosses, endings, menus, languages, sound) |

Detailed technical notes are in [`megadrive/README.md`](megadrive/README.md) (in French).

## Building

- Windows with Git Bash, Python 3 with `numpy`, `scipy`, `Pillow`; [SGDK 2.11](https://github.com/Stephane-D/SGDK) (path in the `GDK` variable);
  BizHawk for sound effects and tests (path in `BIZHAWK`); a copy of [ReC98](https://github.com/nmlgc/ReC98) (path in `REC98`).
- The game with its English patch in `sourcepc98/`, and the Japanese game in `sourcejp/`.

1. `python extraction/dat.py sourcepc98 extraction/data` and `python extraction/dat.py sourcejp extraction/data/JP`
2. Music logs (`megadrive/gen/journaux/*.npz`): build `journal.cpp` with PMDWin, modified by `pmdwin.patch`, run it on each music file, then run `relever.py`.
3. Sound effects: `python gen/sfx.py`, from `megadrive/`.
4. `build.bat data` converts everything and produces `mdt4.bin`; `build.bat` alone only recompiles.

---

# Touhou 4 : Lotus Land Story — portage Mega Drive

Portage Mega Drive non officiel de **Touhou Gensokyo ~ Lotus Land Story** (東方幻想郷), le quatrième Touhou, créé par **ZUN** sur
NEC PC-98 (1998). Projet d'amateur, sans but commercial.

Le jeu est complet : six niveaux, le niveau Extra, Reimu et Marisa avec deux types de tir chacune, quatre difficultés, les neuf
fins, la salle de musique et ses 22 morceaux, les démos de l'écran-titre et **cinq langues** (anglais, français, espagnol, portugais du Brésil, japonais).

La ROM est dans les [*Releases*](https://github.com/MADevil666/touhou4-md/releases/latest) du dépôt
et sur [itch.io](https://madevil666.itch.io/touhou-4). La version 1.2.2 a été testée
dans l'émulateur BizHawk, en 60 Hz, et essayée sur une vraie Wondermega. Le 50 Hz n'a pas été essayé.

**[Guide illustré](https://claude.ai/artifact/XJpaA5SMYH1c4nsBCeQXUW)** : le jeu, comment jouer, les langues, des graphiques, le fonctionnement du portage et ce qu'il a fallu adapter
(aussi [en anglais](https://claude.ai/artifact/PoT7LByNV59UkPAMQwYE6i)).

Ce dépôt contient **seulement les outils et le code source du portage**, avec ses traductions française, espagnole et portugaise : aucun
fichier, graphisme ni musique du jeu d'origine. Pour compiler, il faut le jeu d'origine et régénérer les données (voir plus bas).

Voir aussi le portage du cinquième jeu : [touhou5-md](https://github.com/MADevil666/touhou5-md), dont le moteur a servi de base à celui-ci.

## Historique des versions

### v1.2.2 (28 décembre 2026)

- Boulettes cachées : quand trop de boulettes se superposaient, certaines restaient invisibles mais pouvaient toucher. Celles qui sont proches du personnage sont maintenant affichées en priorité : presque plus aucune n'est cachée autour de lui
- Plus loin, quand la console n'a plus de sprites, les boulettes superposées s'affichent une image sur deux : elles peuvent clignoter un peu
- Mêmes motifs, aucune boulette retirée. En échange, un peu plus de ralentissements : 1,7 % d'images perdues en Normal et 2,5 % en Lunatic (1,3 % et 2,0 % en v1.2.1)

### v1.2.1 (27 décembre 2026)

- Menus, options et choix du personnage : textes redessinés pour être lisibles ; portraits non choisis entièrement assombris
- Passages d'un écran à l'autre : plus d'images parasites au début d'une partie ou d'une démo, plus d'éclair blanc au retour au titre
- Logo ZUN Soft : il arrive après 1,7 seconde de musique comme sur PC-98, au lieu de 6

### v1.2 (26 décembre 2026)

- Boulettes de Yuuka, Marisa et Reimu qui allaient trop vite ou trop lentement : corrigées. Formes et couleurs d'origine
- Boss : explosions d'origine, silhouette blanche quand ils sont touchés, effets d'arrivée
- Dialogues à deux boîtes, avec le texte qui s'affiche peu à peu
- Écrans de chargement, de pause et de game over, fins avec leur décor, musique du logo ZUN Soft
- Salle de musique : les 22 titres à la fois, les seize polygones et le ciel étoilé
- Bonus de fin de partie, Skill Verdict et passage à la mauvaise fin comme sur PC-98
- Moins de ralentissements : 1,3 % d'images perdues en Normal et 2,1 % en Lunatic

### v1.1 (25 décembre 2026)

- Motifs de presque tous les boss corrigés : visée, vitesses, angles et anneaux
- Boss plus résistants : les tirs du joueur faisaient trop de dégâts quand il y en avait beaucoup à l'écran
- Points, frôlement et montée de la difficulté comme sur PC-98
- Démos de l'écran-titre recalculées
- En échange, un peu plus de ralentissements : 1,7 % en Normal et 2,3 % en Lunatic (1,0 % et 1,4 % en v1.0)

### v1.0 (25 décembre 2026)

- Première version publique, avec le jeu complet

## Crédits

- Jeu, graphismes et musiques d'origine : **ZUN** (Amusement Makers, 1998). Tous les droits sur le jeu appartiennent à son auteur.
- Textes anglais : ceux du patch de traduction amateur du jeu PC-98.
- Portage Mega Drive, textes français, espagnols et portugais : MADevil, avec l'aide d'un assistant IA (Claude).
- [ReC98](https://github.com/nmlgc/ReC98) (nmlgc), code source reconstitué des jeux PC-98 : la référence pour les motifs, vitesses, zones de contact et scores.
- [SGDK](https://github.com/Stephane-D/SGDK) (Stephane Dallongeville). `src/drv_xgm2.s` et `gen/pilote/` sont une version modifiée de son pilote sonore XGM2.
- PMDWin (C60, d'après PMD de M. Kajihara), pour relever les musiques.
- Polices : k8x12 et Misaki (Num Kadoma, [littlelimit.net](https://littlelimit.net/)).
- SEGA et Mega Drive sont des marques de SEGA.

## Fonctionnement

Le PC-98 a un processeur x86 et la Mega Drive un 68000 : le programme d'origine ne peut pas tourner sur la console. Le jeu a donc été réécrit en C et
en assembleur 68000. Sa logique travaille dans les unités de l'original, et l'affichage est réduit à 7/12 au dernier moment. Graphismes, scripts des
niveaux, musiques et textes sont convertis depuis les fichiers d'origine par des scripts Python.

| Dossier | Contenu |
|---|---|
| `extraction/` | lecture des archives et formats d'origine (`.DAT`, BFNT, MPN, CDG, PI, scripts de niveau, dialogues) |
| `megadrive/gen/` | convertisseurs : graphismes, fins, textes, musiques (PMD → XGM2), bruitages, démos |
| `megadrive/gen/lang/` | traductions française, espagnole et portugaise |
| `megadrive/gen/pilote/` | pilote sonore XGM2 modifié |
| `megadrive/src/` | le jeu (SGDK) : `main.c`, boulettes `bullets.s`, ennemis `enemies.s`, tirs du joueur `shots.s`, boss `boss*.h`, menus et fins `menu*.h` |
| `megadrive/test/` | essais automatiques dans BizHawk (niveaux, boss, fins, menus, langues, son) |

Les notes techniques détaillées sont dans [`megadrive/README.md`](megadrive/README.md).

## Compiler

- Windows avec Git Bash, Python 3 avec `numpy`, `scipy`, `Pillow` ; [SGDK 2.11](https://github.com/Stephane-D/SGDK) (chemin dans la variable `GDK`) ;
  BizHawk pour les bruitages et les essais (chemin dans `BIZHAWK`) ; une copie de [ReC98](https://github.com/nmlgc/ReC98) (chemin dans `REC98`).
- Le jeu avec son patch anglais dans `sourcepc98/`, et le jeu japonais dans `sourcejp/`.

1. `python extraction/dat.py sourcepc98 extraction/data` et `python extraction/dat.py sourcejp extraction/data/JP`
2. Relevés des musiques (`megadrive/gen/journaux/*.npz`) : compiler `journal.cpp` avec PMDWin modifié par `pmdwin.patch`, le lancer sur chaque fichier de musique, puis lancer `relever.py`.
3. Bruitages : `python gen/sfx.py`, depuis `megadrive/`.
4. `build.bat data` convertit tout et produit `mdt4.bin` ; `build.bat` seul ne fait que recompiler.
