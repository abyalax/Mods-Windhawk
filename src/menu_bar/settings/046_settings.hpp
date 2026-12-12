#pragma once
// The settings view's sections (see ControlPanel::SettingEntry), in their
// tabs' order (see SettingSectionTab).
enum SettingSection {
    kSectionProfiles,
    kSectionBackup,
    kSectionLanguage,
    kSectionStyle,
    kSectionPlace,
    // When and how it becomes the line (3.0: its own tab).
    kSectionHide,
    kSectionColors,
    kSectionGlass,
    kSectionShape,
    kSectionLook,
    // The Bar style's side, inner corners and items at the screen's corners.
    kSectionBar,
    kSectionDetails,
    kSectionIcons,
    kSectionAnimations,
    kSectionSystem,
    // The pill filling like a loading bar (downloads, the battery).
    kSectionFill,
    kSectionDesktop,
    kSectionTools,
    kSectionActions,
    kSectionTray,
    kSectionMedia,
    kSectionClock,
    kSectionNotifications,
    kSectionBanners,
    // Faísca, the pet: all her options (the care package adds its rows
    // here too, see the rows after kChoicePetPersonality).
    kSectionPet,
    // Toothless' pet (a duplicate of Faísca with separate settings): all
    // its options (the care package adds its rows here too, see the rows
    // after kChoiceToothlessPetPersonality).
    kSectionToothless,
    kSectionMonitors,
    // The pages about the mod (see SettingKind::Dock), and the setup
    // assistant (see SettingKind::Setup).
    kSectionDock,
    kSectionAbout,
    kSectionSetup,
    kSectionWhatsNew,
    kSectionLogs,
    kSectionCount
};

// The settings' tabs, in the window's side bar: the profiles, the backup
// and the language; the style (with what only it has); the place; hiding;
// the look; the icons; the animations; the system's items
// (with the loading bar); the desktop's; the apps and tools; the control
// center's buttons; the tray icons; what's playing; the clock; the
// notifications; the banners; Faísca, the pet; the monitors (with two or
// more); and the
// pages about the mod: the dock (set up in Windhawk), about, the setup
// assistant, what's new, and the logs.
enum SettingTab {
    kTabGeneral,
    kTabStyle,
    kTabPlace,
    kTabHide,
    kTabLook,
    kTabIcons,
    kTabAnimations,
    kTabSystem,
    kTabDesktop,
    kTabTools,
    kTabControlCenter,
    kTabTray,
    kTabMedia,
    kTabClock,
    kTabNotifications,
    kTabBanners,
    kTabPet,
    kTabToothless,
    kTabMonitors,
    kTabDock,
    kTabAbout,
    kTabSetup,
    kTabWhatsNew,
    kTabLogs,
    kTabCount
};

bool SettingTabShown(int tab) {
    return tab >= 0 && tab < kTabCount &&
           (tab != kTabMonitors || GetSystemMetrics(SM_CMONITORS) > 1);
}

int SettingSectionTab(int section) {
    static constexpr int kTabs[kSectionCount] = {
        kTabGeneral,       kTabGeneral,  kTabGeneral, kTabStyle,
        kTabPlace,         kTabHide,     kTabLook,    kTabLook,
        kTabLook,          kTabLook,     kTabLook,    kTabLook,
        kTabIcons,         kTabAnimations, kTabSystem,
        kTabSystem,        kTabDesktop,  kTabTools,   kTabControlCenter,
        kTabTray,          kTabMedia,    kTabClock,   kTabNotifications,
        kTabBanners,       kTabPet,      kTabToothless, kTabMonitors,
        kTabDock,          kTabAbout,    kTabSetup,    kTabWhatsNew, kTabLogs};
    return kTabs[std::clamp(section, 0, kSectionCount - 1)];
}

WCHAR SettingTabGlyph(int tab) {
    static constexpr WCHAR kGlyphs[kTabCount] = {
        0xE713, 0xE8A1, 0xE81E, 0xED1A, 0xE771, 0xE91B, 0xE9E9,
        0xE770, 0xE7C4, 0xEC7A, kGlyphControlCenter, 0xE712, 0xE8D6, 0xE823,
        0xEA8F, 0xE8BD, kGlyphPet, kGlyphPet, 0xE7F4, 0xE75B, 0xE946, 0xE82F,
        0xE789, 0xE9F9};
    return kGlyphs[std::clamp(tab, 0, kTabCount - 1)];
}

// The Monitors page's parts' heights (DIPs): where the island appears and
// the map; the main island's card; another island's card without its
// profiles (38 a line of three).
constexpr float kMonitorsTop = 372;
constexpr float kMonitorsMainCard = 96;
constexpr float kMonitorsCardBase = 138;

// The settings rows with a few choices.
// What the pill shows of an AI agent's limits (islandAiPillLimit, see
// AiPillLimit): the closest to its end, the session's, the week's or both;
// and of each (islandAiPillShows), the use and the time left, the use only
// or the time left only.
constexpr int kAiPillTighter = 0;
constexpr int kAiPillSession = 1;
constexpr int kAiPillWeek = 2;
constexpr int kAiPillBoth = 3;
constexpr int kAiPillLimits = 4;
constexpr int kAiPillUseOnly = 1;
constexpr int kAiPillTimeOnly = 2;
constexpr int kAiPillShowings = 3;

enum ChoiceId {
    kChoiceAnimationLevel,
    kChoiceFrameRate,
    // Two buttons, none chosen: exporting and importing a backup.
    kChoiceBackup,
    // Three buttons, none chosen: the custom colors (see CustomColor).
    kChoiceColors,
    kChoiceDateOrder,
    kChoiceClockFormat,
    kChoiceTrayStyle,
    // How a wallpaper comes in (see WallpaperTransition).
    kChoiceWallpaper,
    // The Fixed style's notches (see islandNotches).
    kChoiceNotches,
    // Files dragged out of the folders (see islandFolderDrag).
    kChoiceFolderDrag,
    // The island's texts' language (see g_textLanguage).
    kChoiceLanguage,
    // The pill's fill's colors: downloads and other apps, file copies, the
    // battery charging (see FillChoiceKind).
    kChoiceFillColor,
    kChoiceFillCopyColor,
    kChoiceFillChargeColor,
    // How the fill moves (see islandFillStyle).
    kChoiceFillStyle,
    // The song lyrics' size and color on the pill (see islandLyricsSize).
    kChoiceLyricsSize,
    kChoiceLyricsColor,
    // The audio visualizer's color (see islandVisualizerColor).
    kChoiceVisualizerColor,
    // From how much in it the Recycle Bin shows (islandRecycleMinSize).
    kChoiceRecycleMinSize,
    // The longest a song's line gets on the pill (islandLyricsWidth).
    kChoiceLyricsWidth,
    // The language What's new shows its notes in (see g_notesLanguage).
    kChoiceNotesLanguage,
    // Saves the island's texts to translate or review (a button, none
    // chosen; see TranslationJson).
    kChoiceTranslate,
    // °C or °F on the weather (see weatherUnit).
    kChoiceWeatherUnit,
    // The weather's sky as emoji or pictures (see islandWeatherIcons).
    kChoiceWeatherIcons,
    // Which notch's line opens the island (see islandNotchOpen).
    kChoiceNotchOpen,
    // When it hides as its line (see islandHideWhen).
    kChoiceHideWhen,
    // When its line fades away (see islandLineFade).
    kChoiceLineFade,
    // What opens the line (see islandLineClick).
    kChoiceLineClick,
    // The bar's edge and its inner corners (see islandBarSide and
    // islandBarInnerCorners).
    kChoiceBarSide,
    kChoiceBarInnerCorners,
    // Where the bar's items go (see islandBarAlign).
    kChoiceBarAlign,
    // The What's playing panel's look (see islandMediaStyle).
    kChoiceMediaStyle,
    // The battery's ring (see islandBatteryRing).
    kChoiceBatteryRing,
    // The island's font and the clock's: Windows' (the island's), or one
    // picked in Windows' font dialog (see g_textFont).
    kChoiceTextFont,
    kChoiceClockFont,
    // The banner's size, width, corners and place (see islandBannerSize).
    kChoiceBannerSize,
    kChoiceBannerWidth,
    kChoiceBannerCorners,
    kChoiceBannerPlace,
    // How long a banner stays (islandBannerTime).
    kChoiceBannerTime,
    // How many files the shelf keeps (islandShelfLimit).
    kChoiceShelfLimit,
    // The dragon eyes' colors and shape (islandEyeTheme, islandEyeShape).
    kChoiceEyeTheme,
    kChoiceEyeShape,
    // The eyes' colors in Toothless' heads (islandToothlessEyeTheme).
    kChoiceToothlessEyeTheme,
    // The skin of Toothless' heads (islandToothlessBody).
    kChoiceToothlessBody,
    // The icon pack (islandIconPack), its pictures' colors
    // (islandIconColors), and the folder's actions (choose it, open it, save
    // Windows' icons into it, see g_iconFolder).
    kChoiceIconPack,
    kChoiceIconColors,
    kChoiceIconFolder,
    // The setup assistant's own (see SetupShows): the style as pictures, a
    // set of the pill's items (see kSetupItems), hiding as the line (the
    // auto-hide and when, together) and the colors.
    kChoiceSetupStyle,
    kChoiceSetupItems,
    kChoiceSetupHide,
    kChoiceSetupTheme,
    // The charging battery's color (see islandBatteryChargeColor).
    kChoiceBatteryChargeColor,
    // Faísca's color and personality (see islandPetColor,
    // islandPetPersonality).
    kChoicePetColor,
    kChoicePetPersonality,
    // How fast Faísca asks with her care on (see islandPetCarePace).
    kChoicePetCarePace,
    // Toothless' pet's color and personality (see islandToothlessPetColor,
    // islandToothlessPetPersonality).
    kChoiceToothlessPetColor,
    kChoiceToothlessPetPersonality,
    // How fast Toothless' pet asks with its care on (see
    // islandToothlessPetCarePace).
    kChoiceToothlessPetCarePace,
    // The Vice theme's colors (see islandViceColors).
    kChoiceViceColors,
    // The brightness a wheel notch makes (islandBrightnessStep).
    kChoiceBrightnessStep,
    // The color themes (see ThemeName), the Colors option's list.
    kChoiceTheme,
    // What the pill shows of the AI agents' limits (islandAiPillLimit,
    // islandAiPillShows).
    kChoiceAiPillLimit,
    kChoiceAiPillShows,
    kChoiceCount
};

// A fill color's row's kind (kFillDownloads...), -1 for the other rows.
int FillChoiceKind(int id) {
    return id == kChoiceFillColor         ? kFillDownloads
           : id == kChoiceFillCopyColor   ? kFillCopies
           : id == kChoiceFillChargeColor ? kFillCharge
                                          : -1;
}

// The choices whose buttons show a dot of their color: the fill's, the
// visualizer's, the charging battery's, Faísca's, Toothless' pet's and the
// Vice theme's.
bool ChoiceHasDots(int id) {
    return FillChoiceKind(id) >= 0 || id == kChoiceVisualizerColor ||
           id == kChoiceBatteryChargeColor || id == kChoicePetColor ||
           id == kChoiceToothlessPetColor || id == kChoiceViceColors;
}

int MonitorCount();
bool IsSharedPref(IslandPref pref);
void SaveShownInProfile(int id);
// The monitor chosen for the island (when it doesn't follow the mouse), as
// an index in MonitorCount's order.
int ChosenMonitorIndex();
void ChooseMonitor(int index);

// The style row's segments, in order: the pill, the pill keeping its room,
// the bar; the style (IslandPref::Bar) of a segment, and the segment of a
// style (the same swap both ways).
int StyleSegmentStyle(int segment) {
    return segment == 1 ? 2 : segment == 2 ? 1 : 0;
}

// Files dragged out of the folders panel and the shelf (islandFolderDrag):
// 0 asked the first time (the answer remembered unless unticked), 1 copied,
// 2 moved, 3 asked every time. Shown in that order: the asks first.
constexpr int kFolderDragAskAlways = 3;
constexpr int kFolderDragShown[] = {0, kFolderDragAskAlways, 1, 2};

bool FolderDragAsks(int choice) {
    return choice == 0 || choice == kFolderDragAskAlways;
}

// The pill's items the setup assistant's sets switch (kChoiceSetupItems):
// Essential the first ones, Everyday more, Everything all of them; each
// set's items on and the others of the list off (the rest as they are).
constexpr IslandPref kSetupItems[] = {
    // Essential.
    IslandPref::Clock, IslandPref::Battery, IslandPref::Network,
    IslandPref::Volume, IslandPref::Bell, IslandPref::Media,
    // Everyday.
    IslandPref::Countdown, IslandPref::Weather, IslandPref::Timer,
    IslandPref::Folders, IslandPref::NotificationApps, IslandPref::MediaTitle,
    // Everything.
    IslandPref::ThemeButton, IslandPref::Microphone, IslandPref::Notes,
    IslandPref::Tasks, IslandPref::Shortcuts, IslandPref::Brightness,
    IslandPref::InputMethod, IslandPref::Privacy, IslandPref::UsbDrives,
    IslandPref::Desktops, IslandPref::NetSpeed, IslandPref::RecycleBin,
    IslandPref::Visualizer, IslandPref::MediaButtons, IslandPref::Power};
constexpr size_t kSetupItemSets[] = {6, 12, std::size(kSetupItems)};

// The set the pill's items are now (see kSetupItems), or the choice after
// the sets ("Keep as it is") when they're none of them.
int SetupItemSet() {
    for (size_t set = 0; set < std::size(kSetupItemSets); set++) {
        bool same = true;
        for (size_t i = 0; i < std::size(kSetupItems); i++) {
            same = same && (GetIslandPref(kSetupItems[i]) != 0) ==
                               (i < kSetupItemSets[set]);
        }
        if (same) {
            return (int)set;
        }
    }
    return (int)std::size(kSetupItemSets);
}

// Every option's value now, by IslandPref (see SetupState).
std::vector<int> IslandPrefValues() {
    std::vector<int> values(std::size(kIslandPrefs));
    for (const auto& info : kIslandPrefs) {
        values[(int)info.pref] = GetIslandPref(info.pref);
    }
    return values;
}

int ChoiceCount(int id) {
    switch (id) {
        case kChoiceAnimationLevel:
        case kChoiceBackup:
        case kChoiceClockFormat:
        case kChoiceWeatherUnit:
        case kChoiceTrayStyle:
        case kChoiceIconFolder:
        case kChoiceBatteryRing:
        case kChoicePetPersonality:
        case kChoicePetCarePace:
        case kChoiceToothlessPetColor:
        case kChoiceToothlessPetPersonality:
        case kChoiceToothlessPetCarePace:
        case kChoiceHideWhen:
        case kChoiceBarSide:
        case kChoiceFillStyle:
        case kChoiceLyricsSize:
        case kChoiceLyricsColor:
        case kChoiceSetupStyle:
        case kChoiceSetupTheme:
            return 3;
        case kChoiceFrameRate:
        case kChoiceDateOrder:
        case kChoiceWeatherIcons:
        case kChoiceBarAlign:
        case kChoiceWallpaper:
        case kChoiceNotches:
        case kChoiceNotchOpen:
        case kChoiceLineFade:
        case kChoiceBarInnerCorners:
        case kChoiceFillColor:
        case kChoiceFillCopyColor:
        case kChoiceFillChargeColor:
        case kChoiceBatteryChargeColor:
        case kChoiceLyricsWidth:
            return 4;
        case kChoiceLineClick:
        case kChoiceIconColors:
        case kChoiceTextFont:
        case kChoiceClockFont:
            return 2;
        case kChoiceColors:
            return kCustomColors;
        case kChoiceFolderDrag:
            return (int)std::size(kFolderDragShown);
        case kChoiceIconPack:
            return kIconPacks;
        case kChoiceMediaStyle:
            return kMediaStyles;
        case kChoicePetColor:
        case kChoiceToothlessPetColor:
            return kPetColorChoices;
        case kChoiceViceColors:
            return kViceColorChoices;
        case kChoiceTheme:
            return (int)ThemeId::Count;
        case kChoiceLanguage:
            return 1 + kTextLanguages;
        case kChoiceNotesLanguage:
            return kTextLanguages;
        case kChoiceTranslate:
            return 1;
        case kChoiceVisualizerColor:
            return 5;
        case kChoiceRecycleMinSize:
            return (int)std::size(kRecycleMinMegabytes);
        case kChoiceBannerSize:
            return (int)std::size(kBannerSizes);
        case kChoiceBannerTime:
            return (int)std::size(kBannerTimes);
        case kChoiceShelfLimit:
            return (int)std::size(kShelfLimits);
        case kChoiceEyeTheme:
        case kChoiceToothlessEyeTheme:
            return (int)std::size(kEyeThemes);
        case kChoiceToothlessBody:
            return kToothlessBodies;
        case kChoiceEyeShape:
            return (int)std::size(kEyeShapes);
        case kChoiceAiPillLimit:
            return kAiPillLimits;
        case kChoiceAiPillShows:
            return kAiPillShowings;
        case kChoiceBrightnessStep:
            return (int)std::size(kBrightnessSteps);
        case kChoiceBannerWidth:
            return (int)std::size(kBannerWidths);
        case kChoiceBannerCorners:
            return (int)std::size(kBannerCornerShares);
        case kChoiceBannerPlace:
            return kBannerPlaces;
        case kChoiceSetupItems:
            return (int)std::size(kSetupItemSets) + 1;
        case kChoiceSetupHide:
            // (Only while a window is maximized: the Island style without
            // notches, see kChoiceHideWhen.)
            return !g_settings.islandReserve && NotchCountWanted() == 0 ? 3
                                                                        : 2;
        default:
            return 0;
    }
}

// Whether the icons' colors choice (islandIconColors) changes anything: the
// emojis', the folder's pictures, or ones chosen for single icons.
bool IconColorsMatter() {
    return g_settings.islandIconPack == kIconPackEmoji ||
           g_settings.islandIconPack == kIconPackFolder ||
           !g_iconFiles.files.empty();
}

// What an icon pack's row in the list says beside its name: whose it is,
// its license and how many of the icons it has (an online one's), or what
// it is.
std::wstring IconPackDetail(int pack) {
    switch (pack) {
        case kIconPackWindows:
            return Tr(L"Windows' own icons", L"Os ícones do próprio Windows");
        case kIconPackWindows10:
            return Tr(L"Windows 10's, where it has them",
                      L"Os do Windows 10, onde ele tem");
        case kIconPackEmoji:
            return L"Segoe UI Emoji";
        case kIconPackFolder:
            return L"PNG, SVG, ICO…";
    }
    const OnlineIconPack* online = FindOnlineIconPack(pack);
    if (!online) {
        return {};
    }
    const auto has = std::count_if(
        std::begin(kIcons), std::end(kIcons),
        [&](const IconInfo& icon) { return icon.*online->name != nullptr; });
    return std::wstring(online->by) + L" · " + online->license +
           L" · " + std::to_wstring(has) + L"/" +
           std::to_wstring(std::size(kIcons));
}

// "Reset" beside the backup (see ResetIslandSettings): when it was clicked
// first; a second click within kResetAskSeconds resets.
double g_resetAskedAt = -100;
constexpr double kResetAskSeconds = 4;
void ResetIslandSettings();

// The name of the "Help translate" row: how saving the texts went, else who
// reviewed the island's language (if anyone), else what the row is for.
std::wstring TranslateRowName(const std::wstring& status) {
    if (!status.empty()) {
        return status;
    }
    if (PCWSTR github = TranslatorOf(IslandTextLanguage())) {
        return FilledText(Tr(L"Texts in this language reviewed by %s",
                             L"Textos neste idioma revisados por %s"),
                          {github});
    }
    return Tr(L"Help translate the island", L"Ajude a traduzir a ilha");
}

PCWSTR ThemeName(int index);

