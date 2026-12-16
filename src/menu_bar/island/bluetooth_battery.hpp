#pragma once
void Island::ShowOwnNotice(IslandToast toast) {
    QueueIslandToast(std::move(toast));
    ShowBanner();
}

void Island::CheckAlarms() {
    if (!m_main || m_notchBase) {
        return;
    }
    SYSTEMTIME now;
    GetLocalTime(&now);
    const long long minuteKey =
        (long long)DayNumber(now.wYear, now.wMonth, now.wDay) * 24 * 60 +
        now.wHour * 60 + now.wMinute;
    if (minuteKey <= g_alarmsMinute) {
        // (The clock or the time zone set back more than a daylight saving
        // hour: counted from now, or none would ring until it got back.)
        if (g_alarmsMinute - minuteKey > 90) {
            g_alarmsMinute = minuteKey;
        }
        return;
    }
    const long long from =
        g_alarmsMinute < 0
            ? minuteKey + 1
            : std::max(g_alarmsMinute + 1, minuteKey - kAlarmsMostMinutes + 1);
    // The minutes after the last look that are further back than the ones
    // looked at now (a long sleep): their alarms rang for nobody.
    const long long skippedFrom =
        std::max(g_alarmsMinute + 1, from - 7 * 24 * 60);
    const long long skippedTo = g_alarmsMinute < 0 ? -1 : from - 1;
    g_alarmsMinute = minuteKey;
    const long long today = DayNumber(now.wYear, now.wMonth, now.wDay);
    bool onceRang = false;
    for (auto& alarm : Alarms()) {
        if (!alarm.on) {
            continue;
        }
        if (!AlarmDueOn(alarm, from, minuteKey, today, now.wDayOfWeek)) {
            // (A once alarm whose minute went by unseen is off, not rung a
            // day late: it has no day to wait for.)
            if (!alarm.days &&
                AlarmDueOn(alarm, skippedFrom, skippedTo, today,
                           now.wDayOfWeek)) {
                alarm.on = false;
                onceRang = true;
            }
            continue;
        }
        // (Once: off now, like the iPhone's.)
        if (!alarm.days) {
            alarm.on = false;
            onceRang = true;
        }
        PetHearsAll(PetReaction::Reminder);
        IslandToast toast;
        toast.glyph = 0xE823;
        toast.glyphColor = 0xFF9F0A;
        toast.sticky = true;
        toast.title = alarm.name.empty() ? Tr(L"Alarm", L"Alarme") : alarm.name;
        toast.text = AlarmTimeText(alarm.minute);
        toast.reply.actions.push_back(
            {Tr(L"Stop", L"Parar"), L"alarm-stop", L"island"});
        // (Over and over until its Stop, a minute at most.)
        if (alarm.sound && !QuietSilencesAll() &&
            PlaySound(L"Notification.Looping.Alarm", nullptr,
                      SND_ALIAS | SND_ASYNC | SND_NODEFAULT | SND_LOOP)) {
            m_alarmRinging = true;
            SetTimer(m_hwnd, kAlarmSoundStopTimerId, kUrgentSoundMaxMs,
                     nullptr);
        }
        ShowOwnNotice(std::move(toast));
    }
    if (onceRang) {
        SaveAlarms();
        m_timerPanel.Changed();
    }
}

// The last minute the commands' schedules were looked at (like
// g_alarmsMinute's key), kept while the island restarts: a minute again (the
// clock going back, or a settings reload) doesn't run anything twice. -1
// before the first look, which counts its own minute unless a command ran in
// it before a restart (stored as commandsMinute, per account like the
// commands).
long long g_commandsMinute = -1;
// The same minute in UTC (-1 none): the clock jumping forward in one real
// minute (summer time) is told from a gap (see CommandMinutesDue).
long long g_commandsUtcMinute = -1;

// The local minutes (CheckScheduledCommands' keys) whose commands run now:
// this one; after the clock jumped forward in a single real minute by the
// zone's summer time step (01:59 to 03:00), every minute it skipped too. Not
// the ones after a longer gap (the PC asleep, the time zone moved): a command
// never runs late (the minute it's in isn't).
std::vector<long long> CommandMinutesDue(long long last,
                                         long long now,
                                         long long lastUtc,
                                         long long nowUtc) {
    TIME_ZONE_INFORMATION zone;
    const bool summer =
        now > last + 1 && nowUtc - lastUtc == 1 &&
        GetTimeZoneInformation(&zone) == TIME_ZONE_ID_DAYLIGHT &&
        now - last - 1 == zone.StandardBias - zone.DaylightBias;
    std::vector<long long> due;
    for (long long minute = summer ? last + 1 : now; minute <= now; minute++) {
        due.push_back(minute);
    }
    return due;
}

// Once a minute (the main island only, and only if some command has a
// schedule): the commands due now run, as a click would, then a notice tells
// how it went. Only the minute it is in counts (also the first one, as the
// island starts, and after a sleep or a clock set forward): what was missed
// isn't made up, but summer time's skipped minutes. Also not unless some
// island has the commands on, as their keys.
void Island::CheckScheduledCommands() {
    if (!m_main || m_notchBase) {
        return;
    }
    const auto& commands = Commands();
    if (std::none_of(commands.begin(), commands.end(),
                     [](const UserCommand& command) {
                         return command.scheduleDays != 0;
                     })) {
        return;
    }
    SYSTEMTIME now;
    GetLocalTime(&now);
    SYSTEMTIME utc;
    GetSystemTime(&utc);
    constexpr long long kDay = 24 * 60;
    const long long minuteKey =
        (long long)DayNumber(now.wYear, now.wMonth, now.wDay) * kDay +
        now.wHour * 60 + now.wMinute;
    const long long utcKey =
        (long long)DayNumber(utc.wYear, utc.wMonth, utc.wDay) * kDay +
        utc.wHour * 60 + utc.wMinute;
    // (The first look: the minute before this one, or this one if a command
    // ran in it before a restart.)
    const long long last =
        g_commandsMinute >= 0 ? g_commandsMinute
        : GetUserIntValue(L"commandsMinute", 0) == minuteKey ? minuteKey
                                                             : minuteKey - 1;
    const long long lastUtc = g_commandsUtcMinute;
    g_commandsUtcMinute = utcKey;
    if (minuteKey <= last) {
        // (The clock or the time zone set back more than a daylight saving
        // hour: counted from now, or nothing would run until it got back.)
        if (last - minuteKey > 90) {
            g_commandsMinute = minuteKey;
        }
        return;
    }
    g_commandsMinute = minuteKey;
    if (!AnyIslandLook([](Island&) { return g_settings.islandCommands; })) {
        return;
    }
    for (long long key :
         CommandMinutesDue(last, minuteKey, lastUtc, utcKey)) {
        const int minute = (int)(key % kDay);
        const long long daysBack = minuteKey / kDay - key / kDay;
        const int weekday = (int)(((now.wDayOfWeek - daysBack) % 7 + 7) % 7);
        for (const auto& command : commands) {
            if (CommandDueAt(command, minute, weekday)) {
                // (Noted: a restart in this minute doesn't run it again.)
                SetUserIntValue(L"commandsMinute", (int)minuteKey);
                RunReportedCommand(command);
            }
        }
    }
}

// The alarm's sound, not a call's ringing that came after it (one sound at
// a time: that one took its place).
void Island::StopAlarmSound() {
    KillTimer(m_hwnd, kAlarmSoundStopTimerId);
    if (m_alarmRinging) {
        m_alarmRinging = false;
        if (!m_urgentRinging) {
            PlaySound(nullptr, nullptr, 0);
        }
    }
}

void Island::CheckTimer() {
    CheckAlarms();
    CheckScheduledCommands();
    // The timer on the minimized line coming or going (see TimerLineWanted),
    // or what's playing, its grace over (see MusicLineWanted).
    if (HiddenClockWanted() != m_hiddenClockWanted ||
        (m_hiddenClockWanted && HiddenMusicChanged())) {
        StartAnimating();
    }
    if (g_settings.islandTimer && AnyTimerActive() && m_visible) {
        // Their time on the pill, and in their panel.
        Relayout();
        m_timerPanel.Refresh();
    }
    if (!m_main || m_notchBase) {
        return;
    }
    // Each countdown's end its own notice (they queue, see ShowBanner).
    bool ended = false;
    for (TimerMode mode : {TimerMode::Timer, TimerMode::Pomodoro}) {
        TimerClock& clock = TimerClockOf(mode);
        const int length = TimerLength(mode);
        if (!clock.running || !length || clock.Counted() < length) {
            continue;
        }
        // (The timer's fill stays full a few seconds, see TimerFillNow.)
        g_timerEnd = {NowSeconds(),
                      mode == TimerMode::Pomodoro && g_timer.onBreak};
        IslandToast toast;
        toast.glyph = 0xE916;
        toast.glyphColor = 0xFF9F0A;
        toast.sticky = true;
        // Its buttons, like the iPhone's (see OnOwnNoticeAction).
        const auto button = [&](PCWSTR label, PCWSTR arguments) {
            toast.reply.actions.push_back({label, arguments, L"island"});
        };
        if (mode == TimerMode::Pomodoro) {
            button(Tr(L"Stop", L"Parar"), L"pomodoro-stop");
            button(Tr(L"OK", L"OK"), L"");
            // On to the next part, from when this one ended (noticed a
            // moment later; not after a long sleep of the computer).
            const double over = clock.Counted() - length;
            if (!g_timer.onBreak) {
                g_timer.rounds++;
            }
            g_timer.onBreak = !g_timer.onBreak;
            // (A focus part over, not a break.)
            if (g_timer.onBreak) {
                PetHearsAll(PetReaction::PomodoroDone);
            }
            clock.counted = 0;
            clock.startedAt =
                NowSeconds() - (over > 0 && over < 60 ? over : 0);
            toast.title = g_timer.onBreak
                              ? Tr(L"Time for a break", L"Hora da pausa")
                              : Tr(L"Back to focus", L"De volta ao foco");
            toast.text = TimerModeName(mode, g_timer.onBreak) +
                         std::wstring(L" · ") + TimerText(mode);
        } else {
            button(Tr(L"Repeat", L"Repetir"), L"timer-repeat");
            button(Tr(L"Stop", L"Parar"), L"");
            toast.title = Tr(L"Time's up", L"Acabou o tempo");
            toast.text = DurationText(length, false);
            clock.Reset();
            // (Faísca hears it like an alarm.)
            PetHearsAll(PetReaction::Reminder);
        }
        QueueIslandToast(std::move(toast));
        ended = true;
    }
    if (!ended) {
        return;
    }
    MessageBeep(MB_ICONASTERISK);
    ShowBanner();
    ForEachIsland(&Island::FollowTimer);
}

// A timer's end again, Pomodoro stopped, an alarm's sound stopped, What's
// new opened; the notice is gone either way.
void Island::OnOwnNoticeAction(const std::wstring& arguments) {
    // A command's run notice: the command again, or its line in a terminal.
    bool terminal = false;
    if (const long long command = CommandOfAction(arguments, &terminal)) {
        RunCommandFromNotice(command, terminal);
        return;
    }
    if (arguments == L"alarm-stop") {
        if (Island* main = MainIsland()) {
            main->StopAlarmSound();
        }
        return;
    }
    if (arguments == L"whats-new") {
        OpenWhatsNew();
        return;
    }
    if (arguments == L"timer-repeat") {
        TimerClock& clock = TimerClockOf(TimerMode::Timer);
        clock.Reset();
        clock.Start();
        g_timerEnd = {};
    } else if (arguments == L"pomodoro-stop") {
        TimerClockOf(TimerMode::Pomodoro).Reset();
        g_timer.onBreak = false;
        g_timer.rounds = 0;
        g_timerEnd = {};
    } else {
        return;
    }
    ForEachIsland(&Island::FollowTimer);
}

void Island::ShowWhatsNewNotice() {
    if (!g_settings.islandWhatsNewNotice) {
        return;
    }
    SetUserStringValue(L"whatsNewTold", L"" WH_MOD_VERSION);
    IslandToast toast;
    toast.glyph = 0xE789;
    toast.glyphColor = 0x0A84FF;
    // (Once a version: it waits for its buttons, like an alarm's.)
    toast.sticky = true;
    toast.title = L"Mac Island & Dock " WH_MOD_VERSION;
    toast.text = Tr(L"See what's new in this version",
                    L"Veja o que há de novo nesta versão");
    toast.reply.actions.push_back(
        {Tr(L"What's new", L"Novidades"), L"whats-new", L"island"});
    toast.reply.actions.push_back({Tr(L"Later", L"Depois"), L"", L"island"});
    ShowOwnNotice(std::move(toast));
}

void Island::OpenWhatsNew() {
    Island& base = m_notchBase ? *m_notchBase : *this;
    base.OpenSettingsWindow();
    base.m_settingsWindow.GoToTab(kTabWhatsNew);
}

void Island::OpenSetup() {
    g_firstInstall = false;
    SetUserStringValue(L"whatsNewTold", L"" WH_MOD_VERSION);
    Island& base = m_notchBase ? *m_notchBase : *this;
    base.OpenSettingsWindow();
    base.m_settingsWindow.GoToTab(kTabSetup);
}

// (Shown even with the status notices off: it says why an option changed.)
void Island::ShowDdcCrashNotice() {
    IslandToast toast;
    toast.title = Tr(L"Brightness of external monitors turned off",
                     L"Brilho dos monitores externos desligado");
    toast.text = Tr(
        L"Windows stopped while a monitor answered a brightness call "
        L"(DDC/CI). To turn it on again: island settings > Control center > "
        L"Brightness of external monitors (DDC/CI).",
        L"O Windows parou enquanto um monitor respondia ao brilho (DDC/CI). "
        L"Para ligar de novo: configurações da ilha > Central de controle > "
        L"Brilho de monitores externos (DDC/CI).");
    toast.glyph = 0xE706;
    toast.glyphColor = 0xFF9F0A;
    toast.sticky = true;
    ShowOwnNotice(std::move(toast));
}

// The taskbar.dll version to tell now (see CheckTaskbarNotices), or
// empty: one without symbols, not told yet, while the chosen taskbar needs
// them (not the Windows taskbar left as it is).
std::wstring TaskbarSymbolsNoticeDue() {
    using Mode = decltype(g_settings.taskbarMode);
    if (g_settings.taskbarMode == Mode::Windows &&
        !g_settings.windowsHideTray) {
        return {};
    }
    std::wstring version = GetUserStringValue(L"taskbarNoSymbols", 64);
    if (version == GetUserStringValue(L"taskbarNoSymbolsTold", 64)) {
        return {};
    }
    return version;
}

std::wstring TaskbarSymbolsNoticeText(const std::wstring& version) {
    std::wstring text = Tr(
        L"A Windows update came before Microsoft published the files "
        L"Windhawk needs to change the taskbar (taskbar.dll %s). Until "
        L"they're out, the dock and the taskbar's look stay off and the "
        L"island keeps working. They come back by themselves at the next "
        L"sign-in after that.",
        L"Uma atualização do Windows chegou antes de a Microsoft publicar os "
        L"arquivos de que o Windhawk precisa para mudar a barra de tarefas "
        L"(taskbar.dll %s). Até eles saírem, a dock e o visual da barra "
        L"ficam desligados e a ilha continua funcionando. Depois disso, eles "
        L"voltam sozinhos no próximo login.");
    if (const size_t at = text.find(L"%s"); at != std::wstring::npos) {
        text.replace(at, 2, version);
    }
    return text;
}

// A notice about the taskbar (see CheckTaskbarNotices): kept until a button
// or a click. Its whole text may not fit a smaller notice, so "Details" (and
// a click on it) opens What's new, where this version's notes tell the same.
IslandToast TaskbarNotice(const std::wstring& title, const std::wstring& text) {
    IslandToast toast;
    toast.title = title;
    toast.text = text;
    toast.glyph = 0xE7BA;
    toast.glyphColor = 0xFF9F0A;
    toast.sticky = true;
    toast.reply.actions.push_back(
        {Tr(L"Details", L"Detalhes"), L"whats-new", L"island"});
    toast.reply.actions.push_back({Tr(L"OK", L"OK"), L"", L"island"});
    return toast;
}

IslandToast TaskbarSymbolsNotice(const std::wstring& version) {
    return TaskbarNotice(
        Tr(L"Taskbar back to Windows' default for now",
           L"Barra de tarefas no padrão do Windows por enquanto"),
        TaskbarSymbolsNoticeText(version));
}

// The taskbar.dll version to tell the dock isn't there on (see
// CheckTaskbarNotices), or empty: a taskbar without the parts the dock
// styles, not told yet for it, with the dock chosen and taskbar.dll's
// symbols there (else the notice above says why).
std::wstring DockFrameNoticeDue() {
    using Mode = decltype(g_settings.taskbarMode);
    if (g_settings.taskbarMode != Mode::Dock ||
        !GetUserStringValue(L"taskbarNoSymbols", 64).empty()) {
        return {};
    }
    std::wstring version = GetUserStringValue(L"taskbarNoFrame", 64);
    if (version == GetUserStringValue(L"taskbarNoFrameTold", 64)) {
        return {};
    }
    return version;
}

// The notice for a taskbar without the parts the dock styles (see
// CheckTaskbarNotices), so it's read before anyone opens an issue.
IslandToast DockFrameNotice() {
    return TaskbarNotice(
        Tr(L"The dock can't load on this taskbar",
           L"A dock não carrega nesta barra de tarefas"),
        Tr(L"Your Windows has the new taskbar, and the dock doesn't work "
           L"with it yet. For now, the taskbar stays as Windows draws it and "
           L"the island keeps working. No need to open an issue: news will "
           L"come in #7792 on the Windhawk mods GitHub.",
           L"Seu Windows está com a barra de tarefas nova, e a dock ainda não "
           L"funciona nela. Por enquanto, a barra fica como o Windows desenha "
           L"e a ilha continua funcionando. Não precisa abrir issue: as "
           L"novidades saem na #7792 do GitHub de mods do Windhawk."));
}

// (Shown even with the status notices off, like the DDC/CI one: it says why
// the taskbar changed.)
void Island::CheckTaskbarNotices() {
    if (!m_main) {
        return;
    }
    if (const std::wstring version = TaskbarSymbolsNoticeDue();
        !version.empty()) {
        SetUserStringValue(L"taskbarNoSymbolsTold", version.c_str());
        ShowOwnNotice(TaskbarSymbolsNotice(version));
    } else if (const std::wstring frame = DockFrameNoticeDue();
               !frame.empty()) {
        SetUserStringValue(L"taskbarNoFrameTold", frame.c_str());
        ShowOwnNotice(DockFrameNotice());
    }
}

// A short notice from the pill (the main island's, see ShowBanner), like a
// drive's: its glyph in a circle of its color; a click only closes it.
void Island::ShowStatusNotice(WCHAR glyph,
                              int color,
                              const std::wstring& title,
                              const std::wstring& text,
                              NoticeKind kind,
                              UINT shownMs) {
    if (!StatusNoticeShows(kind)) {
        return;
    }
    IslandToast toast;
    toast.title = title;
    toast.text = text;
    toast.glyph = glyph;
    toast.glyphColor = color;
    toast.shownMs = shownMs;
    toast.noticeKind = (int)kind;
    ShowOwnNotice(std::move(toast));
}

void ShowIslandNotice(WCHAR glyph,
                      int color,
                      const std::wstring& title,
                      const std::wstring& text) {
    if (Island* main = MainIsland()) {
        IslandScope scope(main);
        main->ShowStatusNotice(glyph, color, title, text);
    }
}

// The song the pill follows changed (islandSongNotice): its cover, title and
// artist show as a notice, like a phone's. Only another song of the same app
// and source: not the first one (as the island starts, the option comes on or
// the media comes back), a pause, a seek, the cover alone, a video or another
// app. An app like Spotify gives the new title first and the new cover a moment
// later: the notice waits a little for it.
void Island::NoteSongChange() {
    if (!m_main || m_notchBase) {
        return;
    }
    if (!g_settings.islandSongNotice || !g_settings.islandMedia) {
        if (!m_songKey.empty()) {
            StopSongNotice();
        }
        return;
    }
    // (Not a video: its title isn't a song's.)
    const MediaState& state = m_mediaState;
    if (!state.present || state.title.empty() || state.video) {
        return;
    }
    const double now = NowSeconds();
    if (state.thumbnailSerial != m_songCover) {
        m_songCover = state.thumbnailSerial;
        if (!state.thumbnail.empty()) {
            m_songCoverAt = now;
        }
    }
    const std::wstring key =
        state.appId + L"|" + state.title + L"|" + state.artist;
    if (key == m_songKey) {
        // The cover of the song that was waiting for it came.
        if (m_songWaiting && m_songCoverAt >= m_songChangedAt) {
            ShowSongNotice();
        }
        return;
    }
    const bool another = !m_songKey.empty() && m_songApp == state.appId &&
                         m_songSource == state.sourceIndex;
    m_songKey = key;
    m_songApp = state.appId;
    m_songSource = state.sourceIndex;
    KillTimer(m_hwnd, kSongTimerId);
    m_songWaiting = false;
    if (!another) {
        return;
    }
    m_songChangedAt = now;
    // (No wait for a cover that came with the title or just before it, or
    // from an app that never has one, like VLC 3's. One carried over from
    // the song before isn't this song's: it waits for the next.)
    if (!state.coverCarried &&
        (!m_songCoverAt || now - m_songCoverAt < kSongCoverFreshSeconds)) {
        ShowSongNotice();
        return;
    }
    m_songWaiting = true;
    SetTimer(m_hwnd, kSongTimerId, kSongCoverWaitMs, nullptr);
}

// The notice itself, through the banner pipeline (so "Do not disturb", the
// full screen rules and the banner's place apply as for the other notices of
// the pill). Not over anything: a banner on the pill or waiting, a panel
// (the media panel shows the song already) or the island hidden.
void Island::ShowSongNotice() {
    KillTimer(m_hwnd, kSongTimerId);
    m_songWaiting = false;
    const MediaState& state = m_mediaState;
    if (!state.present || !state.playing || m_bannerWanted ||
        !m_waitingToasts.empty() || !m_visible || AnyPanelOpen() ||
        IsIslandQuiet()) {
        return;
    }
    IslandToast toast;
    toast.title = state.title;
    toast.text = state.artist;
    toast.glyph = 0xE8D6;
    toast.glyphColor = 0xFF2D55;
    toast.song = true;
    if (!state.thumbnail.empty()) {
        // (The cover's file bytes; its number tells the covers apart.)
        toast.image = L"song:" + std::to_wstring(state.thumbnailSerial);
        toast.imageData = state.thumbnail;
    }
    IslandLog(L"Song notice shown%s", state.thumbnail.empty() ? L" (no cover)"
                                                              : L"");
    ShowOwnNotice(std::move(toast));
}

// The charger plugged in, and the battery going under 20% and 10% (each
// once until it charges again). Only on a computer with a battery.
void Island::CheckPowerNotices() {
    if (!m_main || m_notchBase) {
        return;
    }
    SYSTEM_POWER_STATUS power;
    if (!GetSystemPowerStatus(&power) || (power.BatteryFlag & 128) ||
        power.BatteryLifePercent > 100) {
        return;
    }
    const int percent = power.BatteryLifePercent;
    const int charging = power.ACLineStatus == 1 ? 1 : 0;
    const bool first = m_powerSeen < 0;
    const std::wstring level = std::to_wstring(percent) + L"%";
    if (charging != m_powerSeen) {
        m_powerSeen = charging;
        if (charging) {
            m_lowBatteryTold = 101;
            if (!first) {
                ShowStatusNotice(0xE945, 0x34C759,
                                 Tr(L"Charging", L"Carregando"), level,
                                 NoticeKind::Charger);
            }
        }
    }
    if (charging) {
        return;
    }
    for (int threshold : {10, 20}) {
        if (percent <= threshold && m_lowBatteryTold > threshold) {
            m_lowBatteryTold = threshold;
            if (!first) {
                ShowStatusNotice(0xE850, 0xFF3B30,
                                 Tr(L"Low battery", L"Bateria fraca"), level,
                                 NoticeKind::LowBattery);
            }
            break;
        }
    }
}

// "Do not disturb" (as the island shows it, see IsIslandQuiet) turned on
// or off.
void Island::NoteQuiet(bool quiet) {
    if (!m_main || m_notchBase || m_quietSeen == (int)quiet) {
        return;
    }
    const bool first = m_quietSeen < 0;
    m_quietSeen = quiet;
    if (!first) {
        ShowStatusNotice(0xE708, 0x5E5CE6,
                         Tr(L"Do not disturb", L"Não incomodar"),
                         quiet ? Tr(L"Turned on", L"Ativado")
                               : Tr(L"Turned off", L"Desativado"),
                         NoticeKind::DoNotDisturb);
    }
}

// DEVPKEY_Bluetooth_Battery: a Bluetooth device's battery in percent, which
// Windows' Settings shows for a headset (a byte on its device nodes).
constexpr DEVPROPKEY kDevPropBluetoothBattery = {
    {0x104ea319,
     0x6ee2,
     0x4701,
     {0xbd, 0x47, 0x8d, 0xdb, 0xf4, 0x25, 0xbb, 0xe5}},
    2};

// The 12 hex digits of a Bluetooth device's address in an audio filter's ID
// (upper case, like "...&0&001A7DDA7113_C00000000#..."), or empty.
std::wstring BluetoothAddressInId(const std::wstring& id) {
    for (size_t at = id.find(L'_'); at != std::wstring::npos;
         at = id.find(L'_', at + 1)) {
        if (at < 13 || id[at - 13] != L'&') {
            continue;
        }
        const std::wstring digits = id.substr(at - 12, 12);
        if (AllHex(digits)) {
            return digits;
        }
    }
    return {};
}

// A Bluetooth device's battery in percent, from the device nodes Windows
// keeps for it (those under the Bluetooth enumerator with its address in
// their ID), or -1 while Windows doesn't know it.
int BluetoothBattery(const std::wstring& address) {
    constexpr ULONG kFlags =
        CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT;
    ULONG size = 0;
    if (CM_Get_Device_ID_List_SizeW(&size, L"BTHENUM", kFlags) != CR_SUCCESS ||
        size < 2) {
        return -1;
    }
    std::vector<WCHAR> ids(size);
    if (CM_Get_Device_ID_ListW(L"BTHENUM", ids.data(), size, kFlags) !=
        CR_SUCCESS) {
        return -1;
    }
    for (WCHAR* id = ids.data(); *id; id += wcslen(id) + 1) {
        std::wstring upper = id;
        std::transform(upper.begin(), upper.end(), upper.begin(), towupper);
        DEVINST node = 0;
        DEVPROPTYPE type = 0;
        BYTE percent = 0;
        ULONG bytes = sizeof(percent);
        if (upper.find(address) != std::wstring::npos &&
            CM_Locate_DevNodeW(&node, id, CM_LOCATE_DEVNODE_NORMAL) ==
                CR_SUCCESS &&
            CM_Get_DevNode_PropertyW(node, &kDevPropBluetoothBattery, &type,
                                     &percent, &bytes, 0) == CR_SUCCESS &&
            type == DEVPROP_TYPE_BYTE && percent <= 100) {
            return percent;
        }
    }
    return -1;
}

// A Bluetooth audio device that connected, for the notice that tells it
// (see Island::StartBluetoothNotice); `percent` is read on a thread.
struct BluetoothBatteryJob {
    HWND notify;
    std::wstring name;
    std::wstring address;
    int percent = -1;
    // Read again for the low battery notice (one read, see
    // Island::CheckBluetoothBatteries), not for the connection's.
    bool check = false;
};
// Tells the island the battery was read (lParam: the job, owned by it).
constexpr UINT WM_APP_BLUETOOTH_BATTERY = WM_APP + 150;
// A headset tells its battery a little after it connects: it is read again
// this many times, this far apart, before the notice goes without it.
constexpr int kBluetoothBatteryReads = 4;
constexpr DWORD kBluetoothBatteryWaitMs = 400;

DWORD WINAPI BluetoothBatteryProc(LPVOID parameter) {
    std::unique_ptr<BluetoothBatteryJob> job((BluetoothBatteryJob*)parameter);
    int reads = 0;
    while (job->percent < 0 &&
           reads < (job->check ? 1 : kBluetoothBatteryReads)) {
        if (reads) {
            Sleep(kBluetoothBatteryWaitMs);
        }
        job->percent = BluetoothBattery(job->address);
        reads++;
    }
    if (!job->check) {
        IslandLog(L"Bluetooth battery read: %d (-1 unknown) after %d reads",
                  job->percent, reads);
    }
    const HWND notify = job->notify;
    if (PostMessage(notify, WM_APP_BLUETOOTH_BATTERY, 0, (LPARAM)job.get())) {
        job.release();
    }
    return 0;
}

// The notice's second line: "Connected", with the battery when known.
std::wstring BluetoothNoticeText(int percent) {
    std::wstring text = Tr(L"Connected", L"Conectado");
    if (percent >= 0) {
        text += L"  \u00B7  " + std::to_wstring(percent) + L"%";
    }
    return text;
}

// The Bluetooth audio outputs on now (their endpoints' IDs) and their
// devices' names: an output's filter is a Bluetooth one (its ID has the
// Bluetooth enumerator's name, see SetBluetoothAudioConnected).
void BluetoothOutputs(IMMDeviceEnumerator* devices,
                      std::vector<std::wstring>* ids,
                      std::vector<std::wstring>* names,
                      std::vector<std::wstring>* addresses) {
    // DEVPKEY_DeviceInterface_FriendlyName: the device's own name (the
    // endpoint's adds what it is, like "Headphones (...)").
    constexpr PROPERTYKEY kInterfaceName = {
        {0x026e516e,
         0xb814,
         0x414b,
         {0x83, 0xcd, 0x85, 0x6d, 0x6f, 0xef, 0x48, 0x22}},
        2};
    winrt::com_ptr<IMMDeviceCollection> endpoints;
    UINT count = 0;
    if (FAILED(devices->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE,
                                           endpoints.put())) ||
        FAILED(endpoints->GetCount(&count))) {
        return;
    }
    for (UINT i = 0; i < count; i++) {
        winrt::com_ptr<IMMDevice> endpoint;
        winrt::com_ptr<IDeviceTopology> topology;
        winrt::com_ptr<IConnector> connector;
        LPWSTR filterId = nullptr;
        LPWSTR endpointId = nullptr;
        if (FAILED(endpoints->Item(i, endpoint.put())) ||
            FAILED(endpoint->Activate(kIID_IDeviceTopology, CLSCTX_ALL,
                                      nullptr, topology.put_void())) ||
            FAILED(topology->GetConnector(0, connector.put())) ||
            FAILED(connector->GetDeviceIdConnectedTo(&filterId))) {
            continue;
        }
        std::wstring filter = filterId;
        CoTaskMemFree(filterId);
        std::transform(filter.begin(), filter.end(), filter.begin(), towupper);
        if (filter.find(L"BTHENUM") == std::wstring::npos &&
            filter.find(L"BTHHFENUM") == std::wstring::npos) {
            continue;
        }
        if (FAILED(endpoint->GetId(&endpointId))) {
            continue;
        }
        ids->push_back(endpointId);
        CoTaskMemFree(endpointId);
        std::wstring name;
        winrt::com_ptr<IPropertyStore> properties;
        if (SUCCEEDED(endpoint->OpenPropertyStore(STGM_READ,
                                                  properties.put()))) {
            for (const PROPERTYKEY& key :
                 {kInterfaceName, kPKEY_Device_FriendlyName}) {
                PROPVARIANT value;
                PropVariantInit(&value);
                if (name.empty() &&
                    SUCCEEDED(properties->GetValue(key, &value)) &&
                    value.vt == VT_LPWSTR && value.pwszVal) {
                    name = value.pwszVal;
                }
                PropVariantClear(&value);
            }
        }
        names->push_back(name);
        addresses->push_back(BluetoothAddressInId(filter));
    }
}

// The notice of a Bluetooth audio device that connected: with its battery
// when Windows knows it. The battery is read on a thread (a headset tells it
// a little after it connects, so it's read again a few times), and the
// notice shows when that is done; without an address to read it by, or a
// thread, it shows at once.
void Island::StartBluetoothNotice(const std::wstring& name,
                                  const std::wstring& address) {
    if (!StatusNoticeShows(NoticeKind::Bluetooth)) {
        return;
    }
    DropFinishedThreads(m_bluetoothThreads);
    if (!address.empty()) {
        auto* job = new BluetoothBatteryJob{m_hwnd, name, address};
        if (HANDLE thread =
                CreateThread(nullptr, 0, BluetoothBatteryProc, job, 0,
                             nullptr)) {
            m_bluetoothThreads.push_back(thread);
            return;
        }
        delete job;
    }
    ShowStatusNotice(0xE7F6, 0x0A84FF, name, BluetoothNoticeText(-1),
                     NoticeKind::Bluetooth);
}

// A connected Bluetooth headset's battery read again this often (in status
// rounds, one a minute, see kIslandStatusTicks) for its low battery notice.
constexpr int kBluetoothLowRounds = 5;

// A Bluetooth output's device's address (see BluetoothOutputs): its own,
// or (it's in the ID of some of a headset's outputs only) the first one of
// an output with the same name.
std::wstring OutputAddress(const std::vector<std::wstring>& names,
                           const std::vector<std::wstring>& addresses,
                           size_t i) {
    std::wstring address = addresses[i];
    for (size_t k = 0; address.empty() && k < names.size(); k++) {
        if (names[k] == names[i]) {
            address = addresses[k];
        }
    }
    return address;
}

