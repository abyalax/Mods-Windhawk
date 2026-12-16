#pragma once
// The timer or Pomodoro filling the pill (islandTimerFill), before a
// download's fill and the charge's: orange (green on a break), fainter when
// paused, full and pulsing a few seconds when it ends. True while it fills.
bool Island::UpdateTimerFill(double now) {
    const TimerFillInfo timer =
        TimerFillOn() ? TimerFillNow(now) : TimerFillInfo{};
    if (!timer.state) {
        return false;
    }
    // (A download's state and its end flash don't go on under it.)
    m_fillDownload = false;
    m_fillEnd = kFillEndNone;
    m_fillState = 0;
    m_fillUnknown = false;
    const D2D1_COLOR_F color = RgbColor(
        timer.rest ? kTimerFillRestRgb : kTimerFillFocusRgb, 1);
    // Moved by a quarter of a pixel of the bar at a time, not every second:
    // the bar as it's seen, the notches together (one alone was a third of
    // it) or the pill's height when upright (its thickness was a jump of
    // many pixels).
    double length = m_vertical ? m_pill.bottom - m_pill.top
                               : m_pill.right - m_pill.left;
    if (m_notch >= 0 && !m_vertical) {
        length = 0;
        for (const Island* other : NotchSet()) {
            length += other->m_pill.right - other->m_pill.left;
        }
    }
    length = std::max(length, 1.0);
    const double target =
        m_fillTimer ? TimerFillStep(m_fillTarget, timer.progress, length)
                    : timer.progress;
    // A step of a few pixels shows at once (a spring would draw frames for
    // it all the time a short timer runs); a bigger one eases.
    if (m_fillTimer && std::fabs(target - m_fillShown) * length < 3) {
        m_fillShown = target;
        m_fillShownVelocity = 0;
    }
    // Drawn again at its pace only while it pulses (see UpdateFillTimer).
    const bool moving = timer.state == kTimerFillDone;
    if (!m_fillWanted || target != m_fillTarget || moving != m_fillMoving ||
        timer.state != m_fillTimer || color.r != m_timerFillColor.r ||
        color.g != m_timerFillColor.g || color.b != m_timerFillColor.b) {
        m_fillWanted = true;
        m_fillTarget = target;
        m_fillMoving = moving;
        m_fillTimer = timer.state;
        m_timerFillColor = color;
        StartAnimating();
    }
    return true;
}

// The pill filling like a loading bar (options): an app's progress on its
// taskbar button (see PublishProgress; yellow paused, red for an error), or,
// on a laptop, the battery's charge while it charges; in the chosen color
// (FillColorRgb), moving as chosen (see DrawFill); a download that ends
// flashes with a check (done) or drains back (canceled). The main island's
// thread; every island shows it.
void Island::UpdateFill() {
    if (UpdateTimerFill(NowSeconds())) {
        return;
    }
    bool wanted = false;
    double target = 0;
    D2D1_COLOR_F color = RgbColor(
        FillColorRgb(g_downloadKind == kProgressKindCopy ? kFillCopies
                                                         : kFillDownloads),
        1);
    bool unknown = false;
    bool download = false;
    const double now = NowSeconds();
    const int state = TaskbarDownloadState(now);
    const int permille = g_downloadPermille;
    // (Checked again each second, see Tick.)
    if (g_settings.islandDownloadFill && state != 0 && now >= g_progressFrom) {
        wanted = true;
        download = true;
        unknown = state == kProgressIndeterminate;
        target = unknown ? 1.0 : permille / 1000.0;
        if (state == kProgressError) {
            color = D2D1::ColorF(1.0f, 0.27f, 0.23f);
        } else if (state == kProgressPaused) {
            color = D2D1::ColorF(1.0f, 0.8f, 0.0f);
        }
    } else if (g_settings.islandChargeFill) {
        SYSTEM_POWER_STATUS power{};
        // Charging, not only plugged in (a charge limit, like 80%, keeps it
        // plugged in under 100% without charging).
        if (GetSystemPowerStatus(&power) && !(power.BatteryFlag & 128) &&
            (power.BatteryFlag & 8) && power.BatteryLifePercent < 100) {
            wanted = true;
            target = power.BatteryLifePercent / 100.0;
            color = RgbColor(FillColorRgb(kFillCharge), 1);
        }
    }
    const int shownState = download ? state : 0;
    if (shownState != m_fillState) {
        m_fillState = shownState;
        m_fillStateAt = now;
    }
    // A download gone: done when it got to its end, canceled otherwise;
    // shown a moment more (see DrawFill), the charge's fill after it.
    if (download) {
        m_fillEnd = kFillEndNone;
    } else if (m_fillWanted && m_fillDownload && m_fillEnd == kFillEndNone) {
        m_fillEnd = m_fillTarget >= 0.97 && !m_fillUnknown ? kFillEndDone
                                                          : kFillEndCanceled;
        m_fillEndAt = now;
    }
    if (m_fillEnd != kFillEndNone) {
        const bool done = m_fillEnd == kFillEndDone;
        if (now - m_fillEndAt <
            AnimationSeconds(done ? kFillDoneSeconds : kFillCanceledSeconds)) {
            wanted = true;
            download = true;
            target = done ? 1.0 : 0.0;
            color = m_fillColor;
        } else {
            m_fillEnd = kFillEndNone;
        }
    }
    m_fillDownload = download;
    // Drawn again each frame while something in it moves.
    const bool moving =
        wanted &&
        (unknown || state == kProgressNormal || m_fillEnd != kFillEndNone ||
         m_fillState == kProgressPaused ||
         (m_fillState == kProgressError && now - m_fillStateAt < 0.7) ||
         g_settings.islandFillStyle != kFillStyleSimple);
    // The timer's fill gone: a download's or the charge's colors are back
    // once they show (it fades out in its own until then).
    const bool timerGone = m_fillTimer && (wanted || m_fillAmount < 0.01);
    if (timerGone) {
        m_fillTimer = 0;
    }
    if (timerGone || wanted != m_fillWanted || target != m_fillTarget ||
        moving != m_fillMoving || unknown != m_fillUnknown ||
        color.r != m_fillColor.r || color.g != m_fillColor.g ||
        color.b != m_fillColor.b) {
        m_fillWanted = wanted;
        m_fillTarget = target;
        m_fillMoving = moving;
        m_fillUnknown = unknown;
        m_fillColor = color;
        StartAnimating();
    }
}

////////////////////////////////////////////////////////////////////////////////
// Live activities (islandLiveActivities, #7134): like the iPhone's Dynamic
// Island, the system alerts have a layout of their own, the apps'
// notifications a compact one, and what's live (the music, a timer, a
// download or a copy) grows the pill into a card while the mouse rests on it.
// Everything is the banner's: the same place, spring and queue.

// Which layout the banner on the pill has: 0 the usual one; 1 a system alert
// (the charger, the battery, Bluetooth, "Do not disturb", the desktop: its
// icon in a circle of its color, its title, and its value at the right end);
// 2 an app's notification, compact; 3 an activity's card.
int Island::ActivityLayout() const {
    if (m_banner.card) {
        return 3;
    }
    if (!g_settings.islandLiveActivities) {
        return 0;
    }
    if (m_banner.noticeKind != 0 && m_banner.glyph && !m_banner.sticky &&
        m_banner.reply.actions.empty()) {
        return 1;
    }
    if (g_settings.islandActivityNotices && !m_banner.appId.empty() &&
        !m_banner.urgent && !m_banner.sticky && !m_banner.glyph) {
        return 2;
    }
    return 0;
}

// The banner's height before its reply row, in its units (the usual one
// unless a layout above changes it).
float Island::BannerBaseHeight() const {
    switch (ActivityLayout()) {
        case 1:
            return kActivityAlertHeight;
        case 2:
            return kActivityNoticeHeight;
        case 3:
            if (m_banner.card == (int)ActivityCard::Media) {
                return kCardMediaHeight;
            }
            return m_banner.card == (int)ActivityCard::Timer
                       ? kCardTimerHeight
                       : kCardDownloadHeight;
        default:
            return kBannerHeight;
    }
}

// Whether the activity is live: music present and on the pill (its note,
// its cover and title, or its buttons), a timer, Pomodoro or the stopwatch
// going on the pill (the timer's item, or the countdown showing it), or a
// download or copy filling the pill (islandDownloadFill).
bool Island::CardLive(ActivityCard card) const {
    switch (card) {
        case ActivityCard::Media:
            return (g_settings.islandMedia || g_mediaTitleInPill ||
                    g_mediaButtonsInPill) &&
                   m_mediaState.present && !m_mediaState.title.empty();
        case ActivityCard::Timer:
            return (g_settings.islandTimer || CountdownShowsTimer()) &&
                   AnyTimerActive();
        case ActivityCard::Upcoming:
            return g_settings.islandCountdown && !m_countdownTitle.empty() &&
                   !m_countdownText.empty() &&
                   (m_countdownKind == kCountdownEvent ||
                    m_countdownKind == kCountdownAlarm);
        case ActivityCard::Download: {
            const double now = NowSeconds();
            return g_settings.islandDownloadFill && now >= g_progressFrom &&
                   TaskbarDownloadState(now) != 0;
        }
        default:
            return false;
    }
}

// The card the mouse resting on this item opens (None for no card): the
// music's item, a timer's, or the pill itself (between its items) when only
// one thing is live. Never over a banner or a panel, nor on the minimized
// line, nor with the banner placed elsewhere (a card grows out of the pill),
// nor for an item "Open panels with the mouse" opens (that option wins).
ActivityCard Island::CardWanted(IslandItem item, const std::wstring& key) {
    if (!g_settings.islandLiveActivities || !g_settings.islandActivityCards ||
        BannerPlaced() || m_minimized || m_barHidden || m_away || !m_visible ||
        m_bannerAmount > 0.01 || AnyPanelOpen()) {
        return ActivityCard::None;
    }
    if (g_settings.islandHoverOpen && HoverPanel(item, key)) {
        return ActivityCard::None;
    }
    const bool media = CardLive(ActivityCard::Media);
    const bool timer = CardLive(ActivityCard::Timer);
    const bool download = CardLive(ActivityCard::Download);
    switch (item) {
        case IslandItem::Media:
        case IslandItem::Visualizer:
            return media ? ActivityCard::Media : ActivityCard::None;
        case IslandItem::Timer:
            return timer ? ActivityCard::Timer : ActivityCard::None;
        // (The countdown: the timer's card for a timer or Pomodoro, its own
        // for an event or an alarm.)
        case IslandItem::Countdown:
            if (CountdownShowsTimer()) {
                return timer ? ActivityCard::Timer : ActivityCard::None;
            }
            return CardLive(ActivityCard::Upcoming) ? ActivityCard::Upcoming
                                                    : ActivityCard::None;
        case IslandItem::None:
            if (media + timer + download != 1) {
                return ActivityCard::None;
            }
            return media ? ActivityCard::Media
                   : timer ? ActivityCard::Timer
                           : ActivityCard::Download;
        default:
            return ActivityCard::None;
    }
}

// The parts of a card the mouse can press: the music's previous, play or
// pause, next, and bar (0 to 3), a timer's cancel and pause (0 and 1).
bool Island::CardHasPart(int part) const {
    switch ((ActivityCard)m_banner.card) {
        case ActivityCard::Media:
            return part < 3 ||
                   (m_mediaState.canSeek && m_mediaState.duration > 0);
        case ActivityCard::Timer:
            return part < 2;
        default:
            return false;
    }
}

D2D1_RECT_F Island::CardPartRect(int part) const {
    const D2D1_RECT_F card = BannerRect();
    const float s = BannerScale();
    const float pad = std::round(16 * s);
    if (m_banner.card == (int)ActivityCard::Media) {
        if (part == 3) {
            const float top =
                card.top + pad + std::round(64 * s) + std::round(16 * s);
            return {card.left + pad, top, card.right - pad,
                    top + std::round(4 * s)};
        }
        const float middleX = std::round((card.left + card.right) / 2);
        const float middleY = card.top + std::round(152 * s);
        const float size = std::round((part == 1 ? 52 : 44) * s);
        const float shift = part == 0   ? -std::round(76 * s)
                            : part == 2 ? std::round(76 * s)
                                        : 0.0f;
        return {middleX + shift - size / 2, middleY - size / 2,
                middleX + shift + size / 2, middleY + size / 2};
    }
    // The timer's round buttons, at the right (cancel, then pause).
    const float size = std::round(48 * s);
    const float middleY = card.top + std::round(58 * s);
    const float right =
        card.right - pad - (part == 1 ? 0.0f : size + std::round(12 * s));
    return {right - size, middleY - size / 2, right, middleY + size / 2};
}

// What the card on the pill shows, from what's live now (the pill's own
// state): its texts, the music's cover, and the stamp that tells the island
// to draw it again. False when it isn't live any more.
bool Island::FillActivityCard() {
    const ActivityCard card = (ActivityCard)m_banner.card;
    if (!CardLive(card)) {
        return false;
    }
    std::wstring stamp = L"c" + std::to_wstring(m_banner.card) + L"|";
    switch (card) {
        case ActivityCard::Media: {
            const MediaState& media = m_mediaState;
            m_banner.title = media.title;
            m_banner.text = media.artist;
            // (The cover's bytes are copied when the song's cover changes.)
            const std::wstring image =
                media.thumbnail.empty()
                    ? std::wstring()
                    : L"song:" + std::to_wstring(media.thumbnailSerial);
            if (image != m_banner.image) {
                m_banner.image = image;
                m_banner.imageData = media.thumbnail;
            }
            stamp += std::wstring(media.playing ? L"p" : L"s") +
                     std::to_wstring((int)(media.Now() * 2)) + L"|" +
                     std::to_wstring((int)media.duration) +
                     (media.canSeek ? L"k" : L"") +
                     (media.canPrevious ? L"b" : L"") +
                     (media.canNext ? L"n" : L"");
            break;
        }
        case ActivityCard::Timer: {
            if (!TimerActive(m_cardMode)) {
                const std::vector<TimerMode> timers = PillTimers();
                if (timers.empty()) {
                    return false;
                }
                m_cardMode = timers[0];
            }
            m_banner.title = TimerModeName(m_cardMode, g_timer.onBreak);
            const int length = TimerLength(m_cardMode);
            stamp += std::to_wstring((int)m_cardMode) + L"|" +
                     TimerText(m_cardMode) +
                     (TimerClockOf(m_cardMode).running ? L"r" : L"s") +
                     std::to_wstring(g_timer.onBreak) + L"|" +
                     (length > 0 ? std::to_wstring((int)(TimerLeft(m_cardMode) *
                                                         300 / length))
                                 : std::wstring());
            break;
        }
        case ActivityCard::Upcoming:
            m_banner.title = m_countdownTitle;
            m_banner.text = m_countdownText;
            stamp += std::to_wstring(m_countdownKind) + L"|" +
                     m_countdownTitle + L"|" + m_countdownText + L"|" +
                     std::to_wstring(m_countdownUntil);
            break;
        default:
            stamp += std::to_wstring(TaskbarDownloadState(NowSeconds())) +
                     L"|" + std::to_wstring(g_downloadPermille) + L"|" +
                     std::to_wstring(g_downloadKind);
            break;
    }
    m_cardStamp = stamp;
    return true;
}

// The card grows out of the pill like a banner, with the same spring. The
// name that was about to show under the mouse gives way to it.
void Island::ShowActivityCard(ActivityCard card, const std::wstring& key) {
    KillTimer(m_hwnd, kActivityDwellTimerId);
    m_cardDwell = false;
    if (card == ActivityCard::Timer) {
        // (The mode of the time the mouse is on, or the one ending first.)
        const int asked = key.size() == 1 && key[0] >= L'0' && key[0] <= L'2'
                              ? key[0] - L'0'
                              : -1;
        const std::vector<TimerMode> timers = PillTimers();
        if (asked >= 0 && TimerActive((TimerMode)asked)) {
            m_cardMode = (TimerMode)asked;
        } else if (!timers.empty()) {
            m_cardMode = timers[0];
        } else {
            return;
        }
    }
    IslandToast toast;
    toast.card = (int)card;
    m_banner = std::move(toast);
    POINT cursor{};
    m_cardAnchorX = GetCursorPos(&cursor) && ScreenToClient(m_hwnd, &cursor)
                        ? (float)cursor.x
                        : -1;
    if (!FillActivityCard()) {
        m_banner = {};
        return;
    }
    KillTimer(m_hwnd, kTipTimerId);
    m_pendingTipKey.clear();
    ShowTrayTip({});
    m_bannerWanted = true;
    m_cardAwaySince = 0;
    SetTimer(m_hwnd, kActivityTickTimerId, kActivityTickMs, nullptr);
    StartAnimating();
    Render(true);
}

// The card shrinks back into the pill.
void Island::EndActivityCard() {
    KillTimer(m_hwnd, kActivityTickTimerId);
    KillTimer(m_hwnd, kActivityDwellTimerId);
    m_cardDwell = false;
    m_cardAwaySince = 0;
    if (CardShown()) {
        HideBanner();
    }
}

// The mouse moved: if it rests on something with a card, the card opens in a
// moment (the wait starts again when it moves to another item).
void Island::WatchActivityDwell() {
    if (m_cardDwell || !g_settings.islandLiveActivities ||
        !g_settings.islandActivityCards || m_bannerWanted) {
        return;
    }
    if (CardWanted(m_hover, m_hoverApp) != ActivityCard::None) {
        m_cardDwell = true;
        SetTimer(m_hwnd, kActivityDwellTimerId, kActivityDwellMs, nullptr);
    }
}

void Island::ActivityDwell() {
    KillTimer(m_hwnd, kActivityDwellTimerId);
    m_cardDwell = false;
    // (Not with a button held: a press or a drag is not a rest.)
    if (m_bannerWanted || GetKeyState(VK_LBUTTON) < 0 ||
        GetKeyState(VK_RBUTTON) < 0) {
        return;
    }
    const ActivityCard card = CardWanted(m_hover, m_hoverApp);
    if (card == ActivityCard::None) {
        return;
    }
    if (m_hover == IslandItem::Countdown) {
        const TimerMode mode = m_countdownKind == kCountdownPomodoro
                                   ? TimerMode::Pomodoro
                                   : TimerMode::Timer;
        ShowActivityCard(card, std::to_wstring((int)mode));
        return;
    }
    ShowActivityCard(card, m_hoverApp);
}

// The countdown item on the pill shows a timer or Pomodoro going (see
// Island::UpdateExtraItems).
bool Island::CountdownShowsTimer() const {
    return g_settings.islandCountdown && !m_countdownTitle.empty() &&
           (m_countdownKind == kCountdownTimer ||
            m_countdownKind == kCountdownPomodoro);
}

// While a card shows: its figures follow what's live (the time, the song,
// the percent), and it goes a moment after the mouse leaves it, when what it
// shows is over, or with the option turned off.
void Island::ActivityTick() {
    if (!CardShown()) {
        KillTimer(m_hwnd, kActivityTickTimerId);
        return;
    }
    if (!g_settings.islandLiveActivities || !g_settings.islandActivityCards ||
        !FillActivityCard()) {
        EndActivityCard();
        return;
    }
    POINT cursor;
    GetCursorPos(&cursor);
    cursor.x -= m_position.x;
    cursor.y -= m_position.y;
    const float margin = std::round(10 * BannerScale());
    D2D1_RECT_F zone = BannerRect();
    zone.left -= margin;
    zone.top -= margin;
    zone.right += margin;
    zone.bottom += margin;
    // (The Bar's items stay in its bar, above the card.)
    const bool closeBy = PointInRect(cursor, zone) ||
                      (m_bar && PointInRect(cursor, m_pill)) ||
                      GetKeyState(VK_LBUTTON) < 0;
    if (closeBy) {
        m_cardAwaySince = 0;
    } else if (!m_cardAwaySince) {
        m_cardAwaySince = NowSeconds();
    } else if (NowSeconds() - m_cardAwaySince >= kActivityAwaySeconds) {
        EndActivityCard();
        return;
    }
    Render();
}

// A press on a card's button: the music's previous, play or pause, next, or
// a click on its bar (the song goes there); a timer's cancel and pause.
void Island::OnActivityButton(const std::wstring& key) {
    if (!CardShown() || key.empty()) {
        return;
    }
    if (m_banner.card == (int)ActivityCard::Media) {
        const MediaState& media = m_mediaState;
        if (key[0] == L's') {
            if (media.canSeek && media.duration > 0) {
                const double share =
                    std::clamp(_wtoi(key.c_str() + 1) / 1000.0, 0.0, 1.0);
                SendMediaCommand(MediaCommand::Seek, media.duration * share);
            }
        } else if (key[0] == L'0' && media.canPrevious) {
            SendMediaCommand(MediaCommand::Previous);
        } else if (key[0] == L'1' && media.canPlayPause) {
            SendMediaCommand(MediaCommand::PlayPause);
        } else if (key[0] == L'2' && media.canNext) {
            SendMediaCommand(MediaCommand::Next);
        }
        return;
    }
    if (m_banner.card != (int)ActivityCard::Timer) {
        return;
    }
    // Like the timer panel's own buttons.
    TimerClock& clock = TimerClockOf(m_cardMode);
    if (key[0] == L'1') {
        if (clock.running) {
            clock.Pause();
        } else if (TimerLength(m_cardMode) > 0 ||
                   m_cardMode == TimerMode::Stopwatch) {
            clock.Start();
        }
    } else if (key[0] == L'0') {
        clock.Reset();
        if (m_cardMode == TimerMode::Pomodoro) {
            g_timer.onBreak = false;
            g_timer.rounds = 0;
        }
    }
    // The pill and the timer panel show it, in every island.
    PostMessage(m_hwnd, WM_APP_TIMER_CHANGED, 0, 0);
    if (!FillActivityCard()) {
        EndActivityCard();
        return;
    }
    StartAnimating();
    Render(true);
}

// A click on the card itself: the activity's panel, as clicking its item.
void Island::OpenActivityPanel() {
    const ActivityCard card = (ActivityCard)m_banner.card;
    const std::wstring mode = std::to_wstring((int)m_cardMode);
    HideBanner();
    if (card == ActivityCard::Media && !m_mediaPanel.IsOpen()) {
        OnClick(IslandItem::Media, {});
    } else if (card == ActivityCard::Timer && !m_timerPanel.IsOpen()) {
        OnClick(IslandItem::Timer, mode);
    } else if (card == ActivityCard::Upcoming && !m_calendar.IsOpen() &&
               !m_timerPanel.IsOpen()) {
        // (The calendar on the event's day, or the alarms' tab.)
        OnClick(IslandItem::Countdown, {});
    }
}

void Island::EnsureActivityFormats() {
    const float scale = BannerScale();
    const size_t fonts = FontsKey();
    if (m_activityFormats[0] && scale == m_activityScale &&
        fonts == m_activityFonts) {
        return;
    }
    m_activityScale = scale;
    m_activityFonts = fonts;
    struct Spec {
        bool icon;
        bool display;
        DWRITE_FONT_WEIGHT weight;
        float size;
        DWRITE_TEXT_ALIGNMENT alignment;
    };
    const Spec specs[kAfCount] = {
        {false, false, DWRITE_FONT_WEIGHT_SEMI_BOLD, 15,
         DWRITE_TEXT_ALIGNMENT_LEADING},
        {false, false, DWRITE_FONT_WEIGHT_SEMI_BOLD, 15,
         DWRITE_TEXT_ALIGNMENT_TRAILING},
        {false, true, DWRITE_FONT_WEIGHT_SEMI_BOLD, 36,
         DWRITE_TEXT_ALIGNMENT_LEADING},
        {false, false, DWRITE_FONT_WEIGHT_SEMI_BOLD, 11,
         DWRITE_TEXT_ALIGNMENT_CENTER},
        {true, false, DWRITE_FONT_WEIGHT_NORMAL, 18,
         DWRITE_TEXT_ALIGNMENT_CENTER},
        {true, false, DWRITE_FONT_WEIGHT_NORMAL, 24,
         DWRITE_TEXT_ALIGNMENT_CENTER}};
    for (int i = 0; i < kAfCount; i++) {
        m_activityFormats[i] = nullptr;
        const Spec& spec = specs[i];
        PCWSTR family =
            spec.icon      ? IconFont()
            : spec.display ? UiFont(L"Segoe UI Variable Display")
                           : UiFont(L"Segoe UI Variable Text");
        winrt::com_ptr<IDWriteTextFormat> format;
        if (FAILED(m_dwrite->CreateTextFormat(
                family, nullptr, spec.weight, DWRITE_FONT_STYLE_NORMAL,
                UiStretch(family), spec.size * scale, L"",
                format.put()))) {
            continue;
        }
        format->SetTextAlignment(spec.alignment);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        if (!spec.icon) {
            // One line, ending with "..." when too long (as the banner's).
            const DWRITE_TRIMMING trimming{
                DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
            winrt::com_ptr<IDWriteInlineObject> ellipsis;
            m_dwrite->CreateEllipsisTrimmingSign(format.get(), ellipsis.put());
            format->SetTrimming(&trimming, ellipsis.get());
        }
        m_activityFormats[i] = std::move(format);
    }
}

float Island::ActivityTextWidth(const std::wstring& text,
                                IDWriteTextFormat* format) {
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (!format || text.empty() ||
        FAILED(m_dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                          format, 10000, 100, layout.put()))) {
        return 0;
    }
    DWRITE_TEXT_METRICS metrics{};
    layout->GetMetrics(&metrics);
    return metrics.widthIncludingTrailingWhitespace;
}

// Figures of equal width (a time that changes doesn't dance).
void Island::DrawActivityFigures(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush,
                                 const std::wstring& text,
                                 IDWriteTextFormat* format,
                                 const D2D1_RECT_F& rect) {
    if (text.empty()) {
        return;
    }
    const winrt::com_ptr<IDWriteTextLayout> layout = CachedLayout(
        text, format, rect.right - rect.left, rect.bottom - rect.top,
        m_tabular ? LayoutKind::Tabular : LayoutKind::Plain);
    if (!layout) {
        return;
    }
    target->DrawTextLayout({rect.left, rect.top}, layout.get(), brush);
}

// A ring: its track, and over it, in `color`, `share` of it going clockwise
// from the top (round ends).
void Island::DrawActivityRing(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              D2D1_POINT_2F center,
                              float radius,
                              float width,
                              float share,
                              const D2D1_COLOR_F& track,
                              const D2D1_COLOR_F& color) {
    brush->SetColor(track);
    target->DrawEllipse({center, radius, radius}, brush, width);
    share = std::clamp(share, 0.0f, 1.0f);
    brush->SetColor(color);
    DrawShareArc(target, brush, center, radius, width, share,
                 &m_activityCaps);
}

// A system alert: its icon in a circle of its color at the left, its title,
// and its value at the right end in that color (a battery's level as a small
// battery, a headset's as a ring).
void Island::DrawActivityAlert(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               float contents) {
    EnsureActivityFormats();
    IDWriteTextFormat* titleFormat = m_activityFormats[kAfTitle].get();
    IDWriteTextFormat* valueFormat = m_activityFormats[kAfValue].get();
    IDWriteTextFormat* glyphFormat = m_activityFormats[kAfGlyph].get();
    IDWriteTextFormat* centerFormat = m_activityFormats[kAfCenter].get();
    if (!titleFormat || !valueFormat || !glyphFormat || !centerFormat) {
        return;
    }
    const float s = BannerScale();
    const D2D1_RECT_F open = BannerRect();
    const float inner = std::round(14 * s);
    const float middle = (open.top + open.bottom) / 2;
    const float circle = std::round(34 * s);
    const D2D1_RECT_F icon{open.left + inner, middle - circle / 2,
                           open.left + inner + circle, middle + circle / 2};
    const D2D1_COLOR_F color = RgbColor(m_banner.glyphColor, contents);
    brush->SetColor(color);
    target->FillEllipse({{(icon.left + icon.right) / 2, middle},
                         circle / 2,
                         circle / 2},
                        brush);
    const WCHAR glyph = m_banner.glyph;
    brush->SetColor(D2D1::ColorF(1, 1, 1, contents));
    DrawGlyph(target, &glyph, 1, glyphFormat, icon, brush);

    const NoticeKind kind = (NoticeKind)m_banner.noticeKind;
    const std::wstring& text = m_banner.text;
    const int level = NoticePercent(text);
    std::wstring value = text;
    D2D1_COLOR_F valueColor = color;
    float right = open.right - inner;
    if ((kind == NoticeKind::Charger || kind == NoticeKind::LowBattery) &&
        level >= 0) {
        // A small battery, filled to its level in the alert's color.
        const float bodyWidth = std::round(28 * s);
        const float bodyHeight = std::round(14 * s);
        const float nub = std::round(3 * s);
        const D2D1_RECT_F body{right - nub - bodyWidth, middle - bodyHeight / 2,
                               right - nub, middle + bodyHeight / 2};
        const float corner = std::round(4 * s);
        brush->SetColor(Fg(0.5f * contents));
        DrawInsetEdge(target, body, corner, brush, 1.5f, 0.75f);
        target->FillRoundedRectangle({{right - nub, middle - bodyHeight / 5,
                                       right, middle + bodyHeight / 5},
                                      nub / 2,
                                      nub / 2},
                                     brush);
        const float gap = std::round(2.5f * s);
        const float fillWidth =
            (body.right - body.left - gap * 2) * level / 100.0f;
        if (level > 0) {
            brush->SetColor(color);
            target->FillRoundedRectangle(
                {{body.left + gap, body.top + gap,
                  body.left + gap + std::max(fillWidth, std::round(2 * s)),
                  body.bottom - gap},
                 std::max(1.0f, corner - gap),
                 std::max(1.0f, corner - gap)},
                brush);
        }
        right = body.left - std::round(10 * s);
    } else if ((kind == NoticeKind::Bluetooth ||
                kind == NoticeKind::BluetoothLow) &&
               level >= 0) {
        // A ring with the headset's battery in it; the words before the
        // level ("Connected") stay beside it, dim.
        const float ring = std::round(30 * s);
        const float width = std::round(3 * s);
        const D2D1_POINT_2F center{right - ring / 2, middle};
        const D2D1_COLOR_F ringColor =
            level <= 20 ? D2D1::ColorF(1.0f, 0.27f, 0.23f, contents)
                        : D2D1::ColorF(0.19f, 0.82f, 0.35f, contents);
        DrawActivityRing(target, brush, center, ring / 2 - width / 2, width,
                         level / 100.0f, Fg(0.2f * contents), ringColor);
        const std::wstring number = std::to_wstring(level);
        brush->SetColor(Fg(0.95f * contents));
        target->DrawText(number.c_str(), (UINT32)number.size(), centerFormat,
                         {center.x - ring / 2, middle - ring / 2,
                          center.x + ring / 2, middle + ring / 2},
                         brush);
        right -= ring + std::round(10 * s);
        const size_t dot = text.find(L'·');
        if (dot != std::wstring::npos) {
            value = text.substr(0, dot);
            while (!value.empty() && value.back() == L' ') {
                value.pop_back();
            }
        }
        valueColor = Fg(0.6f * contents);
    }
    const float titleLeft = icon.right + std::round(12 * s);
    float valueWidth = 0;
    if (!value.empty()) {
        valueWidth = std::min(ActivityTextWidth(value, valueFormat) + 2,
                              std::max(0.0f, (right - titleLeft) * 0.55f));
        brush->SetColor(valueColor);
        target->DrawText(value.c_str(), (UINT32)value.size(), valueFormat,
                         {right - valueWidth, open.top, right, open.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
    }
    const std::wstring& title = m_banner.title;
    brush->SetColor(Fg(0.95f * contents));
    target->DrawText(title.c_str(), (UINT32)title.size(), titleFormat,
                     {titleLeft, open.top,
                      right - valueWidth - (valueWidth > 0 ? std::round(10 * s)
                                                           : 0.0f),
                      open.bottom},
                     brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
}

void Island::DrawActivityCard(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              float contents) {
    EnsureActivityFormats();
    for (const auto& format : m_activityFormats) {
        if (!format) {
            return;
        }
    }
    switch ((ActivityCard)m_banner.card) {
        case ActivityCard::Media:
            DrawMediaCard(target, brush, contents);
            break;
        case ActivityCard::Timer:
            DrawTimerCard(target, brush, contents);
            break;
        case ActivityCard::Upcoming:
            DrawUpcomingCard(target, brush, contents);
            break;
        default:
            DrawDownloadCard(target, brush, contents);
            break;
    }
}

// What's playing: the cover, the title and the artist, the song's bar with
// the time played and left, and previous, play or pause, and next.
void Island::DrawMediaCard(ID2D1RenderTarget* target,
                           ID2D1SolidColorBrush* brush,
                           float contents) {
    const MediaState& media = m_mediaState;
    const float s = BannerScale();
    const D2D1_RECT_F card = BannerRect();
    const float pad = std::round(16 * s);
    const float coverSize = std::round(64 * s);
    const D2D1_RECT_F cover{card.left + pad, card.top + pad,
                            card.left + pad + coverSize,
                            card.top + pad + coverSize};
    const float radius = std::round(10 * s);
    if (ID2D1Bitmap* image = GetBannerImage()) {
        const D2D1_SIZE_F imageSize = image->GetSize();
        const float fill =
            coverSize /
            std::max(1.0f, std::min(imageSize.width, imageSize.height));
        if (winrt::com_ptr<ID2D1BitmapBrush> imageBrush =
                SmoothBitmapBrush(target, image)) {
            imageBrush->SetOpacity(contents);
            imageBrush->SetTransform(
                D2D1::Matrix3x2F::Scale(fill, fill) *
                D2D1::Matrix3x2F::Translation(
                    (cover.left + cover.right - imageSize.width * fill) / 2,
                    (cover.top + cover.bottom - imageSize.height * fill) / 2));
            target->FillRoundedRectangle({cover, radius, radius},
                                         imageBrush.get());
        }
    } else {
        brush->SetColor(Fg(0.12f * contents));
        GlassFill(target, {cover, radius, radius}, brush);
        const WCHAR note = kGlyphMusic;
        brush->SetColor(Fg(0.6f * contents));
        DrawGlyph(target, &note, 1, m_activityFormats[kAfGlyphBig].get(),
                  cover, brush);
    }
    // The title over the artist, centered by the cover.
    const float textLeft = cover.right + std::round(14 * s);
    const float textRight = card.right - pad;
    const float line = std::round(24 * s);
    const float textTop = cover.top + (coverSize - line * 2) / 2;
    brush->SetColor(Fg(0.95f * contents));
    target->DrawText(m_banner.title.c_str(), (UINT32)m_banner.title.size(),
                     m_activityFormats[kAfTitle].get(),
                     {textLeft, textTop, textRight, textTop + line}, brush,
                     D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
    brush->SetColor(Fg(0.6f * contents));
    target->DrawText(m_banner.text.c_str(), (UINT32)m_banner.text.size(),
                     m_bannerTextFormat.get(),
                     {textLeft, textTop + line, textRight, textTop + line * 2},
                     brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
    // The bar (when the song has a length) and the times under it.
    if (media.duration > 0) {
        const D2D1_RECT_F bar = CardPartRect(3);
        const double now = media.Now();
        const float share = (float)std::clamp(now / media.duration, 0.0, 1.0);
        const float barRadius = (bar.bottom - bar.top) / 2;
        brush->SetColor(Fg(0.2f * contents));
        target->FillRoundedRectangle({bar, barRadius, barRadius}, brush);
        brush->SetColor(Fg(0.85f * contents));
        target->FillRoundedRectangle(
            {{bar.left, bar.top, bar.left + (bar.right - bar.left) * share,
              bar.bottom},
             barRadius,
             barRadius},
            brush);
        const float timeTop = bar.bottom + std::round(4 * s);
        const float timeBottom = timeTop + std::round(16 * s);
        const float timeWidth = std::round(80 * s);
        brush->SetColor(Fg(0.55f * contents));
        const std::wstring played = DurationText(now, false);
        target->DrawText(played.c_str(), (UINT32)played.size(),
                         m_bannerAppFormat.get(),
                         {bar.left, timeTop, bar.left + timeWidth, timeBottom},
                         brush);
        const std::wstring left =
            L"-" + DurationText(std::max(0.0, media.duration - now), false);
        target->DrawText(left.c_str(), (UINT32)left.size(),
                         m_bannerTimeFormat.get(),
                         {bar.right - timeWidth, timeTop, bar.right,
                          timeBottom},
                         brush);
    }
    // The buttons: lit under the mouse, dim when the app can't do it.
    const bool enabled[3] = {media.canPrevious, media.canPlayPause,
                             media.canNext};
    const WCHAR glyphs[3] = {kGlyphPreviousTrack,
                             media.playing ? kGlyphPause : kGlyphPlay,
                             kGlyphNextTrack};
    for (int part = 0; part < 3; part++) {
        const D2D1_RECT_F button = CardPartRect(part);
        const float lit = m_hoverFades.Get(
            HoverKey(1002, part),
            enabled[part] && m_hover == IslandItem::ActivityButton &&
                m_hoverApp == std::to_wstring(part));
        const float buttonRadius = (button.right - button.left) / 2;
        if (lit > 0.01f) {
            brush->SetColor(Fg(0.14f * lit * contents));
            GlassFillEllipse(target,
                             {{(button.left + button.right) / 2,
                               (button.top + button.bottom) / 2},
                              buttonRadius,
                              buttonRadius},
                             brush);
        }
        brush->SetColor(Fg((enabled[part] ? 0.95f : 0.3f) * contents));
        DrawGlyph(target, &glyphs[part], 1,
                  m_activityFormats[part == 1 ? kAfGlyphBig : kAfGlyph].get(),
                  button, brush);
    }
}

// `color` with `alpha` (its own left out).
D2D1_COLOR_F Tinted(const D2D1_COLOR_F& color, float alpha) {
    return D2D1::ColorF(color.r, color.g, color.b, alpha);
}

D2D1_RECT_F Island::DrawCardBadge(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  float contents,
                                  float middle,
                                  const D2D1_COLOR_F& tint,
                                  WCHAR glyph) {
    const float s = BannerScale();
    const D2D1_RECT_F card = BannerRect();
    const float pad = std::round(16 * s);
    const float circle = std::round(46 * s);
    const D2D1_RECT_F icon{card.left + pad, middle - circle / 2,
                           card.left + pad + circle, middle + circle / 2};
    brush->SetColor(Tinted(tint, 0.22f * contents));
    target->FillEllipse({{(icon.left + icon.right) / 2, middle},
                         circle / 2,
                         circle / 2},
                        brush);
    brush->SetColor(Tinted(tint, contents));
    DrawGlyph(target, &glyph, 1, m_activityFormats[kAfGlyphBig].get(), icon,
              brush);
    return icon;
}

// A timer, Pomodoro or the stopwatch: its name, its time big in orange (green
// on a break), a line of what's left, and the round buttons.
void Island::DrawTimerCard(ID2D1RenderTarget* target,
                           ID2D1SolidColorBrush* brush,
                           float contents) {
    const TimerMode mode = m_cardMode;
    const TimerClock& clock = TimerClockOf(mode);
    const float s = BannerScale();
    const D2D1_RECT_F card = BannerRect();
    const float pad = std::round(16 * s);
    const bool onBreak = mode == TimerMode::Pomodoro && g_timer.onBreak;
    const D2D1_COLOR_F tint = onBreak ? D2D1::ColorF(0.19f, 0.82f, 0.35f)
                                      : D2D1::ColorF(1.0f, 0.62f, 0.04f);
    // Its icon and name.
    const float labelTop = card.top + std::round(14 * s);
    const float labelHeight = std::round(22 * s);
    const WCHAR glyph = 0xE916;
    brush->SetColor(Tinted(tint, contents));
    DrawGlyph(target, &glyph, 1, m_activityFormats[kAfGlyph].get(),
              {card.left + pad, labelTop, card.left + pad + std::round(22 * s),
               labelTop + labelHeight},
              brush);
    brush->SetColor(Tinted(tint, 0.85f * contents));
    target->DrawText(m_banner.title.c_str(), (UINT32)m_banner.title.size(),
                     m_bannerTitleFormat.get(),
                     {card.left + pad + std::round(30 * s), labelTop,
                      card.right - pad, labelTop + labelHeight},
                     brush);
    // Its time, big.
    const D2D1_RECT_F cancel = CardPartRect(0);
    brush->SetColor(Tinted(tint, (clock.running ? 1.0f : 0.65f) * contents));
    DrawActivityFigures(target, brush, TimerText(mode),
                        m_activityFormats[kAfBig].get(),
                        {card.left + pad, card.top + std::round(38 * s),
                         cancel.left - std::round(8 * s),
                         card.top + std::round(92 * s)});
    // What's left of a countdown.
    const int length = TimerLength(mode);
    if (length > 0) {
        const D2D1_RECT_F line{card.left + pad, card.top + std::round(98 * s),
                               card.right - pad,
                               card.top + std::round(102 * s)};
        const float lineRadius = (line.bottom - line.top) / 2;
        const float share =
            (float)std::clamp(TimerLeft(mode) / length, 0.0, 1.0);
        brush->SetColor(Fg(0.18f * contents));
        target->FillRoundedRectangle({line, lineRadius, lineRadius}, brush);
        brush->SetColor(Tinted(tint, contents));
        target->FillRoundedRectangle(
            {{line.left, line.top, line.left + (line.right - line.left) * share,
              line.bottom},
             lineRadius,
             lineRadius},
            brush);
    }
    // Cancel (gray) and pause or resume (the timer's color).
    for (int part = 0; part < 2; part++) {
        const D2D1_RECT_F button = CardPartRect(part);
        const float lit = m_hoverFades.Get(
            HoverKey(1002, part), m_hover == IslandItem::ActivityButton &&
                                      m_hoverApp == std::to_wstring(part));
        const float buttonRadius = (button.right - button.left) / 2;
        const D2D1_POINT_2F center{(button.left + button.right) / 2,
                                   (button.top + button.bottom) / 2};
        brush->SetColor(part == 0
                            ? Fg((0.16f + 0.1f * lit) * contents)
                            : Tinted(tint, (0.22f + 0.12f * lit) * contents));
        GlassFillEllipse(target, {center, buttonRadius, buttonRadius}, brush);
        const WCHAR icon =
            part == 0 ? kGlyphClose : clock.running ? kGlyphPause : kGlyphPlay;
        brush->SetColor(part == 0 ? Fg(0.95f * contents)
                                  : Tinted(tint, contents));
        DrawGlyph(target, &icon, 1, m_activityFormats[kAfGlyph].get(), button,
                  brush);
    }
}

// A download or a copy filling the pill: its icon in a circle, what it is
// (and paused or failed), and a ring with its percent. In the fill's own
// color (the taskbar's progress doesn't say which app it is).
void Island::DrawDownloadCard(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              float contents) {
    const double now = NowSeconds();
    const int state = TaskbarDownloadState(now);
    const bool copy = g_downloadKind == kProgressKindCopy;
    const bool unknown = state == kProgressIndeterminate;
    const float s = BannerScale();
    const D2D1_RECT_F card = BannerRect();
    const float pad = std::round(16 * s);
    const float middle = card.top + std::round(kCardDownloadHeight * s) / 2;
    const D2D1_COLOR_F tint = m_fillColor;
    const D2D1_RECT_F icon =
        DrawCardBadge(target, brush, contents, middle, tint,
                      copy ? kGlyphCopy : (WCHAR)0xE896);
    // The ring at the right, with the percent in it.
    const float ring = std::round(44 * s);
    const float width = std::round(4 * s);
    const D2D1_POINT_2F center{card.right - pad - ring / 2, middle};
    DrawActivityRing(target, brush, center, ring / 2 - width / 2, width,
                     unknown ? 0.0f : g_downloadPermille / 1000.0f,
                     Fg(0.18f * contents), Tinted(tint, contents));
    if (!unknown) {
        const std::wstring percent =
            std::to_wstring(g_downloadPermille / 10) + L"%";
        brush->SetColor(Fg(0.95f * contents));
        target->DrawText(percent.c_str(), (UINT32)percent.size(),
                         m_activityFormats[kAfCenter].get(),
                         {center.x - ring / 2, middle - ring / 2,
                          center.x + ring / 2, middle + ring / 2},
                         brush);
    }
    // What it is, and when it is paused or failed, a second line.
    PCWSTR status = state == kProgressError    ? Tr(L"Error", L"Erro")
                    : state == kProgressPaused ? Tr(L"Paused", L"Pausado")
                                               : L"";
    PCWSTR name = copy ? Tr(L"Copying files", L"Copiando arquivos")
                       : Tr(L"Downloading", L"Baixando");
    const float textLeft = icon.right + std::round(14 * s);
    const float textRight = center.x - ring / 2 - std::round(12 * s);
    const float line = std::round(24 * s);
    const float top = *status ? middle - line : middle - line / 2;
    brush->SetColor(Fg(0.95f * contents));
    target->DrawText(name, (UINT32)wcslen(name),
                     m_activityFormats[kAfTitle].get(),
                     {textLeft, top, textRight, top + line}, brush);
    if (*status) {
        brush->SetColor(Tinted(tint, contents));
        target->DrawText(status, (UINT32)wcslen(status),
                         m_bannerTextFormat.get(),
                         {textLeft, top + line, textRight, top + line * 2},
                         brush);
    }
}

// The next event or alarm (the countdown item's): a calendar in a red
// circle or a clock in an orange one, "Next event · 14:30" over its name,
// and how long until it at the right, in the circle's color.
void Island::DrawUpcomingCard(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              float contents) {
    const bool alarm = m_countdownKind == kCountdownAlarm;
    const float s = BannerScale();
    const D2D1_RECT_F card = BannerRect();
    const float pad = std::round(16 * s);
    const float middle = card.top + std::round(kCardDownloadHeight * s) / 2;
    const D2D1_COLOR_F tint = alarm ? D2D1::ColorF(1.0f, 0.62f, 0.04f)
                                    : D2D1::ColorF(1.0f, 0.27f, 0.23f);
    const D2D1_RECT_F icon =
        DrawCardBadge(target, brush, contents, middle, tint,
                      alarm ? (WCHAR)0xE823 : kGlyphCalendar);
    // When it starts: now and the minutes until it, in Windows' own time
    // format ("Tomorrow" before it past midnight).
    SYSTEMTIME at;
    GetLocalTime(&at);
    const int minute = at.wHour * 60 + at.wMinute + m_countdownUntil;
    at.wHour = (WORD)(minute / 60 % 24);
    at.wMinute = (WORD)(minute % 60);
    at.wSecond = 0;
    WCHAR clock[32] = L"";
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &at, nullptr,
                    clock, (int)std::size(clock));
    std::wstring when =
        alarm ? Tr(L"Alarm", L"Alarme") : Tr(L"Next event", L"Próximo evento");
    when += L" \u00B7 ";
    if (minute >= 24 * 60) {
        when += Tr(L"Tomorrow", L"Amanhã");
        when += L" ";
    }
    when += clock;
    // How long until it, at the right.
    const std::wstring& until = m_countdownText;
    const float valueWidth = std::round(110 * s);
    const float valueRight = card.right - pad;
    brush->SetColor(Tinted(tint, contents));
    target->DrawText(until.c_str(), (UINT32)until.size(),
                     m_activityFormats[kAfValue].get(),
                     {valueRight - valueWidth, middle - std::round(14 * s),
                      valueRight, middle + std::round(14 * s)},
                     brush);
    const float textLeft = icon.right + std::round(14 * s);
    const float textRight = valueRight - valueWidth - std::round(8 * s);
    const float whenLine = std::round(18 * s);
    const float line = std::round(24 * s);
    const float top = middle - (whenLine + line) / 2;
    brush->SetColor(Fg(0.6f * contents));
    target->DrawText(when.c_str(), (UINT32)when.size(),
                     m_bannerTextFormat.get(),
                     {textLeft, top, textRight, top + whenLine}, brush);
    brush->SetColor(Fg(0.95f * contents));
    target->DrawText(m_countdownTitle.c_str(),
                     (UINT32)m_countdownTitle.size(),
                     m_activityFormats[kAfTitle].get(),
                     {textLeft, top + whenLine, textRight,
                      top + whenLine + line},
                     brush);
}

// A notch along the screen, for the fill across them all (see
// NotchBarPlace): where it starts (on the screen), how wide, and which.
struct NotchBarPart {
    float left;
    float width;
    int notch;
};

// The notches as one bar, from the leftmost one's start to the rightmost
// one's end (see Island::DrawFill): how far along them `self` starts, and
// their lengths together.
std::pair<float, float> NotchBarPlace(const std::vector<NotchBarPart>& parts,
                                      size_t self) {
    float before = 0;
    float total = 0;
    for (const NotchBarPart& part : parts) {
        total += part.width;
        if (part.left < parts[self].left ||
            (part.left == parts[self].left && part.notch < parts[self].notch)) {
            before += part.width;
        }
    }
    return {before, total};
}

void Island::UpdateRingPercent() {
    const int percent = BatteryPercentNow();
    if (percent != m_ringPercent) {
        m_ringPercent = percent;
        StartAnimating();
    }
}

// A pill's edge from the middle of its top, clockwise.
winrt::com_ptr<ID2D1PathGeometry> RingGeometry(ID2D1Factory* factory,
                                               const D2D1_RECT_F& rect,
                                               float radius) {
    winrt::com_ptr<ID2D1PathGeometry> path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(path.put())) ||
        FAILED(path->Open(sink.put()))) {
        return nullptr;
    }
    const float r = std::clamp(
        radius, 0.0f,
        std::min(rect.right - rect.left, rect.bottom - rect.top) / 2);
    auto corner = [&](D2D1_POINT_2F to) {
        if (r > 0.01f) {
            sink->AddArc({to, {r, r}, 0, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                          D2D1_ARC_SIZE_SMALL});
        } else {
            sink->AddLine(to);
        }
    };
    const float middle = (rect.left + rect.right) / 2;
    sink->BeginFigure({middle, rect.top}, D2D1_FIGURE_BEGIN_HOLLOW);
    sink->AddLine({rect.right - r, rect.top});
    corner({rect.right, rect.top + r});
    sink->AddLine({rect.right, rect.bottom - r});
    corner({rect.right - r, rect.bottom});
    sink->AddLine({rect.left + r, rect.bottom});
    corner({rect.left, rect.bottom - r});
    sink->AddLine({rect.left, rect.top + r});
    corner({rect.left + r, rect.top});
    sink->AddLine({middle, rect.top});
    sink->EndFigure(D2D1_FIGURE_END_OPEN);
    return SUCCEEDED(sink->Close()) ? path : nullptr;
}

// The charge along the edge, as a dash as long as its share of the edge: a
// pill's from the middle of its top, a notch's from its left end.
void Island::DrawBatteryRing(ID2D1RenderTarget* target,
                             ID2D1SolidColorBrush* brush,
                             const D2D1_RECT_F& rect,
                             float radius,
                             ID2D1PathGeometry* notchLine,
                             float amount) {
    const float width = std::max(1.5f, 2 * m_scale);
    const std::array<float, 8> key{
        rect.left, rect.top, rect.right, rect.bottom, radius,
        notchLine ? m_notchShapeKey[5] : -1.0f, width, (float)m_ringPercent};
    if (key != m_ringKey) {
        m_ringKey = key;
        m_ringStyle = nullptr;
        m_ringShape = nullptr;
        if (!notchLine) {
            const float inset = width / 2;
            m_ringShape = RingGeometry(
                m_d2d.get(),
                {rect.left + inset, rect.top + inset, rect.right - inset,
                 rect.bottom - inset},
                radius - inset);
        }
        FLOAT length = 0;
        ID2D1Geometry* shape = notchLine
                                   ? static_cast<ID2D1Geometry*>(notchLine)
                                   : m_ringShape.get();
        if (shape && SUCCEEDED(shape->ComputeLength(nullptr, &length)) &&
            length > 0) {
            // (In stroke widths.)
            const FLOAT dashes[] = {
                std::max(0.01f, length * m_ringPercent / 100 / width),
                length / width + 1};
            m_d2d->CreateStrokeStyle(
                D2D1::StrokeStyleProperties(
                    D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                    D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND, 10.0f,
                    D2D1_DASH_STYLE_CUSTOM, 0.0f),
                dashes, 2, m_ringStyle.put());
        }
    }
    if (!m_ringStyle) {
        return;
    }
    brush->SetColor(m_ringPercent > 40
                        ? D2D1::ColorF(0.19f, 0.82f, 0.35f, amount)
                    : m_ringPercent >= 20
                        ? D2D1::ColorF(1.0f, 0.84f, 0.04f, amount)
                        : D2D1::ColorF(1.0f, 0.27f, 0.23f, amount));
    target->DrawGeometry(notchLine ? static_cast<ID2D1Geometry*>(notchLine)
                                   : m_ringShape.get(),
                         brush, width, m_ringStyle.get());
}

void Island::DrawFill(ID2D1RenderTarget* target,
                      ID2D1SolidColorBrush* brush,
                      const D2D1_RECT_F& rect,
                      float radius,
                      ID2D1Geometry* notch,
                      float opacity,
                      bool asLine) {
    // (In the pill's own shape, a notch's too; the pill's made again only
    // when it changes, the layer Direct2D's own.)
    ID2D1Geometry* shape = notch;
    if (!shape) {
        const D2D1_ROUNDED_RECT rounded{rect, radius, radius};
        if (!m_fillShape ||
            memcmp(&rounded, &m_fillShapeRect, sizeof(rounded)) != 0) {
            m_fillShape = nullptr;
            if (FAILED(m_d2d->CreateRoundedRectangleGeometry(
                    rounded, m_fillShape.put()))) {
                return;
            }
            m_fillShapeRect = rounded;
        }
        shape = m_fillShape.get();
    }
    target->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), shape),
                      nullptr);
    // Its length as drawn; the notches are one bar from the leftmost one's
    // start to the rightmost one's end: their lengths together, and how far
    // along them this one starts (in their expanded sizes).
    const float own =
        m_vertical ? rect.bottom - rect.top : rect.right - rect.left;
    float length = own;
    float before = 0;
    float total = own;
    if (m_notch >= 0 && !m_vertical && m_pill.right - m_pill.left >= 1) {
        // (Along the minimized line: the lines shown are the bar, each as
        // long as it is (one alone, the whole of it), not the notches'
        // expanded sizes, which filled a line far too early.)
        length = asLine ? own : m_pill.right - m_pill.left;
        std::vector<NotchBarPart> parts;
        size_t self = 0;
        for (const Island* other : NotchSet()) {
            if (asLine && other != this && !other->LineOpens()) {
                continue;
            }
            if (other == this) {
                self = parts.size();
            }
            const float width =
                asLine ? own : other->m_pill.right - other->m_pill.left;
            parts.push_back({other->m_position.x + other->m_pill.left, width,
                             other->m_notch});
        }
        std::tie(before, total) = NotchBarPlace(parts, self);
    }
    // A notch's whole shape, its curves flaring out at the top (its
    // shoulders) beyond `rect`: a stretch reaching an end of it reaches
    // into them, so the fill follows its curves. (At a screen's side, its
    // curve goes down that side below `rect`: each stretch goes down to the
    // shape's bottom.)
    D2D1_RECT_F bounds = rect;
    if (notch) {
        notch->GetBounds(nullptr, &bounds);
    }
    // A stretch of the whole bar (from its start), in this one.
    auto span = [&](float from, float to) {
        const float a = std::clamp((from - before) * own / length, 0.0f, own);
        const float b = std::clamp((to - before) * own / length, 0.0f, own);
        if (m_vertical) {
            return D2D1_RECT_F{rect.left, rect.top + a, rect.right, rect.top + b};
        }
        D2D1_RECT_F stretch{rect.left + a, rect.top, rect.left + b,
                            std::max(rect.bottom, bounds.bottom)};
        if (a <= 0.5f && b > a) {
            stretch.left = std::min(stretch.left, bounds.left);
        }
        if (b >= own - 0.5f && b > a) {
            stretch.right = std::max(stretch.right, bounds.right);
        }
        return stretch;
    };
    const float filled = total * (float)std::clamp(m_fillShown, 0.0, 1.0);
    const double now = NowSeconds();
    const float sc = m_scale;
    // (The timer's is always the plain one: still, drawn only as it moves.)
    const int style =
        m_fillTimer ? kFillStyleSimple : g_settings.islandFillStyle;
    // An error: a short shake as it comes.
    D2D1_MATRIX_3X2_F transform;
    target->GetTransform(&transform);
    if (m_fillState == kProgressError && now - m_fillStateAt < 0.6) {
        const double t = now - m_fillStateAt;
        const float shake = (float)(std::sin(t * 55) * (1 - t / 0.6)) *
                            std::round(4 * sc);
        target->SetTransform(D2D1::Matrix3x2F::Translation(shake, 0) *
                             transform);
    }
    // Paused: it breathes. The timer's, paused, is fainter and still; ended,
    // it pulses softly for a few seconds.
    const float breath =
        m_fillTimer == kTimerFillPaused
            ? 0.5f
        : m_fillTimer == kTimerFillDone
            ? TimerFillPulse(now - g_timerEnd.at)
        : m_fillState == kProgressPaused && m_fillEnd == kFillEndNone
            ? 0.65f + 0.35f * (float)(0.5 + 0.5 * std::cos(now * 3.2))
            : 1.0f;
    // From its start: the left lying down, the top upright.
    const D2D1_RECT_F part = span(0, filled);
    const D2D1_COLOR_F color = m_fillTimer ? m_timerFillColor : m_fillColor;
    const D2D1_COLOR_F light{color.r + (1 - color.r) * 0.6f,
                             color.g + (1 - color.g) * 0.6f,
                             color.b + (1 - color.b) * 0.6f, 1};
    // Its front (where the filled part ends) in this one, lying down.
    const bool frontHere = !m_vertical && part.right > part.left + 0.5f &&
                           part.right < rect.right - 0.5f;
    const float middle = (rect.top + rect.bottom) / 2;
    const float tall = rect.bottom - rect.top;
    brush->SetColor({color.r, color.g, color.b, 0.35f * opacity * breath});
    winrt::com_ptr<ID2D1PathGeometry> wave;
    if (style == kFillStyleLiquid && frontHere &&
        SUCCEEDED(m_d2d->CreatePathGeometry(wave.put()))) {
        // A liquid's front: a wave going down it, moving.
        winrt::com_ptr<ID2D1GeometrySink> sink;
        if (SUCCEEDED(wave->Open(sink.put()))) {
            const float amplitude =
                std::min(std::round(3 * sc), (part.right - part.left) / 2);
            const int steps = 12;
            sink->BeginFigure({part.left, part.top},
                              D2D1_FIGURE_BEGIN_FILLED);
            for (int k = 0; k <= steps; k++) {
                const float y =
                    part.top + (part.bottom - part.top) * k / steps;
                const float x =
                    part.right - amplitude +
                    amplitude * (float)std::sin(k * 2 * kPi / steps * 0.9 +
                                                now * 3.5);
                sink->AddLine({x, y});
            }
            sink->AddLine({part.left, part.bottom});
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            sink->Close();
            target->FillGeometry(wave.get(), brush);
        }
    } else {
        target->FillRectangle(part, brush);
    }
    // A solid line along its edge, like an app's progress under its taskbar
    // button: at the bottom lying down, on the side facing the screen
    // upright.
    const float thickness = std::max(2.0f, std::round(3 * sc));
    auto line = [&](const D2D1_RECT_F& stretch) {
        return !m_vertical ? D2D1_RECT_F{stretch.left, rect.bottom - thickness,
                                         stretch.right, rect.bottom}
               : g_islandPlace.x < 0.5
                   ? D2D1_RECT_F{rect.right - thickness, stretch.top,
                                 rect.right, stretch.bottom}
                   : D2D1_RECT_F{rect.left, stretch.top, rect.left + thickness,
                                 stretch.bottom};
    };
    // (On a notch, along its outline instead, down its curves too: the
    // stroke's inner half, kept by the shape's layer, in the stretch.)
    ID2D1Geometry* const outline =
        !m_vertical && !asLine && notch && notch == m_notchFill.get()
            ? m_notchLine.get()
            : nullptr;
    auto drawLine = [&](const D2D1_RECT_F& stretch) {
        if (!outline) {
            target->FillRectangle(line(stretch), brush);
            return;
        }
        target->PushAxisAlignedClip(stretch, D2D1_ANTIALIAS_MODE_ALIASED);
        target->DrawGeometry(outline, brush, 2 * thickness);
        target->PopAxisAlignedClip();
    };
    brush->SetColor({color.r, color.g, color.b, 0.95f * opacity * breath});
    if (!m_fillUnknown) {
        drawLine(part);
    }
    // Liquid: small bubbles rising in what's filled.
    if (style == kFillStyleLiquid && !m_vertical &&
        part.right - part.left > std::round(12 * sc)) {
        for (int k = 0; k < 6; k++) {
            const double seed = k * 0.618;
            const double period = 2.2 + k * 0.37;
            const double phase = std::fmod(now / period + seed, 1.0);
            const float x =
                part.left + (float)std::fmod(seed * 7.3 + 0.13, 1.0) *
                                (part.right - part.left);
            const float y = rect.bottom - tall * (float)phase;
            const float radius =
                (1.2f + (float)std::fmod(seed * 3.1, 1.0) * 1.3f) * sc;
            brush->SetColor(
                {light.r, light.g, light.b,
                 0.45f * (1 - (float)phase) * opacity * breath});
            target->FillEllipse({{x, y}, radius, radius}, brush);
        }
    }
    // Glow: a light at its front, particles left behind it.
    if (style == kFillStyleGlow && frontHere) {
        // (Its brush made again only for another color; moved, sized and
        // dimmed each frame. Kept for the island's own drawing target.)
        const bool own = target == m_canvas.target.get();
        winrt::com_ptr<ID2D1RadialGradientBrush> made;
        ID2D1RadialGradientBrush* glow = own ? m_fillGlow.get() : nullptr;
        if (!glow || memcmp(&light, &m_fillGlowColor, sizeof(light)) != 0) {
            const D2D1_GRADIENT_STOP stops[] = {
                {0, {light.r, light.g, light.b, 0.6f}},
                {1, {light.r, light.g, light.b, 0}}};
            winrt::com_ptr<ID2D1GradientStopCollection> collection;
            if (SUCCEEDED(target->CreateGradientStopCollection(
                    stops, 2, collection.put())) &&
                SUCCEEDED(target->CreateRadialGradientBrush(
                    D2D1::RadialGradientBrushProperties({0, 0}, {0, 0}, 1, 1),
                    collection.get(), made.put()))) {
                glow = made.get();
                if (own) {
                    m_fillGlow = made;
                    m_fillGlowColor = light;
                }
            } else {
                glow = nullptr;
            }
        }
        if (glow) {
            glow->SetCenter({part.right, middle});
            glow->SetRadiusX(tall * 0.9f);
            glow->SetRadiusY(tall * 0.7f);
            glow->SetOpacity(opacity * breath);
            target->FillEllipse({{part.right, middle}, tall * 0.9f, tall * 0.7f},
                                glow);
        }
        for (int k = 0; k < 7; k++) {
            const double phase = std::fmod(now / 1.1 + k * 0.143, 1.0);
            const float x = part.right - (float)phase * tall * 2.2f;
            if (x <= part.left) {
                continue;
            }
            const float y =
                middle + (float)std::sin(k * 2.1 + now * 2) * tall * 0.25f;
            brush->SetColor({light.r, light.g, light.b,
                             0.6f * (1 - (float)phase) * opacity * breath});
            target->FillEllipse({{x, y}, 1.4f * sc, 1.4f * sc}, brush);
        }
    }
    // A light band of its color sliding along what's filled (along all the
    // notches as one), every 1.6 seconds: with the simple look, or how far
    // isn't known (the line goes with it then).
    if (m_fillEnd == kFillEndNone &&
        (m_fillUnknown ||
         (style == kFillStyleSimple && m_fillState == kProgressNormal))) {
        const float phase = (float)std::fmod(now / 1.6, 1.0);
        const float band = std::max(filled * 0.3f, std::round(24 * sc));
        const float at = -band + (filled + band) * phase;
        const D2D1_RECT_F stretch =
            span(std::max(at, 0.0f), std::min(at + band, filled));
        if (m_fillUnknown) {
            brush->SetColor({color.r, color.g, color.b, 0.95f * opacity});
            drawLine(stretch);
        }
        brush->SetColor({light.r, light.g, light.b, 0.3f * opacity});
        target->FillRectangle(stretch, brush);
    }
    // Done: a flash over it all, and a check drawn in its middle (the
    // middle of all the notches as one).
    if (m_fillEnd == kFillEndDone) {
        const double t = now - m_fillEndAt;
        if (t < 0.45) {
            brush->SetColor({light.r, light.g, light.b,
                             0.55f * (float)(1 - t / 0.45) * opacity});
            target->FillRectangle(bounds, brush);
        }
        const D2D1_RECT_F mid = span(total / 2, total / 2);
        const bool hereMiddle = !m_vertical
                                    ? mid.left > rect.left && mid.left < rect.right
                                    : true;
        if (hereMiddle) {
            const float cx = !m_vertical ? mid.left : (rect.left + rect.right) / 2;
            const float cy = middle;
            const float drawn = (float)std::clamp(t / 0.35, 0.0, 1.0);
            const float fade =
                t < 0.8 ? 1.0f : (float)std::max(0.0, 1 - (t - 0.8) / 0.5);
            const D2D1_POINT_2F a{cx - 6 * sc, cy};
            const D2D1_POINT_2F b{cx - 2 * sc, cy + 4 * sc};
            const D2D1_POINT_2F c{cx + 6 * sc, cy - 5 * sc};
            const float first = std::min(drawn * 2, 1.0f);
            const float second = std::max(drawn * 2 - 1, 0.0f);
            brush->SetColor(D2D1::ColorF(1, 1, 1, fade * opacity));
            const float width = std::max(2.0f, std::round(2.5f * sc));
            target->DrawLine(a, {a.x + (b.x - a.x) * first,
                                 a.y + (b.y - a.y) * first},
                             brush, width);
            if (second > 0) {
                target->DrawLine(b, {b.x + (c.x - b.x) * second,
                                     b.y + (c.y - b.y) * second},
                                 brush, width);
            }
        }
    }
    target->SetTransform(transform);
    target->PopLayer();
}

// The loudest peak of the meters now; the ones that fail are let go.
float LoudestMeter(
    std::vector<winrt::com_ptr<IAudioMeterInformation>>& meters) {
    float loudest = 0;
    std::erase_if(meters, [&](const auto& meter) {
        float level = 0;
        if (FAILED(meter->GetPeakValue(&level))) {
            return true;
        }
        loudest = std::max(loudest, level);
        return false;
    });
    return loudest;
}

// An audio session's peak now (0 when it has no meter or it fails).
float SessionPeak(IAudioSessionControl* control) {
    winrt::com_ptr<IAudioMeterInformation> meter;
    float peak = 0;
    if (FAILED(control->QueryInterface(kIID_IAudioMeterInformation,
                                       meter.put_void())) ||
        FAILED(meter->GetPeakValue(&peak))) {
        return 0;
    }
    return peak;
}

// Each second while the visualizer is on: some sound on the output (its
// peak), kept a few seconds after it goes quiet (between tracks), so the
// bars come with any app's sound.
void Island::CheckAudioPlaying() {
    // (Also for what's playing on the minimized line, see MusicLineWanted.)
    if (!g_settings.islandVisualizer && !MusicLineWanted(true)) {
        m_audioPlaying = false;
        m_vizListPlaying = false;
        m_vizListMeters.clear();
        return;
    }
    if (!m_vizMeter && m_devices) {
        winrt::com_ptr<IMMDevice> device;
        if (SUCCEEDED(m_devices->GetDefaultAudioEndpoint(eRender, eMultimedia,
                                                         device.put()))) {
            device->Activate(kIID_IAudioMeterInformation, CLSCTX_ALL, nullptr,
                             m_vizMeter.put_void());
        }
    }
    float peak = 0;
    if (m_vizMeter && FAILED(m_vizMeter->GetPeakValue(&peak))) {
        m_vizMeter = nullptr;
    }
    const double now = NowSeconds();
    if (peak > kVizSilentPeak) {
        m_audioHeardAt = now;
    }
    const bool playing = now - m_audioHeardAt < 3;
    // The chosen apps (VizApps): one of them heard, their sessions
    // looked for again every few seconds (one may have come since).
    bool listPlaying = false;
    if (VizAppsChosen()) {
        if (now >= m_vizListLookAt) {
            m_vizListLookAt = now + 3;
            m_vizListMeters.clear();
            for (const auto& app : VizApps()) {
                if (!app.off) {
                    for (auto& meter : FindSessionMeters(app.appId)) {
                        m_vizListMeters.push_back(std::move(meter));
                    }
                }
            }
        }
        const float listPeak = LoudestMeter(m_vizListMeters);
        if (listPeak > kVizSilentPeak) {
            m_vizListHeardAt = now;
        }
        listPlaying = now - m_vizListHeardAt < 3;
    } else {
        m_vizListMeters.clear();
    }
    if (playing != m_audioPlaying || listPlaying != m_vizListPlaying) {
        m_audioPlaying = playing;
        m_vizListPlaying = listPlaying;
        Relayout();
    }
    NoteHeardApps(now);
    // The playing app's sessions, looked for here rather than in a frame:
    // for another app, and every few seconds while none of them is heard
    // (a session that came since, like a browser's for another tab).
    if (m_vizRunning &&
        (m_mediaShown.appId != m_vizApp ||
         (now >= m_vizLookAt && now - m_vizSessionHeardAt > 1))) {
        m_vizApp = m_mediaShown.appId;
        m_vizLookAt = now + 3;
        m_vizSessionMeters = FindSessionMeters(m_vizApp);
    }
}

// The battery charge's fill moves (its wave, its glow) a frame every
// kChargeFillMs, while shown (not minimized or hidden), and a paused
// download's breathing; a download going on every frame (see
// AnimationFrame).
void Island::UpdateFillTimer() {
    const bool running =
        m_fillMoving && (!m_fillDownload || m_fillState == kProgressPaused) &&
        m_fillAmount > 0.01 && !m_minimized && !m_away;
    if (running == m_chargeFillRunning) {
        return;
    }
    m_chargeFillRunning = running;
    if (running) {
        SetTimer(m_hwnd, kChargeFillTimerId, kChargeFillMs, nullptr);
    } else {
        KillTimer(m_hwnd, kChargeFillTimerId);
    }
}

// Its bars moving each frame (see AnimationFrame) while they're on the pill
// (something playing) and it's seen (not minimized, nor away over a
// full-screen app): no event tells the sound's level, so only then.
void Island::UpdateVisualizerTimer() {
    bool shown = false;
    if (!m_away && !m_minimized) {
        for (const auto& slot : m_slots) {
            shown = shown || slot.item == IslandItem::Visualizer;
        }
    }
    // (And on the minimized line's small pill, see MusicLineWanted.)
    shown = shown || (!m_away && m_hiddenMusic && m_hiddenClock > 0.001);
    if (shown == m_vizRunning) {
        return;
    }
    m_vizRunning = shown;
    if (shown) {
        m_vizClock = 0;
        StartAnimating();
    } else {
        m_vizSessionMeters.clear();
        m_vizApp.clear();
        m_vizLevels = {};
        m_vizTargets = {};
        m_vizHistory = {};
        m_vizKick = 0;
        m_vizFast = m_vizSlow = 0;
    }
}

// The dragon's eyes (islandEyes, see EyesState). The frames run only while
// something moves (StepEyes says so, see AnimationFrame); this timer, every
// kEyesWatchMs, only looks whether the mouse came near or a blink or a glance
// is due, and wakes them for it. It runs only while the eyes are on the pill
// and seen (not minimized, nor away over a full-screen app, nor with the
// animations off), and it's gone with them.
const IslandSlot* Island::EyesSlot() const {
    for (const auto& slot : m_slots) {
        if (slot.item == IslandItem::Eyes) {
            return &slot;
        }
    }
    return nullptr;
}

// What excites them: a notification waiting unseen, or a banner.
bool Island::EyesAlerted() const {
    return m_unseen || m_bannerAmount > 0.5;
}

// What the eyes see now: the mouse, from each of them.
EyesView Island::EyesLook(const IslandSlot& slot) const {
    EyesView view;
    POINT cursor{};
    if (!GetCursorPos(&cursor) || !ScreenToClient(m_hwnd, &cursor)) {
        return view;
    }
    const EyeShape& shape = ChosenEyeShape();
    const float unit = EyesUnit(slot.rect, shape);
    const float middleX = (slot.rect.left + slot.rect.right) / 2;
    const float middleY = (slot.rect.top + slot.rect.bottom) / 2;
    const double away = std::hypot((double)cursor.x - middleX,
                                   (double)cursor.y - middleY);
    const double radius = std::clamp(kEyesRadius * (double)m_scale,
                                     kEyesRadiusMin, kEyesRadiusMax);
    if (away > radius) {
        return view;
    }
    view.nearby = true;
    view.distance = away / m_scale;
    view.closeness = std::clamp(1 - away / radius, 0.0, 1.0);
    for (int e = 0; e < 2; e++) {
        const float x =
            middleX + (e == 0 ? -1.0f : 1.0f) * (shape.rx + 4) * unit;
        view.dx[e] = cursor.x - x;
        view.dy[e] = cursor.y - middleY;
    }
    return view;
}

void Island::UpdateEyesTimer() {
    const bool shown = m_hwnd && !m_away && !m_minimized && !m_barHidden &&
                       AnimationLevel() < 2 && EyesSlot();
    if (shown == m_eyesRunning) {
        return;
    }
    m_eyesRunning = shown;
    // (Shown again, they start anew: open, looking ahead, nothing waiting to
    // excite them but what comes now.)
    m_eyes.Reset();
    if (shown) {
        m_eyesNotified = EyesAlerted();
        m_eyesMoving = true;
        m_eyesSince = kEyesFrameSeconds;
        SetTimer(m_hwnd, kEyesTimerId, kEyesWatchMs, nullptr);
        StartAnimating();
    } else {
        m_eyesMoving = false;
        if (m_hwnd) {
            KillTimer(m_hwnd, kEyesTimerId);
        }
    }
}

// A step of the eyes every frame they're awake (see AnimationFrame), at most
// kEyesFrameSeconds apart: true while something moves, so the frames go on.
bool Island::StepEyes(double dt) {
    m_eyesSince += dt;
    if (m_eyesSince < kEyesFrameSeconds) {
        return m_eyesMoving;
    }
    const double elapsed = std::min(m_eyesSince, 0.1);
    m_eyesSince = 0;
    const IslandSlot* slot = EyesSlot();
    if (!slot) {
        m_eyesMoving = false;
        return false;
    }
    EyesView view = EyesLook(*slot);
    const bool alerted = EyesAlerted();
    view.excite = alerted && !m_eyesNotified;
    m_eyesNotified = alerted;
    m_eyesMoving =
        m_eyes.Step(NowSeconds(), elapsed, view, ChosenEyeShape());
    return m_eyesMoving;
}

void Island::OnEyesTimer() {
    const IslandSlot* slot = m_eyesRunning ? EyesSlot() : nullptr;
    if (!slot) {
        return;
    }
    if (m_eyesMoving) {
        // (The frames look after them; woken again if they somehow stopped.)
        if (!Animating()) {
            StartAnimating();
        }
        return;
    }
    bool wake = m_eyes.Due(NowSeconds()) || EyesAlerted() != m_eyesNotified;
    POINT cursor{};
    if (!wake && GetCursorPos(&cursor) &&
        (cursor.x != m_eyesCursor.x || cursor.y != m_eyesCursor.y)) {
        // The mouse moved: only matters near them (or just away from them,
        // the pupils going back to the middle).
        m_eyesCursor = cursor;
        wake = m_eyes.WasNear() || EyesLook(*slot).nearby;
    }
    if (wake) {
        m_eyesMoving = true;
        m_eyesSince = kEyesFrameSeconds;
        StartAnimating();
    }
}

// A click on them: a blink.
void Island::BlinkEyes() {
    if (!m_eyesRunning) {
        return;
    }
    m_eyes.Blink();
    m_eyesMoving = true;
    m_eyesSince = kEyesFrameSeconds;
    StartAnimating();
}

// The duplicate wrapped in Toothless' head (islandToothlessEyes, see
// EyesState): the same as the plain dragon's eyes above, apart from always
// looking for IslandItem::ToothlessEyes and running its own timer, so it
// blinks and glances on its own, independently of the plain eyes.
const IslandSlot* Island::ToothlessEyesSlot() const {
    for (const auto& slot : m_slots) {
        if (slot.item == IslandItem::ToothlessEyes) {
            return &slot;
        }
    }
    return nullptr;
}

bool Island::ToothlessEyesAlerted() const {
    return m_unseen || m_bannerAmount > 0.5;
}

EyesView Island::ToothlessEyesLook(const IslandSlot& slot) const {
    EyesView view;
    POINT cursor{};
    if (!GetCursorPos(&cursor) || !ScreenToClient(m_hwnd, &cursor)) {
        return view;
    }
    const float middleX = (slot.rect.left + slot.rect.right) / 2;
    const float middleY = (slot.rect.top + slot.rect.bottom) / 2;
    const double away = std::hypot((double)cursor.x - middleX,
                                   (double)cursor.y - middleY);
    const double radius = std::clamp(kEyesRadius * (double)m_scale,
                                     kEyesRadiusMin, kEyesRadiusMax);
    if (away > radius) {
        return view;
    }
    view.nearby = true;
    view.distance = away / m_scale;
    view.closeness = std::clamp(1 - away / radius, 0.0, 1.0);
    // Each eye looks from its own place in the head's sockets (see
    // DrawToothlessHead), not from side by side in the slot's middle.
    for (int e = 0; e < 2; e++) {
        const D2D1_POINT_2F eye = ToothlessEyeCenter(slot.rect, e);
        view.dx[e] = cursor.x - eye.x;
        view.dy[e] = cursor.y - eye.y;
    }
    return view;
}

void Island::UpdateToothlessEyesTimer() {
    const bool shown = m_hwnd && !m_away && !m_minimized && !m_barHidden &&
                       AnimationLevel() < 2 && ToothlessEyesSlot();
    if (shown == m_toothlessEyesRunning) {
        return;
    }
    m_toothlessEyesRunning = shown;
    m_toothlessEyes.Reset();
    if (shown) {
        m_toothlessEyesNotified = ToothlessEyesAlerted();
        m_toothlessEyesMoving = true;
        m_toothlessEyesSince = kEyesFrameSeconds;
        SetTimer(m_hwnd, kToothlessEyesTimerId, kEyesWatchMs, nullptr);
        StartAnimating();
    } else {
        m_toothlessEyesMoving = false;
        if (m_hwnd) {
            KillTimer(m_hwnd, kToothlessEyesTimerId);
        }
    }
}

bool Island::StepToothlessEyes(double dt) {
    m_toothlessEyesSince += dt;
    if (m_toothlessEyesSince < kEyesFrameSeconds) {
        return m_toothlessEyesMoving;
    }
    const double elapsed = std::min(m_toothlessEyesSince, 0.1);
    m_toothlessEyesSince = 0;
    const IslandSlot* slot = ToothlessEyesSlot();
    if (!slot) {
        m_toothlessEyesMoving = false;
        return false;
    }
    EyesView view = ToothlessEyesLook(*slot);
    const bool alerted = ToothlessEyesAlerted();
    view.excite = alerted && !m_toothlessEyesNotified;
    m_toothlessEyesNotified = alerted;
    m_toothlessEyesMoving =
        m_toothlessEyes.Step(NowSeconds(), elapsed, view, kEyeShapes[0]);
    return m_toothlessEyesMoving;
}

void Island::OnToothlessEyesTimer() {
    const IslandSlot* slot =
        m_toothlessEyesRunning ? ToothlessEyesSlot() : nullptr;
    if (!slot) {
        return;
    }
    if (m_toothlessEyesMoving) {
        if (!Animating()) {
            StartAnimating();
        }
        return;
    }
    bool wake = m_toothlessEyes.Due(NowSeconds()) ||
                ToothlessEyesAlerted() != m_toothlessEyesNotified;
    POINT cursor{};
    if (!wake && GetCursorPos(&cursor) &&
        (cursor.x != m_toothlessEyesCursor.x ||
         cursor.y != m_toothlessEyesCursor.y)) {
        m_toothlessEyesCursor = cursor;
        wake = m_toothlessEyes.WasNear() || ToothlessEyesLook(*slot).nearby;
    }
    if (wake) {
        m_toothlessEyesMoving = true;
        m_toothlessEyesSince = kEyesFrameSeconds;
        StartAnimating();
    }
}

// A click on them: a blink.
void Island::BlinkToothlessEyes() {
    if (!m_toothlessEyesRunning) {
        return;
    }
    m_toothlessEyes.Blink();
    m_toothlessEyesMoving = true;
    m_toothlessEyesSince = kEyesFrameSeconds;
    StartAnimating();
}

// The eyes of Toothless' pet (islandToothlessPet), following the mouse the
// way the plain eyes do (see EyesLook and StepEyes): a pet's own look
// (PetAnim::eyeX, eyeY) goes where its mood and its acts look, and only
// follows the mouse as its own timer paces it; these have their own state
// (EyesState), their own watch timer and the same radius, so they look at
// the mouse as soon as it comes near, with the pill idle or not. Only their pupils are used (the pet keeps its blinks, its
// lids and its moods), as much as the mouse is near: PetAnim::gazeWeight,
// see ToothlessPetEyes.
bool Island::ToothlessPetGazeWanted() const {
    return ToothlessPetShown() && g_settings.islandToothlessPetFollow &&
           AnimationLevel() < 2;
}

const IslandSlot* Island::ToothlessPetSlot() const {
    for (const auto& slot : m_slots) {
        if (slot.item == IslandItem::ToothlessPet) {
            return &slot;
        }
    }
    return nullptr;
}

// What the pet's eyes see now: the mouse, from each of them, as they are on
// the pill (DrawToothlessPetEyes; the head fading in over them looks the
// same way).
EyesView Island::ToothlessPetEyesLook(const IslandSlot& slot) const {
    EyesView view;
    POINT cursor{};
    if (!GetCursorPos(&cursor) || !ScreenToClient(m_hwnd, &cursor)) {
        return view;
    }
    const EyeShape& shape = kEyeShapes[0];
    const float unit = EyesUnit(slot.rect, shape);
    const float middleX = (slot.rect.left + slot.rect.right) / 2;
    const float middleY = (slot.rect.top + slot.rect.bottom) / 2;
    const double away = std::hypot((double)cursor.x - middleX,
                                   (double)cursor.y - middleY);
    const double radius = std::clamp(kEyesRadius * (double)m_scale,
                                     kEyesRadiusMin, kEyesRadiusMax);
    if (away > radius) {
        return view;
    }
    view.nearby = true;
    view.distance = away / m_scale;
    view.closeness = std::clamp(1 - away / radius, 0.0, 1.0);
    for (int e = 0; e < 2; e++) {
        const float x =
            middleX + (e == 0 ? -1.0f : 1.0f) * (shape.rx + 4) * unit;
        view.dx[e] = cursor.x - x;
        view.dy[e] = cursor.y - middleY;
    }
    return view;
}

void Island::UpdateToothlessPetEyesTimer() {
    const bool wanted = m_hwnd && ToothlessPetGazeWanted();
    if (wanted == m_toothlessPetEyesRunning) {
        return;
    }
    m_toothlessPetEyesRunning = wanted;
    // (Shown again, they start anew: looking ahead, the pet's own look.)
    m_toothlessPetEyes.Reset();
    m_petToothless.gazeWeight = 0;
    m_toothlessPetGazeSeen = 0;
    if (wanted) {
        m_toothlessPetEyesMoving = true;
        m_toothlessPetEyesSince = kEyesFrameSeconds;
        SetTimer(m_hwnd, kToothlessPetEyesTimerId, kEyesWatchMs, nullptr);
        StartAnimating();
    } else {
        m_toothlessPetEyesMoving = false;
        if (m_hwnd) {
            KillTimer(m_hwnd, kToothlessPetEyesTimerId);
        }
    }
}

// A step of the pupils every frame they're awake (see AnimationFrame), at
// most kEyesFrameSeconds apart: true while something moves, so the frames go
// on. The pet's picture (the island's key, see m_petPicture) is a new one
// when they moved enough to see, so only where the pet is drawn again.
bool Island::StepToothlessPetEyes(double dt) {
    m_toothlessPetEyesSince += dt;
    if (m_toothlessPetEyesSince < kEyesFrameSeconds) {
        return m_toothlessPetEyesMoving;
    }
    const double elapsed = std::min(m_toothlessPetEyesSince, 0.1);
    m_toothlessPetEyesSince = 0;
    const IslandSlot* slot = ToothlessPetSlot();
    if (!slot) {
        m_toothlessPetEyesMoving = false;
        return false;
    }
    const EyesView view = ToothlessPetEyesLook(*slot);
    // Only step the dragon eyes state if the mouse is nearby or we were just
    // nearby (to let the pupils spring back to center). Otherwise, let them
    // stay in their current state.
    if (view.nearby || m_toothlessPetEyes.WasNear()) {
        bool moving = m_toothlessPetEyes.Step(NowSeconds(), elapsed, view,
                                              kEyeShapes[0]);
        // The mouse takes their look while it's near, not while she sleeps (her
        // eyes are shut, and Zzz's own look is down).
        const float want =
            view.nearby && m_petMinds[kPetToothless].mood != PetMood::Sleep ? 1.0f : 0.0f;
        PetAnim& pet = m_petToothless;
        // TEMPORARY: Disable follow to test if this is the issue
        pet.gazeWeight = 0;
        // pet.gazeWeight += (want - pet.gazeWeight) *
        //                   (1 - (float)std::exp(-elapsed * 14));
        if (std::fabs(want - pet.gazeWeight) < 0.01f) {
            pet.gazeWeight = want;
        } else {
            moving = true;
        }
        // Only update gazeX/Y when the dragon eyes state was actually stepped
        // (i.e., when view.nearby is true or we were just nearby)
        long long seen = (long long)std::lround(pet.gazeWeight * 20);
        for (int e = 0; e < 2; e++) {
            pet.gazeX[e] = m_toothlessPetEyes.pupilX[e];
            pet.gazeY[e] = m_toothlessPetEyes.pupilY[e];
            seen = seen * 31 + (long long)std::lround(pet.gazeX[e] * 8);
            seen = seen * 31 + (long long)std::lround(pet.gazeY[e] * 8);
        }
        if (seen != m_toothlessPetGazeSeen) {
            m_toothlessPetGazeSeen = seen;
            m_petPicture++;
            m_petPictureAt = NowSeconds();
        }
        m_toothlessPetEyesMoving = moving;
        return moving;
    } else {
        // Mouse is far away and we weren't just nearby: decay gazeWeight to 0
        // and reset gazeX/Y to center (don't let them track the mouse)
        PetAnim& pet = m_petToothless;
        pet.gazeWeight += (0.0f - pet.gazeWeight) *
                          (1 - (float)std::exp(-elapsed * 14));
        if (std::fabs(pet.gazeWeight) < 0.01f) {
            pet.gazeWeight = 0;
        }
        // When gazeWeight is low, reset gaze to center so the eyes don't follow
        // the mouse direction from when it was last nearby
        if (pet.gazeWeight < 0.1f) {
            for (int e = 0; e < 2; e++) {
                pet.gazeX[e] = 0;
                pet.gazeY[e] = 0;
            }
        }
        m_toothlessPetEyesMoving = std::fabs(pet.gazeWeight) > 0.01f;
        return m_toothlessPetEyesMoving;
    }
}

// Every kEyesWatchMs: only looks whether the mouse came near (or just left
// them, the pupils going back), and wakes them for it.
void Island::OnToothlessPetEyesTimer() {
    const IslandSlot* slot =
        m_toothlessPetEyesRunning ? ToothlessPetSlot() : nullptr;
    if (!slot) {
        return;
    }
    if (m_toothlessPetEyesMoving) {
        // (The frames look after them; woken again if they somehow stopped.)
        if (!Animating()) {
            StartAnimating();
        }
        return;
    }
    POINT cursor{};
    if (GetCursorPos(&cursor) &&
        (cursor.x != m_toothlessPetEyesCursor.x ||
         cursor.y != m_toothlessPetEyesCursor.y)) {
        m_toothlessPetEyesCursor = cursor;
        const EyesView view = ToothlessPetEyesLook(*slot);
        // Only wake up if the mouse is nearby, or if we were just nearby
        // (to let the pupils spring back to center). Don't keep waking up
        // just because gazeWeight is still decaying.
        if (view.nearby || m_toothlessPetEyes.WasNear()) {
            m_toothlessPetEyesMoving = true;
            m_toothlessPetEyesSince = kEyesFrameSeconds;
            StartAnimating();
        }
    }
}

// The playing app's own sound when it's heard (its loudest audio session's
// meter: the output's mixes in every app, and a quiet track under a loud
// browser barely moved the bars), else a chosen app's (see VizApps), else
// the output's (the app paused or quiet while another plays, or its
// session not found). The bars are as high as the sound is loud (its
// level: up fast, down slowly), resting low and still when it's quiet: the
// middle one first and highest, each one beside it a moment later (like a
// wave going out from the middle), each swaying a little on its own. With
// the beat (the level jumping over its average kicks the middle up, going
// out with it) or smoothly like the iPhone's (islandVisualizerSmooth:
// softer, no kicks). The level follows the loudest of the last seconds (a
// quiet song moves them as much as a loud one), times the sensitivity
// chosen (islandVizSensitivity). The sound is read at a steady pace
// (kVizStepSeconds); the bars follow it as drawn, at most kVizFrameSeconds
// apart (a wide window drawn on a fast screen costs).
void Island::StepVisualizer(double dt) {
    m_vizClock += dt;
    // (A frame late: one reading, not all the ones missed.)
    if (m_vizClock >= kVizStepSeconds) {
        m_vizClock = std::fmod(m_vizClock, kVizStepSeconds);
        ReadVisualizerSound();
    }
    m_vizSinceShown += dt;
    if (m_vizSinceShown < kVizFrameSeconds) {
        return;
    }
    // (The rates as they were for a reading's time, for this frame's.)
    const double steps = m_vizSinceShown / kVizStepSeconds;
    m_vizSinceShown = 0;
    const bool smooth = g_settings.islandVisualizerSmooth;
    const float up = 1 - (float)std::pow(1 - (smooth ? 0.35 : 0.55), steps);
    const float down = 1 - (float)std::pow(1 - (smooth ? 0.18 : 0.25), steps);
    for (size_t i = 0; i < m_vizLevels.size(); i++) {
        float& level = m_vizLevels[i];
        const float target = m_vizTargets[i];
        level += (target - level) * (target > level ? up : down);
    }
}

void Island::ReadVisualizerSound() {
    const double now = NowSeconds();
    // (Another app's: its sessions are looked for on the next second.)
    if (m_mediaShown.appId != m_vizApp) {
        m_vizSessionMeters.clear();
    }
    float peak = LoudestMeter(m_vizSessionMeters);
    // (A chosen app's sound, see VizApps.)
    float listPeak = 0;
    for (const auto& meter : m_vizListMeters) {
        float level = 0;
        if (SUCCEEDED(meter->GetPeakValue(&level))) {
            listPeak = std::max(listPeak, level);
        }
    }
    if (peak > kVizSilentPeak) {
        m_vizSessionHeardAt = now;
    } else if (listPeak > kVizSilentPeak) {
        peak = listPeak;
    } else if (m_vizMeter && FAILED(m_vizMeter->GetPeakValue(&peak))) {
        // (Made again on the next second, see CheckAudioPlaying.)
        m_vizMeter = nullptr;
        peak = 0;
    }
    // (The loudest falls back by half in about 4 seconds.)
    m_vizLoudest = std::max({peak, m_vizLoudest * 0.995f, 0.05f});
    const float gain =
        g_settings.islandVizSensitivity / 100.0f / m_vizLoudest;
    const float sound = std::clamp(peak * gain, 0.0f, 1.2f);
    const bool smooth = g_settings.islandVisualizerSmooth;
    if (smooth) {
        m_vizFast += (sound - m_vizFast) * (sound > m_vizFast ? 0.5f : 0.12f);
        m_vizKick = 0;
    } else {
        m_vizFast += (sound - m_vizFast) * (sound > m_vizFast ? 0.65f : 0.2f);
        m_vizSlow += (m_vizFast - m_vizSlow) * 0.04f;
        m_vizKick *= 0.82f;
        if (m_vizFast > m_vizSlow * 1.25f + 0.05f &&
            now - m_vizBeatAt > 0.18) {
            m_vizBeatAt = now;
            m_vizBeats++;
            m_vizKick = 0.35f;
        }
    }
    // The level now is the middle bar's; the one beside it shows it
    // kVizLagReadings readings later, and so on out to the ends.
    m_vizHistoryAt = (m_vizHistoryAt + 1) % kVizHistory;
    m_vizHistory[m_vizHistoryAt] = m_vizFast + m_vizKick;
    constexpr size_t middle = kVizBars / 2;
    for (size_t i = 0; i < kVizBars; i++) {
        const size_t out = i > middle ? i - middle : middle - i;
        const size_t back = out * kVizLagReadings;
        const float level =
            m_vizHistory[(m_vizHistoryAt + kVizHistory - back) % kVizHistory];
        // (Not wrapped: the second wave isn't a whole turn of the first.)
        m_vizPhases[i] += kVizStepSeconds * kVizSpeeds[i];
        const float sway =
            0.6f * (float)std::sin(m_vizPhases[i]) +
            0.4f * (float)std::sin(m_vizPhases[i] * 1.618 + (double)i);
        m_vizTargets[i] = std::clamp(
            level * kVizShape[i] *
                (smooth ? 0.85f + 0.15f * sway : 0.8f + 0.25f * sway),
            0.0f, 1.0f);
    }
}

// The meters of the audio sessions of the app playing (by its program's
// name in the media app's ID: "Spotify.exe", "Chrome", a packaged app's
// "...!Spotify"), on the default output: all of them (a browser has one for
// each tab that made a sound, most of them quiet); none if it has none
// there.
std::vector<winrt::com_ptr<IAudioMeterInformation>> Island::FindSessionMeters(
    const std::wstring& appId) {
    std::vector<winrt::com_ptr<IAudioMeterInformation>> meters;
    if (appId.empty()) {
        return meters;
    }
    // (Its file's name, lowercase without ".exe", in the app's ID, or the
    // app's other ID, see SessionIsApp.)
    for (const AudioSessionEntry& session : AudioSessions()) {
        if (!SessionIsApp(session, appId)) {
            continue;
        }
        winrt::com_ptr<IAudioMeterInformation> meter;
        if (SUCCEEDED(session.control->QueryInterface(
                kIID_IAudioMeterInformation, meter.put_void()))) {
            meters.push_back(std::move(meter));
        }
    }
    return meters;
}

std::vector<AudioSessionEntry> Island::AudioSessions() {
    // (Made again after ReleaseAudioSessions, as an island starts again.)
    if (!g_audioSessions) {
        g_audioSessions.emplace();
    }
    const double now = NowSeconds();
    if (now - g_audioSessionsAt < kAudioSessionsSeconds || !m_devices) {
        return *g_audioSessions;
    }
    g_audioSessionsAt = now;
    winrt::com_ptr<IMMDevice> device;
    LPWSTR id = nullptr;
    if (FAILED(m_devices->GetDefaultAudioEndpoint(eRender, eMultimedia,
                                                  device.put())) ||
        FAILED(device->GetId(&id))) {
        g_audioSessions->clear();
        return {};
    }
    const std::wstring deviceId = id;
    CoTaskMemFree(id);
    // (Another output chosen in Windows: its own manager.)
    if (deviceId != g_audioSessionsDevice) {
        g_audioSessionManager = nullptr;
        g_audioSessionsDevice = deviceId;
    }
    if (!g_audioSessionManager &&
        FAILED(device->Activate(kIID_IAudioSessionManager2, CLSCTX_ALL,
                                nullptr,
                                g_audioSessionManager.put_void()))) {
        g_audioSessionManager = nullptr;
    }
    winrt::com_ptr<IAudioSessionEnumerator> sessions;
    if (!g_audioSessionManager ||
        FAILED(g_audioSessionManager->GetSessionEnumerator(sessions.put()))) {
        // (Made again next time: the output may be gone or changed.)
        g_audioSessionManager = nullptr;
        g_audioSessions->clear();
        return {};
    }
    std::vector<AudioSessionEntry> read;
    int count = 0;
    sessions->GetCount(&count);
    for (int i = 0; i < count; i++) {
        winrt::com_ptr<IAudioSessionControl> control;
        AudioSessionState state = AudioSessionStateExpired;
        if (FAILED(sessions->GetSession(i, control.put())) ||
            FAILED(control->GetState(&state)) ||
            state == AudioSessionStateExpired) {
            continue;
        }
        auto control2 = control.try_as<IAudioSessionControl2>();
        DWORD processId = 0;
        if (!control2 || control2->IsSystemSoundsSession() == S_OK ||
            FAILED(control2->GetProcessId(&processId)) || !processId) {
            continue;
        }
        AudioSessionEntry entry;
        entry.control = std::move(control);
        entry.processId = processId;
        // (A program's file looked up once while its sessions last; a
        // process gone takes its sessions with it, expired above.)
        const auto known = std::find_if(
            g_audioSessions->begin(), g_audioSessions->end(),
            [processId](const AudioSessionEntry& session) {
                return session.processId == processId &&
                       !session.file.empty();
            });
        if (known != g_audioSessions->end()) {
            entry.file = known->file;
            entry.program = known->program;
            entry.packagedId = known->packagedId;
            entry.name = known->name;
        } else {
            const std::wstring path = ProcessImagePath(processId);
            const size_t slash = path.find_last_of(L'\\');
            entry.file =
                slash == std::wstring::npos ? path : path.substr(slash + 1);
            entry.program = entry.file;
            CharLowerBuff(entry.program.data(), (DWORD)entry.program.size());
            if (entry.program.size() > 4 &&
                entry.program.ends_with(L".exe")) {
                entry.program.resize(entry.program.size() - 4);
            }
            // (The app's other names, see SessionHasId.)
            entry.packagedId = ProcessPackagedId(processId);
            if (!path.empty()) {
                entry.name = GetProgramName(path.c_str());
                CharLowerBuff(entry.name.data(), (DWORD)entry.name.size());
            }
        }
        read.push_back(std::move(entry));
    }
    *g_audioSessions = std::move(read);
    return *g_audioSessions;
}

bool CurrentMediaIsVlc() {
    return g_island && g_island->MediaFromTitle();
}

void TellIslandsVlc() {
    ForEachIsland([](Island& island) {
        if (island.Window()) {
            PostMessage(island.Window(), WM_APP_MEDIA, 0, 0);
        }
    });
}

// With the option on in some island (islandVlcTitle), the main island looks
// for VLC's window every kVlcLookSeconds, and whether VLC is heard on the
// default output (a window of it is the only reason to look at the sound);
// each island then shows what changed (and an option turned on or off).
void Island::PollVlcTitle() {
    const double now = NowSeconds();
    if (g_settings.islandVlcTitle) {
        g_vlcWantedAt = now;
    }
    if (m_main && now >= g_vlcLookAt &&
        (now - g_vlcWantedAt < 3 || g_vlc.window)) {
        g_vlcLookAt = now + kVlcLookSeconds;
        VlcState next;
        next.serial = g_vlc.serial;
        VlcWindowSearch search;
        if (now - g_vlcWantedAt < 3) {
            EnumWindows(FindVlcWindowProc, (LPARAM)&search);
        }
        if (search.window) {
            next.window = search.window;
            next.processId = search.processId;
            next.name = search.name;
            // (The same VLC keeps when it was heard.)
            next.heardAt =
                g_vlc.processId == search.processId ? g_vlc.heardAt : 0;
            for (const AudioSessionEntry& session : AudioSessions()) {
                if (session.processId == search.processId &&
                    SessionPeak(session.control.get()) > kVizSilentPeak) {
                    next.heardAt = now;
                }
            }
            next.present = VlcShown(next.heardAt, now, &next.playing);
        }
        if (next.window != g_vlc.window || next.name != g_vlc.name ||
            next.present != g_vlc.present || next.playing != g_vlc.playing) {
            next.serial++;
        }
        // (Gone: chosen, Windows' choice again.)
        if (!next.window && g_vlc.window) {
            AcquireSRWLockExclusive(&g_mediaLock);
            if (g_mediaChosenApp == L"vlc.exe") {
                g_mediaChosenApp.clear();
                g_mediaChosenOccurrence = 0;
            }
            ReleaseSRWLockExclusive(&g_mediaLock);
        }
        g_vlc = std::move(next);
    }
    const unsigned seen = g_settings.islandVlcTitle ? g_vlc.serial : 0;
    if (seen != m_vlcSeen) {
        PostMessage(m_hwnd, WM_APP_MEDIA, 0, 0);
    }
}

// Every few seconds while something is heard (the main island, with the
// visualizer on): the app the media controls tell, and each program
// heard now (a player without those controls), listed for the
// visualizer (see NoteAppSwitchOf, NoteHeardSession).
void Island::NoteHeardApps(double now) {
    if (!m_main || !m_audioPlaying || now < m_heardAppsAt ||
        !g_settings.islandVisualizer) {
        return;
    }
    m_heardAppsAt = now + 5;
    bool listed = false;
    if (m_mediaShown.present && m_mediaShown.playing) {
        listed = NoteAppSwitchOf(kVizAppList, m_mediaShown.appId);
    }
    const DWORD self = GetCurrentProcessId();
    // (Each program with a session: the ones heard are listed, and one
    // listed under another ID too is joined to it, see NoteHeardSession.)
    for (const AudioSessionEntry& session : AudioSessions()) {
        if (session.processId == self || session.file.empty()) {
            continue;
        }
        const bool heard = SessionPeak(session.control.get()) > kVizSilentPeak;
        if (NoteHeardSession(VizApps(), session, heard)) {
            SaveAppSwitchesOf(kVizAppList);
            listed = true;
        }
    }
    if (listed) {
        RefreshLyricsAppsSetting();
    }
}

void Island::VizAppsChanged() {
    ForEachIsland([](Island& island) {
        island.m_vizListLookAt = 0;
        island.CheckAudioPlaying();
        island.Relayout();
        island.m_control.RefreshSettings();
        island.m_settingsWindow.RefreshSettings();
    });
}

// The last minute the alarms were looked at (days * 24 * 60 + the minute,
// local time), kept while the island restarts: every minute since then is
// looked at, so one skipped (the island starting again across it, a busy
// moment, the clock going forward) still rings; a minute again (the clock
// going back) doesn't ring twice. -1 before the first look, which only
// notes the minute (an island starting at 7:00 doesn't ring 7:00 again).
long long g_alarmsMinute = -1;
// The most minutes looked at once (after a sleep: not every alarm of the
// night; an hour, so the clock going forward still rings its own).
constexpr long long kAlarmsMostMinutes = 90;

// Whether an alarm falls in the minutes `from` to `to` (keys like
// g_alarmsMinute's), on one of its days (`today` and `weekday`: the day of
// `to`; no days: any).
bool AlarmDueOn(const Alarm& alarm,
                long long from,
                long long to,
                long long today,
                int weekday) {
    for (long long key = from; key <= to; key++) {
        if (alarm.minute != (int)(key % (24 * 60))) {
            continue;
        }
        const int day =
            (int)(((weekday + key / (24 * 60) - today) % 7 + 7) % 7);
        if (!alarm.days || (alarm.days >> day & 1)) {
            return true;
        }
    }
    return false;
}

