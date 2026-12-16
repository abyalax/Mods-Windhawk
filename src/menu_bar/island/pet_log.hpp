#pragma once
void Island::ReleaseWindowsBanner() {
    m_stackTakeover = false;
    if (m_stackHidden) {
        RestoreWindowsBanner();
    }
    for (HWINEVENTHOOK* hook :
         {&m_bannerHook, &m_bannerMoveHook, &m_foregroundHook}) {
        if (*hook) {
            UnhookWinEvent(*hook);
            *hook = nullptr;
        }
    }
}

void Island::Destroy() {
    // A tray icon held on it or over it: let go (its window, about to go,
    // loses the mouse with nothing held).
    if (g_trayDrag.owner == this || g_trayDrag.drop.island == this) {
        g_trayDrag = {};
    }
    if (g_groupDrag.owner == this || g_groupDrag.island == this) {
        g_groupDrag = {};
    }
    // A Windows banner moved off screen (one could be ringing) comes back
    // first, before the waits below. Only the main island takes it over.
    ReleaseWindowsBanner();
    if (m_main) {
        g_windowsBanner = nullptr;
        if (m_profileSavePending) {
            SaveActiveProfile();
        }
        StopTrayPlacesSender();
        UpdateWindowsQuiet(false);
        g_islandWnd = nullptr;
    } else if (m_profileSavePending) {
        // (Its own changes, see SaveOwnProfile.)
        SaveOwnProfile(false);
    }
    if (g_trayIsland == this) {
        g_trayIsland = nullptr;
    }
    StopUrgentSound();
    // (An alarm's sound repeats on its own: it'd go on after the island,
    // with nothing left to stop it.)
    if (m_main) {
        StopAlarmSound();
    }
    FreeSoundPlayer();
    WaitForToastActivations();
    if (m_hwnd) {
        KillTimer(m_hwnd, kBannerTimerId);
        KillTimer(m_hwnd, kBannerClickTimerId);
        KillTimer(m_hwnd, kMediaTimerId);
        KillTimer(m_hwnd, kEyesTimerId);
        KillTimer(m_hwnd, kToothlessEyesTimerId);
        KillTimer(m_hwnd, kToothlessPetEyesTimerId);
        KillTimer(m_hwnd, kSongTimerId);
    }
    if (m_bannerWnd) {
        DestroyWindow(m_bannerWnd);
        m_bannerWnd = nullptr;
    }
    StopCareWatch();
    StopStatusWatch();
    if (m_main) {
        g_lyricsStop = true;
        CancelHttps(&g_lyricsCancel);
        StopMediaWatch();
        StopUsageWatch();
    }
    // Everything waited for below is told to stop first, so the waits run
    // together.
    if (m_updatesStop) {
        SetEvent(m_updatesStop);
    }
    if (m_bannerReadStop) {
        SetEvent(m_bannerReadStop);
    }
    if (m_weatherThread) {
        // The requests give up after a few seconds, and the location it may
        // be waiting for is canceled (g_weatherStop), so this is short; the
        // limit is for a network call that doesn't give up.
        g_weatherStop = true;
        WaitForSingleObject(m_weatherThread, 20000);
        CloseHandle(m_weatherThread);
        m_weatherThread = nullptr;
    }
    // (They hold the brightness job too.)
    m_brightnessJob->notify = nullptr;
    JoinOwningThreads(m_brightnessThreads, 5000);
    // (A headset's battery being read: a second or two at most.)
    JoinOwningThreads(m_bluetoothThreads, 5000);
    if (m_main) {
        StopWifiProfileRead();
    }
    // The lyrics worker shares its cache and stop flag: finish before restart
    // (at once: its request was closed above).
    if (m_lyricsThread) {
        g_lyricsStop = true;
        JoinThread(m_lyricsThread);
    }
    for (HANDLE thread : m_updatesThreads) {
        WaitForSingleObject(thread, 10000);
        CloseHandle(thread);
    }
    m_updatesThreads.clear();
    if (m_updatesStop) {
        CloseHandle(m_updatesStop);
        m_updatesStop = nullptr;
    }
    for (Panel* panel : Panels()) {
        panel->Destroy();
    }
    if (m_settingsWindow.Window()) {
        if (m_settingsWindow.IsOpen() && !g_unloading) {
            SettingsWindowState state;
            state.at = NowSeconds();
            state.device = m_main ? L"" : OwnDevice();
            m_settingsWindow.KeepWindowState(&state);
            std::erase_if(g_settingsWindowStates,
                          [&](const SettingsWindowState& kept) {
                              return kept.device == state.device;
                          });
            g_settingsWindowStates.push_back(std::move(state));
        }
        m_settingsWindow.Destroy();
    }
    // (After the panels and the settings: closing them ends a shortcut
    // recording, which would start the keyboard hook again. Nothing wanted
    // anymore, so another island going after this one doesn't either.)
    if (m_main) {
        g_shortcutKeys = 0;
        g_shortcutRecording = false;
        StopShortcutKeys();
    }
    // (The reads of Windows banners only read them.)
    for (HANDLE thread : m_bannerReadThreads) {
        WaitForSingleObject(thread, 10000);
        CloseHandle(thread);
    }
    m_bannerReadThreads.clear();
    if (m_bannerReadStop) {
        CloseHandle(m_bannerReadStop);
        m_bannerReadStop = nullptr;
    }
    AcquireSRWLockExclusive(&g_windowsBannerReadsLock);
    g_windowsBannerReads.clear();
    ReleaseSRWLockExclusive(&g_windowsBannerReadsLock);
    StopWatchingTrayAppWindows();
    m_trayIcons.clear();
    m_trayBitmaps.clear();
    if (m_appBar) {
        APPBARDATA data{sizeof(data)};
        data.hWnd = m_hwnd;
        SHAppBarMessage(ABM_REMOVE, &data);
        m_appBar = false;
    }
    if (m_clipboardWatched) {
        RemoveClipboardFormatListener(m_hwnd);
        m_clipboardWatched = false;
    }
    for (HWINEVENTHOOK& hook : m_inputMethodHooks) {
        if (hook) {
            UnhookWinEvent(hook);
            hook = nullptr;
        }
    }
    StopInputMethodThread();
    StopDesktopsWatch();
    StopWorldClocksWatch();
    StopAiUsageWatch();
    StopWindowEvents();
    StopKomorebiWatch();
    StopGlazeWatch();
    StopGlazeCommand();
    if (m_recycleNotify) {
        SHChangeNotifyDeregister(m_recycleNotify);
        m_recycleNotify = 0;
    }
    if (m_hwnd) {
        KillTimer(m_hwnd, kNetSpeedTimerId);
        KillTimer(m_hwnd, kRecycleTimerId);
    }
    // (They own their jobs: one still busy, on a sleeping network drive, a
    // drive slow to answer or an app slow to make its copy, is let go.)
    for (HANDLE* thread : {&m_wallpaperThread, &m_wallpaperListThread,
                           &m_driveThread, &m_recycleThread,
                           &m_clipboardThread}) {
        if (*thread) {
            WaitForSingleObject(*thread, 5000);
            CloseHandle(*thread);
            *thread = nullptr;
        }
    }
    MSG listed;
    while (m_hwnd && PeekMessage(&listed, m_hwnd, WM_APP_WALLPAPER_LIST,
                                 WM_APP_WALLPAPER_LIST, PM_REMOVE)) {
        delete (WallpaperListJob*)listed.lParam;
    }
    while (m_hwnd && PeekMessage(&listed, m_hwnd, WM_APP_CLIPBOARD_READ,
                                 WM_APP_CLIPBOARD_READ, PM_REMOVE)) {
        delete (ClipboardRead*)listed.lParam;
    }
    if (m_main) {
        StopPrivacyWatch();
    }
    for (HWND* window :
         {&m_petWnd, &m_bubbleWnd, &m_glassStrip, &m_tipWnd}) {
        if (*window) {
            DestroyWindow(*window);
            *window = nullptr;
        }
    }
    m_liquid.Destroy();
    m_bubbleCanvas.Destroy();
    m_tipCanvas.Destroy();
    m_tipLayout = nullptr;
    m_tipShownAt = m_tipHideAt = 0;
    m_tipDrawnKey.clear();
    m_barBlurred = false;
    if (m_hwnd) {
        m_drop.Revoke();
        KillTimer(m_hwnd, kFoldersDropTimerId);
        KillTimer(m_hwnd, kFoldersDragLeftTimerId);
        KillTimer(m_hwnd, kIslandTimerId);
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    m_canvas.Destroy();
    if (m_wlan) {
        WlanCloseHandle(m_wlan, nullptr);
        m_wlan = nullptr;
    }
}

// The bar's strip; for the pill keeping its room, a strip along the edge its
// place is at (its own place, not an app's: windows don't change size as
// apps come to the front), as deep as the pill and its distance from the
// edge twice. None while it's away from the edges or minimized. Told to the
// system only when it changes (or when asked again).
void Island::SetAppBarPosition(bool force) {
    if (!m_appBar) {
        return;
    }
    UINT edge = ABE_TOP;
    // (The bar's window is taller while it shows a banner; on a side, its
    // strip is as wide as the bar.)
    int thickness = (int)std::ceil(m_pill.bottom - m_pill.top);
    if (m_bar && m_vertical) {
        edge = m_sideLeft ? ABE_LEFT : ABE_RIGHT;
        thickness = (int)std::ceil(m_pill.right - m_pill.left);
    }
    if (m_notch >= 0) {
        // The notches: their height, while one isn't a line.
        edge = ABE_TOP;
        thickness = 0;
        const std::vector<Island*> notches = NotchSet();
        if (!g_settings.islandAutoHide &&
            std::any_of(
                notches.begin(), notches.end(),
                [](const Island* notch) { return !notch->m_minimized; })) {
            thickness =
                (int)std::lround(kPillHeight * PillHeightScale() * m_scale);
        }
    } else if (!m_bar) {
        const IslandPlace& place = g_islandPlace;
        const bool upright = g_settings.islandVerticalSides &&
                             (place.x < 0.001 || place.x > 0.999) &&
                             place.y > 0.001 && place.y < 0.999;
        edge = upright ? (place.x < 0.5 ? ABE_LEFT : ABE_RIGHT)
               : place.y > 0.5 ? ABE_BOTTOM
                               : ABE_TOP;
        thickness = 0;
        if (MinimizableAt(place) && !m_minimized &&
            !g_settings.islandAutoHide) {
            const float across = (upright ? kVerticalPillWidth : kPillHeight) *
                                 PillHeightScale() * m_scale;
            thickness = (int)std::lround(across + GapShown() * m_dpiScale * 2);
        }
    }
    // (A hidden bar gives its strip back, and so does one that hides as its
    // line: it shows over the windows, like the taskbar hiding itself.)
    if (m_bar && (m_barHidden || BarHidesToLine())) {
        thickness = 0;
    }
    if (!force && edge == m_appBarEdge && thickness == m_appBarThickness &&
        EqualRect(&m_monitor, &m_appBarMonitor)) {
        return;
    }
    // Another edge: the strip is told again from the start (ABM_SETPOS on a
    // new edge kept the old strip out of the work area too: the bar moved
    // from the top to a side reserved both).
    if (edge != m_appBarEdge) {
        APPBARDATA data{sizeof(data)};
        data.hWnd = m_hwnd;
        SHAppBarMessage(ABM_REMOVE, &data);
        data.uCallbackMessage = WM_APP_APPBAR;
        if (!SHAppBarMessage(ABM_NEW, &data)) {
            m_appBar = false;
            return;
        }
    }
    m_appBarEdge = edge;
    m_appBarThickness = thickness;
    m_appBarMonitor = m_monitor;
    auto fit = [&](RECT* rc) {
        switch (edge) {
            case ABE_BOTTOM:
                rc->top = rc->bottom - thickness;
                break;
            case ABE_LEFT:
                rc->right = rc->left + thickness;
                break;
            case ABE_RIGHT:
                rc->left = rc->right - thickness;
                break;
            default:
                rc->bottom = rc->top + thickness;
                break;
        }
    };
    APPBARDATA data{sizeof(data)};
    data.hWnd = m_hwnd;
    data.uEdge = edge;
    data.rc = m_monitor;
    fit(&data.rc);
    SHAppBarMessage(ABM_QUERYPOS, &data);
    fit(&data.rc);
    SHAppBarMessage(ABM_SETPOS, &data);
    m_appBarRect = data.rc;
    UpdateGlass();
}

// The bar reserves its strip at the top of the screen, like the taskbar
// does at the bottom; the pill keeping its room, a strip along its edge.
// Told to the system when the island starts, and again when the taskbar
// starts (a new one knows no strips; at sign-in the island may start before
// the taskbar is ready). One that knows it already says no, and its place
// is only told again.
void Island::RegisterAppBar() {
    if ((!m_bar && !g_settings.islandReserve) || m_notchBase) {
        return;
    }
    APPBARDATA data{sizeof(data)};
    data.hWnd = m_hwnd;
    data.uCallbackMessage = WM_APP_APPBAR;
    if (SHAppBarMessage(ABM_NEW, &data)) {
        m_appBar = true;
    } else if (!m_appBar) {
        return;
    }
    SetAppBarPosition(true);
}

// The work area changed: when the strip is inside it (the taskbar, still
// starting, set it without the strip, or didn't take it yet), maximized
// windows would go under the bar, so it's told again. A few times in a row
// at most, so a system that doesn't keep it can't make it loop.
void Island::CheckAppBarRoom() {
    if ((!m_bar && !g_settings.islandReserve) || m_notchBase) {
        m_appBarRetries = 0;
        return;
    }
    if (m_appBar) {
        MONITORINFO info{sizeof(info)};
        RECT overlap;
        if (m_appBarThickness <= 0 ||
            !GetMonitorInfo(
                MonitorFromRect(&m_appBarRect, MONITOR_DEFAULTTONEAREST),
                &info) ||
            !IntersectRect(&overlap, &info.rcWork, &m_appBarRect)) {
            m_appBarRetries = 0;
            return;
        }
    }
    if (m_appBarRetries < 3) {
        m_appBarRetries++;
        RegisterAppBar();
    }
}

// The automatic colors (this island's: maybe its monitor's own) turn with
// Windows' mode, switched here or elsewhere: light ones in light mode (dark
// ones for the inverted).
void Island::FollowWindowsMode() {
    const bool inverted = g_themeIndex == (int)ThemeId::AutoInverted;
    if ((g_themeIndex == (int)ThemeId::Auto || inverted) &&
        (g_themeTarget.light > 0.5f) != (inverted == IsDarkMode())) {
        ApplyThemeIndex(true);
        StartAnimating();
    }
}

void Island::UpdateAutoHide() {
    if (!m_hwnd) {
        return;
    }
    m_autoHideAwaySince = 0;
    // The Bar's line gone (turned off, or another profile's options): a Bar
    // hidden to it comes back, or nothing could bring it back.
    {
        const bool line = BarHidesToLine();
        const bool lost = m_barLineWas && !line && m_barHidden &&
                          !g_settings.islandHideClock && !PetOnLine();
        m_barLineWas = line;
        if (lost) {
            SetBarHidden(false);
            return;
        }
    }
    // (Notches hiding together: the one with the bell watches them all.)
    // (The Bar hidden showing only the clock: the mouse on it and the
    // windows under it, see CheckAutoHide.)
    // (Or the see-through bar looking for a maximized window: looked at again
    // now, the option may have just been turned on.)
    m_barClearLook.done = false;
    if ((g_settings.islandAutoHide && !m_bar &&
         !(m_notchBase && !g_settings.islandNotchEach)) ||
        (m_bar && m_barHidden && BarHiddenShows()) || BarHidesToLine() ||
        (g_settings.islandBarClearDesktop && BarClearOption())) {
        SetTimer(m_hwnd, kAutoHideTimerId, kAutoHideCheckMs, nullptr);
    } else {
        KillTimer(m_hwnd, kAutoHideTimerId);
    }
    SetAppBarPosition();
    UpdateWindowEvents();
}

bool Island::AutoHideDue(bool held) {
    if (held) {
        m_autoHideAwaySince = 0;
        return false;
    }
    const double now = NowSeconds();
    if (!m_autoHideAwaySince) {
        m_autoHideAwaySince = now;
        return false;
    }
    if (now - m_autoHideAwaySince < g_settings.islandAutoHideDelay / 10.0) {
        return false;
    }
    m_autoHideAwaySince = 0;
    return true;
}

// Open while the mouse is on it (or a panel, a notification or a drag is
// going on); its line a moment after the mouse leaves; open again as the
// mouse reaches the line (the mouse is only told to the island over what
// it draws: the line and its strip).
void Island::CheckAutoHide() {
    // The Bar hidden showing only the clock: back as the mouse reaches it,
    // like the line; gone while a window is under it.
    if (m_bar) {
        CheckBarClearWindow();
        if (m_barHidden && BarHiddenShows()) {
            // (With a click instead, see islandLineClick and OnClick. Not
            // while it is still closing into the line: the mouse that hid it
            // is on it.)
            const bool closed =
                !BarHidesToLine() || std::max(m_hiddenClock, m_barLine) > 0.5;
            if (m_hover == IslandItem::Line && !g_settings.islandLineClick &&
                closed) {
                SetBarHidden(false);
                return;
            }
            if (g_settings.islandHideClock) {
                const bool covered = m_hiddenClockCovered;
                if (HiddenClockCovered() != covered) {
                    CheckShown();
                    StartAnimating();
                }
            }
            // The window gone, when it hid by itself for it (islandHideWhen).
            if (BarHidesToLine() && m_barAutoHidden && SmartHideOn() &&
                !WindowInTheWay()) {
                SetBarHidden(false);
            }
        } else if (!m_barHidden && BarHidesToLine()) {
            CheckBarAutoHide();
        }
        return;
    }
    // (Notches hiding together: the bell's one watches them all.)
    const bool together = m_notch >= 0 && !g_settings.islandNotchEach;
    if (!g_settings.islandAutoHide || m_bar ||
        !MinimizableAt(CurrentPlace()) || (together && m_notchBase)) {
        return;
    }
    const std::vector<Island*> set =
        together ? NotchSet() : std::vector<Island*>{this};
    // Only while a window is in its way (islandHideWhen): shown on the
    // desktop.
    const bool smart = SmartHideOn();
    const bool inTheWay = smart && WindowInTheWay();
    if (m_minimized) {
        // (Notches hiding together: any one's line brings them all back.)
        // (With a click instead, islandLineClick: it only grows under the
        // mouse, see OnClick.)
        for (Island* island : set) {
            if (island->m_hover == IslandItem::Line &&
                !g_settings.islandLineClick) {
                SetMinimized(false, false);
                return;
            }
        }
        // Only the clock (islandHideClock): the line while a window is
        // under it.
        if (g_settings.islandHideClock && m_autoHidden) {
            HiddenClockCovered();
        }
        if (HiddenClockWanted() != m_hiddenClockWanted) {
            m_hiddenClockWanted = HiddenClockWanted();
            StartAnimating();
        }
        // The window gone: back, when it hid by itself (the user's
        // minimizing stays).
        if (smart && m_autoHidden && !inTheWay) {
            SetMinimized(false, false);
        }
        return;
    }
    // Pinned with its arrow: open until unpinned. Letting clicks through
    // too: it stays shown, as its option says (the mouse can't bring a line
    // back then).
    if ((m_pinned && ArrowPinsOn()) || g_clickThrough) {
        m_autoHideAwaySince = 0;
        return;
    }
    NoteWayRect();
    POINT cursor;
    GetCursorPos(&cursor);
    bool used = m_bannerWanted || m_dragMoved;
    // On it: on its window, or (notches hiding together) on the edge between
    // them too, so going from one to another doesn't hide them on the way.
    RECT span{};
    for (Island* island : set) {
        const RECT window{island->m_position.x, island->m_position.y,
                          island->m_position.x + island->m_size.cx,
                          island->m_position.y + island->m_size.cy};
        UnionRect(&span, &span, &window);
        used = used || island->AnyPanelOpen();
    }
    used = used || PtInRect(&span, cursor);
    if (AutoHideDue(used || (smart && !inTheWay))) {
        SetMinimized(true, false);
    }
}

// The Bar hiding as its line (islandBarAutoHide), like the Island's: a moment
// after the mouse leaves it (islandAutoHideDelay) while nothing holds it: a
// panel open, a notification, an item being dragged, clicks let through; and
// only while a window is in its way when "When it hides" says so.
void Island::CheckBarAutoHide() {
    if (g_clickThrough) {
        m_autoHideAwaySince = 0;
        return;
    }
    const bool smart = SmartHideOn();
    NoteWayRect();
    const bool inTheWay = smart && WindowInTheWay();
    POINT cursor;
    GetCursorPos(&cursor);
    const RECT window{m_position.x, m_position.y, m_position.x + m_size.cx,
                      m_position.y + m_size.cy};
    const bool used = m_bannerWanted || AnyPanelOpen() ||
                      g_groupDrag.owner == this || g_trayDrag.owner == this ||
                      PtInRect(&window, cursor);
    if (AutoHideDue(used || (smart && !inTheWay))) {
        SetBarHidden(true, true);
    }
}

// Only the clock when hidden (islandHideClock): hidden by the auto-hide
// (the user's minimizing shows the line), the Island or the Fixed style
// along the top or bottom edge, without a window under it. The Bar, hidden
// by the minimize shortcut, closes into it (a window under it: it goes
// altogether, see CheckShown). The same small pill shows a timer, what's
// playing or the pet (islandPet).
bool Island::HiddenClockWanted() const {
    return HiddenTimeWanted() || TimerLineWanted() || MusicLineWanted() ||
           PetWanted();
}

bool Island::HiddenTimeWanted() const {
    if (m_bar) {
        // (The Bar hiding as its line shows the line over a window, like the
        // Island: the time only on the desktop.)
        // (The pet too shows over a window: the time then goes.)
        return g_settings.islandHideClock && m_barHidden &&
               !((BarHidesToLine() || PetOnLine()) &&
                 m_hiddenClockCovered);
    }
    return g_settings.islandHideClock && g_settings.islandAutoHide &&
           m_minimized && m_autoHidden && !m_bar && m_notch < 0 &&
           !m_vertical && !m_hiddenClockCovered;
}

bool Island::BarLineWanted() const {
    return m_barHidden && BarHidesToLine() && !HiddenClockWanted();
}

// A timer, Pomodoro or the stopwatch going while minimized (islandTimerLine,
// Discord): the line becomes the small pill with its ring and time, however
// it was minimized and with windows under it too; the hidden Bar's clock
// gets it beside the time. Not on the notches nor upright: their line has
// no room for it.
bool Island::TimerLineWanted() const {
    if (!g_settings.islandTimerLine || !g_settings.islandTimer ||
        m_vertical || !AnyTimerNumbers()) {
        return false;
    }
    if (m_bar) {
        return g_settings.islandHideClock && m_barHidden;
    }
    return m_minimized && m_notch < 0;
}

// What's playing on the minimized line (islandMusicLine, #7045; see
// MusicLineShows): the Island and the Fixed style's line (with notches, the
// one with what's playing's item, when its line opens the island), however
// it was minimized and with windows under it too, like a timer's; the
// hidden Bar's small pill with the time gets the cover and bars beside it.
// With apps chosen for the visualizer, only while one of them is heard
// (#7343).
bool Island::MusicLineWanted(bool anyApp) const {
    const bool hidden =
        m_bar ? g_settings.islandHideClock && m_barHidden
              : m_minimized && InThisNotch(PillGroup::Media) && LineOpens();
    return MusicLineShows(g_settings.islandMusicLine && g_settings.islandMedia,
                          hidden, m_vertical, m_mediaShown.present,
                          MusicLinePlays(m_mediaShown.playing,
                                         !anyApp && VizAppsChosen(),
                                         m_vizListPlaying),
                          NowSeconds() - m_musicStoppedAt);
}

// What's playing on the small pill coming or going, or alone there or not,
// since its frames last looked (they keep it, see AnimationFrame).
bool Island::HiddenMusicChanged() const {
    const bool music = MusicLineWanted();
    const bool pet = PetWanted();
    return music != m_hiddenMusic || pet != m_hiddenPet ||
           ((music || pet) && !HiddenTimeWanted() && !TimerLineWanted()) !=
               m_hiddenMusicAlone;
}

// Faísca on the minimized line too (islandPetLine, #7045): the
// Island and the Fixed style's line, however it was minimized and with
// windows under it too, like a timer's; with notches, on the one whose line
// opens the island (see PetHere); the hidden Bar (it then stays shown, see
// BarHiddenShows). Upright too: the face stays upright.
bool Island::PetWanted() const {
    if (!PetOnLine()) {
        return false;
    }
    if (m_bar) {
        return m_barHidden;
    }
    return m_minimized && LineOpens() && PetHere();
}

// One pet for the notches: the notch chosen to open the island
// (islandNotchOpen), else the bell's.
bool Island::PetHere() const {
    if (m_notch < 0) {
        return true;
    }
    const int only = g_settings.islandNotchOpen - 1;
    const std::vector<int> places = NotchPlaces(m_notchCount);
    if (only >= 0 &&
        std::find(places.begin(), places.end(), only) != places.end()) {
        return m_notch == only;
    }
    return !m_notchBase;
}

// What the small pill says: the time, the timer's (see TimerLineWanted), or
// both, the timer's first (next to its ring, drawn before the text: with
// the clock between them the time was read for the timer, #7483); the time
// as it goes away.
std::wstring Island::HiddenPillText() const {
    const bool time = HiddenTimeWanted();
    std::wstring timer;
    if (TimerLineWanted()) {
        const std::vector<TimerMode> timers = PillTimers();
        if (!timers.empty()) {
            timer = TimerText(timers[0]);
        }
    }
    // (What's playing alone: only its cover and bars, also as they go.)
    if (timer.empty()) {
        return m_hiddenMusicAlone ? std::wstring() : m_hiddenClockText;
    }
    return time ? timer + L"   " + m_hiddenClockText : timer;
}

// The small pill's text in the middle of `rect`, the timer's ring before
// it when one shows (orange, like the timer panel's).
void Island::DrawHiddenPillContents(ID2D1RenderTarget* target,
                                    ID2D1SolidColorBrush* brush,
                                    const D2D1_RECT_F& rect,
                                    float opacity,
                                    float scale) {
    if (!m_hiddenClockLayout) {
        return;
    }
    DWRITE_TEXT_METRICS metrics{};
    m_hiddenClockLayout->GetMetrics(&metrics);
    const std::vector<TimerMode> timers =
        TimerLineWanted() ? PillTimers() : std::vector<TimerMode>{};
    const float ring = timers.empty() ? 0 : HiddenRingSize(scale);
    const float gap = timers.empty() ? 0 : std::round(6 * scale);
    // (The pet first, at the left end, see PetWanted.)
    const float pet = m_hiddenPet ? PetContent(scale) : 0;
    // (Then what's playing's cover and bars, see MusicLineWanted.)
    const float music =
        m_hiddenMusic
            ? MusicLineContent(VizLook(scale * kMusicLineBarsScale).total,
                               scale)
            : 0;
    const float musicGap =
        music > 0 && (ring > 0 || metrics.width > 0) ? std::round(8 * scale)
                                                     : 0;
    const float petGap =
        pet > 0 && (music > 0 || ring > 0 || metrics.width > 0)
            ? std::round(8 * scale)
            : 0;
    // (Only what's on the screen: against its edge, the rest is past it.)
    const float shownTop = std::max(rect.top, 0.0f);
    const float shownBottom = std::min(rect.bottom, (float)m_size.cy);
    float shownLeft = rect.left;
    float shownRight = rect.right;
    if (m_vertical && !m_bar) {
        shownLeft = std::max(rect.left, 0.0f);
        shownRight = std::min(rect.right, (float)m_size.cx);
    }
    const float middleY = (shownTop + shownBottom) / 2;
    // The Bar upright: the pet over the time, both in the middle.
    if (m_vertical && pet > 0 && metrics.width > 0) {
        const float face = PetHeight(scale);
        const float textHeight = std::ceil(metrics.height);
        const float between = std::round(6 * scale);
        const float top = std::round(
            (shownTop + shownBottom - face - between - textHeight) / 2);
        DrawLinePet(target, (shownLeft + shownRight) / 2, top + face / 2,
                    opacity, scale);
        brush->SetColor(Fg(opacity));
        target->DrawTextLayout(
            {std::round((shownLeft + shownRight - metrics.width) / 2 -
                        metrics.left),
             top + face + between - metrics.top},
            m_hiddenClockLayout.get(), brush);
        return;
    }
    const float start =
        std::round((shownLeft + shownRight - pet - petGap - music -
                    musicGap - metrics.width - ring - gap) /
                   2);
    const float left = start + pet + petGap + music + musicGap;
    if (pet > 0) {
        DrawLinePet(target, start + pet / 2, middleY, opacity, scale);
    }
    if (music > 0) {
        DrawHiddenMusic(target, brush, start + pet + petGap, shownTop,
                        shownBottom, opacity, scale);
    }
    if (!timers.empty()) {
        const TimerMode mode = timers[0];
        const D2D1_POINT_2F center{left + ring / 2, middleY};
        const float radius = ring / 2 - scale;
        const float stroke = std::max(1.5f, 2 * scale);
        brush->SetColor(Fg(0.22f * opacity));
        target->DrawEllipse({center, radius, radius}, brush, stroke);
        const int length = TimerLength(mode);
        const float share =
            mode == TimerMode::Stopwatch || length <= 0
                ? 1.0f
                : (float)std::clamp(TimerLeft(mode) / length, 0.0, 1.0);
        brush->SetColor(D2D1::ColorF(1.0f, 0.62f, 0.04f, opacity));
        // (From the top, clockwise, as much as is left.)
        DrawShareArc(target, brush, center, radius, stroke, share, nullptr);
    }
    brush->SetColor(Fg(opacity));
    target->DrawTextLayout(
        {left + ring + gap - metrics.left,
         std::round((shownTop + shownBottom - metrics.height) / 2 -
                    metrics.top)},
        m_hiddenClockLayout.get(), brush);
}

// What's playing's cover and the visualizer's bars on the small pill (see
// MusicLineWanted): the cover rounded (the note without one), the bars in
// the visualizer's color, as high as the sound, in the middle of what's
// shown between `top` and `bottom`.
void Island::DrawHiddenMusic(ID2D1RenderTarget* target,
                             ID2D1SolidColorBrush* brush,
                             float left,
                             float top,
                             float bottom,
                             float opacity,
                             float scale) {
    const float middleY = (top + bottom) / 2;
    const float size = std::round(kMusicLineCover * scale);
    const D2D1_RECT_F cover{left, middleY - size / 2, left + size,
                            middleY + size / 2};
    winrt::com_ptr<ID2D1RoundedRectangleGeometry> clip;
    const float round = std::round(3 * scale);
    if (ID2D1Bitmap* bitmap = MediaCover();
        bitmap &&
        SUCCEEDED(m_d2d->CreateRoundedRectangleGeometry({cover, round, round},
                                                        clip.put()))) {
        target->PushLayer(
            D2D1::LayerParameters(D2D1::InfiniteRect(), clip.get(),
                                  D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                  D2D1::IdentityMatrix(), opacity),
            nullptr);
        // (Filled keeping its proportions.)
        const D2D1_SIZE_F bitmapSize = bitmap->GetSize();
        const float fill =
            std::max(size / std::max(bitmapSize.width, 1.0f),
                     size / std::max(bitmapSize.height, 1.0f));
        const float w = bitmapSize.width * fill;
        const float h = bitmapSize.height * fill;
        const float centerX = left + size / 2;
        DrawBitmapSmooth(target, bitmap,
                         {centerX - w / 2, middleY - h / 2, centerX + w / 2,
                          middleY + h / 2});
        target->PopLayer();
    } else if (m_smallIconFormat) {
        brush->SetColor(Fg(0.95f * opacity));
        DrawGlyph(target, &kGlyphMusic, 1, m_smallIconFormat.get(), cover,
                  brush);
    }
    const VizBarsLook look = VizLook(scale * kMusicLineBarsScale);
    const float most = std::max(
        look.bar, std::min(look.most, bottom - top - std::round(6 * scale)));
    const float least = std::min(look.bar, most);
    const float alpha = FgIcon(0.95f * opacity).a;
    const int color = g_settings.islandVisualizerColor;
    const double turn = NowSeconds() * kRainbowTurns;
    brush->SetColor(color == 0 ? FgIcon(0.95f * opacity)
                               : RgbColor(VisualizerChoiceRgb(color), alpha));
    float x = left + size + std::round(6 * scale);
    for (size_t i = 0; i < m_vizLevels.size(); i++) {
        if (color == kVisualizerRainbow) {
            brush->SetColor(RgbColor(
                RainbowRgb(turn + (double)i / m_vizLevels.size()), alpha));
        }
        const float high = least + (most - least) * m_vizLevels[i];
        target->FillRoundedRectangle(
            {{x, middleY - high / 2, x + look.bar, middleY + high / 2},
             look.bar / 2,
             look.bar / 2},
            brush);
        x += look.bar + look.gap;
    }
}

// What Faísca did lately and why (her reactions, a notification, waking
// up, a sound she made by herself), the newest first, for her panel: when
// (the time as Windows writes it), what, her sound then and what became of
// it. On the island's thread; each log counts its own changes. The same
// thing from several islands within a second is one (a sound played by
// one of them wins).
struct PetLogEntry {
    std::wstring at;
    std::wstring what;
    PetSound sound;
    PetSoundOutcome outcome;
};
constexpr size_t kPetLogMost = 3;
struct PetLog {
    std::vector<PetLogEntry> entries;
    unsigned changes = 0;
    double at = -10;
};
PetLog g_petLogs[kPetIds];

void PetLogNote(PetId pet,
                const std::wstring& what,
                PetSound sound,
                PetSoundOutcome outcome) {
    PetLog& log = g_petLogs[pet];
    const double now = NowSeconds();
    if (!log.entries.empty() && log.entries.front().what == what &&
        now - log.at < 1) {
        if (outcome == PetSoundOutcome::Played &&
            log.entries.front().outcome != outcome) {
            log.entries.front().sound = sound;
            log.entries.front().outcome = outcome;
            log.changes++;
        }
        return;
    }
    SYSTEMTIME time{};
    GetLocalTime(&time);
    WCHAR at[32] = {};
    if (!GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &time,
                         nullptr, at, ARRAYSIZE(at))) {
        swprintf_s(at, L"%02u:%02u", time.wHour, time.wMinute);
    }
    log.entries.insert(log.entries.begin(), {at, what, sound, outcome});
    if (log.entries.size() > kPetLogMost) {
        log.entries.resize(kPetLogMost);
    }
    log.at = now;
    log.changes++;
}

// One of her sounds (see PetPlaySound) as this island's profile wants it
// (its sounds and that event on), once even when several islands show her:
// the same sound again within half a second isn't played. Each island
// decides for itself before it takes its turn; what became of it is told.
PetSoundOutcome PetSay(PetId pet, PetSound sound) {
    static double said[kPetIds][(int)PetSound::Count + 1] = {};
    if (sound == PetSound::Count) {
        return PetSoundOutcome::None;
    }
    PetSoundRefresh();
    if (!g_petSoundsOn[pet].load(std::memory_order_relaxed)) {
        return PetSoundOutcome::Off;
    }
    AcquireSRWLockShared(&g_petSoundSetupLock);
    const bool on = g_petSoundSetup[pet].list[(int)sound].on;
    ReleaseSRWLockShared(&g_petSoundSetupLock);
    if (!on) {
        return PetSoundOutcome::EventOff;
    }
    const double now = NowSeconds();
    double& last = said[pet][(int)sound];
    if (last > 0 && now - last < 0.5) {
        return PetSoundOutcome::None;
    }
    last = now;
    return PetPlaySound(pet, sound);
}

// A reaction's care given once even when several islands show her (her care
// is one for the whole computer), by the first island whose profile looks
// after her (see Island::PetReact).
bool PetCareTurn(PetId pet, PetReaction reaction) {
    static double given[kPetIds][kPetReactions] = {};
    const double now = NowSeconds();
    double& last = given[pet][(int)reaction];
    if (last > 0 && now - last < 0.5) {
        return false;
    }
    last = now;
    return true;
}

// Her own window reaches this many times her height around her (her
// halo, rings, hops, sparks, pictures and the ask bubble under her).
constexpr float kPetWindowReach = 1.9f;

// What of the pets an island's frame drew (see Island::m_petKinds): the
// pill's, the minimized line's, her light in the pill's background.
constexpr int kPetDrawnPill = 1;
constexpr int kPetDrawnLine = 2;
constexpr int kPetDrawnWash = 4;
constexpr int kPetDrawnToothless = 8;

// Where `rect` lands on the window (its pixels, through the target's
// transform `turn`: upright, jiggling), with kPetAreaEdge pixels more for
// the smoothed edges.
constexpr LONG kPetAreaEdge = 2;
RECT TransformedBox(const D2D1::Matrix3x2F& turn, const D2D1_RECT_F& rect) {
    const D2D1_POINT_2F corners[] = {
        turn.TransformPoint({rect.left, rect.top}),
        turn.TransformPoint({rect.right, rect.top}),
        turn.TransformPoint({rect.left, rect.bottom}),
        turn.TransformPoint({rect.right, rect.bottom})};
    D2D1_RECT_F box{corners[0].x, corners[0].y, corners[0].x, corners[0].y};
    for (const D2D1_POINT_2F& corner : corners) {
        box.left = std::min(box.left, corner.x);
        box.top = std::min(box.top, corner.y);
        box.right = std::max(box.right, corner.x);
        box.bottom = std::max(box.bottom, corner.y);
    }
    return {(LONG)std::floor(box.left) - kPetAreaEdge,
            (LONG)std::floor(box.top) - kPetAreaEdge,
            (LONG)std::ceil(box.right) + kPetAreaEdge,
            (LONG)std::ceil(box.bottom) + kPetAreaEdge};
}

// Where a pet's drawing `reach` around `center` lands on the window.
RECT PetAreaBox(const D2D1::Matrix3x2F& turn,
                D2D1_POINT_2F center,
                float reach) {
    return TransformedBox(turn, {center.x - reach, center.y - reach,
                                 center.x + reach, center.y + reach});
}

// A frame where only the pets' pictures changed is drawn again only where
// they were drawn the last time (`before`, with `kindsBefore`, see
// Island::Render). It stands if this one drew the same kinds (none came or
// went), all inside it; else all of it is drawn again.
bool PetFrameInside(const RECT& before,
                    int kindsBefore,
                    const RECT& now,
                    int kindsNow) {
    return kindsNow == kindsBefore &&
           (IsRectEmpty(&now) ||
            (now.left >= before.left && now.top >= before.top &&
             now.right <= before.right && now.bottom <= before.bottom));
}

