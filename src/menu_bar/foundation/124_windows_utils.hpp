#pragma once
// Waits `ms`, handling the thread's messages, unless it's told to quit
// meanwhile (false then).
bool WaitUnlessQuit(DWORD ms) {
    const ULONGLONG end = GetTickCount64() + ms;
    for (;;) {
        if (!PumpMessages()) {
            return false;
        }
        const ULONGLONG now = GetTickCount64();
        if (now >= end) {
            return true;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, (DWORD)(end - now),
                                  QS_ALLINPUT);
    }
}

DWORD WINAPI IslandThreadProc(LPVOID parameter) {
    MSG msg;
    PeekMessage(&msg, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
    SetEvent((HANDLE)parameter);

    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const HRESULT comResult =
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    // (Files dragged out of the folders' panel and dropped on the islands:
    // Windows' drag and drop needs OLE, not only COM.)
    const HRESULT oleResult = OleInitialize(nullptr);
    g_windowsAccentColor = ReadWindowsAccentColor();
    if (GetTickCount64() < kBootUptimeMs) {
        g_progressFrom = NowSeconds() + kBootProgressSeconds;
    }

    bool made = false;
    const bool classes = RegisterIslandClasses();
    if (classes) {
        FrameTimer frames;
        // The main island, then (if chosen) one on each other monitor.
        std::vector<std::unique_ptr<Island>> islands;
        islands.push_back(std::make_unique<Island>());
        Island& main = *islands.front();
        g_island = &main;
        // The Fixed style as notches (see islandNotches): an island for each
        // on the same monitor (its look, its profile), made after the one
        // with the bell (the island made first: it shows the notifications
        // and keeps the strip).
        auto chooseNotch = [](Island& island) {
            if (const int count = NotchCountWanted(); count > 0) {
                island.SetNotch(NotchOfGroup(PillGroup::Bell, count), nullptr,
                                count);
            }
        };
        auto addNotches = [&](Island& base, const std::wstring& device) {
            for (int notch : NotchPlaces(base.NotchCount())) {
                if (notch == base.Notch()) {
                    continue;
                }
                auto sibling = std::make_unique<Island>();
                sibling->SetOtherMonitor(base.CurrentMonitor(), device,
                                         base.MonitorProfile());
                sibling->SetNotch(notch, &base, base.NotchCount());
                IslandScope scope(sibling.get());
                if (!sibling->Create()) {
                    sibling->Destroy();
                    continue;
                }
                base.AddNotchSibling(sibling.get());
                g_islands.push_back(sibling.get());
                islands.push_back(std::move(sibling));
            }
            base.OnNotchesMade();
        };
        chooseNotch(main);
        const bool created = main.Create();
        made = created;
        if (created) {
            g_islands.push_back(&main);
            if (main.Notch() >= 0) {
                MONITORINFOEX info{};
                info.cbSize = sizeof(info);
                GetMonitorInfo(main.CurrentMonitor(), &info);
                addNotches(main, info.szDevice);
            }
            if (g_settings.islandAllMonitors) {
                const HMONITOR mainMonitor = main.CurrentMonitor();
                for (const auto& monitor : ListMonitors()) {
                    if (monitor.handle == mainMonitor) {
                        continue;
                    }
                    auto other = std::make_unique<Island>();
                    other->SetOtherMonitor(
                        monitor.handle, monitor.device,
                        LoadMonitorProfile(monitor.device));
                    IslandScope scope(other.get());
                    chooseNotch(*other);
                    if (!other->Create()) {
                        other->Destroy();
                        continue;
                    }
                    Island& made = *other;
                    g_islands.push_back(other.get());
                    islands.push_back(std::move(other));
                    if (made.Notch() >= 0) {
                        addNotches(made, monitor.device);
                    }
                }
            }
            {
                IslandScope scope(&main);
                main.CatchUpToasts();
                main.RefreshWatches();
                main.StartGlassRenewals();
                main.StartWhatsNewNotice();
            }
            ForEachIsland(&Island::Tick);
            ReopenSettingsWindow();
            // While one is animating, a frame per display refresh (or fewer,
            // see WaitForAnimationFrame); otherwise, only when there's
            // something to do.
            for (;;) {
                const bool animating =
                    std::any_of(g_islands.begin(), g_islands.end(),
                                [](Island* island) {
                                    return island->Animating();
                                });
                if (animating) {
                    if (!PumpMessages()) {
                        break;
                    }
                    RunIslandFrames();
                    WaitForAnimationFrame(frames);
                    continue;
                }
                if (GetMessage(&msg, nullptr, 0, 0) <= 0) {
                    break;
                }
                if (msg.message == WM_APP_ICONS && !msg.hwnd) {
                    OnIconsRead();
                    continue;
                }
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        // The main one's hidden Windows banner back first (a ringing one
        // shouldn't wait for the others' ends), then the others, then the
        // main one.
        {
            IslandScope scope(&main);
            main.ReleaseWindowsBanner();
        }
        for (size_t i = islands.size(); i-- > 1;) {
            IslandScope scope(islands[i].get());
            islands[i]->Destroy();
        }
        g_island = &main;
        main.Destroy();
        g_islands.clear();
        g_island = nullptr;
        StopUserCommands();
        ReleaseShareWindow();
        ReleaseGlass();
        ReleaseIconPictures();
        ReleasePetPaints();
        ReleaseAudioSessions();
        StopPetSounds();
        UnregisterIslandClasses();
    }

    if (SUCCEEDED(oleResult)) {
        OleUninitialize();
    }
    if (SUCCEEDED(comResult)) {
        CoUninitialize();
    }
    // Not made (at sign-in, Windows may not be ready for it yet): tried
    // again 5 seconds later, a dozen times at most, unless the island is
    // stopped meanwhile.
    if (made) {
        g_islandTries = 0;
    } else if (g_settings.showIsland && ++g_islandTries < 12 &&
               WaitUnlessQuit(5000)) {
        IslandLog(L"The island couldn't be made: trying again");
        RestartIslandSoon();
    }
    return 0;
}

void StartIslandThread() {
    if (g_islandThread || !g_settings.showIsland) {
        return;
    }
    StartReadyThread(IslandThreadProc, &g_islandThread, &g_islandThreadId);
}

void StopIslandThread() {
    if (!g_islandThread) {
        return;
    }
    // Told again every half second until it ends: a WM_QUIT taken by a loop
    // inside one of its calls (a modal one, waiting for something) would
    // leave it running, and Windhawk waiting for it.
    PostThreadMessage(g_islandThreadId, WM_QUIT, 0, 0);
    for (int waits = 1;
         WaitForSingleObject(g_islandThread, 500) == WAIT_TIMEOUT; waits++) {
        if (waits == 10) {
            IslandLog(L"The island's thread hasn't ended after 5 s");
        }
        PostThreadMessage(g_islandThreadId, WM_QUIT, 0, 0);
    }
    CloseHandle(g_islandThread);
    g_islandThread = nullptr;
    g_islandThreadId = 0;
}

////////////////////////////////////////////////////////////////////////////////
// Auto-hide.

bool SetAutoHide(bool on) {
    APPBARDATA data{sizeof(data)};
    data.hWnd = FindWindow(L"Shell_TrayWnd", nullptr);
    if (!data.hWnd) {
        return false;
    }
    const UINT state = (UINT)SHAppBarMessage(ABM_GETSTATE, &data);
    if (((state & ABS_AUTOHIDE) != 0) != on) {
        data.lParam = on ? (state | ABS_AUTOHIDE) : (state & ~ABS_AUTOHIDE);
        // ABM_SETSTATE always returns TRUE. Read back the actual state,
        // rather than forgetting ownership when the shell rejected it.
        SHAppBarMessage(ABM_SETSTATE, &data);
    }
    return IsWindow(data.hWnd) &&
           (((SHAppBarMessage(ABM_GETSTATE, &data) & ABS_AUTOHIDE) != 0) == on);
}

// Another app's auto-hide bar on the taskbar's edge (a dock, a launcher, a
// taskbar tool), or null: Windows allows one per side and answers the
// taskbar's own with a dialog ("only one auto-hide toolbar per side").
HWND OtherAutoHideBar(HWND taskbar) {
    APPBARDATA position{sizeof(position)};
    position.hWnd = taskbar;
    if (!SHAppBarMessage(ABM_GETTASKBARPOS, &position)) {
        return nullptr;
    }
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfo(MonitorFromRect(&position.rc, MONITOR_DEFAULTTONEAREST),
                        &monitor)) {
        return nullptr;
    }
    APPBARDATA asked{sizeof(asked)};
    asked.uEdge = position.uEdge;
    asked.rc = monitor.rcMonitor;
    HWND bar = (HWND)SHAppBarMessage(ABM_GETAUTOHIDEBAREX, &asked);
    if (!bar || !IsWindow(bar)) {
        return nullptr;
    }
    return IsTaskbarWindow(bar) ? nullptr : bar;
}

// A persisted flag means the user's original setting was OFF. Set it before
// changing Windows and clear it only after a confirmed restoration. If the
// user already had auto-hide on, the mod never takes ownership of it.
void UpdateAutoHide() {
    if (!OwnsTaskbar()) {
        return;
    }
    g_turnedAutoHideOn = g_turnedAutoHideOn ||
        GetUserIntValue(L"turnedAutoHideOn", 0) != 0;
    if (g_settings.autoHide && !g_unloading) {
        SetUserIntValue(L"explorerPartPid", (int)GetCurrentProcessId());
        APPBARDATA data{sizeof(data)};
        data.hWnd = FindCurrentProcessTaskbarWnd();
        if (!(SHAppBarMessage(ABM_GETSTATE, &data) & ABS_AUTOHIDE)) {
            // (Another app's auto-hide bar there: Windows would refuse with
            // its dialog; the taskbar stays as it is, and the log says
            // whose it is.)
            if (HWND other = OtherAutoHideBar(data.hWnd)) {
                WCHAR className[64] = L"";
                GetClassName(other, className, ARRAYSIZE(className));
                DWORD processId = 0;
                GetWindowThreadProcessId(other, &processId);
                IslandLog(L"Another app's auto-hide bar is on the taskbar's "
                          L"edge (%s, process %u): the taskbar's auto-hide "
                          L"is left as it is",
                          className, (unsigned)processId);
                return;
            }
            g_turnedAutoHideOn = true;
            SetUserIntValue(L"turnedAutoHideOn", 1);
            if (!SetAutoHide(true)) {
                IslandLog(L"The taskbar auto-hide setting could not be applied");
            }
        }
    } else if (g_turnedAutoHideOn) {
        if (SetAutoHide(false)) {
            g_turnedAutoHideOn = false;
            SetUserIntValue(L"turnedAutoHideOn", 0);
        } else {
            IslandLog(L"Taskbar auto-hide restoration is still pending");
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// Mod lifetime.

bool HookTaskbarDllSymbols() {
    HMODULE module =
        LoadLibraryEx(L"taskbar.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!module) {
        IslandLog(L"Failed to load taskbar.dll");
        return false;
    }

    WindhawkUtils::SYMBOL_HOOK taskbarDllHooks[] = {
        {
            {LR"(const CTaskBand::`vftable'{for `ITaskListWndSite'})"},
            &CTaskBand_ITaskListWndSite_vftable,
        },
        {
            {LR"(const CSecondaryTaskBand::`vftable'{for `ITaskListWndSite'})"},
            &CSecondaryTaskBand_ITaskListWndSite_vftable,
        },
        {
            {LR"(public: virtual class std::shared_ptr<class TaskbarHost> __cdecl CTaskBand::GetTaskbarHost(void)const )"},
            &CTaskBand_GetTaskbarHost_Original,
        },
        {
            {LR"(public: int __cdecl TaskbarHost::FrameHeight(void)const )"},
            &TaskbarHost_FrameHeight_Original,
        },
        {
            {LR"(public: virtual class std::shared_ptr<class TaskbarHost> __cdecl CSecondaryTaskBand::GetTaskbarHost(void)const )"},
            &CSecondaryTaskBand_GetTaskbarHost_Original,
        },
        {
            {LR"(public: void __cdecl std::_Ref_count_base::_Decref(void))"},
            &std__Ref_count_base__Decref_Original,
        },
        {
            {LR"(public: virtual void __cdecl TrayUI::StartTaskbar(void))"},
            &TrayUI_StartTaskbar_Original,
            TrayUI_StartTaskbar_Hook,
        },
        {
            {LR"(public: virtual struct HWND__ * __cdecl CSecondaryTray::GetTrayWindow(void))"},
            &CSecondaryTray_GetTrayWindow_Original,
        },
        {
            {LR"(public: virtual void __cdecl CSecondaryTray::InitModelAndHost(struct winrt::WindowsUdk::UI::Shell::TaskbarModel))"},
            &CSecondaryTray_InitModelAndHost_Original,
            CSecondaryTray_InitModelAndHost_Hook,
        },
        {
            {LR"(public: virtual void __cdecl TrayUI::SlideWindow(struct HWND__ *,struct tagRECT const *,struct HMONITOR__ *,bool,bool))"},
            &TrayUI_SlideWindow_Original,
            TrayUI_SlideWindow_Hook,
        },
        // Without it, the shown dock stays up with the mouse beside it.
        {
            {LR"(public: bool __cdecl TrayUI::_ShouldAutoHideTray(class AutoHideTelemetry::TaskbarAutoHideTelemetry::AutoHideOnTaskbarHide))"},
            &TrayUI__ShouldAutoHideTray_Original,
            TrayUI__ShouldAutoHideTray_Hook,
            true,
        },
        // Without these, a taskbar may still come up for an instant when an
        // app asks for attention (SlideWindow sends it back down).
        {
            {LR"(public: virtual void __cdecl TrayUI::Unhide(enum TrayCommon::TrayUnhideFlags,enum TrayCommon::UnhideRequest))"},
            &TrayUI_Unhide_Original,
            TrayUI_Unhide_Hook,
            true,
        },
        {
            {LR"(public: virtual long __cdecl CTaskBand::UnhideTray(void))"},
            &CTaskBand_UnhideTray_Original,
            CTaskBand_UnhideTray_Hook,
            true,
        },
        {
            {LR"(public: virtual long __cdecl CSecondaryTaskBand::UnhideTray(void))"},
            &CSecondaryTaskBand_UnhideTray_Original,
            CSecondaryTaskBand_UnhideTray_Hook,
            true,
        },
        {
            {LR"(public: virtual int __cdecl CTaskListWnd::PermitAutoHide(void))"},
            &CTaskListWnd_PermitAutoHide_Original,
            CTaskListWnd_PermitAutoHide_Hook,
            // Without it, the taskbar just shows itself for attention as
            // usual.
            true,
        },
        // Without these, the pill doesn't fill with downloads (see
        // PublishProgress).
        {
            {LR"(protected: void __cdecl CTaskBand::_OnSetProgressState(struct HWND__ * const,enum TBPFLAG))"},
            &CTaskBand__OnSetProgressState_Original,
            CTaskBand__OnSetProgressState_Hook,
            true,
        },
        {
            {LR"(protected: void __cdecl CTaskBand::_OnSetProgressValue(struct HWND__ * const,unsigned long))"},
            &CTaskBand__OnSetProgressValue_Original,
            CTaskBand__OnSetProgressValue_Hook,
            true,
        },
        // Without these, apps' overlay icons (like Discord's counter) don't
        // count as badges and stay as the taskbar draws them.
        {
            {LR"(protected: void __cdecl CTaskBand::_HandleOverlayIcon(struct HWND__ *,struct HICON__ *))"},
            &CTaskBand__HandleOverlayIcon_Original,
            CTaskBand__HandleOverlayIcon_Hook,
            true,
        },
        {
            {LR"(protected: void __cdecl CTaskBand::_HandleOverlayIconDescription(struct HWND__ *,void *))"},
            &CTaskBand__HandleOverlayIconDescription_Original,
            CTaskBand__HandleOverlayIconDescription_Hook,
            true,
        },
        {
            {LR"(public: virtual long __cdecl CTaskItem::SetOverlayIconDescription(unsigned short const *))"},
            &CTaskItem_SetOverlayIconDescription_Original,
            CTaskItem_SetOverlayIconDescription_Hook,
            true,
        },
        // Without these, an overlay icon set before the mod started stays as
        // the taskbar draws it until it changes (see ReadOverlayIcons).
        {
            {LR"(const CTaskBand::`vftable'{for `ITaskListManager'})"},
            &CTaskBand_ITaskListManager_vftable,
            nullptr,
            true,
        },
        {
            {LR"(const CWindowTaskItem::`vftable'{for `ITaskItem'})"},
            &CWindowTaskItem_ITaskItem_vftable,
            nullptr,
            true,
        },
        {
            {LR"(const CImmersiveTaskItem::`vftable'{for `ITaskItem'})"},
            &CImmersiveTaskItem_ITaskItem_vftable,
            nullptr,
            true,
        },
        {
            {LR"(public: virtual long __cdecl CTaskBand::GetTaskFromWindow(struct HWND__ *,struct ITaskGroup * *,struct ITaskItem * *))"},
            &CTaskBand_GetTaskFromWindow_Original,
            nullptr,
            true,
        },
        {
            {LR"(public: virtual struct HICON__ * __cdecl CTaskItem::GetOverlayIcon(void))"},
            &CTaskItem_GetOverlayIcon_Original,
            nullptr,
            true,
        },
        {
            {LR"(public: virtual unsigned short const * __cdecl CTaskItem::GetOverlayIconDescription(void))"},
            &CTaskItem_GetOverlayIconDescription_Original,
            nullptr,
            true,
        },
        // Without these, a taskbar hidden for a window in its way
        // (hiding.hideWhen) comes back only with the mouse at the bottom
        // edge (see UnhideTaskbar).
        {
            {LR"(const TrayUI::`vftable'{for `ITrayComponentHost'})"},
            &TrayUI_ITrayComponentHost_vftable,
            nullptr,
            true,
        },
        {
            {LR"(public: virtual __int64 __cdecl TrayUI::WndProc(struct HWND__ *,unsigned int,unsigned __int64,__int64,bool *))"},
            &TrayUI_WndProc_Original,
            TrayUI_WndProc_Hook,
            true,
        },
        {
            {LR"(private: void __cdecl CSecondaryTray::_Unhide(enum TrayCommon::TrayUnhideFlags,enum TrayCommon::UnhideRequest))"},
            &CSecondaryTray__Unhide_Original,
            nullptr,
            true,
        },
        {
            {LR"(private: virtual __int64 __cdecl CSecondaryTray::v_WndProc(struct HWND__ *,unsigned int,unsigned __int64,__int64))"},
            &CSecondaryTray_v_WndProc_Original,
            CSecondaryTray_v_WndProc_Hook,
            true,
        },
    };

    if (!HookSymbols(module, taskbarDllHooks, ARRAYSIZE(taskbarDllHooks))) {
        IslandLog(L"HookSymbols failed");
        return false;
    }
    return true;
}

// A shortcut's keys as kept (its key, with Win, Ctrl or Alt), or
// `fallback` when they aren't (keys without them are never recorded).
int ReadShortcut(PCWSTR key, int fallback) {
    const int value = Wh_GetIntValue(key, fallback);
    return (value & 0xFF) && (value >> 8 & 7) && !(value >> 12) ? value
                                                                 : fallback;
}

void LoadSettings() {
    // The island's own options kept in g_settings (see kPrefFields): first,
    // the Vice theme's colors before the theme made with them.
    for (const PrefField& field : kPrefFields) {
        if (field.flag || field.number) {
            PutPrefField(field.pref,
                         Wh_GetIntValue(kIslandPrefs[(int)field.pref].key,
                                        field.usual));
        }
    }
    // (Off after Windows stopped during a call, see g_ddcCrashed.)
    g_ddcCrashed = Wh_GetIntValue(L"ddcCrashed", 0) != 0;
    if (g_ddcCrashed) {
        g_settings.islandExternalBrightness = false;
    }
    LoadTheme();
    LoadNotificationScreens();
    LoadAnimationSettings();
    LoadTrayListSetting();
    const auto taskbarMode = WindhawkUtils::StringSetting::make(L"taskbarMode");
    g_settings.taskbarMode =
        wcscmp(taskbarMode, L"windowsApps") == 0
            ? decltype(g_settings.taskbarMode)::WindowsApps
        : wcscmp(taskbarMode, L"windowsTransparent") == 0
            ? decltype(g_settings.taskbarMode)::WindowsTransparent
        : wcscmp(taskbarMode, L"dock") == 0
            ? decltype(g_settings.taskbarMode)::Dock
            : decltype(g_settings.taskbarMode)::Windows;
    // The dock is made for the bottom: with the taskbar elsewhere, it stays
    // as Windows has it (the island still works), until it's back at the
    // bottom (see WatchTaskbarPlace). The transparent taskbar stays
    // transparent there, without hiding itself or growing its icons (see
    // SlidesItself).
    g_taskbarAtBottom = IsTaskbarAtBottom();
    if (!g_taskbarAtBottom &&
        g_settings.taskbarMode == decltype(g_settings.taskbarMode)::Dock) {
        IslandLog(L"The taskbar isn't at the bottom: leaving it as it is");
        g_settings.taskbarMode = decltype(g_settings.taskbarMode)::Windows;
    }
    g_settings.autoHide = Wh_GetIntSetting(L"hiding.autoHide") != 0;
    g_settings.cornerRadius =
        std::clamp(Wh_GetIntSetting(L"dock.cornerRadius"), 0, 32);
    g_settings.dockIconSize =
        std::clamp(Wh_GetIntSetting(L"dock.iconSize"), 24, 64);
    g_settings.dockIconGap =
        std::clamp(Wh_GetIntSetting(L"dock.iconGap"), 0, 32);
    g_settings.bottomGap = std::clamp(Wh_GetIntSetting(L"dock.bottomGap"), 0, 24);
    g_settings.dockBackground = Wh_GetIntSetting(L"dock.background") != 0;
    g_settings.backgroundOpacity =
        std::clamp(Wh_GetIntSetting(L"dock.backgroundOpacity"), 0, 100) / 100.0;
    g_settings.showDuration =
        std::clamp(Wh_GetIntSetting(L"hiding.showDuration"), 0, 1000);
    g_settings.hideDuration =
        std::clamp(Wh_GetIntSetting(L"hiding.hideDuration"), 0, 1000);
    g_settings.showDelay = std::clamp(Wh_GetIntSetting(L"hiding.showDelay"), 0, 2000);
    g_settings.hideDelay = std::clamp(Wh_GetIntSetting(L"hiding.hideDelay"), 0, 5000);
    {
        const auto hideWhen =
            WindhawkUtils::StringSetting::make(L"hiding.hideWhen");
        g_settings.hideWhen = wcscmp(hideWhen, L"maximized") == 0    ? 1
                              : wcscmp(hideWhen, L"windowOver") == 0 ? 2
                                                                    : 0;
    }
    g_settings.revealHeight =
        std::clamp(Wh_GetIntSetting(L"hiding.revealHeight"), 0, 120);
    g_settings.fullscreenGuard = Wh_GetIntSetting(L"hiding.fullscreenGuard") != 0;
    g_settings.hideTray = Wh_GetIntSetting(L"dock.hideTray") != 0;
    g_settings.windowsHideTray = Wh_GetIntSetting(L"windowsHideTray") != 0;
    g_settings.showIsland = Wh_GetIntSetting(L"showIsland") != 0;
    // The island's own options, chosen in it (see kIslandPrefs).
    // 0 the pill, 1 the bar, 2 the pill keeping its room.
    const int style = Wh_GetIntValue(L"islandBar", 0);
    g_settings.islandBar = style == 1;
    g_settings.islandReserve = style == 2;
    g_settings.islandMediaButtons = Wh_GetIntValue(L"mediaButtons", 0) != 0;
    g_settings.islandBanner = Wh_GetIntValue(L"bannerEnabled", 1) != 0;
    g_settings.islandBannerMinimized =
        Wh_GetIntValue(L"bannerMinimized", 0) != 0;
    g_settings.clockSeconds = Wh_GetIntValue(L"clockSeconds", -1);
    // (Read for the threads too; the control centers' lists read before are
    // old if it changed.)
    if (g_externalBrightness.exchange(g_settings.islandExternalBrightness) !=
        g_settings.islandExternalBrightness) {
        g_displayChanges++;
    }
    g_textLanguage =
        std::clamp(Wh_GetIntValue(L"islandLanguage", 0), 0, kTextLanguages);
    // (Only the island draws with them: not read in explorer, where a value
    // that isn't there costs five reads each.)
    if (!g_isExplorer) {
        LoadLookTexts();
        g_aiCustomFile = GetWholeUserStringValue(L"aiCustomFile", 1024);
        LoadAiCustomEntries();
    }
    // (Keys without Win, Ctrl or Alt are never recorded: Win+J then.)
    g_minimizeShortcut =
        ReadShortcut(L"islandMinimizeShortcut", kDefaultMinimizeShortcut);
    g_clickThroughShortcut = ReadShortcut(L"islandShortcut1", 0);
    g_launcherShortcut = ReadShortcut(L"islandShortcut2", 0);
    g_settings.pillActions = 0;
    for (const auto& action : kPillActions) {
        if (Wh_GetIntValue(kIslandPrefs[(int)action.pref].key, 0)) {
            SetPillActionBit(action.pref, true);
        }
    }
    // The look's numbers (the tray list's: see LoadTrayListSetting).
    for (const LookNumber& look : kLookNumbers) {
        if (look.value == &g_trayListIcons) {
            continue;
        }
        const IslandSlider& range = kIslandSliders[look.slider];
        // (Before it came, the texts grew with the icons.)
        const int usual = look.value == &g_settings.islandTextSize
                              ? g_settings.islandIconSize
                              : range.usual;
        *look.value = std::clamp(Wh_GetIntValue(look.key, usual), range.min,
                                 range.max);
    }
    LoadNotchSides();
    g_hidePastAfter =
        std::clamp(Wh_GetIntValue(L"calendarHidePastAfter", 0), 0, 3);
    g_calendarIcs.clear();
    for (int i = 0; i < (int)kMaxAgendas; i++) {
        const auto value =
            WindhawkUtils::StringSetting::make(L"calendarIcs[%d]", i);
        const std::wstring source = AgendaSource(value.get());
        if (!source.empty() &&
            std::find(g_calendarIcs.begin(), g_calendarIcs.end(), source) ==
                g_calendarIcs.end()) {
            g_calendarIcs.push_back(source);
        }
    }
    g_updatesEvery =
        std::clamp(Wh_GetIntValue(L"updatesCheckEvery", 0), 0,
                   (int)std::size(kUpdatesEveryHours) - 1);
    LoadProfiles();
    LoadIgnoredUpdates();
    g_islandQuiet = Wh_GetIntValue(L"islandQuiet", 0) != 0;
    LoadPillOrder();
    LoadTrayArrangement();
    // (After the options: the places hide the groups that are off.)
    LoadPlaces();
    {
        g_islandMonitor = GetWholeStringValue(L"islandMonitor", 64);
    }
    g_settings.magnification =
        std::clamp(Wh_GetIntSetting(L"icons.magnification"), 100, 200) / 100.0;
    g_settings.magnificationRange =
        std::clamp(Wh_GetIntSetting(L"icons.magnificationRange"), 40, 300);
    g_settings.onlyAppsEffects = Wh_GetIntSetting(L"icons.onlyApps") != 0;
    {
        const int widest = Wh_GetIntSetting(L"dock.maxWidth");
        g_settings.dockMaxWidth = widest <= 0 ? 0 : std::clamp(widest, 30, 100);
    }
    g_settings.bounceOnLaunch = Wh_GetIntSetting(L"icons.bounceOnLaunch") != 0;
    g_settings.keepOpenOnLaunch = Wh_GetIntSetting(L"icons.keepOpenOnLaunch") != 0;
    g_settings.keepOpenDuration =
        std::clamp(Wh_GetIntSetting(L"icons.keepOpenDuration"), 0, 5000);
    g_settings.dotIndicator = Wh_GetIntSetting(L"dock.dotIndicator") != 0;
    g_settings.dockSeparator = Wh_GetIntSetting(L"dock.separator") != 0;
    // Options that only work with another one: as if off without it.
    if (!g_settings.autoHide) {
        g_settings.keepOpenOnLaunch = false;
    }
    const auto attentionMode =
        WindhawkUtils::StringSetting::make(L"dock.attentionMode");
    g_settings.attentionMode = wcscmp(attentionMode, L"dock") == 0
                                   ? AttentionMode::Dock
                               : wcscmp(attentionMode, L"none") == 0
                                   ? AttentionMode::None
                                   : AttentionMode::Icon;
}

////////////////////////////////////////////////////////////////////////////////
// The explorer.exe part: the dock, and what the taskbar knows for the island.

// Tells the island (another process) whether taskbar.dll's symbols loaded:
// the version without them, kept in the mod's storage (the island says why
// the taskbar changed once for it, see Island::CheckTaskbarNotices), or
// none once they load.
void NoteTaskbarSymbols(bool loaded) {
    const std::wstring version = loaded ? L"" : TaskbarDllVersion();
    if (GetUserStringValue(L"taskbarNoSymbols", 64) != version) {
        SetUserStringValue(L"taskbarNoSymbols", version.c_str());
    }
}

BOOL ExplorerModInit() {
    IslandLog(L">");

    LoadSettings();
    // Turned on by the mod before Explorer last stopped (maybe a crash).
    g_turnedAutoHideOn = GetUserIntValue(L"turnedAutoHideOn", 0) != 0;

    if (!HookTaskbarDllSymbols()) {
        // Without taskbar.dll (not Windows 11's taskbar): nothing to do here.
        if (!GetModuleHandle(L"taskbar.dll")) {
            return FALSE;
        }
        // Its symbols not published yet (a Windows update of the last few
        // days): no hook was set, the taskbar stays as Windows draws it, and
        // the rest goes on (see g_taskbarSymbols). They load with Explorer
        // once Microsoft publishes them.
        IslandLog(L"No taskbar.dll symbols: the taskbar is left as it is");
        g_taskbarSymbols = false;
        g_dockUnavailable = true;
    }
    NoteTaskbarSymbols(g_taskbarSymbols);

    WindhawkUtils::SetFunctionHook(SetTimer, SetTimer_Hook,
                                   &SetTimer_Original);
    return TRUE;
}

void ExplorerModAfterInit() {
    IslandLog(L">");

    g_shellHookMessage = RegisterWindowMessage(L"SHELLHOOK");
    StartAttentionThread();
    ApplySettings();
    SubclassTaskbars();
    UpdateAutoHide();
    RefreshDockRoom();
    StartEdgeWatch();
    RequestTrayIcons();
    ReadOverlayIcons();
    StartLateStart();
}

void ExplorerModBeforeUninit() {
    IslandLog(L">");

    g_unloading = true;
    StopWatchingTaskbarPlace();
    StopLateStart();
    StopEdgeWatch();
    StopAttentionThread();
    // Restore Windows before XAML cleanup, even if a retired element fails.
    UpdateAutoHide();
    StopBigIcons();
    ApplySettings();
    // (Stopped by the settings' apply on the taskbars' thread, which also
    // starts their hide timers again; here too in case it didn't run.)
    StopTaskbarWayThread();
    UnsubclassTaskbars();
    // (One may have started in the subclass meanwhile.)
    StopWatchingTaskbarPlace();
    KeepTrayIcons();
    // (While it still knows the island's process, see there.)
    RestoreDndWithoutIsland();
    StopWatchingIslandProcess();
    StopIslandCrashNotice();
    FreeIslandAppIcons();
    if (GetUserIntValue(L"explorerPartPid", 0) == (int)GetCurrentProcessId()) {
        SetUserIntValue(L"explorerPartPid", 0);
    }
}

// The taskbar moved to another edge: once it has settled, the settings
// apply again (the dock goes away, or comes back at the bottom). On a thread
// of its own, since applying them waits for the taskbar's thread.
HANDLE g_taskbarPlaceThread;
HANDLE g_taskbarPlaceStop;
// (Started on the taskbar's thread, stopped by the unloading one. The lock
// only guards the handles: the thread is waited for outside it, since it may
// be sending to the taskbar's thread, which may be waiting for the lock.)
SRWLOCK g_taskbarPlaceLock = SRWLOCK_INIT;

void ExplorerModSettingsChanged();

// (Its stop event is its parameter.)
DWORD WINAPI TaskbarPlaceThreadProc(LPVOID parameter) {
    // (Soon: the dock's look on a taskbar at another edge makes Windows lay
    // it out wrong, see GrowTaskbarWindow.)
    if (WaitForSingleObject((HANDLE)parameter, 150) == WAIT_TIMEOUT &&
        !g_unloading && IsTaskbarAtBottom() != g_taskbarAtBottom) {
        ExplorerModSettingsChanged();
    }
    return 0;
}

void StopWatchingTaskbarPlace() {
    AcquireSRWLockExclusive(&g_taskbarPlaceLock);
    const HANDLE thread = std::exchange(g_taskbarPlaceThread, nullptr);
    const HANDLE stop = std::exchange(g_taskbarPlaceStop, nullptr);
    ReleaseSRWLockExclusive(&g_taskbarPlaceLock);
    if (thread) {
        SetEvent(stop);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    if (stop) {
        CloseHandle(stop);
    }
}

// On the taskbar's thread (not once unloading has begun: g_unloading is set
// before the first StopWatchingTaskbarPlace, so none starts after it).
void WatchTaskbarPlace() {
    AcquireSRWLockExclusive(&g_taskbarPlaceLock);
    // (One that has ended is only closed.)
    if (g_taskbarPlaceThread &&
        WaitForSingleObject(g_taskbarPlaceThread, 0) == WAIT_OBJECT_0) {
        CloseHandle(std::exchange(g_taskbarPlaceThread, nullptr));
        CloseHandle(std::exchange(g_taskbarPlaceStop, nullptr));
    }
    if (!g_unloading && !g_taskbarPlaceThread) {
        g_taskbarPlaceStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        if (g_taskbarPlaceStop) {
            g_taskbarPlaceThread =
                CreateThread(nullptr, 0, TaskbarPlaceThreadProc,
                             g_taskbarPlaceStop, 0, nullptr);
            if (!g_taskbarPlaceThread) {
                CloseHandle(std::exchange(g_taskbarPlaceStop, nullptr));
            }
        }
    }
    ReleaseSRWLockExclusive(&g_taskbarPlaceLock);
}

// Windhawk's settings change and the taskbar moving to another edge (see
// TaskbarPlaceThreadProc) apply them one at a time.
SRWLOCK g_explorerSettingsLock = SRWLOCK_INIT;

void ExplorerModSettingsChanged() {
    IslandLog(L">");

    AcquireSRWLockExclusive(&g_explorerSettingsLock);

    StopLateStart();
    LoadSettings();
    ApplySettings();
    SubclassTaskbars();
    UpdateAutoHide();
    // The bottom edge is only watched for the dock.
    StopEdgeWatch();
    StartEdgeWatch();
    RequestTrayIcons();
    StartLateStart();
    ReleaseSRWLockExclusive(&g_explorerSettingsLock);
}

////////////////////////////////////////////////////////////////////////////////
// The island's process (windhawk.exe): the island, and the new notifications
// (for the island, and for the dock's icons to bounce).

// Keeps the multithreaded apartment alive while the island's process runs.
// Its threads (media, radios, notifications) come and go, and when the last
// one leaves it, COM unloads Windows' DLLs while C++/WinRT still has their
// factories cached: the next call (opening the control center after the
// island restarted) would run code that's gone.
// Looked up at run time (not in every import library).
CO_MTA_USAGE_COOKIE g_mtaUsage;

FARPROC GetComBaseProc(PCSTR name) {
    HMODULE combase = GetModuleHandle(L"combase.dll");
    return combase ? GetProcAddress(combase, name) : nullptr;
}

BOOL WhTool_ModInit() {
    g_keepLog = true;
    IslandLog(L">");

    using CoIncrementMTAUsage_t = HRESULT(WINAPI*)(CO_MTA_USAGE_COOKIE*);
    if (auto increment = (CoIncrementMTAUsage_t)GetComBaseProc(
            "CoIncrementMTAUsage");
        !increment || FAILED(increment(&g_mtaUsage))) {
        g_mtaUsage = nullptr;
    }
    g_firstInstall = FirstInstall();
    CheckDdcCrash();
    LoadSettings();
    g_turnedDndOn = GetUserIntValue(L"turnedDndOn", 0) != 0;
    RestoreLeftoverDnd();
    // (Levels left at 0 by a process that ended without its uninit.)
    RestoreMicrophonesNow();
    StartToastWatch();
    StartIslandThread();
    return TRUE;
}

// The tool mod's process mutex (see Wh_ModInit).
extern HANDLE g_toolModProcessMutex;

void WhTool_ModUninit() {
    IslandLog(L">");

    // (No restart starts once this is set.)
    g_unloading = true;
    // Released first: a new version's process starts while this one still
    // tears the island down (it takes a moment), and would leave on finding
    // the mutex held.
    if (g_toolModProcessMutex) {
        CloseHandle(g_toolModProcessMutex);
        g_toolModProcessMutex = nullptr;
    }
    WaitForIslandRestart();
    AcquireSRWLockExclusive(&g_islandLifeLock);
    StopIslandThread();
    ReleaseSRWLockExclusive(&g_islandLifeLock);
    RestoreMicrophonesNow();
    StopToastWatch();
    // Auto-hide turned on by the explorer.exe part is turned back off by
    // that part when it unloads; from here too, but only when no explorer.exe
    // part looks after it now (Explorer was restarted without the mod). Not
    // when one does (a new version, or the mod turned off and on quickly:
    // the new part may have turned it on already).
    DWORD trayProcessId = 0;
    if (HWND tray = FindWindow(L"Shell_TrayWnd", nullptr)) {
        GetWindowThreadProcessId(tray, &trayProcessId);
    }
    if (GetUserIntValue(L"turnedAutoHideOn", 0) && trayProcessId &&
        (DWORD)GetUserIntValue(L"explorerPartPid", 0) != trayProcessId) {
        if (SetAutoHide(false)) {
            SetUserIntValue(L"turnedAutoHideOn", 0);
        } else {
            IslandLog(L"Taskbar auto-hide restoration is still pending");
        }
    }
    winrt::clear_factory_cache();
    using CoDecrementMTAUsage_t = HRESULT(WINAPI*)(CO_MTA_USAGE_COOKIE);
    if (auto decrement = (CoDecrementMTAUsage_t)GetComBaseProc(
            "CoDecrementMTAUsage");
        g_mtaUsage && decrement) {
        decrement(g_mtaUsage);
    }
    g_mtaUsage = nullptr;
}

void WhTool_ModSettingsChanged() {
    IslandLog(L">");

    WaitForIslandRestart();
    AcquireSRWLockExclusive(&g_islandLifeLock);
    // The island still on: it reads them again on its own thread and goes on
    // as it is (a panel open, a reply being typed, an animation running).
    // Turned on or off, it starts again (or stops).
    const HWND island = g_islandWnd;
    if (g_islandThread && island &&
        (Wh_GetIntSetting(L"showIsland") != 0) == g_settings.showIsland) {
        PostMessage(island, WM_APP_RELOAD_SETTINGS, 0, 0);
    } else {
        StopIslandThread();
        LoadSettings();
        // (The island turned off: the microphones it muted come back.)
        if (!g_settings.showIsland) {
            RestoreMicrophonesNow();
        }
        StartIslandThread();
    }
    ReleaseSRWLockExclusive(&g_islandLifeLock);
}

bool IsExplorerProcess() {
    WCHAR path[MAX_PATH];
    const DWORD length = GetModuleFileName(nullptr, path, ARRAYSIZE(path));
    if (!length || length == ARRAYSIZE(path)) {
        return false;
    }
    PCWSTR name = wcsrchr(path, L'\\');
    return _wcsicmp(name ? name + 1 : path, L"explorer.exe") == 0;
}

////////////////////////////////////////////////////////////////////////////////
// Windhawk tool mod implementation for mods which don't need to inject to other
// processes or hook other functions. Context:
// https://github.com/ramensoftware/windhawk/wiki/Mods-as-tools:-Running-mods-in-a-dedicated-process
//
// The mod will load and run in a dedicated windhawk.exe process.
//
// Paste the code below as part of the mod code, and use these callbacks:
// * WhTool_ModInit
// * WhTool_ModSettingsChanged
// * WhTool_ModUninit
//
// Currently, other callbacks are not supported.
//
// This mod also targets explorer.exe: there, each callback calls the explorer
// part instead (the lines marked "explorer.exe part").

bool g_isToolModProcessLauncher;
HANDLE g_toolModProcessMutex;

void WINAPI EntryPoint_Hook() {
    Wh_Log(L">");
    ExitThread(0);
}

BOOL Wh_ModInit() {
    // The mod's own module, for its window classes (both processes).
    GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                          GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                      (LPCWSTR)&Wh_ModInit, &g_module);

    // explorer.exe part.
    if (IsExplorerProcess()) {
        g_isExplorer = true;
        return ExplorerModInit();
    }

    DWORD sessionId;
    if (ProcessIdToSessionId(GetCurrentProcessId(), &sessionId) &&
        sessionId == 0) {
        return FALSE;
    }

    bool isExcluded = false;
    bool isToolModProcess = false;
    bool isCurrentToolModProcess = false;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLine(), &argc);
    if (!argv) {
        Wh_Log(L"CommandLineToArgvW failed");
        return FALSE;
    }

    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"-service") == 0 ||
            wcscmp(argv[i], L"-service-start") == 0 ||
            wcscmp(argv[i], L"-service-stop") == 0) {
            isExcluded = true;
            break;
        }
    }

    for (int i = 1; i < argc - 1; i++) {
        if (wcscmp(argv[i], L"-tool-mod") == 0) {
            isToolModProcess = true;
            if (wcscmp(argv[i + 1], WH_MOD_ID) == 0) {
                isCurrentToolModProcess = true;
            }
            break;
        }
    }

    LocalFree(argv);

    if (isExcluded) {
        return FALSE;
    }

    if (isCurrentToolModProcess) {
        g_toolModProcessMutex =
            CreateMutex(nullptr, TRUE, L"windhawk-tool-mod_" WH_MOD_ID);
        if (!g_toolModProcessMutex) {
            Wh_Log(L"CreateMutex failed");
            ExitProcess(1);
        }

        if (GetLastError() == ERROR_ALREADY_EXISTS) {
            Wh_Log(L"Tool mod already running (%s)", WH_MOD_ID);
            ExitProcess(1);
        }

        if (!WhTool_ModInit()) {
            ExitProcess(1);
        }

        IMAGE_DOS_HEADER* dosHeader =
            (IMAGE_DOS_HEADER*)GetModuleHandle(nullptr);
        IMAGE_NT_HEADERS* ntHeaders =
            (IMAGE_NT_HEADERS*)((BYTE*)dosHeader + dosHeader->e_lfanew);

        DWORD entryPointRVA = ntHeaders->OptionalHeader.AddressOfEntryPoint;
        void* entryPoint = (BYTE*)dosHeader + entryPointRVA;

        Wh_SetFunctionHook(entryPoint, (void*)EntryPoint_Hook, nullptr);
        return TRUE;
    }

    if (isToolModProcess) {
        return FALSE;
    }

    g_isToolModProcessLauncher = true;
    return TRUE;
}

void Wh_ModAfterInit() {
    // explorer.exe part.
    if (g_isExplorer) {
        ExplorerModAfterInit();
        return;
    }

    if (!g_isToolModProcessLauncher) {
        return;
    }

    WCHAR currentProcessPath[MAX_PATH];
    switch (GetModuleFileName(nullptr, currentProcessPath,
                              ARRAYSIZE(currentProcessPath))) {
        case 0:
        case ARRAYSIZE(currentProcessPath):
            Wh_Log(L"GetModuleFileName failed");
            return;
    }

    WCHAR
    commandLine[MAX_PATH + 2 +
                (sizeof(L" -tool-mod \"" WH_MOD_ID "\"") / sizeof(WCHAR)) - 1];
    swprintf_s(commandLine, L"\"%s\" -tool-mod \"%s\"", currentProcessPath,
               WH_MOD_ID);

    HMODULE kernelModule = GetModuleHandle(L"kernelbase.dll");
    if (!kernelModule) {
        kernelModule = GetModuleHandle(L"kernel32.dll");
        if (!kernelModule) {
            Wh_Log(L"No kernelbase.dll/kernel32.dll");
            return;
        }
    }

    using CreateProcessInternalW_t = BOOL(WINAPI*)(
        HANDLE hUserToken, LPCWSTR lpApplicationName, LPWSTR lpCommandLine,
        LPSECURITY_ATTRIBUTES lpProcessAttributes,
        LPSECURITY_ATTRIBUTES lpThreadAttributes, WINBOOL bInheritHandles,
        DWORD dwCreationFlags, LPVOID lpEnvironment, LPCWSTR lpCurrentDirectory,
        LPSTARTUPINFOW lpStartupInfo,
        LPPROCESS_INFORMATION lpProcessInformation,
        PHANDLE hRestrictedUserToken);
    CreateProcessInternalW_t pCreateProcessInternalW =
        (CreateProcessInternalW_t)GetProcAddress(kernelModule,
                                                 "CreateProcessInternalW");
    if (!pCreateProcessInternalW) {
        Wh_Log(L"No CreateProcessInternalW");
        return;
    }

    STARTUPINFO si{
        .cb = sizeof(STARTUPINFO),
        .dwFlags = STARTF_FORCEOFFFEEDBACK,
    };
    PROCESS_INFORMATION pi;
    if (!pCreateProcessInternalW(nullptr, currentProcessPath, commandLine,
                                 nullptr, nullptr, FALSE, NORMAL_PRIORITY_CLASS,
                                 nullptr, nullptr, &si, &pi, nullptr)) {
        Wh_Log(L"CreateProcess failed");
        return;
    }

    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

// explorer.exe part (not part of the tool mod snippet).
void Wh_ModBeforeUninit() {
    if (g_isExplorer) {
        ExplorerModBeforeUninit();
    }
}

void Wh_ModSettingsChanged() {
    // explorer.exe part.
    if (g_isExplorer) {
        ExplorerModSettingsChanged();
        return;
    }

    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModSettingsChanged();
}

void Wh_ModUninit() {
    // explorer.exe part.
    if (g_isExplorer) {
        return;
    }

    if (g_isToolModProcessLauncher) {
        return;
    }

    WhTool_ModUninit();
    ExitProcess(0);
}
