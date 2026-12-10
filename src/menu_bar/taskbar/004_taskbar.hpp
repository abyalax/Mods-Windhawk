#pragma once
// Where a button is drawn this frame, in the taskbar's coordinates, for
// UpdateDots.
struct IconPlacement {
    double buttonTop;   // Layout position, before the mod's transforms.
    double originY;     // Scaling origin, in the button's coordinates.
    double offsetY;     // The button's vertical move (alignment + bounce).
    double iconBottom;  // The resting icon's bottom edge.
    double dockBottom;  // The dock background's bottom edge.
};

// Keeps the icon's dots round, small, just below the icon, and still while
// the icon grows and bounces, like on macOS. The dots are inside the button
// that grows and bounces, so they're moved and scaled back.
void UpdateDots(DockIcon& icon, const IconPlacement& place) {
    auto button = icon.button.get();
    if (!button || g_unloading) {
        return;
    }
    // An open app without its dot yet: its line came after the button was
    // seen (a pinned app opened from the dock), made a dot now (on the dock
    // with its dots chosen, see RescanDockIcons).
    if (icon.open && g_settings.dotIndicator && IsDock() &&
        std::none_of(icon.dots.begin(), icon.dots.end(),
                     [](const DockIcon::Dot& dot) {
                         return dot.rectangle.get() != nullptr;
                     })) {
        MakeDots(icon, button);
    }
    const double magnification =
        std::max(icon.magnification * icon.baseScale, 0.01);
    const double dotCenter =
        std::min(place.iconBottom + kDotGap + kDotSize / 2,
                 place.dockBottom - kDotSize / 2 - 1);

    for (auto& dot : icon.dots) {
        auto rectangle = dot.rectangle.get();
        if (!rectangle) {
            continue;
        }
        const double width = rectangle.ActualWidth();
        const double height = rectangle.ActualHeight();
        auto parent =
            Media::VisualTreeHelper::GetParent(rectangle).try_as<UIElement>();
        if (width <= 0 || height <= 0 || !parent) {
            continue;
        }

        // Rounded fully before scaling, so it's a circle after. Only set when
        // it changes: a new radius makes the taskbar lay itself out again,
        // which would render another frame, and so on.
        if (rectangle.RadiusX() != width / 2 ||
            rectangle.RadiusY() != height / 2) {
            SetStyled(rectangle, Shapes::Rectangle::RadiusXProperty(),
                      winrt::box_value(width / 2));
            SetStyled(rectangle, Shapes::Rectangle::RadiusYProperty(),
                      winrt::box_value(height / 2));
        }
        dot.scale.ScaleX(kDotSize / (width * magnification));
        dot.scale.ScaleY(kDotSize / (height * magnification));

        // The line's center, in the button's coordinates.
        const auto offset = rectangle.ActualOffset();
        const double center = parent.TransformToVisual(button)
                                  .TransformPoint({offset.x, offset.y})
                                  .Y +
                              height / 2;
        // A point `y` of the button is drawn at
        //   buttonTop + originY + (y - originY) * magnification + offsetY.
        // This is the move that puts the line's center at `dotCenter`.
        dot.move.Y((dotCenter - place.buttonTop - place.originY -
                    place.offsetY) /
                       magnification +
                   place.originY - center);
    }
}

void MakeDots(DockIcon& icon, FrameworkElement const& button) {
    std::vector<FrameworkElement> indicators;
    FindAllUnder(button, L"RunningIndicator", {}, indicators);

    // (Again later for new lines: the ones gone let go, the ones already
    // dots left as they are.)
    std::erase_if(icon.dots, [](const DockIcon::Dot& dot) {
        return !dot.rectangle.get();
    });
    for (const auto& element : indicators) {
        auto rectangle = element.try_as<Shapes::Rectangle>();
        if (!rectangle || std::any_of(icon.dots.begin(), icon.dots.end(),
                                      [&](const DockIcon::Dot& dot) {
                                          return dot.rectangle.get() ==
                                                 rectangle;
                                      })) {
            continue;
        }
        DockIcon::Dot dot;
        dot.rectangle = winrt::make_weak(rectangle);
        Media::TransformGroup transforms;
        transforms.Children().Append(dot.scale = Media::ScaleTransform());
        transforms.Children().Append(dot.move = Media::TranslateTransform());
        SetStyled(rectangle, UIElement::RenderTransformProperty(), transforms);
        SetStyled(rectangle, UIElement::RenderTransformOriginProperty(),
                  winrt::box_value(winrt::Windows::Foundation::Point{0.5f, 0.5f}));
        icon.dots.push_back(dot);

        // The line changes size with the app's state.
        g_dotRevokers.push_back(rectangle.SizeChanged(
            winrt::auto_revoke,
            [weakButton = winrt::make_weak(button)](
                winrt::Windows::Foundation::IInspectable const&,
                SizeChangedEventArgs const&) {
                if (weakButton.get()) {
                    StartRendering();
                }
            }));
    }
}

// The apps pinned to the taskbar (their AppUserModelIDs), for the dock's
// separator (dock.separator): read from its shortcuts when Windows' pinned
// list changes (see RefreshPinnedApps), on the taskbar's thread out of a
// frame. A new version number makes each button look itself up again.
std::vector<std::wstring> g_pinnedApps;
bool g_pinnedRead;
unsigned g_pinnedVersion = 1;
FILETIME g_pinnedStamp{};
double g_pinnedCheckAt;
// How much room the line takes between the icons, besides their gap.
constexpr double kDockSeparatorRoom = 12;

// (Defined further down.)
std::vector<std::wstring> ReadPinnedAppIds();

// When Windows' pinned list was last written (its key's time in the
// registry); 0 if there's none.
FILETIME PinnedListStamp() {
    FILETIME stamp{};
    HKEY key = nullptr;
    if (RegOpenKeyEx(HKEY_CURRENT_USER,
                     L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                     L"Taskband",
                     0, KEY_QUERY_VALUE, &key) == ERROR_SUCCESS) {
        RegQueryInfoKey(key, nullptr, nullptr, nullptr, nullptr, nullptr,
                        nullptr, nullptr, nullptr, nullptr, nullptr, &stamp);
        RegCloseKey(key);
    }
    return stamp;
}

// The pinned apps read again when the list is read for the first time or
// Windows changed it (looked at once a second at most; only with the
// option on).
void RefreshPinnedApps() {
    if (!g_settings.dockSeparator) {
        return;
    }
    const double now = NowSeconds();
    if (g_pinnedRead && now - g_pinnedCheckAt < 1) {
        return;
    }
    g_pinnedCheckAt = now;
    const FILETIME stamp = PinnedListStamp();
    if (g_pinnedRead && CompareFileTime(&stamp, &g_pinnedStamp) == 0) {
        return;
    }
    g_pinnedStamp = stamp;
    g_pinnedApps = ReadPinnedAppIds();
    g_pinnedRead = true;
    g_pinnedVersion++;
    StartRendering();
}

// 1 for an app pinned to the taskbar, 0 for one that isn't, -1 for a button
// that isn't an app (or an app not known yet).
int DockIconKind(DockIcon& icon, FrameworkElement const& button) {
    if (!icon.app || !g_pinnedRead) {
        return -1;
    }
    if (icon.pinnedVersion != g_pinnedVersion) {
        const std::wstring id = GetButtonAppId(button);
        if (id.empty()) {
            return -1;
        }
        icon.pinnedVersion = g_pinnedVersion;
        icon.pinned = std::any_of(g_pinnedApps.begin(), g_pinnedApps.end(),
                                  [&](const std::wstring& pinned) {
                                      return _wcsicmp(pinned.c_str(),
                                                      id.c_str()) == 0;
                                  })
                          ? 1
                          : 0;
    }
    return icon.pinned;
}

// Where the dock's line goes: the index of the first app that isn't pinned
// after the last one that is, or kinds.size() for none. `kinds`: each button
// as DockIconKind says, in the order shown.
size_t DockSeparatorIndex(const std::vector<int>& kinds) {
    size_t lastPinned = kinds.size();
    for (size_t i = 0; i < kinds.size(); i++) {
        if (kinds[i] == 1) {
            lastPinned = i;
        }
    }
    if (lastPinned == kinds.size()) {
        return kinds.size();
    }
    for (size_t i = lastPinned + 1; i < kinds.size(); i++) {
        if (kinds[i] == 0) {
            return i;
        }
    }
    return kinds.size();
}

// Finds the dock's buttons and prepares the ones it hasn't seen yet. Called
// again whenever the number of buttons changes.
void RescanDockIcons() {
    auto frame = g_dock.frame.get();
    if (!frame) {
        return;
    }

    std::erase_if(g_dock.icons, [](const DockIcon& icon) {
        return !icon.button.get();
    });

    std::vector<FrameworkElement> buttons;
    FindAllUnder(frame, nullptr,
                 {L"Taskbar.TaskListButton", L"Taskbar.ExperienceToggleButton",
                  L"Taskbar.SearchBoxButton",
                  L"Taskbar.AugmentedEntryPointButton"},
                 buttons);

    // A button that comes once the dock is set up is an app opening: it
    // grows in (not the ones there from the start).
    const bool opening =
        g_dock.itemCount >= 0 && NowSeconds() - g_dock.since > 1;
    bool added = false;
    for (const auto& button : buttons) {
        if (FindDockIcon(button)) {
            continue;
        }

        // The whole button grows and bounces. The icon image inside it isn't
        // touched, because the taskbar animates it itself when it's pressed,
        // and replacing its transform breaks that.
        DockIcon icon;
        icon.button = winrt::make_weak(button);
        if (auto image = FindByName(button, L"Icon")) {
            icon.image = winrt::make_weak(image);
        }
        Media::TransformGroup transforms;
        transforms.Children().Append(icon.scale = Media::ScaleTransform());
        transforms.Children().Append(icon.lift = Media::TranslateTransform());
        if (AnimatesIcons()) {
            SetStyled(button, UIElement::RenderTransformProperty(), transforms);
            // The scaling origin is set in pixels on the scale itself (see
            // OnRendering), so the relative origin stays at the corner.
            SetStyled(button, UIElement::RenderTransformOriginProperty(),
                      winrt::box_value(winrt::Windows::Foundation::Point{0, 0}));
            // (Its room in the row, set each frame.)
            icon.clip = Media::RectangleGeometry();
            SetStyled(button, UIElement::ClipProperty(), icon.clip);
        }
        icon.app = winrt::get_class_name(button) == L"Taskbar.TaskListButton";
        if (opening && icon.app) {
            icon.appear = 0;
            added = true;
        }
        g_dock.icons.push_back(icon);
        DockIcon& newIcon = g_dock.icons.back();

        const bool watched =
            std::any_of(g_watchedButtons.begin(), g_watchedButtons.end(),
                        [&](const auto& weak) { return weak.get() == button; });
        if (!watched && newIcon.app) {
            g_watchedButtons.push_back(winrt::make_weak(button));
            WatchRunningState(button);
        }
        if (g_settings.dotIndicator && IsDock()) {
            MakeDots(newIcon, button);
        }

        // No highlight behind the icon on hover or for the active app, nor
        // the plate stacked behind it for an app with more windows, like on
        // macOS. Hidden rather than recolored, because the button's visual
        // states set their color.
        std::vector<FrameworkElement> highlights;
        if (AnimatesIcons()) {
            FindAllUnder(button, L"BackgroundElement", {}, highlights);
            FindAllUnder(button, L"MultiWindowElement", {}, highlights);
        }
        for (const auto& highlight : highlights) {
            SetStyled(highlight, UIElement::VisibilityProperty(),
                      winrt::box_value(Visibility::Collapsed));
        }
    }
    if (added && AnimatesIcons()) {
        StartRendering();
    }
}

// Height of the icon's bounce right now, in pixels (negative is up), for a
// bounce at most `maxHeight` high.
double BounceOffset(DockIcon& icon, double now, double maxHeight) {
    if (!icon.bounceStart) {
        return 0;
    }
    // Bounces are decorations (none from the "partial" level on), at the
    // chosen speed.
    if (AnimationLevel() >= 1) {
        icon.bounceStart = 0;
        return 0;
    }
    bool done;
    const double height = BounceSequence(
        AnimationDt(now - icon.bounceStart), icon.bounceGroups, &done);
    if (done) {
        icon.bounceStart = 0;
        return 0;
    }
    return -std::max(maxHeight, 0.0) * height;
}

// Cuts the transparent taskbar's window down to its apps (and a margin), and
// puts its shadow behind them. `left` and `right` are the apps' extent, in
// the taskbar's XAML coordinates. Only done when it changes (an app opened or
// closed): the shadow's size is part of the layout.
void PlaceShadow(double left, double right) {
    if (left == g_dock.shadowLeft && right == g_dock.shadowRight) {
        return;
    }
    Safely(L"Placing the shadow", [&] {
        auto fill = g_dock.shadowFill.get().try_as<FrameworkElement>();
        if (!fill) {
            return;
        }
        double parentLeft = 0;
        if (auto parent =
                Media::VisualTreeHelper::GetParent(fill).try_as<UIElement>()) {
            parentLeft = parent.TransformToVisual(nullptr)
                             .TransformPoint({0, 0})
                             .X;
        }
        SetStyled(fill, FrameworkElement::HorizontalAlignmentProperty(),
                  winrt::box_value(HorizontalAlignment::Left));
        SetStyled(fill, FrameworkElement::MarginProperty(),
                  winrt::box_value(ThicknessHelper::FromLengths(
                      std::max(0.0, left - kShadowMargin - parentLeft), 0, 0,
                      0)));
        SetStyled(fill, FrameworkElement::WidthProperty(),
                  winrt::box_value(right - left + kShadowMargin * 2));
        g_dock.shadowLeft = left;
        g_dock.shadowRight = right;
    });
}

// `withShadow`: also puts the shadow behind the apps (XAML, so only from the
// taskbar's own drawing, not while Windows moves it). `own`: the part of the
// window it may show (see ClipSlideStep), or the one on its monitor.
void UpdateAppsArea(double left,
                    double right,
                    bool withShadow,
                    const RECT* own = nullptr) {
    if (!g_dock.wnd) {
        return;
    }
    if (withShadow) {
        PlaceShadow(left, right);
    }
    const double scale = GetDpiForWindow(g_dock.wnd) / 96.0;
    RECT window{};
    if (!GetWindowRect(g_dock.wnd, &window)) {
        return;
    }
    RECT region{(LONG)std::floor((left - kAppsAreaMargin) * scale), 0,
                (LONG)std::ceil((right + kAppsAreaMargin) * scale),
                window.bottom - window.top};
    region.left = std::max(region.left, 0L);
    region.right = std::min(region.right, window.right - window.left);
    // Laid out again at a new scale (see g_dock.scaleSettled): its apps'
    // places are stale for a moment, and Windows would take the mouse past
    // them for leaving and hide it again at once. Its whole width meanwhile
    // (nothing of it shows yet).
    if (!g_dock.scaleSettled) {
        region.left = 0;
        region.right = window.right - window.left;
    }
    // Only what's on its own monitor (hidden, the rest is past its edge,
    // maybe over the next monitor: Windows' own clip, which this region
    // replaces, leaves only that part too).
    const RECT shown = own ? *own : TaskbarOwnPart(g_dock.wnd);
    region.top = std::max(region.top, shown.top);
    region.bottom = std::min(region.bottom, shown.bottom);
    if (region.right <= region.left || region.bottom <= region.top) {
        return;
    }
    g_dock.appsLeft = left;
    g_dock.appsRight = right;
    // Already in place (Windows sometimes sets the taskbar's region itself,
    // which drops this one: then it's made again).
    RECT current{};
    const int kind = GetWindowRgnBox(g_dock.wnd, &current);
    if (EqualRect(&region, &g_dock.appsRegion) && kind != ERROR &&
        kind != NULLREGION && EqualRect(&current, &region)) {
        return;
    }
    // (Also when Windows dropped it, as its own moves do: set again.)
    HRGN handle = CreateRectRgnIndirect(&region);
    if (!handle) {
        return;
    }
    // The system owns the region once it's set.
    if (!SetWindowRgn(g_dock.wnd, handle, RedrawsWithCut(g_dock.wnd))) {
        DeleteObject(handle);
        return;
    }
    g_dock.appsRegion = region;
    g_dock.appsAreaMonitor = TaskbarMonitor(g_dock.wnd);
    SetAppsArea(g_dock.appsAreaMonitor, window.left + region.left,
                window.left + region.right);
}

// The shadow: an ellipse centered on the bottom edge, dark in its middle and
// fading out to nothing at its edges, so it has no corners.
void MakeShadow(UIElement const& element) {
    namespace Composition = winrt::Windows::UI::Composition;
    try {
        auto compositor =
            Hosting::ElementCompositionPreview::GetElementVisual(element)
                .Compositor();
        auto gradient = compositor.CreateRadialGradientBrush();
        gradient.EllipseCenter({0.5f, 1.0f});
        gradient.EllipseRadius({0.5f, 1.0f});
        const std::pair<float, uint8_t> kStops[] = {
            {0.0f, 0xC4}, {0.35f, 0x98}, {0.65f, 0x4C}, {0.85f, 0x1A},
            {1.0f, 0x00}};
        for (const auto& [offset, alpha] : kStops) {
            gradient.ColorStops().Append(compositor.CreateColorGradientStop(
                offset, winrt::Windows::UI::Color{alpha, 0, 0, 0}));
        }
        auto visual = compositor.CreateSpriteVisual();
        visual.Brush(gradient);
        // As big as the element, whatever its size.
        visual.RelativeSizeAdjustment({1.0f, 1.0f});
        Hosting::ElementCompositionPreview::SetElementChildVisual(element,
                                                                 visual);
        g_dock.shadowVisual = visual;
    } catch (const winrt::hresult_error& e) {
        IslandLog(L"The shadow couldn't be made: %08X", (unsigned)e.code());
    }
}

void ResetAppsArea() {
    if (g_dock.wnd && (g_dock.appsRegion.right > g_dock.appsRegion.left)) {
        SetWindowRgn(g_dock.wnd, nullptr, TRUE);
    }
    g_dock.appsRegion = {};
    g_dock.appsLeft = g_dock.appsRight = 0;
    g_dock.shadowLeft = g_dock.shadowRight = 0;
    SetAppsArea(g_dock.appsAreaMonitor, 0, 0);
    g_dock.appsAreaMonitor = nullptr;
}

bool OnRenderingUnsafe(double now, double dt);
void RaiseOverWindows(HWND hTaskbarWnd);

// The frame's own opacity back (see g_dock.scaleSettled).
void RestoreDockOpacity(FrameworkElement const& frame) {
    if (!g_dock.opacityKept ||
        g_dock.opacityKept == DependencyProperty::UnsetValue()) {
        frame.ClearValue(UIElement::OpacityProperty());
    } else {
        frame.SetValue(UIElement::OpacityProperty(), g_dock.opacityKept);
    }
    g_dock.opacityKept = nullptr;
}

// A frame for every taskbar (the main one and the other monitors'): stops
// once none is moving anymore.
void OnRendering(winrt::Windows::Foundation::IInspectable const&,
                 winrt::Windows::Foundation::IInspectable const&) {
    const double now = NowSeconds();
    // Under a frame rate limit, some of the taskbar's frames are skipped.
    if (const int limit = g_frameRateLimit.load(std::memory_order_relaxed);
        limit && now - g_lastRenderTime < 1.0 / limit - 0.002) {
        return;
    }
    const double dt =
        AnimationDt(std::clamp(now - g_lastRenderTime, 0.0, 0.05));
    g_lastRenderTime = now;
    bool failed = true;
    bool busy = false;
    Safely(L"Drawing the icons", [&] {
        busy = OnRenderingUnsafe(now, dt);
        // (Taskbars gone with their monitor are let go, with their apps
        // area and their clip.)
        std::erase_if(g_otherDocks, [](const auto& state) {
            if (IsWindow(state->wnd)) {
                return false;
            }
            SetAppsArea(state->appsAreaMonitor, 0, 0);
            std::erase(g_ownClips, state->wnd);
            if (state->notificationTimer) {
                state->notificationTimer.Stop();
            }
            return true;
        });
        for (auto& state : g_otherDocks) {
            DockScope scope(state->wnd);
            busy = OnRenderingUnsafe(now, dt) || busy;
        }
        failed = false;
    });
    // Tried again on the next change, not every frame.
    if (failed || !busy) {
        g_renderingRevoker.revoke();
    }
}

// One taskbar's frame; whether it's still moving.
bool OnRenderingUnsafe(double now, double dt) {
    auto frame = g_dock.frame.get();
    if (!frame || g_unloading || !AnimatesIcons()) {
        if (frame && g_dock.contentHidden) {
            RestoreDockOpacity(frame);
            g_dock.contentHidden = false;
        }
        g_dock.scaleSettled = true;
        return false;
    }

    // The mouse, in the taskbar's XAML coordinates, and the XAML's size: its
    // own layout's, pixels per DIP from its width against the window's (its
    // scale can lag behind the window's as it moves over a monitor with
    // another scale, and its RasterizationScale can be the monitor's below,
    // where the hidden taskbar mostly was).
    auto xamlRoot = frame.XamlRoot();
    RECT client{};
    GetClientRect(g_dock.wnd, &client);
    auto content =
        xamlRoot ? xamlRoot.Content().try_as<FrameworkElement>() : nullptr;
    double scale = GetDpiForWindow(g_dock.wnd) / 96.0;
    if (content && content.ActualWidth() > 0 && client.right > 0) {
        scale = client.right / content.ActualWidth();
    } else if (xamlRoot) {
        scale = xamlRoot.RasterizationScale();
    }
    POINT pt;
    double mouseX = 0, mouseY = -1;
    if (GetCursorPos(&pt) && ScreenToClient(g_dock.wnd, &pt)) {
        mouseX = pt.x / scale;
        mouseY = pt.y / scale;
    }
    const double clientWidth = content && content.ActualWidth() > 0
                                   ? content.ActualWidth()
                                   : client.right / scale;
    const double clientHeight = content && content.ActualHeight() > 0
                                    ? content.ActualHeight()
                                    : client.bottom / scale;

    // The dock: its measures (within the taskbar's own height when it doesn't
    // hide itself, see GrownTaskbar), and the line its icons stand on, above
    // their dots. The transparent taskbar's icons rest on its middle line.
    const bool dock = IsDock();
    const GrownTaskbar* grown = FindGrownTaskbar(g_dock.wnd);
    const DockMetrics metrics = GetDockMetrics(
        g_taskbarAutoHides ? 0
                           : clientHeight - (grown ? grown->extraDips : 0));
    const double shelfBottom = clientHeight - metrics.bottomGap;
    const double restBottom = shelfBottom - metrics.padBottom - metrics.dotRoom;
    const double middle = clientHeight / 2;

    struct Placed {
        DockIcon* icon;
        FrameworkElement button{nullptr};
        double center;
        double buttonTop;
        double buttonWidth;
        // The icon image, in the button's coordinates.
        double iconTop;
        double iconHeight;
        // The highest part drawn with the icon: its top, or the top of the
        // notification badge on it; and the badge's right edge (0 without
        // one). In the button's coordinates.
        double contentTop;
        double badgeRight;
        // Its size at rest (the dock's icon size over the taskbar's), how
        // wide it's drawn then (its icon, or its whole button with its
        // name), its room in the row (the gap after it included), and where
        // its middle is then.
        double base = 1;
        double width = 0;
        double slot = 0;
        double restCenter = 0;
        // How much wider than at rest it's drawn now.
        double grow = 0;
        // Room before it for the separator (see dock.separator).
        double lead = 0;
        // Its bottom edge, which stays put, and how far its content goes
        // above it at rest (see the wave below).
        double iconBottom = 0;
        double reach = 0;
    };
    std::vector<Placed> placed;
    placed.reserve(g_dock.icons.size());
    double left = std::numeric_limits<double>::max();
    double right = std::numeric_limits<double>::lowest();
    for (auto& icon : g_dock.icons) {
        auto button = icon.button.get();
        if (!button || button.ActualWidth() <= 0) {
            continue;
        }
        auto parent =
            Media::VisualTreeHelper::GetParent(button).try_as<UIElement>();
        if (!parent) {
            continue;
        }
        // The layout position, without the mod's own transforms.
        const auto offset = button.ActualOffset();
        const auto origin = parent.TransformToVisual(nullptr).TransformPoint(
            {offset.x, offset.y});
        const double width = button.ActualWidth();
        const double height = button.ActualHeight();
        // Windows keeps some buttons far off the window (like a hidden
        // Snipping Tool one): not among the apps.
        if (origin.X + width < 0 || origin.X > clientWidth ||
            button.Visibility() != Visibility::Visible) {
            continue;
        }

        // Buttons without an icon image (like Start) use their middle part.
        double iconTop = height * 0.2;
        double iconHeight = height * 0.6;
        // The layout position, not the drawn one: the taskbar's own press
        // animation shrinks the image, which mustn't move the icon around.
        if (auto image = icon.image.get(); image && image.ActualHeight() > 0) {
            if (auto imageParent = Media::VisualTreeHelper::GetParent(image)
                                       .try_as<UIElement>()) {
                const auto imageOffset = image.ActualOffset();
                iconTop = imageParent.TransformToVisual(button)
                              .TransformPoint({imageOffset.x, imageOffset.y})
                              .Y;
                iconHeight = image.ActualHeight();
            }
        }
        if (iconHeight <= 0) {
            continue;
        }

        left = std::min(left, (double)origin.X);
        right = std::max(right, origin.X + width);
        // The badge sits on the icon's top corner and grows with it.
        double contentTop = iconTop;
        double badgeRight = 0;
        // (Where it's drawn: the taskbar moves it with its own transform.)
        if (auto badge = icon.badge.get(); badge && IsBadgeShown(icon)) {
            const auto bounds = badge.TransformToVisual(button).TransformBounds(
                {0, 0, (float)badge.ActualWidth(),
                 (float)badge.ActualHeight()});
            contentTop = std::min(contentTop, (double)bounds.Y);
            badgeRight = bounds.X + bounds.Width;
        }
        // (And the other small parts over its corners, measured every second:
        // an app's overlay icon, the badges of the other monitors' docks.)
        if (icon.extrasRight > 0) {
            contentTop = std::min(contentTop, icon.extrasTop);
            badgeRight = std::max(badgeRight, icon.extrasRight);
        }

        Placed item{&icon,      button,     origin.X + width / 2,
                    origin.Y,   width,      iconTop,
                    iconHeight, contentTop, badgeRight};
        placed.push_back(item);
    }

    // At rest, the dock's icons are side by side at its icon size, centered
    // where the taskbar centers its buttons; the transparent taskbar's stay
    // where the taskbar puts them.
    std::sort(placed.begin(), placed.end(),
              [](const Placed& a, const Placed& b) { return a.center < b.center; });
    double rowWidth = 0;
    for (auto& item : placed) {
        // (With their names shown, "Combine taskbar buttons" off, buttons are
        // wide: drawn whole.)
        // (Those keep the taskbar's size.)
        const bool wide = item.buttonWidth > item.iconHeight * 3;
        item.base = dock && !wide
                        ? std::max(0.5, metrics.icon / item.iconHeight)
                        : 1.0;
        item.width = wide ? item.buttonWidth : item.iconHeight * item.base;
        item.slot = dock ? item.width + metrics.gap : item.buttonWidth;
        rowWidth += item.slot;
    }
    // The line between the pinned apps and the others (dock.separator): the
    // first one after them gets room before it, where the line goes.
    size_t separatorAt = placed.size();
    if (dock && g_settings.dockSeparator && g_pinnedRead) {
        std::vector<int> kinds;
        for (auto& item : placed) {
            kinds.push_back(DockIconKind(*item.icon, item.button));
        }
        separatorAt = DockSeparatorIndex(kinds);
        if (separatorAt < placed.size()) {
            placed[separatorAt].lead = kDockSeparatorRoom;
            rowWidth += kDockSeparatorRoom;
        }
    }
    // (A box, with more apps than fit in the widest the dock gets: its ends,
    // where the row is cut; far off otherwise.)
    constexpr double kNoBox = 1e9;
    double boxLeft = -kNoBox;
    double boxRight = kNoBox;
    g_dock.scrollMax = 0;
    if (dock && !placed.empty()) {
        rowWidth -= placed.back().slot - placed.back().width;
        const auto bounds = frame.TransformToVisual(nullptr).TransformBounds(
            {0, 0, (float)frame.ActualWidth(), (float)frame.ActualHeight()});
        const double widest =
            g_settings.dockMaxWidth > 0
                ? bounds.Width * g_settings.dockMaxWidth / 100.0 -
                      metrics.padSide * 2
                : 0;
        double shown = rowWidth;
        if (widest > metrics.icon && rowWidth > widest) {
            shown = widest;
            g_dock.scrollMax = rowWidth - widest;
            boxLeft = bounds.X + bounds.Width / 2 - shown / 2;
            boxRight = boxLeft + shown;
        }
        g_dockScrollStep = metrics.icon + metrics.gap;
        g_dock.scroll = std::clamp(g_dock.scroll, 0.0, g_dock.scrollMax);
        double x = bounds.X + bounds.Width / 2 - shown / 2 - g_dock.scroll;
        for (auto& item : placed) {
            x += item.lead;
            item.restCenter = x + item.width / 2;
            x += item.slot;
        }
    } else {
        for (auto& item : placed) {
            item.restCenter = item.center;
        }
    }
    // The dock's shelf at rest, around its icons.
    double restLeft = placed.empty() ? 0
                                     : placed.front().restCenter -
                                           placed.front().width / 2 -
                                           metrics.padSide;
    double restRight = placed.empty() ? 0
                                      : placed.back().restCenter +
                                            placed.back().width / 2 +
                                            metrics.padSide;
    // (In a box, its ends.)
    if (boxLeft > -kNoBox) {
        restLeft = boxLeft - metrics.padSide;
        restRight = boxRight + metrics.padSide;
    }
    const double restTop = restBottom - metrics.icon - metrics.padTop;

    // After a scale change: settled one frame after its buttons moved (see
    // g_dock.scaleSettled), or after a while if they never do.
    if (!g_dock.scaleSettled) {
        bool moved = false;
        for (const auto& item : placed) {
            if (!std::isnan(item.icon->lastCenter) &&
                std::fabs(item.restCenter - item.icon->lastCenter) > 0.5) {
                moved = true;
            }
        }
        if ((g_dock.scaleMoved && !moved) ||
            now - g_dock.scaleChangedAt > kDockScaleHideSeconds) {
            g_dock.scaleSettled = true;
        }
        g_dock.scaleMoved = g_dock.scaleMoved || moved;
    }
    bool ownScale = true;
    if (const HMONITOR monitor = TaskbarMonitor(g_dock.wnd)) {
        UINT dpiX = 0;
        UINT dpiY = 0;
        MONITORINFO info{sizeof(info)};
        RECT window{};
        const bool inside = GetMonitorInfo(monitor, &info) &&
                            GetWindowRect(g_dock.wnd, &window) &&
                            window.top >= info.rcMonitor.top &&
                            window.bottom <= info.rcMonitor.bottom;
        if (!inside && SUCCEEDED(GetDpiForMonitor(monitor, MDT_EFFECTIVE_DPI,
                                                  &dpiX, &dpiY))) {
            ownScale = dpiX == GetDpiForWindow(g_dock.wnd);
        }
    }
    const bool hideContent = !g_dock.scaleSettled || !ownScale;
    if (hideContent != g_dock.contentHidden) {
        g_dock.contentHidden = hideContent;
        if (hideContent) {
            g_dock.opacityKept =
                frame.ReadLocalValue(UIElement::OpacityProperty());
            frame.Opacity(0);
        } else {
            RestoreDockOpacity(frame);
        }
        // (The shelf with the icons: it's not in their frame.)
        if (auto host = g_dock.background.get();
            host && host.Name() == kDockShelfHostName) {
            host.Opacity(hideContent ? 0 : 1);
        }
    }

    // The mouse on the dock: on its shelf, as big as it grew last frame (its
    // magnified icons included); on the transparent taskbar, over its apps.
    bool hovering = false;
    if (!placed.empty() && mouseY <= clientHeight + 2) {
        if (dock) {
            const double shelfLeft =
                std::min(restLeft, (double)g_dock.shelfNow.X);
            const double shelfRight = std::max(
                restRight, (double)(g_dock.shelfNow.X + g_dock.shelfNow.Width));
            const double shelfTop = g_dock.shelfNow.Height > 0
                                        ? std::min(restTop,
                                                   (double)g_dock.shelfNow.Y)
                                        : restTop;
            hovering = mouseX >= shelfLeft - 2 && mouseX <= shelfRight + 2 &&
                       mouseY >= shelfTop - 2;
        } else {
            hovering = mouseY >= 0 && mouseX >= left - 16 &&
                       mouseX <= right + 16;
        }
    }
    const double follow = AnimationLevel() >= 2
                              ? 1.0
                              : 1 - std::exp(-dt * kMagnificationFollow);

    bool busy = hovering || !g_dock.scaleSettled;
    // The icons still moving (growing, sliding, bouncing).
    bool moving = false;

    // The transparent taskbar's shadow: stronger over light windows, and
    // with the mouse on the taskbar.
    if (auto fill = g_dock.shadowFill.get()) {
        const bool over = mouseY >= 0 && mouseY <= clientHeight + 2 &&
                          mouseX >= 0 && mouseX <= clientWidth;
        const double target =
            g_dock.contentHidden
                ? 0.0
                : std::min(1.0, 0.66 + 0.28 * g_backdropLight +
                                    (over ? 0.12 : 0.0));
        if (g_dock.contentHidden) {
            g_dock.shadowStrength = 0;
        }
        g_dock.shadowStrength +=
            (target - g_dock.shadowStrength) * (1 - std::exp(-dt * 8));
        if (std::fabs(target - g_dock.shadowStrength) < 0.003) {
            g_dock.shadowStrength = target;
        } else {
            busy = true;
        }
        if (std::fabs(fill.Opacity() - g_dock.shadowStrength) > 0.002) {
            fill.Opacity(g_dock.shadowStrength);
        }
        if (over) {
            busy = true;
        }
    }

    // A wave around the mouse, measured from where the icons rest (not from
    // where they're pushed to, which would chase the mouse): the icon under
    // it grows the most. Each icon grows from its bottom edge, and its
    // neighbors make room for it, so it never covers them.
    double rowGrow = 0;
    for (auto& item : placed) {
        DockIcon& icon = *item.icon;
        icon.baseScale = item.base;
        // The icon's bottom edge, which stays put.
        item.iconBottom = dock ? restBottom : middle + item.iconHeight / 2;
        // Never taller than the space up to the top of the window, badge
        // included. `reach` is how far the content goes above the bottom.
        item.reach =
            (item.iconTop + item.iconHeight - item.contentTop) * item.base;
        double maxScale =
            std::max(1.0, std::min(g_settings.magnification,
                                   (item.iconBottom - 1) / item.reach));
        // Wide buttons grow with their text: only a few pixels.
        if (item.buttonWidth > item.iconHeight * 3) {
            maxScale = std::min(maxScale, 1 + 12 / item.buttonWidth);
        }
        // (As big as it's drawn: last frame's size, see BigAppIcon.)
        if (icon.app) {
            UseBigIcon(icon, item.button,
                       (int)std::ceil(item.iconHeight * item.base *
                                      std::max(1.0, icon.magnification) *
                                      scale));
            UseBigOverlay(icon, item.button,
                          item.base * std::max(1.0, icon.magnification) *
                              scale);
        }

        double target = 1;
        if (hovering && maxScale > 1 && item.restCenter >= boxLeft &&
            item.restCenter <= boxRight) {
            const double distance = std::fabs(mouseX - item.restCenter) /
                                    g_settings.magnificationRange;
            if (distance < 1) {
                const double bell = 0.5 + 0.5 * std::cos(kPi * distance);
                target = 1 + (maxScale - 1) * bell;
            }
        }
        icon.magnification += (target - icon.magnification) * follow;
        if (std::fabs(target - icon.magnification) < 0.002) {
            icon.magnification = target;
        } else {
            moving = true;
        }
        item.grow = item.width * (icon.magnification - 1);
        rowGrow += item.grow;
    }

    double before = 0;
    // (The line's middle: between the icon before it and the one after, as
    // they're drawn.)
    double separatorX = NAN;
    double separatorPrevRight = 0;
    double drawnLeft = std::numeric_limits<double>::max();
    double drawnRight = std::numeric_limits<double>::lowest();
    double tallest = metrics.icon;
    const double edgeLeft = boxLeft - rowGrow / 2;
    const double edgeRight = boxRight + rowGrow / 2;
    for (auto& item : placed) {
        DockIcon& icon = *item.icon;
        const double base = item.base;
        // Moves the icon's bottom edge to where it rests.
        const double align =
            item.iconBottom - (item.buttonTop + item.iconTop + item.iconHeight);

        // Grows upwards from the icon's bottom edge, around the button's
        // middle, like on macOS.
        const double originY = item.iconTop + item.iconHeight;
        // Growing in when its app opened.
        if (SpringTowards(icon.appear, icon.appearVelocity, 1, 0.42, dt,
                          0.72)) {
            moving = true;
        }
        const double appear = std::max(icon.appear, 0.0);
        const double drawnScale = icon.magnification * base * appear;
        icon.scale.CenterX(item.buttonWidth / 2);
        icon.scale.CenterY(originY);
        icon.scale.ScaleX(drawnScale);
        icon.scale.ScaleY(drawnScale);
        if (icon.overlayKeep) {
            const double keep =
                icon.overlayCounted || drawnScale <= 0.01 ? 1 : 1 / drawnScale;
            if (std::fabs(icon.overlayKeep.ScaleX() - keep) > 0.001) {
                icon.overlayKeep.ScaleX(keep);
                icon.overlayKeep.ScaleY(keep);
            }
        }

        // Moved (an app opened or closed next to it, or the taskbar's
        // buttons centered again): it slides there from where it was (not
        // while an icon is dragged, which the taskbar moves itself, nor just
        // after its scale changed: see g_dock.scaleChangedAt).
        if (!std::isnan(icon.lastCenter) &&
            std::fabs(item.restCenter - icon.lastCenter) > 0.5 &&
            !(GetAsyncKeyState(VK_LBUTTON) & 0x8000) &&
            now - g_dock.scaleChangedAt > kDockScaleSettleSeconds) {
            icon.slide += icon.lastCenter - item.restCenter;
        }
        icon.lastCenter = item.restCenter;
        if (SpringTowards(icon.slide, icon.slideVelocity, 0, 0.36, dt)) {
            moving = true;
        }
        // Its middle now: pushed aside by the icons growing before it, the
        // whole row widening on both sides.
        const double center =
            item.restCenter + before + item.grow / 2 - rowGrow / 2 + icon.slide;
        before += item.grow;
        icon.lift.X(center - item.center);

        // The bounce uses what's left above the (possibly magnified) icon.
        const double bounceRoom =
            item.iconBottom - 1 - item.reach * icon.magnification;
        const double bounceHeight =
            dock ? std::min(item.width * kDockBounce, bounceRoom)
                 : std::min({item.iconHeight * 0.6, 14.0, bounceRoom});
        const double bounce = BounceOffset(icon, now, bounceHeight);
        icon.lift.Y(align + bounce);
        if (icon.bounceStart) {
            moving = true;
        }

        UpdateDots(icon, {item.buttonTop, originY, align + bounce,
                          item.iconBottom, dock ? shelfBottom : clientHeight});

        // It takes the mouse only in its own room in the row (its neighbors
        // take theirs), its badge included: in the button's coordinates,
        // before the scale.
        if (icon.clip && drawnScale > 0.05) {
            const double half =
                (item.slot + item.grow) / 2 / drawnScale;
            const double middleX = item.buttonWidth / 2;
            // (A little more for the badge's antialiased edge.)
            // (In a box, cut at its ends.)
            const double clipLeft = std::max(
                middleX - half, middleX + (edgeLeft - center) / drawnScale);
            const double clipRight = std::min(
                std::max(middleX + half,
                         item.badgeRight > 0
                             ? item.badgeRight + 2 / drawnScale
                             : 0.0),
                middleX + (edgeRight - center) / drawnScale);
            const winrt::Windows::Foundation::Rect rect{
                (float)clipLeft, -2000.0f,
                (float)std::max(clipRight - clipLeft, 0.0), 4000.0f};
            if (std::fabs(rect.X - icon.clipRect.X) > 0.05f ||
                std::fabs(rect.Width - icon.clipRect.Width) > 0.05f) {
                icon.clipRect = rect;
                icon.clip.Rect(rect);
            }
        }

        const double drawnHalf = item.width * icon.magnification * appear / 2;
        const size_t position = (size_t)(&item - placed.data());
        if (position + 1 == separatorAt) {
            separatorPrevRight = center + drawnHalf;
        }
        if (position == separatorAt) {
            separatorX = (separatorPrevRight + center - drawnHalf) / 2;
        }
        drawnLeft = std::max(std::min(drawnLeft, center - drawnHalf), edgeLeft);
        drawnRight =
            std::min(std::max(drawnRight, center + drawnHalf), edgeRight);
        tallest = std::max(tallest, item.iconHeight * base *
                                        icon.magnification * appear);
    }
    busy = busy || moving;

    // The transparent taskbar takes the mouse around its apps, magnified
    // ones included (in steps, not set again every frame), and puts its
    // shadow behind them.
    if (IsTransparentTaskbar() && !placed.empty()) {
        PlaceShadow(left, right);
        UpdateAppsArea(std::min(left, std::floor(drawnLeft / 8) * 8),
                       std::max(right, std::ceil(drawnRight / 8) * 8), false);
    }

    if (dock) {
        // The shelf around the icons as they're drawn, as high as the
        // tallest one.
        const winrt::Windows::Foundation::Rect shelf =
            placed.empty()
                ? winrt::Windows::Foundation::Rect{}
                : winrt::Windows::Foundation::Rect{
                      (float)(drawnLeft - metrics.padSide),
                      (float)(restBottom - tallest - metrics.padTop),
                      (float)(drawnRight - drawnLeft + metrics.padSide * 2),
                      (float)(shelfBottom -
                              (restBottom - tallest - metrics.padTop))};
        g_dock.shelfNow = shelf;
        if (auto background = g_dock.background.get()) {
            const auto origin =
                background.TransformToVisual(nullptr).TransformPoint({0, 0});
            PlaceDockShelf(
                g_dock.shelf,
                {shelf.X - origin.X, shelf.Y - origin.Y, shelf.Width,
                 shelf.Height},
                std::min(g_settings.cornerRadius, (double)shelf.Height / 2));
            // The line between the pinned apps and the others, as tall as
            // the icons at rest (not past the ends of a box).
            if (g_settings.dockSeparator) {
                PlaceDockSeparator(
                    g_dock.shelf,
                    separatorAt < placed.size() && !std::isnan(separatorX) &&
                        separatorX > edgeLeft && separatorX < edgeRight,
                    separatorX - origin.X,
                    restBottom - metrics.icon * 0.85 - origin.Y,
                    metrics.icon * 0.7);
            }
        }

        // The window takes the mouse only on the taskbar's own height and
        // the shelf at rest, and on its whole room while the mouse is on the
        // dock or its icons move (see ClipDockWindow).
        // (The apps' badges on the icons' top corners stick out of it.)
        RECT rest{};
        if (!placed.empty()) {
            double top = restTop;
            double right = restRight;
            for (const auto& item : placed) {
                if (item.badgeRight > 0) {
                    top = std::min(top, restBottom - item.reach);
                    right = std::max(
                        right, item.restCenter + (item.badgeRight -
                                                  item.buttonWidth / 2) *
                                                     item.base);
                }
            }
            // (In a box, nothing past its end.)
            if (boxLeft > -kNoBox) {
                right = std::min(right, restRight);
            }
            rest = {(LONG)std::floor(restLeft * scale) - 1,
                    (LONG)std::floor(top * scale) - 2,
                    (LONG)std::ceil(right * scale) + 2, client.bottom};
        }
        const bool open = hovering || moving;
        if (open != g_dock.roomOpen || !EqualRect(&rest, &g_dock.shelfRest)) {
            g_dock.roomOpen = open;
            g_dock.shelfRest = rest;
            ClipDockWindow(g_dock.wnd);
        }
        // Where the shelf's top is on the screen with the dock shown (it may
        // be on its way up), for the apps' thumbnails (see PlaceThumbnails).
        RECT window{};
        MONITORINFO shownOn{sizeof(shownOn)};
        if (GrownTaskbar* room = FindGrownTaskbar(g_dock.wnd);
            room && GetWindowRect(g_dock.wnd, &window) &&
            GetMonitorInfo(TaskbarMonitor(g_dock.wnd), &shownOn)) {
            room->shelfTop =
                shownOn.rcMonitor.bottom - (window.bottom - window.top) +
                (LONG)std::floor(std::min((double)shelf.Y, restTop) * scale);
        }
    }

    // The mouse left the dock with the taskbar holding the focus (a click on
    // the open app's icon minimized it): the taskbar's hide timer hands the
    // focus on, so it hides (see HandFocusBack).
    if (hovering) {
        if (dock && g_dockHovered != g_dock.wnd) {
            RaiseOverWindows(g_dock.wnd);
        }
        g_dockHovered = g_dock.wnd;
        // (Windows shows them in its window as it is: placed beforehand.)
        if (dock) {
            WatchThumbnails();
            PlaceThumbnailWindows();
        }
    } else if (g_dockHovered == g_dock.wnd) {
        g_dockHovered = nullptr;
        PlaceThumbnailWindows();
        if (g_taskbarAutoHides && GetForegroundWindow() == g_dock.wnd) {
            ScheduleTaskbarHide(g_dock.wnd,
                                (UINT)std::max(g_settings.hideDelay, 10));
        }
    }

    return busy;
}

// Taskbar buttons are recycled: a saved native picture belongs to an app,
// not just to the Image object which happens to still be alive.
bool SameDockIconApp(const std::wstring& saved, const std::wstring& current) {
    return !saved.empty() && !current.empty() &&
           _wcsicmp(saved.c_str(), current.c_str()) == 0;
}

// The app's own icon, as big as its button shows it now (the taskbar's
// picture is decoded at its small size and blurs magnified; a much bigger one
// shrunk to the icon at rest looks jagged), in steps of 16 pixels so a few
// sizes are made. Kept for each app and size (nullptr if it has none the
// shell knows). Taskbar thread only.
constexpr int kBigIconStep = 16;

int BigIconPixels(int pixels) {
    return std::clamp((pixels + kBigIconStep - 1) / kBigIconStep * kBigIconStep,
                      kBigIconStep, 256);
}

// The apps' pictures by app and size, as XAML pictures (made at their first
// use, freed whole while unloading, see FreeXamlGlobals). Taskbar thread
// only.
using DockPictures = std::vector<std::pair<std::wstring, Media::ImageSource>>;
[[clang::no_destroy]] std::optional<DockPictures> g_bigIcons;

// A big icon read as none may be none only for now: an app just opened may
// have no icon on its window yet, and the dock kept nothing for it until
// Explorer restarted (#7217). Asked for again after these waits (seconds),
// then after the last one while it's still shown; the dock is drawn then
// (a timer on the taskbar's window, which asks). Taskbar thread only.
constexpr double kBigIconRetrySeconds[] = {1, 3, 8, 20, 60};
constexpr UINT_PTR kBigIconRetryTimerId = 0x4D4D;
struct BigIconMiss {
    std::wstring key;
    int tries = 0;
    double at = 0;
};
[[clang::no_destroy]] std::optional<std::vector<BigIconMiss>> g_bigIconMisses{
    std::in_place};

// The header of a 32-bit picture read or made top-down (its first row is
// the top), `width` by `height` pixels.
BITMAPINFO TopDownInfo(int width, int height) {
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
    return info;
}

// A 32-bit top-down DIB section (null if it can't be made), its pixels at
// `bits`.
HBITMAP CreateTopDownDib(HDC dc, int width, int height, void** bits) {
    const BITMAPINFO info = TopDownInfo(width, height);
    return CreateDIBSection(dc, &info, DIB_RGB_COLORS, bits, nullptr, 0);
}

// Reads a bitmap's pixels, 32-bit and top-down, into `pixels` (`width` by
// `height` of them). Whether all its rows were read.
bool ReadBitmapPixels(HBITMAP bitmap, int width, int height, void* pixels) {
    BITMAPINFO header = TopDownInfo(width, height);
    HDC screen = GetDC(nullptr);
    const bool read = GetDIBits(screen, bitmap, 0, height, pixels, &header,
                                DIB_RGB_COLORS) == height;
    ReleaseDC(nullptr, screen);
    return read;
}

// A 32-bit picture for XAML (nullptr if it can't be read).
Media::ImageSource PictureFromBitmap(HBITMAP bitmap) {
    BITMAP info{};
    GetObject(bitmap, sizeof(info), &info);
    const int width = info.bmWidth;
    const int height = std::abs(info.bmHeight);
    if (width <= 0 || height <= 0) {
        return nullptr;
    }
    Media::ImageSource source{nullptr};
    Media::Imaging::WriteableBitmap picture(width, height);
    uint8_t* pixels = picture.PixelBuffer().data();
    if (ReadBitmapPixels(bitmap, width, height, pixels)) {
        // The picture takes its colors premultiplied by their alpha; the
        // shell's come as they are for most apps (a color brighter than its
        // alpha says so). Without any alpha, it's all solid.
        const size_t count = (size_t)width * height * 4;
        bool alpha = false;
        for (size_t i = 3; i < count && !alpha; i += 4) {
            alpha = pixels[i] != 0;
        }
        for (size_t i = 3; !alpha && i < count; i += 4) {
            pixels[i] = 255;
        }
        bool straight = false;
        for (size_t i = 0; i < count && !straight; i += 4) {
            straight = std::max({pixels[i], pixels[i + 1], pixels[i + 2]}) >
                       pixels[i + 3];
        }
        for (size_t i = 0; straight && i < count; i += 4) {
            for (int c = 0; c < 3; c++) {
                pixels[i + c] = (uint8_t)(pixels[i + c] * pixels[i + 3] / 255);
            }
        }
        picture.Invalidate();
        source = picture;
    }
    return source;
}

// The apps' overlay icons as XAML pictures, by app, the picture they come
// from (its serial, see OverlayIcon) and their size (like g_bigIcons).
// Taskbar thread only.
[[clang::no_destroy]] std::optional<DockPictures> g_overlaySources;

// The bubble's red, for an app whose badge has no color of its own.
constexpr D2D1_COLOR_F kBadgeRed = {0.95f, 0.25f, 0.26f, 1};

// The color of an app's own badge: its solid pixels' average, leaving out
// the light ones (the number's white). Red when it has none.
D2D1_COLOR_F OverlayBadgeColor(HICON icon) {
    ICONINFO info{};
    if (!icon || !GetIconInfo(icon, &info)) {
        return kBadgeRed;
    }
    D2D1_COLOR_F color = kBadgeRed;
    BITMAP bm{};
    if (info.hbmColor && GetObject(info.hbmColor, sizeof(bm), &bm) &&
        bm.bmWidth > 0 && bm.bmHeight > 0) {
        std::vector<uint8_t> pixels((size_t)bm.bmWidth * bm.bmHeight * 4);
        double sum[3] = {};
        int solid = 0;
        if (ReadBitmapPixels(info.hbmColor, bm.bmWidth, bm.bmHeight,
                             pixels.data())) {
            for (size_t i = 0; i < pixels.size(); i += 4) {
                const uint8_t b = pixels[i], g = pixels[i + 1],
                              r = pixels[i + 2];
                if (pixels[i + 3] >= 200 && std::min({r, g, b}) < 200) {
                    sum[0] += r;
                    sum[1] += g;
                    sum[2] += b;
                    solid++;
                }
            }
        }
        if (solid) {
            color = {(float)(sum[0] / solid / 255),
                     (float)(sum[1] / solid / 255),
                     (float)(sum[2] / solid / 255), 1};
        }
    }
    if (info.hbmColor) {
        DeleteObject(info.hbmColor);
    }
    if (info.hbmMask) {
        DeleteObject(info.hbmMask);
    }
    return color;
}

// A bubble with `count` (a smaller dot in its corner for 0), `pixels` wide,
// in the color of the app's badge, for an app's overlay icon the app draws
// small (see UseBigOverlay).
Media::ImageSource CountBadgePicture(int count,
                                     int pixels,
                                     D2D1_COLOR_F color) {
    winrt::com_ptr<IWICImagingFactory> wic;
    winrt::com_ptr<ID2D1Factory> d2d;
    winrt::com_ptr<IDWriteFactory> dwrite;
    winrt::com_ptr<IWICBitmap> bitmap;
    winrt::com_ptr<ID2D1RenderTarget> target;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(wic.put()))) ||
        FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                 d2d.put())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                   __uuidof(IDWriteFactory),
                                   (IUnknown**)dwrite.put())) ||
        FAILED(wic->CreateBitmap(pixels, pixels, GUID_WICPixelFormat32bppPBGRA,
                                 WICBitmapCacheOnLoad, bitmap.put())) ||
        FAILED(d2d->CreateWicBitmapRenderTarget(
            bitmap.get(),
            D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_DEFAULT,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                  D2D1_ALPHA_MODE_PREMULTIPLIED)),
            target.put()))) {
        return nullptr;
    }
    winrt::com_ptr<ID2D1SolidColorBrush> brush;
    if (FAILED(target->CreateSolidColorBrush(color, brush.put()))) {
        return nullptr;
    }
    const float size = (float)pixels;
    const float radius = count > 0 ? size / 2 : size * 0.3f;
    target->BeginDraw();
    target->Clear(D2D1::ColorF(0, 0, 0, 0));
    target->FillEllipse({{size - radius, size - radius}, radius, radius},
                        brush.get());
    if (count > 0) {
        const std::wstring number =
            count > 99 ? L"99+" : std::to_wstring(count);
        winrt::com_ptr<IDWriteTextFormat> format;
        if (SUCCEEDED(dwrite->CreateTextFormat(
                L"Segoe UI", nullptr, DWRITE_FONT_WEIGHT_BOLD,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                size * (number.size() > 1 ? 0.48f : 0.66f), L"",
                format.put()))) {
            format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            brush->SetColor(D2D1::ColorF(1, 1, 1));
            target->DrawText(number.c_str(), (UINT32)number.size(),
                             format.get(), D2D1::RectF(0, 0, size, size),
                             brush.get());
        }
    }
    if (FAILED(target->EndDraw())) {
        return nullptr;
    }
    Media::Imaging::WriteableBitmap picture(pixels, pixels);
    if (FAILED(bitmap->CopyPixels(nullptr, (UINT)pixels * 4,
                                  (UINT)(pixels * pixels * 4),
                                  picture.PixelBuffer().data()))) {
        return nullptr;
    }
    picture.Invalidate();
    return picture;
}

// The app's overlay icon drawn sharp, also magnified: as a bubble with the
// count its text gives, in its badge's color (like Discord's "3 notifications"; its own
// picture is only as big as its window's DPI makes it), as big as it's
// shown (`factor` turns its size into pixels), or from the app's own
// picture when its text has no count and it's bigger than the taskbar's
// (16 pixels). The taskbar's back when the app has none.
void UseBigOverlay(DockIcon& icon,
                   FrameworkElement const& button,
                   double factor) {
    // (Every frame: nothing to do while no app has one.)
    if (!icon.overlayBig) {
        AcquireSRWLockShared(&g_overlayIconsLock);
        const bool none = g_overlayIcons.empty();
        ReleaseSRWLockShared(&g_overlayIconsLock);
        if (none) {
            return;
        }
    }
    const std::wstring appId = GetButtonAppId(button);
    // (No ID for a moment, being laid out again: left as it is.)
    if (appId.empty()) {
        return;
    }
    bool has = false;
    unsigned serial = 0;
    int size = 0;
    int count = 0;
    bool counted = false;
    bool listed = false;
    AcquireSRWLockShared(&g_overlayIconsLock);
    for (const auto& overlay : g_overlayIcons) {
        if (overlay.appId == appId && overlay.icon) {
            listed = true;
            counted = OverlayHasCount(overlay.description);
            has = overlay.size > 16 || counted;
            serial = overlay.serial;
            size = overlay.size;
            count = OverlayShownCount(overlay);
            break;
        }
    }
    ReleaseSRWLockShared(&g_overlayIconsLock);
    icon.overlayCounted = counted;
    // (Kept at its size from when it's found, here or below.)
    auto keepSize = [&](Controls::Image const& found) {
        icon.overlayImage = winrt::make_weak(found);
        icon.overlayKeep = Media::ScaleTransform();
        SetStyled(found, UIElement::RenderTransformProperty(), icon.overlayKeep);
        SetStyled(found, UIElement::RenderTransformOriginProperty(),
                  winrt::box_value(winrt::Windows::Foundation::Point{0.5f, 0.5f}));
    };
    // (Its image found once it has one: the taskbar makes it then, maybe a
    // moment later, so it's looked for again a few times.)
    constexpr int kOverlayMostLooks = 10;
    constexpr double kOverlayLookSeconds = 0.25;
    const bool lookNow = listed && !icon.overlayLooked &&
                         icon.overlayLooks < kOverlayMostLooks;
    if (lookNow) {
        if (auto found =
                FindByName(button, L"OverlayIcon").try_as<Controls::Image>()) {
            icon.overlayLooked = true;
            keepSize(found);
        } else {
            icon.overlayLooks++;
        }
    }
    auto image = icon.overlayImage.get();
    if (!has) {
        if (image && icon.overlayBig && image.Source() == icon.overlayBig) {
            image.Source(SameDockIconApp(icon.overlayAppId, appId)
                             ? icon.overlayOwn : nullptr);
        }
        icon.overlayOwn = nullptr;
        icon.overlayBig = nullptr;
        icon.overlayAppId.clear();
        return;
    }
    if (!icon.overlayAppId.empty() &&
        !SameDockIconApp(icon.overlayAppId, appId)) {
        icon.overlayOwn = nullptr;
    }
    if (!image) {
        // (Not twice in one frame, nor every frame once those looks are
        // done: four times a second then.)
        const double now = NowSeconds();
        if (lookNow || now - icon.overlayLookAt < kOverlayLookSeconds) {
            return;
        }
        icon.overlayLookAt = now;
        image = FindByName(button, L"OverlayIcon").try_as<Controls::Image>();
        if (!image) {
            return;
        }
        keepSize(image);
    }
    const bool own = size > 16 && !counted;
    const int pixels =
        own ? size
            : BigIconPixels((int)std::ceil(image.ActualWidth() * factor));
    const std::wstring key = appId + L"|" + std::to_wstring(serial) + L"|" +
                             std::to_wstring(own ? 0 : pixels);
    Media::ImageSource big{nullptr};
    bool made = false;
    auto& sources =
        g_overlaySources ? *g_overlaySources : g_overlaySources.emplace();
    for (const auto& [id, source] : sources) {
        if (id == key) {
            big = source;
            made = true;
        }
    }
    if (!made) {
        HICON copy = nullptr;
        AcquireSRWLockShared(&g_overlayIconsLock);
        for (const auto& overlay : g_overlayIcons) {
            if (overlay.appId == appId && overlay.serial == serial &&
                overlay.icon) {
                copy = CopyIcon(overlay.icon);
            }
        }
        ReleaseSRWLockShared(&g_overlayIconsLock);
        if (own) {
            ICONINFO info{};
            if (copy && GetIconInfo(copy, &info)) {
                if (info.hbmColor) {
                    big = PictureFromBitmap(info.hbmColor);
                    DeleteObject(info.hbmColor);
                }
                if (info.hbmMask) {
                    DeleteObject(info.hbmMask);
                }
            }
        } else {
            big = CountBadgePicture(count, pixels, OverlayBadgeColor(copy));
        }
        if (copy) {
            DestroyIcon(copy);
        }
        // (A few sizes of a few apps' kept.)
        constexpr size_t kMaxOverlaySources = 16;
        if (sources.size() >= kMaxOverlaySources) {
            sources.erase(sources.begin(),
                          sources.begin() + kMaxOverlaySources / 2);
        }
        sources.push_back({key, big});
    }
    const auto source = image.Source();
    if (!big || !source || source == big ||
        image.ReadLocalValue(Controls::Image::SourceProperty())
            .try_as<Data::BindingExpression>()) {
        return;
    }
    // (At the size it has: a bigger picture mustn't make it bigger.)
    if (std::isnan(image.Width()) || std::isnan(image.Height())) {
        SetStyled(image, FrameworkElement::WidthProperty(),
                  winrt::box_value(image.ActualWidth()));
        SetStyled(image, FrameworkElement::HeightProperty(),
                  winrt::box_value(image.ActualHeight()));
    }
    if (source != icon.overlayBig) {
        icon.overlayOwn = source;
    }
    icon.overlayAppId = appId;
    icon.overlayBig = big;
    image.Source(big);
}

// The big icons are read from the shell on a thread of their own (it can
// take longer than a frame, more for a packaged app): asked for by
// BigAppIcon, which takes them once read; the dock draws again then (see
// TaskbarSubclassProc). Each one asked for once: -1 its window still looked
// for, 0 waiting, 1 being read, 2 read (`bitmap` nullptr if the shell has
// none).
struct BigIconJob {
    std::wstring key;
    std::wstring appId;
    int pixels = 0;
    int state = 0;
    HBITMAP bitmap = nullptr;
    // The app's window, found on the taskbar's thread (see
    // FindBigIconWindows).
    HWND window = nullptr;
};
SRWLOCK g_bigIconJobsLock = SRWLOCK_INIT;
std::vector<BigIconJob> g_bigIconJobs;
// (Made by the taskbar's thread under the lock, stopped by the unloading
// one, see StopBigIcons.)
HANDLE g_bigIconThread;
HANDLE g_bigIconWake;
HANDLE g_bigIconStop;
const UINT g_bigIconsReadMessage =
    RegisterWindowMessage(L"WindhawkMacIslandDock_BigIconsRead");

