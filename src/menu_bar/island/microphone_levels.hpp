#pragma once
// The pet as an item of the pill, seen now: on it, the island open, seen
// and not over a full-screen app.
bool Island::PetPillShown() const {
    if (!g_settings.islandPet || m_minimized || m_away || !m_visible ||
        (m_bar && m_barHidden)) {
        return false;
    }
    return std::any_of(m_slots.begin(), m_slots.end(),
                       [](const IslandSlot& slot) {
                           return slot.item == IslandItem::Pet;
                       });
}

// A duplicate of her (islandToothlessPet), drawn wrapped in Toothless'
// head: as simple as DrawLinePet, no window to leak into and no bubble.
bool Island::ToothlessPetShown() const {
    if (!g_settings.islandToothlessPet || m_minimized || m_away ||
        !m_visible || (m_bar && m_barHidden)) {
        return false;
    }
    return std::any_of(m_slots.begin(), m_slots.end(),
                       [](const IslandSlot& slot) {
                           return slot.item == IslandItem::ToothlessPet;
                       });
}

bool Island::PetsMoving(double now) const {
    return (PetPillShown() && m_petPill.Moving(now)) ||
           (PetWanted() && m_petLine.Moving(now)) ||
           (ToothlessPetShown() && m_petToothless.Moving(now));
}

// Whether that pet is seen (hers also on the minimized line).
bool Island::PetShown(PetId pet) const {
    return pet == kPetToothless ? ToothlessPetShown()
                                : PetPillShown() || PetWanted();
}

bool Island::PetAsking(PetId pet, double now) const {
    const PetMind& mind = m_petMinds[pet];
    return mind.need != PetNeed::None && AnimationLevel() < 2 &&
           PetBubbleShown(now - mind.needSince, kPetBubblePeriod) > 0;
}

bool Island::PetMoodPaced(PetId pet, double now) const {
    const PetMood mood = m_petMinds[pet].mood;
    return PetMoodMoves(mood, g_settings.*kPetKeys[pet].dance,
                        AnimationLevel()) &&
           (mood != PetMood::Hungry || PetAsking(pet, now));
}

// The pets' timer (islandPet): while one of them is seen, none otherwise;
// at a picture's pace while one moves (a reaction, the eyes following the
// mouse, a blink), dances, works hard or asks for something, slower asleep.
// It alone gives her frames: the island's own frames (at the display's
// rate) would draw the whole island up to 144 times a second for her.
void Island::UpdatePetTimer() {
    // (The dragon's eyes in Toothless' pet come and go with him.)
    UpdateToothlessPetEyesTimer();
    const bool run = m_hwnd && m_visible && !m_away &&
                     (PetPillShown() || PetWanted() || ToothlessPetShown());
    const double now = NowSeconds();
    bool paced = false;
    bool sleeping = true;
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        if (PetShown(pet)) {
            paced = paced || PetMoodPaced(pet, now) || PetAsking(pet, now);
            sleeping = sleeping && m_petMinds[pet].mood == PetMood::Sleep;
        }
    }
    const UINT ms = !run                          ? 0
                    : paced || PetsMoving(now)    ? kPetFrameMs
                    : sleeping                    ? kPetSleepMs
                    : m_petFollowing              ? kPetPollMs
                                                  : kPetIdleMs;
    if (ms == m_petTimerMs) {
        return;
    }
    const bool was = m_petTimerOn;
    m_petTimerMs = ms;
    m_petTimerOn = run;
    if (run) {
        SetTimer(m_hwnd, kPetTimerId, ms, nullptr);
        if (!was) {
            m_petSteppedAt = NowSeconds();
            m_petSlowAt = 0;
            for (PetMind& mind : m_petMinds) {
                mind.notifyPending = false;
            }
            const uint32_t seed =
                (uint32_t)(GetTickCount64() ^ (uintptr_t)this) | 1;
            m_petPill.random = seed;
            m_petLine.random = seed ^ 0x5BD1E995;
            m_petToothless.random = seed ^ 0x27D4EB2F;
        }
    } else if (m_hwnd) {
        KillTimer(m_hwnd, kPetTimerId);
    }
}

// Each kPetPollMs while a pet is seen (faster while one moves all the time,
// slower asleep): the usage thread asked for or not, the mouse and the
// keyboard still long enough to fall asleep (or used again: awake), the
// slower things once a second (the battery, Do not disturb), a
// notification's turn, the pets stepped; a picture only when one moves.
void Island::PetTick() {
    UpdatePetTimer();
    if (!m_petTimerOn) {
        return;
    }
    const double now = NowSeconds();
    if (m_petUsageWanted != PetReactsNow()) {
        m_petUsageWanted = PetReactsNow();
        UpdateUsageWatch();
    }
    LASTINPUTINFO input{sizeof(input)};
    const bool asleep = GetLastInputInfo(&input) &&
                        (GetTickCount() - input.dwTime) / 1000.0 >=
                            kPetSleepSeconds;
    // (Woken: startled for a moment.)
    if (m_petAsleep && !asleep) {
        m_petPill.Trigger(now, PetEvent::Wake);
        m_petLine.Trigger(now, PetEvent::Wake);
        m_petToothless.Trigger(now, PetEvent::Wake);
        m_petPill.Emote(now, PetEmotion::Startled, 0.6);
        m_petLine.Emote(now, PetEmotion::Startled, 0.6);
        m_petToothless.Emote(now, PetEmotion::Startled, 0.6);
        for (const PetId pet : {kPetFaisca, kPetToothless}) {
            if (PetOn(pet)) {
                PetLogNote(pet,
                           Tr(L"She woke up: you came back",
                              L"Ela acordou: você voltou"),
                           PetSound::Startled,
                           PetSay(pet, PetSound::Startled));
            }
        }
    }
    m_petAsleep = asleep;
    if (now - m_petSlowAt >= 1) {
        m_petSlowAt = now;
        SYSTEM_POWER_STATUS power{};
        m_petTired = GetSystemPowerStatus(&power) &&
                     !(power.BatteryFlag & 128) && power.BatteryFlag != 255 &&
                     power.BatteryLifePercent < 20 && power.ACLineStatus != 1;
        m_petQuiet = IsIslandQuiet();
    }
    // (Not while the pill is the banner: it couldn't be seen.)
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        PetMind& mind = m_petMinds[pet];
        if (!mind.notifyPending || now - mind.notifyAt < 0.3 ||
            m_bannerWanted || m_bannerAmount >= 0.01) {
            continue;
        }
        mind.notifyPending = false;
        if (m_petAsleep) {
            continue;
        }
        if (pet == kPetToothless) {
            m_petToothless.Trigger(now, PetEvent::Notify);
        } else {
            m_petPill.Trigger(now, PetEvent::Notify);
            m_petLine.Trigger(now, PetEvent::Notify);
        }
        PetLogNote(pet,
                   Tr(L"A new notification", L"Uma notificação nova"),
                   PetSound::Notify, PetSay(pet, PetSound::Notify));
    }
    // Petted on the pill: the mouse moving over her (nothing while it rests
    // there), love going up slowly with her care on; her care kept now and
    // then (see kPetCareSaveSeconds).
    POINT cursor{};
    if (PetPillShown() && m_petPillSize > 0 && GetCursorPos(&cursor) &&
        (cursor.x != m_petStrokeAt.x || cursor.y != m_petStrokeAt.y)) {
        m_petStrokeAt = cursor;
        const float dx = cursor.x - (m_position.x + m_petPillCenter.x);
        const float dy = cursor.y - (m_position.y + m_petPillCenter.y);
        if (std::hypot(dx, dy) <= m_petPillSize * 0.6f &&
            AnimationLevel() < 2) {
            const double dt = std::clamp(now - m_petSteppedAt, 0.0, 0.25);
            m_petPill.Pet(dt);
            if (g_settings.islandPetCare && m_petPill.stroke > 1) {
                PetCareGive(kPetFaisca, kPetLove,
                            kPetCarePetting * (float)dt);
                if (g_settings.islandPetGames) {
                    PetCareGive(kPetFaisca, kPetFun,
                                kPetFunPetting * (float)dt);
                }
            }
        }
    }
    // The same for Toothless' pet: petted by the mouse moving over its head
    // (nothing while the mouse rests there), love and fun going up slowly
    // with its own care and games on (islandToothlessPetCare/Games).
    if (ToothlessPetShown() && m_petToothlessSize > 0 &&
        GetCursorPos(&cursor) &&
        (cursor.x != m_petToothlessStrokeAt.x ||
         cursor.y != m_petToothlessStrokeAt.y)) {
        m_petToothlessStrokeAt = cursor;
        const float dx = cursor.x - (m_position.x + m_petToothlessCenter.x);
        const float dy = cursor.y - (m_position.y + m_petToothlessCenter.y);
        if (std::hypot(dx, dy) <= m_petToothlessSize * 0.6f &&
            AnimationLevel() < 2) {
            const double dt = std::clamp(now - m_petSteppedAt, 0.0, 0.25);
            m_petToothless.Pet(dt);
            if (g_settings.islandToothlessPetCare &&
                m_petToothless.stroke > 1) {
                PetCareGive(kPetToothless, kPetLove,
                            kPetCarePetting * (float)dt);
                if (g_settings.islandToothlessPetGames) {
                    PetCareGive(kPetToothless, kPetFun,
                                kPetFunPetting * (float)dt);
                }
            }
        }
    }
    // Dancing to music: a tiny bit of fun (its games on).
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        const PetKeys& keys = kPetKeys[pet];
        if (g_settings.*keys.care && g_settings.*keys.games &&
            g_settings.*keys.dance && m_petMinds[pet].mood == PetMood::Music) {
            PetCareGive(pet, kPetFun,
                        kPetFunDance * (float)std::clamp(now - m_petSteppedAt,
                                                         0.0, 0.25));
        }
        if (g_petCare[pet].running &&
            PetCareClock() - g_petCare[pet].savedAt >= kPetCareSaveSeconds) {
            PetCareSave(pet);
        }
    }
    StepPets(now);
    // (On the same clock as the island's frames, see AnimationFrame: one
    // picture each kPetFrameMs, not one from each.)
    bool picture = PetsMoving(now);
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        if (PetShown(pet)) {
            picture = picture || PetMoodPaced(pet, now) ||
                      PetAsking(pet, now) ||
                      (m_petMinds[pet].mood == PetMood::Sleep &&
                       AnimationLevel() == 0 && !m_petMinds[pet].sleepStill);
        }
    }
    if (picture &&
        now - m_petPictureAt >= kPetFrameMs / 1000.0 - 0.004) {
        m_petPicture++;
        m_petPictureAt = now;
        StartAnimating();
    }
    // (Moving now, or still: her pace follows.)
    UpdatePetTimer();
}

// That pet's mood now, what it needs, and what follows from it.
void Island::StepPetMind(PetId pet, double now) {
    PetMind& mind = m_petMinds[pet];
    const PetMood before = mind.mood;
    mind.mood = PetMoodNow(pet, now);
    const PetNeed need = mind.mood == PetMood::Hungry    ? PetNeed::Hungry
                         : mind.mood == PetMood::Thirsty ? PetNeed::Thirsty
                         : mind.mood == PetMood::Lonely  ? PetNeed::Lonely
                                                         : PetNeed::None;
    if (need != mind.need) {
        mind.need = need;
        mind.needSince = now;
    }
    // Bored or moping (its fun low): after a minute of it, it asks to play
    // on the pill, two little hops and a pleading look, kPetPleadGap apart
    // at most for all the islands (its "asks to play"); never in Do not
    // disturb, asleep, over a full-screen app (it isn't shown then) nor
    // while the pill shows a notification. Nothing else asks for it: no
    // banner, no notice.
    const bool bored =
        mind.mood == PetMood::Bored || mind.mood == PetMood::Moping;
    if (!bored) {
        mind.boredSince = -1;
    } else if (mind.boredSince < 0) {
        mind.boredSince = now;
    }
    const bool onPill =
        pet == kPetToothless ? ToothlessPetShown() : PetPillShown();
    if (bored && g_settings.*kPetKeys[pet].askPlay && onPill &&
        !m_petQuiet && !m_petAsleep && !m_bannerWanted &&
        m_bannerAmount < 0.01 && now - mind.boredSince >= kPetPleadAfter &&
        now - g_petPleadAt[pet] >= kPetPleadGap) {
        g_petPleadAt[pet] = now;
        (pet == kPetToothless ? m_petToothless : m_petPill).Plead(now);
        PetLogNote(pet, Tr(L"She asked to play", L"Ela pediu para brincar"),
                   PetSound::Count, PetSoundOutcome::None);
    }
    // A long sleep or Do not disturb: drawn still (one more picture as the
    // z goes).
    if (mind.mood == PetMood::Sleep && before != PetMood::Sleep) {
        mind.sleepSince = now;
    }
    const bool still =
        mind.mood == PetMood::Sleep &&
        (m_petQuiet || now - mind.sleepSince >= kPetSleepStillSeconds);
    if (still != mind.sleepStill) {
        mind.sleepStill = still;
        m_petPicture++;
        StartAnimating();
    }
}

// The pets seen stepped to `now`: their eyes toward the mouse
// (islandPetFollow), the mood, the beat the visualizer heard.
void Island::StepPets(double now) {
    const double dt = std::clamp(now - m_petSteppedAt, 0.0, 0.25);
    m_petSteppedAt = now;
    if (m_vizRunning && m_vizBeats != m_petBeatsSeen) {
        m_petPill.beat.Heard(m_vizBeatAt);
        m_petLine.beat.Heard(m_vizBeatAt);
        m_petToothless.beat.Heard(m_vizBeatAt);
    }
    m_petBeatsSeen = m_vizBeats;
    // Each pet's own mood, need, sleep and boredom.
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        StepPetMind(pet, now);
    }
    POINT cursor{};
    // (Each pet by its own setting: Faísca's islandPetFollow for hers,
    // Toothless' own for his.)
    const bool haveCursor =
        (g_settings.islandPetFollow || g_settings.islandToothlessPetFollow) &&
        GetCursorPos(&cursor);
    const bool follow = g_settings.islandPetFollow && haveCursor;
    const bool followToothless =
        g_settings.islandToothlessPetFollow && haveCursor;
    m_petFollowing = (follow || followToothless) &&
                     (cursor.x != m_petCursorSeen.x ||
                      cursor.y != m_petCursorSeen.y);
    m_petCursorSeen = cursor;
    const int level = AnimationLevel();
    const int personality = g_settings.islandPetPersonality;
    const bool dance = g_settings.islandPetDance;
    const int toothlessPersonality = g_settings.islandToothlessPetPersonality;
    const bool toothlessDance = g_settings.islandToothlessPetDance;
    auto step = [&](PetId pet, PetAnim& anim, D2D1_POINT_2F center, float size,
                    bool wantsFollow, bool wantsDance, int wantsPersonality) {
        D2D1_POINT_2F look{};
        if (wantsFollow && size > 0) {
            look = PetLookAt(cursor.x - (m_position.x + center.x),
                             cursor.y - (m_position.y + center.y), m_scale);
        }
        anim.asking = PetAsking(pet, now);
        anim.resting = m_petMinds[pet].sleepStill;
        anim.Step(now, dt, m_petMinds[pet].mood, look.x, look.y, wantsDance,
                  wantsPersonality, level);
    };
    // (Only the pills' pets send color waves through it.)
    m_petPill.glowWaves = g_settings.islandPetGlow;
    m_petToothless.glowWaves = g_settings.islandToothlessPetGlow;
    if (PetPillShown()) {
        step(kPetFaisca, m_petPill, m_petPillCenter, m_petPillSize, follow, dance,
            personality);
    }
    if (PetWanted()) {
        step(kPetFaisca, m_petLine, m_petLineCenter, m_petLineSize, follow, dance,
            personality);
    }
    if (ToothlessPetShown()) {
        step(kPetToothless, m_petToothless, m_petToothlessCenter, m_petToothlessSize,
            followToothless, toothlessDance, toothlessPersonality);
    }
    // The sounds a pet made by itself (a yawn, a sneeze): in its own
    // panel's list when heard.
    for (PetAnim* anim : {&m_petPill, &m_petLine, &m_petToothless}) {
        if (anim->voice != PetSound::Count) {
            const PetId pet =
                anim == &m_petToothless ? kPetToothless : kPetFaisca;
            const PetSoundOutcome outcome = PetSay(pet, anim->voice);
            if (outcome == PetSoundOutcome::Played) {
                PetLogNote(pet,
                           anim->voice == PetSound::Yawn
                               ? Tr(L"A yawn, by herself", L"Um bocejo, sozinha")
                               : Tr(L"A sneeze, by herself",
                                    L"Um espirro, sozinha"),
                           anim->voice, outcome);
            }
            anim->voice = PetSound::Count;
        }
    }
}

// The mood now (see PetMoodFor): Do not disturb always (it never asks
// then); the PC's use, the battery and Pomodoro's focus with
// islandPetReacts.
PetMood Island::PetMoodNow(PetId pet, double now) const {
    PetInputs in;
    // (Its own events; the PC's state (asleep, quiet, a file held) is one.)
    in.event = pet == kPetToothless
                   ? m_petToothless.EventOn(now)
                   : m_petPill.EventOn(now) || m_petLine.EventOn(now);
    in.quiet = m_petQuiet;
    in.asleep = m_petAsleep;
    in.holding = m_petHolding;
    in.need = PetCareNeed(pet);
    in.music = PetMusicPlaying(pet);
    if (PetListens(pet)) {
        in.busy = m_petMinds[pet].busyMood;
        in.tired = m_petTired;
        in.focus = g_timer.clocks[(int)TimerMode::Pomodoro].running &&
                   !g_timer.onBreak;
    }
    return PetMoodFor(in);
}

// Her mood now and why (see PetMoodFor), for her panel: "Dancing ·
// Spotify is playing", "Hot · the processor at 92%".
std::wstring Island::PetMoodReason(PetId pet) const {
    const PetMood mood = m_petMinds[pet].mood;
    const auto percent = [](double value) {
        return std::to_wstring(std::clamp((int)std::lround(value), 0, 100)) +
               L"%";
    };
    switch (mood) {
        case PetMood::Notify:
            return Tr(L"Happy · a notification came",
                      L"Feliz · chegou uma notificação");
        case PetMood::Sleep: {
            if (m_petQuiet) {
                return Tr(L"Asleep · Do not disturb is on",
                          L"Dormindo · o Não perturbe está ligado");
            }
            LASTINPUTINFO input{sizeof(input)};
            const DWORD minutes =
                GetLastInputInfo(&input)
                    ? (GetTickCount() - input.dwTime) / 60000
                    : 0;
            return FilledText(Tr(L"Asleep · no mouse or keyboard for %s min",
                                 L"Dormindo · sem mouse nem teclado há %s min"),
                              {std::to_wstring(std::max<DWORD>(minutes, 1))});
        }
        case PetMood::Holding:
            return Tr(L"Holding · something is dragged over the island",
                      L"Segurando · algo está sendo arrastado sobre a ilha");
        case PetMood::Hungry:
            return FilledText(Tr(L"Hungry · food at %s",
                                 L"Com fome · comida em %s"),
                              {percent(PetCareNow(pet)[kPetFood])});
        case PetMood::Thirsty:
            return FilledText(Tr(L"Thirsty · water at %s",
                                 L"Com sede · água em %s"),
                              {percent(PetCareNow(pet)[kPetWater])});
        case PetMood::Lonely:
            return FilledText(Tr(L"Lonely · love at %s",
                                 L"Carente · carinho em %s"),
                              {percent(PetCareNow(pet)[kPetLove])});
        case PetMood::Bored:
        case PetMood::Moping:
            return FilledText(
                mood == PetMood::Bored
                    ? Tr(L"Bored · nobody has played with her for %s h",
                         L"Entediada · ninguém brinca com ela há %s h")
                    : Tr(L"Sad · nobody has played with her for %s h",
                         L"Triste · ninguém brinca com ela há %s h"),
                {std::to_wstring(PetFunIdleHours(PetCareNow(pet)[kPetFun],
                                                 g_petCare[pet].pace))});
        case PetMood::Cpu:
        case PetMood::Ram:
        case PetMood::Gpu: {
            const UsageDetails usage = GetUsage();
            return mood == PetMood::Cpu
                       ? FilledText(Tr(L"Hot · the processor at %s",
                                       L"Com calor · processador em %s"),
                                    {percent(usage.cpu)})
                   : mood == PetMood::Ram
                       ? FilledText(Tr(L"Hot · the memory at %s",
                                       L"Com calor · memória em %s"),
                                    {percent(usage.ram)})
                       : FilledText(Tr(L"Hot · the graphics card at %s",
                                       L"Com calor · placa de vídeo em %s"),
                                    {percent(usage.gpu)});
        }
        case PetMood::Tired: {
            SYSTEM_POWER_STATUS power{};
            GetSystemPowerStatus(&power);
            return FilledText(Tr(L"Tired · the battery at %s, unplugged",
                                 L"Cansada · bateria em %s, fora da tomada"),
                              {percent(power.BatteryLifePercent)});
        }
        case PetMood::Focus:
            return Tr(L"Focused · Pomodoro's focus time",
                      L"Concentrada · tempo de foco do Pomodoro");
        case PetMood::Music:
            return FilledText(g_settings.*kPetKeys[pet].dance
                                  ? Tr(L"Dancing · %s is playing",
                                       L"Dançando · %s está tocando")
                                  : Tr(L"Listening · %s is playing",
                                       L"Ouvindo · %s está tocando"),
                              {AppDisplayName(m_mediaShown.appId)});
        default:
            return Tr(L"Calm · nothing going on",
                      L"Tranquila · nada acontecendo");
    }
}

// A notification came: the pet is told once the banner is away (see
// PetTick), if she reacts to it (see PetReactionOn); asleep, it sleeps
// on.
void Island::PetGlad() {
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        if (m_petTimerOn && PetOn(pet) &&
            PetReactionOn(kPetReactNotify, pet == kPetToothless)) {
            m_petMinds[pet].notifyPending = true;
            m_petMinds[pet].notifyAt = NowSeconds();
        }
    }
}

// How the pets are drawn now, seen as much as `opacity`.
PetStyle Island::PetStyleNow(float opacity, PetId pet) const {
    return {PetColor(pet), g_settings.*kPetKeys[pet].moodColor,
            g_settings.*kPetKeys[pet].leak, AnimationLevel(), opacity};
}

// The line's pet in the middle of `centerX`, `centerY` (see PetWanted),
// moved away from the screen's edge as chosen (see LinePetPlace).
void Island::DrawLinePet(ID2D1RenderTarget* target,
                         float centerX,
                         float centerY,
                         float opacity,
                         float scale) {
    m_petLineCenter =
        LinePetPlace({centerX, centerY}, scale, m_size, m_vertical,
                     m_vertical ? m_sideLeft : !AtBottom());
    m_petLineSize = PetHeight(scale);
    NotePetArea(target, m_petLineCenter, m_petLineSize * kPetWindowReach,
                kPetDrawnLine);
    DrawPetFaisca(target, m_petLineCenter, m_petLineSize, m_petLine,
                  NowSeconds(), m_petMinds[kPetFaisca].mood,
                  PetStyleNow(opacity));
}

// The pill's pet in the middle of its slot (upright too: across the pill),
// as tall as the slot is long allows (her size, islandPetSize, is in it);
// its glow and hops kept in the pill unless islandPetLeak; what it asks
// for in a bubble under it. In her own window instead when she may leave
// the pill or is bigger than it (see PetWindowWanted): the pill only
// tells it where she is and how seen.
void Island::DrawPillPet(ID2D1RenderTarget* target,
                         const IslandSlot& slot,
                         float opacity) {
    const float along = m_vertical ? slot.rect.bottom - slot.rect.top
                                   : slot.rect.right - slot.rect.left;
    const float h = along / 1.05f;
    m_petPillCenter = {(slot.rect.left + slot.rect.right) / 2,
                       (slot.rect.top + slot.rect.bottom) / 2};
    m_petPillSize = h;
    if (PetWindowWanted()) {
        m_petWindowDrawn = true;
        m_petPillOpacity = opacity;
        target->GetTransform(&m_petPillTurn);
        return;
    }
    NotePetArea(target, m_petPillCenter, h * kPetWindowReach, kPetDrawnPill);
    const double now = NowSeconds();
    target->PushAxisAlignedClip(m_pill, D2D1_ANTIALIAS_MODE_ALIASED);
    DrawPetFaisca(target, m_petPillCenter, h, m_petPill, now,
                  m_petMinds[kPetFaisca].mood, PetStyleNow(opacity));
    target->PopAxisAlignedClip();
    if (m_petMinds[kPetFaisca].need != PetNeed::None && opacity > 0.5f) {
        DrawPetBubble(target, m_petPillCenter, h, m_petMinds[kPetFaisca].need,
                      now, m_petMinds[kPetFaisca].needSince, kPetBubblePeriod);
    }
}

// A duplicate of her on the pill (islandToothlessPet): the same as
// DrawPillPet above, but simpler (no window to leave the pill for, no
// bubble), since the point of this one is her look, not her full
// presence: DrawPetFaisca draws her wrapped in Toothless' head (the dragon's
// eyes in it, from what she feels) in place of her own body.
void Island::DrawPillToothlessPet(ID2D1RenderTarget* target,
                                  const IslandSlot& slot,
                                  float opacity) {
    const float along = m_vertical ? slot.rect.bottom - slot.rect.top
                                   : slot.rect.right - slot.rect.left;
    const float h = along / 1.05f;
    m_petToothlessCenter = {(slot.rect.left + slot.rect.right) / 2,
                           (slot.rect.top + slot.rect.bottom) / 2};
    m_petToothlessSize = h;
    NotePetArea(target, m_petToothlessCenter, h * kPetWindowReach,
               kPetDrawnToothless);
    const double now = NowSeconds();
    // islandToothlessPetEyes: the dragon's eyes on the pill, the head fading
    // in as the mouse comes over it (or as it reacts to something) and out
    // as it leaves; the head all the time without it.
    const float head =
        g_settings.islandToothlessPetEyes
            ? m_hoverFades.Get(HoverKey(1000, 41),
                               ToothlessPetHeadWanted(now))
            : 1.0f;
    target->PushAxisAlignedClip(m_pill, D2D1_ANTIALIAS_MODE_ALIASED);
    if (head < 0.99f) {
        DrawToothlessPetEyes(target, slot, opacity * (1 - head), now);
    }
    if (head > 0.01f) {
        DrawPetFaisca(target, m_petToothlessCenter, h, m_petToothless, now,
                      m_petMinds[kPetToothless].mood,
                      PetStyleNow(opacity * head, kPetToothless), true);
    }
    target->PopAxisAlignedClip();
    const PetMind& mind = m_petMinds[kPetToothless];
    if (mind.need != PetNeed::None && opacity > 0.5f) {
        DrawPetBubble(target, m_petToothlessCenter, h, mind.need, now,
                      mind.needSince, kPetBubblePeriod);
    }
}

bool Island::ToothlessPetHeadWanted(double now) const {
    return m_hover == IslandItem::ToothlessPet ||
           m_petToothless.EventOn(now) || m_petToothless.EmotionPlaying(now);
}

// The dragon's eyes (DrawEyes, as islandEyes draws them: the colors chosen
// for Toothless' heads, his own shape) in the pet's place, looking and
// blinking as the pet does (ToothlessPetEyes), so they are the very eyes
// the head shows when it fades in.
void Island::DrawToothlessPetEyes(ID2D1RenderTarget* target,
                                  const IslandSlot& slot,
                                  float opacity,
                                  double now) {
    PetPaint* paint = PetPaintFor(target);
    if (!paint) {
        return;
    }
    const EyeShape& shape = kEyeShapes[0];
    const float height = slot.rect.bottom - slot.rect.top;
    const float width = EyesWidth(shape, height);
    const float middle = (slot.rect.left + slot.rect.right) / 2;
    // Create a rect centered on the slot with the correct eye width
    const D2D1_RECT_F rect{middle - width / 2, (slot.rect.top + slot.rect.bottom) / 2 - height / 2,
                           middle + width / 2, (slot.rect.top + slot.rect.bottom) / 2 + height / 2};
    const EyesState eyes =
        ToothlessPetEyes(m_petToothless, AnimationLevel() >= 2);
    DrawEyes(target, m_d2d.get(), paint->brush.get(), rect, eyes,
             ToothlessPetTheme(m_petToothless.look), kEyeShapes[0], opacity,
             now);
}

// Her own window over the island: while her glow and hops may leave the
// pill (islandPetLeak), or she's bigger than it (islandPetSize over 100%).
// Not while a panel or the settings window is open: they open right under
// the pill, and her glow would pulse over them.
bool Island::PetWindowWanted() const {
    return (g_settings.islandPetLeak || g_settings.islandPetSize > 100) &&
           !AnyPanelOpen() && !m_settingsWindow.IsOpen();
}

// Her own window (see PetWindowWanted, m_petWnd): around her, inside her
// monitor, drawn by the island's target (its third part) right after the
// island, as see-through as the island; hidden when the pill didn't draw
// her this time (gone, closed, away over a full-screen app).
void Island::RenderPetWindow() {
    const bool drawn = m_petWindowDrawn && !m_away && m_petPillSize > 0;
    m_petWindowDrawn = false;
    auto hide = [this] {
        if (m_petWnd && IsWindowVisible(m_petWnd)) {
            ShowWindow(m_petWnd, SW_HIDE);
        }
    };
    if (!drawn) {
        hide();
        return;
    }
    if (!m_petWnd) {
        // It doesn't take the mouse (the pill under her does); owned by
        // the island's window, so always just above it.
        m_petWnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT |
                                      WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                  L"STATIC", nullptr, WS_POPUP, 0, 0, 0, 0,
                                  m_hwnd, nullptr, nullptr, nullptr);
        if (!m_petWnd) {
            return;
        }
    }
    const D2D1_POINT_2F middle = m_petPillTurn.TransformPoint(m_petPillCenter);
    const float reach = std::ceil(m_petPillSize * kPetWindowReach);
    const RECT around{m_position.x + (LONG)std::floor(middle.x - reach),
                      m_position.y + (LONG)std::floor(middle.y - reach),
                      m_position.x + (LONG)std::ceil(middle.x + reach),
                      m_position.y + (LONG)std::ceil(middle.y + reach)};
    RECT box{};
    if (!IntersectRect(&box, &around, &m_monitor)) {
        hide();
        return;
    }
    if (!m_canvas.Begin({box.right - box.left, box.bottom - box.top}, 2)) {
        return;
    }
    auto* target = m_canvas.target.get();
    target->SetTransform(
        m_petPillTurn *
        D2D1::Matrix3x2F::Translation((float)(m_position.x - box.left),
                                      (float)(m_position.y - box.top)));
    const double now = NowSeconds();
    DrawPetFaisca(target, m_petPillCenter, m_petPillSize, m_petPill, now,
                  m_petMinds[kPetFaisca].mood, PetStyleNow(m_petPillOpacity));
    if (m_petMinds[kPetFaisca].need != PetNeed::None &&
        m_petPillOpacity > 0.5f) {
        DrawPetBubble(target, m_petPillCenter, m_petPillSize,
                      m_petMinds[kPetFaisca].need, now,
                      m_petMinds[kPetFaisca].needSince, kPetBubblePeriod);
    }
    const float opacity =
        m_bar ? (float)std::clamp(m_appear, 0.0, 1.0) : AppearFade();
    if (m_canvas.End(m_petWnd, {box.left, box.top}, opacity) &&
        !IsWindowVisible(m_petWnd)) {
        ShowWindow(m_petWnd, SW_SHOWNOACTIVATE);
    }
}

// A pet drawn `reach` around `center` (the target's coordinates now): its
// place on the window added to this frame's (see m_petArea).
void Island::NotePetArea(ID2D1RenderTarget* target,
                         D2D1_POINT_2F center,
                         float reach,
                         int kind) {
    D2D1::Matrix3x2F turn;
    target->GetTransform(&turn);
    const RECT box = PetAreaBox(turn, center, reach);
    UnionRect(&m_petArea, &m_petArea, &box);
    m_petKinds |= kind;
}

// The edge facing the screen's middle: the bottom (the top on the lower half
// of the screen), or upright on a side, the one towards the middle.
void Island::DrawViceEdge(ID2D1RenderTarget* target,
                          const D2D1_RECT_F& rect,
                          float radius,
                          ID2D1Geometry* shape,
                          float amount,
                          ID2D1Geometry* outline) {
    const ViceSide side = m_vertical ? (m_sideLeft ? ViceSide::Right
                                                   : ViceSide::Left)
                          : AtBottom() ? ViceSide::Top
                                       : ViceSide::Bottom;
    // (Drawn: its flow may run, see UpdateViceFlowTimer; where, on the
    // window, for a frame where only its flow steps, see m_neonArea.)
    if (amount > 0.01f) {
        m_viceDrawn = true;
        D2D1_RECT_F bounds = rect;
        if (shape) {
            shape->GetBounds(nullptr, &bounds);
        }
        D2D1::Matrix3x2F turn;
        target->GetTransform(&turn);
        const RECT box = TransformedBox(turn, bounds);
        UnionRect(&m_neonArea, &m_neonArea, &box);
    }
    DrawViceNeon(target, m_viceNeon, rect, radius, shape, side, m_scale,
                 amount, outline, m_viceFlow, m_viceBreath);
}

// The Vice theme's neon flowing (islandViceFlow): its own timer, like the
// pet's, only while it's seen moving: the theme shown, the island seen and
// not away, its last frame with the neon (not only the minimized line),
// all the animations on and Windows' energy saver off. Nothing runs
// otherwise (the island's own frames would draw it at the display's rate).
void Island::UpdateViceFlowTimer() {
    const bool run = m_hwnd && g_settings.islandViceFlow &&
                     ViceAmount() > 0.01f && m_visible && !m_away &&
                     m_viceDrawn && AnimationLevel() == 0 && !g_energySaver;
    if (run == m_viceFlowOn) {
        return;
    }
    m_viceFlowOn = run;
    if (run) {
        m_viceFlowAt = NowSeconds();
        SetTimer(m_hwnd, kViceFlowTimerId, kViceFlowMs, nullptr);
    } else if (m_hwnd) {
        KillTimer(m_hwnd, kViceFlowTimerId);
    }
}

// Each kViceFlowMs while it flows: a step further (one each
// kIdleFrameSeconds at most, about 30 a second, faster only longer; no jump
// after a pause) and
// the island drawn again for it (only its key changed: never the island's
// own frames).
void Island::ViceFlowTick() {
    UpdateViceFlowTimer();
    if (!m_viceFlowOn) {
        return;
    }
    // (The island's own frames running, for the visualizer or anything
    // moving: it steps with them instead, see StepViceFlow; never a second
    // stream of draws out of step with theirs.)
    if (m_animating) {
        return;
    }
    const double now = NowSeconds();
    if (!ViceFlowDue(now)) {
        return;
    }
    StepViceFlow(now);
    Render();
}

// Whether the neon's next step is due (about 30 a second), from its timer
// or the island's frames: never more steps, nor draws for them, than that.
bool Island::ViceFlowDue(double now) const {
    return now - m_viceFlowAt >= kIdleFrameSeconds;
}

// The neon's colors and breathing a step further, to `now` (at most 0.1 s:
// no jump after a pause), from its timer or the island's frames.
void Island::StepViceFlow(double now) {
    const double step = std::clamp(now - m_viceFlowAt, 0.0, 0.1);
    m_viceFlowAt = now;
    if (step <= 0) {
        return;
    }
    m_viceFlow += step * ViceSpeedFactor();
    m_viceBreath += step;
    m_viceFlowStep++;
}

// Her light in the background of the pill (`rect` with its `radius`), a
// notch (`shape`) or the bar, as much as `amount` (see DrawPetWash): only
// with islandPetGlow, around her slot.
void Island::DrawPillGlow(ID2D1RenderTarget* target,
                          const D2D1_RECT_F& rect,
                          float radius,
                          ID2D1Geometry* shape,
                          float amount) {
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        const bool toothless = pet == kPetToothless;
        if (!PetOn(pet) || !(g_settings.*kPetKeys[pet].glow) ||
            !(toothless ? ToothlessPetShown() : PetPillShown())) {
            continue;
        }
        const IslandItem item =
            toothless ? IslandItem::ToothlessPet : IslandItem::Pet;
        for (const IslandSlot& slot : m_slots) {
            if (slot.item != item || slot.alpha < 0.01f) {
                continue;
            }
            const float along = m_vertical ? slot.rect.bottom - slot.rect.top
                                           : slot.rect.right - slot.rect.left;
            const D2D1_POINT_2F center{
                (slot.rect.left + slot.rect.right) / 2,
                (slot.rect.top + slot.rect.bottom) / 2};
            if (const float reach = DrawPetWash(
                    target, toothless ? m_petToothless : m_petPill, center,
                    along / 1.05f, NowSeconds(), PetStyleNow(slot.alpha, pet),
                    {rect, radius, radius}, shape, amount);
                reach > 0) {
                NotePetArea(target, center, reach, kPetDrawnWash);
            }
            break;
        }
    }
}

// What she reacted to, in a few words (for her panel, see PetLogNote).
std::wstring PetReactionReason(PetReaction reaction) {
    switch (reaction) {
        case PetReaction::FileCopy:
            return Tr(L"Files are being copied", L"Arquivos sendo copiados");
        case PetReaction::FileMove:
            return Tr(L"Files are being moved", L"Arquivos sendo movidos");
        case PetReaction::Download:
            return Tr(L"A download finished", L"Um download terminou");
        case PetReaction::Screenshot:
            return Tr(L"A screenshot was taken", L"Um print foi tirado");
        case PetReaction::Volume:
            return Tr(L"The volume changed", L"O volume mudou");
        case PetReaction::Usb:
            return Tr(L"A drive was connected", L"Uma unidade foi conectada");
        case PetReaction::Charger:
            return Tr(L"The charger was plugged in", L"O carregador foi ligado");
        case PetReaction::WifiDown:
            return Tr(L"The internet went away", L"A internet caiu");
        case PetReaction::WifiUp:
            return Tr(L"The internet is back", L"A internet voltou");
        case PetReaction::Song:
            return Tr(L"A new song", L"Uma música nova");
        case PetReaction::PomodoroDone:
            return Tr(L"A focus time ended", L"Um tempo de foco acabou");
        case PetReaction::Reminder:
            return Tr(L"A reminder, an alarm or a timer", L"Um lembrete, alarme ou timer");
    }
    return {};
}

// The PC did something (see PetReaction): her feeling, its picture, a wave
// through the pill and its sound, only while she's seen here and awake
// (not asleep, in Do not disturb nor away over a full-screen app), she
// reacts to the PC and to this (see PetReactionOn); with her care on, a
// finished download feeds her and the charger gives her energy (once for
// all the islands, with the sound's turn).
void Island::PetReact(PetReaction reaction) {
    // (Each pet reacts by its own switches, and to a song only of its own
    // music apps.)
    const auto hears = [&](PetId pet) {
        return PetOn(pet) && PetShown(pet) &&
               PetReactionOn((int)reaction, pet == kPetToothless) &&
               (reaction != PetReaction::Song ||
                PetMusicAppOn(pet, m_mediaState.appId));
    };
    if (!m_petTimerOn || m_petAsleep || m_petQuiet) {
        return;
    }
    const double now = NowSeconds();
    bool any = false;
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        if (!hears(pet)) {
            continue;
        }
        any = true;
        if (pet == kPetToothless) {
            m_petToothless.React(now, reaction);
        } else {
            if (PetPillShown()) {
                m_petPill.React(now, reaction);
            }
            if (PetWanted()) {
                m_petLine.React(now, reaction);
            }
        }
        const PetSound sound = PetReactionSound(reaction);
        PetLogNote(pet, PetReactionReason(reaction), sound, PetSay(pet, sound));
        if (g_settings.*kPetKeys[pet].care &&
            (reaction == PetReaction::Download ||
             reaction == PetReaction::Charger) &&
            PetCareTurn(pet, reaction)) {
            if (reaction == PetReaction::Download) {
                PetCareGive(pet, kPetFood, 6);
            } else {
                PetCareGive(pet, kPetEnergy, 15);
            }
        }
    }
    if (any) {
        PetStirred();
    }
}

// The lowest need under kPetCareLow while she's looked after here (see
// PetCareNeedOf), her fun with her games on here too; nothing with her care
// off.
PetNeed Island::PetCareNeed(PetId pet) const {
    if (!(g_settings.*kPetKeys[pet].care) || !g_petCare[pet].running) {
        return PetNeed::None;
    }
    return PetCareNeedOf(PetCareNow(pet), g_settings.*kPetKeys[pet].games);
}

// A click on a pet: its own panel (see PetPanel), opened under the icon
// clicked (Pet or ToothlessPet) or closed.
void Island::OpenPetPanel(IslandItem item) {
    const bool toothless = item == IslandItem::ToothlessPet;
    PetPanel& panel = toothless ? m_toothlessPetPanel : m_petPanel;
    panel.SetToothless(toothless);
    TogglePanel(panel, item);
}

// Each pet's care looked after while some island's profile asks for it (the
// pet on and its care on), at the fastest pace chosen there; the main
// island's window told of the session locked and unlocked meanwhile (no time
// goes by for them while it's locked, see WM_WTSSESSION_CHANGE). A pet's
// first day is noted once it's turned on (see PetTogetherText). Its fun goes
// down only while one of those has its games on too.
void Island::UpdateCareWatch() {
    if (!m_main) {
        RunOnMain(&Island::UpdateCareWatch);
        return;
    }
    if (!m_hwnd) {
        return;
    }
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        const PetKeys& keys = kPetKeys[pet];
        PetCareState& care = g_petCare[pet];
        bool on = false;
        bool fun = false;
        int pace = -1;
        ForEachIsland([&](Island&) {
            on = on || PetOn(pet);
            if (PetOn(pet) && g_settings.*keys.care) {
                pace = std::max(pace, g_settings.*keys.carePace);
                fun = fun || g_settings.*keys.games;
            }
        });
        if (on && Wh_GetIntValue(kPetSinceKeys[pet], 0) == 0) {
            Wh_SetIntValue(kPetSinceKeys[pet], PetToday());
        }
        if (pace < 0) {
            if (care.running) {
                PetCareSave(pet);
                care.running = care.paused = false;
            }
            continue;
        }
        PetCareLoad(pet);
        if (!care.running) {
            care.running = true;
            care.paused = false;
            care.at = care.savedAt = PetCareClock();
            care.pace = pace;
            care.fun = fun;
        } else if (pace != care.pace || fun != care.fun) {
            PetCareSettle(pet);
            care.pace = pace;
            care.fun = fun;
        }
    }
    const bool running =
        g_petCare[kPetFaisca].running || g_petCare[kPetToothless].running;
    if (running && !m_sessionWatched) {
        m_sessionWatched = WatchSessionLock(m_hwnd, true);
        if (!m_sessionWatched) {
            IslandLog(L"The session's lock couldn't be watched");
        }
    } else if (!running && m_sessionWatched) {
        WatchSessionLock(m_hwnd, false);
        m_sessionWatched = false;
    }
}

// The pets' care kept and no longer looked after (the island going).
void Island::StopCareWatch() {
    if (!m_main) {
        return;
    }
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        if (g_petCare[pet].running) {
            PetCareSave(pet);
            g_petCare[pet].running = g_petCare[pet].paused = false;
        }
    }
    if (m_sessionWatched) {
        WatchSessionLock(m_hwnd, false);
        m_sessionWatched = false;
    }
}

// A laid out text's width and height (nothing for none).
D2D1_SIZE_F PetTextSize(IDWriteTextLayout* layout) {
    DWRITE_TEXT_METRICS metrics{};
    if (layout) {
        layout->GetMetrics(&metrics);
    }
    return {metrics.widthIncludingTrailingWhitespace, metrics.height};
}

bool PetPanel::CareShown() const {
    return g_settings.*kPetKeys[Pet()].care && g_petCare[Pet()].running;
}

// Her fun's vial and what fills it: with her care and her games on.
bool PetPanel::FunShown() const {
    return CareShown() && GamesOn();
}

winrt::com_ptr<IDWriteTextLayout> PetPanel::Text(const std::wstring& text,
                                                 IDWriteTextFormat* format,
                                                 float width,
                                                 float height,
                                                 bool wrap) const {
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (!format || !m_dwrite ||
        FAILED(m_dwrite->CreateTextLayout(
            text.c_str(), (UINT32)text.size(), format, std::max(width, 1.0f),
            std::max(height, 1.0f), layout.put()))) {
        return nullptr;
    }
    if (wrap) {
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    }
    return layout;
}

void PetPanel::Prepare(float scale) {
    if (FormatsStale(scale)) {
        const float s = scale;
        constexpr auto kLeading = DWRITE_TEXT_ALIGNMENT_LEADING;
        constexpr auto kSemi = DWRITE_FONT_WEIGHT_SEMI_BOLD;
        constexpr auto kNormal = DWRITE_FONT_WEIGHT_NORMAL;
        m_nameFormat =
            MakeFormat(L"Segoe UI Variable Display", kSemi, 24 * s, kLeading);
        m_textFormat =
            MakeFormat(L"Segoe UI Variable Text", kNormal, 15 * s, kLeading);
        m_smallFormat =
            MakeFormat(L"Segoe UI Variable Text", kNormal, 12.5f * s, kLeading);
        m_smallRight = MakeFormat(L"Segoe UI Variable Text", kNormal, 12.5f * s,
                                  DWRITE_TEXT_ALIGNMENT_TRAILING);
        m_valueFormat = MakeFormat(L"Segoe UI Variable Text", kSemi, 12 * s);
        m_labelFormat =
            MakeFormat(L"Segoe UI Variable Text", kNormal, 11.5f * s);
        m_actFormat = MakeFormat(L"Segoe UI Variable Text", kSemi, 12.5f * s);
        m_tabFormat = MakeFormat(L"Segoe UI Variable Text", kSemi, 13 * s);
        m_titleFormat =
            MakeFormat(L"Segoe UI Variable Display", kSemi, 17 * s, kLeading);
        m_glyphFormat = MakeFormat(IconFont(), kNormal, 13 * s);
    }
    m_games.Prepare(m_dwrite);
    Layout();
    if (m_gamesView) {
        m_games.Resize(StageSize(), scale);
    }
}

// Where everything goes in both views (pixels, each in its own coordinates),
// and the panel's size for the one it is going to.
void PetPanel::Layout() {
    LayoutHome();
    LayoutGames();
    UseViewSize();
}

void PetPanel::UseViewSize() {
    const float s = m_scale;
    m_size = m_gamesView ? m_gamesSize : m_homeSize;
    const float right = (float)m_size.cx;
    m_close = {right - std::round(42 * s), std::round(16 * s),
               right - std::round(14 * s), std::round(44 * s)};
}

// Her view: her box and the texts beside it (her name and the days
// together, a line of what she says, how to pet her), her care's vials and
// the actions.
void PetPanel::LayoutHome() {
    const float s = m_scale;
    const float width = std::round(kPetPanelWidth * s);
    const float pad = std::round(kPetPanelPad * s);
    for (auto& glass : m_glass) {
        glass = nullptr;
    }
    float y = pad;
    const float box = std::round(kPetPanelPet * s);
    m_petBox = {pad, y, pad + box, y + box};
    m_textLeft = m_petBox.right + std::round(18 * s);
    m_textWidth = std::max(width - std::round(48 * s) - m_textLeft, 40 * s);
    m_nameLayout = Text(PetName(Pet()),
                        m_nameFormat.get(), m_textWidth, std::round(32 * s),
                        false);
    m_age = PetTogetherText(m_since, PetToday());
    m_ageLayout = Text(m_age, m_smallFormat.get(), m_textWidth,
                       std::round(18 * s), false);
    m_hintLayout = Text(
        Tr(L"Move the mouse over her to pet her. Click to tap her (she "
           L"doesn't like too many).",
           L"Passe o mouse em cima dela para fazer carinho. Clique para dar "
           L"tapinhas (ela não gosta de muitos)."),
        m_smallFormat.get(), m_textWidth, std::round(54 * s), true);
    m_lineLayout = Text(m_lineText, m_textFormat.get(), m_textWidth,
                        std::round(46 * s), true);
    // (Her age beside her name when it fits, else under it.)
    m_nameWidth = PetTextSize(m_nameLayout.get()).width;
    m_ageInline = m_nameWidth + std::round(10 * s) +
                      PetTextSize(m_ageLayout.get()).width <=
                  m_textWidth;
    const float head = std::round((m_ageInline ? 32 : 50) * s);
    const float hint =
        std::min(PetTextSize(m_hintLayout.get()).height, std::round(54 * s));
    const float texts = head + std::round(6 * s) + std::round(46 * s) +
                        std::round(8 * s) + hint;
    m_nameTop = y + std::max(0.0f, std::round((box - texts) / 2));
    m_lineTop = m_nameTop + head + std::round(6 * s);
    m_hintTop = m_lineTop + std::round(46 * s) + std::round(8 * s);
    y += std::max(box, texts) + std::round(16 * s);
    // Why: her mood now, then what she did lately (room for all of it, so
    // the panel keeps its size as rows come).
    m_whyTop = y;
    y += std::round((kPetWhyRow * (1 + kPetLogMost) + 9 + 14) * s);
    // The vials (her care on), each with its value and name under it.
    m_vials.clear();
    if (CareShown()) {
        const float gap = std::round(10 * s);
        // (Her fun's the last one, with her games on.)
        const int count = FunShown() ? kPetCares : kPetFun;
        const float column = (width - pad * 2 - gap * (count - 1)) / count;
        for (int i = 0; i < count; i++) {
            const float left = std::round(pad + (column + gap) * i);
            m_vials.push_back({left, y, std::round(left + column),
                               y + std::round(kPetVialHeight * s)});
        }
        y += std::round((kPetVialHeight + 33 + 16) * s);
    }
    // The actions: food and water only with her care on, play with the
    // games on.
    std::vector<Act> acts;
    if (CareShown()) {
        acts.push_back(Act::Food);
        acts.push_back(Act::Water);
    }
    acts.push_back(Act::Love);
    if (GamesOn()) {
        acts.push_back(Act::Play);
    }
    const float gap = std::round(8 * s);
    const float count = (float)acts.size();
    const float each = (width - pad * 2 - gap * (count - 1)) / count;
    m_acts.clear();
    for (size_t i = 0; i < acts.size(); i++) {
        const float left = std::round(pad + (each + gap) * i);
        m_acts.push_back({acts[i],
                          {left, y, std::round(left + each),
                           y + std::round(kPetPanelAct * s)},
                          -10});
    }
    y += std::round(kPetPanelAct * s) + pad;
    m_homeSize = {(LONG)width, (LONG)std::ceil(y)};
    m_homeDips = (float)m_homeSize.cy / s;
}

// The games' view: back, the tabs, the stage and, beside it, the game's name
// and rules, the Play button and the best five.
void PetPanel::LayoutGames() {
    const float s = m_scale;
    const float width = std::round(kPetPanelGamesWidth * s);
    const float pad = std::round(kPetPanelPad * s);
    const PCWSTR back = Tr(L"Back", L"Voltar");
    const float backText =
        PetTextSize(Text(back, m_actFormat.get(), 400 * s, 28 * s, false).get())
            .width;
    m_back = {std::round(14 * s), std::round(16 * s),
              std::round(14 * s + 38 * s + std::ceil(backText) + 12 * s),
              std::round(44 * s)};
    // The tabs between the back and close buttons: as wide as their names
    // (and a pill's room each side), no wider than the room there is.
    const float sides = std::max(m_back.right, std::round(42 * s)) +
                        std::round(10 * s);
    const float room = width - sides * 2;
    const float inset = std::round(3 * s);
    const float gap = std::round(2 * s);
    const float headTop = std::round(12 * s);
    const float headHeight = std::round(36 * s);
    float names[kPetGames];
    float sum = 0;
    for (int i = 0; i < kPetGames; i++) {
        names[i] = std::ceil(PetTextSize(Text(PetGameName((PetGameId)i),
                                              m_tabFormat.get(), 400 * s,
                                              28 * s, false)
                                             .get())
                                 .width);
        sum += names[i];
    }
    const float fixed = inset * 2 + gap * (kPetGames - 1);
    const float pill = std::clamp((room - fixed - sum) / (kPetGames * 2),
                                  std::round(5 * s), std::round(14 * s));
    const float wanted = fixed + sum + pill * 2 * kPetGames;
    const float total = std::min(wanted, room);
    const float fit = std::min(1.0f, (total - fixed) / (wanted - fixed));
    const float left = std::round((width - total) / 2);
    m_tabs = {left, headTop, left + total, headTop + headHeight};
    float x = left + inset;
    for (int i = 0; i < kPetGames; i++) {
        const float each = (names[i] + pill * 2) * fit;
        m_tabRects[i] = {std::round(x), headTop + inset, std::round(x + each),
                         headTop + headHeight - inset};
        x += each + gap;
    }
    // The stage, and the column beside it.
    const float bodyTop = m_tabs.bottom + std::round(14 * s);
    const float between = std::round(16 * s);
    m_stage = {pad, bodyTop,
               width - pad - std::round(kPetPanelSide * s) - between,
               bodyTop + std::round(kPetPanelStage * s)};
    m_sideLeft = m_stage.right + between;
    m_sideWidth = width - pad - m_sideLeft;
    m_helpTop = bodyTop + std::round(32 * s);
    const float playText =
        PetTextSize(Text(Tr(L"Play", L"Jogar"), m_actFormat.get(), 400 * s,
                         28 * s, false)
                        .get())
            .width;
    const float playTop = m_helpTop + std::round(134 * s);
    m_play = {m_sideLeft, playTop,
              m_sideLeft + std::round(std::ceil(playText) + 40 * s),
              playTop + std::round(34 * s)};
    m_infoTop = m_play.bottom + std::round(10 * s);
    m_recordsTop = m_infoTop + std::round(26 * s);
    m_rowsTop = m_recordsTop + std::round(22 * s);
    LayoutGameTexts();
    m_gamesSize = {(LONG)width, (LONG)std::ceil(m_stage.bottom + pad)};
    m_gamesDips = (float)m_gamesSize.cy / s;
    // (The tabs' pill goes straight to its tab.)
    m_indSnap = true;
}

// The game picked: its name and rules (the rules' room is the same for all,
// so the column doesn't move), and what shows with no records.
void PetPanel::LayoutGameTexts() {
    const float s = m_scale;
    const PetGameId id = (PetGameId)m_game;
    m_titleLayout = Text(PetGameName(id), m_titleFormat.get(), m_sideWidth,
                         std::round(26 * s), false);
    m_helpLayout = Text(PetGameHelp(id), m_smallFormat.get(), m_sideWidth,
                        std::round(124 * s), true);
    m_noneLayout = Text(
        Tr(L"Your best results show here, kept only on this PC.",
           L"Seus melhores resultados aparecem aqui, guardados só neste PC."),
        m_smallFormat.get(), m_sideWidth, std::round(50 * s), true);
}

// A point of the panel in the coordinates of the view it is going to, which
// is still sliding in.
POINT PetPanel::InView(POINT pt) const {
    const float width =
        std::round((m_gamesView ? kPetPanelGamesWidth : kPetPanelWidth) *
                   m_scale);
    const PetViewPose pose = PetViewAt(m_gamesView, (float)m_view, width);
    return {pt.x - (LONG)std::lround(pose.x), pt.y};
}

int PetPanel::HitTest(POINT raw) const {
    if (PointInRect(raw, m_close)) {
        return kHitClose;
    }
    const POINT pt = InView(raw);
    if (m_gamesView) {
        if (PointInRect(pt, m_back)) {
            return kHitBack;
        }
        if (PointInRect(pt, m_play)) {
            return kHitPlay;
        }
        if (PointInRect(pt, m_stage)) {
            return kHitStage;
        }
        if (PointInRect(pt, m_tabs)) {
            for (int i = 0; i < kPetGames - 1; i++) {
                if (pt.x <= m_tabRects[i].right + 1) {
                    return kHitTab + i;
                }
            }
            return kHitTab + kPetGames - 1;
        }
        return kHitNone;
    }
    const D2D1_POINT_2F center = PetCenter();
    if (std::hypot(pt.x - center.x, pt.y - center.y) <= PetSize() * 0.6f) {
        return kHitPet;
    }
    for (size_t i = 0; i < m_acts.size(); i++) {
        if (PointInRect(pt, m_acts[i].rect)) {
            return kHitAct + (int)i;
        }
    }
    return kHitNone;
}

void PetPanel::OnOpen() {
    const double now = NowSeconds();
    m_gamesView = false;
    m_view = 0;
    m_viewVelocity = 0;
    m_games.Stop();
    m_hover = m_pressed = kHitNone;
    m_flies.clear();
    m_playAt = 0;
    m_since = Wh_GetIntValue(kPetSinceKeys[Pet()], 0);
    m_shown = PetCareNow(Pet());
    m_splashAt.fill(-10);
    m_strokeAt = -10;
    m_strokeTime = 0;
    m_blissAt = -10;
    m_taps.clear();
    m_forcedLine = PetLineKey::Count;
    m_swapAt = m_rowsAt = -10;
    m_livelyUntil = now + kPetPanelLively;
    m_steppedAt = now;
    m_pet.random = (uint32_t)(GetTickCount64() ^ (uintptr_t)this) | 1;
    m_gamePet.random = m_pet.random ^ 0x5BD1E995;
    m_lineRandom = (m_pet.random ^ 0x2545F491) | 1;
    // (Her first line is there with her, not faded in.)
    m_mood = Owner()->m_petMinds[Pet()].mood;
    m_lineKey = PetLineKey::Count;
    m_lineText.clear();
    m_lineSwapAt = -10;
    m_lineSwapped = true;
    // (Why she is as she is: there as it opens, nothing coming in.)
    m_nowText.clear();
    m_nowAt = m_logAt = -10;
    m_logSeen = g_petLogs[Pet()].changes;
    UpdateWhy(now);
    Layout();
    StepLine(now);
    SetTimer(m_hwnd, kPetPanelTimerId, kPetPollMs, nullptr);
}

void PetPanel::OnClose() {
    KillTimer(m_hwnd, kPetPanelTimerId);
    // (An icon still flying: given all the same.)
    const double now = NowSeconds();
    const std::vector<Fly> flies = std::move(m_flies);
    m_flies.clear();
    for (const Fly& fly : flies) {
        Land(fly.act, now);
    }
    m_playAt = 0;
    m_games.Stop();
    PetCareSave(Pet());
}

// Her stepped to `now`: her eyes toward the mouse (islandPetFollow), the
// island's mood, the petting (love going up slowly, her care on; petted long
// enough she melts).
void PetPanel::StepPet(double now) {
    const double dt = std::clamp(now - m_steppedAt, 0.0, 0.25);
    m_steppedAt = now;
    Island* island = Owner();
    m_mood = island->m_petMinds[Pet()].mood;
    PetAnim& onPill = m_toothless ? island->m_petToothless : island->m_petPill;
    D2D1_POINT_2F look{};
    POINT cursor{};
    if (g_settings.*kPetKeys[Pet()].follow &&
        GetCursorPos(&cursor) && ScreenToClient(m_hwnd, &cursor)) {
        const D2D1_POINT_2F center = PetCenter();
        look = PetLookAt(cursor.x - m_contentOffset.x - center.x,
                         cursor.y - m_contentOffset.y - center.y, m_scale);
    }
    const int level = AnimationLevel();
    if (now - m_strokeAt < 0.15 && level < 2) {
        m_pet.Pet(dt);
        onPill.stroke = std::max(onPill.stroke, m_pet.stroke);
        if (m_pet.stroke > 1 && CareShown()) {
            PetCareGive(Pet(), kPetLove, kPetCarePetting * (float)dt);
            if (FunShown()) {
                PetCareGive(Pet(), kPetFun, kPetFunPetting * (float)dt);
            }
        }
    }
    m_pet.beat = onPill.beat;
    m_pet.Step(now, dt, m_mood, look.x, look.y,
              g_settings.*kPetKeys[Pet()].dance,
              g_settings.*kPetKeys[Pet()].personality,
              level);
    if (m_pet.stroke > 0.9f) {
        m_strokeTime += dt;
        if (PetBlissDue(m_strokeTime, now, m_blissAt)) {
            m_blissAt = now;
            Feel(now, PetEmotion::Bliss, 0, PetSound::Love, PetLineKey::Bliss);
        }
    } else {
        m_strokeTime = 0;
    }
}

// The pool she speaks from now: the answer to a tap, an emotion playing, or
// her mood.
PetLineKey PetPanel::LineKeyNow(double now) const {
    if (m_forcedLine != PetLineKey::Count &&
        now - m_forcedAt < kPetForcedSeconds) {
        return m_forcedLine;
    }
    for (const PetEmotionLine& line : kPetEmotionLines) {
        if (m_pet.EmotionOn(now, line.emotion)) {
            return line.key;
        }
    }
    return PetLineKeyOfMood(m_mood, Owner()->m_petQuiet);
}

// Her line: another when the pool she speaks from changes, or after
// kPetLineSeconds; the old one fades out with a little lift and the new one
// fades in. True while that moves.
bool PetPanel::StepLine(double now) {
    const bool still = AnimationLevel() >= 2;
    const auto show = [&]() {
        m_lineText = m_linePending;
        m_lineLayout = Text(m_lineText, m_textFormat.get(), m_textWidth,
                            std::round(46 * m_scale), true);
        m_lineSwapped = true;
    };
    if (m_lineSwapAt >= 0) {
        const double since = now - m_lineSwapAt;
        if (!m_lineSwapped && (since >= kPetLineOut || still)) {
            show();
        }
        if (since >= kPetLineOut + kPetLineIn || still) {
            m_lineSwapAt = -10;
        }
    }
    if (m_lineSwapAt < 0) {
        const PetLineKey key = LineKeyNow(now);
        if (key != m_lineKey || now - m_lineAt >= kPetLineSeconds) {
            const int count = kPetLinePools[(int)key].count;
            const int index = PetLinePick(
                count, key == m_lineKey ? m_lineIndex : -1, m_lineRandom);
            m_linePending = PetLineText(key, index);
            m_lineKey = key;
            m_lineIndex = index;
            m_lineAt = now;
            if (m_lineText.empty() || still) {
                show();
            } else {
                m_lineSwapped = false;
                m_lineSwapAt = now;
            }
        }
    }
    return m_lineSwapAt >= 0;
}

// She feels something (from a tap or being petted): the emotion on her and
// on the pill's pet, quieter there (shorter), its sound, and what she says.
void PetPanel::Feel(double now,
                    PetEmotion emotion,
                    double life,
                    PetSound sound,
                    PetLineKey line) {
    m_pet.Emote(now, emotion, life);
    Island* island = Owner();
    island->m_petPill.Emote(now, emotion, life * 0.7);
    island->PetStirred();
    PetPlaySound(Pet(), sound);
    m_forcedLine = line;
    m_forcedAt = now;
}

// A click on her: a tap startles her, three quick ones anger her; angry or
// frustrated, she stays so (a little shake, the feeling lasting on), and
// four quick ones while angry frustrate her (see PetTapNext).
void PetPanel::Tap(double now) {
    switch (PetTapNext(m_taps, now, m_pet.EmotionOn(now, PetEmotion::Angry),
                       m_pet.EmotionOn(now, PetEmotion::Frustrated))) {
        case PetTap::Hold: {
            m_pet.Prolong(now, 1.2);
            Island* island = Owner();
            island->m_petPill.Prolong(now, 0.8);
            island->StartAnimating();
            break;
        }
        case PetTap::Anger:
            Feel(now, PetEmotion::Angry, 0, PetSound::Angry,
                 PetLineKey::Angry);
            break;
        case PetTap::Frustrate:
            Feel(now, PetEmotion::Frustrated, 0, PetSound::Frustrated,
                 PetLineKey::Frustrated);
            break;
        default:
            Feel(now, PetEmotion::Startled, 0.55, PetSound::Tap,
                 PetLineKey::Startled);
            if (FunShown()) {
                PetCareGive(Pet(), kPetFun, kPetFunTap);
            }
            break;
    }
}

// Each kPetPollMs while open: her stepped (a blink due, an act, the mouse
// moved, another mood), her line looked at, and a frame only if she moves;
// asleep, a frame now and then, which starts her paced frames when they
// aren't going (see AnimateContents); the memory game's clock.
bool PetPanel::OnTimer(UINT_PTR id) {
    if (id != kPetPanelTimerId || !IsOpen()) {
        return false;
    }
    SetTimer(m_hwnd, kPetPanelTimerId, kPetPollMs, nullptr);
    if (m_gamesView) {
        return m_games.NeedsClock();
    }
    const double now = NowSeconds();
    StepPet(now);
    const bool speaking = StepLine(now);
    const bool why = UpdateWhy(now);
    const bool asleep = m_mood == PetMood::Sleep && AnimationLevel() == 0 &&
                        now - m_sleepPicture >= kPetSleepMs / 1000.0;
    if (asleep) {
        m_sleepPicture = now;
    }
    return m_pet.Moving(now) || asleep || speaking || why;
}

// Her mood's reason and the log looked at: true if either changed. A new
// mood fades in over the old (only its number changing, it is just
// replaced); a new row slides in.
bool PetPanel::UpdateWhy(double now) {
    const bool still = AnimationLevel() >= 2;
    bool changed = false;
    const std::wstring text = Owner()->PetMoodReason(Pet());
    if (text != m_nowText) {
        const auto head = [](const std::wstring& reason) {
            return reason.substr(0, reason.find(L" · "));
        };
        if (!m_nowText.empty() && head(text) != head(m_nowText) && !still) {
            m_nowBefore = m_nowText;
            m_nowAt = now;
        }
        m_nowText = text;
        changed = true;
    }
    if (m_logSeen != g_petLogs[Pet()].changes) {
        m_logSeen = g_petLogs[Pet()].changes;
        m_logAt = still ? -10 : now;
        changed = true;
    }
    return changed;
}

// True while something moves: the views sliding, the tabs' pill, a game, her
// (or a mood that never stops, at the slower pace), her line, a vial easing
// or sloshing, the vials' light for a moment after the mouse moved, a
// button's pop, an icon flying.
bool PetPanel::AnimateContents(double dt) {
    const double now = NowSeconds();
    const int level = AnimationLevel();
    bool moving = SpringTowards(m_view, m_viewVelocity, m_gamesView ? 1 : 0,
                                kPetViewSeconds, dt, 0.8);
    bool paced = false;
    if (m_gamesView) {
        moving = m_games.Step(now, dt) || moving;
        TakeGameNews(now);
        moving = m_games.Animating(now) || m_gamePet.Moving(now) || moving;
    }
    if (m_gamesView || m_view > 0.001) {
        moving = StepIndicator(dt) || moving;
        if (level < 2) {
            moving = moving || now - m_swapAt < kPetStageSeconds ||
                     now - m_rowsAt < kPetRowSeconds + kPetRowGap * kPetGameTop;
        }
    }
    if (!m_gamesView || m_view < 0.999) {
        StepPet(now);
        const bool speaking = StepLine(now);
        moving = m_pet.Moving(now) || speaking || moving;
        // (Asleep too: her "z" drifts and she breathes; a picture every
        // quarter of a second there looked like 3 frames a second, #7559.
        // On the pill she rests still in Do not disturb, see PetTick.)
        paced = PetMoodMoves(m_mood,
                             g_settings.*kPetKeys[Pet()].dance,
                             level) ||
                (m_mood == PetMood::Sleep && level == 0);
        moving = moving || now - m_nowAt < kPetWhyFade ||
                 now - m_logAt < kPetWhySlide;
        if (CareShown()) {
            const PetCareValues values = PetCareNow(Pet());
            const float rate =
                level >= 2 ? 1.0f : 1 - (float)std::exp(-dt * 3.5);
            for (int i = 0; i < kPetCares; i++) {
                m_shown[i] += (values[i] - m_shown[i]) * rate;
                if (std::fabs(values[i] - m_shown[i]) > 0.05f) {
                    moving = true;
                } else {
                    m_shown[i] = values[i];
                }
                moving = moving || now - m_splashAt[i] < 0.6;
            }
            paced = paced || (level == 0 && now < m_livelyUntil);
        }
        for (const ActButton& button : m_acts) {
            moving = moving || now - button.popAt < kPetGlowSeconds;
        }
        for (size_t i = 0; i < m_flies.size();) {
            if (now - m_flies[i].at >= kPetFlySeconds) {
                const Act act = m_flies[i].act;
                m_flies.erase(m_flies.begin() + i);
                Land(act, now);
            } else {
                moving = true;
                i++;
            }
        }
        if (m_playAt > 0) {
            if (now >= m_playAt) {
                m_playAt = 0;
                ShowGames(true);
            }
            moving = true;
        }
    }
    // (Everything in her panel at a paced rate, not the monitor's: 30
    // frames a second, 60 while a game is played, each a hair early passing:
    // exactly a 60th dropped every frame of a 60 Hz screen that came a
    // little early, and games ran at 30, #7559.)
    m_idleFrameSeconds = m_gamesView && m_games.Playing() ? kWindowFrameSeconds
                                                          : kIdleFrameSeconds;
    m_idleMotion = moving || paced;
    return moving || paced;
}

bool PetPanel::OnMouseMove(POINT raw) {
    const double now = NowSeconds();
    bool redraw = !m_gamesView && CareShown() && now >= m_livelyUntil;
    m_livelyUntil = now + kPetPanelLively;
    const int hover = HitTest(raw);
    redraw = redraw || hover != m_hover;
    m_hover = hover;
    if (hover == kHitPet) {
        redraw = redraw || now - m_strokeAt >= 0.15;
        m_strokeAt = now;
    }
    if (m_gamesView) {
        const POINT pt = InView(raw);
        m_games.PointerMove((float)(pt.x - m_stage.left),
                            (float)(pt.y - m_stage.top));
    }
    return redraw;
}

bool PetPanel::OnMouseLeave() {
    if (m_hover == kHitNone) {
        return false;
    }
    m_hover = kHitNone;
    return true;
}

// A press on the stage is the game's at once; the rest acts on release
// over the same thing.
bool PetPanel::OnMouseDown(POINT raw) {
    m_pressed = HitTest(raw);
    if (m_pressed == kHitStage) {
        const POINT pt = InView(raw);
        const double now = NowSeconds();
        if (!m_games.Playing()) {
            TellBeat();
        }
        m_games.PointerDown((float)(pt.x - m_stage.left),
                            (float)(pt.y - m_stage.top), now);
        AfterGameInput(now);
        return true;
    }
    return false;
}

bool PetPanel::OnMouseUp(POINT pt) {
    const int hit = HitTest(pt);
    const int pressed = m_pressed;
    m_pressed = kHitNone;
    if (hit == kHitNone || hit != pressed || hit == kHitStage) {
        return false;
    }
    Press(hit);
    return true;
}

// The games' view: Escape goes back to her, the arrows, Space and Enter are
// the game's. (Escape closes the panel otherwise.)
bool PetPanel::OnKey(WPARAM key) {
    if (!m_gamesView) {
        return false;
    }
    if (key == VK_ESCAPE) {
        ShowGames(false);
        return true;
    }
    const double now = NowSeconds();
    if (!m_games.Playing()) {
        TellBeat();
    }
    if (m_games.Key((UINT)key, now)) {
        AfterGameInput(now);
        return true;
    }
    return false;
}

void PetPanel::Press(int hit) {
    if (hit == kHitClose) {
        Close();
        return;
    }
    if (hit == kHitBack) {
        ShowGames(false);
        return;
    }
    if (hit == kHitPlay) {
        StartRound(NowSeconds());
        return;
    }
    if (hit == kHitPet) {
        Tap(NowSeconds());
        StartPanelAnimation(m_owner);
        return;
    }
    if (hit >= kHitTab) {
        SelectGame(hit - kHitTab);
        return;
    }
    if (hit < kHitAct || hit - kHitAct >= (int)m_acts.size()) {
        return;
    }
    // The button pops; its icon flies to her (it lands, see Land), or Play
    // wiggles and then shows the games.
    ActButton& button = m_acts[hit - kHitAct];
    const double now = NowSeconds();
    const bool still = AnimationLevel() >= 2;
    button.popAt = still ? -10 : now;
    if (button.act == Act::Play) {
        m_playAt = now + (still ? 0 : 0.38);
    } else if (still) {
        Land(button.act, now);
    } else {
        m_flies.push_back({button.act, IconCenter(button), now});
    }
    StartPanelAnimation(m_owner);
}

// An action's icon reached her: she reacts (the pill's pet too) with its
// sound, and with her care on its vial fills (drops pour in, the surface
// sloshes, a glow), and energy a little.
void PetPanel::Land(Act act, double now) {
    const PetEvent event = act == Act::Food    ? PetEvent::Eat
                           : act == Act::Water ? PetEvent::Drink
                                               : PetEvent::Love;
    m_pet.Trigger(now, event);
    Island* island = Owner();
    island->m_petPill.Trigger(now, event);
    island->PetStirred();
    PetPlaySound(Pet(), act == Act::Food    ? PetSound::Eat
                 : act == Act::Water ? PetSound::Drink
                                     : PetSound::Love);
    if (!CareShown()) {
        return;
    }
    const int kind = act == Act::Food    ? kPetFood
                     : act == Act::Water ? kPetWater
                                         : kPetLove;
    PetCareGive(Pet(), kind, kPetCareGift);
    PetCareGive(Pet(), kPetEnergy, kPetCareGiftEnergy);
    if (AnimationLevel() < 2) {
        m_splashAt[kind] = now;
        m_splashAt[kPetEnergy] = now + 0.15;
    }
    PetCareSave(Pet());
}

// Her or the games: the panel stretches to the other view's size while the
// views slide (see Draw); the records are read each time the games show
// (another island's panel may have saved one).
void PetPanel::ShowGames(bool games) {
    if (games == m_gamesView) {
        return;
    }
    const double now = NowSeconds();
    m_gamesView = games;
    m_hover = m_pressed = kHitNone;
    if (games) {
        PetGameRecords records;
        PetGames::DecodeRecords(GetStringValueIn(kPetRecordsKeys[Pet()], 4096),
                                &records);
        m_games.SetRecords(records);
    }
    if (!games) {
        m_games.Stop();
    }
    Layout();
    if (games) {
        m_games.Select((PetGameId)m_game, StageSize(), m_scale, Color(),
                       now);
        m_swapAt = m_rowsAt = now;
    }
    StartPanelAnimation(m_owner);
}

void PetPanel::SelectGame(int game) {
    game = std::clamp(game, 0, kPetGames - 1);
    if (game == m_game) {
        return;
    }
    const double now = NowSeconds();
    m_game = game;
    LayoutGameTexts();
    m_games.Select((PetGameId)m_game, StageSize(), m_scale, Color(), now);
    m_swapAt = m_rowsAt = now;
    StartPanelAnimation(m_owner);
}

// The Play button: a new round of the game picked.
void PetPanel::StartRound(double now) {
    TellBeat();
    m_games.Start(now);
    AfterGameInput(now);
}

// The rhythm game's beat, before a round starts: the music's, as her dance
// hears it, or a steady one.
void PetPanel::TellBeat() {
    const Island* island = Owner();
    const PetBeat& beat = island->m_petPill.beat;
    if (island->m_mediaShown.playing && beat.period != kPetSteadyBeat) {
        m_games.SetBeat(beat.origin, beat.period);
    } else {
        m_games.SetBeat(0, 0);
    }
}

void PetPanel::AfterGameInput(double now) {
    m_games.Step(now, 0);
    TakeGameNews(now);
    StartPanelAnimation(m_owner);
}

// What happened in the game: she eats, drinks, loves, cheers, is hurt or
// sad (fed with her care on), each with its sound; a round over, its records
// kept and sliding in.
void PetPanel::TakeGameNews(double now) {
    for (PetGameEvent event : m_games.TakeEvents()) {
        switch (event) {
            case PetGameEvent::Ate:
                m_gamePet.Trigger(now, PetEvent::Eat);
                PetPlaySound(Pet(), PetSound::GameCatch);
                if (CareShown()) {
                    PetCareGive(Pet(), kPetFood, kPetCareBite);
                }
                break;
            case PetGameEvent::Drank:
                m_gamePet.Trigger(now, PetEvent::Drink);
                PetPlaySound(Pet(), PetSound::GameCatch);
                if (CareShown()) {
                    PetCareGive(Pet(), kPetWater, kPetCareBite);
                }
                break;
            case PetGameEvent::Love:
                m_gamePet.Trigger(now, PetEvent::Love);
                PetPlaySound(Pet(), PetSound::GameCatch);
                if (CareShown()) {
                    PetCareGive(Pet(), kPetLove, kPetCareBite);
                }
                break;
            case PetGameEvent::Hurt:
                m_gamePet.Emote(now, PetEmotion::Frustrated, 1);
                PetPlaySound(Pet(), PetSound::GameMiss);
                break;
            case PetGameEvent::Sad:
                m_gamePet.Emote(now, PetEmotion::Sad, 1);
                break;
            default:
                m_gamePet.Trigger(now, PetEvent::Happy);
                PetPlaySound(Pet(), PetSound::GameCatch);
                break;
        }
    }
    PetGameId id = PetGameId::Fruit;
    PetGameRecord record;
    if (m_games.TakeFinished(&id, &record)) {
        // (Into the records as stored, not this panel's copy: another
        // island's panel may have saved one since.)
        PetGameRecords records;
        PetGames::DecodeRecords(GetStringValueIn(kPetRecordsKeys[Pet()], 4096),
                                &records);
        m_games.m_newRecord = PetGameAddRecord(records[(int)id], record,
                                               PetGameLowerIsBetter(id));
        m_games.SetRecords(records);
        Wh_SetStringValue(kPetRecordsKeys[Pet()],
                          PetGames::EncodeRecords(records).c_str());
        // (A record: its own sound; a good round, some points, the memory
        // game finished or reflexes faster than all missed: proud of you;
        // else missed.)
        const bool good = id == PetGameId::Reflex
                              ? record.value < kPetReflexMissedMs
                              : id == PetGameId::Memory || record.value > 0;
        if (m_games.m_newRecord) {
            m_gamePet.Emote(now, PetEmotion::Proud, 0);
            PetPlaySound(Pet(), PetSound::GameRecord);
        } else if (good) {
            m_gamePet.Emote(now, PetEmotion::Proud, 0);
            PetPlaySound(Pet(), PetSound::Proud);
        } else {
            PetPlaySound(Pet(), PetSound::GameMiss);
        }
        m_rowsAt = now;
        if (CareShown()) {
            PetCareGive(Pet(), kPetLove, kPetCarePlayed);
            if (FunShown()) {
                PetCareGive(Pet(), kPetFun,
                            PetFunForRound(
                                m_games.m_overAt - m_games.m_startedAt,
                                m_games.m_newRecord || good));
            }
            PetCareSave(Pet());
        }
    }
}

// The tabs' pill straight under the game picked.
void PetPanel::SnapIndicator() {
    const D2D1_RECT_F& tab = m_tabRects[std::clamp(m_game, 0, kPetGames - 1)];
    m_indX = tab.left;
    m_indW = tab.right - tab.left;
    m_indXVelocity = m_indWVelocity = 0;
    m_indSnap = false;
}

// The tabs' pill gliding (with a little bounce) to the game picked.
bool PetPanel::StepIndicator(double dt) {
    if (m_indSnap) {
        SnapIndicator();
        return false;
    }
    const D2D1_RECT_F& tab = m_tabRects[std::clamp(m_game, 0, kPetGames - 1)];
    const bool slid = SpringTowards(m_indX, m_indXVelocity, tab.left, 0.38, dt,
                                    0.7);
    const bool grew = SpringTowards(m_indW, m_indWVelocity,
                                    tab.right - tab.left, 0.38, dt, 0.7);
    return slid || grew;
}

// The game's pet: hers (Toothless' head with the dragon's eyes when the panel
// is Toothless'), stepped as the game draws it (calm, no dance).
void PetPanel::DrawGamePet(void* host,
                           ID2D1RenderTarget* target,
                           D2D1_POINT_2F center,
                           float h,
                           float lookX,
                           float lookY,
                           PetGamePose pose) {
    auto* panel = (PetPanel*)host;
    const double now = NowSeconds();
    const double dt = std::clamp(now - panel->m_gameSteppedAt, 0.0, 0.05);
    panel->m_gameSteppedAt = now;
    const PetMood mood =
        pose == PetGamePose::Focus ? PetMood::Focus : PetMood::Idle;
    const int level = AnimationLevel();
    panel->m_gamePet.Step(now, dt, mood, lookX, lookY, false, 0, level);
    const bool toothless = panel->m_toothless;
    const PetStyle style{panel->Color(),
                         g_settings.*kPetKeys[panel->Pet()].moodColor, true,
                         level};
    DrawPetFaisca(target, center, h, panel->m_gamePet, now, mood, style,
                  toothless);
}

// The actions' icons, as the preview draws them (a fruit, a drop, a heart;
// the gamepad is drawn as it goes): shapes in a 24 x 24 box.
void PetPanel::MakeIcons(ID2D1RenderTarget* target) {
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    if (!factory || factory.get() == m_iconFactory.get()) {
        return;
    }
    m_iconFactory = factory;
    for (auto& glass : m_glass) {
        glass = nullptr;
    }
    m_fruit = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({12, 7}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddBezier({{11, 5}, {9, 4}, {7, 4.5f}});
        sink->AddBezier({{4, 5.3f}, {3, 8.6f}, {4.2f, 12}});
        sink->AddBezier({{5.5f, 15.8f}, {7.8f, 19}, {9.8f, 19}});
        sink->AddBezier({{10.8f, 19}, {11.2f, 18.4f}, {12, 18.4f}});
        sink->AddBezier({{12.8f, 18.4f}, {13.2f, 19}, {14.2f, 19}});
        sink->AddBezier({{16.2f, 19}, {18.5f, 15.8f}, {19.8f, 12}});
        sink->AddBezier({{21, 8.6f}, {20, 5.3f}, {17, 4.5f}});
        sink->AddBezier({{15, 4}, {13, 5}, {12, 7}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    m_stem = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({12, 7}, D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddBezier({{12.2f, 5}, {13.4f, 3.4f}, {15.4f, 2.8f}});
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    });
    m_drop = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({12, 3}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddBezier({{15.5f, 7.4f}, {18, 10.6f}, {18, 13.8f}});
        sink->AddArc({{6, 13.8f},
                      {6, 6},
                      0,
                      D2D1_SWEEP_DIRECTION_CLOCKWISE,
                      D2D1_ARC_SIZE_SMALL});
        sink->AddBezier({{6, 10.6f}, {8.5f, 7.4f}, {12, 3}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    m_dropShine = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({9.2f, 14.2f}, D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddArc({{11.8f, 16.8f},
                      {2.8f, 2.8f},
                      0,
                      D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE,
                      D2D1_ARC_SIZE_SMALL});
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    });
    m_heart = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({12, 20}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddBezier({{12, 20}, {4.5f, 15.6f}, {4.5f, 10}});
        sink->AddArc({{12, 7.4f},
                      {4.3f, 4.3f},
                      0,
                      D2D1_SWEEP_DIRECTION_CLOCKWISE,
                      D2D1_ARC_SIZE_SMALL});
        sink->AddArc({{19.5f, 10},
                      {4.3f, 4.3f},
                      0,
                      D2D1_SWEEP_DIRECTION_CLOCKWISE,
                      D2D1_ARC_SIZE_SMALL});
        sink->AddBezier({{19.5f, 15.6f}, {12, 20}, {12, 20}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    m_roundCaps = nullptr;
    factory->CreateStrokeStyle(
        D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                    D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
        nullptr, 0, m_roundCaps.put());
}

// What is made on `target` and kept: the vials' liquid (lighter at its
// surface, deeper below) and glow brushes, and the layers (the vials'
// glass, a view fading, the stage coming up). Made again only for another
// target.
void PetPanel::MakeTargetResources(ID2D1RenderTarget* target) {
    if (m_vialTarget.get() == target && m_vialLayer) {
        return;
    }
    m_vialTarget.copy_from(target);
    m_vialLayer = nullptr;
    m_viewLayer = nullptr;
    m_gameLayer = nullptr;
    target->CreateLayer(nullptr, m_vialLayer.put());
    target->CreateLayer(nullptr, m_viewLayer.put());
    target->CreateLayer(nullptr, m_gameLayer.put());
    for (int i = 0; i < kPetCares; i++) {
        const D2D1_COLOR_F color = D2D1::ColorF(kPetVialColors[i]);
        D2D1_COLOR_F light = PetMix(color, {1, 1, 1, 1}, 0.35f);
        light.a = 0.95f;
        D2D1_COLOR_F deep = PetMix(color, {0, 0, 0, 1}, 0.25f);
        deep.a = 0.9f;
        const D2D1_GRADIENT_STOP liquid[] = {{0, light}, {1, deep}};
        m_liquid[i] = LinearGradient(target, liquid, 2, {0, 0}, {0, 1});
        // The glow: strongest in the middle, fading to nothing at its edge
        // (its opacity says how strong, each frame).
        D2D1_COLOR_F middle = color;
        D2D1_COLOR_F clear = color;
        clear.a = 0;
        middle.a = 0.3f;
        const D2D1_GRADIENT_STOP glow[] = {{0, color}, {0.6f, middle},
                                           {1, clear}};
        m_glow[i] = PetGlowBrush(target, glow, 3, 1, {0, 0});
    }
}

// An action's icon in the middle of `center`, `size` across, turned by
// `turn` degrees.
void PetPanel::DrawIcon(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        Act act,
                        D2D1_POINT_2F center,
                        float size,
                        float turn,
                        float opacity) {
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    const float k = size / 24;
    target->SetTransform(D2D1::Matrix3x2F::Translation(-12, -12) *
                         D2D1::Matrix3x2F::Scale(k, k) *
                         D2D1::Matrix3x2F::Rotation(turn) *
                         D2D1::Matrix3x2F::Translation(center.x, center.y) *
                         *D2D1::Matrix3x2F::ReinterpretBaseType(&was));
    auto fill = [&](ID2D1Geometry* shape, UINT32 rgb) {
        if (shape) {
            brush->SetColor(D2D1::ColorF(rgb, opacity));
            target->FillGeometry(shape, brush);
        }
    };
    auto line = [&](ID2D1Geometry* shape, UINT32 rgb, float width) {
        if (shape) {
            brush->SetColor(D2D1::ColorF(rgb, opacity));
            target->DrawGeometry(shape, brush, width, m_roundCaps.get());
        }
    };
    switch (act) {
        case Act::Food:
            fill(m_fruit.get(), 0xFF8A5C);
            line(m_stem.get(), 0x7BD88F, 1.6f);
            break;
        case Act::Water:
            fill(m_drop.get(), 0x59B8FF);
            line(m_dropShine.get(), 0xDFF1FF, 1.4f);
            break;
        case Act::Love:
            fill(m_heart.get(), 0xFF6F9C);
            break;
        default:
            brush->SetColor(D2D1::ColorF(0xB48CFF, opacity));
            target->FillRoundedRectangle({{3, 7, 21, 18}, 5.5f, 5.5f}, brush);
            brush->SetColor(D2D1::ColorF(0x1B1030, opacity));
            target->DrawLine({8, 10.5f}, {8, 14.5f}, brush, 1.6f,
                             m_roundCaps.get());
            target->DrawLine({6, 12.5f}, {10, 12.5f}, brush, 1.6f,
                             m_roundCaps.get());
            target->FillEllipse({{15.5f, 11.6f}, 1.1f, 1.1f}, brush);
            target->FillEllipse({{17.6f, 13.6f}, 1.1f, 1.1f}, brush);
            break;
    }
    target->SetTransform(was);
}

// A vial in `box` (its column): an upright capsule of glass like the pill in
// the middle of a 64 x 104 canvas, filled with light up to its level. The
// surface waves (more as it's filled), drops pour in after a refill, bubbles
// rise, it flickers under kPetCareLow, and a round glow behind it lights up
// the level (it fades out before the canvas' edge, see PetVialGlow). (The
// motion with the full animations only.)
void PetPanel::DrawVial(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        int kind,
                        const D2D1_RECT_F& box,
                        double now) {
    const float s = m_scale;
    const bool lively = AnimationLevel() == 0;
    const float value = std::clamp(m_shown[kind], 0.0f, kPetCareFull);
    const double since = now - m_splashAt[kind];
    const float splash = since > 0 ? (float)std::exp(-since * 2.6) : 0;
    const float canvasW = std::round(kPetVialWidth * s);
    const float canvasH = std::round(kPetVialHeight * s);
    const float canvasX = std::round((box.left + box.right - canvasW) / 2);
    const float canvasY = box.top;
    const float w = std::round(28 * s);
    const float h = std::round(76 * s);
    const float x = std::round(canvasX + (canvasW - w) / 2);
    const float y = std::round(canvasY + (canvasH - h) / 2 - 4 * s);
    const D2D1_COLOR_F color = D2D1::ColorF(kPetVialColors[kind]);
    const float flick =
        value < kPetCareLow && lively
            ? 0.55f + 0.45f * std::fabs(std::sin((float)now * 6 + kind))
            : 1;
    const float inset = std::max(1.0f, std::round(2 * s));
    const D2D1_RECT_F inner{x + inset, y + inset, x + w - inset,
                            y + h - inset};
    const float radius = (inner.right - inner.left) / 2;
    const float level =
        inner.top + (inner.bottom - inner.top) * (1 - value / kPetCareFull);
    // The glow first, behind the glass.
    if (ID2D1RadialGradientBrush* glow = m_glow[kind].get()) {
        const PetGlowShape shape = PetVialGlow(
            canvasW, canvasH, y - canvasY, h, level - canvasY, s);
        if (shape.radius > 1) {
            const D2D1_POINT_2F at{canvasX + canvasW / 2, canvasY + shape.y};
            glow->SetCenter(at);
            glow->SetRadiusX(shape.radius);
            glow->SetRadiusY(shape.radius);
            glow->SetOpacity(std::min(1.0f, 0.26f * flick + 0.45f * splash));
            target->FillEllipse({at, shape.radius, shape.radius}, glow);
        }
    }
    brush->SetColor(Fg(0.06f));
    target->FillRoundedRectangle({{x, y, x + w, y + h}, w / 2, w / 2}, brush);
    brush->SetColor(Fg(0.16f));
    target->DrawRoundedRectangle(
        {{x + 0.5f, y + 0.5f, x + w - 0.5f, y + h - 0.5f},
         w / 2 - 0.5f,
         w / 2 - 0.5f},
        brush, 1);
    if (!m_glass[kind] && m_iconFactory) {
        m_iconFactory->CreateRoundedRectangleGeometry({inner, radius, radius},
                                                      m_glass[kind].put());
    }
    if (m_glass[kind] && m_vialLayer && m_liquid[kind]) {
        target->PushLayer(
            D2D1::LayerParameters(D2D1::InfiniteRect(), m_glass[kind].get()),
            m_vialLayer.get());
        const float phase = lively ? (float)now * (3 + splash * 6) : 0;
        const float wave = (1.6f + splash * 4.5f) * s;
        const int steps = std::max(4, (int)(w / (2 * s)));
        auto surface = PetPath(target, [&](ID2D1GeometrySink* sink) {
            sink->BeginFigure({x, y + h}, D2D1_FIGURE_BEGIN_FILLED);
            for (int i = 0; i <= steps; i++) {
                const float along = w * i / steps;
                const float rise =
                    std::sin(along / s * 0.35f + phase + kind) * wave;
                sink->AddLine({x + along, level + rise});
            }
            sink->AddLine({x + w, y + h});
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        });
        ID2D1LinearGradientBrush* liquid = m_liquid[kind].get();
        liquid->SetStartPoint({0, level});
        liquid->SetEndPoint({0, y + h});
        liquid->SetOpacity(flick);
        if (surface) {
            target->FillGeometry(surface.get(), liquid);
        }
        if (lively) {
            D2D1_COLOR_F drop = PetMix(color, {1, 1, 1, 1}, 0.4f);
            drop.a = 0.95f;
            brush->SetColor(drop);
            for (int d = 0; d < 4 && since > -0.05 && since < 0.55; d++) {
                const float k =
                    std::clamp((float)(since - d * 0.07) / 0.35f, 0.0f, 1.0f);
                if (k <= 0 || k >= 1) {
                    continue;
                }
                const float top = y + 2 * s;
                target->FillEllipse({{x + w / 2 + (d - 1.5f) * 3.5f * s,
                                      top + (level - top) * k * k},
                                     2 * s,
                                     3 * s},
                                    brush);
            }
            brush->SetColor(D2D1::ColorF(1, 1, 1, 0.35f));
            const float bottom = y + h - 4 * s;
            for (int b = 0; b < 3; b++) {
                const float p = (float)std::fmod(
                    now * 0.35 + b * 0.33 + kind * 0.17, 1.0);
                const float at = bottom - p * (bottom - level);
                if (at > level + 3 * s) {
                    target->FillEllipse(
                        {{x + (7 + b * 6) * s, at}, 1.3f * s, 1.3f * s}, brush);
                }
            }
        }
        target->PopLayer();
    }
    brush->SetColor(D2D1::ColorF(1, 1, 1, 0.08f));
    target->FillRoundedRectangle(
        {{x + 4 * s, y + 6 * s, x + 8 * s, y + h - 8 * s}, 2 * s, 2 * s},
        brush);
}

// Her view: her, her name and line, the vials, the actions. With
// m_toothless, Toothless' head and the dragon's eyes in her place (her own
// color and whether it follows her mood), as on the pill; the rest around
// it (hops, dance, rings) stays hers, unchanged.
void PetPanel::DrawMain(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        double now) {
    const float s = m_scale;
    // Big (her glow and hops have room here); always let it leak, the panel
    // is its own space.
    const PetStyle style{Color(), g_settings.*kPetKeys[Pet()].moodColor,
                         true, AnimationLevel()};
    DrawPetFaisca(target, PetCenter(), PetSize(), m_pet, now, m_mood, style,
                 m_toothless);
    // Her name, the days together (beside it, or under it), how she is.
    constexpr auto kClip = D2D1_DRAW_TEXT_OPTIONS_CLIP;
    if (m_nameLayout) {
        brush->SetColor(Fg(0.95f));
        target->DrawTextLayout({m_textLeft, m_nameTop}, m_nameLayout.get(),
                               brush, kClip);
    }
    if (m_ageLayout) {
        brush->SetColor(Fg(0.5f));
        const D2D1_POINT_2F at =
            m_ageInline
                ? D2D1_POINT_2F{m_textLeft + m_nameWidth + std::round(10 * s),
                                m_nameTop + std::round(8 * s)}
                : D2D1_POINT_2F{m_textLeft, m_nameTop + std::round(32 * s)};
        target->DrawTextLayout(at, m_ageLayout.get(), brush, kClip);
    }
    // What she says: the old line fading out and sinking a little, the new
    // one coming up as it fades in.
    const double swapping = m_lineSwapAt >= 0 ? now - m_lineSwapAt : 1e9;
    float shown = 1;
    if (swapping < kPetLineOut) {
        shown = 1 - (float)(swapping / kPetLineOut);
    } else if (swapping < kPetLineOut + kPetLineIn) {
        shown = (float)((swapping - kPetLineOut) / kPetLineIn);
    }
    if (m_lineLayout && shown > 0.01f) {
        D2D1_COLOR_F ink = Fg(0.9f);
        ink.a *= shown;
        brush->SetColor(ink);
        target->DrawTextLayout({m_textLeft, m_lineTop + (1 - shown) * 4 * s},
                               m_lineLayout.get(), brush, kClip);
    }
    if (m_hintLayout) {
        brush->SetColor(Fg(0.45f));
        target->DrawTextLayout({m_textLeft, m_hintTop}, m_hintLayout.get(),
                               brush, kClip);
    }
    DrawWhy(target, brush, now);
    // The vials, with their value and name.
    const PCWSTR names[kPetCares] = {
        Tr(L"Energy", L"Energia"), Tr(L"Food", L"Comida"),
        Tr(L"Water", L"Água"),     Tr(L"Love", L"Carinho"),
        Tr(L"Fun", L"Diversão")};
    for (size_t i = 0; i < m_vials.size() && i < kPetCares; i++) {
        const D2D1_RECT_F& box = m_vials[i];
        DrawVial(target, brush, (int)i, box, now);
        WCHAR value[16];
        swprintf_s(value, L"%d%%", (int)std::lround(m_shown[i]));
        const float under = box.bottom + std::round(2 * s);
        brush->SetColor(Fg(0.9f));
        target->DrawText(value, (UINT32)wcslen(value), m_valueFormat.get(),
                         {box.left, under, box.right,
                          under + std::round(16 * s)},
                         brush);
        brush->SetColor(Fg(0.5f));
        target->DrawText(names[i], (UINT32)wcslen(names[i]),
                         m_labelFormat.get(),
                         {box.left, under + std::round(16 * s), box.right,
                          under + std::round(31 * s)},
                         brush);
    }
    // The actions: a card each, its icon and name; pressed, its edge glows
    // in its color and a ring spreads out, its icon pops (Play wiggles).
    for (size_t i = 0; i < m_acts.size(); i++) {
        const ActButton& button = m_acts[i];
        const D2D1_RECT_F& r = button.rect;
        const float hover = Hover(HoverKey(7700, (long long)button.act),
                                  m_hover == kHitAct + (int)i);
        const float radius = std::round(18 * s);
        brush->SetColor(Fg(0.06f + 0.035f * hover));
        GlassFill(target, {r, radius, radius}, brush);
        const D2D1_ROUNDED_RECT edge{
            {r.left + 0.5f, r.top + 0.5f, r.right - 0.5f, r.bottom - 0.5f},
            radius - 0.5f,
            radius - 0.5f};
        brush->SetColor(Fg(0.09f + 0.06f * hover));
        target->DrawRoundedRectangle(edge, brush, 1);
        const double popped = now - button.popAt;
        const D2D1_COLOR_F tint = D2D1::ColorF(kPetActColors[(int)button.act]);
        if (popped >= 0 && popped < kPetGlowSeconds) {
            const float glow = 1 - (float)(popped / kPetGlowSeconds);
            brush->SetColor(D2D1::ColorF(tint.r, tint.g, tint.b, glow));
            target->DrawRoundedRectangle(edge, brush, 1);
            const float spread = (1 - glow) * 12 * s;
            brush->SetColor(D2D1::ColorF(tint.r, tint.g, tint.b, glow * 0.5f));
            target->DrawRoundedRectangle(
                {{r.left - spread / 2, r.top - spread / 2, r.right + spread / 2,
                  r.bottom + spread / 2},
                 radius + spread / 2,
                 radius + spread / 2},
                brush, std::max(spread, 0.5f));
        }
        float scale = 1;
        float turn = 0;
        if (popped >= 0 && popped < kPetPopSeconds) {
            PetPopPose(button.act == Act::Play, popped / kPetPopSeconds, &scale,
                       &turn);
        }
        DrawIcon(target, brush, button.act, IconCenter(button), 24 * s * scale,
                 turn, 1);
        const PCWSTR label = button.act == Act::Food ? Tr(L"Food", L"Comida")
                             : button.act == Act::Water
                                 ? Tr(L"Water", L"Água")
                             : button.act == Act::Love
                                 ? Tr(L"Cuddle", L"Carinho")
                                 : Tr(L"Play", L"Jogar");
        brush->SetColor(Fg(0.9f));
        target->DrawText(label, (UINT32)wcslen(label), m_actFormat.get(),
                         {r.left + std::round(4 * s),
                          r.top + std::round(42 * s),
                          r.right - std::round(4 * s),
                          r.top + std::round(60 * s)},
                         brush);
    }
    // The icons in the air: up and over in a curve, growing, then
    // shrinking into her.
    for (const Fly& fly : m_flies) {
        const float e = (float)EaseInOutCubic(
            std::clamp((now - fly.at) / kPetFlySeconds, 0.0, 1.0));
        const D2D1_POINT_2F to = PetCenter();
        const D2D1_POINT_2F bend{
            fly.from.x + (to.x - fly.from.x) * 0.4f,
            fly.from.y + (to.y - fly.from.y) * 0.4f - 140 * s};
        const float u = 1 - e;
        const D2D1_POINT_2F at{
            u * u * fly.from.x + 2 * u * e * bend.x + e * e * to.x,
            u * u * fly.from.y + 2 * u * e * bend.y + e * e * to.y};
        const float size = e < 0.5f ? 1 + e : 1.5f - (e - 0.5f) * 2.3f;
        const float spin = fly.act == Act::Food    ? -200.0f
                           : fly.act == Act::Water ? 30.0f
                                                   : 0.0f;
        const float opacity = e < 0.5f ? 1 : 1 - (e - 0.5f) * 1.4f;
        DrawIcon(target, brush, fly.act, at, 24 * s * size, spin * e, opacity);
    }
}

// Why she is as she is, under a hairline: "Now" and her mood's reason, then
// what she did lately, each row with its time, what it was and her sound
// then (its name, or why it didn't play). A new reason fades in over the
// old one; a new row comes in at the top as the others slide down.
void PetPanel::DrawWhy(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       double now) {
    const float s = m_scale;
    const float pad = std::round(kPetPanelPad * s);
    const float right = (float)m_homeSize.cx - pad;
    const float row = std::round(kPetWhyRow * s);
    const float textLeft = pad + std::round(74 * s);
    const float soundLeft = right - std::round(150 * s);
    const auto text = [&](const std::wstring& line, IDWriteTextFormat* format,
                          float left, float rightEnd, float top, float alpha) {
        if (alpha <= 0.01f || line.empty()) {
            return;
        }
        brush->SetColor(Fg(alpha));
        target->DrawText(line.c_str(), (UINT32)line.size(), format,
                         {left, top, rightEnd, top + row}, brush);
    };
    brush->SetColor(Fg(0.08f));
    target->FillRectangle(
        {pad, m_whyTop, right, m_whyTop + std::max(1.0f, std::round(s))},
        brush);
    const float top = m_whyTop + std::round(9 * s);
    text(Tr(L"Now", L"Agora"), m_smallFormat.get(), pad, textLeft, top, 0.45f);
    const double fading = now - m_nowAt;
    const float in =
        fading < kPetWhyFade ? (float)(fading / kPetWhyFade) : 1.0f;
    text(m_nowBefore, m_smallFormat.get(), textLeft, right, top,
         0.9f * (1 - in));
    text(m_nowText, m_smallFormat.get(), textLeft, right,
         top + (1 - in) * 3 * s, 0.9f * in);
    // What she did lately: the newest coming in from above, the others
    // sliding down to their rows (kept to the list's room).
    const float listTop = top + row;
    if (g_petLogs[Pet()].entries.empty()) {
        text(Tr(L"What she reacts to shows up here, with her sound",
                L"O que ela reagir aparece aqui, com o som dela"),
             m_smallFormat.get(), textLeft, right, listTop, 0.4f);
        return;
    }
    const double sliding = now - m_logAt;
    const float e = sliding < kPetWhySlide
                        ? (float)(1 - std::pow(1 - sliding / kPetWhySlide, 3))
                        : 1.0f;
    target->PushAxisAlignedClip(
        {pad, listTop, right, listTop + row * (float)kPetLogMost},
        D2D1_ANTIALIAS_MODE_ALIASED);
    for (size_t i = 0; i < g_petLogs[Pet()].entries.size(); i++) {
        const PetLogEntry& entry = g_petLogs[Pet()].entries[i];
        const float y = listTop + row * (float)i - (1 - e) * row;
        const float alpha = i == 0 ? e : 1.0f;
        text(entry.at, m_smallFormat.get(), pad, textLeft, y, 0.45f * alpha);
        text(entry.what, m_smallFormat.get(), textLeft,
             soundLeft - std::round(8 * s), y, 0.85f * alpha);
        if (entry.sound == PetSound::Count ||
            entry.outcome == PetSoundOutcome::None) {
            continue;
        }
        const bool played = entry.outcome == PetSoundOutcome::Played;
        const PetSoundInfo& info = kPetSoundInfo[(int)entry.sound];
        const std::wstring why =
            played ? std::wstring(Tr(info.english, info.portuguese))
            : entry.outcome == PetSoundOutcome::Off
                ? Tr(L"Her sounds off", L"Sons dela desligados")
            : entry.outcome == PetSoundOutcome::EventOff
                ? Tr(L"That sound off", L"Esse som desligado")
            : entry.outcome == PetSoundOutcome::FullScreen
                ? Tr(L"Full screen: silent", L"Tela cheia: sem som")
                : Tr(L"Do not disturb: silent", L"Não perturbe: sem som");
        const WCHAR glyph[2] = {played ? (WCHAR)0xE767 : (WCHAR)0xE74F, 0};
        text(glyph, m_glyphFormat.get(), soundLeft,
             soundLeft + std::round(16 * s), y, (played ? 0.8f : 0.4f) * alpha);
        text(why, m_smallFormat.get(), soundLeft + std::round(22 * s), right,
             y, (played ? 0.8f : 0.45f) * alpha);
    }
    target->PopAxisAlignedClip();
}

// The games' view: back, the tabs with their pill (in her color, Toothless'
// own when the panel is his) gliding to the game picked, the stage (coming up
// as a game is picked), and the column beside it.
void PetPanel::DrawGames(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush,
                         double now) {
    const float s = m_scale;
    const D2D1_COLOR_F pet = Color();
    if (m_indSnap) {
        SnapIndicator();
    }
    // Back to her.
    const float backHover = Hover(HoverKey(7701, 1), m_hover == kHitBack);
    const float backRadius = (m_back.bottom - m_back.top) / 2;
    brush->SetColor(Fg(0.07f + 0.06f * backHover));
    GlassFill(target, {m_back, backRadius, backRadius}, brush);
    const WCHAR arrow[] = {0xE72B, 0};
    const PCWSTR back = Tr(L"Back", L"Voltar");
    brush->SetColor(Fg(0.9f));
    target->DrawText(arrow, 1, m_glyphFormat.get(),
                     {m_back.left + std::round(10 * s), m_back.top,
                      m_back.left + std::round(28 * s), m_back.bottom},
                     brush);
    target->DrawText(back, (UINT32)wcslen(back), m_actFormat.get(),
                     {m_back.left + std::round(30 * s), m_back.top,
                      m_back.right - std::round(8 * s), m_back.bottom},
                     brush);
    // The games' tabs: her color's pill under the one picked, its label
    // turning dark as the pill reaches it.
    const float tabsRadius = (m_tabs.bottom - m_tabs.top) / 2;
    brush->SetColor(Fg(0.08f));
    GlassFill(target, {m_tabs, tabsRadius, tabsRadius}, brush);
    const float inset = std::round(3 * s);
    const D2D1_RECT_F pill{(float)m_indX, m_tabs.top + inset,
                           (float)(m_indX + m_indW), m_tabs.bottom - inset};
    const float pillRadius = (pill.bottom - pill.top) / 2;
    brush->SetColor(pet);
    target->FillRoundedRectangle({pill, pillRadius, pillRadius}, brush);
    const D2D1_COLOR_F ink = PetInkOn(pet);
    for (int i = 0; i < kPetGames; i++) {
        const float hover = Hover(HoverKey(7702, i), m_hover == kHitTab + i);
        const float cover = PetTabCover(m_tabRects[i].left, m_tabRects[i].right,
                                        pill.left, pill.right);
        const D2D1_COLOR_F idle = Fg(0.6f + 0.2f * hover);
        D2D1_COLOR_F label = PetMix(idle, ink, cover);
        label.a = idle.a + (1 - idle.a) * cover;
        brush->SetColor(label);
        const PCWSTR name = PetGameName((PetGameId)i);
        target->DrawText(name, (UINT32)wcslen(name), m_tabFormat.get(),
                         m_tabRects[i], brush);
    }
    // The stage (the game draws it, her through DrawGamePet): a game just
    // picked comes up from a little below, growing and fading in.
    const double picked =
        AnimationLevel() >= 2
            ? 1.0
            : std::clamp((now - m_swapAt) / kPetStageSeconds, 0.0, 1.0);
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    const bool coming = picked < 1 && m_gameLayer;
    if (coming) {
        const float e = 1 - (float)std::pow(1 - picked, 3.0);
        const float cx = (m_stage.left + m_stage.right) / 2;
        const float cy = (m_stage.top + m_stage.bottom) / 2;
        const float grown = 0.98f + 0.02f * e;
        target->SetTransform(
            D2D1::Matrix3x2F::Translation(-cx, -cy) *
            D2D1::Matrix3x2F::Scale(grown, grown) *
            D2D1::Matrix3x2F::Translation(cx, cy + (1 - e) * 10 * s) *
            *D2D1::Matrix3x2F::ReinterpretBaseType(&was));
        target->PushLayer(
            D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr,
                                  D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                  D2D1::IdentityMatrix(), e),
            m_gameLayer.get());
    }
    m_games.Draw({target, brush, m_stage, &PetPanel::DrawGamePet, this}, now);
    if (coming) {
        target->PopLayer();
        target->SetTransform(was);
    }
    DrawSide(target, brush, now);
}

// The column beside the stage: the game's name and rules, the Play button,
// its record and the best five, each sliding in after the one before.
void PetPanel::DrawSide(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        double now) {
    const float s = m_scale;
    constexpr auto kClip = D2D1_DRAW_TEXT_OPTIONS_CLIP;
    const PetGameId id = (PetGameId)m_game;
    const auto& records = m_games.Records()[m_game];
    const bool still = AnimationLevel() >= 2;
    // How far the `i`th item has come in (0 to 1), and how far it still
    // has to slide.
    const auto arrived = [&](int i, float* shift) {
        const double e = still ? 1.0
                               : std::clamp((now - m_rowsAt - i * kPetRowGap) /
                                                kPetRowSeconds,
                                            0.0, 1.0);
        const float eased = 1 - (float)((1 - e) * (1 - e));
        *shift = (1 - eased) * 8 * s;
        return eased;
    };
    const auto shade = [&](float alpha, float shown) {
        D2D1_COLOR_F color = Fg(alpha);
        color.a *= shown;
        return color;
    };
    if (m_titleLayout) {
        brush->SetColor(Fg(0.95f));
        target->DrawTextLayout({m_sideLeft, m_stage.top}, m_titleLayout.get(),
                               brush, kClip);
    }
    if (m_helpLayout) {
        brush->SetColor(Fg(0.6f));
        target->DrawTextLayout({m_sideLeft, m_helpTop}, m_helpLayout.get(),
                               brush, kClip);
    }
    // Play: her color, lighter under the mouse.
    const D2D1_COLOR_F pet = Color();
    const float hover = Hover(HoverKey(7703, 0), m_hover == kHitPlay);
    const float playRadius = (m_play.bottom - m_play.top) / 2;
    brush->SetColor(PetMix(pet, {1, 1, 1, 1}, 0.16f * hover));
    target->FillRoundedRectangle({m_play, playRadius, playRadius}, brush);
    const PCWSTR play = Tr(L"Play", L"Jogar");
    brush->SetColor(PetInkOn(pet));
    target->DrawText(play, (UINT32)wcslen(play), m_actFormat.get(), m_play,
                     brush);
    // Its record, then the best five.
    float shift = 0;
    float shown = arrived(0, &shift);
    const std::wstring best =
        records.empty()
            ? std::wstring(Tr(L"No record yet", L"Sem recorde ainda"))
            : FilledText(Tr(L"Record: %s", L"Recorde: %s"),
                         {PetGameFormatValue(id, records[0].value)});
    brush->SetColor(shade(0.55f, shown));
    target->DrawText(best.c_str(), (UINT32)best.size(), m_smallFormat.get(),
                     {m_sideLeft + shift, m_infoTop,
                      m_sideLeft + m_sideWidth + shift,
                      m_infoTop + std::round(18 * s)},
                     brush);
    const PCWSTR title = Tr(L"Your best 5", L"Seus 5 melhores");
    brush->SetColor(shade(0.5f, shown));
    target->DrawText(title, (UINT32)wcslen(title), m_smallFormat.get(),
                     {m_sideLeft + shift, m_recordsTop,
                      m_sideLeft + m_sideWidth + shift,
                      m_recordsTop + std::round(18 * s)},
                     brush);
    const float row = std::round(kPetPanelRow * s);
    if (records.empty() && m_noneLayout) {
        brush->SetColor(shade(0.4f, shown));
        target->DrawTextLayout({m_sideLeft + shift, m_rowsTop},
                               m_noneLayout.get(), brush, kClip);
    }
    for (size_t i = 0; i < records.size() && i < kPetGameTop; i++) {
        const PetGameRecord& record = records[i];
        shown = arrived((int)i, &shift);
        const float top = m_rowsTop + row * i;
        const D2D1_RECT_F r{m_sideLeft + shift, top,
                            m_sideLeft + m_sideWidth + shift,
                            top + row - std::round(3 * s)};
        brush->SetColor(Fg(0.05f * shown));
        target->FillRoundedRectangle({r, std::round(8 * s), std::round(8 * s)},
                                     brush);
        WCHAR rank[8];
        swprintf_s(rank, L"%d.", (int)i + 1);
        brush->SetColor(shade(0.4f, shown));
        target->DrawText(rank, (UINT32)wcslen(rank), m_smallFormat.get(),
                         {r.left + std::round(8 * s), r.top,
                          r.left + std::round(28 * s), r.bottom},
                         brush);
        std::wstring text = PetGameFormatValue(id, record.value);
        if (!record.extra.empty()) {
            text += L" · " + record.extra;
        }
        brush->SetColor(shade(i == 0 ? 0.95f : 0.8f, shown));
        target->DrawText(text.c_str(), (UINT32)text.size(), m_smallFormat.get(),
                         {r.left + std::round(30 * s), r.top,
                          r.right - std::round(86 * s), r.bottom},
                         brush);
        brush->SetColor(shade(0.4f, shown));
        target->DrawText(record.date.c_str(), (UINT32)record.date.size(),
                         m_smallRight.get(),
                         {r.right - std::round(84 * s), r.top,
                          r.right - std::round(8 * s), r.bottom},
                         brush);
    }
}

// One of the views at `x` (in the panel), fading when it is not wholly
// there.
void PetPanel::DrawView(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        double now,
                        bool games,
                        float x,
                        float alpha) {
    if (alpha <= 0.01f) {
        return;
    }
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    target->SetTransform(D2D1::Matrix3x2F::Translation(std::round(x), 0) *
                         *D2D1::Matrix3x2F::ReinterpretBaseType(&was));
    const bool fading = alpha < 0.99f && m_viewLayer;
    if (fading) {
        target->PushLayer(
            D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr,
                                  D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                  D2D1::IdentityMatrix(), alpha),
            m_viewLayer.get());
    }
    if (games) {
        DrawGames(target, brush, now);
    } else {
        DrawMain(target, brush, now);
    }
    if (fading) {
        target->PopLayer();
    }
    target->SetTransform(was);
}

void PetPanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!m_nameFormat || !m_textFormat || !m_smallFormat || !m_smallRight ||
        !m_valueFormat || !m_labelFormat || !m_actFormat || !m_tabFormat ||
        !m_titleFormat || !m_glyphFormat) {
        return;
    }
    const double now = NowSeconds();
    MakeIcons(target);
    MakeTargetResources(target);
    // Both views while they slide (her out to the left, the games in from
    // the right), each in its place in the panel's size: the one it is going
    // to fills it, the other is centered on it.
    const float s = m_scale;
    const float v = (float)std::clamp(m_view, 0.0, 1.0);
    const float homeWidth = std::round(kPetPanelWidth * s);
    const float gamesWidth = std::round(kPetPanelGamesWidth * s);
    const PetViewPose home = PetViewAt(false, v, homeWidth);
    const PetViewPose games = PetViewAt(true, v, gamesWidth);
    DrawView(target, brush, now, false, (m_size.cx - homeWidth) / 2 + home.x,
             home.alpha);
    DrawView(target, brush, now, true, (m_size.cx - gamesWidth) / 2 + games.x,
             games.alpha);
    // The close button, on both views.
    const float hover = Hover(HoverKey(7701, 0), m_hover == kHitClose);
    if (hover > 0) {
        brush->SetColor(Fg(0.08f * hover));
        target->FillEllipse(
            {{(m_close.left + m_close.right) / 2,
              (m_close.top + m_close.bottom) / 2},
             (m_close.right - m_close.left) / 2,
             (m_close.bottom - m_close.top) / 2},
            brush);
    }
    const WCHAR close[] = {0xE711, 0};
    brush->SetColor(Fg(0.45f + 0.4f * hover));
    target->DrawText(close, 1, m_glyphFormat.get(), m_close, brush);
}

// Its small pill, in the window: the pill's height, as wide as the time and
// rounded ends, in the pill's middle.
D2D1_RECT_F Island::HiddenClockRect(float scale) {
    const float height = m_pill.bottom - m_pill.top;
    // (Made again for another text, text size or scale.)
    const std::wstring text = HiddenPillText();
    // (In the clock's font: mostly its time.)
    IDWriteTextFormat* format =
        m_clockFormat ? m_clockFormat.get() : m_textFormat.get();
    if (!m_hiddenClockLayout || m_hiddenClockLaidOut != text ||
        m_hiddenClockFormat != format) {
        m_hiddenClockLayout = nullptr;
        m_hiddenClockLaidOut = text;
        m_hiddenClockFormat = format;
        if (m_dwrite && format) {
            m_dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                       format, 1000, height,
                                       m_hiddenClockLayout.put());
        }
    }
    DWRITE_TEXT_METRICS metrics{};
    if (m_hiddenClockLayout) {
        m_hiddenClockLayout->GetMetrics(&metrics);
    }
    // (The pet on the Island upright: thin against its side.)
    if (m_vertical && !m_bar && m_hiddenPet) {
        return PetSideRect(m_sideLeft ? 0 : (float)m_size.cx,
                           (m_pill.top + m_pill.bottom) / 2,
                           PetHeight(scale),
                           scale);
    }
    // (The Bar upright: as wide as the bar, in the middle of its side; taller
    // with the pet over the time.)
    if (m_vertical) {
        float along = std::max(std::ceil(metrics.height) + 16 * scale,
                               (m_pill.right - m_pill.left) * 0.75f);
        if (m_hiddenPet) {
            const float face = PetHeight(scale);
            along = std::max(metrics.width > 0
                                 ? std::ceil(metrics.height) + face +
                                       std::round(6 * scale) + 16 * scale
                                 : face + 16 * scale,
                             (m_pill.right - m_pill.left) * 0.75f);
        }
        const float centerY = (m_pill.top + m_pill.bottom) / 2;
        return {m_pill.left, centerY - along / 2, m_pill.right,
                centerY + along / 2};
    }
    // (A timer's ring before the text, see DrawHiddenPillContents, and
    // what's playing's cover and bars before both, see MusicLineWanted.)
    const float ring = TimerLineWanted()
                           ? HiddenRingSize(scale) + std::round(6 * scale)
                           : 0;
    const float bars = VizLook(scale * kMusicLineBarsScale).total;
    const float centerX = (m_pill.left + m_pill.right) / 2;
    // (Where the line is: near the corner on a corner's notch, see
    // LineMiddle.)
    auto onLine = [this](const D2D1_RECT_F& rect) {
        const float shift = LineMiddle(rect.right - rect.left) -
                            (rect.left + rect.right) / 2;
        return D2D1_RECT_F{rect.left + shift, rect.top, rect.right + shift,
                           rect.bottom};
    };
    // Only what's playing, and/or the pet: its thin pill against the line's
    // edge.
    if (m_hiddenMusicAlone && !m_bar) {
        const float edge = AtBottom() ? (float)m_size.cy : 0;
        if (!m_hiddenPet) {
            return onLine(MusicLineRect(centerX, edge, bars, scale));
        }
        return onLine(PetLineRect(
            centerX, edge,
            PetContent(scale) +
                (m_hiddenMusic
                     ? std::round(8 * scale) + MusicLineContent(bars, scale)
                     : 0),
            scale));
    }
    const float music =
        m_hiddenMusic ? MusicLineContent(bars, scale) + std::round(8 * scale)
                      : 0;
    // (The pet at the left end, beside the others.)
    const float pet =
        m_hiddenPet
            ? PetContent(scale) +
                  (ring > 0 || music > 0 || metrics.width > 0
                       ? std::round(8 * scale)
                       : 0)
            : 0;
    const bool petAlone =
        pet > 0 && ring <= 0 && music <= 0 && metrics.width <= 0;
    const float width =
        std::min(std::ceil(metrics.widthIncludingTrailingWhitespace) + ring +
                     music + pet +
                     std::max(height, 24 * scale) *
                         (petAlone ? PetRoomShare() : 1.0f),
                 m_pill.right - m_pill.left);
    // Against the screen's edge (islandHideClockEdge, #6997): as thin as its
    // text, and as far past the edge, so only its far corners show rounded.
    const bool atBottom = AtBottom();
    if (g_settings.islandHideClockEdge &&
        (atBottom ? m_position.y + m_size.cy >= m_monitor.bottom
                  : m_position.y <= m_monitor.top)) {
        const float thin = std::min(
            height, std::max({std::ceil(metrics.height) + 6 * scale, ring,
                              music > 0 ? kMusicLineThickness * scale : 0,
                              pet > 0 ? kPetThickness * scale *
                                            std::max(1.0f, PetSizeShare())
                                      : 0}));
        const float edge = atBottom ? (float)m_size.cy : 0;
        return onLine({centerX - width / 2, edge - thin, centerX + width / 2,
                       edge + thin});
    }
    return onLine(
        {centerX - width / 2, m_pill.top, centerX + width / 2, m_pill.bottom});
}

// An app's window under the small pill: looked at again only after Windows'
// events, like WindowInTheWay.
bool Island::HiddenClockCovered() {
    WindowInTheWaySearch search{CurrentMonitor(), m_hiddenClockScreen, false,
                                GetCurrentProcessId(), false};
    if (WayLookStale(m_hiddenClockLook, search)) {
        if (!IsRectEmpty(&search.place)) {
            EnumWindows(WindowInTheWayProc, reinterpret_cast<LPARAM>(&search));
        }
        m_hiddenClockCovered = search.found;
    }
    return m_hiddenClockCovered;
}

// Hiding only for a window in the way (islandHideWhen): the Island style, and
// the Bar hiding as its line (the Fixed one and the other Bar keep their
// room: nothing goes under them).
bool Island::SmartHideOn() const {
    return g_settings.islandHideWhen > 0 &&
           (m_bar ? BarHidesToLine()
                  : m_notch < 0 && !g_settings.islandReserve);
}

// An app's window maximized on its monitor (islandHideWhen 1), or over the
// place its open pill takes (2, maximized ones too). Not the island's own
// windows, the desktop and the taskbars, minimized ones nor ones on another
// virtual desktop (cloaked). Looked at again only after Windows told a
// window changed (see UpdateWindowEvents), or for another place.
bool Island::WindowInTheWay() {
    WindowInTheWaySearch search{CurrentMonitor(), m_wayRect,
                                g_settings.islandHideWhen == 1,
                                GetCurrentProcessId(), false};
    if (IsRectEmpty(&search.place)) {
        search.place = {m_position.x, m_position.y, m_position.x + m_size.cx,
                        m_position.y + m_size.cy};
    }
    if (WayLookStale(m_wayLook, search)) {
        EnumWindows(WindowInTheWayProc, reinterpret_cast<LPARAM>(&search));
        m_windowInTheWay = search.found;
    }
    return m_windowInTheWay;
}

// Windows' events about the apps' windows (see kWindowEventRanges), watched
// by the main island while an island hides for a window in its way or shows
// only the clock (the island's own windows left out: they move as it
// animates).
void Island::UpdateWindowEvents() {
    if (!m_hwnd) {
        return;
    }
    if (RunOnMain(&Island::UpdateWindowEvents)) {
        return;
    }
    if (!AnyIslandLook([](Island& island) {
            return island.m_bar
                       ? (island.m_barHidden && g_settings.islandHideClock) ||
                             (island.BarHidesToLine() &&
                              g_settings.islandHideWhen > 0) ||
                             (g_settings.islandBarClearDesktop &&
                              island.BarClearOption())
                       : g_settings.islandAutoHide &&
                             (g_settings.islandHideWhen > 0 ||
                              g_settings.islandHideClock);
        })) {
        StopWindowEvents();
        return;
    }
    if (std::any_of(std::begin(m_windowEventHooks),
                    std::end(m_windowEventHooks),
                    [](HWINEVENTHOOK hook) { return hook != nullptr; })) {
        return;
    }
    for (size_t i = 0; i < std::size(kWindowEventRanges); i++) {
        m_windowEventHooks[i] = SetWinEventHook(
            kWindowEventRanges[i].first, kWindowEventRanges[i].second, nullptr,
            WindowEventsProc, 0, 0,
            WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
        if (!m_windowEventHooks[i]) {
            IslandLog(L"SetWinEventHook failed: %u", GetLastError());
        }
    }
    // (What was seen before it watched, looked at again.)
    g_windowEvents++;
}

void Island::StopWindowEvents() {
    for (HWINEVENTHOOK& hook : m_windowEventHooks) {
        if (hook) {
            UnhookWinEvent(hook);
            hook = nullptr;
        }
    }
}

// Like on macOS: "sex 3 out 23:59:12", with seconds when the taskbar clock
// shows them.
// "sáb 3 out 2026  20:01:50": the parts chosen in the island's settings.
void Island::UpdateClock() {
    SYSTEMTIME now;
    GetLocalTime(&now);

    std::wstring format;
    auto add = [&](PCWSTR part) {
        if (!format.empty()) {
            format += L" ";
        }
        format += part;
    };
    // The app in front's own clock, or the usual one.
    const IslandPlace* place = FindAppPlace(m_placeApp);
    const int parts =
        place && place->clock >= 0 ? place->clock : GlobalClockParts();
    // Chinese, Japanese and Korean dates go from the year to the day
    // ("2026年10月9日"), the day of the week after them; or in the order
    // chosen. (In the island's language, when one is chosen.)
    const LANGID language =
        PRIMARYLANGID(LANGIDFROMLCID(LocaleNameToLCID(DateLocale(), 0)));
    const int order = g_settings.clockDateOrder;
    const bool eastAsian = language == LANG_KOREAN ||
                           language == LANG_CHINESE ||
                           language == LANG_JAPANESE;
    const bool number = g_settings.clockMonthNumber;
    const bool marked = !number && eastAsian && (order == 0 || order == 3);
    const bool korean = marked && language == LANG_KOREAN;
    const bool yearFirst = order == 3 || (order == 0 && eastAsian);
    // Other languages: the day and month as the Windows regional format
    // writes them ("MMMM d", "d 'de' MMMM"), short ("Oct 9", "9 out"):
    // without its words, with the month's short name.
    std::wstring regional = order >= 2 ? L"MMM d" : L"d MMM";
    if (order == 0 && !eastAsian) {
        regional = MonthDayPicture(true);
    }
    // In numbers: "9/10", "10/9", "2026/10/9".
    if (number) {
        regional = !yearFirst && regional.find(L'd') < regional.find(L'M')
                       ? L"d/M"
                       : L"M/d";
    }
    PCWSTR monthDay = korean   ? L"M'\uC6D4' d'\uC77C'"
                      : marked ? L"M'\u6708'd'\u65E5'"
                               : regional.c_str();
    if (yearFirst) {
        if (parts & 8) {
            format = korean   ? L"yyyy'\uB144'"
                     : marked ? L"yyyy'\u5E74'"
                              : L"yyyy";
        }
        if (parts & 4) {
            format += (!marked || korean) && !format.empty()
                          ? (number ? L"/" : L" ")
                          : L"";
            format += monthDay;
        }
        if (parts & 2) {
            add(g_settings.clockWeekdayFull ? L"dddd" : L"ddd");
        }
    } else {
        if (parts & 2) {
            add(g_settings.clockWeekdayFull ? L"dddd" : L"ddd");
        }
        if (parts & 4) {
            add(monthDay);
        }
        if ((parts & 8) && number && (parts & 4)) {
            format += L"/yyyy";
        } else if (parts & 8) {
            add(L"yyyy");
        }
    }
    std::wstring date;
    if (!format.empty()) {
        date = DateText(now, format.c_str());
    }
    // (With 12 hours, AM or PM after the time, drawn smaller: see
    // SmallClockMarker. The time only while it's on: the date alone
    // otherwise.)
    std::wstring marker;
    std::wstring time;
    if (g_settings.islandClock) {
        time = FormatClockTime(now, parts & 1, &marker);
        if (!marker.empty()) {
            time += L" " + marker;
        }
    }
    const std::wstring before = m_clock;
    m_clock = date[0] && !time.empty() ? std::wstring(date) + L"  " + time
              : date[0]                ? std::wstring(date)
                                       : time;
    // The weekday in full (clockWeekdayFull): today's name and the
    // seven, so the clock takes the widest one's width (see Layout).
    {
        WCHAR day[64] = L"";
        if (g_settings.clockWeekdayFull && (parts & 2) && date[0] &&
            GetDateFormatEx(DateLocale(), 0, &now, L"dddd", day,
                            ARRAYSIZE(day), nullptr) > 1) {
            if (m_clockDay != day || m_clockDayNames.empty()) {
                m_clockDay = day;
                m_clockDayNames.clear();
                for (int i = 0; i < 7; i++) {
                    WCHAR name[64] = L"";
                    if (GetLocaleInfoEx(DateLocale(), LOCALE_SDAYNAME1 + i,
                                        name, ARRAYSIZE(name)) > 1) {
                        m_clockDayNames.push_back(name);
                    }
                }
            }
        } else {
            m_clockDay.clear();
            m_clockDayNames.clear();
        }
    }
    // Other parts (chosen, or the app in front's own): they fade over.
    if (m_clockParts >= 0 && parts != m_clockParts && !before.empty()) {
        m_clockBefore = before;
        m_clockSwap = 1;
        m_clockSwapVelocity = 0;
        StartAnimating();
    }
    m_clockParts = parts;
    // Upright: the time without seconds, and the day and month under it
    // (after AM or PM, with 12 hours: the pill is narrow).
    std::wstring shortMarker;
    m_clockTime = g_settings.islandClock
                      ? FormatClockTime(now, false, &shortMarker)
                      : std::wstring();
    {
        std::wstring hiddenMarker;
        m_hiddenClockText = FormatClockTime(now, false, &hiddenMarker);
        // (Not on the upright Bar: it's narrow.)
        if (!hiddenMarker.empty() && !m_vertical) {
            m_hiddenClockText += L" " + hiddenMarker;
        }
    }
    std::wstring shortDate = DateText(now, monthDay);
    m_clockDate =
        shortMarker.empty() ? shortDate : shortMarker + L" " + shortDate;
}

// The default device can change (headphones), so it's looked up each time.
winrt::com_ptr<IAudioEndpointVolume> Island::GetVolume(
    std::wstring* deviceName) {
    winrt::com_ptr<IMMDevice> device;
    winrt::com_ptr<IAudioEndpointVolume> volume;
    if (!m_devices ||
        FAILED(m_devices->GetDefaultAudioEndpoint(eRender, eMultimedia,
                                                  device.put())) ||
        FAILED(device->Activate(kIID_IAudioEndpointVolume, CLSCTX_ALL, nullptr,
                                volume.put_void()))) {
        return nullptr;
    }
    if (deviceName) {
        winrt::com_ptr<IPropertyStore> properties;
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ,
                                                properties.put()))) {
            PROPVARIANT value;
            PropVariantInit(&value);
            if (SUCCEEDED(properties->GetValue(kPKEY_Device_FriendlyName,
                                               &value)) &&
                value.vt == VT_LPWSTR && value.pwszVal) {
                *deviceName = value.pwszVal;
            }
            PropVariantClear(&value);
        }
    }
    return volume;
}

std::vector<winrt::com_ptr<IAudioEndpointVolume>> Island::GetMicrophones() {
    std::vector<winrt::com_ptr<IAudioEndpointVolume>> volumes;
    std::vector<std::wstring> ids;
    for (ERole role : {eConsole, eCommunications}) {
        winrt::com_ptr<IMMDevice> device;
        winrt::com_ptr<IAudioEndpointVolume> volume;
        LPWSTR id = nullptr;
        if (!m_devices ||
            FAILED(m_devices->GetDefaultAudioEndpoint(eCapture, role,
                                                      device.put())) ||
            FAILED(device->GetId(&id))) {
            continue;
        }
        const std::wstring deviceId = id;
        CoTaskMemFree(id);
        if (std::find(ids.begin(), ids.end(), deviceId) != ids.end() ||
            FAILED(device->Activate(kIID_IAudioEndpointVolume, CLSCTX_ALL,
                                    nullptr, volume.put_void()))) {
            continue;
        }
        ids.push_back(deviceId);
        volumes.push_back(volume);
    }
    return volumes;
}

int Island::MicrophoneMuted() {
    const auto microphones = GetMicrophones();
    BOOL muted = FALSE;
    if (microphones.empty() || FAILED(microphones[0]->GetMute(&muted))) {
        return -1;
    }
    return muted ? 1 : 0;
}

// The microphones the island muted (see ToggleMicrophone), each with the
// level it had (-1: not known, only its sound comes back): a passing state,
// not in the backup, kept as "level\tid" lines in "microphoneLevels". Read
// once; the island's thread or, once it's stopped, the unloading one.
std::vector<std::pair<std::wstring, int>> g_microphoneLevels;
bool g_microphoneLevelsRead = false;

std::vector<std::pair<std::wstring, int>>& MicrophoneLevels() {
    if (!g_microphoneLevelsRead) {
        g_microphoneLevelsRead = true;
        const std::wstring value =
            GetWholeStringValue(L"microphoneLevels", 4096);
        for (const std::wstring& text : SplitTextLines(value)) {
            if (const size_t tab = text.find(L'\t');
                tab != std::wstring::npos) {
                g_microphoneLevels.push_back(
                    {text.substr(tab + 1), _wtoi(text.c_str())});
            }
        }
    }
    return g_microphoneLevels;
}

void SaveMicrophoneLevels() {
    std::wstring value;
    for (const auto& [id, level] : g_microphoneLevels) {
        value += std::to_wstring(level) + L"\t" + id + L"\n";
    }
    SetStoredString(L"microphoneLevels", value.c_str());
}

// A microphone plugged in: its ID and its volume.
struct ActiveMicrophone {
    std::wstring id;
    winrt::com_ptr<IAudioEndpointVolume> volume;
};

// Every microphone plugged in (false when they can't be listed; the ones
// whose volume or ID can't be read are left out).
bool ActiveMicrophones(IMMDeviceEnumerator* enumerator,
                       std::vector<ActiveMicrophone>* microphones) {
    winrt::com_ptr<IMMDeviceCollection> devices;
    UINT count = 0;
    if (!enumerator ||
        FAILED(enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE,
                                              devices.put())) ||
        FAILED(devices->GetCount(&count))) {
        return false;
    }
    for (UINT i = 0; i < count; i++) {
        winrt::com_ptr<IMMDevice> device;
        winrt::com_ptr<IAudioEndpointVolume> volume;
        LPWSTR id = nullptr;
        if (FAILED(devices->Item(i, device.put())) ||
            FAILED(device->Activate(kIID_IAudioEndpointVolume, CLSCTX_ALL,
                                    nullptr, volume.put_void())) ||
            FAILED(device->GetId(&id))) {
            continue;
        }
        microphones->push_back({id, volume});
        CoTaskMemFree(id);
    }
    return true;
}

// The level kept for a microphone (see MicrophoneLevels), or the end.
std::vector<std::pair<std::wstring, int>>::iterator MicrophoneLevelOf(
    std::vector<std::pair<std::wstring, int>>& levels,
    const std::wstring& id) {
    auto it = levels.begin();
    while (it != levels.end() && it->first != id) {
        ++it;
    }
    return it;
}

// The microphones the island muted get their level back, when it's still
// at 0 (the user may have chosen another since, the island running or
// not): all of them (`all`: the island's button, the island stopping, or a
// level left at 0 by a process that ended without stopping it), or only the
// ones unmuted elsewhere meanwhile (Windows, another app, a key). Only the
// island's own button (`unmute`) unmutes them too: stopping leaves the
// user's mute as it is (a plain Windows mute from then on) and keeps the
// ones still muted listed, so that button still unmutes them later; one
// unmuted elsewhere leaves the list. Unplugged ones are kept for when they
// come back.
void RestoreMicrophoneLevels(IMMDeviceEnumerator* enumerator,
                             bool all,
                             bool unmute) {
    auto& levels = MicrophoneLevels();
    std::vector<ActiveMicrophone> microphones;
    if (levels.empty() || !ActiveMicrophones(enumerator, &microphones)) {
        return;
    }
    bool changed = false;
    for (const ActiveMicrophone& microphone : microphones) {
        IAudioEndpointVolume* volume = microphone.volume.get();
        auto it = MicrophoneLevelOf(levels, microphone.id);
        BOOL muted = FALSE;
        const bool mutedNow =
            it != levels.end() && SUCCEEDED(volume->GetMute(&muted)) && muted;
        if (it == levels.end() || (!all && mutedNow)) {
            continue;
        }
        float level = 0;
        if (it->second >= 0 &&
            SUCCEEDED(volume->GetMasterVolumeLevelScalar(&level)) &&
            level < 0.0005f) {
            volume->SetMasterVolumeLevelScalar(
                std::clamp(it->second, 0, 1000) / 1000.0f, nullptr);
        }
        if (unmute) {
            volume->SetMute(FALSE, nullptr);
        }
        if (unmute || !mutedNow) {
            levels.erase(it);
            changed = true;
        }
    }
    if (changed) {
        SaveMicrophoneLevels();
    }
}

DWORD WINAPI RestoreMicrophonesThreadProc(LPVOID) {
    const HRESULT result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    winrt::com_ptr<IMMDeviceEnumerator> enumerator;
    if (SUCCEEDED(CoCreateInstance(kCLSID_MMDeviceEnumerator, nullptr,
                                   CLSCTX_ALL, kIID_IMMDeviceEnumerator,
                                   enumerator.put_void()))) {
        RestoreMicrophoneLevels(enumerator.get(), true, false);
    }
    enumerator = nullptr;
    if (SUCCEEDED(result)) {
        CoUninitialize();
    }
    return 0;
}

// The island stopping (the mod turned off, or the island alone), or the
// process starting after one that ended without it (a crash, signing out):
// the microphones it muted get their level back and stay muted (on a thread
// with COM of its own: the caller's may have none).
void RestoreMicrophonesNow() {
    if (MicrophoneLevels().empty()) {
        return;
    }
    if (HANDLE thread = CreateThread(nullptr, 0, RestoreMicrophonesThreadProc,
                                     nullptr, 0, nullptr)) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

