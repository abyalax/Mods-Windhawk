#pragma once
// The loader thread: reads the files (and a pack's) the audio thread asked
// for, one after the other, then ends. A sound that can't be read plays the
// island's own instead.
DWORD WINAPI PetLoaderThreadProc(LPVOID) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    for (;;) {
        PetSoundRequest request;
        AcquireSRWLockExclusive(&g_petAudio.lock);
        if (g_petAudio.stop || g_petAudio.loads.empty()) {
            g_petAudio.loaderAlive = false;
            PetAudioLateEndLocked();
            ReleaseSRWLockExclusive(&g_petAudio.lock);
            break;
        }
        request = std::move(g_petAudio.loads.front());
        g_petAudio.loads.erase(g_petAudio.loads.begin());
        ReleaseSRWLockExclusive(&g_petAudio.lock);
        // (Asked again while an earlier one was read: its samples, or the
        // island's own when it couldn't be read; never read twice.)
        if (const PetPcmPtr known = PetCacheFind(request)) {
            PetHandReady(request, known);
            SetEvent(g_petAudio.kick);
            continue;
        }
        if (PetSourceUnreadable(request)) {
            request.source = kPetSourceNative;
            request.path.clear();
            AcquireSRWLockExclusive(&g_petAudio.lock);
            g_petAudio.requests.push_back(request);
            ReleaseSRWLockExclusive(&g_petAudio.lock);
            SetEvent(g_petAudio.kick);
            continue;
        }
        const std::wstring path =
            request.source == kPetSourceFile
                ? request.path
                : PetSoundPackFile(request.source - kPetSourcePack,
                                   request.sound);
        PetPcm pcm = path.empty() ? PetPcm() : PetLoadSoundFile(path);
        AcquireSRWLockExclusive(&g_petAudio.lock);
        if (pcm.empty()) {
            IslandLog(L"Her sound %s: its file couldn't be read",
                      kPetSoundInfo[request.sound].key);
            g_petAudio.unreadable.push_back(request);
            request.source = kPetSourceNative;
            request.path.clear();
            g_petAudio.requests.push_back(request);
        }
        ReleaseSRWLockExclusive(&g_petAudio.lock);
        if (!pcm.empty()) {
            const PetPcmPtr kept =
                std::make_shared<const PetPcm>(std::move(pcm));
            PetCacheAdd(request, kept);
            PetHandReady(request, kept);
        }
        SetEvent(g_petAudio.kick);
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return 0;
}

// (With the lock held.) A thread of the audio started if it isn't running;
// `queue` (what it would work on) is let go when it can't start. Made with
// the lock held, so it is always the one StopPetAudio waits for.
void StartPetThread(HANDLE& thread,
                    bool& alive,
                    LPTHREAD_START_ROUTINE proc,
                    std::vector<PetSoundRequest>& queue) {
    if (alive) {
        return;
    }
    if (thread) {
        CloseHandle(thread);
    }
    thread = CreateThread(nullptr, 0, proc, nullptr, 0, nullptr);
    alive = thread != nullptr;
    if (!alive) {
        queue.clear();
    }
}

// A request for the audio thread's hands: the cached samples, the island's
// own made now, or a job for the loader.
void PetResolveRequest(const PetSoundRequest& request,
                       std::vector<PetVoice>* voices) {
    if (request.fresh && request.source != kPetSourceNative) {
        PetCacheForget(request.source, request.sound);
    }
    if (request.source != kPetSourceNative && PetSourceUnreadable(request)) {
        PetSoundRequest own = request;
        own.source = kPetSourceNative;
        own.path.clear();
        PetResolveRequest(own, voices);
        return;
    }
    PetPcmPtr pcm = PetCacheFind(request);
    if (!pcm && request.source == kPetSourceNative) {
        pcm = std::make_shared<const PetPcm>(PetRenderSound(request.sound));
        PetCacheAdd(request, pcm);
    }
    if (pcm) {
        PetStartVoice(request, pcm, voices);
        return;
    }
    // (The thread is made with the lock held, so it is always the one
    // StopPetAudio waits for.)
    AcquireSRWLockExclusive(&g_petAudio.lock);
    g_petAudio.loads.push_back(request);
    StartPetThread(g_petAudio.loaderThread, g_petAudio.loaderAlive,
                   PetLoaderThreadProc, g_petAudio.loads);
    ReleaseSRWLockExclusive(&g_petAudio.lock);
}

// One stretch of the audio thread: opens the stream when there is something
// to play, mixes a block each time one is free, and when nothing is left
// rests; after kPetSoundIdleMs (or at the end of the island) it closes the
// stream. False when it couldn't get a stream.
bool PetAudioSession() {
    HANDLE done = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!done) {
        return false;
    }
    bool opened = true;
    HWAVEOUT out = nullptr;
    WAVEHDR headers[kPetSoundBuffers] = {};
    std::vector<int16_t> blocks[kPetSoundBuffers];
    std::vector<PetVoice> voices;
    ULONGLONG freeAt = GetTickCount64();
    for (int i = 0; i < kPetSoundBuffers; i++) {
        blocks[i].assign(kPetSoundBlock, 0);
        headers[i].lpData = (LPSTR)blocks[i].data();
        headers[i].dwBufferLength = kPetSoundBlock * sizeof(int16_t);
    }
    for (;;) {
        std::vector<PetSoundRequest> requests;
        std::vector<PetVoice> ready;
        AcquireSRWLockExclusive(&g_petAudio.lock);
        requests.swap(g_petAudio.requests);
        ready.swap(g_petAudio.ready);
        const bool stop = g_petAudio.stop;
        ReleaseSRWLockExclusive(&g_petAudio.lock);
        if (stop) {
            break;
        }
        for (const PetSoundRequest& request : requests) {
            PetResolveRequest(request, &voices);
        }
        for (PetVoice& voice : ready) {
            for (PetVoice& playing : voices) {
                if (playing.sound == voice.sound) {
                    playing.cutting = true;
                }
            }
            voices.push_back(std::move(voice));
        }
        if (!voices.empty() && !out) {
            WAVEFORMATEX format{};
            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 1;
            format.nSamplesPerSec = kPetSoundRate;
            format.wBitsPerSample = 16;
            format.nBlockAlign = 2;
            format.nAvgBytesPerSec = kPetSoundRate * 2;
            if (waveOutOpen(&out, WAVE_MAPPER, &format, (DWORD_PTR)done, 0,
                            CALLBACK_EVENT) != MMSYSERR_NOERROR) {
                // (No sound device now: not tried again for a while.)
                out = nullptr;
                AcquireSRWLockExclusive(&g_petAudio.lock);
                g_petAudio.failedAt = GetTickCount64();
                ReleaseSRWLockExclusive(&g_petAudio.lock);
                opened = false;
                break;
            }
            for (WAVEHDR& header : headers) {
                waveOutPrepareHeader(out, &header, sizeof(header));
            }
        }
        bool playing = false;
        bool refused = false;
        const ULONGLONG now = GetTickCount64();
        for (WAVEHDR& header : headers) {
            if (header.dwFlags & WHDR_INQUEUE) {
                playing = true;
                continue;
            }
            freeAt = now;
            if (out && !voices.empty()) {
                PetMixBlock(&voices, (int16_t*)header.lpData);
                if (waveOutWrite(out, &header, sizeof(header)) !=
                    MMSYSERR_NOERROR) {
                    refused = true;
                    break;
                }
                playing = true;
            }
        }
        // (The device went away under the open stream, like an unplugged
        // headset: closed below, and not tried again for a while, as when
        // it can't open.)
        if (refused) {
            AcquireSRWLockExclusive(&g_petAudio.lock);
            g_petAudio.failedAt = GetTickCount64();
            ReleaseSRWLockExclusive(&g_petAudio.lock);
            opened = false;
            break;
        }
        // (A device that stopped taking blocks, unplugged or changed: the
        // stream is told to give them back, so the thread can go on, or rest.)
        if (out && playing && now - freeAt > kPetSoundStallMs) {
            waveOutReset(out);
            freeAt = now;
        }
        const HANDLE waits[2] = {done, g_petAudio.kick};
        if (playing || !voices.empty()) {
            WaitForMultipleObjects(2, waits, FALSE, 100);
            continue;
        }
        if (WaitForMultipleObjects(2, waits, FALSE, kPetSoundIdleMs) !=
            WAIT_TIMEOUT) {
            continue;
        }
        AcquireSRWLockShared(&g_petAudio.lock);
        const bool busy = !g_petAudio.requests.empty() ||
                          !g_petAudio.ready.empty() || g_petAudio.stop;
        ReleaseSRWLockShared(&g_petAudio.lock);
        if (!busy) {
            break;
        }
    }
    if (out) {
        waveOutReset(out);
        for (WAVEHDR& header : headers) {
            waveOutUnprepareHeader(out, &header, sizeof(header));
        }
        waveOutClose(out);
    }
    CloseHandle(done);
    return opened;
}

// The audio thread: stretches of PetAudioSession, one more when a sound came
// while the last was closing; then it forgets the samples (nothing is kept
// while she is quiet) and ends, so the next sound starts a new one.
DWORD WINAPI PetAudioThreadProc(LPVOID) {
    for (;;) {
        const bool opened = PetAudioSession();
        AcquireSRWLockExclusive(&g_petAudio.lock);
        if (opened && !g_petAudio.stop &&
            (!g_petAudio.requests.empty() || !g_petAudio.ready.empty())) {
            ReleaseSRWLockExclusive(&g_petAudio.lock);
            continue;
        }
        g_petAudio.audioAlive = false;
        g_petAudio.cache.clear();
        g_petAudio.cacheBytes = 0;
        g_petAudio.requests.clear();
        g_petAudio.ready.clear();
        PetAudioLateEndLocked();
        ReleaseSRWLockExclusive(&g_petAudio.lock);
        return 0;
    }
}

// A request handed to the audio thread (started if it isn't running, with
// the lock held, so it is always the one StopPetAudio waits for).
void PetQueueSound(const PetSoundRequest& request, bool again) {
    const ULONGLONG now = GetTickCount64();
    if (!again && now - g_petSoundAt[request.sound] < kPetSoundAgainMs) {
        return;
    }
    g_petSoundAt[request.sound] = now;
    AcquireSRWLockExclusive(&g_petAudio.lock);
    if (!g_petAudio.kick) {
        g_petAudio.kick = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    }
    const bool asked = g_petAudio.kick && !g_petAudio.stop &&
                       !(g_petAudio.failedAt &&
                         now - g_petAudio.failedAt < kPetSoundRetryMs);
    if (asked) {
        g_petAudio.requests.push_back(request);
        StartPetThread(g_petAudio.audioThread, g_petAudio.audioAlive,
                       PetAudioThreadProc, g_petAudio.requests);
    }
    const HANDLE kick = g_petAudio.kick;
    ReleaseSRWLockExclusive(&g_petAudio.lock);
    if (asked && kick) {
        SetEvent(kick);
    }
}

// What the request for an event is under the list's choice for it.
PetSoundRequest PetRequestFor(int sound, const PetSoundSlot& slot, int volume) {
    PetSoundRequest request;
    request.sound = sound;
    request.source = slot.source;
    request.path = slot.path;
    request.gain = PetSoundGain(volume);
    // (The catch is a little higher or lower each time.)
    if (sound == (int)PetSound::GameCatch &&
        slot.source == kPetSourceNative) {
        request.rate = 1.0f + 0.1f * (float)(GetTickCount() % 5);
    }
    return request;
}

PetSoundOutcome PetPlaySound(PetSound sound) {
    const int index = (int)sound;
    if (index < 0 || index >= kPetSounds) {
        return PetSoundOutcome::None;
    }
    if (GetCurrentThreadId() == g_islandThreadId) {
        PetSoundRefresh();
    }
    if (!g_petSoundsOn.load(std::memory_order_relaxed)) {
        return PetSoundOutcome::Off;
    }
    PetSoundSlot slot;
    int volume;
    PetSoundChoiceOf(index, &slot, &volume);
    if (!slot.on) {
        return PetSoundOutcome::EventOff;
    }
    const PetSoundHush hush = PetSoundHushNow();
    if (!PetSoundAllowed(true, slot.on, hush.fullScreen, hush.quiet)) {
        return hush.fullScreen ? PetSoundOutcome::FullScreen
                               : PetSoundOutcome::Quiet;
    }
    PetQueueSound(PetRequestFor(index, slot, volume), false);
    return PetSoundOutcome::Played;
}

void PetPreviewSound(PetSound sound) {
    const int index = (int)sound;
    if (index < 0 || index >= kPetSounds) {
        return;
    }
    PetSoundRefresh();
    PetSoundSlot slot;
    int volume;
    PetSoundChoiceOf(index, &slot, &volume);
    PetSoundRequest request = PetRequestFor(index, slot, volume);
    request.fresh = true;
    PetQueueSound(request, true);
}

// How long the island waits for each of the pet's sound threads to end
// (see StopPetAudio).
constexpr DWORD kPetAudioStopMs = 3000;

// The island ending (and a new version): the threads stopped and waited
// for, everything let go.
void StopPetAudio() {
    AcquireSRWLockExclusive(&g_petAudio.lock);
    g_petAudio.stop = true;
    const HANDLE kick = g_petAudio.kick;
    ReleaseSRWLockExclusive(&g_petAudio.lock);
    if (kick) {
        SetEvent(kick);
    }
    bool running = false;
    for (HANDLE* thread : {&g_petAudio.audioThread, &g_petAudio.loaderThread}) {
        if (*thread) {
            if (WaitForSingleObject(*thread, kPetAudioStopMs) !=
                WAIT_OBJECT_0) {
                running = true;
                continue;
            }
            CloseHandle(*thread);
            *thread = nullptr;
        }
    }
    // (One stuck in a slow read or a driver: left to end by itself, with
    // `stop` set, and with everything it uses; no sound plays meanwhile, and
    // the last one to end lets them play again.)
    if (running) {
        IslandLog(L"A sound thread of the pet didn't end in time: left to end");
        AcquireSRWLockExclusive(&g_petAudio.lock);
        g_petAudio.abandoned = true;
        PetAudioLateEndLocked();
        ReleaseSRWLockExclusive(&g_petAudio.lock);
        g_petSoundsOn = false;
        return;
    }
    AcquireSRWLockExclusive(&g_petAudio.lock);
    PetAudioForgetLocked();
    g_petAudio.audioAlive = g_petAudio.loaderAlive = false;
    ReleaseSRWLockExclusive(&g_petAudio.lock);
    if (g_petAudio.kick) {
        CloseHandle(g_petAudio.kick);
        g_petAudio.kick = nullptr;
    }
    StopPetMedia();
    g_petSoundsOn = false;
}

// Rings going out from it (beats, needs, notifications; `water` blue),
// sparks flying out, hearts rising, puffs (steam when angry, smoke when
// frustrated), the reactions' pictures beside her, and the color waves
// going through the pill from her (islandPetGlow).
struct PetRing {
    double at;
    double life;
    float width;
    bool need;
    bool water;
};
struct PetSpark {
    double at;
    double life;
    float angle;
    float speed;
};
struct PetHeart {
    double at;
    double life;
    float x;
};
struct PetPuff {
    double at;
    double life;
    float x;
    bool steam;
};
struct PetPropShown {
    PetProp kind;
    double at;
    double life;
};
// A wave lasts this long; at most this many at once.
constexpr double kPetWaveSeconds = 0.7;
constexpr size_t kPetWavesMost = 5;
struct PetWave {
    double at;
    float strength;
};

// One pet drawn: its springs, blink, acts, dance move, rings, sparks,
// hearts, puffs, pictures and waves, the event and the feeling playing,
// and the petting.
// Asking to play (bored, see PetAnim::Plead): this long, two little hops
// in it; after a minute of it, at most this often for all the islands (see
// Island::StepPets).
constexpr double kPetPleadSeconds = 1.6;
constexpr double kPetPleadAfter = 60;
constexpr double kPetPleadGap = 30 * 60;
double g_petPleadAt = -kPetPleadGap;

struct PetAnim {
    PetLookParams look = kPetLooks[0];
    PetLookParams target = kPetLooks[0];
    // The eyes (and, slower, the body) toward where they look (-1 to 1).
    float lookX = 0;
    float lookY = 0;
    float eyeX = 0;
    float eyeY = 0;
    float eyeVX = 0;
    float eyeVY = 0;
    // Toothless' pet only: where the dragon's eyes look when they follow the
    // mouse as the plain eyes do (the pupils, in the eyes' units, see
    // Island::StepToothlessPetEyes), and how much of her own look they
    // replace (0 none, 1 all of it; see ToothlessPetEyes).
    double gazeX[2]{};
    double gazeY[2]{};
    float gazeWeight = 0;
    float bodyX = 0;
    float bodyY = 0;
    float bodyVX = 0;
    float bodyVY = 0;
    // The next blink, the one going (-1 none) and how open it leaves them.
    double blinkAt = 0;
    double blinkStart = -1;
    bool blinkTwice = false;
    float blink = 1;
    // The act going (a PetAct, kPetActNone none).
    int act = kPetActNone;
    double actAt = 0;
    double actStart = 0;
    // The dance: its move (-1 none), its size and turn, and the beat.
    int move = -1;
    float amp = 1;
    int turn = 1;
    long long beatIndex = 0;
    double beatPhase = 0;
    bool beatSeen = false;
    PetBeat beat;
    std::vector<PetRing> rings;
    std::vector<PetSpark> sparks;
    std::vector<PetHeart> hearts;
    std::vector<PetPuff> puffs;
    std::vector<PetPropShown> props;
    std::vector<PetWave> waves;
    // The event playing (a PetEvent, -1 none).
    int event = -1;
    double eventAt = 0;
    double eventLife = 0;
    // The feeling shown (a PetEmotion, -1 none), and one coming next (a
    // smile after a notification's surprise); its sneeze done, its next
    // puff.
    int emotion = -1;
    double emotionAt = 0;
    double emotionLife = 0;
    int nextEmotion = -1;
    double nextEmotionAt = 0;
    bool sneezed = false;
    double puffAt = 0;
    // A hungry pet's light flickering, a lonely one's tear, the petting.
    float flick = 1;
    double dipLeft = 0;
    double tearAt = -10;
    float stroke = 0;
    double needRingAt = 0;
    // Asking to play (see Plead): when it began.
    double pleadAt = -10;
    // A need's ring, hunger's flicker and the lonely tear only while it
    // asks (its bubble shown; always in her panel): they would keep the
    // island drawing for hours. Resting: a long sleep or Do not disturb,
    // drawn still, without the z.
    bool asking = true;
    bool resting = false;
    // Her color waves through the pill wanted (islandPetGlow, the pill's
    // pet only), and a sound she makes by herself (a yawn, a sneeze) for
    // the island to play (PetSound::Count none).
    bool glowWaves = false;
    PetSound voice = PetSound::Count;
    // As last stepped.
    PetMood mood = PetMood::Idle;
    bool dance = false;
    int level = 0;
    uint32_t random = 0x9E3779B9;

    void Step(double now,
              double dt,
              PetMood mood,
              float lookX,
              float lookY,
              bool dance,
              int personality,
              int animationLevel);
    void Trigger(double now, PetEvent event);
    // A feeling over the mood for `life` seconds (0: its own, see
    // kPetEmotionLife).
    void Emote(double now, PetEmotion emotion, double life = 0);
    void Prolong(double now, double atLeast);
    bool EmotionOn(double now, PetEmotion emotion) const {
        return this->emotion == (int)emotion && EmotionPlaying(now);
    }
    bool EmotionPlaying(double now) const {
        return emotion >= 0 && now - emotionAt < emotionLife;
    }
    void React(double now, PetReaction reaction);
    void Pet(double dt);
    // Bored: two little hops and a pleading look.
    void Plead(double now);
    bool Moving(double now) const;
    bool EventOn(double now) const {
        return event >= 0 && now - eventAt < eventLife;
    }
    void Burst(double now, int count, double life, float spread);
    // Something moved her: a color wave through the pill as strong as
    // `amount` (from a blink, 0.12, to a notification, 1).
    void Kick(double now, float amount);
};

// A damped spring (stiffness `k`, damping `d`): a little lag and a soft
// overshoot, in small steps so a late frame doesn't throw it.
void PetSpring(float& value, float& velocity, float target, float k, float d,
               double dt) {
    const int steps = std::clamp((int)std::ceil(dt * 120), 1, 30);
    const float h = (float)(dt / steps);
    for (int i = 0; i < steps; i++) {
        velocity += (k * (target - value) - d * velocity) * h;
        value += velocity * h;
    }
}

void PetAnim::Step(double now,
                   double dt,
                   PetMood mood,
                   float lookX,
                   float lookY,
                   bool dance,
                   int personality,
                   int animationLevel) {
    dt = std::clamp(dt, 0.0, 0.25);
    const bool still = animationLevel >= 2;
    const bool full = animationLevel == 0;
    this->mood = mood;
    this->dance = dance;
    level = animationLevel;
    if (nextEmotion >= 0 && now >= nextEmotionAt) {
        const int next = nextEmotion;
        nextEmotion = -1;
        Emote(now, (PetEmotion)next);
    }
    const bool feeling = EmotionPlaying(now);
    if (!feeling) {
        emotion = -1;
    }
    // The mood's look, a feeling's over it; a feeling blends in faster.
    target = kPetLooks[(int)mood];
    if (feeling) {
        PetEmotionLook(target, (PetEmotion)emotion);
    }
    // Asking to play: big eyes, the brows up in the middle.
    const bool pleading = now - pleadAt < kPetPleadSeconds;
    if (pleading) {
        target.wide = 0.5f;
        target.open = 1.12f;
        target.slant = -0.45f;
        target.lid = 0;
    }
    const float rate =
        1 - (float)std::exp(-dt * (still ? 30 : feeling ? 11 : 7));
    PetBlend(look, target, rate);
    // Where the eyes go: the mouse, or the mood's own way.
    if (mood == PetMood::Lonely || mood == PetMood::Moping) {
        lookX *= 0.4f;
        lookY = 0.55f;
    } else if (mood == PetMood::Focus) {
        lookX *= 0.25f;
        lookY = 0.35f;
    } else if (mood == PetMood::Sleep) {
        lookX = 0;
        lookY = 0.2f;
    }
    if (act == kPetLook) {
        lookX = std::sin((now - actStart) * 2.4) > 0 ? 0.95f : -0.95f;
        lookY = -0.25f;
    } else if (act == kPetSky) {
        lookX = 0.1f;
        lookY = -1;
    }
    if (feeling && emotion == (int)PetEmotion::Sad) {
        lookY = 0.7f;
    }
    // (Asking: up at you.)
    if (pleading) {
        lookX = 0;
        lookY = -0.5f;
    }
    this->lookX = lookX;
    this->lookY = lookY;
    if (still) {
        eyeX = bodyX = lookX;
        eyeY = bodyY = lookY;
        eyeVX = eyeVY = bodyVX = bodyVY = 0;
    } else {
        PetSpring(eyeX, eyeVX, lookX, 95, 13, dt);
        PetSpring(eyeY, eyeVY, lookY, 95, 13, dt);
        PetSpring(bodyX, bodyVX, lookX, 26, 8.5f, dt);
        PetSpring(bodyY, bodyVY, lookY, 26, 8.5f, dt);
    }
    // Blinks: fast shut, slower open, now and then twice.
    if (blinkAt <= 0) {
        blinkAt = now + PetBlinkDelay(PetRandom(random));
    }
    if (still) {
        blinkStart = -1;
    } else if (blinkStart < 0 && now >= blinkAt && mood != PetMood::Sleep) {
        // (No wave through the pill: it would keep the island drawing
        // after every blink.)
        blinkStart = now;
    }
    blink = 1;
    if (blinkStart >= 0) {
        const double since = now - blinkStart;
        blink = (float)PetBlinkOpen(since);
        if (since >= kPetBlinkSeconds) {
            blinkStart = -1;
            if (!blinkTwice && PetRandom(random) < 0.18) {
                blinkTwice = true;
                blinkAt = now + 0.12;
            } else {
                blinkTwice = false;
                blinkAt = now + PetBlinkDelay(PetRandom(random));
            }
        }
    }
    // Something by itself now and then, while idle and not feeling
    // anything (its personality: calm, normal or lively says how often);
    // a yawn and a sneeze with their sounds.
    const double fewest = personality == 0 ? 8 : personality == 2 ? 2 : 4.5;
    const double most = personality == 0 ? 13 : personality == 2 ? 3.6 : 8;
    // Bored or moping: only looking around, yawning (without its sound: it
    // would go on for hours) and stretching, half as often.
    const bool bored = mood == PetMood::Bored || mood == PetMood::Moping;
    const double slower = bored ? 2 : 1;
    if ((mood == PetMood::Idle || bored) && full) {
        if (actAt <= 0) {
            actAt = now + (fewest + PetRandom(random) * (most - fewest)) *
                              slower;
        }
        if (act == kPetActNone && !feeling && !pleading && now >= actAt) {
            act = bored ? PetBoredAct(PetRandom(random))
                        : PetNextAct(PetRandom(random));
            actStart = now;
            Kick(now, 0.35f);
            if (act == kPetYawn) {
                Emote(now, PetEmotion::Yawn);
                if (!bored) {
                    voice = PetSound::Yawn;
                }
            } else if (act == kPetSneeze) {
                Emote(now, PetEmotion::Sneeze);
                voice = PetSound::Sneeze;
            } else if (act == kPetWonder) {
                Emote(now, PetEmotion::Curious);
            } else if (act == kPetSparkle) {
                Burst(now + 0.1, 9, 1.1, 0.7f);
            }
        }
        if (act != kPetActNone && now - actStart > PetActSeconds(act)) {
            act = kPetActNone;
            actAt = now + (fewest + PetRandom(random) * (most - fewest)) *
                              slower;
        }
    } else {
        act = kPetActNone;
        actAt = now + fewest;
    }
    // The dance: a new move each bar (4 beats), its own size; one soft ring
    // every 8 beats, nothing flashing on each beat.
    beat.Settle(now);
    const double position = beat.Position(now);
    const long long index = (long long)std::floor(position);
    beatPhase = position - (double)index;
    const bool newBeat = !beatSeen || index != beatIndex;
    beatIndex = index;
    beatSeen = true;
    if (mood == PetMood::Music && dance && full && newBeat &&
        (index % 4 == 0 || move < 0)) {
        move = PetNextMove(move, PetRandom(random), PetRandom(random));
        amp = 0.8f + 0.55f * (float)PetRandom(random);
        turn = PetRandom(random) < 0.5 ? 1 : -1;
        if (index % 8 == 0) {
            rings.push_back({now, 1.2, 0.9f, false, false});
        }
        Kick(now, 0.3f);
    }
    if (mood != PetMood::Music) {
        move = -1;
    }
    // A need: a soft ring now and then, hunger flickering like a weak bulb,
    // a lonely tear (a sad one's too).
    const bool needy = mood == PetMood::Hungry || mood == PetMood::Thirsty ||
                       mood == PetMood::Lonely;
    if (needy && full && asking) {
        if (now >= needRingAt) {
            rings.push_back({now, 1.6, 0.8f, true, false});
            needRingAt = now + 3.6;
        }
    } else {
        needRingAt = 0;
    }
    if (mood == PetMood::Hungry && full && asking) {
        if (dipLeft <= 0 && PetRandom(random) < dt * 1.3) {
            dipLeft = 0.05 + PetRandom(random) * 0.12;
        }
        dipLeft -= dt;
        flick = dipLeft > 0 ? 0.35f
                            : 0.85f + 0.15f * (float)(std::sin(now * 17) *
                                                      std::sin(now * 5.3));
    } else {
        dipLeft = 0;
        flick += (1 - flick) * rate;
    }
    if (((mood == PetMood::Lonely && asking) ||
         (feeling && emotion == (int)PetEmotion::Sad)) &&
        full && now - tearAt > 6) {
        tearAt = now;
    }
    // A feeling's particles: steam puffs when angry, smoke when frustrated,
    // the sneeze's sparks.
    if (feeling && full) {
        if (emotion == (int)PetEmotion::Angry ||
            emotion == (int)PetEmotion::Frustrated) {
            const bool angry = emotion == (int)PetEmotion::Angry;
            if (now >= puffAt) {
                puffs.push_back({now, angry ? 0.8 : 1.0,
                                 (float)(PetRandom(random) - 0.5) *
                                     (angry ? 0.8f : 0.6f),
                                 angry});
                puffAt = now + (angry ? 0.5 : 0.6);
            }
        } else if (emotion == (int)PetEmotion::Sneeze && !sneezed &&
                   now - emotionAt >= 0.45) {
            sneezed = true;
            for (int i = 0; i < 7; i++) {
                const float side = PetRandom(random) < 0.5 ? 0 : kPi;
                sparks.push_back(
                    {now, 0.6, (float)(PetRandom(random) - 0.5) * 0.9f + side,
                     1.8f});
            }
        }
    }
    // Petted: now and then a heart.
    if (stroke > 0.4f && full && PetRandom(random) < dt * 2.2) {
        hearts.push_back({now, 1.3, (float)(PetRandom(random) - 0.5) * 1.4f});
    }
    std::erase_if(rings, [&](const PetRing& ring) {
        return now - ring.at >= ring.life;
    });
    std::erase_if(sparks, [&](const PetSpark& spark) {
        return now - spark.at >= spark.life;
    });
    std::erase_if(hearts, [&](const PetHeart& heart) {
        return now - heart.at >= heart.life;
    });
    std::erase_if(puffs, [&](const PetPuff& puff) {
        return now - puff.at >= puff.life;
    });
    std::erase_if(props, [&](const PetPropShown& prop) {
        return now - prop.at >= prop.life;
    });
    std::erase_if(waves, [&](const PetWave& wave) {
        return now - wave.at >= kPetWaveSeconds;
    });
    if (event >= 0 && now - eventAt >= eventLife) {
        event = -1;
    }
    stroke = std::max(0.0f, stroke - (float)dt * 0.8f);
}

void PetAnim::Burst(double now, int count, double life, float spread) {
    for (int i = 0; i < count; i++) {
        sparks.push_back(
            {now, life * (0.8 + PetRandom(random) * 0.4),
             (float)(i * 2 * kPi / count + PetRandom(random) * 0.4),
             (float)(1.2 + PetRandom(random) * 0.8) * spread});
    }
}

// A color wave through the pill (only with islandPetGlow and some
// animation; a beat's small kick makes none).
void PetAnim::Kick(double now, float amount) {
    if (!glowWaves || level >= 2 || amount < 0.12f) {
        return;
    }
    if (waves.size() >= kPetWavesMost) {
        waves.erase(waves.begin());
    }
    waves.push_back({now, std::min(amount, 1.0f)});
}

// The feeling on her lasting at least `atLeast` seconds more (not started
// again), with a little shake.
void PetAnim::Prolong(double now, double atLeast) {
    if (emotion < 0) {
        return;
    }
    emotionLife = std::max(emotionLife, now - emotionAt + atLeast);
    Kick(now, 0.25f);
}

void PetAnim::Emote(double now, PetEmotion emotion, double life) {
    this->emotion = (int)emotion;
    emotionAt = now;
    emotionLife = life > 0 ? life : kPetEmotionLife[(int)emotion];
    sneezed = false;
    puffAt = now;
    Kick(now, 0.5f);
}

// The PC did something (see Island::PetReact): its feeling, its picture
// beside her, a strong wave through the pill, sparks when proud.
void PetAnim::React(double now, PetReaction reaction) {
    const PetReactionLook& info = kPetReactionLooks[(int)reaction];
    Emote(now, info.emotion);
    props.push_back({info.prop, now, info.life});
    Kick(now, 0.8f);
    if (info.emotion == PetEmotion::Proud && level == 0) {
        Burst(now + 0.1, 8, 1, 1);
    }
}

// Something happens: notified (squash, a spring jump, wide eyes, then a
// smile and sparks), fed or given water (then a smile), loved (hearts and
// bliss), woken, made happy. (Without the full animations: the pose and
// the feeling only, no particles.)
void PetAnim::Trigger(double now, PetEvent kind) {
    static constexpr double kLife[] = {1.7, 1.3, 1.3, 1.6, 0.6, 1.2};
    event = (int)kind;
    eventAt = now;
    eventLife = kLife[(int)kind];
    Kick(now, kind == PetEvent::Notify ? 1.0f : 0.6f);
    // (Still poses: the smile at once, nothing waiting.)
    const bool wait = level < 2;
    switch (kind) {
        case PetEvent::Notify:
            if (wait) {
                Emote(now, PetEmotion::Startled, 0.45);
            }
            [[fallthrough]];
        case PetEvent::Eat:
        case PetEvent::Drink:
            if (wait) {
                nextEmotion = (int)PetEmotion::Smile;
                nextEmotionAt = now + (kind == PetEvent::Notify ? 0.45 : 0.4);
            } else {
                Emote(now, PetEmotion::Smile);
            }
            break;
        case PetEvent::Love:
            Emote(now, PetEmotion::Bliss);
            break;
        case PetEvent::Happy:
            Emote(now, PetEmotion::Smile, 1.2);
            break;
        default:
            break;
    }
    if (level != 0) {
        return;
    }
    switch (kind) {
        case PetEvent::Notify:
            rings.push_back({now + 0.15, 1.1, 1.5f, false, false});
            Burst(now + 0.2, 7, 0.9, 1);
            break;
        case PetEvent::Eat:
            Burst(now + 0.35, 6, 0.7, 0.8f);
            break;
        case PetEvent::Drink:
            rings.push_back({now + 0.3, 1, 1.2f, false, true});
            break;
        case PetEvent::Love:
            for (int i = 0; i < 4; i++) {
                hearts.push_back({now + i * 0.18, 1.4,
                                  (float)(PetRandom(random) - 0.5) * 1.4f});
            }
            break;
        case PetEvent::Happy:
            Burst(now + 0.1, 5, 0.8, 0.9f);
            break;
        default:
            break;
    }
}

// Petted (the mouse moving over it): happy eyes and a small wiggle that
// fade once it stops.
void PetAnim::Pet(double dt) {
    stroke = std::min(1.2f, stroke + (float)std::clamp(dt, 0.0, 0.25) * 1.6f);
}

// Asking to play (bored, see Island::StepPets): the hops and the look (see
// Step, DrawPetFaisca), with a soft wave through the pill.
void PetAnim::Plead(double now) {
    pleadAt = now;
    Kick(now, 0.4f);
}

// While it needs frames: the springs settling, a blink, an act, an event, a
// feeling (or one coming), the petting, its rings, sparks, hearts, puffs,
// pictures and waves, a tear, the look blending. (The moods that move all
// the time, hunger's flicker among them, are paced by the island instead,
// see PetMoodMoves.)
bool PetAnim::Moving(double now) const {
    if (EventOn(now) || EmotionPlaying(now) || nextEmotion >= 0 || act ||
        now - pleadAt < kPetPleadSeconds ||
        blinkStart >= 0 || stroke > 0 || !rings.empty() || !sparks.empty() ||
        !hearts.empty() || !puffs.empty() || !props.empty() ||
        !waves.empty() || (level == 0 && now - tearAt < 1.6)) {
        return true;
    }
    constexpr float kNear = 0.003f;
    return std::fabs(eyeX - lookX) > kNear || std::fabs(eyeY - lookY) > kNear ||
           std::fabs(bodyX - lookX) > kNear ||
           std::fabs(bodyY - lookY) > kNear || std::fabs(eyeVX) > kNear ||
           std::fabs(eyeVY) > kNear || std::fabs(bodyVX) > kNear ||
           std::fabs(bodyVY) > kNear || !PetLookNear(look, target) ||
           (!(mood == PetMood::Hungry && asking) &&
            std::fabs(flick - 1) > kNear);
}

// Her reaction's sound (the volume's: none, Windows shows it already;
// PetSound::Count is none).
PetSound PetReactionSound(PetReaction reaction) {
    static constexpr PetSound kSounds[kPetReactions] = {
        PetSound::FileCopy, PetSound::FileMove,     PetSound::Download,
        PetSound::Screenshot, PetSound::Count,      PetSound::Usb,
        PetSound::Charger,  PetSound::WifiDown,     PetSound::WifiUp,
        PetSound::Song,     PetSound::PomodoroDone, PetSound::Reminder};
    return kSounds[(int)reaction];
}

// The moods that move all the time: the dance, working hard (the full
// animations) and hunger's flicker. The island draws them at most every
// kPetFrameMs.
bool PetMoodMoves(PetMood mood, bool dance, int animationLevel) {
    if (animationLevel >= 2) {
        return false;
    }
    switch (mood) {
        case PetMood::Music:
            return dance;
        case PetMood::Cpu:
        case PetMood::Ram:
        case PetMood::Gpu:
        case PetMood::Hungry:
            return animationLevel == 0;
        default:
            return false;
    }
}

// How it's drawn (the color, the color following the mood, the glow and
// hops allowed past the pill, the animation level) and how much it's seen.
struct PetStyle {
    D2D1_COLOR_F color;
    bool moodColor;
    bool leak;
    int animationLevel;
    float opacity = 1;
};

// Its colors (islandPetColor): cyan, blue, violet, pink, coral, amber,
// green and white, then Windows' accent and an own color
// (islandPetOwnColor).
constexpr int kPetColorPresets[] = {0x3FD0C9, 0x5AA9FF, 0xA98BFF, 0xFF7EB6,
                                    0xFF8A5C, 0xFFC24B, 0x5FE08A, 0xEEF3F5};
constexpr int kPetColorAccent = 8;
constexpr int kPetColorOwn = 9;
constexpr int kPetColorChoices = 10;
int PetColorRgb(int choice, int own, int accent) {
    if (choice == kPetColorAccent) {
        return accent & 0xFFFFFF;
    }
    if (choice == kPetColorOwn) {
        return own & 0xFFFFFF;
    }
    return kPetColorPresets[std::clamp(choice, 0, kPetColorAccent - 1)];
}

int WindowsAccentColor();
// The color of the profile in use (its island's).
D2D1_COLOR_F PetColor() {
    const int rgb =
        PetColorRgb(g_settings.islandPetColor, g_settings.islandPetOwnColor,
                    WindowsAccentColor());
    return {((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f,
            (rgb & 255) / 255.0f, 1};
}

// The same for Toothless' pet (islandToothlessPetColor,
// islandToothlessPetOwnColor): its own color, picked on its own tab, not
// hers.
D2D1_COLOR_F ToothlessPetColor() {
    const int rgb = PetColorRgb(g_settings.islandToothlessPetColor,
                                g_settings.islandToothlessPetOwnColor,
                                WindowsAccentColor());
    return {((rgb >> 16) & 255) / 255.0f, ((rgb >> 8) & 255) / 255.0f,
            (rgb & 255) / 255.0f, 1};
}

// The name shown: the one chosen without the spaces around it, at most
// kPetNameMax characters (a surrogate pair kept whole), else `fallback`.
std::wstring PetNameOf(std::wstring_view chosen, PCWSTR fallback = L"Faísca") {
    const size_t first = chosen.find_first_not_of(L" \t");
    if (first == std::wstring_view::npos) {
        return fallback;
    }
    const size_t last = chosen.find_last_not_of(L" \t");
    std::wstring name(chosen.substr(first, last - first + 1));
    if (name.size() > kPetNameMax) {
        size_t cut = kPetNameMax;
        if (IS_HIGH_SURROGATE(name[cut - 1])) {
            cut--;
        }
        name.resize(cut);
    }
    return name;
}

// The name of the profile in use (islandPetName).
std::wstring PetName() {
    return PetNameOf(g_settings.islandPetName);
}

// The same for Toothless' pet (islandToothlessPetName), "Toothless" when
// none is chosen.
std::wstring ToothlessPetName() {
    return PetNameOf(g_settings.islandToothlessPetName, L"Toothless");
}

// A color mixed a share `t` toward another, or toward its gray.
D2D1_COLOR_F PetMix(D2D1_COLOR_F a, D2D1_COLOR_F b, float t) {
    return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
            a.b + (b.b - a.b) * t, a.a};
}
D2D1_COLOR_F PetGray(D2D1_COLOR_F a, float t) {
    const float gray = a.r * 0.3f + a.g * 0.59f + a.b * 0.11f;
    return PetMix(a, {gray, gray, gray, a.a}, t);
}
D2D1_COLOR_F PetAlpha(D2D1_COLOR_F color, float alpha) {
    color.a = std::clamp(alpha, 0.0f, 1.0f);
    return color;
}

// A path of the pet's drawing, made by `draw` (null if it couldn't be).
template <typename Draw>
winrt::com_ptr<ID2D1PathGeometry> PetPath(ID2D1RenderTarget* target,
                                          Draw draw) {
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    winrt::com_ptr<ID2D1PathGeometry> path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(path.put())) ||
        FAILED(path->Open(sink.put()))) {
        return nullptr;
    }
    draw(sink.get());
    return SUCCEEDED(sink->Close()) ? path : nullptr;
}

// A radial brush from the middle out: `stops` (offset, color) over
// `radius`, its light from `origin` (relative to the middle).
winrt::com_ptr<ID2D1RadialGradientBrush> PetGlowBrush(
    ID2D1RenderTarget* target,
    const D2D1_GRADIENT_STOP* stops,
    UINT32 count,
    float radius,
    D2D1_POINT_2F origin) {
    winrt::com_ptr<ID2D1GradientStopCollection> collection;
    winrt::com_ptr<ID2D1RadialGradientBrush> brush;
    if (SUCCEEDED(target->CreateGradientStopCollection(stops, count,
                                                       collection.put()))) {
        target->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties({0, 0}, origin, radius,
                                                radius),
            collection.get(), brush.put());
    }
    return brush;
}

// An arc of a circle of radius 1 around the middle, from angle `from` to
// `to` (radians, clockwise on the screen, less than half a turn), open:
// drawn at any size and turn under a transform.
winrt::com_ptr<ID2D1PathGeometry> PetUnitArc(ID2D1RenderTarget* target,
                                             float from,
                                             float to) {
    return PetPath(target, [&](ID2D1GeometrySink* sink) {
        sink->BeginFigure({std::cos(from), std::sin(from)},
                          D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddArc({{std::cos(to), std::sin(to)},
                      {1, 1},
                      0,
                      D2D1_SWEEP_DIRECTION_CLOCKWISE,
                      D2D1_ARC_SIZE_SMALL});
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    });
}

