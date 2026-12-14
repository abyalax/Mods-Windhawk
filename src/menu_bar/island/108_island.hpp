#pragma once
void Island::ReadWindowColor() {
    const bool wanted =
        AnyIslandLook([](Island&) { return g_settings.islandWindowColor; });
    if (!wanted || !m_appWindow || !IsWindow(m_appWindow)) {
        return;
    }
    const int color = WindowColor(m_appWindow);
    if (color != g_windowColor) {
        g_windowColor = color;
        ForEachIsland([](Island& island) {
            ApplyThemeIndex(true);
            island.StartAnimating();
        });
    }
}

void Island::OnForegroundChanged(const ForegroundInfo& front) {
    const HWND foreground = front.window;
    if (!foreground) {
        return;
    }
    // (A full-screen app that's topmost too came in front: above it again,
    // once for each window coming to the front.)
    if (g_settings.islandOverFullscreen && m_visible && m_hwnd) {
        SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    if (front.own) {
        return;
    }
    NoteFocusedApp(foreground);
    // (Nor an app's menu: the app in front, its colors and its place stay.)
    if (front.flyout) {
        return;
    }
    // The desktop: the general places and icons, not the last app's
    // (#6692). The taskbar, or a window not shown yet: looked at again in
    // a moment (switching apps from the taskbar passes through it).
    if (front.desktop) {
        KillTimer(m_hwnd, kPlaceRecheckTimerId);
        SetPlaceApp({});
        return;
    }
    if (!front.app) {
        SetTimer(m_hwnd, kPlaceRecheckTimerId, kPlaceRecheckMs, nullptr);
        return;
    }
    KillTimer(m_hwnd, kPlaceRecheckTimerId);
    m_appWindow = foreground;
    // Its color, blending in.
    if (m_main) {
        ReadWindowColor();
    }
    // (Taken first: reading them takes them off every island's list.)
    std::vector<std::wstring> seen;
    for (const auto& app : m_unreadApps) {
        if (WindowMatchesApp(foreground, app.id)) {
            seen.push_back(app.id);
        }
    }
    for (const auto& appId : seen) {
        MarkAppRead(appId);
        m_notifications.ClearApp(appId);
    }
    // Its taskbar badge too (its own counter, like WhatsApp's): seen.
    std::vector<std::wstring> badges;
    for (const auto& id : m_badgeApps) {
        if (id != kWidgetsBadgeId && WindowMatchesApp(foreground, id)) {
            badges.push_back(id);
        }
    }
    for (const auto& id : badges) {
        ClearBadgeEverywhere(id);
    }
    SetPlaceApp(PerAppPlacesOn() ? front.AppKey() : std::wstring());
}

void Island::SetPlaceApp(const std::wstring& appId) {
    if (appId == m_placeApp) {
        return;
    }
    const IslandPlace* before = FindAppPlace(m_placeApp);
    m_placeApp = appId;
    if (before || FindAppPlace(appId)) {
        OnPlacesChanged();
        StartAnimating();
    }
}

// (Once, see kPlaceRecheckTimerId: an app's window now is taken as usual;
// still the taskbar or the desktop, the general places; anything else, an
// app's dialog or tool window, keeps its app's.)
void Island::RecheckPlaceApp() {
    HWND foreground = GetForegroundWindow();
    if (foreground && IsAppWindow(foreground)) {
        OnForegroundChanged(ReadForeground());
        return;
    }
    if (!foreground || IsDesktopWindow(foreground) ||
        IsTaskbarWindow(foreground)) {
        SetPlaceApp({});
    }
}

// Let go after dragging: it snaps to a ready place nearby (the middle or the
// corners of each edge), or stays where it is; kept for the app in front if
// it has its own place.
void Island::FinishDrag() {
    double x = m_placeX;
    double y = m_placeY;
    const double snap = 64.0 * m_scale;
    double best = snap;
    for (double px : {0.0, 0.5, 1.0}) {
        for (double py : {0.0, 0.5, 1.0}) {
            const double distance = std::hypot((m_placeX - px) * m_roomWidth,
                                               (m_placeY - py) * m_roomHeight);
            if (distance < best) {
                best = distance;
                x = px;
                y = py;
            }
        }
    }
    SetIslandPlace(SpotPlace() ? m_placeApp : std::wstring(), x, y);
}

// Whether a group is shown now: turned on (the ones with a switch that's
// only for whether they're there), and not hidden for the app in front.
bool Island::GroupWanted(PillGroup group) const {
    if (!OnlineGroupAllowed(group) || !InThisNotch(group)) {
        return false;
    }
    if (group == PillGroup::Microphone && m_microphoneGlyph.empty()) {
        return false;
    }
    // What's playing's cover and title, and its buttons: their own options
    // (an app's own choice too, see MediaPartWanted).
    if (group == PillGroup::MediaTitle || group == PillGroup::MediaButtons) {
        return MediaPartWanted(group == PillGroup::MediaTitle
                                   ? kAppMediaTitle
                                   : kAppMediaButtons);
    }
    if (const IslandPlace* place = FindAppPlace(m_placeApp)) {
        if (place->hidden & (PillMask{1} << (int)group)) {
            return false;
        }
        if (place->own) {
            return true;
        }
    }
    switch (group) {
        case PillGroup::Apps:
            return g_settings.islandApps;
        case PillGroup::Network:
            return g_settings.islandNetwork;
        case PillGroup::Volume:
            return g_settings.islandVolume;
        case PillGroup::Battery:
            return g_settings.islandBattery;
        case PillGroup::Clock: {
            const IslandPlace* place = FindAppPlace(m_placeApp);
            const int parts = place && place->clock >= 0 ? place->clock
                                                         : GlobalClockParts();
            return g_settings.islandClock || (parts & (2 | 4 | 8));
        }
        case PillGroup::Bell:
            return g_settings.islandBell;
        case PillGroup::Power:
            // (Hibernate counts only when Windows allows it, asked last:
            // see OnlyPowerAction.)
            return g_settings.islandPower &&
                   (g_settings.islandPowerSleep ||
                    g_settings.islandPowerRestart ||
                    g_settings.islandPowerShutDown ||
                    g_settings.islandPowerLock ||
                    g_settings.islandPowerSignOut ||
                    (g_settings.islandPowerHibernate && IsHibernateAllowed()));
        case PillGroup::Usage:
            return AnyUsageShown();
        case PillGroup::Theme:
            return g_settings.islandThemeButton;
        case PillGroup::Microphone:
            return g_settings.islandMicrophone;
        case PillGroup::Notes:
            return g_settings.islandNotes;
        case PillGroup::Tasks:
            return g_settings.islandTasks;
        case PillGroup::Shortcuts:
            return g_settings.islandShortcuts;
        case PillGroup::Weather:
            return g_settings.islandWeather;
        case PillGroup::Updates:
            return g_settings.islandUpdates;
        case PillGroup::Profiles:
            return g_settings.islandProfiles;
        case PillGroup::Brightness:
            // (Not without a monitor that tells its brightness.)
            return g_settings.islandBrightness && m_brightness >= 0;
        case PillGroup::InputMethod:
            return g_settings.islandInputMethod && !m_inputMethodText.empty();
        case PillGroup::Privacy:
            // (Only while an app uses one.)
            return g_settings.islandPrivacy && m_privacy.Any();
        case PillGroup::Drives:
            // (Only while there are some, or their list is open with an
            // ejected one still in it.)
            return g_settings.islandUsbDrives &&
                   (!m_drives.empty() || m_drivesPanel.IsOpen());
        case PillGroup::Desktops:
            return g_settings.islandDesktops && !m_desktops.names.empty();
        case PillGroup::Folders:
            return g_settings.islandFolders;
        case PillGroup::Wallpaper:
            return g_settings.islandWallpaper;
        case PillGroup::KomorebiLayout:
            // (Only while komorebi runs and manages this monitor.)
            return g_settings.komorebiLayout &&
                   KomorebiMonitorOf(m_monitorHandle);
        case PillGroup::FocusedApp:
            return g_settings.islandFocusedApp &&
                   (m_focusWindow || m_focusDesktop);
        case PillGroup::NetSpeed:
            return g_settings.islandNetSpeed;
        case PillGroup::WorldClocks:
            return g_settings.islandWorldClocks &&
                   !g_settings.islandWorldClocksInClock;
        case PillGroup::Countdown:
            // (Only with an event in the next hours.)
            return g_settings.islandCountdown && !m_countdownText.empty();
        case PillGroup::RecycleBin:
            return RecycleBinShown();
        case PillGroup::Timer:
            return g_settings.islandTimer;
        case PillGroup::Visualizer:
            // (Only while something plays: told by Windows' media controls,
            // or heard.)
            // (With apps chosen for it, only while one of them is
            // heard, see VizApps.)
            return g_settings.islandVisualizer &&
                   (VizAppsChosen()
                        ? m_vizListPlaying
                        : m_mediaShown.playing || m_audioPlaying);
        case PillGroup::Lyrics:
            // (As an icon, while the song has lyrics.)
            if (g_settings.islandLyricsIcon) {
                return m_lyricsIconShown;
            }
            // (Only with a line being sung, not in the title's place; not
            // upright either, like the title: a line doesn't fit across.)
            return g_settings.islandLyrics && !m_lyricsLine.empty() &&
                   !LyricsLineInTitle() && !m_vertical;
        case PillGroup::AiUsage:
            return g_settings.islandAiUsage;
        case PillGroup::Commands:
            return g_settings.islandCommands;
        case PillGroup::Shelf:
            return g_settings.islandShelf && !Shelf().empty();
        case PillGroup::Eyes:
            return g_settings.islandEyes;
        case PillGroup::ToothlessEyes:
            return g_settings.islandToothlessEyes;
        case PillGroup::Pet:
            return g_settings.islandPet;
        case PillGroup::ToothlessPet:
            return g_settings.islandToothlessPet;
        case PillGroup::Launcher:
            return g_settings.islandLauncher;
        default: {
            // A control center button: its own option.
            const int action = PillActionOfGroup(group);
            return action < 0 || GetIslandPref(kPillActions[action].pref) != 0;
        }
    }
}

// The usage thread runs while some of it is shown (for all apps, or for the
// app in front), or its panel is open.
void Island::UpdateUsageWatch() {
    // (Measured by the main island for all of them: while one of them shows
    // some, a monitor with a profile of its own too.)
    if (!m_main) {
        RunOnMain(&Island::UpdateUsageWatch);
        return;
    }
    bool wanted = false;
    bool gpu = false;
    bool cpuTemp = false;
    bool fast = false;
    ForEachIsland([&](Island& island) {
        if (!island.m_hwnd) {
            return;
        }
        // The GPU too when its video memory, use or temperature is shown
        // (or all of it, shown for an app), or its panel is open; every
        // second with the panel open (even when none of it is on the
        // pill).
        // (Faísca reacting to the PC while she's seen, the GPU's use
        // too: see PetBusy.)
        if (island.PetReactsNow()) {
            wanted = true;
            gpu = true;
        }
        const bool shown = AnyUsageShown();
        if (shown || island.PlaceShows(PillGroup::Usage)) {
            wanted = true;
            gpu = gpu || g_settings.usageVram || g_settings.usageGpu ||
                  g_settings.usageGpuTemp || !shown;
            cpuTemp = cpuTemp || g_settings.usageCpuTemp;
        }
        if (island.m_usagePanel.IsOpen() &&
            island.m_usagePanel.GetKind() != UsagePanel::Kind::Net) {
            wanted = true;
            fast = true;
            gpu = gpu ||
                  island.m_usagePanel.GetKind() == UsagePanel::Kind::Gpu;
        }
    });
    g_usageGpuWanted = gpu;
    g_usageCpuTempWanted = cpuTemp;
    g_usageFast = fast;
    if (!wanted || !m_hwnd) {
        StopUsageWatch();
        return;
    }
    if (m_usageThread) {
        return;
    }
    if (!m_usageStop) {
        m_usageStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    }
    if (!m_usageWake) {
        m_usageWake = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    }
    if (!m_usageStop || !m_usageWake) {
        return;
    }
    ResetEvent(m_usageStop);
    auto* watch = new UsageWatch{m_hwnd, m_usageStop, m_usageWake};
    m_usageThread = CreateThread(nullptr, 0, UsageThreadProc, watch, 0, nullptr);
    if (!m_usageThread) {
        delete watch;
    }
}

// The usage panel opened, closed or shows another one: what's measured
// follows, and right away while it's open.
void Island::OnUsagePanelChanged() {
    UpdateUsageWatch();
    UpdateNetSpeedWatch();
    Island* main = MainIsland();
    if (main && main->m_usageWake && m_usagePanel.IsOpen()) {
        SetEvent(main->m_usageWake);
    }
}

void Island::StopUsageWatch() {
    if (m_usageThread) {
        SetEvent(m_usageStop);
        JoinThread(m_usageThread);
    }
    CloseHandles({&m_usageStop, &m_usageWake});
    AcquireSRWLockExclusive(&g_usageLock);
    g_usage = {};
    ReleaseSRWLockExclusive(&g_usageLock);
}

// New values measured: shown if they changed.
void Island::OnUsage() {
    const UsageDetails usage = GetUsage();
    // Faísca working hard (islandPetReacts, see PetBusy); the thread
    // let go once she no longer needs it.
    const bool timer = m_petTimerOn;
    const int use[3] = {usage.cpu, usage.ram, usage.gpu};
    for (const PetId pet : {kPetFaisca, kPetToothless}) {
        PetMind& mind = m_petMinds[pet];
        if (timer && PetListens(pet)) {
            mind.busyMood = mind.busy.Update(NowSeconds(), use,
                                             g_settings.*kPetKeys[pet].busyLimit);
        } else {
            mind.busy = {};
            mind.busyMood = PetMood::Idle;
        }
    }
    if (!PetReactsNow() && m_petUsageWanted) {
        m_petUsageWanted = false;
        UpdateUsageWatch();
    }
    const int cpu = usage.cpu;
    const int ram = usage.ram;
    const long long vram = usage.vramUsed;
    m_usagePanel.Refresh();
    // Back to every 2 seconds once the panels are closed (the network's
    // alone too, as in UpdateUsageWatch).
    if (m_main) {
        g_usageFast = AnyIslandLook([](Island& island) {
            return island.m_usagePanel.IsOpen() &&
                   island.m_usagePanel.GetKind() != UsagePanel::Kind::Net;
        });
    }
    // The video memory in megabytes, the temperatures (the graphics card's
    // and the processor's) in whole degrees.
    const double values[6] = {
        (double)cpu, (double)ram, vram < 0 ? -1.0 : vram / (1024.0 * 1024),
        (double)usage.gpu,
        usage.gpuTemperature < 0
            ? -1.0
            : std::round(usage.gpuTemperature / 10.0),
        usage.cpuTemperature < 0
            ? -1.0
            : std::round(usage.cpuTemperature / 10.0)};
    bool changed = false;
    for (int i = 0; i < 6; i++) {
        if (values[i] == m_usageTo[i]) {
            continue;
        }
        changed = true;
        // From where it is now (still counting, maybe); unknown ones at once.
        const double now = NowSeconds();
        const float done = UsageChange(i);
        const double shown =
            m_usageFrom[i] < 0 || m_usageTo[i] < 0
                ? m_usageTo[i]
                : m_usageFrom[i] +
                      (m_usageTo[i] - m_usageFrom[i]) * EaseInOutCubic(done);
        m_usageFrom[i] = shown;
        m_usageTo[i] = values[i];
        m_usageChangedAt[i] = shown < 0 || values[i] < 0 ? 0 : now;
    }
    if (changed) {
        StartAnimating();
        Render();
    }
}

// The value as it's shown now: "23%", "1.6G", "850M", "62°", counting.
std::wstring Island::UsageText(int index) const {
    if (m_usageTo[index] < 0) {
        return L"\u2013";
    }
    const float done = UsageChange(index);
    const double value =
        m_usageFrom[index] < 0
            ? m_usageTo[index]
            : m_usageFrom[index] + (m_usageTo[index] - m_usageFrom[index]) *
                                       EaseInOutCubic(done);
    // (The temperatures: in the weather's unit.)
    if (index == 4 || index == 5) {
        return Degrees(value);
    }
    WCHAR text[16];
    if (index < 2 || index == 3) {
        swprintf_s(text, L"%d%%", (int)std::lround(value));
    } else if (value < 1000) {
        swprintf_s(text, L"%dM", (int)std::lround(value));
    } else {
        swprintf_s(text, L"%.1fG", value / 1024);
    }
    return text;
}

// A command added, changed, pinned or deleted: each island's pill laid out
// again (see PillGroup::Commands).
void CommandsChanged() {
    ForEachIsland(&Island::OnOrderChanged);
    // (Their keys too, #6165.)
    if (Island* main = MainIsland()) {
        IslandScope scope(main);
        main->UpdateShortcutKeys();
    }
}

// The items slide from where they were to their new places: each group's
// shift starts as the distance it moved, and springs back to nothing (see
// AnimationFrame).
void Island::OnOrderChanged() {
    // (Not taken by Layout as an order of its own to fade to.)
    m_layoutOrder.clear();
    float before[kPillGroups];
    for (int i = 0; i < kPillGroups; i++) {
        before[i] = m_groupBase[i] + (float)m_groupShift[i];
    }
    Layout();
    for (int i = 0; i < kPillGroups; i++) {
        if (before[i] >= 0 && m_groupBase[i] >= 0) {
            m_groupShift[i] = before[i] - m_groupBase[i];
        }
    }
    StartAnimating();
    Render(true);
}

// Another option chosen in the island: shown right away.
void Island::OnPreferencesChanged() {
    RefreshLook();
    UpdateClock();
    if (g_settings.pillActions) {
        m_nightLightState = GetNightLight();
        // (The radios' state comes a moment later, to light their buttons.)
        m_control.ReadRadios();
    }
    m_brightnessReadAt = 0;
    ReadBrightnessSoon();
    // (Kept open only in the pill: see islandTrayStyle.)
    m_trayKeepOpen =
        g_settings.islandTrayOpen && g_settings.islandTrayStyle == 0;
    m_trayOpen = m_trayKeepOpen;
    KillTimer(m_hwnd, kTrayCloseTimerId);
    if (g_settings.islandTrayStyle == 0) {
        m_trayListPanel.Close();
    }
    UpdateMediaWatch();
    UpdateMediaShown();
    NoteSongChange();
    m_mediaPanel.OnLookChanged();
    // (The shortcut turned off: clicks back.)
    if (g_clickThrough && !g_settings.islandClickThroughKey) {
        SetClickThrough(false);
    }
    UpdateSharedWatches();
    UpdateCareWatch();
    // (The launcher turned off: what its panel read let go.)
    if (!g_settings.islandLauncher && !m_launcherPanel.IsOpen()) {
        m_launcherPanel.Release();
    }
    // (The fill's options and color, and whether explorer reads the apps'
    // progress for it.)
    UpdateFill();
    TellExplorerProgress();
    // (Lyrics turned on or off, another size.)
    m_lyricsFormat = nullptr;
    UpdateLyrics();
    m_extrasKey = -1;
    StartAnimating();
    Render(true);
    // The auto-hide, and the room it keeps (its size or its room from the
    // edges changed).
    UpdateAutoHide();
    UpdateClipboardWatch();
    UpdateShortcutKeys();
    UpdateMonitorWatches();
    // The app in focus, as its option is turned on or off (its title too).
    if (!g_settings.islandFocusedApp) {
        ClearFocusedApp();
    } else if (!m_focusWindow && !m_focusDesktop) {
        NoteFocusedApp(FindTopAppWindow(m_monitorHandle));
    } else if (ReadFocusTitle()) {
        Relayout();
    }
}

// What's playing is watched while some island shows it, its buttons, its
// title, its lyrics or the visualizer (a monitor with a profile of its own
// too). Turned off, the islands hear nothing plays.
void Island::UpdateMediaWatch() {
    const bool wanted = AnyIslandLook([](Island& island) {
        return g_settings.islandMedia || g_settings.islandLyrics ||
               g_settings.islandVisualizer ||
               island.PlaceShows(PillGroup::Media) ||
               island.MediaPartWanted(kAppMediaButtons) ||
               island.MediaPartWanted(kAppMediaTitle);
    });
    if (wanted) {
        StartMediaWatch();
    } else if (g_mediaThread) {
        StopMediaWatch();
        if (HWND island = g_islandWnd) {
            PostMessage(island, WM_APP_MEDIA, 0, 0);
        }
    }
}

// Updates are looked for while their item is on the pill: 20 seconds after
// it's on (or the island starts), then as often as chosen (see
// UpdatesCheckSeconds).
void Island::UpdateUpdatesWatch() {
    if (!m_hwnd) {
        return;
    }
    // (Looked for by the main island, which tells the others: while one of
    // them shows them, a monitor with a profile of its own too.)
    if (!m_main) {
        RunOnMain(&Island::UpdateUpdatesWatch);
        return;
    }
    if (!AnyIslandLook([](Island&) { return g_settings.islandUpdates; })) {
        KillTimer(m_hwnd, kUpdatesTimerId);
        m_updatesWatched = false;
        return;
    }
    if (!m_updatesWatched) {
        m_updatesWatched = true;
        // (A moment after the island starts, then as often as chosen.)
        SetTimer(m_hwnd, kUpdatesTimerId, 20 * 1000, nullptr);
    }
}

// The network's speed measured once a second by the main island while some
// island shows it (a monitor with a profile of its own too) or has its panel
// open; no event tells it, so only then.
void Island::UpdateNetSpeedWatch() {
    if (!m_hwnd) {
        return;
    }
    if (RunOnMain(&Island::UpdateNetSpeedWatch)) {
        return;
    }
    const bool wanted = AnyIslandLook([](Island& island) {
        return g_settings.islandNetSpeed ||
               (island.m_usagePanel.IsOpen() &&
                island.m_usagePanel.GetKind() == UsagePanel::Kind::Net);
    });
    if (wanted == m_netSpeedWatched) {
        return;
    }
    m_netSpeedWatched = wanted;
    g_netSpeed = {};
    g_netDownHistory.clear();
    g_netUpHistory.clear();
    if (!wanted) {
        KillTimer(m_hwnd, kNetSpeedTimerId);
        return;
    }
    // (The first look only counts: the speed comes with the next.)
    OnNetSpeedTimer();
    SetTimer(m_hwnd, kNetSpeedTimerId, kNetSpeedMs, nullptr);
}

void Island::OnNetSpeedTimer() {
    ULONG64 in = 0;
    ULONG64 out = 0;
    const ULONGLONG now = GetTickCount64();
    if (!ReadNetworkBytes(&in, &out)) {
        return;
    }
    const std::wstring down = g_netSpeed.down;
    const std::wstring up = g_netSpeed.up;
    // (An adapter gone makes the totals smaller: that look only counts.)
    if (g_netSpeed.at && now > g_netSpeed.at && in >= g_netSpeed.in &&
        out >= g_netSpeed.out) {
        const double seconds = (now - g_netSpeed.at) / 1000.0;
        const double downRate = (in - g_netSpeed.in) / seconds;
        const double upRate = (out - g_netSpeed.out) / seconds;
        g_netSpeed.down = FormatRate(downRate);
        g_netSpeed.up = FormatRate(upRate);
        g_netDownHistory.push_back((float)downRate);
        g_netUpHistory.push_back((float)upRate);
        if (g_netDownHistory.size() > kUsageHistory) {
            g_netDownHistory.erase(g_netDownHistory.begin());
            g_netUpHistory.erase(g_netUpHistory.begin());
        }
        ForEachIsland([](Island& island) { island.m_usagePanel.RefreshNet(); });
    }
    g_netSpeed.in = in;
    g_netSpeed.out = out;
    g_netSpeed.at = now;
    if (down != g_netSpeed.down || up != g_netSpeed.up) {
        ForEachIsland([](Island& island) {
            if (g_settings.islandNetSpeed) {
                island.Relayout();
            }
        });
    }
}

// The folder watched for a custom AI usage file: only of a file on a drive
// of this PC (a share's is never watched), a drive's root as "D:\" (plain
// "D:" is the current folder on that drive).
std::wstring AiCustomFolder(const std::wstring& path) {
    const size_t slash = path.rfind(L'\\');
    if (slash == std::wstring::npos || !IsLocalDrivePath(path)) {
        return {};
    }
    return path.substr(0, slash == 2 ? 3 : slash);
}

// The custom AI usage's JSON file chosen (in the settings or its panel):
// kept, and watched from now on.
void SetAiCustomFile(const std::wstring& path) {
    if (path == g_aiCustomFile) {
        return;
    }
    g_aiCustomFile = path;
    SetUserStringValue(L"aiCustomFile", path.c_str());
    if (Island* main = MainIsland()) {
        IslandScope scope(main);
        main->UpdateAiUsageWatch();
    }
}

// The panel's providers kept (its option turned on with them), and their
// files watched from now on.
void SaveAiCustomEntries() {
    std::vector<std::vector<std::wstring>> records;
    for (const auto& e : g_aiCustomEntries) {
        records.push_back({e.name, e.pillName, e.file, e.icon});
    }
    SetUserStringValue(L"aiCustomList", RecordsText(records).c_str());
    g_aiCustomEntriesVersion++;
    if (!g_settings.islandAiCustom) {
        SetIslandPref(IslandPref::AiCustom, 1);
    }
    if (Island* main = MainIsland()) {
        IslandScope scope(main);
        main->UpdateAiUsageWatch();
    }
}

