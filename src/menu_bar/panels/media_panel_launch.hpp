#pragma once
void MediaPanel::SetState(const MediaState& state) {
    const bool otherApp = state.appId != m_state.appId;
    const bool sourcesChanged = state.sources.size() != m_state.sources.size() ||
        !std::equal(state.sources.begin(), state.sources.end(),
                    m_state.sources.begin(), m_state.sources.end(),
                    [](const MediaSource& a, const MediaSource& b) {
                        return a.appId == b.appId && a.title == b.title;
                    });
    const bool durationChanged = (state.duration > 0) != (m_state.duration > 0);
    const bool changed = otherApp || state.title != m_state.title ||
                         state.artist != m_state.artist ||
                         state.thumbnailSerial != m_state.thumbnailSerial ||
                         state.present != m_state.present;
    if (m_state.present && state.present &&
        m_state.playing != state.playing) {
        m_playSwap = 1;
        m_playSwapVelocity = 0;
        if (state.playing) {
            // (A long title scrolls again from its start.)
            m_scrollStart = NowSeconds();
        }
        RequestFrame();
    }
    if (changed) {
        m_scrollStart = NowSeconds();
        if (IsOpen() && AnimationLevel() == 0) {
            m_previousMedia = m_state;
            m_previousThumbnail = m_thumbnail;
            m_previousArtShade = m_artShade;
            m_previousArtColors = m_artColors;
            m_mediaBlend = 0;
            m_mediaBlendVelocity = 0;
            RequestFrame();
        }
    }
    // Shuffle and repeat pressed show as asked until the app says the same.
    m_reportedShuffle = state.shuffle;
    m_reportedRepeat = state.repeat;
    m_state = state;
    if (otherApp || !state.present) {
        m_askedShuffle = m_askedRepeat = -1;
    }
    if (m_askedShuffle >= 0) {
        if (!state.canShuffle || state.shuffle == (m_askedShuffle == 1)) {
            m_askedShuffle = -1;
        } else {
            m_state.shuffle = m_askedShuffle == 1;
        }
    }
    if (m_askedRepeat >= 0) {
        if (!state.canRepeat || state.repeat == m_askedRepeat) {
            m_askedRepeat = -1;
        } else {
            m_state.repeat = m_askedRepeat;
        }
    }
    if (IsOpen()) {
        if (otherApp && m_dragging == Part::None && !m_press.held &&
            !m_volumeWriter.Busy()) {
            ReadVolume();
        } else if (otherApp) {
            m_playingApp = PlayingMixerApp();
        }
        if (changed || sourcesChanged || durationChanged) {
            Layout();
            PrepareAssets();
        }
        RequestFrame();
    }
}

void MediaPanel::Prepare(float scale) {
    if (!m_wic) {
        CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                         IID_PPV_ARGS(m_wic.put()));
    }
    if (FormatsStale(scale)) {
        m_appIcons.clear();
        m_texts.clear();
        for (auto& app : m_apps) {
            app.bitmap = nullptr;
        }
        m_titleFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_SEMI_BOLD,
                       14 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_bigTitleFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_SEMI_BOLD,
                       16 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_bigTextFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       14 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_textFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       12.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_timeFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_timeRightFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       11 * scale, DWRITE_TEXT_ALIGNMENT_TRAILING);
        m_iconFormat = MakeFormat(IconFont(),
                                  DWRITE_FONT_WEIGHT_NORMAL, 18 * scale);
        m_bigIconFormat = MakeFormat(IconFont(),
                                     DWRITE_FONT_WEIGHT_NORMAL, 26 * scale);
        m_cardIconFormat = MakeFormat(IconFont(),
                                      DWRITE_FONT_WEIGHT_NORMAL, 22 * scale);
        m_chipFormat = MakeFormat(L"Segoe UI Variable Text",
                                  DWRITE_FONT_WEIGHT_NORMAL, 11.5f * scale);
        // (Repeat one's "1", and the buttons' name laid out again.)
        m_badgeFormat = MakeFormat(L"Segoe UI Variable Text",
                                   DWRITE_FONT_WEIGHT_BOLD, 8.5f * scale);
        m_tipLayouts = {};
    }
    Layout();
    PrepareAssets();
}

void MediaPanel::OnOpen() {
    m_hover = Part::None;
    m_dragging = Part::None;
    m_press = {};
    m_scrollStart = NowSeconds();
    m_pillKnob = -1;
    m_titleKnob = -1;
    m_timesAlways = -1;
    m_timelineHover = m_volumeHover = m_appVolumeHover = 0;
    m_scroll.Reset();
    m_mixerExpanded = false;
    m_mixerReveal = m_mixerRevealVelocity = 0;
    // (The parts left out are gone from the start.)
    m_partsOn = PartsOn();
    m_volumeShow = (m_partsOn & 1) ? 1 : 0;
    m_switchesShow = (m_partsOn & 2) ? 1 : 0;
    m_volumeShowVelocity = m_switchesShowVelocity = 0;
    m_mediaBlend = 1;
    m_mediaBlendVelocity = 0;
    m_previousMedia = {};
    m_previousThumbnail = nullptr;
    m_tintReady = false;
    m_previousArtShade = nullptr;
    m_playShape = m_state.playing ? 1 : 0;
    m_playShapeVelocity = 0;
    m_askedShuffle = m_askedRepeat = -1;
    m_tipSince = 0;
    m_deviceMute = m_deviceLevel = -1;
    m_playingHover = m_playingHoverVelocity = 0;
    m_hoverApp = m_dragApp = -1;
    if (!m_volumeWriter.Busy()) {
        ReadVolume();
    }
    // (Laid out before by Prepare, with the apps' volumes of the last time.)
    Layout();
    PrepareAssets();
}

bool MediaPanel::AnimateContents(double dt) {
    bool moving = m_press.Animate(NowSeconds());
    moving |= m_scroll.Animate(dt);
    const double revealBefore = m_mixerReveal;
    const double volumeBefore = m_volumeShow;
    const double switchesBefore = m_switchesShow;
    moving |= SpringTowards(m_mixerReveal, m_mixerRevealVelocity,
                            m_mixerExpanded ? 1 : 0, 0.36, dt);
    // The volume part and the switches ease out or in with their options.
    moving |= SpringTowards(m_volumeShow, m_volumeShowVelocity,
                            g_settings.islandMediaPanelVolume ? 1 : 0, 0.36,
                            dt);
    moving |= SpringTowards(m_switchesShow, m_switchesShowVelocity,
                            g_settings.islandMediaPanelPillSwitches ? 1 : 0,
                            0.36, dt);
    if (m_mixerReveal != revealBefore || m_volumeShow != volumeBefore ||
        m_switchesShow != switchesBefore) {
        LayoutMixer();
    }
    moving |= SpringDecoration(m_mediaBlend, m_mediaBlendVelocity, 1, 0.42, dt);
    if (m_mediaBlend == 1 &&
        (m_previousMedia.present || m_previousThumbnail)) {
        m_previousThumbnail = nullptr;
        m_previousArtShade = nullptr;
        m_previousMedia = {};
    }
    if (m_tintReady) {
        const double wanted[] = {m_coverColor.r, m_coverColor.g,
                                  m_coverColor.b, m_coverColor.a};
        for (int n = 0; n < 4; n++) {
            moving |= SpringDecoration(m_tintShown[n], m_tintVelocity[n],
                                        wanted[n], 0.55, dt);
        }
    }
    if (m_deviceMute < 0) {
        m_deviceMute = m_muted ? 1 : 0;
    }
    if (m_deviceLevel < 0) {
        m_deviceLevel = m_muted ? 0 : m_level;
    }
    moving |= SpringDecoration(m_deviceMute, m_deviceMuteVelocity,
                                m_muted ? 1 : 0, 0.28, dt);
    moving |= SpringDecoration(m_deviceLevel, m_deviceLevelVelocity,
                                m_muted ? 0 : m_level, 0.25, dt);
    for (size_t n = 0; n < m_apps.size() && n < m_mixerMotion.size(); n++) {
        auto& motion = m_mixerMotion[n];
        moving |= SpringDecoration(motion.mute, motion.muteVelocity,
                                    m_apps[n].muted ? 1 : 0, 0.28, dt);
        moving |= SpringDecoration(motion.level, motion.levelVelocity,
                                    m_apps[n].muted ? 0 : m_apps[n].volume, 0.25, dt);
    }
    const bool playingHover = m_hover == Part::PlayingVolume ||
                              m_dragging == Part::PlayingVolume;
    moving |= SpringTowards(m_playingHover, m_playingHoverVelocity,
                             playingHover ? 1 : 0, 0.25, dt);
    if (SpringDecoration(m_playSwap, m_playSwapVelocity, 0, 0.4, dt,
                      kBounceDamping)) {
        moving = true;
    }
    const double knob = g_mediaButtonsInPill ? 1 : 0;
    if (m_pillKnob < 0) {
        m_pillKnob = knob;
    }
    if (SpringTowards(m_pillKnob, m_pillKnobVelocity, knob, 0.3, dt,
                      kBounceDamping)) {
        moving = true;
    }
    const double titleKnob = g_mediaTitleInPill ? 1 : 0;
    if (m_titleKnob < 0) {
        m_titleKnob = titleKnob;
    }
    if (SpringTowards(m_titleKnob, m_titleKnobVelocity, titleKnob, 0.3, dt,
                      kBounceDamping)) {
        moving = true;
    }
    const double timesAlways = g_settings.islandMediaTimesAlways ? 1 : 0;
    if (m_timesAlways < 0) {
        m_timesAlways = timesAlways;
    }
    if (SpringTowards(m_timesAlways, m_timesAlwaysVelocity, timesAlways, 0.25,
                      dt)) {
        moving = true;
    }
    const bool timeline =
        m_hover == Part::Timeline || m_dragging == Part::Timeline;
    if (SpringTowards(m_timelineHover, m_timelineHoverVelocity,
                      timeline ? 1 : 0, 0.25, dt)) {
        moving = true;
    }
    const bool volume = m_hover == Part::Volume || m_dragging == Part::Volume;
    if (SpringTowards(m_volumeHover, m_volumeHoverVelocity, volume ? 1 : 0,
                      0.25, dt)) {
        moving = true;
    }
    const bool appVolume =
        m_hover == Part::AppVolume || m_dragging == Part::AppVolume;
    if (SpringTowards(m_appVolumeHover, m_appVolumeHoverVelocity,
                      appVolume ? 1 : 0, 0.25, dt)) {
        moving = true;
    }
    // Pixel's wavy line grows when the song plays and straightens when it
    // pauses (like Android's, in 0.8 and 0.55 s), and moves while it
    // plays (with animations on); like a text scrolling it never stops
    // (see m_idleMotion), but only while this panel is open. Its play
    // button turns from a circle into a rounded square (0.25 s).
    const bool wave = Style() == kMediaStylePixel && m_state.present &&
                      m_state.playing && m_state.duration > 0;
    moving |= SpringDecoration(m_waveAmp, m_waveAmpVelocity, wave ? 1 : 0,
                               wave ? 0.8 : 0.55, dt);
    moving |= SpringDecoration(m_playShape, m_playShapeVelocity,
                               m_state.playing ? 1 : 0, 0.25, dt);
    const bool waving = wave && AnimationLevel() == 0;
    m_decorating = moving;
    m_idleMotion = (m_scrolling || waving) && !moving;
    return moving || m_scrolling || waving;
}

// Whether a process is the app whose media it is: the app's ID is its
// program's name (with or without ".exe") or path, or, for a Store app, its
// package family and app ("Family_publisher!App"), whose programs run from
// the package's folder.
bool ProcessIsMediaApp(DWORD processId, const std::wstring& appId) {
    if (!processId || appId.empty()) {
        return false;
    }
    std::wstring lowerPath = ProcessImagePath(processId);
    if (lowerPath.empty()) {
        return false;
    }
    std::wstring id = appId;
    for (auto* text : {&lowerPath, &id}) {
        std::transform(text->begin(), text->end(), text->begin(), towlower);
    }
    if (const size_t bang = id.find(L'!'); bang != std::wstring::npos) {
        const std::wstring family = id.substr(0, bang);
        const size_t underscore = family.find(L'_');
        return underscore != std::wstring::npos &&
               lowerPath.find(L"\\windowsapps\\" +
                              family.substr(0, underscore) + L"_") !=
                   std::wstring::npos;
    }
    const size_t slash = lowerPath.find_last_of(L'\\');
    const std::wstring file =
        slash == std::wstring::npos ? lowerPath : lowerPath.substr(slash + 1);
    return file == id || file == id + L".exe" || lowerPath == id;
}

BOOL CALLBACK FindMediaWindowProc(HWND hWnd, LPARAM lParam) {
    auto* search = (AppWindowSearch*)lParam;
    if (!IsWindowVisible(hWnd) || GetWindow(hWnd, GW_OWNER) ||
        (GetWindowLongPtr(hWnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) ||
        !GetWindowTextLength(hWnd)) {
        return TRUE;
    }
    DWORD processId = 0;
    GetWindowThreadProcessId(hWnd, &processId);
    if (WindowMatchesApp(hWnd, *search->appId) ||
        ProcessIsMediaApp(processId, *search->appId)) {
        search->found = hWnd;
        return FALSE;
    }
    return TRUE;
}

// A window of what's playing's app on the screen, or null.
HWND FindMediaWindow(const std::wstring& appId) {
    AppWindowSearch search{&appId, nullptr};
    EnumWindows(FindMediaWindowProc, (LPARAM)&search);
    return search.found;
}

// A Store app started by its ID (started again while it runs, it shows its
// window).
void LaunchMediaApp(const std::wstring& appId) {
    if (appId.find(L'!') != std::wstring::npos) {
        const std::wstring target = L"shell:AppsFolder\\" + appId;
        ShellExecute(nullptr, L"open", target.c_str(), nullptr, nullptr,
                     SW_SHOWNORMAL);
    }
}

// What's playing's app brought to the front (its cover clicked): its
// window, the app hidden in the tray (its icon clicked: true, for the
// island to see whether it came, see Island::WatchMediaAppOpen), or a Store
// app started by its ID.
bool OpenMediaApp(const std::wstring& appId) {
    if (appId.empty()) {
        return false;
    }
    if (HWND window = FindMediaWindow(appId)) {
        ActivateApp(window);
        return false;
    }
    if (OpenFromTrayIcon(appId)) {
        return true;
    }
    LaunchMediaApp(appId);
    return false;
}

