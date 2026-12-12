// WHAT REMAINS - game logic.
#include "game.h"
#include "script.h"
#include "../core/type.h"
#include "../render/scene.h"
#include <cstring>
#include <set>
#include <cstdio>

namespace wr {

Game g;

Rain& rainRef() { static Rain r; return r; }
void rainUpdate(float dt) { rainRef().update(dt); }

// ---------------------------------------------------------------- helpers
static bool streq(const std::string& a, const char* b) {
    if (!b) return false;
    const char* pa = a.c_str();
    while (*pa && *b && *pa == *b) { ++pa; ++b; }
    return *pa == 0 && *b == 0;
}

bool Game::has(const char* id) const {
    if (!id) return false;
    for (int i = 0; i < nSlots; ++i)
        if (slots[i].id && streq(std::string(slots[i].id), id)) return true;
    return false;
}

// A room opens once you hold any memory that mentions it. The hall and kitchen are
// always open, because those are the rooms you can reach without remembering anything.
bool Game::canRoom(int r) const {
    switch (r) {
        case R_HALL:
        case R_KITCHEN:
            return true;
        case R_STUDY:
            return has("photo") || has("sleep") || has("sister") || has("tide") || has("letter");
        case R_GARDEN:
            return has("gate") || has("tide") || has("rain") || has("coat");
        default:
            return false;
    }
}

// Some hotspots only appear once you hold a specific memory. This is the core loop:
// what you chose to keep is what you are able to see.
bool Game::nodeVisible(int i) const {
    if (i < 0 || i >= kNodeCount) return false;
    const NodeDef& n = kNodes[i];
    if (n.room != room) return false;
    if (n.requires) return has(n.requires);
    return true;
}

int Game::nodeAt(V2 p) const {
    int best = -1;
    int bestScore = -1;
    for (int i = 0; i < kNodeCount; ++i) {
        if (!nodeVisible(i)) continue;
        const NodeDef& n = kNodes[i];
        if (p.x < n.x || p.x > n.x + n.w || p.y < n.y || p.y > n.y + n.h) continue;
        // gated hotspots beat ungated ones; a later definition beats an earlier one
        int score = (n.requires ? 100 : 0) + i;
        if (score > bestScore) { bestScore = score; best = i; }
    }
    return best;
}

static bool wasReleased(const Game& g, const char* id) {
    if (!id) return false;
    for (const auto& r : g.released)
        if (r == id) return true;
    return false;
}

void Game::addMemory(const char* id) {
    if (!id) return;
    const MemoryDef* m = findMemory(id);
    if (!m) return;
    if (has(id)) return;            // already held
    if (wasReleased(*this, id)) return;  // let go means let go
    allSeen.push_back(id);
    if (nSlots < maxSlots) {
        Slot& s = slots[nSlots++];
        s.id = m->id;
        s.age = 0.f;
        s.appear = 0.f;
        s.shake = 1.f;
    } else {
        // no room - force a release
        startRelease(id);
    }
}

void Game::startRelease(const char* incoming) {
    if (sawFirstRelease) {
        phase = Phase::Release;
    } else {
        phase = Phase::Release;
    }
    pendingMem = incoming;
    releaseT = 0.f;
    releaseHover = -1;
    releasePick = -1;
    releaseAnim = 0.f;
}

void Game::finishRelease(int idx) {
    if (idx < 0 || idx >= nSlots) return;
    released.push_back(slots[idx].id ? slots[idx].id : "");
    releasedCount++;
    // remove from array
    for (int i = idx; i < nSlots - 1; ++i) slots[i] = slots[i + 1];
    nSlots--;
    slots[nSlots] = Slot{};
    // add the incoming memory now that there is room
    if (pendingMem) {
        const MemoryDef* m = findMemory(pendingMem);
        if (m) {
            Slot& s = slots[nSlots++];
            s.id = m->id;
            s.age = 0.f;
            s.appear = 0.f;
            s.shake = 1.f;
            allSeen.push_back(m->id);
        }
        pendingMem = nullptr;
    }
    releaseAnim = 1.f;
    phase = Phase::Room;
    sawFirstRelease = true;
    // clear the prose so the player sees the consequence rather than the previous text
    prose.clear();
    proseTitle.clear();
    proseT = 0.f;
    checkProgress();
}

void Game::examine(int i) {
    if (i < 0 || i >= kNodeCount) return;
    const NodeDef& n = kNodes[i];
    focusedNode = i;
    focusT = 0.f;
    prose = n.body ? n.body : "";
    proseTitle = n.label ? n.label : "";
    proseT = 0.f;
    bool fresh = true;
    for (const auto& e : examined)
        if (e == n.id) { fresh = false; break; }
    if (fresh) { examined.push_back(n.id); discovered++; }
    if (n.givesMem) {
        // seeing one of the three realisations is permanent
        if (std::strcmp(n.givesMem, "coat_real") == 0) sawCoatReal = true;
        if (std::strcmp(n.givesMem, "photo_real") == 0) sawPhotoReal = true;
        if (std::strcmp(n.givesMem, "bed_real") == 0) sawBedReal = true;
        if (std::strcmp(n.givesMem, "truth") == 0) hasTruth = true;
        if (!has(n.givesMem)) addMemory(n.givesMem);
        // the truth is not a memory you pick up, it is a conclusion you cannot put down
        if (sawCoatReal && sawPhotoReal && sawBedReal) {
            hasTruth = true;
            truthReady = true;
        }
    }
    checkProgress();
}

// Called after anything that can change what is visible. A door can close for good:
// release the memory that opens it and the room is gone. That is the cost of the
// mechanic, but it must never strand the player, so this checks whether any hotspot
// is still reachable by *any* order of operations, and if not, the night simply ends.
void Game::checkProgress() {
    if (truthReady) return;

    auto alreadyRead = [&](const char* id) {
        for (const auto& e : examined)
            if (e == id) return true;
        return false;
    };
    auto roomOpenable = [&](int r, const std::set<std::string>& A) {
        if (r == R_HALL || r == R_KITCHEN) return true;
        const char* keys[] = {"photo", "sleep", "sister", "tide", "letter",
                              "gate",  "tide",  "rain",   "coat", nullptr};
        const char* keys2[] = {"gate", "tide", "rain", "coat", nullptr};
        const char** k = (r == R_STUDY) ? keys : keys2;
        int limit = (r == R_STUDY) ? 5 : 4;
        for (int i = 0; i < limit; ++i)
            if (A.count(k[i])) return true;
        return false;
    };

    // optimistic closure: treat everything still obtainable as obtainable at once.
    // this deliberately ignores the three-slot limit, so it errs toward "not stuck".
    std::set<std::string> A;
    for (int i = 0; i < nSlots; ++i)
        if (slots[i].id) A.insert(slots[i].id);
    for (bool grew = true; grew;) {
        grew = false;
        for (int i = 0; i < kNodeCount; ++i) {
            const NodeDef& n = kNodes[i];
            if (alreadyRead(n.id)) continue;
            if (!roomOpenable(n.room, A)) continue;
            if (n.requires && !A.count(n.requires)) continue;
            if (n.givesMem && !A.count(n.givesMem) && !wasReleased(*this, n.givesMem)) {
                A.insert(n.givesMem);
                grew = true;
            }
        }
    }
    int live = 0;
    for (int i = 0; i < kNodeCount; ++i) {
        const NodeDef& n = kNodes[i];
        if (alreadyRead(n.id)) continue;
        if (!roomOpenable(n.room, A)) continue;
        if (n.requires && !A.count(n.requires)) continue;
        ++live;
    }
    if (live == 0) exhausted = true;
}

void Game::goToRoom(int r) {
    if (!canRoom(r)) return;
    static const float sx = 1.f;
    (void)sx;
    pendingRoom = r;
    fadeDir = 1.f;
    fade = 0.f;
    phase = Phase::Room;
}

void Game::init() {
    *this = Game{};
    phase = Phase::Title;
    phaseT = 0.f;
}

void Game::layout() {}

// ---------------------------------------------------------------- update
void Game::update(float dt) {
    t += dt;
    phaseT += dt;
    proseT += dt;
    focusT += dt;

    // transitions
    if (fadeDir != 0.f) {
        fade += fadeDir * dt * 2.6f;
        if (fadeDir > 0.f && fade >= 1.f) {
            fade = 1.f;
            if (pendingRoom >= 0) {
                room = pendingRoom;
                pendingRoom = -1;
                focusedNode = -1;
                prose.clear();
                proseTitle.clear();
                proseT = 0.f;
            }
            fadeDir = -1.f;
        } else if (fadeDir < 0.f && fade <= 0.f) {
            fade = 0.f;
            fadeDir = 0.f;
        }
    }

    for (int i = 0; i < nSlots; ++i) {
        slots[i].age += dt;
        slots[i].appear = minf(1.f, slots[i].appear + dt * 3.4f);
        slots[i].shake = maxf(0.f, slots[i].shake - dt * 2.2f);
    }
    releaseAnim = maxf(0.f, releaseAnim - dt * 2.f);

    // opening -> awake
    if (phase == Phase::Title) {
        if (mouseDown || t > 2.4f) {
            // wait for input in the renderer; the renderer advances us
        }
    }
}

// ---------------------------------------------------------------- slot layout
// Slot chips are laid out left to right and wrap; widths depend on the text length
// so each memory takes up proportional visual room.
float Game::slotWidthFor(const char* id) const {
    const MemoryDef* m = findMemory(id);
    if (!m) return 200.f;
    float w = textWidth(m->text, 17.f, 0.f) + 38.f;
    return clampf(w, 150.f, 360.f) * m->weight;
}

V2 Game::slotPos(int i) const { return V2(140.f + (float)i * 210.f, 605.f); }
float Game::slotW(int i) const { return 190.f; }

void Game::beginEnding(int choice) {
    endingChoice = choice;
    endedWithTruth = truthReady;
    // the credits report the choice, not the knowledge
    phase = Phase::Ending;
    phaseT = 0.f;
}

} // namespace wr
