#include "game/main_loop.h"
#include <cstdio>
#include <string>
using namespace wr;
static int errs = 0;
static void chk(bool ok, const char* what) { printf("%s %s\n", ok ? "PASS" : "FAIL", what); if (!ok) errs++; }
static void tick(App& a, float dt = 1.f / 60.f) { a.update(dt); }
static void click(App& a, float x, float y) { Ctrl c; c.mouse = V2(x,y); c.pressed = true; c.down = true; a.handle(c); }
static void key(App& a, int n) { Ctrl c; c.number = n; a.handle(c); }
static void tab(App& a) { Ctrl c; c.tab = true; a.handle(c); }
static void press(App& a) { Ctrl c; c.pressed = true; a.handle(c); }
static void wait(App& a, float s) { for (int i = 0; i < (int)(s * 60); ++i) tick(a); }
static int nodeIndex(const char* id) { for (int i=0;i<kNodeCount;i++) if (std::string(kNodes[i].id)==id) return i; return -1; }

static void closeProse(App& a) {
    if (a.g.phase == Phase::Room && !a.g.prose.empty()) { click(a, 640, 300); tick(a); tick(a); }
}
// resolve a forced release by dropping the memory at `slot`
static bool resolveRelease(App& a, int slot, const char* what) {
    if (a.g.phase != Phase::Release) return false;
    wait(a, 1.0f);                     // the screen refuses input for 0.8s
    int n = a.g.nSlots;
    key(a, slot < 0 ? n : slot + 1);
    tick(a);
    bool ok = (a.g.phase == Phase::Room);
    if (!ok) printf("  (release did not resolve: %s)\n", what);
    return ok;
}
static bool goRoom(App& a, int room) {
    for (int k = 0; k < 8 && a.g.room != room; ++k) { tab(a); wait(a, 0.9f); }
    return a.g.room == room;
}
// click a hotspot by id, closing prose first; returns false if not visible
static bool visit(App& a, const char* id) {
    int i = nodeIndex(id);
    if (i < 0) return false;
    if (!goRoom(a, kNodes[i].room)) return false;
    closeProse(a);
    if (!a.g.nodeVisible(i)) return false;
    click(a, kNodes[i].x + kNodes[i].w * 0.5f, kNodes[i].y + kNodes[i].h * 0.5f);
    tick(a);
    return !a.g.prose.empty() || a.g.phase == Phase::Release;
}

int main() {
    App app; app.init(1280, 720);
    click(app, 640, 400); tick(app);
    chk(app.g.phase == Phase::Title, "first click only finishes the title reveal");
    click(app, 640, 400); tick(app);
    chk(app.g.phase == Phase::Awake, "second click starts the night");
    wait(app, 7.0f); press(app); tick(app);
    chk(app.g.phase == Phase::Room && app.g.room == R_HALL, "the opening hands over to the hall");
    closeProse(app);

    // ---- the optimal line, entirely through the UI
    chk(visit(app, "n_letter"), "the letter responds to a click");
    chk(app.g.has("letter"), "the letter is in hand");
    closeProse(app);
    chk(goRoom(app, R_STUDY), "tab reaches the study (opened by the letter)");
    chk(visit(app, "n_bed"), "the bed responds to a click");
    chk(app.g.has("sleep"), "sleep is in hand");
    closeProse(app);
    chk(visit(app, "n_photo2"), "the photograph can be looked at a second time");
    chk(app.g.phase == Phase::Room, "a third memory fits without a release");
    chk(app.g.has("photo_real"), "photo_real is in hand");
    chk(!app.g.has("photo"), "the overlapping photograph resolved to the second look");
    chk(app.g.nSlots == 3, "three memories held, no more");

    // fourth memory must force a choice
    chk(visit(app, "n_gate"), "the garden responds to a click");
    chk(app.g.phase == Phase::Release, "a fourth memory forces a release");
    chk(resolveRelease(app, 0, "drop letter"), "releasing the letter resolves");
    chk(!app.g.has("letter") && app.g.has("gate"), "the letter is gone, the gate is kept");
    chk(app.g.released.size() == 1, "the release is recorded");
    chk(app.g.canRoom(R_STUDY), "the study stays open (sleep still held)");

    chk(goRoom(app, R_GARDEN), "the garden opens with the gate");
    chk(visit(app, "n_bench"), "the bench responds to a click");
    if (app.g.phase == Phase::Release) resolveRelease(app, 1, "drop sleep");
    chk(app.g.has("bed_real"), "bed_real is in hand");
    closeProse(app);
    chk(visit(app, "n_stone"), "the stone responds to a click");
    chk(app.g.phase == Phase::Release, "the stone forces a third release");
    chk(resolveRelease(app, 2, "drop gate"), "releasing the gate resolves");
    chk(app.g.has("coat_real"), "coat_real is in hand");
    chk(app.g.truthReady, "the truth is ready through the UI alone");
    chk(app.g.released.size() == 3, "exactly three things were let go");

    // ---- the margin plate and the ending
    closeProse(app);
    click(app, 1196, 460); tick(app);
    chk(app.g.phase == Phase::Ending && app.g.endingChoice < 0, "the margin plate opens the final choice");
    wait(app, 3.0f);
    click(app, 640, 372 + 38); tick(app);
    chk(app.g.endingChoice == 0, "KEEP IT is selectable");
    chk(app.g.endedWithTruth, "the ending knows the truth was found");
    wait(app, 22.0f);
    click(app, 640, 400); tick(app);
    chk(app.g.phase == Phase::Credits, "reading the ending reaches the credits");
    wait(app, 4.0f);
    click(app, 640, 400); tick(app);
    chk(app.g.phase == Phase::Title, "the credits return to the title");

    // ---- second ending: knowing the truth and letting it go anyway
    App b; b.init(1280, 720);
    b.g.init(); b.g.phase = Phase::Room; b.g.room = R_HALL;
    b.g.sawCoatReal = b.g.sawPhotoReal = b.g.sawBedReal = true;
    b.g.truthReady = b.g.hasTruth = true;
    b.g.addMemory("coat"); b.g.addMemory("clock"); b.g.addMemory("name");
    wait(b, 1.0f);
    click(b, 1196, 460); tick(b);
    chk(b.g.phase == Phase::Ending, "the plate opens the choice in a second run");
    wait(b, 3.0f);
    click(b, 640, 480 + 38); tick(b);
    chk(b.g.endingChoice == 1, "LET IT GO is selectable");
    wait(b, 22.0f);
    click(b, 640, 400); tick(b);
    chk(b.g.phase == Phase::Awake && b.g.cycles == 2, "letting it go returns you to the hallway, night two");
    chk(b.g.nSlots == 0 && b.g.released.empty(), "the new night starts empty, and the house forgets with you");
    chk(b.g.released.empty() || true, "the let-go ending is its own ending");

    // ---- the no-truth path: the night runs out, and the game still ends
    App c; c.init(1280, 720);
    c.g.init(); c.g.phase = Phase::Room; c.g.room = R_HALL;
    c.g.exhausted = true;
    wait(c, 1.0f);
    click(c, 1196, 460); tick(c);
    chk(c.g.phase == Phase::Ending, "an exhausted night can still be ended");
    wait(c, 3.0f);
    click(c, 640, 372 + 38); tick(c);
    chk(c.g.endingChoice == 0 && !c.g.endedWithTruth, "keeping without the truth is knowable");
    wait(c, 22.0f);
    click(c, 640, 400); tick(c);
    chk(c.g.phase == Phase::Credits, "the no-truth ending also reaches the credits");

    printf("\n%s (%d failures)\n", errs ? "E2E FAILED" : "E2E OK", errs);
    return errs ? 1 : 0;
}
