#pragma once
// The bars drawn at most this often (see Island::StepVisualizer): a hair
// under a 60th, like kWindowFrameSeconds, so that every frame of a 60 Hz
// screen, a little early, passes (exactly a 60th kept them at 30).
constexpr double kVizFrameSeconds = 0.0125;
// A meter's peak at most this low is silence.
constexpr float kVizSilentPeak = 0.001f;
// Its seven bars (an odd count: one in the middle), the middle one the
// tallest; the sound reaches each one this many readings after the one
// inside it (from the middle out), so the levels of the last readings are
// kept. Each one also sways a little, two waves at its own speed (radians a
// second, none a multiple of another, so they never move together).
constexpr size_t kVizBars = 7;
constexpr float kVizShape[kVizBars] = {0.5f,  0.73f, 0.93f, 1.0f,
                                       0.93f, 0.73f, 0.5f};
constexpr float kVizSpeeds[kVizBars] = {4.3f, 5.9f, 3.7f, 6.4f,
                                        4.9f, 5.3f, 4.6f};
constexpr size_t kVizLagReadings = 2;
constexpr size_t kVizHistory = kVizBars / 2 * kVizLagReadings + 1;
// The bars' width, the room between them and their highest, at an icon
// scale, as chosen (islandVizWidth, islandVizSpacing, islandVizHeight);
// how wide they are together.
struct VizBarsLook {
    float bar;
    float gap;
    float most;
    float total;
};
VizBarsLook VizLook(float iconScale) {
    VizBarsLook look;
    look.bar = std::max(
        2.0f, std::round(2.5f * iconScale * g_settings.islandVizWidth / 100));
    look.gap = std::max(
        1.0f,
        std::round(1.5f * iconScale * g_settings.islandVizSpacing / 100));
    look.most = std::round(15 * iconScale * g_settings.islandVizHeight / 100);
    look.total = kVizBars * look.bar + (kVizBars - 1) * look.gap;
    return look;
}
// What's playing on the minimized line (islandMusicLine, #7045): instead of
// the line, a thin pill with the song's cover and the visualizer's bars (a
// smaller look of them), a little thicker than the line, like macOS's
// compact "Now Playing". It shows hidden (minimized, or the Bar hidden into
// its clock's pill), not upright (no room across), while something plays or
// stopped less than kMusicLineGrace ago (a pause, the next song coming).
constexpr float kMusicLineThickness = 18;
constexpr float kMusicLineCover = 12;
constexpr float kMusicLineBarsScale = 0.75f;
constexpr double kMusicLineGrace = 3;
// What plays there: what's playing plays and, with apps chosen for the
// visualizer (VizApps, #7343), one of them is heard, like the pill's
// visualizer item.
bool MusicLinePlays(bool mediaPlaying, bool appsChosen, bool appHeard) {
    return mediaPlaying && (!appsChosen || appHeard);
}
bool MusicLineShows(bool on,
                    bool hidden,
                    bool upright,
                    bool present,
                    bool playing,
                    double sinceStopped) {
    return on && hidden && !upright && present &&
           (playing || sinceStopped < kMusicLineGrace);
}

// Its cover and bars side by side (the bars `barsWidth` wide).
float MusicLineContent(float barsWidth, float scale) {
    return std::round((kMusicLineCover + 6) * scale) + barsWidth;
}

// Alone on the line: centered on it with room around the cover and bars,
// against the line's edge (`edgeY`, the window's top or bottom) and as far
// past it as it's thick, so only its far corners show rounded (like the
// clock's pill against the edge, islandHideClockEdge).
D2D1_RECT_F MusicLineRect(float centerX,
                          float edgeY,
                          float barsWidth,
                          float scale) {
    const float width =
        MusicLineContent(barsWidth, scale) + std::round(20 * scale);
    const float thin = std::round(kMusicLineThickness * scale);
    return {centerX - width / 2, edgeY - thin, centerX + width / 2,
            edgeY + thin};
}

// Faísca, the island's pet (islandPet; it grew from the line's pet, #7045):
// a small orb of light with two soft eyes, an item of the pill of its own
// (and, with islandPetLine, on the minimized line). Its eyes follow the
// mouse, it blinks, does little things by itself, dances with the music and
// shows what the PC is doing (see PetMoodFor). One PetAnim for each pet
// drawn; the island steps it only while something moves (see
// Island::PetTick). The look's sizes are fractions of the pet's height `h`.
constexpr WCHAR kGlyphPet = 0xE945;
// Toothless' own (a Night Fury: the crescent moon; Segoe's icon fonts have no
// dragon): his tab, his pet's row and his pill in the pills' lists.
constexpr WCHAR kGlyphToothless = 0xE708;
// How far it shows against the screen's edge on the line, along the top or
// bottom and along a side, and its height there (scale 1).
constexpr float kPetThickness = 22;
constexpr float kPetSideThickness = 28;
constexpr float kPetLineSize = 20;
// The island looks at the mouse this often while a pet shows and the mouse
// moves (her eyes following it), this often while she's idle, a picture
// this often while it works hard or dances (at most), and this often while
// it sleeps (the z drifting up).
constexpr UINT_PTR kPetTimerId = 95;
constexpr UINT kPetPollMs = 100;
constexpr UINT kPetIdleMs = 250;
constexpr UINT kPetFrameMs = 33;
constexpr UINT kPetSleepMs = 250;
// After this long asleep she rests drawn still, without the z (see
// PetAnim::resting): the island stops drawing for her.
constexpr double kPetSleepStillSeconds = 120;
// The Vice theme's neon flowing (islandViceFlow): its own timer, a step
// about 30 times a second (see Island::UpdateViceFlowTimer). Windows'
// timers go by its 15.6 ms tick: a 33 ms one comes every third tick (21 a
// second), 30 ms every second one (32 a second; on a finer clock, still
// one step each kIdleFrameSeconds at most).
constexpr UINT_PTR kViceFlowTimerId = 102;
constexpr UINT kViceFlowMs = 30;
// Asleep after this long without the mouse or the keyboard.
constexpr double kPetSleepSeconds = 60;
// The eyes look all the way at the mouse from this far (scale 1).
constexpr float kPetLookReach = 180;
// Where the eyes look for the mouse `dx`, `dy` away (pixels at `scale`):
// towards it, all the way from kPetLookReach on; ahead within a pixel.
D2D1_POINT_2F PetLookAt(float dx, float dy, float scale) {
    const float distance = std::hypot(dx, dy);
    if (distance >= 1) {
        const float share = std::min(1.0f, distance / (kPetLookReach * scale));
        return {dx / distance * share, dy / distance * share};
    }
    return {0, 0};
}
// The longest name (islandPetName).
constexpr size_t kPetNameMax = 16;
// On the pill: as tall as this share of the pill (a little wider), and
// its ask bubble every this many seconds.
constexpr float kPetPillShare = 0.86f;
constexpr double kPetBubblePeriod = 12;
// From what use (percent) of the processor, the memory or the graphics card
// it works hard (islandPetBusyLimit, a slider).
constexpr int kPetBusyMin = 50;
constexpr int kPetBusyMax = 100;
constexpr int kPetBusyDefault = 85;
constexpr int kPetBusyStep = 5;
// Her size, in percent of the item's height (islandPetSize, a
// slider). Up to 160% for big screens at a small scale (a 32" 4K at 100%
// left her a few millimeters tall on the line, Discord); over 100% she has
// her own window over the island (see PetWindowWanted).
constexpr int kPetSizeMin = 70;
constexpr int kPetSizeMax = 160;
constexpr int kPetSizeDefault = 100;
constexpr int kPetSizeStep = 5;
// The room her small pill keeps beside her when she's alone on the hidden
// island (islandPetRoom, a slider, % of the usual room).
constexpr int kPetRoomMin = 0;
constexpr int kPetRoomMax = 300;
constexpr int kPetRoomDefault = 100;
constexpr int kPetRoomStep = 10;
// How far her place on the hidden island's line moves away from the
// screen's edge (towards it below 0), in pixels at 100% (islandPetLineShift,
// a slider; see LinePetPlace).
constexpr int kPetLineShiftMin = -10;
constexpr int kPetLineShiftMax = 30;
constexpr int kPetLineShiftDefault = 0;
constexpr int kPetLineShiftStep = 2;

enum class PetMood {
    Idle,
    Music,
    Notify,
    Focus,
    Cpu,
    Ram,
    Gpu,
    Tired,
    Sleep,
    Hungry,
    Thirsty,
    Lonely,
    Holding,
    // Her fun low (her games on, see PetCareNeedOf): bored, then moping.
    Bored,
    Moping
};
constexpr int kPetMoods = (int)PetMood::Moping + 1;
// What care asks for (see Island::PetCareNeed).
enum class PetNeed { None, Hungry, Thirsty, Lonely, Bored, Moping };
// Something that happens to it, played once (see PetAnim::Trigger).
enum class PetEvent { Notify, Eat, Drink, Love, Wake, Happy };

// How it looks in a mood: its light, size and height, how open the eyes are
// and their slant, happy eyes (the lower lids up), the color lost, bluer,
// warmer, the top lids down, redder (angry), the eyes squeezed (a V, as
// when frustrated) and wide open.
struct PetLookParams {
    float glow;
    float size;
    float y;
    float open;
    float slant;
    float happy;
    float sat;
    float cool;
    float warm;
    float lid;
    float red;
    float squeeze;
    float wide;
};
// (By PetMood; asleep, the lids come all the way down.)
constexpr PetLookParams kPetLooks[kPetMoods] = {
    {0.85f, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0.9f, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0.8f, 0.96f, 0, 0.7f, 0.12f, 0, 0, 0, 0, 0.35f, 0, 0, 0},
    {1, 1, 0, 0.78f, 0.16f, 0, 0, 0, 0.55f, 0.28f, 0, 0, 0},
    {0.9f, 1.1f, 0.02f, 1.1f, -0.06f, 0, 0, 0.12f, 0, 0, 0, 0, 0},
    {1, 1, 0, 0.85f, 0.2f, 0, 0, 0, 0.15f, 0.14f, 0, 0, 0},
    {0.45f, 0.94f, 0.04f, 0.6f, 0, 0, 0.3f, 0, 0, 0.5f, 0, 0, 0},
    {0.32f, 0.92f, 0.05f, 1, 0, 0, 0.2f, 0.1f, 0, 1, 0, 0, 0},
    {0.6f, 0.9f, 0.02f, 0.7f, -0.12f, 0, 0, 0, 0.45f, 0.28f, 0, 0, 0},
    {0.58f, 0.9f, 0.02f, 0.75f, -0.12f, 0, 0.75f, 0, 0, 0.2f, 0, 0, 0},
    {0.55f, 0.92f, 0.09f, 0.9f, -0.5f, 0, 0, 0.55f, 0, 0.18f, 0, 0, 0},
    {0.95f, 1.04f, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0},
    // (Bored: heavy lids, a little duller; moping: sad brows, cooler.)
    {0.7f, 0.97f, 0.03f, 0.8f, 0, 0, 0.15f, 0, 0, 0.42f, 0, 0, 0},
    {0.5f, 0.92f, 0.07f, 0.85f, -0.45f, 0, 0.25f, 0.4f, 0, 0.25f, 0, 0, 0},
};

// All the look's fields, each one on its own in the two below.
using PetLookField = float PetLookParams::*;
constexpr PetLookField kPetLookFields[] = {
    &PetLookParams::glow,  &PetLookParams::size,    &PetLookParams::y,
    &PetLookParams::open,  &PetLookParams::slant,   &PetLookParams::happy,
    &PetLookParams::sat,   &PetLookParams::cool,    &PetLookParams::warm,
    &PetLookParams::lid,   &PetLookParams::red,     &PetLookParams::squeeze,
    &PetLookParams::wide};
static_assert(std::size(kPetLookFields) * sizeof(float) ==
                  sizeof(PetLookParams),
              "every field of the look");

// `look` a share `t` of the way to `to`.
void PetBlend(PetLookParams& look, const PetLookParams& to, float t) {
    for (const PetLookField field : kPetLookFields) {
        look.*field += (to.*field - look.*field) * t;
    }
}

bool PetLookNear(const PetLookParams& a, const PetLookParams& b) {
    constexpr float kNear = 0.004f;
    for (const PetLookField field : kPetLookFields) {
        if (!(std::fabs(a.*field - b.*field) < kNear)) {
            return false;
        }
    }
    return true;
}

// A feeling over the mood for a moment (see PetAnim::Emote): its look takes
// over the mood's for the values it says, blending in and out like the
// moods, with a motion of its own (see DrawPetFaisca).
enum class PetEmotion {
    Smile,
    Giggle,
    Proud,
    Angry,
    Frustrated,
    Startled,
    Sad,
    Yawn,
    Sneeze,
    Curious,
    Bliss
};
constexpr int kPetEmotions = (int)PetEmotion::Bliss + 1;
// How long each one lasts by itself (seconds).
constexpr double kPetEmotionLife[kPetEmotions] = {1.3, 1.2, 1.8, 2.2,
                                                  2,   0.9, 2.4, 1.6,
                                                  1.2, 1.8, 2.4};

// The values a feeling sets over the mood's look.
void PetEmotionLook(PetLookParams& look, PetEmotion emotion) {
    switch (emotion) {
        case PetEmotion::Smile:
        case PetEmotion::Giggle:
            look.happy = 1;
            break;
        case PetEmotion::Proud:
            look.happy = 1;
            look.glow = 1.25f;
            look.size = 1.06f;
            break;
        case PetEmotion::Angry:
            look.slant = 0.9f;
            look.lid = 0.32f;
            look.open = 1;
            look.red = 0.6f;
            look.glow = 1;
            break;
        case PetEmotion::Frustrated:
            look.squeeze = 1;
            look.open = 0.45f;
            look.slant = 0.25f;
            look.sat = 0.15f;
            break;
        case PetEmotion::Startled:
            look.wide = 1;
            look.open = 1.2f;
            look.lid = 0;
            look.glow = 1.1f;
            break;
        case PetEmotion::Sad:
            look.slant = -0.55f;
            look.lid = 0.22f;
            look.open = 0.85f;
            look.cool = 0.4f;
            break;
        case PetEmotion::Yawn:
            look.open = 0.14f;
            look.lid = 0.4f;
            break;
        case PetEmotion::Sneeze:
            look.squeeze = 0.6f;
            look.open = 0.3f;
            break;
        case PetEmotion::Curious:
            look.wide = 0.45f;
            look.open = 1.08f;
            look.slant = -0.1f;
            break;
        case PetEmotion::Bliss:
            look.happy = 1;
            look.glow = 1.15f;
            look.red = 0.15f;
            break;
    }
}

// What she shows when the PC does something (see Island::PetReact): a
// feeling, a little picture beside her (see DrawPetProp) for a while, and
// a color wave through the pill.
enum class PetReaction {
    FileCopy,
    FileMove,
    Download,
    Screenshot,
    Volume,
    Usb,
    Charger,
    WifiDown,
    WifiUp,
    Song,
    PomodoroDone,
    Reminder
};
constexpr int kPetReactions = (int)PetReaction::Reminder + 1;
// (A new notification has its own switch too, after the reactions.)
constexpr int kPetReactNotify = kPetReactions;
enum class PetProp {
    Copy,
    Move,
    Download,
    Flash,
    Waves,
    Plug,
    Bolt,
    Question,
    Wifi,
    Note,
    Check,
    Alarm
};
struct PetReactionLook {
    PetEmotion emotion;
    PetProp prop;
    double life;
};
// (By PetReaction.)
constexpr PetReactionLook kPetReactionLooks[kPetReactions] = {
    {PetEmotion::Curious, PetProp::Copy, 1.6},
    {PetEmotion::Smile, PetProp::Move, 1.7},
    {PetEmotion::Proud, PetProp::Download, 1.5},
    {PetEmotion::Startled, PetProp::Flash, 0.9},
    {PetEmotion::Smile, PetProp::Waves, 1.2},
    {PetEmotion::Curious, PetProp::Plug, 1.6},
    {PetEmotion::Proud, PetProp::Bolt, 1.6},
    {PetEmotion::Sad, PetProp::Question, 2.2},
    {PetEmotion::Smile, PetProp::Wifi, 1.4},
    {PetEmotion::Giggle, PetProp::Note, 1.4},
    {PetEmotion::Proud, PetProp::Check, 1.8},
    {PetEmotion::Startled, PetProp::Alarm, 1.6},
};

// Each reaction's own switch, by PetReaction (copying and moving files share
// one), then the notification's (kPetReactNotify).
using PetReactSwitch = bool decltype(g_settings)::*;
constexpr PetReactSwitch kPetReactSwitches[kPetReactions + 1] = {
    &decltype(g_settings)::islandPetReactFiles,
    &decltype(g_settings)::islandPetReactFiles,
    &decltype(g_settings)::islandPetReactDownload,
    &decltype(g_settings)::islandPetReactScreenshot,
    &decltype(g_settings)::islandPetReactVolume,
    &decltype(g_settings)::islandPetReactUsb,
    &decltype(g_settings)::islandPetReactCharger,
    &decltype(g_settings)::islandPetReactWifiDown,
    &decltype(g_settings)::islandPetReactWifiUp,
    &decltype(g_settings)::islandPetReactSong,
    &decltype(g_settings)::islandPetReactPomodoro,
    &decltype(g_settings)::islandPetReactReminder,
    &decltype(g_settings)::islandPetReactNotify,
};

// The same for Toothless' pet (his own switches, in his own tab).
constexpr PetReactSwitch kToothlessPetReactSwitches[kPetReactions + 1] = {
    &decltype(g_settings)::islandToothlessPetReactFiles,
    &decltype(g_settings)::islandToothlessPetReactFiles,
    &decltype(g_settings)::islandToothlessPetReactDownload,
    &decltype(g_settings)::islandToothlessPetReactScreenshot,
    &decltype(g_settings)::islandToothlessPetReactVolume,
    &decltype(g_settings)::islandToothlessPetReactUsb,
    &decltype(g_settings)::islandToothlessPetReactCharger,
    &decltype(g_settings)::islandToothlessPetReactWifiDown,
    &decltype(g_settings)::islandToothlessPetReactWifiUp,
    &decltype(g_settings)::islandToothlessPetReactSong,
    &decltype(g_settings)::islandToothlessPetReactPomodoro,
    &decltype(g_settings)::islandToothlessPetReactReminder,
    &decltype(g_settings)::islandToothlessPetReactNotify,
};

// Whether she reacts to it (a PetReaction, or kPetReactNotify): only while
// she reacts to the PC (islandPetReacts), to all of it
// (islandPetReactAll) or to that one (its own switch, shown with "All
// reactions" off; copying and moving files share one). With `toothless`,
// his pet instead: islandToothlessPetReacts, islandToothlessPetReactAll and
// his own switches.
bool PetReactionOn(int which, bool toothless = false) {
    if (!(toothless ? g_settings.islandToothlessPetReacts
                    : g_settings.islandPetReacts)) {
        return false;
    }
    if (toothless ? g_settings.islandToothlessPetReactAll
                  : g_settings.islandPetReactAll) {
        return true;
    }
    const PetReactSwitch* switches =
        toothless ? kToothlessPetReactSwitches : kPetReactSwitches;
    return which >= 0 && which < (int)std::size(kPetReactSwitches) &&
           g_settings.*switches[which];
}

// Whether any pet that is on reacts to it (what only needs to know whether
// to listen for it: each pet then reacts or not by its own switches).
bool PetsReactionOn(int which) {
    return (g_settings.islandPet && PetReactionOn(which, false)) ||
           (g_settings.islandToothlessPet && PetReactionOn(which, true));
}

// What the island tells the pet (see Island::PetMoodNow).
struct PetInputs {
    // An event playing (see PetAnim::EventOn).
    bool event = false;
    // Do not disturb, or no mouse nor keyboard for a while.
    bool quiet = false;
    bool asleep = false;
    // A file dragged over the island.
    bool holding = false;
    PetNeed need = PetNeed::None;
    // The processor, the memory or the graphics card held over the limit
    // (see PetBusy), else Idle.
    PetMood busy = PetMood::Idle;
    // The battery low and not charging; Pomodoro's focus going; music.
    bool tired = false;
    bool focus = false;
    bool music = false;
};

// The mood shown, the first that applies: an event, asleep, holding a file,
// a need, working hard, tired, focused, music, bored (her fun low), else
// idle.
PetMood PetMoodFor(const PetInputs& in) {
    if (in.event) {
        return PetMood::Notify;
    }
    if (in.quiet || in.asleep) {
        return PetMood::Sleep;
    }
    if (in.holding) {
        return PetMood::Holding;
    }
    switch (in.need) {
        case PetNeed::Hungry:
            return PetMood::Hungry;
        case PetNeed::Thirsty:
            return PetMood::Thirsty;
        case PetNeed::Lonely:
            return PetMood::Lonely;
        default:
            break;
    }
    if (in.busy == PetMood::Cpu || in.busy == PetMood::Ram ||
        in.busy == PetMood::Gpu) {
        return in.busy;
    }
    if (in.tired) {
        return PetMood::Tired;
    }
    if (in.focus) {
        return PetMood::Focus;
    }
    // (With music she dances rather than being bored.)
    if (in.music) {
        return PetMood::Music;
    }
    return in.need == PetNeed::Bored    ? PetMood::Bored
           : in.need == PetNeed::Moping ? PetMood::Moping
                                        : PetMood::Idle;
}

// Working hard: the processor's, the memory's or the graphics card's use
// over the limit 5 s before it shows, under it 10 s before it goes; the
// busiest of the ones shown.
constexpr double kPetBusyShowSeconds = 5;
constexpr double kPetBusyLeaveSeconds = 10;
struct PetBusy {
    double overSince[3] = {};
    double underSince[3] = {};
    bool shown[3] = {};
    // `use`: the processor's, the memory's and the graphics card's use in
    // percent (-1 unknown), measured at `now`.
    PetMood Update(double now, const int use[3], int limit) {
        int busiest = -1;
        for (int i = 0; i < 3; i++) {
            if (use[i] >= 0 && use[i] >= limit) {
                underSince[i] = 0;
                if (overSince[i] <= 0) {
                    overSince[i] = now;
                }
                if (now - overSince[i] >= kPetBusyShowSeconds) {
                    shown[i] = true;
                }
            } else {
                overSince[i] = 0;
                if (underSince[i] <= 0) {
                    underSince[i] = now;
                }
                if (now - underSince[i] >= kPetBusyLeaveSeconds) {
                    shown[i] = false;
                }
            }
            if (shown[i] && (busiest < 0 || use[i] > use[busiest])) {
                busiest = i;
            }
        }
        return busiest == 0   ? PetMood::Cpu
               : busiest == 1 ? PetMood::Ram
               : busiest == 2 ? PetMood::Gpu
                              : PetMood::Idle;
    }
};

// The beat it dances to: the visualizer's beats (see Island::m_vizBeats)
// when they come like a tempo (the count slides toward them), else a steady
// 112 beats a minute.
constexpr double kPetSteadyBeat = 60.0 / 112;
struct PetBeat {
    double period = kPetSteadyBeat;
    double origin = 0;
    double heardAt = 0;
    void Heard(double now) {
        const double gap = now - heardAt;
        if (heardAt > 0 && gap >= 0.3 && gap <= 1.0) {
            const double at = (now - origin) / period;
            period += (gap - period) * 0.25;
            origin = now - (at + (std::round(at) - at) * 0.5) * period;
        }
        heardAt = now;
    }
    // (No beat for a while: the steady one, from where the count is.)
    void Settle(double now) {
        if (period != kPetSteadyBeat && now - heardAt > 4) {
            const double at = (now - origin) / period;
            period = kPetSteadyBeat;
            origin = now - at * period;
        }
    }
    double Position(double now) const { return (now - origin) / period; }
};

// A random number in [0, 1) from a state (not zero) that moves on.
double PetRandom(uint32_t& state) {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return (state >> 8) / 16777216.0;
}

double PetEase(double t) {
    t = std::clamp(t, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

// How open the eyes are `since` seconds into a blink: shut fast, a moment
// shut, open slower (0.23 s in all).
constexpr double kPetBlinkSeconds = 0.23;
double PetBlinkOpen(double since) {
    if (since < 0 || since >= kPetBlinkSeconds) {
        return 1;
    }
    if (since < 0.07) {
        return 1 - PetEase(since / 0.07);
    }
    return since < 0.1 ? 0 : PetEase((since - 0.1) / 0.13);
}

// How long until the next blink, from a random number `r` in [0, 1).
double PetBlinkDelay(double r) {
    return 2 + 4 * std::clamp(r, 0.0, 1.0);
}

// The dance's moves: bounce, sway, a double hop, a spin, a hop aside, a
// wiggle, a shimmy, a nod, a twirl, a wave and (now and then) joy. The next
// one from two random numbers, never the one before again.
enum PetMove {
    kPetBounce,
    kPetSway,
    kPetDouble,
    kPetSpin,
    kPetSideHop,
    kPetWiggle,
    kPetShimmy,
    kPetNod,
    kPetTwirl,
    kPetWave,
    kPetJoy,
    kPetMoves
};
int PetNextMove(int last, double pick, double joy) {
    static constexpr int kChoices[12] = {
        kPetBounce, kPetSway,  kPetDouble, kPetSpin,   kPetSideHop, kPetWiggle,
        kPetShimmy, kPetNod,   kPetTwirl,  kPetWave,   kPetBounce,  kPetSway};
    int move = joy < 0.09 ? kPetJoy
                          : kChoices[std::clamp((int)(pick * 12), 0, 11)];
    if (move == last) {
        move = (move + 1) % kPetMoves;
    }
    return move;
}

// What she does by herself while idle: look around, hop, spin, stretch,
// yawn, sneeze, wiggle, peek (down out of sight and back), look curious,
// sparkle and look up at the sky. The next one from a random number (a hop
// twice as often), and how long each lasts.
enum PetAct {
    kPetActNone,
    kPetLook,
    kPetHop,
    kPetTurn,
    kPetStretch,
    kPetYawn,
    kPetSneeze,
    kPetShake,
    kPetPeek,
    kPetWonder,
    kPetSparkle,
    kPetSky,
    kPetActs
};
int PetNextAct(double pick) {
    static constexpr int kChoices[12] = {
        kPetLook,  kPetHop,  kPetTurn,   kPetStretch, kPetYawn,    kPetSneeze,
        kPetShake, kPetPeek, kPetWonder, kPetSparkle, kPetSky,     kPetHop};
    return kChoices[std::clamp((int)(pick * 12), 0, 11)];
}
double PetActSeconds(int act) {
    static constexpr double kSeconds[kPetActs] = {0,   2.4, 0.8, 1.1,
                                                  1.4, 1.6, 1.2, 1,
                                                  2,   1.8, 1.2, 1.8};
    return kSeconds[std::clamp(act, 0, kPetActs - 1)];
}

// What she does by herself while bored (see PetAnim::Step): looks around
// mostly, yawns, now and then a stretch.
int PetBoredAct(double pick) {
    return pick < 0.55 ? kPetLook : pick < 0.85 ? kPetYawn : kPetStretch;
}

// The ask bubble's share shown `since` seconds into its `period` (3.5 s of
// it, the last 0.4 s fading); 0 while it rests.
float PetBubbleShown(double since, double period) {
    if (period <= 0) {
        return 0;
    }
    const double at = std::fmod(std::fmod(since, period) + period, period);
    if (at > 3.5) {
        return 0;
    }
    return at > 3.1 ? (float)(1 - (at - 3.1) / 0.4) : 1.0f;
}

////////////////////////////////////////////////////////////////////////////////
// Faísca's sounds (islandPetSounds), off unless chosen. Each of 25 events has
// its own switch and its own source: the island's (synthesized here, with
// oscillators, envelopes, filters and a small room), a pack downloaded when
// chosen (kPetSoundPacks), or a file of the user's (.wav, .mp3...).
//
// Playing: PetPlaySound, from any thread, checks the cheap things first and
// queues a request. One audio thread (started by the first sound, ended
// after kPetSoundIdleMs of silence) makes or finds each sound's samples,
// mixes the ones playing and feeds a waveOut stream (winmm is already
// linked; XAudio2 would add a library, and WASAPI a thread of its own per
// stream). Files are read on a loader thread, so the mix never waits for
// the disk or for a decoder. Nothing runs, and nothing is kept in memory,
// while no sound plays.

// The events she makes a sound for (the order of kPetSoundInfo).
enum class PetSound {
    Notify,
    Eat,
    Drink,
    Love,
    Tap,
    Angry,
    Frustrated,
    Proud,
    Startled,
    Yawn,
    Sneeze,
    FileCopy,
    FileMove,
    Download,
    Screenshot,
    Charger,
    Usb,
    WifiDown,
    WifiUp,
    Song,
    PomodoroDone,
    Reminder,
    GameCatch,
    GameMiss,
    GameRecord,
    Count
};
constexpr int kPetSounds = (int)PetSound::Count;

// Plays the event's sound if her sounds are on, that event is on, no
// full-screen app is in front and Do not disturb is off. From any thread; it
// returns at once (the sound is made and mixed on the audio thread).
// What became of one of her sounds: none for that (or the same one just
// played), played, or why not (her sounds off, that sound off, a
// full-screen app, Do not disturb). Her panel says it (see PetLogNote).
enum class PetSoundOutcome { None, Played, Off, EventOff, FullScreen, Quiet };
PetSoundOutcome PetPlaySound(PetId pet, PetSound sound);
// The same for the settings' play button: this event's own source, whatever
// its switch says, read again from its file.
void PetPreviewSound(PetId pet, PetSound sound);

// Each event: the name it is stored and named in a pack's files under
// (<key>.wav), and its name in the list.
struct PetSoundInfo {
    PCWSTR key;
    PCWSTR english;
    PCWSTR portuguese;
};
constexpr PetSoundInfo kPetSoundInfo[kPetSounds] = {
    {L"notify", L"Notification", L"Notificação"},
    {L"eat", L"Eating", L"Comer"},
    {L"drink", L"Drinking", L"Beber"},
    {L"love", L"Affection", L"Carinho"},
    {L"tap", L"A tap", L"Tapinha"},
    {L"angry", L"Angry", L"Brava"},
    {L"frustrated", L"Frustrated", L"Frustrada"},
    {L"proud", L"Proud", L"Orgulhosa"},
    {L"startled", L"Startled", L"Susto"},
    {L"yawn", L"A yawn", L"Bocejo"},
    {L"sneeze", L"A sneeze", L"Espirro"},
    {L"file-copy", L"File copied", L"Arquivo copiado"},
    {L"file-move", L"File moved", L"Arquivo movido"},
    {L"download", L"Download finished", L"Download terminou"},
    {L"screenshot", L"Screenshot", L"Print de tela"},
    {L"charger", L"Charger plugged in", L"Carregador"},
    {L"usb", L"USB connected", L"USB conectado"},
    {L"wifi-down", L"Wi-Fi lost", L"Wi-Fi caiu"},
    {L"wifi-up", L"Wi-Fi back", L"Wi-Fi voltou"},
    {L"song", L"Song changed", L"Música mudou"},
    {L"pomodoro-done", L"Pomodoro finished", L"Pomodoro acabou"},
    {L"reminder", L"Reminder", L"Lembrete"},
    {L"game-catch", L"Game: caught", L"Jogo: pegou"},
    {L"game-miss", L"Game: missed", L"Jogo: errou"},
    {L"game-record", L"Game: new record", L"Jogo: recorde"},
};

// Where an event's sound comes from: synthesized, a file of the user's, or
// a downloaded pack (kPetSounds source - kPetSourcePack).
constexpr int kPetSourceNative = 0;
constexpr int kPetSourceFile = 1;
constexpr int kPetSourcePack = 2;

// The packs: the folder each is kept in (in the mod's storage, under
// "sound-packs"), its name, where its files are (one https folder, one
// <key>.wav for each event of kPetSoundInfo: mono or stereo, any rate, 8 to
// 32 bit, a few seconds at most). Only the files' addresses are asked for:
// nothing about the user is sent. (A file the pack lacks leaves its event
// with the island's own sound.) Glass is caliberda's, CC BY 4.0, from
// github.com/cesarkali/faisca-sounds at a fixed commit; each file is kept
// only if its SHA-256 is the one here (the files as reviewed), 64 hex digits
// for each event, in kPetSoundInfo's order.
constexpr PCWSTR kPetSoundPackUrl =
    L"https://cdn.jsdelivr.net/gh/cesarkali/faisca-sounds@"
    L"cec274cecb7fc00a3db68b35bfbea58cfd07d7f2/glass/";
constexpr char kPetSoundPackHashes[] =
    "cfd65db737b3e8b86fe8a65008fca8005d3f2eefabd88fb29d6f1b286d7041ec"
    "91cfa64d2ef89e4e9f6190c74bf22ab4496ee8586d63dc4b30ecab6e8c97b60b"
    "587fa6bf173a5740c28950fdce02beaf417788d9638f19a0fa5aba5ac5783d80"
    "92ef69aff1ec8fdd4e3445b604238b43a6219d6c2bca5fa0aa804912be8e9035"
    "2d6c503e3eca1d01e5ab3fd378e9dcb75bab59bdee302a9fd57a30c00804011a"
    "a8a0ea3df97db6b11656f3fa6a47b41bdd3dc78b9994df83e1388b2a995f969e"
    "75f98f7dc35e78e04bb02d8ac0b965923d74967171dac76e95fa176e105add7d"
    "fa807d3e89461694ab3813e8f8f202f9052c51147ecd23abc1385c5970c6e34c"
    "b36913a847a5f446d9209dfc4bc0a5025ae5d838162fd3c5c65ec4adcbe92658"
    "aacf5f6b8a456e0f5cf3f10fe0d0ff5ec6dd140c4b68032fc6a3b8550508b523"
    "f434fbe8af406e2036294fe69ab18047423a646ebf5f7aea3cb4928cf2d4b8fc"
    "5526efd18078ddf86d0b41e32aac2d3327576fc310f9f59efe9935cf1351fd34"
    "a1f5c94dccc0532e8eec2f54fd2ee4cd9396daf6c7e9c8156dec496167222b9c"
    "2aa7c417100ce1bcab844aed8e5f7739285ecb7e30b0bad3b1aad886af8de79a"
    "897977a9e94476ad7373cdc9fdb9632ff801ba5594e27a0f3608715f0255fd79"
    "aade7b1bb894ba8f729e8d74bc6f0efcf5f69e598984b80e60f2831335664714"
    "3ebf67c7666af6411967d8dc2e05fafaccbf84a96a087ad51d9a5213a2ba2081"
    "c9f68c300bd63052b5e3b8fd631c4ed9dbaccdb42437efe1098c42a6397c88e4"
    "5284c6222901c7c61a3ee79cbddde1d7fe56b93f5eb09986eff834ba343a338b"
    "88ee666726afcec8f2afce8b118116a2305d4405f29d0cc6fecfea37de37f9ae"
    "3314acc00bbafbe1a67c1315fe8570714266a117a73d0bc6910496ebcbe07872"
    "7cc3292067d757aa4abfb494947cd0a3288ba685ac36539417b3d1722a7c664d"
    "c2e7f01a0f47cb9d98316f46c39f593671db916b8e47ed1617bde8a99122c9bd"
    "a52c0e1a5ab7a2e9d040292f80f0d385daa7c0721a0706c670c269ccf01a2aaf"
    "0d42324d48d0e1f86bd61161e7c9a21108f4cd3ac41252e737ab4f5952af6056";
struct PetSoundPack {
    PCWSTR folder;
    PCWSTR name;
    PCWSTR url;
    const char* hashes;
};
constexpr PetSoundPack kPetSoundPacks[] = {
    {L"glass-1", L"Glass", kPetSoundPackUrl, kPetSoundPackHashes},
};
constexpr int kPetSoundPackCount = (int)std::size(kPetSoundPacks);

// One event of the list: on or off, its source, and its file (a file source).
struct PetSoundSlot {
    bool on = true;
    int source = kPetSourceNative;
    std::wstring path;
};
using PetSoundList = std::array<PetSoundSlot, kPetSounds>;
// The sounds that come by themselves, with nothing done (a yawn, a sneeze,
// waking up startled, a new song, which the volume's reaction uses too):
// off until turned on. The rest on.
constexpr bool PetSoundOnAtFirst(int sound) {
    return sound != (int)PetSound::Yawn && sound != (int)PetSound::Sneeze &&
           sound != (int)PetSound::Startled && sound != (int)PetSound::Song;
}
PetSoundList DefaultPetSoundList() {
    PetSoundList list;
    for (int i = 0; i < kPetSounds; i++) {
        list[i].on = PetSoundOnAtFirst(i);
    }
    return list;
}

constexpr size_t kPetSoundPathMost = 400;
// The list as stored (islandPetSoundList).
constexpr size_t kPetSoundListRoom = 12 * 1024;

// A path in the stored list: ";" and "%" written as %3B and %25.
std::wstring PetSoundPathEscape(const std::wstring& path) {
    std::wstring escaped;
    for (WCHAR c : path) {
        escaped += c == L';' ? std::wstring(L"%3B")
                   : c == L'%' ? std::wstring(L"%25")
                               : std::wstring(1, c);
    }
    return escaped;
}

std::wstring PetSoundPathUnescape(std::wstring_view text) {
    std::wstring plain;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'%' && i + 2 < text.size() &&
            text.substr(i + 1, 2) == L"3B") {
            plain += L';';
            i += 2;
        } else if (text[i] == L'%' && i + 2 < text.size() &&
                   text.substr(i + 1, 2) == L"25") {
            plain += L'%';
            i += 2;
        } else {
            plain += text[i];
        }
    }
    return plain;
}

// The list read: "<key>:<0 or 1>:<source>:<path>" separated by ";", only the
// events that aren't as at first (see PetSoundOnAtFirst; a short text for the
// usual). Anything it
// can't read is left out, an event named twice keeps its first line, a number
// out of range is the usual one, and a file source without a file is native.
PetSoundList DecodePetSoundList(std::wstring_view text) {
    PetSoundList list = DefaultPetSoundList();
    std::array<bool, kPetSounds> seen{};
    if (text.size() > kPetSoundListRoom) {
        text = text.substr(0, kPetSoundListRoom);
    }
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L';', start);
        if (end == std::wstring_view::npos) {
            end = text.size();
        }
        const std::wstring_view item = text.substr(start, end - start);
        start = end + 1;
        const size_t first = item.find(L':');
        const size_t second = first == std::wstring_view::npos
                                  ? first
                                  : item.find(L':', first + 1);
        const size_t third = second == std::wstring_view::npos
                                 ? second
                                 : item.find(L':', second + 1);
        if (third == std::wstring_view::npos) {
            continue;
        }
        const std::wstring_view key = item.substr(0, first);
        int index = -1;
        for (int i = 0; i < kPetSounds; i++) {
            if (key == kPetSoundInfo[i].key) {
                index = i;
            }
        }
        if (index < 0 || seen[index]) {
            continue;
        }
        seen[index] = true;
        PetSoundSlot& slot = list[index];
        const std::wstring_view on = item.substr(first + 1, second - first - 1);
        slot.on = on != L"0";
        const std::wstring_view source =
            item.substr(second + 1, third - second - 1);
        int number = 0;
        bool digits = !source.empty() && source.size() <= 3;
        for (WCHAR c : source) {
            digits = digits && c >= L'0' && c <= L'9';
            number = number * 10 + (c - L'0');
        }
        slot.source = digits && number < kPetSourcePack + kPetSoundPackCount
                          ? number
                          : kPetSourceNative;
        slot.path = PetSoundPathUnescape(item.substr(third + 1));
        if (slot.path.size() > kPetSoundPathMost) {
            slot.path.clear();
        }
        if (slot.source == kPetSourceFile && slot.path.empty()) {
            slot.source = kPetSourceNative;
        }
        if (slot.source != kPetSourceFile) {
            slot.path.clear();
        }
    }
    return list;
}

std::wstring EncodePetSoundList(const PetSoundList& list) {
    std::wstring text;
    for (int i = 0; i < kPetSounds; i++) {
        const PetSoundSlot& slot = list[i];
        if (slot.on == PetSoundOnAtFirst(i) &&
            slot.source == kPetSourceNative) {
            continue;
        }
        if (!text.empty()) {
            text += L';';
        }
        text += std::wstring(kPetSoundInfo[i].key) + L":" +
                (slot.on ? L"1" : L"0") + L":" +
                std::to_wstring(slot.source) + L":" +
                (slot.source == kPetSourceFile
                     ? PetSoundPathEscape(slot.path)
                     : std::wstring());
    }
    return text;
}

// Whether a sound plays: her sounds and that event on, no full-screen app
// in front, no Do not disturb.
bool PetSoundAllowed(bool master, bool eventOn, bool fullScreen, bool quiet) {
    return master && eventOn && !fullScreen && !quiet;
}

