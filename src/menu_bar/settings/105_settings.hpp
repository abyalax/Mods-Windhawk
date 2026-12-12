#pragma once
// Where an option lives in g_settings and how a value is put there: on or
// off, a choice or a number within its range, or a color (0xRRGGBB). Only
// the option for the ones kept elsewhere (see GetIslandPref). In
// kIslandPrefs' order.
using IslandSettings = decltype(g_settings);
constexpr int kPrefColor = -1;
struct PrefField {
    IslandPref pref;
    bool IslandSettings::* flag = nullptr;
    int IslandSettings::* number = nullptr;
    // Read when nothing is kept yet (see LoadSettings).
    int usual = 0;
    // A number's range (kPrefColor: a color).
    int max = 0;
    int min = 0;
    constexpr PrefField(IslandPref option) : pref(option) {}
    constexpr PrefField(IslandPref option, bool IslandSettings::* field,
                        int start)
        : pref(option), flag(field), usual(start) {}
    constexpr PrefField(IslandPref option, int IslandSettings::* field,
                        int start, int highest, int lowest = 0)
        : pref(option), number(field), usual(start), max(highest),
          min(lowest) {}
};
constexpr PrefField kPrefFields[] = {
    {IslandPref::Bar},
    {IslandPref::Theme},
    {IslandPref::Tray, &IslandSettings::islandTray, 1},
    {IslandPref::TrayOpen, &IslandSettings::islandTrayOpen, 0},
    {IslandPref::Network, &IslandSettings::islandNetwork, 1},
    {IslandPref::Volume, &IslandSettings::islandVolume, 1},
    {IslandPref::Battery, &IslandSettings::islandBattery, 1},
    {IslandPref::Bell, &IslandSettings::islandBell, 1},
    {IslandPref::Media, &IslandSettings::islandMedia, 1},
    {IslandPref::MediaButtons},
    {IslandPref::MediaTitle},
    {IslandPref::Banner},
    {IslandPref::BannerMinimized},
    {IslandPref::HideWindowsBanners, &IslandSettings::islandHideWindowsBanners,
     1},
    {IslandPref::WebPictures, &IslandSettings::islandWebPictures, 0},
    {IslandPref::ClockSeconds},
    {IslandPref::ClockWeekday, &IslandSettings::clockWeekday, 1},
    {IslandPref::ClockDate, &IslandSettings::clockDate, 1},
    {IslandPref::ClockYear, &IslandSettings::clockYear, 0},
    {IslandPref::FreeDrag, &IslandSettings::islandFreeDrag, 0},
    {IslandPref::VerticalSides, &IslandSettings::islandVerticalSides, 1},
    {IslandPref::ClockCenter, &IslandSettings::islandClockCenter, 0},
    {IslandPref::Power, &IslandSettings::islandPower, 0},
    {IslandPref::OwnNotifications, &IslandSettings::islandOwnsNotifications, 0},
    {IslandPref::PanelsFollow, &IslandSettings::islandPanelsFollow, 0},
    {IslandPref::ThemeButton, &IslandSettings::islandThemeButton, 0},
    {IslandPref::UsageCpu, &IslandSettings::usageCpu, 0},
    {IslandPref::UsageRam, &IslandSettings::usageRam, 0},
    {IslandPref::UsageVram, &IslandSettings::usageVram, 0},
    {IslandPref::Microphone, &IslandSettings::islandMicrophone, 0},
    {IslandPref::Holidays, &IslandSettings::calendarHolidays, 0},
    {IslandPref::Notes, &IslandSettings::islandNotes, 0},
    {IslandPref::Tasks, &IslandSettings::islandTasks, 0},
    {IslandPref::Shortcuts, &IslandSettings::islandShortcuts, 0},
    {IslandPref::Weather, &IslandSettings::islandWeather, 0},
    {IslandPref::Updates, &IslandSettings::islandUpdates, 0},
    {IslandPref::Animations},
    {IslandPref::FollowMouse, &IslandSettings::islandFollowMouse, 0},
    {IslandPref::Profiles, &IslandSettings::islandProfiles, 0},
    {IslandPref::AutoHide, &IslandSettings::islandAutoHide, 0},
    {IslandPref::AllMonitors, &IslandSettings::islandAllMonitors, 0},
    {IslandPref::VolumePercent, &IslandSettings::islandVolumePercent, 0},
    {IslandPref::BatteryPercent, &IslandSettings::islandBatteryPercent, 0},
    {IslandPref::Brightness, &IslandSettings::islandBrightness, 0},
    {IslandPref::Clipboard, &IslandSettings::islandClipboard, 0},
    {IslandPref::Frosted, &IslandSettings::islandFrosted, 0},
    {IslandPref::DateOrder, &IslandSettings::clockDateOrder, 0, 3},
    {IslandPref::MonthNumber, &IslandSettings::clockMonthNumber, 0},
    {IslandPref::InputMethod, &IslandSettings::islandInputMethod, 0},
    {IslandPref::Privacy, &IslandSettings::islandPrivacy, 0},
    {IslandPref::UsbDrives, &IslandSettings::islandUsbDrives, 1},
    {IslandPref::UsbNotify, &IslandSettings::islandUsbNotify, 1},
    {IslandPref::ClockFormat, &IslandSettings::clockFormat, 0, 2},
    {IslandPref::TrayStyle, &IslandSettings::islandTrayStyle, 0, 2},
    {IslandPref::WindowColor, &IslandSettings::islandWindowColor, 0},
    {IslandPref::Folders, &IslandSettings::islandFolders, 0},
    {IslandPref::Wallpaper, &IslandSettings::islandWallpaper, 0},
    {IslandPref::WallpaperTransition, &IslandSettings::wallpaperTransition, 1,
     (int)WallpaperTransition::Count - 1},
    {IslandPref::Desktops, &IslandSettings::islandDesktops, 0},
    {IslandPref::ActionNetwork},
    {IslandPref::ActionBluetooth},
    {IslandPref::ActionNightLight},
    {IslandPref::ActionHotspot},
    {IslandPref::ActionAirplane},
    {IslandPref::ActionProject},
    {IslandPref::ActionCast},
    {IslandPref::ActionCaptions},
    {IslandPref::ActionAccessibility},
    {IslandPref::ActionScreenshot},
    {IslandPref::ActionLock},
    {IslandPref::ActionEmoji},
    {IslandPref::ActionClipboard},
    {IslandPref::ActionTaskManager},
    {IslandPref::ActionCalculator},
    {IslandPref::ActionExplorer},
    {IslandPref::ShortcutNotifications, &IslandSettings::islandWinN, 0},
    {IslandPref::ShortcutControl, &IslandSettings::islandWinA, 0},
    {IslandPref::Notches, &IslandSettings::islandNotches, 0, kMaxNotches},
    {IslandPref::NotchEach, &IslandSettings::islandNotchEach, 0},
    {IslandPref::GroupApps, &IslandSettings::islandGroupApps, 1},
    {IslandPref::ActionKomorebi},
    {IslandPref::KomorebiWhkd, &IslandSettings::komorebiWhkd, 0},
    {IslandPref::KomorebiMasir, &IslandSettings::komorebiMasir, 0},
    {IslandPref::ScreenshotFolder, &IslandSettings::islandScreenshotFolder, 0},
    {IslandPref::MediaWheel, &IslandSettings::islandMediaWheel, 0},
    {IslandPref::MediaMarquee, &IslandSettings::islandMediaMarquee, 0},
    {IslandPref::NotificationApps, &IslandSettings::islandApps, 1},
    {IslandPref::KomorebiLayout, &IslandSettings::komorebiLayout, 0},
    {IslandPref::FocusedApp, &IslandSettings::islandFocusedApp, 0},
    {IslandPref::KomorebiHideEmpty, &IslandSettings::komorebiHideEmpty, 1},
    {IslandPref::FolderDrag, &IslandSettings::islandFolderDrag, 0,
     kFolderDragAskAlways},
    {IslandPref::LiquidGlass, &IslandSettings::islandLiquidGlass, 0},
    {IslandPref::Tips, &IslandSettings::islandTips, 1},
    {IslandPref::HoverHighlight, &IslandSettings::islandHoverHighlight, 1},
    {IslandPref::MinimizeButton, &IslandSettings::islandMinimizeButton, 1},
    {IslandPref::BarCorners, &IslandSettings::islandBarCorners, 0},
    {IslandPref::GlassTranslucent, &IslandSettings::islandGlassTranslucent, 0},
    {IslandPref::Clock, &IslandSettings::islandClock, 1},
    {IslandPref::ActionShowDesktop},
    {IslandPref::MinimizeKey, &IslandSettings::islandMinimizeKey, 0},
    {IslandPref::NetSpeed, &IslandSettings::islandNetSpeed, 0},
    {IslandPref::WorldClocks, &IslandSettings::islandWorldClocks, 0},
    {IslandPref::Countdown, &IslandSettings::islandCountdown, 0},
    {IslandPref::RecycleBin, &IslandSettings::islandRecycleBin, 0},
    {IslandPref::ActionOnScreenKeyboard},
    {IslandPref::StatusNotices, &IslandSettings::islandStatusNotices, 0},
    {IslandPref::FoldApps, &IslandSettings::islandFoldApps, 0},
    {IslandPref::Timer, &IslandSettings::islandTimer, 0},
    {IslandPref::Visualizer, &IslandSettings::islandVisualizer, 0},
    {IslandPref::CountdownEvents, &IslandSettings::islandCountdownEvents, 1},
    {IslandPref::CountdownAlarms, &IslandSettings::islandCountdownAlarms, 1},
    {IslandPref::CountdownTimer, &IslandSettings::islandCountdownTimer, 1},
    {IslandPref::CountdownPomodoro, &IslandSettings::islandCountdownPomodoro,
     1},
    {IslandPref::DownloadFill, &IslandSettings::islandDownloadFill, 0},
    {IslandPref::ChargeFill, &IslandSettings::islandChargeFill, 0},
    {IslandPref::FillColor, &IslandSettings::islandFillColor, 0, 3},
    {IslandPref::FillOwnColor, &IslandSettings::islandFillOwnColor, 0x30D158,
     kPrefColor},
    {IslandPref::FillCopyColor, &IslandSettings::islandFillCopyColor, 1, 3},
    {IslandPref::FillCopyOwnColor, &IslandSettings::islandFillCopyOwnColor,
     0x0A84FF, kPrefColor},
    {IslandPref::FillChargeColor, &IslandSettings::islandFillChargeColor, 0, 3},
    {IslandPref::FillChargeOwnColor, &IslandSettings::islandFillChargeOwnColor,
     0x30D158, kPrefColor},
    {IslandPref::FillStyle, &IslandSettings::islandFillStyle, 1, 2},
    {IslandPref::Lyrics, &IslandSettings::islandLyrics, 0},
    {IslandPref::LyricsSize, &IslandSettings::islandLyricsSize, 1, 2},
    {IslandPref::LyricsColor, &IslandSettings::islandLyricsColor, 0, 2},
    {IslandPref::LyricsOwnColor, &IslandSettings::islandLyricsOwnColor,
     0x64D2FF, kPrefColor},
    {IslandPref::LyricsInTitle, &IslandSettings::islandLyricsInTitle, 0},
    {IslandPref::VisualizerColor, &IslandSettings::islandVisualizerColor, 0, 4},
    {IslandPref::VisualizerOwnColor, &IslandSettings::islandVisualizerOwnColor,
     0x64D2FF, kPrefColor},
    {IslandPref::RecycleMinSize, &IslandSettings::islandRecycleMinSize, 0,
     (int)std::size(kRecycleMinMegabytes) - 1},
    {IslandPref::LyricsWidth, &IslandSettings::islandLyricsWidth,
     kLyricsWidthFollows, (int)std::size(kLyricsMaxWidths) - 1},
    {IslandPref::VisualizerSmooth, &IslandSettings::islandVisualizerSmooth, 0},
    {IslandPref::WhatsNewNotice, &IslandSettings::islandWhatsNewNotice, 1},
    {IslandPref::WeatherUnit, &IslandSettings::weatherUnit, 0, 2},
    {IslandPref::NotchOpen, &IslandSettings::islandNotchOpen, 0, 3},
    {IslandPref::IconPack, &IslandSettings::islandIconPack, kIconPackWindows,
     kIconPacks - 1},
    {IslandPref::IconColors, &IslandSettings::islandIconColors, 0, 1},
    {IslandPref::CapsLock, &IslandSettings::islandCapsLock, 0},
    {IslandPref::HideWhen, &IslandSettings::islandHideWhen, 0, 2},
    {IslandPref::LineFade, &IslandSettings::islandLineFade, 0,
     (int)std::size(kLineFadeSeconds) - 1},
    {IslandPref::HideClock, &IslandSettings::islandHideClock, 0},
    {IslandPref::PillNotches, &IslandSettings::islandPillNotches, 0,
     kMaxNotches},
    {IslandPref::BarClear, &IslandSettings::islandBarClear, 0},
    {IslandPref::AiUsage, &IslandSettings::islandAiUsage, 0},
    {IslandPref::AiClaude, &IslandSettings::islandAiClaude, 1},
    {IslandPref::AiCodex, &IslandSettings::islandAiCodex, 1},
    {IslandPref::FocusedTitle, &IslandSettings::islandFocusedTitle, 0},
    {IslandPref::WeatherCards, &IslandSettings::islandWeatherCards, 0},
    {IslandPref::CalendarBigDay, &IslandSettings::islandCalendarBigDay, 0},
    {IslandPref::Commands, &IslandSettings::islandCommands, 0},
    {IslandPref::BarSide, &IslandSettings::islandBarSide, 0, 2},
    {IslandPref::BarInnerCorners, &IslandSettings::islandBarInnerCorners, 0,
     (int)std::size(kBarInnerCornerRadii) - 1},
    {IslandPref::DndSilent, &IslandSettings::islandDndSilent, 0},
    {IslandPref::BannerSize, &IslandSettings::islandBannerSize,
     kBannerSizeNormal, (int)std::size(kBannerSizes) - 1},
    {IslandPref::BannerWidth, &IslandSettings::islandBannerWidth,
     kBannerWidthNormal, (int)std::size(kBannerWidths) - 1},
    {IslandPref::BannerCorners, &IslandSettings::islandBannerCorners, 0,
     (int)std::size(kBannerCornerShares) - 1},
    {IslandPref::BannerPlace, &IslandSettings::islandBannerPlace, 0,
     kBannerPlaces - 1},
    {IslandPref::DownloadStalled, &IslandSettings::islandDownloadStalled, 1},
    {IslandPref::FolderThumbnails, &IslandSettings::islandFolderThumbnails, 1},
    {IslandPref::Shelf, &IslandSettings::islandShelf, 0},
    {IslandPref::ShelfLimit, &IslandSettings::islandShelfLimit,
     kShelfLimitNormal, (int)std::size(kShelfLimits) - 1},
    {IslandPref::TimerLine, &IslandSettings::islandTimerLine, 1},
    {IslandPref::LineClick, &IslandSettings::islandLineClick, 0, 1},
    {IslandPref::ExternalBrightness, &IslandSettings::islandExternalBrightness,
     1},
    {IslandPref::GlassLight, &IslandSettings::islandGlassLight, 0},
    {IslandPref::Eyes, &IslandSettings::islandEyes, 0},
    {IslandPref::EyeTheme, &IslandSettings::islandEyeTheme, 0,
     (int)std::size(kEyeThemes) - 1},
    {IslandPref::EyeShape, &IslandSettings::islandEyeShape, 0,
     (int)std::size(kEyeShapes) - 1},
    {IslandPref::ActionTouchKeyboard},
    {IslandPref::ActionWindowsSettings},
    {IslandPref::LyricsIcon, &IslandSettings::islandLyricsIcon, 0},
    {IslandPref::ArrowPins, &IslandSettings::islandArrowPins, 0},
    {IslandPref::ZoneAsPill, &IslandSettings::islandZoneAsPill, 0},
    {IslandPref::MediaAlways, &IslandSettings::islandMediaAlways, 0},
    {IslandPref::MediaPlayOnly, &IslandSettings::islandMediaPlayOnly, 0},
    {IslandPref::BarFixedSides, &IslandSettings::islandBarFixedSides, 0},
    {IslandPref::PowerSleep, &IslandSettings::islandPowerSleep, 1},
    {IslandPref::PowerHibernate, &IslandSettings::islandPowerHibernate, 1},
    {IslandPref::PowerRestart, &IslandSettings::islandPowerRestart, 1},
    {IslandPref::PowerShutDown, &IslandSettings::islandPowerShutDown, 1},
    {IslandPref::PowerLock, &IslandSettings::islandPowerLock, 1},
    {IslandPref::PowerSignOut, &IslandSettings::islandPowerSignOut, 1},
    {IslandPref::PowerConfirm, &IslandSettings::islandPowerConfirm, 1},
    {IslandPref::ClickThroughKey, &IslandSettings::islandClickThroughKey, 0},
    {IslandPref::OverFullscreen, &IslandSettings::islandOverFullscreen, 0},
    {IslandPref::CalendarEvents, &IslandSettings::islandCalendarEvents, 1},
    {IslandPref::BarAlign, &IslandSettings::islandBarAlign, 0, 3},
    {IslandPref::HoverOpen, &IslandSettings::islandHoverOpen, 0},
    {IslandPref::NotchHideEmpty, &IslandSettings::islandNotchHideEmpty, 0},
    {IslandPref::BannerMarquee, &IslandSettings::islandBannerMarquee, 0},
    {IslandPref::ActionStartMenuKeys},
    {IslandPref::BatteryRing, &IslandSettings::islandBatteryRing, 0, 2},
    {IslandPref::BarClearDesktop, &IslandSettings::islandBarClearDesktop, 0},
    {IslandPref::HideClockEdge, &IslandSettings::islandHideClockEdge, 0},
    {IslandPref::OrderDrag, &IslandSettings::islandOrderDrag, 1},
    {IslandPref::Launcher, &IslandSettings::islandLauncher, 0},
    {IslandPref::MediaCoverOnly, &IslandSettings::islandMediaCoverOnly, 0},
    {IslandPref::MediaStyle, &IslandSettings::islandMediaStyle, 0,
     kMediaStyles - 1},
    {IslandPref::NoticeCharger, &IslandSettings::islandNoticeCharger, 1},
    {IslandPref::NoticeLowBattery, &IslandSettings::islandNoticeLowBattery, 1},
    {IslandPref::NoticeBluetooth, &IslandSettings::islandNoticeBluetooth, 1},
    {IslandPref::NoticeDnd, &IslandSettings::islandNoticeDnd, 1},
    {IslandPref::NoticeDesktop, &IslandSettings::islandNoticeDesktop, 0},
    {IslandPref::BellWindows, &IslandSettings::islandBellWindows, 0},
    {IslandPref::WorldClocksInClock, &IslandSettings::islandWorldClocksInClock,
     0},
    {IslandPref::WeatherIcons, &IslandSettings::islandWeatherIcons, 0, 3},
    {IslandPref::VlcTitle, &IslandSettings::islandVlcTitle, 0},
    {IslandPref::MusicLine, &IslandSettings::islandMusicLine, 0},
    {IslandPref::UsageGpu, &IslandSettings::usageGpu, 0},
    {IslandPref::UsageGpuTemp, &IslandSettings::usageGpuTemp, 0},
    {IslandPref::BatteryChargeColor, &IslandSettings::islandBatteryChargeColor,
     0, 3},
    {IslandPref::BatteryChargeOwnColor,
     &IslandSettings::islandBatteryChargeOwnColor, 0x30D158, kPrefColor},
    {IslandPref::SongNotice, &IslandSettings::islandSongNotice, 0},
    {IslandPref::MediaWheelReverse, &IslandSettings::islandMediaWheelReverse,
     0},
    {IslandPref::BannerClickOutside, &IslandSettings::islandBannerClickOutside,
     0},
    {IslandPref::BarAutoHide, &IslandSettings::islandBarAutoHide, 0},
    {IslandPref::GlazeHideEmpty, &IslandSettings::islandGlazeHideEmpty, 0},
    {IslandPref::Pet, &IslandSettings::islandPet, 0},
    {IslandPref::PetLine, &IslandSettings::islandPetLine, 1},
    {IslandPref::LiveActivities, &IslandSettings::islandLiveActivities, 0},
    {IslandPref::ActivityNotices, &IslandSettings::islandActivityNotices, 0},
    {IslandPref::ActivityCards, &IslandSettings::islandActivityCards, 0},
    {IslandPref::PetColor, &IslandSettings::islandPetColor, 0,
     kPetColorChoices - 1},
    {IslandPref::PetOwnColor, &IslandSettings::islandPetOwnColor, 0x3FD0C9,
     kPrefColor},
    {IslandPref::PetPersonality, &IslandSettings::islandPetPersonality, 1, 2},
    {IslandPref::PetBusyLimit, &IslandSettings::islandPetBusyLimit,
     kPetBusyDefault, kPetBusyMax, kPetBusyMin},
    {IslandPref::PetSize, &IslandSettings::islandPetSize, kPetSizeDefault,
     kPetSizeMax, kPetSizeMin},
    {IslandPref::PetMoodColor, &IslandSettings::islandPetMoodColor, 1},
    {IslandPref::PetFollow, &IslandSettings::islandPetFollow, 1},
    {IslandPref::PetDance, &IslandSettings::islandPetDance, 1},
    {IslandPref::PetReacts, &IslandSettings::islandPetReacts, 1},
    {IslandPref::PetLeak, &IslandSettings::islandPetLeak, 0},
    {IslandPref::PetCarePace, &IslandSettings::islandPetCarePace, 0,
     kPetCarePaces - 1},
    {IslandPref::PetCare, &IslandSettings::islandPetCare, 0},
    {IslandPref::PetGames, &IslandSettings::islandPetGames, 1},
    {IslandPref::PetSoundVolume, &IslandSettings::islandPetSoundVolume,
     kPetSoundVolumeDefault, kPetSoundVolumeMax, kPetSoundVolumeMin},
    {IslandPref::PetSounds, &IslandSettings::islandPetSounds, 0},
    {IslandPref::PetGlow, &IslandSettings::islandPetGlow, 1},
    {IslandPref::PetReactAll, &IslandSettings::islandPetReactAll, 1},
    {IslandPref::PetReactNotify, &IslandSettings::islandPetReactNotify, 1},
    {IslandPref::PetReactFiles, &IslandSettings::islandPetReactFiles, 1},
    {IslandPref::PetReactDownload, &IslandSettings::islandPetReactDownload, 1},
    {IslandPref::PetReactScreenshot, &IslandSettings::islandPetReactScreenshot,
     1},
    {IslandPref::PetReactVolume, &IslandSettings::islandPetReactVolume, 1},
    {IslandPref::PetReactUsb, &IslandSettings::islandPetReactUsb, 1},
    {IslandPref::PetReactCharger, &IslandSettings::islandPetReactCharger, 1},
    {IslandPref::PetReactWifiDown, &IslandSettings::islandPetReactWifiDown, 1},
    {IslandPref::PetReactWifiUp, &IslandSettings::islandPetReactWifiUp, 1},
    {IslandPref::PetReactSong, &IslandSettings::islandPetReactSong, 1},
    {IslandPref::PetReactPomodoro, &IslandSettings::islandPetReactPomodoro, 1},
    {IslandPref::PetReactReminder, &IslandSettings::islandPetReactReminder, 1},
    {IslandPref::NumLock, &IslandSettings::islandNumLock, 0},
    {IslandPref::UsageCpuTemp, &IslandSettings::usageCpuTemp, 0},
    {IslandPref::MediaPanelVolume, &IslandSettings::islandMediaPanelVolume, 1},
    {IslandPref::MediaPanelPillSwitches,
     &IslandSettings::islandMediaPanelPillSwitches, 1},
    {IslandPref::TimerFill, &IslandSettings::islandTimerFill, 0},
    {IslandPref::TimerFillOnly, &IslandSettings::islandTimerFillOnly, 0},
    {IslandPref::TaskDates, &IslandSettings::islandTaskDates, 0},
    {IslandPref::CalendarTasks, &IslandSettings::islandCalendarTasks, 0},
    {IslandPref::CopyCodes, &IslandSettings::islandCopyCodes, 0},
    {IslandPref::PetAskPlay, &IslandSettings::islandPetAskPlay, 1},
    {IslandPref::AiCustom, &IslandSettings::islandAiCustom, 0},
    {IslandPref::ViceColors, &IslandSettings::islandViceColors, 0,
     kViceColorChoices - 1},
    {IslandPref::ViceOwnColor, &IslandSettings::islandViceOwnColor, 0xFF4FA3,
     kPrefColor},
    {IslandPref::ViceFlow, &IslandSettings::islandViceFlow, 0},
    {IslandPref::ViceSpeed, &IslandSettings::islandViceSpeed,
     kViceSliderDefault, kViceSliderMax, kViceSliderMin},
    {IslandPref::ViceStrength, &IslandSettings::islandViceStrength,
     kViceSliderDefault, kViceSliderMax, kViceSliderMin},
    {IslandPref::ViceBlack, &IslandSettings::islandViceBlack, 0},
    {IslandPref::ViceOwnBack, &IslandSettings::islandViceOwnBack, 0},
    {IslandPref::VicePause, &IslandSettings::islandVicePause, 1},
    {IslandPref::BannerTime, &IslandSettings::islandBannerTime,
     kBannerTimeNormal, (int)std::size(kBannerTimes) - 1},
    {IslandPref::NoticeBluetoothLow, &IslandSettings::islandNoticeBluetoothLow,
     0},
    {IslandPref::LauncherKey, &IslandSettings::islandLauncherKey, 0},
    {IslandPref::BannerApart, &IslandSettings::islandBannerApart, 0},
    {IslandPref::MediaTimesAlways, &IslandSettings::islandMediaTimesAlways, 0},
    {IslandPref::MediaTotalTime, &IslandSettings::islandMediaTotalTime, 0},
    {IslandPref::WeekdayFull, &IslandSettings::clockWeekdayFull, 0},
    {IslandPref::BrightnessStep, &IslandSettings::islandBrightnessStep,
     kBrightnessStepNormal, (int)std::size(kBrightnessSteps) - 1},
    {IslandPref::ActionPages, &IslandSettings::islandActionPages, 0},
    {IslandPref::PetRoom, &IslandSettings::islandPetRoom, kPetRoomDefault,
     kPetRoomMax, kPetRoomMin},
    {IslandPref::AiPillLimit, &IslandSettings::islandAiPillLimit,
     kAiPillTighter, kAiPillLimits - 1},
    {IslandPref::AiPillShows, &IslandSettings::islandAiPillShows, 0,
     kAiPillShowings - 1},
    {IslandPref::PetLineShift, &IslandSettings::islandPetLineShift,
     kPetLineShiftDefault, kPetLineShiftMax, kPetLineShiftMin},
    {IslandPref::ToothlessEyes, &IslandSettings::islandToothlessEyes, 0},
    {IslandPref::ToothlessPet, &IslandSettings::islandToothlessPet, 0},
    {IslandPref::ToothlessEyeTheme, &IslandSettings::islandToothlessEyeTheme, 0,
     (int)std::size(kEyeThemes) - 1},
    {IslandPref::ToothlessBody, &IslandSettings::islandToothlessBody, 0,
     kToothlessBodies - 1},
    {IslandPref::ToothlessPetColor, &IslandSettings::islandToothlessPetColor, 0,
     kPetColorChoices - 1},
    {IslandPref::ToothlessPetOwnColor, &IslandSettings::islandToothlessPetOwnColor,
     0x3FD0C9, kPrefColor},
    {IslandPref::ToothlessPetPersonality,
     &IslandSettings::islandToothlessPetPersonality, 1, 2},
    {IslandPref::ToothlessPetBusyLimit,
     &IslandSettings::islandToothlessPetBusyLimit, kPetBusyDefault, kPetBusyMax,
     kPetBusyMin},
    {IslandPref::ToothlessPetSize, &IslandSettings::islandToothlessPetSize,
     kPetSizeDefault, kPetSizeMax, kPetSizeMin},
    {IslandPref::ToothlessPetMoodColor, &IslandSettings::islandToothlessPetMoodColor,
     1},
    {IslandPref::ToothlessPetFollow, &IslandSettings::islandToothlessPetFollow, 1},
    {IslandPref::ToothlessPetDance, &IslandSettings::islandToothlessPetDance, 1},
    {IslandPref::ToothlessPetReacts, &IslandSettings::islandToothlessPetReacts, 1},
    {IslandPref::ToothlessPetLeak, &IslandSettings::islandToothlessPetLeak, 0},
    {IslandPref::ToothlessPetCarePace, &IslandSettings::islandToothlessPetCarePace,
     0, kPetCarePaces - 1},
    {IslandPref::ToothlessPetCare, &IslandSettings::islandToothlessPetCare, 0},
    {IslandPref::ToothlessPetGames, &IslandSettings::islandToothlessPetGames, 1},
    {IslandPref::ToothlessPetSoundVolume,
     &IslandSettings::islandToothlessPetSoundVolume, kPetSoundVolumeDefault,
     kPetSoundVolumeMax, kPetSoundVolumeMin},
    {IslandPref::ToothlessPetSounds, &IslandSettings::islandToothlessPetSounds, 0},
    {IslandPref::ToothlessPetGlow, &IslandSettings::islandToothlessPetGlow, 1},
    {IslandPref::ToothlessPetReactAll, &IslandSettings::islandToothlessPetReactAll,
     1},
    {IslandPref::ToothlessPetReactNotify,
     &IslandSettings::islandToothlessPetReactNotify, 1},
    {IslandPref::ToothlessPetReactFiles,
     &IslandSettings::islandToothlessPetReactFiles, 1},
    {IslandPref::ToothlessPetReactDownload,
     &IslandSettings::islandToothlessPetReactDownload, 1},
    {IslandPref::ToothlessPetReactScreenshot,
     &IslandSettings::islandToothlessPetReactScreenshot, 1},
    {IslandPref::ToothlessPetReactVolume,
     &IslandSettings::islandToothlessPetReactVolume, 1},
    {IslandPref::ToothlessPetReactUsb, &IslandSettings::islandToothlessPetReactUsb,
     1},
    {IslandPref::ToothlessPetReactCharger,
     &IslandSettings::islandToothlessPetReactCharger, 1},
    {IslandPref::ToothlessPetReactWifiDown,
     &IslandSettings::islandToothlessPetReactWifiDown, 1},
    {IslandPref::ToothlessPetReactWifiUp,
     &IslandSettings::islandToothlessPetReactWifiUp, 1},
    {IslandPref::ToothlessPetReactSong, &IslandSettings::islandToothlessPetReactSong,
     1},
    {IslandPref::ToothlessPetReactPomodoro,
     &IslandSettings::islandToothlessPetReactPomodoro, 1},
    {IslandPref::ToothlessPetReactReminder,
     &IslandSettings::islandToothlessPetReactReminder, 1},
    {IslandPref::ToothlessPetRoom, &IslandSettings::islandToothlessPetRoom,
     kPetRoomDefault, kPetRoomMax, kPetRoomMin},
    {IslandPref::ToothlessPetLineShift,
     &IslandSettings::islandToothlessPetLineShift, kPetLineShiftDefault,
     kPetLineShiftMax, kPetLineShiftMin},
    {IslandPref::ToothlessPetAskPlay, &IslandSettings::islandToothlessPetAskPlay,
     1},
    {IslandPref::ToothlessPetEyes, &IslandSettings::islandToothlessPetEyes, 1},
};
static_assert(std::size(kPrefFields) ==
              sizeof(kIslandPrefs) / sizeof(kIslandPrefs[0]));
constexpr bool PrefFieldsInOrder() {
    for (int i = 0; i < (int)std::size(kPrefFields); i++) {
        if ((int)kPrefFields[i].pref != i) {
            return false;
        }
    }
    return true;
}
static_assert(PrefFieldsInOrder());

// The option's value put in its field, as when it's chosen: false for one
// without a field.
bool PutPrefField(IslandPref pref, int value) {
    const PrefField& field = kPrefFields[(int)pref];
    if (field.flag) {
        g_settings.*field.flag = value != 0;
    } else if (field.number) {
        g_settings.*field.number =
            field.max == kPrefColor ? value & 0xFFFFFF
                                    : std::clamp(value, field.min, field.max);
    }
    return field.flag || field.number;
}

// An option's value put in memory only: its field (the icons drawn again
// with another pack or its colors), or its control center's button.
void PutIslandPref(IslandPref pref, int value) {
    if (!PutPrefField(pref, value)) {
        SetPillActionBit(pref, value != 0);
    } else if (pref == IslandPref::IconPack ||
               pref == IslandPref::IconColors) {
        g_iconLook++;
    }
}

int GetIslandPref(IslandPref pref) {
    const PrefField& field = kPrefFields[(int)pref];
    if (field.flag) {
        return g_settings.*field.flag;
    }
    if (field.number) {
        return g_settings.*field.number;
    }
    switch (pref) {
        case IslandPref::Bar:
            return g_settings.islandBar ? 1 : g_settings.islandReserve ? 2 : 0;
        case IslandPref::Theme:
            return g_themeIndex;
        case IslandPref::MediaButtons:
            return g_mediaButtonsInPill;
        case IslandPref::MediaTitle:
            return g_mediaTitleInPill;
        case IslandPref::Banner:
            return g_bannerEnabled;
        case IslandPref::BannerMinimized:
            return g_bannerWhenMinimized;
        case IslandPref::ClockSeconds:
            return ClockShowsSeconds();
        case IslandPref::Animations:
            return g_animationChoice.on;
        // (The control center's buttons: bits of pillActions.)
        default:
            return (g_settings.pillActions >> PillActionIndex(pref)) & 1;
    }
}

void SetIslandPlace(const std::wstring& appId, double x, double y) {
    IslandPlace* place = appId.empty() ? &g_islandPlace : FindAppPlace(appId);
    if (!place) {
        return;
    }
    place->x = std::clamp(x, 0.0, 1.0);
    place->y = std::clamp(y, 0.0, 1.0);
    SavePlaces();
    ShowPlacesChanged(false);
}

// The icon pack's folder chosen (empty: Windows' icons), kept in the
// profile; every island drawn again with it.
void SetIconFolder(std::wstring folder) {
    // (A drive's root keeps its backslash.)
    while (folder.size() > 3 && folder.back() == L'\\') {
        folder.pop_back();
    }
    if (folder == g_iconFolder) {
        return;
    }
    g_iconFolder = folder;
    g_iconLook++;
    StoreProfileString(L"islandIconFolder", folder.c_str());
    ShowPrefsChanged();
}

// The island's font (`which` 0) or the clock's (1) chosen (empty: Windows'
// / the island's), kept in the profile; every island and its open
// panels drawn again with it.
void SetUiFont(int which, std::wstring family) {
    std::wstring& font = which == 0 ? g_textFont : g_clockFont;
    if (family == font) {
        return;
    }
    font = family;
    StoreProfileString(which == 0 ? L"islandTextFont" : L"islandClockFont",
                       family.c_str());
    if (g_island && !g_applyingProfile) {
        ForEachIsland([&](Island& island) {
            island.OnPreferencesChanged();
            island.ReformatPanels();
        });
    }
}

// Faísca's name typed (islandPetName: at most kPetNameMax characters, none
// is "Faísca"), kept in the profile; every island drawn again with it.
void SetPetName(std::wstring name) {
    KeepOneLine(name);
    const std::wstring kept =
        name.find_first_not_of(L" \t") == std::wstring::npos
            ? std::wstring()
            : PetNameOf(name);
    if (kept == g_settings.islandPetName) {
        return;
    }
    g_settings.islandPetName = kept;
    StoreProfileString(L"islandPetName", kept.c_str());
    ShowPrefsChanged();
}

// Toothless' pet's name typed (islandToothlessPetName: at most
// kPetNameMax characters, none is "Toothless"), kept in the profile; every
// island drawn again with it.
void SetToothlessPetName(std::wstring name) {
    KeepOneLine(name);
    const std::wstring kept =
        name.find_first_not_of(L" \t") == std::wstring::npos
            ? std::wstring()
            : PetNameOf(name);
    if (kept == g_settings.islandToothlessPetName) {
        return;
    }
    g_settings.islandToothlessPetName = kept;
    StoreProfileString(L"islandToothlessPetName", kept.c_str());
    ShowPrefsChanged();
}

// The pictures and colors chosen for single icons kept in the profile, and
// every island drawn again with them.
void StoreIconFiles(const std::vector<std::pair<WCHAR, std::wstring>>& files,
                    const std::vector<std::pair<WCHAR, int>>& colors) {
    g_iconFiles = DecodeIconFiles(EncodeIconFiles(files, colors));
    g_iconLook++;
    StoreProfileString(L"islandIconFiles", g_iconFiles.text.c_str());
    ShowPrefsChanged();
}

// A picture chosen for one icon (empty: the pack's again), kept in the
// profile; every island drawn again with it.
void SetIconFile(WCHAR glyph, const std::wstring& path) {
    auto files = g_iconFiles.files;
    std::erase_if(files,
                  [&](const auto& file) { return file.first == glyph; });
    if (!path.empty()) {
        files.push_back({glyph, path});
    }
    StoreIconFiles(files, g_iconFiles.colors);
}

// A color chosen for one icon (0xRRGGBB; -1: the island's again), kept in
// the profile beside the pictures; every island drawn again with it.
void SetIconColor(WCHAR glyph, int color) {
    auto colors = g_iconFiles.colors;
    std::erase_if(colors,
                  [&](const auto& own) { return own.first == glyph; });
    if (color >= 0) {
        colors.push_back({glyph, color & 0xFFFFFF});
    }
    StoreIconFiles(g_iconFiles.files, colors);
}

// The island's texts in another language (see g_textLanguage), for every
// island: they're kept in many places, so it starts again with them.
void SetTextLanguage(int choice) {
    choice = std::clamp(choice, 0, kTextLanguages);
    if (choice == g_textLanguage) {
        return;
    }
    g_textLanguage = choice;
    Wh_SetIntValue(L"islandLanguage", choice);
    RestartIslandSoon();
}

void SetCustomColor(int color, int value) {
    if (color < 0 || color >= kCustomColors) {
        return;
    }
    g_customColors[color] = value & 0xFFFFFF;
    StoreProfileInt(kCustomColorKeys[color], g_customColors[color]);
    // Chosen: the custom colors are the ones shown (with the Vice theme,
    // under its neon: see islandViceOwnBack).
    if (ViceThemeOn()) {
        if (!g_settings.islandViceOwnBack) {
            SetIslandPref(IslandPref::ViceOwnBack, 1);
            return;
        }
    } else if (g_themeIndex != (int)ThemeId::Custom) {
        SetIslandPref(IslandPref::Theme, (int)ThemeId::Custom);
        return;
    }
    ApplyThemeIndex(true);
    StartIslandAnimation();
    ShowPrefsChanged();
}

// Changed in the island (its thread): kept, and shown right away.
void SetIslandPref(IslandPref pref, int value) {
    // What every island shares is the main island's, also when changed on
    // one showing a profile of its own (they all take it again).
    if (Island* main = MainIsland();
        IsSharedPref(pref) && OwnLookShown() && main && main != g_island) {
        g_island->SaveOwnProfile();
        {
            IslandScope scope(main);
            SetIslandPref(pref, value);
        }
        ForEachIsland(&Island::RefreshLook);
        return;
    }
    if (const PCWSTR key = kIslandPrefs[(int)pref].key) {
        StoreProfileInt(key, value);
    }
    const bool on = value != 0;
    switch (pref) {
        case IslandPref::Animations: {
            AnimationChoice choice = g_animationChoice;
            choice.on = on;
            SetAnimationChoice(choice, true);
            StartIslandAnimation();
            return;
        }
        case IslandPref::FollowMouse:
            g_settings.islandFollowMouse = on;
            if (g_island) {
                ForEachIsland(
                    [&](Island& island) { island.OnMonitorChoiceChanged(); });
            }
            return;
        case IslandPref::Bar:
            if (g_settings.islandBar != (value == 1) ||
                g_settings.islandReserve != (value == 2)) {
                g_settings.islandBar = value == 1;
                g_settings.islandReserve = value == 2;
                // Another kind of window: the island starts again.
                RestartIslandSoon();
            }
            return;
        case IslandPref::Theme:
            // (The value itself: on an island showing its own look, the
            // stored theme and colors are the main island's.)
            g_themeIndex = std::clamp(value, 0, (int)ThemeId::Count - 1);
            ApplyThemeIndex(true);
            StartIslandAnimation();
            break;
        // (The colors blend into them, like into another theme.)
        case IslandPref::ViceColors:
        case IslandPref::ViceOwnColor:
        case IslandPref::ViceFlow:
        case IslandPref::ViceBlack:
        case IslandPref::ViceOwnBack:
        case IslandPref::VicePause:
            PutIslandPref(pref, value);
            ApplyThemeIndex(true);
            StartIslandAnimation();
            break;
        case IslandPref::Tray:
            g_settings.islandTray = on;
            // Explorer asks the apps for their icons if it hasn't yet.
            if (on && g_island) {
                g_island->SayHello();
            }
            break;
        case IslandPref::MediaButtons:
            g_settings.islandMediaButtons = on;
            g_mediaButtonsInPill = on;
            break;
        case IslandPref::MediaTitle:
            g_mediaTitleInPill = on;
            break;
        case IslandPref::Banner:
            g_settings.islandBanner = on;
            g_bannerEnabled = on;
            break;
        case IslandPref::BannerMinimized:
            g_settings.islandBannerMinimized = on;
            g_bannerWhenMinimized = on;
            break;
        case IslandPref::ClockSeconds:
            g_settings.clockSeconds = on;
            break;
        case IslandPref::ExternalBrightness:
            // After Windows stopped during a call (g_ddcCrashed), a profile
            // or a backup put back keeps it off; the user turning it on here
            // brings it back.
            if (on && g_ddcCrashed) {
                if (g_applyingProfile) {
                    StoreProfileInt(L"islandExternalBrightness", 0);
                    break;
                }
                g_ddcCrashed = false;
                Wh_SetIntValue(L"ddcCrashed", 0);
            }
            g_settings.islandExternalBrightness = on;
            // (The monitors' lists read so far are old: read again.)
            if (g_externalBrightness.exchange(on) != on && g_island) {
                ForEachIsland(&Island::ReloadBrightness);
            }
            break;
        case IslandPref::WindowColor:
            if (g_settings.islandWindowColor != on) {
                g_settings.islandWindowColor = on;
                ApplyThemeIndex(true);
                // (Read now: no island may have followed it so far.)
                if (Island* main = MainIsland(); on && main) {
                    main->ReadWindowColor();
                }
            }
            break;
        case IslandPref::Notches:
            if (g_settings.islandNotches != value) {
                g_settings.islandNotches = std::clamp(value, 0, kMaxNotches);
                // Islands made or gone: they start again.
                RestartIslandSoon();
            }
            return;
        case IslandPref::PillNotches:
            if (g_settings.islandPillNotches != value) {
                g_settings.islandPillNotches =
                    std::clamp(value, 0, kMaxNotches);
                RestartIslandSoon();
            }
            return;
        case IslandPref::NotchEach:
            g_settings.islandNotchEach = on;
            if (!on && g_island) {
                ForEachIsland(&Island::MatchNotchBase);
            }
            break;
        case IslandPref::GroupApps:
            if (g_settings.islandGroupApps != on) {
                g_settings.islandGroupApps = on;
                if (g_island) {
                    ForEachIsland(&Island::RegroupUnread);
                }
            }
            break;
        case IslandPref::AllMonitors:
            if (g_settings.islandAllMonitors != on) {
                g_settings.islandAllMonitors = on;
                // Islands made or gone: they start again.
                RestartIslandSoon();
            }
            return;
        case IslandPref::OwnNotifications:
            g_settings.islandOwnsNotifications = on;
            g_dndSwitchFailed = false;
            g_dndSeenOn = false;
            UpdateWindowsQuiet(true);
            if (g_island) {
                ForEachIsland(
                    [&](Island& island) { island.OnDoNotDisturbChanged(); });
            }
            break;
        default:
            PutIslandPref(pref, value);
            break;
    }
    ShowPrefsChanged();
}

// Another order of the pill's items, chosen in its settings: the items slide
// to their new places (kept with SavePillOrder: an own look a moment after
// the last step of a drag, not at every step).
void SetPillOrder(const std::vector<PillGroup>& order) {
    if (order == g_pillOrder) {
        return;
    }
    g_pillOrder = order;
    SavePillOrder();
    if (g_island) {
        ForEachIsland([&](Island& island) { island.OnOrderChanged(); });
    }
}

////////////////////////////////////////////////////////////////////////////////
// Profiles (see IslandProfile).

