#pragma once
// Its two events closed (under g_bigIconJobsLock).
void CloseBigIconEvents() {
    CloseHandles({&g_bigIconWake, &g_bigIconStop});
}

// Set on the threads that wait without handling messages (the big icons',
// the thumbnails'): the shell's app resolver isn't used there (measured:
// Explorer hung as TeamViewer opened), see FindAppIdWindow.
thread_local bool t_noAppResolver = false;

DWORD WINAPI BigIconThreadProc(LPVOID) {
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    t_noAppResolver = true;
    const HANDLE events[] = {g_bigIconStop, g_bigIconWake};
    while (WaitForMultipleObjects(2, events, FALSE, INFINITE) ==
           WAIT_OBJECT_0 + 1) {
        for (;;) {
            std::wstring key;
            std::wstring appId;
            int pixels = 0;
            HWND window = nullptr;
            AcquireSRWLockExclusive(&g_bigIconJobsLock);
            for (auto& job : g_bigIconJobs) {
                if (job.state == 0) {
                    job.state = 1;
                    key = job.key;
                    appId = job.appId;
                    pixels = job.pixels;
                    window = job.window;
                    break;
                }
            }
            ReleaseSRWLockExclusive(&g_bigIconJobsLock);
            if (key.empty() ||
                WaitForSingleObject(g_bigIconStop, 0) == WAIT_OBJECT_0) {
                break;
            }
            // (A pinned shortcut's icon of its own first: the taskbar shows
            // that one. Then the shell's, its windows' relaunch icon among
            // them (a browser profile's picture); only then its window's
            // program, for an app without any like TeamViewer; not for a
            // packaged app: its window may be the frame of another process.)
            // (An empty picture counts as none, see BitmapIsBlank.)
            auto drawn = [](HBITMAP picture) {
                if (picture && BitmapIsBlank(picture)) {
                    DeleteObject(picture);
                    picture = nullptr;
                }
                return picture;
            };
            HBITMAP bitmap = drawn(PinnedShortcutIconBitmap(appId, pixels));
            if (!bitmap) {
                bitmap = drawn(LoadAppIconBitmap(nullptr, appId, pixels));
            }
            if (!bitmap && window &&
                appId.find(L'!') == std::wstring::npos) {
                bitmap = drawn(LoadAppIconBitmap(window, appId, pixels));
            }
            // (None from the shell: its window's own, as the taskbar shows.)
            if (!bitmap) {
                bitmap = drawn(AppWindowIconBitmap(appId, window, pixels));
            }
            AcquireSRWLockExclusive(&g_bigIconJobsLock);
            auto it = std::find_if(
                g_bigIconJobs.begin(), g_bigIconJobs.end(),
                [&](const BigIconJob& job) { return job.key == key; });
            if (it != g_bigIconJobs.end()) {
                it->bitmap = std::exchange(bitmap, nullptr);
                it->state = 2;
            }
            ReleaseSRWLockExclusive(&g_bigIconJobsLock);
            if (bitmap) {
                DeleteObject(bitmap);
            }
            if (HWND taskbar = FindCurrentProcessTaskbarWnd()) {
                PostMessage(taskbar, g_bigIconsReadMessage, 0, 0);
            }
        }
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return 0;
}

// The windows of the apps whose big icons were just asked for (see
// TakeBigIcon), looked for on the taskbar's thread out of a frame (a posted
// message): the shell's app resolver (for an app that sets its ID on its
// process) isn't used from the big icon thread (measured: Explorer hung as
// TeamViewer opened). `look` false: they're read without one.
void FindBigIconWindows(bool look) {
    std::vector<std::wstring> appIds;
    AcquireSRWLockExclusive(&g_bigIconJobsLock);
    for (const auto& job : g_bigIconJobs) {
        if (job.state == -1) {
            appIds.push_back(job.appId);
        }
    }
    ReleaseSRWLockExclusive(&g_bigIconJobsLock);
    if (appIds.empty()) {
        return;
    }
    std::vector<HWND> windows;
    for (const auto& appId : appIds) {
        windows.push_back(look ? FindTaskbarAppWindow(appId) : nullptr);
    }
    AcquireSRWLockExclusive(&g_bigIconJobsLock);
    for (auto& job : g_bigIconJobs) {
        for (size_t i = 0; job.state == -1 && i < appIds.size(); i++) {
            if (appIds[i] == job.appId) {
                job.window = windows[i];
                job.state = 0;
            }
        }
    }
    const HANDLE wake = g_bigIconWake;
    ReleaseSRWLockExclusive(&g_bigIconJobsLock);
    if (wake) {
        SetEvent(wake);
    }
}

// Asks for an app's big icon at `pixels` (see BigIconJob); its picture if
// it's been read (true; nullptr for none), taken out of the jobs.
bool TakeBigIcon(const std::wstring& key,
                 const std::wstring& appId,
                 int pixels,
                 HBITMAP* bitmap) {
    *bitmap = nullptr;
    bool read = false;
    bool asked = false;
    AcquireSRWLockExclusive(&g_bigIconJobsLock);
    auto it =
        std::find_if(g_bigIconJobs.begin(), g_bigIconJobs.end(),
                     [&](const BigIconJob& job) { return job.key == key; });
    if (it != g_bigIconJobs.end()) {
        if (it->state == 2) {
            *bitmap = it->bitmap;
            g_bigIconJobs.erase(it);
            read = true;
        }
    } else if (!g_unloading) {
        // (Its thread made the first time, never once unloading.)
        if (!g_bigIconThread) {
            g_bigIconWake = CreateEvent(nullptr, FALSE, FALSE, nullptr);
            g_bigIconStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
            if (g_bigIconWake && g_bigIconStop) {
                g_bigIconThread = CreateThread(nullptr, 0, BigIconThreadProc,
                                               nullptr, 0, nullptr);
            }
            // (Without it, let go: the next try makes them again.)
            if (!g_bigIconThread) {
                CloseBigIconEvents();
            }
        }
        if (g_bigIconThread) {
            g_bigIconJobs.push_back({key, appId, pixels, -1});
            asked = true;
        }
    }
    ReleaseSRWLockExclusive(&g_bigIconJobsLock);
    // (Its window looked for after this frame, see FindBigIconWindows;
    // without the taskbar's window to post to, read without it.)
    if (asked) {
        const HWND taskbar = FindCurrentProcessTaskbarWnd();
        if (!taskbar || !PostMessage(taskbar, g_bigIconsReadMessage, 1, 0)) {
            FindBigIconWindows(false);
        }
    }
    return read;
}

// Its thread stopped and what it read let go (unloading).
void StopBigIcons() {
    AcquireSRWLockExclusive(&g_bigIconJobsLock);
    const HANDLE thread = std::exchange(g_bigIconThread, nullptr);
    ReleaseSRWLockExclusive(&g_bigIconJobsLock);
    if (thread) {
        SetEvent(g_bigIconStop);
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    AcquireSRWLockExclusive(&g_bigIconJobsLock);
    for (const auto& job : g_bigIconJobs) {
        if (job.bitmap) {
            DeleteObject(job.bitmap);
        }
    }
    std::vector<BigIconJob>().swap(g_bigIconJobs);
    CloseBigIconEvents();
    ReleaseSRWLockExclusive(&g_bigIconJobsLock);
}

// Whether a big icon read as none is due to be asked for again (see
// kBigIconRetrySeconds).
bool BigIconRetryDue(const std::wstring& key) {
    if (!g_bigIconMisses) {
        return false;
    }
    for (const auto& miss : *g_bigIconMisses) {
        if (miss.key == key) {
            return miss.at > 0 && NowSeconds() >= miss.at;
        }
    }
    return false;
}

// A big icon read: found (its misses forgotten), or none again (asked for
// again after the next wait, see kBigIconRetrySeconds).
void NoteBigIconRead(const std::wstring& key, bool found) {
    auto& misses =
        g_bigIconMisses ? *g_bigIconMisses : g_bigIconMisses.emplace();
    auto it = std::find_if(
        misses.begin(), misses.end(),
        [&](const BigIconMiss& miss) { return miss.key == key; });
    if (found) {
        if (it != misses.end()) {
            misses.erase(it);
        }
        return;
    }
    if (it == misses.end()) {
        // (A few apps' kept, like their icons, see BigAppIcon.)
        constexpr size_t kMaxMisses = 64;
        if (misses.size() >= kMaxMisses) {
            misses.erase(misses.begin(), misses.begin() + kMaxMisses / 2);
        }
        misses.push_back({key});
        it = std::prev(misses.end());
    }
    const int last = (int)std::size(kBigIconRetrySeconds) - 1;
    const double now = NowSeconds();
    it->at = now + kBigIconRetrySeconds[std::min(it->tries, last)];
    it->tries++;
    // (The soonest one due wakes the dock.)
    double soonest = it->at;
    for (const auto& miss : misses) {
        if (miss.at > now) {
            soonest = std::min(soonest, miss.at);
        }
    }
    if (HWND taskbar = FindCurrentProcessTaskbarWnd()) {
        SetTimer(taskbar, kBigIconRetryTimerId,
                 (UINT)std::ceil((soonest - now) * 1000), nullptr);
    }
}

Media::ImageSource BigAppIcon(const std::wstring& appId, int pixels) {
    pixels = BigIconPixels(pixels);
    const std::wstring key = std::to_wstring(pixels) + L"|" + appId;
    auto& icons = g_bigIcons ? *g_bigIcons : g_bigIcons.emplace();
    for (auto it = icons.begin(); it != icons.end(); ++it) {
        if (it->first != key) {
            continue;
        }
        // (None read before: asked for again once due.)
        if (!it->second && BigIconRetryDue(key)) {
            icons.erase(it);
            break;
        }
        return it->second;
    }
    // (Not read yet: the taskbar's own picture meanwhile.)
    HBITMAP bitmap = nullptr;
    if (!TakeBigIcon(key, appId, pixels, &bitmap)) {
        return nullptr;
    }
    Media::ImageSource source{nullptr};
    if (bitmap) {
        source = PictureFromBitmap(bitmap);
        DeleteObject(bitmap);
    }
    // The oldest go past a limit (the icons showing keep theirs).
    constexpr size_t kMaxBigIcons = 64;
    if (icons.size() >= kMaxBigIcons) {
        icons.erase(icons.begin(), icons.begin() + kMaxBigIcons / 2);
    }
    icons.push_back({key, source});
    NoteBigIconRead(key, source != nullptr);
    return source;
}

// Shows the app's big icon on its button, unless it already does. The
// taskbar sets its picture again when the app's icon changes (or the button
// is reused for another app): the new one is replaced in turn. Not when the
// picture is bound to the taskbar's data (replacing it would drop that).
void UseBigIcon(DockIcon& icon, FrameworkElement const& button, int pixels) {
    auto image = icon.image.get().try_as<Controls::Image>();
    if (!image) {
        return;
    }
    // (The button reused for another app may keep the big picture of the one
    // before: the taskbar doesn't always set its own again. Measured at
    // sign-in: Discord's stayed on Windhawk's button.)
    const std::wstring appId = GetButtonAppId(button);
    // Reused for another app (not a button without an ID for a moment): the
    // taskbar's own picture kept is the other app's, none to put back.
    // Unless the taskbar set it just before, over the other app's big one,
    // the ID changing a moment after the picture (measured: the Terminal's
    // big icon left on TeamViewer's button, taken when the Terminal
    // closed): this app's then, shown again.
    if (!appId.empty() && !icon.bigAppId.empty() && appId != icon.bigAppId) {
        if (icon.ownSource && icon.ownFreshAt &&
            NowSeconds() - icon.ownFreshAt < 2) {
            if (icon.bigSource && image.Source() == icon.bigSource) {
                image.Source(icon.ownSource);
            }
            icon.ownAppId = appId;
            icon.bigSource = nullptr;
            icon.bigPixels = 0;
            icon.bigAppId.clear();
        } else {
            icon.ownSource = nullptr;
            icon.ownAppId.clear();
            icon.ownEmpty = false;
        }
        icon.ownFreshAt = 0;
    }
    const auto source = image.Source();
    const bool shownBig = icon.bigSource && source == icon.bigSource;
    const bool sameApp = appId == icon.bigAppId;
    // (Also with no picture from the taskbar: measured for a window whose
    // app sets its ID on its process, its button left empty.)
    if (shownBig && sameApp && icon.bigPixels == BigIconPixels(pixels)) {
        return;
    }
    if (image.ReadLocalValue(Controls::Image::SourceProperty())
            .try_as<Data::BindingExpression>()) {
        return;
    }
    auto big = appId.empty() ? nullptr : BigAppIcon(appId, pixels);
    if (!big) {
        // The button reused for this app still showing the big picture of
        // the one before, and this one has none (read, nothing found): not
        // left on it (the Riot Client's button showed FileZilla's, closed
        // before it opened).
        const std::wstring key =
            std::to_wstring(BigIconPixels(pixels)) + L"|" + appId;
        const bool none =
            !appId.empty() && g_bigIcons &&
            std::any_of(g_bigIcons->begin(), g_bigIcons->end(),
                        [&](const auto& entry) {
                            return entry.first == key && !entry.second;
                        });
        if (shownBig && !sameApp && none) {
            image.Source(nullptr);
            icon.bigSource = nullptr;
            icon.bigPixels = 0;
            icon.bigAppId.clear();
        }
        return;
    }
    // (At the size it has: a bigger picture mustn't make it bigger. Without
    // a picture it has none: another app's icon's, all of one size.)
    if (std::isnan(image.Width()) || std::isnan(image.Height())) {
        double width = image.ActualWidth();
        double height = image.ActualHeight();
        for (const auto& other : g_dock.icons) {
            if (width > 0 && height > 0) {
                break;
            }
            if (auto otherImage = other.image.get();
                other.app && otherImage && otherImage.ActualWidth() > 0 &&
                otherImage.ActualHeight() > 0) {
                width = otherImage.ActualWidth();
                height = otherImage.ActualHeight();
            }
        }
        if (width <= 0 || height <= 0) {
            return;
        }
        SetStyled(image, FrameworkElement::WidthProperty(),
                  winrt::box_value(width));
        SetStyled(image, FrameworkElement::HeightProperty(),
                  winrt::box_value(height));
    }
    // (Another size of it: the taskbar's own is still the one kept. Set
    // again over this app's big one: maybe the next app's, see above.)
    if (!shownBig) {
        icon.ownFreshAt = icon.bigSource && sameApp ? NowSeconds() : 0;
        icon.ownSource = source;
        icon.ownAppId = appId;
        icon.ownEmpty = !source;
    }
    icon.bigSource = big;
    icon.bigPixels = BigIconPixels(pixels);
    icon.bigAppId = appId;
    image.Source(big);
}

// The taskbar's own picture back.
void RestoreDockIcon(DockIcon& icon) {
    // (Put back unless the button shows another app now; one without an ID
    // at the moment is taken as the same.)
    auto button = icon.button.get();
    const std::wstring appId = button ? GetButtonAppId(button) : std::wstring();
    const auto sameApp = [&](const std::wstring& saved) {
        return appId.empty() || SameDockIconApp(saved, appId);
    };
    if (auto image = icon.image.get().try_as<Controls::Image>();
        image && (icon.ownSource || icon.ownEmpty) && icon.bigSource &&
        image.Source() == icon.bigSource && sameApp(icon.ownAppId)) {
        image.Source(icon.ownSource);
    }
    icon.ownSource = nullptr;
    icon.ownAppId.clear();
    icon.ownFreshAt = 0;
    icon.ownEmpty = false;
    icon.bigSource = nullptr;
    icon.bigPixels = 0;
    icon.bigAppId.clear();
    if (auto image = icon.overlayImage.get();
        image && icon.overlayBig && image.Source() == icon.overlayBig) {
        image.Source(sameApp(icon.overlayAppId) ? icon.overlayOwn : nullptr);
    }
    icon.overlayOwn = nullptr;
    icon.overlayBig = nullptr;
    icon.overlayAppId.clear();
}

void CheckDockItems() {
    auto repeater = g_dock.repeater.get();
    if (!repeater) {
        return;
    }
    const int count = Media::VisualTreeHelper::GetChildrenCount(repeater);
    if (count != g_dock.itemCount) {
        g_dock.itemCount = count;
        RescanDockIcons();
        WatchBadgesAndPublish();
    }
}

void SetupDockBehavior(HWND hWnd,
                       FrameworkElement const& frame,
                       FrameworkElement const& background) {
    g_dock.wnd = hWnd;
    g_dock.frame = winrt::make_weak(frame);
    g_dock.background = winrt::make_weak(background);
    auto repeater = FindByName(frame, L"TaskbarFrameRepeater");
    g_dock.repeater = winrt::make_weak(repeater ? repeater : frame);
    g_dock.itemCount = -1;
    g_dock.since = NowSeconds();

    // Pointer events reach the frame even when a button handles them.
    g_dock.pointerHandler = winrt::box_value(Input::PointerEventHandler(
        [](winrt::Windows::Foundation::IInspectable const&,
           Input::PointerRoutedEventArgs const&) { StartRendering(); }));
    frame.AddHandler(UIElement::PointerMovedEvent(), g_dock.pointerHandler,
                     true);
    g_dock.pressedHandler = winrt::box_value(Input::PointerEventHandler(
        [hWnd](winrt::Windows::Foundation::IInspectable const&,
               Input::PointerRoutedEventArgs const& args) {
            g_dockPressedAt = NowSeconds();
            if (args.GetCurrentPoint(nullptr)
                    .Properties()
                    .IsRightButtonPressed()) {
                g_dockRightPressedAt = g_dockPressedAt;
                g_dockRightPressedWnd = hWnd;
            }
            DockScope scope(hWnd);
            Safely(L"A click on the taskbar", [&] { OnDockPressed(args); });
        }));
    frame.AddHandler(UIElement::PointerPressedEvent(), g_dock.pressedHandler,
                     true);
    // The wheel scrolls the dock's box (only when it has more apps than
    // fit: otherwise the taskbar keeps it).
    g_dock.scroll = 0;
    g_dock.scrollMax = 0;
    g_dock.wheelHandler = winrt::box_value(Input::PointerEventHandler(
        [hWnd](winrt::Windows::Foundation::IInspectable const&,
               Input::PointerRoutedEventArgs const& args) {
            DockScope scope(hWnd);
            Safely(L"The wheel on the taskbar", [&] {
                if (g_dock.scrollMax <= 0 || !IsDock()) {
                    return;
                }
                const int delta = args.GetCurrentPoint(nullptr)
                                      .Properties()
                                      .MouseWheelDelta();
                g_dock.scroll = std::clamp(
                    g_dock.scroll - delta / 120.0 * g_dockScrollStep, 0.0,
                    g_dock.scrollMax);
                args.Handled(true);
                StartRendering();
            });
        }));
    frame.AddHandler(UIElement::PointerWheelChangedEvent(), g_dock.wheelHandler,
                     true);
    g_dock.pointerTarget = winrt::make_weak(frame);

    // New and closed apps change the number of buttons.
    g_dock.layoutRevoker = frame.LayoutUpdated(
        winrt::auto_revoke,
        [hWnd](winrt::Windows::Foundation::IInspectable const&,
               winrt::Windows::Foundation::IInspectable const&) {
            DockScope scope(hWnd);
            Safely(L"Following the layout", [] {
                CheckDockItems();
                RefreshPinnedApps();
                // Positions may have changed: line the icons up again.
                // Moving them doesn't cause another layout pass.
                StartRendering();
                // Looking for new badges, at most twice a second.
                if (NowSeconds() - g_lastBadgeScan > 0.5) {
                    g_lastBadgeScan = NowSeconds();
                    WatchBadgesAndPublish();
                }
            });
        });
    CheckDockItems();
    Safely(L"Reading the pinned apps", [] { RefreshPinnedApps(); });
    StartRendering();
    if (!g_dock.isMain) {
        return;
    }

    // Badges fade in and out, so they're also checked every second.
    g_badgeTimer = DispatcherTimer();
    g_badgeTimer.Interval(std::chrono::seconds(1));
    g_badgeTimer.Tick([](winrt::Windows::Foundation::IInspectable const&,
                         winrt::Windows::Foundation::IInspectable const&) {
        if (!g_unloading) {
            Safely(L"Watching the badges", [] { WatchBadgesAndPublish(); });
            Safely(L"Measuring the icons' extras",
                   [] { MeasureDockExtras(); });
            Safely(L"Following the progress", [] { RecheckProgress(); });
        }
    });
    g_badgeTimer.Start();
}

