#pragma once
// The banner's window at a point of the screen (see RenderPlacedBanner).
constexpr WCHAR kBannerClassName[] = L"WindhawkMacIslandDockBanner";

// Faisca's games (petgames): five small games the pet's panel hosts. This is
// an engine: no window, no settings. The host gives it a stage on its render
// target, the mouse and the keys, and the pet's look through a callback; it
// gives back what happened (fruit eaten, a pair found...) and the records.
// The rules and sizes are in DIPs (the host's scale is applied on drawing).
enum class PetGameId { Fruit, Rhythm, Clouds, Memory, Reflex, Count };
constexpr int kPetGames = (int)PetGameId::Count;
// What a round did to the pet. The host turns them into the pet's reactions
// (and, with care on, Ate and Drank into food and water). Happy is only a
// little cheer (a hit, a bounce): it never feeds her.
// Hurt: a rock or a bolt caught, a wrong click (the stage shakes). Sad: a
// fruit or a drop fell, a pair did not match.
enum class PetGameEvent { Ate, Drank, Happy, Love, Hurt, Sad };
// How the pet looks inside a game (the host's own pet draws it).
enum class PetGamePose { Idle, Focus };
// One kept result. `value`: points, metres, milliseconds (the memory's time,
// the reflex's average); `date` as the island writes short dates; `extra`: a
// short note ("12 moves").
struct PetGameRecord {
    double value = 0;
    std::wstring date;
    std::wstring extra;
};
using PetGameRecords = std::array<std::vector<PetGameRecord>, kPetGames>;
// Draws the host's pet at `center` (DIPs of the stage), `h` high, looking
// towards (lookX, lookY) (each -1 to 1). The target's transform is the
// stage's at that moment.
using PetGameDrawPet = void (*)(void* host,
                                ID2D1RenderTarget* target,
                                D2D1_POINT_2F center,
                                float h,
                                float lookX,
                                float lookY,
                                PetGamePose pose);
// What Draw needs from the host.
struct PetGameCanvas {
    ID2D1RenderTarget* target = nullptr;
    // Any solid brush of the host's: its color and opacity are set here.
    ID2D1SolidColorBrush* brush = nullptr;
    // The stage on the target, in pixels (its size is what Resize was told).
    D2D1_RECT_F area{};
    PetGameDrawPet drawPet = nullptr;
    void* host = nullptr;
};

constexpr size_t kPetGameTop = 5;
constexpr int kPetRhythmBeats = 32;
constexpr double kPetRhythmBpm = 100;
constexpr double kPetRhythmPerfect = 0.06;
constexpr double kPetRhythmGood = 0.16;
constexpr float kPetCloudGravity = 1150;
constexpr float kPetCloudJump = 560;
// The falling games' rules move in steps of this many seconds of real time
// (see PetGames::Step), the same at any frame rate.
constexpr double kPetGameStep = 1.0 / 240;
constexpr int kPetMemoryCards = 12;
constexpr int kPetReflexRounds = 5;
constexpr int kPetReflexPenaltyMs = 300;
constexpr int kPetReflexMissedMs = 1200;
// A click on the "game over" screen counts only after this long (a click
// meant for the game must not start the next round).
constexpr double kPetGameOverGuard = 0.6;
// A title or end screen comes in over this long (its name springs up); it
// goes over the second; a hit shakes the stage this long; the memory's
// cards are dealt a gap apart, each coming up over the deal time.
constexpr double kPetGameScreenSeconds = 0.45;
constexpr double kPetGameAwaySeconds = 0.22;
constexpr double kPetGameShakeSeconds = 0.35;
constexpr double kPetGameDealGap = 0.04;
constexpr double kPetGameDealSeconds = 0.35;

// Lower is better for the time and the reaction; higher for the rest.
bool PetGameLowerIsBetter(PetGameId id) {
    return id == PetGameId::Memory || id == PetGameId::Reflex;
}

// Puts `record` in a game's top list (after the ones it ties with), cut to
// the best kPetGameTop. Returns whether it beats the best one so far (the
// first result of a game is a record).
bool PetGameAddRecord(std::vector<PetGameRecord>& list,
                      const PetGameRecord& record,
                      bool lowerIsBetter) {
    const bool best =
        list.empty() || (lowerIsBetter ? record.value < list.front().value
                                       : record.value > list.front().value);
    const auto place = std::upper_bound(
        list.begin(), list.end(), record,
        [lowerIsBetter](const PetGameRecord& a, const PetGameRecord& b) {
            return lowerIsBetter ? a.value < b.value : a.value > b.value;
        });
    list.insert(place, record);
    if (list.size() > kPetGameTop) {
        list.resize(kPetGameTop);
    }
    return best;
}

// A result as written: "23 pts", "41 m", "38.4 s", "412 ms".
std::wstring PetGameFormatValue(PetGameId id, double value) {
    switch (id) {
        case PetGameId::Fruit:
        case PetGameId::Rhythm:
            return std::to_wstring(std::llround(value)) + L" " +
                   Tr(L"pts", L"pts");
        case PetGameId::Clouds:
            return std::to_wstring(std::llround(value)) + L" m";
        case PetGameId::Memory: {
            const long long tenths = std::llround(value / 100);
            return std::to_wstring(tenths / 10) + L"." +
                   std::to_wstring(tenths % 10) + L" s";
        }
        default:
            return std::to_wstring(std::llround(value)) + L" ms";
    }
}

// Today's date, short, as the island writes dates (for a record).
std::wstring PetGameToday() {
    SYSTEMTIME time;
    GetLocalTime(&time);
    return DateText(time, nullptr, DATE_SHORTDATE);
}

PCWSTR PetGameName(PetGameId id) {
    switch (id) {
        case PetGameId::Fruit:
            return Tr(L"Fruit rain", L"Chuva de frutas");
        case PetGameId::Rhythm:
            return Tr(L"On the beat", L"No ritmo");
        case PetGameId::Clouds:
            return Tr(L"Cloud jump", L"Pulo nas nuvens");
        case PetGameId::Memory:
            return Tr(L"Island memory", L"Memória da ilha");
        case PetGameId::Reflex:
            return Tr(L"Reflex", L"Reflexo");
        default:
            return L"";
    }
}

// The rules in a few lines (for the host to show beside the stage).
PCWSTR PetGameHelp(PetGameId id) {
    switch (id) {
        case PetGameId::Fruit:
            return Tr(L"Move the mouse (or the arrows) to catch fruit and "
                      L"drops: they feed her and quench her thirst. Letting "
                      L"one fall costs a life, and so does catching a rock "
                      L"or a bolt. Three lives.",
                      L"Mexa o mouse (ou as setas) para pegar frutas e "
                      L"gotas: elas alimentam e matam a sede dela. Deixar "
                      L"uma cair custa uma vida, e pegar uma pedra ou um "
                      L"raio também. Três vidas.");
        case PetGameId::Rhythm:
            return Tr(L"Click (or press Space) when the ring reaches her. The "
                      L"beat follows the music that is playing, or is steady "
                      L"without it. 32 beats, and hits in a row are worth "
                      L"more.",
                      L"Clique (ou aperte espaço) quando o anel encostar "
                      L"nela. O ritmo segue a música que está tocando, ou é "
                      L"fixo sem ela. 32 batidas, e acertos seguidos valem "
                      L"mais.");
        case PetGameId::Clouds:
            return Tr(L"She jumps from cloud to cloud by herself; you only "
                      L"steer her sideways with the mouse or the arrows. Grey "
                      L"clouds vanish after a jump and some move.",
                      L"Ela pula sozinha de nuvem em nuvem; você só a leva "
                      L"para os lados com o mouse ou as setas. Nuvens cinzas "
                      L"somem depois de um pulo e algumas andam.");
        case PetGameId::Memory:
            return Tr(L"Find the six pairs of the island's own icons. The "
                      L"shortest time wins.",
                      L"Ache os seis pares com os ícones da própria ilha. "
                      L"Vale o menor tempo.");
        case PetGameId::Reflex:
            return Tr(L"The pill lights up in several colors. Click (or press "
                      L"Space) only when it turns her color. Five rounds; the "
                      L"average counts, and each wrong click adds 300 ms to "
                      L"the total.",
                      L"A pílula acende em várias cores. Clique (ou aperte "
                      L"espaço) só quando ela ficar da cor dela. Cinco "
                      L"rodadas; vale a média, e cada clique errado soma "
                      L"300 ms ao total.");
        default:
            return L"";
    }
}

// Records as one compact text for Wh_SetStringValue:
// "PG1|<game 0>|...|<game 4>", a game being its results "value,date,extra"
// joined by ";" (the value in tenths). "\" escapes "\", ",", ";" and "|".
std::wstring PetGameEscape(const std::wstring& text) {
    std::wstring out;
    for (WCHAR c : text) {
        if (c < 32) {
            c = L' ';
        }
        if (c == L'\\' || c == L',' || c == L';' || c == L'|') {
            out += L'\\';
        }
        out += c;
    }
    return out;
}

// `text` cut at the separators that aren't escaped (the pieces keep their
// escapes).
std::vector<std::wstring> PetGameSplit(const std::wstring& text,
                                       WCHAR separator) {
    std::vector<std::wstring> parts(1);
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'\\' && i + 1 < text.size()) {
            parts.back() += text[i];
            parts.back() += text[++i];
        } else if (text[i] == separator) {
            parts.emplace_back();
        } else {
            parts.back() += text[i];
        }
    }
    return parts;
}

std::wstring PetGameUnescape(const std::wstring& text) {
    std::wstring out;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'\\' && ++i >= text.size()) {
            break;
        }
        out += text[i];
    }
    return out;
}

// A record's value as digits only (no sign), at most 12 of them.
bool PetGameParseTenths(const std::wstring& text, long long* tenths) {
    if (text.empty() || text.size() > 12) {
        return false;
    }
    long long value = 0;
    for (WCHAR c : text) {
        if (c < L'0' || c > L'9') {
            return false;
        }
        value = value * 10 + (c - L'0');
    }
    *tenths = value;
    return true;
}

// How far a click may be from a beat to count: 0 missed, 1 good, 2 perfect.
int PetRhythmJudge(double distance) {
    const double d = std::fabs(distance);
    return d < kPetRhythmPerfect ? 2 : d <= kPetRhythmGood ? 1 : 0;
}

// When the first of the 32 beats comes: 2.4 s from now on the music's beat
// (`phase`: when one fell, `period`: the gap, both seconds; a period outside
// 0.3 to 1.2 s means no beat known and the steady one is used).
double PetRhythmStart(double now, double phase, double period) {
    const double first = now + 2.4;
    if (period < 0.3 || period > 1.2) {
        return first;
    }
    return phase + std::ceil((first - phase) / period - 1e-9) * period;
}

// The reflex's result: the rounds' times averaged, plus the mistakes'
// penalties spread over the rounds (a mistake costs 300 ms of the total).
double PetReflexScore(const std::vector<int>& times, int penaltyMs) {
    if (times.empty()) {
        return 0;
    }
    double sum = 0;
    for (int ms : times) {
        sum += ms;
    }
    return (sum + penaltyMs) / times.size();
}

// The pet, falling from `prevY` to `y` (down is more), lands on a cloud at
// `cloudY` when it crosses just above its top and is over its width; a
// jump that tops out a little short of it (her body drawn over the cloud's
// puffs by then) still lands (#7559).
constexpr float kPetCloudLedge = 6;

bool PetCloudLands(float prevY,
                   float y,
                   float cloudY,
                   float petX,
                   float cloudX,
                   float cloudW) {
    return prevY <= cloudY - 10 + kPetCloudLedge && y >= cloudY - 10 &&
           std::fabs(petX - cloudX) < cloudW / 2 + 10;
}

// What falls in the fruit rain: fruit and drops to catch, rocks and bolts
// to dodge (catching one costs a life; letting it fall costs nothing).
enum class PetFruitItem { Fruit, Drop, Rock, Bolt };
constexpr bool PetFruitHazard(PetFruitItem item) {
    return item == PetFruitItem::Rock || item == PetFruitItem::Bolt;
}

// The next thing to fall, from two random numbers in [0, 1): once there
// are more than kPetFruitHazardFrom points, 24% of them are hazards (half
// rocks, half bolts); of the rest a quarter are drops.
constexpr int kPetFruitHazardFrom = 3;
constexpr float kPetFruitHazardShare = 0.24f;
PetFruitItem PetFruitKind(int score, float roll, float second) {
    if (score > kPetFruitHazardFrom && roll < kPetFruitHazardShare) {
        return second < 0.5f ? PetFruitItem::Rock : PetFruitItem::Bolt;
    }
    return second < 0.25f ? PetFruitItem::Drop : PetFruitItem::Fruit;
}

// Where the memory's cards go on a stage of w x h: 4 columns, 3 rows.
struct PetMemoryLayout {
    float cardW, cardH, gap, left, top;
};
PetMemoryLayout PetGameMemoryLayout(float w, float h) {
    const float gap = 10;
    const float cardW = std::max(
        std::min((w - 40 - gap * 3) / 4, (h - 56 - gap * 2) / 3 * 0.82f), 8.0f);
    const float cardH = cardW / 0.82f;
    return {cardW, cardH, gap, (w - (cardW * 4 + gap * 3)) / 2,
            40 + (h - 48 - (cardH * 3 + gap * 2)) / 2};
}

// A small xorshift, seeded for each round.
struct PetGameRng {
    uint32_t state = 2463534242u;
    void Seed(uint64_t seed) {
        state = (uint32_t)(seed ^ (seed >> 32)) * 2654435761u;
        if (!state) {
            state = 2463534242u;
        }
        for (int i = 0; i < 4; i++) {
            Next();
        }
    }
    uint32_t Next() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    // 0 up to (not including) 1.
    float Float() { return (Next() >> 8) * (1.0f / 16777216.0f); }
};

D2D1_COLOR_F PetGameRgb(float r, float g, float b, float a = 1) {
    return {r / 255, g / 255, b / 255, a};
}

