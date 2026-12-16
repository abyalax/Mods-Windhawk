#pragma once
// The last lines the island's process logged (with their time), kept for
// the settings' Logs page whether Windhawk's logging is on or not (see
// IslandLog). Only there (g_keepLog, set in WhTool_ModInit): explorer's
// lines go to Windhawk's log alone.
constexpr size_t kKeptLogLines = 300;
SRWLOCK g_keptLogLock = SRWLOCK_INIT;
std::wstring g_keptLog[kKeptLogLines];
size_t g_keptLogNext = 0;
size_t g_keptLogCount = 0;
bool g_keepLog = false;

void KeptLog(int line, PCSTR function, PCWSTR format, ...) {
    WCHAR text[1024];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(text, ARRAYSIZE(text), _TRUNCATE, format, args);
    va_end(args);
    SYSTEMTIME now;
    GetLocalTime(&now);
    WCHAR head[160];
    swprintf_s(head, L"%02u:%02u:%02u.%03u [%d:%S]: ", now.wHour, now.wMinute,
               now.wSecond, now.wMilliseconds, line, function);
    AcquireSRWLockExclusive(&g_keptLogLock);
    g_keptLog[g_keptLogNext] = std::wstring(head) + text;
    g_keptLogNext = (g_keptLogNext + 1) % kKeptLogLines;
    g_keptLogCount = std::min(g_keptLogCount + 1, kKeptLogLines);
    ReleaseSRWLockExclusive(&g_keptLogLock);
}

// The lines kept, oldest first.
std::wstring KeptLogText() {
    std::wstring text;
    AcquireSRWLockShared(&g_keptLogLock);
    for (size_t i = 0; i < g_keptLogCount; i++) {
        text += g_keptLog[(g_keptLogNext + kKeptLogLines - g_keptLogCount + i) %
                          kKeptLogLines] +
                L"\r\n";
    }
    ReleaseSRWLockShared(&g_keptLogLock);
    return text;
}

// UTF-8 bytes as text (empty when there are none, or none can be read).
std::wstring DecodeUtf8(const char* data, size_t size) {
    std::wstring text;
    const int length =
        MultiByteToWideChar(CP_UTF8, 0, data, (int)size, nullptr, 0);
    if (length > 0) {
        text.resize(length);
        MultiByteToWideChar(CP_UTF8, 0, data, (int)size, text.data(), length);
    }
    return text;
}

std::wstring DecodeUtf8(std::string_view bytes) {
    return DecodeUtf8(bytes.data(), bytes.size());
}

// Text as UTF-8 bytes (empty when it has none).
std::string EncodeUtf8(std::wstring_view text) {
    std::string bytes;
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(),
                                           (int)text.size(), nullptr, 0,
                                           nullptr, nullptr);
    if (length > 0) {
        bytes.resize(length);
        WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(),
                            bytes.data(), length, nullptr, nullptr);
    }
    return bytes;
}

// A line to Windhawk's log (Wh_Log), and in the island's process kept for
// its Logs page too (see KeptLog).
#define IslandLog(message, ...)                                        \
    do {                                                               \
        Wh_Log(message, ##__VA_ARGS__);                                \
        if (g_keepLog) {                                               \
            KeptLog(__LINE__, __FUNCTION__, message, ##__VA_ARGS__);   \
        }                                                              \
    } while (0)

// Waits for a thread to end, closes its handle and clears it (nothing when
// it was not started).
void JoinThread(HANDLE& thread) {
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
        thread = nullptr;
    }
}

// Closes the handles that are open, and clears them.
void CloseHandles(std::initializer_list<HANDLE*> handles) {
    for (HANDLE* handle : handles) {
        if (*handle) {
            CloseHandle(*handle);
            *handle = nullptr;
        }
    }
}

// A thread started (in `*thread`, its id in `*id`, 0 when it couldn't
// start) and waited for until it sets the event it's given, once its
// message queue is made; nothing when the event can't be made.
void StartReadyThread(LPTHREAD_START_ROUTINE proc, HANDLE* thread, DWORD* id) {
    HANDLE started = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!started) {
        return;
    }
    *thread = CreateThread(nullptr, 0, proc, started, 0, id);
    if (*thread) {
        WaitForSingleObject(started, INFINITE);
    } else {
        *id = 0;
    }
    CloseHandle(started);
}

using namespace winrt::Windows::UI::Xaml;

enum class AttentionMode { Icon, Dock, None };

struct {
    // What the taskbar is: the mod's dock, or the Windows taskbar (all of it,
    // or only its apps).
    enum class TaskbarMode {
        Dock,
        Windows,
        WindowsApps,
        WindowsTransparent,
    } taskbarMode;
    bool autoHide;
    double cornerRadius;
    double dockIconSize;
    double dockIconGap;
    double bottomGap;
    bool dockBackground;
    double backgroundOpacity;
    int showDuration;
    int hideDuration;
    int showDelay;
    int hideDelay;
    // When the taskbar hides (hiding.hideWhen): 0 with the mouse away (as
    // Windows does), 1 only while an app's window is maximized on its
    // monitor, 2 while one is over it (see TaskbarWayWatched).
    int hideWhen;
    // The strip over the bottom edge that brings the taskbar up, in DIPs, on
    // every monitor; 0 automatic (see EdgeStripPixels).
    int revealHeight;
    bool fullscreenGuard;
    bool hideTray;
    // The Windows taskbar unchanged, but without its tray (the island's).
    bool windowsHideTray;
    bool showIsland;
    bool islandBar;
    // The pill keeping its room at its edge (windows maximize beside it).
    bool islandReserve;
    // What the island shows.
    bool islandTray;
    bool islandTrayOpen;
    // How the tray icons that aren't pinned show from the arrow: 0 opening
    // sideways in the pill, 1 a grid of icons under it (like Windows'), 2 a
    // list with their names (see TrayListPanel).
    int islandTrayStyle;
    // Files dragged out of the folders panel: 0 asked, 1 copied, 2 moved.
    int islandFolderDrag;
    bool islandNetwork;
    bool islandVolume;
    bool islandBattery;
    bool islandBell;
    bool islandMedia;
    bool islandMediaButtons;
    bool islandBanner;
    bool islandBannerMinimized;
    bool islandHideWindowsBanners;
    // Pictures of notifications that are on the web (like WhatsApp's contact
    // photos) are downloaded: off unless chosen, since it goes online.
    bool islandWebPictures;
    // A click on the Snipping Tool's notifications shows the newest
    // screenshot in Explorer instead of opening the Snipping Tool.
    bool islandScreenshotFolder;
    // The wheel on what's playing on the pill changes the song (not the
    // volume).
    bool islandMediaWheel;
    // A title too long for the pill keeps scrolling while it plays.
    bool islandMediaMarquee;
    // The island's clock: seconds (-1 like the Windows clock), the day of the
    // week, the day and month, the year.
    int clockSeconds;
    bool clockWeekday;
    bool clockDate;
    bool clockYear;
    // Moving the pill by dragging it, and standing it upright on the sides.
    bool islandFreeDrag;
    // Minimized to its line while the mouse is away (at the edges).
    bool islandAutoHide;
    // An island on each monitor (the chosen one's is the main one).
    bool islandAllMonitors;
    // The volume's and the battery's percentage beside their icons.
    bool islandVolumePercent;
    bool islandBatteryPercent;
    // The screen's brightness on the pill.
    bool islandBrightness;
    // How much a wheel notch changes the brightness (an index of
    // kBrightnessSteps).
    int islandBrightnessStep;
    // A bubble with what was copied (see Island::OnClipboardChanged).
    bool islandClipboard;
    // The keyboard's input method on the pill (see
    // Island::UpdateInputMethodWatch), the apps using the microphone, the
    // camera or the location (see PrivacyThreadProc), and for USB drives an
    // icon to open or eject them and a notification when one is plugged in
    // (see Island::OnDeviceChange).
    bool islandInputMethod;
    bool islandPrivacy;
    bool islandUsbDrives;
    bool islandUsbNotify;
    // The virtual desktops on the pill (see DesktopsThreadProc), and the
    // control center's buttons put on it (a bit each, see kPillActions).
    bool islandDesktops;
    unsigned pillActions;
    // What komorebi's start, stop and reload buttons take along (see
    // KomorebiCommands).
    bool komorebiWhkd;
    bool komorebiMasir;
    // The island's background taking the color of the app in front (see
    // WindowColor).
    bool islandWindowColor;
    // Windows' Win+N and Win+A opening the island's notifications and
    // control center instead (see ShortcutKeyProc).
    bool islandWinN;
    bool islandWinA;
    // Win+J minimizes the islands to their line and brings them back.
    bool islandMinimizeKey;
    // A bubble when Caps Lock is turned on or off (the main island's).
    bool islandCapsLock;
    // Items added in 2.1 (#6157, #6156): the network's speed, other cities'
    // times (Windows' additional clocks), the time until the next event and
    // the Recycle Bin.
    bool islandNetSpeed;
    bool islandWorldClocks;
    bool islandCountdown;
    bool islandCountdownEvents;
    bool islandCountdownAlarms;
    bool islandCountdownTimer;
    bool islandCountdownPomodoro;
    bool islandDownloadFill;
    bool islandChargeFill;
    // The fill's colors, for downloads and other apps, file copies and the
    // battery charging: 0 green, 1 blue, 2 Windows' accent, 3 the user's own
    // (its own 0xRRGGBB).
    int islandFillColor;
    int islandFillOwnColor;
    int islandFillCopyColor;
    int islandFillCopyOwnColor;
    int islandFillChargeColor;
    int islandFillChargeOwnColor;
    // How the fill moves: 0 simple, 1 a liquid wave, 2 a glow with
    // particles (see Island::DrawFill).
    int islandFillStyle;
    // Song lyrics (from lrclib.net, see LyricsThreadProc): on, their size on
    // the pill (0 small, 1 medium, 2 large), their color (0 the text's, 1
    // Windows' accent, 2 their own, 0xRRGGBB); the line sung in the song
    // title's place (see Island::LyricsInTitle).
    bool islandLyrics;
    int islandLyricsSize;
    int islandLyricsColor;
    int islandLyricsOwnColor;
    bool islandLyricsInTitle;
    // The longest a line gets on the pill (see kLyricsMaxWidths).
    int islandLyricsWidth;
    // The Recycle Bin on the pill, from how much in it (see
    // kRecycleMinMegabytes: 0 always).
    bool islandRecycleBin;
    int islandRecycleMinSize;
    // Short notices from the pill: the charger plugged in, low battery, a
    // Bluetooth audio device connected, "Do not disturb" on or off (#6158).
    bool islandStatusNotices;
    // The apps with notifications folded into an arrow on the pill, like the
    // tray: out a moment when one comes, and under the mouse (#6129, #6204).
    bool islandFoldApps;
    // A timer, a stopwatch and Pomodoro on the pill (see TimerPanel).
    bool islandTimer;
    // Bars moving with the sound while something plays (see
    // Island::StepVisualizer), and their color (0 the icons', 1 Windows'
    // accent, 2 a rainbow, 3 their own, 0xRRGGBB).
    bool islandVisualizer;
    int islandVisualizerColor;
    int islandVisualizerOwnColor;
    // Its bars sway smoothly like the iPhone's; off, they jump with the beat.
    bool islandVisualizerSmooth;
    // Once per version, a notice from the pill opens What's new (see
    // Island::StartWhatsNewNotice).
    bool islandWhatsNewNotice;
    // Folders and places, and the wallpapers, on the pill (and how a
    // wallpaper comes in, a WallpaperTransition).
    bool islandFolders;
    bool islandWallpaper;
    int wallpaperTransition;
    // Windows' blur behind the bar and the Fixed style's strip (see
    // Island::UpdateGlass).
    bool islandFrosted;
    // The island and its panels as glass (see GlassLayer).
    bool islandLiquidGlass;
    bool islandTips;
    // The soft gray shape behind the pill's item under the mouse.
    bool islandHoverHighlight;
    // The arrow at the pill's end that minimizes it to its line.
    bool islandMinimizeButton;
    // The bar's items at the screen's corners, the clock in the middle.
    bool islandBarCorners;
    // The bar's edge: 0 the top, 1 the left, 2 the right (upright there,
    // see Island::m_vertical); its corners facing the screen rounded (an
    // index of kBarInnerCornerRadii, 0 none).
    int islandBarSide;
    int islandBarInnerCorners;
    // Where the bar's items go (#6922): 0 as they always did (around
    // the clock in the middle, otherwise at the right end), 1 the
    // left end, 2 the middle, 3 the right end (top to bottom on a
    // side). Not with the items at the screen's corners.
    int islandBarAlign;
    // The What's playing panel's look (#7042): 0 as it always was, 1
    // Pixel (Android), 2 One UI (Samsung), 3 Windows 11, 4 only the
    // cover with the buttons over it (see MediaPlayerLayout).
    int islandMediaStyle;
    // The battery's charge as a ring along the island's edge (#6071): 0
    // off, 1 on the notch with the battery (or the pill), 2 on every
    // notch. Not on the bar.
    int islandBatteryRing;
    // The charging battery glyph's color (#6816): 0 green, 1 like the
    // other icons, 2 Windows' accent, 3 the user's own (its own
    // 0xRRGGBB).
    int islandBatteryChargeColor;
    int islandBatteryChargeOwnColor;
    // The banner's size, width and corners (indexes of kBannerSizes,
    // kBannerWidths and kBannerCornerShares), and where it shows: 0 out of
    // the pill (where the bell is), 1-9 a point of the screen (its top left
    // to its bottom right, see Island::BannerPlaced).
    int islandBannerSize;
    int islandBannerWidth;
    int islandBannerCorners;
    int islandBannerPlace;
    // How long a banner stays (kBannerTimes' index, #7302; see
    // BannerShownMs).
    int islandBannerTime;
    // How many files the shelf keeps (an index of kShelfLimits).
    int islandShelfLimit;
    // The glass translucent: a lighter tint and livelier colors.
    bool islandGlassTranslucent;
    // The date's order on the clock: 0 the Windows regional format's, 1 the
    // day first, 2 the month first, 3 the year first; and the month as a
    // number ("9/10").
    int clockDateOrder;
    bool clockMonthNumber;
    // The weekday written in full ("Saturday", not "Sat", #7562).
    bool clockWeekdayFull;
    // The time's format: 0 the Windows regional format's, 1 24 hours, 2 12
    // hours with AM and PM (see FormatClockTime).
    int clockFormat;
    // 0 Windows' measurement system, 1 Celsius, 2 Fahrenheit.
    int weatherUnit;
    // The weather's sky: 0 emoji, 1 the icon pack's pictures, 2 Meteocons
    // (in color), 3 Weather Icons (see WeatherSky).
    int islandWeatherIcons;
    // The icon pack (see IconPackId), and its pictures' and emojis' colors
    // (pictures of one's own, see g_iconFiles, too): 0 only their shapes, in
    // the icons' colors (like the font's), 1 their own colors.
    int islandIconPack;
    int islandIconColors;
    // How long the mouse is away before the island hides as its line, in
    // tenths of a second (see islandAutoHide).
    int islandAutoHideDelay;
    // When it hides (islandAutoHide, the Island style): 0 with the mouse
    // away, 1 only while a window is maximized on its monitor, 2 only while
    // a window is over it (see Island::WindowInTheWay).
    int islandHideWhen;
    // Hidden by the auto-hide (the Island and Fixed styles), or the Bar
    // hidden by Win+J: a small pill with the time instead of the line (see
    // Island::HiddenClockWanted).
    bool islandHideClock;
    // The minimized line fading away after a while (OLED screens): an index
    // of kLineFadeSeconds (0 never).
    int islandLineFade;
    // What opens the minimized line (and the hidden Bar's clock): the
    // mouse reaching it (0), or a click on it (1: it only grows under
    // the mouse).
    int islandLineClick;
    // The Fixed style as notches against the top edge (0: the pill as it
    // is; 1 in the middle, 2 at the screen's corners, or 3), how round
    // their curves are (in percent of the usual), and whether each one hides
    // on its own (otherwise they all do together).
    int islandNotches;
    // The Island style's own (0 by default), the same way, without keeping
    // a strip (see NotchCountWanted).
    int islandPillNotches;
    // The Bar style without its background: only the items (see
    // Island::Render), the frosted glass only lightly tinted.
    bool islandBarClear;
    // The AI agents' usage limits on the pill (see AiUsagePanel), and which
    // agents.
    bool islandAiUsage;
    bool islandAiClaude;
    bool islandAiCodex;
    bool islandAiCustom;
    // What the pill shows of Claude Code's and Codex's limits (see
    // AiPillLimit): which (kAiPillTighter, kAiPillSession, kAiPillWeek or
    // kAiPillBoth) and, of each, the use and the time left (0), the use
    // (kAiPillUseOnly) or the time left (kAiPillTimeOnly).
    int islandAiPillLimit;
    int islandAiPillShows;
    // The app in focus with its window's title too (see
    // Island::FocusedText).
    bool islandFocusedTitle;
    // The weather's details in its panel as small cards, like a phone's
    // (#6129, see WeatherPanel::Draw), instead of two lines.
    bool islandWeatherCards;
    // The calendar with today big at its left, with alarm, timer and
    // agendas buttons and the day's events beside it (#6165, see
    // CalendarPanel::DrawBigDay).
    bool islandCalendarBigDay;
    // The user's own commands (#6165 #6161): shortcuts to a program, a
    // file, a folder, a link or a command line, run from their panel, or
    // from the pill for the ones chosen as buttons (see CommandsPanel).
    bool islandCommands;
    // The island's Do not disturb silences calls, alarms and reminders
    // too (they still show on the pill; see Island::OnToastsChanged).
    bool islandDndSilent;
    // A browser's download standing still for 30 s shows as paused (see
    // Island::UpdateFill): browsers never tell a pause or a failure.
    bool islandDownloadStalled;
    // Files show Windows' thumbnails (pictures, videos, documents) in the
    // folders panel and on the shelf, made on a thread (see ThumbnailThreadProc).
    bool islandFolderThumbnails;
    // The shelf: files dropped on the pill kept there (their paths) to be
    // dragged out later into another app (see ShelfPanel).
    bool islandShelf;
    // The dragon's eyes on the pill: they follow the mouse, blink and glance
    // around on their own (see Island::StepEyes), in the colors of an index of
    // kEyeThemes and the shape of an index of kEyeShapes.
    bool islandEyes;
    int islandEyeTheme;
    int islandEyeShape;
    // A duplicate of the dragon's eyes, wrapped in Toothless' head (see
    // Island::StepToothlessEyes): always in kEyeShapes[0]'s shape, Toothless'
    // own, and in the colors of an index of kEyeThemes (islandToothlessEyeTheme,
    // the same for the duplicate of Faísca).
    bool islandToothlessEyes;
    // A duplicate of Faísca (see PetAnim m_petToothless), drawn wrapped in
    // Toothless' head instead of her own look.
    bool islandToothlessPet;
    int islandToothlessEyeTheme;
    // The color of the skin of both Toothless heads (an index of
    // ToothlessBody: black, white, or only the lines).
    int islandToothlessBody;
    // Toothless' pet (a duplicate of Faísca with separate settings): its name
    // (empty: "Toothless", see PetName), its color (see kPetColorPresets;
    // islandToothlessPetOwnColor 0xRRGGBB), how often it does something by
    // itself (0 calm, 1 normal, 2 lively) and from what use (percent) the PC
    // works it hard (see PetBusy).
    std::wstring islandToothlessPetName;
    // Its sounds (see PetPlaySound): the volume (percent) and what each event
    // does (see DecodePetSoundList).
    int islandToothlessPetSoundVolume;
    std::wstring islandToothlessPetSoundList;
    int islandToothlessPetColor;
    int islandToothlessPetOwnColor;
    int islandToothlessPetPersonality;
    int islandToothlessPetBusyLimit;
    // Its size on the pill and the line (percent, see kPetSizeMin).
    int islandToothlessPetSize;
    // The room beside it on its small pill (percent, see kPetRoomMin).
    int islandToothlessPetRoom;
    // Its place on the hidden island's line, away from the screen's edge
    // (pixels at 100%, see kPetLineShiftMin).
    int islandToothlessPetLineShift;
    // How fast it asks with its care on (0 calm, 1 normal, 2 attentive;
    // see kPetCareHours).
    int islandToothlessPetCarePace;
    // Toothless' pet's color changes with its mood (see DrawPetFaisca).
    bool islandToothlessPetMoodColor;
    // Toothless' pet's eyes follow the mouse (see Island::StepPets).
    bool islandToothlessPetFollow;
    // Toothless' pet dances while music plays (see PetNextMove).
    bool islandToothlessPetDance;
    // Toothless' pet reacts to what the PC is doing: its use (see PetBusy),
    // the battery and Pomodoro's focus (see Island::PetMoodNow).
    bool islandToothlessPetReacts;
    // Toothless' pet's glow, rings and hops may go past the pill (see
    // Island::DrawPillPet).
    bool islandToothlessPetLeak;
    // Toothless' pet's care: energy, food, water and love go down slowly while
    // the PC is used, and it's looked after in its panel (see PetCareState).
    bool islandToothlessPetCare;
    // Toothless' pet's games in its panel (see PetGames).
    bool islandToothlessPetGames;
    // Toothless' pet makes sounds (see PetPlaySound).
    bool islandToothlessPetSounds;
    // The pill glows with Toothless' pet: its color in its background around
    // it, and color waves through it as it moves or reacts (see DrawPetWash).
    bool islandToothlessPetGlow;
    // Toothless' pet reacts to everything the PC does (see PetReactionOn);
    // off, to the ones whose own switch is on (shown then).
    bool islandToothlessPetReactAll;
    // Toothless' pet's own reactions (with islandToothlessPetReactAll off):
    // a new notification, files copied or moved, a download done, a
    // screenshot, the volume, a USB device, the charger, Wi-Fi lost and back,
    // the song, a Pomodoro ended, a reminder.
    bool islandToothlessPetReactNotify;
    bool islandToothlessPetReactFiles;
    bool islandToothlessPetReactDownload;
    bool islandToothlessPetReactScreenshot;
    bool islandToothlessPetReactVolume;
    bool islandToothlessPetReactUsb;
    bool islandToothlessPetReactCharger;
    bool islandToothlessPetReactWifiDown;
    bool islandToothlessPetReactWifiUp;
    bool islandToothlessPetReactSong;
    bool islandToothlessPetReactPomodoro;
    bool islandToothlessPetReactReminder;
    // With its care and its games on, Toothless' pet bored asks to play on
    // the pill now and then: a little hop and a pleading look (see
    // Island::StepPets, kPetPleadGap).
    bool islandToothlessPetAskPlay;
    // On the pill, Toothless' pet is only the dragon's eyes (as in
    // islandEyes) until the mouse is over it: then it is Toothless' head,
    // with all its emotions and its reactions (see Island::DrawPillToothlessPet).
    // A click opens its panel (care, games) either way. Off: the head all
    // the time.
    bool islandToothlessPetEyes;
    // While a timer, Pomodoro or the stopwatch runs, the minimized line is a
    // small pill with the ring and the time of the one ending first (with
    // islandHideClock, the time beside the clock; see TimerLineWanted).
    bool islandTimerLine;
    // The external monitors' brightness is read and set over DDC/CI (their
    // sliders in the control center and on the pill). Some docks and MST hubs
    // make a monitor flicker, or reset, at every call: off, nothing goes over
    // the cable (the built-in screen keeps WMI, and a screen with HDR on its
    // SDR content brightness). Shared by all the islands (see
    // g_externalBrightness).
    bool islandExternalBrightness;
    // The Liquid Glass with the light and shadow of macOS 27: a sheen, a
    // beveled edge, light along its bottom, a soft shadow around it, and the
    // panels' cards as glass too (see GlassLayer and GlassFill).
    bool islandGlassLight;
    // Only an icon for the lyrics on the pill while the song has them
    // (#6684), instead of the line sung now; a click opens their panel.
    bool islandLyricsIcon;
    // With the line on, the minimize arrow pins this island open until it's
    // clicked again (#6725; see Island::m_pinned).
    bool islandArrowPins;
    // The edge zone that brings the pill back at least as long as the pill
    // (#6525; see Island::ActivationLength).
    bool islandZoneAsPill;
    // What's playing's note stays on the pill with nothing playing (#6905).
    bool islandMediaAlways;
    // Of the media buttons on the pill, only play and pause (#6907).
    bool islandMediaPlayOnly;
    // The Bar with the clock in the middle: the items before the clock in the
    // order stay on its one side and the others on its other side, at the
    // screen's corners, whatever comes and goes (#6639).
    bool islandBarFixedSides;
    // The power button's actions, each on or off (#6609; see PowerActionOn).
    bool islandPowerSleep;
    // (See islandPowerSleep; only when Windows allows it.)
    bool islandPowerHibernate;
    // (See islandPowerSleep.)
    bool islandPowerRestart;
    // (See islandPowerSleep.)
    bool islandPowerShutDown;
    // (See islandPowerSleep.)
    bool islandPowerLock;
    // (See islandPowerSleep.)
    bool islandPowerSignOut;
    // Restarting, shutting down and signing out ask first (see PowerAsks).
    bool islandPowerConfirm;
    // A shortcut (recorded, none until then) that makes the pill let clicks
    // through to what's under it while it stays shown (#6718; see
    // Island::SetClickThrough).
    bool islandClickThroughKey;
    // A shortcut (recorded, none until then) that opens the apps launcher
    // (#7756; see g_launcherShortcut), its icon on the pill or not.
    bool islandLauncherKey;
    // The island stays shown over borderless full-screen apps (#6740; exclusive
    // full screen draws over every window, see IsExclusiveFullscreen).
    bool islandOverFullscreen;
    // The calendar's events area under the month: the day's events, holidays
    // and the upcoming ones, and adding events (#6609). Off, only the clock and
    // the month; reminders and the countdown still use the events.
    bool islandCalendarEvents;
    // A panel opens when the mouse rests on its item a moment, and closes a
    // moment after the mouse leaves it and the pill (#6654). Only items whose
    // click just opens a panel (see Island::HoverPanel): never a button that
    // does something (a timer's start, media, a pinned command).
    bool islandHoverOpen;
    // A notch with nothing in it isn't shown (#6651): it comes back when an
    // item, a notice or a panel comes to it, and while items are dragged
    // between the notches in the settings. See Island::NotchGoneWanted.
    bool islandNotchHideEmpty;
    // A notification's long text stays on one line and scrolls under the mouse,
    // instead of opening on up to three lines (#6200; see BannerTextScrolls).
    bool islandBannerMarquee;
    // The banner keeps its own size (islandBannerSize) whatever the island's
    // (islandSize): only the screen's scaling and its own (#7759; see
    // Island::BannerSizeFactor).
    bool islandBannerApart;
    // The see-through bar only on the desktop: its usual look while an app's
    // window is maximized on its monitor (#7005; see CheckBarClearWindow).
    bool islandBarClearDesktop;
    // The small pill with the time against the screen's edge, as thin as its
    // text (#6997; see HiddenClockRect).
    bool islandHideClockEdge;
    // Ctrl + drag on the island moves an item to another place on it, or into
    // another notch; with Ctrl held on the pill, its items jiggle (see
    // GroupDrag, Island::CheckOrderKeys).
    bool islandOrderDrag;
    // The apps launcher on the pill: its panel lists the Start menu's apps,
    // to search, open and keep as favorites (see LauncherPanel).
    bool islandLauncher;
    // Only the song's cover on the pill, without its title (#7038, see
    // Island::Layout and m_mediaTextRoom); under the cover and title option.
    bool islandMediaCoverOnly;
    // The Pixel style's times under its timeline shown all the time, not
    // only under the mouse (see MediaTimesShown).
    bool islandMediaTimesAlways;
    // The What's playing panel's timeline: the song's whole length at its
    // right instead of the time left (see MediaRightTime).
    bool islandMediaTotalTime;
    // One switch for each kind of status notice, under the one for all of them
    // (islandStatusNotices): the charger plugged in (#7091).
    bool islandNoticeCharger;
    // The battery going under 20% and 10% (a status notice, #7091).
    bool islandNoticeLowBattery;
    // A Bluetooth audio device connecting (a status notice, #7091).
    bool islandNoticeBluetooth;
    // A Bluetooth headset's battery going under 20% and 10% (a status
    // notice, #7302; see Island::CheckBluetoothBatteries).
    bool islandNoticeBluetoothLow;
    // A control center button's right click on the pill opening its page in
    // Windows' Settings, not the settings bubble (#7563; see PillActionPage).
    bool islandActionPages;
    // "Do not disturb" turned on or off (a status notice, #7091).
    bool islandNoticeDnd;
    // A virtual desktop switched to, as a short status notice with its number
    // and name (#7014; see Island::NoteDesktopSwitch).
    bool islandNoticeDesktop;
    // A click on the bell opens Windows' own notification center, not the
    // island's list (#7089; see Island::OpenWindowsNotifications).
    bool islandBellWindows;
    // The additional clocks aren't on the pill: the clock lists them under
    // the mouse (#7089; see Island::ItemTip).
    bool islandWorldClocksInClock;
    // VLC 3 shown from its window's title while it makes sound (#6164): it
    // tells no media controls what it plays (see AddVlcMedia,
    // Island::PollVlcTitle); under the What's playing option.
    bool islandVlcTitle;
    // What's playing on the minimized line (#7045): a thin pill with the
    // song's cover and the visualizer's bars instead of the line, while
    // something plays (see Island::MusicLineWanted).
    bool islandMusicLine;
    // The graphics card's use and temperature on the pill, with the usage
    // items (a click opens the GPU tab of their panel).
    bool usageGpu;
    // The graphics card's temperature on the pill, in the weather's unit,
    // when its driver gives it.
    bool usageGpuTemp;
    // A short notice with the cover, title and artist when the song the pill
    // follows changes (#6822; see Island::NoteSongChange).
    bool islandSongNotice;
    // The wheel on what's playing the other way round: up is the next song
    // (#6822).
    bool islandMediaWheelReverse;
    // A banner closes on a click outside it and the island; calls, alarms
    // and reminders stay (#6822; see Island::CheckBannerClick).
    bool islandBannerClickOutside;
    // The Bar style hides as its line too, with islandAutoHide (see
    // Island::BarHidesToLine, CheckBarAutoHide).
    bool islandBarAutoHide;
    // GlazeWM's workspaces without windows left out of its dots (#7116).
    bool islandGlazeHideEmpty;
    // Faísca, the island's pet (see PetAnim): an item of the pill, and on
    // the minimized line too (#7045, see Island::PetWanted).
    bool islandPet;
    bool islandPetLine;
    // Her name (empty: "Faísca", see PetName), her color (see
    // kPetColorPresets; islandPetOwnColor 0xRRGGBB), how often she does
    // something by herself (0 calm, 1 normal, 2 lively) and from what use
    // (percent) the PC works her hard (see PetBusy).
    std::wstring islandPetName;
    // Her sounds (see PetPlaySound): the volume (percent) and what each
    // event does (see DecodePetSoundList).
    int islandPetSoundVolume;
    std::wstring islandPetSoundList;
    int islandPetColor;
    int islandPetOwnColor;
    int islandPetPersonality;
    int islandPetBusyLimit;
    // Her size on the pill and the line (percent, see kPetSizeMin).
    int islandPetSize;
    // The room beside her on her small pill (percent, see kPetRoomMin).
    int islandPetRoom;
    // Her place on the hidden island's line, away from the screen's edge
    // (pixels at 100%, see kPetLineShiftMin).
    int islandPetLineShift;
    // How fast she asks with her care on (0 calm, 1 normal, 2 attentive;
    // see kPetCareHours).
    int islandPetCarePace;
    // Live activities, like the iPhone's (#7134): the system alerts (charger,
    // battery, Bluetooth, Do not disturb, desktop) in a wide compact layout
    // (see Island::ActivityLayout).
    bool islandLiveActivities;
    // Under live activities: the apps' notifications in the same compact layout
    // (a round picture, the title and one line; see Island::ActivityLayout).
    bool islandActivityNotices;
    // Under live activities: the mouse resting on a live item (music, a timer,
    // a download or copy) grows the pill into its card (see
    // Island::ShowActivityCard).
    bool islandActivityCards;
    // Faísca's color changes with her mood (see DrawPetFaisca).
    bool islandPetMoodColor;
    // Faísca's eyes follow the mouse (see Island::StepPets).
    bool islandPetFollow;
    // Faísca dances while music plays (see PetNextMove).
    bool islandPetDance;
    // Faísca reacts to what the PC is doing: its use (see PetBusy), the
    // battery and Pomodoro's focus (see Island::PetMoodNow).
    bool islandPetReacts;
    // Faísca's glow, rings and hops may go past the pill (see
    // Island::DrawPillPet).
    bool islandPetLeak;
    // Faísca's care: energy, food, water and love go down slowly while the
    // PC is used, and she's looked after in her panel (see PetCareState).
    bool islandPetCare;
    // Faísca's games in her panel (see PetGames).
    bool islandPetGames;
    // Faísca makes sounds (see PetPlaySound).
    bool islandPetSounds;
    // The pill glows with Faísca: her color in its background around her, and
    // color waves through it as she moves or reacts (see DrawPetWash).
    bool islandPetGlow;
    // Faísca reacts to everything the PC does (see PetReactionOn); off, to
    // the ones whose own switch is on (shown then).
    bool islandPetReactAll;
    // Faísca's own reactions (with islandPetReactAll off): a new
    // notification, files copied or moved, a download done, a screenshot, the
    // volume, a USB device, the charger, Wi-Fi lost and back, the song, a
    // Pomodoro ended, a reminder.
    bool islandPetReactNotify;
    bool islandPetReactFiles;
    bool islandPetReactDownload;
    bool islandPetReactScreenshot;
    bool islandPetReactVolume;
    bool islandPetReactUsb;
    bool islandPetReactCharger;
    bool islandPetReactWifiDown;
    bool islandPetReactWifiUp;
    bool islandPetReactSong;
    bool islandPetReactPomodoro;
    bool islandPetReactReminder;
    // A bubble when Num Lock is turned on or off (the main island's, like
    // Caps Lock's: #7178; see Island::ShowLockKey).
    bool islandNumLock;
    // The processor's temperature on the pill, in the weather's unit, only
    // when Windows itself reports one (a thermal zone's counter; many PCs
    // have none, see Island::OnUsage).
    bool usageCpuTemp;
    // What's playing's panel shows the volume sliders, the Windows mixer link
    // and the per-app Mixer under the player (see MediaPanel::LayoutMixer).
    bool islandMediaPanelVolume;
    // What's playing's panel shows the two switches for the pill's buttons and
    // its cover and title at its end (they stay in the settings; see
    // MediaPanel::LayoutMixer).
    bool islandMediaPanelPillSwitches;
    // A timer or Pomodoro going fills the pill with color, like a download
    // (see Island::UpdateTimerFill).
    bool islandTimerFill;
    // With the timer's fill on: no numbers, only the icon on the pill and the
    // fill on the minimized line (see TimerNumbersHidden).
    bool islandTimerFillOnly;
    // Tasks can be given a day (#7195): a date row in the task's editor, the
    // day under the task, red when it passed, the dated ones first by day (see
    // TasksPanel). The calendar shows them with islandCalendarTasks.
    bool islandTaskDates;
    // Tasks with a day show in the calendar (#7195): a small dash on their day
    // in the month, and in that day's list, where they can be ticked (see
    // CalendarPanel::DayTasks).
    bool islandCalendarTasks;
    // A notification's one-time code (4 to 8 digits next to a word like code,
    // PIN or OTP, see FindOneTimeCode) gets a "Copy code" button on its banner
    // and its card in the list (#6997; see Island::BannerHasCode,
    // NotificationPanel::CardCode).
    bool islandCopyCodes;
    // With her care and her games on, Faísca bored asks to play on the pill
    // now and then: a little hop and a pleading look (see Island::StepPets,
    // kPetPleadGap).
    bool islandPetAskPlay;
    int islandNotchCurve;
    bool islandNotchEach;
    // Whose line opens the island (0 every one's, else 1 + the notch).
    int islandNotchOpen;
    // One icon on the pill for the notifications of one app, even when they
    // come under IDs of their own (see NotificationAppKey).
    bool islandGroupApps;
    // The apps with notifications on the pill (their icons and counts).
    bool islandApps;
    // komorebi's layout on the pill (its menu changes it), and the app in
    // focus on the island's monitor.
    bool komorebiLayout;
    bool islandFocusedApp;
    // komorebi's workspaces without windows left out of its dots (the one
    // shown always there).
    bool komorebiHideEmpty;
    bool islandVerticalSides;
    // The clock on the pill (on by default), kept in its middle (or the
    // bar's), and the power button (sleep, restart, shut down) on it.
    bool islandClock;
    bool islandClockCenter;
    bool islandPower;
    // Panels opening out of the pill as wide as it, when it's wider than
    // them (otherwise they drop out of the clicked item, at their own width).
    bool islandPanelsFollow;
    // A button switching Windows between light and dark mode, and how much
    // the processor, the memory and the video memory are used, on the pill.
    bool islandThemeButton;
    bool usageCpu;
    bool usageRam;
    bool usageVram;
    // A button muting the microphone, on the pill.
    bool islandMicrophone;
    // Public holidays in the calendar (goes online, see Holiday).
    bool calendarHolidays;
    // Notes, tasks and keyboard shortcuts, on the pill.
    bool islandNotes;
    bool islandTasks;
    bool islandShortcuts;
    // The weather on the pill (goes online, see WeatherThreadProc).
    bool islandWeather;
    // Updates (winget and Windows Update) on the pill.
    bool islandUpdates;
    // A button on the pill listing the settings' profiles.
    bool islandProfiles;
    // The island handles notifications itself (see UpdateWindowsQuiet).
    bool islandOwnsNotifications;
    // The island's size (its text, icons and width), in percent.
    int islandSize;
    // Its icons' own size (their room too, not the texts nor the island's
    // height), and its texts' own size, in percent.
    int islandIconSize;
    int islandTextSize;
    // The minimized line's opacity (percent; at 0 it's unseen, and the mouse
    // still brings the island back), the length of the strip along the edge
    // that brings it back (px at 100%), the panels' size (percent of the
    // screen's scaling) and the widest the playing title gets on the pill
    // (px at 100%).
    int islandLineOpacity;
    int islandActivationWidth;
    int islandPanelSize;
    // The pill's media buttons, and the media panel on top of the
    // panels' size, in % of the usual (#7041, see MediaButtonsFit and
    // MediaPanelScale).
    int islandMediaButtonsSize;
    int islandMediaPanelSize;
    int islandMediaTitleLimit;
    // The pill's height, how round its corners are and the room at its
    // ends, in % of the usual (see kPillHeightPctMin).
    int islandPillHeight;
    int islandPillCorners;
    int islandPillEnds;
    // How much the thin edge around the island, its panels, banners and
    // bubbles shows (glass's bright one too), in %; the minimized line keeps
    // its own.
    int islandEdge;
    // More blur on the glass than Windows' own, in % (0: Windows' own).
    int islandGlassBlur;
    // How many columns the tray's grid has (see TrayListPanel).
    int islandTrayColumns;
    // How much the visualizer's bars move, in % (see StepVisualizer).
    int islandVizSensitivity;
    // The visualizer's bars: their height, width and the room between
    // them, in % of the usual (#6924, see VizBarsLook).
    int islandVizHeight;
    int islandVizWidth;
    int islandVizSpacing;
    // The room between the island and the screen's edges (px at 100%).
    int islandGap;
    // On the monitor where the mouse is (several monitors).
    bool islandFollowMouse;
    double magnification;
    double magnificationRange;
    // The magnification, the bounces and hideWhen on the Windows taskbar
    // with only its apps too (see AppsTaskbarEffects).
    bool onlyAppsEffects;
    // The widest the dock gets, in % of its monitor (0: no limit): a box
    // past that, scrolled by the wheel (see g_dock.scroll).
    int dockMaxWidth;
    bool bounceOnLaunch;
    bool keepOpenOnLaunch;
    int keepOpenDuration;
    bool dotIndicator;
    // A thin line between the dock's pinned apps and the others
    // (dock.separator).
    bool dockSeparator;
    AttentionMode attentionMode;
    // The Vice theme's colors (see kVicePalettes; islandViceOwnColor
    // 0xRRGGBB, a palette made from it) and its neon flowing and glowing
    // like real neon (see Island::UpdateViceFlowTimer).
    int islandViceColors;
    int islandViceOwnColor;
    bool islandViceFlow;
    // Its background pure black (OLED screens), not its see-through night.
    bool islandViceBlack;
    // Its fill, texts and icons in your own colors (g_customColors), solid,
    // the neon kept.
    bool islandViceOwnBack;
    // Its power menu as a game's pause menu (PAUSED, Resume, Wasted).
    bool islandVicePause;
    // How fast its colors flow and how strong its glow is (percent, 50 the
    // usual, see ViceSpeedFactor and ViceStrengthFactor).
    int islandViceSpeed;
    int islandViceStrength;
} g_settings;

// The island's colors: its background, and its foreground (texts, icons and
// the light fills over the background, drawn with some transparency).
struct IslandTheme {
    float background[3] = {0, 0, 0};
    // How opaque the background is (glass lets the windows show through).
    float backgroundAlpha = 1;
    float foreground[3] = {1, 1, 1};
    // The pill's icons (the texts' color, but in the custom colors).
    float icon[3] = {1, 1, 1};
    // Dark text on a light background needs more of it to read well (0 to 1,
    // in between while the colors change).
    float light = 0;
    // How much of the Vice theme's neon shows (0 to 1, in between while the
    // colors change, see ViceAmount).
    float vice = 0;
    // The Vice theme's neon colors (see VicePaletteOf): its line's start,
    // middle (the highlight and the glow too) and end, and the pill's
    // icons. Every theme keeps them, so only `vice` fades as the theme
    // changes; they blend as the palette changes.
    float neon[4][3] = {};
    // How much of its real neon look shows (islandViceFlow, see
    // DrawViceNeon), blending in and out too.
    float realNeon = 0;
};
// The colors shown (blending from one theme to another while they change).
IslandTheme g_theme;
// The colors chosen, and the ones a change started from.
IslandTheme g_themeTarget, g_themeFrom;
// When the colors started changing (NowSeconds), or 0.
double g_themeChangeStart;
// Whether the colors changed on the island's last frame (the panels draw
// again too).
bool g_themeChanging;

// The foreground with an opacity.
D2D1_COLOR_F Fg(float alpha) {
    // On the light theme, texts and icons (drawn at 0.35 and up) get darker;
    // the light fills under them stay as they are.
    if (g_theme.light > 0 && alpha >= 0.35f) {
        alpha += (std::min(1.0f, 0.55f + alpha * 0.5f) - alpha) * g_theme.light;
    }
    return {g_theme.foreground[0], g_theme.foreground[1],
            g_theme.foreground[2], alpha};
}

// How opaque the backgrounds are, in percent (the island's settings): what's
// behind shows through below 100. Texts and icons stay as they are.
constexpr int kIslandOpacityMin = 30;
constexpr int kIslandOpacityMax = 100;
constexpr int kIslandOpacityDefault = 100;
constexpr int kIslandOpacityStep = 5;
int g_islandOpacity = kIslandOpacityDefault;

// The background with an opacity (times the theme's own, and the chosen
// one).
D2D1_COLOR_F Bg(float alpha) {
    return {g_theme.background[0], g_theme.background[1],
            g_theme.background[2],
            alpha * g_theme.backgroundAlpha * g_islandOpacity / 100.0f};
}

// The background with only this opacity (not the chosen one): the bubbles
// that ask or tell something (their texts over what's behind didn't read).
D2D1_COLOR_F BgSolid(float alpha) {
    return {g_theme.background[0], g_theme.background[1],
            g_theme.background[2], alpha};
}

// The pill's icons with an opacity (like Fg, in their own color).
D2D1_COLOR_F FgIcon(float alpha) {
    const D2D1_COLOR_F text = Fg(alpha);
    return {g_theme.icon[0], g_theme.icon[1], g_theme.icon[2], text.a};
}

// The themes, in the order the island's settings show them.
// Auto: black in dark mode, light in light mode (Windows' apps mode);
// inverted, the other way around. Custom: the colors chosen (see
// g_customColors).
enum class ThemeId {
    Black,
    Graphite,
    Light,
    Accent,
    Glass,
    Auto,
    AutoInverted,
    Custom,
    // A neon sunset over a dark night (since 3.2.1): pink and teal (or
    // another palette, see kVicePalettes), a condensed font and a neon line
    // along the island (see ViceAmount).
    Vice,
    Count
};
int g_themeIndex;

// The Vice theme chosen (the island's texts take its font, its panels its
// look).
bool ViceThemeOn() {
    return g_themeIndex == (int)ThemeId::Vice;
}

// Its power menu as a game's pause menu (islandVicePause, on unless turned
// off): PAUSED, Resume and Wasted; otherwise the usual one.
bool VicePauseMenu() {
    return ViceThemeOn() && g_settings.islandVicePause;
}

// How much of the Vice theme's neon shows, from 0 to 1 (blending with the
// colors when the theme changes).
float ViceAmount() {
    return std::clamp(g_theme.vice, 0.0f, 1.0f);
}

// The Vice theme's palettes (islandViceColors): its neon line's start,
// middle (the highlight, the glow and the pause menu's words too) and end,
// and the pill's icons (red, green and blue, from 0 to 1). Sunset first
// (the theme's own: violet, pink, orange and the sea's teal), then Miami,
// Synthwave, Toxic and Inferno; the last choice is made from a color of
// yours (see VicePaletteOf).
constexpr float kVicePalettes[][4][3] = {
    {{0.56f, 0.38f, 1.0f},
     {1.0f, 0.31f, 0.64f},
     {1.0f, 0.62f, 0.32f},
     {0.33f, 0.87f, 0.91f}},
    {{0.0f, 0.9f, 1.0f},
     {1.0f, 0.24f, 0.62f},
     {0.62f, 0.36f, 1.0f},
     {0.3f, 0.92f, 1.0f}},
    {{0.2f, 0.45f, 1.0f},
     {0.9f, 0.25f, 1.0f},
     {1.0f, 0.45f, 0.75f},
     {0.78f, 0.68f, 1.0f}},
    {{0.7f, 1.0f, 0.2f},
     {0.22f, 1.0f, 0.42f},
     {1.0f, 0.92f, 0.22f},
     {0.45f, 1.0f, 0.55f}},
    {{1.0f, 0.18f, 0.2f},
     {1.0f, 0.5f, 0.12f},
     {1.0f, 0.85f, 0.25f},
     {1.0f, 0.76f, 0.3f}},
};
constexpr int kViceColorOwn = (int)std::size(kVicePalettes);
constexpr int kViceColorChoices = kViceColorOwn + 1;

// One of them with an opacity.
D2D1_COLOR_F ViceColor(const float (&color)[3], float alpha) {
    return {color[0], color[1], color[2], alpha};
}

// The color of the app in front (0xRRGGBB, see WindowColor), or -1: the
// island's background takes it when chosen (islandWindowColor).
int g_windowColor = -1;
int WindowColor(HWND hWnd);

// The island in the app in front's colors now (its highlight follows the
// icons' tint, like with your own colors).
bool UsesWindowColor() {
    return g_settings.islandWindowColor && g_windowColor >= 0;
}

// The custom colors (0xRRGGBB): the background, the texts and the pill's
// icons, chosen in the island's settings with Windows' color dialog.
enum CustomColor { kColorBackground, kColorText, kColorIcons, kCustomColors };
constexpr PCWSTR kCustomColorKeys[kCustomColors] = {
    L"islandColorBackground", L"islandColorText", L"islandColorIcons"};
constexpr int kCustomColorDefaults[kCustomColors] = {0x1C1C1E, 0xFFFFFF,
                                                     0x64D2FF};
// (Not one of them: the color dialogs for the pill's fill's own colors, one
// a kind, see kFillDownloads; the song lyrics', the visualizer's, the
// charging battery's and an icon's own colors.)
constexpr int kFillColorDialog = kCustomColors;
constexpr int kLyricsColorDialog = kFillColorDialog + 3;
constexpr int kVisualizerColorDialog = kLyricsColorDialog + 1;
constexpr int kBatteryColorDialog = kVisualizerColorDialog + 1;
// (Faísca's own color, see islandPetOwnColor, and the Vice theme's, see
// islandViceOwnColor.)
constexpr int kPetColorDialog = kBatteryColorDialog + 1;
constexpr int kViceColorDialog = kPetColorDialog + 1;
// (And an icon's own color: this plus its code.)
// (Toothless' pet's own color, islandToothlessPetOwnColor.)
constexpr int kToothlessPetColorDialog = kViceColorDialog + 1;
constexpr int kIconColorDialog = kToothlessPetColorDialog + 1;
std::array<int, kCustomColors> g_customColors = {
    kCustomColorDefaults[0], kCustomColorDefaults[1], kCustomColorDefaults[2]};

void LoadCustomColors() {
    for (int i = 0; i < kCustomColors; i++) {
        g_customColors[i] =
            Wh_GetIntValue(kCustomColorKeys[i], kCustomColorDefaults[i]) &
            0xFFFFFF;
    }
}

// A custom color's red, green and blue, from 0 to 1.
void CustomColorParts(int color, float parts[3]) {
    parts[0] = ((color >> 16) & 0xFF) / 255.0f;
    parts[1] = ((color >> 8) & 0xFF) / 255.0f;
    parts[2] = (color & 0xFF) / 255.0f;
}

float Luminance(float r, float g, float b) {
    return 0.299f * r + 0.587f * g + 0.114f * b;
}

// How easy one color is to read on another (0xRRGGBB): the contrast ratio
// of the web's accessibility guidelines (WCAG), from 1 (the same) to 21.
float ContrastRatio(int a, int b) {
    auto relative = [](int color) {
        float parts[3];
        CustomColorParts(color, parts);
        for (float& value : parts) {
            value = value <= 0.04045f ? value / 12.92f
                                      : std::pow((value + 0.055f) / 1.055f,
                                                 2.4f);
        }
        return 0.2126f * parts[0] + 0.7152f * parts[1] + 0.0722f * parts[2];
    };
    float lighter = relative(a);
    float darker = relative(b);
    if (lighter < darker) {
        std::swap(lighter, darker);
    }
    return (lighter + 0.05f) / (darker + 0.05f);
}

// One of your own colors hard to see on the background: the texts or the
// icons (the guidelines' minimum for big texts and for icons: 3 and 2).
bool CustomColorHardToRead(int color) {
    const int background = g_customColors[kColorBackground];
    return color == kColorText
               ? ContrastRatio(g_customColors[kColorText], background) < 3
           : color == kColorIcons
               ? ContrastRatio(g_customColors[kColorIcons], background) < 2
               : false;
}

bool CustomColorsHardToRead() {
    return CustomColorHardToRead(kColorText) ||
           CustomColorHardToRead(kColorIcons);
}

// The highlight (switches and buttons on, the one chosen, a field being
// typed in): Windows' blue, or with your own colors, the icons' color made
// stronger (as vivid as it goes on a dark background, deeper on a light
// one), and pushed away from the background when they're too alike.
D2D1_COLOR_F Accent(float alpha) {
    if (ViceThemeOn() && !UsesWindowColor()) {
        return ViceColor(g_theme.neon[1], alpha);
    }
    if (g_themeIndex != (int)ThemeId::Custom && !UsesWindowColor()) {
        return {0.04f, 0.52f, 1.0f, alpha};
    }
    const float* back = g_theme.background;
    const float background = Luminance(back[0], back[1], back[2]);
    float c[3] = {g_theme.icon[0], g_theme.icon[1], g_theme.icon[2]};
    const float top = std::max({c[0], c[1], c[2]});
    for (float& value : c) {
        value = background >= 0.5f ? value * 0.75f
                : top > 0.01f      ? value / top
                                   : 1.0f;
    }
    if (std::fabs(Luminance(c[0], c[1], c[2]) - background) < 0.3f) {
        const float away = background < 0.5f ? 1.0f : 0.0f;
        for (float& value : c) {
            value += (away - value) * 0.5f;
        }
    }
    return {c[0], c[1], c[2], alpha};
}

// The highlight a bit lighter under the mouse (`lit` from 0 to 1).
D2D1_COLOR_F AccentLit(float alpha, float lit) {
    D2D1_COLOR_F color = Accent(alpha);
    color.r += (1 - color.r) * 0.12f * lit;
    color.g += (1 - color.g) * 0.1f * lit;
    return color;
}

// What's written on the highlight: white, or dark on a light one.
D2D1_COLOR_F AccentInk(float alpha) {
    const D2D1_COLOR_F accent = Accent(1);
    const float ink =
        Luminance(accent.r, accent.g, accent.b) > 0.62f ? 0.08f : 1.0f;
    return {ink, ink, ink, alpha};
}

// A switch's knob: white, turning to the highlight's ink as it goes on.
D2D1_COLOR_F KnobColor(float on) {
    const D2D1_COLOR_F ink = AccentInk(1);
    const float t = std::clamp(on, 0.0f, 1.0f);
    return {1 + (ink.r - 1) * t, 1 + (ink.g - 1) * t, 1 + (ink.b - 1) * t, 1};
}

double NowSeconds();

// How the mod animates (see LoadAnimationSettings), in both processes: the
// level (0 all, 1 partial: no bounces nor decorations, 2 none), the speed in
// percent, and the frame rate limit (0 the screen's, or frames a second).
std::atomic<int> g_animationLevel{0};
std::atomic<int> g_animationSpeed{100};
std::atomic<int> g_frameRateLimit{0};

int AnimationLevel() {
    return g_animationLevel.load(std::memory_order_relaxed);
}

// A real time step, as the animations take it (faster or slower).
double AnimationDt(double dt) {
    return dt * g_animationSpeed.load(std::memory_order_relaxed) / 100.0;
}

// How long a timed animation lasts at the chosen speed: 0 without
// animations, and for a decoration (a glow, a color blend, a number
// counting...) at the "partial" level too.
double AnimationSeconds(double seconds, bool decoration = false) {
    const int level = AnimationLevel();
    if (level >= 2 || (decoration && level >= 1)) {
        return 0;
    }
    return seconds * 100.0 / g_animationSpeed.load(std::memory_order_relaxed);
}

// An animation's length in milliseconds at the chosen speed (0, at once,
// without animations).
int AnimationMs(int ms) {
    return (int)std::lround(AnimationSeconds(ms / 1000.0) * 1000);
}

// The animation settings as chosen: on, level (0 all, 1 partial, 2 none),
// speed (percent) and frame rate (0 the screen's, 1 about 90, 2 about 60, 3
// about 30).
struct AnimationChoice {
    int on = 1;
    int level = 0;
    int speed = 125;
    int rate = 0;
};
constexpr int kAnimationSpeedMin = 50;
constexpr int kAnimationSpeedMax = 200;
constexpr int kAnimationSpeedDefault = 125;
constexpr int kAnimationSpeedStep = 10;
constexpr int kFrameRates[] = {0, 90, 60, 30};
AnimationChoice g_animationChoice;

int EncodeAnimations(const AnimationChoice& choice) {
    return 1 + choice.on + choice.level * 2 + choice.rate * 8 +
           choice.speed * 32;
}

AnimationChoice DecodeAnimations(int code) {
    code--;
    return {code & 1, (code >> 1) & 3, code >> 5, (code >> 3) & 3};
}

AnimationChoice AnimationsFromWindhawk() {
    AnimationChoice choice;
    choice.on = Wh_GetIntSetting(L"animations.enabled") != 0;
    const auto level = WindhawkUtils::StringSetting::make(L"animations.level");
    choice.level = wcscmp(level, L"partial") == 0 ? 1
                   : wcscmp(level, L"none") == 0  ? 2
                                                  : 0;
    choice.speed = Wh_GetIntSetting(L"animations.speed");
    const auto rate =
        WindhawkUtils::StringSetting::make(L"animations.frameRate");
    choice.rate = wcscmp(rate, L"fps90") == 0   ? 1
                  : wcscmp(rate, L"fps60") == 0 ? 2
                  : wcscmp(rate, L"fps30") == 0 ? 3
                                                : 0;
    return choice;
}

void ApplyAnimationChoice(AnimationChoice choice) {
    choice.on = choice.on ? 1 : 0;
    choice.level = std::clamp(choice.level, 0, 2);
    choice.speed =
        std::clamp(choice.speed, kAnimationSpeedMin, kAnimationSpeedMax);
    choice.rate = std::clamp(choice.rate, 0, 3);
    g_animationChoice = choice;
    g_animationLevel = choice.on ? choice.level : 2;
    g_animationSpeed = choice.speed;
    g_frameRateLimit = kFrameRates[choice.rate];
}

// Explorer (set first thing in Wh_ModInit), rather than the island's process.
bool g_isExplorer;

// The dock animates as Windhawk's settings say, the island as its own
// settings say. The island's start as Windhawk's were (they were the same
// ones up to 1.0), kept then.
void LoadAnimationSettings() {
    if (g_isExplorer) {
        ApplyAnimationChoice(AnimationsFromWindhawk());
        return;
    }
    int island = Wh_GetIntValue(L"animationsIsland", 0);
    if (island <= 0) {
        island = EncodeAnimations(AnimationsFromWindhawk());
        Wh_SetIntValue(L"animationsIsland", island);
    }
    ApplyAnimationChoice(DecodeAnimations(island));
}

// A setting a profile keeps (see CaptureProfile), stored: the profile in use
// takes it too, a moment later (see SaveActiveProfileSoon).
void SaveActiveProfileSoon();
// Whether the current island shows a profile of its own (another monitor's,
// see Island::SaveOwnProfile), and whether a stored value is part of what it
// shows (not what every island shares, see IsSharedPref).
bool OwnLookShown();
// Whether the island shown (its settings, its panels) is another
// monitor's, not the main one (see Island::HasMainSettings).
bool OtherIslandShown();
bool IsLookValue(PCWSTR name);
// The current island's own profile saved a moment later.
void SaveOwnLookSoon();
// Windhawk's portable storage (a file of its own) loses a stored text's line
// breaks: there they're stored as kStoredLineBreak instead, and read back as
// line breaks wherever stored (see GetStringValueIn). Asked once a process,
// by a text written and read back (named after the process: the island's
// and Explorer's ask at the same time).
constexpr WCHAR kStoredLineBreak = 0x1E;
bool StorageKeepsLineBreaks() {
    static const bool keeps = [] {
        const std::wstring probe =
            L"lineBreakProbe" + std::to_wstring(GetCurrentProcessId());
        Wh_SetStringValue(probe.c_str(), L"a\nb");
        WCHAR back[8] = L"";
        Wh_GetStringValue(probe.c_str(), back, ARRAYSIZE(back));
        Wh_DeleteValue(probe.c_str());
        return wcscmp(back, L"a\nb") == 0;
    }();
    return keeps;
}

// A text stored (see StorageKeepsLineBreaks).
void SetStoredString(PCWSTR name, PCWSTR value) {
    if (!wcschr(value, L'\n') || StorageKeepsLineBreaks()) {
        Wh_SetStringValue(name, value);
        return;
    }
    std::wstring kept(value);
    std::replace(kept.begin(), kept.end(), L'\n', kStoredLineBreak);
    Wh_SetStringValue(name, kept.c_str());
}

// A value of the island's settings: in the main settings (and the profile in
// use there), or, on an island showing a profile of its own, in that
// profile instead.
void StoreProfileInt(PCWSTR name, int value) {
    if (OwnLookShown() && IsLookValue(name)) {
        SaveOwnLookSoon();
        return;
    }
    Wh_SetIntValue(name, value);
    SaveActiveProfileSoon();
}
void StoreProfileString(PCWSTR name, PCWSTR value) {
    if (OwnLookShown() &&
        (wcscmp(name, L"islandOrder") == 0 ||
         wcscmp(name, L"islandNotchSides") == 0 ||
         wcscmp(name, L"trayPinned") == 0 || wcscmp(name, L"trayOrder") == 0 ||
         wcscmp(name, L"trayAnchors") == 0 ||
         wcscmp(name, L"islandIconFolder") == 0 ||
         wcscmp(name, L"islandIconFiles") == 0 ||
         wcscmp(name, L"islandTextFont") == 0 ||
         wcscmp(name, L"islandClockFont") == 0 ||
         wcscmp(name, L"islandPetName") == 0 ||
         wcscmp(name, L"islandPetSoundList") == 0)) {
        SaveOwnLookSoon();
        return;
    }
    SetStoredString(name, value);
    SaveActiveProfileSoon();
}

