// WHAT REMAINS - game state and the memory mechanic.
#pragma once
#include "../core/math.h"
#include <vector>
#include <string>

namespace wr {

enum class Phase {
    Title,      // the opening plate
    Awake,      // the opening prose, then the hall
    Room,       // exploring a room, examining
    Release,    // choosing a memory to let go of
    Ending,     // the final choice or the final text
    Credits
};

struct Slot {
    const char* id = nullptr;   // memory id
    float age = 0.f;            // seconds held, for the "fading" animation
    float appear = 0.f;         // 0..1 entry animation
    float shake = 0.f;          // when just added
};

struct MemRef {
    std::string id;
};

struct Game {
    Phase phase = Phase::Title;
    int room = 0;
    int loops = 0;              // how many times the night has ended
    int cycles = 1;             // which night this is (1-based). let-go increments it.
    float t = 0.f;              // total elapsed, for idle animation
    float phaseT = 0.f;         // time in the current phase

    Slot slots[6];
    int nSlots = 0;
    int maxSlots = 3;   // the limit is the whole game: 3 held, everything else lost

    // what is currently on screen
    std::string prose;          // the body text of the last examined thing
    std::string proseTitle;     // its label
    float proseT = 0.f;         // reveal counter

    // examination state
    int focusedNode = -1;       // index into kNodes, or -1
    float focusT = 0.f;
    int hoverNode = -1;

    // release state
    float releaseT = 0.f;
    int releaseHover = -1;
    int releasePick = -1;
    float releaseAnim = 0.f;
    const char* pendingMem = nullptr;   // memory waiting for a slot

    // the memory the player wants to examine (from the slot bar)
    int inspectSlot = -1;

    // story flags
    bool sawFirstRelease = false;
    // witnessing is permanent, holding is not: you can forget a thing but you cannot
    // un-see it. The truth unlocks from what you have *seen*, which is why capacity
    // constrains the journey rather than the destination.
    bool sawCoatReal = false;
    bool sawPhotoReal = false;
    bool sawBedReal = false;
    bool hasTruth = false;
    bool truthReady = false;   // all three seen: the final choice is available
    bool exhausted = false;    // every remaining door is closed: witness the bad night
    int discovered = 0;        // hotspots opened, counted for the credits
    int releasedCount = 0;
    std::vector<std::string> released;  // ids let go, for the ending
    std::vector<std::string> allSeen;   // every memory id ever held
    std::vector<std::string> examined;  // every hotspot id already read

    // the ending choice
    int endingChoice = -1;
    bool endedWithTruth = false;   // the night was understood before it was ended

    // transition
    float fade = 0.f;
    float fadeDir = 0.f;   // 1 = fading out, -1 = in
    int pendingRoom = -1;

    // cursor
    V2 mouse;
    bool mouseDown = false;

    // ==== API ====
    void init();
    void update(float dt);
    void layout();

    bool has(const char* id) const;
    bool canRoom(int r) const;
    void addMemory(const char* id);
    void startRelease(const char* incoming);
    void finishRelease(int slotIndex);
    void examine(int nodeIndex);
    void goToRoom(int r);
    void beginEnding(int choice);
    void checkProgress();

    // helper: does the player hold any memory that reveals this node?
    bool nodeVisible(int nodeIndex) const;

    // Which hotspot is under the cursor? When two overlap (a thing and the same
    // thing seen again) the more specific - the one that requires a memory wins.
    int nodeAt(V2 p) const;

    float slotW(int i) const;
    V2 slotPos(int i) const;
    float slotWidthFor(const char* id) const;
};

extern Game g;

// rain lives in the render layer but the sim clock drives it
void rainUpdate(float dt);

} // namespace wr
