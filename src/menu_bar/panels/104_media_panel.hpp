#pragma once
MediaPanel::ScrollingText* MediaPanel::FindScrolling(
    const std::wstring& text,
    IDWriteTextFormat* format,
    float height) {
    for (ScrollingText& item : m_texts) {
        if (item.text == text && item.format == format &&
            std::fabs(item.height - height) < 0.01f) {
            return &item;
        }
    }
    return nullptr;
}

// A text too long for its place scrolls to its end and back while the
// mouse is over it (see MarqueeShift; otherwise its start shows); one that
// fits, or without animations, is drawn as it is.
void MediaPanel::DrawScrolling(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const std::wstring& text,
                               IDWriteTextFormat* format,
                               const D2D1_RECT_F& rect,
                               bool playing) {
    if (text.empty() || !format) {
        return;
    }
    const float width = rect.right - rect.left;
    const float height = rect.bottom - rect.top;
    const ScrollingText* cached = FindScrolling(text, format, height);
    if (!cached || !cached->layout) {
        return;
    }
    auto* layout = cached->layout.get();
    const bool animated = AnimationLevel() == 0;
    const bool fits = cached->width <= width;
    const bool here = !fits && animated && ScrollsHere(target, rect);
    if (!PlayerTextScrolls(cached->width, width, playing, here, animated)) {
        // Whole, or cut with "..." where its room is known (see
        // CacheScrolling).
        const bool cut = !fits && cached->cut &&
                         std::fabs(cached->cutRoom - width) < 0.5f;
        target->PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_ALIASED);
        target->DrawTextLayout({rect.left, rect.top},
                               cut ? cached->cut.get() : layout, brush,
                               D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
        target->PopAxisAlignedClip();
        return;
    }
    m_scrolling = true;
    // (While the song plays, from when it started or the panel opened;
    // only under the mouse, from when the mouse came onto it.)
    const double since =
        playing ? m_scrollStart : std::max(m_scrollStart, m_scrollSince);
    const float distance = cached->width - width;
    const float shift = (float)MarqueeShift(NowSeconds() - since, distance,
                                            m_scale);
    // Its ends fade where it's cut: the start once it has moved, the end
    // until it gets there.
    const float fade = std::min(std::round(16 * m_scale), width / 4);
    const bool edges[2] = {shift > 0.5f, shift < distance - 0.5f};
    int pushed = 0;
    for (int i = 0; i < 2; i++) {
        ID2D1LinearGradientBrush* mask = m_fades[i].get();
        if (!edges[i] || !mask) {
            continue;
        }
        const float end = i == 0 ? rect.left : rect.right;
        mask->SetStartPoint({i == 0 ? end + fade : end - fade, rect.top});
        mask->SetEndPoint({end, rect.top});
        target->PushLayer(
            D2D1::LayerParameters(rect, nullptr,
                                  D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                  D2D1::IdentityMatrix(), 1, mask),
            nullptr);
        pushed++;
    }
    target->PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_ALIASED);
    target->DrawTextLayout({rect.left - shift, rect.top}, layout, brush,
                           D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
    target->PopAxisAlignedClip();
    for (; pushed > 0; pushed--) {
        target->PopLayer();
    }
}

void MediaPanel::ReadDeviceVolume() {
    m_level = 0;
    m_muted = false;
    if (auto volume = g_island ? g_island->GetVolume(nullptr) : nullptr) {
        BOOL muted = FALSE;
        volume->GetMasterVolumeLevelScalar(&m_level);
        volume->GetMute(&muted);
        m_muted = muted;
    }
}

// An app that gives Windows an ID of its own on its process (like Eclipse,
// or Telegram's "Telegram.TelegramDesktop"), which ProcessIsMediaApp can't
// tell: the program of a window whose ID, as the taskbar works it out (the
// resolver), is the app's, among the mixer's programs (`programs`; an
// Electron app plays from a child process of the same program).
struct AppIdProgramSearch {
    const std::wstring* appId;
    const std::vector<std::wstring>* programs;
    IAppResolver8* resolver;
    std::wstring found;
};

BOOL CALLBACK FindAppIdProgramProc(HWND hWnd, LPARAM lParam) {
    auto* search = reinterpret_cast<AppIdProgramSearch*>(lParam);
    if (!IsWindowVisible(hWnd) || GetWindow(hWnd, GW_OWNER)) {
        return TRUE;
    }
    DWORD processId = 0;
    GetWindowThreadProcessId(hWnd, &processId);
    const std::wstring program = ProcessImagePath(processId);
    if (program.empty() ||
        std::none_of(search->programs->begin(), search->programs->end(),
                     [&](const std::wstring& path) {
                         return _wcsicmp(path.c_str(), program.c_str()) == 0;
                     })) {
        return TRUE;
    }
    if (_wcsicmp(ResolvedAppId(search->resolver, hWnd).c_str(),
                 search->appId->c_str()) == 0) {
        search->found = program;
        return FALSE;
    }
    return TRUE;
}

// How often an app with an ID of its own is looked for by its window (see
// PlayingMixerApp), with none found.
constexpr double kOwnIdLookSeconds = 5;

int MediaPanel::PlayingMixerApp() const {
    // (Of the entries that are its app, the one playing.)
    int found = -1;
    for (size_t n = 0; n < m_apps.size(); n++) {
        if (!m_apps[n].system &&
            ProcessIsMediaApp(m_apps[n].processId, m_state.appId)) {
            if (m_apps[n].active) {
                return (int)n;
            }
            if (found < 0) {
                found = (int)n;
            }
        }
    }
    if (found >= 0 || m_state.appId.empty()) {
        return found;
    }
    // (An app with an ID of its own: by its window's program, see
    // FindAppIdProgramProc.)
    const double now = NowSeconds();
    if (m_ownIdApp != m_state.appId || now - m_ownIdAt > kOwnIdLookSeconds) {
        m_ownIdApp = m_state.appId;
        m_ownIdAt = now;
        m_ownIdProgram.clear();
        std::vector<std::wstring> programs;
        for (const auto& app : m_apps) {
            if (!app.system && !app.path.empty()) {
                programs.push_back(app.path);
            }
        }
        winrt::com_ptr<IAppResolver8> resolver;
        if (!programs.empty() &&
            SUCCEEDED(CoCreateInstance(kCLSID_AppResolver, nullptr,
                                       CLSCTX_INPROC_SERVER, kIID_AppResolver8,
                                       resolver.put_void()))) {
            AppIdProgramSearch search{&m_state.appId, &programs,
                                      resolver.get(), {}};
            EnumWindows(FindAppIdProgramProc,
                        reinterpret_cast<LPARAM>(&search));
            m_ownIdProgram = std::move(search.found);
        }
    }
    if (m_ownIdProgram.empty()) {
        return -1;
    }
    for (size_t n = 0; n < m_apps.size(); n++) {
        if (!m_apps[n].system &&
            _wcsicmp(m_apps[n].path.c_str(), m_ownIdProgram.c_str()) == 0) {
            if (m_apps[n].active) {
                return (int)n;
            }
            if (found < 0) {
                found = (int)n;
            }
        }
    }
    return found;
}

double MediaPanel::AppLevelShown(int index) const {
    if (index < 0 || index >= (int)m_apps.size()) {
        return 0;
    }
    return index < (int)m_mixerMotion.size() ? m_mixerMotion[index].level
        : m_apps[index].muted ? 0 : m_apps[index].volume;
}

void MediaPanel::ReadVolume() {
    // Left out of the panel (islandMediaPanelVolume): nothing to read, and
    // no audio session kept.
    if (!g_settings.islandMediaPanelVolume && m_volumeShow <= 0.001) {
        ClearMixerApps(m_apps);
        m_mixerMotion.clear();
        m_playingApp = -1;
        return;
    }
    ReadDeviceVolume();
    ReadMixerApps(m_apps, std::numeric_limits<size_t>::max(), &m_deviceId);
    auto previous = std::move(m_mixerMotion);
    m_mixerMotion.clear();
    for (const auto& app : m_apps) {
        const auto old = std::find_if(previous.begin(), previous.end(),
            [&](const MixerMotion& motion) {
                return SameMixerApp(app, motion.system, motion.path,
                                     motion.processId);
            });
        if (old != previous.end()) {
            m_mixerMotion.push_back(*old);
        } else {
            m_mixerMotion.push_back(
                {app.processId, app.path, app.system,
                 app.muted ? 1.0 : 0.0, 0,
                 app.muted ? 0.0 : (double)app.volume, 0});
        }
    }
    m_playingApp = PlayingMixerApp();
    // External changes are animated too; idle panels still stop drawing.
    bool changed = m_deviceMute >= 0 &&
        (std::fabs(m_deviceMute - (m_muted ? 1 : 0)) > 0.001 ||
         std::fabs(m_deviceLevel - (m_muted ? 0 : m_level)) > 0.001);
    for (size_t n = 0; n < m_apps.size(); n++) {
        changed = changed ||
            std::fabs(m_mixerMotion[n].mute - (m_apps[n].muted ? 1 : 0)) > 0.001 ||
            std::fabs(m_mixerMotion[n].level -
                       (m_apps[n].muted ? 0 : m_apps[n].volume)) > 0.001;
    }
    if (changed) {
        RequestFrame();
    }
}

// Queue the current desired state; the worker resolves its own interfaces.
// A failed worker start retains the previous synchronous behavior.
void MediaPanel::QueueVolume(int index, bool setLevel) {
    MediaVolumeWriter::Write write;
    write.deviceId = m_deviceId;
    write.device = index < 0;
    write.level = write.device ? m_level : m_apps[index].volume;
    write.muted = write.device ? m_muted : m_apps[index].muted;
    write.setLevel = setLevel;
    if (!write.device) {
        if (m_apps[index].sessionIds.size() == m_apps[index].volumes.size()) {
            write.sessionIds = m_apps[index].sessionIds;
        }
    }
    if (!m_volumeWriter.Submit(std::move(write))) {
        if (index < 0) {
            if (auto volume = g_island ? g_island->GetVolume(nullptr) : nullptr) {
                if (setLevel) {
                    volume->SetMasterVolumeLevelScalar(m_level, &kMediaVolumeContext);
                }
                volume->SetMute(m_muted, &kMediaVolumeContext);
            }
        } else {
            for (const auto& volume : m_apps[index].volumes) {
                if (setLevel) {
                    volume->SetMasterVolume(m_apps[index].volume, &kMediaVolumeContext);
                }
                volume->SetMute(m_apps[index].muted, &kMediaVolumeContext);
            }
        }
    }
}

void MediaPanel::SetAppVolume(int index, float level) {
    if (index < 0 || index >= (int)m_apps.size()) {
        return;
    }
    auto& app = m_apps[index];
    app.volume = std::clamp(level, 0.0f, 1.0f);
    app.muted = app.volume <= 0.001f;
    if ((m_dragging == Part::PlayingVolume || m_dragging == Part::AppVolume) &&
        index == m_dragApp && index < (int)m_mixerMotion.size()) {
        m_mixerMotion[index].level = app.muted ? 0 : app.volume;
        m_mixerMotion[index].levelVelocity = 0;
    }
    QueueVolume(index);
    RequestFrame();
}

void MediaPanel::SetAppMute(int index, bool muted) {
    if (index < 0 || index >= (int)m_apps.size()) {
        return;
    }
    m_apps[index].muted = muted;
    QueueVolume(index, false);
    RequestFrame();
}

void MediaPanel::SetVolume(float level) {
    m_level = std::clamp(level, 0.0f, 1.0f);
    m_muted = m_level <= 0.001f;
    if (m_dragging == Part::Volume) {
        m_deviceLevel = m_muted ? 0 : m_level;
        m_deviceLevelVelocity = 0;
    }
    QueueVolume(-1);
    RequestFrame();
}

void MediaPanel::Layout() {
    const float s = m_scale;
    const float available = m_monitorRect.right > m_monitorRect.left
        ? (float)(m_monitorRect.right - m_monitorRect.left) - std::round(32 * s)
        : kMediaWidth * s;
    const float width = std::round(std::min(kMediaWidth * s,
                                            std::max(1.0f, available)));
    const float padding = std::round(16 * s);
    float y = padding;
    // All sources, wrapped rather than squeezed into a single row.
    m_sourceChips.clear();
    if (m_state.sources.size() > 1) {
        const size_t count = m_state.sources.size() + 1;
        const size_t columns = std::min<size_t>(
            count, std::clamp((int)((width - padding * 2) / (110 * s)), 1, 3));
        const float gap = std::round(6 * s);
        const float chipWidth =
            std::floor((width - padding * 2 - gap * (columns - 1)) / columns);
        const float chip = std::round(30 * s);
        for (size_t i = 0; i < count; i++) {
            const float left = padding + (chipWidth + gap) * (i % columns);
            const float top = y + (chip + gap) * (i / columns);
            m_sourceChips.push_back({left, top, left + chipWidth, top + chip});
        }
        y = m_sourceChips.back().bottom + std::round(14 * s);
    }
    // The player (cover, texts, timeline, buttons) laid out for the style.
    const int style = Style();
    if (style != m_styleLaidOut) {
        // Another style: Pixel's shade is made (or let go) again, and the
        // texts are shaped again.
        m_styleLaidOut = style;
        m_artShade = nullptr;
        m_texts.clear();
    }
    const MediaPlayerRects player = MediaPlayerLayout(
        style, s, width, y, m_state.duration > 0);
    m_playerTop = y;
    m_card = player.card;
    m_strip = player.strip;
    m_cover = player.cover;
    m_titleRect = player.title;
    m_artistRect = player.artist;
    m_appRect = player.app;
    m_timeline = player.timeline;
    m_timesRect = player.times;
    m_previous = player.previous;
    m_playPause = player.playPause;
    m_next = player.next;
    m_shuffle = player.shuffle;
    m_repeat = player.repeat;
    m_coverRadius = player.coverRadius;
    y = player.bottom;
    m_playerBottom = y;
    m_volumeTop = y;
    m_playingVolume = m_playingVolumeIcon = {};
    // (While its slider is dragged, the app dragged: the app playing may
    // change meanwhile, see PlayingVolumeApp.)
    if (const int app = PlayingVolumeApp();
        app >= 0 && app < (int)m_apps.size()) {
        const float icon = std::round(28 * s);
        m_playingVolumeIcon = {padding, y, padding + icon, y + icon};
        m_playingVolume = {m_playingVolumeIcon.right + std::round(10 * s),
            y + icon / 2 - std::round(3 * s),
            width - padding - std::round(40 * s),
            y + icon / 2 + std::round(3 * s)};
        y += icon + std::round(12 * s);
    }
    // The device volume below the player, above the mixer.
    const float volumeHeight = std::round(28 * s);
    m_volumeIcon = {padding, y, padding + volumeHeight, y + volumeHeight};
    m_volume = {m_volumeIcon.right + std::round(10 * s),
                y + volumeHeight / 2 - std::round(3 * s),
                width - padding - std::round(40 * s),
                y + volumeHeight / 2 + std::round(3 * s)};
    y += volumeHeight;
    m_windowsMixer = {padding, y, width - padding, y + std::round(30 * s)};
    y = m_windowsMixer.bottom + std::round(12 * s);
    m_mixerToggle = {padding, y, width - padding, y + std::round(34 * s)};
    y = m_mixerToggle.bottom + std::round(4 * s);
    const float listTop = y;
    m_appIconsRect.clear();
    m_appSliders.clear();
    for (size_t i = 0; i < m_apps.size(); i++) {
        const float icon = std::round(36 * s);
        m_appIconsRect.push_back({padding, y, padding + icon, y + icon});
        m_appSliders.push_back(
            {padding + icon + std::round(12 * s), y + std::round(27 * s),
             width - padding - std::round(40 * s), y + std::round(33 * s)});
        y += std::round(52 * s);
    }
    if (m_apps.empty()) {
        y += std::round(28 * s);
    }
    m_mixerListHeight = y - listTop;
    m_mixerList = {padding, listTop, width - padding, listTop};
    LayoutMixer();
}

void MediaPanel::LayoutMixer() {
    const float s = m_scale;
    const float width = m_mixerToggle.right + std::round(16 * s);
    const float padding = std::round(16 * s);
    const float listTop = m_mixerList.top;
    const float listHeight = m_mixerListHeight;
    float y;
    const float reveal = (float)std::clamp(m_mixerReveal, 0.0, 1.0);
    y = listTop + std::round(listHeight * reveal);
    m_mixerList = {padding, listTop, width - padding, y};
    // The volume part and the switches, as far as each is shown (they keep
    // their places, what shows is clipped: see Draw), then the margin.
    const MediaPanelTail tail = MediaPanelTailLayout(
        m_volumeTop, y, (float)std::clamp(m_volumeShow, 0.0, 1.0),
        (float)std::clamp(m_switchesShow, 0.0, 1.0), s);
    m_volumeClip = {0, m_volumeTop, width, tail.volumeBottom};
    m_switchesClip = {0, tail.volumeBottom, width, tail.switchesBottom};
    // A compact footer, without separate cards around the two switches.
    const float row = std::round(30 * s);
    m_pillButtons = {padding, tail.switchesTop, width - padding,
                     tail.switchesTop + row};
    m_pillTitle = {padding, m_pillButtons.bottom, width - padding,
                   m_pillButtons.bottom + row};
    y = tail.bottom;
    float limit = MaxHeight();
    if (m_workRect.bottom > m_workRect.top) {
        const float room = m_direction == Direction::Down
            ? (float)(m_workRect.bottom - m_anchor.y)
            : m_direction == Direction::Up
                ? (float)(m_anchor.y - m_workRect.top)
                : (float)(m_workRect.bottom - m_workRect.top);
        limit = std::min(limit, std::max(1.0f, room - std::round(24 * s)));
    }
    const float height = std::min(y, limit);
    m_size = {(LONG)width, (LONG)std::ceil(height)};
    m_viewport = {0, 0, width, height};
    m_scroll.SetSizes(height, y);
    m_scroll.offset = std::clamp(m_scroll.offset, 0.0, (double)m_scroll.Max());
}

int MediaPanel::MixerAt(POINT pt, bool icon) const {
    if (!m_mixerExpanded || !VolumeLive() ||
        !PointInRect(pt, m_mixerList)) {
        return -1;
    }
    const auto& rects = icon ? m_appIconsRect : m_appSliders;
    for (size_t i = 0; i < rects.size(); i++) {
        auto rect = rects[i];
        if (!icon) {
            rect.top -= std::round(8 * m_scale);
            rect.bottom += std::round(8 * m_scale);
        }
        if (PointInRect(pt, rect)) {
            return (int)i;
        }
    }
    return -1;
}

MediaPanel::Part MediaPanel::HitTest(POINT pt) const {
    auto around = [&](const D2D1_RECT_F& r) {
        const float grow = std::round(8 * m_scale);
        return PointInRect(pt, {r.left - 2, r.top - grow, r.right + 2,
                                r.bottom + grow});
    };
    if (SourceAt(pt) >= 0) {
        return Part::Source;
    }
    if (PointInRect(pt, m_previous)) {
        return Part::Previous;
    }
    if (PointInRect(pt, m_playPause)) {
        return Part::PlayPause;
    }
    if (PointInRect(pt, m_next)) {
        return Part::Next;
    }
    if (MediaShowsShuffle(m_state) && PointInRect(pt, m_shuffle)) {
        return Part::Shuffle;
    }
    if (MediaShowsRepeat(m_state) && PointInRect(pt, m_repeat)) {
        return Part::Repeat;
    }
    if (m_state.canSeek && m_timeline.right > m_timeline.left &&
        around(m_timeline)) {
        return Part::Timeline;
    }
    if (m_state.present && PointInRect(pt, m_cover)) {
        return Part::Cover;
    }
    // (A part left out has no place to touch.)
    const bool volume = VolumeLive();
    const bool switches = SwitchesLive();
    if (volume && PointInRect(pt, m_mixerToggle)) {
        return Part::MixerToggle;
    }
    if (volume && m_playingApp >= 0) {
        if (PointInRect(pt, m_playingVolumeIcon)) {
            return Part::PlayingMute;
        }
        if (around(m_playingVolume)) {
            return Part::PlayingVolume;
        }
    }
    if (switches && PointInRect(pt, m_pillButtons)) {
        return Part::PillButtons;
    }
    if (switches && PointInRect(pt, m_pillTitle)) {
        return Part::PillTitle;
    }
    if (volume && around(m_volume)) {
        return Part::Volume;
    }
    if (volume && PointInRect(pt, m_volumeIcon)) {
        return Part::DeviceMute;
    }
    if (volume && PointInRect(pt, m_windowsMixer)) {
        return Part::WindowsMixer;
    }
    if (MixerAt(pt, true) >= 0) {
        return Part::AppMute;
    }
    if (MixerAt(pt, false) >= 0) {
        return Part::AppVolume;
    }
    return Part::None;
}

double MediaPanel::PositionAt(POINT pt) const {
    const float width = m_timeline.right - m_timeline.left;
    return width > 0 ? std::clamp((pt.x - m_timeline.left) / width, 0.0f,
                                  1.0f) *
                           m_state.duration
                     : 0;
}

// A picture's average color (WIC's Fant scaling to one pixel), or none
// (alpha 0).
D2D1_COLOR_F AverageColor(IWICImagingFactory* wic, IWICBitmapSource* source) {
    winrt::com_ptr<IWICBitmapScaler> scaler;
    BYTE pixel[4]{};
    if (!wic || !source || FAILED(wic->CreateBitmapScaler(scaler.put())) ||
        FAILED(scaler->Initialize(source, 1, 1,
                                  WICBitmapInterpolationModeFant)) ||
        FAILED(scaler->CopyPixels(nullptr, 4, 4, pixel)) || !pixel[3]) {
        return {0, 0, 0, 0};
    }
    const float alpha = pixel[3] / 255.0f;
    return {pixel[2] / (255.0f * alpha), pixel[1] / (255.0f * alpha),
            pixel[0] / (255.0f * alpha), 1};
}

// Pixel's colors and shade over the cover from this song's cover (or the
// highlight without one), made again when that color changes; and the
// black fading out that softens the ends of a text that scrolls and makes
// the compact style's shades (once).
void MediaPanel::PrepareShades(ID2D1RenderTarget* target) {
    if (!m_fades[0]) {
        const D2D1_GRADIENT_STOP stops[] = {{0, {0, 0, 0, 1}},
                                            {1, {0, 0, 0, 0}}};
        for (auto& fade : m_fades) {
            fade = LinearGradient(target, stops, ARRAYSIZE(stops));
        }
    }
    const D2D1_COLOR_F seed = m_coverColor.a > 0 ? m_coverColor : Accent(1);
    const bool pixel = Style() == kMediaStylePixel;
    if (seed.r == m_shadeSeed.r && seed.g == m_shadeSeed.g &&
        seed.b == m_shadeSeed.b && (m_artShade || !pixel)) {
        return;
    }
    m_shadeSeed = seed;
    m_artColors = MediaArtColorsFrom(seed);
    m_artShade = nullptr;
    if (!pixel) {
        return;
    }
    const D2D1_COLOR_F middle = m_artColors.shadeMiddle;
    const D2D1_COLOR_F edge = m_artColors.shadeEdge;
    const D2D1_GRADIENT_STOP stops[] = {
        {0, {middle.r, middle.g, middle.b, 0.25f}},
        {1, {edge.r, edge.g, edge.b, 1}}};
    winrt::com_ptr<ID2D1GradientStopCollection> collection;
    if (SUCCEEDED(target->CreateGradientStopCollection(
            stops, ARRAYSIZE(stops), collection.put()))) {
        target->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1),
            collection.get(), m_artShade.put());
    }
}

// The cover, decoded once per song.
ID2D1Bitmap* MediaPanel::Thumbnail(ID2D1RenderTarget* target) {
    if (m_thumbnailSerial == m_state.thumbnailSerial) {
        return m_thumbnail.get();
    }
    m_thumbnailSerial = m_state.thumbnailSerial;
    RequestFrame();
    m_thumbnail = nullptr;
    m_coverColor = {0, 0, 0, 0};
    if (m_state.thumbnail.empty() || !m_wic) {
        return nullptr;
    }
    winrt::com_ptr<IStream> stream;
    stream.attach(SHCreateMemStream(m_state.thumbnail.data(),
                                    (UINT)m_state.thumbnail.size()));
    winrt::com_ptr<IWICBitmapDecoder> decoder;
    winrt::com_ptr<IWICBitmapFrameDecode> frame;
    winrt::com_ptr<IWICFormatConverter> converter;
    if (stream &&
        SUCCEEDED(m_wic->CreateDecoderFromStream(
            stream.get(), nullptr, WICDecodeMetadataCacheOnLoad,
            decoder.put())) &&
        SUCCEEDED(decoder->GetFrame(0, frame.put())) &&
        SUCCEEDED(m_wic->CreateFormatConverter(converter.put())) &&
        SUCCEEDED(converter->Initialize(
            frame.get(), GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone, nullptr, 0,
            WICBitmapPaletteTypeMedianCut))) {
        target->CreateBitmapFromWicBitmap(converter.get(), nullptr,
                                          m_thumbnail.put());
        m_coverColor = AverageColor(m_wic.get(), converter.get());
    }
    return m_thumbnail.get();
}

ID2D1Bitmap* MediaPanel::LoadAppBitmap(ID2D1RenderTarget* target,
                                  const std::wstring& appId) {
    if (appId.empty()) {
        return nullptr;
    }
    // (VLC's icon is its cover too: big enough for it.)
    const int iconSize = appId == L"vlc.exe" ? 64 : 24;
    return KeptAppIconFor(m_appIcons, target, m_wic.get(), m_hwnd, appId,
                          (int)std::round(iconSize * m_scale), NowSeconds());
}

// Names, shell icons, cover decoding and text shaping are prepared outside
// Draw/AnimateContents. Drawing a frame only reads these bounded caches.
const std::wstring& MediaPanel::AppName(const std::wstring& appId) const {
    for (const auto& name : m_names) {
        if (name.first == appId) {
            return name.second;
        }
    }
    return m_emptyName;
}

ID2D1Bitmap* MediaPanel::AppBitmap(const std::wstring& appId) const {
    return KeptIconOf(m_appIcons, appId);
}

void MediaPanel::CacheScrolling(const std::wstring& text,
                                IDWriteTextFormat* format, float height,
                                float room) {
    if (text.empty() || !format || !m_dwrite || height <= 0) {
        return;
    }
    ScrollingText* item = FindScrolling(text, format, height);
    if (!item) {
        ScrollingText added;
        added.text = text;
        added.format = format;
        added.height = height;
        DWRITE_TEXT_METRICS metrics{};
        if (FAILED(m_dwrite->CreateTextLayout(
                text.c_str(), (UINT32)text.size(), format, 10000, height,
                added.layout.put())) ||
            FAILED(added.layout->GetMetrics(&metrics))) {
            return;
        }
        added.width = metrics.widthIncludingTrailingWhitespace;
        added.layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        m_texts.push_back(std::move(added));
        item = &m_texts.back();
    }
    // Too long for `room` (the title, the artist): also cut to it, ending
    // in "..." (the formats' own trimming), for when it doesn't scroll.
    if (room > 0 && item->width > room &&
        (!item->cut || std::fabs(item->cutRoom - room) >= 0.5f)) {
        item->cut = nullptr;
        if (SUCCEEDED(m_dwrite->CreateTextLayout(
                text.c_str(), (UINT32)text.size(), format, room, height,
                item->cut.put()))) {
            item->cut->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            item->cutRoom = room;
        } else {
            item->cut = nullptr;
        }
    }
}

void MediaPanel::PrepareAssets() {
    auto* target = m_canvas.target.get();
    if (!target || !m_wic || !m_textFormat) {
        return;
    }
    std::vector<std::wstring> ids{m_state.appId, m_previousMedia.appId};
    for (const auto& source : m_state.sources) {
        ids.push_back(source.appId);
    }
    const auto unused = [&](const std::wstring& id) {
        return std::find(ids.begin(), ids.end(), id) == ids.end();
    };
    std::erase_if(m_names, [&](const auto& item) { return unused(item.first); });
    std::erase_if(m_appIcons, [&](const auto& item) { return unused(item.appId); });
    for (const auto& id : ids) {
        if (id.empty()) {
            continue;
        }
        if (std::none_of(m_names.begin(), m_names.end(),
                [&](const auto& item) { return item.first == id; })) {
            m_names.emplace_back(id, AppDisplayName(id));
        }
        LoadAppBitmap(target, id);
    }
    Thumbnail(target);
    PrepareShades(target);
    if (Style() == kMediaStylePixel && !m_waveStroke) {
        winrt::com_ptr<ID2D1Factory> factory;
        target->GetFactory(factory.put());
        if (factory) {
            factory->CreateStrokeStyle(
                D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND,
                                            D2D1_CAP_STYLE_ROUND,
                                            D2D1_CAP_STYLE_ROUND,
                                            D2D1_LINE_JOIN_ROUND),
                nullptr, 0, m_waveStroke.put());
        }
    }
    for (auto& app : m_apps) {
        MixerAppBitmap(target, m_wic.get(), app);
    }
    PrepareTextCache();
}

std::wstring MediaPanel::SourceName(int source) const {
    if (source < 0) {
        return Tr(L"Automatic", L"Automático");
    }
    if (source >= (int)m_state.sources.size()) {
        return {};
    }
    const auto& entry = m_state.sources[source];
    const auto& name = AppName(entry.appId);
    // Two of the same app (two Chrome tabs playing): each by its title.
    const bool twice =
        !entry.title.empty() &&
        std::count_if(m_state.sources.begin(), m_state.sources.end(),
                      [&](const MediaSource& other) {
                          return other.appId == entry.appId;
                      }) > 1;
    return (name.empty() || twice) ? entry.title : name;
}

// Includes every DrawScrolling caller; no text shaping in a drawing frame.
void MediaPanel::PrepareTextCache() {
    const std::wstring title = m_state.present ? m_state.title
        : std::wstring(Tr(L"Nothing playing", L"Nada tocando"));
    std::vector<std::wstring> texts{title, m_state.artist, AppName(m_state.appId)};
    if (!m_sourceChips.empty()) {
        for (int source = -1; source < (int)m_state.sources.size(); source++) {
            texts.push_back(SourceName(source));
        }
    }
    for (const auto& app : m_apps) {
        texts.push_back(app.name);
    }
    std::erase_if(m_texts, [&](const auto& item) {
        return std::find(texts.begin(), texts.end(), item.text) == texts.end();
    });
    CacheScrolling(title, TitleFormat(),
                   m_titleRect.bottom - m_titleRect.top,
                   m_titleRect.right - m_titleRect.left);
    CacheScrolling(m_state.artist, ArtistFormat(),
                   m_artistRect.bottom - m_artistRect.top,
                   m_artistRect.right - m_artistRect.left);
    CacheScrolling(AppName(m_state.appId), m_timeFormat.get(),
                   m_appRect.bottom - m_appRect.top);
    if (!m_sourceChips.empty()) {
        const float chipLine = std::round(30 * m_scale);
        for (int source = -1; source < (int)m_state.sources.size(); source++) {
            CacheScrolling(SourceName(source), m_chipFormat.get(), chipLine);
        }
    }
    const float appLine = std::round(27 * m_scale) - m_scale;
    for (const auto& app : m_apps) {
        CacheScrolling(app.name, m_textFormat.get(), appLine);
    }
}

void MediaPanel::DrawVolumeBar(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush,
                                const D2D1_RECT_F& rect, double level,
                                double hover, bool accent) {
    auto bar = rect;
    const float middle = (bar.top + bar.bottom) / 2;
    const float half = (2 + (float)std::clamp(hover, 0.0, 1.0)) * m_scale;
    bar.top = middle - half;
    bar.bottom = middle + half;
    brush->SetColor(Fg(0.18f));
    target->FillRoundedRectangle({bar, half, half}, brush);
    bar.right = bar.left + (bar.right - bar.left) *
                            (float)std::clamp(level, 0.0, 1.0);
    brush->SetColor(accent ? Accent(1) : Fg(0.9f));
    target->FillRoundedRectangle({bar, half, half}, brush);
}

void MediaPanel::DrawVolumeIcon(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush,
                                 const D2D1_RECT_F& rect, int index, Part part) {
    if (index >= (int)m_apps.size()) {
        return;
    }
    const bool device = index < 0;
    const double muted = device
        ? (m_deviceMute < 0 ? (m_muted ? 1 : 0) : m_deviceMute)
        : index < (int)m_mixerMotion.size() ? m_mixerMotion[index].mute
                                           : m_apps[index].muted ? 1 : 0;
    const float mute = (float)std::clamp(muted, 0.0, 1.0);
    const bool pressed = m_press.target == (int)part &&
        (device || index == m_pressedApp);
    const float press = pressed
        ? (float)std::clamp(m_press.Amount(NowSeconds()), -0.3, 1.0) : 0;
    const float scale = 1 - 0.16f * press;
    const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                               (rect.top + rect.bottom) / 2};
    D2D1_MATRIX_3X2_F base;
    target->GetTransform(&base);
    target->SetTransform(
        D2D1::Matrix3x2F::Scale(scale, scale, center) *
        *D2D1::Matrix3x2F::ReinterpretBaseType(&base));
    const float lit = Hover(HoverKey(6204 + (int)part, index + 1),
        m_hover == part && (device || m_hoverApp == index));
    brush->SetColor(Fg(0.1f * lit));
    GlassFill(target, {rect, 7 * m_scale, 7 * m_scale}, brush);
    if (device) {
        brush->SetColor(Fg(0.75f * (1 - mute)));
        DrawGlyph(target, &kGlyphSpeaker, 1, m_iconFormat.get(), rect, brush);
        brush->SetColor(Fg(0.75f * mute));
        DrawGlyph(target, &kGlyphMute, 1, m_iconFormat.get(), rect, brush);
    } else {
        if (auto bitmap = m_apps[index].bitmap.get()) {
            const float inset = std::round(4 * m_scale);
            DrawBitmapSmooth(target, bitmap,
                {rect.left + inset, rect.top + inset,
                 rect.right - inset, rect.bottom - inset}, 1 - 0.62f * mute);
        } else {
            const WCHAR glyph = m_apps[index].system ? kGlyphSpeakers : kGlyphMusic;
            brush->SetColor(Fg(0.85f - 0.47f * mute));
            DrawGlyph(target, &glyph, 1, m_iconFormat.get(), rect, brush);
        }
        if (mute > 0.001f) {
            const float size = std::round(18 * m_scale);
            const float badgeScale = 0.55f + 0.45f * mute;
            const D2D1_POINT_2F badge{rect.right - size / 3,
                                      rect.bottom - size / 3};
            D2D1_MATRIX_3X2_F iconBase;
            target->GetTransform(&iconBase);
            target->SetTransform(
                D2D1::Matrix3x2F::Scale(badgeScale, badgeScale, badge) *
                *D2D1::Matrix3x2F::ReinterpretBaseType(&iconBase));
            brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f, mute));
            DrawGlyph(target, &kGlyphMute, 1, m_iconFormat.get(),
         {badge.x - size / 2, badge.y - size / 2,
          badge.x + size / 2, badge.y + size / 2}, brush);
            target->SetTransform(iconBase);
        }
    }
    target->SetTransform(base);
}

// The timeline: a bar (Windows 11's with a slider's knob), or, with Pixel,
// Android's wavy line where the song has played and the rest straight and
// dim, with its handle; the times under it (Pixel's only while it's dragged
// or under the mouse, like Android's, unless always shown: MediaTimesShown).
void MediaPanel::DrawTimeline(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              const MediaState& state,
                              bool current) {
    if (state.duration <= 0 || m_timeline.right <= m_timeline.left) {
        return;
    }
    const float s = m_scale;
    const int style = Style();
    const double position = current && m_dragging == Part::Timeline
                                ? m_dragPosition
                                : state.Now();
    const float done = (float)std::clamp(
        position / std::max(state.duration, 0.001), 0.0, 1.0);
    const float hover = (float)std::clamp(m_timelineHover, 0.0, 1.0);
    const float left = m_timeline.left;
    const float right = m_timeline.right;
    const float middle = (m_timeline.top + m_timeline.bottom) / 2;
    const float reach = left + (right - left) * done;
    const MediaArtColors& colors =
        current ? m_artColors : m_previousArtColors;
    if (style == kMediaStylePixel) {
        const D2D1_COLOR_F ink = colors.text;
        const float stroke = kSquiggleStroke * s;
        const float wavelength = kSquiggleWavelength * s;
        const float height =
            kSquiggleAmplitude * s * (float)std::clamp(m_waveAmp, 0.0, 1.0);
        const float phase =
            AnimationLevel() == 0
                ? (float)std::fmod(NowSeconds() * kSquiggleSpeed * s,
                                   (double)wavelength)
                : 0.0f;
        // The wave as one smooth path of curves (straight when paused).
        winrt::com_ptr<ID2D1PathGeometry> wave;
        if (height > 0.01f) {
            SquigglePoints(right - left, done, phase, height, wavelength,
                           m_wavePoints);
            winrt::com_ptr<ID2D1Factory> factory;
            target->GetFactory(factory.put());
            winrt::com_ptr<ID2D1GeometrySink> sink;
            const auto at = [&](size_t i) -> D2D1_POINT_2F {
                return {left + m_wavePoints[i].x, middle + m_wavePoints[i].y};
            };
            if (m_wavePoints.size() >= 4 && factory &&
                SUCCEEDED(factory->CreatePathGeometry(wave.put())) &&
                SUCCEEDED(wave->Open(sink.put()))) {
                sink->BeginFigure(at(0), D2D1_FIGURE_BEGIN_HOLLOW);
                for (size_t i = 1; i + 2 < m_wavePoints.size(); i += 3) {
                    const D2D1_BEZIER_SEGMENT curve{at(i), at(i + 1),
                                                    at(i + 2)};
                    sink->AddBezier(&curve);
                }
                sink->EndFigure(D2D1_FIGURE_END_OPEN);
                if (FAILED(sink->Close())) {
                    wave = nullptr;
                }
            } else {
                wave = nullptr;
            }
        }
        // Played: the line in the texts' color; after it, the same line
        // dim (Android's 77 of 255).
        const float reachY = kSquiggleAmplitude * s + stroke;
        auto line = [&](float from, float to, float alpha) {
            if (to - from < 0.01f) {
                return;
            }
            brush->SetColor({ink.r, ink.g, ink.b, alpha});
            if (wave) {
                target->PushAxisAlignedClip(
                    {from, middle - reachY, to, middle + reachY},
                    D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                target->DrawGeometry(wave.get(), brush, stroke,
                                     m_waveStroke.get());
                target->PopAxisAlignedClip();
            } else {
                target->DrawLine({from, middle}, {to, middle}, brush, stroke,
                                 m_waveStroke.get());
            }
        };
        line(reach, right, 77 / 255.0f);
        line(left, reach, 1);
        if (wave && reach > left) {
            // A round end where the wave starts (it's cut there).
            const float start =
                height * std::cos(2 * kPi * -m_wavePoints[0].x / wavelength);
            brush->SetColor(ink);
            target->FillEllipse({{left, middle + start}, stroke / 2,
                                 stroke / 2},
                                brush);
        }
        // The handle: a small upright pill (4 by 16 dp), only when the app
        // lets it jump.
        if (state.canSeek) {
            brush->SetColor(ink);
            const float half = 2 * s;
            target->FillRoundedRectangle(
                {{reach - half, middle - 8 * s, reach + half, middle + 8 * s},
                 half,
                 half},
                brush);
        }
    } else {
        // Over the compact style's cover the line is white; Windows 11's
        // fills in the accent and has a slider's knob.
        const bool onCover = style == kMediaStyleCompact;
        D2D1_RECT_F bar = m_timeline;
        const float half =
            2 * s + (bar.bottom - bar.top - 4 * s) / 2 * hover;
        bar.top = middle - half;
        bar.bottom = middle + half;
        brush->SetColor(onCover ? D2D1_COLOR_F{1, 1, 1, 0.3f} : Fg(0.18f));
        target->FillRoundedRectangle({bar, half, half}, brush);
        brush->SetColor(onCover ? D2D1_COLOR_F{1, 1, 1, 0.95f}
                        : style == kMediaStyleWindows ? Accent(1)
                                                      : Fg(0.9f));
        target->FillRoundedRectangle(
            {{bar.left, bar.top, reach, bar.bottom}, half, half}, brush);
        if (style == kMediaStyleWindows && state.canSeek) {
            // A disc with a thin edge (white, or dark grey on the dark
            // theme) and the accent in its middle, bigger under the mouse.
            const float knob = 10 * s;
            const float grey =
                0.27f + 0.73f * std::clamp(g_theme.light, 0.0f, 1.0f);
            brush->SetColor({grey, grey, grey, 1});
            target->FillEllipse({{reach, middle}, knob, knob}, brush);
            brush->SetColor(Fg(0.1f));
            target->DrawEllipse({{reach, middle}, knob - 0.5f, knob - 0.5f},
                                brush, 1);
            const float dot = (6 + 1.5f * hover) * s;
            brush->SetColor(Accent(1));
            target->FillEllipse({{reach, middle}, dot, dot}, brush);
        }
    }
    // (Shown always: faded in or out as the option changes, see
    // m_timesAlways; as the option says before its first step.)
    const float always =
        m_timesAlways < 0 ? (g_settings.islandMediaTimesAlways ? 1.0f : 0.0f)
                          : (float)std::clamp(m_timesAlways, 0.0, 1.0);
    const float timesShown = MediaTimesShown(style, hover, always);
    if (m_timesRect.right > m_timesRect.left && timesShown > 0.01f) {
        const std::wstring elapsed = FormatMediaTime(position);
        const std::wstring remaining =
            MediaRightTime(position, state.duration);
        if (style == kMediaStylePixel) {
            const D2D1_COLOR_F dim = colors.textDim;
            brush->SetColor({dim.r, dim.g, dim.b, timesShown});
        } else {
            brush->SetColor(Fg(0.5f));
        }
        target->DrawText(elapsed.c_str(), (UINT32)elapsed.size(),
                         m_timeFormat.get(), m_timesRect, brush);
        target->DrawText(remaining.c_str(), (UINT32)remaining.size(),
                         m_timeRightFormat.get(), m_timesRect, brush);
    }
}

void MediaPanel::DrawPlayer(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush,
                            const MediaState& state,
                            ID2D1Bitmap* coverBitmap,
                            bool current) {
    const float s = m_scale;
    const int style = Style();
    // The compact style's texts and buttons are over the cover (and its
    // shades): always white. Pixel's are on its card: always light, in the
    // art's colors.
    const bool compact = style == kMediaStyleCompact;
    const bool pixel = style == kMediaStylePixel;
    const MediaArtColors& colors =
        current ? m_artColors : m_previousArtColors;
    auto ink = [&](float alpha) -> D2D1_COLOR_F {
        if (compact) {
            return {1, 1, 1, alpha};
        }
        if (pixel) {
            return {colors.text.r, colors.text.g, colors.text.b, alpha};
        }
        return Fg(alpha);
    };
    // The title and the artist scroll while the song plays when they're
    // too long (see DrawScrolling).
    auto scrollText = [&](const std::wstring& text, IDWriteTextFormat* format,
                          const D2D1_RECT_F& rect, bool playerText) {
        if (current) {
            DrawScrolling(target, brush, text, format, rect,
                          playerText && state.playing);
        } else {
            DrawGlyph(target, text.c_str(), (UINT32)text.size(), format, rect,
                      brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
    };
    // The compact style shows the song while the mouse is on the cover (and
    // always with nothing playing).
    const bool overCover =
        current && (m_hover == Part::Cover || m_hover == Part::Previous ||
                    m_hover == Part::PlayPause || m_hover == Part::Next ||
                    m_hover == Part::Shuffle ||
                    m_hover == Part::Repeat ||
                    m_hover == Part::Timeline);
    const float words = !compact || !state.present ? 1.0f
                        : current ? Hover(HoverKey(6290, 0), overCover)
                                  : 0.0f;
    // The cover (or a note), rounded; Pixel's fills its card with Android's
    // shade over it; the compact style's shades over it.
    const float radius = m_coverRadius;
    const bool clipped = coverBitmap || compact || pixel;
    if (clipped) {
        winrt::com_ptr<ID2D1Factory> factory;
        target->GetFactory(factory.put());
        winrt::com_ptr<ID2D1RoundedRectangleGeometry> clip;
        factory->CreateRoundedRectangleGeometry({m_cover, radius, radius},
                                                clip.put());
        target->PushLayer(
            D2D1::LayerParameters(D2D1::InfiniteRect(), clip.get()),
            nullptr);
    }
    if (coverBitmap) {
        // Filled, keeping its proportions (Pixel's card is wider than
        // high: its middle part).
        const D2D1_SIZE_F size = coverBitmap->GetSize();
        const float coverWidth = m_cover.right - m_cover.left;
        const float coverHeight = m_cover.bottom - m_cover.top;
        const float fill =
            std::max(coverWidth / std::max(size.width, 1.0f),
                     coverHeight / std::max(size.height, 1.0f));
        const float w = size.width * fill;
        const float h = size.height * fill;
        const float cx = (m_cover.left + m_cover.right) / 2;
        const float cy = (m_cover.top + m_cover.bottom) / 2;
        DrawBitmapSmooth(target, coverBitmap,
                         {cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2});
        if (pixel) {
            // Android's shade: its colors a quarter strong in the middle,
            // whole from the card's height away (the sides).
            ID2D1RadialGradientBrush* shade =
                current ? m_artShade.get() : m_previousArtShade.get();
            if (shade) {
                const float reachOut = coverHeight;
                shade->SetCenter({cx, cy});
                shade->SetRadiusX(reachOut);
                shade->SetRadiusY(reachOut);
                target->FillRectangle(m_cover, shade);
            } else {
                const D2D1_COLOR_F edge = colors.shadeEdge;
                brush->SetColor({edge.r, edge.g, edge.b, 0.6f});
                target->FillRectangle(m_cover, brush);
            }
        }
    } else if (pixel) {
        // No cover: the card in its color, like Android's.
        brush->SetColor(colors.surface);
        target->FillRectangle(m_cover, brush);
    } else {
        brush->SetColor(Fg(0.1f));
        GlassFill(target, {m_cover, radius, radius}, brush);
        // (VLC 3 tells no cover: its icon instead of the note.)
        if (ID2D1Bitmap* appIcon =
                state.fromTitle ? AppBitmap(state.appId) : nullptr) {
            const float side = std::round(
                std::min(m_cover.right - m_cover.left,
                         m_cover.bottom - m_cover.top) * 0.6f);
            const float cx = (m_cover.left + m_cover.right) / 2;
            const float cy = (m_cover.top + m_cover.bottom) / 2;
            DrawBitmapSmooth(target, appIcon,
                             {cx - side / 2, cy - side / 2, cx + side / 2,
                              cy + side / 2});
        } else {
            brush->SetColor(Fg(0.6f));
            DrawGlyph(target, &kGlyphMusic, 1, m_bigIconFormat.get(),
                      m_cover, brush);
        }
    }
    if (compact && m_fades[2]) {
        // A soft shade rising from the cover's foot behind the buttons,
        // and one down from its top behind the song (under the mouse).
        ID2D1LinearGradientBrush* shade = m_fades[2].get();
        const float stripTop =
            m_strip.top - (m_strip.bottom - m_strip.top) * 0.6f;
        shade->SetStartPoint({m_cover.left, m_cover.bottom});
        shade->SetEndPoint({m_cover.left, stripTop});
        shade->SetOpacity(0.6f);
        target->FillRectangle(
            {m_cover.left, stripTop, m_cover.right, m_cover.bottom}, shade);
        if (words > 0.01f) {
            const float shadeBottom = m_artistRect.bottom + std::round(24 * s);
            shade->SetStartPoint({m_cover.left, m_cover.top});
            shade->SetEndPoint({m_cover.left, shadeBottom});
            shade->SetOpacity(0.55f * words);
            target->FillRectangle(
                {m_cover.left, m_cover.top, m_cover.right, shadeBottom},
                shade);
        }
        shade->SetOpacity(1);
    } else if (compact) {
        brush->SetColor({0, 0, 0, 0.42f});
        target->FillRectangle(m_strip, brush);
        if (words > 0.01f) {
            brush->SetColor({0, 0, 0, 0.45f * words});
            target->FillRectangle(
                {m_cover.left, m_cover.top, m_cover.right,
                 m_artistRect.bottom + std::round(10 * s)},
                brush);
        }
    }
    if (clipped) {
        target->PopLayer();
    }
    // A click on it brings the app to the front: lit under the mouse (not
    // Pixel's whole card, nor under the compact style's buttons).
    if (const float lit = current && !compact && !pixel
                              ? Hover(m_cover, m_hover == Part::Cover)
                              : 0;
        lit > 0.01f && state.present) {
        brush->SetColor(Fg(0.14f * lit));
        GlassFill(target, {m_cover, radius, radius}, brush);
    }

    // The song, the artist, the app.
    if (words > 0.004f) {
        const std::wstring title =
            state.present
                ? state.title
                : std::wstring(Tr(L"Nothing playing", L"Nada tocando"));
        brush->SetColor(ink(0.95f * words));
        scrollText(title, TitleFormat(), m_titleRect, true);
        brush->SetColor(ink((compact || pixel ? 0.8f : 0.65f) * words));
        scrollText(state.artist, ArtistFormat(), m_artistRect, true);
        if (m_appRect.bottom > m_appRect.top && pixel) {
            // Android shows only the app's icon.
            if (auto icon = AppBitmap(state.appId)) {
                DrawBitmapSmooth(target, icon, m_appRect);
            }
        } else if (m_appRect.bottom > m_appRect.top) {
            const std::wstring& app = AppName(state.appId);
            brush->SetColor(Fg(0.4f));
            float appLeft = m_appRect.left;
            if (auto icon = AppBitmap(state.appId)) {
                const float size = std::round(14 * s);
                const float top =
                    m_appRect.top +
                    (m_appRect.bottom - m_appRect.top - size) / 2;
                DrawBitmapSmooth(
                    target, icon,
                    {m_appRect.left, top, m_appRect.left + size, top + size},
                    0.8f);
                appLeft += size + std::round(5 * s);
            }
            scrollText(app, m_timeFormat.get(),
                       {appLeft, m_appRect.top, m_appRect.right,
                        m_appRect.bottom},
                       false);
        }
    }

    // The timeline: elapsed and remaining.
    DrawTimeline(target, brush, state, current);

    // Previous, play/pause, next: dimmed when the app doesn't allow them.
    // Pressed, a button and its shape shrink; play turning into pause
    // shrinks and grows again. Lit under the mouse: a circle (the usual
    // style, Pixel's previous and next, One UI's), or their own shape.
    // Pixel's play is filled in the art's light color, a circle turning
    // into a rounded square while it plays (Android's); Windows 11's are
    // plain with small rounded corners.
    const float shape = current ? (float)std::clamp(m_playShape, 0.0, 1.0)
                        : state.playing ? 1.0f
                                        : 0.0f;
    auto button = [&](const D2D1_RECT_F& rect, WCHAR glyph, bool enabled,
                      Part part, IDWriteTextFormat* format) {
        const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                                   (rect.top + rect.bottom) / 2};
        float size = 1;
        const bool pressed = current && m_press.target == (int)part;
        const float press =
            pressed ? (float)m_press.Amount(NowSeconds()) : 0.0f;
        if (pressed) {
            size *= 1 - 0.18f * std::clamp(press, -0.3f, 1.0f);
        }
        const bool scaled = std::fabs(size - 1) > 0.001f;
        // On top of the panel's own placement.
        D2D1_MATRIX_3X2_F base;
        target->GetTransform(&base);
        const D2D1::Matrix3x2F& baseMatrix =
            *D2D1::Matrix3x2F::ReinterpretBaseType(&base);
        if (scaled) {
            target->SetTransform(D2D1::Matrix3x2F::Scale(size, size, center) *
                                 baseMatrix);
        }
        const bool primary = part == Part::PlayPause;
        const bool filled = pixel && primary;
        const float side =
            std::min(rect.right - rect.left, rect.bottom - rect.top);
        const float corner = style == kMediaStyleWindows ? std::round(4 * s)
                             : filled ? side / 2 - side / 6 * shape
                                      : side / 2;
        if (filled) {
            const D2D1_COLOR_F fill = colors.button;
            brush->SetColor({fill.r, fill.g, fill.b, enabled ? 1.0f : 0.5f});
            target->FillRoundedRectangle({rect, corner, corner}, brush);
        }
        if (const float lit =
                current ? Hover(rect, (m_hover == part || pressed) && enabled) : 0;
            lit > 0.01f) {
            const float r = (rect.right - rect.left) / 2;
            const float amount =
                (0.12f + 0.1f * std::clamp(press, 0.0f, 1.0f)) * lit;
            if (filled) {
                const D2D1_COLOR_F dark = colors.buttonInk;
                brush->SetColor({dark.r, dark.g, dark.b, amount});
            } else {
                brush->SetColor(ink(amount));
            }
            if (style == kMediaStyleCurrent || style == kMediaStyleOneUi ||
                (pixel && !primary)) {
                GlassFillEllipse(target, {center, r, r}, brush);
            } else {
                GlassFill(target, {rect, corner, corner}, brush);
            }
        }
        float glyphSize = 1;
        if (current && part == Part::PlayPause) {
            glyphSize -= 0.55f * (float)std::clamp(m_playSwap, 0.0, 1.0);
        }
        if (glyphSize < 1) {
            target->SetTransform(D2D1::Matrix3x2F::Scale(glyphSize, glyphSize,
                                                         center) *
                                 D2D1::Matrix3x2F::Scale(size, size, center) *
                                 baseMatrix);
        }
        if (filled) {
            const D2D1_COLOR_F dark = colors.buttonInk;
            brush->SetColor({dark.r, dark.g, dark.b, enabled ? 1.0f : 0.5f});
        } else {
            brush->SetColor(ink(enabled ? 0.95f : 0.3f));
        }
        DrawGlyph(target, &glyph, 1, format, rect, brush);
        if (scaled || glyphSize < 1) {
            target->SetTransform(base);
        }
    };
    // Glyphs: Android's are 24 dp in 48 dp buttons, One UI's big and
    // plain, Windows 11's small and all the same.
    IDWriteTextFormat* cardIcons =
        m_cardIconFormat ? m_cardIconFormat.get() : m_iconFormat.get();
    IDWriteTextFormat* sideFormat =
        pixel || style == kMediaStyleOneUi ? cardIcons : m_iconFormat.get();
    IDWriteTextFormat* playFormat =
        pixel                           ? cardIcons
        : style == kMediaStyleWindows ? m_iconFormat.get()
                                        : m_bigIconFormat.get();
    button(m_previous, kGlyphPreviousTrack,
           state.present && state.canPrevious, Part::Previous, sideFormat);
    button(m_playPause, state.playing ? kGlyphPause : kGlyphPlay,
           state.present && state.canPlayPause, Part::PlayPause, playFormat);
    button(m_next, kGlyphNextTrack, state.present && state.canNext,
           Part::Next, sideFormat);

    // Shuffle and repeat, only when the app has them (see MediaShowsShuffle):
    // they fade in and out, press and light under the mouse like the buttons
    // above, and show the highlight while on (Pixel's art color). Repeat one
    // has a small "1" that scales in.
    auto toggle = [&](const D2D1_RECT_F& rect, WCHAR glyph, Part part,
                      float shown, float on, float badge) {
        if (shown < 0.01f || rect.right <= rect.left) {
            return;
        }
        const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                                   (rect.top + rect.bottom) / 2};
        const bool pressed = current && m_press.target == (int)part;
        const float press =
            pressed ? (float)m_press.Amount(NowSeconds()) : 0.0f;
        const float size = (0.8f + 0.2f * shown) *
                           (1 - 0.18f * std::clamp(press, -0.3f, 1.0f));
        D2D1_MATRIX_3X2_F base;
        target->GetTransform(&base);
        const D2D1::Matrix3x2F place =
            D2D1::Matrix3x2F::Scale(size, size, center) *
            *D2D1::Matrix3x2F::ReinterpretBaseType(&base);
        target->SetTransform(place);
        const float corner =
            style == kMediaStyleWindows
                ? std::round(4 * s)
                : std::min(rect.right - rect.left, rect.bottom - rect.top) / 2;
        const D2D1_COLOR_F accent = pixel ? colors.button : Accent(1);
        if (pixel) {
            // (A dark chip over the cover.)
            const D2D1_COLOR_F chip = colors.surface;
            brush->SetColor({chip.r, chip.g, chip.b, 0.55f * shown});
            target->FillRoundedRectangle({rect, corner, corner}, brush);
        }
        if (on > 0.01f) {
            brush->SetColor({accent.r, accent.g, accent.b,
                             (pixel ? 1.0f : 0.18f) * on * shown});
            target->FillRoundedRectangle({rect, corner, corner}, brush);
        }
        if (const float hovered =
                current ? Hover(rect, m_hover == part || pressed) : 0.0f;
            hovered > 0.01f) {
            brush->SetColor(ink((0.12f + 0.1f * std::clamp(press, 0.0f, 1.0f)) *
                                hovered * shown));
            GlassFill(target, {rect, corner, corner}, brush);
        }
        // The glyph goes from dim to the highlight (Pixel's: to its dark ink).
        const D2D1_COLOR_F off = ink(0.62f);
        const D2D1_COLOR_F onInk = pixel ? colors.buttonInk : accent;
        brush->SetColor({off.r + (onInk.r - off.r) * on,
                         off.g + (onInk.g - off.g) * on,
                         off.b + (onInk.b - off.b) * on,
                         (off.a + (1 - off.a) * on) * shown});
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(), rect, brush);
        if (badge > 0.01f && m_badgeFormat) {
            const float radius = std::round(5.5f * s);
            const D2D1_POINT_2F at{center.x + std::round(8 * s),
                                   center.y - std::round(7 * s)};
            target->SetTransform(
                D2D1::Matrix3x2F::Scale(badge, badge, at) * place);
            const D2D1_COLOR_F fill = pixel ? colors.button : accent;
            brush->SetColor({fill.r, fill.g, fill.b, shown});
            target->FillEllipse({at, radius, radius}, brush);
            const D2D1_COLOR_F digit = pixel ? colors.buttonInk : AccentInk(1);
            brush->SetColor({digit.r, digit.g, digit.b, shown});
            target->DrawText(L"1", 1, m_badgeFormat.get(),
                             {at.x - radius, at.y - radius, at.x + radius,
                              at.y + radius},
                             brush);
        }
        target->SetTransform(base);
    };
    // How much each is shown, on and "one": the panel's own springs for the
    // song on show (the first time at once), the plain value for the old one
    // fading out.
    auto spring = [&](int what, int which, bool value) -> float {
        return current ? Hover(HoverKey(what, which), value, value ? 1.0 : 0.0)
                       : (value ? 1.0f : 0.0f);
    };
    const bool shuffleShown = MediaShowsShuffle(state);
    const bool repeatShown = MediaShowsRepeat(state);
    toggle(m_shuffle, kGlyphShuffle, Part::Shuffle,
           spring(6291, 0, shuffleShown),
           spring(6292, 0, shuffleShown && state.shuffle), 0);
    toggle(m_repeat, kGlyphRepeat, Part::Repeat,
           spring(6291, 1, repeatShown),
           spring(6292, 1, repeatShown && state.repeat != 0),
           spring(6293, 1, repeatShown && state.repeat == 1));
}

// The playing app's volume, the device's, the link to Windows' mixer and the
// Mixer with each app's: the part that can be left out
// (islandMediaPanelVolume), in the scroll area's coordinates.
void MediaPanel::DrawVolumePart(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    const float width = (float)m_size.cx;
    const float padding = std::round(16 * s);
    // The playing app's own volume stays in the player, even with the
    // mixer collapsed. It uses the same sessions and mute animation.
    if (const int app = PlayingVolumeApp();
        app >= 0 && app < (int)m_apps.size()) {
        DrawVolumeIcon(target, brush, m_playingVolumeIcon, app,
                        Part::PlayingMute);
        DrawVolumeBar(target, brush, m_playingVolume, AppLevelShown(app),
                      m_playingHover, true);
        const auto percent = std::to_wstring(
            (int)std::round(AppLevelShown(app) * 100)) + L"%";
        brush->SetColor(Fg(0.55f));
        target->DrawText(percent.c_str(), (UINT32)percent.size(),
                         m_timeRightFormat.get(),
                         {m_playingVolume.right, m_playingVolumeIcon.top,
                          width - padding, m_playingVolumeIcon.bottom}, brush);
    }

    DrawVolumeIcon(target, brush, m_volumeIcon, -1, Part::DeviceMute);
    DrawVolumeBar(target, brush, m_volume,
                   m_deviceLevel < 0 ? (m_muted ? 0 : m_level) : m_deviceLevel,
                   m_volumeHover, false);
    // Output percentage and the Windows mixer shortcut.
    const auto devicePercent =
        std::to_wstring((int)std::round((m_deviceLevel < 0 ?
            (m_muted ? 0 : m_level) : m_deviceLevel) * 100)) + L"%";
    brush->SetColor(Fg(0.65f));
    target->DrawText(devicePercent.c_str(), (UINT32)devicePercent.size(),
                     m_timeRightFormat.get(),
                     {m_volume.right, m_volumeIcon.top, width - padding,
                      m_volumeIcon.bottom}, brush);
    brush->SetColor(Fg(0.6f + 0.3f *
                       Hover(m_windowsMixer, m_hover == Part::WindowsMixer)));
    const PCWSTR openMixer =
        Tr(L"Open Windows mixer", L"Abrir o mixer do Windows");
    target->DrawText(openMixer, (UINT32)wcslen(openMixer), m_textFormat.get(),
                     m_windowsMixer, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    brush->SetColor(Fg(0.12f));
    target->DrawLine({padding, m_mixerToggle.top - 4 * s},
                     {width - padding, m_mixerToggle.top - 4 * s}, brush);
    brush->SetColor(
        Fg(0.07f * Hover(m_mixerToggle, m_hover == Part::MixerToggle)));
    GlassFill(target, {m_mixerToggle, 10 * s, 10 * s}, brush);
    const D2D1_RECT_F arrow{padding + 2 * s, m_mixerToggle.top,
                            padding + 24 * s, m_mixerToggle.bottom};
    const D2D1_POINT_2F pivot{(arrow.left + arrow.right) / 2,
                              (arrow.top + arrow.bottom) / 2};
    D2D1_MATRIX_3X2_F arrowBase;
    target->GetTransform(&arrowBase);
    target->SetTransform(
        D2D1::Matrix3x2F::Rotation(
            90 * (float)std::clamp(m_mixerReveal, 0.0, 1.0), pivot) *
        *D2D1::Matrix3x2F::ReinterpretBaseType(&arrowBase));
    brush->SetColor(Fg(0.75f));
    DrawGlyph(target, &kGlyphNext, 1, m_iconFormat.get(), arrow, brush);
    target->SetTransform(arrowBase);
    const PCWSTR mixer = Tr(L"Mixer", L"Mixer");
    target->DrawText(mixer, (UINT32)wcslen(mixer), m_titleFormat.get(),
                     {padding + 32 * s, m_mixerToggle.top, width - padding,
                      m_mixerToggle.bottom}, brush);
    const float reveal = (float)std::clamp(m_mixerReveal, 0.0, 1.0);
    if (reveal > 0.001f) {
        target->PushLayer(
            D2D1::LayerParameters(m_mixerList, nullptr,
                D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(),
                reveal), nullptr);
        if (m_apps.empty()) {
            const PCWSTR empty = Tr(L"No apps using this output",
                                    L"Nenhum app usando esta saída");
            brush->SetColor(Fg(0.5f));
            target->DrawText(empty, (UINT32)wcslen(empty), m_timeFormat.get(),
                             {padding, m_mixerList.top, width - padding,
                              m_mixerList.top + std::round(28 * s)},
                             brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        for (size_t i = 0; i < m_apps.size(); i++) {
            auto& app = m_apps[i];
            const auto& icon = m_appIconsRect[i];
            auto slider = m_appSliders[i];
            if (icon.bottom < m_scroll.Offset() ||
                icon.top > m_mixerList.bottom ||
                icon.top > m_scroll.Offset() + m_scroll.viewport) {
                continue;
            }
            DrawVolumeIcon(target, brush, icon, (int)i, Part::AppMute);
            brush->SetColor(Fg(0.75f));
            DrawScrolling(target, brush, app.name, m_textFormat.get(),
                          {slider.left, icon.top - 2 * s,
                           width - padding - 12 * s, slider.top - 3 * s});
            const float middle = (slider.top + slider.bottom) / 2;
            DrawVolumeBar(target, brush, slider, AppLevelShown((int)i),
                m_hoverApp == (int)i || m_dragApp == (int)i
                    ? m_appVolumeHover
                    : 0,
                true);
            const auto percent =
                std::to_wstring((int)std::round(AppLevelShown((int)i) * 100)) +
                L"%";
            brush->SetColor(Fg(0.55f));
            target->DrawText(percent.c_str(), (UINT32)percent.size(),
                             m_timeRightFormat.get(),
                             {slider.right, middle - 10 * s, width - padding,
                              middle + 10 * s}, brush);
        }

        target->PopLayer();
    }
}

// The two switches for the pill's buttons and for its cover and title: the
// part that can be left out (islandMediaPanelPillSwitches).
void MediaPanel::DrawPillSwitches(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    // "Buttons on the pill" and "Cover and title on the pill", with their
    // switches.
    auto switchRow = [&](const D2D1_RECT_F& row, Part part, PCWSTR label,
                         double knob, bool value) {
        brush->SetColor(Fg(0.06f * Hover(row, m_hover == part)));
        GlassFill(target, {row, 10 * s, 10 * s}, brush);
        brush->SetColor(Fg(0.9f));
        target->DrawText(label, (UINT32)wcslen(label), m_textFormat.get(),
                         {row.left + std::round(10 * s), row.top,
                          row.right - std::round(56 * s), row.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        const double at = knob < 0 ? (value ? 1.0 : 0.0) : knob;
        const float toggleWidth = std::round(36 * s);
        const float toggleHeight = std::round(20 * s);
        const D2D1_RECT_F toggle{
            row.right - std::round(10 * s) - toggleWidth,
            std::round((row.top + row.bottom - toggleHeight) / 2),
            row.right - std::round(10 * s),
            std::round((row.top + row.bottom - toggleHeight) / 2) +
                toggleHeight};
        DrawAccentToggle(target, brush, toggle, (float)at, s);
    };
    switchRow(m_pillButtons, Part::PillButtons,
              Tr(L"Buttons on the pill", L"Botões na pílula"), m_pillKnob,
              g_mediaButtonsInPill);
    switchRow(m_pillTitle, Part::PillTitle,
              Tr(L"Cover and title on the pill", L"Capa e título na pílula"),
              m_titleKnob, g_mediaTitleInPill);
}

void MediaPanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!m_titleFormat || !m_textFormat || !m_timeFormat ||
        !m_timeRightFormat || !m_iconFormat || !m_bigIconFormat) {
        return;
    }
    const float s = m_scale;
    const float width = (float)m_size.cx;
    // (A text scrolling says so while drawn.)
    m_scrolling = false;

    ID2D1Bitmap* coverBitmap = m_thumbnail.get();
    if (!m_tintReady) {
        const double color[] = {m_coverColor.r, m_coverColor.g,
                                 m_coverColor.b, m_coverColor.a};
        for (int n = 0; n < 4; n++) {
            m_tintShown[n] = color[n];
            m_tintVelocity[n] = 0;
        }
        m_tintReady = true;
    }
    // One uniform tint, painted before the scroll area's edge fades.
    // (Only the usual and the compact styles: Pixel's and One UI's cards
    // take the cover's colors, Windows 11's is plain.)
    const int style = Style();
    const float tintAlpha =
        style == kMediaStyleCurrent || style == kMediaStyleCompact
            ? 0.20f - 0.08f * std::clamp(g_theme.light, 0.0f, 1.0f)
            : 0.0f;
    brush->SetColor({
        (float)std::clamp(m_tintShown[0], 0.0, 1.0),
        (float)std::clamp(m_tintShown[1], 0.0, 1.0),
        (float)std::clamp(m_tintShown[2], 0.0, 1.0),
        tintAlpha * (float)std::clamp(m_tintShown[3], 0.0, 1.0)});
    // Cover the animated shell too while it shrinks, or when the panel
    // follows a pill wider than its contents. The panel clips its corners.
    const float tintWidth = std::max(width, (float)m_shownWidth);
    const float tintOver = (tintWidth - width) / 2;
    target->FillRectangle(
        {-tintOver, 0, width + tintOver,
         std::max((float)m_size.cy, (float)m_shownHeight)}, brush);
    BeginScrollArea(target, m_viewport, m_scroll);
    // The chosen source is lit; paused apps keep their own icon, dimmed.
    for (size_t i = 0; i < m_sourceChips.size() && m_chipFormat; i++) {
        const D2D1_RECT_F& chip = m_sourceChips[i];
        const bool automatic = i == 0;
        const int source = (int)i - 1;
        const bool lit = automatic ? !m_state.chosen
                                   : m_state.chosen &&
                                         m_state.sourceIndex == source;
        const float chipRadius = (chip.bottom - chip.top) / 2;
        const float hover = Hover(chip, m_sourceHover == (int)i);
        const float selected = Hover(HoverKey(6203, (int)i), lit);
        brush->SetColor(Fg(0.08f + 0.08f * hover));
        GlassFill(target, {chip, chipRadius, chipRadius}, brush);
        brush->SetColor(Accent(selected));
        target->FillRoundedRectangle({chip, chipRadius, chipRadius}, brush);
        const std::wstring name = SourceName(source);
        // (The chips are the last Layout's: a source may be gone since.)
        const bool known = !automatic && source < (int)m_state.sources.size();
        const bool playing = known && m_state.sources[source].playing;
        const float iconSize = std::round(16 * s);
        const float iconLeft = chip.left + std::round(8 * s);
        const float iconTop = (chip.top + chip.bottom - iconSize) / 2;
        const D2D1_RECT_F iconRect{
            iconLeft, iconTop, iconLeft + iconSize, iconTop + iconSize};
        ID2D1Bitmap* icon =
            known ? AppBitmap(m_state.sources[source].appId) : nullptr;
        if (icon) {
            DrawBitmapSmooth(target, icon, iconRect, playing ? 1.0f : 0.38f);
        } else {
            const WCHAR glyph = automatic ? kMediaAutomaticGlyph : kGlyphMusic;
            brush->SetColor(lit ? AccentInk(automatic || playing ? 1 : 0.4f)
                                : Fg(automatic || playing ? 0.85f : 0.38f));
            DrawGlyph(target, &glyph, 1, m_iconFormat.get(), iconRect, brush,
                      D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        const float textLeft = iconRect.right + std::round(5 * s);
        brush->SetColor(lit ? AccentInk(1) : Fg(0.85f));
        DrawScrolling(target, brush, name, m_chipFormat.get(),
                      {textLeft, chip.top, chip.right - std::round(8 * s),
                       chip.bottom});
    }

    // One UI: a card with very round corners in the cover's color (the
    // panel's own with no cover; dark on the dark theme, light on the
    // light one); Windows 11: a card like its flyouts' (a faint fill and
    // edge). Pixel's card is the cover itself (see DrawPlayer).
    if (m_card.right > m_card.left && style != kMediaStylePixel) {
        const bool oneUi = style == kMediaStyleOneUi;
        const float corner = std::round((oneUi ? 26 : 8) * s);
        const D2D1_ROUNDED_RECT card{m_card, corner, corner};
        brush->SetColor(Fg(oneUi ? 0.07f : 0.05f));
        GlassFill(target, card, brush);
        if (oneUi) {
            const D2D1_COLOR_F seed{(float)m_tintShown[0],
                                    (float)m_tintShown[1],
                                    (float)m_tintShown[2], 1};
            D2D1_COLOR_F color = MediaTone(
                seed, 0.35f,
                0.24f + 0.62f * std::clamp(g_theme.light, 0.0f, 1.0f));
            color.a = (float)std::clamp(m_tintShown[3], 0.0, 1.0);
            brush->SetColor(color);
            target->FillRoundedRectangle(card, brush);
        } else {
            brush->SetColor(Fg(0.08f));
            DrawInsetEdge(target, m_card, corner - 0.5f, brush);
        }
    }
    const float blend = (float)std::clamp(m_mediaBlend, 0.0, 1.0);
    auto drawPlayerLayer = [&](const MediaState& state, ID2D1Bitmap* cover,
                               float opacity, float shift, bool current) {
        if (opacity < 0.001f) {
            return;
        }
        if (opacity >= 0.999f && std::fabs(shift) < 0.01f) {
            DrawPlayer(target, brush, state, cover, current);
            return;
        }
        D2D1_MATRIX_3X2_F base;
        target->GetTransform(&base);
        target->PushLayer(
            D2D1::LayerParameters(
                {0, m_playerTop - 2 * s, width, m_playerBottom},
                nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                D2D1::IdentityMatrix(), opacity), nullptr);
        target->SetTransform(
            D2D1::Matrix3x2F::Translation(shift, 0) *
            *D2D1::Matrix3x2F::ReinterpretBaseType(&base));
        DrawPlayer(target, brush, state, cover, current);
        target->SetTransform(base);
        target->PopLayer();
    };
    if (blend < 0.999f) {
        drawPlayerLayer(m_previousMedia, m_previousThumbnail.get(),
                         1 - blend, -8 * s * blend, false);
    }
    drawPlayerLayer(m_state, coverBitmap, blend, 8 * s * (1 - blend), true);

    // The volume part (with the mixer) and the pill's switches ease out, or
    // in, as their options change: clipped to what is shown, fading.
    for (int part = 0; part < 2; part++) {
        const double show = part == 0 ? m_volumeShow : m_switchesShow;
        if (show <= 0.001) {
            continue;
        }
        const bool eased = show < 0.999;
        if (eased) {
            target->PushLayer(
                D2D1::LayerParameters(
                    part == 0 ? m_volumeClip : m_switchesClip, nullptr,
                    D2D1_ANTIALIAS_MODE_PER_PRIMITIVE, D2D1::IdentityMatrix(),
                    (float)show),
                nullptr);
        }
        if (part == 0) {
            DrawVolumePart(target, brush);
        } else {
            DrawPillSwitches(target, brush);
        }
        if (eased) {
            target->PopLayer();
        }
    }
    // The name of shuffle or repeat under the mouse, after a moment.
    const bool tipWaited = NowSeconds() - m_tipSince >= kMediaTipDelay;
    DrawButtonTip(target, brush, m_shuffle, 0, Tr(L"Shuffle", L"Aleatório"),
                  Hover(HoverKey(6294, 0),
                        m_hover == Part::Shuffle && tipWaited));
    DrawButtonTip(target, brush, m_repeat, 1, RepeatName(m_state.repeat),
                  Hover(HoverKey(6294, 1),
                        m_hover == Part::Repeat && tipWaited));
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_viewport, m_scroll);
}

// What was pressed on shuffle or repeat holds for a moment at most, then the
// app's word stands (on kMediaAskTimerId).
void MediaPanel::SettleAsked() {
    const double now = NowSeconds();
    if (m_askedShuffle >= 0 && now - m_askedShuffleAt >= kMediaAskSeconds) {
        m_askedShuffle = -1;
        m_state.shuffle = m_reportedShuffle;
    }
    if (m_askedRepeat >= 0 && now - m_askedRepeatAt >= kMediaAskSeconds) {
        m_askedRepeat = -1;
        m_state.repeat = m_reportedRepeat;
    }
    if (m_askedShuffle >= 0 || m_askedRepeat >= 0) {
        const double since =
            std::min(m_askedShuffle >= 0 ? m_askedShuffleAt : now,
                     m_askedRepeat >= 0 ? m_askedRepeatAt : now);
        SetTimer(m_hwnd, kMediaAskTimerId,
                 (UINT)((kMediaAskSeconds - (now - since)) * 1000) + 20,
                 nullptr);
    }
    RequestFrame();
}

bool MediaPanel::OnTimer(UINT_PTR id) {
    if (id == kMediaAskTimerId) {
        SettleAsked();
    } else if (id == kMediaTipTimerId) {
        RequestFrame();
    }
    return false;
}

// Shuffle pressed: shown at once, asked of the app, held until it agrees.
void MediaPanel::ChangeShuffle() {
    if (!MediaShowsShuffle(m_state)) {
        return;
    }
    const bool wanted = !m_state.shuffle;
    m_state.shuffle = wanted;
    m_askedShuffle = wanted ? 1 : 0;
    m_askedShuffleAt = NowSeconds();
    SendMediaCommand(MediaCommand::Shuffle, wanted ? 1 : 0);
    SetTimer(m_hwnd, kMediaAskTimerId, (UINT)(kMediaAskSeconds * 1000) + 20,
             nullptr);
    RequestFrame();
}

// The same for repeat: off, all, one, off.
void MediaPanel::ChangeRepeat() {
    if (!MediaShowsRepeat(m_state)) {
        return;
    }
    const int wanted = NextRepeatMode(m_state.repeat);
    m_state.repeat = wanted;
    m_askedRepeat = wanted;
    m_askedRepeatAt = NowSeconds();
    SendMediaCommand(MediaCommand::Repeat, wanted);
    SetTimer(m_hwnd, kMediaAskTimerId, (UINT)(kMediaAskSeconds * 1000) + 20,
             nullptr);
    RequestFrame();
}

// A button's name in a small bubble under it (over it near the panel's
// bottom; `shown` 0 to 1), kept inside the panel; `which` 0 for shuffle, 1
// for repeat, each laid out again only for another text.
void MediaPanel::DrawButtonTip(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const D2D1_RECT_F& button,
                               int which,
                               PCWSTR text,
                               float shown) {
    if (shown < 0.01f || !m_timeFormat || !m_dwrite ||
        button.right <= button.left) {
        return;
    }
    winrt::com_ptr<IDWriteTextLayout>& layout = m_tipLayouts[which];
    if (!layout || m_tipTexts[which] != text) {
        m_tipTexts[which] = text;
        layout = nullptr;
        if (SUCCEEDED(m_dwrite->CreateTextLayout(
                text, (UINT32)wcslen(text), m_timeFormat.get(), 1000,
                100 * m_scale, layout.put()))) {
            layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        }
    }
    if (!layout) {
        return;
    }
    DWRITE_TEXT_METRICS metrics{};
    layout->GetMetrics(&metrics);
    const float s = m_scale;
    const float padX = std::round(8 * s);
    const float padY = std::round(5 * s);
    const float edge = std::round(6 * s);
    const float width = std::ceil(metrics.width) + padX * 2;
    const float height = std::ceil(metrics.height) + padY * 2;
    const float farthest = std::max(edge, (float)m_size.cx - edge - width);
    const float left = std::clamp((button.left + button.right) / 2 - width / 2,
                                  edge, farthest);
    // Under it, or over it when the panel's bottom would cut it (the
    // buttons in its last row; the list's coordinates, see BeginScrollArea).
    const float gap = std::round(6 * s);
    const float shownTop = m_scroll.Offset();
    const float shownBottom =
        shownTop + (m_viewport.bottom - m_viewport.top) - edge;
    float top = button.bottom + gap;
    if (top + height > shownBottom) {
        top = std::max(shownTop + edge, button.top - gap - height);
    }
    const D2D1_RECT_F bubble{left, top, left + width, top + height};
    DrawTipBubble(target, brush, bubble, std::round(6 * s), shown, s);
    brush->SetColor(Fg(0.92f * shown));
    target->DrawTextLayout({bubble.left + padX, bubble.top + padY},
                           layout.get(), brush);
}

void MediaPanel::ApplyDrag(POINT pt) {
    switch (m_dragging) {
        case Part::Timeline:
            m_dragPosition = PositionAt(pt);
            break;
        case Part::Volume:
            SetVolume((pt.x - m_volume.left) /
                      (m_volume.right - m_volume.left));
            break;
        case Part::PlayingVolume:
            SetAppVolume(m_dragApp, PlayingVolumeAt(pt));
            break;
        case Part::AppVolume:
            if (m_dragApp >= 0 && m_dragApp < (int)m_appSliders.size()) {
                const auto& slider = m_appSliders[m_dragApp];
                SetAppVolume(m_dragApp, (pt.x - slider.left) /
                                            (slider.right - slider.left));
            }
            break;
        default:
            break;
    }
}

bool MediaPanel::OnMouseMove(POINT pt) {
    pt = ContentPoint(pt);
    // Moved off a pressed button: it lets go.
    if (m_press.held &&
        ((int)HitTest(pt) != m_press.target ||
         (m_press.target == (int)Part::AppMute &&
          MixerAt(pt, true) != m_pressedApp) ||
         (m_press.target == (int)Part::PlayingMute &&
          m_playingApp != m_pressedApp))) {
        m_press.Release();
        RequestFrame();
    }
    if (m_dragging != Part::None) {
        ApplyDrag(pt);
        return true;
    }
    const Part hover = HitTest(pt);
    const int source = SourceAt(pt);
    const int app = hover == Part::PlayingMute || hover == Part::PlayingVolume
        ? m_playingApp : MixerAt(pt, hover == Part::AppMute);
    if (hover == m_hover && source == m_sourceHover && app == m_hoverApp) {
        return false;
    }
    if (hover != m_hover) {
        m_tipSince = NowSeconds();
        if (hover == Part::Shuffle || hover == Part::Repeat) {
            SetTimer(m_hwnd, kMediaTipTimerId,
                     (UINT)(kMediaTipDelay * 1000) + 20, nullptr);
        }
    }
    m_hover = hover;
    m_sourceHover = source;
    m_hoverApp = app;
    RequestFrame();
    return true;
}

bool MediaPanel::OnMouseLeave() {
    if (m_press.held) {
        m_press.Release();
        RequestFrame();
    }
    m_sourceHover = -1;
    m_hoverApp = -1;
    if (m_hover == Part::None) {
        return false;
    }
    m_hover = Part::None;
    RequestFrame();
    return true;
}

bool MediaPanel::OnMouseDown(POINT pt) {
    pt = ContentPoint(pt);
    const Part hit = HitTest(pt);
    if (hit != Part::None && hit != Part::Timeline &&
        hit != Part::Volume && hit != Part::AppVolume &&
        hit != Part::PlayingVolume) {
        m_pressedApp = hit == Part::PlayingMute
            ? m_playingApp : MixerAt(pt, true);
        const int source = SourceAt(pt) - 1;
        m_pressedSource = source >= 0 && source < (int)m_state.sources.size()
                              ? m_state.sources[source].appId : L"";
        m_press.Press((int)hit);
        RequestFrame();
        return true;
    }
    if (hit == Part::Timeline || hit == Part::Volume ||
        hit == Part::PlayingVolume || hit == Part::AppVolume) {
        m_dragging = hit;
        if (hit == Part::PlayingVolume) {
            m_dragApp = m_playingApp;
        } else if (hit == Part::AppVolume) {
            m_dragApp = MixerAt(pt, false);
        }
        SetCapture(m_hwnd);
        ApplyDrag(pt);
        return true;
    }
    return false;
}

bool MediaPanel::OnMouseUp(POINT pt) {
    pt = ContentPoint(pt);
    if (m_dragging != Part::None) {
        if (m_dragging == Part::Timeline) {
            SendMediaCommand(MediaCommand::Seek, m_dragPosition);
            // Shown there until the app says where it is.
            m_state.position = m_dragPosition;
            m_state.updatedAt = NowSeconds();
        }
        // Mouse-up can carry a final position not seen by WM_MOUSEMOVE (the
        // song is sought where the timeline last was).
        if (m_dragging != Part::Timeline) {
            ApplyDrag(pt);
        }
        m_dragging = Part::None;
        m_dragApp = -1;
        ReleaseCapture();
        RequestFrame();
        return true;
    }
    const Part hit = HitTest(pt);
    const bool clicked = m_press.held && m_press.target == (int)hit &&
        (hit != Part::AppMute || MixerAt(pt, true) == m_pressedApp) &&
        (hit != Part::PlayingMute || m_playingApp == m_pressedApp);
    m_press.Release();
    RequestFrame();
    if (!clicked) {
        return false;
    }
    switch (hit) {
        case Part::MixerToggle:
            m_mixerExpanded = !m_mixerExpanded;
            m_hover = Part::None;
            RequestFrame();
            return true;
        case Part::PlayingMute:
            if (m_playingApp >= 0 && m_playingApp < (int)m_apps.size()) {
                SetAppMute(m_playingApp, !m_apps[m_playingApp].muted);
            }
            return true;
        case Part::Source:
            // 0 is "Automatic", then each app.
            if (const int source = SourceAt(pt) - 1; source >= 0 &&
                (source >= (int)m_state.sources.size() ||
                 m_state.sources[source].appId != m_pressedSource)) {
                return false;
            }
            ChooseMediaSource(m_state, SourceAt(pt) - 1);
            return true;
        case Part::PillButtons:
            SetIslandPref(IslandPref::MediaButtons, !g_mediaButtonsInPill);
            RequestFrame();
            return true;
        case Part::PillTitle:
            SetIslandPref(IslandPref::MediaTitle, !g_mediaTitleInPill);
            RequestFrame();
            return true;
        case Part::AppMute: {
            const int index = MixerAt(pt, true);
            if (index >= 0) {
                SetAppMute(index, !m_apps[index].muted);
            }
            return true;
        }
        case Part::DeviceMute:
            m_muted = !m_muted;
            QueueVolume(-1, false);
            RequestFrame();
            return true;
        case Part::WindowsMixer:
            OpenWindowsMixer();
            return true;
        case Part::Cover:
            if (OpenMediaApp(m_state.appId) && g_island) {
                g_island->WatchMediaAppOpen(m_state.appId);
            }
            return true;
        case Part::Previous:
            SendMediaCommand(MediaCommand::Previous);
            break;
        case Part::PlayPause:
            SendMediaCommand(MediaCommand::PlayPause);
            break;
        case Part::Next:
            SendMediaCommand(MediaCommand::Next);
            break;
        case Part::Shuffle:
            ChangeShuffle();
            break;
        case Part::Repeat:
            ChangeRepeat();
            break;
        default:
            break;
    }
    return false;
}

// A long modal scrolls over its app list; the output row still controls
// the device. In a short modal, the wheel also controls an app under it.
bool MediaPanel::OnWheel(int delta) {
    if (m_dragging != Part::None || m_press.held) {
        return false;
    }
    const POINT pt = ContentPoint(CursorInContent());
    const Part hit = HitTest(pt);
    if (hit == Part::PlayingVolume || hit == Part::PlayingMute) {
        if (m_playingApp >= 0 && m_playingApp < (int)m_apps.size()) {
            float level = m_apps[m_playingApp].volume;
            SetAppVolume(m_playingApp, level + 0.02f * delta / WHEEL_DELTA);
        }
        return true;
    }
    if (m_scroll.Max() > 0 &&
        hit != Part::Volume && hit != Part::DeviceMute) {
        m_hover = Part::None;
        m_sourceHover = m_hoverApp = -1;
        m_scroll.Wheel(delta, std::round(52 * m_scale));
        return true;
    }
    if (hit == Part::AppVolume || hit == Part::AppMute) {
        const int index = MixerAt(pt, hit == Part::AppMute);
        if (index >= 0) {
            float level = m_apps[index].volume;
            SetAppVolume(index, level + 0.02f * delta / WHEEL_DELTA);
        }
        return true;
    }
    // (Without the volume in the panel, the wheel leaves it alone.)
    if (!VolumeLive()) {
        return false;
    }
    SetVolume(m_level + 0.02f * delta / WHEEL_DELTA);
    return true;
}

////////////////////////////////////////////////////////////////////////////////
// The island's own options.

// Restarting the island (another style) is done from a thread of its own,
// since the island's thread can't wait for itself to end. Its handle is
// written on the island's thread and read on Windhawk's: under its own lock
// (not the life lock below, which is held while the island's thread ends).
HANDLE g_islandRestartThread;
SRWLOCK g_islandRestartLock = SRWLOCK_INIT;

void StopIslandThread();
void StartIslandThread();

// Restarting the island, from Windhawk's settings change or from the island
// itself (another style), one at a time.
SRWLOCK g_islandLifeLock = SRWLOCK_INIT;

DWORD WINAPI IslandRestartThreadProc(LPVOID) {
    AcquireSRWLockExclusive(&g_islandLifeLock);
    StopIslandThread();
    if (!g_unloading) {
        StartIslandThread();
    }
    ReleaseSRWLockExclusive(&g_islandLifeLock);
    return 0;
}

void RestartIslandSoon() {
    AcquireSRWLockExclusive(&g_islandRestartLock);
    bool start = !g_unloading;
    if (start && g_islandRestartThread) {
        if (WaitForSingleObject(g_islandRestartThread, 0) != WAIT_OBJECT_0) {
            start = false;
        } else {
            CloseHandle(g_islandRestartThread);
            g_islandRestartThread = nullptr;
        }
    }
    if (start) {
        g_islandRestartThread = CreateThread(
            nullptr, 0, IslandRestartThreadProc, nullptr, 0, nullptr);
    }
    ReleaseSRWLockExclusive(&g_islandRestartLock);
}

// Before stopping the island elsewhere (unloading, settings changed).
void WaitForIslandRestart() {
    AcquireSRWLockExclusive(&g_islandRestartLock);
    const HANDLE thread = g_islandRestartThread;
    g_islandRestartThread = nullptr;
    ReleaseSRWLockExclusive(&g_islandRestartLock);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
}

// Seconds on the island's clock: as chosen, or like the Windows clock.
bool ClockShowsSeconds() {
    if (g_settings.clockSeconds >= 0) {
        return g_settings.clockSeconds != 0;
    }
    DWORD seconds = 0;
    DWORD size = sizeof(seconds);
    RegGetValue(HKEY_CURRENT_USER,
                L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                L"Advanced",
                L"ShowSecondsInSystemClock", RRF_RT_REG_DWORD, nullptr,
                &seconds, &size);
    return seconds != 0;
}

int GlobalClockParts() {
    return (ClockShowsSeconds() ? 1 : 0) | (g_settings.clockWeekday ? 2 : 0) |
           (g_settings.clockDate ? 4 : 0) | (g_settings.clockYear ? 8 : 0);
}

