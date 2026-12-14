#pragma once
// The AI agents' files watched by the main island while some island shows
// them (a monitor with a profile of its own too): read when one changes,
// and once now.
void Island::UpdateAiUsageWatch() {
    if (!m_hwnd) {
        return;
    }
    if (RunOnMain(&Island::UpdateAiUsageWatch)) {
        return;
    }
    if (!AnyIslandLook([](Island&) { return g_settings.islandAiUsage; })) {
        StopAiUsageWatch();
        g_aiCustom.clear();
        m_aiCustomFileWatched.clear();
        m_aiCustomEntriesWatched = -1;
        m_aiCustomMissing.clear();
        return;
    }
    const bool wantCustom = AnyIslandLook([](Island&) {
        return g_settings.islandAiUsage && g_settings.islandAiCustom;
    });
    const std::wstring customFile =
        wantCustom ? g_aiCustomFile : std::wstring();
    if (m_aiUsageThread) {
        if (customFile == m_aiCustomFileWatched &&
            g_aiCustomEntriesVersion == m_aiCustomEntriesWatched) {
            return;
        }
        StopAiUsageWatch();
    }
    if (!wantCustom) {
        g_aiCustom.clear();
    }
    m_aiUsageStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!m_aiUsageStop) {
        return;
    }
    auto* job = new AiUsageJob{m_hwnd, m_aiUsageStop};
    // (Its file only this account's before Claude Code writes there.)
    if (g_settings.islandAiClaude) {
        PrepareClaudeUsageFile();
    }
    const std::wstring status = ClaudeUsageFile();
    job->folders[(int)AiAgent::Claude] = status.substr(0, status.rfind(L'\\'));
    const std::wstring codex = CodexSessionsFolder();
    m_aiCodexWatched = !codex.empty() && GetFileAttributes(codex.c_str()) !=
                                             INVALID_FILE_ATTRIBUTES;
    if (m_aiCodexWatched) {
        job->folders[(int)AiAgent::Codex] = codex;
    }
    m_aiCustomFileWatched = customFile;
    m_aiCustomEntriesWatched = g_aiCustomEntriesVersion;
    m_aiCustomMissing.clear();
    // (A folder not there yet waits for the minute's look.)
    auto folderThere = [&](const std::wstring& folder) {
        if (GetFileAttributes(folder.c_str()) != INVALID_FILE_ATTRIBUTES) {
            return true;
        }
        m_aiCustomMissing.push_back(folder);
        return false;
    };
    if (!customFile.empty()) {
        const std::wstring folder = AiCustomFolder(customFile);
        if (!folder.empty() && folderThere(folder)) {
            job->folders[kAiAgents] = folder;
        }
        job->customFile = customFile;
    }
    if (wantCustom) {
        job->customEntries = g_aiCustomEntries;
        for (const auto& entry : g_aiCustomEntries) {
            const std::wstring folder = AiCustomFolder(entry.file);
            if (folder.empty() ||
                _wcsicmp(folder.c_str(),
                         job->folders[kAiAgents].c_str()) == 0 ||
                !folderThere(folder)) {
                continue;
            }
            const bool seen = std::any_of(
                job->extraFolders.begin(), job->extraFolders.end(),
                [&](const std::wstring& f) {
                    return _wcsicmp(f.c_str(), folder.c_str()) == 0;
                });
            if (!seen) {
                job->extraFolders.push_back(folder);
            }
        }
    }
    m_aiUsageThread =
        CreateThread(nullptr, 0, AiUsageThreadProc, job, 0, nullptr);
    if (!m_aiUsageThread) {
        delete job;
        CloseHandle(m_aiUsageStop);
        m_aiUsageStop = nullptr;
        return;
    }
    SetTimer(m_hwnd, kAiUsageTimerId, kAiUsageMinuteMs, nullptr);
}

void Island::StopAiUsageWatch() {
    if (m_hwnd) {
        KillTimer(m_hwnd, kAiUsageTimerId);
    }
    if (m_aiUsageThread) {
        SetEvent(m_aiUsageStop);
        JoinThread(m_aiUsageThread);
        // (What it read and posted, not taken yet.)
        MSG msg;
        while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_AI_USAGE,
                                     WM_APP_AI_USAGE, PM_REMOVE)) {
            delete (AiUsageRead*)msg.lParam;
        }
    }
    if (m_aiUsageStop) {
        CloseHandle(m_aiUsageStop);
        m_aiUsageStop = nullptr;
    }
}

void Island::RelayoutAiUsage() {
    ForEachIsland([](Island& island) {
        if (g_settings.islandAiUsage) {
            island.Relayout();
            island.m_aiUsagePanel.Refresh();
        }
    });
}

// Each minute: the time left goes down (laid out again, nothing read); Codex's
// sessions and the custom files' folders watched once they're there (a tool
// makes its folder on its first run), and the watch started again if its
// thread ended by itself (a folder it watched gone).
void Island::OnAiUsageMinute() {
    // Watched again from the start when its thread ended, Codex's folder
    // came, or a custom file's folder did (each looked at only when the
    // one before didn't hold).
    bool again = m_aiUsageThread &&
                 WaitForSingleObject(m_aiUsageThread, 0) == WAIT_OBJECT_0;
    if (!again && !m_aiCodexWatched) {
        const std::wstring codex = CodexSessionsFolder();
        again = !codex.empty() &&
                GetFileAttributes(codex.c_str()) != INVALID_FILE_ATTRIBUTES;
    }
    again = again ||
            std::any_of(m_aiCustomMissing.begin(), m_aiCustomMissing.end(),
                        [](const std::wstring& folder) {
                            return GetFileAttributes(folder.c_str()) !=
                                   INVALID_FILE_ATTRIBUTES;
                        });
    if (again) {
        StopAiUsageWatch();
        UpdateAiUsageWatch();
        return;
    }
    RelayoutAiUsage();
}

// An agent's app (its Start menu ID), whose icon stands for it on the pill:
// the first of its apps installed (Claude's from the Store or its
// installer; OpenAI's Codex app); empty without one.
std::wstring Island::AiAgentApp(int agent) {
    static constexpr PCWSTR kApps[kAiAgents][2] = {
        {L"Claude_pzs8sxrjxfjjc!Claude",
         L"com.squirrel.AnthropicClaude.claude"},
        {L"OpenAI.Codex_2p2nqsd0c76g0!App", nullptr}};
    for (PCWSTR app : kApps[agent]) {
        if (app && GetAppBitmap(app)) {
            return app;
        }
    }
    return {};
}

// Both agents as the watching thread read them (another island's look may
// show the one this one's doesn't), and the islands showing them laid out
// again.
void Island::OnAiUsageRead(const AiUsageRead& read) {
    if (read.claudeRead) {
        g_aiUsage[(int)AiAgent::Claude] = read.claude;
    }
    g_aiUsage[(int)AiAgent::Codex] = read.codex;
    if (read.customRead) {
        g_aiCustom = read.custom;
    }
    RelayoutAiUsage();
}

// The Recycle Bin watched by the main island while some island shows it:
// Windows tells it each change (see WM_APP_RECYCLE_CHANGED), and it's
// counted again a moment later.
void Island::UpdateRecycleWatch() {
    if (!m_hwnd) {
        return;
    }
    if (RunOnMain(&Island::UpdateRecycleWatch)) {
        return;
    }
    const bool wanted =
        AnyIslandLook([](Island&) { return g_settings.islandRecycleBin; });
    if (wanted == (m_recycleNotify != 0)) {
        return;
    }
    if (!wanted) {
        SHChangeNotifyDeregister(m_recycleNotify);
        m_recycleNotify = 0;
        KillTimer(m_hwnd, kRecycleTimerId);
        return;
    }
    PIDLIST_ABSOLUTE bin = nullptr;
    if (SUCCEEDED(SHGetKnownFolderIDList(FOLDERID_RecycleBinFolder, 0,
                                         nullptr, &bin))) {
        SHChangeNotifyEntry entry{bin, TRUE};
        m_recycleNotify = SHChangeNotifyRegister(
            m_hwnd,
            SHCNRF_ShellLevel | SHCNRF_InterruptLevel | SHCNRF_NewDelivery,
            SHCNE_ALLEVENTS, WM_APP_RECYCLE_CHANGED, 1, &entry);
        CoTaskMemFree(bin);
    }
    // (Windows not ready yet, right after the PC starts: watched again a
    // moment later, see kRecycleTimerId.)
    if (!m_recycleNotify) {
        if (!m_recycleWatchFailed) {
            IslandLog(L"The Recycle Bin can't be watched: trying again");
        }
        m_recycleWatchFailed = true;
        SetTimer(m_hwnd, kRecycleTimerId, kRecycleRetryMs, nullptr);
    } else {
        m_recycleWatchFailed = false;
    }
    StartRecycleCount();
}

// The PC did something she may react to (see PetReaction): once per kind on
// this island, never in its first moments or right after the PC woke up,
// and not again within the kind's gap. PetReact decides whether she shows
// here. False when it didn't go on.
bool Island::PetHears(PetReaction reaction) {
    const int kind = (int)reaction;
    if (!PetListens() || kind < 0 || kind >= kPetEventKinds) {
        return false;
    }
    const double now = NowSeconds();
    if (!PetEventOpen(now, m_petHearsFrom, g_petResumedAt, m_petHeardAt[kind],
                      PetEventGap(reaction))) {
        return false;
    }
    m_petHeardAt[kind] = now;
    PetReact(reaction);
    return true;
}

// Every island hears it, each as itself (the ones without her ignore it):
// for what the main island learns for all of them.
void Island::PetHearsAll(PetReaction reaction) {
    ForEachIsland([reaction](Island& island) { island.PetHears(reaction); });
}

void PetHearsFileMove() {
    Island::PetHearsAll(PetReaction::FileMove);
}

// What the pill shows of the volume, to tell a change from the same word
// again; empty while she doesn't listen (nothing is built then).
std::wstring Island::PetVolumeKey() const {
    return PetListens() ? m_volumeGlyph + m_volumeText.text : std::wstring();
}

void Island::PetVolumeHeard(const std::wstring& before) {
    if (!before.empty() && before != PetVolumeKey()) {
        PetHears(PetReaction::Volume);
    }
}

// The internet lost (not just a network changing: connecting doesn't count)
// and back, as the pill's network state moves (see UpdateNetwork). The end
// is told only for a loss she was told of, so the first state after the
// island starts, or after a wake-up, says nothing.
void Island::PetNetworkStep() {
    const bool online = m_netState == NetState::Online;
    const bool lost = !online && m_netState != NetState::Connecting;
    if (!PetListens()) {
        m_petNetLost = false;
    } else if (online && m_petNetLost) {
        m_petNetLost = false;
        PetHears(PetReaction::WifiUp);
    } else if (lost && m_petNetUp) {
        m_petNetLost = PetHears(PetReaction::WifiDown);
    }
    if (online || lost) {
        m_petNetUp = online;
    }
}

// A drive arrived (WM_DEVICECHANGE reaches every island's window; not
// network drives).
void Island::PetDeviceStep(WPARAM event, LPARAM data) {
    const auto* header = (const DEV_BROADCAST_HDR*)data;
    if (event != DBT_DEVICEARRIVAL || !PetListens() || !header ||
        header->dbch_devicetype != DBT_DEVTYP_VOLUME) {
        return;
    }
    const auto* volume = (const DEV_BROADCAST_VOLUME*)header;
    if (!(volume->dbcv_flags & DBTF_NET) && volume->dbcv_unitmask) {
        PetHears(PetReaction::Usb);
    }
}

// The power source turned to the wall (the setting's data: 0 the wall, 1 the
// battery, 2 a UPS). It comes once as the island starts too: kept quiet by
// the first moments.
void Island::PetPowerStep(const POWERBROADCAST_SETTING* setting) {
    if (setting && PetListens() &&
        IsEqualGUID(setting->PowerSetting, kGUID_AcDcPowerSource) &&
        setting->DataLength >= sizeof(DWORD) &&
        *(const DWORD*)setting->Data == 0) {
        PetHears(PetReaction::Charger);
    }
}

// A picture came on the clipboard and the Snipping Tool (Win+Shift+S) or
// Print Screen made it: nobody owns the clipboard then, or Explorer does.
// The clipboard isn't opened.
void Island::PetClipboardStep() {
    if (!PetListens() || (!IsClipboardFormatAvailable(CF_DIB) &&
                          !IsClipboardFormatAvailable(CF_BITMAP))) {
        return;
    }
    const HWND owner = GetClipboardOwner();
    const std::wstring app = WindowAppKey(owner);
    if (!owner || StrStrI(app.c_str(), L"ScreenSketch") ||
        StrStrI(app.c_str(), L"ScreenClipping") ||
        StrStrI(app.c_str(), L"SnippingTool") ||
        StrStrI(app.c_str(), L"explorer")) {
        PetHears(PetReaction::Screenshot);
    }
}

// An app heard playing is listed for her, not chosen, while she's on (so the
// settings can offer it); looked at once per app (see PetMusicApps).
void Island::PetNoteMusicApp() {
    const MediaState& state = m_mediaState;
    if (!PetOn() || !state.present || !state.playing ||
        state.appId == m_petMusicNoted) {
        return;
    }
    m_petMusicNoted = state.appId;
    bool added = false;
    if (PetOn(kPetFaisca)) {
        added = NoteAppSwitchOf(kPetAppList, state.appId);
    }
    if (PetOn(kPetToothless)) {
        added = NoteAppSwitchOf(kToothlessPetAppList, state.appId) || added;
    }
    if (added) {
        RefreshLyricsAppsSetting();
    }
}

// The song changed: another one of the same app and source (not the first
// one seen, a pause, a seek, the cover alone, a video or another app), like
// the song notice's rule (see NoteSongChange), with that option off too. Only
// for the apps chosen under "Apps she dances to" (none chosen: never).
void Island::PetSongStep() {
    if (!PetListens()) {
        if (!m_petSongKey.empty()) {
            m_petSongKey.clear();
        }
        return;
    }
    const MediaState& state = m_mediaState;
    if (!state.present || state.title.empty() || state.video ||
        !(PetMusicAppOn(kPetFaisca, state.appId) ||
          PetMusicAppOn(kPetToothless, state.appId))) {
        return;
    }
    const std::wstring key =
        state.appId + L"|" + state.title + L"|" + state.artist;
    if (key == m_petSongKey) {
        return;
    }
    const bool another = !m_petSongKey.empty() && m_petSongApp == state.appId &&
                         m_petSongSource == state.sourceIndex;
    m_petSongKey = key;
    m_petSongApp = state.appId;
    m_petSongSource = state.sourceIndex;
    if (another && state.playing) {
        PetHears(PetReaction::Song);
    }
}

void Island::TellExplorerProgress() {
    if (!m_hwnd) {
        return;
    }
    if (RunOnMain(&Island::TellExplorerProgress)) {
        return;
    }
    // (Faísca uses it while she reacts to files or downloads.)
    const int wanted = AnyIslandLook([](Island& island) {
                           return g_settings.islandDownloadFill ||
                                  (island.PetListens() &&
                                   (PetsReactionOn(
                                        (int)PetReaction::FileCopy) ||
                                    PetsReactionOn(
                                        (int)PetReaction::Download)));
                       })
                           ? 1
                           : 0;
    // (Told only when the taskbar's part took it: not yet there, after
    // Explorer started again, it's told again on a later tick.)
    DWORD_PTR answer = 0;
    if (wanted != m_progressTold &&
        SendIpc(FindTaskbarWnd(), m_hwnd, kIpcProgressWanted, &wanted,
                sizeof(wanted), &answer) &&
        answer == TRUE) {
        m_progressTold = wanted;
    }
}

// Counted on a thread (a bin with many files takes a moment); asked again
// while one counts (or its count is still on its way), once more after it
// (see OnRecycleCounted, which waits only for the thread that told).
void Island::StartRecycleCount() {
    if (m_recycleThread) {
        m_recycleAgain = true;
        return;
    }
    m_recycleThread =
        CreateThread(nullptr, 0, RecycleCountProc, m_hwnd, 0, nullptr);
}

void Island::OnRecycleCounted(WPARAM items, LPARAM kilobytes) {
    if (m_recycleThread) {
        // (It ends right after telling.)
        JoinThread(m_recycleThread);
    }
    if (m_recycleAgain) {
        m_recycleAgain = false;
        StartRecycleCount();
    }
    // Not counted (Windows not ready yet, #7048): the last count stays, and
    // it's counted again a moment later.
    if ((INT_PTR)items < 0) {
        if (!m_recycleCountFailed) {
            m_recycleCountFailed = true;
            IslandLog(L"The Recycle Bin couldn't be counted: trying again");
        }
        SetTimer(m_hwnd, kRecycleTimerId, kRecycleRetryMs, nullptr);
        return;
    }
    m_recycleCountFailed = false;
    // (Just started or woken: watched and counted again a little later.)
    if (m_recycleWarmup < ARRAYSIZE(kRecycleWarmupMs)) {
        SetTimer(m_hwnd, kRecycleTimerId, kRecycleWarmupMs[m_recycleWarmup++],
                 nullptr);
        m_recycleRewatch = true;
    }
    g_recycleItems = (long long)items;
    g_recycleKilobytes = (long long)kilobytes;
    ForEachIsland([](Island& island) {
        island.m_recyclePanel.SetContents(g_recycleItems, g_recycleKilobytes);
        island.UpdateExtraItems();
    });
}

// The Recycle Bin's count, the world clocks and the next event: laid out
// again when they change (the clocks and the event looked at each minute,
// right after their options change, and the clocks when Windows' change,
// see WM_APP_WORLD_CLOCKS).
void Island::UpdateExtraItems() {
    bool changed = false;
    const std::wstring bin = g_settings.islandRecycleBin && g_recycleItems > 0
                                 ? std::to_wstring(g_recycleItems)
                                 : std::wstring();
    if (bin != m_recycleText.text) {
        m_recycleText.text = bin;
        changed = true;
    }
    if (RecycleBinShown() != m_recycleShown) {
        m_recycleShown = !m_recycleShown;
        changed = true;
    }
    SYSTEMTIME now;
    GetLocalTime(&now);
    // (Again each minute, when an option changes, and when a timer starts,
    // stops or passes a minute, or the alarms change.)
    // (A hash: unsigned, so it may wrap.)
    unsigned long long timers = 0;
    for (TimerMode mode : {TimerMode::Timer, TimerMode::Pomodoro}) {
        timers = timers * 2003 +
                 (TimerClockOf(mode).running
                      ? (unsigned long long)std::ceil(TimerLeft(mode) / 60) + 1
                      : 0);
    }
    for (const auto& alarm : Alarms()) {
        timers = timers * 31 + (unsigned long long)alarm.minute * 2 +
                 (alarm.on ? 1 : 0);
        timers = timers * 131 + (unsigned long long)alarm.days;
    }
    const unsigned long long minute =
        (unsigned long long)DayNumber(now.wYear, now.wMonth, now.wDay) * 24 *
            60 +
        now.wHour * 60 + now.wMinute;
    const long long key = (long long)(
        (minute * 128 + (g_settings.islandWorldClocks ? 1 : 0) +
         (g_settings.islandCountdown ? 2 : 0) +
         (g_settings.islandCountdownEvents ? 4 : 0) +
         (g_settings.islandCountdownAlarms ? 8 : 0) +
         (g_settings.islandCountdownTimer ? 16 : 0) +
         (g_settings.islandCountdownPomodoro ? 32 : 0) +
         (g_settings.islandTimer ? 64 : 0)) ^
        (timers * 1000003ull));
    if (key != m_extrasKey) {
        m_extrasKey = key;
        std::vector<WorldClock> clocks;
        if (g_settings.islandWorldClocks) {
            clocks = ReadWorldClocks();
        }
        if (clocks != m_worldClocks) {
            m_worldClocks = std::move(clocks);
            changed = true;
        }
        std::wstring title;
        std::wstring text;
        if (g_settings.islandCountdown) {
            // The soonest of what's chosen: an event (yours or an
            // agenda's), an alarm that's on, the timer's end, Pomodoro's
            // next part (the ones running; within 12 hours).
            int best = 12 * 60 + 1;
            int minutes = 0;
            int year = 0;
            int month = 0;
            int day = 0;
            std::wstring name;
            if (g_settings.islandCountdownEvents &&
                NextTimedEvent(&name, &minutes, &year, &month, &day) &&
                minutes < best) {
                best = minutes;
                title = name;
                m_countdownKind = kCountdownEvent;
                m_countdownDay[0] = year;
                m_countdownDay[1] = month;
                m_countdownDay[2] = day;
            }
            if (g_settings.islandCountdownAlarms) {
                for (const auto& alarm : Alarms()) {
                    // (Its minute now: it rang already; on its days.)
                    const int until = AlarmMinutesUntil(alarm, now);
                    if (alarm.on && until < best) {
                        best = until;
                        title = alarm.name.empty() ? Tr(L"Alarm", L"Alarme")
                                                   : alarm.name;
                        m_countdownKind = kCountdownAlarm;
                    }
                }
            }
            // (Not with the timer's own item on the pill: it shows them
            // already, to the second.)
            for (TimerMode mode : {TimerMode::Timer, TimerMode::Pomodoro}) {
                const bool chosen = !g_settings.islandTimer &&
                    (mode == TimerMode::Timer
                         ? g_settings.islandCountdownTimer
                         : g_settings.islandCountdownPomodoro);
                if (!chosen || !TimerClockOf(mode).running) {
                    continue;
                }
                const int until = (int)std::ceil(TimerLeft(mode) / 60);
                if (until <= best) {
                    best = until;
                    title = TimerModeName(mode, g_timer.onBreak);
                    m_countdownKind = mode == TimerMode::Timer
                                          ? kCountdownTimer
                                          : kCountdownPomodoro;
                }
            }
            if (best <= 12 * 60) {
                text = UntilText(best);
                m_countdownUntil = best;
            } else {
                title.clear();
            }
        }
        if (title != m_countdownTitle || text != m_countdownText) {
            m_countdownTitle = title;
            m_countdownText = text;
            changed = true;
        }
    }
    if (changed) {
        Relayout();
    }
}

// As wide as the wider line, up to kItemNameMaxWidth (`widest` measured
// for the value when given: figures changing every second keep their room).
float Island::StackedWidth(const std::wstring& label,
                           const std::wstring& value,
                           const std::wstring& widest) {
    if (m_stackedScale != m_usageScale) {
        m_stackedScale = m_usageScale;
        m_stackedWidths.clear();
    }
    const std::wstring& measured = widest.empty() ? value : widest;
    const std::wstring key = label + L"\n" + measured;
    for (const auto& [text, width] : m_stackedWidths) {
        if (text == key) {
            return width;
        }
    }
    float width = std::round(30 * m_usageScale);
    auto measure = [&](IDWriteTextFormat* format, const std::wstring& text) {
        winrt::com_ptr<IDWriteTextLayout> layout;
        if (format && !text.empty() &&
            SUCCEEDED(m_dwrite->CreateTextLayout(
                text.c_str(), (UINT32)text.size(), format, 2000, 100,
                layout.put()))) {
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            width = std::max(
                width, std::ceil(metrics.widthIncludingTrailingWhitespace +
                                 8 * m_usageScale));
        }
    };
    measure(m_usageLabelFormat.get(), label);
    measure(m_usageValueFormat.get(), measured);
    // (A long name, like an event's, is cut with "...".)
    width = std::min(width, std::round(kItemNameMaxWidth * m_usageScale));
    // (Texts change, like the next event's: the old ones go.)
    if (m_stackedWidths.size() >= 32) {
        m_stackedWidths.clear();
    }
    m_stackedWidths.push_back({key, width});
    return width;
}

void Island::StartUpdatesJob() {
    // (The main island looks, and tells the others.)
    if (!m_main) {
        RunOnMain(&Island::StartUpdatesJob);
        return;
    }
    if (!m_updatesStop) {
        return;
    }
    DropFinishedThreads(m_updatesThreads);
    // One look at a time.
    AcquireSRWLockExclusive(&g_updatesLock);
    const bool busy = g_updates.checking;
    g_updates.checking = true;
    ReleaseSRWLockExclusive(&g_updatesLock);
    if (busy) {
        return;
    }
    // The thread gets its own handle of the stop event, so it stays valid
    // even if the island gives up waiting for it.
    HANDLE stop = nullptr;
    HANDLE thread = nullptr;
    if (DuplicateHandle(GetCurrentProcess(), m_updatesStop,
                        GetCurrentProcess(), &stop, 0, FALSE,
                        DUPLICATE_SAME_ACCESS)) {
        auto* job = new UpdatesJob{m_hwnd, stop};
        thread = CreateThread(nullptr, 0, UpdatesThreadProc, job, 0, nullptr);
        if (thread) {
            m_updatesThreads.push_back(thread);
        } else {
            delete job;
            CloseHandle(stop);
        }
    }
    if (!thread) {
        AcquireSRWLockExclusive(&g_updatesLock);
        g_updates.checking = false;
        ReleaseSRWLockExclusive(&g_updatesLock);
    }
    m_updatesPanel.Refresh();
}

void Island::OnUpdates() {
    const UpdatesData updates = GetUpdates();
    int count = (int)updates.windows.size();
    count += (int)std::count_if(updates.apps.begin(), updates.apps.end(),
                                [](const AppUpdate& app) {
                                    return !app.ignored;
                                });
    m_updatesCount = count;
    m_updatesPanel.Refresh();
    Render();
}

bool Island::WeatherWanted() const {
    // (An app's own icons can't turn it on: see OnlineGroupAllowed.)
    return g_settings.islandWeather;
}

bool Island::AnyWeatherWanted() const {
    return AnyIslandLook(
        [](Island& island) { return island.WeatherWanted(); });
}

// The weather is measured while it's on the pill: now (if it's old), and
// every 30 minutes.
void Island::UpdateWeatherWatch() {
    if (!m_hwnd) {
        return;
    }
    const WeatherData weather = GetWeather();
    if (WeatherWanted()) {
        ShowWeather(weather);
    }
    // (Measured by the main island, which tells the others: while one of
    // them shows it, a monitor with a profile of its own too.)
    if (!m_main) {
        RunOnMain(&Island::UpdateWeatherWatch);
        return;
    }
    if (!AnyWeatherWanted()) {
        KillTimer(m_hwnd, kWeatherTimerId);
        KillTimer(m_hwnd, kWeatherRetryTimerId);
        return;
    }
    if (!weather.valid ||
        NowSeconds() - weather.fetchedAt > kWeatherRefreshSeconds) {
        StartWeather({});
    }
    SetTimer(m_hwnd, kWeatherTimerId, (UINT)(kWeatherRefreshSeconds * 1000),
             nullptr);
}

// The sky and the temperature now, on the pill.
void Island::ShowWeather(const WeatherData& weather) {
    const std::wstring shown =
        weather.valid ? WeatherSky(weather.code, weather.day) + L"\t" +
                            Degrees(weather.temperature)
                      : std::wstring();
    if (shown != m_weatherShown) {
        m_weatherBefore = m_weatherShown;
        m_weatherSwap = 1;
        m_weatherSwapVelocity = 0;
        StartAnimating();
    }
    m_weatherShown = shown;
}

// Asks for the weather (of a city typed, or of the one chosen), on its
// thread; nothing without a city.
void Island::StartWeather(const std::wstring& search) {
    // (The main island asks, and tells the others.)
    if (!m_main) {
        if (Island* main = MainIsland(); main && main != this) {
            IslandScope scope(main);
            main->StartWeather(search);
        }
        return;
    }
    if (m_weatherThread) {
        if (WaitForSingleObject(m_weatherThread, 0) != WAIT_OBJECT_0) {
            if (!search.empty()) {
                m_weatherPendingSearch = search;
            }
            return;
        }
        CloseHandle(m_weatherThread);
        m_weatherThread = nullptr;
    }
    // (A city typed: back to it, from "Use my location".)
    if (!search.empty()) {
        Wh_SetIntValue(L"weatherMyLocation", 0);
    }
    auto* request = new WeatherRequest{m_hwnd, search, LoadWeatherPlace(),
                                       search.empty() &&
                                           Wh_GetIntValue(L"weatherMyLocation",
                                                          0) != 0,
                                       g_weatherLocateClicks};
    if (search.empty() && request->place.name.empty() && !request->locate) {
        delete request;
        return;
    }
    g_weatherLocateAgain = false;
    g_weatherStop = false;
    m_weatherThread =
        CreateThread(nullptr, 0, WeatherThreadProc, request, 0, nullptr);
    if (!m_weatherThread) {
        delete request;
    }
}

void Island::OnWeather(int problem) {
    // The service didn't answer (no internet yet, at startup): asked again
    // in 15 s, then waiting longer each time (up to 5 minutes), and as soon
    // as the internet comes (see OnInternetBack). The same when the location
    // wasn't found yet (4): "Use my location" stays chosen.
    if ((problem == 2 || problem == 4) && m_main && AnyWeatherWanted()) {
        static constexpr UINT kRetrySeconds[] = {15, 30, 60, 120, 300};
        const UINT seconds =
            kRetrySeconds[std::min(m_weatherRetries,
                                   (int)ARRAYSIZE(kRetrySeconds) - 1)];
        m_weatherRetries++;
        SetTimer(m_hwnd, kWeatherRetryTimerId, seconds * 1000, nullptr);
    } else if (problem == 0) {
        m_weatherRetries = 0;
        KillTimer(m_hwnd, kWeatherRetryTimerId);
    } else if (problem == 3 && m_main && AnyWeatherWanted() &&
               !LoadWeatherPlace().name.empty()) {
        // My location not found (refused or off): the city typed, at once.
        SetTimer(m_hwnd, kWeatherRetryTimerId, 1000, nullptr);
    }
    ShowWeather(GetWeather());
    // A city typed meanwhile: looked for now (the panel keeps waiting for
    // it).
    if (!m_weatherPendingSearch.empty()) {
        const std::wstring search = std::move(m_weatherPendingSearch);
        m_weatherPendingSearch.clear();
        if (m_weatherThread) {
            // It's ending (it just told this).
            WaitForSingleObject(m_weatherThread, 2000);
        }
        StartWeather(search);
        Relayout();
        return;
    }
    // "Use my location" clicked meanwhile: asked now, not lost.
    if (g_weatherLocateAgain && m_main) {
        if (m_weatherThread) {
            WaitForSingleObject(m_weatherThread, 2000);
        }
        StartWeather({});
        Relayout();
        return;
    }
    // (Every island's panel: one searching on another monitor waits for
    // this answer too.)
    ForEachIsland([&](Island& island) {
        IslandScope scope(&island);
        island.m_weatherPanel.OnWeather(problem);
    });
    // Its emojis made now, not as it opens.
    if (problem == 0) {
        m_weatherPanel.WarmUp(PanelScale());
    }
    Relayout();
}

// Windhawk run as administrator: the island's process is elevated, and
// Windows keeps explorer's messages from its windows unless each is allowed
// (nothing changes for one that isn't elevated): the apps' badges and tray
// icons (WM_COPYDATA, still checked against its sender), a download's
// progress, the bar's strip moved, and the taskbar started again.
void AllowExplorerMessages(HWND hwnd) {
    static const UINT taskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
    for (UINT message :
         {(UINT)WM_COPYDATA, WM_APP_PROGRESS, WM_APP_APPBAR, taskbarCreated}) {
        if (message) {
            ChangeWindowMessageFilterEx(hwnd, message, MSGFLT_ALLOW, nullptr);
        }
    }
}

bool Island::Create() {
    m_bar = g_settings.islandBar;
    m_bannerReadStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    LoadUnread();
    if (m_main) {
        LoadSnoozed();
        AllowTrayPlaces();
    }
    for (int i = 0; i < kPillGroups; i++) {
        m_groupShown[i] = GroupWanted((PillGroup)i) ? 1 : 0;
    }
    m_placeApp =
        PerAppPlacesOn() ? WindowAppKey(GetForegroundWindow()) : std::wstring();
    m_placeX = m_bar ? 0.5 : CurrentPlace().x;
    m_placeY = m_bar ? 0 : CurrentPlace().y;
    m_minimized = MinimizableAt(CurrentPlace()) &&
                  Wh_GetIntValue(MinimizedKey().c_str(), 0) != 0;
    m_pinned = !m_minimized && Wh_GetIntValue(PinnedKey().c_str(), 0) != 0;
    // (Notches hiding together: as the bell's, made first.)
    if (m_notchBase && !g_settings.islandNotchEach) {
        m_minimized = m_notchBase->m_minimized;
    }
    m_expand = m_minimized ? 0 : 1;

    m_hwnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kIslandClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, g_module,
        nullptr);
    if (!m_hwnd) {
        IslandLog(L"CreateWindowEx failed: %u", GetLastError());
        return false;
    }
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, (LONG_PTR)this);
    AllowExplorerMessages(m_hwnd);
    if (g_clickThrough) {
        ApplyClickThrough();
    }
    m_drop.Register(m_hwnd, this);

    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                 m_d2d.put())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                   __uuidof(IDWriteFactory),
                                   (IUnknown**)m_dwrite.put())) ||
        !m_canvas.Create(m_d2d.get())) {
        IslandLog(L"Direct2D/DirectWrite failed");
        return false;
    }
    for (Panel* panel : Panels()) {
        if (!panel->Create(m_d2d.get(), m_dwrite.get())) {
            IslandLog(L"A panel couldn't be created");
            break;
        }
    }

    CoCreateInstance(kCLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL,
                     kIID_IMMDeviceEnumerator, m_devices.put_void());
    CoCreateInstance(kCLSID_NetworkListManager, nullptr, CLSCTX_ALL,
                     kIID_INetworkListManager, m_network.put_void());
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                     IID_PPV_ARGS(m_wic.put()));
    DWORD version;
    if (WlanOpenHandle(2, nullptr, &version, &m_wlan) != ERROR_SUCCESS) {
        m_wlan = nullptr;
    }

    m_weatherPanel.search = [this](const std::wstring& city) {
        StartWeather(city);
    };
    m_weatherPanel.locate = [this] {
        Wh_SetIntValue(L"weatherMyLocation", 1);
        // (Counted, so a fetch that ends later doesn't undo this click; and
        // asked again if one is still going, see OnWeather.)
        g_weatherLocateClicks++;
        g_weatherLocateMisses = 0;
        g_weatherLocateAgain = true;
        StartWeather({});
    };
    m_updatesPanel.check = [this] { StartUpdatesJob(); };
    m_updatesPanel.changed = [this] { OnUpdates(); };
    // (Another interval: the timer looks at once when the next look is due.)
    m_updatesPanel.everyChanged = [] {
        if (Island* main = MainIsland(); main && main->m_updatesWatched) {
            SetTimer(main->m_hwnd, kUpdatesTimerId, 1000, nullptr);
        }
    };
    m_updatesStop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    UpdateClock();
    UpdateStatus();
    m_darkMode = IsDarkMode();
    m_themeTurn = m_darkMode ? 1 : 0;
    g_transparencyEffects = TransparencyEffectsOn();
    Layout();
    StartStatusWatch();
    // (What they are now: notices only for what changes later.)
    CheckPowerNotices();
    CheckBluetoothOutputs();
    NoteQuiet(QuietForNotice());
    UpdateSharedWatches();
    UpdateWindowEvents();

    RegisterAppBar();
    UpdateAutoHide();
    UpdateClipboardWatch();
    UpdateShortcutKeys();
    UpdateMonitorWatches();
    NoteFocusedApp(FindTopAppWindow(m_monitorHandle));

    m_trayKeepOpen = Wh_GetIntValue(L"trayKeepOpen",
                                    g_settings.islandTrayOpen ? 1 : 0) != 0 &&
                     g_settings.islandTrayStyle == 0;
    // (An island showing a profile of its own has them from its look.)
    if (!HasOwnLook()) {
        g_bannerEnabled = Wh_GetIntValue(L"bannerEnabled",
                                         g_settings.islandBanner ? 1 : 0) != 0;
        g_bannerWhenMinimized =
            Wh_GetIntValue(L"bannerMinimized",
                           g_settings.islandBannerMinimized ? 1 : 0) != 0;
    }
    // The app in front (told to every island), and the Windows banner: when
    // it's uncloaked and cloaked, and as it moves (the main island's).
    if (m_main) {
        m_foregroundHook = SetWinEventHook(
            EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, nullptr,
            IslandForegroundProc, 0, 0, WINEVENT_OUTOFCONTEXT);
        m_bannerHook = SetWinEventHook(kEventObjectCloaked,
                                       kEventObjectUncloaked, nullptr,
                                       BannerWinEventProc, 0, 0,
                                       WINEVENT_OUTOFCONTEXT);
    }
    // A stack of banners may be showing already: its process's moves are
    // watched from the start, to know it as banners join it.
    if (HANDLE snapshot =
            m_main ? CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)
                   : INVALID_HANDLE_VALUE;
        snapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 entry{sizeof(entry)};
        for (BOOL more = Process32First(snapshot, &entry); more;
             more = Process32Next(snapshot, &entry)) {
            if (_wcsicmp(entry.szExeFile, L"ShellExperienceHost.exe") == 0 &&
                IsShellExperienceHost(entry.th32ProcessID)) {
                WatchWindowsBannerMoves(entry.th32ProcessID);
                break;
            }
        }
        CloseHandle(snapshot);
    }
    m_trayOpen = m_trayKeepOpen;
    m_trayAmount = m_trayBounce = m_trayArrow = m_trayOpen ? 1 : 0;
    g_showNotificationContent =
        Wh_GetIntValue(L"notificationContent", 1) != 0;

    Render(true);
    // Explorer sends the badges and the tray icons when it hears from it
    // (and again whenever it restarts, see "TaskbarCreated"), to the main
    // island (which tells the others).
    if (m_main) {
        SayHello();
    }
    // Shown right away, still off the screen and transparent: Windows' own
    // animation for showing a window draws it as a plain rectangle, so it
    // runs where it can't be seen (see m_away).
    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
    m_shownOnce = true;
    if (m_main) {
        g_islandWnd = m_hwnd;
    }
    UpdateApps();
    UpdateTrayIcons();
    if (!HasOwnLook()) {
        g_mediaButtonsInPill =
            Wh_GetIntValue(L"mediaButtons",
                           g_settings.islandMediaButtons ? 1 : 0) != 0;
        g_mediaTitleInPill = Wh_GetIntValue(L"mediaTitle", 0) != 0;
    }
    m_mediaButtonsAmount = m_mediaButtonsRoom = g_mediaButtonsInPill ? 1 : 0;
    m_mediaTitleRoom = g_mediaTitleInPill ? 1 : 0;
    m_mediaTextRoom = g_settings.islandMediaCoverOnly ? 0 : 1;
    if (m_main && (g_settings.islandMedia || g_mediaButtonsInPill ||
                   g_mediaTitleInPill)) {
        StartMediaWatch();
    }
    UpdateMediaShown();
    // A download going on while the islands started again (another style):
    // filling at once, from what explorer last told.
    UpdateFill();
    ScheduleTick();
    return true;
}

// The next tick, right after the clock's next second.
void Island::ScheduleTick() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    SetTimer(m_hwnd, kIslandTimerId, 1000 - now.wMilliseconds + 15, nullptr);
}

// (See UpdateShortcutKeys.)
void StopShortcutKeys();
extern std::atomic<int> g_shortcutKeys;

