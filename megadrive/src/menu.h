// Tout ce qui n'est pas le jeu : logo, titre, menus, choix, salle de musique, fins, generique, bilan, records. Inclus par main.c apres playStage.
#pragma GCC push_options
#pragma GCC optimize("Os")
#include "menu_commun.h"
#include "menu_fins.h"
#include "menu_records.h"
#include "menu_titre.h"
#pragma GCC pop_options
static u16 stageLast(void) { u16 n = startStage == EXTRA ? EXTRA : contN || optRank == R_EASY ? 4 : 5; return min(n, N_STAGES - 1); }      // TH04 : avec un continue ou en Easy, le jeu s'arrete apres le niveau 5
static void gameEnd(bool fini) {                // apres la partie : ordre de TH04
    const bool ex = startStage == EXTRA, bad = !ex && (contN || optRank == R_EASY), bon = ex || !contN; slowF = res.slow;
    if (menuSkip != 1) {
        if (!fini && !ex && stageN == 5) { ending(TRUE); staffroll(); verdict(FALSE, TRUE); XGM2_fadeOutAndStop(60); eWait(100); musicEnd(); regist(TRUE, FALSE, FALSE); }      // perdu au niveau 6 : mauvaise fin
        else if (!fini) { regist(TRUE, FALSE, FALSE); verdict(TRUE, FALSE); XGM2_stop(); }
        else if (ex) { eWait(100); regist(TRUE, TRUE, TRUE); congrat(); verdict(FALSE, FALSE); }
        else { ending(bad); staffroll(); verdict(FALSE, bad); if (bon || optRank == R_EASY) congrat(); XGM2_fadeOutAndStop(60); eWait(100); musicEnd(); regist(TRUE, TRUE, bon); }
    }
}
