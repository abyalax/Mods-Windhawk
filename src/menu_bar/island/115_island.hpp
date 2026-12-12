#pragma once
// Takes the latest new notification and shows it: in the pill, or peeking out
// of the line when minimized. Not with "Do not disturb", in the bar, or over
// an open panel.
void Island::ShowBanner() {
    CheckShown();
    AcquireSRWLockExclusive(&g_islandToastsLock);
    std::vector<IslandToast> toasts = std::move(g_islandToasts);
    g_islandToasts.clear();
    ReleaseSRWLockExclusive(&g_islandToastsLock);
    // Each island counts them; the main one shows them, plays their sounds
    // and handles the Windows banners.
    if (m_main) {
        NoteToastsSeen(toasts);
        for (Island* other : g_islands) {
            if (other != this) {
                IslandScope scope(other);
                other->ShowToasts(toasts);
            }
        }
    }
    ShowToasts(std::move(toasts));
}

void Island::ShowToasts(std::vector<IslandToast> toasts) {
    for (const auto& toast : toasts) {
        AddUnread(toast);
    }
    if (!toasts.empty()) {
        PetGlad();
    }
    // (A notch without the bell, or another monitor's island not chosen to
    // show them: only its apps' icons. The main island also handles Windows'
    // banners and the sounds, see g_notifyScreens.)
    if (!ShowsNotices() || (!m_main && !ShowsNotifications())) {
        return;
    }
    // Their Windows banners (see m_bannersOwed): the island's go (in the
    // pill, or as its app's icon and in the list); a call's, an alarm's or a
    // reminder's, or one the island can't show now, stays, and the others
    // with it. Only while Windows shows banners (with its "Do not disturb",
    // only calls, alarms and reminders show), and not for an app whose
    // banners are off (Windows shows none for it).
    if (m_main && g_settings.islandHideWindowsBanners &&
        !WindowsQuietForIsland() && WindowsShowsBanners()) {
        const bool canTake = AnyIslandTakesBanners();
        for (const auto& toast : toasts) {
            if (!toast.appId.empty() && !toast.sticky &&
                AppShowsBanners(toast.appId)) {
                OweWindowsBanner(canTake && !toast.urgent &&
                                 !toast.reply.windowsButtons);
            }
        }
    }
    // The island's own notifications, with Windows kept quiet: the newest
    // one's sound, as it comes (not in full screen, nor with the island's
    // "Do not disturb", which only keeps them, nor over a call ringing).
    // Calls, alarms and reminders show in the pill too, ahead of the
    // others, and ring (see QueueUrgentSound); the island's "Do not disturb"
    // lets them through, like Windows' does (unless chosen, see
    // QuietSilencesAll).
    if (WindowsQuietForIsland()) {
        const IslandToast* newest = nullptr;
        const IslandToast* newestUrgent = nullptr;
        for (const auto& toast : toasts) {
            if (toast.appId.empty() || toast.sticky) {
                continue;
            }
            if (toast.urgent) {
                newestUrgent = &toast;
            } else {
                newest = &toast;
            }
        }
        if (m_main && newest && !g_islandQuiet && m_visible &&
            !m_urgentRinging) {
            PlayToastSound(newest->appId, newest->sound);
        }
        if (m_main && newestUrgent && !QuietSilencesAll()) {
            QueueUrgentSound(*newestUrgent);
        }
    } else {
        // Otherwise Windows' banner shows them, with their buttons (also
        // Windows' own ones, see ToastReply::windowsButtons): not in the
        // pill too.
        std::erase_if(toasts, [](const IslandToast& toast) {
            return toast.urgent || toast.reply.windowsButtons;
        });
    }
    if (g_settings.islandOwnsNotifications && g_islandQuiet) {
        std::erase_if(toasts, [](const IslandToast& toast) {
            return !toast.sticky && !toast.urgent && !toast.glyph;
        });
    }
    // Apps ignored for a moment (see m_snoozedApps): not in the pill (their
    // sound plays, and their icon pops, see AddUnread).
    std::erase_if(toasts, [this](const IslandToast& toast) {
        return !toast.sticky && !toast.urgent && IsSnoozed(toast.appId);
    });
    if (!g_bannerEnabled) {
        std::erase_if(toasts, [](const IslandToast& toast) {
            return !toast.sticky && !toast.glyph;
        });
    }
    // Another monitor's island shows the apps' notifications; the main one,
    // with its own turned off, still the calls, alarms and reminders and the
    // island's own notices (its timers' and alarms' ends, and its status
    // ones with a glyph: charger, battery, Bluetooth, Do not disturb; see
    // g_notifyScreens).
    if (!m_main) {
        std::erase_if(toasts, [](const IslandToast& toast) {
            return toast.urgent || toast.sticky || toast.glyph;
        });
    } else if (!g_notifyMain) {
        std::erase_if(toasts, [](const IslandToast& toast) {
            return !toast.urgent && !toast.sticky && !toast.glyph;
        });
    }
    if (toasts.empty() && m_waitingToasts.empty()) {
        return;
    }
    // Calls, alarms and reminders apart: they go first.
    std::vector<IslandToast> urgent;
    for (auto it = toasts.begin(); it != toasts.end();) {
        if (it->urgent) {
            urgent.push_back(std::move(*it));
            it = toasts.erase(it);
        } else {
            ++it;
        }
    }
    const bool anyNew = !toasts.empty() || !urgent.empty();
    // One of those on the pill: new ones wait behind it.
    if (m_bannerWanted && m_banner.urgent) {
        if (anyNew) {
            NoteHeldReminders(toasts, L"a call, alarm or reminder is on the "
                                      L"pill");
            const bool urgentQueued = !urgent.empty();
            QueueToasts(std::move(urgent), std::move(toasts));
            // Windows' stack may have it too: read again.
            if (urgentQueued && m_stackShowing && WantsTakeover()) {
                m_bannerReadRetries = 0;
                ReadWindowsBanners(100);
            }
            StartAnimating();
            Render(true);
        }
        return;
    }
    // One of the island's own notices that waits for a click (a reminder, an
    // alarm's Stop button) isn't in Windows' list, so a notification can't
    // take its place (it was lost): the notifications wait behind it, the
    // latest few; the status notices, over in a moment, are dropped (#6156).
    if (m_bannerWanted && m_banner.sticky && !m_banner.urgent &&
        urgent.empty()) {
        std::erase_if(toasts, [](const IslandToast& toast) {
            return toast.glyph && !toast.sticky;
        });
        if (!toasts.empty()) {
            NoteHeldReminders(toasts, L"another notice that stays is on the "
                                      L"pill");
            QueueToasts({}, std::move(toasts));
            TrimWaitingToasts();
            StartAnimating();
            Render(true);
        }
        return;
    }
    // The one on the pill gives way to a call, an alarm or a reminder, and
    // shows again after it (with what was being typed). Not a live
    // activity's card: it's the mouse resting on the pill, not a
    // notification (it opens again so, with what's live then).
    IslandToast interrupted;
    bool interrupting = false;
    if (!urgent.empty() && m_bannerWanted && !m_banner.card) {
        interrupted = m_banner;
        if (m_bannerTyping) {
            interrupted.draft = m_bannerReplyText;
        }
        interrupting = true;
    }
    // Typing a reply: a new message of the same chat updates the banner (what
    // was typed stays, and the focus), others wait until the reply is done.
    // The pill takes them all, so the Windows banner goes.
    if (m_bannerTyping) {
        if (urgent.empty()) {
            NoteHeldReminders(toasts, L"a reply is being typed");
            for (auto& toast : toasts) {
                if (toast.appId == m_banner.appId &&
                    toast.title == m_banner.title) {
                    m_banner.text = std::move(toast.text);
                    m_banner.fullText = std::move(toast.fullText);
                    m_banner.image = std::move(toast.image);
                    m_banner.imageCircle = toast.imageCircle;
                    m_banner.imageData = std::move(toast.imageData);
                    if (toast.reply.CanReply()) {
                        m_banner.reply = std::move(toast.reply);
                    }
                } else {
                    m_waitingToasts.push_back(std::move(toast));
                }
            }
            StartAnimating();
            Render(true);
            return;
        }
        EndBannerTyping();
    }
    // Not shown in the pill (or under the bar) now, with a panel open: it's
    // on the island anyway (its app with the red dot, the bell's dot, and the
    // list, shown again if open), so the Windows banner still goes. In full
    // screen, it stays (waiting ones keep waiting). With a panel open (not
    // the list, which shows it), it waits for the panel to close (its sound
    // played as it came, not again then; see AnimationFrame).
    if (!m_visible || AnyPanelOpen()) {
        if (anyNew) {
            NoteHeldReminders(
                toasts, !m_visible ? L"the island is hidden"
                        : m_notifications.IsOpen()
                            ? L"the notifications list is open"
                            : L"a panel is open");
            if (!CanTakeBanners()) {
                KeepWindowsBannersShown();
            }
            m_notifications.Refresh();
            if (!m_visible) {
                // (Hidden for a full-screen app: the island's own notices
                // that wait for a button, like an alarm's Stop while its
                // sound repeats, show once it's back; see CheckShown.)
                std::vector<IslandToast> sticky;
                for (auto& toast : toasts) {
                    if (toast.sticky) {
                        sticky.push_back(std::move(toast));
                    }
                }
                QueueToasts({}, std::move(sticky));
            } else if (!m_notifications.IsOpen()) {
                QueueToasts(std::move(urgent), std::move(toasts));
                TrimWaitingToasts();
            } else {
                // The list shows Windows' notifications; the island's own
                // notices (a reminder, an alarm's Stop button) aren't in it:
                // they wait for it to close (#6156).
                std::vector<IslandToast> own;
                for (auto& toast : toasts) {
                    if (toast.sticky && toast.appId.empty()) {
                        own.push_back(std::move(toast));
                    }
                }
                QueueToasts({}, std::move(own));
            }
        }
        return;
    }
    // The newest notification shows at once (a call, an alarm or a reminder
    // first, the others then waiting behind it); a waiting one only when no
    // banner is shown.
    IslandToast next;
    if (!urgent.empty()) {
        next = std::move(urgent.back());
        urgent.pop_back();
        std::vector<IslandToast> others;
        if (!toasts.empty()) {
            others.push_back(std::move(toasts.back()));
        }
        QueueToasts(std::move(urgent), std::move(others));
        if (interrupting) {
            m_waitingToasts.insert(
                std::find_if(m_waitingToasts.begin(), m_waitingToasts.end(),
                             [](const IslandToast& toast) {
                                 return !toast.urgent;
                             }),
                std::move(interrupted));
        }
    } else if (!toasts.empty()) {
        next = std::move(toasts.back());
    } else if (!m_bannerWanted) {
        next = std::move(m_waitingToasts.front());
        m_waitingToasts.erase(m_waitingToasts.begin());
    } else {
        return;
    }
    // (The Bar hidden by Win+J, into its clock or not, like minimized; it has
    // no line to peek out of.)
    if ((m_minimized || m_barHidden) && !g_bannerWhenMinimized &&
        !next.appId.empty()) {
        if (anyNew) {
            KeepWindowsBannersShown();
        }
        if (m_minimized) {
            m_peekApp = next.appId;
            m_peekStart = NowSeconds();
            StartAnimating();
        }
        return;
    }
    // Over one shown: the new one's contents fade in.
    if (m_bannerWanted && m_bannerAmount > 0.5) {
        m_bannerSwap = 1;
        m_bannerSwapVelocity = 0;
    }
    m_banner = std::move(next);
    m_bannerWanted = true;
    // Calls, alarms and reminders stay until closed, answered, or gone from
    // the notification center (see OnToastsChanged); Windows' banner for
    // one may be taken over (see m_stackTakeover).
    if (!m_banner.sticky && !m_banner.urgent) {
        SetTimer(m_hwnd, kBannerTimerId,
                 m_banner.shownMs ? m_banner.shownMs : BannerShownMs(),
                 nullptr);
        WatchBannerClicks();
    } else {
        KillTimer(m_hwnd, kBannerTimerId);
        KillTimer(m_hwnd, kBannerClickTimerId);
    }
    // Windows' stack may have it too (a call's, or a priority app's with the
    // island's own notifications).
    if (m_stackShowing && (WantsTakeover() || WindowsQuietForIsland())) {
        m_bannerReadRetries = 0;
        ReadWindowsBanners(200);
    }
    StartAnimating();
}

// Only the latest few wait: all of them are in the list, except the
// island's own notices that wait for a click (a reminder), which stay.
void Island::TrimWaitingToasts() {
    while (m_waitingToasts.size() > kMaxWaitingToasts) {
        const auto oldest = std::find_if(
            m_waitingToasts.begin(), m_waitingToasts.end(),
            [](const IslandToast& toast) {
                return !toast.urgent && !toast.sticky;
            });
        if (oldest == m_waitingToasts.end()) {
            break;
        }
        m_waitingToasts.erase(oldest);
    }
}

void Island::QueueToasts(std::vector<IslandToast> urgent,
                         std::vector<IslandToast> others) {
    m_waitingToasts.insert(
        std::find_if(m_waitingToasts.begin(), m_waitingToasts.end(),
                     [](const IslandToast& toast) { return !toast.urgent; }),
        std::make_move_iterator(urgent.begin()),
        std::make_move_iterator(urgent.end()));
    m_waitingToasts.insert(m_waitingToasts.end(),
                           std::make_move_iterator(others.begin()),
                           std::make_move_iterator(others.end()));
}

// A call's, an alarm's or a reminder's sound. Windows lets those through its
// "Do not disturb" by default (showing its banner and playing their sound
// itself), so the island waits a moment and plays it only if no Windows
// banner showed meanwhile, or just before. One that repeats rings while it's
// on the pill, up to a minute.
void Island::QueueUrgentSound(const IslandToast& toast) {
    m_urgentSoundApp = toast.appId;
    m_urgentSound = toast.sound;
    m_urgentSoundLoop = toast.loop;
    m_urgentSoundAt = NowSeconds();
    SetTimer(m_hwnd, kUrgentSoundTimerId, kUrgentSoundWaitMs, nullptr);
}

void Island::PlayUrgentSound() {
    KillTimer(m_hwnd, kUrgentSoundTimerId);
    if (m_windowsBannerSeenAt > m_urgentSoundAt - 4) {
        return;
    }
    const bool onPill =
        m_bannerWanted && m_banner.urgent &&
        _wcsicmp(m_banner.appId.c_str(), m_urgentSoundApp.c_str()) == 0;
    const bool loop = m_urgentSoundLoop && onPill;
    if (m_urgentRinging) {
        m_urgentRinging = false;
        StopToastSound();
    }
    PlayToastSound(m_urgentSoundApp, m_urgentSound, loop);
    if (loop) {
        m_urgentRinging = true;
        SetTimer(m_hwnd, kUrgentSoundStopTimerId, kUrgentSoundMaxMs, nullptr);
    }
}

void Island::StopUrgentSound() {
    KillTimer(m_hwnd, kUrgentSoundTimerId);
    KillTimer(m_hwnd, kUrgentSoundStopTimerId);
    if (m_urgentRinging) {
        m_urgentRinging = false;
        StopToastSound();
    }
}

// An alarm's own notice (see CheckAlarms: its Stop button).
bool IsAlarmNotice(const IslandToast& toast) {
    return toast.appId.empty() &&
           std::any_of(toast.reply.actions.begin(), toast.reply.actions.end(),
                       [](const ToastReply::Action& action) {
                           return action.arguments == L"alarm-stop";
                       });
}

void Island::HideBanner() {
    KillTimer(m_hwnd, kBannerTimerId);
    KillTimer(m_hwnd, kBannerClickTimerId);
    // A call, an alarm or a reminder stops ringing as it goes, and Windows'
    // banner for it comes back, unless one of its buttons was pressed (it
    // goes by itself then; checked a moment later).
    if (m_banner.urgent) {
        StopUrgentSound();
        if (m_stackTakeover && !m_takeoverPressed) {
            EndTakeover();
        }
        m_takeoverPressed = false;
    }
    // An alarm's notice closed any way (its x, a click away), not only by
    // its Stop: its sound stops too.
    if (m_bannerWanted && IsAlarmNotice(m_banner)) {
        if (Island* main = MainIsland()) {
            main->StopAlarmSound();
        }
    }
    if (m_bannerWanted) {
        m_bannerWanted = false;
        StartAnimating();
    }
    // The next waiting notification, once this one has gone.
    if (!m_waitingToasts.empty()) {
        SetTimer(m_hwnd, kBannerNextTimerId, kBannerNextMs, nullptr);
    }
}

// A banner closing on a click outside it (islandBannerClickOutside), only
// while one shows that goes by itself: the mouse buttons are looked at on a
// short timer (no hook), for one pressed away from the banner and the pill,
// and so is the window coming to the front (a touchpad's quick tap can end
// between two looks; see IslandForegroundProc).
void Island::WatchBannerClicks() {
    if (!g_settings.islandBannerClickOutside) {
        KillTimer(m_hwnd, kBannerClickTimerId);
        return;
    }
    m_bannerClickSince = NowSeconds();
    m_bannerButtons = MouseButtonsHeld();
    SetTimer(m_hwnd, kBannerClickTimerId, kBannerClickMs, nullptr);
}

// Whether a click at this screen point is away from the banner, the pill and
// any open panel (a panel takes its own clicks).
bool Island::BannerClickIsOutside(POINT cursor) const {
    cursor.x -= m_position.x;
    cursor.y -= m_position.y;
    return !PointInRect(cursor, BannerRect()) &&
           !PointInRect(cursor, m_pill) && !AnyPanelOpen();
}

void Island::CheckBannerClick(bool foreground) {
    if (!g_settings.islandBannerClickOutside || !m_bannerWanted ||
        m_bannerTyping || m_banner.sticky || m_banner.urgent ||
        m_banner.card) {
        KillTimer(m_hwnd, kBannerClickTimerId);
        return;
    }
    // (A button already held when it came counts once it's let go and
    // pressed again.)
    const int buttons = MouseButtonsHeld();
    const int pressed = buttons & ~m_bannerButtons;
    m_bannerButtons = buttons;
    // Another app's window come to the front under the mouse counts as a
    // click (not the island's own windows, all on its thread, nor an app
    // switched to with the keyboard away from the mouse).
    const HWND front = foreground ? GetForegroundWindow() : nullptr;
    const bool tapped =
        front && GetWindowThreadProcessId(front, nullptr) != g_islandThreadId;
    POINT cursor;
    if ((pressed || tapped) &&
        NowSeconds() - m_bannerClickSince >= kBannerClickGraceSeconds &&
        GetCursorPos(&cursor) && BannerClickIsOutside(cursor) &&
        (pressed || GetAncestor(WindowFromPoint(cursor), GA_ROOT) == front)) {
        HideBanner();
    }
}

// Between `a` (0) and `b` (1), `t` of the way.
D2D1_RECT_F RectToward(const D2D1_RECT_F& a, const D2D1_RECT_F& b, float t) {
    return {a.left + (b.left - a.left) * t, a.top + (b.top - a.top) * t,
            a.right + (b.right - a.right) * t,
            a.bottom + (b.bottom - a.bottom) * t};
}

void Island::DrawBubbleBack(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush,
                            const D2D1_RECT_F& bubble,
                            float radius,
                            float opacity,
                            bool lit) {
    D2D1_COLOR_F fill = BgSolid(1);
    fill.a *= opacity;
    brush->SetColor(fill);
    target->FillRoundedRectangle({bubble, radius, radius}, brush);
    if (lit) {
        brush->SetColor(Fg(0.12f * opacity));
        GlassFill(target, {bubble, radius, radius}, brush);
    }
    brush->SetColor(Fg(0.10f * EdgeAmount() * opacity));
    DrawInsetEdge(target, bubble, radius, brush);
}

void Island::DrawGearBubble(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush,
                            const D2D1_RECT_F& bubble,
                            float gear,
                            float opacity,
                            bool lit) {
    const float radius =
        std::min(bubble.bottom - bubble.top, bubble.right - bubble.left) / 2;
    DrawBubbleBack(target, brush, bubble, radius, opacity, lit);
    brush->SetColor(Fg(0.9f * std::clamp((gear - 0.3f) / 0.5f, 0.0f, 1.0f)));
    if (m_gearText.empty()) {
        DrawGlyph(target, &kGlyphSettings, 1, m_iconFormat.get(), bubble,
                  brush);
    } else if (m_textFormat) {
        target->DrawText(m_gearText.c_str(), (UINT32)m_gearText.size(),
                         m_textFormat.get(), bubble, brush,
                         D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
}

void Island::FillEdgeStrip(ID2D1RenderTarget* target,
                           ID2D1SolidColorBrush* brush,
                           float length,
                           float scale) {
    const LONG alongX = m_position.x + (LONG)((m_pill.left + m_pill.right) / 2);
    const LONG alongY = m_position.y + (LONG)((m_pill.top + m_pill.bottom) / 2);
    const POINT across =
        m_vertical ? POINT{m_sideLeft ? m_monitor.left - 1 : m_monitor.right,
                           alongY}
                   : POINT{alongX, AtBottom() ? m_monitor.bottom
                                              : m_monitor.top - 1};
    const float extra = MonitorFromPoint(across, MONITOR_DEFAULTTONULL) ? 8 : 0;
    brush->SetColor(D2D1::ColorF(0, 0, 0, 1.0f / 255));
    target->FillRectangle(
        EdgeLineRect(length, (kLineHeight + kLineHoverGrowth + extra) * scale),
        brush);
}

void Island::Render(bool force) {
    if (!m_hwnd) {
        return;
    }
    Layout();
    // The bar turned upright (or back, or to the other side) once closed
    // into its dot: its strip goes to that edge now (it was told when the
    // option changed, before the layout turned).
    if (m_bar && m_appBar &&
        m_appBarEdge != (m_vertical ? (m_sideLeft ? ABE_LEFT : ABE_RIGHT)
                                    : ABE_TOP)) {
        SetAppBarPosition();
    }
    // Its monitor's size or place changed after its strip was told (a
    // game's resolution, and back): told again for the monitor now, and
    // laid out again, or the Bar would stay below its own strip.
    if (m_appBar && AppBarMonitorChanged(m_appBarMonitor, m_monitor)) {
        SetAppBarPosition();
        Layout();
    }
    UpdateVisualizerTimer();
    UpdateFillTimer();
    UpdateEyesTimer();
    UpdateToothlessEyesTimer();
    UpdatePetTimer();
    UpdateViceFlowTimer();
    UpdateGlass();
    RenderTrayTip();
    // Gliding to another monitor: from where the dot was.
    if (m_monitorMove == 2) {
        const double left = 1 - std::clamp(m_moveT, 0.0, 1.0);
        const POINT to{
            m_position.x + (LONG)std::lround((m_pill.left + m_pill.right) / 2),
            m_position.y + (LONG)std::lround((m_pill.top + m_pill.bottom) / 2)};
        m_position.x += (LONG)std::lround((m_moveFrom.x - to.x) * left);
        m_position.y += (LONG)std::lround((m_moveFrom.y - to.y) * left);
    }

    // Everything drawn, as a key: nothing to do if it didn't change.
    std::wstring key =
        std::to_wstring(m_size.cx) + L"|" + std::to_wstring(m_position.x) +
        L"|" + std::to_wstring((int)m_hover) + m_hoverApp + L"|" +
        std::to_wstring((int)(m_expand * 1000)) + L"|" +
        std::to_wstring((int)(m_appear * 1000)) + std::to_wstring(m_away) +
        L"|" + std::to_wstring(m_position.y) + L"|" +
        std::to_wstring((int)(PeekAmount(NowSeconds()) * 1000)) + L"|" +
        std::to_wstring((int)(GearAmount(NowSeconds()) * 1000)) + m_gearText +
        L"|" + std::to_wstring((int)(m_bannerAmount * 1000)) + L"|" +
        std::to_wstring((int)(m_bannerSwap * 1000)) + L"|" + m_banner.appId +
        m_banner.title + m_banner.text + L"|" +
        std::to_wstring((int)(m_bannerOpen * 1000)) + L"|" +
        std::to_wstring((int)(m_bannerExpand * 1000)) + L"|" +
        std::to_wstring(m_bannerTyping) + m_bannerReplyText + L"|" +
        std::to_wstring(m_bannerEdit.caret) + L"|" +
        (m_bannerTyping ? std::to_wstring((int)(CaretColor().a * 24))
                        : std::wstring()) +
        L"|" + std::to_wstring((int)m_bannerEdit.scroll) + L"|" +
        std::to_wstring(g_trayIconSerial) + L"|" +
        std::to_wstring((int)(m_trayAmount * 1000)) + L"|" +
        std::to_wstring((int)(m_appsAmount * 1000)) + L"|" +
        std::to_wstring((int)(m_trayBounce * 1000)) + L"|" +
        std::to_wstring((int)(m_trayArrow * 1000)) + L"|" +
        std::to_wstring((int)(m_lineHover * 1000)) + L"|" +
        std::to_wstring((int)(m_lineFade * 1000)) + L"," +
        std::to_wstring((int)(m_barLine * 1000)) + L"," +
        std::to_wstring((int)(m_hiddenClock * 1000)) + HiddenPillText() +
        (m_hiddenMusic ? std::to_wstring(m_mediaShown.thumbnailSerial)
                       : std::wstring()) +
        L"|" + std::to_wstring(m_pinStates.size()) + L"|" + m_pinShownKey +
        std::to_wstring((int)(PinShown(NowSeconds()) * 100)) + L"|" +
        std::to_wstring(m_trayKeepOpen) +
        std::to_wstring((int)g_showNotificationContent.load()) + L"|" +
        std::to_wstring(m_press.target) + L"|" +
        std::to_wstring((int)(m_press.Amount(NowSeconds()) * 1000)) + L"|" +
        std::to_wstring((int)(m_playSwap * 1000)) + L"|" +
        std::to_wstring((int)(m_themeTurn * 1000)) + L"|" +
        std::to_wstring((int)(m_networkSwap * 1000)) + L"|" +
        std::to_wstring((int)(m_clockSwap * 1000)) + L"|" +
        std::to_wstring((int)(m_mediaSwap * 1000)) + L"|" +
        std::to_wstring((int)(m_mediaCoverSwap * 1000)) + L"|" +
        std::to_wstring((int)(m_mediaTitleWidthShown * 10)) + L"|" +
        std::to_wstring((int)(m_mediaTextRoom * 1000)) + L"|" +
        (m_netState == NetState::Connecting
             ? std::to_wstring((int)(NowSeconds() * 1000 / kNetworkFrameMs))
             : std::wstring()) +
        L"|" +
        // The camera's rings spreading (every frame while they do).
        (m_cameraSince && NowSeconds() - m_cameraSince < kCameraBlinkSeconds
             ? std::to_wstring((int)((NowSeconds() - m_cameraSince) * 1000))
             : std::wstring()) +
        L"|" +

        std::to_wstring(m_mediaShown.thumbnailSerial) + L"|" +
        std::to_wstring(m_mediaShown.sourceIndex) + L"/" +
        std::to_wstring(m_mediaShown.sources.size()) + L"|" +
        std::to_wstring(m_vertical) + m_clockTime + L"|" +
        std::to_wstring(m_unseen) + L"|" + m_hoverFades.Signature() + L"|" +
        std::to_wstring(g_themeChangeStart) + L"|" +
        std::to_wstring(g_theme.background[0] + g_theme.background[1] * 3 +
                        g_theme.background[2] * 7 + g_theme.foreground[0] * 11 +
                        g_theme.backgroundAlpha * 13 + g_theme.light +
                        g_theme.foreground[1] * 17 +
                        g_theme.foreground[2] * 19 + g_theme.icon[0] * 23 +
                        g_theme.icon[1] * 29 + g_theme.icon[2] * 31) +
        std::to_wstring(m_barBlurred) + std::to_wstring(LiquidGlassOn()) +
        std::to_wstring(m_liquid.Shown()) + L"|";
    for (const auto& slot : m_slots) {
        key += slot.text + L"|" + std::to_wstring((int)(slot.scale * 1000)) +
               L"|" + std::to_wstring((int)std::round(slot.rect.left)) + L"|" +
               std::to_wstring((int)(slot.alpha * 100)) + L"|";
        // An icon changing: the one before goes as this one comes. (Only
        // the icon: the volume's and the battery's percentages beside them
        // are slots of the same item, see addSideText.)
        if (slot.font == 1 && (slot.item == IslandItem::Volume ||
                               slot.item == IslandItem::Battery ||
                               slot.item == IslandItem::Bell ||
                               slot.item == IslandItem::Microphone)) {
            auto swap = std::find_if(
                m_glyphSwaps.begin(), m_glyphSwaps.end(),
                [&](const GlyphSwap& entry) { return entry.item == slot.item; });
            if (swap == m_glyphSwaps.end()) {
                m_glyphSwaps.push_back({slot.item, slot.text, L"", 0, 0});
            } else if (swap->shown != slot.text) {
                swap->from = swap->shown;
                swap->shown = slot.text;
                swap->t = 1;
                swap->velocity = 0;
                StartAnimating();
            }
        }
    }
    for (const auto& swap : m_glyphSwaps) {
        key += std::to_wstring((int)(swap.t * 1000)) + L"|";
    }
    key += std::to_wstring((int)(m_updatesDot * 1000)) + L"|" +
           std::to_wstring((int)(m_unseenDot * 1000)) + L"|" +
           std::to_wstring((int)(m_weatherSwap * 1000)) + L"|";
    // A title too long scrolling (see m_mediaMarquee): drawn again as it
    // moves (not while it pauses at its ends). The banner's too.
    if (MediaTitleScrolls()) {
        key += std::to_wstring(
            (int)(MarqueeShift(NowSeconds() - m_mediaMarqueeStart,
                               m_mediaMarqueeDistance, m_scale) *
                  4));
    }
    if (m_vizRunning) {
        for (float level : m_vizLevels) {
            key += std::to_wstring((int)(level * 100)) + L",";
        }
        // (The rainbow going around: drawn again each degree it turns.)
        if (g_settings.islandVisualizerColor == kVisualizerRainbow) {
            key += L"r" + std::to_wstring((long long)(NowSeconds() *
                                                       kRainbowTurns * 360));
        }
    }
    // The eyes' look (the colors and shape too), when they're on the pill.
    if (EyesSlot()) {
        key += m_eyes.Signature(NowSeconds());
    }
    // Their duplicate, wrapped in Toothless' head, the same way.
    if (ToothlessEyesSlot()) {
        key += m_toothlessEyes.Signature(NowSeconds());
    }
    // An activity's card: what it shows (its time, its song).
    key += m_cardStamp;
    if (m_fillAmount > 0.001) {
        key += L"f" + std::to_wstring((int)(m_fillAmount * 1000)) + L"," +
               std::to_wstring((int)(m_fillShown * 1000)) + L"," +
               std::to_wstring((int)(m_fillColor.r * 255) << 16 |
                               (int)(m_fillColor.g * 255) << 8 |
                               (int)(m_fillColor.b * 255)) +
               (m_fillUnknown ? L"u," : L",") +
               std::to_wstring(g_settings.islandFillStyle) +
               std::to_wstring(m_fillEnd) + L"," +
               (m_fillMoving && !m_minimized && !m_away
                    ? std::to_wstring((int)(std::fmod(NowSeconds() /
                                                              1.6,
                                                          1.0) *
                                                 400))
                             : std::wstring());
    }
    if (m_fillTimer && m_fillAmount > 0.001) {
        key += L"t" + std::to_wstring(m_fillTimer) + L"," +
               std::to_wstring((int)(m_timerFillColor.r * 255) << 16 |
                               (int)(m_timerFillColor.g * 255) << 8 |
                               (int)(m_timerFillColor.b * 255)) +
               L",";
    }
    if (BatteryRingHere()) {
        key += L"r" + std::to_wstring(m_ringPercent);
    }
    if (m_barClearCovered) {
        key += L"m";
    }
    if (m_bannerMarquee) {
        key += L"b" + std::to_wstring((int)(
                          MarqueeShift(NowSeconds() - m_bannerMarqueeStart,
                                       m_bannerMarqueeDistance, m_scale) *
                          4));
        key += L"t" + std::to_wstring((int)(
                          MarqueeShift(NowSeconds() - m_bannerMarqueeStart,
                                       m_bannerTextMarqueeDistance, m_scale) *
                          4));
    }
    // A separator just added in the settings: its glow, each frame.
    if (SeparatorGlowActive()) {
        key += L"g" + std::to_wstring((int)(SeparatorGlow() * 30));
    }
    // Jiggling, or an item dragged with Ctrl: each frame.
    if (m_jiggle > 0.001 ||
        (g_groupDrag.moved &&
         (g_groupDrag.owner == this || g_groupDrag.island == this))) {
        key += L"j" + std::to_wstring((long long)(NowSeconds() * 60));
    }
    // The Vice theme's neon: its colors (blending into others), how much of
    // the real neon shows and its flow's steps (see ViceFlowTick).
    if (ViceAmount() > 0.01f) {
        float neon = g_theme.realNeon;
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                neon += g_theme.neon[i][j] * (i * 3 + j + 2);
            }
        }
        key += L"v" + std::to_wstring(neon) + L"," +
               std::to_wstring(g_settings.islandViceStrength);
    }
    const std::wstring flowKey = ViceAmount() > 0.01f
                                     ? std::to_wstring(m_viceFlowStep)
                                     : std::wstring();
    // Faísca's picture apart (see m_drawnPet): alone, while nothing else
    // of the island moves, only where the pets were is drawn again.
    const std::wstring petKey =
        m_petTimerOn ? std::to_wstring(m_petPicture) : std::wstring();
    const bool petChanged = petKey != m_drawnPet;
    const bool flowChanged = flowKey != m_drawnFlow;
    if (!force && key == m_drawnKey && !petChanged && !flowChanged) {
        return;
    }
    // Only her picture (while nothing else moves) and/or the neon's flow
    // changed: drawn again only where they were drawn (the neon once it
    // was drawn somewhere).
    const bool partial = !force && key == m_drawnKey &&
                         (!petChanged || m_springsStill) &&
                         (!flowChanged || !IsRectEmpty(&m_neonArea));
    const bool petOnly = partial && !flowChanged;
    // Only her picture changed and nothing of hers is in the island (she's
    // in her own window, with no glow in the pill nor a line pet): the
    // island stays as it is, only her window is drawn again.
    if (petOnly && m_petWindowLast && m_petKinds == 0 &&
        IsRectEmpty(&m_petArea) && PetWindowWanted() && !m_away) {
        m_drawnPet = petKey;
        m_petWindowDrawn = true;
        RenderPetWindow();
        return;
    }
    RECT changed{};
    if (petChanged) {
        changed = m_petArea;
    }
    if (flowChanged) {
        UnionRect(&changed, &changed, &m_neonArea);
    }
    if (!m_canvas.Begin(m_size, 0, partial ? &changed : nullptr)) {
        return;
    }
    m_drawnKey = key;
    m_drawnPet = petKey;
    m_drawnFlow = flowKey;
    // (Her picture alone redraws only where she is: the neon stays drawn.)
    if (!petOnly) {
        m_viceDrawn = false;
    }
    const RECT petBefore = m_petArea;
    const int petKindsBefore = m_petKinds;
    const RECT neonBefore = m_neonArea;
    m_petArea = {};
    m_petKinds = 0;
    m_neonArea = {};
    // (A title scrolling says so as it's drawn; kept while nothing's drawn,
    // in its pauses.)
    m_mediaMarquee = false;
    m_bannerMarquee = false;
    auto* target = m_canvas.target.get();
    const float scale = m_scale;
    const float iconScale = IconScale();

    winrt::com_ptr<ID2D1SolidColorBrush> brush;
    // Opaque (only the glass theme lets what's behind show, by its own
    // opacity).
    brush.copy_from(m_canvas.SolidBrush(Bg(1)));
    // Over the Liquid Glass (once it shows), the shapes are only there to
    // take the mouse: the glass has the color (see GlassLayer).
    const bool liquid = LiquidGlassOn() && !m_away;
    const bool overLiquid = liquid && m_liquid.Shown();
    m_liquidShapes.clear();
    auto addLiquid = [&](const D2D1_RECT_F& rect, float radius,
                         float opacity) {
        GlassShape shape;
        shape.rect = rect;
        shape.radius = radius;
        shape.tint = Bg(GlassTint(LiquidTint()));
        shape.opacity = opacity;
        m_liquidShapes.push_back(shape);
    };

    if (m_bar) {
        // Hidden with only the clock (islandHideClock): the bar closes into
        // a small pill with the time in its edge's middle (where the mouse
        // brings it back, as on the line).
        const float clock = (float)std::clamp(m_hiddenClock, -0.05, 1.1);
        // Or into a thin line (islandBarAutoHide), the Island's.
        const float barLine = (float)std::clamp(m_barLine, 0.0, 1.1);
        if ((g_settings.islandHideClock || clock > 0) && !m_away) {
            const D2D1_RECT_F small = HiddenClockRect(scale);
            // (Where it is on the screen, for a window under it, and for
            // a banner under it, see BarShapeBottom.)
            m_hiddenClockScreen = {m_position.x + (LONG)small.left,
                                   m_position.y + (LONG)small.top,
                                   m_position.x + (LONG)std::ceil(small.right),
                                   m_position.y + (LONG)std::ceil(small.bottom)};
        }
        // Over the frosted glass, its strip has the color (see UpdateGlass);
        // the bar only takes the mouse. See-through (islandBarClear), only
        // its items show.
        const bool clear = BarClear();
        // The line: an invisible strip along the edge takes the mouse (as
        // long as chosen, islandActivationWidth, or the bar's whole length,
        // islandZoneAsPill), so the mouse pushed against the edge reaches it
        // rather than the window behind; a few rows more where another
        // monitor lies across the edge, like the Island's.
        const float hover = (float)std::clamp(m_lineHover, 0.0, 1.2);
        if ((barLine > 0.5f ||
             (m_hiddenPet && BarHidesToLine() && clock > 0.5f)) &&
            !m_away) {
            const float along = m_vertical ? m_pill.bottom - m_pill.top
                                           : m_pill.right - m_pill.left;
            const float zone =
                g_settings.islandZoneAsPill
                    ? along
                    : std::min(along, std::round(
                                          g_settings.islandActivationWidth *
                                          scale));
            // (The Bar is never against the bottom, see AtBottom.)
            FillEdgeStrip(target, brush.get(), zone, scale);
            brush->SetColor(Bg(1));
        }
        if (m_barBlurred || overLiquid || clear) {
            brush->SetColor(D2D1::ColorF(0, 0, 0, 1.0f / 255));
        }
        if (clock > 0.001f || barLine > 0.001f) {
            // The pill closes into the small pill with the time, or into the
            // line (they take turns: a window coming under the pill, or
            // going).
            D2D1_RECT_F rect = m_pill;
            if (clock > 0.001f) {
                const D2D1_RECT_F small = HiddenClockRect(scale);
                rect = RectToward(m_pill, small, clock);
            }
            if (barLine > 0.001f) {
                const D2D1_RECT_F thin = EdgeLineRect(
                    (kLineWidth + (kLineHoverWidth - kLineWidth) * hover) *
                        scale,
                    (kLineHeight + kLineHoverGrowth * hover) * scale);
                rect = RectToward(rect, thin, barLine);
            }
            // A text bubble: it grows out of them (see EdgeTextWanted).
            const float edgeText = EdgeTextAmount(NowSeconds());
            if (edgeText > 0) {
                const D2D1_RECT_F wide = EdgeTextRect(scale);
                rect = RectToward(rect, wide, edgeText);
            }
            const float k = std::min(std::max(clock, barLine), 1.0f);
            const float gray = std::clamp(barLine, 0.0f, 1.0f);
            const float radius =
                std::min(rect.bottom - rect.top, rect.right - rect.left) / 2 *
                std::max(k, 0.0f);
            // (A see-through or frosted bar: its pill colored as it closes.)
            D2D1_COLOR_F fill = Bg(1);
            if (clear || (g_settings.islandFrosted && g_transparencyEffects)) {
                fill.a *= std::clamp(std::max(clock, barLine) * 2, 0.0f, 1.0f);
            }
            // (Only the pet on the small pill: as see-through as the line.
            // A banner drops apart under it: the pill keeps what it shows.)
            const float petClear = PetPillSeeThrough(
                clock * (1 - std::clamp(edgeText * 2, 0.0f, 1.0f)));
            if (liquid) {
                addLiquid(rect, radius,
                          (float)std::clamp(m_appear, 0.0, 1.0) * (1 - gray) *
                              (1 - petClear));
            }
            if (overLiquid) {
                fill = D2D1::ColorF(0, 0, 0, 1.0f / 255);
            }
            // The line is light, to be seen over dark and light windows
            // alike, as see-through as chosen (islandLineOpacity); over the
            // Liquid Glass only it has a color.
            if (gray > 0) {
                const D2D1_COLOR_F lineColor = MinimizedLineColor(0.74f);
                fill = overLiquid
                           ? MinimizedLineColor(
                                 std::max(0.74f * gray, 1.0f / 255))
                           : D2D1_COLOR_F{
                                 fill.r + (lineColor.r - fill.r) * gray,
                                 fill.g + (lineColor.g - fill.g) * gray,
                                 fill.b + (lineColor.b - fill.b) * gray,
                                 fill.a + (lineColor.a - fill.a) * gray};
            }
            brush->SetOpacity(
                (1 - gray * (1 - g_settings.islandLineOpacity / 100.0f)) *
                (1 - petClear));
            brush->SetColor(fill);
            target->FillRoundedRectangle({rect, radius, radius}, brush.get());
            const float edge =
                (overLiquid ? 0.0f
                            : 0.10f * EdgeAmount() * std::max(k, 0.0f)) +
                0.3f * gray;
            if (edge > 0) {
                brush->SetColor(Fg(edge));
                DrawInsetEdge(target, rect, radius, brush.get());
            }
            brush->SetOpacity(1);
            // (The Vice theme's neon line going as it closes, not on a
            // see-through bar.)
            if (!clear) {
                DrawViceEdge(target, rect, radius, nullptr,
                             ViceAmount() *
                                 (1 - std::clamp(k * 3, 0.0f, 1.0f)));
            }
            // The timer's fill along its line too, as on the pill's line
            // (not as the small clock, nor with a banner or a text bubble).
            if (m_fillTimer && clock <= 0.001f) {
                const float lineFill =
                    (float)std::clamp(m_fillAmount, 0.0, 1.0) *
                    std::clamp(barLine, 0.0f, 1.0f) *
                    (1 - std::clamp(BannerMorph() * 3, 0.0f, 1.0f)) *
                    (1 - std::clamp(edgeText * 2, 0.0f, 1.0f));
                if (lineFill > 0.01f) {
                    DrawFill(target, brush.get(), rect, radius, nullptr,
                             lineFill, true);
                }
            }
            if (clock > 0.05f && edgeText < 0.5f) {
                DrawHiddenPillContents(
                    target, brush.get(), rect,
                    std::clamp((clock - 0.3f) / 0.5f, 0.0f, 1.0f) *
                        (1 - std::clamp(edgeText * 2, 0.0f, 1.0f)),
                    scale);
            }
            if (edgeText > 0.05f && BannerMorph() < 0.01f) {
                DrawEdgeText(target, brush.get(), rect, edgeText);
            }
        } else {
            if (liquid) {
                addLiquid(m_pill, 0, (float)std::clamp(m_appear, 0.0, 1.0));
            }
            target->FillRectangle(m_pill, brush.get());
        }
        if (const float corner = BarInnerCorner();
            corner > 0 && !clear && !liquid && clock <= 0.001f &&
            barLine <= 0.001f) {
            if (m_vertical) {
                const float x = m_sideLeft ? m_pill.right : m_pill.left;
                const float out = m_sideLeft ? 1.0f : -1.0f;
                FillInnerCorner(target, brush.get(), {x, m_pill.top},
                                {0, 1}, {out, 0}, corner);
                FillInnerCorner(target, brush.get(), {x, m_pill.bottom},
                                {0, -1}, {out, 0}, corner);
            } else {
                FillInnerCorner(target, brush.get(),
                                {m_pill.left, m_pill.bottom}, {1, 0}, {0, 1},
                                corner);
                FillInnerCorner(target, brush.get(),
                                {m_pill.right, m_pill.bottom}, {-1, 0}, {0, 1},
                                corner);
            }
        }
        // Its faint line along the edge facing the screen (giving way to the
        // Vice theme's neon one, below).
        if (!clear && clock <= 0.001f && barLine <= 0.001f) {
            brush->SetColor(Fg(0.08f * (1 - ViceAmount())));
            target->FillRectangle(
                !m_vertical ? D2D1_RECT_F{m_pill.left, m_pill.bottom - 1,
                                          m_pill.right, m_pill.bottom}
                : m_sideLeft ? D2D1_RECT_F{m_pill.right - 1, m_pill.top,
                                           m_pill.right, m_pill.bottom}
                             : D2D1_RECT_F{m_pill.left, m_pill.top,
                                           m_pill.left + 1, m_pill.bottom},
                brush.get());
        }
        // Her light in its background (islandPetGlow), and the Vice theme's
        // neon line along it (going as it closes, above), not on a
        // see-through bar nor as it closes.
        if (!clear && clock <= 0.001f && barLine <= 0.001f) {
            DrawPillGlow(target, m_pill, 0, nullptr, 1);
            DrawViceEdge(target, m_pill, 0, nullptr, ViceAmount());
        }
        // A new notification: a banner drops out of the bar's middle, like a
        // panel out of an item.
        const float banner = BannerMorph();
        // A download's progress or the battery charging: the whole bar
        // filling (not with a banner open, nor closed into the clock).
        if (const float fill = (float)std::clamp(m_fillAmount, 0.0, 1.0) *
                               (1 - std::clamp(banner * 3, 0.0f, 1.0f)) *
                               (1 - std::clamp(clock * 3, 0.0f, 1.0f)) *
                               (1 - std::clamp(barLine * 3, 0.0f, 1.0f));
            fill > 0.01f) {
            DrawFill(target, brush.get(), m_pill, 0, nullptr, fill);
        }
        if (banner > 0) {
            const D2D1_RECT_F open = BannerRect();
            const float middle = (open.left + open.right) / 2;
            const float from = std::round(30 * scale);
            const float edge = BarShapeBottom();
            const D2D1_RECT_F start{middle - from, edge, middle + from, edge};
            const D2D1_RECT_F rect = RectToward(start, open, banner);
            const float radius =
                std::min(BannerRadius(),
                         std::min(rect.bottom - rect.top,
                                  rect.right - rect.left) /
                             2);
            const float opacity = std::clamp(banner * 3, 0.0f, 1.0f);
            D2D1_COLOR_F fill = Bg(1);
            fill.a *= opacity;
            if (liquid) {
                addLiquid(rect, radius,
                          opacity * (float)std::clamp(m_appear, 0.0, 1.0));
            }
            if (overLiquid) {
                fill = D2D1::ColorF(0, 0, 0, 1.0f / 255);
            }
            brush->SetColor(fill);
            target->FillRoundedRectangle({rect, radius, radius}, brush.get());
            if (!overLiquid) {
                brush->SetColor(Fg(0.10f * EdgeAmount() * opacity));
                DrawInsetEdge(target, rect, radius, brush.get());
            }
            // (The Vice theme's neon line along it too, like the bar's.)
            DrawViceEdge(target, rect, radius, nullptr,
                         ViceAmount() * opacity);
        }
    } else {
        // Between the thin line (0) and the pill (1).
        const float e = (float)std::clamp(m_expand, 0.0, 1.1);
        const float centerX = (m_pill.left + m_pill.right) / 2;
        const float centerY = (m_pill.top + m_pill.bottom) / 2;
        const float hover = (float)std::clamp(m_lineHover, 0.0, 1.2);
        // An invisible strip along the edge (as long as chosen, see
        // islandActivationWidth), so the mouse pushed against it reaches the
        // line rather than the window behind it; also with the line unseen.
        // Only as thick as the line under the mouse at a screen's edge:
        // thicker, the mouse passing near the edge (a browser's tabs) brought
        // the island back (#6468); with another monitor across that edge the
        // mouse goes past it, so a few rows more there. (Notches hiding
        // together: each one has its line, any one bringing them all back.)
        // (A line that doesn't open the island has none: the mouse goes to
        // the windows below.)
        if (e < 0.5f && BannerMorph() <= 0 && LineOpens()) {
            FillEdgeStrip(target, brush.get(), ActivationLength(scale), scale);
        }
        const D2D1_RECT_F line = EdgeLineRect(
            (kLineWidth + (kLineHoverWidth - kLineWidth) * hover) * scale,
            (kLineHeight + kLineHoverGrowth * hover) * scale);
        D2D1_RECT_F rect = RectToward(line, m_pill, e);
        float lineMix = 1 - std::clamp(e * 2.5f, 0.0f, 1.0f);
        // Only the clock when hidden: the line becomes a small pill with the
        // time (where the mouse brings the island back, as on the line).
        const float clock = (float)std::clamp(m_hiddenClock, -0.05, 1.1) *
                            std::clamp(1 - e, 0.0f, 1.0f);
        if (clock > 0 || (m_minimized && g_settings.islandHideClock)) {
            const D2D1_RECT_F small = HiddenClockRect(scale);
            // (Where it is on the screen, for a window under it; not what's
            // playing's thin pill alone, or the time and it take turns.)
            if (!m_hiddenMusicAlone) {
                m_hiddenClockScreen = {
                    m_position.x + (LONG)small.left,
                    m_position.y + (LONG)small.top,
                    m_position.x + (LONG)std::ceil(small.right),
                    m_position.y + (LONG)std::ceil(small.bottom)};
            }
            if (clock > 0) {
                rect = RectToward(rect, small, clock);
                lineMix *= 1 - std::clamp(clock, 0.0f, 1.0f);
            }
        }
        // (Only the pet on the small pill: as see-through as the line, not
        // as a banner or a peeking app grows out of it.)
        float petClear = PetPillSeeThrough(clock);
        // A new app peeking out: the line becomes a small black pill.
        const float peek = PeekAmount(NowSeconds());
        if (peek > 0) {
            // Against the edge, where the pill would be.
            const float peekLength = 46 * scale;
            const float peekThickness = 30 * scale;
            D2D1_RECT_F small;
            if (m_vertical) {
                const float left =
                    m_sideLeft ? m_pill.left : m_pill.right - peekThickness;
                small = {left, centerY - peekLength / 2, left + peekThickness,
                         centerY + peekLength / 2};
            } else {
                const float top =
                    AtBottom() ? m_pill.bottom - peekThickness : m_pill.top;
                small = {centerX - peekLength / 2, top,
                         centerX + peekLength / 2, top + peekThickness};
            }
            rect = RectToward(rect, small, peek);
            lineMix *= 1 - std::clamp(peek, 0.0f, 1.0f);
        }
        // A text bubble while minimized: the line or the small pill with the
        // time grows into it (see EdgeTextWanted).
        const float edgeText = EdgeTextAmount(NowSeconds());
        if (edgeText > 0) {
            const D2D1_RECT_F wide = EdgeTextRect(scale);
            rect = RectToward(rect, wide, edgeText);
            lineMix *= 1 - std::clamp(edgeText, 0.0f, 1.0f);
        }
        // A new notification: the pill stretches into the banner.
        const float banner = BannerMorph();
        if (banner > 0) {
            const D2D1_RECT_F open = BannerRect();
            rect = RectToward(rect, open, banner);
        }
        // Black, not the line's gray, as the banner opens.
        lineMix *= 1 - std::clamp(banner * 3, 0.0f, 1.0f);
        // Showing or hiding: out of (or into) a dot in its middle.
        const float open = AppearOpen();
        if (open < 1.12f && std::fabs(open - 1) > 0.0005f) {
            const float dot = std::round(10 * scale);
            const float dotY = (rect.top + rect.bottom) / 2;
            const D2D1_RECT_F from{centerX - dot / 2, dotY - dot / 2,
                                   centerX + dot / 2, dotY + dot / 2};
            rect = RectToward(from, rect, open);
            // Not smaller than the dot while bouncing back.
            if (rect.right - rect.left < dot) {
                rect.left = centerX - dot / 2;
                rect.right = centerX + dot / 2;
            }
        }
        // Round ends, whichever way it stands (a notch: its curves' size).
        const float pillRadius =
            std::min(rect.bottom - rect.top, rect.right - rect.left) / 2;
        // (Corners chosen less round: the pill's, not its line's.)
        const float shapeRadius =
            m_notch >= 0
                ? std::min(pillRadius, NotchCurve())
                : pillRadius *
                      (g_settings.islandPillCorners +
                       (100 - g_settings.islandPillCorners) * lineMix) /
                      100;
        const float bannerRadius = BannerRadius();
        const float radius = std::min(
            pillRadius,
            shapeRadius + (bannerRadius - shapeRadius) *
                              std::clamp(banner, 0.0f, 1.0f) *
                              std::clamp(open, 0.0f, 1.0f));
        // The line is light, to be seen over dark and light windows alike.
        // (Over the Liquid Glass, only the line has a color, fading as the
        // pill opens, and the glass shows as much as it's gone.)
        const D2D1_COLOR_F background = Bg(1);
        const D2D1_COLOR_F lineColor = MinimizedLineColor(0.74f);
        brush->SetColor(
            overLiquid
                ? MinimizedLineColor(std::max(0.74f * lineMix, 1.0f / 255))
                : D2D1_COLOR_F{
                      background.r + (lineColor.r - background.r) * lineMix,
                      background.g + (lineColor.g - background.g) * lineMix,
                      background.b + (lineColor.b - background.b) * lineMix,
                      background.a + (lineColor.a - background.a) * lineMix});
        // A notch against the top edge: square there, its curves growing
        // out of the line as it opens (and staying with a banner).
        ID2D1PathGeometry* notchFill = nullptr;
        ID2D1PathGeometry* notchLine = nullptr;
        // (The Liquid Glass under it as much as the line, the pet's
        // see-through small pill and the dot's growing leave.)
        const float liquidOpacity =
            (1 - lineMix) * AppearFade() *
            (1 - PetPillSeeThrough(
                     clock * (1 - std::clamp(banner * 3, 0.0f, 1.0f)) *
                     (1 - std::clamp(edgeText * 2, 0.0f, 1.0f))));
        if (m_notch >= 0 && rect.top < 0.5f) {
            const float shoulder = NotchShoulderWidth() *
                                   std::clamp(e, 0.0f, 1.0f) *
                                   std::clamp(open, 0.0f, 1.0f);
            const bool edgeLeft = rect.left <= m_notchEdgeLeft + 0.5f;
            const bool edgeRight = rect.right >= m_notchEdgeRight - 0.5f;
            const std::array<float, 8> key{
                rect.left, rect.top, rect.right,      rect.bottom,
                radius,    shoulder, (float)edgeLeft, (float)edgeRight};
            if (key != m_notchShapeKey || !m_notchFill || !m_notchLine) {
                m_notchShapeKey = key;
                m_notchFill = NotchGeometry(m_d2d.get(), rect, radius, shoulder,
                                            edgeLeft, edgeRight, true);
                m_notchLine = NotchGeometry(m_d2d.get(), rect, radius, shoulder,
                                            edgeLeft, edgeRight, false);
            }
            notchFill = m_notchFill.get();
            notchLine = m_notchLine.get();
            if (liquid) {
                addLiquid(rect, radius, liquidOpacity);
                GlassShape& shape = m_liquidShapes.back();
                shape.shoulder = shoulder;
                shape.edgeLeft = edgeLeft;
                shape.edgeRight = edgeRight;
            }
        } else if (liquid) {
            addLiquid(rect, radius, liquidOpacity);
        }
        // The line as see-through as chosen (islandLineOpacity), not shown
        // when it doesn't open the island (only the chosen notch's does,
        // #6468); the pill, a peeking app and a banner opening out of it as
        // usual.
        // (Faded away after a while, see islandLineFade.)
        const float lineOpacity =
            LineOpens()
                ? g_settings.islandLineOpacity / 100.0f * (float)m_lineFade
                : 0.0f;
        petClear *= (1 - std::clamp(banner * 3, 0.0f, 1.0f)) *
                    (1 - std::clamp(peek * 3, 0.0f, 1.0f)) *
                    (1 - std::clamp(edgeText * 2, 0.0f, 1.0f));
        brush->SetOpacity((1 - lineMix * (1 - lineOpacity)) * (1 - petClear));
        // (Over the Liquid Glass, its own bright edge; only the line's.)
        const float edge =
            (overLiquid ? 0.0f : 0.10f * EdgeAmount()) + 0.3f * lineMix;
        if (notchFill && notchLine) {
            target->FillGeometry(notchFill, brush.get());
            brush->SetColor(Fg(edge));
            target->DrawGeometry(notchLine, brush.get(), 1);
        } else {
            target->FillRoundedRectangle({rect, radius, radius}, brush.get());
            brush->SetColor(Fg(edge));
            DrawInsetEdge(target, rect, radius, brush.get());
        }
        brush->SetOpacity(1);
        // Her light in its background (islandPetGlow): not as its line,
        // nor with a banner, a peek or only the clock, coming with the
        // contents.
        if (const float glow =
                (1 - lineMix) * (1 - std::clamp(banner * 3, 0.0f, 1.0f)) *
                (float)std::clamp((m_expand - 0.6) / 0.4, 0.0, 1.0);
            glow > 0.01f && clock < 0.05f && peek < 0.05f) {
            DrawPillGlow(target, rect, radius, notchFill, glow);
        }
        // The Vice theme's neon line along its edge facing the screen's
        // middle: coming as it opens out of its line or its dot, and on a
        // banner, not on the small pills of a peeking app or the clock.
        const float neon =
            (1 - lineMix) * std::clamp(open, 0.0f, 1.0f) *
            (1 - std::clamp(std::max(clock, peek) * 3, 0.0f, 1.0f) *
                     (1 - std::clamp(banner, 0.0f, 1.0f)));
        DrawViceEdge(target, rect, radius, notchFill, ViceAmount() * neon,
                     notchLine);
        // A download's progress or the battery charging: the pill filling
        // (not as its line, nor with a banner open).
        if (const float fill = (float)std::clamp(m_fillAmount, 0.0, 1.0) *
                               (1 - lineMix) *
                               (1 - std::clamp(banner * 3, 0.0f, 1.0f));
            fill > 0.01f) {
            DrawFill(target, brush.get(), rect, radius, notchFill, fill);
        }
        // The timer's fill along the minimized line itself (what the pill's
        // above does, as the line shows).
        if (m_fillTimer && LineOpens()) {
            const float lineFill =
                (float)std::clamp(m_fillAmount, 0.0, 1.0) * lineMix *
                (float)std::clamp(m_lineFade, 0.0, 1.0) *
                (1 - std::clamp(banner * 3, 0.0f, 1.0f));
            if (lineFill > 0.01f) {
                DrawFill(target, brush.get(), rect, radius, notchFill,
                         lineFill, true);
            }
        }
        // Its ring: not as its line, nor with a banner open or only the clock.
        if (const float ring =
                (1 - lineMix) * (1 - std::clamp(banner * 3, 0.0f, 1.0f));
            ring > 0.01f && clock < 0.05f && BatteryRingHere()) {
            DrawBatteryRing(target, brush.get(), rect, radius, notchLine, ring);
        }
        if (clock > 0.05f && peek < 0.05f && banner < 0.01f &&
            edgeText < 0.5f) {
            DrawHiddenPillContents(
                target, brush.get(), rect,
                std::clamp((clock - 0.3f) / 0.5f, 0.0f, 1.0f) * AppearFade() *
                    (1 - std::clamp(edgeText * 2, 0.0f, 1.0f)),
                scale);
        }
        if (edgeText > 0.05f && banner < 0.01f) {
            DrawEdgeText(target, brush.get(), rect, edgeText * AppearFade());
        }
        if (peek > 0.05f && !m_peekApp.empty() && banner < 0.01f) {
            const float size = 18 * scale * std::clamp(peek, 0.0f, 1.1f);
            const float middleX = (rect.left + rect.right) / 2;
            const float middleY = (rect.top + rect.bottom) / 2;
            const D2D1_RECT_F icon{middleX - size / 2, middleY - size / 2,
                                   middleX + size / 2, middleY + size / 2};
            const float opacity = std::clamp((peek - 0.3f) / 0.5f, 0.0f, 1.0f);
            DrawAppIcon(target, brush.get(), m_peekApp, icon, opacity, false);
            const float dot = 3.5f * scale * std::clamp(peek, 0.0f, 1.0f);
            brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f, opacity));
            target->FillEllipse({{icon.right - dot / 2, icon.top + dot / 2},
                                 dot,
                                 dot},
                                brush.get());
        }
        // The settings bubble: grows out of the island's edge (out of the
        // line when minimized), away while a banner opens.
        const float gear = GearAmount(NowSeconds()) *
                           (1 - std::clamp(banner * 3, 0.0f, 1.0f));
        if (gear > 0.001f && m_iconFormat && !EdgeTextWanted()) {
            const D2D1_RECT_F full = GearBubbleRect();
            D2D1_POINT_2F anchor{(full.left + full.right) / 2, full.top};
            if (m_vertical) {
                anchor = {m_sideLeft ? full.left : full.right,
                          (full.top + full.bottom) / 2};
            } else if (AtBottom()) {
                anchor.y = full.bottom;
            }
            const float k = std::clamp(gear, 0.0f, 1.1f);
            const D2D1_RECT_F bubble{anchor.x + (full.left - anchor.x) * k,
                                     anchor.y + (full.top - anchor.y) * k,
                                     anchor.x + (full.right - anchor.x) * k,
                                     anchor.y + (full.bottom - anchor.y) * k};
            const float opacity = std::clamp(gear * 1.6f, 0.0f, 1.0f);
            DrawGearBubble(target, brush.get(), bubble, gear, opacity,
                           m_hover == IslandItem::SettingsBubble);
        }
    }

    // The contents fade in near the end of expanding, and away as the banner
    // opens.
    // The contents come at the end of opening out of the dot.
    const float appearContents =
        m_bar ? 1.0f : std::clamp((AppearOpen() - 0.7f) / 0.3f, 0.0f, 1.0f);
    // (The Bar's, away as it closes into the clock or the line.)
    const float contentOpacity =
        appearContents *
        (m_bar ? 1.0f - (float)std::clamp(
                            std::max(m_hiddenClock, m_barLine) * 3, 0.0, 1.0)
               : (float)std::clamp((m_expand - 0.6) / 0.4, 0.0, 1.0) *
                     std::clamp(1.0f - BannerMorph() * 3, 0.0f, 1.0f));

    // The banner's contents: the app's icon, its name and the time, the
    // title and the text.
    const float bannerContents =
        (float)std::clamp((m_bannerAmount - 0.45) / 0.55, 0.0, 1.0) *
        appearContents *
        (1 - (float)std::clamp(m_bannerSwap, 0.0, 1.0));
    if (bannerContents > 0.01f && !BannerPlaced()) {
        DrawBannerContents(target, brush.get(), bannerContents);
    }
    if (contentOpacity > 0.01f) {
        // A list icon cut at its edges is clipped to the list (see
        // TrayListSlot), until the end of its drawing.
        const IslandSlot* trayList = TrayListSlot();
        struct ListClip {
            ID2D1RenderTarget* target;
            bool on;
            ~ListClip() {
                if (on) {
                    target->PopAxisAlignedClip();
                }
            }
        };
        // A pill longer than its screen: its items are clipped to it, and
        // fade at an end with more beyond it.
        // (Inside its straight part: its round ends stay as they are.)
        const float pillEnd =
            std::min(m_pill.right - m_pill.left, m_pill.bottom - m_pill.top) /
            2;
        const D2D1_RECT_F pillView =
            m_vertical ? D2D1_RECT_F{m_pill.left, m_pill.top + pillEnd,
                                     m_pill.right, m_pill.bottom - pillEnd}
                       : D2D1_RECT_F{m_pill.left + pillEnd, m_pill.top,
                                     m_pill.right - pillEnd, m_pill.bottom};
        const bool pillClipped = m_pillOverflow > 0;
        if (pillClipped) {
            target->PushAxisAlignedClip(pillView, D2D1_ANTIALIAS_MODE_ALIASED);
        }
        for (const auto& slot : m_slots) {
            if (slot.font == kTrayListFont) {
                continue;
            }
            const bool clipped = slot.inList && trayList;
            if (clipped) {
                target->PushAxisAlignedClip(trayList->rect,
                                            D2D1_ANTIALIAS_MODE_ALIASED);
            }
            const ListClip listClip{target, clipped};
            // Fading (its group going to another place); dimmed while held
            // with Ctrl (see GroupDrag).
            if (slot.alpha < 0.01f) {
                continue;
            }
            const float slotAlpha =
                slot.alpha * (g_groupDrag.moved && g_groupDrag.owner == this &&
                                      slot.group == g_groupDrag.group
                                  ? 0.3f
                                  : 1.0f);
            struct SlotFade {
                ID2D1RenderTarget* target;
                bool on;
                ~SlotFade() {
                    if (on) {
                        target->PopLayer();
                    }
                }
            };
            if (slotAlpha < 0.999f) {
                target->PushLayer(
                    D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr,
                                          D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                          D2D1::IdentityMatrix(), slotAlpha),
                    nullptr);
            }
            const SlotFade slotFade{target, slotAlpha < 0.999f};
            // Jiggling (see m_jiggle): each item turns a little back and
            // forth around its middle.
            struct SlotTurn {
                ID2D1RenderTarget* target;
                bool on;
                D2D1_MATRIX_3X2_F before;
                ~SlotTurn() {
                    if (on) {
                        target->SetTransform(before);
                    }
                }
            };
            SlotTurn slotTurn{target, m_jiggle > 0.001 && slot.group >= 0 &&
                                          !slot.inList,
                              D2D1::IdentityMatrix()};
            // (What the item is drawn with: its parts drawn scaled or
            // turned on their own take it too.)
            D2D1_MATRIX_3X2_F turn = D2D1::IdentityMatrix();
            if (slotTurn.on) {
                target->GetTransform(&slotTurn.before);
                const float angle =
                    (float)(m_jiggle * 2.2 *
                            std::sin(NowSeconds() * 20.1 + slot.group * 1.7));
                turn = D2D1::Matrix3x2F::Rotation(
                           angle, {(slot.rect.left + slot.rect.right) / 2,
                                   (slot.rect.top + slot.rect.bottom) / 2}) *
                       slotTurn.before;
                target->SetTransform(turn);
            }
            if (slot.font == kPillSeparatorFont) {
                // A thin line between two groups (see IsPillSeparator), half
                // as tall as the pill, across it whichever way it stands.
                const float line = std::max(1.0f, std::round(scale));
                const float across = m_vertical
                                         ? slot.rect.right - slot.rect.left
                                         : slot.rect.bottom - slot.rect.top;
                const float half = std::round(across * 0.25f);
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                const float centerY = (slot.rect.top + slot.rect.bottom) / 2;
                const float x = std::floor(centerX - line / 2 + 0.5f);
                const float y = std::floor(centerY - line / 2 + 0.5f);
                const D2D1_RECT_F bar =
                    m_vertical
                        ? D2D1_RECT_F{centerX - half, y, centerX + half,
                                      y + line}
                        : D2D1_RECT_F{x, centerY - half, x + line,
                                      centerY + half};
                const float amount =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                // (One just added in the settings glows in the accent
                // color, with a soft halo.)
                const float glow = SeparatorGlow();
                if (glow > 0) {
                    const float grow = std::round(3 * scale);
                    brush->SetColor(Accent(0.35f * glow * amount));
                    target->FillRectangle({bar.left - grow, bar.top - grow,
                                           bar.right + grow, bar.bottom + grow},
                                          brush.get());
                }
                brush->SetColor(glow > 0
                                    ? Accent((0.3f + 0.7f * glow) * amount)
                                    : Fg(0.3f * amount));
                target->FillRectangle(bar, brush.get());
                continue;
            }
            // (An app's or a tray icon's by its key, what's playing's by its
            // part.)
            // (komorebi's workspace dots each on its own too.)
            const bool byText = slot.item == IslandItem::App ||
                                slot.item == IslandItem::TrayIcon ||
                                slot.item == IslandItem::QuickAction ||
                                slot.item == IslandItem::KomorebiWorkspace ||
                                slot.item == IslandItem::GlazeWorkspace;
            const bool byPart = slot.item == IslandItem::Media;
            const bool hovered =
                (slot.item == m_hover ||
                 (slot.item == IslandItem::TrayIcon &&
                  m_hover == IslandItem::TrayPin)) &&
                (byText   ? SlotKey(slot) == m_hoverApp
                 : byPart ? MediaSlotPart(slot) == m_hoverApp
                          : true);
            // Lighting up smoothly (by the item, wherever it moves).
            const float lit = m_hoverFades.Get(
                HoverKey((int)slot.item,
                         byText ? (long long)(std::hash<std::wstring>{}(
                                                  SlotKey(slot)) &
                                              0xFFFFFFFFFF)
                         : byPart ? (slot.font == 6 ? 1 : 2)
                                  : 0),
                hovered || (slot.item == IslandItem::Overflow && m_trayOpen));
            // An item drawn in parts side by side (the battery's or the
            // volume's icon and its %): one highlight over all of them,
            // drawn with the first part (two overlapped into a darker
            // middle).
            D2D1_RECT_F area = slot.rect;
            bool laterPart = false;
            if (lit > 0.01f && !byText && !byPart) {
                const float reach = std::round(8 * scale);
                for (const auto& other : m_slots) {
                    if (&other == &slot || other.item != slot.item ||
                        other.group != slot.group || other.alpha < 0.01f ||
                        other.font == kTrayListFont) {
                        continue;
                    }
                    const bool touches =
                        m_vertical ? other.rect.top <= area.bottom + reach &&
                                         other.rect.bottom >= area.top - reach
                                   : other.rect.left <= area.right + reach &&
                                         other.rect.right >= area.left - reach;
                    if (!touches) {
                        continue;
                    }
                    if (&other < &slot) {
                        laterPart = true;
                        break;
                    }
                    area = {std::min(area.left, other.rect.left),
                            std::min(area.top, other.rect.top),
                            std::max(area.right, other.rect.right),
                            std::max(area.bottom, other.rect.bottom)};
                }
            }
            if (lit > 0.01f && !laterPart && g_settings.islandHoverHighlight) {
                const float inset = std::round(4 * scale);
                const D2D1_RECT_F rect =
                    m_vertical
                        ? D2D1_RECT_F{area.left + inset, area.top - inset / 2,
                                      area.right - inset,
                                      area.bottom + inset / 2}
                        : D2D1_RECT_F{area.left - inset / 2, area.top + inset,
                                      area.right + inset / 2,
                                      area.bottom - inset};
                const float radius = (rect.bottom - rect.top) / 2;
                brush->SetColor(Fg(0.16f * contentOpacity * lit));
                GlassFill(target, {rect, radius, radius}, brush.get());
            }
            if (slot.item == IslandItem::Overflow && m_iconFormat) {
                // ‹ turning into › as the list opens (into ⌄ for a list of
                // their own, see AnimationFrame).
                const D2D1_POINT_2F center{
                    (slot.rect.left + slot.rect.right) / 2,
                    (slot.rect.top + slot.rect.bottom) / 2};
                // Pointing up when upright, down once open.
                target->SetTransform(
                    D2D1::Matrix3x2F::Rotation(
                        180 - (float)(m_trayArrow * 180) +
                            (m_vertical ? 90.0f : 0.0f),
                        center) *
                    turn);
                brush->SetColor(Fg(0.95f * contentOpacity));
                DrawGlyph(target, slot.text.c_str(), (UINT32)slot.text.size(),
                          m_smallIconFormat.get(), slot.rect,
                          brush.get());
                target->SetTransform(turn);
                // A dot under it while it's kept open.
                if (m_trayKeepOpen) {
                    const float dot = 1.6f * scale;
                    brush->SetColor(
                        Fg(0.7f * contentOpacity));
                    target->FillEllipse(
                        {{center.x, slot.rect.bottom - 5 * scale}, dot, dot},
                        brush.get());
                }
                continue;
            }
            if (slot.font == 6) {
                // What's playing: the note turning into the cover, and the
                // title next to it.
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const float title = (float)std::clamp(m_mediaTitleRoom, 0.0, 1.0);
                // (Only the cover: no text, and the cover where the note was.)
                const float text = (float)std::clamp(m_mediaTextRoom, 0.0, 1.0);
                const float words = title * text;
                const float press =
                    m_press.target == (int)IslandItem::Media
                        ? (float)m_press.Amount(NowSeconds())
                        : 0.0f;
                const float size = std::round(kIslandPictureSize * iconScale) *
                                   (1 - 0.15f * std::clamp(press, -0.3f, 1.0f));
                const float middle = (slot.rect.top + slot.rect.bottom) / 2;
                // Where the cover sits: from the note's middle to the left.
                const float noteCenter =
                    slot.rect.left + std::round(kIslandIconSlot * iconScale) / 2;
                const float coverCenter =
                    noteCenter + (slot.rect.left + std::round(2 * scale) +
                                  size / 2 - noteCenter) *
                                     words;
                const D2D1_RECT_F cover{coverCenter - size / 2, middle - size / 2,
                                        coverCenter + size / 2,
                                        middle + size / 2};
                target->PushAxisAlignedClip(slot.rect,
                                            D2D1_ANTIALIAS_MODE_ALIASED);
                ID2D1Bitmap* bitmap = MediaCover();
                // Rounded, filled keeping its proportions.
                auto drawCover = [&](ID2D1Bitmap* image, float alpha) {
                    if (!image || alpha <= 0.004f) {
                        return;
                    }
                    const D2D1_ROUNDED_RECT coverRound{
                        cover, std::round(4 * scale), std::round(4 * scale)};
                    if (!m_coverShape ||
                        memcmp(&coverRound, &m_coverShapeRect,
                               sizeof(coverRound)) != 0) {
                        m_coverShape = nullptr;
                        m_d2d->CreateRoundedRectangleGeometry(
                            coverRound, m_coverShape.put());
                        m_coverShapeRect = coverRound;
                    }
                    winrt::com_ptr<ID2D1RoundedRectangleGeometry> clip =
                        m_coverShape;
                    target->PushLayer(
                        D2D1::LayerParameters(D2D1::InfiniteRect(), clip.get(),
                                              D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                              D2D1::IdentityMatrix(), alpha),
                        nullptr);
                    const D2D1_SIZE_F bitmapSize = image->GetSize();
                    const float fill = std::max(
                        size / std::max(bitmapSize.width, 1.0f),
                        size / std::max(bitmapSize.height, 1.0f));
                    const float w = bitmapSize.width * fill;
                    const float h = bitmapSize.height * fill;
                    DrawBitmapSmooth(target, image,
                                     {coverCenter - w / 2, middle - h / 2,
                                      coverCenter + w / 2, middle + h / 2});
                    target->PopLayer();
                };
                const float coverSwap =
                    m_mediaCoverBefore
                        ? (float)std::clamp(m_mediaCoverSwap, 0.0, 1.0)
                        : 0.0f;
                if (title > 0.01f) {
                    drawCover(m_mediaCoverBefore.get(),
                              shown * title * coverSwap);
                    drawCover(bitmap, shown * title * (1 - coverSwap));
                }
                // The note, fading as the cover comes (or staying, without a
                // cover).
                const float note = bitmap ? 1 - title : 1.0f;
                if (note > 0.01f && m_iconFormat) {
                    brush->SetColor(Fg(0.95f * shown * note));
                    DrawGlyph(target, &kGlyphMusic, 1, m_iconFormat.get(),
                              cover, brush.get());
                }
                if (words > 0.01f && m_mediaTitleFormat) {
                    const float textLeft = slot.rect.left + std::round(2 * scale) +
                                           size + std::round(8 * scale);
                    const float textRight = std::max(
                        textLeft, slot.rect.right - std::round(4 * scale));
                    // The title before goes up and away as the new one comes
                    // up from below.
                    const float swap =
                        (float)std::clamp(m_mediaSwap, 0.0, 1.0);
                    const float rise = std::round(10 * scale);
                    if (swap > 0.004f && !m_mediaTitleBefore.empty()) {
                        brush->SetColor(Fg(0.92f * shown * words * swap));
                        target->DrawText(
                            m_mediaTitleBefore.c_str(),
                            (UINT32)m_mediaTitleBefore.size(),
                            m_mediaTitleFormat.get(),
                            {textLeft, slot.rect.top - rise * (1 - swap),
                             std::max(textRight,
                                      textLeft + (float)m_mediaTitleWidth),
                             slot.rect.bottom - rise * (1 - swap)},
                            brush.get());
                    }
                    brush->SetColor(Fg(0.92f * shown * words * (1 - swap)));
                    // Too long, while it plays (see MediaTitleScrolls): it
                    // scrolls to its end and back.
                    winrt::com_ptr<IDWriteTextLayout> scrolling;
                    if (MediaTitleScrolls() && swap <= 0.004f &&
                        words > 0.99f &&
                        m_mediaTitleFullWidth > textRight - textLeft + 1 &&
                        (scrolling = CachedLayout(
                             slot.text, m_mediaTitleFormat.get(), 10000,
                             slot.rect.bottom - slot.rect.top,
                             LayoutKind::Leading))) {
                        m_mediaMarquee = true;
                        m_mediaMarqueeDistance =
                            m_mediaTitleFullWidth - (textRight - textLeft);
                        const float shift = (float)MarqueeShift(
                            NowSeconds() - m_mediaMarqueeStart,
                            m_mediaMarqueeDistance, scale);
                        target->PushAxisAlignedClip(
                            {textLeft, slot.rect.top, textRight,
                             slot.rect.bottom},
                            D2D1_ANTIALIAS_MODE_ALIASED);
                        // (Not snapped to whole pixels: a slow scroll
                        // would move in jerks.)
                        target->DrawTextLayout(
                            {textLeft - shift, slot.rect.top}, scrolling.get(),
                            brush.get(), D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
                        target->PopAxisAlignedClip();
                    } else {
                        target->DrawText(
                            slot.text.c_str(), (UINT32)slot.text.size(),
                            m_mediaTitleFormat.get(),
                            {textLeft, slot.rect.top + rise * swap, textRight,
                             slot.rect.bottom + rise * swap},
                            brush.get());
                    }
                }
                // Several apps with media, switched between: a dot each under
                // the cover for a moment, the one shown lit.
                const int sources = (int)m_mediaShown.sources.size();
                const float dotsShown =
                    title * (float)std::clamp(m_mediaDots, 0.0, 1.0);
                if (sources > 1 && dotsShown > 0.01f) {
                    const float dot = std::max(1.0f, 1.1f * scale);
                    const float step = std::round(4 * scale);
                    const float dotsY = std::min(
                        cover.bottom + std::round(3 * scale),
                        slot.rect.bottom - dot - 1);
                    const float dotsLeft =
                        coverCenter - step * (std::min(sources, 5) - 1) / 2.0f;
                    for (int i = 0; i < std::min(sources, 5); i++) {
                        brush->SetColor(
                            Fg((i == m_mediaShown.sourceIndex ? 0.9f : 0.35f) *
                               shown * dotsShown));
                        target->FillEllipse(
                            {{dotsLeft + step * i, dotsY}, dot, dot},
                            brush.get());
                    }
                }
                target->PopAxisAlignedClip();
                continue;
            }
            if (slot.font == kPetFont) {
                DrawPillPet(target, slot,
                            contentOpacity * slot.alpha *
                                std::clamp(slot.scale, 0.0f, 1.0f));
                continue;
            }
            if (slot.font == kToothlessPetFont) {
                DrawPillToothlessPet(target, slot,
                                     contentOpacity * slot.alpha *
                                         std::clamp(slot.scale, 0.0f, 1.0f));
                continue;
            }
            if (slot.font == kEyesFont) {
                DrawEyes(target, m_d2d.get(), brush.get(), slot.rect, m_eyes,
                         ChosenEyeTheme(), ChosenEyeShape(),
                         contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f),
                         NowSeconds());
                continue;
            }
            if (slot.font == kToothlessEyesFont) {
                // Toothless' head, with his own eyes in it (the colors
                // chosen for Toothless' heads, his own shape).
                DrawToothlessHead(
                    target, m_d2d.get(), brush.get(), slot.rect,
                    m_toothlessEyes, ChosenToothlessEyeTheme(), kEyeShapes[0],
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f),
                    NowSeconds());
                continue;
            }
            if (slot.font == kVisualizerFont) {
                // Rounded bars from the middle, as high as the sound.
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const int count = (int)m_vizLevels.size();
                const VizBarsLook look = VizLook(iconScale);
                const float bar = look.bar;
                const float gap = look.gap;
                // (Never out of the pill.)
                const float most = std::min(
                    look.most, slot.rect.bottom - slot.rect.top -
                                   std::round(6 * iconScale));
                const float least = std::min(bar, most);
                const float total = look.total;
                const float middle = (slot.rect.top + slot.rect.bottom) / 2;
                float left = (slot.rect.left + slot.rect.right - total) / 2;
                // In the color chosen; the rainbow: a hue a bar, the whole
                // going around slowly.
                const float alpha = FgIcon(0.95f * shown).a;
                const int color = g_settings.islandVisualizerColor;
                const double turn = NowSeconds() * kRainbowTurns;
                brush->SetColor(color == 0 ? FgIcon(0.95f * shown)
                                           : RgbColor(VisualizerChoiceRgb(color),
                                                      alpha));
                for (int i = 0; i < count; i++) {
                    if (color == kVisualizerRainbow) {
                        brush->SetColor(RgbColor(
                            RainbowRgb(turn + (double)i / std::max(count, 1)),
                            alpha));
                    }
                    const float high = least + (most - least) * m_vizLevels[i];
                    const D2D1_RECT_F rect{left, middle - high / 2,
                                           left + bar, middle + high / 2};
                    target->FillRoundedRectangle({rect, bar / 2, bar / 2},
                                                 brush.get());
                    left += bar + gap;
                }
                continue;
            }
            if (slot.font == kLyricsFont && m_lyricsFormat) {
                // The new line comes up from below as the one before goes up
                // and away. Drawn as wide as the line (see m_lyricsWidth),
                // centered: coming in or going, its room uncovers or covers
                // it, fading, rather than squeezing it.
                // (The first line after a pause, or the last before one:
                // it just comes or goes with its room, without rising.)
                const float amount = std::clamp(slot.scale, 0.0f, 1.0f);
                const float shown = contentOpacity * amount * amount;
                const bool coming = m_lyricsBefore.empty();
                const bool going = m_lyricsLine.empty();
                const float t =
                    going    ? 0.0f
                    : coming ? 1.0f
                             : (float)std::clamp(
                                   (NowSeconds() - m_lyricsChangedAt) /
                                       std::max(AnimationSeconds(0.3), 0.001),
                                   0.0, 1.0);
                const float rise = std::round(10 * m_scale);
                const float center = (slot.rect.left + slot.rect.right) / 2;
                const float half =
                    std::max(slot.rect.right - slot.rect.left, m_lyricsWidth) /
                    2;
                target->PushAxisAlignedClip(slot.rect,
                                            D2D1_ANTIALIAS_MODE_ALIASED);
                if (t < 1 && !m_lyricsBefore.empty()) {
                    brush->SetColor(LyricsColor(0.95f * shown * (1 - t)));
                    target->DrawText(
                        m_lyricsBefore.c_str(), (UINT32)m_lyricsBefore.size(),
                        m_lyricsFormat.get(),
                        {center - half, slot.rect.top - rise * t,
                         center + half, slot.rect.bottom - rise * t},
                        brush.get());
                }
                if (!m_lyricsLine.empty()) {
                    brush->SetColor(LyricsColor(0.95f * shown * t));
                    target->DrawText(
                        m_lyricsLine.c_str(), (UINT32)m_lyricsLine.size(),
                        m_lyricsFormat.get(),
                        {center - half, slot.rect.top + rise * (1 - t),
                         center + half, slot.rect.bottom + rise * (1 - t)},
                        brush.get());
                }
                target->PopAxisAlignedClip();
                if (t < 1 && !going) {
                    StartAnimating();
                }
                continue;
            }
            if (slot.font == kStackedFont && m_usageLabelFormat &&
                m_usageValueFormat) {
                // A small dim label over its value (see StackedWidth).
                const size_t split = slot.text.find(L'\n');
                const std::wstring label = slot.text.substr(0, split);
                const std::wstring value = split == std::wstring::npos
                                               ? std::wstring()
                                               : slot.text.substr(split + 1);
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const float middle = (slot.rect.top + slot.rect.bottom) / 2;
                const float labelHeight = std::round(9 * m_usageScale);
                const float valueHeight = std::round(13 * m_usageScale);
                const float top =
                    std::round(middle - (labelHeight + valueHeight) / 2);
                brush->SetColor(Fg(0.55f * shown));
                target->DrawText(label.c_str(), (UINT32)label.size(),
                                 m_usageLabelFormat.get(),
                                 {slot.rect.left, top, slot.rect.right,
                                  top + labelHeight},
                                 brush.get());
                // (A countdown's or the stopwatch's time: orange, green on
                // a break, like the iPhone's; paused, dimmer.)
                if (slot.item == IslandItem::Timer && slot.action >= 0 &&
                    slot.action < kTimerModes) {
                    const TimerMode mode = (TimerMode)slot.action;
                    const bool rest =
                        mode == TimerMode::Pomodoro && g_timer.onBreak;
                    brush->SetColor(RgbColor(
                        rest ? 0x30D158 : 0xFF9F0A,
                        (TimerClockOf(mode).running ? 0.95f : 0.6f) * shown));
                } else if (slot.item == IslandItem::AiUsage &&
                           slot.action >= kAiCustomAction &&
                           slot.action <
                               kAiCustomAction + (int)g_aiCustom.size()) {
                    const long long now = UnixNow();
                    const AiLimit* tight = AiTightCustom(
                        g_aiCustom[slot.action - kAiCustomAction], now);
                    const int rgb =
                        tight ? AiUsageRgb(AiUsedNow(*tight, now)) : -1;
                    brush->SetColor(rgb >= 0 ? RgbColor(rgb, 0.95f * shown)
                                             : Fg(0.95f * shown));
                } else {
                    brush->SetColor(Fg(0.95f * shown));
                }
                target->DrawText(value.c_str(), (UINT32)value.size(),
                                 m_usageValueFormat.get(),
                                 {slot.rect.left, top + labelHeight,
                                  slot.rect.right,
                                  top + labelHeight + valueHeight},
                                 brush.get());
                continue;
            }
            if (slot.font == 7 && m_usageLabelFormat && m_usageValueFormat) {
                // A use: a small icon and its short name, dim, over its
                // value (which counts to a new one, see UsageText).
                const int index = (int)slot.item - (int)IslandItem::UsageCpu;
                // (In the order of the items: a chip, a memory card, a screen,
                // a chart and a thermometer, the processor's too.)
                static constexpr WCHAR kUsageGlyphs[6] = {
                    0xE950, 0xE964, 0xE7F4, 0xE9D9, 0xE9CA, 0xE9CA};
                const size_t split = slot.text.find(L'\n');
                const std::wstring name =
                    std::wstring(1, kUsageGlyphs[index]) + L" " +
                    slot.text.substr(0, split);
                const std::wstring value = split == std::wstring::npos
                                               ? std::wstring()
                                               : slot.text.substr(split + 1);
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const float middle = (slot.rect.top + slot.rect.bottom) / 2;
                const float nameHeight = std::round(9 * m_usageScale);
                const float valueHeight = std::round(13 * m_usageScale);
                const float top =
                    std::round(middle - (nameHeight + valueHeight) / 2);
                const float width = slot.rect.right - slot.rect.left;
                if (const winrt::com_ptr<IDWriteTextLayout> nameLayout =
                        CachedLayout(name, m_usageLabelFormat.get(), width,
                                     nameHeight, LayoutKind::UsageName,
                                     7 * m_usageScale)) {
                    brush->SetColor(Fg(0.55f * shown));
                    target->DrawTextLayout({slot.rect.left, top},
                                           nameLayout.get(), brush.get());
                }
                const D2D1_RECT_F valueRect{slot.rect.left, top + nameHeight,
                                            slot.rect.right,
                                            top + nameHeight + valueHeight};
                target->PushAxisAlignedClip(
                    {valueRect.left, valueRect.top - 1, valueRect.right,
                     valueRect.bottom + 1},
                    D2D1_ANTIALIAS_MODE_ALIASED);
                brush->SetColor(Fg(0.95f * shown));
                DrawActivityFigures(target, brush.get(), value,
                                    m_usageValueFormat.get(), valueRect);
                target->PopAxisAlignedClip();
                continue;
            }
            if (slot.font == kNamedItemFont && m_itemNameFormat) {
                // komorebi's grid, the desktop's glyph or the app's own icon,
                // then the name (upright, the icon alone); another one comes
                // up from below as the one before slides up and out.
                const bool komorebi = slot.item == IslandItem::KomorebiLayout;
                const ItemWidth& width = komorebi ? m_komorebiWidth
                                                  : m_focusWidth;
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const float iconWidth = std::round(22 * scale);
                const float iconLeft =
                    m_vertical
                        ? (slot.rect.left + slot.rect.right - iconWidth) / 2
                        : slot.rect.left;
                auto drawNamed = [&](const std::wstring& iconKey,
                                     const std::wstring& name, float alpha,
                                     float shift) {
                    if (alpha <= 0.004f) {
                        return;
                    }
                    const D2D1_RECT_F icon{iconLeft, slot.rect.top + shift,
                                           iconLeft + iconWidth,
                                           slot.rect.bottom + shift};
                    if (iconKey.starts_with(L'\x1')) {
                        brush->SetColor(FgIcon(0.95f * alpha));
                        DrawKomorebiIcon(
                            target, brush.get(),
                            {(icon.left + icon.right) / 2,
                             (icon.top + icon.bottom) / 2},
                            iconScale, _wtoi(iconKey.c_str() + 1));
                    } else if (!iconKey.empty()) {
                        const float size = kIslandPictureSize * iconScale;
                        const float middleX = (icon.left + icon.right) / 2;
                        const float middleY = (icon.top + icon.bottom) / 2;
                        DrawAppIcon(target, brush.get(), iconKey,
                                    {middleX - size / 2, middleY - size / 2,
                                     middleX + size / 2, middleY + size / 2},
                                    alpha, true);
                    } else if (m_smallIconFormat) {
                        const WCHAR glyph =
                            komorebi ? kGlyphKomorebiLayout : kGlyphDesktop;
                        brush->SetColor(FgIcon(0.95f * alpha));
                        DrawGlyph(target, &glyph, 1, m_smallIconFormat.get(),
                                  icon, brush.get());
                    }
                    if (!m_vertical) {
                        brush->SetColor(Fg(0.95f * alpha));
                        target->DrawText(
                            name.c_str(), (UINT32)name.size(),
                            m_itemNameFormat.get(),
                            {icon.right, icon.top,
                             slot.rect.right - std::round(4 * scale),
                             icon.bottom},
                            brush.get());
                    }
                };
                const float swap = (float)std::clamp(width.swap, 0.0, 1.0);
                if (swap > 0.004f && !width.nameBefore.empty()) {
                    drawNamed(width.iconBefore, width.nameBefore,
                              shown * swap * swap, -(1 - swap) * 8 * scale);
                }
                drawNamed(width.name.empty() ? std::wstring() : width.icon,
                          width.name.empty() ? slot.text : width.name,
                          shown * (1 - swap * swap), swap * 8 * scale);
                continue;
            }
            if (slot.font == kWorkspaceDotFont) {
                // A workspace's dot: lit for the one shown, faint for one
                // with windows, a ring for an empty one; brighter under the
                // mouse.
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                const bool lit = slot.text.ends_with(L"*");
                const bool windows = slot.text.ends_with(L"+");
                const bool hover =
                    (m_hover == IslandItem::KomorebiWorkspace ||
                     m_hover == IslandItem::GlazeWorkspace) &&
                    m_hoverApp == slot.text;
                const D2D1_ELLIPSE dot{{(slot.rect.left + slot.rect.right) / 2,
                                        (slot.rect.top + slot.rect.bottom) / 2},
                                       3.5f * scale,
                                       3.5f * scale};
                if (lit || windows) {
                    brush->SetColor(Fg((lit ? 0.95f : hover ? 0.65f : 0.45f) *
                                       shown));
                    target->FillEllipse(dot, brush.get());
                } else {
                    brush->SetColor(Fg((hover ? 0.65f : 0.4f) * shown));
                    target->DrawEllipse(
                        {dot.point, dot.radiusX - 0.6f * scale,
                         dot.radiusY - 0.6f * scale},
                        brush.get(), 1.2f * scale);
                }
                continue;
            }
            if (slot.font == 9 && m_textFormat) {
                const size_t tab = slot.text.find(L'\t');
                const std::wstring emoji = slot.text.substr(0, tab);
                const std::wstring temperature =
                    tab == std::wstring::npos ? std::wstring()
                                              : slot.text.substr(tab + 1);
                const float shown =
                    contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f);
                if (!m_weatherEmojiFormat ||
                    m_weatherEmojiScale != m_textScale) {
                    m_weatherEmojiScale = m_textScale;
                    m_weatherEmojiFormat = nullptr;
                    m_dwrite->CreateTextFormat(
                        L"Segoe UI Emoji", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                        13 * m_textScale, L"", m_weatherEmojiFormat.put());
                    if (m_weatherEmojiFormat) {
                        m_weatherEmojiFormat->SetTextAlignment(
                            DWRITE_TEXT_ALIGNMENT_CENTER);
                        m_weatherEmojiFormat->SetParagraphAlignment(
                            DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                    }
                }
                const float emojiWidth = std::round(20 * m_textScale);
                // The weather before fading out, sliding up, as this one
                // comes up from below.
                const float swap =
                    (float)std::clamp(m_weatherSwap, 0.0, 1.0);
                auto drawWeather = [&](const std::wstring& emojiText,
                                       const std::wstring& degrees,
                                       float alpha, float shift) {
                    if (alpha <= 0.004f) {
                        return;
                    }
                    if (m_weatherEmojiFormat) {
                        brush->SetColor(Fg(alpha));
                        const D2D1_RECT_F skyRect{slot.rect.left,
                                                  slot.rect.top + shift,
                                                  slot.rect.left + emojiWidth,
                                                  slot.rect.bottom + shift};
                        // (The picture of an icon set, bigger than the
                        // emoji's font, or the emoji.)
                        if (!IsWeatherSky(emojiText) ||
                            !DrawWeatherPicture(
                                target, brush.get(), emojiText,
                                IconFontFormatFor(
                                    kEmojiFont, std::round(17 * m_textScale),
                                    DWRITE_TEXT_ALIGNMENT_CENTER,
                                    DWRITE_PARAGRAPH_ALIGNMENT_CENTER),
                                skyRect)) {
                            const std::wstring emoji =
                                WeatherSkyEmoji(emojiText);
                            target->DrawText(
                                emoji.c_str(), (UINT32)emoji.size(),
                                m_weatherEmojiFormat.get(), skyRect,
                                brush.get(),
                                D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
                        }
                    }
                    brush->SetColor(Fg(0.95f * alpha));
                    target->DrawText(degrees.c_str(), (UINT32)degrees.size(),
                                     m_textFormat.get(),
                                     {slot.rect.left + emojiWidth,
                                      slot.rect.top + shift, slot.rect.right,
                                      slot.rect.bottom + shift},
                                     brush.get(),
                                     D2D1_DRAW_TEXT_OPTIONS_CLIP);
                };
                if (swap > 0.004f && !m_weatherBefore.empty()) {
                    const size_t beforeTab = m_weatherBefore.find(L'\t');
                    drawWeather(
                        m_weatherBefore.substr(0, beforeTab),
                        beforeTab == std::wstring::npos
                            ? std::wstring()
                            : m_weatherBefore.substr(beforeTab + 1),
                        shown * swap * swap, -(1 - swap) * 8 * scale);
                }
                drawWeather(emoji, temperature, shown * (1 - swap * swap),
                            swap * 8 * scale);
                continue;
            }
            if (slot.font == 8 && m_iconFormat) {
                // Light and dark mode: a half-filled circle, turning half a
                // turn as it's switched (and pressed in like the others).
                const D2D1_POINT_2F center{
                    (slot.rect.left + slot.rect.right) / 2,
                    (slot.rect.top + slot.rect.bottom) / 2};
                float size = std::max(slot.scale, 0.0f);
                if (m_press.target == (int)IslandItem::ThemeSwitch) {
                    size *= 1 - 0.24f * (float)std::clamp(
                                            m_press.Amount(NowSeconds()), -0.3,
                                            1.0);
                }
                target->SetTransform(
                    D2D1::Matrix3x2F::Scale(size, size, center) *
                    D2D1::Matrix3x2F::Rotation((float)m_themeTurn * 180,
                                               center) *
                    turn);
                const float full = std::round(kIslandIconSlot * iconScale);
                const WCHAR glyph = 0xE7A1;
                brush->SetColor(FgIcon(0.95f * contentOpacity *
                                       std::clamp(slot.scale, 0.0f, 1.0f)));
                DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                          {center.x - full / 2, slot.rect.top,
                           center.x + full / 2, slot.rect.bottom},
                          brush.get());
                target->SetTransform(turn);
                continue;
            }
            if (slot.font == 5) {
                // The line between the open list and the pinned icons.
                const float lineX = std::round((slot.rect.left + slot.rect.right) / 2);
                const float half = std::round(8 * scale);
                const float middle = std::round((slot.rect.top + slot.rect.bottom) / 2);
                brush->SetColor(
                    Fg(0.2f * contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f)));
                // Across the pill, whichever way it stands.
                target->FillRectangle(
                    m_vertical ? D2D1_RECT_F{lineX - half, middle - 0.5f,
                                             lineX + half, middle + 0.5f}
                               : D2D1_RECT_F{lineX - 0.5f, middle - half,
                                             lineX + 0.5f, middle + half},
                    brush.get());
                continue;
            }
            if (slot.font == 4) {
                const TrayIcon* icon = FindTrayIcon(slot.text);
                const float shown = std::max(slot.scale, 0.0f);
                const float size = kIslandPictureSize * iconScale * shown;
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                const float centerY = (slot.rect.top + slot.rect.bottom) / 2;
                const D2D1_RECT_F rect{centerX - size / 2, centerY - size / 2,
                                       centerX + size / 2, centerY + size / 2};
                float opacity = contentOpacity * std::clamp(shown, 0.0f, 1.0f);
                // The one dragged: faint where it was.
                if (g_trayDrag.moved && slot.text == g_trayDrag.key) {
                    opacity *= 0.3f;
                }
                // Fading towards an edge with more icons past it.
                if (slot.inList && trayList) {
                    const float center = m_vertical ? centerY : centerX;
                    const float start =
                        m_vertical ? trayList->rect.top : trayList->rect.left;
                    const float end = m_vertical ? trayList->rect.bottom
                                                 : trayList->rect.right;
                    const float fade = kIslandIconSlot * iconScale * 1.2f;
                    if (m_trayMoreBefore) {
                        opacity *= std::clamp((center - start) / fade, 0.15f,
                                              1.0f);
                    }
                    if (m_trayMoreAfter) {
                        opacity *=
                            std::clamp((end - center) / fade, 0.15f, 1.0f);
                    }
                }
                if (ID2D1Bitmap* bitmap = icon ? GetTrayBitmap(*icon) : nullptr) {
                    DrawBitmapSmooth(target, bitmap, rect, opacity);
                }
                // The pin, on the icon under the mouse after a moment
                // (growing in): filled when pinned.
                const float pinShown =
                    hovered && slot.text == m_pinShownKey
                        ? PinShown(NowSeconds())
                        : 0.0f;
                if (pinShown > 0.01f && opacity > 0.5f) {
                    const D2D1_RECT_F fullPin = TrayPinRect(slot.rect);
                    const D2D1_POINT_2F pinCenter{
                        (fullPin.left + fullPin.right) / 2,
                        (fullPin.top + fullPin.bottom) / 2};
                    const float pinRadius =
                        (fullPin.right - fullPin.left) / 2 * pinShown;
                    const bool pinned = IsTrayPinned(slot.text);
                    brush->SetColor(
                        pinned ? Accent(opacity)
                               : D2D1::ColorF(
                                     0.25f, 0.25f, 0.25f,
                                     (m_hover == IslandItem::TrayPin ? 1.0f
                                                                     : 0.9f) *
                                         opacity));
                    target->FillEllipse({pinCenter, pinRadius, pinRadius},
                                        brush.get());
                    // The glyph grows with it.
                    target->SetTransform(D2D1::Matrix3x2F::Scale(
                                             pinShown, pinShown, pinCenter) *
                                         turn);
                    brush->SetColor(Fg(opacity));
                    DrawGlyph(target, &kGlyphPin, 1, m_smallIconFormat.get(),
                              fullPin, brush.get());
                    target->SetTransform(turn);
                }
                continue;
            }
            if (slot.font == kAppIconFont) {
                const float size = kIslandPictureSize * iconScale;
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                const float centerY = (slot.rect.top + slot.rect.bottom) / 2;
                DrawAppIcon(target, brush.get(), slot.text,
                            {centerX - size / 2, centerY - size / 2,
                             centerX + size / 2, centerY + size / 2},
                            contentOpacity, true);
                continue;
            }
            if (slot.font == 3) {
                const float shown = std::max(slot.scale, 0.0f);
                const float size = kIslandPictureSize * iconScale * shown;
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                const float centerY = (slot.rect.top + slot.rect.bottom) / 2;
                const D2D1_RECT_F icon{centerX - size / 2, centerY - size / 2,
                                       centerX + size / 2, centerY + size / 2};
                const float opacity =
                    contentOpacity * std::clamp(shown, 0.0f, 1.0f);
                DrawAppIcon(target, brush.get(), slot.text, icon, opacity,
                            true);
                const int count = AppCount(slot.text);
                if (count > 0 && m_badgeFormat) {
                    // A red bubble with the count, over the icon's corner;
                    // the number white, or black on the light theme.
                    const std::wstring number =
                        count > 99 ? L"99+" : std::to_wstring(count);
                    const float bubbleHeight = 12 * scale * shown;
                    const float bubbleWidth =
                        std::max(bubbleHeight,
                                 (number.size() * 5.5f + 5) * scale * shown);
                    const D2D1_RECT_F bubble{
                        icon.right - bubbleWidth * 0.6f,
                        icon.top - bubbleHeight * 0.35f,
                        icon.right + bubbleWidth * 0.4f,
                        icon.top + bubbleHeight * 0.65f};
                    brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f, opacity));
                    target->FillRoundedRectangle(
                        {bubble, bubbleHeight / 2, bubbleHeight / 2},
                        brush.get());
                    const float ink = g_theme.light > 0.5f ? 0.0f : 1.0f;
                    brush->SetColor(D2D1::ColorF(ink, ink, ink, opacity));
                    if (shown > 0.6f) {
                        DrawInkCentered(m_dwrite.get(), target, brush.get(),
                                        number, m_badgeFormat.get(), bubble);
                    }
                    continue;
                }
                const float dot = 3.5f * scale * shown;
                brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f, opacity));
                target->FillEllipse(
                    {{icon.right - dot / 2, icon.top + dot / 2}, dot, dot},
                    brush.get());
                continue;
            }
            if (slot.item == IslandItem::QuickAction && slot.action >= 0 &&
                kPillActions[slot.action].id == ControlId::Network) {
                DrawNetwork(target, brush.get(), slot, contentOpacity);
                continue;
            }
            if (slot.item == IslandItem::InputMethod && m_textFormat) {
                // (One line, upright too.)
                const float shown = std::clamp(slot.scale, 0.0f, 1.0f);
                brush->SetColor(Fg(0.95f * contentOpacity * shown));
                target->DrawText(slot.text.c_str(), (UINT32)slot.text.size(),
                                 m_textFormat.get(), slot.rect, brush.get());
                continue;
            }
            if (slot.font == kDesktopsFont) {
                const float shown = std::clamp(slot.scale, 0.0f, 1.0f);
                const float alpha = contentOpacity * shown;
                const int count = (int)m_desktops.names.size();
                const float middleY = (slot.rect.top + slot.rect.bottom) / 2;
                if (count > 9 && m_textFormat) {
                    const std::wstring text =
                        std::to_wstring(m_desktops.current + 1) + L"/" +
                        std::to_wstring(count);
                    brush->SetColor(Fg(0.95f * alpha));
                    target->DrawText(text.c_str(), (UINT32)text.size(),
                                     m_textFormat.get(), slot.rect,
                                     brush.get());
                    continue;
                }
                // The current one longer and brighter, like the iPhone's
                // pages.
                float dotX = slot.rect.left + 4 * scale;
                for (int i = 0; i < count; i++) {
                    const bool current = i == m_desktops.current;
                    const float length = (current ? 10.0f : 4.0f) * scale;
                    const float thick = 4 * scale;
                    brush->SetColor(FgIcon((current ? 0.95f : 0.38f) * alpha));
                    target->FillRoundedRectangle(
                        {{dotX, middleY - thick / 2, dotX + length,
                          middleY + thick / 2},
                         thick / 2,
                         thick / 2},
                        brush.get());
                    dotX += length + 4 * scale;
                }
                continue;
            }
            if (IsPrivacyItem(slot.item) && m_iconFormat) {
                // In use: the icon in macOS's colors (an orange microphone,
                // a green camera, a blue location), at the pill icons' size,
                // on a faint glow of its color; when the camera starts, soft
                // rings spread out of it a few times.
                const float shown = std::max(slot.scale, 0.0f);
                const float alpha =
                    contentOpacity * std::clamp(shown, 0.0f, 1.0f);
                const D2D1_COLOR_F color =
                    slot.item == IslandItem::PrivacyMicrophone
                        ? D2D1::ColorF(1.0f, 0.62f, 0.04f)
                    : slot.item == IslandItem::PrivacyCamera
                        ? D2D1::ColorF(0.19f, 0.82f, 0.35f)
                        : D2D1::ColorF(0.04f, 0.52f, 1.0f);
                const D2D1_POINT_2F center{
                    (slot.rect.left + slot.rect.right) / 2,
                    (slot.rect.top + slot.rect.bottom) / 2};
                const float radius = 8 * scale * shown;
                if (slot.item == IslandItem::PrivacyCamera && m_cameraSince) {
                    const double t = NowSeconds() - m_cameraSince;
                    if (t < kCameraBlinkSeconds) {
                        // Each ring comes out of the glow (fading in, so it
                        // never pops), slows down as it grows, and fades
                        // away before the next one.
                        const float ring =
                            (float)std::fmod(t, kCameraRingSeconds) /
                            (float)kCameraRingSeconds;
                        const float eased = 1 - std::pow(1 - ring, 3.0f);
                        const float ringRadius = radius * (1 + 0.75f * eased);
                        const float fade = std::min(1.0f, ring * 5) *
                                           (1 - ring) * (1 - ring);
                        brush->SetColor({color.r, color.g, color.b,
                                         0.7f * fade * alpha});
                        target->DrawEllipse({center, ringRadius, ringRadius},
                                            brush.get(), 1.5f * scale);
                    }
                }
                brush->SetColor({color.r, color.g, color.b, 0.2f * alpha});
                target->FillEllipse({center, radius * 1.4f, radius * 1.4f},
                                    brush.get());
                brush->SetColor({color.r, color.g, color.b, alpha});
                DrawGlyph(target, slot.text.c_str(), (UINT32)slot.text.size(),
                          m_iconFormat.get(), slot.rect, brush.get());
                continue;
            }
            auto* format = slot.font == 1 ? m_iconFormat.get()
                           : slot.item == IslandItem::Clock && m_clockFormat
                               ? m_clockFormat.get()
                               : m_textFormat.get();
            if (!format) {
                continue;
            }
            // Growing in or out, pressed, or play turning into pause.
            float glyphScale = std::max(slot.scale, 0.0f);
            if (m_press.target && (int)slot.item == m_press.target) {
                glyphScale *=
                    1 - 0.24f * (float)std::clamp(
                                    m_press.Amount(NowSeconds()), -0.3, 1.0);
            }
            if (slot.item == IslandItem::MediaPlayPause) {
                glyphScale *=
                    1 - 0.55f * (float)std::clamp(m_playSwap, 0.0, 1.0);
            }
            // The battery's glyph is low and wide, smaller-looking than the
            // others: a bit bigger, as big as them (at every icon size).
            if (slot.item == IslandItem::Battery && slot.font == 1) {
                glyphScale *= 1.2f;
            }
            float glyphOpacity = std::clamp(slot.scale, 0.0f, 1.0f);
            // Another icon for it (see m_glyphSwaps): the one before shrinks
            // and fades out as this one grows in.
            if (slot.font == 1) {
                for (const auto& swap : m_glyphSwaps) {
                    if (swap.item != slot.item || swap.t <= 0.004 ||
                        swap.from.empty()) {
                        continue;
                    }
                    const float t = (float)std::clamp(swap.t, 0.0, 1.0);
                    const D2D1_POINT_2F middle{
                        (slot.rect.left + slot.rect.right) / 2,
                        (slot.rect.top + slot.rect.bottom) / 2};
                    const float full = std::round(kIslandIconSlot * iconScale);
                    const float beforeScale =
                        std::max(glyphScale, 0.0f) * (0.6f + 0.4f * t);
                    target->SetTransform(D2D1::Matrix3x2F::Scale(
                                             beforeScale, beforeScale, middle) *
                                         turn);
                    brush->SetColor(
                        FgIcon(0.95f * contentOpacity * glyphOpacity * t * t));
                    DrawGlyph(target, swap.from.c_str(),
                              (UINT32)swap.from.size(), format,
                              {middle.x - full / 2, slot.rect.top,
                               middle.x + full / 2, slot.rect.bottom},
                              brush.get());
                    target->SetTransform(turn);
                    glyphScale *= 1 - 0.4f * t;
                    glyphOpacity *= 1 - t * t;
                }
            }
            const bool scaled = std::fabs(glyphScale - 1) > 0.001f;
            if (scaled) {
                target->SetTransform(
                    D2D1::Matrix3x2F::Scale(
                        glyphScale, glyphScale,
                        {(slot.rect.left + slot.rect.right) / 2,
                         (slot.rect.top + slot.rect.bottom) / 2}) *
                    turn);
            }
            // (Icons in their own color, see FgIcon.)
            auto* ink = slot.font == 1 ? FgIcon : Fg;
            brush->SetColor(
                ink((slot.item == IslandItem::Minimize &&
                             !(ArrowPinned() && ArrowPinsOn())
                         ? 0.6f
                         : 0.95f) *
                    contentOpacity * glyphOpacity));
            // Charging (its glyph with the bolt, see BatteryGlyph): green,
            // like a phone's, or the color chosen (like the other icons:
            // as they are, see islandBatteryChargeColor).
            if (slot.item == IslandItem::Battery && !slot.text.empty() &&
                (slot.text[0] == 0xEA93 || slot.text[0] == 0xE83E ||
                 (slot.text[0] >= 0xE85A && slot.text[0] <= 0xE862))) {
                const float charge =
                    0.95f * contentOpacity * glyphOpacity;
                if (const int choice = g_settings.islandBatteryChargeColor;
                    choice == 0) {
                    brush->SetColor(
                        D2D1::ColorF(0.19f, 0.82f, 0.35f, charge));
                } else if (choice >= 2) {
                    brush->SetColor(
                        RgbColor(BatteryChargeChoiceRgb(choice), charge));
                }
            }
            // An AI agent's use: yellow, then red as it fills (with both
            // limits, the session's and the week's each by its own).
            const bool aiWeek = slot.action >= kAiWeekAction &&
                                slot.action < kAiWeekAction + kAiAgents;
            if (slot.item == IslandItem::AiUsage && slot.font == 0 &&
                ((slot.action >= 0 && slot.action < kAiAgents) || aiWeek)) {
                const long long now = UnixNow();
                const int agent =
                    aiWeek ? slot.action - kAiWeekAction : slot.action;
                const AiUsage& usage = g_aiUsage[agent];
                const int rgb = AiUsageRgb(AiUsedNow(
                    aiWeek ? usage.week : AiPillLimit(usage, now), now));
                if (rgb >= 0) {
                    brush->SetColor(
                        RgbColor(rgb, 0.95f * contentOpacity * glyphOpacity));
                }
            }
            // A control center button whose thing is on: its glyph in the
            // accent color with a small dot under it, like the macOS menu
            // bar's (a fill behind it read as a white button).
            if (slot.item == IslandItem::QuickAction && slot.action >= 0 &&
                slot.action < (int)ARRAYSIZE(kPillActions) &&
                PillActionLit(kPillActions[slot.action].id)) {
                const float lit = contentOpacity * glyphOpacity;
                const float dot = std::max(1.0f, std::round(1.5f * scale));
                const float size = std::min(slot.rect.right - slot.rect.left,
                                            slot.rect.bottom - slot.rect.top);
                brush->SetColor(Accent(lit));
                target->FillEllipse(
                    {{(slot.rect.left + slot.rect.right) / 2,
                      (slot.rect.top + slot.rect.bottom) / 2 + size * 0.38f},
                     dot,
                     dot},
                    brush.get());
                brush->SetColor(Accent(0.95f * lit));
            }
            // Upright, the clock is two lines: the time, the date under it
            // (only the clock's slot: a count or a percentage beside an icon
            // is its own text, #7605).
            if (slot.item == IslandItem::Clock && slot.font == 0 &&
                m_vertical && m_clockDateFormat) {
                const float middle = (slot.rect.top + slot.rect.bottom) / 2;
                const D2D1_RECT_F timeRect{slot.rect.left, slot.rect.top,
                                           slot.rect.right, middle + 2 * scale};
                const D2D1_RECT_F dateRect{slot.rect.left, middle,
                                           slot.rect.right, slot.rect.bottom};
                target->DrawText(m_clockTime.c_str(),
                                 (UINT32)m_clockTime.size(), format, timeRect,
                                 brush.get());
                brush->SetColor(Fg(0.6f * contentOpacity));
                target->DrawText(m_clockDate.c_str(),
                                 (UINT32)m_clockDate.size(),
                                 m_clockDateFormat.get(), dateRect,
                                 brush.get());
                if (scaled) {
                    target->SetTransform(turn);
                }
                continue;
            }
            // Text with figures of equal width; icons as they are.
            if (slot.font == 0 && m_tabular) {
                // (Another set of parts: the one before fades out as this one
                // fades in.)
                const float swap =
                    slot.item == IslandItem::Clock && !m_clockBefore.empty()
                        ? (float)std::clamp(m_clockSwap, 0.0, 1.0)
                        : 0.0f;
                const D2D1_COLOR_F ink = brush->GetColor();
                auto drawText = [&](const std::wstring& text, float alpha) {
                    if (alpha <= 0.004f) {
                        return;
                    }
                    const winrt::com_ptr<IDWriteTextLayout> layout =
                        CachedLayout(text, format,
                                     slot.rect.right - slot.rect.left,
                                     slot.rect.bottom - slot.rect.top,
                                     slot.item == IslandItem::Clock
                                         ? LayoutKind::Clock
                                         : LayoutKind::Tabular);
                    if (!layout) {
                        return;
                    }
                    brush->SetColor(
                        D2D1::ColorF(ink.r, ink.g, ink.b, ink.a * alpha));
                    target->DrawTextLayout({slot.rect.left, slot.rect.top},
                                           layout.get(), brush.get());
                };
                if (swap > 0.004f) {
                    drawText(ViceCaps(m_clockBefore, DateLocale()),
                             swap * swap);
                }
                drawText(slot.text, 1 - swap * swap);
                if (scaled) {
                    target->SetTransform(turn);
                }
                continue;
            }
            // Icons growing in are drawn at their full size (scaled), not
            // squeezed into their room.
            D2D1_RECT_F glyphRect = slot.rect;
            if (slot.scale < 1) {
                const float full = std::round(kIslandIconSlot * iconScale);
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                glyphRect.left = centerX - full / 2;
                glyphRect.right = centerX + full / 2;
            }
            DrawGlyph(target, slot.text.c_str(), (UINT32)slot.text.size(),
                      format, glyphRect, brush.get());
            // Updates waiting: how many, on a red dot.
            if (slot.item == IslandItem::Updates && m_updatesDot > 0.004 &&
                m_updatesDotCount > 0) {
                const float grow = (float)std::max(m_updatesDot, 0.0);
                const float dot = 6 * scale;
                const D2D1_POINT_2F at{
                    (slot.rect.left + slot.rect.right) / 2 + 6 * scale,
                    (slot.rect.top + slot.rect.bottom) / 2 - 5 * scale};
                const float dotOpacity = contentOpacity * glyphOpacity *
                                         std::min(grow, 1.0f);
                D2D1_MATRIX_3X2_F before;
                target->GetTransform(&before);
                target->SetTransform(D2D1::Matrix3x2F::Scale(grow, grow, at) *
                                     before);
                brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f, dotOpacity));
                target->FillEllipse({at, dot, dot}, brush.get());
                if (m_usageLabelFormat) {
                    const std::wstring count =
                        m_updatesDotCount > 9
                            ? L"9+"
                            : std::to_wstring(m_updatesDotCount);
                    brush->SetColor(D2D1::ColorF(1, 1, 1, dotOpacity));
                    target->DrawText(count.c_str(), (UINT32)count.size(),
                                     m_usageLabelFormat.get(),
                                     {at.x - dot, at.y - dot, at.x + dot,
                                      at.y + dot},
                                     brush.get());
                }
                target->SetTransform(before);
            }
            // New notifications not looked at yet: a red dot on the bell.
            if (slot.item == IslandItem::Bell && m_unseenDot > 0.004) {
                const float dot =
                    3 * scale * (float)std::max(m_unseenDot, 0.0);
                const float centerX = (slot.rect.left + slot.rect.right) / 2;
                const float centerY = (slot.rect.top + slot.rect.bottom) / 2;
                brush->SetColor(D2D1::ColorF(1.0f, 0.27f, 0.23f,
                                             contentOpacity * glyphOpacity));
                target->FillEllipse(
                    {{centerX + 5.5f * scale, centerY - 5.5f * scale},
                     dot,
                     dot},
                    brush.get());
            }
            if (scaled) {
                target->SetTransform(turn);
            }
        }
        if (pillClipped) {
            target->PopAxisAlignedClip();
            const float fade = std::round(22 * scale);
            // (Over the glass: in its own tint, inside the pill's round
            // shape; it was a solid block there. Thiago Silva's.)
            const D2D1_COLOR_F background =
                overLiquid ? Bg(GlassTint(LiquidTint())) : Bg(1);
            auto fadeEnd = [&](bool start) {
                D2D1_RECT_F band = pillView;
                D2D1_POINT_2F from{};
                D2D1_POINT_2F to{};
                // (Not over its outline.)
                const float line = 1.5f;
                if (m_vertical) {
                    band = start ? D2D1_RECT_F{pillView.left + line,
                                               pillView.top,
                                               pillView.right - line,
                                               pillView.top + fade}
                                 : D2D1_RECT_F{pillView.left + line,
                                               pillView.bottom - fade,
                                               pillView.right - line,
                                               pillView.bottom};
                    from = {band.left, start ? band.top : band.bottom};
                    to = {band.left, start ? band.bottom : band.top};
                } else {
                    band = start ? D2D1_RECT_F{pillView.left,
                                               pillView.top + line,
                                               pillView.left + fade,
                                               pillView.bottom - line}
                                 : D2D1_RECT_F{pillView.right - fade,
                                               pillView.top + line,
                                               pillView.right,
                                               pillView.bottom - line};
                    from = {start ? band.left : band.right, band.top};
                    to = {start ? band.right : band.left, band.top};
                }
                const D2D1_GRADIENT_STOP stops[] = {
                    {0, background},
                    {1, D2D1::ColorF(background.r, background.g, background.b,
                                     0)}};
                if (!m_pillFade || memcmp(&background, &m_pillFadeColor,
                                          sizeof(background)) != 0) {
                    m_pillFade = LinearGradient(target, stops, 2, from, to);
                    m_pillFadeColor = background;
                }
                ID2D1LinearGradientBrush* gradient = m_pillFade.get();
                if (!gradient) {
                    return;
                }
                gradient->SetStartPoint(from);
                gradient->SetEndPoint(to);
                const float round = std::min(pillView.bottom - pillView.top,
                                             pillView.right - pillView.left) /
                                    2;
                const D2D1_ROUNDED_RECT fadeShape{pillView, round, round};
                if (overLiquid &&
                    (!m_pillFadeShape ||
                     memcmp(&fadeShape, &m_pillFadeShapeRect,
                            sizeof(fadeShape)) != 0)) {
                    m_pillFadeShape = nullptr;
                    m_d2d->CreateRoundedRectangleGeometry(
                        fadeShape, m_pillFadeShape.put());
                    m_pillFadeShapeRect = fadeShape;
                }
                // (The gradient ends at the band: past it, the shape is
                // left clear.)
                if (overLiquid && m_pillFadeShape) {
                    target->FillGeometry(m_pillFadeShape.get(), gradient);
                } else {
                    target->FillRectangle(band, gradient);
                }
            };
            if (m_pillScroll > 0.5) {
                fadeEnd(true);
            }
            if (m_pillScroll < m_pillOverflow - 0.5) {
                fadeEnd(false);
            }
        }
    }

    DrawTrayDrag(target, brush.get());
    DrawGroupDrag(target, brush.get());

    // (A pet drawing came or went, or reached beyond where they were: all
    // of it again, before anything is put on the window.)
    if (m_canvas.Partial() &&
        (!PetFrameInside(petBefore, petKindsBefore, m_petArea, m_petKinds) ||
         !PetFrameInside(neonBefore, 0, m_neonArea, 0))) {
        m_canvas.Finish();
        Render(true);
        return;
    }

    // Off the screen while away (over a full-screen app). Not drawn: tried
    // again next time, even with nothing changed; at once when it failed for
    // the smooth way of making pictures smaller, off from now on (#6638).
    const bool smoothBefore = !g_plainScaling;
    if (!m_canvas.End(m_hwnd, m_away ? POINT{-32000, -32000} : m_position,
                      m_away ? 0.0f
                      : m_bar ? (float)std::clamp(m_appear, 0.0, 1.0)
                              : AppearFade())) {
        m_drawnKey.clear();
        if (smoothBefore && g_plainScaling) {
            Render(true);
            return;
        }
    }
    // (Its shapes already fade with the island, see addLiquid.)
    if (liquid) {
        m_liquid.Show(m_hwnd, m_position, m_size, m_liquidShapes);
        // Drawn for the glass, which is gone (Windows refused its blur):
        // drawn again with its own background.
        if (overLiquid && !m_liquid.Shown()) {
            Render(true);
            return;
        }
    } else {
        m_liquid.Hide();
    }
    RenderBarBubble();
    RenderPlacedBanner();
    // (The neon drawn now or not: its flow's timer follows.)
    UpdateViceFlowTimer();
    m_petWindowLast = m_petWindowDrawn;
    RenderPetWindow();
    PublishTrayPlaces();
}

// How far the peeking app's little pill is out, from 0 to 1 (a bit more
// while bouncing): it springs out, stays a moment, and goes back.
constexpr double kPeekIn = 0.45;
constexpr double kPeekHold = 1.9;
constexpr double kPeekOut = 0.45;

// Whether the bubble of a lock key (Caps Lock, Num Lock) is chosen.
bool LockKeyChosen(UINT vk) {
    return vk == VK_NUMLOCK ? g_settings.islandNumLock
                            : g_settings.islandCapsLock;
}

// The bubble's text: the key's mark, and how it is.
std::wstring LockKeyText(UINT vk, bool on) {
    if (vk == VK_NUMLOCK) {
        return std::wstring(L"\u21ED  ") +
               (on ? Tr(L"Num Lock on", L"Num Lock ligado")
                   : Tr(L"Num Lock off", L"Num Lock desligado"));
    }
    return std::wstring(L"\u21EA  ") +
           (on ? Tr(L"Caps Lock on", L"Caps Lock ligado")
               : Tr(L"Caps Lock off", L"Caps Lock desligado"));
}

// How Caps Lock or Num Lock is now, in a bubble (islandCapsLock,
// islandNumLock, see ShortcutKeyProc).
void Island::ShowLockKey(UINT vk) {
    // (Notches: from the middle one, like the keyboard language's bubble.)
    if (!HasMainSettings() || !m_visible || !LockKeyChosen(vk) ||
        !TextBubbleHere()) {
        return;
    }
    const bool on = GetKeyState(vk) & 1;
    ShowTextBubble(LockKeyText(vk, on), -1);
}

// (On the bar, under it: see RenderBarBubble.)
void Island::ShowTextBubble(const std::wstring& text, float x) {
    // (The item's name goes: this says more.)
    KillTimer(m_hwnd, kTipTimerId);
    m_pendingTipKey.clear();
    ShowTrayTip({});
    m_gearText = text;
    m_gearX = x;
    m_gearTextWidth = std::round(80 * m_scale);
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (m_textFormat &&
        SUCCEEDED(m_dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                             m_textFormat.get(), 2000, 100,
                                             layout.put()))) {
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        m_gearTextWidth = std::ceil(metrics.width) + std::round(28 * m_scale);
    }
    const double now = NowSeconds();
    if (!m_gearShownAt || now >= m_gearHideAt) {
        m_gearShownAt = now;
    }
    m_gearHideAt = now + 1.6;
    StartAnimating();
    Render(true);
}

void Island::RenderBarBubble() {
    const float gear = m_bar && !m_away && !EdgeTextWanted()
                           ? GearAmount(NowSeconds())
                           : 0.0f;
    if (gear <= 0.001f || !m_textFormat || !m_iconFormat) {
        if (m_bubbleWnd && IsWindowVisible(m_bubbleWnd)) {
            ShowWindow(m_bubbleWnd, SW_HIDE);
        }
        return;
    }
    if (!m_bubbleWnd) {
        // It doesn't take the mouse.
        m_bubbleWnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT |
                                         WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                                         WS_EX_NOACTIVATE,
                                     L"STATIC", nullptr, WS_POPUP, 0, 0, 0, 0,
                                     nullptr, nullptr, nullptr, nullptr);
        if (!m_bubbleWnd) {
            return;
        }
        if (!m_bubbleCanvas.Create(m_d2d.get())) {
            DestroyWindow(m_bubbleWnd);
            m_bubbleWnd = nullptr;
            return;
        }
    }
    // Where the pill's would be (under the bar, out of its window), growing
    // out of the bar's edge, with room to bounce.
    const D2D1_RECT_F full = GearBubbleRect();
    const float width = full.right - full.left;
    const float height = full.bottom - full.top;
    const SIZE size{(LONG)std::ceil(width * 1.1f) + 2,
                    (LONG)std::ceil(height * 1.1f) + 2};
    if (!m_bubbleCanvas.Begin(size)) {
        return;
    }
    auto* target = m_bubbleCanvas.target.get();
    const float k = std::clamp(gear, 0.0f, 1.1f);
    const float middle = size.cx / 2.0f;
    const D2D1_RECT_F bubble{middle - width / 2 * k, 0, middle + width / 2 * k,
                             height * k};
    const float opacity = std::clamp(gear * 1.6f, 0.0f, 1.0f);
    // (It doesn't take the mouse: never lit.)
    winrt::com_ptr<ID2D1SolidColorBrush> brush;
    brush.copy_from(m_bubbleCanvas.SolidBrush(D2D1::ColorF(0, 0)));
    if (brush) {
        DrawGearBubble(target, brush.get(), bubble, gear, opacity, false);
    }
    const POINT position{
        m_position.x + (LONG)std::lround((full.left + full.right) / 2 - middle),
        m_position.y + (LONG)std::lround(full.top)};
    if (m_bubbleCanvas.End(m_bubbleWnd, position, 1) &&
        !IsWindowVisible(m_bubbleWnd)) {
        SetWindowPos(m_bubbleWnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE |
                         SWP_SHOWWINDOW);
    }
}

// The bar see-through (islandBarClear; the Liquid Glass has its own look).
bool Island::BarClearOption() const {
    return m_bar && g_settings.islandBarClear && !g_settings.islandLiquidGlass;
}

bool Island::BarClear() const {
    return BarClearOption() &&
           !(g_settings.islandBarClearDesktop && m_barClearCovered);
}

// See-through only on the desktop (islandBarClearDesktop, #7005): the bar's
// usual look while an app's window is maximized on its monitor. Looked at
// again only after Windows told a window changed (see UpdateWindowEvents).
void Island::CheckBarClearWindow() {
    if (!g_settings.islandBarClearDesktop || !BarClearOption()) {
        return;
    }
    WindowInTheWaySearch search{CurrentMonitor(), {}, true,
                                GetCurrentProcessId(), false};
    if (!WayLookStale(m_barClearLook, search)) {
        return;
    }
    EnumWindows(WindowInTheWayProc, reinterpret_cast<LPARAM>(&search));
    if (search.found != m_barClearCovered) {
        m_barClearCovered = search.found;
        UpdateGlass();
        StartAnimating();
    }
}

// The frosted glass (islandFrosted): Windows' blur behind the bar, or behind
// the strip the pill keeps, on a window of its own under the island (a
// rectangle as big as the bar or the strip, tinted with the island's
// background: the bar's window grows for a banner). Only with Windows'
// transparency effects on, and not while the island is away (over a
// full-screen app): it fades with the bar, or as the pill closes into its
// dot, going away and coming back.
void Island::UpdateGlass() {
    const bool wanted = g_settings.islandFrosted &&
                        !g_settings.islandLiquidGlass &&
                        g_transparencyEffects && !m_away && m_notch < 0;
    // (Not while the Bar closes into its small pill with the time.)
    m_barBlurred =
        wanted && m_bar && m_hiddenClock <= 0.001 && m_barLine <= 0.001;
    RECT strip{};
    if (m_barBlurred) {
        strip = PillOnScreen();
    } else if (wanted && !m_bar && m_appBar && m_appBarThickness > 0) {
        strip = m_appBarRect;
    }
    if (IsRectEmpty(&strip)) {
        if (m_glassStrip && IsWindowVisible(m_glassStrip)) {
            ShowWindow(m_glassStrip, SW_HIDE);
        }
        return;
    }
    if (!m_glassStrip) {
        // It doesn't take the mouse.
        m_glassStrip = CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT |
                                          WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                                          WS_EX_NOACTIVATE,
                                      L"STATIC", nullptr, WS_POPUP, 0, 0, 0, 0,
                                      nullptr, nullptr, nullptr, nullptr);
        if (!m_glassStrip) {
            return;
        }
        SetWindowBlur(m_glassStrip, true);
    }
    D2D1_COLOR_F color = Bg(kFrostedFill);
    if (BarClear()) {
        color.a *= kClearFrostedTint;
    }
    const BYTE opacity = (BYTE)std::lround(
        255 * (m_bar ? std::clamp(m_appear, 0.0, 1.0)
                     : std::clamp(AppearOpen(), 0.0f, 1.0f)));
    const bool painted =
        !IsWindowVisible(m_glassStrip) || !EqualRect(&strip, &m_glassRect) ||
        color.r != m_glassColor.r || color.g != m_glassColor.g ||
        color.b != m_glassColor.b || color.a != m_glassColor.a;
    if (painted) {
        m_glassRect = strip;
        m_glassColor = color;
        PaintFlatLayeredWindow(m_glassStrip, strip, color);
        m_glassOpacity = 255;
    }
    // (The whole window's opacity, the blur's too: nothing painted again.)
    if (opacity != m_glassOpacity) {
        m_glassOpacity = opacity;
        BLENDFUNCTION blend{AC_SRC_OVER, 0, opacity, AC_SRC_ALPHA};
        UpdateLayeredWindow(m_glassStrip, nullptr, nullptr, nullptr, nullptr,
                            nullptr, 0, &blend, ULW_ALPHA);
    }
    if (painted) {
        // Right under the island.
        SetWindowPos(m_glassStrip, m_hwnd, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}

void CALLBACK InputMethodEventProc(HWINEVENTHOOK,
                                   DWORD,
                                   HWND,
                                   LONG,
                                   LONG,
                                   DWORD,
                                   DWORD) {
    if (Island* main = MainIsland()) {
        main->CheckInputMethodSoon();
    }
}

