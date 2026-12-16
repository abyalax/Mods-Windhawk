#pragma once
HANDLE g_mediaThread;
// Set by the media thread as it stops (it ends a while later, see
// MediaThreadProc).
HANDLE g_mediaStoppedEvent;
HANDLE g_mediaStopEvent;
HANDLE g_mediaChangedEvent;
HANDLE g_mediaCommandEvent;
// Held to close the events: a media app's late call (on a thread of its own)
// can come after its handler was revoked.
SRWLOCK g_mediaEventsLock = SRWLOCK_INIT;

void TellMediaChanged() {
    AcquireSRWLockShared(&g_mediaEventsLock);
    if (g_mediaChangedEvent) {
        SetEvent(g_mediaChangedEvent);
    }
    ReleaseSRWLockShared(&g_mediaEventsLock);
}
// Tells the island it changed.
constexpr UINT WM_APP_MEDIA = WM_APP + 54;

// Chooses the media the island controls: an index in MediaState::sources,
// or -1 for the one Windows takes as current.
void ChooseMediaSource(const MediaState& state, int index) {
    AcquireSRWLockExclusive(&g_mediaLock);
    if (index < 0 || index >= (int)state.sources.size()) {
        g_mediaChosenApp.clear();
        g_mediaChosenOccurrence = 0;
    } else {
        g_mediaChosenApp = state.sources[index].appId;
        g_mediaChosenOccurrence = 0;
        for (int i = 0; i < index; i++) {
            if (state.sources[i].appId == g_mediaChosenApp) {
                g_mediaChosenOccurrence++;
            }
        }
    }
    ReleaseSRWLockExclusive(&g_mediaLock);
    TellMediaChanged();
}

////////////////////////////////////////////////////////////////////////////////
// VLC 3 from its window's title (islandVlcTitle, #6164): VLC 3 doesn't tell
// Windows' media controls what it plays (the program has no such support
// before VLC 4), so nothing above sees it. While an item plays, its main
// window's title is "<name> - VLC media player" (the end in the language of
// VLC's interface), so with the option on the main island looks for that
// window every few seconds (see Island::PollVlcTitle) and, when VLC makes
// sound, shows the name with VLC's icon. The buttons are clicks on the
// buttons VLC puts on its taskbar thumbnail (see SendVlcCommand):
// play/pause, previous and next. No cover, artist, time or seeking: the
// title is all VLC tells.

// The name of what plays in a VLC window's title: what comes before the last
// " - ", whatever VLC calls itself after it; empty for VLC's idle title
// ("VLC media player") and for a title with no name or no end.
std::wstring VlcTitleName(const std::wstring& title) {
    const size_t dash = title.rfind(L" - ");
    if (dash == std::wstring::npos || dash == 0 ||
        title.size() <= dash + 3 || title.size() - dash - 3 > 48) {
        return {};
    }
    return title.substr(0, dash);
}

// A window class of Qt ("Qt5QWindowIcon", "Qt5152QWindowIcon", the number
// follows its version): VLC's main window has one; its video window doesn't.
bool IsQtWindowClass(std::wstring_view name) {
    return name.starts_with(L"Qt") && name.ends_with(L"QWindowIcon");
}

constexpr double kVlcLookSeconds = 2;
// Sound heard this recently is playing; silent after, it's paused and stays
// on the pill (for its play button) for this long.
constexpr double kVlcHeardSeconds = 3;
constexpr double kVlcPausedSeconds = 600;

// Whether VLC shows (it was heard in the last kVlcPausedSeconds), and
// whether it plays (heard in the last kVlcHeardSeconds); `heardAt` 0: never.
bool VlcShown(double heardAt, double now, bool* playing) {
    *playing = heardAt > 0 && now - heardAt < kVlcHeardSeconds;
    return heardAt > 0 && now - heardAt < kVlcPausedSeconds;
}

// What the main island found (read and written on the islands' thread).
struct VlcState {
    HWND window = nullptr;
    DWORD processId = 0;
    std::wstring name;
    double heardAt = 0;
    bool present = false;
    bool playing = false;
    // Changes with what the islands show, so each shows the new one.
    unsigned serial = 0;
};
VlcState g_vlc;
double g_vlcLookAt = 0;
// When the media controls last told something playing (now while it plays,
// the moment it stopped after): with VLC paused too, the one that played
// last shows.
double g_mediaPlayedAt = 0;
bool g_mediaWasPlaying = false;
// When an island with the option on last looked (no look without one).
double g_vlcWantedAt = -100;

struct VlcWindowSearch {
    HWND window = nullptr;
    DWORD processId = 0;
    std::wstring name;
};

// VLC's main window: of Qt, with a name in its title, of vlc.exe. (Its title
// is read from the window's own text: no message is sent to VLC.)
BOOL CALLBACK FindVlcWindowProc(HWND hWnd, LPARAM lParam) {
    auto* search = (VlcWindowSearch*)lParam;
    WCHAR className[64];
    if (!GetClassName(hWnd, className, ARRAYSIZE(className)) ||
        !IsQtWindowClass(className)) {
        return TRUE;
    }
    WCHAR title[512];
    if (!GetWindowText(hWnd, title, ARRAYSIZE(title))) {
        return TRUE;
    }
    std::wstring name = VlcTitleName(title);
    DWORD processId = 0;
    GetWindowThreadProcessId(hWnd, &processId);
    if (name.empty() || !processId) {
        return TRUE;
    }
    const std::wstring path = ProcessImagePath(processId);
    const size_t slash = path.find_last_of(L'\\');
    if (_wcsicmp(path.c_str() + (slash == std::wstring::npos ? 0 : slash + 1),
                 L"vlc.exe") != 0) {
        return TRUE;
    }
    search->window = hWnd;
    search->processId = processId;
    search->name = std::move(name);
    return FALSE;
}

// VLC as what's playing, when the option is on (for the island whose
// settings these are), VLC is there and heard, and the media controls tell
// nothing, or something paused while VLC plays.
void AddVlcMedia(MediaState* state) {
    if (!g_settings.islandVlcTitle || !g_vlc.present) {
        return;
    }
    // (Its chip with the other apps', to choose it; chosen, it shows even
    // with another app playing, and another app chosen keeps its place.)
    state->sources.push_back({L"vlc.exe", g_vlc.name, g_vlc.playing});
    const int vlcSource = (int)state->sources.size() - 1;
    AcquireSRWLockShared(&g_mediaLock);
    const bool vlcChosen = g_mediaChosenApp == L"vlc.exe";
    ReleaseSRWLockShared(&g_mediaLock);
    if (!vlcChosen &&
        (state->chosen ||
         (state->present &&
          (state->playing ||
           (!g_vlc.playing && g_mediaPlayedAt >= g_vlc.heardAt))))) {
        return;
    }
    state->present = true;
    state->chosen = vlcChosen;
    state->sourceIndex = vlcSource;
    state->appId = L"vlc.exe";
    state->title = g_vlc.name;
    state->artist.clear();
    state->video = false;
    state->playing = g_vlc.playing;
    state->canPrevious = state->canNext = state->canPlayPause = true;
    state->canSeek = false;
    state->position = state->duration = 0;
    state->canShuffle = state->canRepeat = false;
    state->shuffle = false;
    state->repeat = 0;
    state->updatedAt = NowSeconds();
    state->thumbnail.clear();
    state->thumbnailSerial = 0;
    state->fromTitle = true;
}

// The islands show VLC again (it changed).
void TellIslandsVlc();

// The number of the button VLC 3 puts on its taskbar thumbnail for a
// command (0 previous, 1 play/pause, 2 next); -1 for the others.
int VlcThumbButton(MediaCommand command) {
    switch (command) {
        case MediaCommand::Previous:
            return 0;
        case MediaCommand::PlayPause:
            return 1;
        case MediaCommand::Next:
            return 2;
        default:
            return -1;
    }
}

// A button for VLC: a click on the same button of its taskbar thumbnail
// (WM_COMMAND with THBN_CLICKED, as the taskbar sends it), which VLC's
// interface takes for any window of it. Not Windows' media key
// (WM_APPCOMMAND): VLC 3.0 answers it through a pointer that Qt leaves
// null for a posted message, and VLC crashes. Posted (a VLC that is busy
// doesn't hold the island), and only while the window is still the VLC
// found. Play/pause shows its result at once (the sound confirms it a
// moment later).
void SendVlcCommand(MediaCommand command) {
    const int button = VlcThumbButton(command);
    DWORD processId = 0;
    if (button < 0 || !g_vlc.window ||
        !GetWindowThreadProcessId(g_vlc.window, &processId) ||
        processId != g_vlc.processId) {
        return;
    }
    PostMessage(g_vlc.window, WM_COMMAND,
                MAKEWPARAM(button, THBN_CLICKED), 0);
    if (command == MediaCommand::PlayPause) {
        // (Paused: heard just too long ago to be playing; the sound read
        // after a moment confirms it.)
        g_vlc.heardAt = g_vlc.playing ? NowSeconds() - kVlcHeardSeconds
                                      : NowSeconds();
        g_vlc.present = true;
        g_vlc.playing = !g_vlc.playing;
        g_vlc.serial++;
        g_vlcLookAt = NowSeconds() + 1.5;
        TellIslandsVlc();
    } else {
        // (The new title, on the next look.)
        g_vlcLookAt = 0;
    }
}

// Whether the media the current island shows is VLC's, from its title.
bool CurrentMediaIsVlc();

void SendMediaCommand(MediaCommand command, double position = 0) {
    // VLC 3's has no media controls to ask: its own keys.
    if (CurrentMediaIsVlc()) {
        SendVlcCommand(command);
        return;
    }
    AcquireSRWLockExclusive(&g_mediaLock);
    g_mediaCommands.push_back({command, position});
    ReleaseSRWLockExclusive(&g_mediaLock);
    if (g_mediaCommandEvent) {
        SetEvent(g_mediaCommandEvent);
    }
}

