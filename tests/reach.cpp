// The safety property: whatever the player releases, the night can always end.
// Four thousand randomised playthroughs, dropping memories at random.
#include "game/game.h"
#include "game/script.h"
#include <cstdio>
#include <string>
using namespace wr;

int main() {
    int stuck = 0, truth = 0, exhausted = 0, tooLong = 0;
    const int runs = 4000;
    unsigned seed = 20261212u;
    for (int run = 0; run < runs; ++run) {
        g.init();
        g.phase = Phase::Room;
        g.room = R_HALL;
        int guard = 0;
        while (guard++ < 300 && !g.truthReady && !g.exhausted) {
            int cand[64], nc = 0;
            for (int r = 0; r < R_COUNT; ++r) {
                if (!g.canRoom(r)) continue;
                int prev = g.room;
                g.room = r;
                for (int i = 0; i < kNodeCount; ++i) {
                    if (!g.nodeVisible(i)) continue;
                    bool seen = false;
                    for (const auto& e : g.examined)
                        if (e == kNodes[i].id) seen = true;
                    if (!seen && nc < 64) cand[nc++] = i;
                }
                g.room = prev;
            }
            if (nc == 0) break;
            seed = seed * 1103515245u + 12345u;
            int pick = cand[(seed >> 16) % nc];
            g.goToRoom(kNodes[pick].room);
            for (int i = 0; i < 40; ++i) g.update(0.05f);
            g.examine(pick);
            if (g.phase == Phase::Release) {
                seed = seed * 1103515245u + 12345u;
                g.finishRelease((int)((seed >> 16) % g.nSlots));
            }
        }
        if (g.truthReady) truth++;
        else if (g.exhausted) exhausted++;
        else stuck++;
        if (g.released.size() > 12) tooLong++;
    }
    printf("runs=%d  truth=%d  exhausted=%d  stuck=%d\n", runs, truth, exhausted, stuck);
    if (tooLong) printf("  (runs with more than 12 releases: %d)\n", tooLong);
    printf("%s\n", stuck ? "REACH FAILED: a run could neither find the truth nor end"
                         : "REACH OK: no dead ends");
    return stuck ? 1 : 0;
}
