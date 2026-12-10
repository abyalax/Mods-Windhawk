#pragma once
// The SQL condition for the notifications the island still shows: not
// cleared nor dismissed (those stay in Windows' center when it can't remove
// them, see RemoveFromCenter).
std::string NotificationPanel::CenterShownFilter() {
    LoadCleared();
    std::string filter =
        " AND n.ArrivalTime > " + std::to_string(m_clearedUntil);
    if (!m_dismissed.empty()) {
        filter += " AND n.Id NOT IN (";
        for (size_t i = 0; i < m_dismissed.size(); i++) {
            filter += (i ? "," : "") + std::to_string(m_dismissed[i]);
        }
        filter += ")";
    }
    return filter;
}

std::vector<std::pair<std::wstring, int>> NotificationPanel::CountsInCenter() {
    std::vector<std::pair<std::wstring, int>> counts;
    bool whatsApp = false;
    const std::string shown = CenterShownFilter();
    // (Each one read: not the ones the list hides either, with no title and
    // no text, or dismissed here and sent again under another ID, see Load.)
    ReadCenter(
        ("SELECT h.PrimaryId, n.Payload, n.Tag, n.\"Group\" FROM "
         "Notification n JOIN NotificationHandler h ON h.RecordId = "
         "n.HandlerId WHERE n.Type = 'toast'" +
         shown)
            .c_str(),
        [&](void* statement) {
            Notification notification;
            if (auto app = (PCWSTR)m_sqlite.column_text16(statement, 0)) {
                notification.appId = app;
            }
            if (notification.appId.empty()) {
                return;
            }
            const auto payload =
                (const char*)m_sqlite.column_blob(statement, 1);
            const int size = m_sqlite.column_bytes(statement, 1);
            if (auto tag = (PCWSTR)m_sqlite.column_text16(statement, 2)) {
                notification.tag = tag;
            }
            if (auto group = (PCWSTR)m_sqlite.column_text16(statement, 3)) {
                notification.group = group;
            }
            const auto texts = payload ? ToastTexts(payload, size)
                                       : std::vector<std::wstring>{};
            SplitToastTexts(texts, &notification.title, &notification.text,
                            &notification.fullText);
            const std::wstring key = DismissKey(notification);
            if ((notification.title.empty() && notification.text.empty()) ||
                (!key.empty() &&
                 std::find(m_dismissedTexts.begin(), m_dismissedTexts.end(),
                           key) != m_dismissedTexts.end())) {
                return;
            }
            AddCount(counts, notification.appId, 1);
            whatsApp =
                whatsApp || StrStrI(notification.appId.c_str(), L"WhatsApp");
        });
    // WhatsApp's: counted by the messages each one says it has.
    if (whatsApp) {
        std::vector<std::pair<std::wstring, int>> messages;
        ReadCenter(
            ("SELECT h.PrimaryId, n.Payload FROM Notification n JOIN "
             "NotificationHandler h ON h.RecordId = n.HandlerId WHERE n.Type = "
             "'toast' AND h.PrimaryId LIKE '%WhatsApp%'" +
             shown)
                .c_str(),
            [&](void* statement) {
                auto app = (PCWSTR)m_sqlite.column_text16(statement, 0);
                auto payload = (const char*)m_sqlite.column_blob(statement, 1);
                if (!app || !payload) {
                    return;
                }
                const int count = UnreadInToastTexts(
                    ToastTexts(payload, m_sqlite.column_bytes(statement, 1)));
                AddCount(messages, app, count);
            });
        for (const auto& [app, count] : messages) {
            for (auto& entry : counts) {
                if (entry.first == app) {
                    entry.second = std::max(entry.second, count);
                }
            }
        }
    }
    // An app's notifications under IDs of their own (see
    // NotificationAppKey): their counts together, for the app they're shown
    // under.
    std::vector<std::pair<std::wstring, int>> grouped;
    for (const auto& [app, count] : counts) {
        const std::wstring key = NotificationAppKey(app);
        if (key == app) {
            continue;
        }
        AddCount(grouped, key, count);
    }
    for (const auto& [key, count] : grouped) {
        AddCount(counts, key, count);
    }
    return counts;
}

std::vector<IslandToast> NotificationPanel::MissedToasts(long long seenId,
                                                         long long* newestId) {
    constexpr size_t kMaxMissedApps = 12;
    LoadCleared();
    // Newest first: the first one of each app.
    std::vector<std::pair<long long, std::wstring>> latest;
    const std::string query =
        "SELECT n.Id, h.PrimaryId, n.ArrivalTime FROM Notification n JOIN "
        "NotificationHandler h ON h.RecordId = n.HandlerId WHERE n.Type = "
        "'toast' AND n.Id > " +
        std::to_string(seenId) + " ORDER BY n.Id DESC LIMIT 200";
    ReadCenter(query.c_str(), [&](void* statement) {
        const long long id = m_sqlite.column_int64(statement, 0);
        *newestId = std::max(*newestId, id);
        auto app = (PCWSTR)m_sqlite.column_text16(statement, 1);
        if (!app || latest.size() >= kMaxMissedApps ||
            m_sqlite.column_int64(statement, 2) <= m_clearedUntil ||
            std::find(m_dismissed.begin(), m_dismissed.end(), id) !=
                m_dismissed.end() ||
            std::any_of(latest.begin(), latest.end(), [&](const auto& entry) {
                return SameNotificationApp(entry.second, app);
            })) {
            return;
        }
        latest.push_back({id, app});
    });
    std::vector<IslandToast> toasts;
    const std::string path = GetNotificationDatabasePath();
    for (auto it = latest.rbegin(); it != latest.rend(); ++it) {
        long long lastId = it->first - 1;
        std::vector<std::wstring> apps;
        ReadNewToasts(m_sqlite, path, lastId, apps, toasts, it->first, false);
    }
    return toasts;
}

// How long a card glows (see FocusApp).
constexpr double kCardGlowSeconds = 1.6;

void NotificationPanel::ApplyFocus() {
    if (m_focusApp.empty()) {
        return;
    }
    for (size_t i = 0; i < m_notifications.size() && i < m_cards.size(); i++) {
        if (SameNotificationApp(m_notifications[i].appId, m_focusApp)) {
            m_scroll.ShowRange(m_cards[i].top, m_cards[i].bottom);
            m_glowApp = m_notifications[i].appId;
            m_glowId = -1;
            m_glowStart = NowSeconds();
            StartIslandAnimation();
            break;
        }
    }
    m_focusApp.clear();
}

void NotificationPanel::OnOpen() {
    if (m_clearAllPending || !m_motions.empty()) {
        m_clearAllPending = false;
        m_motions.clear();
        Load();
        Layout();
    }
    m_scroll.Reset();
    m_glowStart = -10;
    ApplyFocus();
    // The new ones are seen now (the bell's dot goes).
    if (g_island) {
        ForEachIsland([&](Island& island) { island.OnNotificationsSeen(); });
    }
    m_hover = {};
    CloseReply();
    // Folded, or unfolded at once (see ShowSettings).
    m_settingsOpen = m_openOnSettings;
    m_openOnSettings = false;
    if (m_settingsAmount != (m_settingsOpen ? 1 : 0)) {
        m_settingsAmount = m_settingsOpen ? 1 : 0;
        m_settingsVelocity = 0;
        Layout();
    }
    // The switches start where they are.
    m_dndKnob = IsIslandQuiet() ? 1 : 0;
    m_contentKnob = g_showNotificationContent ? 1 : 0;
    m_bannerKnob = g_bannerEnabled ? 1 : 0;
    m_minimizedKnob = g_bannerWhenMinimized ? 1 : 0;
    m_dndKnobVelocity = m_contentKnobVelocity = 0;
    m_bannerKnobVelocity = m_minimizedKnobVelocity = 0;
}

// What was cleared, kept across restarts.
void NotificationPanel::LoadCleared() {
    if (m_clearedLoaded) {
        return;
    }
    m_clearedLoaded = true;
    m_clearedUntil =
        _wcstoi64(GetUserStringValue(L"notificationsClearedUntil", 64).c_str(),
                  nullptr, 10);
    // (An id is at most 19 digits, and a comma.)
    const std::wstring ids =
        GetUserStringValue(L"notificationsDismissed", kMaxDismissed * 20 + 1);
    for (PCWSTR p = ids.c_str(); *p;) {
        PWSTR end = nullptr;
        const long long id = _wcstoi64(p, &end, 10);
        if (end == p) {
            break;
        }
        m_dismissed.push_back(id);
        p = *end == L',' ? end + 1 : end;
    }
    const std::wstring texts =
        GetUserStringValue(L"notificationsDismissedTags",
                           kMaxDismissedTexts * (kDismissKeyMax + 1) + 1);
    for (PCWSTR line = texts.c_str(); *line;) {
        PCWSTR end = wcschr(line, L'\n');
        m_dismissedTexts.push_back(end ? std::wstring(line, end)
                                       : std::wstring(line));
        if (!end) {
            break;
        }
        line = end + 1;
    }
}

void NotificationPanel::SaveCleared() {
    if (m_dismissed.size() > kMaxDismissed) {
        m_dismissed.erase(m_dismissed.begin(),
                          m_dismissed.end() - kMaxDismissed);
    }
    SetUserStringValue(L"notificationsClearedUntil",
                       std::to_wstring(m_clearedUntil).c_str());
    std::wstring dismissed;
    for (long long id : m_dismissed) {
        dismissed += (dismissed.empty() ? L"" : L",") + std::to_wstring(id);
    }
    SetUserStringValue(L"notificationsDismissed", dismissed.c_str());
    if (m_dismissedTexts.size() > kMaxDismissedTexts) {
        m_dismissedTexts.erase(m_dismissedTexts.begin(),
                               m_dismissedTexts.end() - kMaxDismissedTexts);
    }
    std::wstring texts;
    for (const auto& key : m_dismissedTexts) {
        texts += key + L"\n";
    }
    SetUserStringValue(L"notificationsDismissedTags", texts.c_str());
}

// The latest toasts, newest first, without the ones cleared here.
void NotificationPanel::Load() {
    LoadCleared();
    m_doNotDisturb = IsIslandQuiet();
    m_notifications.clear();
    // (The cap on the list is checked per row: the query's LIMIT also counts
    // the dismissed ones it skips.)
    const std::string query =
        "SELECT n.Id, h.PrimaryId, n.Payload, n.ArrivalTime, n.Tag, "
        "n.\"Group\" FROM Notification n JOIN NotificationHandler h ON "
        "h.RecordId = n.HandlerId WHERE n.Type = 'toast' AND "
        "n.ArrivalTime > " +
        std::to_string(m_clearedUntil) +
        " ORDER BY n.ArrivalTime DESC LIMIT " +
        std::to_string(kMaxNotifications + (long long)m_dismissed.size() +
                       (long long)m_dismissedTexts.size());
    bool opened = false;
    ReadCenter(
        query.c_str(),
        [&](void* statement) {
            if ((int)m_notifications.size() >= kMaxNotifications) {
                return;
            }
            Notification notification;
            notification.id = m_sqlite.column_int64(statement, 0);
            if (std::find(m_dismissed.begin(), m_dismissed.end(),
                          notification.id) != m_dismissed.end()) {
                return;
            }
            if (auto app = (PCWSTR)m_sqlite.column_text16(statement, 1)) {
                notification.appId = app;
            }
            const auto payload = (const char*)m_sqlite.column_blob(statement, 2);
            const int size = m_sqlite.column_bytes(statement, 2);
            notification.arrival = m_sqlite.column_int64(statement, 3);
            if (auto tag = (PCWSTR)m_sqlite.column_text16(statement, 4)) {
                notification.tag = tag;
            }
            if (auto group = (PCWSTR)m_sqlite.column_text16(statement, 5)) {
                notification.group = group;
            }
            const auto texts = payload ? ToastTexts(payload, size)
                                       : std::vector<std::wstring>{};
            SplitToastTexts(texts, &notification.title, &notification.text,
                            &notification.fullText);
            if (payload) {
                notification.reply =
                    ParseToastReply(notification.appId, payload, size);
                // "Snooze" only where the island shows it again (with its
                // own notifications; otherwise Windows' banner has it).
                if (!WindowsQuietForIsland()) {
                    std::erase_if(notification.reply.actions,
                                  [](const ToastReply::Action& action) {
                                      return action.activationType ==
                                                 L"system" &&
                                             action.arguments == L"snooze";
                                  });
                }
                notification.urgent = IsUrgentToast(payload, size);
                notification.sound = ToastSound(payload, size);
                notification.loop = ToastSoundLoops(payload, size);
            }
            const std::wstring key = DismissKey(notification);
            const bool dismissed =
                !key.empty() &&
                std::find(m_dismissedTexts.begin(), m_dismissedTexts.end(),
                          key) != m_dismissedTexts.end();
            if ((!notification.title.empty() || !notification.text.empty()) &&
                !dismissed) {
                m_notifications.push_back(std::move(notification));
            }
        },
        &opened);
    if (!opened) {
        return;
    }
    MergeKeptToasts();
}

std::vector<std::pair<std::wstring, int>> NotificationPanel::KeptCounts() {
    LoadCleared();
    AcquireSRWLockShared(&g_badgeAppsLock);
    const std::vector<std::wstring> apps = g_badgeApps;
    ReleaseSRWLockShared(&g_badgeAppsLock);
    std::vector<std::pair<std::wstring, int>> counts;
    AcquireSRWLockShared(&g_keptToastsLock);
    for (const auto& kept : g_keptToasts) {
        const IslandToast& toast = kept.toast;
        if (toast.arrival <= m_clearedUntil ||
            std::find(m_dismissed.begin(), m_dismissed.end(), toast.id) !=
                m_dismissed.end() ||
            std::none_of(apps.begin(), apps.end(), [&](const std::wstring& id) {
                return _wcsicmp(id.c_str(), toast.appId.c_str()) == 0;
            })) {
            continue;
        }
        auto it = std::find_if(counts.begin(), counts.end(),
                               [&](const auto& entry) {
                                   return _wcsicmp(entry.first.c_str(),
                                                   toast.appId.c_str()) == 0;
                               });
        if (it == counts.end()) {
            counts.push_back({toast.appId, 1});
        } else {
            it->second++;
        }
    }
    ReleaseSRWLockShared(&g_keptToastsLock);
    return counts;
}

// The kept notifications (see g_keptToasts) their app took out of Windows'
// list while its taskbar button still counts them: back in the list, the
// newest ones, as many as the count says (all of them without a number).
// Forgotten once the count is gone (a few seconds after they came: the count
// may come after them).
void NotificationPanel::MergeKeptToasts() {
    AcquireSRWLockShared(&g_badgeAppsLock);
    const std::vector<std::wstring> apps = g_badgeApps;
    const std::vector<int> counts = g_badgeCounts;
    ReleaseSRWLockShared(&g_badgeAppsLock);
    // The app's count, 0 without a number, -1 without a badge.
    auto countOf = [&](const std::wstring& appId) {
        for (size_t i = 0; i < apps.size(); i++) {
            if (_wcsicmp(apps[i].c_str(), appId.c_str()) == 0) {
                return i < counts.size() ? counts[i] : 0;
            }
        }
        return -1;
    };
    const double now = NowSeconds();
    bool added = false;
    AcquireSRWLockExclusive(&g_keptToastsLock);
    std::erase_if(g_keptToasts, [&](const KeptToast& kept) {
        return countOf(kept.toast.appId) < 0 && now - kept.since > 10;
    });
    for (auto it = g_keptToasts.rbegin(); it != g_keptToasts.rend(); ++it) {
        const IslandToast& toast = it->toast;
        const int count = countOf(toast.appId);
        auto sameApp = [&](const Notification& n) {
            return _wcsicmp(n.appId.c_str(), toast.appId.c_str()) == 0;
        };
        if (count < 0 || toast.arrival <= m_clearedUntil ||
            std::find(m_dismissed.begin(), m_dismissed.end(), toast.id) !=
                m_dismissed.end() ||
            std::any_of(m_notifications.begin(), m_notifications.end(),
                        [&](const Notification& n) {
                            return n.id == toast.id;
                        }) ||
            (count > 0 &&
             std::count_if(m_notifications.begin(), m_notifications.end(),
                           sameApp) >= count)) {
            continue;
        }
        Notification notification;
        notification.id = toast.id;
        notification.appId = toast.appId;
        notification.title = toast.title;
        notification.text = toast.text;
        notification.fullText = toast.fullText;
        notification.arrival = toast.arrival;
        notification.reply = toast.reply;
        notification.urgent = toast.urgent;
        notification.sound = toast.sound;
        notification.loop = toast.loop;
        notification.kept = true;
        m_notifications.push_back(std::move(notification));
        added = true;
    }
    ReleaseSRWLockExclusive(&g_keptToastsLock);
    if (added) {
        // (An insertion sort: stable, so the same arrival keeps its order.)
        for (size_t i = 1; i < m_notifications.size(); i++) {
            for (size_t j = i; j > 0 && m_notifications[j].arrival >
                                            m_notifications[j - 1].arrival;
                 j--) {
                std::swap(m_notifications[j], m_notifications[j - 1]);
            }
        }
        if ((int)m_notifications.size() > kMaxNotifications) {
            m_notifications.resize(kMaxNotifications);
        }
    }
}

void NotificationPanel::Layout() {
    const float s = m_scale;
    const float width = std::round(kNotificationsWidth * s);
    const float padding = std::round(12 * s);
    const float gap = std::round(8 * s);
    float y = padding;
    // "Notifications"  ...  "Clear all".
    const float header = std::round(kHeaderHeight * s);
    m_header = {padding + std::round(4 * s), y,
                width - padding - std::round(4 * s), y + header};
    m_clearAll = {m_header.right - std::round(110 * s), y, m_header.right,
                  y + header};
    // The gear right after the title ("Notifications  ·  3").
    const float gearSize = std::round(30 * s);
    float titleWidth = std::round(110 * s);
    {
        std::wstring title = Tr(L"Notifications", L"Notificações");
        if (m_notifications.size() > 1) {
            title += L"  ·  " + std::to_wstring(m_notifications.size());
        }
        winrt::com_ptr<IDWriteTextLayout> measure;
        if (m_headerFormat &&
            SUCCEEDED(m_dwrite->CreateTextLayout(
                title.c_str(), (UINT32)title.size(), m_headerFormat.get(),
                10000, header, measure.put()))) {
            DWRITE_TEXT_METRICS metrics{};
            measure->GetMetrics(&metrics);
            titleWidth = std::ceil(metrics.widthIncludingTrailingWhitespace);
        }
    }
    const float gearLeft =
        std::min(m_header.left + titleWidth + std::round(4 * s),
                 m_clearAll.left - std::round(6 * s) - gearSize);
    m_settingsButton = {gearLeft, y + (header - gearSize) / 2,
                        gearLeft + gearSize, y + (header + gearSize) / 2};
    y += header;
    const float sectionTop = y;
    // "Do not disturb" with its switch.
    // Taller rows: a name and what it does.
    const float row = std::round(kSwitchRowHeight * s);
    m_dndRow = {padding, y, width - padding, y + row};
    const float toggleWidth = std::round(36 * s);
    const float toggleHeight = std::round(20 * s);
    m_dndToggle = {m_dndRow.right - std::round(10 * s) - toggleWidth,
                   std::round((m_dndRow.top + m_dndRow.bottom - toggleHeight) /
                              2),
                   m_dndRow.right - std::round(10 * s),
                   std::round((m_dndRow.top + m_dndRow.bottom - toggleHeight) /
                              2) +
                       toggleHeight};
    // The other switches, under it.
    // (The pill's banners and their minimized case share a card.)
    auto nextRow = [&](D2D1_RECT_F* rowRect, D2D1_RECT_F* toggle,
                       bool sameCard = false) {
        y += row + (sameCard ? 0 : std::round(4 * s));
        *rowRect = {padding, y, width - padding, y + row};
        *toggle = {m_dndToggle.left, m_dndToggle.top + (y - m_dndRow.top),
                   m_dndToggle.right, m_dndToggle.bottom + (y - m_dndRow.top)};
    };
    nextRow(&m_bannerRow, &m_bannerToggle);
    nextRow(&m_minimizedRow, &m_minimizedToggle, true);
    nextRow(&m_contentRow, &m_contentToggle);
    y += row + gap;
    // Folded: only as much of it as is open (drawn clipped to it).
    const float folded = (float)std::clamp(m_settingsAmount, 0.0, 1.0);
    y = sectionTop + (y - sectionTop) * folded;
    m_settingsSection = {padding, sectionTop, width - padding, y};

    // The cards, in a list of their own that scrolls.
    m_cards.clear();
    const float card = std::round(kNotificationHeight * s);
    const float replyRow = std::round(kBannerReplyHeight * s);
    // How many lines each text takes, and the reply being typed.
    const float inner = std::round(12 * s);
    const float textWidth = width - padding * 2 - inner * 2;
    for (const auto& n : m_notifications) {
        if (std::none_of(m_cardLines.begin(), m_cardLines.end(),
                         [&](const auto& entry) { return entry.first == n.id; })) {
            m_cardLines.push_back(
                {n.id, n.fullText.empty() ? 1
                                      : WrappedLineCount(
                                            m_dwrite, m_textFormat.get(),
                                            n.fullText, textWidth,
                                            std::round(19 * s))});
        }
    }
    if (m_cardLines.size() > 200) {
        m_cardLines.erase(m_cardLines.begin(), m_cardLines.end() - 100);
    }
    m_replyLines = 1;
    if (m_replyId >= 0 && !m_replyText.empty()) {
        const std::wstring reply =
            m_replyText + (m_replyText.back() == L'\n' ? L" " : L"");
        m_replyLines = std::min(
            5, WrappedLineCount(m_dwrite, m_textFormat.get(), reply,
                                textWidth - inner - std::round(32 * s),
                                std::round(17 * s)));
    }
    float listY = 0;
    for (const auto& n : m_notifications) {
        // The one being answered has its reply box under it; one being
        // removed closes its room.
        float room = 1;
        for (const auto& motion : m_motions) {
            if (motion.id == n.id) {
                room = (float)std::clamp(motion.room, 0.0, 1.0);
            }
        }
        const float height =
            (card + CardExtra(n.id) +
             (n.id == m_replyId ? replyRow + ReplyExtra() : 0)) *
            room;
        m_cards.push_back({padding, listY, width - padding, listY + height});
        listY += (height + gap) * room;
    }
    // "No notifications" (room for it kept while the last cards go, so the
    // panel doesn't shrink and grow again).
    const float content = std::max(std::round(40 * s), listY - gap);
    // Up to half of the screen's height (and the room the panel has).
    const float link = std::round(kFooterHeight * s);
    const float half = (float)(m_monitorRect.bottom - m_monitorRect.top) / 2;
    const float room = std::min(half > 0 ? half : content,
                                MaxHeight() - y - gap - link - padding);
    const float viewport =
        std::min(content, std::max(room, std::round(120 * s)));
    m_listViewport = {0, y, width, y + viewport};
    m_scroll.SetSizes(viewport, content);
    y += viewport + gap;
    m_link = {padding, y, width - padding, y + link};
    y += link + padding / 2;
    m_size = {(LONG)width, (LONG)std::ceil(y)};
}

// A one-time code as it's read: in threes (six digits) or fours (eight).
std::wstring CodeShown(const std::wstring& code) {
    std::wstring shown = code;
    if (code.size() == 6 || code.size() == 8) {
        shown.insert(code.size() / 2, L" ");
    }
    return shown;
}

// How a one-time code's button is written: its label, the code, the icon
// (grown around its middle by `glyphGrow`, the banner's size).
struct CodeButtonFormats {
    IDWriteTextFormat* label;
    IDWriteTextFormat* code;
    IDWriteTextFormat* glyph;
    float glyphGrow;
};

// A one-time code's button (islandCopyCodes; the banner's and the list's): a
// copy icon and "Copy code", the code at its end. Once copied (`copied`
// fading in) a check and "Copied" come up from below as the others go up and
// fade, and it takes the accent's tint; lighter under the mouse (`lit`), all
// of it as seen as `opacity`.
void DrawCodeButton(ID2D1RenderTarget* target,
                    ID2D1SolidColorBrush* brush,
                    IDWriteFactory* dwrite,
                    const CodeButtonFormats& formats,
                    const D2D1_RECT_F& rect,
                    const std::wstring& code,
                    float lit,
                    float copied,
                    float opacity,
                    float scale) {
    if (!formats.label || !formats.code || !formats.glyph) {
        return;
    }
    const float radius = (rect.bottom - rect.top) / 2;
    brush->SetColor(Fg((0.16f + 0.1f * lit) * opacity));
    GlassFill(target, {rect, radius, radius}, brush);
    if (copied > 0.01f) {
        brush->SetColor(Accent(0.28f * copied * opacity));
        target->FillRoundedRectangle({rect, radius, radius}, brush);
    }
    const float pad = std::round(12 * scale);
    const float icon = std::round(16 * scale);
    const float middle = (rect.top + rect.bottom) / 2;
    const D2D1_RECT_F glyphBox{rect.left + pad, middle - icon / 2,
                               rect.left + pad + icon, middle + icon / 2};
    // The code at its end, as wide as it is.
    const std::wstring shown = CodeShown(code);
    float codeWidth = 0;
    winrt::com_ptr<IDWriteTextLayout> measured;
    if (dwrite && SUCCEEDED(dwrite->CreateTextLayout(
                      shown.c_str(), (UINT32)shown.size(), formats.code,
                      10000, rect.bottom - rect.top, measured.put()))) {
        DWRITE_TEXT_METRICS metrics{};
        measured->GetMetrics(&metrics);
        codeWidth = metrics.widthIncludingTrailingWhitespace;
    }
    const D2D1_RECT_F codeBox{
        std::max(glyphBox.right, rect.right - pad - codeWidth - 1), rect.top,
        rect.right - pad, rect.bottom};
    const DWRITE_TEXT_ALIGNMENT codeAlign = formats.code->GetTextAlignment();
    formats.code->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_TRAILING);
    brush->SetColor(Fg(0.95f * opacity));
    target->DrawText(shown.c_str(), (UINT32)shown.size(), formats.code,
                     codeBox, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    formats.code->SetTextAlignment(codeAlign);
    const D2D1_RECT_F labelBox{glyphBox.right + std::round(6 * scale),
                               rect.top, codeBox.left - std::round(8 * scale),
                               rect.bottom};
    const DWRITE_TEXT_ALIGNMENT labelAlign = formats.label->GetTextAlignment();
    formats.label->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    for (int state = 0; state < 2; state++) {
        const float amount = state ? copied : 1 - copied;
        if (amount < 0.01f) {
            continue;
        }
        const float shift = (state ? 1 - copied : -copied) * 5 * scale;
        const D2D1_MATRIX_3X2_F moved =
            D2D1::Matrix3x2F::Translation(0, shift) * was;
        brush->SetColor(Fg(0.9f * amount * opacity));
        const WCHAR glyph = state ? kGlyphCheck : kGlyphCopy;
        target->SetTransform(
            D2D1::Matrix3x2F::Scale(formats.glyphGrow, formats.glyphGrow,
                                    {(glyphBox.left + glyphBox.right) / 2,
                                     middle}) *
            moved);
        DrawGlyph(target, &glyph, 1, formats.glyph, glyphBox, brush);
        target->SetTransform(moved);
        PCWSTR label = state ? Tr(L"Copied", L"Copiado")
                             : Tr(L"Copy code", L"Copiar código");
        target->DrawText(label, (UINT32)wcslen(label), formats.label,
                         labelBox, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    target->SetTransform(was);
    formats.label->SetTextAlignment(labelAlign);
}

const std::wstring& NotificationPanel::CardCode(const Notification& n) const {
    static const std::wstring kNone;
    if (!g_settings.islandCopyCodes || !g_showNotificationContent) {
        return kNone;
    }
    if (!n.codeRead) {
        n.codeRead = true;
        n.code = FindOneTimeCode(n.title, n.fullText);
    }
    return n.code;
}

// As wide as the label and a code need, up to "Reply" (half of that room
// when the card has its own buttons too).
D2D1_RECT_F NotificationPanel::CardCodeRect(const D2D1_RECT_F& card,
                                            float extra,
                                            const Notification& n) const {
    D2D1_RECT_F replyButton, field, send;
    CardParts(card, extra, &replyButton, &field, &send);
    const float s = m_scale;
    const float left = card.left + std::round(12 * s);
    const float limit = n.reply.CanReply()
                            ? replyButton.left - std::round(6 * s)
                            : card.right - std::round(12 * s);
    const float width = n.reply.actions.empty()
                            ? std::min(std::round(220 * s), limit - left)
                            : (limit - left) / 2;
    return {left, replyButton.top, std::round(left + std::max(0.0f, width)),
            replyButton.bottom};
}

void NotificationPanel::CardParts(const D2D1_RECT_F& card,
                                  float extra,
                                  D2D1_RECT_F* replyButton,
                                  D2D1_RECT_F* field,
                                  D2D1_RECT_F* send) const {
    const float s = m_scale;
    const float inner = std::round(12 * s);
    const float base = card.top + std::round(kNotificationHeight * s) + extra;
    const float buttonHeight = std::round(24 * s);
    *replyButton = {card.right - inner - std::round(84 * s),
                    base - inner - buttonHeight + std::round(4 * s),
                    card.right - inner, base - inner + std::round(4 * s)};
    const float fieldHeight = std::round(32 * s);
    *field = {card.left + inner, base, card.right - inner,
              base + fieldHeight + ReplyExtra()};
    *send = {field->right - fieldHeight, field->bottom - fieldHeight,
             field->right, field->bottom};
}

D2D1_RECT_F NotificationPanel::CardActionRect(const D2D1_RECT_F& card,
                                              float extra,
                                              const Notification& n,
                                              size_t index) const {
    D2D1_RECT_F replyButton, field, send;
    CardParts(card, extra, &replyButton, &field, &send);
    const float s = m_scale;
    const float inner = std::round(12 * s);
    const float gap = std::round(6 * s);
    const float right =
        n.reply.CanReply() ? replyButton.left - gap : replyButton.right;
    const float count = (float)std::max<size_t>(1, n.reply.actions.size());
    // (After "Copy code", when it has one.)
    const float start = CardCode(n).empty()
                            ? card.left + inner
                            : CardCodeRect(card, extra, n).right + gap;
    const float width = std::max(
        0.0f, std::min(std::round(96 * s),
                       (right - start - gap * (count - 1)) / count));
    const float left = right - width * count - gap * (count - 1) +
                       (width + gap) * index;
    return {std::round(left), replyButton.top, std::round(left + width),
            replyButton.bottom};
}

long long NotificationPanel::HoveredCard() const {
    if ((m_hover.part == Part::Card || m_hover.part == Part::Dismiss ||
         m_hover.part == Part::ReplyButton ||
         m_hover.part == Part::CardCode) &&
        m_hover.index >= 0 && m_hover.index < (int)m_notifications.size()) {
        return m_notifications[m_hover.index].id;
    }
    if (m_hover.part == Part::CardAction && m_hover.index >= 0 &&
        m_hover.index / 16 < (int)m_notifications.size()) {
        return m_notifications[m_hover.index / 16].id;
    }
    return -1;
}

float NotificationPanel::HoverAmount(long long id) const {
    for (const auto& hover : m_cardHovers) {
        if (hover.id == id) {
            return (float)std::clamp(hover.amount, 0.0, 1.0);
        }
    }
    return 0;
}

float NotificationPanel::CardExtra(long long id) const {
    const float hover = HoverAmount(id);
    if (hover <= 0) {
        return 0;
    }
    // Room under the text for "Reply" and the card's own buttons, so they
    // don't cover it.
    float extra = 0;
    for (const auto& n : m_notifications) {
        if (n.id == id &&
            (n.reply.CanReply() || !n.reply.actions.empty() ||
             !CardCode(n).empty()) &&
            id != m_replyId) {
            extra += std::round(32 * m_scale);
        }
    }
    if (g_showNotificationContent) {
        int lines = 1;
        for (const auto& [card, count] : m_cardLines) {
            if (card == id) {
                lines = std::min(count, 3);
            }
        }
        extra += (lines - 1) * std::round(19 * m_scale);
    }
    return extra * hover;
}

NotificationPanel::Hit NotificationPanel::HitTest(POINT panelPt) const {
    // The cards, in the list (where it's shown).
    const POINT pt = ToList(panelPt);
    for (size_t i = 0; i < m_cards.size() && i < m_notifications.size() &&
                       PointInRect(panelPt, m_listViewport);
         i++) {
        if (!PointInRect(pt, m_cards[i])) {
            continue;
        }
        const Notification& n = m_notifications[i];
        if (n.id != m_replyId && HoverAmount(n.id) > 0.5f &&
            !(g_island && g_island->IsToastSnoozed(n.id))) {
            if (!CardCode(n).empty() &&
                PointInRect(pt, CardCodeRect(m_cards[i], CardExtra(n.id), n))) {
                return {Part::CardCode, (int)i};
            }
            for (size_t a = 0; a < n.reply.actions.size() && a < 16; a++) {
                if (PointInRect(pt, CardActionRect(m_cards[i], CardExtra(n.id),
                                                   n, a))) {
                    return {Part::CardAction, (int)(i * 16 + a)};
                }
            }
        }
        if (n.reply.CanReply()) {
            D2D1_RECT_F replyButton, field, send;
            CardParts(m_cards[i], CardExtra(n.id), &replyButton, &field, &send);
            if (n.id == m_replyId) {
                if (PointInRect(pt, send) && !m_replyText.empty()) {
                    return {Part::ReplySend, (int)i};
                }
                if (PointInRect(pt, field)) {
                    return {Part::ReplyField, (int)i};
                }
            } else if (PointInRect(pt, replyButton)) {
                return {Part::ReplyButton, (int)i};
            }
        }
        // The "x" at the top right of the card.
        const float size = std::round(28 * m_scale);
        if (pt.x >= m_cards[i].right - size && pt.y < m_cards[i].top + size) {
            return {Part::Dismiss, (int)i};
        }
        return {Part::Card, (int)i};
    }
    // The rest isn't scrolled.
    if (!m_notifications.empty() && PointInRect(panelPt, m_clearAll)) {
        return {Part::ClearAll};
    }
    if (PointInRect(panelPt, m_settingsButton)) {
        return {Part::SettingsButton};
    }
    // The switches, only while unfolded.
    if (m_settingsAmount < 0.9 || !PointInRect(panelPt, m_settingsSection)) {
        if (PointInRect(panelPt, m_link)) {
            return {Part::Link};
        }
        return {};
    }
    if (PointInRect(panelPt, m_dndRow)) {
        return {Part::DndToggle};
    }
    if (PointInRect(panelPt, m_contentRow)) {
        return {Part::ContentToggle};
    }
    // (The banners are the main island's: dimmed on the others.)
    if (!OtherIslandShown() && PointInRect(panelPt, m_bannerRow)) {
        return {Part::BannerToggle};
    }
    if (!OtherIslandShown() && PointInRect(panelPt, m_minimizedRow)) {
        return {Part::MinimizedToggle};
    }
    if (PointInRect(panelPt, m_link)) {
        return {Part::Link};
    }
    return {};
}

// An app's name, as the Start menu shows it, by its AppUserModelID (as
// Windows' notification center shows it for a sender without a Start menu
// entry); remembered.
std::wstring AppDisplayName(const std::wstring& appId) {
    static std::vector<std::pair<std::wstring, std::wstring>> names;
    for (const auto& [id, name] : names) {
        if (id == appId) {
            return name;
        }
    }
    if (appId == kWidgetsBadgeId) {
        return Tr(L"Widgets", L"Widgets");
    }
    // (VLC 3 from its title, see AddVlcMedia: its name even while it isn't
    // running, when "vlc.exe" alone would read "Vlc".)
    if (appId == L"vlc.exe") {
        return L"VLC";
    }
    std::wstring name;
    winrt::com_ptr<IShellItem> item;
    if (!appId.empty() &&
        SUCCEEDED(SHCreateItemInKnownFolder(kFOLDERID_AppsFolder, 0,
                                            appId.c_str(),
                                            IID_PPV_ARGS(item.put())))) {
        PWSTR display = nullptr;
        if (SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY, &display))) {
            name = display;
            CoTaskMemFree(display);
        }
    }
    // A sender without one (Windows' own, like Windows Security's
    // "Windows.Defender.SecurityCenter"): the name it registered (not a
    // file's resource left unresolved).
    if (name.empty()) {
        name = RegisteredAppValue(appId, L"DisplayName");
        if (name.find(L":\\") != std::wstring::npos) {
            name.clear();
        }
    }
    // Only a program's file name ("Spotify.exe"): its own name while it
    // runs ("Windows PowerShell"), else the file's name without ".exe".
    if (name.empty() && appId.find(L'\\') == std::wstring::npos &&
        appId.size() > 4 &&
        _wcsicmp(appId.c_str() + appId.size() - 4, L".exe") == 0) {
        if (const std::wstring path = RunningProgramPath(appId);
            !path.empty()) {
            name = GetProgramName(path.c_str());
        }
        if (name.empty()) {
            name = appId.substr(0, appId.size() - 4);
            name[0] = towupper(name[0]);
        }
    }
    if (name.empty()) {
        // "Company.App_hash!App" or a program's path: the readable part.
        name = appId;
        if (size_t slash = name.find_last_of(L'\\'); slash != name.npos) {
            name = name.substr(slash + 1);
            // "notepad.exe": the program's name.
            if (size_t dot = name.find_last_of(L'.'); dot != name.npos) {
                name = name.substr(0, dot);
            }
            if (!name.empty()) {
                name[0] = towupper(name[0]);
            }
            names.push_back({appId, name});
            return name;
        }
        if (size_t bang = name.find(L'!'); bang != name.npos) {
            name = name.substr(0, bang);
        }
        if (size_t underscore = name.find(L'_'); underscore != name.npos) {
            name = name.substr(0, underscore);
        }
        if (size_t dot = name.find_last_of(L'.'); dot != name.npos &&
                                                  dot + 1 < name.size()) {
            name = name.substr(dot + 1);
        }
    }
    names.push_back({appId, name});
    return name;
}

// A picture file on a drive of this PC (a custom AI service's own icon).
bool IsPictureFilePath(const std::wstring& path) {
    const size_t dot = path.rfind(L'.');
    if (dot == std::wstring::npos || !IsLocalDrivePath(path)) {
        return false;
    }
    PCWSTR ext = path.c_str() + dot;
    return _wcsicmp(ext, L".png") == 0 || _wcsicmp(ext, L".jpg") == 0 ||
           _wcsicmp(ext, L".jpeg") == 0 || _wcsicmp(ext, L".bmp") == 0 ||
           _wcsicmp(ext, L".webp") == 0;
}

// An app's icon (or a file's, a folder's) from the shell, in the island's
// process (see LoadAppIconBitmap), at `size` pixels; a picture file as it
// is (see IsPictureFilePath).
winrt::com_ptr<ID2D1Bitmap> LoadShellIcon(ID2D1RenderTarget* target,
                                          IWICImagingFactory* wic,
                                          const std::wstring& appId,
                                          int size) {
    winrt::com_ptr<ID2D1Bitmap> bitmap;
    if (!target || !wic) {
        return bitmap;
    }
    // (A picture file as it is; anything else from the shell.)
    HBITMAP icon = IsPictureFilePath(appId)
                       ? LoadPictureBitmap(appId.c_str(), size)
                       : nullptr;
    if (!icon) {
        icon = LoadAppIconBitmap(nullptr, appId, size);
    }
    if (icon) {
        bitmap = BitmapFromHBitmap(target, wic, icon,
                                   WICBitmapUsePremultipliedAlpha);
        DeleteObject(icon);
    }
    return bitmap;
}

// An app's icon for the island and its panels, at `size` pixels: from
// explorer, which has the shell give the icons of packaged apps too (not
// always given in the island's process), or loaded here if it can't
// (`fromExplorer` says which).
winrt::com_ptr<ID2D1Bitmap> LoadAppIcon(ID2D1RenderTarget* target,
                                        IWICImagingFactory* wic,
                                        HWND from,
                                        const std::wstring& appId,
                                        int size,
                                        bool* fromExplorer = nullptr) {
    winrt::com_ptr<ID2D1Bitmap> bitmap;
    if (fromExplorer) {
        *fromExplorer = false;
    }
    if (!target || !wic) {
        return bitmap;
    }
    if (IsPictureFilePath(appId)) {
        bitmap = LoadShellIcon(target, wic, appId, size);
        if (bitmap) {
            return bitmap;
        }
    }
    // VLC 3 from its title (#6164): the program's own icon at the size
    // asked (explorer's is its taskbar button's small picture).
    if (appId == L"vlc.exe") {
        if (const std::wstring path = RunningProgramPath(appId);
            !path.empty()) {
            bitmap = LoadShellIcon(target, wic, path, size);
            if (bitmap) {
                return bitmap;
            }
        }
    }
    HICON taskbarIcon = ExplorerAppIcon(from, appId, size);
    if (taskbarIcon) {
        bitmap = BitmapFromIcon(target, wic, taskbarIcon);
        DestroyIcon(taskbarIcon);
        if (fromExplorer) {
            *fromExplorer = bitmap != nullptr;
        }
    }
    if (!bitmap) {
        bitmap = LoadShellIcon(target, wic, appId, size);
    }
    return bitmap;
}

// The icons of the apps under "Apps that look for lyrics" and "Apps that
// bring the visualizer", made as the settings are laid out (drawing only
// reads them); one not found asked again later and later (see
// AppIconRetryAt), the ones no longer listed let go.
void ControlPanel::PrepareLyricsAppIcons() {
    ID2D1RenderTarget* target = DrawingTarget();
    if (!target || !m_wic) {
        return;
    }
    // (All the lists': the lyrics', the visualizer's and the pet's.)
    std::vector<LyricsApp> apps = LyricsApps();
    for (int list = 1; list <= 2; list++) {
        for (const auto& app : AppSwitchesOf(list)) {
            if (std::none_of(apps.begin(), apps.end(),
                             [&](const LyricsApp& other) {
                                 return other.appId == app.appId;
                             })) {
                apps.push_back(app);
            }
        }
    }
    std::erase_if(m_lyricsAppIcons, [&](const KeptAppIcon& icon) {
        return std::none_of(apps.begin(), apps.end(), [&](const LyricsApp& app) {
            return app.appId == icon.appId;
        });
    });
    const double now = NowSeconds();
    for (const auto& app : apps) {
        KeptAppIconFor(m_lyricsAppIcons, target, m_wic.get(), m_hwnd,
                       app.appId, (int)std::round(24 * m_scale), now);
    }
}

ID2D1Bitmap* ControlPanel::LyricsAppBitmap(const std::wstring& appId) const {
    return KeptIconOf(m_lyricsAppIcons, appId);
}

