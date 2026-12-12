// The optimal line: proves the truth is reachable in exactly three releases,
// and that the three releases are the price of the three realisations.
#include "game/game.h"
#include "game/script.h"
#include <cstdio>
#include <string>
using namespace wr;
static int fails = 0;
static int idxOf(const char* id) {
    for (int i = 0; i < g.nSlots; ++i)
        if (g.slots[i].id && std::string(g.slots[i].id) == id) return i;
    return -1;
}
static void expect(bool ok, const char* what) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) fails++;
}
static void visit(int room, const char* node, const char* drop) {
    g.goToRoom(room);
    for (int i = 0; i < 40; ++i) g.update(0.05f);
    int def = -1;
    for (int i = 0; i < kNodeCount; ++i)
        if (std::string(kNodes[i].id) == node) def = i;
    if (def < 0) { expect(false, node); return; }
    const NodeDef& n = kNodes[def];
    int ni = g.nodeAt(V2(n.x + n.w * 0.5f, n.y + n.h * 0.5f));
    expect(ni >= 0, node);
    if (ni < 0) return;
    g.examine(ni);
    if (g.phase == Phase::Release) {
        int d = drop ? idxOf(drop) : 0;
        g.finishRelease(d < 0 ? 0 : d);
    }
}
int main() {
    g.init();
    g.phase = Phase::Room;
    visit(R_HALL, "n_letter", nullptr);
    visit(R_STUDY, "n_bed", nullptr);
    visit(R_STUDY, "n_photo2", "letter");
    visit(R_KITCHEN, "n_gate", nullptr);
    visit(R_GARDEN, "n_bench", "photo_real");
    visit(R_GARDEN, "n_stone", "sleep");
    printf("\n");
    expect(g.truthReady, "truth ready");
    expect((int)g.released.size() == 3, "exactly three releases");
    expect(g.sawCoatReal && g.sawPhotoReal && g.sawBedReal, "all three realisations seen");
    printf("\n%s (%d failures)\n", fails ? "PATH FAILED" : "PATH OK", fails);
    return fails ? 1 : 0;
}
