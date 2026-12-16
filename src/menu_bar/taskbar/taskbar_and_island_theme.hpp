#pragma once
// Changed in the island (`keep`: saved, not only shown while sliding).
void SetAnimationChoice(const AnimationChoice& choice, bool keep) {
    ApplyAnimationChoice(choice);
    if (keep) {
        StoreProfileInt(L"animationsIsland",
                        EncodeAnimations(g_animationChoice));
    }
}

// Eased in and out (cubic): slow at both ends.
double EaseInOutCubic(double t) {
    const double u = -2 * t + 2;
    return t < 0.5 ? 4 * t * t * t : 1 - u * u * u / 2;
}

// Moves `value` towards `target` like a spring, over about `seconds`.
// `damping` 1 settles without overshooting; lower values bounce a little, like
// the iPhone's Dynamic Island. Returns true while it's still moving.
bool SpringTowards(double& value, double& velocity, double target,
                   double seconds, double dt, double damping = 1.0) {
    // Without animations, it's there at once (told as moving that once:
    // what follows it, like a layout, still goes there); at the "partial"
    // level, it doesn't bounce.
    const int level = AnimationLevel();
    if (level >= 2) {
        const bool jumped = value != target || velocity != 0;
        value = target;
        velocity = 0;
        return jumped;
    }
    if (level == 1) {
        damping = std::max(damping, 1.0);
    }
    const double omega = 8.0 / seconds;
    constexpr double kStep = 1.0 / 480;
    for (double remaining = dt; remaining > 0; remaining -= kStep) {
        const double h = std::min(remaining, kStep);
        const double acceleration = omega * omega * (target - value) -
                                    2 * damping * omega * velocity;
        velocity += acceleration * h;
        value += velocity * h;
    }
    if (std::fabs(target - value) < 0.001 && std::fabs(velocity) < 0.01) {
        value = target;
        velocity = 0;
        return false;
    }
    return true;
}

// A decoration (a glow, a crossfade, an icon turning): like SpringTowards,
// but there at once from the "partial" level on (told as moving that once,
// like SpringTowards without animations).
bool SpringDecoration(double& value, double& velocity, double target,
                      double seconds, double dt, double damping = 1.0) {
    if (AnimationLevel() >= 1) {
        const bool jumped = value != target || velocity != 0;
        value = target;
        velocity = 0;
        return jumped;
    }
    return SpringTowards(value, velocity, target, seconds, dt, damping);
}

bool IsDarkMode();

// The palette of a choice of islandViceColors (see kVicePalettes), the
// last one made from `own` (0xRRGGBB): the middle is that color, the ends
// its hue turned 40 degrees back and on, the icons its opposite hue made
// lighter, all at a neon's color and brightness so they glow.
void VicePaletteOf(int choice, int own, float (&palette)[4][3]) {
    if (choice != kViceColorOwn) {
        const auto& preset =
            kVicePalettes[std::clamp(choice, 0, kViceColorOwn - 1)];
        for (int i = 0; i < 4; i++) {
            std::copy(preset[i], preset[i] + 3, palette[i]);
        }
        return;
    }
    float c[3];
    CustomColorParts(own, c);
    const float top = std::max({c[0], c[1], c[2]});
    const float range = top - std::min({c[0], c[1], c[2]});
    // Its hue, from 0 to 6 around the color wheel.
    float hue = 0;
    if (range > 0) {
        hue = top == c[0]   ? (c[1] - c[2]) / range
              : top == c[1] ? 2 + (c[2] - c[0]) / range
                            : 4 + (c[0] - c[1]) / range;
    }
    // (A gray or a dark color gets a neon's color and brightness too.)
    const float saturation = std::max(top > 0 ? range / top : 0.0f, 0.75f);
    const float value = std::max(top, 0.95f);
    const float turns[4] = {-40, 0, 40, 180};
    for (int k = 0; k < 4; k++) {
        const float h = std::fmod(hue + turns[k] / 60 + 12, 6.0f);
        for (int i = 0; i < 3; i++) {
            // (Red, green and blue from the hue, as HSV gives them.)
            const float n = std::fmod(5 - 2 * i + h, 6.0f);
            palette[k][i] =
                value * (1 - saturation *
                                 std::clamp(std::min(n, 4 - n), 0.0f, 1.0f));
        }
    }
    // The icons lighter, so they read as icons over the night.
    for (float& part : palette[3]) {
        part += (1 - part) * 0.35f;
    }
}

// Reads the chosen theme. Chosen in the island (or Windows' mode switched
// with the automatic one), the colors blend into it (see StepTheme);
// otherwise, they're there right away.
void ApplyThemeIndex(bool blend);

void LoadTheme(bool blend = false) {
    g_themeIndex =
        std::clamp(Wh_GetIntValue(L"islandTheme", 0), 0, (int)ThemeId::Count - 1);
    LoadCustomColors();
    ApplyThemeIndex(blend);
}

// The colors of the theme in g_themeIndex (see LoadTheme).
void ApplyThemeIndex(bool blend) {
    ThemeId theme = (ThemeId)g_themeIndex;
    if (theme == ThemeId::Auto) {
        theme = IsDarkMode() ? ThemeId::Black : ThemeId::Light;
    } else if (theme == ThemeId::AutoInverted) {
        theme = IsDarkMode() ? ThemeId::Light : ThemeId::Black;
    }
    IslandTheme& target = g_themeTarget;
    target = {};
    // (The Vice theme's palette and real neon in every theme: only how much
    // of them shows changes with it.)
    VicePaletteOf(g_settings.islandViceColors, g_settings.islandViceOwnColor,
                  target.neon);
    target.realNeon = g_settings.islandViceFlow ? 1.0f : 0.0f;
    if (theme == ThemeId::Custom) {
        CustomColorParts(g_customColors[kColorBackground], target.background);
        CustomColorParts(g_customColors[kColorText], target.foreground);
        // A light background takes the light theme's darker texts.
        const float* b = target.background;
        target.light = Luminance(b[0], b[1], b[2]) > 0.6f;
    } else if (theme == ThemeId::Graphite) {
        target.background[0] = 0.17f;
        target.background[1] = 0.17f;
        target.background[2] = 0.19f;
    } else if (theme == ThemeId::Light) {
        target.background[0] = 0.96f;
        target.background[1] = 0.96f;
        target.background[2] = 0.97f;
        target.foreground[0] = 0.02f;
        target.foreground[1] = 0.02f;
        target.foreground[2] = 0.03f;
        target.light = 1;
    } else if (theme == ThemeId::Accent) {
        // Darkened, so white reads well on it.
        DWORD color = 0;
        BOOL opaque = FALSE;
        if (SUCCEEDED(DwmGetColorizationColor(&color, &opaque))) {
            target.background[0] = ((color >> 16) & 0xFF) / 255.0f * 0.55f;
            target.background[1] = ((color >> 8) & 0xFF) / 255.0f * 0.55f;
            target.background[2] = (color & 0xFF) / 255.0f * 0.55f;
        }
    } else if (theme == ThemeId::Glass) {
        // Frosted: a gray haze over what's behind, thick enough to read on
        // any window (a layered window can't blur what's behind it).
        target.background[0] = 0.19f;
        target.background[1] = 0.19f;
        target.background[2] = 0.21f;
        target.backgroundAlpha = 0.94f;
    } else if (theme == ThemeId::Vice) {
        // A night sky a little see-through, pale texts and teal icons.
        target.background[0] = 0.09f;
        target.background[1] = 0.08f;
        target.background[2] = 0.13f;
        target.backgroundAlpha = 0.93f;
        target.foreground[0] = 0.88f;
        target.foreground[1] = 0.91f;
        target.foreground[2] = 0.96f;
        target.vice = 1;
        // (Or your own colors, solid, as with the "Your own colors" theme;
        // or pure black and solid, for OLED screens.)
        if (g_settings.islandViceOwnBack) {
            CustomColorParts(g_customColors[kColorBackground],
                             target.background);
            CustomColorParts(g_customColors[kColorText], target.foreground);
            const float* b = target.background;
            target.light = Luminance(b[0], b[1], b[2]) > 0.6f;
            target.backgroundAlpha = 1;
        } else if (g_settings.islandViceBlack) {
            std::fill(target.background, target.background + 3, 0.0f);
            target.backgroundAlpha = 1;
        }
    }
    if (theme == ThemeId::Custom ||
        (theme == ThemeId::Vice && g_settings.islandViceOwnBack)) {
        CustomColorParts(g_customColors[kColorIcons], target.icon);
    } else if (theme == ThemeId::Vice) {
        std::copy(target.neon[3], target.neon[3] + 3, target.icon);
    } else {
        std::copy(target.foreground, target.foreground + 3, target.icon);
    }
    // The app in front's color: the background darkened like the accent's
    // theme (so white texts read well on it), and the icons in a light tint
    // of it (white for a dark color).
    if (UsesWindowColor()) {
        float color[3];
        CustomColorParts(g_windowColor, color);
        const bool dark = Luminance(color[0], color[1], color[2]) < 0.25f;
        for (int i = 0; i < 3; i++) {
            target.background[i] = color[i] * 0.55f;
            target.foreground[i] = 1;
            target.icon[i] = dark ? 1 : color[i] + (1 - color[i]) * 0.45f;
        }
        target.light = 0;
        target.backgroundAlpha = 1;
        target.vice = 0;
    }
    if (blend) {
        g_themeFrom = g_theme;
        g_themeChangeStart = NowSeconds();
    } else {
        g_theme = target;
        g_themeChangeStart = 0;
    }
}

// How long the colors take to blend into another theme.
constexpr double kThemeChangeSeconds = 0.45;

// Blends the shown colors a step further into the chosen theme (eased in and
// out). Returns whether they changed.
bool StepTheme() {
    g_themeChanging = false;
    if (!g_themeChangeStart) {
        return false;
    }
    const double length = AnimationSeconds(kThemeChangeSeconds, true);
    const double t =
        length > 0 ? std::clamp((NowSeconds() - g_themeChangeStart) / length,
                                0.0, 1.0)
                   : 1.0;
    const float k = (float)EaseInOutCubic(t);
    auto mix = [k](float a, float b) { return a + (b - a) * k; };
    for (int i = 0; i < 3; i++) {
        g_theme.background[i] =
            mix(g_themeFrom.background[i], g_themeTarget.background[i]);
        g_theme.foreground[i] =
            mix(g_themeFrom.foreground[i], g_themeTarget.foreground[i]);
        g_theme.icon[i] = mix(g_themeFrom.icon[i], g_themeTarget.icon[i]);
    }
    g_theme.backgroundAlpha =
        mix(g_themeFrom.backgroundAlpha, g_themeTarget.backgroundAlpha);
    g_theme.light = mix(g_themeFrom.light, g_themeTarget.light);
    g_theme.vice = mix(g_themeFrom.vice, g_themeTarget.vice);
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            g_theme.neon[i][j] =
                mix(g_themeFrom.neon[i][j], g_themeTarget.neon[i][j]);
        }
    }
    g_theme.realNeon = mix(g_themeFrom.realNeon, g_themeTarget.realNeon);
    if (t >= 1) {
        g_theme = g_themeTarget;
        g_themeChangeStart = 0;
    }
    g_themeChanging = true;
    return true;
}

// Whether the taskbar was at the bottom when the settings were read.
std::atomic<bool> g_taskbarAtBottom{true};

// Explorer: the main taskbar has none of the parts the dock styles
// (Taskbar.TaskbarFrame), as with Windows' newer taskbar on some Insider
// builds (#6888). The taskbar is then left as Windows draws it, like the
// unchanged mode, until a restyle finds them (see CheckDockAvailable).
std::atomic<bool> g_dockUnavailable;

// The mod's dock (otherwise, the Windows taskbar, and the mod only adds the
// island).
bool IsDock() {
    return g_settings.taskbarMode == decltype(g_settings.taskbarMode)::Dock &&
           !g_dockUnavailable;
}

// The Windows taskbar, transparent, with only its apps.
bool IsTransparentTaskbar() {
    return g_settings.taskbarMode ==
           decltype(g_settings.taskbarMode)::WindowsTransparent;
}

// The taskbar hides itself, and slides in and out with the mod's animation:
// the dock, and the transparent Windows taskbar (at the bottom: on the other
// edges it stays as Windows has it, only transparent).
bool SlidesItself() {
    return IsDock() || (IsTransparentTaskbar() && g_taskbarAtBottom);
}

// The Windows taskbar with only its apps, with the dock's effects too
// (icons.onlyApps, at the bottom): its icons grow inside its height and
// bounce, and it hides when a window is in its way (with Windows' own
// auto-hide).
bool AppsTaskbarEffects() {
    return g_settings.taskbarMode ==
               decltype(g_settings.taskbarMode)::WindowsApps &&
           g_settings.onlyAppsEffects && g_taskbarAtBottom;
}

// The icons grow under the mouse and bounce: the dock, and the transparent
// Windows taskbar too (at the bottom), and the one with only its apps with
// that option.
bool AnimatesIcons() {
    return SlidesItself() || AppsTaskbarEffects();
}

// The transparent taskbar's soft shadow, rising from the bottom edge: a bit
// stronger over light windows (measured as it shows) and under the mouse.
std::atomic<double> g_backdropLight{0.5};

std::atomic<bool> g_unloading;

// The account's SID as text (empty if it can't be read).
const std::wstring& UserSid() {
    static const std::wstring sid = [] {
        std::wstring sid;
        HANDLE token = nullptr;
        if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
            alignas(TOKEN_USER) BYTE
                buffer[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
            DWORD size = 0;
            LPWSTR text = nullptr;
            if (GetTokenInformation(token, TokenUser, buffer, sizeof(buffer),
                                    &size) &&
                ConvertSidToStringSid(((TOKEN_USER*)buffer)->User.Sid,
                                      &text)) {
                sid = text;
                LocalFree(text);
            }
            CloseHandle(token);
        }
        return sid;
    }();
    return sid;
}

// The mod's storage is the computer's, shared by its accounts: what one
// account's session changed in Windows (its auto-hide, its Do not disturb),
// its explorer.exe part and what describes its own Windows (its
// notifications cleared here, its tray icons kept across a reload) are kept
// under a name with the account's SID, so another account never undoes or
// reads them. Values kept before under the plain name
// are read once and moved.
std::wstring UserValueName(PCWSTR name) {
    const std::wstring& sid = UserSid();
    return sid.empty() ? std::wstring(name) : name + (L"_" + sid);
}

// (`shared`: a value every account used before 2.1, like the timer's
// lengths: copied, not moved, so each account starts from it once.)
int GetUserIntValue(PCWSTR name, int defaultValue, bool shared = false) {
    const std::wstring userName = UserValueName(name);
    constexpr int kMissing = INT_MIN;
    const int value = Wh_GetIntValue(userName.c_str(), kMissing);
    if (value != kMissing) {
        return value;
    }
    const int legacy = Wh_GetIntValue(name, kMissing);
    if (legacy == kMissing || userName == name) {
        return defaultValue;
    }
    Wh_SetIntValue(userName.c_str(), legacy);
    if (!shared) {
        Wh_DeleteValue(name);
    }
    return legacy;
}

void SetUserIntValue(PCWSTR name, int value) {
    Wh_SetIntValue(UserValueName(name).c_str(), value);
}

// A stored text in a buffer of `size` characters (empty when it doesn't fit,
// like a missing one), its line breaks as written (see SetStoredString).
std::wstring GetStringValueIn(PCWSTR name, size_t size) {
    const auto value = std::make_unique_for_overwrite<WCHAR[]>(size);
    std::wstring text =
        Wh_GetStringValue(name, value.get(), size) ? value.get() : L"";
    std::replace(text.begin(), text.end(), kStoredLineBreak, L'\n');
    return text;
}

// A stored text, whole: Wh_GetStringValue reads a value larger than the
// buffer as empty, so a larger one is tried, up to 16 times `room` (the usual
// size; no stored text grows that far). A missing value costs those reads
// too: not for a value read often.
std::wstring GetWholeStringValue(PCWSTR name, size_t room) {
    const size_t most = std::max(room, std::min(room * 16, (size_t)1 << 20));
    for (size_t size = room; size <= most; size *= 2) {
        std::wstring value = GetStringValueIn(name, size);
        if (!value.empty()) {
            return value;
        }
    }
    return L"";
}

// Read once (on Explorer's taskbar thread too): its writers keep it within
// `room` (the kept tray icons, the cleared and dismissed notifications).
std::wstring GetUserStringValue(PCWSTR name, size_t room) {
    const std::wstring userName = UserValueName(name);
    std::wstring value = GetStringValueIn(userName.c_str(), room);
    if (!value.empty() || userName == name) {
        return value;
    }
    value = GetStringValueIn(name, room);
    if (!value.empty()) {
        SetStoredString(userName.c_str(), value.c_str());
        Wh_DeleteValue(name);
    }
    return value;
}

void SetUserStringValue(PCWSTR name, PCWSTR value) {
    SetStoredString(UserValueName(name).c_str(), value);
}

// The mark that the account has its own copy of a text every account used
// before 2.1 (see GetWholeUserStringValue), even an empty one.
std::wstring UserSeededName(PCWSTR name) {
    return UserValueName((std::wstring(name) + L"Seeded").c_str());
}

// The account's own text, whole (see GetWholeStringValue). The alarms and
// the folders' pins and looks were every account's before 2.1: the text kept
// under the plain name is copied, not moved, so each account starts from
// it, once (its mark then: an account that emptied its own doesn't get the
// old one back).
std::wstring GetWholeUserStringValue(PCWSTR name, size_t room) {
    const std::wstring userName = UserValueName(name);
    std::wstring value = GetWholeStringValue(userName.c_str(), room);
    if (!value.empty() || userName == name) {
        return value;
    }
    const std::wstring seeded = UserSeededName(name);
    if (Wh_GetIntValue(seeded.c_str(), 0)) {
        return value;
    }
    Wh_SetIntValue(seeded.c_str(), 1);
    value = GetWholeStringValue(name, room);
    if (!value.empty()) {
        SetStoredString(userName.c_str(), value.c_str());
    }
    return value;
}

// A first install, on this account: nothing of the island stored yet (its
// animations' value is stored as it first starts, see
// LoadAnimationSettings), What's new never told and the setup assistant
// never shown.
bool FirstInstall() {
    return Wh_GetIntValue(L"animationsIsland", 0) <= 0 &&
           GetUserStringValue(L"whatsNewTold", 32).empty() &&
           GetUserStringValue(L"setupDone", 32).empty();
}
// Read as the tool mod starts (before that value is stored), until the
// setup assistant opens (see Island::OpenSetup).
bool g_firstInstall;

// The mod's own module (set in Wh_ModInit), for its window classes.
HMODULE g_module;

// Runs `f`, keeping its errors from reaching the code that called it: XAML
// calls throw when an element isn't ready (the taskbar hiding for a
// full-screen app, for one), and an exception left uncaught in code that
// Windows calls (hooks, window procedures, XAML events) ends Explorer.
// (One copy of the handling for every caller: `call(context)` runs `f`.)
void Safely(PCWSTR what, void (*call)(void*), void* context) {
    try {
        call(context);
    } catch (winrt::hresult_error const& e) {
        IslandLog(L"%s failed: %08X", what, (unsigned)e.code());
    } catch (...) {
        IslandLog(L"%s failed", what);
    }
}

template <typename F>
void Safely(PCWSTR what, F&& f) {
    Safely(
        what,
        [](void* call) { (*static_cast<std::remove_reference_t<F>*>(call))(); },
        (void*)&f);
}

double NowSeconds() {
    static const double frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return (double)f.QuadPart;
    }();
    LARGE_INTEGER counter;
    QueryPerformanceCounter(&counter);
    return counter.QuadPart / frequency;
}

// When a taskbar button last started flashing (an app asking for attention),
// in NowSeconds() time.
std::atomic<double> g_lastFlashTime{0};
// Where the button of the app that last asked for attention is, horizontally,
// in screen pixels, and when that was measured (see RecordAttentionButton).
std::atomic<int> g_attentionButtonX{0};
std::atomic<double> g_attentionButtonTime{0};

// Until when the dock stays up no matter what, in NowSeconds() time, while an
// app clicked in it opens (see KeepDockShown).
std::atomic<double> g_keepShownUntil{0};
// The taskbar it's for (the other monitors' hide as usual). Taskbar thread
// only.
HWND g_keepShownWnd;

// Whether `taskbar` is the dock kept up for an app opening (see
// KeepDockShown): not another monitor's.
bool IsKeptShown(HWND taskbar) {
    return taskbar && taskbar == g_keepShownWnd &&
           NowSeconds() < g_keepShownUntil;
}

// Pi, for every angle and wave (float, as the drawing takes it; promoted
// where the math is double).
constexpr float kPi = 3.14159265f;

// Bounces come in groups of three, each one a little lower, like on macOS.
// Opening an app and asking for attention are one group each.
constexpr double kBounceTime = 0.42;
constexpr double kBounceGroupPause = 0.25;
constexpr int kBouncesPerGroup = 3;
constexpr double kBounceGroupLength =
    kBouncesPerGroup * kBounceTime + kBounceGroupPause;
constexpr int kLaunchBounceGroups = 1;
constexpr int kAttentionBounceGroups = 1;

// Height of a bounce sequence `elapsed` seconds into it, from 0 (resting) to
// 1 (highest). Each bounce is a parabola, like a thrown object. Sets `done`
// when the sequence is over.
double BounceSequence(double elapsed, int groups, bool* done) {
    *done = false;
    const int group = (int)(elapsed / kBounceGroupLength);
    if (group >= groups) {
        *done = true;
        return 0;
    }
    const double inGroup = elapsed - group * kBounceGroupLength;
    const int bounce = (int)(inGroup / kBounceTime);
    if (bounce >= kBouncesPerGroup) {
        return 0;  // The pause between groups.
    }
    const double phase = (inGroup - bounce * kBounceTime) / kBounceTime;
    return (1.0 - 0.18 * bounce) * 4 * phase * (1 - phase);
}

// Whether the mod turned auto-hide on, so it's turned off again on unload.
bool g_turnedAutoHideOn;

// The taskbar's internal timers: hiding after the mouse leaves, and showing
// after the mouse reaches the edge.
constexpr UINT_PTR kHideTimerId = 2;
constexpr UINT_PTR kUnhideTimerId = 3;

BOOL CALLBACK FindTaskbarProc(HWND hWnd, LPARAM lParam) {
    DWORD dwProcessId;
    WCHAR className[32];
    if (GetWindowThreadProcessId(hWnd, &dwProcessId) &&
        dwProcessId == GetCurrentProcessId() &&
        GetClassName(hWnd, className, ARRAYSIZE(className)) &&
        _wcsicmp(className, L"Shell_TrayWnd") == 0) {
        *reinterpret_cast<HWND*>(lParam) = hWnd;
        return FALSE;
    }
    return TRUE;
}

////////////////////////////////////////////////////////////////////////////////
// Finding the taskbar's XAML elements.

HWND FindCurrentProcessTaskbarWnd() {
    HWND hTaskbarWnd = nullptr;
    EnumWindows(
        FindTaskbarProc,
        reinterpret_cast<LPARAM>(&hTaskbarWnd));
    return hTaskbarWnd;
}

// There can be more than one explorer.exe (folders can open in a process of
// their own): only the one with the taskbar runs the watchers and the
// auto-hide setting.
// This process's main taskbar window, remembered (the sender of the
// island's messages).
std::atomic<HWND> g_ownTaskbarWnd;

HWND OwnTaskbarWnd() {
    HWND hWnd = g_ownTaskbarWnd;
    if (!hWnd || !IsWindow(hWnd)) {
        hWnd = FindCurrentProcessTaskbarWnd();
        g_ownTaskbarWnd = hWnd;
    }
    return hWnd;
}

bool OwnsTaskbar() {
    return FindCurrentProcessTaskbarWnd() != nullptr;
}

////////////////////////////////////////////////////////////////////////////////
// The mod runs in two processes (see the tool mod implementation at the end):
// in explorer.exe, the dock and what only the taskbar knows (the apps' badges,
// the tray icons the apps send it); in a windhawk.exe process of its own, the
// island, so that nothing in it can take the shell down. They tell each other
// what changed with WM_COPYDATA, tagged, never waiting long for each other.

constexpr WCHAR kIslandClassName[] = L"WindhawkMacIslandDockIsland";
constexpr WCHAR kPanelClassName[] = L"WindhawkMacIslandDockPanel";
// The notification watcher's message-only window (the sender of the apps
// with new notifications, with the island off too).
constexpr WCHAR kNotifierClassName[] = L"WindhawkMacIslandDockNotifier";

enum IpcKind : ULONG_PTR {
    // Explorer to the island: the apps with a badge ('\n'-separated IDs).
    kIpcBadgeApps = 0x4D494401,
    // Explorer to the island: the tray icons (see SendTrayIcons).
    kIpcTrayIcons,
    // The island to explorer: it started, send everything.
    kIpcHello,
    // The island to explorer: where the tray icons are on the screen.
    kIpcTrayPlaces,
    // The island to explorer: apps with a new notification ('\n'-separated
    // IDs), so their icons bounce.
    kIpcNotifiedApps,
    // The island to explorer: an app's icon (an int size, then its ID). The
    // answer is the icon (an HICON), kept by explorer: the island copies it.
    // The shell gives packaged apps' icons in explorer, not always in the
    // island's process.
    kIpcAppIcon,
    // The island to explorer: whether an island fills with the apps'
    // progress (an int, 1 or 0): the taskbar's bars are watched only then.
    kIpcProgressWanted,
    // The island to explorer: a click for a tray icon's app, to post
    // from explorer's level (see PostTrayIconMessage).
    kIpcTrayClick,
};
constexpr UINT kIpcTimeoutMs = 400;
// The ID the Widgets button's badge goes to the island under (its
// AutomationId; the Widgets board has news): it isn't an app, so the island
// shows it with its own name and icon, and a click opens the board.
constexpr WCHAR kWidgetsBadgeId[] = L"WidgetsButton";

// In explorer (the taskbar's thread), messages sent to it from other threads
// wait meanwhile (SMTO_BLOCK): the mod's own unloading sends it some (see
// ExplorerModBeforeUninit), and they must not run while this code is still
// on its stack. True once delivered; what the other side answered in
// `answer` (TRUE when the mod's part there took it: the taskbar not yet
// subclassed, after Explorer started again, answers something else).
bool SendIpc(HWND to,
             HWND from,
             IpcKind kind,
             const void* data,
             DWORD size,
             DWORD_PTR* answer = nullptr) {
    if (!to) {
        return false;
    }
    COPYDATASTRUCT copyData{kind, size, (PVOID)data};
    DWORD_PTR result = 0;
    const bool sent =
        SendMessageTimeout(to, WM_COPYDATA, (WPARAM)from, (LPARAM)&copyData,
                           SMTO_ABORTIFHUNG | SMTO_ERRORONEXIT |
                               (g_isExplorer ? SMTO_BLOCK : 0),
                           kIpcTimeoutMs, &result) != 0;
    if (answer) {
        *answer = sent ? result : 0;
    }
    return sent;
}

// The island's tray icon places, to explorer from a thread of their own: the
// taskbar may be busy for a moment (a window coming to the front, a panel
// opening), and the island's frames don't wait for it. Only the latest
// places are sent.
HWND FindTaskbarWnd();

struct TrayPlacesSender {
    SRWLOCK lock = SRWLOCK_INIT;
    CONDITION_VARIABLE wake = CONDITION_VARIABLE_INIT;
    std::vector<BYTE> pending;
    HWND from = nullptr;
    bool queued = false;
    bool stopping = false;
    HANDLE thread = nullptr;
};
TrayPlacesSender g_trayPlacesSender;

DWORD WINAPI TrayPlacesThreadProc(LPVOID) {
    TrayPlacesSender& sender = g_trayPlacesSender;
    for (;;) {
        AcquireSRWLockExclusive(&sender.lock);
        while (!sender.queued && !sender.stopping) {
            SleepConditionVariableSRW(&sender.wake, &sender.lock, INFINITE, 0);
        }
        if (sender.stopping) {
            ReleaseSRWLockExclusive(&sender.lock);
            return 0;
        }
        std::vector<BYTE> bytes = std::move(sender.pending);
        const HWND from = sender.from;
        sender.queued = false;
        ReleaseSRWLockExclusive(&sender.lock);
        SendIpc(FindTaskbarWnd(), from, kIpcTrayPlaces, bytes.data(),
                (DWORD)bytes.size());
    }
}

// (Not once stopped, until the main island is created again: an island
// going away after the main one doesn't start it again.)
void AllowTrayPlaces() {
    TrayPlacesSender& sender = g_trayPlacesSender;
    AcquireSRWLockExclusive(&sender.lock);
    sender.stopping = false;
    ReleaseSRWLockExclusive(&sender.lock);
}

void QueueTrayPlaces(HWND from, const std::vector<BYTE>& bytes) {
    TrayPlacesSender& sender = g_trayPlacesSender;
    AcquireSRWLockExclusive(&sender.lock);
    if (sender.stopping) {
        ReleaseSRWLockExclusive(&sender.lock);
        return;
    }
    sender.pending = bytes;
    sender.from = from;
    sender.queued = true;
    if (!sender.thread) {
        sender.thread =
            CreateThread(nullptr, 0, TrayPlacesThreadProc, nullptr, 0, nullptr);
    }
    ReleaseSRWLockExclusive(&sender.lock);
    WakeConditionVariable(&sender.wake);
}

void StopTrayPlacesSender() {
    TrayPlacesSender& sender = g_trayPlacesSender;
    AcquireSRWLockExclusive(&sender.lock);
    const HANDLE thread = sender.thread;
    sender.thread = nullptr;
    sender.stopping = true;
    sender.queued = false;
    sender.pending.clear();
    ReleaseSRWLockExclusive(&sender.lock);
    WakeConditionVariable(&sender.wake);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

// Whether a WM_COPYDATA came from the other part of the mod: the island's
// window (in explorer), or the taskbar (in the island's process).
bool IsIpcSender(HWND sender, PCWSTR className) {
    WCHAR name[64];
    return sender && GetClassName(sender, name, ARRAYSIZE(name)) &&
           wcscmp(name, className) == 0;
}

HWND FindIslandWnd() {
    return FindWindow(kIslandClassName, nullptr);
}

// The main taskbar, from any process.
HWND FindTaskbarWnd() {
    return FindWindow(L"Shell_TrayWnd", nullptr);
}

// Told to the taskbar by the island when it sees the monitors changed (see
// Island::Tick): restyled as after WM_DISPLAYCHANGE, which can be missed.
UINT DisplayChangedMessage() {
    static const UINT message =
        RegisterWindowMessage(L"WindhawkMacIslandDock_DisplayChanged");
    return message;
}

// Where Windows keeps the taskbar's edge (as for TaskbarEdge), read without
// asking the taskbar. Read again at most twice a second: the island lays
// itself out, and the taskbars find their monitor, with every frame.
UINT StoredTaskbarEdge() {
    static std::atomic<ULONGLONG> readAt{0};
    static std::atomic<UINT> stored{ABE_BOTTOM};
    const ULONGLONG now = GetTickCount64();
    const ULONGLONG last = readAt.load(std::memory_order_relaxed);
    if (last && now - last < 500) {
        return stored.load(std::memory_order_relaxed);
    }
    UINT edge = ABE_BOTTOM;
    BYTE data[64];
    DWORD size = sizeof(data);
    if (RegGetValue(HKEY_CURRENT_USER,
                    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                    L"StuckRects3",
                    L"Settings", RRF_RT_REG_BINARY, nullptr, data,
                    &size) == ERROR_SUCCESS &&
        size > 12 && data[12] <= ABE_BOTTOM) {
        edge = data[12];
    }
    stored.store(edge, std::memory_order_relaxed);
    readAt.store(now, std::memory_order_relaxed);
    return edge;
}

// The edge last seen from the taskbar's window all on its monitor (see
// TaskbarEdge), or UINT_MAX before. Moved in Settings, the taskbar keeps the
// edge stored for it as it was until explorer restarts.
std::atomic<UINT> g_seenTaskbarEdge{UINT_MAX};

// The edge last seen, or the stored one before it's been seen.
UINT KnownTaskbarEdge() {
    const UINT seen = g_seenTaskbarEdge.load(std::memory_order_relaxed);
    return seen != UINT_MAX ? seen : StoredTaskbarEdge();
}

// The edge of `monitor` a taskbar at `rect` is on, also while it's hidden
// (mostly past that edge): from its shape and which half its middle is in.
UINT RectSide(const RECT& rect, const RECT& monitor) {
    if (rect.right - rect.left < rect.bottom - rect.top) {
        return rect.left + rect.right < monitor.left + monitor.right
                   ? ABE_LEFT
                   : ABE_RIGHT;
    }
    return rect.top + rect.bottom < monitor.top + monitor.bottom ? ABE_TOP
                                                                 : ABE_BOTTOM;
}

// The edge a taskbar at `rect` is on, if it's all on a monitor (shown).
bool RectEdge(const RECT& rect, UINT* edge) {
    MONITORINFO info{sizeof(info)};
    if (!GetMonitorInfo(MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST),
                        &info) ||
        rect.left < info.rcMonitor.left || rect.top < info.rcMonitor.top ||
        rect.right > info.rcMonitor.right ||
        rect.bottom > info.rcMonitor.bottom) {
        return false;
    }
    // (Not a bar: almost square for a moment on its way to another edge.)
    const LONG width = rect.right - rect.left;
    const LONG height = rect.bottom - rect.top;
    if (height * 2 > width && width * 2 > height) {
        return false;
    }
    *edge = RectSide(rect, info.rcMonitor);
    return true;
}

// The edge of its monitor the taskbar is on (ABE_LEFT, ABE_TOP, ABE_RIGHT or
// ABE_BOTTOM; Windows 11 can put it on any). From where its window is only
// while it's all on its monitor: hidden or sliding, most of it is past the
// edge, maybe over another monitor (which made the dock and the taskbar as
// it is take turns). Otherwise from where Windows keeps it (asking the
// taskbar waits for it while it's busy, and from its own process could wait
// for a thread waiting for it), as last seen.
UINT TaskbarEdge() {
    HWND taskbar = FindTaskbarWnd();
    RECT rect;
    UINT edge;
    if (taskbar && GetWindowRect(taskbar, &rect) && RectEdge(rect, &edge)) {
        g_seenTaskbarEdge.store(edge, std::memory_order_relaxed);
        return edge;
    }
    return KnownTaskbarEdge();
}

// The monitor a taskbar belongs to: the one under its row next to the
// screen's inside (all of it when shown, the 2 pixels left of it when
// auto-hidden). Not MonitorFromWindow: a hidden taskbar is mostly past its
// edge, maybe over the next monitor (the one below a bottom taskbar), which
// that would take.
HMONITOR TaskbarMonitor(HWND taskbar) {
    RECT rect;
    if (!taskbar || !GetWindowRect(taskbar, &rect)) {
        return MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
    }
    const LONG middleX = (rect.left + rect.right) / 2;
    const LONG middleY = (rect.top + rect.bottom) / 2;
    POINT inner;
    switch (KnownTaskbarEdge()) {
        case ABE_LEFT:
            inner = {rect.right - 1, middleY};
            break;
        case ABE_RIGHT:
            inner = {rect.left, middleY};
            break;
        case ABE_TOP:
            inner = {middleX, rect.bottom - 1};
            break;
        default:
            inner = {middleX, rect.top};
            break;
    }
    return MonitorFromPoint(inner, MONITOR_DEFAULTTONEAREST);
}

// The part of a taskbar's window on its own monitor, in the window's
// pixels (empty if none); `at`: with the window there.
RECT TaskbarOwnPart(HWND taskbar, const RECT* at = nullptr) {
    RECT window{};
    RECT part{};
    MONITORINFO info{sizeof(info)};
    if ((at ? (window = *at, true) : GetWindowRect(taskbar, &window)) &&
        GetMonitorInfo(TaskbarMonitor(taskbar), &info) &&
        IntersectRect(&part, &window, &info.rcMonitor)) {
        OffsetRect(&part, -window.left, -window.top);
    }
    return part;
}

// Whether the taskbar is at the bottom of its monitor.
bool IsTaskbarAtBottom() {
    return TaskbarEdge() == ABE_BOTTOM;
}

std::wstring JoinLines(const std::vector<std::wstring>& lines) {
    std::wstring joined;
    for (const auto& line : lines) {
        joined += line + L"\n";
    }
    return joined;
}

// A text's lines, the empty ones left out (a list stored a line each).
std::vector<std::wstring> SplitTextLines(std::wstring_view text) {
    std::vector<std::wstring> lines;
    while (!text.empty()) {
        const size_t end = text.find(L'\n');
        if (const std::wstring_view line = text.substr(0, end);
            !line.empty()) {
            lines.emplace_back(line);
        }
        if (end == std::wstring_view::npos) {
            break;
        }
        text.remove_prefix(end + 1);
    }
    return lines;
}

std::vector<std::wstring> SplitLines(const COPYDATASTRUCT* copyData) {
    return SplitTextLines({(const WCHAR*)copyData->lpData,
                           copyData->cbData / sizeof(WCHAR)});
}

bool SendLines(HWND to, HWND from, IpcKind kind,
               const std::vector<std::wstring>& lines) {
    const std::wstring joined = JoinLines(lines);
    return SendIpc(to, from, kind, joined.data(),
                   (DWORD)(joined.size() * sizeof(WCHAR)));
}

// Plain values and strings, one after another.
struct IpcWriter {
    std::vector<BYTE> bytes;
    template <typename T>
    void Put(const T& value) {
        const BYTE* data = (const BYTE*)&value;
        bytes.insert(bytes.end(), data, data + sizeof(T));
    }
    void PutString(const std::wstring& text) {
        Put<UINT32>((UINT32)text.size());
        const BYTE* data = (const BYTE*)text.data();
        bytes.insert(bytes.end(), data, data + text.size() * sizeof(WCHAR));
    }
};

struct IpcReader {
    const BYTE* at;
    const BYTE* end;
    explicit IpcReader(const COPYDATASTRUCT* copyData)
        : at((const BYTE*)copyData->lpData), end(at + copyData->cbData) {}
    template <typename T>
    bool Get(T* value) {
        if (end - at < (ptrdiff_t)sizeof(T)) {
            return false;
        }
        memcpy(value, at, sizeof(T));
        at += sizeof(T);
        return true;
    }
    bool GetString(std::wstring* text) {
        UINT32 length = 0;
        if (!Get(&length) || length > (size_t)(end - at) / sizeof(WCHAR)) {
            return false;
        }
        text->assign((const WCHAR*)at, length);
        at += length * sizeof(WCHAR);
        return true;
    }
};

// Breadth-first search, so the shallowest match wins: the first element
// `predicate` (given `context`) says yes to.
FrameworkElement FindDescendant(
    FrameworkElement root,
    bool (*predicate)(FrameworkElement const&, const void*),
    const void* context = nullptr,
    int maxDepth = 12) {
    std::vector<FrameworkElement> level{root};
    for (int depth = 0; depth < maxDepth && !level.empty(); depth++) {
        std::vector<FrameworkElement> next;
        for (const auto& element : level) {
            const int count = Media::VisualTreeHelper::GetChildrenCount(element);
            for (int i = 0; i < count; i++) {
                auto child = Media::VisualTreeHelper::GetChild(element, i)
                                 .try_as<FrameworkElement>();
                if (!child) {
                    continue;
                }
                if (predicate(child, context)) {
                    return child;
                }
                next.push_back(child);
            }
        }
        level = std::move(next);
    }
    return nullptr;
}

FrameworkElement FindByClassName(FrameworkElement root, PCWSTR className) {
    return FindDescendant(
        root,
        [](FrameworkElement const& element, const void* wanted) {
            return winrt::get_class_name(element) ==
                   static_cast<PCWSTR>(wanted);
        },
        className);
}

FrameworkElement FindByName(FrameworkElement root, PCWSTR name) {
    return FindDescendant(
        root,
        [](FrameworkElement const& element, const void* wanted) {
            return element.Name() == static_cast<PCWSTR>(wanted);
        },
        name);
}

void* CTaskBand_ITaskListWndSite_vftable;
void* CSecondaryTaskBand_ITaskListWndSite_vftable;

using CTaskBand_GetTaskbarHost_t = void*(WINAPI*)(void* pThis, void** result);
CTaskBand_GetTaskbarHost_t CTaskBand_GetTaskbarHost_Original;

void* TaskbarHost_FrameHeight_Original;

// (The same signature as CTaskBand's.)
CTaskBand_GetTaskbarHost_t CSecondaryTaskBand_GetTaskbarHost_Original;

using std__Ref_count_base__Decref_t = void(WINAPI*)(void* pThis);
std__Ref_count_base__Decref_t std__Ref_count_base__Decref_Original;

// Whether taskbar.dll's symbols loaded (see ExplorerModInit). They don't
// right after a Windows update whose symbols Microsoft hasn't published yet:
// the taskbar is then left as Windows draws it (nothing above may be called,
// some of it may be unset), and what needs none still reaches the island
// (the tray icons, apps asking for attention).
bool g_taskbarSymbols = true;

XamlRoot XamlRootFromTaskbarHostSharedPtr(void* taskbarHostSharedPtr[2]) {
    // (No TaskbarHost yet: nothing to read; its reference, if any, let go.)
    if (!taskbarHostSharedPtr[0]) {
        if (taskbarHostSharedPtr[1]) {
            std__Ref_count_base__Decref_Original(taskbarHostSharedPtr[1]);
        }
        return nullptr;
    }

    size_t taskbarElementIUnknownOffset = 0x10;

#if defined(_M_X64)
    {
        // 48:83EC 28 | sub rsp,28
        // 48:83C1 48 | add rcx,48
        const BYTE* b = (const BYTE*)TaskbarHost_FrameHeight_Original;
        if (b[0] == 0x48 && b[1] == 0x83 && b[2] == 0xEC && b[4] == 0x48 &&
            b[5] == 0x83 && b[6] == 0xC1 && b[7] <= 0x7F) {
            taskbarElementIUnknownOffset = b[7];
        } else {
            IslandLog(L"Unsupported TaskbarHost::FrameHeight");
        }
    }
#elif defined(_M_ARM64)
    {
        // 7f2303d5 pacibsp
        // fd7bbfa9 stp     fp, lr, [sp, #-0x10]!
        // fd030091 mov     fp, sp
        // 080c41f8 ldr     x8, [x0, #0x10]!
        const DWORD* p = (const DWORD*)TaskbarHost_FrameHeight_Original;
        if (p[0] == 0xD503237F && (p[1] & 0xFFC07FFF) == 0xA9807BFD &&
            p[2] == 0x910003FD && (p[3] & 0xFFF00FE0) == 0xF8400C00) {
            taskbarElementIUnknownOffset = (p[3] >> 12) & 0xFF;
        } else {
            IslandLog(L"Unsupported TaskbarHost::FrameHeight");
        }
    }
#else
    // 32-bit: only the island's process (windhawk.exe) is, and the taskbar
    // part never runs there (Windows 11's explorer.exe is 64-bit).
#endif

    auto* taskbarElementIUnknown =
        *(IUnknown**)((BYTE*)taskbarHostSharedPtr[0] +
                      taskbarElementIUnknownOffset);

    // (Not made yet at sign-in: Explorer crashed here, #7310. The callers
    // look again later, as when the taskbar isn't ready.)
    FrameworkElement taskbarElement = nullptr;
    if (taskbarElementIUnknown) {
        taskbarElementIUnknown->QueryInterface(
            winrt::guid_of<FrameworkElement>(), winrt::put_abi(taskbarElement));
    }

    auto result = taskbarElement ? taskbarElement.XamlRoot() : nullptr;

    std__Ref_count_base__Decref_Original(taskbarHostSharedPtr[1]);

    return result;
}

// A taskbar's XAML root from its task band's window: the band's part for
// `siteVftable` gives its TaskbarHost (`getTaskbarHost`).
XamlRoot XamlRootFromTaskBand(HWND hTaskSwWnd,
                              void* siteVftable,
                              CTaskBand_GetTaskbarHost_t getTaskbarHost) {
    if (!hTaskSwWnd) {
        return nullptr;
    }

    void* taskBand = (void*)GetWindowLongPtr(hTaskSwWnd, 0);
    if (!taskBand) {
        return nullptr;
    }
    void* taskBandForTaskListWndSite = taskBand;
    for (int i = 0; *(void**)taskBandForTaskListWndSite != siteVftable; i++) {
        if (i == 20) {
            return nullptr;
        }
        taskBandForTaskListWndSite = (void**)taskBandForTaskListWndSite + 1;
    }

    void* taskbarHostSharedPtr[2]{};
    getTaskbarHost(taskBandForTaskListWndSite, taskbarHostSharedPtr);
    return XamlRootFromTaskbarHostSharedPtr(taskbarHostSharedPtr);
}

XamlRoot GetTaskbarXamlRoot(HWND hTaskbarWnd) {
    if (!g_taskbarSymbols) {
        return nullptr;
    }
    return XamlRootFromTaskBand((HWND)GetProp(hTaskbarWnd, L"TaskbandHWND"),
                                CTaskBand_ITaskListWndSite_vftable,
                                CTaskBand_GetTaskbarHost_Original);
}

XamlRoot GetSecondaryTaskbarXamlRoot(HWND hSecondaryTaskbarWnd) {
    if (!g_taskbarSymbols) {
        return nullptr;
    }
    return XamlRootFromTaskBand(
        FindWindowEx(hSecondaryTaskbarWnd, nullptr, L"WorkerW", nullptr),
        CSecondaryTaskBand_ITaskListWndSite_vftable,
        CSecondaryTaskBand_GetTaskbarHost_Original);
}

////////////////////////////////////////////////////////////////////////////////
// The dock style (taskbar thread).

// Every property the mod sets, with the value it had before, so that it can
// be put back.
struct StyledProperty {
    winrt::weak_ref<DependencyObject> element;
    DependencyProperty property{nullptr};
    // DependencyProperty::UnsetValue() if it had no local value.
    winrt::Windows::Foundation::IInspectable original{nullptr};
};
// The globals below hold XAML objects. They're released on the taskbar's
// thread when the mod unloads (see ApplySettingsFromTaskbarThread), and never
// destroyed at process exit, when XAML is already gone (Windhawk wiki: "Global
// objects and process shutdown").
[[clang::no_destroy]] std::vector<StyledProperty> g_styledProperties;

// Keeps the dock's width automatic, because the taskbar sets the frame's width
// itself.
struct WidthWatch {
    winrt::weak_ref<FrameworkElement> element;
    int64_t token;
};
[[clang::no_destroy]] std::vector<WidthWatch> g_widthWatches;

void SetStyled(DependencyObject const& element,
               DependencyProperty const& property,
               winrt::Windows::Foundation::IInspectable const& value) {
    const bool known =
        std::any_of(g_styledProperties.begin(), g_styledProperties.end(),
                    [&](const StyledProperty& entry) {
                        return entry.property == property &&
                               entry.element.get() == element;
                    });
    if (!known) {
        g_styledProperties.push_back({winrt::make_weak(element), property,
                                      element.ReadLocalValue(property)});
    }
    element.SetValue(property, value);
}

void ResetDockBehavior();

void ClearStyles() {
    ResetDockBehavior();

    for (const auto& watch : g_widthWatches) {
        if (auto element = watch.element.get()) {
            Safely(L"Releasing the taskbar width watch", [&] {
                element.UnregisterPropertyChangedCallback(
                    FrameworkElement::WidthProperty(), watch.token);
            });
        }
    }
    g_widthWatches.clear();

    // In reverse, in case a property was recorded twice.
    for (auto it = g_styledProperties.rbegin(); it != g_styledProperties.rend();
         ++it) {
        auto element = it->element.get();
        if (!element) {
            continue;
        }
        Safely(L"Restoring a taskbar property", [&] {
            if (it->original == DependencyProperty::UnsetValue()) {
                element.ClearValue(it->property);
            } else {
                element.SetValue(it->property, it->original);
            }
        });
    }
    g_styledProperties.clear();
}

// Windows' theme settings (dark mode, transparency): a value there, or
// `missing` without it.
constexpr PCWSTR kPersonalizeKey =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

DWORD PersonalizeValue(PCWSTR name, DWORD missing) {
    DWORD value = missing;
    DWORD size = sizeof(value);
    return RegGetValue(HKEY_CURRENT_USER, kPersonalizeKey, name,
                       RRF_RT_REG_DWORD, nullptr, &value,
                       &size) == ERROR_SUCCESS
               ? value
               : missing;
}

bool IsLightTheme() {
    return PersonalizeValue(L"SystemUsesLightTheme", 0) != 0;
}

// The dock's tint, in the theme's color.
winrt::Windows::UI::Color DockTint() {
    return IsLightTheme() ? winrt::Windows::UI::Color{255, 255, 255, 255}
                          : winrt::Windows::UI::Color{255, 30, 30, 36};
}

// The dock's background (its shelf, and the tray's pill): the tint, as
// see-through as chosen; none without the background. (XAML's acrylic can't
// blur behind the taskbar: it drew its fallback color, and black once the
// taskbar had the focus.)
Media::Brush CreateDockBackground() {
    winrt::Windows::UI::Color tint = DockTint();
    tint.A = g_settings.dockBackground
                 ? (uint8_t)std::lround(255 * g_settings.backgroundOpacity)
                 : 0;
    return Media::SolidColorBrush(tint);
}

// Its thin edge: a faint white line (a stronger one on the light theme, like
// light caught by the glass); none without the background.
winrt::Windows::UI::Color DockEdgeColor() {
    if (!g_settings.dockBackground) {
        return {0, 255, 255, 255};
    }
    return IsLightTheme() ? winrt::Windows::UI::Color{0xB3, 255, 255, 255}
                          : winrt::Windows::UI::Color{0x21, 255, 255, 255};
}

Media::Brush CreateDockBorder() {
    return Media::SolidColorBrush(DockEdgeColor());
}

// Styles a Grid or StackPanel as a rounded pill, on the dock's background.
void StylePill(FrameworkElement const& element, Thickness margin) {
    const auto radius =
        CornerRadiusHelper::FromUniformRadius(g_settings.cornerRadius);
    const auto border = ThicknessHelper::FromUniformLength(1);

    SetStyled(element, Controls::Panel::BackgroundProperty(),
              CreateDockBackground());
    SetStyled(element, FrameworkElement::MarginProperty(),
              winrt::box_value(margin));

    if (element.try_as<Controls::Grid>()) {
        SetStyled(element, Controls::Grid::CornerRadiusProperty(),
                  winrt::box_value(radius));
        SetStyled(element, Controls::Grid::BorderThicknessProperty(),
                  winrt::box_value(border));
        SetStyled(element, Controls::Grid::BorderBrushProperty(),
                  CreateDockBorder());
    } else if (element.try_as<Controls::StackPanel>()) {
        SetStyled(element, Controls::StackPanel::CornerRadiusProperty(),
                  winrt::box_value(radius));
        SetStyled(element, Controls::StackPanel::BorderThicknessProperty(),
                  winrt::box_value(border));
        SetStyled(element, Controls::StackPanel::BorderBrushProperty(),
                  CreateDockBorder());
    }
}

// The dock's shelf: the rounded glass under its icons, on a canvas of the
// mod's own behind everything in the taskbar's XAML (see ApplyStyleUnscoped),
// moved and sized each frame as the icons grow (see CreateDockBackground).
struct DockShelf {
    Controls::Border border{nullptr};
    // Where it was last put, in its canvas's coordinates, and its corners.
    winrt::Windows::Foundation::Rect placed{};
    double radius = -1;
    // The line between the pinned apps and the others (dock.separator), on
    // the same canvas (none while the option is off), and where it was last
    // put.
    Shapes::Rectangle separator{nullptr};
    double separatorX = 0;
    double separatorTop = 0;
    double separatorHeight = 0;
};

DockShelf MakeDockShelf(Controls::Canvas const& host) {
    DockShelf shelf;
    shelf.border = Controls::Border();
    shelf.border.Background(CreateDockBackground());
    shelf.border.BorderBrush(CreateDockBorder());
    shelf.border.BorderThickness(ThicknessHelper::FromUniformLength(1));
    shelf.border.Width(0);
    shelf.border.Height(0);
    if (!g_settings.dockBackground) {
        shelf.border.Visibility(Visibility::Collapsed);
    }
    host.Children().Append(shelf.border);
    if (g_settings.dockSeparator) {
        shelf.separator = Shapes::Rectangle();
        shelf.separator.Fill(Media::SolidColorBrush(DockEdgeColor()));
        shelf.separator.Width(1);
        shelf.separator.Height(0);
        shelf.separator.IsHitTestVisible(false);
        shelf.separator.Visibility(Visibility::Collapsed);
        host.Children().Append(shelf.separator);
    }
    return shelf;
}

// Puts the shelf at `rect` (its canvas's coordinates).
void PlaceDockShelf(DockShelf& shelf,
                    winrt::Windows::Foundation::Rect rect,
                    double radius) {
    if (!shelf.border ||
        (std::fabs(rect.X - shelf.placed.X) < 0.05f &&
         std::fabs(rect.Y - shelf.placed.Y) < 0.05f &&
         std::fabs(rect.Width - shelf.placed.Width) < 0.05f &&
         std::fabs(rect.Height - shelf.placed.Height) < 0.05f &&
         radius == shelf.radius)) {
        return;
    }
    shelf.placed = rect;
    Controls::Canvas::SetLeft(shelf.border, rect.X);
    Controls::Canvas::SetTop(shelf.border, rect.Y);
    shelf.border.Width(std::max(0.0f, rect.Width));
    shelf.border.Height(std::max(0.0f, rect.Height));
    if (radius != shelf.radius) {
        shelf.radius = radius;
        shelf.border.CornerRadius(CornerRadiusHelper::FromUniformRadius(radius));
    }
}

// Puts the separator line at `x` (its middle, in its canvas's coordinates),
// `top` and `height` tall, or hides it.
void PlaceDockSeparator(DockShelf& shelf,
                        bool shown,
                        double x,
                        double top,
                        double height) {
    if (!shelf.separator) {
        return;
    }
    const Visibility wanted =
        shown ? Visibility::Visible : Visibility::Collapsed;
    if (shelf.separator.Visibility() != wanted) {
        shelf.separator.Visibility(wanted);
    }
    if (!shown || (std::fabs(x - shelf.separatorX) < 0.05 &&
                   std::fabs(top - shelf.separatorTop) < 0.05 &&
                   std::fabs(height - shelf.separatorHeight) < 0.05)) {
        return;
    }
    shelf.separatorX = x;
    shelf.separatorTop = top;
    shelf.separatorHeight = height;
    Controls::Canvas::SetLeft(shelf.separator, x - 0.5);
    Controls::Canvas::SetTop(shelf.separator, top);
    shelf.separator.Height(std::max(0.0, height));
}

// The taskbar's background, under the dock's shelf (see DockShelf): nothing
// of its own shows.
void StyleDockBackground(Shapes::Rectangle const& fill) {
    SetStyled(fill, UIElement::VisibilityProperty(),
              winrt::box_value(Visibility::Visible));
    SetStyled(fill, Shapes::Shape::FillProperty(),
              Media::SolidColorBrush(winrt::Windows::UI::Colors::Transparent()));
    SetStyled(fill, Shapes::Shape::StrokeThicknessProperty(),
              winrt::box_value(0.0));
}

// The tray's pill's height, when it's shown beside the dock.
constexpr double kDockTrayHeight = 40;
// The element the dock's shelf is drawn on (see ApplyStyleUnscoped).
constexpr WCHAR kDockShelfHostName[] = L"WindhawkMacIslandDockShelf";

// Gives an element a height at the bottom of the taskbar.
void SetDockGeometry(FrameworkElement const& element,
                     double height,
                     double rightMargin) {
    SetStyled(element, FrameworkElement::HeightProperty(),
              winrt::box_value(height));
    SetStyled(element, FrameworkElement::VerticalAlignmentProperty(),
              winrt::box_value(VerticalAlignment::Bottom));
    SetStyled(element, FrameworkElement::MarginProperty(),
              winrt::box_value(ThicknessHelper::FromLengths(
                  0, 0, rightMargin, g_settings.bottomGap)));
}

void WatchFrameWidth(FrameworkElement const& frame) {
    const bool watched =
        std::any_of(g_widthWatches.begin(), g_widthWatches.end(),
                    [&](const WidthWatch& watch) {
                        return watch.element.get() == frame;
                    });
    if (watched) {
        return;
    }
    const int64_t token = frame.RegisterPropertyChangedCallback(
        FrameworkElement::WidthProperty(),
        [](DependencyObject const& sender, DependencyProperty const&) {
            if (g_unloading) {
                return;
            }
            Safely(L"Keeping the frame's width", [&] {
                auto element = sender.as<FrameworkElement>();
                if (!std::isnan(element.Width())) {
                    element.Width(std::numeric_limits<double>::quiet_NaN());
                }
            });
        });
    g_widthWatches.push_back({winrt::make_weak(frame), token});
}

////////////////////////////////////////////////////////////////////////////////
// Dock behavior: magnification, bouncing and dots (taskbar thread).

