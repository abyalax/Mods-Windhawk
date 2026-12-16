#pragma once
// The Bluetooth audio devices connected: their batteries read again (on
// threads, one read each), told to NoteBluetoothBattery. Nothing while none
// is connected (m_bluetoothOutputs, kept by CheckBluetoothOutputs).
void Island::CheckBluetoothBatteries() {
    if (!m_main || m_notchBase || !m_devices || m_bluetoothOutputs.empty() ||
        !StatusNoticeShows(NoticeKind::BluetoothLow) ||
        ++m_bluetoothLowRounds < kBluetoothLowRounds) {
        return;
    }
    m_bluetoothLowRounds = 0;
    std::vector<std::wstring> ids;
    std::vector<std::wstring> names;
    std::vector<std::wstring> addresses;
    BluetoothOutputs(m_devices.get(), &ids, &names, &addresses);
    DropFinishedThreads(m_bluetoothThreads);
    std::vector<std::wstring> asked;
    for (size_t i = 0; i < names.size(); i++) {
        const std::wstring address = OutputAddress(names, addresses, i);
        if (names[i].empty() || address.empty() ||
            std::find(asked.begin(), asked.end(), address) != asked.end()) {
            continue;
        }
        asked.push_back(address);
        auto* job = new BluetoothBatteryJob{m_hwnd, names[i], address};
        job->check = true;
        if (HANDLE thread = CreateThread(nullptr, 0, BluetoothBatteryProc,
                                         job, 0, nullptr)) {
            m_bluetoothThreads.push_back(thread);
        } else {
            delete job;
        }
    }
}

// A headset's battery read (as it connected, or again): under 20% and under
// 10%, each once a discharge, a notice with its name and level (`tell`;
// the connection's own notice shows the level already).
void Island::NoteBluetoothBattery(const BluetoothBatteryJob& job, bool tell) {
    if (job.percent < 0 || job.address.empty()) {
        return;
    }
    auto found = std::find_if(
        m_bluetoothLowTold.begin(), m_bluetoothLowTold.end(),
        [&](const auto& entry) { return entry.first == job.address; });
    if (found == m_bluetoothLowTold.end()) {
        m_bluetoothLowTold.push_back({job.address, 101});
        found = m_bluetoothLowTold.end() - 1;
    }
    int& told = found->second;
    // (Charged since: the levels above told again, not the one it's at:
    // 10% charged to 20% isn't low at 20%.)
    if (told <= 100 && job.percent >= told + 10) {
        told = job.percent > 20 ? 101 : 20;
    }
    for (int threshold : {10, 20}) {
        if (job.percent <= threshold && told > threshold) {
            told = threshold;
            if (tell) {
                ShowStatusNotice(
                    0xE7F6, 0xFF3B30, job.name,
                    std::wstring(Tr(L"Low battery", L"Bateria fraca")) +
                        L"  ·  " + std::to_wstring(job.percent) + L"%",
                    NoticeKind::BluetoothLow);
            }
            break;
        }
    }
}

// A Bluetooth audio device connected: its name, once (a headset has more
// than one output: stereo and hands-free), with its battery when known.
void Island::CheckBluetoothOutputs() {
    if (!m_main || m_notchBase || !m_devices) {
        return;
    }
    std::vector<std::wstring> ids;
    std::vector<std::wstring> names;
    std::vector<std::wstring> addresses;
    BluetoothOutputs(m_devices.get(), &ids, &names, &addresses);
    std::vector<std::wstring> told;
    for (size_t i = 0; m_bluetoothKnown && i < ids.size(); i++) {
        const bool before = std::find(m_bluetoothOutputs.begin(),
                                      m_bluetoothOutputs.end(),
                                      ids[i]) != m_bluetoothOutputs.end();
        if (before || names[i].empty() ||
            std::find(told.begin(), told.end(), names[i]) != told.end()) {
            continue;
        }
        told.push_back(names[i]);
        StartBluetoothNotice(names[i], OutputAddress(names, addresses, i));
    }
    m_bluetoothKnown = true;
    m_bluetoothOutputs = std::move(ids);
}

// The desktop switched to (islandNoticeDesktop): its number and name for a
// moment, like the other status notices (also with the island minimized). The
// first read only notes where it is. It is told by the desktop's ID: closing
// one before the current desktop moves its number, not the desktop.
void Island::NoteDesktopSwitch(const VirtualDesktops& desktops) {
    const std::wstring before = std::move(m_desktopSeen);
    m_desktopSeen = desktops.currentId;
    if (!m_main || m_notchBase || before.empty() || m_desktopSeen.empty() ||
        before == m_desktopSeen || desktops.current < 0) {
        return;
    }
    std::wstring title;
    std::wstring text;
    DesktopNoticeText(desktops, desktops.current, &title, &text);
    ShowStatusNotice(0xE7F4, 0x64D2FF, title, text, NoticeKind::Desktop,
                     kDesktopNoticeMs);
}

// A reminder's second line: its time, and "Missed" for one that came due
// while the PC slept, the island wasn't running or was hidden.
std::wstring ReminderText(int minute, bool missed) {
    return EventTimeText(minute) +
           (missed ? L"  \u00B7  " + std::wstring(Tr(L"Missed", L"Perdido"))
                   : std::wstring{});
}

// A reminder in the pill, like a notification (on the calendar's day when
// clicked), with the reminder sound (silent in the island's "Do not disturb"
// when it silences them too).
void Island::ShowReminder(const CalendarEvent& event, bool missed) {
    IslandLog(L"Reminder shown%s (island %s, notices here %d)",
              missed ? L" as missed" : L"",
              m_visible ? L"shown" : L"away until it's back",
              (int)ShowsNotices());
    if (!QuietSilencesAll()) {
        MessageBeep(MB_ICONASTERISK);
    }
    IslandToast toast;
    toast.title = event.title;
    toast.text = ReminderText(event.minute, missed);
    toast.sticky = true;
    toast.reminder = true;
    m_reminderDay = {event.year, event.month, event.day};
    // (A late one isn't news to her.)
    if (!missed) {
        PetHearsAll(PetReaction::Reminder);
    }
    ShowOwnNotice(std::move(toast));
}

// While the island is hidden (a full-screen app, the Bar hidden), a reminder
// that falls due waits: taken once it's back (see Tick). One line each.
void Island::NoteHiddenReminders() {
    LoadEvents();
    SYSTEMTIME now;
    GetLocalTime(&now);
    const long long current = LocalMinutes(now.wYear, now.wMonth, now.wDay,
                                           now.wHour * 60 + now.wMinute);
    for (const auto& event : g_events) {
        if (!event.remind || event.fired || current < ReminderMinutes(event) ||
            std::find(m_heldReminders.begin(), m_heldReminders.end(),
                      event.id) != m_heldReminders.end()) {
            continue;
        }
        m_heldReminders.push_back(event.id);
        IslandLog(L"Reminder held back: the island is hidden (a full-screen "
                  L"app or the hidden bar), it shows when it's back");
    }
}

Island::UnreadApp* Island::FindUnread(const std::wstring& appId) {
    for (auto& app : m_unreadApps) {
        if (_wcsicmp(app.id.c_str(), appId.c_str()) == 0) {
            return &app;
        }
    }
    return nullptr;
}

void Island::LoadUnread() {
    m_unreadApps.clear();
    const std::wstring value = GetWholeStringValue(L"unreadApps", 8192);
    for (PCWSTR line = value.data(); *line;) {
        PCWSTR end = wcschr(line, L'\n');
        std::wstring id = NotificationAppKey(
            end ? std::wstring(line, end) : std::wstring(line));
        if (!id.empty() && !FindUnread(id)) {
            m_unreadApps.push_back({std::move(id)});
        }
        if (!end) {
            break;
        }
        line = end + 1;
    }
    m_unseen = Wh_GetIntValue(L"notificationsUnseen", 0) != 0;
}

// Kept by the main island only (the others hold the same apps).
void Island::SaveUnread() {
    if (!m_main) {
        return;
    }
    std::wstring value;
    for (const auto& app : m_unreadApps) {
        value += app.id + L"\n";
    }
    SetStoredString(L"unreadApps", value.c_str());
    Wh_SetIntValue(L"notificationsUnseen", m_unseen);
}

// A new notification: its app shows on the island with the red dot (not if
// it's the app in front), and the bell gets its dot.
void Island::AddUnread(const IslandToast& toast) {
    constexpr size_t kMaxUnreadApps = 12;
    if (toast.appId.empty() || toast.sticky) {
        return;
    }
    const std::wstring appId = NotificationAppKey(toast.appId);
    std::erase_if(m_clearedBadges, [&](const ClearedBadge& cleared) {
        return _wcsicmp(cleared.id.c_str(), appId.c_str()) == 0;
    });
    // (Minimized: it peeks out of the line, on the notch that shows the
    // notifications.)
    const bool peeks = m_minimized && !m_bar && ShowsNotices();
    // From the app in front: already seen (no dot on the island or the bell).
    if (UnreadApp* app = FindUnread(appId)) {
        app->reply = toast.reply;
    } else if (WindowMatchesApp(GetForegroundWindow(), appId)) {
        return;
    } else {
        if (m_unreadApps.size() >= kMaxUnreadApps) {
            m_unreadApps.erase(m_unreadApps.begin());
        }
        m_unreadApps.push_back({appId, toast.reply});
        if (peeks) {
            m_peekApp = appId;
            m_peekStart = NowSeconds();
        }
    }
    m_unseen = true;
    SaveUnread();
    UpdateApps();
    OpenFoldedApps(3000);
    for (auto& entry : m_appEntries) {
        if (entry.present && entry.shown > 0.9 &&
            _wcsicmp(entry.id.c_str(), appId.c_str()) == 0) {
            entry.velocity += 3.5;
        }
    }
    if (peeks && (!g_bannerEnabled || !g_bannerWhenMinimized ||
                  IsSnoozed(toast.appId))) {
        m_peekApp = appId;
        m_peekStart = NowSeconds();
    }
    StartAnimating();
}

// The folded apps out of their arrow, back in after `forMs` unless the mouse
// is on them then (see kAppsFoldTimerId).
void Island::OpenFoldedApps(UINT forMs) {
    if (!g_settings.islandFoldApps) {
        return;
    }
    if (!m_appsOpen) {
        m_appsOpen = true;
        Relayout();
        StartAnimating();
    }
    SetTimer(m_hwnd, kAppsFoldTimerId, forMs, nullptr);
}

// Grouped by app or not (see islandGroupApps): the apps on the pill follow
// (taken apart again only by new notifications).
void Island::RegroupUnread() {
    std::vector<UnreadApp> apps = std::move(m_unreadApps);
    m_unreadApps.clear();
    for (auto& app : apps) {
        app.id = NotificationAppKey(app.id);
        if (UnreadApp* same = FindUnread(app.id)) {
            same->reply = app.reply;
        } else {
            m_unreadApps.push_back(std::move(app));
        }
    }
    UnreadChanged();
}

// How long an app is ignored after its banner's "x".
constexpr double kBannerSnoozeSeconds = 60;

bool Island::IsSnoozed(const std::wstring& appId) {
    const double now = NowSeconds();
    std::erase_if(m_snoozedApps,
                  [now](const auto& entry) { return entry.second <= now; });
    return std::any_of(
        m_snoozedApps.begin(), m_snoozedApps.end(), [&](const auto& entry) {
            return _wcsicmp(entry.first.c_str(), appId.c_str()) == 0;
        });
}

void Island::MarkAppRead(const std::wstring& appId) {
    // (A copy: `appId` may be one of an island's own strings.)
    const std::wstring id = appId;
    ForEachIsland([&](Island& island) { island.MarkAppReadHere(id); });
}

void Island::MarkAppReadHere(const std::wstring& appId) {
    const size_t before = m_unreadApps.size();
    const std::wstring key = NotificationAppKey(appId);
    std::erase_if(m_unreadApps, [&](const UnreadApp& app) {
        return _wcsicmp(app.id.c_str(), appId.c_str()) == 0 ||
               _wcsicmp(app.id.c_str(), key.c_str()) == 0;
    });
    if (m_unreadApps.size() != before) {
        // Nothing left to look at: the bell's dot goes too.
        if (m_unreadApps.empty()) {
            m_unseen = false;
        }
        UnreadChanged();
    }
}

void Island::ClearAppsFromList(const std::vector<std::wstring>& apps,
                               bool all) {
    auto listed = [&](const std::wstring& id) {
        return all ||
               std::any_of(apps.begin(), apps.end(),
                           [&](const std::wstring& app) {
                               return SameNotificationApp(app, id);
                           });
    };
    std::erase_if(m_unreadApps,
                  [&](const UnreadApp& app) { return listed(app.id); });
    for (const auto& id : m_badgeApps) {
        if (listed(id)) {
            ClearBadge(id);
        }
    }
    if (all || m_unreadApps.empty()) {
        m_unseen = false;
    }
    UnreadChanged();
}

// Whether `ids` has `id` (whatever its case).
bool HasIdNoCase(const std::vector<std::wstring>& ids,
                 const std::wstring& id) {
    for (const std::wstring& each : ids) {
        if (_wcsicmp(each.c_str(), id.c_str()) == 0) {
            return true;
        }
    }
    return false;
}

// Whether the apps in the notification center matter to it now: unread
// ones, or a call, an alarm or a reminder shown or waiting.
bool Island::NeedsAppsInCenter() const {
    if (!m_unreadApps.empty() || (m_bannerWanted && m_banner.urgent)) {
        return true;
    }
    for (const IslandToast& toast : m_waitingToasts) {
        if (toast.urgent) {
            return true;
        }
    }
    return false;
}

// (The database read on the island thread once for every island: they all
// see the same center.)
void Island::OnToastsChanged() {
    bool wanted = NeedsAppsInCenter();
    for (Island* other : g_islands) {
        if (other != this && other->NeedsAppsInCenter()) {
            wanted = true;
        }
    }
    std::vector<std::wstring> inCenter;
    if (!wanted || !m_notifications.AppsInCenter(&inCenter)) {
        return;
    }
    TakeAppsInCenter(inCenter);
    for (Island* other : g_islands) {
        if (other != this) {
            IslandScope scope(other);
            other->TakeAppsInCenter(inCenter);
        }
    }
}

void Island::TakeAppsInCenter(const std::vector<std::wstring>& apps) {
    const bool urgentShown = m_bannerWanted && m_banner.urgent;
    if (!NeedsAppsInCenter()) {
        return;
    }
    std::vector<std::wstring> inCenter = apps;
    // A call, an alarm or a reminder whose notification is gone (the call
    // ended, or it was handled elsewhere) leaves the pill.
    std::erase_if(m_waitingToasts, [&](const IslandToast& toast) {
        return toast.urgent && !HasIdNoCase(inCenter, toast.appId);
    });
    if (urgentShown && !HasIdNoCase(inCenter, m_banner.appId)) {
        HideBanner();
    }
    // (An app's kept ones count as there, see MergeKeptToasts.)
    for (const auto& [id, kept] : m_notifications.KeptCounts()) {
        inCenter.push_back(id);
    }
    DropGoneUnread(inCenter);
}

void Island::DropGoneUnread(const std::vector<std::wstring>& inCenter) {
    const size_t before = m_unreadApps.size();
    std::erase_if(m_unreadApps, [&](const UnreadApp& app) {
        return !HasIdNoCase(inCenter, app.id);
    });
    if (m_unreadApps.size() == before) {
        return;
    }
    if (m_unreadApps.empty()) {
        m_unseen = false;
    }
    UnreadChanged();
    m_notifications.Refresh();
}

// How long a notification snoozed on the island waits (the time Windows
// uses for one without a choice of its own).
constexpr double kToastSnoozeSeconds = 5 * 60;

void Island::SnoozeToast(IslandToast toast) {
    // Kept by the main island (it shows them again on every island).
    if (!m_main) {
        if (Island* main = MainIsland(); main && main != this) {
            IslandScope scope(main);
            main->SnoozeToast(std::move(toast));
        }
        return;
    }
    toast.draft.clear();
    // Snoozed again: from now (once).
    if (toast.id > 0) {
        std::erase_if(m_snoozedToasts, [&](const auto& entry) {
            return entry.first.id == toast.id;
        });
    }
    m_snoozedToasts.push_back({std::move(toast), NowSeconds() +
                                                     kToastSnoozeSeconds});
    SaveSnoozed();
}

// The clock of the computer, in seconds (for times kept across restarts).
double WallClockSeconds() {
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    return (double)(((ULONGLONG)now.dwHighDateTime << 32) |
                    now.dwLowDateTime) /
           1e7;
}

// A line per notification: "<ID> <when it's due>" (the island's own, like
// a calendar reminder, aren't in the database and aren't kept).
void Island::SaveSnoozed() {
    const double now = NowSeconds();
    const double wall = WallClockSeconds();
    std::wstring value;
    for (const auto& [toast, due] : m_snoozedToasts) {
        if (toast.id > 0) {
            value += std::to_wstring(toast.id) + L" " +
                     std::to_wstring((long long)(wall + (due - now))) + L"\n";
        }
    }
    SetStoredString(L"snoozedToasts", value.c_str());
}

// Read again from the notification database: the ones gone from it (cleared
// in Windows meanwhile) are dropped.
void Island::LoadSnoozed() {
    const std::wstring value = GetWholeStringValue(L"snoozedToasts", 4096);
    const double now = NowSeconds();
    const double wall = WallClockSeconds();
    bool dropped = false;
    for (PCWSTR line = value.data(); *line;) {
        PCWSTR end = wcschr(line, L'\n');
        long long id = 0;
        long long due = 0;
        IslandToast toast;
        if (swscanf(line, L"%lld %lld", &id, &due) == 2 &&
            !IsToastSnoozed(id) && ReadToastById(id, &toast)) {
            m_snoozedToasts.push_back(
                {std::move(toast), now + std::max(0.0, (double)due - wall)});
        } else {
            dropped = true;
        }
        if (!end) {
            break;
        }
        line = end + 1;
    }
    if (dropped) {
        SaveSnoozed();
    }
}

void Island::OnNotificationsSeen() {
    if (m_unseen) {
        m_unseen = false;
        SaveUnread();
        Render(true);
    }
}

// The newest notification the island has taken (by its ID in the database,
// for each user), so the ones that come while it isn't running are found
// when it starts (see CatchUpToasts).
void NoteToastsSeen(const std::vector<IslandToast>& toasts) {
    long long newest = 0;
    for (const auto& toast : toasts) {
        newest = std::max(newest, toast.id);
    }
    if (newest > GetUserIntValue(L"notificationsSeenId", 0)) {
        SetUserIntValue(L"notificationsSeenId", (int)newest);
    }
}

// The notifications that came while the island wasn't running (the computer
// off, the island turned off or starting again) and are still in Windows'
// list: their apps show on every island with the red dot, like new ones,
// without a banner or a sound. Once, as it starts (main island).
void Island::CatchUpToasts() {
    const long long seen = GetUserIntValue(L"notificationsSeenId", 0);
    long long newest = seen;
    const std::vector<IslandToast> toasts =
        m_notifications.MissedToasts(seen, &newest);
    if (newest > seen) {
        SetUserIntValue(L"notificationsSeenId", (int)newest);
    }
    if (toasts.empty()) {
        return;
    }
    IslandLog(L"%zu apps with notifications from while the island wasn't running",
           toasts.size());
    ForEachIsland([&](Island& island) {
        for (const auto& toast : toasts) {
            island.AddUnread(toast);
        }
    });
}

// The counts read again (for the apps on the island only), drawn again if
// they changed.
void Island::UpdateAppCounts() {
    // Read once, by the main island, and passed on to the others (the
    // database is read on the island thread).
    if (!m_main) {
        if (Island* main = MainIsland(); main && main != this) {
            ShowCenterCounts(main->m_centerCounts);
        }
        return;
    }
    std::vector<std::pair<std::wstring, int>> counts;
    if (!m_appEntries.empty() || !m_unreadApps.empty()) {
        counts = m_notifications.CountsInCenter();
        // (With the kept ones an app took out itself, see MergeKeptToasts.)
        for (const auto& [id, kept] : m_notifications.KeptCounts()) {
            auto it = std::find_if(counts.begin(), counts.end(),
                                   [&](const auto& entry) {
                                       return _wcsicmp(entry.first.c_str(),
                                                       id.c_str()) == 0;
                                   });
            if (it == counts.end()) {
                counts.push_back({id, kept});
            } else {
                it->second = std::max(it->second, kept);
            }
        }
    }
    ShowCenterCounts(counts);
    for (Island* other : g_islands) {
        if (other != this) {
            IslandScope scope(other);
            other->ShowCenterCounts(counts);
        }
    }
}

void Island::ShowCenterCounts(
    const std::vector<std::pair<std::wstring, int>>& counts) {
    if (counts != m_centerCounts) {
        m_centerCounts = counts;
        Render(true);
    }
}

// Its badge's count or its notifications in the center, the bigger one.
int Island::AppCount(const std::wstring& appId) const {
    int count = 0;
    for (size_t i = 0; i < m_badgeApps.size() && i < m_badgeCounts.size();
         i++) {
        if (_wcsicmp(m_badgeApps[i].c_str(), appId.c_str()) == 0) {
            count = m_badgeCounts[i];
        }
    }
    for (const auto& [id, center] : m_centerCounts) {
        if (_wcsicmp(id.c_str(), appId.c_str()) == 0) {
            count = std::max(count, center);
        }
    }
    return count;
}

int Island::BadgeCount(const std::wstring& appId) const {
    for (size_t i = 0; i < m_badgeApps.size() && i < m_badgeCounts.size();
         i++) {
        if (m_badgeApps[i] == appId) {
            return m_badgeCounts[i];
        }
    }
    return 0;
}

bool Island::BadgeCleared(const std::wstring& appId) const {
    return std::any_of(
        m_clearedBadges.begin(), m_clearedBadges.end(),
        [&](const ClearedBadge& cleared) { return cleared.id == appId; });
}

// Its badge seen as it is now (see m_clearedBadges); nothing without one.
void Island::ClearBadge(const std::wstring& appId) {
    if (std::find(m_badgeApps.begin(), m_badgeApps.end(), appId) ==
        m_badgeApps.end()) {
        return;
    }
    const int count = BadgeCount(appId);
    for (auto& cleared : m_clearedBadges) {
        if (cleared.id == appId) {
            cleared.count = std::max(cleared.count, count);
            return;
        }
    }
    m_clearedBadges.push_back({appId, count});
}

void Island::ClearBadgeEverywhere(const std::wstring& appId) {
    // (A copy: `appId` may be one of an island's own strings.)
    const std::wstring id = appId;
    ForEachIsland([&](Island& island) {
        if (island.BadgeCleared(id)) {
            return;
        }
        island.ClearBadge(id);
        if (island.BadgeCleared(id)) {
            island.UpdateApps();
            island.StartAnimating();
            island.Render(true);
        }
    });
}

// Takes the apps with a badge from the taskbar, and the ones with unread
// notifications: new ones grow in (and peek out of the line when the pill is
// minimized), the others shrink away.
void Island::UpdateApps() {
    AcquireSRWLockShared(&g_badgeAppsLock);
    m_badgeApps = g_badgeApps;
    m_badgeCounts = g_badgeCounts;
    ReleaseSRWLockShared(&g_badgeAppsLock);
    UpdateAppCounts();
    // (A number that went down is the one it grows from: a new message
    // after some were read elsewhere brings it back.)
    for (auto& cleared : m_clearedBadges) {
        if (std::find(m_badgeApps.begin(), m_badgeApps.end(), cleared.id) !=
            m_badgeApps.end()) {
            cleared.count = std::min(cleared.count, BadgeCount(cleared.id));
        }
    }
    // A cleared badge counts again once it's gone (and comes back), or its
    // number grew.
    std::erase_if(m_clearedBadges, [&](const ClearedBadge& cleared) {
        return std::find(m_badgeApps.begin(), m_badgeApps.end(),
                         cleared.id) == m_badgeApps.end() ||
               BadgeCount(cleared.id) > cleared.count;
    });
    // The app in front's: seen (like its notifications, see AddUnread).
    const HWND foreground = GetForegroundWindow();
    for (const auto& id : m_badgeApps) {
        if (!BadgeCleared(id) && id != kWidgetsBadgeId &&
            WindowMatchesApp(foreground, id)) {
            ClearBadge(id);
        }
    }
    std::vector<std::wstring> wanted;
    for (const auto& id : m_badgeApps) {
        if (!BadgeCleared(id)) {
            wanted.push_back(id);
        }
    }
    for (const auto& app : m_unreadApps) {
        if (!HasIdNoCase(wanted, app.id)) {
            wanted.push_back(app.id);
        }
    }
    // New apps grow in; apps without a badge anymore shrink away.
    bool changed = false;
    for (const auto& id : wanted) {
        auto it = std::find_if(m_appEntries.begin(), m_appEntries.end(),
                               [&](const AppEntry& e) { return e.id == id; });
        if (it == m_appEntries.end()) {
            m_appEntries.push_back({id});
            changed = true;
            // Only out of the notch that shows the notifications (like
            // AddUnread), and not for the app in front (already seen).
            if (m_minimized && !m_bar && ShowsNotices() &&
                !WindowMatchesApp(GetForegroundWindow(), id)) {
                m_peekApp = id;
                m_peekStart = NowSeconds();
            }
        } else if (!it->present) {
            it->present = true;
            changed = true;
        }
    }
    for (auto& entry : m_appEntries) {
        const bool present =
            std::find(wanted.begin(), wanted.end(), entry.id) != wanted.end();
        if (entry.present && !present) {
            entry.present = false;
            changed = true;
        }
    }
    if (changed) {
        StartAnimating();
    }
}

// The Windows banner for a new notification is a window of the shell
// experience host that's uncloaked at the bottom right, starting with no
// height. The island shows notifications its own way (in the pill, or only
// its icons and the list), so it's moved off the screen as it shows (its
// sound still plays, and it still goes to the notification center). Windows
// places it again for each notification, so nothing stays changed if the mod
// stops.
HWND g_windowsBanner;
DWORD g_shellExperienceHostId;

bool IsShellExperienceHost(DWORD processId) {
    if (processId == g_shellExperienceHostId) {
        return true;
    }
    const bool is =
        ProcessIsOneOf(processId, {L"ShellExperienceHost.exe"});
    if (is) {
        g_shellExperienceHostId = processId;
    }
    return is;
}

// A window that may be Windows' banners: the shell experience host's, at
// the bottom right corner of its monitor (with no height yet, or already
// its size; `seen`: with its size, and shown), not in front (a flyout the
// user opened, the notification center, the calendar, the quick settings,
// comes to the front). Its process in `processId`.
bool IsCornerBannerWindow(HWND hWnd, bool seen, DWORD* processId) {
    WCHAR className[64];
    RECT rect;
    int cloaked = 1;
    MONITORINFO monitor{sizeof(monitor)};
    return GetForegroundWindow() != hWnd &&
           GetClassName(hWnd, className, ARRAYSIZE(className)) &&
           wcscmp(className, L"Windows.UI.Core.CoreWindow") == 0 &&
           GetWindowRect(hWnd, &rect) &&
           (!seen ||
            (rect.bottom > rect.top &&
             SUCCEEDED(DwmGetWindowAttribute(hWnd, DWMWA_CLOAKED, &cloaked,
                                             sizeof(cloaked))) &&
             !cloaked)) &&
           GetMonitorInfo(MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST),
                          &monitor) &&
           rect.right >= monitor.rcMonitor.right - 40 &&
           rect.bottom >= monitor.rcMonitor.bottom - 200 &&
           GetWindowThreadProcessId(hWnd, processId) &&
           IsShellExperienceHost(*processId);
}

void CALLBACK BannerWinEventProc(HWINEVENTHOOK,
                                 DWORD event,
                                 HWND hWnd,
                                 LONG idObject,
                                 LONG idChild,
                                 DWORD,
                                 DWORD) {
    if (idObject != OBJID_WINDOW || idChild != CHILDID_SELF || !hWnd ||
        !g_island) {
        return;
    }
    IslandScope scope(MainIsland());
    if (event == kEventObjectUncloaked && hWnd != g_windowsBanner) {
        // Recognized when it shows.
        DWORD processId = 0;
        if (IsCornerBannerWindow(hWnd, false, &processId)) {
            g_windowsBanner = hWnd;
            g_island->WatchWindowsBannerMoves(processId);
        }
    }
    // The island started while a stack was already showing (no uncloaking
    // to see): known by its moves as banners join it, at the bottom right
    // of its monitor.
    if (event == EVENT_OBJECT_LOCATIONCHANGE && !g_windowsBanner) {
        DWORD processId = 0;
        if (IsCornerBannerWindow(hWnd, true, &processId)) {
            g_windowsBanner = hWnd;
            g_island->OnWindowsBannerSeen();
            g_island->OnWindowsBanner(hWnd, true);
        }
        return;
    }
    if (hWnd == g_windowsBanner) {
        if (event == kEventObjectCloaked) {
            g_island->OnWindowsBannersGone();
            return;
        }
        if (event == kEventObjectUncloaked) {
            g_island->OnWindowsBannerSeen();
        }
        g_island->OnWindowsBanner(hWnd, event == kEventObjectUncloaked);
    }
}

// Once the banner is known, its moves (only that process's windows).
void Island::WatchWindowsBannerMoves(DWORD processId) {
    if (m_bannerMoveHook) {
        UnhookWinEvent(m_bannerMoveHook);
    }
    m_bannerMoveHook = SetWinEventHook(
        EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr,
        BannerWinEventProc, processId, 0, WINEVENT_OUTOFCONTEXT);
}

constexpr GUID kCLSID_CUIAutomation8 = {
    0xe22ad333,
    0xb25f,
    0x460c,
    {0x83, 0xd0, 0x05, 0x81, 0x10, 0x73, 0x95, 0xc9}};
constexpr GUID kCLSID_CUIAutomation = {
    0xff48dba4,
    0x60ef,
    0x4201,
    {0xaa, 0x87, 0x54, 0x10, 0x3e, 0xef, 0x59, 0x4e}};
constexpr GUID kIID_IUIAutomation = {
    0x30cbe57d,
    0xd9d0,
    0x452a,
    {0xab, 0x13, 0x7a, 0xc5, 0xac, 0x48, 0x25, 0xee}};
constexpr GUID kIID_IUIAutomation2 = {
    0x34723aff,
    0x0c9d,
    0x49d0,
    {0x98, 0x96, 0x7a, 0xb5, 0x2d, 0xf8, 0xcd, 0x8a}};
constexpr GUID kIID_IUIAutomationInvokePattern = {
    0xfb377fbe,
    0x8ea6,
    0x46d5,
    {0x9c, 0x73, 0x64, 0x99, 0x64, 0x2d, 0x30, 0x59}};

// The elements under `parent` with an automation ID.
winrt::com_ptr<IUIAutomationElementArray> FindByAutomationId(
    IUIAutomation* uia,
    IUIAutomationElement* parent,
    PCWSTR id) {
    winrt::com_ptr<IUIAutomationElementArray> found;
    VARIANT value;
    VariantInit(&value);
    value.vt = VT_BSTR;
    value.bstrVal = SysAllocString(id);
    winrt::com_ptr<IUIAutomationCondition> condition;
    if (value.bstrVal &&
        SUCCEEDED(uia->CreatePropertyCondition(UIA_AutomationIdPropertyId,
                                               value, condition.put()))) {
        parent->FindAll(TreeScope_Descendants, condition.get(), found.put());
    }
    VariantClear(&value);
    return found;
}

std::vector<winrt::com_ptr<IUIAutomationElement>> ElementsOf(
    IUIAutomationElementArray* array) {
    std::vector<winrt::com_ptr<IUIAutomationElement>> elements;
    int count = 0;
    if (array && SUCCEEDED(array->get_Length(&count))) {
        for (int i = 0; i < count; i++) {
            winrt::com_ptr<IUIAutomationElement> element;
            if (SUCCEEDED(array->GetElement(i, element.put())) && element) {
                elements.push_back(std::move(element));
            }
        }
    }
    return elements;
}

std::wstring ElementName(IUIAutomationElement* element) {
    std::wstring name;
    BSTR value = nullptr;
    if (SUCCEEDED(element->get_CurrentName(&value)) && value) {
        name = value;
    }
    SysFreeString(value);
    return name;
}

std::wstring ElementAutomationId(IUIAutomationElement* element) {
    std::wstring id;
    BSTR value = nullptr;
    if (SUCCEEDED(element->get_CurrentAutomationId(&value)) && value) {
        id = value;
    }
    SysFreeString(value);
    return id;
}

// The notifications in a stack: its "window" elements (one per banner).
// Windows numbers the ones after the first ("PriorityToastView3"), so
// they're told apart by their ID's start; one with another ID counts as not
// a call's, an alarm's or a reminder's.
winrt::com_ptr<IUIAutomationElementArray> FindBannerViews(
    IUIAutomation* uia,
    IUIAutomationElement* root) {
    winrt::com_ptr<IUIAutomationElementArray> found;
    VARIANT value;
    VariantInit(&value);
    value.vt = VT_I4;
    value.lVal = UIA_WindowControlTypeId;
    winrt::com_ptr<IUIAutomationCondition> condition;
    if (SUCCEEDED(uia->CreatePropertyCondition(UIA_ControlTypePropertyId,
                                               value, condition.put()))) {
        root->FindAll(TreeScope_Descendants, condition.get(), found.put());
    }
    return found;
}

// A title as both sides show it: one line, spaces collapsed, trimmed.
std::wstring BannerText(const std::wstring& text) {
    std::wstring result;
    for (WCHAR c : text) {
        const bool space = iswspace(c);
        if (space && (result.empty() || result.back() == L' ')) {
            continue;
        }
        result += space ? L' ' : c;
    }
    while (!result.empty() && result.back() == L' ') {
        result.pop_back();
    }
    return result;
}

struct WindowsBannerRequest {
    ~WindowsBannerRequest() {
        if (stop) {
            CloseHandle(stop);
        }
    }
    HWND banner;
    // The thread's own handle of the island's stop event.
    HANDLE stop;
    DWORD delayMs;
    // The notification's title, and its button to press (-1: its "x"), or
    // none (kReadOnly).
    std::wstring title;
    int press;
    WindowsBannerRead fallback;
};
constexpr int kReadOnly = -2;

// Reads the notifications in Windows' stack of banners; presses one's
// button first if asked (and reads again a moment later).
DWORD WINAPI WindowsBannerThreadProc(LPVOID parameter) {
    std::unique_ptr<WindowsBannerRequest> request(
        (WindowsBannerRequest*)parameter);
    if (request->delayMs &&
        WaitForSingleObject(request->stop, request->delayMs) == WAIT_OBJECT_0) {
        return 0;
    }
    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    WindowsBannerRead read = std::move(request->fallback);
    {
        winrt::com_ptr<IUIAutomation> uia;
        if (FAILED(CoCreateInstance(kCLSID_CUIAutomation8, nullptr,
                                    CLSCTX_INPROC_SERVER, kIID_IUIAutomation,
                                    uia.put_void()))) {
            CoCreateInstance(kCLSID_CUIAutomation, nullptr,
                             CLSCTX_INPROC_SERVER, kIID_IUIAutomation,
                             uia.put_void());
        }
        // Not waiting long for a busy shell.
        winrt::com_ptr<IUIAutomation2> uia2;
        if (uia && SUCCEEDED(uia->QueryInterface(kIID_IUIAutomation2,
                                                 uia2.put_void()))) {
            uia2->put_ConnectionTimeout(1500);
            uia2->put_TransactionTimeout(1500);
        }
        auto readViews = [&](bool press) {
            read.views.clear();
            // What would be pressed, in each view titled like the pill's.
            std::vector<winrt::com_ptr<IUIAutomationElement>> targets;
            winrt::com_ptr<IUIAutomationElement> root;
            if (!uia || FAILED(uia->ElementFromHandle(request->banner,
                                                      root.put())) ||
                !root) {
                return;
            }
            {
                for (const auto& view :
                     ElementsOf(FindBannerViews(uia.get(), root.get()).get())) {
                    WindowsBannerView entry;
                    entry.priority =
                        ElementAutomationId(view.get())
                            .starts_with(L"PriorityToastView");
                    const auto titles = ElementsOf(
                        FindByAutomationId(uia.get(), view.get(), L"Title")
                            .get());
                    if (!titles.empty()) {
                        entry.title = BannerText(ElementName(titles[0].get()));
                    }
                    const auto buttons = ElementsOf(
                        FindByAutomationId(uia.get(), view.get(),
                                           L"VerbButton")
                            .get());
                    for (const auto& button : buttons) {
                        entry.buttons.push_back(ElementName(button.get()));
                    }
                    const auto dismiss = ElementsOf(
                        FindByAutomationId(uia.get(), view.get(),
                                           L"DismissButton")
                            .get());
                    entry.dismiss = !dismiss.empty();
                    // To press: the notification's own button, or its "x".
                    if (press && entry.priority &&
                        entry.title == BannerText(request->title)) {
                        targets.push_back(
                            request->press >= 0
                                ? (request->press < (int)buttons.size()
                                       ? buttons[request->press]
                                       : nullptr)
                                : (dismiss.empty() ? nullptr : dismiss[0]));
                    }
                    read.views.push_back(std::move(entry));
                }
            }
            // Pressed only when one notification matches: with two alike
            // ("Meeting" twice), Windows' own isn't guessed (the island's
            // button is pressed instead).
            winrt::com_ptr<IUIAutomationInvokePattern> invoke;
            if (targets.size() == 1 && targets[0] &&
                SUCCEEDED(targets[0]->GetCurrentPatternAs(
                    UIA_InvokePatternId, kIID_IUIAutomationInvokePattern,
                    invoke.put_void())) &&
                invoke && SUCCEEDED(invoke->Invoke())) {
                read.pressed = true;
            }
        };
        if (request->press != kReadOnly) {
            read.pressRequested = true;
            readViews(true);
            // Windows takes it away: read again once it's gone.
            if (read.pressed &&
                WaitForSingleObject(request->stop, 700) == WAIT_OBJECT_0) {
                uia2 = nullptr;
                uia = nullptr;
                if (SUCCEEDED(comResult)) {
                    CoUninitialize();
                }
                return 0;
            }
        }
        readViews(false);
    }
    if (SUCCEEDED(comResult)) {
        CoUninitialize();
    }
    AcquireSRWLockExclusive(&g_windowsBannerReadsLock);
    g_windowsBannerReads.push_back(std::move(read));
    ReleaseSRWLockExclusive(&g_windowsBannerReadsLock);
    if (HWND island = g_islandWnd) {
        PostMessage(island, WM_APP_BANNER_READ, 0, 0);
    }
    return 0;
}

// Whether Windows shows banners now: not with its "Do not disturb" (or a
// Focus rule), in full screen, or while presenting.
bool WindowsShowsBanners() {
    QUERY_USER_NOTIFICATION_STATE state;
    return !IsDoNotDisturbOn() && NotificationState(&state) &&
           state == QUNS_ACCEPTS_NOTIFICATIONS;
}

// Whether Windows shows an app's notifications as banners (its own
// notification settings, read only).
bool AppShowsBanners(const std::wstring& appId) {
    const std::wstring key =
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Notifications\\"
        L"Settings\\" +
        appId;
    for (PCWSTR value : {L"Enabled", L"ShowBanner"}) {
        DWORD data = 1;
        DWORD size = sizeof(data);
        if (RegGetValue(HKEY_CURRENT_USER, key.c_str(), value,
                        RRF_RT_REG_DWORD, nullptr, &data,
                        &size) == ERROR_SUCCESS &&
            data == 0) {
            return false;
        }
    }
    return true;
}

// Whether a Windows banner is on now (its window uncloaked): new ones wait
// their turn behind it.
bool WindowsBannerShowing() {
    int cloaked = 1;
    return g_windowsBanner && IsWindow(g_windowsBanner) &&
           SUCCEEDED(DwmGetWindowAttribute(g_windowsBanner, DWMWA_CLOAKED,
                                           &cloaked, sizeof(cloaked))) &&
           !cloaked;
}

// Whether the island takes new notifications from the Windows banner now
// (see ShowBanner): in the pill, or as its app's icon and the bell's dot (the
// bar, a panel open, typing a reply). Not with its banners off, minimized
// (or the Bar hidden) without them, when new notifications can't be read, or
// when Windows shows no banners (with its "Do not disturb", in full screen).
bool Island::CanTakeBanners() const {
    return g_settings.islandHideWindowsBanners && g_bannerEnabled &&
           g_toastWatchReady &&
           !((m_minimized || m_barHidden) && !g_bannerWhenMinimized) &&
           WindowsShowsBanners();
}

bool Island::ShowsNotifications() const {
    if (!ShowsNotices()) {
        return false;
    }
    return m_main ? g_notifyMain
                  : std::find(g_notifyScreens.begin(), g_notifyScreens.end(),
                              m_ownDevice) != g_notifyScreens.end();
}

void Island::CloseBannerEverywhere() {
    if (m_stackTakeover && m_takeoverDismiss) {
        PressWindowsBanner(-1, L"");
    }
    const IslandToast shown = m_banner;
    for (Island* other : g_islands) {
        if (other == this || !other->m_bannerWanted ||
            other->m_banner.appId != shown.appId ||
            (shown.id > 0 ? other->m_banner.id != shown.id
                          : other->m_banner.title != shown.title)) {
            continue;
        }
        IslandScope scope(other);
        other->EndBannerTyping();
        other->HideBanner();
    }
    EndBannerTyping();
    HideBanner();
}

bool Island::AnyIslandTakesBanners() const {
    return std::any_of(g_islands.begin(), g_islands.end(),
                       [](const Island* island) {
                           return island->ShowsNotifications() &&
                                  island->CanTakeBanners();
                       });
}

// How long a notification the island read while no stack showed waits for
// the next stack (Windows shows its banner at once, or not at all).
constexpr double kBannerOwedSeconds = 6;

// The island read a notification: its Windows banner goes (`take`) or
// stays (see m_bannersOwed).
void Island::OweWindowsBanner(bool take) {
    const double now = NowSeconds();
    // It joined the stack showing now (or started it, just before).
    if (m_stackShowing && WindowsBannerShowing()) {
        if (!take) {
            KeepWindowsBannersShown();
        } else if (m_stackWaiting && !m_stackMustShow) {
            // The one it waited for: it stays off the screen.
            m_stackWaiting = false;
            KillTimer(m_hwnd, kBannerRestoreTimerId);
        } else if (!m_stackHidden && !m_stackMustShow &&
                   now - m_bannerShownAt < BannerRestoreSeconds() + 2 &&
                   CanTakeBanners()) {
            // Put back a moment ago, still waiting for it: off again.
            HideWindowsStack();
        }
        return;
    }
    m_bannersOwed.push_back({now + kBannerOwedSeconds, take});
}

// How long a Windows banner hidden ahead of the pill waits for it: longer
// when the pill may be downloading the notification's picture first.
double Island::BannerRestoreSeconds() const {
    return (g_settings.islandWebPictures ? 9000 : kBannerRestoreMs) / 1000.0;
}

// Moves the Windows banners off the screen when the island shows their
// notifications instead (see m_bannersOwed). A new stack is hidden right
// away when the island can show notifications, so it doesn't flash, and
// put back if the island doesn't read its notification shortly after (see
// RestoreWindowsBanner). Never a window that's in front (a flyout the user
// opened).
void Island::OnWindowsBanner(HWND banner, bool appeared) {
    if ((!g_settings.islandHideWindowsBanners && !WindowsQuietForIsland()) ||
        GetForegroundWindow() == banner) {
        return;
    }
    int cloaked = 0;
    RECT rect;
    if (FAILED(DwmGetWindowAttribute(banner, DWMWA_CLOAKED, &cloaked,
                                     sizeof(cloaked))) ||
        cloaked || !GetWindowRect(banner, &rect)) {
        return;
    }
    const double now = NowSeconds();
    const int below = GetSystemMetrics(SM_YVIRTUALSCREEN) +
                      GetSystemMetrics(SM_CYVIRTUALSCREEN) + 200;
    // A new stack: the notifications read just before are its first ones
    // (all the island's, or not); with none, it waits for them.
    if (appeared) {
        m_bannerShownAt = now;
        KillTimer(m_hwnd, kBannerRestoreTimerId);
        if (rect.top < below) {
            m_bannerHomeBottom = rect.bottom;
        }
        m_stackShowing = true;
        m_stackHidden = m_stackWaiting = m_stackMustShow = false;
        m_stackTakeover = false;
        m_stackHeight = rect.bottom - rect.top;
        m_bannerReadRetries = 0;
        std::erase_if(m_bannersOwed, [now](const OwedBanner& owed) {
            return owed.until < now;
        });
        // With the island's own notifications: the call, alarm or reminder
        // on the pill may be this one.
        if (WantsTakeover()) {
            ReadWindowsBanners(300);
        }
        if (!g_settings.islandHideWindowsBanners) {
            m_bannersOwed.clear();
        } else if (!m_bannersOwed.empty()) {
            const bool all =
                std::all_of(m_bannersOwed.begin(), m_bannersOwed.end(),
                            [](const OwedBanner& owed) { return owed.take; });
            m_stackHidden = all;
            m_stackMustShow = !all;
            m_bannersOwed.clear();
        } else if (CanTakeBanners() && !WindowsQuietForIsland()) {
            m_stackHidden = m_stackWaiting = true;
            SetTimer(m_hwnd, kBannerRestoreTimerId,
                     (UINT)(BannerRestoreSeconds() * 1000), nullptr);
        }
        // With the island's own notifications, Windows shows only calls,
        // alarms and reminders: hidden at once while it's read (see
        // OnWindowsBannersRead), back if it isn't the island's.
        m_stackChangedAt = now;
        CheckShown();
        if (CanTakeOverAhead()) {
            m_stackHidden = m_stackWaiting = true;
            SetTimer(m_hwnd, kBannerRestoreTimerId, kBannerRestoreMs, nullptr);
            ReadWindowsBanners(0);
        }
    }
    // Another notification joined the stack (or one left): read again.
    if (!appeared && m_stackShowing &&
        rect.bottom - rect.top != m_stackHeight) {
        m_stackHeight = rect.bottom - rect.top;
        m_stackChangedAt = now;
        if (WantsTakeover() || m_stackTakeover || m_stackWaiting ||
            (m_stackHidden && WindowsQuietForIsland())) {
            m_bannerReadRetries = 0;
            ReadWindowsBanners(150);
        }
    }
    // Where Windows has it, while it's on the screen.
    if (!m_stackHidden && !appeared && rect.top < below) {
        m_bannerHomeBottom = rect.bottom;
    }
    // Windows may move it back as it shows: off again.
    if (m_stackHidden && rect.top < below) {
        SetWindowPos(banner, nullptr, rect.left, below, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

void Island::OnWindowsBannersGone() {
    KillTimer(m_hwnd, kBannerRestoreTimerId);
    if (m_stackTakeover && m_bannerWanted && m_banner.urgent) {
        m_banner.reply.actions = m_bannerOwnActions;
        Render(true);
    }
    m_stackTakeover = false;
    m_stackShowing = false;
    m_stackHidden = m_stackWaiting = m_stackMustShow = false;
}

// Whether the island takes over Windows' banner for a call, an alarm or a
// reminder it shows (see WantsTakeover): with the island's own
// notifications and Windows' "Do not disturb" on (`quiet`), the island
// shown, no panel open, and minimized (or the Bar hidden) only with banners
// even then, as it shows its own (see ShowToasts).
bool TakesOverBanner(bool quiet,
                     bool visible,
                     bool minimized,
                     bool panelOpen,
                     bool bannerWhenMinimized) {
    return quiet && visible && !panelOpen &&
           (!minimized || bannerWhenMinimized);
}

