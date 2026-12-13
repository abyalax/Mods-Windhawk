#pragma once
// The island's own options, chosen in it (the control center's settings,
// from the bubble of a right click on the island) rather than in Windhawk, and kept with Wh_SetIntValue.
enum class IslandPref {
    Bar,
    Theme,
    Tray,
    TrayOpen,
    Network,
    Volume,
    Battery,
    Bell,
    Media,
    MediaButtons,
    MediaTitle,
    Banner,
    BannerMinimized,
    HideWindowsBanners,
    WebPictures,
    ClockSeconds,
    ClockWeekday,
    ClockDate,
    ClockYear,
    FreeDrag,
    VerticalSides,
    ClockCenter,
    Power,
    OwnNotifications,
    PanelsFollow,
    ThemeButton,
    UsageCpu,
    UsageRam,
    UsageVram,
    Microphone,
    Holidays,
    Notes,
    Tasks,
    Shortcuts,
    Weather,
    Updates,
    Animations,
    FollowMouse,
    Profiles,
    AutoHide,
    AllMonitors,
    VolumePercent,
    BatteryPercent,
    Brightness,
    Clipboard,
    Frosted,
    DateOrder,
    MonthNumber,
    InputMethod,
    Privacy,
    UsbDrives,
    UsbNotify,
    ClockFormat,
    TrayStyle,
    WindowColor,
    Folders,
    Wallpaper,
    WallpaperTransition,
    Desktops,
    // The control center's buttons on the pill (see kPillActions).
    ActionNetwork,
    ActionBluetooth,
    ActionNightLight,
    ActionHotspot,
    ActionAirplane,
    ActionProject,
    ActionCast,
    ActionCaptions,
    ActionAccessibility,
    ActionScreenshot,
    ActionLock,
    ActionEmoji,
    ActionClipboard,
    ActionTaskManager,
    ActionCalculator,
    ActionExplorer,
    // Win+N and Win+A open the island's notifications and control center.
    ShortcutNotifications,
    ShortcutControl,
    // The Fixed style's notches (see islandNotches).
    Notches,
    NotchEach,
    GroupApps,
    // komorebi's button on the pill (see kPillActions) and what its buttons
    // take along.
    ActionKomorebi,
    KomorebiWhkd,
    KomorebiMasir,
    ScreenshotFolder,
    MediaWheel,
    MediaMarquee,
    // The icons of the apps with notifications on the pill.
    NotificationApps,
    // komorebi's layout on the pill, and the app in focus on the monitor.
    KomorebiLayout,
    FocusedApp,
    KomorebiHideEmpty,
    // Files dragged out of the folders panel: 0 asked, 1 copied, 2 moved
    // (chosen on its own row, see kChoiceFolderDrag).
    FolderDrag,
    LiquidGlass,
    // The names under the icons and buttons (see Island::ShowTrayTip).
    Tips,
    HoverHighlight,
    MinimizeButton,
    BarCorners,
    GlassTranslucent,
    Clock,
    ActionShowDesktop,
    MinimizeKey,
    NetSpeed,
    WorldClocks,
    Countdown,
    RecycleBin,
    ActionOnScreenKeyboard,
    StatusNotices,
    FoldApps,
    Timer,
    Visualizer,
    // What "Time until the next" counts down to, and the pill filling like
    // a loading bar (downloads, the battery charging; see Island::Fill).
    CountdownEvents,
    CountdownAlarms,
    CountdownTimer,
    CountdownPomodoro,
    DownloadFill,
    ChargeFill,
    // The fill's colors, chosen on rows of their own (see kChoiceFillColor).
    FillColor,
    FillOwnColor,
    FillCopyColor,
    FillCopyOwnColor,
    FillChargeColor,
    FillChargeOwnColor,
    // Chosen on its own row (see kChoiceFillStyle).
    FillStyle,
    // Song lyrics, their size and color (rows of their own, see
    // kChoiceLyricsSize), and the line in the title's place.
    Lyrics,
    LyricsSize,
    LyricsColor,
    LyricsOwnColor,
    LyricsInTitle,
    // The audio visualizer's color (see kChoiceVisualizerColor).
    VisualizerColor,
    VisualizerOwnColor,
    // From how much in it the Recycle Bin shows (kChoiceRecycleMinSize).
    RecycleMinSize,
    // The longest a song's line gets on the pill (kChoiceLyricsWidth).
    LyricsWidth,
    VisualizerSmooth,
    WhatsNewNotice,
    // 3.0 (new ones go here, at the end, like in kIslandPrefs).
    WeatherUnit,
    NotchOpen,
    IconPack,
    IconColors,
    CapsLock,
    HideWhen,
    LineFade,
    HideClock,
    PillNotches,
    BarClear,
    AiUsage,
    AiClaude,
    AiCodex,
    FocusedTitle,
    WeatherCards,
    CalendarBigDay,
    Commands,
    BarSide,
    BarInnerCorners,
    DndSilent,
    BannerSize,
    BannerWidth,
    BannerCorners,
    BannerPlace,
    DownloadStalled,
    FolderThumbnails,
    Shelf,
    // (Chosen on its own row, see kChoiceShelfLimit.)
    ShelfLimit,
    TimerLine,
    LineClick,
    ExternalBrightness,
    GlassLight,
    // The dragon's eyes, and their colors and shape (kChoiceEyeTheme,
    // kChoiceEyeShape).
    Eyes,
    EyeTheme,
    EyeShape,
    // (Added in 3.1: after the others.)
    ActionTouchKeyboard,
    ActionWindowsSettings,
    LyricsIcon,
    ArrowPins,
    ZoneAsPill,
    MediaAlways,
    MediaPlayOnly,
    BarFixedSides,
    PowerSleep,
    PowerHibernate,
    PowerRestart,
    PowerShutDown,
    PowerLock,
    PowerSignOut,
    PowerConfirm,
    ClickThroughKey,
    OverFullscreen,
    CalendarEvents,
    BarAlign,
    HoverOpen,
    NotchHideEmpty,
    BannerMarquee,
    ActionStartMenuKeys,
    BatteryRing,
    BarClearDesktop,
    HideClockEdge,
    OrderDrag,
    Launcher,
    MediaCoverOnly,
    MediaStyle,
    NoticeCharger,
    NoticeLowBattery,
    NoticeBluetooth,
    NoticeDnd,
    NoticeDesktop,
    BellWindows,
    WorldClocksInClock,
    WeatherIcons,
    VlcTitle,
    MusicLine,
    UsageGpu,
    UsageGpuTemp,
    // The charging battery's color (see kChoiceBatteryChargeColor).
    BatteryChargeColor,
    BatteryChargeOwnColor,
    SongNotice,
    MediaWheelReverse,
    BannerClickOutside,
    BarAutoHide,
    GlazeHideEmpty,
    Pet,
    PetLine,
    LiveActivities,
    ActivityNotices,
    ActivityCards,
    // Faísca's color, own color, personality, busy limit and size (see
    // kChoicePetColor, kChoicePetPersonality, kSliderPetBusy,
    // kSliderPetSize).
    PetColor,
    PetOwnColor,
    PetPersonality,
    PetBusyLimit,
    PetSize,
    PetMoodColor,
    PetFollow,
    PetDance,
    PetReacts,
    PetLeak,
    // How fast Faísca asks (see kChoicePetCarePace).
    PetCarePace,
    PetCare,
    PetGames,
    // Faísca's volume (see kSliderPetSoundVolume).
    PetSoundVolume,
    PetSounds,
    PetGlow,
    PetReactAll,
    // PetReactNotify to PetReactReminder stay together (PetReactionPref).
    PetReactNotify,
    PetReactFiles,
    PetReactDownload,
    PetReactScreenshot,
    PetReactVolume,
    PetReactUsb,
    PetReactCharger,
    PetReactWifiDown,
    PetReactWifiUp,
    PetReactSong,
    PetReactPomodoro,
    PetReactReminder,
    NumLock,
    UsageCpuTemp,
    MediaPanelVolume,
    MediaPanelPillSwitches,
    TimerFill,
    TimerFillOnly,
    TaskDates,
    CalendarTasks,
    CopyCodes,
    PetAskPlay,
    AiCustom,
    // The Vice theme's colors, own color and real neon (see
    // kChoiceViceColors, islandViceFlow).
    ViceColors,
    ViceOwnColor,
    ViceFlow,
    // Its neon's speed and strength (kSliderViceSpeed, kSliderViceStrength).
    ViceSpeed,
    ViceStrength,
    // Its background pure black (islandViceBlack).
    ViceBlack,
    // Your own colors under its neon (islandViceOwnBack).
    ViceOwnBack,
    // Its power menu as a pause menu (islandVicePause, on by default).
    VicePause,
    // How long a banner stays (islandBannerTime; chosen on its own row, see
    // kChoiceBannerTime).
    BannerTime,
    // A Bluetooth headset's low battery notice (islandNoticeBluetoothLow).
    NoticeBluetoothLow,
    // The apps launcher's shortcut (islandLauncherKey).
    LauncherKey,
    // The banner's size apart from the island's (islandBannerApart).
    BannerApart,
    // The Pixel style's times always shown (islandMediaTimesAlways).
    MediaTimesAlways,
    // The song's length instead of the time left (islandMediaTotalTime).
    MediaTotalTime,
    // The clock's weekday written in full (clockWeekdayFull, #7562).
    WeekdayFull,
    // The brightness a wheel notch makes (islandBrightnessStep, chosen on
    // its own row, see kChoiceBrightnessStep).
    BrightnessStep,
    // The right click opening Windows' page (islandActionPages).
    ActionPages,
    // The room on Faísca's small pill (islandPetRoom, kSliderPetRoom).
    PetRoom,
    // What the pill shows of the AI agents' limits (islandAiPillLimit,
    // islandAiPillShows, chosen on their own rows, see kChoiceAiPillLimit).
    AiPillLimit,
    AiPillShows,
    // Faísca's place on the hidden island (islandPetLineShift,
    // kSliderPetLineShift).
    PetLineShift,
    // A duplicate of the dragon's eyes, wrapped in Toothless' head (always
    // in Toothless' own colors and shape, see kEyeThemes[0], kEyeShapes[0]).
    ToothlessEyes,
    // A duplicate of Faísca (islandPet), drawn wrapped in Toothless' head
    // instead (see PetAnim m_petToothless).
    ToothlessPet,
    // The colors of the eyes in both Toothless heads (kChoiceToothlessEyeTheme,
    // an index of kEyeThemes).
    ToothlessEyeTheme,
    // The skin of both Toothless heads (kChoiceToothlessBody).
    ToothlessBody,
    // Toothless' pet (a duplicate of Faísca) settings: color, own color,
    // personality, busy limit, size, mood color, follow, dance, reacts,
    // leak, care pace, care, games, sound volume, sounds, glow, react all,
    // and all the reaction settings (kChoiceToothlessPetColor,
    // kChoiceToothlessPetPersonality, kSliderToothlessPetBusy,
    // kSliderToothlessPetSize).
    ToothlessPetColor,
    ToothlessPetOwnColor,
    ToothlessPetPersonality,
    ToothlessPetBusyLimit,
    ToothlessPetSize,
    ToothlessPetMoodColor,
    ToothlessPetFollow,
    ToothlessPetDance,
    ToothlessPetReacts,
    ToothlessPetLeak,
    ToothlessPetCarePace,
    ToothlessPetCare,
    ToothlessPetGames,
    ToothlessPetSoundVolume,
    ToothlessPetSounds,
    ToothlessPetGlow,
    ToothlessPetReactAll,
    ToothlessPetReactNotify,
    ToothlessPetReactFiles,
    ToothlessPetReactDownload,
    ToothlessPetReactScreenshot,
    ToothlessPetReactVolume,
    ToothlessPetReactUsb,
    ToothlessPetReactCharger,
    ToothlessPetReactWifiDown,
    ToothlessPetReactWifiUp,
    ToothlessPetReactSong,
    ToothlessPetReactPomodoro,
    ToothlessPetReactReminder,
    ToothlessPetRoom,
    ToothlessPetLineShift,
    ToothlessPetAskPlay,
    // On the pill: the dragon's eyes, and the head only on hover.
    ToothlessPetEyes,
};

struct IslandPrefInfo {
    IslandPref pref;
    PCWSTR key;
    WCHAR glyph;
    PCWSTR english;
    PCWSTR portuguese;
};

const IslandPrefInfo kIslandPrefs[] = {
    {IslandPref::Bar, L"islandBar", 0xE7C4, L"Style", L"Estilo"},
    {IslandPref::Theme, L"islandTheme", 0xE790, L"Colors", L"Cores"},
    {IslandPref::Tray, L"islandTray", 0xE712, L"Other apps' tray icons",
     L"Ícones dos outros apps"},
    {IslandPref::TrayOpen, L"trayKeepOpen", 0xE718, L"Keep their list open",
     L"Manter a lista aberta"},
    {IslandPref::Network, L"islandNetwork", kGlyphControlCenter,
     L"Control center", L"Central de controle"},
    {IslandPref::Volume, L"islandVolume", 0xE767, L"Volume", L"Volume"},
    {IslandPref::Battery, L"islandBattery", 0xE83F, L"Battery", L"Bateria"},
    {IslandPref::Bell, L"islandBell", 0xEA8F, L"Notifications (bell)",
     L"Notificações (sino)"},
    {IslandPref::Media, L"islandMedia", 0xE8D6, L"What's playing",
     L"O que está tocando"},
    {IslandPref::MediaButtons, L"mediaButtons", 0xE768,
     L"Media buttons on the pill", L"Botões de mídia na pílula"},
    {IslandPref::MediaTitle, L"mediaTitle", 0xE93C,
     L"Cover and title on the pill", L"Capa e título na pílula"},
    {IslandPref::Banner, L"bannerEnabled", 0xE8BD, L"Banners in the pill",
     L"Avisos na pílula"},
    {IslandPref::BannerMinimized, L"bannerMinimized", 0xE921,
     L"Banners even with the pill minimized",
     L"Avisos mesmo com a pílula minimizada"},
    {IslandPref::HideWindowsBanners, L"hideWindowsBanners", 0xED1A,
     L"Hide the Windows banners", L"Esconder os avisos do Windows"},
    {IslandPref::WebPictures, L"bannerWebPictures", 0xE774,
     L"Download pictures from the web (goes online)",
     L"Baixar fotos da internet (acessa a internet)"},
    {IslandPref::ClockSeconds, L"clockSeconds", 0xE916, L"Seconds",
     L"Segundos"},
    {IslandPref::ClockWeekday, L"clockWeekday", 0xE787, L"Day of the week",
     L"Dia da semana"},
    {IslandPref::ClockDate, L"clockDate", 0xE8BF, L"Day and month",
     L"Dia e mês"},
    {IslandPref::ClockYear, L"clockYear", 0xE787, L"Year", L"Ano"},
    {IslandPref::FreeDrag, L"islandFreeDrag", 0xE7C2,
     L"Move the pill by dragging it", L"Mover a pílula arrastando"},
    {IslandPref::VerticalSides, L"islandVerticalSides", 0xE8B4,
     L"Upright on the left and right edges", L"Em pé nas laterais"},
    {IslandPref::ClockCenter, L"islandClockCenter", 0xE823,
     L"Clock in the middle (the other items move around it)",
     L"Relógio no meio (os outros itens se reorganizam em volta)"},
    {IslandPref::Power, L"islandPower", 0xE7E8,
     L"Power button (sleep, restart, shut down)",
     L"Botão de desligar (suspender, reiniciar, desligar)"},
    {IslandPref::OwnNotifications, L"islandOwnsNotifications", 0xE767,
     L"The island handles notifications and their sounds (Windows' stay quiet)",
     L"A ilha cuida das notificações e dos sons (as do Windows ficam quietas)"},
    {IslandPref::PanelsFollow, L"islandPanelsFollow", 0xE740,
     L"Panels as wide as the island", L"Painéis na largura da ilha"},
    {IslandPref::ThemeButton, L"islandThemeButton", 0xE7A1,
     L"Light and dark mode button", L"Botão de modo claro e escuro"},
    {IslandPref::UsageCpu, L"usageCpu", 0xE950, L"Processor use (CPU)",
     L"Uso do processador (CPU)"},
    {IslandPref::UsageRam, L"usageRam", 0xE964, L"Memory use (RAM)",
     L"Uso da memória (RAM)"},
    {IslandPref::UsageVram, L"usageVram", 0xEEA1, L"Video memory in use (VRAM)",
     L"Memória de vídeo em uso (VRAM)"},
    {IslandPref::Microphone, L"islandMicrophone", 0xE720,
     L"Microphone button (mute)", L"Botão do microfone (silenciar)"},
    {IslandPref::Holidays, L"calendarHolidays", 0xE787,
     L"Holidays in the calendar (goes online)",
     L"Feriados no calendário (acessa a internet)"},
    {IslandPref::Notes, L"islandNotes", 0xE70B, L"Notes button",
     L"Botão de anotações"},
    {IslandPref::Tasks, L"islandTasks", 0xE9D5, L"Tasks button",
     L"Botão de tarefas"},
    {IslandPref::Shortcuts, L"islandShortcuts", 0xE765,
     L"Keyboard shortcuts button", L"Botão de atalhos do teclado"},
    {IslandPref::Weather, L"islandWeather", 0xE753, L"Weather (goes online)",
     L"Clima (acessa a internet)"},
    {IslandPref::Updates, L"islandUpdates", 0xE895,
     L"Updates (winget and Windows Update)",
     L"Atualizações (winget e Windows Update)"},
    // Kept with the other animation settings (see SetAnimationChoice).
    {IslandPref::Animations, nullptr, 0xE945, L"Animations", L"Animações"},
    {IslandPref::FollowMouse, L"islandFollowMouse", 0xE962,
     L"On the monitor with the mouse", L"No monitor onde está o mouse"},
    {IslandPref::Profiles, L"islandProfiles", 0xE748,
     L"Profiles button (switch profiles)",
     L"Botão de perfis (trocar de perfil)"},
    {IslandPref::AutoHide, L"islandAutoHide", 0xE89F,
     L"Hide as its line until the mouse reaches it",
     L"Esconder na linha até o mouse chegar nela"},
    {IslandPref::AllMonitors, L"islandAllMonitors", 0xE7F4, L"On every monitor",
     L"Em todos os monitores"},
    {IslandPref::VolumePercent, L"islandVolumePercent", 0xE995,
     L"Volume percentage beside its icon",
     L"Porcentagem do volume ao lado do ícone"},
    {IslandPref::BatteryPercent, L"islandBatteryPercent", 0xE83F,
     L"Battery percentage beside its icon",
     L"Porcentagem da bateria ao lado do ícone"},
    {IslandPref::Brightness, L"islandBrightness", 0xE706,
     L"Screen brightness (the mouse wheel changes it)",
     L"Brilho da tela (a roda do mouse muda)"},
    {IslandPref::Clipboard, L"islandClipboard", 0xE77F,
     L"Show what's copied (a bubble under the pill)",
     L"Mostrar o que foi copiado (um balão sob a pílula)"},
    {IslandPref::Frosted, L"islandFrosted", 0xE771,
     L"Frosted glass on the bar and the Fixed style's strip",
     L"Vidro fosco na barra e na faixa do estilo Fixa"},
    // Chosen on its own row (see kChoiceDateOrder).
    {IslandPref::DateOrder, L"islandDateOrder", 0xE787, L"Date order",
     L"Ordem da data"},
    {IslandPref::MonthNumber, L"islandMonthNumber", 0xE8BF,
     L"Month as a number (9/10)", L"Mês em número (9/10)"},
    {IslandPref::InputMethod, L"islandInputMethod", 0xE774,
     L"Keyboard language (like Windows' input indicator)",
     L"Idioma do teclado (como o indicador do Windows)"},
    {IslandPref::Privacy, L"islandPrivacy", 0xEA18,
     L"Microphone, camera and location in use (and which app)",
     L"Microfone, câmera e localização em uso (e qual app)"},
    {IslandPref::UsbDrives, L"islandUsbDrives", 0xE88E,
     L"USB drives icon on the pill (open or eject them)",
     L"Ícone dos pendrives na pílula (abrir ou ejetar)"},
    {IslandPref::UsbNotify, L"islandUsbNotify", 0xE7E7,
     L"Notify when a USB drive is plugged in",
     L"Avisar quando um pendrive for conectado"},
    // Chosen on its own row (see kChoiceClockFormat).
    {IslandPref::ClockFormat, L"islandClockFormat", 0xE823, L"Time format",
     L"Formato da hora"},
    // Chosen on its own row (see kChoiceTrayStyle).
    {IslandPref::TrayStyle, L"islandTrayStyle", 0xE712,
     L"Icons that aren't pinned", L"Ícones não fixados"},
    {IslandPref::WindowColor, L"islandWindowColor", 0xE790,
     L"Colors following the app in front (its title bar or its icon)",
     L"Cores seguindo o app da frente (a barra de título ou o ícone)"},
    {IslandPref::Folders, L"islandFolders", 0xE8B7,
     L"Folders and places (your shortcuts)", L"Pastas e locais (seus atalhos)"},
    {IslandPref::Wallpaper, L"islandWallpaper", 0xE8B9,
     L"Wallpapers from a folder (with a transition)",
     L"Papéis de parede de uma pasta (com transição)"},
    // Chosen on its own row (see kChoiceWallpaper).
    {IslandPref::WallpaperTransition, L"islandWallpaperTransition", 0xE8B9,
     L"Transition", L"Transição"},
    {IslandPref::Desktops, L"islandDesktops", 0xE7C4,
     L"Virtual desktops (the mouse wheel switches them)",
     L"Áreas de trabalho virtuais (a roda do mouse troca)"},
    {IslandPref::ActionNetwork, L"pillNetwork", 0xE701, L"Wi-Fi / network",
     L"Wi-Fi / rede"},
    {IslandPref::ActionBluetooth, L"pillBluetooth", 0xE702, L"Bluetooth",
     L"Bluetooth"},
    {IslandPref::ActionNightLight, L"pillNightLight", 0xF08C, L"Night light",
     L"Luz noturna"},
    {IslandPref::ActionHotspot, L"pillHotspot", 0xE88A, L"Mobile hotspot",
     L"Hotspot móvel"},
    {IslandPref::ActionAirplane, L"pillAirplane", 0xE709, L"Airplane mode",
     L"Modo avião"},
    {IslandPref::ActionProject, L"pillProject", 0xEBC6, L"Project",
     L"Projetar"},
    {IslandPref::ActionCast, L"pillCast", 0xEC15, L"Cast", L"Transmitir"},
    {IslandPref::ActionCaptions, L"pillCaptions", 0xE7F0, L"Captions",
     L"Legendas"},
    {IslandPref::ActionAccessibility, L"pillAccessibility", 0xE776,
     L"Accessibility", L"Acessibilidade"},
    {IslandPref::ActionScreenshot, L"pillScreenshot", 0xE722, L"Screenshot",
     L"Captura de tela"},
    {IslandPref::ActionLock, L"pillLock", 0xE72E, L"Lock", L"Bloquear"},
    {IslandPref::ActionEmoji, L"pillEmoji", 0xE76E, L"Emoji", L"Emojis"},
    {IslandPref::ActionClipboard, L"pillClipboard", 0xF0E3, L"Clipboard",
     L"Área de transferência"},
    {IslandPref::ActionTaskManager, L"pillTaskManager", 0xE9D9, L"Task Manager",
     L"Gerenciador de Tarefas"},
    {IslandPref::ActionCalculator, L"pillCalculator", 0xE8EF, L"Calculator",
     L"Calculadora"},
    {IslandPref::ActionExplorer, L"pillExplorer", 0xEC50, L"File Explorer",
     L"Explorador de Arquivos"},
    {IslandPref::ShortcutNotifications, L"islandWinN", 0xE765,
     L"Win+N opens the island's notifications",
     L"Win+N abre as notificações da ilha"},
    {IslandPref::ShortcutControl, L"islandWinA", 0xE765,
     L"Win+A opens the island's control center",
     L"Win+A abre a central de controle da ilha"},
    // Chosen on its own row (see kChoiceNotches).
    {IslandPref::Notches, L"islandNotches", 0xECA5, L"Notches", L"Entalhes"},
    {IslandPref::NotchEach, L"islandNotchEach", 0xE921,
     L"Hide each notch on its own (not all together)",
     L"Esconder cada entalhe sozinho (não todos juntos)"},
    {IslandPref::GroupApps, L"islandGroupApps", 0xE71D,
     L"One icon per app (Phone Link's phone apps together)",
     L"Um ícone por app (os apps do celular do Vincular ao Celular juntos)"},
    {IslandPref::ActionKomorebi, L"pillKomorebi", kGlyphKomorebi,
     L"komorebi (start, stop, reload)",
     L"komorebi (iniciar, parar, recarregar)"},
    {IslandPref::KomorebiWhkd, L"komorebiWhkd", kGlyphKomorebi,
     L"komorebi: with whkd (its shortcuts)",
     L"komorebi: com o whkd (os atalhos dele)"},
    {IslandPref::KomorebiMasir, L"komorebiMasir", kGlyphKomorebi,
     L"komorebi: with masir (focus follows the mouse)",
     L"komorebi: com o masir (o foco segue o mouse)"},
    {IslandPref::ScreenshotFolder, L"islandScreenshotFolder", 0xE722,
     L"Screenshot notifications open the picture (in Explorer)",
     L"Avisos de captura abrem a imagem (no Explorador)"},
    {IslandPref::MediaWheel, L"islandMediaWheel", 0xE893,
     L"The wheel on what's playing changes the song (not the volume)",
     L"A roda no que está tocando troca a música (não o volume)"},
    {IslandPref::MediaMarquee, L"islandMediaMarquee", 0xE8AB,
     L"A long title keeps scrolling while it plays",
     L"Título longo rolando enquanto toca"},
    {IslandPref::NotificationApps, L"islandApps", 0xE7E7,
     L"Icons of the apps with notifications",
     L"Ícones dos apps com notificações"},
    {IslandPref::KomorebiLayout, L"islandKomorebiLayout", kGlyphKomorebiLayout,
     L"komorebi: its layout on the pill (a menu changes it)",
     L"komorebi: o layout na pílula (um menu troca)"},
    {IslandPref::FocusedApp, L"islandFocusedApp", kGlyphFocusedApp,
     L"The app in focus on this monitor (its icon and name)",
     L"O app em foco neste monitor (ícone e nome)"},
    {IslandPref::KomorebiHideEmpty, L"islandKomorebiHideEmpty",
     kGlyphKomorebiLayout, L"komorebi: hide the workspaces without windows",
     L"komorebi: esconder as áreas de trabalho sem janelas"},
    // Chosen on its own row (see kChoiceFolderDrag).
    {IslandPref::FolderDrag, L"islandFolderDrag", 0xE8C8, L"Files dragged out",
     L"Arquivos arrastados para fora"},
    {IslandPref::LiquidGlass, L"islandLiquidGlass", 0xE771,
     L"Glass: see-through and blurred, with a bright edge (Windows' blur: "
     L"needs its transparency effects)",
     L"Vidro: transparente e desfocado, com borda de luz (desfoque do "
     L"Windows: precisa dos efeitos de transparência dele)"},
    {IslandPref::Tips, L"islandTips", 0xE946,
     L"Tips under the icons and buttons (their names, an app's notifications)",
     L"Dicas embaixo dos ícones e botões (os nomes, as notificações de um "
     L"app)"},
    {IslandPref::HoverHighlight, L"islandHoverHighlight", 0xE7C9,
     L"Highlight behind the item under the mouse",
     L"Destaque atrás do item sob o mouse"},
    {IslandPref::MinimizeButton, L"islandMinimizeButton", 0xE70E,
     L"Minimize arrow at the end of the pill",
     L"Seta de minimizar no fim da pílula"},
    {IslandPref::BarCorners, L"islandBarCorners", 0xE7C4,
     L"Bar: items at the screen's corners",
     L"Barra: itens nos cantos da tela"},
    {IslandPref::GlassTranslucent, L"islandGlassTranslucent", 0xF4A5,
     L"Translucent glass: a lighter tint and livelier colors",
     L"Vidro translúcido: tinta mais leve e cores mais vivas"},
    {IslandPref::Clock, L"islandClock", 0xE823, L"Clock", L"Relógio"},
    {IslandPref::ActionShowDesktop, L"pillShowDesktop", 0xE7F4,
     L"Show desktop", L"Mostrar área de trabalho"},
    {IslandPref::MinimizeKey, L"islandMinimizeKey", 0xE765,
     L"Win+J minimizes the island to its line and brings it back",
     L"Win+J minimiza a ilha na linha e a traz de volta"},
    {IslandPref::NetSpeed, L"islandNetSpeed", 0xEC4A,
     L"Network speed (up and down)",
     L"Velocidade da rede (envio e recebimento)"},
    {IslandPref::WorldClocks, L"islandWorldClocks", 0xE909,
     L"World clocks (Windows' additional clocks)",
     L"Relógios mundiais (os relógios adicionais do Windows)"},
    {IslandPref::Countdown, L"islandCountdown", 0xE916,
     L"Time until the next", L"Tempo até o próximo"},
    {IslandPref::RecycleBin, L"islandRecycleBin", 0xE74D, L"Recycle Bin",
     L"Lixeira"},
    {IslandPref::ActionOnScreenKeyboard, L"pillOnScreenKeyboard", 0xE765,
     L"On-screen keyboard", L"Teclado virtual"},
    {IslandPref::StatusNotices, L"islandStatusNotices", 0xE7E7,
     L"Status notices: charger, low battery, Bluetooth audio, Do not disturb",
     L"Avisos de status: carregador, bateria fraca, áudio Bluetooth, Não "
     L"incomodar"},
    {IslandPref::FoldApps, L"islandFoldApps", 0xE76C,
     L"Fold the apps with notifications into an arrow (out when one comes, "
     L"and under the mouse)",
     L"Recolher os apps com notificações numa seta (saem quando chega uma e "
     L"com o mouse em cima)"},
    {IslandPref::Timer, L"islandTimer", 0xE916,
     L"Timer, stopwatch and Pomodoro", L"Timer, cronômetro e Pomodoro"},
    {IslandPref::Visualizer, L"islandVisualizer", 0xE8D6,
     L"Audio visualizer (bars moving with the sound)",
     L"Visualizador de áudio (barras que se mexem com o som)"},
    {IslandPref::CountdownEvents, L"islandCountdownEvents", 0xE787,
     L"Counts down to events",
     L"Conta até os eventos"},
    {IslandPref::CountdownAlarms, L"islandCountdownAlarms", 0xEA8F,
     L"Counts down to alarms",
     L"Conta até os alarmes"},
    {IslandPref::CountdownTimer, L"islandCountdownTimer", 0xE916,
     L"Counts down to the timer's end",
     L"Conta até o fim do timer"},
    {IslandPref::CountdownPomodoro, L"islandCountdownPomodoro", 0xE916,
     L"Counts down to Pomodoro's next part",
     L"Conta até a próxima parte do Pomodoro"},
    {IslandPref::DownloadFill, L"islandDownloadFill", 0xE896,
     L"The pill fills like a loading bar with downloads",
     L"A pílula enche como uma barra de carregamento com downloads"},
    {IslandPref::ChargeFill, L"islandChargeFill", 0xE83E,
     L"The pill fills with the battery's charge while charging",
     L"A pílula enche com a carga da bateria enquanto carrega"},
    // Chosen on its own row (see kChoiceFillColor).
    {IslandPref::FillColor, L"islandFillColor", 0xE896,
     L"Downloads and other apps", L"Downloads e outros apps"},
    {IslandPref::FillOwnColor, L"islandFillOwnColor", 0xE896,
     L"Downloads and other apps (own color)",
     L"Downloads e outros apps (cor própria)"},
    {IslandPref::FillCopyColor, L"islandFillCopyColor", 0xE8C8,
     L"File copies", L"Cópias de arquivos"},
    {IslandPref::FillCopyOwnColor, L"islandFillCopyOwnColor", 0xE8C8,
     L"File copies (own color)", L"Cópias de arquivos (cor própria)"},
    {IslandPref::FillChargeColor, L"islandFillChargeColor", 0xE83E,
     L"Battery charging", L"Carga da bateria"},
    {IslandPref::FillChargeOwnColor, L"islandFillChargeOwnColor", 0xE83E,
     L"Battery charging (own color)", L"Carga da bateria (cor própria)"},
    {IslandPref::FillStyle, L"islandFillStyle", 0xE9E9, L"Fill animation",
     L"Animação do preenchimento"},
    {IslandPref::Lyrics, L"islandLyrics", 0xEC4F,
     L"Song lyrics (goes online: lrclib.net)",
     L"Letras das músicas (acessa a internet: lrclib.net)"},
    {IslandPref::LyricsSize, L"islandLyricsSize", 0xE8E9, L"Lyrics size",
     L"Tamanho da letra"},
    {IslandPref::LyricsColor, L"islandLyricsColor", 0xE790, L"Lyrics color",
     L"Cor da letra"},
    {IslandPref::LyricsOwnColor, L"islandLyricsOwnColor", 0xE790,
     L"Lyrics color (own)", L"Cor da letra (própria)"},
    {IslandPref::LyricsInTitle, L"islandLyricsInTitle", 0xE8D6,
     L"Lyrics replace the song title", L"A letra substitui o nome da música"},
    {IslandPref::VisualizerColor, L"islandVisualizerColor", 0xE790,
     L"Visualizer color", L"Cor do visualizador"},
    {IslandPref::VisualizerOwnColor, L"islandVisualizerOwnColor", 0xE790,
     L"Visualizer color (own)", L"Cor do visualizador (própria)"},
    {IslandPref::RecycleMinSize, L"islandRecycleMinSize", 0xE74D,
     L"Recycle Bin appears", L"A lixeira aparece"},
    {IslandPref::LyricsWidth, L"islandLyricsWidth", 0xE8E9,
     L"Longest line on the pill", L"Comprimento da linha na pílula"},
    {IslandPref::VisualizerSmooth, L"islandVisualizerSmooth", 0xE8D6,
     L"Smooth bars (like the iPhone)", L"Barras suaves (como no iPhone)"},
    {IslandPref::WhatsNewNotice, L"islandWhatsNewNotice", 0xE789,
     L"Tell me what's new after an update",
     L"Avisar das novidades depois de atualizar"},
    // Chosen on their own rows (see kChoiceWeatherUnit, kChoiceNotchOpen,
    // kChoiceIconPack, kChoiceIconColors, kChoiceHideWhen and
    // kChoiceLineFade).
    {IslandPref::WeatherUnit, L"islandWeatherUnit", 0xE753,
     L"Temperature unit", L"Unidade de temperatura"},
    {IslandPref::NotchOpen, L"islandNotchOpen", 0xE8A7,
     L"Line that opens the island", L"Linha que abre a ilha"},
    {IslandPref::IconPack, L"islandIconPack", 0xE91B, L"Icon pack",
     L"Pacote de ícones"},
    {IslandPref::IconColors, L"islandIconColors", 0xE790, L"Icon colors",
     L"Cores dos ícones"},
    {IslandPref::CapsLock, L"islandCapsLock", 0xE765,
     L"Caps Lock bubble", L"Aviso do Caps Lock"},
    {IslandPref::HideWhen, L"islandHideWhen", 0xE89F, L"When it hides",
     L"Quando esconder"},
    {IslandPref::LineFade, L"islandLineFade", 0xE7B3, L"Fade the line after",
     L"Apagar a linha depois de"},
    {IslandPref::HideClock, L"islandHideClock", 0xE823,
     L"Only the clock when hidden", L"Só o relógio ao esconder"},
    // Chosen on the notches' row (see kChoiceNotches).
    {IslandPref::PillNotches, L"islandPillNotches", 0xECA5, L"Notches",
     L"Entalhes"},
    {IslandPref::BarClear, L"islandBarClear", 0xF4A5, L"See-through bar",
     L"Barra transparente"},
    {IslandPref::AiUsage, L"islandAiUsage", kGlyphAiUsage, L"AI usage",
     L"Uso de IA"},
    {IslandPref::AiClaude, L"islandAiClaude", kGlyphAiUsage,
     L"Claude Code (terminal)", L"Claude Code (terminal)"},
    {IslandPref::AiCodex, L"islandAiCodex", kGlyphAiUsage, L"Codex",
     L"Codex"},
    {IslandPref::FocusedTitle, L"islandFocusedTitle", kGlyphFocusedApp,
     L"With its window's title", L"Com o título da janela"},
    {IslandPref::WeatherCards, L"islandWeatherCards", 0xE753,
     L"Details as cards", L"Detalhes em cartões"},
    {IslandPref::CalendarBigDay, L"islandCalendarBigDay", 0xE787,
     L"Calendar with today big", L"Calendário com o dia grande"},
    {IslandPref::Commands, L"islandCommands", 0xE756,
     L"Your commands", L"Seus comandos"},
    // (Chosen on their own rows, see kChoiceBarSide and
    // kChoiceBarInnerCorners.)
    {IslandPref::BarSide, L"islandBarSide", 0xE8E4, L"The bar's side",
     L"Lado da barra"},
    {IslandPref::BarInnerCorners, L"islandBarInnerCorners", 0xE71A,
     L"The bar's inner corners", L"Cantos de dentro da barra"},
    {IslandPref::DndSilent, L"islandDndSilent", kGlyphMoon,
     L"Calls and alarms silent in Do not disturb", L"Chamadas e alarmes em silêncio no Não incomodar"},
    // (Chosen on their own rows, see kChoiceBannerSize.)
    {IslandPref::BannerSize, L"islandBannerSize", 0xE8E9, L"Banner size",
     L"Tamanho do aviso"},
    {IslandPref::BannerWidth, L"islandBannerWidth", 0xE8E9, L"Banner width",
     L"Largura do aviso"},
    {IslandPref::BannerCorners, L"islandBannerCorners", 0xE71A,
     L"Banner corners", L"Cantos do aviso"},
    {IslandPref::BannerPlace, L"islandBannerPlace", 0xE81E,
     L"Where banners show", L"Onde os avisos aparecem"},
    {IslandPref::DownloadStalled, L"islandDownloadStalled", 0xE896,
     L"A browser's download standing still shows paused", L"Download do navegador parado aparece pausado"},
    {IslandPref::FolderThumbnails, L"islandFolderThumbnails", 0xEB9F,
     L"Thumbnails of the files", L"Miniaturas dos arquivos"},
    {IslandPref::Shelf, L"islandShelf", 0xE7B8,
     L"Shelf for files", L"Prateleira de arquivos"},
    {IslandPref::ShelfLimit, L"islandShelfLimit", 0xE7B8, L"Shelf holds",
     L"A prateleira guarda"},
    {IslandPref::TimerLine, L"islandTimerLine", 0xE916,
     L"Timer on the minimized line", L"Timer na linha minimizada"},
    {IslandPref::LineClick, L"islandLineClick", 0xE962, L"Opens the line",
     L"Abre a linha"},
    {IslandPref::ExternalBrightness, L"islandExternalBrightness", 0xE706,
     L"Brightness of external monitors (DDC/CI)", L"Brilho de monitores externos (DDC/CI)"},
    {IslandPref::GlassLight, L"islandGlassLight", 0xE81E,
     L"Light and shadow like macOS 27", L"Luz e sombra como no macOS 27"},
    {IslandPref::Eyes, L"islandEyes", 0xE7B3,
     L"Dragon eyes that follow the mouse", L"Olhos de dragão que seguem o mouse"},
    {IslandPref::EyeTheme, L"islandEyeTheme", 0xE790, L"Dragon eyes' colors",
     L"Cores dos olhos de dragão"},
    {IslandPref::EyeShape, L"islandEyeShape", 0xE7B3, L"Dragon eyes' shape",
     L"Formato dos olhos de dragão"},
    {IslandPref::ActionTouchKeyboard, L"pillTouchKeyboard", 0xEDA4,
     L"Touch keyboard", L"Teclado touch"},
    {IslandPref::ActionWindowsSettings, L"pillWindowsSettings", 0xE713,
     L"Windows Settings", L"Configurações do Windows"},
    {IslandPref::LyricsIcon, L"islandLyricsIcon", 0xEC4F,
     L"Lyrics as an icon", L"Letras como um ícone"},
    {IslandPref::ArrowPins, L"islandArrowPins", 0xE718,
     L"The minimize arrow keeps the island open", L"A seta de minimizar mantém a ilha aberta"},
    {IslandPref::ZoneAsPill, L"islandZoneAsPill", 0xE8E9,
     L"The edge zone as wide as the pill", L"Zona da borda tão larga quanto a pílula"},
    {IslandPref::MediaAlways, L"islandMediaAlways", 0xE8D6,
     L"Always on the pill, even with nothing playing", L"Sempre na pílula, mesmo sem nada tocando"},
    {IslandPref::MediaPlayOnly, L"islandMediaPlayOnly", 0xE768,
     L"Only play and pause", L"Só tocar e pausar"},
    {IslandPref::BarFixedSides, L"islandBarFixedSides", 0xE7C4,
     L"Bar: items keep their side of the clock", L"Barra: itens ficam do seu lado do relógio"},
    {IslandPref::PowerSleep, L"islandPowerSleep", 0xE708,
     L"Sleep", L"Suspender"},
    {IslandPref::PowerHibernate, L"islandPowerHibernate", 0xE74E,
     L"Hibernate", L"Hibernar"},
    {IslandPref::PowerRestart, L"islandPowerRestart", 0xE777,
     L"Restart", L"Reiniciar"},
    {IslandPref::PowerShutDown, L"islandPowerShutDown", 0xE7E8,
     L"Shut down", L"Desligar"},
    {IslandPref::PowerLock, L"islandPowerLock", 0xE72E,
     L"Lock", L"Bloquear"},
    {IslandPref::PowerSignOut, L"islandPowerSignOut", 0xF3B1,
     L"Sign out", L"Sair"},
    {IslandPref::PowerConfirm, L"islandPowerConfirm", 0xE7BA,
     L"Ask before restarting, shutting down or signing out", L"Perguntar antes de reiniciar, desligar ou sair"},
    {IslandPref::ClickThroughKey, L"islandClickThroughKey", 0xE962,
     L"Shortcut: let clicks through the pill", L"Atalho: deixar os cliques passarem pela pílula"},
    {IslandPref::OverFullscreen, L"islandOverFullscreen", 0xE740,
     L"Stay over borderless full-screen apps", L"Ficar sobre apps em tela cheia sem borda"},
    {IslandPref::CalendarEvents, L"islandCalendarEvents", 0xE787,
     L"Events in the calendar", L"Eventos no calendário"},
    {IslandPref::BarAlign, L"islandBarAlign", 0xE8E2,
     L"Items in the bar", L"Itens na barra"},
    {IslandPref::HoverOpen, L"islandHoverOpen", 0xE962,
     L"Open panels with the mouse", L"Abrir painéis com o mouse"},
    {IslandPref::NotchHideEmpty, L"islandNotchHideEmpty", 0xE921,
     L"Hide a notch with nothing in it", L"Esconder o entalhe vazio"},
    {IslandPref::BannerMarquee, L"islandBannerMarquee", 0xE8AB,
     L"Long notification texts scroll under the mouse", L"Textos longos dos avisos rolam sob o mouse"},
    {IslandPref::ActionStartMenuKeys, L"pillWinXMenu", 0xE8FD, L"Win+X menu",
     L"Menu Win+X"},
    {IslandPref::BatteryRing, L"islandBatteryRing", 0xE83F,
     L"Ring with the battery's charge", L"Anel com a carga da bateria"},
    {IslandPref::BarClearDesktop, L"islandBarClearDesktop", 0xF4A5,
     L"See-through only on the desktop", L"Transparente só na área de trabalho"},
    {IslandPref::HideClockEdge, L"islandHideClockEdge", 0xE823,
     L"Clock against the screen's edge", L"Relógio colado na borda da tela"},
    {IslandPref::OrderDrag, L"islandOrderDrag", 0xE8CB,
     L"Change the order with Ctrl + drag on the island", L"Mudar a ordem com Ctrl + arrastar na ilha"},
    {IslandPref::Launcher, L"islandLauncher", kGlyphLauncher,
     L"Apps (launcher)", L"Apps (lançador)"},
    {IslandPref::MediaCoverOnly, L"islandMediaCoverOnly", 0xE91B,
     L"Only the cover on the pill", L"Só a capa na pílula"},
    {IslandPref::MediaStyle, L"islandMediaStyle", 0xE790,
     L"Media panel style", L"Estilo do painel de mídia"},
    {IslandPref::NoticeCharger, L"islandNoticeCharger", 0xE945,
     L"Charger plugged in", L"Carregador ligado"},
    {IslandPref::NoticeLowBattery, L"islandNoticeLowBattery", 0xE850,
     L"Low battery", L"Bateria fraca"},
    {IslandPref::NoticeBluetooth, L"islandNoticeBluetooth", 0xE702,
     L"Bluetooth audio connected", L"Áudio Bluetooth conectado"},
    {IslandPref::NoticeDnd, L"islandNoticeDnd", 0xE708,
     L"Do not disturb turned on or off", L"Não incomodar ligado ou desligado"},
    {IslandPref::NoticeDesktop, L"islandNoticeDesktop", 0xE7F4,
     L"Notice when switching desktops", L"Aviso ao trocar de área de trabalho"},
    {IslandPref::BellWindows, L"islandBellWindows", 0xEA8F,
     L"The bell opens Windows' notification center", L"O sino abre a central de notificações do Windows"},
    {IslandPref::WorldClocksInClock, L"islandWorldClocksInClock", 0xE909,
     L"World clocks inside the clock", L"Relógios mundiais dentro do relógio"},
    {IslandPref::WeatherIcons, L"islandWeatherIcons", 0xE753,
     L"Weather icons", L"Ícones do clima"},
    {IslandPref::VlcTitle, L"islandVlcTitle", 0xE768,
     L"Show VLC 3 from its window's title", L"Mostrar o VLC 3 pelo título da janela"},
    {IslandPref::MusicLine, L"islandMusicLine", kGlyphMusic,
     L"What's playing on the minimized line",
     L"O que está tocando na linha minimizada"},
    {IslandPref::UsageGpu, L"usageGpu", 0xE9D9,
     L"Graphics card use (GPU)", L"Uso da placa de vídeo (GPU)"},
    {IslandPref::UsageGpuTemp, L"usageGpuTemp", 0xE9CA,
     L"Graphics card temperature", L"Temperatura da placa de vídeo"},
    {IslandPref::BatteryChargeColor, L"islandBatteryChargeColor",
     0xE83E, L"Charging battery color",
     L"Cor da bateria carregando"},
    {IslandPref::BatteryChargeOwnColor, L"islandBatteryChargeOwnColor",
     0xE83E, L"Charging battery color (own)",
     L"Cor da bateria carregando (própria)"},
    {IslandPref::SongNotice, L"islandSongNotice", 0xE8D6,
     L"Show a notice when the song changes",
     L"Mostrar um aviso quando a música muda"},
    {IslandPref::MediaWheelReverse, L"islandMediaWheelReverse", 0xE8CB,
     L"Reverse the wheel (up is the next song)",
     L"Inverter a roda (para cima é a próxima música)"},
    {IslandPref::BannerClickOutside, L"islandBannerClickOutside", 0xE711,
     L"Banners close on a click outside", L"Avisos fecham com um clique fora"},
    {IslandPref::BarAutoHide, L"islandBarAutoHide", 0xE89F,
     L"Bar: hide as its line too", L"Barra: esconder na linha também"},
    {IslandPref::GlazeHideEmpty, L"islandGlazeHideEmpty", kGlyphKomorebiLayout,
     L"GlazeWM: hide the workspaces without windows", L"GlazeWM: esconder as áreas de trabalho sem janelas"},
    {IslandPref::Pet, L"islandPet", kGlyphPet,
     L"Faísca, a pet on the island", L"Faísca, um bichinho na ilha"},
    {IslandPref::PetLine, L"islandPetLine", kGlyphPet,
     L"Also on the minimized line", L"Também na linha minimizada"},
    {IslandPref::LiveActivities, L"islandLiveActivities", 0xE916,
     L"Live activities like the iPhone's", L"Atividades ao vivo, como no iPhone"},
    {IslandPref::ActivityNotices, L"islandActivityNotices", 0xEA8F,
     L"Notifications too", L"Também as notificações"},
    {IslandPref::ActivityCards, L"islandActivityCards", 0xE7B3,
     L"Expanded card when the mouse rests on a live item",
     L"Cartão expandido ao parar o mouse num item ao vivo"},
    {IslandPref::PetColor, L"islandPetColor", 0xE790,
     L"Her color", L"A cor dela"},
    {IslandPref::PetOwnColor, L"islandPetOwnColor", 0xE790,
     L"Her own color", L"A cor própria dela"},
    {IslandPref::PetPersonality, L"islandPetPersonality", 0xE76E,
     L"Personality", L"Personalidade"},
    {IslandPref::PetBusyLimit, L"islandPetBusyLimit", 0xE9D9,
     L"Working hard from", L"Trabalhando pesado a partir de"},
    {IslandPref::PetSize, L"islandPetSize", 0xE740, L"Her size",
     L"O tamanho dela"},
    {IslandPref::PetMoodColor, L"islandPetMoodColor", 0xE790,
     L"Her color changes with the mood", L"A cor muda com o humor"},
    {IslandPref::PetFollow, L"islandPetFollow", 0xE8B0,
     L"Her eyes follow the mouse", L"Os olhos seguem o mouse"},
    {IslandPref::PetDance, L"islandPetDance", 0xE8D6,
     L"Dances with the music", L"Dança com a música"},
    {IslandPref::PetReacts, L"islandPetReacts", 0xE9D9,
     L"Reacts to what the PC is doing", L"Reage ao que o PC está fazendo"},
    {IslandPref::PetLeak, L"islandPetLeak", 0xE9A6,
     L"Glow and hops can leave the island", L"Brilho e pulos podem sair da ilha"},
    {IslandPref::PetCarePace, L"islandPetCarePace", 0xEB52,
     L"Care pace", L"Ritmo dos cuidados"},
    {IslandPref::PetCare, L"islandPetCare", 0xEB52,
     L"Take care of Faísca", L"Cuidar da Faísca"},
    {IslandPref::PetGames, L"islandPetGames", 0xE7FC,
     L"Games in her panel", L"Joguinhos no painel dela"},
    {IslandPref::PetSoundVolume, L"islandPetSoundVolume", 0xE767,
     L"Her volume", L"O volume dela"},
    {IslandPref::PetSounds, L"islandPetSounds", 0xE767,
     L"She makes sounds", L"Ela faz sons"},
    {IslandPref::PetGlow, L"islandPetGlow", 0xE706,
     L"The pill glows with her", L"A pílula brilha com ela"},
    {IslandPref::PetReactAll, L"islandPetReactAll", 0xE71D,
     L"All reactions", L"Todas as reações"},
    {IslandPref::PetReactNotify, L"islandPetReactNotify", 0xEA8F,
     L"A new notification", L"Uma notificação nova"},
    {IslandPref::PetReactFiles, L"islandPetReactFiles", 0xE8C8,
     L"Copying or moving files", L"Copiando ou movendo arquivos"},
    {IslandPref::PetReactDownload, L"islandPetReactDownload", 0xE896,
     L"A download finished", L"Um download terminou"},
    {IslandPref::PetReactScreenshot, L"islandPetReactScreenshot", 0xE722,
     L"A screenshot", L"Um print de tela"},
    {IslandPref::PetReactVolume, L"islandPetReactVolume", 0xE767,
     L"The volume changed", L"O volume mudou"},
    {IslandPref::PetReactUsb, L"islandPetReactUsb", 0xE88E,
     L"A USB device plugged in", L"Um dispositivo USB conectado"},
    {IslandPref::PetReactCharger, L"islandPetReactCharger", 0xE83E,
     L"The charger plugged in", L"O carregador conectado"},
    {IslandPref::PetReactWifiDown, L"islandPetReactWifiDown", 0xEB5E,
     L"Wi-Fi lost", L"O Wi-Fi caiu"},
    {IslandPref::PetReactWifiUp, L"islandPetReactWifiUp", 0xE701,
     L"Wi-Fi back", L"O Wi-Fi voltou"},
    {IslandPref::PetReactSong, L"islandPetReactSong", 0xE8D6,
     L"The song changed", L"A música mudou"},
    {IslandPref::PetReactPomodoro, L"islandPetReactPomodoro", 0xE916,
     L"A Pomodoro ended", L"Um Pomodoro acabou"},
    {IslandPref::PetReactReminder, L"islandPetReactReminder", 0xE787,
     L"A reminder, an alarm or a timer ending",
     L"Um lembrete, alarme ou timer acabando"},
    {IslandPref::NumLock, L"islandNumLock", 0xE765,
     L"Num Lock bubble", L"Aviso do Num Lock"},
    {IslandPref::UsageCpuTemp, L"usageCpuTemp", 0xE9CA,
     L"CPU temperature", L"Temperatura da CPU"},
    {IslandPref::MediaPanelVolume, L"islandMediaPanelVolume", 0xE767,
     L"Volume and mixer in the panel", L"Volume e mixer no painel"},
    {IslandPref::MediaPanelPillSwitches, L"islandMediaPanelPillSwitches", 0xE8AB,
     L"Pill switches in the panel", L"Chaves da pílula no painel"},
    {IslandPref::TimerFill, L"islandTimerFill", 0xE916,
     L"The timer fills the pill with color", L"O timer enche a pílula de cor"},
    {IslandPref::TimerFillOnly, L"islandTimerFillOnly", 0xED1A,
     L"Hide the numbers", L"Esconder os números"},
    {IslandPref::TaskDates, L"islandTaskDates", 0xE787,
     L"Dates on tasks", L"Datas nas tarefas"},
    {IslandPref::CalendarTasks, L"islandCalendarTasks", 0xE787,
     L"Tasks with a date in the calendar", L"Tarefas com data no calendário"},
    {IslandPref::CopyCodes, L"islandCopyCodes", 0xE8C8,
     L"Copy verification codes", L"Copiar códigos de verificação"},
    {IslandPref::PetAskPlay, L"islandPetAskPlay", 0xE7FC,
     L"She asks to play when bored", L"Ela pede para brincar quando entediada"},
    {IslandPref::AiCustom, L"islandAiCustom", kGlyphAiUsage,
     L"Custom (JSON file)", L"Personalizado (arquivo JSON)"},
    {IslandPref::ViceColors, L"islandViceColors", 0xE790, L"Neon colors",
     L"Cores do Neon"},
    {IslandPref::ViceOwnColor, L"islandViceOwnColor", 0xE790,
     L"Neon's own color", L"Cor própria do Neon"},
    {IslandPref::ViceFlow, L"islandViceFlow", 0xE706, L"Animated neon",
     L"Neon animado"},
    {IslandPref::ViceSpeed, L"islandViceSpeed", 0xE916, L"Neon speed",
     L"Velocidade do neon"},
    {IslandPref::ViceStrength, L"islandViceStrength", 0xE706,
     L"Neon strength", L"Intensidade do neon"},
    {IslandPref::ViceBlack, L"islandViceBlack", 0xE790,
     L"Pure black background", L"Fundo preto puro"},
    {IslandPref::ViceOwnBack, L"islandViceOwnBack", 0xE790,
     L"Your own colors under the neon", L"Cores próprias sob o neon"},
    {IslandPref::VicePause, L"islandVicePause", 0xE769,
     L"Power menu as a pause menu", L"Menu de energia como menu de pausa"},
    {IslandPref::BannerTime, L"islandBannerTime", 0xE916, L"Banner time",
     L"Tempo do aviso"},
    {IslandPref::NoticeBluetoothLow, L"islandNoticeBluetoothLow", 0xE7F6,
     L"Bluetooth headset battery low", L"Bateria fraca do fone Bluetooth"},
    {IslandPref::LauncherKey, L"islandLauncherKey", kGlyphLauncher,
     L"Shortcut: open the apps launcher", L"Atalho: abrir o lançador de apps"},
    {IslandPref::BannerApart, L"islandBannerApart", 0xE8E9,
     L"Banner size apart from the island", L"Tamanho do aviso separado da ilha"},
    {IslandPref::MediaTimesAlways, L"islandMediaTimesAlways", 0xE890,
     L"Song times always shown", L"Tempos da música sempre visíveis"},
    {IslandPref::MediaTotalTime, L"islandMediaTotalTime", 0xE916,
     L"Song length instead of time left",
     L"Duração da música em vez do tempo restante"},
    {IslandPref::WeekdayFull, L"islandWeekdayFull", 0xE787,
     L"Weekday in full", L"Dia da semana por extenso"},
    {IslandPref::BrightnessStep, L"islandBrightnessStep", 0xE706,
     L"Brightness wheel step", L"Passo do brilho na roda"},
    {IslandPref::ActionPages, L"islandActionPages", 0xE8A7,
     L"Right click opens Windows' page",
     L"Clique direito abre a página do Windows"},
    {IslandPref::PetRoom, L"islandPetRoom", 0xE740,
     L"Room on her small pill", L"Espaço na pílula pequena dela"},
    {IslandPref::AiPillLimit, L"islandAiPillLimit", kGlyphAiUsage,
     L"AI limits on the pill", L"Limites de IA na pílula"},
    {IslandPref::AiPillShows, L"islandAiPillShows", kGlyphAiUsage,
     L"Each AI limit shows", L"Cada limite de IA mostra"},
    {IslandPref::PetLineShift, L"islandPetLineShift", 0xE74B,
     L"Her height on the hidden island", L"Altura dela na ilha escondida"},
    {IslandPref::ToothlessEyes, L"islandToothlessEyes", 0xE7B3,
     L"Toothless' head, with the dragon eyes", L"Cabeça do Banguela, com os olhos de dragão"},
    {IslandPref::ToothlessPet, L"islandToothlessPet", kGlyphToothless,
     L"A second Faísca, wrapped in Toothless' head", L"Uma segunda Faísca, na cabeça do Banguela"},
    {IslandPref::ToothlessEyeTheme, L"islandToothlessEyeTheme", 0xE790,
     L"Toothless' eyes' colors", L"Cores dos olhos do Banguela"},
    {IslandPref::ToothlessBody, L"islandToothlessBody", 0xE790,
     L"Toothless' color", L"Cor do Banguela"},
    {IslandPref::ToothlessPetColor, L"islandToothlessPetColor", 0xE790,
     L"Toothless' pet's color", L"Cor do bichinho do Banguela"},
    {IslandPref::ToothlessPetOwnColor, L"islandToothlessPetOwnColor", 0xE790,
     L"Toothless' pet's own color", L"Cor própria do bichinho do Banguela"},
    {IslandPref::ToothlessPetPersonality, L"islandToothlessPetPersonality",
     0xE76E, L"Toothless' pet's personality", L"Personalidade do bichinho do Banguela"},
    {IslandPref::ToothlessPetBusyLimit, L"islandToothlessPetBusyLimit",
     0xE9D9, L"Toothless' pet working hard from", L"Bichinho do Banguela trabalhando pesado a partir de"},
    {IslandPref::ToothlessPetSize, L"islandToothlessPetSize", 0xE740,
     L"Toothless' pet's size", L"Tamanho do bichinho do Banguela"},
    {IslandPref::ToothlessPetMoodColor, L"islandToothlessPetMoodColor",
     0xE790, L"Toothless' pet's color changes with the mood",
     L"Cor do bichinho do Banguela muda com o humor"},
    {IslandPref::ToothlessPetFollow, L"islandToothlessPetFollow", 0xE8B0,
     L"Toothless' pet's eyes follow the mouse",
     L"Os olhos do bichinho do Banguela seguem o mouse"},
    {IslandPref::ToothlessPetDance, L"islandToothlessPetDance", 0xE770,
     L"Toothless' pet dances", L"Bichinho do Banguela dança"},
    {IslandPref::ToothlessPetReacts, L"islandToothlessPetReacts", 0xE765,
     L"Toothless' pet reacts to events", L"Bichinho do Banguela reage a eventos"},
    {IslandPref::ToothlessPetLeak, L"islandToothlessPetLeak", 0xE74B,
     L"Toothless' pet can go beyond the pill",
     L"Bichinho do Banguela pode sair da pílula"},
    {IslandPref::ToothlessPetCarePace, L"islandToothlessPetCarePace", 0xE765,
     L"How fast Toothless' pet asks", L"Com que frequência o bichinho do Banguela pede"},
    {IslandPref::ToothlessPetCare, L"islandToothlessPetCare", 0xE713,
     L"Toothless' pet needs care", L"Bichinho do Banguela precisa de cuidados"},
    {IslandPref::ToothlessPetGames, L"islandToothlessPetGames", 0xE773,
     L"Toothless' pet plays games", L"Bichinho do Banguela joga"},
    {IslandPref::ToothlessPetSoundVolume, L"islandToothlessPetSoundVolume",
     0xE767, L"Toothless' pet's volume", L"Volume do bichinho do Banguela"},
    {IslandPref::ToothlessPetSounds, L"islandToothlessPetSounds", 0xE8D6,
     L"Toothless' pet's sounds", L"Sons do bichinho do Banguela"},
    {IslandPref::ToothlessPetGlow, L"islandToothlessPetGlow", 0xE706,
     L"Toothless' pet glows", L"Bichinho do Banguela brilha"},
    {IslandPref::ToothlessPetReactAll, L"islandToothlessPetReactAll", 0xE767,
     L"Toothless' pet reacts to everything", L"Bichinho do Banguela reage a tudo"},
    {IslandPref::ToothlessPetReactNotify, L"islandToothlessPetReactNotify",
     0xEA8F, L"Toothless' pet reacts to notifications",
     L"Bichinho do Banguela reage a notificações"},
    {IslandPref::ToothlessPetReactFiles, L"islandToothlessPetReactFiles",
     0xE8B7, L"Toothless' pet reacts to file copies",
     L"Bichinho do Banguela reage a cópias de arquivos"},
    {IslandPref::ToothlessPetReactDownload, L"islandToothlessPetReactDownload",
     0xE896, L"Toothless' pet reacts to downloads",
     L"Bichinho do Banguela reage a downloads"},
    {IslandPref::ToothlessPetReactScreenshot, L"islandToothlessPetReactScreenshot",
     0xE722, L"Toothless' pet reacts to screenshots",
     L"Bichinho do Banguela reage a capturas de tela"},
    {IslandPref::ToothlessPetReactVolume, L"islandToothlessPetReactVolume",
     0xE767, L"Toothless' pet reacts to volume changes",
     L"Bichinho do Banguela reage a mudanças de volume"},
    {IslandPref::ToothlessPetReactUsb, L"islandToothlessPetReactUsb", 0xE88E,
     L"Toothless' pet reacts to USB drives",
     L"Bichinho do Banguela reage a pendrives"},
    {IslandPref::ToothlessPetReactCharger, L"islandToothlessPetReactCharger",
     0xE83F, L"Toothless' pet reacts to the charger",
     L"Bichinho do Banguela reage ao carregador"},
    {IslandPref::ToothlessPetReactWifiDown, L"islandToothlessPetReactWifiDown",
     0xE701, L"Toothless' pet reacts to Wi-Fi going down",
     L"Bichinho do Banguela reage ao Wi-Fi caindo"},
    {IslandPref::ToothlessPetReactWifiUp, L"islandToothlessPetReactWifiUp",
     0xE701, L"Toothless' pet reacts to Wi-Fi coming back",
     L"Bichinho do Banguela reage ao Wi-Fi voltando"},
    {IslandPref::ToothlessPetReactSong, L"islandToothlessPetReactSong",
     0xE8D6, L"Toothless' pet reacts to song changes",
     L"Bichinho do Banguela reage a mudanças de música"},
    {IslandPref::ToothlessPetReactPomodoro, L"islandToothlessPetReactPomodoro",
     0xE916, L"Toothless' pet reacts to Pomodoro timers",
     L"Bichinho do Banguela reage a timers Pomodoro"},
    {IslandPref::ToothlessPetReactReminder, L"islandToothlessPetReactReminder",
     0xE9D5, L"Toothless' pet reacts to reminders",
     L"Bichinho do Banguela reage a lembretes"},
    {IslandPref::ToothlessPetRoom, L"islandToothlessPetRoom", 0xE74B,
     L"Room on Toothless' pet's small pill",
     L"Espaço na pílula pequena do bichinho do Banguela"},
    {IslandPref::ToothlessPetLineShift, L"islandToothlessPetLineShift",
     0xE74B, L"Toothless' pet's height on the hidden island",
     L"Altura do bichinho do Banguela na ilha escondida"},
    {IslandPref::ToothlessPetAskPlay, L"islandToothlessPetAskPlay", 0xE773,
     L"Toothless' pet asks to play", L"Bichinho do Banguela pede para brincar"},
    {IslandPref::ToothlessPetEyes, L"islandToothlessPetEyes", 0xE7B3,
     L"Toothless' pet shows eyes on the pill, its head on hover",
     L"Bichinho do Banguela mostra olhos na pílula e a cabeça ao passar o mouse"},
};

// The groups of items on the pill, which can be put in another order in the
// island's settings (the minimize button always ends it).
enum class PillGroup {
    Apps,
    Tray,
    Network,
    Volume,
    Battery,
    Clock,
    Bell,
    Media,
    Power,
    Usage,
    Theme,
    Microphone,
    Notes,
    Tasks,
    Shortcuts,
    Weather,
    Updates,
    Profiles,
    Brightness,
    InputMethod,
    Privacy,
    Drives,
    Desktops,
    // The control center's buttons chosen for the pill, each on its own
    // (see kPillActions): Wi-Fi here, the others after the wallpaper.
    ActionNetwork,
    Folders,
    Wallpaper,
    ActionBluetooth,
    ActionNightLight,
    ActionHotspot,
    ActionAirplane,
    ActionProject,
    ActionCast,
    ActionCaptions,
    ActionAccessibility,
    ActionScreenshot,
    ActionLock,
    ActionEmoji,
    ActionClipboard,
    ActionTaskManager,
    ActionCalculator,
    ActionExplorer,
    ActionKomorebi,
    // komorebi's layout on this monitor, and the app in focus on it.
    KomorebiLayout,
    FocusedApp,
    // (A control center button added later: after the others.)
    ActionShowDesktop,
    // (Items added in 2.1: after the others.)
    NetSpeed,
    WorldClocks,
    Countdown,
    RecycleBin,
    ActionOnScreenKeyboard,
    Timer,
    Visualizer,
    // What's playing's cover and title, and its buttons, each placed on its
    // own (they were part of Media; old orders put them right after it, see
    // DecodePillOrder).
    MediaTitle,
    MediaButtons,
    // The line of the song sung now (see Island::m_lyricsLine).
    Lyrics,
    // (Items added in 3.0: after the others.)
    AiUsage,
    Commands,
    Shelf,
    // (The dragon's eyes: after the others.)
    Eyes,
    // (Items added in 3.1: after the others.)
    ActionTouchKeyboard,
    ActionWindowsSettings,
    ActionStartMenuKeys,
    // The apps launcher (see LauncherPanel).
    Launcher,
    // Faísca, the pet (after the clock in the order, see GroupBefore).
    Pet,
    // A duplicate of the dragon's eyes, wrapped in Toothless' head (after
    // the eyes in the order, see GroupBefore).
    ToothlessEyes,
    // A duplicate of Faísca, wrapped in Toothless' head too (after her in
    // the order, see GroupBefore).
    ToothlessPet,
    Count
};
constexpr int kPillGroups = (int)PillGroup::Count;
// The per-app "hidden groups" bit mask (see IslandPlace::hidden,
// GloballyHiddenGroups): 128 bits, so kPillGroups can grow past 64 without a
// PillGroup removal each time. Two 64-bit words, not unsigned __int128: the
// 32-bit build (Windhawk compiles both) has no __int128. It has only what the
// mask is used for: shifts, the bit operators and a test for "any bit".
struct PillMask {
    unsigned long long lo = 0;
    unsigned long long hi = 0;
    constexpr PillMask() = default;
    constexpr PillMask(unsigned long long low) : lo(low) {}
    constexpr PillMask(unsigned long long low, unsigned long long high)
        : lo(low), hi(high) {}
    constexpr explicit operator bool() const { return lo || hi; }
    constexpr PillMask operator~() const { return {~lo, ~hi}; }
    constexpr PillMask operator|(PillMask o) const {
        return {lo | o.lo, hi | o.hi};
    }
    constexpr PillMask operator&(PillMask o) const {
        return {lo & o.lo, hi & o.hi};
    }
    constexpr PillMask operator^(PillMask o) const {
        return {lo ^ o.lo, hi ^ o.hi};
    }
    constexpr PillMask& operator|=(PillMask o) { return *this = *this | o; }
    constexpr PillMask& operator&=(PillMask o) { return *this = *this & o; }
    constexpr PillMask& operator^=(PillMask o) { return *this = *this ^ o; }
    // (Wraps around at 128 bits, like the unsigned types.)
    constexpr PillMask operator+(PillMask o) const {
        const unsigned long long sum = lo + o.lo;
        return {sum, hi + o.hi + (sum < lo ? 1ull : 0ull)};
    }
    constexpr PillMask operator<<(int n) const {
        if (n <= 0) {
            return *this;
        }
        if (n >= 128) {
            return {};
        }
        if (n >= 64) {
            return {0, lo << (n - 64)};
        }
        return {lo << n, (hi << n) | (lo >> (64 - n))};
    }
    constexpr PillMask operator>>(int n) const {
        if (n <= 0) {
            return *this;
        }
        if (n >= 128) {
            return {};
        }
        if (n >= 64) {
            return {hi >> (n - 64), 0};
        }
        return {(lo >> n) | (hi << (64 - n)), hi >> n};
    }
    // Divided by 10 in place: the remainder (for PillMaskToWString).
    unsigned DivMod10() {
        const unsigned limbs[4] = {(unsigned)(hi >> 32), (unsigned)hi,
                                   (unsigned)(lo >> 32), (unsigned)lo};
        unsigned long long quotient[4] = {};
        unsigned long long rest = 0;
        for (int i = 0; i < 4; i++) {
            const unsigned long long now = (rest << 32) | limbs[i];
            quotient[i] = now / 10;
            rest = now % 10;
        }
        hi = (quotient[0] << 32) | quotient[1];
        lo = (quotient[2] << 32) | quotient[3];
        return (unsigned)rest;
    }
};
// The `count` lowest bits.
constexpr PillMask PillMaskBelow(int count) {
    return count <= 0 ? PillMask{} : (~PillMask{}) >> (128 - count);
}

// Separators on the pill: a thin line between two groups, put in the order
// with them. Each one in an order is a value past the real groups
// (kPillGroups and its number there, up to kMaxPillSeparators), kept as a '-'
// in the order's text (see EncodePillOrder; the numbers are given again in
// the order they come in). The settings' "+" chip, which adds one, is the
// value after the last.
constexpr int kMaxPillSeparators = 8;
constexpr PillGroup kAddSeparatorChip =
    (PillGroup)(kPillGroups + kMaxPillSeparators);

bool IsPillSeparator(PillGroup group) {
    return (int)group >= kPillGroups &&
           (int)group < kPillGroups + kMaxPillSeparators;
}

bool OrderHasSeparator(const std::vector<PillGroup>& order) {
    return std::any_of(order.begin(), order.end(), IsPillSeparator);
}

// Where the Bar's items split into its two corners (islandBarCorners)
// without the clock in the middle: the left end of the first separator line.
// The items before it go to the left corner, the rest (the clock among them,
// as the order has it) to the right one. -1: no split (the clock in the
// middle splits them, or there is no line).
float BarCornerSplit(const std::vector<IslandSlot>& slots,
                     bool corners,
                     bool clockCentered) {
    if (!corners || clockCentered) {
        return -1;
    }
    for (const auto& slot : slots) {
        if (slot.font == kPillSeparatorFont) {
            return slot.rect.left;
        }
    }
    return -1;
}

// The Bar in three parts (islandBarCorners with two separator lines in the
// order, M27): the groups before the first line go to the left corner, the
// ones between the lines to the middle of the screen (the clock too, when it
// is kept in the middle), the rest to the right corner. With one line the
// Bar splits in two (see BarCornerSplit).
constexpr int kBarParts = 3;

bool BarHasThreeParts(const std::vector<PillGroup>& order, bool corners) {
    return corners &&
           std::count_if(order.begin(), order.end(), IsPillSeparator) >= 2;
}

// The part each group is in: how many lines come before it in the order (the
// third line and the others are inside the last part). The clock kept in the
// middle (`clockCentered`) is in the middle part, wherever the order has it
// (it is laid out among that part's items).
std::array<int, kPillGroups> BarPartOfGroups(
    const std::vector<PillGroup>& order,
    bool clockCentered) {
    std::array<int, kPillGroups> parts{};
    int lines = 0;
    for (const PillGroup group : order) {
        if (IsPillSeparator(group)) {
            lines++;
        } else {
            parts[(int)group] = std::min(lines, kBarParts - 1);
        }
    }
    if (clockCentered) {
        parts[(int)PillGroup::Clock] = 1;
    }
    return parts;
}

// Puts the slots of the Bar's three parts along its `width`: the first
// against the left end, the last against the right one, the middle one in
// the middle of the screen as far as the sides leave room (it never goes over
// them). Only the first `real` slots are items; the ones after are groups
// fading out (see Island::m_groupSwap), which go with the part nearest to
// them. The first line of the second part and of the third isn't drawn: the
// gap is the split.
void PlaceBarParts(std::vector<IslandSlot>& slots,
                   size_t real,
                   const std::array<int, kPillGroups>& parts,
                   float width,
                   float padding) {
    const float none = std::numeric_limits<float>::max();
    float from[kBarParts] = {none, none, none};
    float to[kBarParts] = {-none, -none, -none};
    bool started[kBarParts] = {true, false, false};
    std::vector<int> part(slots.size(), 0);
    int last = 0;
    for (size_t i = 0; i < slots.size() && i < real; i++) {
        IslandSlot& slot = slots[i];
        if (slot.group >= 0 && slot.group < kPillGroups) {
            last = parts[slot.group];
        }
        part[i] = last;
        if (slot.font != kPillSeparatorFont) {
            from[last] = std::min(from[last], slot.rect.left);
            to[last] = std::max(to[last], slot.rect.right);
        } else if (!started[last]) {
            started[last] = true;
            slot.scale = 0;
        }
    }
    for (size_t i = real; i < slots.size(); i++) {
        IslandSlot& slot = slots[i];
        if (slot.font == kPillSeparatorFont) {
            slot.scale = 0;
            continue;
        }
        const float middle = (slot.rect.left + slot.rect.right) / 2;
        float nearest = none;
        for (int p = 0; p < kBarParts; p++) {
            if (from[p] > to[p]) {
                continue;
            }
            const float away = middle < from[p] ? from[p] - middle
                               : middle > to[p]  ? middle - to[p]
                                                 : 0;
            if (away < nearest) {
                nearest = away;
                part[i] = p;
            }
        }
    }
    const auto has = [&](int p) { return from[p] <= to[p]; };
    float shift[kBarParts] = {padding, 0, 0};
    if (has(2)) {
        shift[2] = width - padding - to[2];
    }
    if (has(1)) {
        // Between the sides (they keep the gaps they were laid out with).
        const float least = has(0) ? shift[0] : padding - from[1];
        const float most = has(2) ? shift[2] : width - padding - to[1];
        shift[1] = std::clamp(std::round(width / 2 - (from[1] + to[1]) / 2),
                              least, std::max(least, most));
    }
    for (size_t i = 0; i < slots.size(); i++) {
        slots[i].rect.left += shift[part[i]];
        slots[i].rect.right += shift[part[i]];
    }
}

struct PillGroupInfo {
    WCHAR glyph;
    PCWSTR english;
    PCWSTR portuguese;
};

const PillGroupInfo kPillGroupInfo[kPillGroups] = {
    {0xE71D, L"Apps with notifications", L"Apps com notificações"},
    {0xE712, L"Other apps' tray icons", L"Ícones dos outros apps"},
    {kGlyphControlCenter, L"Control center", L"Central de controle"},
    {0xE767, L"Volume", L"Volume"},
    {0xE83F, L"Battery", L"Bateria"},
    {0xE823, L"Clock", L"Relógio"},
    {0xEA8F, L"Notifications (bell)", L"Notificações (sino)"},
    {0xE8D6, L"What's playing", L"O que está tocando"},
    {0xE7E8, L"Power button", L"Botão de desligar"},
    {0xE9D9, L"CPU, RAM, VRAM and GPU use",
     L"Uso de CPU, RAM, VRAM e GPU"},
    {0xE7A1, L"Light and dark mode", L"Modo claro e escuro"},
    {0xE720, L"Microphone", L"Microfone"},
    {0xE70B, L"Notes", L"Anotações"},
    {0xE9D5, L"Tasks", L"Tarefas"},
    {0xE765, L"Keyboard shortcuts", L"Atalhos do teclado"},
    {0xE753, L"Weather", L"Clima"},
    {0xE895, L"Updates", L"Atualizações"},
    {0xE748, L"Profiles", L"Perfis"},
    {0xE706, L"Screen brightness", L"Brilho da tela"},
    {0xE774, L"Keyboard language", L"Idioma do teclado"},
    {0xEA18, L"Microphone, camera and location in use",
     L"Microfone, câmera e localização em uso"},
    {0xE88E, L"USB drives", L"Pendrives"},
    {0xE7C4, L"Virtual desktops", L"Áreas de trabalho virtuais"},
    {0xE701, L"Wi-Fi / network", L"Wi-Fi / rede"},
    {0xE8B7, L"Folders and places", L"Pastas e locais"},
    {0xE8B9, L"Wallpaper", L"Papel de parede"},
    {0xE702, L"Bluetooth", L"Bluetooth"},
    {0xF08C, L"Night light", L"Luz noturna"},
    {0xE88A, L"Mobile hotspot", L"Hotspot móvel"},
    {0xE709, L"Airplane mode", L"Modo avião"},
    {0xEBC6, L"Project", L"Projetar"},
    {0xEC15, L"Cast", L"Transmitir"},
    {0xE7F0, L"Captions", L"Legendas"},
    {0xE776, L"Accessibility", L"Acessibilidade"},
    {0xE722, L"Screenshot", L"Captura de tela"},
    {0xE72E, L"Lock", L"Bloquear"},
    {0xE76E, L"Emoji", L"Emojis"},
    {0xF0E3, L"Clipboard", L"Área de transferência"},
    {0xE9D9, L"Task Manager", L"Gerenciador de Tarefas"},
    {0xE8EF, L"Calculator", L"Calculadora"},
    {0xEC50, L"File Explorer", L"Explorador de Arquivos"},
    {kGlyphKomorebi, L"komorebi", L"komorebi"},
    {kGlyphKomorebiLayout, L"komorebi's layout", L"Layout do komorebi"},
    {kGlyphFocusedApp, L"App in focus", L"App em foco"},
    {0xE7F4, L"Show desktop", L"Mostrar área de trabalho"},
    {0xEC4A, L"Network speed", L"Velocidade da rede"},
    {0xE909, L"World clocks", L"Relógios mundiais"},
    {0xE916, L"Next event", L"Próximo evento"},
    {0xE74D, L"Recycle Bin", L"Lixeira"},
    {0xE765, L"On-screen keyboard", L"Teclado virtual"},
    {0xE916, L"Timer, stopwatch and Pomodoro", L"Timer, cronômetro e Pomodoro"},
    {0xE8D6, L"Audio visualizer", L"Visualizador de áudio"},
    {0xEB9F, L"Cover and title", L"Capa e título"},
    {0xE768, L"Media buttons", L"Botões de mídia"},
    {0xEC4F, L"Song lyrics", L"Letra da música"},
    {kGlyphAiUsage, L"AI usage", L"Uso de IA"},
    {0xE756, L"Your commands", L"Seus comandos"},
    {0xE7B8, L"Shelf", L"Prateleira"},
    {0xE7B3, L"Dragon eyes", L"Olhos de dragão"},
    {0xEDA4, L"Touch keyboard", L"Teclado touch"},
    {0xE713, L"Windows Settings", L"Configurações do Windows"},
    {0xE8FD, L"Win+X menu", L"Menu Win+X"},
    {kGlyphLauncher, L"Apps (launcher)", L"Apps (lançador)"},
    {kGlyphPet, L"Faísca", L"Faísca"},
    {0xE7B3, L"Toothless' head", L"Cabeça do Banguela"},
    {kGlyphToothless, L"Faísca (Toothless' head)", L"Faísca (cabeça do Banguela)"},
};

// Whether any of the processor (use and temperature), memory, video
// memory, GPU use and GPU temperature items is shown (the usage group has
// a switch for each).
bool AnyUsageShown() {
    return g_settings.usageCpu || g_settings.usageRam ||
           g_settings.usageVram || g_settings.usageGpu ||
           g_settings.usageGpuTemp || g_settings.usageCpuTemp;
}

int GetIslandPref(IslandPref pref);
int PillGroupPref(PillGroup group);

// Whether a group is on the pill (for all apps): its option on, or always.
bool PillGroupOn(PillGroup group) {
    const int pref = PillGroupPref(group);
    if (pref >= 0) {
        return GetIslandPref((IslandPref)pref) != 0;
    }
    return group != PillGroup::Usage || AnyUsageShown();
}

// The control center's buttons that can go on the pill (each its own
// option, kept as a bit of pillActions in this order, and its own group of
// the pill, ordered with the others; the control center's own order is
// another).
struct PillAction {
    IslandPref pref;
    ControlId id;
    PillGroup group;
};
constexpr PillAction kPillActions[] = {
    {IslandPref::ActionNetwork, ControlId::Network, PillGroup::ActionNetwork},
    {IslandPref::ActionBluetooth, ControlId::Bluetooth, PillGroup::ActionBluetooth},
    {IslandPref::ActionNightLight, ControlId::NightLight, PillGroup::ActionNightLight},
    {IslandPref::ActionHotspot, ControlId::Hotspot, PillGroup::ActionHotspot},
    {IslandPref::ActionAirplane, ControlId::Airplane, PillGroup::ActionAirplane},
    {IslandPref::ActionProject, ControlId::Project, PillGroup::ActionProject},
    {IslandPref::ActionCast, ControlId::Cast, PillGroup::ActionCast},
    {IslandPref::ActionCaptions, ControlId::Captions, PillGroup::ActionCaptions},
    {IslandPref::ActionAccessibility, ControlId::Accessibility, PillGroup::ActionAccessibility},
    {IslandPref::ActionScreenshot, ControlId::Screenshot, PillGroup::ActionScreenshot},
    {IslandPref::ActionLock, ControlId::Lock, PillGroup::ActionLock},
    {IslandPref::ActionEmoji, ControlId::Emoji, PillGroup::ActionEmoji},
    {IslandPref::ActionClipboard, ControlId::Clipboard, PillGroup::ActionClipboard},
    {IslandPref::ActionTaskManager, ControlId::TaskManager, PillGroup::ActionTaskManager},
    {IslandPref::ActionCalculator, ControlId::Calculator, PillGroup::ActionCalculator},
    {IslandPref::ActionExplorer, ControlId::Explorer, PillGroup::ActionExplorer},
    {IslandPref::ActionKomorebi, ControlId::Komorebi, PillGroup::ActionKomorebi},
    {IslandPref::ActionShowDesktop, ControlId::ShowDesktop, PillGroup::ActionShowDesktop},
    {IslandPref::ActionOnScreenKeyboard, ControlId::OnScreenKeyboard, PillGroup::ActionOnScreenKeyboard},
    {IslandPref::ActionTouchKeyboard, ControlId::TouchKeyboard, PillGroup::ActionTouchKeyboard},
    {IslandPref::ActionWindowsSettings, ControlId::WindowsSettings, PillGroup::ActionWindowsSettings},
    {IslandPref::ActionStartMenuKeys, ControlId::StartMenuKeys, PillGroup::ActionStartMenuKeys},
};

// A control center button's page in Windows' Settings, opened by its right
// click on the pill (like Windows' quick settings' "Go to Settings"), or
// null: the shortcuts have none (their right click shows the settings
// bubble, as anywhere on the pill).
PCWSTR PillActionPage(ControlId id) {
    switch (id) {
        case ControlId::Network:
            return L"ms-settings:network";
        case ControlId::Bluetooth:
            return L"ms-settings:bluetooth";
        case ControlId::NightLight:
            return L"ms-settings:nightlight";
        case ControlId::Hotspot:
            return L"ms-settings:network-mobilehotspot";
        case ControlId::Airplane:
            return L"ms-settings:network-airplanemode";
        case ControlId::Project:
        case ControlId::Cast:
            return L"ms-settings:display";
        case ControlId::Captions:
            return L"ms-settings:easeofaccess-closedcaptioning";
        case ControlId::Accessibility:
            return L"ms-settings:easeofaccess";
        default:
            return nullptr;
    }
}

// The button a group is (its index in kPillActions), or -1.
int PillActionOfGroup(PillGroup group) {
    for (size_t i = 0; i < ARRAYSIZE(kPillActions); i++) {
        if (kPillActions[i].group == group) {
            return (int)i;
        }
    }
    return -1;
}

int PillActionIndex(IslandPref pref) {
    for (size_t i = 0; i < ARRAYSIZE(kPillActions); i++) {
        if (kPillActions[i].pref == pref) {
            return (int)i;
        }
    }
    return -1;
}

// A pill action's option set in pillActions.
void SetPillActionBit(IslandPref pref, bool on) {
    const int index = PillActionIndex(pref);
    if (index >= 0) {
        g_settings.pillActions = on ? g_settings.pillActions | (1u << index)
                                    : g_settings.pillActions & ~(1u << index);
    }
}

// The groups that go online (weather, updates) show only with their own
// option on: an app's own icons can hide them, never turn them on.
bool OnlineGroupAllowed(PillGroup group) {
    switch (group) {
        case PillGroup::Weather:
            return g_settings.islandWeather;
        case PillGroup::Updates:
            return g_settings.islandUpdates;
        default:
            return true;
    }
}

// The settings' profiles: the island's options saved under a name (for work,
// for games, one with everything on...), applied again with a click. Each is
// kept in a value of its own ("profile" and its id), listed in "profiles";
// "profileActive" is the one applied last (see ApplyProfile).
struct IslandProfile {
    int id;
    std::wstring name;
};
constexpr size_t kMaxProfiles = 10;
constexpr size_t kMaxProfileName = 32;
std::vector<IslandProfile> g_profiles;
int g_activeProfile = -1;
// While a profile is applied, its options don't each redraw the island (it
// does once at the end).
bool g_applyingProfile = false;
void LoadProfiles();
std::wstring NewProfileName();
// Each returns -1 or false when it can't (no room, no such profile).
int AddProfile(const std::wstring& name);
void UpdateProfile(int id);
void SaveActiveProfile();
void RenameProfile(int id, const std::wstring& name);
void DeleteProfile(int id);
bool ApplyProfile(int id);
// Whether the settings are no longer the ones saved in a profile.
bool ProfileChanged(int id);
// The profile the current island shows: the one in use, or another
// monitor's own (-1: the main island's settings).
int ChosenProfile();
// Everything the user made and chose in the island, as text for a file
// (see kBackupValues), and put back from one (false if it isn't one).
std::wstring CaptureBackup();
bool RestoreBackup(const std::wstring& text);
std::wstring LogsText();
void OpenWindhawk();
// The island's settings, opened from another panel.
void OpenIslandSettingsFromPanel();

// Profiles that turn on by themselves (#6166): one with an app in front
// (back to the one in use before when another app comes, unless it stays,
// see CheckAutoProfile), or one with a style chosen. Kept for every
// profile, in "autoProfiles": the profile's id, a kind ("a" an app's ID,
// "s" a style as IslandPref::Bar, "k" staying after its app) and its value,
// tab-separated, a line each. An app or a style turns on one profile at
// most.
struct AutoProfileRule {
    int id;
    WCHAR kind;
    std::wstring value;
};
constexpr size_t kMaxAutoProfileRules = 40;
std::vector<AutoProfileRule> g_autoProfileRules;
// (Read again after the profiles are, see LoadProfiles.)
bool g_autoProfileRulesRead = false;

const std::vector<AutoProfileRule>& AutoProfileRules() {
    if (g_autoProfileRulesRead) {
        return g_autoProfileRules;
    }
    g_autoProfileRulesRead = true;
    g_autoProfileRules.clear();
    const std::wstring value = GetWholeStringValue(L"autoProfiles", 8192);
    for (const std::wstring& text : SplitTextLines(value)) {
        const size_t tab = text.find(L'\t');
        if (tab != std::wstring::npos && tab + 3 < text.size() &&
            text[tab + 2] == L'\t' &&
            g_autoProfileRules.size() < kMaxAutoProfileRules) {
            g_autoProfileRules.push_back(
                {_wtoi(text.c_str()), text[tab + 1], text.substr(tab + 3)});
        }
    }
    return g_autoProfileRules;
}

bool ProfileExists(int id) {
    return std::any_of(
        g_profiles.begin(), g_profiles.end(),
        [id](const IslandProfile& profile) { return profile.id == id; });
}

bool AutoProfileHas(int id, WCHAR kind, const std::wstring& value) {
    return std::any_of(AutoProfileRules().begin(), AutoProfileRules().end(),
                       [&](const AutoProfileRule& rule) {
                           return rule.id == id && rule.kind == kind &&
                                  _wcsicmp(rule.value.c_str(),
                                           value.c_str()) == 0;
                       });
}

// The profile an app (kind "a") or a style ("s") turns on, or -1.
int AutoProfileFor(WCHAR kind, const std::wstring& value) {
    for (const auto& rule : AutoProfileRules()) {
        if (rule.kind == kind &&
            _wcsicmp(rule.value.c_str(), value.c_str()) == 0 &&
            ProfileExists(rule.id)) {
            return rule.id;
        }
    }
    return -1;
}

// The apps turning profile `id` on.
std::vector<std::wstring> AutoProfileApps(int id) {
    std::vector<std::wstring> apps;
    for (const auto& rule : AutoProfileRules()) {
        if (rule.id == id && rule.kind == L'a') {
            apps.push_back(rule.value);
        }
    }
    return apps;
}

// A rule on or off (an app or a style taken from another profile; the
// deleted profiles' rules go).
void SetAutoProfileRule(int id, WCHAR kind, const std::wstring& value,
                        bool on) {
    std::vector<AutoProfileRule> rules = AutoProfileRules();
    std::erase_if(rules, [&](const AutoProfileRule& rule) {
        return !ProfileExists(rule.id) ||
               (rule.kind == kind &&
                _wcsicmp(rule.value.c_str(), value.c_str()) == 0 &&
                (kind != L'k' || rule.id == id));
    });
    if (on && rules.size() < kMaxAutoProfileRules) {
        rules.push_back({id, kind, value});
    }
    std::wstring text;
    for (const auto& rule : rules) {
        text += std::to_wstring(rule.id) + L"\t" + rule.kind + L"\t" +
                rule.value + L"\n";
    }
    SetStoredString(L"autoProfiles", text.c_str());
    g_autoProfileRules = std::move(rules);
}

// A profile applied by hand: the app's one no longer goes back.
void ForgetAutoProfile();

// Each group's option (the ones that have one; see PillActionOfGroup for
// the rest).
struct PillGroupPrefInfo {
    PillGroup group;
    IslandPref pref;
};
constexpr PillGroupPrefInfo kGroupPrefs[] = {
    {PillGroup::Apps, IslandPref::NotificationApps},
    {PillGroup::KomorebiLayout, IslandPref::KomorebiLayout},
    {PillGroup::FocusedApp, IslandPref::FocusedApp},
    {PillGroup::Tray, IslandPref::Tray},
    {PillGroup::Network, IslandPref::Network},
    {PillGroup::Volume, IslandPref::Volume},
    {PillGroup::Battery, IslandPref::Battery},
    {PillGroup::Bell, IslandPref::Bell},
    {PillGroup::Media, IslandPref::Media},
    {PillGroup::Power, IslandPref::Power},
    {PillGroup::Theme, IslandPref::ThemeButton},
    {PillGroup::Microphone, IslandPref::Microphone},
    {PillGroup::Notes, IslandPref::Notes},
    {PillGroup::Tasks, IslandPref::Tasks},
    {PillGroup::Shortcuts, IslandPref::Shortcuts},
    {PillGroup::Weather, IslandPref::Weather},
    {PillGroup::Updates, IslandPref::Updates},
    {PillGroup::Profiles, IslandPref::Profiles},
    {PillGroup::Brightness, IslandPref::Brightness},
    {PillGroup::InputMethod, IslandPref::InputMethod},
    {PillGroup::Privacy, IslandPref::Privacy},
    {PillGroup::Drives, IslandPref::UsbDrives},
    {PillGroup::Desktops, IslandPref::Desktops},
    {PillGroup::Folders, IslandPref::Folders},
    {PillGroup::Wallpaper, IslandPref::Wallpaper},
    {PillGroup::NetSpeed, IslandPref::NetSpeed},
    {PillGroup::WorldClocks, IslandPref::WorldClocks},
    {PillGroup::Countdown, IslandPref::Countdown},
    {PillGroup::RecycleBin, IslandPref::RecycleBin},
    {PillGroup::Timer, IslandPref::Timer},
    {PillGroup::Visualizer, IslandPref::Visualizer},
    {PillGroup::Lyrics, IslandPref::Lyrics},
    {PillGroup::MediaTitle, IslandPref::MediaTitle},
    {PillGroup::MediaButtons, IslandPref::MediaButtons},
    {PillGroup::AiUsage, IslandPref::AiUsage},
    {PillGroup::Commands, IslandPref::Commands},
    {PillGroup::Shelf, IslandPref::Shelf},
    {PillGroup::Eyes, IslandPref::Eyes},
    {PillGroup::Launcher, IslandPref::Launcher},
    {PillGroup::Pet, IslandPref::Pet},
    {PillGroup::ToothlessEyes, IslandPref::ToothlessEyes},
    {PillGroup::ToothlessPet, IslandPref::ToothlessPet},
};

// The option that shows a group, or -1 for the ones always there.
int PillGroupPref(PillGroup group) {
    for (const PillGroupPrefInfo& info : kGroupPrefs) {
        if (info.group == group) {
            return (int)info.pref;
        }
    }
    const int action = PillActionOfGroup(group);
    return action >= 0 ? (int)kPillActions[action].pref : -1;
}

// The order chosen (the island's thread, or while it's stopped), kept as
// text (see EncodePillOrder).
std::vector<PillGroup> g_pillOrder;

// An order of the pill's groups as text: a character each, from '0' (kept
// for all apps in "islandOrder", and for an app in its place), and a '-' for
// each separator (older versions leave those out).
std::wstring EncodePillOrder(const std::vector<PillGroup>& order) {
    std::wstring text;
    for (PillGroup group : order) {
        text += IsPillSeparator(group) ? L'-' : (WCHAR)(L'0' + (int)group);
    }
    return text;
}

// Faísca on some pill: the pet itself (islandPet) or its duplicate wrapped in
// Toothless' head (islandToothlessPet). What both share (her reactions, care,
// sounds, mood, personality, color; see PetSharedOption) follows this; what
// only the original has (its size, the line, the glow and leaving the pill)
// still follows islandPet.
bool PetOn() {
    return g_settings.islandPet || g_settings.islandToothlessPet;
}

// The group a missing one goes after (see DecodePillOrder): the one before
// it in the enum, with the control center's buttons together, and the
// media's parts after the note (they were in it).
int GroupBefore(PillGroup group, int index) {
    if (group == PillGroup::MediaTitle) {
        return (int)PillGroup::Media;
    }
    if (group == PillGroup::MediaButtons) {
        return (int)PillGroup::MediaTitle;
    }
    if (group == PillGroup::Lyrics) {
        return (int)PillGroup::MediaButtons;
    }
    if (group == PillGroup::AiUsage) {
        return (int)PillGroup::Usage;
    }
    if (group == PillGroup::Pet) {
        return (int)PillGroup::Clock;
    }
    if (group == PillGroup::Shelf) {
        return (int)PillGroup::Folders;
    }
    if (group == PillGroup::ToothlessEyes) {
        return (int)PillGroup::Eyes;
    }
    if (group == PillGroup::ToothlessPet) {
        return (int)PillGroup::Pet;
    }
    const int action = PillActionOfGroup(group);
    return action > 0 ? (int)kPillActions[action - 1].group : index - 1;
}

// The groups read back (each once), and the ones missing (all of them the
// first time, or a new one) after the group that comes before them in the
// usual order (see GroupBefore).
std::vector<PillGroup> DecodePillOrder(std::wstring_view text) {
    std::vector<PillGroup> order;
    int separators = 0;
    for (WCHAR c : text) {
        // (A separator: the next number of them, up to the most.)
        if (c == L'-') {
            if (separators < kMaxPillSeparators) {
                order.push_back((PillGroup)(kPillGroups + separators++));
            }
            continue;
        }
        if (c < L'0' || c >= L'0' + kPillGroups) {
            continue;
        }
        const auto group = (PillGroup)(c - L'0');
        if (std::find(order.begin(), order.end(), group) == order.end()) {
            order.push_back(group);
        }
    }
    for (int i = 0; i < kPillGroups; i++) {
        const auto group = (PillGroup)i;
        if (std::find(order.begin(), order.end(), group) != order.end()) {
            continue;
        }
        auto at = order.begin();
        const int before = GroupBefore(group, i);
        if (auto it = std::find(order.begin(), order.end(), (PillGroup)before);
            it != order.end() && before != i - 1) {
            at = it + 1;
        } else {
            for (int j = before; j >= 0; j--) {
                it = std::find(order.begin(), order.end(), (PillGroup)j);
                if (it != order.end()) {
                    at = it + 1;
                    break;
                }
            }
        }
        order.insert(at, group);
    }
    return order;
}

void LoadPillOrder() {
    g_pillOrder =
        DecodePillOrder(GetWholeStringValue(
            L"islandOrder", kPillGroups + kMaxPillSeparators + 1));
}

void SavePillOrder() {
    StoreProfileString(L"islandOrder", EncodePillOrder(g_pillOrder).c_str());
}

// The other apps' tray icons as arranged on the island, each look its own
// like the pill's order (the main settings and the islands following them,
// a profile, another monitor's profile): the ones pinned on the pill, the
// order they were put in (the others after them, in Windows' order) and,
// for pinned ones put elsewhere on the pill than with the tray, the item
// they're beside (see TrayAnchor).
std::vector<std::wstring> g_trayPinned;
std::vector<std::wstring> g_trayOrder;
std::vector<std::pair<std::wstring, int>> g_trayAnchors;
// (Remembered for icons not there now too, up to this many.)
constexpr size_t kTrayOrderMax = 64;

