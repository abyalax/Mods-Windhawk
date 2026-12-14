#pragma once
// The room: four all-pass filters to spread what goes in, then eight delay
// lines of different lengths, mixed by a Hadamard matrix and damped, so what
// is heard is a smooth, soft tail and not an echo.
void PetRoomProcess(const std::vector<float>& input,
                    std::vector<float>* wet) {
    static constexpr int kSpread[4] = {113, 163, 211, 263};
    static constexpr int kLines[8] = {1031, 1327, 1523, 1871,
                                      2063, 2399, 2707, 3011};
    std::array<std::vector<float>, 4> spread;
    std::array<size_t, 4> spreadAt{};
    std::array<std::vector<float>, 8> lines;
    std::array<size_t, 8> lineAt{};
    std::array<float, 8> lineGain;
    std::array<float, 8> damped{};
    for (int i = 0; i < 4; i++) {
        spread[i].assign(kSpread[i], 0.0f);
    }
    for (int i = 0; i < 8; i++) {
        lines[i].assign(kLines[i], 0.0f);
        lineGain[i] = (float)std::pow(
            10.0, -3.0 * kLines[i] / (kPetRoomSeconds * kPetSoundRate));
    }
    wet->assign(input.size(), 0.0f);
    for (size_t n = 0; n < input.size(); n++) {
        float x = input[n];
        for (int i = 0; i < 4; i++) {
            float& slot = spread[i][spreadAt[i]];
            const float w = x - 0.55f * slot;
            x = 0.55f * w + slot;
            slot = w;
            spreadAt[i] = (spreadAt[i] + 1) % spread[i].size();
        }
        std::array<float, 8> z;
        float heard = 0;
        for (int i = 0; i < 8; i++) {
            const float y = lines[i][lineAt[i]];
            heard += i % 2 ? -y : y;
            damped[i] += kPetRoomDamp * (y - damped[i]);
            z[i] = lineGain[i] * damped[i];
        }
        (*wet)[n] = heard * kPetRoomGain;
        // The Hadamard matrix, in three passes of sums and differences.
        for (int stride = 1; stride < 8; stride *= 2) {
            for (int i = 0; i < 8; i++) {
                if (i & stride) {
                    continue;
                }
                const float a = z[i];
                const float b = z[i + stride];
                z[i] = a + b;
                z[i + stride] = a - b;
            }
        }
        for (int i = 0; i < 8; i++) {
            lines[i][lineAt[i]] = z[i] * 0.35355339f + x * 0.5f;
            lineAt[i] = (lineAt[i] + 1) % lines[i].size();
        }
    }
}

// A sound's samples: its tones and noise, the room, the end cut where it is
// silent and faded, and the level set (the same for every sound, except one
// that would pass kPetSoundPeak).
PetPcm PetRenderSound(int sound) {
    double end = 0;
    for (const PetTone& tone : kPetTones) {
        if (tone.sound == sound) {
            end = std::max(end, (double)tone.at + tone.dur);
        }
    }
    for (const PetNoise& noise : kPetNoises) {
        if (noise.sound == sound) {
            end = std::max(end, (double)noise.at + noise.dur);
        }
    }
    const size_t total = (size_t)((end + kPetSoundTail) * kPetSoundRate);
    std::vector<float> dry(total, 0.0f);
    std::vector<float> send(total, 0.0f);
    uint32_t seed = (0x9E3779B9u ^ ((uint32_t)sound * 2654435761u)) | 1u;
    for (const PetTone& tone : kPetTones) {
        if (tone.sound != sound) {
            continue;
        }
        PetAddTone(tone, &dry, &send);
        if (tone.bell > 0) {
            // The bell: a higher partial that dies in half the time.
            PetTone partial{tone.sound, PetOsc::Sine, tone.freq * 2.76f,
                            tone.at,    tone.dur * 0.5f, tone.vol * tone.bell,
                            tone.attack, 0, 0, 0, 0};
            PetAddTone(partial, &dry, &send);
        }
    }
    for (const PetNoise& noise : kPetNoises) {
        if (noise.sound == sound) {
            PetAddNoise(noise, &seed, &dry, &send);
        }
    }
    std::vector<float> wet;
    PetRoomProcess(send, &wet);
    size_t length = 1;
    float peak = 0;
    for (size_t i = 0; i < total; i++) {
        dry[i] += kPetRoomWet * wet[i];
        const float size = std::fabs(dry[i]);
        peak = std::max(peak, size);
        if (size > kPetSoundTrim) {
            length = i + 1;
        }
    }
    const float scale =
        peak > 0 ? std::min(kPetSoundBoost, kPetSoundPeak / peak) : 1.0f;
    const size_t fade = std::min(length, (size_t)(0.03 * kPetSoundRate));
    PetPcm pcm(length);
    for (size_t i = 0; i < length; i++) {
        float value = dry[i] * scale;
        if (i + fade >= length) {
            value *= (float)(length - i) / (float)fade;
        }
        pcm[i] = (int16_t)std::lround(std::clamp(value, -1.0f, 1.0f) * 32767);
    }
    return pcm;
}

////////////////////////////////////////////////////////////////////////////////
// Files: a WAV read here (any rate, mono to eight channels, 8, 16, 24 or 32
// bits, or 32 or 64 bit floating point), anything else by Media Foundation
// (mp3, m4a, wma, flac...), whose functions are looked up so Windows without
// it (the N editions) just plays the island's sound.

uint32_t PetLe32(const BYTE* p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 |
           (uint32_t)p[3] << 24;
}
uint16_t PetLe16(const BYTE* p) {
    return (uint16_t)(p[0] | p[1] << 8);
}

// Samples at another rate and in more channels made mono at kPetSoundRate
// (read with linear interpolation through `sample(frame, channel)`), cut to
// kPetSoundSecondsMost with a short fade.
template <typename Sample>
PetPcm PetMonoPcm(size_t count, int channels, double rate, Sample sample) {
    const double ratio = rate / kPetSoundRate;
    const size_t whole = (size_t)((double)count / ratio);
    const size_t most = (size_t)kPetSoundSecondsMost * kPetSoundRate;
    const size_t length = std::min(whole, most);
    const size_t fade = std::min(length, (size_t)(0.05 * kPetSoundRate));
    PetPcm pcm(length);
    for (size_t i = 0; i < length; i++) {
        const double at = (double)i * ratio;
        const size_t a = std::min((size_t)at, count - 1);
        const size_t b = std::min(a + 1, count - 1);
        const float part = (float)(at - (double)a);
        float mono = 0;
        for (int c = 0; c < channels; c++) {
            mono += sample(a, c) * (1 - part) + sample(b, c) * part;
        }
        mono /= (float)channels;
        if (whole > most && i + fade >= length) {
            mono *= (float)(length - i) / (float)fade;
        }
        pcm[i] = (int16_t)std::lround(std::clamp(mono, -1.0f, 1.0f) * 32767);
    }
    return pcm;
}

// A WAV file's samples (false: not a WAV this reads).
bool PetDecodeWav(const BYTE* data, size_t size, PetPcm* out) {
    if (size < 44 || memcmp(data, "RIFF", 4) != 0 ||
        memcmp(data + 8, "WAVE", 4) != 0) {
        return false;
    }
    int tag = 0, channels = 0, bits = 0;
    uint32_t rate = 0;
    const BYTE* samples = nullptr;
    size_t bytes = 0;
    bool format = false;
    size_t at = 12;
    while (at + 8 <= size) {
        const uint64_t length = PetLe32(data + at + 4);
        const size_t body = at + 8;
        if (memcmp(data + at, "fmt ", 4) == 0 && length >= 16 &&
            body + 16 <= size) {
            tag = PetLe16(data + body);
            channels = PetLe16(data + body + 2);
            rate = PetLe32(data + body + 4);
            bits = PetLe16(data + body + 14);
            if (tag == 0xFFFE && length >= 26 && body + 26 <= size) {
                tag = PetLe16(data + body + 24);
            }
            format = true;
        } else if (memcmp(data + at, "data", 4) == 0) {
            samples = data + body;
            bytes = (size_t)std::min<uint64_t>(length, size - body);
        }
        at = (size_t)std::min<uint64_t>(body + length + (length & 1), size);
    }
    const bool integer = tag == 1 && (bits == 8 || bits == 16 || bits == 24 ||
                                      bits == 32);
    const bool real = tag == 3 && (bits == 32 || bits == 64);
    if (!format || !samples || (!integer && !real) || channels < 1 ||
        channels > 8 || rate < 1000 || rate > 192000) {
        return false;
    }
    const size_t width = (size_t)bits / 8;
    const size_t frames = bytes / (width * (size_t)channels);
    if (frames < 2) {
        return false;
    }
    const size_t stride = width * (size_t)channels;
    auto sample = [&](size_t frame, int channel) -> float {
        const BYTE* p = samples + frame * stride + (size_t)channel * width;
        float value;
        if (real) {
            if (bits == 32) {
                float f;
                memcpy(&f, p, 4);
                value = f;
            } else {
                double d;
                memcpy(&d, p, 8);
                value = (float)d;
            }
        } else if (bits == 8) {
            value = ((int)p[0] - 128) / 128.0f;
        } else if (bits == 16) {
            value = (int16_t)PetLe16(p) / 32768.0f;
        } else if (bits == 24) {
            const int32_t v =
                (int32_t)((uint32_t)p[0] << 8 | (uint32_t)p[1] << 16 |
                          (uint32_t)p[2] << 24);
            value = (float)(v / 2147483648.0);
        } else {
            value = (float)((int32_t)PetLe32(p) / 2147483648.0);
        }
        return std::isfinite(value) ? value : 0.0f;
    };
    *out = PetMonoPcm(frames, channels, (double)rate, sample);
    return !out->empty();
}

// Media Foundation's ids and numbers (mfapi.h's, whose library is not linked).
constexpr GUID kPetMfMajorType = {
    0x48eba18e,
    0xf8c9,
    0x4687,
    {0xbf, 0x11, 0x0a, 0x74, 0xc9, 0xf9, 0x6a, 0x8f}};
constexpr GUID kPetMfSubtype = {
    0xf7e34c9a,
    0x42e8,
    0x4714,
    {0xb7, 0x4b, 0xcb, 0x29, 0xd7, 0x2c, 0x35, 0xe5}};
constexpr GUID kPetMfAudio = {
    0x73647561,
    0x0000,
    0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
constexpr GUID kPetMfPcm = {
    0x00000001,
    0x0000,
    0x0010,
    {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
constexpr GUID kPetMfChannels = {
    0x37e48bf5,
    0x645e,
    0x4c5b,
    {0x89, 0xde, 0xad, 0xa9, 0xe2, 0x9b, 0x69, 0x6a}};
constexpr GUID kPetMfRate = {
    0x5faeeae7,
    0x0290,
    0x4c31,
    {0x9e, 0x8a, 0xc5, 0x34, 0xf6, 0x8d, 0x9d, 0xba}};
constexpr GUID kPetMfBytesPerSecond = {
    0x1aab75c8,
    0xcfef,
    0x451c,
    {0xab, 0x95, 0xac, 0x03, 0x4b, 0x8e, 0x17, 0x31}};
constexpr GUID kPetMfAlign = {
    0x322de230,
    0x9eeb,
    0x43bd,
    {0xab, 0x7a, 0xff, 0x41, 0x22, 0x51, 0x54, 0x1d}};
constexpr GUID kPetMfBits = {
    0xf2deb57f,
    0x40fa,
    0x4764,
    {0xaa, 0x33, 0xed, 0x4f, 0x2d, 0x1f, 0xf6, 0x69}};
// MF_VERSION and MFSTARTUP_NOSOCKET; the reader's first audio stream and
// "all streams"; MF_SOURCE_READERF_ERROR and _ENDOFSTREAM.
constexpr ULONG kPetMfVersion = 0x00020070;
constexpr DWORD kPetMfStartup = 1;
constexpr DWORD kPetMfAudioStream = 0xFFFFFFFD;
constexpr DWORD kPetMfAllStreams = 0xFFFFFFFE;
constexpr DWORD kPetMfError = 1;
constexpr DWORD kPetMfEnd = 2;

// The decoded audio of a source reader, as 16 bit PCM at kPetSoundRate asked
// for in one channel (or two, mixed here).
bool PetReadMedia(IMFSourceReader* source,
                  HRESULT(WINAPI* createType)(IMFMediaType**),
                  PetPcm* out) {
    source->SetStreamSelection(kPetMfAllStreams, FALSE);
    source->SetStreamSelection(kPetMfAudioStream, TRUE);
    int channels = 0;
    for (int wanted : {1, 2}) {
        winrt::com_ptr<IMFMediaType> type;
        if (FAILED(createType(type.put()))) {
            return false;
        }
        type->SetGUID(kPetMfMajorType, kPetMfAudio);
        type->SetGUID(kPetMfSubtype, kPetMfPcm);
        type->SetUINT32(kPetMfChannels, (UINT32)wanted);
        type->SetUINT32(kPetMfRate, kPetSoundRate);
        type->SetUINT32(kPetMfBits, 16);
        type->SetUINT32(kPetMfAlign, (UINT32)wanted * 2);
        type->SetUINT32(kPetMfBytesPerSecond,
                        (UINT32)(kPetSoundRate * wanted * 2));
        if (SUCCEEDED(
                source->SetCurrentMediaType(kPetMfAudioStream, nullptr,
                                            type.get()))) {
            channels = wanted;
            break;
        }
    }
    if (!channels) {
        return false;
    }
    const size_t most =
        (size_t)kPetSoundSecondsMost * kPetSoundRate * (size_t)channels;
    std::vector<float> frames;
    for (int reads = 0; reads < 20000 && frames.size() < most; reads++) {
        DWORD flags = 0;
        winrt::com_ptr<IMFSample> sample;
        if (FAILED(source->ReadSample(kPetMfAudioStream, 0, nullptr, &flags,
                                      nullptr, sample.put()))) {
            break;
        }
        winrt::com_ptr<IMFMediaBuffer> buffer;
        BYTE* data = nullptr;
        DWORD length = 0;
        if (sample && SUCCEEDED(sample->ConvertToContiguousBuffer(
                          buffer.put())) &&
            SUCCEEDED(buffer->Lock(&data, nullptr, &length))) {
            const int16_t* pcm = (const int16_t*)data;
            for (DWORD i = 0; i < length / 2; i++) {
                frames.push_back(pcm[i] / 32768.0f);
            }
            buffer->Unlock();
        }
        if (flags & (kPetMfError | kPetMfEnd)) {
            break;
        }
    }
    frames.resize(frames.size() / (size_t)channels * (size_t)channels);
    if (frames.size() < (size_t)channels * 2) {
        return false;
    }
    auto sample = [&](size_t frame, int channel) {
        return frames[frame * (size_t)channels + (size_t)channel];
    };
    *out = PetMonoPcm(frames.size() / (size_t)channels, channels,
                      kPetSoundRate, sample);
    return true;
}

// Media Foundation, loaded the first time a file needs it (on the loader
// thread) and let go with the island's sounds (see StopPetMedia).
struct PetMedia {
    using Shutdown_t = HRESULT(WINAPI*)();
    using CreateType_t = HRESULT(WINAPI*)(IMFMediaType**);
    using CreateReader_t = HRESULT(WINAPI*)(LPCWSTR, IMFAttributes*,
                                            IMFSourceReader**);
    HMODULE platform = nullptr;
    HMODULE reader = nullptr;
    Shutdown_t shutdown = nullptr;
    CreateType_t createType = nullptr;
    CreateReader_t createReader = nullptr;
    bool tried = false;
    bool started = false;
};
PetMedia g_petMedia;

bool PetMediaReady() {
    PetMedia& media = g_petMedia;
    if (media.tried) {
        return media.started;
    }
    media.tried = true;
    using Startup_t = HRESULT(WINAPI*)(ULONG, DWORD);
    media.platform =
        LoadLibraryEx(L"mfplat.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    media.reader = LoadLibraryEx(L"mfreadwrite.dll", nullptr,
                                 LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!media.platform || !media.reader) {
        return false;
    }
    auto startup = (Startup_t)GetProcAddress(media.platform, "MFStartup");
    media.shutdown =
        (PetMedia::Shutdown_t)GetProcAddress(media.platform, "MFShutdown");
    media.createType = (PetMedia::CreateType_t)GetProcAddress(
        media.platform, "MFCreateMediaType");
    media.createReader = (PetMedia::CreateReader_t)GetProcAddress(
        media.reader, "MFCreateSourceReaderFromURL");
    media.started = startup && media.shutdown && media.createType &&
                    media.createReader &&
                    SUCCEEDED(startup(kPetMfVersion, kPetMfStartup));
    return media.started;
}

// (With the loader thread ended.)
void StopPetMedia() {
    PetMedia& media = g_petMedia;
    if (media.started) {
        media.shutdown();
    }
    if (media.reader) {
        FreeLibrary(media.reader);
    }
    if (media.platform) {
        FreeLibrary(media.platform);
    }
    media = PetMedia();
}

bool PetDecodeMedia(const std::wstring& path, PetPcm* out) {
    if (!PetMediaReady()) {
        return false;
    }
    winrt::com_ptr<IMFSourceReader> source;
    return SUCCEEDED(g_petMedia.createReader(path.c_str(), nullptr,
                                             source.put())) &&
           PetReadMedia(source.get(), g_petMedia.createType, out);
}

// The kinds the file dialog offers (also a path from a profile or a backup:
// no playlist that would make Media Foundation open addresses).
bool PetSoundFileKindOk(const std::wstring& path) {
    const size_t dot = path.rfind(L'.');
    if (dot == std::wstring::npos ||
        path.find(L'\\', dot) != std::wstring::npos) {
        return false;
    }
    const std::wstring kind = path.substr(dot);
    for (const wchar_t* ok :
         {L".wav", L".mp3", L".m4a", L".aac", L".wma", L".flac"}) {
        if (_wcsicmp(kind.c_str(), ok) == 0) {
            return true;
        }
    }
    return false;
}

// A file's sound (on the loader thread): a WAV here (told by its header),
// else Media Foundation. Empty when it can't be read. Only a file on this
// computer's drives, of a kind the dialog offers, up to kPetSoundFileMost.
PetPcm PetLoadSoundFile(const std::wstring& path) {
    PetPcm pcm;
    if (!IsLocalDrivePath(path) || !PetSoundFileKindOk(path)) {
        return pcm;
    }
    const HANDLE file = CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ,
                                   nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return pcm;
    }
    LARGE_INTEGER size{};
    BYTE head[12] = {};
    DWORD read = 0;
    const bool sized = GetFileSizeEx(file, &size) && size.QuadPart > 0 &&
                       (unsigned long long)size.QuadPart <= kPetSoundFileMost;
    const bool wav = sized &&
                     ReadFile(file, head, sizeof(head), &read, nullptr) &&
                     read == sizeof(head) && memcmp(head, "RIFF", 4) == 0 &&
                     memcmp(head + 8, "WAVE", 4) == 0;
    std::vector<BYTE> bytes;
    if (wav) {
        bytes.resize((size_t)size.QuadPart);
        memcpy(bytes.data(), head, sizeof(head));
        const DWORD rest = (DWORD)(bytes.size() - sizeof(head));
        if (!ReadFile(file, bytes.data() + sizeof(head), rest, &read,
                      nullptr) ||
            read != rest) {
            bytes.clear();
        }
    }
    CloseHandle(file);
    if (!sized) {
        return pcm;
    }
    if (!bytes.empty() && PetDecodeWav(bytes.data(), bytes.size(), &pcm)) {
        return pcm;
    }
    pcm.clear();
    if (!PetDecodeMedia(path, &pcm)) {
        pcm.clear();
    }
    return pcm;
}

// A pack's file for an event (see kPetSoundPacks).
std::wstring PetSoundPackFolder(int pack) {
    WCHAR storage[MAX_PATH];
    if (pack < 0 || pack >= kPetSoundPackCount ||
        !Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
        return {};
    }
    return std::wstring(storage) + L"\\sound-packs\\" +
           kPetSoundPacks[pack].folder;
}

std::wstring PetSoundPackFile(int pack, int sound) {
    const std::wstring folder = PetSoundPackFolder(pack);
    return folder.empty()
               ? folder
               : folder + L"\\" + kPetSoundInfo[sound].key + L".wav";
}

////////////////////////////////////////////////////////////////////////////////
// Playing: the requests, the cache, the mixer and the threads.

constexpr int kPetSoundBlock = 882;
constexpr int kPetSoundBuffers = 3;
constexpr int kPetSoundVoices = 8;
constexpr DWORD kPetSoundIdleMs = 30000;
constexpr DWORD kPetSoundRetryMs = 10000;
constexpr ULONGLONG kPetSoundStallMs = 3000;
constexpr DWORD kPetSoundAgainMs = 120;
constexpr size_t kPetSoundCacheMost = 1024 * 1024;
constexpr float kPetSoundCut = 0.01f * kPetSoundRate;

// A sound to play: the event, where its samples come from, how loud and how
// fast (the catch varies its pitch), and whether its file is read again.
struct PetSoundRequest {
    int sound = 0;
    int source = kPetSourceNative;
    std::wstring path;
    float gain = 1;
    float rate = 1;
    bool fresh = false;
    // Whose sound it is (its own throttle).
    PetId pet = kPetFaisca;
};

// A sound playing: its samples, where it is in them, and its fade-out when a
// new one of the same event cuts it short.
struct PetVoice {
    PetPcmPtr pcm;
    double pos = 0;
    double step = 1;
    float gain = 1;
    int sound = 0;
    bool cutting = false;
    float fade = 1;
};

struct PetSoundCached {
    int sound;
    int source;
    std::wstring path;
    PetPcmPtr pcm;
    unsigned long long used;
};

struct PetAudio {
    SRWLOCK lock = SRWLOCK_INIT;
    // Handed to the audio thread: sounds to start, voices the loader made.
    std::vector<PetSoundRequest> requests;
    std::vector<PetVoice> ready;
    // Handed to the loader thread.
    std::vector<PetSoundRequest> loads;
    std::vector<PetSoundCached> cache;
    // Sources that couldn't be read: the island's own plays instead, and
    // they aren't read again until asked fresh (see PetCacheForget).
    std::vector<PetSoundRequest> unreadable;
    size_t cacheBytes = 0;
    unsigned long long uses = 0;
    HANDLE kick = nullptr;
    HANDLE audioThread = nullptr;
    HANDLE loaderThread = nullptr;
    bool audioAlive = false;
    bool loaderAlive = false;
    bool stop = false;
    // A thread StopPetAudio didn't wait for (stuck): the last one to end
    // lets new sounds play again (see PetAudioLateEndLocked).
    bool abandoned = false;
    ULONGLONG failedAt = 0;
};
PetAudio g_petAudio;

// (With the lock held.) Everything the audio kept let go, and `stop` off.
void PetAudioForgetLocked() {
    g_petAudio.requests.clear();
    g_petAudio.ready.clear();
    g_petAudio.loads.clear();
    g_petAudio.cache.clear();
    g_petAudio.unreadable.clear();
    g_petAudio.cacheBytes = 0;
    g_petAudio.failedAt = 0;
    g_petAudio.stop = false;
}

// (With the lock held, as a thread ends.) The last of the threads that
// StopPetAudio left running ending: what they kept let go, and `stop` off,
// so her sounds play again without Windhawk restarting.
void PetAudioLateEndLocked() {
    if (!g_petAudio.abandoned || g_petAudio.audioAlive ||
        g_petAudio.loaderAlive) {
        return;
    }
    PetAudioForgetLocked();
    g_petAudio.abandoned = false;
}
// When each event was last queued (the same one twice in 120 ms is one:
// two islands, or a game's burst).
std::atomic<ULONGLONG> g_petSoundAt[kPetIds][kPetSounds];

// The island's choices for her sounds as last seen by the island's thread
// (what other threads use): the master switch, the volume and the list.
struct PetSoundSetup {
    int volume = 60;
    std::wstring text;
    PetSoundList list;
    bool decoded = false;
};
PetSoundSetup g_petSoundSetup[kPetIds];
SRWLOCK g_petSoundSetupLock = SRWLOCK_INIT;
std::atomic<bool> g_petSoundsOn[kPetIds];

// Each pet's sounds as the current island chose them, kept for any thread to
// use. (The volume and the list too while they're off: a sound's preview in
// the settings plays with them.)
void PetSoundRefresh() {
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        const PetKeys& keys = kPetKeys[pet];
        PetSoundSetup& setup = g_petSoundSetup[pet];
        g_petSoundsOn[pet] = g_settings.*keys.sounds;
        AcquireSRWLockExclusive(&g_petSoundSetupLock);
        setup.volume = g_settings.*keys.soundVolume;
        // (An empty text too the first time: the list's defaults.)
        if (!setup.decoded || setup.text != g_settings.*keys.soundList) {
            setup.decoded = true;
            setup.text = g_settings.*keys.soundList;
            setup.list = DecodePetSoundList(setup.text);
        }
        ReleaseSRWLockExclusive(&g_petSoundSetupLock);
    }
}

// The list's choice for an event and the volume, as the island last chose
// them (for any thread).
void PetSoundChoiceOf(PetId pet, int index, PetSoundSlot* slot, int* volume) {
    AcquireSRWLockShared(&g_petSoundSetupLock);
    *slot = g_petSoundSetup[pet].list[index];
    *volume = g_petSoundSetup[pet].volume;
    ReleaseSRWLockShared(&g_petSoundSetupLock);
}

// Do not disturb and a full-screen app, looked at at most twice a second
// (a game can ask for a sound every few frames).
struct PetSoundHush {
    bool fullScreen = false;
    bool quiet = false;
};
PetSoundHush PetSoundHushNow() {
    static std::atomic<ULONGLONG> checkedAt{0};
    static std::atomic<bool> fullScreen{false};
    static std::atomic<bool> quiet{false};
    const ULONGLONG now = GetTickCount64();
    if (now - checkedAt >= 500 || checkedAt == 0) {
        const HWND front = GetForegroundWindow();
        quiet = IsIslandQuiet();
        fullScreen = IsFullscreenAppOn(
            MonitorFromWindow(front, MONITOR_DEFAULTTOPRIMARY));
        checkedAt = now;
    }
    return {fullScreen.load(), quiet.load()};
}

// The samples already made for a source (null: not yet).
PetPcmPtr PetCacheFind(const PetSoundRequest& request) {
    PetPcmPtr found;
    AcquireSRWLockExclusive(&g_petAudio.lock);
    for (auto& entry : g_petAudio.cache) {
        if (entry.sound == request.sound && entry.source == request.source &&
            entry.path == request.path) {
            entry.used = ++g_petAudio.uses;
            found = entry.pcm;
        }
    }
    ReleaseSRWLockExclusive(&g_petAudio.lock);
    return found;
}

// Kept (the least used go first once there is more than kPetSoundCacheMost,
// the one just added never).
void PetCacheAdd(const PetSoundRequest& request, const PetPcmPtr& pcm) {
    AcquireSRWLockExclusive(&g_petAudio.lock);
    auto& cache = g_petAudio.cache;
    std::erase_if(cache, [&](const PetSoundCached& entry) {
        const bool same = entry.sound == request.sound &&
                          entry.source == request.source &&
                          entry.path == request.path;
        if (same) {
            g_petAudio.cacheBytes -= entry.pcm->size() * sizeof(int16_t);
        }
        return same;
    });
    cache.push_back(
        {request.sound, request.source, request.path, pcm, ++g_petAudio.uses});
    g_petAudio.cacheBytes += pcm->size() * sizeof(int16_t);
    while (g_petAudio.cacheBytes > kPetSoundCacheMost && cache.size() > 1) {
        auto oldest = std::min_element(
            cache.begin(), cache.end() - 1,
            [](const PetSoundCached& a, const PetSoundCached& b) {
                return a.used < b.used;
            });
        g_petAudio.cacheBytes -= oldest->pcm->size() * sizeof(int16_t);
        cache.erase(oldest);
    }
    ReleaseSRWLockExclusive(&g_petAudio.lock);
}

// Everything kept for one source forgotten, and what couldn't be read
// tried again (a file read again, a pack just downloaded: source -1 for all
// the packs).
void PetCacheForget(int source, int sound = -1) {
    auto same = [&](int entrySource, int entrySound) {
        return (source < 0 ? entrySource >= kPetSourcePack
                           : entrySource == source) &&
               (sound < 0 || entrySound == sound);
    };
    AcquireSRWLockExclusive(&g_petAudio.lock);
    std::erase_if(g_petAudio.cache, [&](const PetSoundCached& entry) {
        const bool gone = same(entry.source, entry.sound);
        if (gone) {
            g_petAudio.cacheBytes -= entry.pcm->size() * sizeof(int16_t);
        }
        return gone;
    });
    std::erase_if(g_petAudio.unreadable, [&](const PetSoundRequest& entry) {
        return same(entry.source, entry.sound);
    });
    ReleaseSRWLockExclusive(&g_petAudio.lock);
}

// A source already found unreadable (see PetAudio::unreadable).
bool PetSourceUnreadable(const PetSoundRequest& request) {
    AcquireSRWLockShared(&g_petAudio.lock);
    const bool found = std::any_of(
        g_petAudio.unreadable.begin(), g_petAudio.unreadable.end(),
        [&](const PetSoundRequest& entry) {
            return entry.sound == request.sound &&
                   entry.source == request.source && entry.path == request.path;
        });
    ReleaseSRWLockShared(&g_petAudio.lock);
    return found;
}

// A voice for the samples, cutting the same event's one still playing.
void PetStartVoice(const PetSoundRequest& request,
                   const PetPcmPtr& pcm,
                   std::vector<PetVoice>* voices) {
    for (PetVoice& voice : *voices) {
        if (voice.sound == request.sound) {
            voice.cutting = true;
        }
    }
    if (voices->size() >= (size_t)kPetSoundVoices) {
        voices->erase(voices->begin());
    }
    PetVoice voice;
    voice.pcm = pcm;
    voice.step = request.rate;
    voice.gain = request.gain;
    voice.sound = request.sound;
    voices->push_back(std::move(voice));
}

// The mix of the voices, a block: summed, softly limited, 16 bit. The ones
// that reach their end are let go.
float PetSoftLimit(float x) {
    const float size = std::fabs(x);
    if (size <= 0.8f) {
        return x;
    }
    const float limited = 0.8f + 0.2f * std::tanh((size - 0.8f) / 0.2f);
    return x < 0 ? -limited : limited;
}

void PetMixBlock(std::vector<PetVoice>* voices, int16_t* out) {
    float mix[kPetSoundBlock] = {};
    for (PetVoice& voice : *voices) {
        const PetPcm& pcm = *voice.pcm;
        const double last = (double)pcm.size() - 1;
        for (int i = 0; i < kPetSoundBlock && voice.pos < last; i++) {
            const size_t at = (size_t)voice.pos;
            const float part = (float)(voice.pos - (double)at);
            float sample = ((float)pcm[at] * (1 - part) +
                            (float)pcm[at + 1] * part) *
                           (1.0f / 32768.0f) * voice.gain;
            if (voice.cutting) {
                voice.fade -= 1.0f / kPetSoundCut;
                if (voice.fade <= 0) {
                    voice.pos = last;
                    break;
                }
                sample *= voice.fade;
            }
            mix[i] += sample;
            voice.pos += voice.step;
        }
    }
    std::erase_if(*voices, [](const PetVoice& voice) {
        return voice.pos >= (double)voice.pcm->size() - 1;
    });
    for (int i = 0; i < kPetSoundBlock; i++) {
        out[i] = (int16_t)std::lrint(
            std::clamp(PetSoftLimit(mix[i]), -1.0f, 1.0f) * 32767.0f);
    }
}

// A sound's samples started as a voice, handed to the audio thread.
void PetHandReady(const PetSoundRequest& request, const PetPcmPtr& pcm) {
    std::vector<PetVoice> voice;
    PetStartVoice(request, pcm, &voice);
    AcquireSRWLockExclusive(&g_petAudio.lock);
    g_petAudio.ready.push_back(std::move(voice[0]));
    ReleaseSRWLockExclusive(&g_petAudio.lock);
}

