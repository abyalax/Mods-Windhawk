#pragma once
class MediaPanel : public Panel {
   public:
    ~MediaPanel() {
        m_volumeWriter.Stop();
        ClearMixerApps(m_apps);
    }

    void SetState(const MediaState& state);
    // Another style chosen while it's open: laid out again with it.
    void OnLookChanged() {
        if (!IsOpen()) {
            return;
        }
        if (m_styleLaidOut != Style()) {
            Reformat();
        }
        // (Pixel's times shown always or not: a frame, so they fade.)
        if (m_timesAlways >= 0 &&
            std::fabs(m_timesAlways -
                      (g_settings.islandMediaTimesAlways ? 1 : 0)) > 0.001) {
            RequestFrame();
        }
        // A part turned on or off while open eases in or out (the volumes
        // are read again as theirs come back).
        const int parts = PartsOn();
        if (parts != m_partsOn) {
            const bool volumeBack = (parts & 1) && !(m_partsOn & 1);
            m_partsOn = parts;
            if (volumeBack && m_dragging == Part::None && !m_press.held &&
                !m_volumeWriter.Busy()) {
                ReadVolume();
            }
            Layout();
            PrepareAssets();
            RequestFrame();
        }
    }
    // Called every second while open, for the timeline and audio sessions.
    void Refresh() {
        if (IsOpen()) {
            // Keep a dragged row's identity and interfaces until release.
            if (m_dragging == Part::None && !m_press.held &&
                !m_volumeWriter.Busy() && !m_decorating) {
                ReadVolume();
                Layout();
                PrepareAssets();
            }
            RequestFrame();
        }
    }

   protected:
    bool DeferInputDraw() const override { return true; }
    void OnDestroy() override {
        m_volumeWriter.Stop();
        m_thumbnail = nullptr;
        m_previousThumbnail = nullptr;
        m_artShade = nullptr;
        m_previousArtShade = nullptr;
        m_shadeSeed = {-1, -1, -1, 0};
        for (auto& fade : m_fades) {
            fade = nullptr;
        }
        m_waveStroke = nullptr;
        m_thumbnailSerial = (UINT)-1;
        m_appIcons.clear();
        m_texts.clear();
        for (auto& app : m_apps) {
            app.bitmap = nullptr;
        }
    }
    void Prepare(float scale) override;
    void OnOpen() override;
    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;
    bool OnMouseMove(POINT pt) override;
    bool OnMouseLeave() override;
    bool OnMouseDown(POINT pt) override;
    bool OnMouseUp(POINT pt) override;
    bool OnWheel(int delta) override;
    bool AnimateContents(double dt) override;
    void OnCaptureLost() override {
        m_dragging = Part::None;
        m_dragApp = -1;
        m_press.Release();
        RequestFrame();
    }
    void OnClose() override {
        OnCaptureLost();
    }

   private:
    enum class Part {
        None,
        Previous,
        PlayPause,
        Next,
        Timeline,
        Volume,
        // Each mixer row has its own slider and mute button.
        AppVolume,
        AppMute,
        DeviceMute,
        PlayingVolume,
        PlayingMute,
        MixerToggle,
        WindowsMixer,
        PillButtons,
        PillTitle,
        Source,
        // The cover: its app to the front.
        Cover,
        Shuffle,
        Repeat,
    };
    // With several apps with media: "Automatic" (Windows' choice) and each
    // app, to choose which one is controlled; the one under the mouse.
    std::vector<D2D1_RECT_F> m_sourceChips;
    int SourceAt(POINT pt) const { return RectIndexAt(m_sourceChips, pt); }
    int m_sourceHover = -1;
    winrt::com_ptr<IDWriteTextFormat> m_chipFormat;
    // A button pressed shrinks, and springs back when released.
    PressAnimation m_press;
    double m_playSwap = 0;
    double m_playSwapVelocity = 0;
    // The switches' knobs, sliding (-1 until first drawn).
    double m_pillKnob = -1;
    double m_pillKnobVelocity = 0;
    double m_titleKnob = -1;
    double m_titleKnobVelocity = 0;
    // The Pixel style's times shown always (islandMediaTimesAlways), fading
    // in or out as it changes (-1 until first stepped).
    double m_timesAlways = -1;
    double m_timesAlwaysVelocity = 0;
    // The timeline and the volume grow thicker under the mouse.
    double m_timelineHover = 0;
    double m_timelineHoverVelocity = 0;
    double m_volumeHover = 0;
    double m_volumeHoverVelocity = 0;

    void RequestFrame() {
        m_moved = true;
        StartPanelAnimation(Owner());
    }
    void QueueVolume(int index, bool setLevel = true);
    MediaVolumeWriter m_volumeWriter;
    std::wstring m_deviceId;
    void Layout();
    void LayoutMixer();
    float m_mixerListHeight = 0;
    void PrepareAssets();
    void PrepareTextCache();
    std::wstring SourceName(int source) const;
    ID2D1Bitmap* LoadAppBitmap(ID2D1RenderTarget* target, const std::wstring& appId);
    const std::wstring& AppName(const std::wstring& appId) const;
    std::vector<std::pair<std::wstring, std::wstring>> m_names;
    const std::wstring m_emptyName;
    struct ScrollingText {
        std::wstring text;
        IDWriteTextFormat* format = nullptr;
        float height = 0, width = 0;
        winrt::com_ptr<IDWriteTextLayout> layout;
        // Cut to `cutRoom`, ending in "..." (the title and the artist).
        winrt::com_ptr<IDWriteTextLayout> cut;
        float cutRoom = 0;
    };
    std::vector<ScrollingText> m_texts;
    // The text kept (see CacheScrolling) for that format and height, or null.
    ScrollingText* FindScrolling(const std::wstring& text,
                                 IDWriteTextFormat* format,
                                 float height);
    void CacheScrolling(const std::wstring& text, IDWriteTextFormat* format,
                        float height, float room = 0);
    Part HitTest(POINT pt) const;
    ID2D1Bitmap* Thumbnail(ID2D1RenderTarget* target);
    void DrawPlayer(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush,
                    const MediaState& state, ID2D1Bitmap* coverBitmap,
                    bool current);
    void DrawVolumeIcon(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        const D2D1_RECT_F& rect, int index, Part part);
    void DrawVolumeBar(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& rect, double level,
                       double hover, bool accent);
    int PlayingMixerApp() const;
    double AppLevelShown(int index) const;
    // The device and all non-expired sessions on its default output.
    void ReadVolume();
    void ReadDeviceVolume();
    void SetVolume(float level);
    void SetAppVolume(int index, float level);
    void SetAppMute(int index, bool muted);
    int MixerAt(POINT pt, bool icon) const;
    POINT ContentPoint(POINT pt) const {
        pt.y += (LONG)std::round(m_scroll.Offset());
        return pt;
    }
    ID2D1Bitmap* AppBitmap(const std::wstring& appId) const;
    double PositionAt(POINT pt) const;
    // The slider being dragged follows the mouse (the timeline's position is
    // only kept here; the song is moved when it's let go).
    void ApplyDrag(POINT pt);

    // The look (islandMediaStyle) and the player's parts for it, laid out
    // with the panel (see MediaPlayerLayout); the style they were laid out
    // for, where the player starts.
    int Style() const {
        return std::clamp(g_settings.islandMediaStyle, 0, kMediaStyles - 1);
    }
    // Pixel's and One UI's title and artist are bigger (Android's 16 and
    // 14 dp).
    IDWriteTextFormat* TitleFormat() const {
        const int style = Style();
        return (style == kMediaStylePixel || style == kMediaStyleOneUi) &&
                       m_bigTitleFormat
                   ? m_bigTitleFormat.get()
                   : m_titleFormat.get();
    }
    IDWriteTextFormat* ArtistFormat() const {
        const int style = Style();
        return (style == kMediaStylePixel || style == kMediaStyleOneUi) &&
                       m_bigTextFormat
                   ? m_bigTextFormat.get()
                   : m_textFormat.get();
    }
    int m_styleLaidOut = -1;
    float m_playerTop = 0;
    float m_coverRadius = 0;
    D2D1_RECT_F m_card{}, m_strip{}, m_titleRect{}, m_artistRect{},
        m_appRect{}, m_timesRect{};
    // (And the glyphs of Pixel's buttons and One UI's previous and next.)
    winrt::com_ptr<IDWriteTextFormat> m_bigTitleFormat, m_bigTextFormat,
        m_cardIconFormat;
    void DrawTimeline(ID2D1RenderTarget* target,
                      ID2D1SolidColorBrush* brush,
                      const MediaState& state,
                      bool current);
    // Pixel: its colors and the shade over the cover from the art (and
    // the ones before, while another song comes in; see PrepareShades),
    // the wavy line's height (1 while it plays, 0 paused), its path's
    // points and the stroke with round ends it's drawn with, and the play
    // button's shape (0 a circle, 1 a rounded square while it plays).
    MediaArtColors m_artColors, m_previousArtColors;
    winrt::com_ptr<ID2D1RadialGradientBrush> m_artShade, m_previousArtShade;
    D2D1_COLOR_F m_shadeSeed{-1, -1, -1, 0};
    void PrepareShades(ID2D1RenderTarget* target);
    winrt::com_ptr<ID2D1StrokeStyle> m_waveStroke;
    std::vector<D2D1_POINT_2F> m_wavePoints;
    double m_waveAmp = 0, m_waveAmpVelocity = 0;
    double m_playShape = 0, m_playShapeVelocity = 0;
    // Black fading out: the two ends of a text that scrolls, and the
    // compact style's shades.
    winrt::com_ptr<ID2D1LinearGradientBrush> m_fades[3];
    MediaState m_state;
    winrt::com_ptr<IWICImagingFactory> m_wic;
    winrt::com_ptr<ID2D1Bitmap> m_thumbnail;
    UINT m_thumbnailSerial = (UINT)-1;
    D2D1_COLOR_F m_coverColor{0, 0, 0, 0};
    // The whole panel's tint follows the cover without a cut.
    double m_tintShown[4]{}, m_tintVelocity[4]{};
    bool m_tintReady = false;
    MediaState m_previousMedia;
    winrt::com_ptr<ID2D1Bitmap> m_previousThumbnail;
    double m_mediaBlend = 1, m_mediaBlendVelocity = 0;
    std::vector<KeptAppIcon> m_appIcons;
    SmoothScroll m_scroll;
    D2D1_RECT_F m_viewport{}, m_windowsMixer{};
    float m_playerBottom = 0;
    D2D1_RECT_F m_mixerToggle{}, m_mixerList{};
    bool m_mixerExpanded = false;
    double m_mixerReveal = 0, m_mixerRevealVelocity = 0;
    // The volume with the mixer, and the pill's two switches, can be left
    // out (islandMediaPanelVolume, islandMediaPanelPillSwitches): how much of
    // each shows (1 all of it, 0 gone), easing as the option changes; where
    // the volume part starts; and what each one shows (see LayoutMixer).
    double m_volumeShow = 1, m_volumeShowVelocity = 0;
    double m_switchesShow = 1, m_switchesShowVelocity = 0;
    float m_volumeTop = 0;
    D2D1_RECT_F m_volumeClip{}, m_switchesClip{};
    // Which of them are on (bit 1 the volume, bit 2 the switches).
    int PartsOn() const {
        return (g_settings.islandMediaPanelVolume ? 1 : 0) |
               (g_settings.islandMediaPanelPillSwitches ? 2 : 0);
    }
    int m_partsOn = 3;
    // Left out, a part isn't touched (nor does the wheel change the volume).
    bool VolumeLive() const {
        return g_settings.islandMediaPanelVolume && m_volumeShow > 0.99;
    }
    bool SwitchesLive() const {
        return g_settings.islandMediaPanelPillSwitches &&
               m_switchesShow > 0.99;
    }
    void DrawVolumePart(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush);
    void DrawPillSwitches(ID2D1RenderTarget* target,
                          ID2D1SolidColorBrush* brush);
    bool m_decorating = false;
    D2D1_RECT_F m_playingVolume{}, m_playingVolumeIcon{};
    // The app whose volume is under the player: the one playing, or the one
    // dragged until it's let go.
    int PlayingVolumeApp() const {
        return m_dragging == Part::PlayingVolume ? m_dragApp : m_playingApp;
    }
    // Where the mouse is on its slider (0 to 1; none laid out: 0).
    float PlayingVolumeAt(POINT pt) const {
        const float width = m_playingVolume.right - m_playingVolume.left;
        return width > 0
                   ? std::clamp((pt.x - m_playingVolume.left) / width, 0.0f, 1.0f)
                   : 0.0f;
    }
    int m_playingApp = -1;
    // What's playing's app found by its window's program (an app with an ID
    // of its own, see PlayingMixerApp), and when it was looked for.
    mutable std::wstring m_ownIdApp, m_ownIdProgram;
    mutable double m_ownIdAt = -100;
    double m_playingHover = 0, m_playingHoverVelocity = 0;
    double m_deviceMute = -1, m_deviceMuteVelocity = 0;
    double m_deviceLevel = -1, m_deviceLevelVelocity = 0;
    struct MixerMotion {
        DWORD processId = 0;
        std::wstring path;
        bool system = false;
        double mute = 0, muteVelocity = 0;
        double level = 1, levelVelocity = 0;
    };
    std::vector<MixerMotion> m_mixerMotion;
    std::vector<MixerApp> m_apps;
    std::vector<D2D1_RECT_F> m_appIconsRect, m_appSliders;
    int m_hoverApp = -1, m_dragApp = -1;
    int m_pressedApp = -1;
    std::wstring m_pressedSource;
    winrt::com_ptr<IDWriteTextFormat> m_titleFormat;
    winrt::com_ptr<IDWriteTextFormat> m_textFormat;
    winrt::com_ptr<IDWriteTextFormat> m_timeFormat;
    winrt::com_ptr<IDWriteTextFormat> m_timeRightFormat;
    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_bigIconFormat;
    D2D1_RECT_F m_cover{}, m_timeline{}, m_previous{}, m_playPause{}, m_next{},
        m_volume{}, m_volumeIcon{},
        m_pillButtons{}, m_pillTitle{};
    // Shuffle and repeat (when the app has them): where they are; what was
    // pressed (-1 nothing, else the state asked for), since when and what
    // the app last said, so it shows at once and holds until the app agrees
    // (kMediaAskSeconds); and the name under the mouse, since when it came
    // onto a button.
    D2D1_RECT_F m_shuffle{}, m_repeat{};
    int m_askedShuffle = -1, m_askedRepeat = -1;
    double m_askedShuffleAt = 0, m_askedRepeatAt = 0;
    bool m_reportedShuffle = false;
    int m_reportedRepeat = 0;
    double m_tipSince = 0;
    // Shuffle's tip and repeat's (see DrawButtonTip).
    std::array<std::wstring, 2> m_tipTexts;
    std::array<winrt::com_ptr<IDWriteTextLayout>, 2> m_tipLayouts;
    winrt::com_ptr<IDWriteTextFormat> m_badgeFormat;
    void ChangeShuffle();
    void ChangeRepeat();
    void SettleAsked();
    bool OnTimer(UINT_PTR id) override;
    void DrawButtonTip(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& button,
                       int which,
                       PCWSTR text,
                       float shown);
    Part m_hover = Part::None;
    // Dragging the timeline (to a position) or the volume.
    Part m_dragging = Part::None;
    double m_dragPosition = 0;
    float m_level = 0;
    bool m_muted = false;
    double m_appVolumeHover = 0;
    double m_appVolumeHoverVelocity = 0;
    // A text too long scrolls under the mouse (from the mouse coming onto
    // it); the title and the artist also while the song plays (`playing`,
    // from m_scrollStart: another song, the panel opened or the song
    // playing again), and otherwise end in "..." (m_scrolling while one
    // scrolls).
    double m_scrollStart = 0;
    bool m_scrolling = false;
    void DrawScrolling(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const std::wstring& text,
                       IDWriteTextFormat* format,
                       const D2D1_RECT_F& rect,
                       bool playing = false);
};

// The Windows banner and the hook that follows it (see BannerWinEventProc).
extern HWND g_windowsBanner;
void CALLBACK BannerWinEventProc(HWINEVENTHOOK,
                                 DWORD,
                                 HWND,
                                 LONG,
                                 LONG,
                                 DWORD,
                                 DWORD);
bool IsShellExperienceHost(DWORD processId);

////////////////////////////////////////////////////////////////////////////////
// The power button's menu, like the macOS Apple menu: sleep, hibernate (when
// Windows allows it), restart, shut down, lock and sign out, each one an
// option, and "Update and restart" and "Update and shut down" beside
// restart and shut down while Windows has updates waiting (see
// UpdatesWaiting). Restarting, shutting down and signing out ask first (a
// confirmation opens under the row, see PowerAsks); Windows then closes the
// apps as it always does, so an app with unsaved work can still stop it.

enum class PowerAction {
    Sleep,
    Hibernate,
    Restart,
    ShutDown,
    Lock,
    SignOut,
    // Restart and Shut down installing the updates waiting first (their
    // options show them too).
    UpdateRestart,
    UpdateShutDown,
    Count
};

// Whether an action installs Windows' updates first.
bool InstallsUpdates(PowerAction action) {
    return action == PowerAction::UpdateRestart ||
           action == PowerAction::UpdateShutDown;
}

#ifndef EWX_HYBRID_SHUTDOWN
#define EWX_HYBRID_SHUTDOWN 0x00400000
#endif

// Whether an action is on in the power button's menu (each its own option).
bool PowerActionOn(PowerAction action) {
    switch (action) {
        case PowerAction::Sleep:
            return g_settings.islandPowerSleep;
        case PowerAction::Hibernate:
            return g_settings.islandPowerHibernate;
        case PowerAction::Restart:
        case PowerAction::UpdateRestart:
            return g_settings.islandPowerRestart;
        case PowerAction::ShutDown:
        case PowerAction::UpdateShutDown:
            return g_settings.islandPowerShutDown;
        case PowerAction::Lock:
            return g_settings.islandPowerLock;
        case PowerAction::SignOut:
            return g_settings.islandPowerSignOut;
        default:
            return false;
    }
}

// Whether it asks first, under its row (see islandPowerConfirm).
bool PowerAsks(PowerAction action) {
    return g_settings.islandPowerConfirm &&
           (action == PowerAction::Restart ||
            action == PowerAction::ShutDown ||
            action == PowerAction::SignOut || InstallsUpdates(action));
}

// Lets this process shut Windows down or put it to sleep: a privilege every
// user has, off until a program asks for it.
bool EnableShutdownPrivilege() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(),
                          TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        return false;
    }
    TOKEN_PRIVILEGES privileges{1};
    bool enabled = LookupPrivilegeValue(nullptr, SE_SHUTDOWN_NAME,
                                        &privileges.Privileges[0].Luid);
    if (enabled) {
        privileges.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        enabled = AdjustTokenPrivileges(token, FALSE, &privileges, 0, nullptr,
                                        nullptr) &&
                  GetLastError() == ERROR_SUCCESS;
    }
    CloseHandle(token);
    return enabled;
}

// "Fast startup" (read only): with it on, the Start menu's "Shut down" saves
// the system's session to start faster, and so does this one.
bool IsFastStartupOn() {
    DWORD value = 0;
    DWORD size = sizeof(value);
    RegGetValue(HKEY_LOCAL_MACHINE,
                L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Power",
                L"HiberbootEnabled", RRF_RT_REG_DWORD, nullptr, &value, &size);
    return value != 0;
}

// Whether Windows has updates waiting for a restart to be installed (what
// the Start menu's "Update and shut down" is for): Windows Update's and the
// servicing stack's keys, there until the restart that finishes them. Read
// as the menu opens (two local keys, nothing waits).
bool UpdatesWaiting() {
    constexpr PCWSTR kKeys[] = {
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\WindowsUpdate\\"
        L"Auto Update\\RebootRequired",
        L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\"
        L"Component Based Servicing\\RebootPending"};
    for (PCWSTR path : kKeys) {
        HKEY key = nullptr;
        if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0,
                         KEY_READ | KEY_WOW64_64KEY, &key) == ERROR_SUCCESS) {
            RegCloseKey(key);
            return true;
        }
    }
    return false;
}

// Whether Windows can hibernate (hibernation turned on and supported): the
// menu shows Hibernate only then.
bool IsHibernateAllowed() {
    using IsHibernateAllowed_t = BOOLEAN(WINAPI*)();
    HMODULE powrprof = Powrprof();
    auto allowed = powrprof ? (IsHibernateAllowed_t)GetProcAddress(
                                  powrprof, "IsPwrHibernateAllowed")
                            : nullptr;
    return allowed && allowed() != FALSE;
}

// Whether the PC has a classic sleep state (S1, S2 or S3). PCs with Modern
// Standby (S0 low power idle) have none: SetSuspendState(FALSE) hibernates
// there when hibernation is on, while Start > Sleep only turns the screen
// off and lets them go to sleep. True when it can't be read (as before).
bool HasClassicSleep() {
    using GetPwrCapabilities_t = BOOLEAN(WINAPI*)(PSYSTEM_POWER_CAPABILITIES);
    HMODULE powrprof = Powrprof();
    auto capabilities = powrprof ? (GetPwrCapabilities_t)GetProcAddress(
                                       powrprof, "GetPwrCapabilities")
                                 : nullptr;
    SYSTEM_POWER_CAPABILITIES caps = {};
    if (!capabilities || !capabilities(&caps)) {
        return true;
    }
    return caps.SystemS1 || caps.SystemS2 || caps.SystemS3;
}

// The one action on, if there's only one (-1 otherwise): a click on the
// button runs it, unless it asks first.
int OnlyPowerAction() {
    int only = -1;
    const bool updates = UpdatesWaiting();
    for (int i = 0; i < (int)PowerAction::Count; i++) {
        const auto action = (PowerAction)i;
        if (!PowerActionOn(action) ||
            (action == PowerAction::Hibernate && !IsHibernateAllowed()) ||
            (InstallsUpdates(action) && !updates)) {
            continue;
        }
        if (only >= 0) {
            return -1;
        }
        only = i;
    }
    return only;
}

