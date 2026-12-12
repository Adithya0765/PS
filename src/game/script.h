// WHAT REMAINS - the script.
//
// Every line of text in the game lives here. This file is the content; the engine
// only decides when a line is shown and what the player is allowed to do about it.
#pragma once
#include <cstring>

namespace wr {

// A memory is a single fact you can hold in one of five slots.
// id      - stable key, used for flags and story logic
// text    - what appears in the slot (short: it must fit a small chip)
// full    - the longer echo, shown when you examine the memory itself
// weight  - how much "room" it takes. Some memories are heavier than others.
struct MemoryDef {
    const char* id;
    const char* text;
    const char* full;
    float weight;
};

// Rooms the player can walk between.
enum RoomId { R_HALL = 0, R_KITCHEN, R_STUDY, R_GARDEN, R_COUNT };

// A thing you can look at.
struct NodeDef {
    const char* id;
    RoomId room;
    const char* label;       // the examining verb phrase, e.g. "the coat on the hook"
    const char* body;        // the prose. \n separates paragraphs.
    const char* givesMem;    // memory id granted (or nullptr)
    float x, y, w, h;        // hotspot rect within the room's 1280x720 frame
    const char* requires;    // memory id you must hold before this appears, or nullptr
};

// --------------------------------------------------------------------------
// MEMORY TABLE
// --------------------------------------------------------------------------
static const MemoryDef kMemories[] = {
    {"coat", "her coat is still on the hook",
     "Wool, salt at the collar. Too small across the shoulders for you. She wore it down to "
     "the water every morning, and every morning you told her the cliff road was dangerous "
     "when it rained.", 1.f},

    {"cups", "two cups on the drainer",
     "One still wet. You have not had a visitor in eleven months. You wash your own cup and "
     "leave it to dry, and you are certain of this, because you have done it eleven months of "
     "mornings.", 1.f},

    {"phone", "Sister Ruth expects you",
     "\"You didn't come down for breakfast.\" A voice that knows your name and your habits. "
     "You do not know hers. Somewhere there is a place you are supposed to be, and someone "
     "who notices when you are not.", 1.2f},

    {"photo", "a photograph with a folded corner",
     "The two of you at the harbour. Her hair is longer. You are holding a fish you did not "
     "catch. The corner is folded because you have looked at it too many times, not because "
     "it was damaged.", 1.f},

    {"letter", "an unopened letter",
     "Addressed to you, in her hand. Postmarked four days ago. You have not opened it. You "
     "cannot remember deciding not to.", 1.4f},

    {"gate", "the garden gate was left open",
     "She always closed it. You always told her to close it. This morning it is open, and the "
     "grass is flattened in a line toward the cliff, and the mud has taken one set of "
     "footprints and not given them back.", 1.2f},

    {"rain", "it has been raining for eleven months",
     "You remember the rain starting. You cannot remember it stopping. The kitchen window has "
     "not been clean since, and you have stopped noticing that it is dirty.", 1.f},

    {"clock", "the hallway clock stopped at 6:40",
     "It has not ticked since the morning she left. You wind it every Sunday out of habit. "
     "It runs for a moment and stops again at the same minute, as though the house is "
     "refusing to move on without her.", 1.2f},

    {"sleep", "you have not slept in the bed since",
     "You sleep in the chair. The bed is made. It has been made for eleven months and you have "
     "not been able to unmake it, because unmaking it would mean the day is over, and the day "
     "cannot be over until she comes back to it.", 1.4f},

    {"name", "your name is Thomas Ashcombe",
     "You had to think about it. You know the shape of it, the way it sits in a mouth. Some "
     "mornings it takes a moment to arrive. It is arriving a little later each year.", 1.f},

    {"tide", "the tide comes in at 6:40",
     "You know this the way you know your own hands. You have walked the cliff road at that "
     "hour every morning of your marriage. The tide turns, and the water takes the sand back, "
     "and it gives the sand back again. It always gives it back.", 1.2f},

    {"sister", "Sister Ruth is a nurse, not a sister",
     "Not family. She comes on Tuesdays. She leaves the cups on the drainer and does not wash "
     "them, because last time she washed them you did not believe she had been.", 1.6f},

    // ---- the four fragments that only appear deep in the loop
    {"coat_real", "the coat is too small for anyone to wear",
     "It is a child's coat. It has always been a child's coat. You have been putting a "
     "woman's shape into it for eleven months because the alternative is that you have been "
     "grieving the wrong person, in the wrong order, for the wrong length of time.", 1.8f},

    {"photo_real", "there is no one beside you in the photograph",
     "The harbour. The fish. Your own arm around an empty space that the camera did not think "
     "was empty. The paper has worn thin exactly where a second person would have been.", 1.8f},

    {"bed_real", "the bed has not been slept in, in either side",
     "Not just her side. Both. The pillows are plumped. There is no hollow anywhere in the "
     "mattress. You have been sleeping in the chair for eleven months and telling yourself it "
     "is because of her.", 1.8f},

    {"truth", "she has been gone for eleven months",
     "Not this morning. Not an hour. Eleven months, and the cups and the coat and the clock and "
     "the open gate are not a morning you have to get through. They are a house you have been "
     "keeping exactly as it was, because keeping it is the only thing you have left to do "
     "with your hands.", 2.0f},
};
static const int kMemoryCount = (int)(sizeof(kMemories) / sizeof(kMemories[0]));

inline const MemoryDef* findMemory(const char* id) {
    if (!id) return nullptr;
    for (int i = 0; i < kMemoryCount; ++i) {
        // no strcmp include wanted here; small manual compare
        const char* a = kMemories[i].id;
        const char* b = id;
        while (*a && *b && *a == *b) { ++a; ++b; }
        if (*a == 0 && *b == 0) return &kMemories[i];
    }
    return nullptr;
}

// --------------------------------------------------------------------------
// ROOMS AND HOTSPOTS
// --------------------------------------------------------------------------
static const NodeDef kNodes[] = {
    // ---------------- HALL
    {"n_coat", R_HALL, "the coat on the hook",
     "Wool. Salt at the collar, dried white, the way salt dries.\n\n"
     "It is still wet at the shoulders.",
     "coat", 326, 186, 130, 290, nullptr},

    {"n_clock", R_HALL, "the hallway clock",
     "Stopped. You wind it on Sundays out of habit and it runs for a moment and stops again at "
     "the same minute, as though the house is refusing to move on without her.",
     "clock", 760, 178, 140, 150, nullptr},

    {"n_letter", R_HALL, "the letter on the mat",
     "Addressed to you, in her hand. Postmarked four days ago.\n\n"
     "You have not opened it. You cannot remember deciding not to.",
     "letter", 858, 482, 116, 50, nullptr},

    {"n_mirror", R_HALL, "yourself, in the mirror",
     "A man in a hallway. You have to look for a moment before you are sure which one is the "
     "reflection.\n\n"
     "You had to think about your own name just now. It arrived, but it was late.",
     "name", 1136, 196, 104, 280, nullptr},

    {"n_door", R_HALL, "the front door",
     "Locked from the inside. The key is in the lock, on your side.\n\n"
     "Whatever came in this morning did not use the door.",
     nullptr, 32, 232, 124, 274, nullptr},

    // ---------------- KITCHEN
    {"n_cups", R_KITCHEN, "the cups on the drainer",
     "Two cups. One is still wet at the bottom.\n\n"
     "You live alone. You have lived alone for eleven months. You wash your own cup and leave "
     "it to dry, every morning, and you are certain of this.",
     "cups", 418, 424, 146, 62, nullptr},

    {"n_phone", R_KITCHEN, "the telephone",
     "The cord is stretched across the room, as though someone answered it in a hurry and took "
     "it with them to the window.\n\nThe dial tone is steady.",
     "phone", 848, 292, 104, 78, nullptr},

    {"n_window", R_KITCHEN, "the window",
     "Rain. It has been raining for eleven months. You remember it starting. You cannot "
     "remember it stopping.\n\n"
     "The glass has not been clean since, and you have stopped noticing that it is dirty.",
     "rain", 146, 136, 334, 320, nullptr},

    {"n_gate", R_KITCHEN, "the garden, through the glass",
     "The gate is open.\n\n"
     "She always closed it. You always told her to close it. The grass is flattened in a line "
     "toward the cliff, and the mud has taken one set of footprints and not given them back.",
     "gate", 1036, 246, 208, 228, nullptr},

    {"n_kettle", R_KITCHEN, "the kettle",
     "Still warm.\n\n"
     "You did not make tea this morning. You are almost sure you did not make tea this morning.",
     nullptr, 958, 404, 100, 80, nullptr},

    // ---------------- STUDY
    {"n_photo", R_STUDY, "the photograph on the desk",
     "The two of you at the harbour. Her hair is longer.\n\n"
     "The corner is folded, because you have looked at it too many times, not because it was "
     "damaged.",
     "photo", 320, 414, 146, 104, nullptr},

    {"n_bed", R_STUDY, "the bed through the doorway",
     "Made. Neat. It has been made for eleven months.\n\n"
     "You sleep in the chair. You have told yourself this is because of her.",
     "sleep", 858, 338, 252, 214, nullptr},

    {"n_diary", R_STUDY, "a page of her handwriting",
     "\"Tide at 6:40. Thomas forgets his coat, Thomas forgets the gate. I have started leaving "
     "notes where he puts his hands.\"\n\n"
     "The handwriting is not steady. It is a hand that was tired.",
     "tide", 518, 436, 156, 86, nullptr},

    {"n_photo2", R_STUDY, "the photograph, again",
     "You look at it properly this time.\n\n"
     "The harbour. The fish. Your own arm, reaching around a space the camera did not think was "
     "empty. The paper is worn thin exactly where a second person would have been, and it has "
     "worn thin because you have put your thumb there, over and over, for eleven months.",
     "photo_real", 320, 414, 146, 104, "sleep"},

    {"n_sister", R_STUDY, "a card from Sister Ruth",
     "\"Tuesday as usual. I will leave the cups. Do not wash them, Thomas, I mean it - you will "
     "not believe I was here, and then we will have this conversation again.\"\n\n"
     "Signed with a surname you do not know.",
     "sister", 262, 534, 76, 52, nullptr},

    // ---------------- GARDEN
    {"n_cliff", R_GARDEN, "the cliff road",
     "The rain has made it a river of mud. The path goes down toward the water and the water "
     "is where it always is.\n\n"
     "There are footprints going down. There are no footprints coming back.",
     "tide", 196, 596, 470, 124, nullptr},

    {"n_bench", R_GARDEN, "the bench",
     "Her bench, facing the water. Two depressions in the wood where two people sat.\n\n"
     "The one on the left has not been sat in for a long time, and the wood has swollen and "
     "closed over it.",
     "bed_real", 316, 466, 232, 124, "sleep"},

    {"n_stone", R_GARDEN, "a stone, standing upright in the grass",
     "It has been here long enough to have moss along one edge.\n\n"
     "There are letters cut into it. You cannot read them from this angle, and you do not step "
     "closer.",
     "coat_real", 156, 430, 84, 176, "gate"},
};
static const int kNodeCount = (int)(sizeof(kNodes) / sizeof(kNodes[0]));

// --------------------------------------------------------------------------
// OPENING PROSE - the game's first breath
// --------------------------------------------------------------------------
static const char* kTitle = "WHAT REMAINS";
static const char* kSubtitle = "One night. Three things you can keep.";

static const char* kOpening[] = {
    "You wake in a hallway you know.",
    "There is a coat on the hook by the door. It is still wet.",
    "You have been here before. You are almost sure of it.",
};
static const int kOpeningCount = 3;

// Each return to the house is shorter and more certain than the last. The player
// is not told that "let it go" restarts the night; they are shown it.
static const char* kOpening2[] = {
    "You are in the hallway again.",
    "The coat is dry at the collar now. You do not remember drying it.",
    "You have done this before. That is the first thing you have been sure of.",
};
static const char* kOpening3[] = {
    "The hallway. The hook. The clock, still stopped.",
    "The cups will be warm. The gate will be open. You know the order of things.",
    "There is a way to stop doing this. You keep not choosing it.",
};
static const int kOpeningLaterCount = 3;

// Small variations so the house does not feel like a loop with a counter.
static const char* nightOpening(int cycle) {
    if (cycle <= 1) return nullptr;         // kOpening
    return (cycle == 2) ? kOpening2[0] : kOpening3[0];
}
static const char** openingLines(int cycle) {
    if (cycle <= 1) return kOpening;
    return (cycle == 2) ? kOpening2 : kOpening3;
}
static const char* nightName(int cycle) {
    static const char* n[] = {"ONE", "TWO", "THREE", "FOUR", "FIVE"};
    return (cycle >= 1 && cycle <= 5) ? n[cycle - 1] : "ONE";
}

// shown the first time a slot is forced to empty
static const char* kFirstRelease[] = {
    "Something has to go.",
    "You cannot hold all of this at once. Nobody could.",
    "",
    "Choose what to let go of.",
};
static const int kFirstReleaseCount = 5;

// --------------------------------------------------------------------------
// ENDINGS
// --------------------------------------------------------------------------
struct EndingDef {
    const char* id;
    const char* title;
    const char* lines[12];
    int count;
    bool requiresTruth;
};

static const EndingDef kEndings[] = {
    {"keep", "KEEP THE TRUTH",
     {
         "You take the coat down. It is lighter than it looks, because it is empty, because it has",
         "been empty for eleven months, and you fold it badly and put it in the cupboard.",
         "",
         "You sit on the edge of the bed. The mattress holds your weight and nothing else. In the",
         "morning someone will come and leave two cups on the drainer, and you will wash both of",
         "them, and you will believe her, and you will say her name out loud to the empty hallway",
         "because you have finally worked out whose name it is.",
         "",
         "It will hurt every day. You will learn to carry it.",
         "That is not the same as being cured. It is the whole of it.",
     },
     10,
     true},

    {"release", "LET IT GO",
     {
         "You take the coat down and hang it back up. Wet wool. Salt at the collar. You smooth the",
         "shoulders, the way you have every morning for eleven months.",
         "",
         "The clock has not stopped. Somewhere the kettle is coming to the boil. There is a second",
         "cup on the drainer, still warm, and the gate is closed, because you closed it, because",
         "she always asked you to and this morning you remembered.",
         "",
         "You will not remember tomorrow. That is the arrangement you have made, and you have made",
         "it before, and you will make it again.",
         "",
         "You will wake up happy. You will wake up.",
     },
     10,
     false},
};
static const int kEndingCount = 2;

// --------------------------------------------------------------------------
// room display names
// --------------------------------------------------------------------------
// which stroke icon stands for a memory
static int memoryIcon(const char* id) {
    struct M { const char* id; int icon; };
    static const M m[] = {
        {"coat", 0},      {"clock", 1},   {"cups", 2},     {"photo", 3},
        {"gate", 4},      {"rain", 5},    {"letter", 6},   {"sleep", 7},
        {"bed_real", 7},  {"stone", 8},   {"name", 9},     {"sister", 6},
        {"tide", 5},      {"phone", 6},   {"coat_real", 0},{"photo_real", 3},
        {"truth", 9},
    };
    if (!id) return 10;
    for (const auto& e : m)
        if (std::strcmp(e.id, id) == 0) return e.icon;
    return 10;
}

static const char* roomName(int r) {
    static const char* n[] = {"THE HALL", "THE KITCHEN", "THE STUDY", "THE GARDEN"};
    return (r >= 0 && r < R_COUNT) ? n[r] : "";
}
static const char* roomSubline(int r, int loops) {
    static const char* first[] = {
        "where you woke up",
        "two cups, one still wet",
        "where you used to read",
        "the gate is open",
    };
    static const char* later[] = {
        "where you always wake up",
        "the cups are where she left them",
        "the bed has not been undone",
        "the grass has not stood up again",
    };
    return (loops > 1) ? later[r] : first[r];
}

} // namespace wr
