#pragma once
// Whether an island's process runs: its mutex exists while it does (one it
// can't open exists too). In the island's own process once it released its
// own (see WhTool_ModUninit): a new version's.
bool IslandProcessRunning() {
    if (HANDLE running =
            OpenMutex(SYNCHRONIZE, FALSE, L"windhawk-tool-mod_" WH_MOD_ID)) {
        CloseHandle(running);
        return true;
    }
    return GetLastError() == ERROR_ACCESS_DENIED;
}

// In the island's process, on the island's thread (COM is ready there).
void UpdateWindowsQuiet(bool islandRunning) {
    const bool wanted = islandRunning && g_settings.islandOwnsNotifications &&
                        g_toastWatchReady && !g_unloading;
    // Not wanted (the island stopping, or the option off): it going off now
    // is the island's own doing, not Windows'.
    if (!wanted) {
        g_dndSeenOn = false;
    }
    // Turned off from Windows meanwhile: left off (not fought over), and
    // the island works as usual meanwhile (see WindowsQuietForIsland).
    if (wanted && (g_turnedDndOn || g_dndSeenOn)) {
        if (IsDoNotDisturbOn()) {
            g_dndSeenOn = true;
            // (Still on from before the computer restarted: the island's
            // since now, so it going off later is the user's doing.)
            if (g_turnedDndOn && !g_turnedDndOnAt) {
                g_turnedDndOnAt = NowSeconds();
            }
        } else if (g_turnedDndOn && !g_turnedDndOnAt) {
            // Turned on before the computer restarted ("turnedDndOn" kept):
            // off now is the restart's doing, so it's turned on again below
            // (#7046).
            g_turnedDndOn = false;
        } else if (!g_turnedDndOn || NowSeconds() - g_turnedDndOnAt > 5) {
            if (g_turnedDndOn) {
                g_turnedDndOn = false;
                SetUserIntValue(L"turnedDndOn", 0);
            }
            g_dndSeenOn = false;
            g_dndSwitchFailed = true;
            IslandLog(L"\"Do not disturb\" was turned off from Windows: left off");
            return;
        }
    }
    if (wanted && !g_turnedDndOn) {
        if (g_dndSwitchFailed) {
            return;
        }
        // Already on: left alone. Not when the island turned it off a moment
        // ago (as it restarted: Windows still tells it on, it's looked at
        // again), nor when only one of Windows' rules has it on (a game, an
        // app in full screen): the island's own then, or it'd go off with
        // the rule and be taken for the user's doing (#7046).
        if (IsDoNotDisturbOn()) {
            if (g_turnedDndOffAt && NowSeconds() - g_turnedDndOffAt <= 5) {
                return;
            }
            if (NowSeconds() - g_dndChosenAt >= kDndChosenSeconds) {
                g_dndChosenAt = NowSeconds();
                if (!DoNotDisturbChosen(&g_dndChosen)) {
                    g_dndChosen = true;
                }
            }
            if (g_dndChosen) {
                g_dndSeenOn = true;
                return;
            }
        }
        if (SetDoNotDisturb(true, g_islandQuiet)) {
            g_turnedDndOn = true;
            g_turnedDndOnAt = NowSeconds();
            g_turnedDndAlarms = g_islandQuiet;
            SetUserIntValue(L"turnedDndOn", 1);
        } else {
            g_dndSwitchFailed = true;
        }
    } else if (wanted && g_turnedDndOn && g_turnedDndAlarms != g_islandQuiet) {
        // The island's own "Do not disturb" switched (or not known yet):
        // Windows' follows it.
        if (SetDoNotDisturb(true, g_islandQuiet)) {
            g_turnedDndAlarms = g_islandQuiet;
        }
    } else if (!wanted && g_turnedDndOn) {
        // Stopping for a new version's island (it started meanwhile, and goes
        // on with it): left on.
        if (g_unloading && IslandProcessRunning()) {
            return;
        }
        if (SetDoNotDisturb(false)) {
            g_turnedDndOn = false;
            g_turnedDndOffAt = NowSeconds();
            g_turnedDndAlarms = -1;
            SetUserIntValue(L"turnedDndOn", 0);
        }
    }
}

// Whether the island has the notifications to itself now: its own
// notifications, with Windows' "Do not disturb" on (turned on by the island,
// or already on). If it's off (turned off from Windows, or it couldn't be
// switched), Windows shows its banners and plays its sounds, so the island
// works as usual (taking the banners, not playing sounds).
bool WindowsQuietForIsland() {
    return g_settings.islandOwnsNotifications && IsDoNotDisturbOn();
}

// "Do not disturb" as the island shows it and switches it: its own with its
// own notifications, otherwise Windows'.
bool IsIslandQuiet() {
    return g_settings.islandOwnsNotifications ? g_islandQuiet.load()
                                              : IsDoNotDisturbOn();
}

// "Do not disturb" as its notice tells it (see Island::NoteQuiet): the
// island's own, or the one the user chose in Windows, so Windows switching
// it by itself for a full-screen app isn't told each time (#7091). Windows'
// state when the choice can't be read.
bool QuietForNotice() {
    bool chosen = false;
    if (g_settings.islandOwnsNotifications || !DoNotDisturbChosen(&chosen)) {
        return IsIslandQuiet();
    }
    return chosen;
}

// The island's "Do not disturb" keeping calls, alarms and reminders silent
// too (islandDndSilent; they still show on the pill).
bool QuietSilencesAll() {
    return g_settings.islandOwnsNotifications && g_settings.islandDndSilent &&
           g_islandQuiet.load();
}

bool SetIslandQuiet(bool on) {
    if (g_settings.islandOwnsNotifications) {
        g_islandQuiet = on;
        Wh_SetIntValue(L"islandQuiet", on);
        return true;
    }
    return SetDoNotDisturb(on);
}

// Turned on by an island that ended without turning it back off (the
// computer turned off meanwhile), and no island takes it over now: back off
// (as the island's process starts).
void RestoreLeftoverDnd() {
    if (!g_turnedDndOn ||
        (g_settings.showIsland && g_settings.islandOwnsNotifications)) {
        return;
    }
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SetDoNotDisturb(false)) {
        g_turnedDndOn = false;
        SetUserIntValue(L"turnedDndOn", 0);
        IslandLog(L"\"Do not disturb\" left on by the island: turned back off");
    }
    if (SUCCEEDED(init)) {
        CoUninitialize();
    }
}

// Explorer keeps an eye on the island's process (told by its hello): if it
// ends while the island's own notifications have Windows' "Do not disturb"
// on (it crashed), explorer turns it back off; and if it crashed, explorer
// starts it again (see RestartCrashedIsland).
HANDLE g_islandProcess;
HANDLE g_islandProcessWait;
DWORD g_islandProcessId;
// Its image, when it may be started again after a crash (see
// IslandRestartPath; empty: it may not), and whether it's Windhawk's at all
// (windhawk.exe, or 2.0's windhawk-mod.exe): only its crash is told.
std::wstring g_islandRestartPath;
bool g_islandFromWindhawk;
SRWLOCK g_islandWatchLock = SRWLOCK_INIT;

// (On a thread of its own: explorer's threads have their own apartments.)
DWORD WINAPI TurnLeftoverDndOffThreadProc(LPVOID) {
    const HRESULT init = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (GetUserIntValue(L"turnedDndOn", 0) && SetDoNotDisturb(false)) {
        SetUserIntValue(L"turnedDndOn", 0);
        IslandLog(L"The island stopped: \"Do not disturb\" turned back off");
    }
    if (SUCCEEDED(init)) {
        CoUninitialize();
    }
    return 0;
}

// Started again by explorer when the island's process crashed (Windows
// ended it with an error), since Windhawk starts it only as one of its own
// processes starts: at most kIslandRestarts times in kIslandRestartWindow
// seconds, so a crash at every start doesn't go round and round.
constexpr int kIslandRestarts = 3;
constexpr double kIslandRestartWindow = 600;

// Whether a process's exit code says it crashed: an NTSTATUS error (an
// exception, a stack overflow, a fail-fast). The island's own ends are
// ExitProcess(0) or (1), and Task Manager's is 1.
bool IslandProcessCrashed(DWORD exitCode) {
    return exitCode >= 0xC0000000;
}

// Whether one more start fits, given when the last kIslandRestarts were
// (0: none), and if so, notes it in the oldest one's place.
bool IslandRestartAllowed(double (&startedAt)[kIslandRestarts],
                          int* next,
                          double now) {
    double& oldest = startedAt[*next];
    if (oldest > 0 && now - oldest < kIslandRestartWindow) {
        return false;
    }
    oldest = now;
    *next = (*next + 1) % kIslandRestarts;
    return true;
}

// A process's integrity level (its mandatory label's RID), 0 if it can't
// be read.
DWORD ProcessIntegrityLevel(HANDLE process) {
    HANDLE token;
    if (!OpenProcessToken(process, TOKEN_QUERY, &token)) {
        return 0;
    }
    alignas(TOKEN_MANDATORY_LABEL) BYTE buffer[64];
    DWORD size;
    DWORD level = 0;
    if (GetTokenInformation(token, TokenIntegrityLevel, buffer, sizeof(buffer),
                            &size)) {
        PSID sid = ((TOKEN_MANDATORY_LABEL*)buffer)->Label.Sid;
        level = *GetSidSubAuthority(sid, *GetSidSubAuthorityCount(sid) - 1);
    }
    CloseHandle(token);
    return level;
}

// Whether the island's process may be started again if it crashes, read
// at its hello while it runs (the hello's sender is known only by its
// window's class): Windhawk's own image, at Explorer's integrity level (the
// one it would run at, started again by Explorer: an elevated one isn't).
// Its path then (`image`, which it was read as; empty when that failed), or
// empty. (On Windhawk 2.0 the island's process is windhawk-mod.exe, which
// Windhawk starts itself, with its own arguments: not started again here.)
std::wstring IslandRestartPath(PCWSTR image, HANDLE process) {
    if (_wcsicmp(PathFindFileName(image), L"windhawk.exe") != 0) {
        return {};
    }
    const DWORD theirs = ProcessIntegrityLevel(process);
    if (!theirs || theirs != ProcessIntegrityLevel(GetCurrentProcess())) {
        return {};
    }
    return image;
}

// The notice's thread, at most one, and what stops its waiting.
HANDLE g_crashNoticeThread;
HANDLE g_crashNoticeStop;

// Not over a full-screen game, a presentation or a full-screen app.
bool CrashNoticeMustWait() {
    QUERY_USER_NOTIFICATION_STATE state = QUNS_ACCEPTS_NOTIFICATIONS;
    return SUCCEEDED(SHQueryUserNotificationState(&state)) &&
           (state == QUNS_RUNNING_D3D_FULL_SCREEN ||
            state == QUNS_PRESENTATION_MODE || state == QUNS_BUSY);
}

// (The mod unloading meanwhile: the notice closes itself, so the unload,
// which waits for its thread, doesn't wait for the user.)
HRESULT CALLBACK IslandCrashNoticeProc(HWND hwnd,
                                       UINT message,
                                       WPARAM,
                                       LPARAM,
                                       LONG_PTR) {
    if (message == TDN_TIMER && g_unloading) {
        SendMessage(hwnd, TDM_CLICK_BUTTON, IDCLOSE, 0);
    }
    return S_OK;
}

// (It only tells: nothing is started from it. Turning the mod off and on
// is Windhawk's, which knows where it is and how it runs.)
DWORD WINAPI IslandCrashNoticeThreadProc(LPVOID parameter) {
    const DWORD exitCode = (DWORD)(ULONG_PTR)parameter;
    while (CrashNoticeMustWait()) {
        if (WaitForSingleObject(g_crashNoticeStop, 2000) != WAIT_TIMEOUT) {
            return 0;
        }
    }
    using TaskDialogIndirect_t =
        HRESULT(WINAPI*)(const TASKDIALOGCONFIG*, int*, int*, BOOL*);
    const HMODULE comctl = LoadLibraryEx(L"comctl32.dll", nullptr,
                                         LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto taskDialog =
        comctl ? (TaskDialogIndirect_t)GetProcAddress(comctl,
                                                      "TaskDialogIndirect")
               : nullptr;
    if (!taskDialog || g_unloading) {
        if (comctl) {
            FreeLibrary(comctl);
        }
        return 0;
    }
    WCHAR content[512];
    swprintf_s(content,
               Tr(L"It ended with an error (0x%08X). Turn the mod off and on "
                  L"in Windhawk to start it again.",
                  L"Ela terminou com um erro (0x%08X). Desligue e ligue o mod "
                  L"no Windhawk para iniciá-la de novo."),
               (unsigned)exitCode);
    TASKDIALOGCONFIG config{};
    config.cbSize = sizeof(config);
    config.dwFlags = TDF_ALLOW_DIALOG_CANCELLATION | TDF_CALLBACK_TIMER;
    config.dwCommonButtons = TDCBF_CLOSE_BUTTON;
    config.pszWindowTitle = L"Mac Island & Dock";
    config.pszMainIcon = TD_WARNING_ICON;
    config.pszMainInstruction =
        Tr(L"The island stopped working", L"A ilha parou de funcionar");
    config.pszContent = content;
    config.pfCallback = IslandCrashNoticeProc;
    taskDialog(&config, nullptr, nullptr, nullptr);
    FreeLibrary(comctl);
    return 0;
}

// Tells the island crashed and wasn't started again (on the wait's thread);
// one notice at a time.
void ShowIslandCrashNotice(DWORD exitCode) {
    if (g_unloading) {
        return;
    }
    if (g_crashNoticeThread) {
        if (WaitForSingleObject(g_crashNoticeThread, 0) == WAIT_TIMEOUT) {
            return;
        }
        CloseHandle(g_crashNoticeThread);
        g_crashNoticeThread = nullptr;
    }
    if (!g_crashNoticeStop) {
        g_crashNoticeStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    }
    g_crashNoticeThread =
        g_crashNoticeStop
            ? CreateThread(nullptr, 0, IslandCrashNoticeThreadProc,
                           (LPVOID)(ULONG_PTR)exitCode, 0, nullptr)
            : nullptr;
}

// (After StopWatchingIslandProcess: no new notice starts then.)
void StopIslandCrashNotice() {
    if (g_crashNoticeStop) {
        SetEvent(g_crashNoticeStop);
    }
    if (g_crashNoticeThread) {
        // (Its code is the mod's, so it ends before the mod unloads; its
        // window closes itself at its next timer tick.)
        JoinThread(g_crashNoticeThread);
    }
    if (g_crashNoticeStop) {
        CloseHandle(g_crashNoticeStop);
        g_crashNoticeStop = nullptr;
    }
}

// (On the wait's thread, see IslandProcessEndedCallback.)
void RestartCrashedIsland() {
    static double startedAt[kIslandRestarts];
    static int next;
    std::wstring path;
    DWORD exitCode = 0;
    AcquireSRWLockShared(&g_islandWatchLock);
    const bool known =
        g_islandProcess && GetExitCodeProcess(g_islandProcess, &exitCode);
    path = g_islandRestartPath;
    const bool fromWindhawk = g_islandFromWindhawk;
    ReleaseSRWLockShared(&g_islandWatchLock);
    // (A process that isn't Windhawk's is neither started nor told about.)
    if (!known || !fromWindhawk || !IslandProcessCrashed(exitCode)) {
        return;
    }
    // (Not started again from here: Windhawk 2.0's host, or an island run
    // at another level. Told, with how to start it again.)
    if (path.empty()) {
        IslandLog(L"The island crashed (%08X): told", (unsigned)exitCode);
        ShowIslandCrashNotice(exitCode);
        return;
    }
    if (!IslandRestartAllowed(startedAt, &next, NowSeconds())) {
        IslandLog(L"The island crashed again (%08X): left stopped",
                  (unsigned)exitCode);
        ShowIslandCrashNotice(exitCode);
        return;
    }
    WCHAR commandLine[MAX_PATH + 64];
    swprintf_s(commandLine, L"\"%s\" -tool-mod \"%s\"", path.c_str(),
               WH_MOD_ID);
    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };
    PROCESS_INFORMATION pi;
    // Launched as the tool mod snippet does (see Wh_ModAfterInit):
    // CreateProcessInternalW is the one Windhawk hooks to load the mod in the
    // new process (on ARM64, CreateProcessW may not go through the hook, and
    // Windhawk itself would start).
    using CreateProcessInternalW_t = BOOL(WINAPI*)(
        HANDLE hUserToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine,
        LPSECURITY_ATTRIBUTES lpProcessAttributes,
        LPSECURITY_ATTRIBUTES lpThreadAttributes, WINBOOL bInheritHandles,
        DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory,
        LPSTARTUPINFOW lpStartupInfo,
        LPPROCESS_INFORMATION lpProcessInformation,
        PHANDLE hRestrictedUserToken);
    HMODULE kernelModule = GetModuleHandle(L"kernelbase.dll");
    if (!kernelModule) {
        kernelModule = GetModuleHandle(L"kernel32.dll");
    }
    const auto createProcess =
        kernelModule ? (CreateProcessInternalW_t)GetProcAddress(
                           kernelModule, "CreateProcessInternalW")
                     : nullptr;
    // (The mod may have started unloading meanwhile: "Do not disturb" above
    // can take a moment.)
    if (g_unloading) {
        return;
    }
    if (!createProcess ||
        !createProcess(nullptr, path.c_str(), commandLine, nullptr, nullptr,
                       FALSE, NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si,
                       &pi, nullptr)) {
        IslandLog(L"The island crashed (%08X), starting it again failed",
                  (unsigned)exitCode);
        ShowIslandCrashNotice(exitCode);
        return;
    }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    IslandLog(L"The island crashed (%08X): started again", (unsigned)exitCode);
}

VOID CALLBACK IslandProcessEndedCallback(PVOID, BOOLEAN) {
    // A new version's island may still be starting (the old one's process
    // can end before the new one's is up): given a few seconds to take it
    // over. (In short steps: StopWatchingIslandProcess waits for this.)
    constexpr int kTakeOverSteps = 30;
    for (int step = 0; step < kTakeOverSteps; step++) {
        if (g_unloading || IslandProcessRunning()) {
            return;
        }
        Sleep(100);
    }
    if (g_unloading || IslandProcessRunning()) {
        return;
    }
    TurnLeftoverDndOffThreadProc(nullptr);
    RestartCrashedIsland();
}

// The explorer.exe part unloading (the mod turned off or removed) while no
// island's process runs (it ended without turning "Do not disturb" back off,
// and didn't start again): turned back off here, since nothing else would.
// Not while the island's process is still ending (it releases its mutex
// first, see WhTool_ModUninit): it turns it off itself, or hands it to a new
// version's. Only by the taskbar's explorer.exe (the one the island talks
// to): another one (a folder window's) never knew the island's process.
void RestoreDndWithoutIsland() {
    if (!OwnsTaskbar() || !GetUserIntValue(L"turnedDndOn", 0) ||
        IslandProcessRunning()) {
        return;
    }
    AcquireSRWLockShared(&g_islandWatchLock);
    const bool ending = g_islandProcess &&
                        WaitForSingleObject(g_islandProcess, 0) == WAIT_TIMEOUT;
    ReleaseSRWLockShared(&g_islandWatchLock);
    if (ending) {
        return;
    }
    if (HANDLE thread = CreateThread(nullptr, 0, TurnLeftoverDndOffThreadProc,
                                     nullptr, 0, nullptr)) {
        // (Its code is the mod's, so it ends before the mod unloads.)
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

void StopWatchingIslandProcess() {
    AcquireSRWLockExclusive(&g_islandWatchLock);
    HANDLE wait = g_islandProcessWait;
    HANDLE process = g_islandProcess;
    g_islandProcessWait = nullptr;
    g_islandProcess = nullptr;
    g_islandProcessId = 0;
    g_islandRestartPath.clear();
    g_islandFromWindhawk = false;
    ReleaseSRWLockExclusive(&g_islandWatchLock);
    if (wait) {
        // Waits for a callback that's running.
        UnregisterWaitEx(wait, INVALID_HANDLE_VALUE);
    }
    if (process) {
        CloseHandle(process);
    }
}

// On the taskbar's thread.
void WatchIslandProcess(HWND island) {
    DWORD processId = 0;
    GetWindowThreadProcessId(island, &processId);
    AcquireSRWLockShared(&g_islandWatchLock);
    const bool watching = processId == g_islandProcessId;
    ReleaseSRWLockShared(&g_islandWatchLock);
    if (!processId || watching) {
        return;
    }
    StopWatchingIslandProcess();
    // (Its exit code and path too: started again if it crashed. If that
    // can't be had, only its end, as before: no restart then.)
    HANDLE process = OpenProcess(
        SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!process) {
        process = OpenProcess(SYNCHRONIZE, FALSE, processId);
    }
    if (!process) {
        return;
    }
    WCHAR image[MAX_PATH];
    DWORD imageSize = ARRAYSIZE(image);
    if (!QueryFullProcessImageName(process, 0, image, &imageSize)) {
        image[0] = L'\0';
    }
    std::wstring restartPath = IslandRestartPath(image, process);
    const PCWSTR name = PathFindFileName(image);
    const bool fromWindhawk = _wcsicmp(name, L"windhawk.exe") == 0 ||
                              _wcsnicmp(name, L"windhawk-mod", 12) == 0;
    HANDLE wait = nullptr;
    if (!RegisterWaitForSingleObject(
            &wait, process, IslandProcessEndedCallback, nullptr, INFINITE,
            WT_EXECUTEONLYONCE | WT_EXECUTELONGFUNCTION)) {
        CloseHandle(process);
        return;
    }
    AcquireSRWLockExclusive(&g_islandWatchLock);
    g_islandProcess = process;
    g_islandProcessWait = wait;
    g_islandProcessId = processId;
    g_islandRestartPath = std::move(restartPath);
    g_islandFromWindhawk = fromWindhawk;
    ReleaseSRWLockExclusive(&g_islandWatchLock);
}

// A button pressed: it goes down quickly (staying down while held), and once
// all the way down, springs back with a little overshoot. Timed rather than a
// spring, so even a quick click shows the whole press.
constexpr double kPressDown = 0.09;
constexpr double kPressBack = 0.42;

struct PressAnimation {
    // What's pressed (an item or a part, as a number), or 0.
    int target = 0;
    bool held = false;
    double start = 0;
    double releaseAt = 0;

    void Press(int what) {
        target = what;
        held = true;
        start = NowSeconds();
    }
    void Release() {
        if (!held) {
            return;
        }
        held = false;
        releaseAt = std::max(NowSeconds(), start + kPressDown);
    }
    // From 0 (up) to 1 (down); a bit under 0 while springing back.
    double Amount(double now) const {
        const double downSeconds = AnimationSeconds(kPressDown, true);
        const double backSeconds = AnimationSeconds(kPressBack, true);
        if (!target || downSeconds <= 0) {
            return 0;
        }
        const double down = std::min((now - start) / downSeconds, 1.0);
        const double eased = 1 - (1 - down) * (1 - down) * (1 - down);
        if (held || now < releaseAt) {
            return eased;
        }
        const double back = (now - releaseAt) / backSeconds;
        return back >= 1 ? 0 : 1 - SpringOut(back);
    }
    // Returns true while it moves (and forgets it when done).
    bool Animate(double now) {
        if (!target) {
            return false;
        }
        if (!held && now >= releaseAt + AnimationSeconds(kPressBack, true)) {
            target = 0;
        }
        return true;
    }
};

// Opening things bounces a little; closing doesn't.
constexpr double kBounceDamping = 0.72;
constexpr double kOpenSeconds = 0.42;
constexpr double kCloseSeconds = 0.26;
// A panel opening out of the pill: sideways quick, then downwards a moment
// later, a bit softer, straight to its size (no overshoot). Closing goes back
// the same way. (The banner and the tray list still bounce a little.)
constexpr double kPanelOpenDamping = 1.0;
constexpr double kPanelWidthSeconds = 0.55;
constexpr double kPanelWidthDamping = 0.62;
constexpr double kPanelHeightSeconds = 0.65;
constexpr double kPanelHeightDelay = 0.05;
constexpr double kPanelCloseSeconds = 0.42;
// How far down it has to be for its contents to show (they fade in after).
constexpr float kPanelContentsFrom = 0.45f;
// The island opening out of its dot, and closing back into it.
constexpr double kAppearSeconds = 1.25;
constexpr double kDisappearSeconds = 0.95;
// The pill's corners, opened into a panel.
constexpr float kIslandPanelRadius = 26;
// How much of their radius the panels' and the banner's corners keep: as
// round as the pill's (islandPillCorners, in %; the bar's and the notches'
// have their own look).
int NotchCountWanted();
float PanelCornerShare() {
    return g_settings.islandBar || NotchCountWanted() > 0
               ? 1.0f
               : g_settings.islandPillCorners / 100.0f;
}
// A new notification in the pill: its size, and how long it stays.
constexpr float kBannerWidth = 380;
constexpr float kBannerHeight = 70;
// Live activities (islandLiveActivities), in the banner's units: the height
// of a system alert, of a compact notification and of the cards of the music,
// a timer and a download (see Island::BannerBaseHeight).
constexpr float kActivityAlertHeight = 56;
constexpr float kActivityNoticeHeight = 50;
constexpr float kCardMediaHeight = 184;
// A card is as wide as the pill, at most this wide (DIPs): a wide pill or
// the Bar doesn't stretch it (see Island::BannerRect).
constexpr float kActivityCardMost = 440;
constexpr float kCardTimerHeight = 112;
constexpr float kCardDownloadHeight = 86;
// The mouse resting on a live item this long opens its card; an open card is
// looked at this often (its figures, and whether the mouse is away) and goes
// once the mouse has been away this long (see Island::ActivityTick).
constexpr UINT_PTR kActivityDwellTimerId = 100;
constexpr UINT kActivityDwellMs = 500;
constexpr UINT_PTR kActivityTickTimerId = 101;
constexpr UINT kActivityTickMs = 200;
constexpr double kActivityAwaySeconds = 0.6;
// A window of its own: its title bar's height (at 96 DPI), room for
// Windows' caption buttons (see Panel::CaptionHeight).
constexpr int kCaptionHeight = 32;

// The island's settings bubble (see Island::ShowGearBubble): its size and
// gap from the pill, and how long it takes to come out, stays, stays after
// the mouse leaves it, and takes to go.
constexpr float kGearBubbleWidth = 46;
constexpr float kGearBubbleHeight = 30;
constexpr float kGearBubbleGap = 6;
constexpr double kGearBubbleIn = 0.4;
constexpr double kGearBubbleStay = 4;
constexpr double kGearBubbleLinger = 1.5;
constexpr double kGearBubbleOut = 0.25;
// The icon's name under the mouse (see Island::ShowTrayTip): how long it
// takes to grow in and to fade.
constexpr double kTipIn = 0.3;
constexpr double kTipOut = 0.15;
// The row with the reply box and "Open", shown under the mouse.
constexpr float kBannerReplyHeight = 46;
// How long a banner stays, in seconds (islandBannerTime; 5 by default, see
// kBannerTimeNormal), for those going away by themselves.
constexpr int kBannerTimes[] = {3, 5, 8, 12, 20};
constexpr int kBannerTimeNormal = 1;
UINT BannerShownMs() {
    return (UINT)kBannerTimes[std::clamp(g_settings.islandBannerTime, 0,
                                         (int)std::size(kBannerTimes) - 1)] *
           1000;
}
constexpr UINT_PTR kBannerTimerId = 3;
constexpr UINT_PTR kTrayCloseTimerId = 4;
constexpr UINT_PTR kTipTimerId = 5;
constexpr UINT_PTR kTrayAppTimerId = 6;
constexpr UINT_PTR kMediaTimerId = 7;
// A tray icon's pin shows after the mouse stays on it this long, so it isn't
// clicked by accident; it then grows in.
constexpr UINT_PTR kPinTimerId = 8;
// A Windows banner hidden right away is put back if the pill hasn't shown the
// notification by then (see OnWindowsBanner).
constexpr UINT_PTR kBannerRestoreTimerId = 9;
constexpr UINT kBannerRestoreMs = 1500;
// After a banner goes, the next waiting one (see m_waitingToasts) comes this
// much later.
constexpr UINT_PTR kBannerNextTimerId = 10;
constexpr UINT kBannerNextMs = 600;
// The notifications kept for the pill while a panel is open, at most.
constexpr size_t kMaxWaitingToasts = 8;
// A call's, an alarm's or a reminder's sound waits this long for Windows'
// own (see Island::QueueUrgentSound), and rings at most this long.
constexpr UINT_PTR kUrgentSoundTimerId = 11;
constexpr UINT kUrgentSoundWaitMs = 1000;
constexpr UINT_PTR kUrgentSoundStopTimerId = 12;
// The weather, measured again.
constexpr UINT_PTR kWeatherTimerId = 14;
// The weather asked again soon, when the service didn't answer (offline at
// startup, for example).
constexpr UINT_PTR kWeatherRetryTimerId = 16;
// The network checked again while it's connecting, and its glyph moving
// meanwhile (a few frames a second, not the whole animation loop).
constexpr UINT_PTR kNetworkTimerId = 17;
constexpr UINT_PTR kNetworkFrameTimerId = 18;
constexpr UINT kNetworkFrameMs = 80;
// Updates, looked for again.
constexpr UINT_PTR kUpdatesTimerId = 15;
// Where the mouse is, checked this often while the island follows it (several
// monitors only).
constexpr UINT_PTR kMonitorTimerId = 20;
// Shift and the wheel on the profiles' button or the volume: the profile or
// the output chosen is applied once Shift is let go, checked this often (see
// Island::StepShiftChoice).
constexpr UINT_PTR kShiftStepTimerId = 21;
constexpr UINT kShiftStepCheckMs = 40;
// The clipboard was busy as it changed: read again this much later (see
// Island::OnClipboardChanged).
constexpr UINT_PTR kClipboardTimerId = 22;
constexpr UINT kClipboardRetryMs = 100;
// A one-time code copied (see Island::CopyCode): with the clipboard busy,
// tried again this much later, up to this many times; "Copied" shown this
// long.
constexpr UINT_PTR kCodeTimerId = 0xC0DE;
constexpr UINT kCodeRetryMs = 80;
constexpr int kCodeCopyTries = 5;
constexpr UINT kCodeCopiedMs = 1800;
// Hiding as its line while the mouse is away: checked this often, and it
// goes this long after the mouse left (see Island::CheckAutoHide).
constexpr UINT_PTR kAutoHideTimerId = 23;
constexpr UINT kAutoHideCheckMs = 120;
// How long the minimized line stays before it fades away (islandLineFade,
// 0 never), and how long it takes.
constexpr int kLineFadeSeconds[] = {0, 30, 120, 600};
// The bar's inner corners (islandBarInnerCorners), in DIPs.
constexpr float kBarInnerCornerRadii[] = {0, 8, 14, 22};
// The banner's size and width in % (islandBannerSize, islandBannerWidth;
// 100 by default), and its corners' roundness in % of the panels'
// (islandBannerCorners).
constexpr int kBannerSizes[] = {50, 75, 100, 125, 150, 200};
// How many files the shelf keeps (islandShelfLimit): the oldest goes as a
// new one comes.
constexpr int kShelfLimits[] = {5, 10, 20, 30};
constexpr int kShelfLimitNormal = 1;
constexpr int kBannerSizeNormal = 2;
constexpr PCWSTR kBannerSizeNames[] = {L"50%",  L"75%",  L"100%",
                                       L"125%", L"150%", L"200%"};
constexpr int kBannerWidths[] = {80, 100, 130, 160};
constexpr int kBannerWidthNormal = 1;
constexpr int kBannerCornerShares[] = {100, 50, 0};
// Its places: out of the pill, or one of 9 points of the screen.
constexpr int kBannerPlaces = 10;
constexpr double kLineFadeOutSeconds = 2.0;
// The apps' windows changed, as Windows tells the main island (see
// Island::UpdateWindowEvents): counted, so the windows in an island's way
// (islandHideWhen, islandHideClock) are looked at again only after a change.
// (On the islands' thread only.)
unsigned g_windowEvents = 0;

void CALLBACK WindowEventsProc(HWINEVENTHOOK,
                               DWORD,
                               HWND hWnd,
                               LONG idObject,
                               LONG idChild,
                               DWORD,
                               DWORD) {
    if (IsWindowEventForApp(hWnd, idObject, idChild)) {
        g_windowEvents++;
    }
}

// The last look for an app's window in an island's way (see
// WindowInTheWayProc): whether the windows have to be looked at again for
// this search (Windows told a change, or it's for another place).
struct WayLook {
    bool done = false;
    unsigned events = 0;
    HMONITOR monitor = nullptr;
    RECT place{};
    bool maximizedOnly = false;
};

bool WayLookStale(WayLook& look, const WindowInTheWaySearch& search) {
    const bool stale = !look.done || look.events != g_windowEvents ||
                       look.monitor != search.monitor ||
                       !EqualRect(&look.place, &search.place) ||
                       look.maximizedOnly != search.maximizedOnly;
    look = {true, g_windowEvents, search.monitor, search.place,
            search.maximizedOnly};
    return stale;
}

// The profile in use saved this long after its settings last changed (see
// SaveActiveProfileSoon).
constexpr UINT_PTR kProfileSaveTimerId = 24;
constexpr UINT kProfileSaveMs = 800;
// What's playing's app asked to come back from the tray (its cover
// clicked): looked for this often, for this long, before it's started by
// its ID (see Island::WatchMediaAppOpen).
constexpr UINT_PTR kMediaOpenTimerId = 26;
constexpr UINT kMediaOpenCheckMs = 100;
constexpr double kMediaOpenSeconds = 1;
// Files held on the folders' item while dragged: its panel opens; and a
// moment after they left the item (gone to the panel, or not).
constexpr UINT_PTR kFoldersDropTimerId = 27;
constexpr UINT_PTR kFoldersDragLeftTimerId = 28;
constexpr UINT kFoldersDragLeftMs = 300;
constexpr UINT kMonitorCheckMs = 250;
// How far the island stays open while it glides to another monitor (its
// dot, see Island::AppearFade).
constexpr double kMoveDot = 0.2;
// The island restarted again after a lost drawing device, while the driver
// may still be installing (at most this often).
constexpr UINT_PTR kDeviceRetryTimerId = 19;
constexpr double kDeviceRetrySeconds = 2;
// Every glass made again this long after the island starts, then after each
// next wait (see RenewAllGlass): at sign-in, Windows may not be ready for
// its blur in the first moments.
constexpr UINT_PTR kGlassRenewTimerId = 29;
// The network's speed measured again (see Island::OnNetSpeedTimer), and the
// Recycle Bin counted again a moment after Windows says it changed (many
// changes at once, like a folder deleted, count once).
constexpr UINT_PTR kNetSpeedTimerId = 50;
constexpr UINT kNetSpeedMs = 1000;
constexpr UINT_PTR kRecycleTimerId = 51;
// The AI agents' limits: the islands laid out again each minute (see
// Island::OnAiUsageMinute).
constexpr UINT_PTR kAiUsageTimerId = 59;
constexpr UINT kRecycleSettleMs = 600;
// A count or a watch that failed (Windows not ready yet, right after the PC
// starts, #7048): tried again this long after.
constexpr UINT kRecycleRetryMs = 10000;
// Right after the PC starts or wakes, Windows may count the bin before
// every drive is ready, and a watch made then may never be told (the item
// kept the first count, Discord): watched and counted again after each of
// these delays from the island's start (whenever it starts: with Fast
// startup the PC's own uptime doesn't begin again) or a wake (see
// Island::OnRecycleCounted).
constexpr UINT kRecycleWarmupMs[] = {20000, 60000, 180000};
// The folded apps go back into their arrow (see Island::OpenFoldedApps).
constexpr UINT_PTR kAppsFoldTimerId = 52;
constexpr UINT kAppsFoldMs = 1200;
// The visualizer reads the sound this often while something plays (see
// Island::StepVisualizer).
constexpr double kVizStepSeconds = 1.0 / 30;
