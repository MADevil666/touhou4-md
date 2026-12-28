// Moteur de boulettes v2 : deplacement + collision + graze + rendu tilemap, en une seule passe.
// En 10.6, ((y&7)<<6 | (x&7)<<3) et l'offset de cellule sortent de simples AND/decalages.
// bullet_tab : entrees de 8 mots { routine*40, HG, HD, BG, BD, attribut sprite, 0, 0 } ; la routine depend des cellules couvertes
// Trois copies de la boucle : 1 tant qu'il reste des sprites pour les chevauchements ; ensuite 2 (la derniere boulette recouvre l'autre) ou 3 (la premiere reste entiere), une image sur deux chacune (C_FLIP) : aucune ne reste cachee.
// Une boulette a moins de 32 pixels du joueur part d'office en sprite, jusqu'a C_SATP, plus loin que la limite des autres (.Lprio).
// Les cases des boulettes ont toutes le bit de priorite ; celles des lasers de Yuuka et du volet des bombes ne l'ont pas : une boulette les recouvre toujours.
// Registres : a0 boulette, a1 carte, a2 table, a3 cellule, a4 entree, a5 xy_tab, a6 sprite libre, d6 px, d7 compteur (mot haut : nb de sprites, lu apres un swap)
// xy_tab : 1024 entrees, le milieu a l'etiquette ; pour chaque pixel v de -512 a 511 (pas de 64 octets, donc position 10.6 & 0xFFC0) : { decalage dans la cellule *16, colonne*2 }, { idem en y *128, ligne*64 },
//   puis pour une image centree 2 pixels plus loin, au pas de 4 : { demi-cellule*8, colonne*2 }, { demi-cellule*16, ligne*64 }, puis v+120 et v+116 (coordonnees de sprite).
//   Hors du terrain, les mots hauts valent 0xC000 : la somme des deux entrees est negative si x ou y est sorti, un seul test suffit
    .text
    .align 2
    .equ LIM,    232*64
    .equ NEAR,   64*64              // boite de priorite : 32 pixels de chaque cote du joueur
    .equ ALERT,  40*64
    .equ ALOFF,  (NEAR-ALERT)/2
    .equ GRZW,   1344               // zone de frolement de l'original : 16 pixels PC-98 a gauche, 20 a droite, 22 en haut et en bas
    .equ GRZH,   1642
    .equ GRZX,   683
    .equ GRZY,   459
    .equ C_NEAR, 32
    .equ HIT,    300
    .equ HITX,   447
    .equ HITY,   671
    .equ C_COUNT,4
    .equ C_PY,   8
    .equ C_HIT,  10
    .equ C_GRZ,  12
    .equ C_SAT,  18
    .equ C_SATI, 22
    .equ C_SATM, 24
    .equ C_END,  28
    .equ C_RESD, 34
    .equ C_LASN, 36
    .equ C_DLIM, 38
    .equ C_DTAB, 40
    .equ C_DUSE, 84
    .equ C_INV,  128
    .equ C_NEED, 130
    .equ C_RES,  132
    .equ C_PRIO, 134
    .equ C_SATP, 136
    .equ C_FLIP, 138

    .globl bullets_run
bullets_run:                        // utilise la variable globale ctx
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    lea     ctx,%a4
    move.l  (%a4),%a0
    move.w  C_SATI(%a4),%d7
    swap    %d7
    move.w  C_COUNT(%a4),%d7
    move.w  %d7,%d0
    mulu.w  #10,%d0
    lea     (%a0,%d0.l),%a1
    move.l  %a1,C_END(%a4)
    move.w  6(%a4),%d6
    lea     xy_tab,%a5
    move.l  14(%a4),%a1
    move.l  C_SAT(%a4),%a6
    move.w  #NEAR,%d4
    move.l  #0xFFC0,%d5             // mot haut : familles de kunais posees dans le plan A (bits 24 a 27 de ktab), rendu a la fin
    lea     bullet_tab,%a2
    move.w  C_SATM(%a4),%d0
    sub.w   C_RES(%a4),%d0          // reserve pour les boulettes qui se chevauchent (voir runBullets)
    sub.w   C_RESD(%a4),%d0
    bpl.s   1f
    moveq   #0,%d0
1:  move.w  %d0,C_DLIM(%a4)
    dbra    %d7,.Lloop1
.Ldone:
    move.l  %a6,ctx+C_SAT
    swap    %d7
    move.w  %d7,ctx+C_SATI
    lea     ctx+C_DUSE,%a0          // familles en service
    .irp k,0,1,2,3
    btst    #24+\k,%d5
    beq.s   1f
    move.w  %d4,4*\k(%a0)
1:
    .endr
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

.Lk1: bra     .Lkill1                 // relais : un saut court non pris coute 4 cycles de moins
.Lp1: bra     .Lnear1
.Lo1: bra     .Ldir1
.Lloop1:
    movem.w (%a0)+,%d0-%d3
    add.w   %d2,%d0
    add.w   %d3,%d1
    movem.w %d0-%d1,-8(%a0)
    move.w  %d0,%d2
    sub.w   %d6,%d2
    cmp.w   %d4,%d2
    bcs.s   .Lp1
.Lfar1:
    move.w  (%a0)+,%d3
    bmi.s   .Lo1                    // boulette orientee
    and.w   %d5,%d0
    move.l  (%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   4(%a5,%d1.w),%d0        // decalage dans la cellule : adresse de la cellule
    bmi.s   .Lk1                    // sortie du terrain
    lea     (%a1,%d0.w),%a3
    swap    %d0
    add.w   %d3,%d0
    lea     (%a2,%d0.w),%a4
    move.w  (%a4)+,%d1
    jmp     .Lh1(%pc,%d1.w)
    .balign 4
.Lh1:
    .org .Lh1+0
    tst.w   (%a3)
    bne.s   9f
    move.w  (%a4),(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+40
    tst.l   (%a3)
    bne.s   9f
    move.l  (%a4),(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+80
    tst.w   2(%a3)
    bne.s   9f
    move.w  2(%a4),2(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+120
    tst.w   (%a3)
    bne.s   9f
    tst.w   64(%a3)
    bne.s   9f
    move.w  (%a4),(%a3)
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+160
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   9f
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+200
    tst.w   2(%a3)
    bne.s   9f
    tst.w   66(%a3)
    bne.s   9f
    move.w  2(%a4),2(%a3)
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+240
    tst.w   64(%a3)
    bne.s   9f
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+280
    tst.l   64(%a3)
    bne.s   9f
    move.l  4(%a4),64(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict
    .org .Lh1+320
    tst.w   66(%a3)
    bne.s   9f
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
9:  bra     .Lconflict

// vrai conflit : la boulette part en sprite materiel s'il en reste, sinon la suite passe par la boucle 2 ou 3
.Lconflict:
    swap    %d7
    cmp.w   ctx+C_SATM,%d7
    bcs.s   1f
    swap    %d7                     // une fois par passe au plus : entre dans l'autre boucle par l'ecriture
    ext.l   %d1
    tst.w   ctx+C_FLIP
    beq.s   2f
    pea     .Lh2(%pc)
    add.l   %d1,(%sp)
    rts
2:  pea     .Lh3(%pc)
    add.l   %d1,(%sp)
    rts
1:  addq.w  #1,ctx+C_NEED
    addq.w  #1,%d7
    movem.w -10(%a0),%d0-%d1
    and.w   %d5,%d1
    move.w  16(%a5,%d1.w),(%a6)+    // y
    move.w  %d7,(%a6)+              // taille 1x1, lien = suivant
    swap    %d7
    move.w  8(%a4),(%a6)+           // attribut precalcule
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+    // x
    dbra    %d7,.Lloop1
    bra     .Ldone

// boulette orientee (kunai, trait, dard, croix, etoile, laser) : dir_tab donne le sprite ; quand il n'en reste plus, la meme image est posee
// dans le plan A au pas de 4 pixels (laser : 8). Les lasers se servent d'abord : les autres leur laissent C_RESD sprites.
.Ldir1:                             // d0 = x, d1 = y, d3 = type
    cmp.w   #LIM,%d0
    bcc     .Lkill1
    cmp.w   #LIM,%d1
    bcc     .Lkill1
    cmp.w   #0x8480,%d3
    bcc.s   .Lkun1                  // croix, etoile
    cmp.w   #0x8200,%d3
    bcc.s   .Lautre1
.Lkun1:
    swap    %d7
    cmp.w   ctx+C_DLIM,%d7
    bcc     .Lplan1
    addq.w  #1,%d7
    and.w   %d5,%d1
    move.w  16(%a5,%d1.w),(%a6)+
    move.w  %d7,(%a6)+
    swap    %d7
    lea     dir_tab+32768,%a4
    move.w  (%a4,%d3.w),(%a6)+
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop1
    bra     .Ldone
.Lautre1:
    cmp.w   #0x8400,%d3
    bcs.s   2f
    dbra    %d7,.Lloop1
    bra     .Ldone
2:  addq.w  #1,ctx+C_LASN            // troncon intercalaire de laser (0x8400) : seulement dangereux
    moveq   #14,%d2
    swap    %d7
    add.w   %d7,%d2
    cmp.w   ctx+C_SATM,%d2
    bcc     .Llplan1
    addq.w  #1,%d7
    and.w   %d5,%d1                 // laser : sprite 16x16
    move.w  18(%a5,%d1.w),(%a6)+
    move.w  %d7,%d1
    or.w    #0x0500,%d1
    move.w  %d1,(%a6)+
    swap    %d7
    lea     dir_tab+32768,%a4
    move.w  (%a4,%d3.w),(%a6)+
    and.w   %d5,%d0
    move.w  18(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop1
    bra     .Ldone
.Llplan1:
    swap    %d7
    and.w   %d5,%d0
    move.l  (%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   4(%a5,%d1.w),%d0
    lea     (%a1,%d0.w),%a3
    and.w   #0x1FC,%d3
    add.w   %d3,%d3
    lea     las_map,%a4
    adda.w  %d3,%a4
    bra     .Lquatre1

.Lplan1:
    swap    %d7
    bra     .Mdeb1
.Lquatre1:                          // jamais par-dessus une autre boulette
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   .Lpris1
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Lloop1
    bra     .Ldone
.Lpris1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   (%a3)
    bne.s   1f
    move.w  %d0,(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   2(%a3)
    bne.s   1f
    move.w  %d0,2(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   64(%a3)
    bne.s   1f
    move.w  %d0,64(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   66(%a3)
    bne.s   1f
    move.w  %d0,66(%a3)
1:
    dbra    %d7,.Lloop1
    bra     .Ldone
.Lbloc1:                            // une image ou deux, le temps du chargement : tuile entiere au pas de 8 pixels
    cmp.w   #LIM,%d0
    bcc     .Lkill1
    cmp.w   #LIM,%d1
    bcc     .Lkill1
    lea     dir_tab+32768,%a4
    adda.w  %d3,%a4
    add.w   #256,%d1
    lsr.w   #3,%d1
    and.w   %d5,%d1
    add.w   #256,%d0
    lsr.w   #8,%d0
    and.w   #0xFE,%d0
    add.w   %d1,%d0
    move.w  (%a4),(%a1,%d0.w)
    dbra    %d7,.Lloop1
    bra     .Ldone

// suppression : la derniere boulette prend la place
.Lkill1:                           // a0 : deja apres la boulette
    lea     -10(%a0),%a0
    move.l  ctx+C_END,%a3
    lea     -10(%a3),%a3
    move.l  %a3,ctx+C_END
    move.l  %a0,%a4
    move.l  (%a3)+,(%a4)+
    move.l  (%a3)+,(%a4)+
    move.w  (%a3),(%a4)
    subq.w  #1,ctx+C_COUNT
    dbra    %d7,.Lloop1
    bra     .Ldone

.Lnear1:
    move.w  %d1,%d3
    sub.w   ctx+C_PY,%d3
    cmp.w   %d4,%d3
    bcc     .Lfar1
    cmp.w   #LIM,%d0                // le voisinage du joueur deborde du terrain
    bcc     .Lfar1
    cmp.w   #LIM,%d1
    bcc     .Lfar1
    sub.w   #ALOFF,%d2
    cmp.w   #ALERT,%d2
    bcc     .Lprio1
    sub.w   #ALOFF,%d3
    cmp.w   #ALERT,%d3
    bcc     .Lprio1
    move.w  %d4,ctx+C_NEAR          // alerte (valeur non nulle)
    tst.w   ctx+C_INV
    bne     .Lprio1
    sub.w   #GRZX,%d2
    cmp.w   #GRZW,%d2
    bcc     .Lprio1
    sub.w   #GRZY,%d3
    cmp.w   #GRZH,%d3
    bcc     .Lprio1
    bset    #0,-3(%a0)
    beq.s   1f                      // d'abord frolee ; elle ne peut toucher qu'ensuite
    sub.w   #HITX,%d2
    cmp.w   #HIT,%d2
    bcc     .Lprio1
    sub.w   #HITY,%d3
    cmp.w   #HIT,%d3
    bcc     .Lprio1
    addq.w  #1,ctx+C_HIT
    bra     .Lprio1
1:
    addq.w  #1,ctx+C_GRZ
.Lprio1:                            // proche du joueur : sprite d'office, avec quelques places que les autres ne prennent pas
    move.w  (%a0),%d3
    bpl.s   1f
    cmp.w   #0x8200,%d3
    bcs.s   1f
    cmp.w   #0x8480,%d3
    bcs     .Lfar1                  // laser
1:  addq.w  #1,ctx+C_PRIO
    swap    %d7
    cmp.w   ctx+C_SATP,%d7
    bcc.s   3f
    addq.w  #1,%d7
    addq.l  #2,%a0
    and.w   %d5,%d1
    move.w  16(%a5,%d1.w),(%a6)+
    move.w  %d7,(%a6)+
    swap    %d7
    tst.w   %d3
    bmi.s   2f
    move.w  10(%a2,%d3.w),(%a6)+    // ronde : l'attribut est le meme pour tous les decalages
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop1
    bra     .Ldone
2:  lea     dir_tab+32768,%a4
    move.w  (%a4,%d3.w),(%a6)+
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop1
    bra     .Ldone
3:  swap    %d7
    bra     .Lfar1

// Plus de sprite pour les kunais, croix et etoiles (le compte ne fait que monter) : boucle a part, droit vers le plan A. a2 = ktab+32768 ; tout le reste repart dans la boucle ordinaire
// ktab, par type : bit 31 = tuiles chargees, bits 24 a 27 = famille, puis l'adresse des quatre cases (l'octet haut est ignore par le 68000)
.Mn1:move.w  %d1,%d3
    sub.w   ctx+C_PY,%d3
    cmp.w   %d4,%d3
    bcc.s   .Mfar1
    lea     bullet_tab,%a2
    bra     .Lnear1
.Mk1:lea     bullet_tab,%a2
    bra     .Lkill1
.Mautre1:
    cmp.w   #0x8480,%d3             // croix, etoile ; sinon ronde ou laser
    bcs.s   1f
    lea     fix_map,%a4             // toujours chargees, une seule direction : pas besoin de ktab (la memoire vive manque)
    btst    #8,%d3
    beq.s   .Mpix1
    lea     32(%a4),%a4
    bra.s   .Mpix1
1:
    lea     bullet_tab,%a2
    subq.l  #2,%a0
    bra     .Lfar1
.Mdeb1:
    lea     ktab+32768,%a2
    cmp.w   #0x8480,%d3
    bcc.s   .Mautre1
    bra.s   .Mpose1
.Mb1: bra     .Mbloc1                // relais
.Mloop1:
    movem.w (%a0)+,%d0-%d3
    add.w   %d2,%d0
    add.w   %d3,%d1
    movem.w %d0-%d1,-8(%a0)
    move.w  %d0,%d2
    sub.w   %d6,%d2
    cmp.w   %d4,%d2
    bcs.s   .Mn1
.Mfar1:
    move.w  (%a0)+,%d3
    cmp.w   #0x8200,%d3
    bge.s   .Mautre1                // compare signe
.Mpose1:
    move.l  (%a2,%d3.w),%d2
    bpl.s   .Mb1
    move.l  %d2,%a4
    clr.w   %d2
    or.l    %d2,%d5
.Mpix1:
    and.w   %d5,%d0
    move.l  8(%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   12(%a5,%d1.w),%d0
    bmi.s   .Mk1
    lea     (%a1,%d0.w),%a3
    swap    %d0
    adda.w  %d0,%a4
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   .Mpris1
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Mloop1
    bra     .Ldone
.Mpris1:                            // vrai chevauchement : deux cases qui ont toutes deux la priorite
    move.l  (%a3),%d0
    and.l   (%a4),%d0
    move.l  64(%a3),%d1
    and.l   4(%a4),%d1
    or.l    %d1,%d0
    and.l   #0x80008000,%d0
    bne.s   .Mconf1
    .irp o,0,2,64,66
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   \o(%a3)
    bmi.s   1f
    move.w  %d0,\o(%a3)
1:
    .endr
    dbra    %d7,.Mloop1
    bra     .Ldone
.Mconf1:                            // un sprite de la reserve, comme les rondes
    swap    %d7
    cmp.w   ctx+C_SATM,%d7
    bcc.s   2f
    addq.w  #1,ctx+C_NEED
    addq.w  #1,%d7
    movem.w -10(%a0),%d0-%d1
    and.w   %d5,%d1
    move.w  16(%a5,%d1.w),(%a6)+
    move.w  %d7,(%a6)+
    swap    %d7
    move.w  -2(%a0),%d3
    lea     dir_tab+32768,%a4
    move.w  (%a4,%d3.w),(%a6)+
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Mloop1
    bra     .Ldone
2:  swap    %d7
    tst.w   ctx+C_FLIP
    bne     .Mpris2
    bra     .Mpris3
.Mbloc1:
    clr.w   %d2
    or.l    %d2,%d5
    lea     bullet_tab,%a2
    bra     .Lbloc1

// Plus de sprite pour les chevauchements : \ecrase = 1, la boulette recouvre ce qui est la ; 0, elle ne prend que les cases sans boulette
    .macro BOUCLE s, ecrase
.Lk\s: bra     .Lkill\s                 // relais : un saut court non pris coute 4 cycles de moins
.Lp\s: bra     .Lnear\s
.Lo\s: bra     .Ldir\s
.Lloop\s:
    movem.w (%a0)+,%d0-%d3
    add.w   %d2,%d0
    add.w   %d3,%d1
    movem.w %d0-%d1,-8(%a0)
    move.w  %d0,%d2
    sub.w   %d6,%d2
    cmp.w   %d4,%d2
    bcs.s   .Lp\s
.Lfar\s:
    move.w  (%a0)+,%d3
    bmi.s   .Lo\s                    // boulette orientee
    and.w   %d5,%d0
    move.l  (%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   4(%a5,%d1.w),%d0        // decalage dans la cellule : adresse de la cellule
    bmi.s   .Lk\s                    // sortie du terrain
    lea     (%a1,%d0.w),%a3
    swap    %d0
    add.w   %d3,%d0
    lea     (%a2,%d0.w),%a4
    move.w  (%a4)+,%d1
    jmp     .Lh\s(%pc,%d1.w)
    .balign 4
.Lh\s:
    .if \ecrase
    .org .Lh\s+0
    move.w  (%a4),(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+40
    move.l  (%a4),(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+80
    move.w  2(%a4),2(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+120
    move.w  (%a4),(%a3)
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+160
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+200
    move.w  2(%a4),2(%a3)
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+240
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+280
    move.l  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .org .Lh\s+320
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .else
    .org .Lh\s+0
    tst.w   (%a3)
    bne.s   9f
    move.w  (%a4),(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+40
    tst.l   (%a3)
    bne.s   9f
    move.l  (%a4),(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+80
    tst.w   2(%a3)
    bne.s   9f
    move.w  2(%a4),2(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+120
    tst.w   (%a3)
    bne.s   9f
    tst.w   64(%a3)
    bne.s   9f
    move.w  (%a4),(%a3)
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+160
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   9f
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+200
    tst.w   2(%a3)
    bne.s   9f
    tst.w   66(%a3)
    bne.s   9f
    move.w  2(%a4),2(%a3)
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+240
    tst.w   64(%a3)
    bne.s   9f
    move.w  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+280
    tst.l   64(%a3)
    bne.s   9f
    move.l  4(%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
    .org .Lh\s+320
    tst.w   66(%a3)
    bne.s   9f
    move.w  6(%a4),66(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
9:  bra     .Lpleine\s
.Lpleine\s:                          // seulement les cases sans boulette
    .irp o,0,2,64,66
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   \o(%a3)
    bmi.s   1f
    move.w  %d0,\o(%a3)
1:
    .endr
    dbra    %d7,.Lloop\s
    bra     .Ldone
    .endif

// boulette orientee (kunai, trait, dard, croix, etoile, laser) : dir_tab donne le sprite ; quand il n'en reste plus, la meme image est posee
// dans le plan A au pas de 4 pixels (laser : 8). Les lasers se servent d'abord : les autres leur laissent C_RESD sprites.
.Ldir\s:                             // d0 = x, d1 = y, d3 = type
    cmp.w   #LIM,%d0
    bcc     .Lkill\s
    cmp.w   #LIM,%d1
    bcc     .Lkill\s
    cmp.w   #0x8480,%d3
    bcc     .Mdeb\s                  // croix, etoile
    cmp.w   #0x8200,%d3
    bcc.s   .Lautre\s
    bra     .Mdeb\s
.Lautre\s:
    cmp.w   #0x8400,%d3
    bcs.s   2f
    dbra    %d7,.Lloop\s
    bra     .Ldone
2:  addq.w  #1,ctx+C_LASN            // troncon intercalaire de laser (0x8400) : seulement dangereux
.Llplan\s:
    and.w   %d5,%d0
    move.l  (%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   4(%a5,%d1.w),%d0
    lea     (%a1,%d0.w),%a3
    and.w   #0x1FC,%d3
    add.w   %d3,%d3
    lea     las_map,%a4
    adda.w  %d3,%a4
    bra     .Lquatre\s

.Lquatre\s:                          // jamais par-dessus une autre boulette
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   .Lpris\s
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Lloop\s
    bra     .Ldone
.Lpris\s:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   (%a3)
    bne.s   1f
    move.w  %d0,(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   2(%a3)
    bne.s   1f
    move.w  %d0,2(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   64(%a3)
    bne.s   1f
    move.w  %d0,64(%a3)
1:
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   66(%a3)
    bne.s   1f
    move.w  %d0,66(%a3)
1:
    dbra    %d7,.Lloop\s
    bra     .Ldone
.Lbloc\s:                            // une image ou deux, le temps du chargement : tuile entiere au pas de 8 pixels
    cmp.w   #LIM,%d0
    bcc     .Lkill\s
    cmp.w   #LIM,%d1
    bcc     .Lkill\s
    lea     dir_tab+32768,%a4
    adda.w  %d3,%a4
    add.w   #256,%d1
    lsr.w   #3,%d1
    and.w   %d5,%d1
    add.w   #256,%d0
    lsr.w   #8,%d0
    and.w   #0xFE,%d0
    add.w   %d1,%d0
    move.w  (%a4),(%a1,%d0.w)
    dbra    %d7,.Lloop\s
    bra     .Ldone

// suppression : la derniere boulette prend la place
.Lkill\s:                           // a0 : deja apres la boulette
    lea     -10(%a0),%a0
    move.l  ctx+C_END,%a3
    lea     -10(%a3),%a3
    move.l  %a3,ctx+C_END
    move.l  %a0,%a4
    move.l  (%a3)+,(%a4)+
    move.l  (%a3)+,(%a4)+
    move.w  (%a3),(%a4)
    subq.w  #1,ctx+C_COUNT
    dbra    %d7,.Lloop\s
    bra     .Ldone

.Lnear\s:
    move.w  %d1,%d3
    sub.w   ctx+C_PY,%d3
    cmp.w   %d4,%d3
    bcc     .Lfar\s
    cmp.w   #LIM,%d0                // le voisinage du joueur deborde du terrain
    bcc     .Lfar\s
    cmp.w   #LIM,%d1
    bcc     .Lfar\s
    sub.w   #ALOFF,%d2
    cmp.w   #ALERT,%d2
    bcc     .Lprio\s
    sub.w   #ALOFF,%d3
    cmp.w   #ALERT,%d3
    bcc     .Lprio\s
    move.w  %d4,ctx+C_NEAR          // alerte (valeur non nulle)
    tst.w   ctx+C_INV
    bne     .Lprio\s
    sub.w   #GRZX,%d2
    cmp.w   #GRZW,%d2
    bcc     .Lprio\s
    sub.w   #GRZY,%d3
    cmp.w   #GRZH,%d3
    bcc     .Lprio\s
    bset    #0,-3(%a0)
    beq.s   1f                      // d'abord frolee ; elle ne peut toucher qu'ensuite
    sub.w   #HITX,%d2
    cmp.w   #HIT,%d2
    bcc     .Lprio\s
    sub.w   #HITY,%d3
    cmp.w   #HIT,%d3
    bcc     .Lprio\s
    addq.w  #1,ctx+C_HIT
    bra     .Lprio\s
1:
    addq.w  #1,ctx+C_GRZ
.Lprio\s:                            // proche du joueur : sprite d'office, avec quelques places que les autres ne prennent pas
    move.w  (%a0),%d3
    bpl.s   1f
    cmp.w   #0x8200,%d3
    bcs.s   1f
    cmp.w   #0x8480,%d3
    bcs     .Lfar\s                  // laser
1:  addq.w  #1,ctx+C_PRIO
    swap    %d7
    cmp.w   ctx+C_SATP,%d7
    bcc.s   3f
    addq.w  #1,%d7
    addq.l  #2,%a0
    and.w   %d5,%d1
    move.w  16(%a5,%d1.w),(%a6)+
    move.w  %d7,(%a6)+
    swap    %d7
    tst.w   %d3
    bmi.s   2f
    move.w  10(%a2,%d3.w),(%a6)+    // ronde : l'attribut est le meme pour tous les decalages
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop\s
    bra     .Ldone
2:  lea     dir_tab+32768,%a4
    move.w  (%a4,%d3.w),(%a6)+
    and.w   %d5,%d0
    move.w  16(%a5,%d0.w),(%a6)+
    dbra    %d7,.Lloop\s
    bra     .Ldone
3:  swap    %d7
    bra     .Lfar\s

// Plus de sprite pour les kunais, croix et etoiles (le compte ne fait que monter) : boucle a part, droit vers le plan A. a2 = ktab+32768 ; tout le reste repart dans la boucle ordinaire
// ktab, par type : bit 31 = tuiles chargees, bits 24 a 27 = famille, puis l'adresse des quatre cases (l'octet haut est ignore par le 68000)
.Mn\s:move.w  %d1,%d3
    sub.w   ctx+C_PY,%d3
    cmp.w   %d4,%d3
    bcc.s   .Mfar\s
    lea     bullet_tab,%a2
    bra     .Lnear\s
.Mk\s:lea     bullet_tab,%a2
    bra     .Lkill\s
.Mautre\s:
    cmp.w   #0x8480,%d3             // croix, etoile ; sinon ronde ou laser
    bcs.s   1f
    lea     fix_map,%a4             // toujours chargees, une seule direction : pas besoin de ktab (la memoire vive manque)
    btst    #8,%d3
    beq.s   .Mpix\s
    lea     32(%a4),%a4
    bra.s   .Mpix\s
1:
    lea     bullet_tab,%a2
    subq.l  #2,%a0
    bra     .Lfar\s
.Mdeb\s:
    lea     ktab+32768,%a2
    cmp.w   #0x8480,%d3
    bcc.s   .Mautre\s
    bra.s   .Mpose\s
.Mloop\s:
    movem.w (%a0)+,%d0-%d3
    add.w   %d2,%d0
    add.w   %d3,%d1
    movem.w %d0-%d1,-8(%a0)
    move.w  %d0,%d2
    sub.w   %d6,%d2
    cmp.w   %d4,%d2
    bcs.s   .Mn\s
.Mfar\s:
    move.w  (%a0)+,%d3
    cmp.w   #0x8200,%d3
    bge.s   .Mautre\s                // compare signe
.Mpose\s:
    move.l  (%a2,%d3.w),%d2
    bpl.s   .Mbloc\s
    move.l  %d2,%a4
    clr.w   %d2
    or.l    %d2,%d5
.Mpix\s:
    and.w   %d5,%d0
    move.l  8(%a5,%d0.w),%d0
    and.w   %d5,%d1
    add.l   12(%a5,%d1.w),%d0
    bmi.s   .Mk\s
    lea     (%a1,%d0.w),%a3
    swap    %d0
    adda.w  %d0,%a4
    move.l  (%a3),%d0
    or.l    64(%a3),%d0
    bne.s   .Mpris\s
    move.l  (%a4)+,(%a3)
    move.l  (%a4),64(%a3)
    dbra    %d7,.Mloop\s
    bra     .Ldone
.Mpris\s:
    .if \ecrase
    .irp o,0,2,64,66
    move.w  (%a4)+,%d0
    beq.s   1f
    move.w  %d0,\o(%a3)
1:
    .endr
    .else
    .irp o,0,2,64,66
    move.w  (%a4)+,%d0
    beq.s   1f
    tst.w   \o(%a3)
    bmi.s   1f
    move.w  %d0,\o(%a3)
1:
    .endr
    .endif
    dbra    %d7,.Mloop\s
    bra     .Ldone
.Mbloc\s:
    clr.w   %d2
    or.l    %d2,%d5
    lea     bullet_tab,%a2
    bra     .Lbloc\s
    .endm
    BOUCLE  2, 1
    BOUCLE  3, 0

// u32 young_fast(Bullet* b, Young* q, u32 n) : une boulette sur deux en descendant, tant que rien de special n'arrive.
// Rend 0, ou le nombre restant, celle qui arrete comprise. Fin de ralentissement ordinaire (turn = 0) et sortie d'ecran sont faites ici : la derniere prend la place
    .globl young_fast
young_fast:
    move.l  4(%sp),%a0
    move.l  8(%sp),%a1
    move.l  12(%sp),%d0
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.w  %d0,%d6
    subq.w  #1,%d6
    moveq   #1,%d7
    move.w  #LIM,%a2
    lea     young,%a5               // a5, a6 : fin des deux tableaux
    move.w  ny,%d0
    mulu.w  #10,%d0
    adda.l  %d0,%a5
    lea     yg,%a6
    move.w  ny,%d0
    mulu.w  #14,%d0
    adda.l  %d0,%a6
    bra.s   1f
.Ly5:bra     5f                      // relais
.Ly6:bra     6f
1:  move.b  8(%a1),%d0
    subq.b  #2,%d0
    bls.s   .Ly5                      // vitesse finale atteinte
    move.b  9(%a1),%d1
    beq.s   4f
    btst    #0,%d1
    beq     7f                      // rebonds : 2, 4 et 8
    move.b  %d0,8(%a1)
    movem.w (%a1),%d2-%d5
    sub.w   %d4,%d2
    sub.w   %d5,%d3
    movem.w %d2-%d3,(%a1)
    movem.w (%a0),%d0-%d1/%d4
    asr.w   #4,%d2
    asr.w   #4,%d3
    and.w   #-2,%d2
    and.w   %d7,%d4
    or.w    %d4,%d2
    movem.w %d2-%d3,4(%a0)
2:  add.w   %d2,%d2
    add.w   %d2,%d0
    cmp.w   %a2,%d0
    bcc.s   .Ly6
    add.w   %d3,%d3
    add.w   %d3,%d1
    cmp.w   %a2,%d1
    bcc.s   .Ly6
    lea     -20(%a0),%a0
    lea     -28(%a1),%a1            // Young : 14 octets
    dbra    %d6,1b
    moveq   #0,%d0
    bra     8f
4:  move.b  %d0,8(%a1)              // ralentissement au depart : une fois sur deux
    move.w  %d0,%d5
    movem.w (%a0),%d0-%d3
    btst    #1,%d5
    bne.s   2b
    sub.w   4(%a1),%d2
    sub.w   6(%a1),%d3
    movem.w %d2-%d3,4(%a0)
    bra.s   2b
5:  tst.b   9(%a1)
    bne.s   7f
    move.w  ctx+C_COUNT,%d0         // passe dans la liste principale
    cmp.w   #400,%d0                // MAX_BULLETS
    bcc.s   6f
    addq.w  #1,ctx+C_COUNT
    mulu.w  #10,%d0
    lea     bullets,%a3
    adda.l  %d0,%a3
    move.l  (%a0),(%a3)+
    move.w  4(%a0),%d1
    and.w   %d7,%d1
    or.w    (%a1),%d1
    move.w  %d1,(%a3)+
    move.w  2(%a1),(%a3)+
    move.w  8(%a0),(%a3)
6:  subq.w  #1,ny
    lea     -10(%a5),%a5
    lea     -14(%a6),%a6
    move.l  (%a5),(%a0)
    move.l  4(%a5),4(%a0)
    move.w  8(%a5),8(%a0)
    movem.l (%a6),%d0-%d2
    movem.l %d0-%d2,(%a1)
    move.w  12(%a6),12(%a1)
    lea     -20(%a0),%a0
    lea     -28(%a1),%a1
    dbra    %d6,1b
    moveq   #0,%d0
    bra.s   8f
7:  moveq   #0,%d0
    addq.w  #1,%d6
    move.w  %d6,%d0
8:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

// efface 30 lignes de 32 cellules (1920 octets)
    .globl map_clear
map_clear:
    move.l  4(%sp),%a0
    lea     1920(%a0),%a0
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    moveq   #0,%d0
    moveq   #0,%d1
    moveq   #0,%d2
    moveq   #0,%d3
    moveq   #0,%d4
    moveq   #0,%d5
    moveq   #0,%d6
    move.l  %d0,%a1
    move.l  %d0,%a2
    move.l  %d0,%a3
    move.l  %d0,%a4
    move.l  %d0,%a5
    .rept 40
    movem.l %d0-%d6/%a1-%a5,-(%a0)
    .endr
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

    .section .rodata.xy_tab,"a"
    .align 2
    .globl xy_tab
    .set v,-512
    .rept 1024
    .if v==0
xy_tab:
    .endif
    .if (v>=0)&&(v<232)
    .word (v&7)*16, (v>>3)*2, (v&7)*128, (v>>3)*64
    .word ((v+2)>>2&1)*8, ((v+2)>>3)*2, ((v+2)>>2&1)*16, ((v+2)>>3)*64
    .else
    .word 0xC000,0,0xC000,0,0xC000,0,0xC000,0
    .endif
    .word v+120, v+116
    .space 44
    .set v,v+1
    .endr

// points des cercles : colonne ou ligne d'ecran -> decalage de la case dans la carte, et retournement de la tuile (bits 11 et 12)
    .globl cx_tab
    .globl cy_tab
cx_tab:
    .set v,0
    .rept 224
    .word (v>>3)*2 | (v&4)<<9
    .set v,v+1
    .endr
cy_tab:
    .set v,0
    .rept 224
    .word (v&0xF8)<<3 | (v&4)<<10
    .set v,v+1
    .endr

// Pose groupee, meme calcul que addBullet : void burst(const u8* ang, u32 n, Burst* p). Burst : 0 b, 4 q (0 : vitesse constante), 8 x, 10 y, 12 vitesse*7/3, 14 type, 16 masque d'orientation
    .text
    .align 2
    .globl burst
burst:
    move.l  4(%sp),%a0
    move.l  8(%sp),%d0
    move.l  12(%sp),%a1
    movem.l %d2-%d7/%a2-%a5,-(%sp)
    move.w  %d0,%d7
    subq.w  #1,%d7
    lea     sin_tab+128,%a5
    lea     v72,%a4
    move.l  4(%a1),%a2
    move.l  8(%a1),%d5
    move.w  12(%a1),%d6
    move.w  14(%a1),%a3
    move.w  16(%a1),%d4
    move.l  (%a1),%a1
    move.l  %a2,%d0
    beq.s   2f
1:  moveq   #0,%d0
    move.b  (%a0)+,%d0
    move.w  %d0,%d3
    addq.b  #3,%d3
    lsr.w   #1,%d3
    and.w   %d4,%d3
    add.w   %a3,%d3                 // type, avec l'image selon l'angle
    add.w   %d0,%d0
    move.w  (%a5,%d0.w),%d1
    muls.w  %d6,%d1
    asr.l   #8,%d1
    and.w   #-2,%d1                 // vx
    move.w  -128(%a5,%d0.w),%d2
    muls.w  %d6,%d2
    asr.l   #8,%d2                  // vy
    move.l  %d5,(%a1)+
    add.w   %d0,%d0
    move.l  (%a4,%d0.w),%d0         // vitesse de depart
    move.l  %d0,(%a1)+
    move.w  %d3,(%a1)+
    move.w  %d1,(%a2)+
    move.w  %d2,(%a2)+
    move.w  %d0,%d3
    sub.w   %d2,%d3
    asr.w   #3,%d3
    swap    %d0
    sub.w   %d1,%d0
    asr.w   #3,%d0
    and.w   #-2,%d0
    move.w  %d0,(%a2)+
    move.w  %d3,(%a2)+
    move.w  #32<<8,(%a2)+           // t, turn
    addq.l  #4,%a2
    dbra    %d7,1b
    bra.s   3f
2:  moveq   #0,%d0
    move.b  (%a0)+,%d0
    move.w  %d0,%d3
    addq.b  #3,%d3
    lsr.w   #1,%d3
    and.w   %d4,%d3
    add.w   %a3,%d3                 // type, avec l'image selon l'angle
    add.w   %d0,%d0
    move.w  (%a5,%d0.w),%d1
    muls.w  %d6,%d1
    asr.l   #8,%d1
    and.w   #-2,%d1                 // vx
    move.w  -128(%a5,%d0.w),%d2
    muls.w  %d6,%d2
    asr.l   #8,%d2                  // vy
    move.l  %d5,(%a1)+
    move.w  %d1,(%a1)+
    move.w  %d2,(%a1)+
    move.w  %d3,(%a1)+
    dbra    %d7,2b
3:  movem.l (%sp)+,%d2-%d7/%a2-%a5
    rts

// Impacts des tirs : u16 hits_draw(Fx* h, u32 n, VDPSprite* sat, u32 index). Fx : 0 age, 1 image, 2 x, 4 y, 6 vx, 8 vy
    .globl hits_draw
hits_draw:
    move.l  4(%sp),%a0
    move.l  8(%sp),%d0
    move.l  12(%sp),%a1
    move.l  16(%sp),%d1
    movem.l %d2-%d7/%a2-%a3,-(%sp)
    lea     xy_tab+16+4*64,%a3      // v + 124
    lea     5f(%pc),%a2
    move.w  #0xFFC0,%d6
    subq.w  #1,%d0
1:  moveq   #0,%d7
    move.b  (%a0),%d7
    bne.s   2f
    lea     10(%a0),%a0
    dbra    %d0,1b
    bra.s   4f
2:  movem.w 2(%a0),%d2-%d5
    cmp.w   #72,%d1
    bcc.s   3f
    addq.w  #1,%d1
    and.w   %d6,%d3
    move.w  (%a3,%d3.w),(%a1)+
    move.w  %d1,(%a1)+
    moveq   #0,%d3
    move.b  1(%a0),%d3
    add.b   (%a2,%d7.w),%d3
    add.w   #(1<<13)|512,%d3
    move.w  %d3,(%a1)+
    move.w  %d2,%d3
    and.w   %d6,%d3
    move.w  (%a3,%d3.w),(%a1)+
    move.w  4(%a0),%d3
3:  add.w   %d4,%d2
    add.w   %d5,%d3
    movem.w %d2-%d3,2(%a0)
    addq.b  #1,%d7
    cmp.b   #13,%d7
    bcs.s   3f
    moveq   #0,%d7
3:  move.b  %d7,(%a0)
    lea     10(%a0),%a0
    dbra    %d0,1b
4:  move.w  %d1,%d0
    movem.l (%sp)+,%d2-%d7/%a2-%a3
    rts
5:  .byte 0,0,0,0,1,1,1,2,2,2,3,3,3,0

// Formes du fond de Yuuka, seulement dans les cases vides : void shapes_draw(const Shp* s, u32 n, u16* map, u32 base). Shp : 0 x, 2 y, 10 octets en tout
    .globl shapes_draw
shapes_draw:
    move.l  4(%sp),%a0
    move.l  8(%sp),%d0
    move.l  12(%sp),%a1
    move.l  16(%sp),%d1
    movem.l %d2-%d7/%a2-%a5,-(%sp)
    move.w  %d0,%d7
    move.w  %d1,%d5
    lea     xy_tab,%a5
    lea     shape_map,%a2
    moveq   #0,%d4
    move.w  #0xFFC0,%d6
    bra.s   3f
1:  movem.w (%a0),%d0-%d1
    lea     10(%a0),%a0
    and.w   %d6,%d0
    move.l  (%a5,%d0.w),%d0
    and.w   %d6,%d1
    add.l   4(%a5,%d1.w),%d0
    bmi.s   3f
    lea     (%a1,%d0.w),%a3
    swap    %d0
    lsr.w   #2,%d0                  // 4 octets par decalage
    lea     (%a2,%d0.w),%a4
    .irp o,0,2,64,66
    move.b  (%a4)+,%d4
    beq.s   2f
    tst.w   \o(%a3)
    bne.s   2f
    move.w  %d4,%d3
    add.w   %d5,%d3
    move.w  %d3,\o(%a3)
2:
    .endr
3:  dbra    %d7,1b
    movem.l (%sp)+,%d2-%d7/%a2-%a5
    rts
