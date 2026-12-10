#pragma once
// The media thread's own copies of its events (stop, changed, command, and
// the one it sets as it stops), so StopMediaWatch can give up waiting for it
// (a media app's call that hangs) and close the island's; the thread closes
// these when it ends.
struct MediaThreadEvents {
    HANDLE events[4];
};

// How long a media session that went away (or stopped being the one shown)
// is kept, with its handlers, before the media thread lets it go. Windows
// may still be telling it something on its own threads: letting go of it
// meanwhile crashed the island inside Windows.Media.MediaControl, while
// Chrome's videos made and dropped sessions.
constexpr double kMediaGoneSeconds = 10;

// After the island's play/pause, previous, next or a new position, the app
// is read again this long after (seconds): some apps tell Windows late, or
// not at all, and the island kept showing the old state meanwhile (#7627).
constexpr double kMediaRereadAfter[] = {0.3, 1, 3};
// A cover still missing a few seconds after the song changed (an app may
// give none) is read again only this often (seconds), not at every event of
// its app (#7627).
constexpr double kMediaCoverRetrySeconds = 3;

// Whether a session kept since `goneAt` can be let go `now`.
bool MediaSessionLetGo(double goneAt, double now) {
    return now - goneAt >= kMediaGoneSeconds;
}

DWORD WINAPI MediaThreadProc(LPVOID parameter) {
    using namespace winrt::Windows::Media::Control;
    const std::unique_ptr<MediaThreadEvents> own(
        (MediaThreadEvents*)parameter);
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    {
        GlobalSystemMediaTransportControlsSessionManager manager{nullptr};
        GlobalSystemMediaTransportControlsSessionManager::
            CurrentSessionChanged_revoker sessionRevoker;
        GlobalSystemMediaTransportControlsSessionManager::
            SessionsChanged_revoker sessionsRevoker;
        auto changed = [](auto&&...) { TellMediaChanged(); };
        try {
            manager =
                GlobalSystemMediaTransportControlsSessionManager::RequestAsync()
                    .get();
            sessionRevoker =
                manager.CurrentSessionChanged(winrt::auto_revoke, changed);
            sessionsRevoker =
                manager.SessionsChanged(winrt::auto_revoke, changed);
        } catch (winrt::hresult_error const& e) {
            IslandLog(L"Media controls: %08X", (unsigned)e.code());
            manager = nullptr;
        }
        if (manager) {
            GlobalSystemMediaTransportControlsSession session{nullptr};
            GlobalSystemMediaTransportControlsSession::
                MediaPropertiesChanged_revoker propertiesRevoker;
            GlobalSystemMediaTransportControlsSession::
                PlaybackInfoChanged_revoker playbackRevoker;
            GlobalSystemMediaTransportControlsSession::
                TimelinePropertiesChanged_revoker timelineRevoker;
            std::wstring lastTitle;
            double titleChangedAt = 0;
            // The last time the cover was read (see kMediaCoverRetrySeconds).
            double coverTriedAt = 0;
            UINT thumbnailSerial = 0;
            // Every session, watched for its title and its state (for the
            // list of apps to choose from). Its title is kept, and read again
            // only when that session says it changed (one call to its app).
            struct WatchedSession {
                GlobalSystemMediaTransportControlsSession session{nullptr};
                GlobalSystemMediaTransportControlsSession::
                    MediaPropertiesChanged_revoker properties;
                GlobalSystemMediaTransportControlsSession::
                    PlaybackInfoChanged_revoker playback;
                std::wstring title;
                std::shared_ptr<std::atomic<bool>> titleStale;
            };
            std::vector<WatchedSession> watched;
            // The ones gone, kept a while (see kMediaGoneSeconds); the old
            // current one with its timeline's handler too.
            struct GoneSession {
                double at = 0;
                WatchedSession watched;
                GlobalSystemMediaTransportControlsSession::
                    TimelinePropertiesChanged_revoker timeline;
            };
            std::vector<GoneSession> gone;
            // When to read the app again after a button (see
            // kMediaRereadAfter), the soonest first.
            std::vector<double> rereads;
            const HANDLE* events = own->events;
            SetEvent(events[1]);
            // What was read, given to the island; false if given up on
            // meanwhile (see StopMediaWatch: a newer thread may own it now).
            auto publish = [&](MediaState read) {
                if (WaitForSingleObject(events[0], 0) == WAIT_OBJECT_0) {
                    return false;
                }
                AcquireSRWLockExclusive(&g_mediaLock);
                g_media = std::move(read);
                ReleaseSRWLockExclusive(&g_mediaLock);
                if (HWND island = g_islandWnd) {
                    PostMessage(island, WM_APP_MEDIA, 0, 0);
                }
                return true;
            };

            for (;;) {
                // (Woken when the oldest one gone is due, too, and when the
                // app is read again after a button.)
                DWORD timeout = INFINITE;
                auto wakeAt = [&](double at) {
                    const double due = at - NowSeconds();
                    timeout = std::min(
                        timeout, due > 0 ? (DWORD)std::ceil(due * 1000) : 0);
                };
                if (!gone.empty()) {
                    wakeAt(gone.front().at + kMediaGoneSeconds);
                }
                if (!rereads.empty()) {
                    wakeAt(rereads.front());
                }
                const DWORD wait =
                    WaitForMultipleObjects(3, events, FALSE, timeout);
                if (wait == WAIT_OBJECT_0) {
                    break;
                }
                {
                    const double now = NowSeconds();
                    std::erase_if(gone, [&](const GoneSession& entry) {
                        return MediaSessionLetGo(entry.at, now);
                    });
                }
                // (A reading due after a button: read as if told.)
                bool rereadDue = false;
                while (!rereads.empty() && rereads.front() <= NowSeconds()) {
                    rereads.erase(rereads.begin());
                    rereadDue = true;
                }
                if (wait == WAIT_TIMEOUT && !rereadDue) {
                    continue;
                }
                try {
                    if (wait == WAIT_OBJECT_0 + 2) {
                        // The island's buttons.
                        AcquireSRWLockExclusive(&g_mediaLock);
                        auto commands = std::move(g_mediaCommands);
                        g_mediaCommands.clear();
                        ReleaseSRWLockExclusive(&g_mediaLock);
                        for (const auto& [command, position] : commands) {
                            if (!session) {
                                break;
                            }
                            switch (command) {
                                case MediaCommand::PlayPause:
                                    session.TryTogglePlayPauseAsync().get();
                                    break;
                                case MediaCommand::Previous:
                                    session.TrySkipPreviousAsync().get();
                                    break;
                                case MediaCommand::Next:
                                    session.TrySkipNextAsync().get();
                                    break;
                                case MediaCommand::Seek:
                                    session
                                        .TryChangePlaybackPositionAsync(
                                            (int64_t)(position * 10000000))
                                        .get();
                                    break;
                                case MediaCommand::Shuffle:
                                    session
                                        .TryChangeShuffleActiveAsync(
                                            position >= 0.5)
                                        .get();
                                    // (Read again: the app's word is the
                                    // one that counts, see MediaPanel.)
                                    TellMediaChanged();
                                    break;
                                case MediaCommand::Repeat: {
                                    const int mode = MediaRepeatFrom(
                                        (int)std::lround(position));
                                    session
                                        .TryChangeAutoRepeatModeAsync(
                                            (winrt::Windows::Media::
                                                 MediaPlaybackAutoRepeatMode)
                                                mode)
                                        .get();
                                    TellMediaChanged();
                                    break;
                                }
                            }
                        }
                        // Play, pause, a song skipped or a new position: read
                        // again shortly after (see kMediaRereadAfter).
                        bool pressed = false;
                        for (const auto& [command, position] : commands) {
                            pressed = pressed ||
                                      (command != MediaCommand::Shuffle &&
                                       command != MediaCommand::Repeat);
                        }
                        if (pressed && session) {
                            const double now = NowSeconds();
                            rereads.clear();
                            for (const double after : kMediaRereadAfter) {
                                rereads.push_back(now + after);
                            }
                        }
                        continue;
                    }

                    // Every app with media, and the one used: the one
                    // chosen while it's there, otherwise Windows' current.
                    std::vector<GlobalSystemMediaTransportControlsSession> all;
                    for (const auto& each : manager.GetSessions()) {
                        all.push_back(each);
                    }
                    if (all.size() != watched.size() ||
                        !std::equal(all.begin(), all.end(), watched.begin(),
                                    [](const auto& a, const WatchedSession& b) {
                                        return a == b.session;
                                    })) {
                        // The ones still there keep their title.
                        std::vector<WatchedSession> before =
                            std::move(watched);
                        watched.clear();
                        for (const auto& each : all) {
                            auto old = std::find_if(
                                before.begin(), before.end(),
                                [&](const WatchedSession& entry) {
                                    return entry.session == each;
                                });
                            if (old != before.end()) {
                                watched.push_back(std::move(*old));
                                continue;
                            }
                            WatchedSession entry;
                            entry.session = each;
                            entry.titleStale =
                                std::make_shared<std::atomic<bool>>(true);
                            entry.properties = each.MediaPropertiesChanged(
                                winrt::auto_revoke,
                                [stale = entry.titleStale](auto&&...) {
                                    *stale = true;
                                    TellMediaChanged();
                                });
                            entry.playback = each.PlaybackInfoChanged(
                                winrt::auto_revoke, changed);
                            watched.push_back(std::move(entry));
                        }
                        // (The ones taken over above are empty now.)
                        for (auto& entry : before) {
                            if (entry.session) {
                                gone.push_back({NowSeconds(),
                                                std::move(entry),
                                                {}});
                            }
                        }
                    }
                    std::vector<MediaSource> sources;
                    for (auto& entry : watched) {
                        const auto& each = entry.session;
                        MediaSource source;
                        source.appId = each.SourceAppUserModelId();
                        if (entry.titleStale->exchange(false)) {
                            try {
                                if (auto info =
                                        each.TryGetMediaPropertiesAsync()
                                            .get()) {
                                    entry.title = info.Title();
                                }
                            } catch (winrt::hresult_error const&) {
                            }
                        }
                        source.title = entry.title;
                        if (auto playback = each.GetPlaybackInfo()) {
                            source.playing =
                                playback.PlaybackStatus() ==
                                GlobalSystemMediaTransportControlsSessionPlaybackStatus::
                                    Playing;
                        }
                        sources.push_back(std::move(source));
                    }
                    AcquireSRWLockShared(&g_mediaLock);
                    const std::wstring chosenApp = g_mediaChosenApp;
                    const int chosenOccurrence = g_mediaChosenOccurrence;
                    ReleaseSRWLockShared(&g_mediaLock);
                    GlobalSystemMediaTransportControlsSession current{nullptr};
                    bool chosen = false;
                    if (!chosenApp.empty()) {
                        int occurrence = 0;
                        GlobalSystemMediaTransportControlsSession first{nullptr};
                        for (size_t i = 0; i < all.size(); i++) {
                            if (sources[i].appId != chosenApp) {
                                continue;
                            }
                            if (!first) {
                                first = all[i];
                            }
                            if (occurrence++ == chosenOccurrence) {
                                current = all[i];
                            }
                        }
                        if (!current) {
                            current = first;
                        }
                        chosen = current != nullptr;
                        // (VLC 3 chosen: none of these, see AddVlcMedia.)
                        if (!chosen && chosenApp != L"vlc.exe") {
                            // Gone: Windows' choice again.
                            AcquireSRWLockExclusive(&g_mediaLock);
                            if (g_mediaChosenApp == chosenApp) {
                                g_mediaChosenApp.clear();
                                g_mediaChosenOccurrence = 0;
                            }
                            ReleaseSRWLockExclusive(&g_mediaLock);
                        }
                    }
                    if (!current) {
                        current = manager.GetCurrentSession();
                    }
                    if (current != session) {
                        if (session) {
                            GoneSession old;
                            old.at = NowSeconds();
                            old.watched.session = std::move(session);
                            old.watched.properties =
                                std::move(propertiesRevoker);
                            old.watched.playback = std::move(playbackRevoker);
                            old.timeline = std::move(timelineRevoker);
                            gone.push_back(std::move(old));
                        }
                        session = current;
                        propertiesRevoker = {};
                        playbackRevoker = {};
                        timelineRevoker = {};
                        if (session) {
                            propertiesRevoker = session.MediaPropertiesChanged(
                                winrt::auto_revoke, changed);
                            playbackRevoker = session.PlaybackInfoChanged(
                                winrt::auto_revoke, changed);
                            timelineRevoker = session.TimelinePropertiesChanged(
                                winrt::auto_revoke, changed);
                        }
                    }
                    MediaState state;
                    state.sources = std::move(sources);
                    state.chosen = chosen;
                    for (size_t i = 0; i < all.size(); i++) {
                        if (all[i] == session) {
                            state.sourceIndex = (int)i;
                        }
                    }
                    if (session) {
                        state.present = true;
                        state.appId = session.SourceAppUserModelId();
                        // Any of these may be missing (a browser changing
                        // pages, or going full screen).
                        auto properties =
                            session.TryGetMediaPropertiesAsync().get();
                        if (properties) {
                            state.title = properties.Title();
                            state.artist = properties.Artist();
                            // (Browsers say "music" for anything: only a
                            // video said so counts.)
                            if (auto type = properties.PlaybackType()) {
                                using winrt::Windows::Media::MediaPlaybackType;
                                const MediaPlaybackType kind = type.Value();
                                state.video =
                                    kind == MediaPlaybackType::Video ||
                                    kind == MediaPlaybackType::Image;
                            }
                        }
                        if (auto playback = session.GetPlaybackInfo()) {
                            state.playing =
                                playback.PlaybackStatus() ==
                                GlobalSystemMediaTransportControlsSessionPlaybackStatus::
                                    Playing;
                            if (auto controls = playback.Controls()) {
                                state.canPrevious = controls.IsPreviousEnabled();
                                state.canNext = controls.IsNextEnabled();
                                state.canPlayPause =
                                    controls.IsPlayPauseToggleEnabled() ||
                                    controls.IsPauseEnabled() ||
                                    controls.IsPlayEnabled();
                                state.canSeek =
                                    controls.IsPlaybackPositionEnabled();
                                // (Both unknown for a browser's pages.)
                                auto shuffleOn = playback.IsShuffleActive();
                                auto repeatMode = playback.AutoRepeatMode();
                                ReadShuffleRepeat(
                                    state, controls.IsShuffleEnabled(),
                                    shuffleOn != nullptr,
                                    shuffleOn && shuffleOn.Value(),
                                    controls.IsRepeatEnabled(),
                                    repeatMode != nullptr,
                                    repeatMode ? (int)repeatMode.Value() : 0);
                            }
                        }
                        using seconds = std::chrono::duration<double>;
                        auto timeline = session.GetTimelineProperties();
                        if (timeline) {
                            state.duration =
                                std::chrono::duration_cast<seconds>(
                                    timeline.EndTime() - timeline.StartTime())
                                    .count();
                            state.position =
                                std::chrono::duration_cast<seconds>(
                                    timeline.Position() - timeline.StartTime())
                                    .count();
                        }
                        // Since the app last said where it was.
                        double since = 0;
                        if (state.playing && timeline) {
                            since =
                                std::chrono::duration_cast<seconds>(
                                    winrt::clock::now() -
                                    timeline.LastUpdatedTime())
                                    .count();
                            if (since > 0 && since < 3600) {
                                state.position += since;
                            }
                        }
                        state.updatedAt = NowSeconds();
                        // The cover, read again when the song changes. Some
                        // apps (like Spotify) give the new title first and
                        // the new cover a moment later: it's read again for
                        // a few seconds after a change, and while missing.
                        const std::wstring key =
                            state.appId + L"|" + state.title + L"|" +
                            state.artist;
                        if (key != lastTitle) {
                            lastTitle = key;
                            titleChangedAt = NowSeconds();
                            // (Why a song's lyrics are out of step, #6612.)
                            IslandLog(L"Media: new song at %.1f s of %.0f s, "
                                      L"app last told %.1f s ago, from %s",
                                      state.position, state.duration, since,
                                      state.appId.c_str());
                        }
                        AcquireSRWLockShared(&g_mediaLock);
                        state.thumbnail = g_media.thumbnail;
                        ReleaseSRWLockShared(&g_mediaLock);
                        state.thumbnailSerial = thumbnailSerial;
                        // (Still missing once the song is a few seconds old:
                        // only now and then, see kMediaCoverRetrySeconds.)
                        const double now = NowSeconds();
                        if (now - titleChangedAt < 6 ||
                            (state.thumbnail.empty() &&
                             now - coverTriedAt >= kMediaCoverRetrySeconds)) {
                            coverTriedAt = now;
                            // What's playing shown first, without waiting for
                            // the cover (#7627). Told again below once it's
                            // read.
                            // (Carried over only when there's one: an app
                            // that never sends a cover isn't kept waiting.)
                            state.coverCarried = !state.thumbnail.empty();
                            if (!publish(state)) {
                                break;
                            }
                            state.coverCarried = false;
                            std::vector<BYTE> cover;
                            try {
                                auto thumbnail = properties
                                                     ? properties.Thumbnail()
                                                     : nullptr;
                                auto stream =
                                    thumbnail ? thumbnail.OpenReadAsync().get()
                                              : nullptr;
                                if (stream) {
                                    const uint32_t size =
                                        (uint32_t)std::min<uint64_t>(
                                            stream.Size(), 8 << 20);
                                    winrt::Windows::Storage::Streams::
                                        DataReader reader(stream);
                                    reader.LoadAsync(size).get();
                                    cover.resize(size);
                                    reader.ReadBytes(cover);
                                }
                            } catch (winrt::hresult_error const&) {
                                // (None this time: what's playing is still
                                // told.)
                                cover = state.thumbnail;
                            }
                            if (cover == state.thumbnail) {
                                continue;
                            }
                            state.thumbnail = std::move(cover);
                            state.thumbnailSerial = ++thumbnailSerial;
                        }
                    }
                    if (!publish(std::move(state))) {
                        break;
                    }
                } catch (winrt::hresult_error const& e) {
                    IslandLog(L"Media: %08X", (unsigned)e.code());
                }
            }
            // Stopped: the island isn't kept waiting (see StopMediaWatch),
            // and the sessions are let go only kMediaGoneSeconds after they
            // went, like while it ran (the ones still watched went just
            // now). (Gone ones are oldest first.)
            SetEvent(events[3]);
            double letGoAt = 0;
            if (session || !watched.empty()) {
                letGoAt = NowSeconds() + kMediaGoneSeconds;
            } else if (!gone.empty()) {
                letGoAt = gone.back().at + kMediaGoneSeconds;
            }
            const double left = letGoAt - NowSeconds();
            if (left > 0) {
                Sleep((DWORD)std::ceil(left * 1000));
            }
        }
    }
    winrt::uninit_apartment();
    for (HANDLE event : own->events) {
        CloseHandle(event);
    }
    return 0;
}

void StartMediaWatch() {
    if (g_mediaThread) {
        return;
    }
    g_mediaStopEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    g_mediaChangedEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    g_mediaCommandEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    g_mediaStoppedEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!g_mediaStopEvent || !g_mediaChangedEvent || !g_mediaCommandEvent ||
        !g_mediaStoppedEvent) {
        return;
    }
    auto* own = new MediaThreadEvents{};
    int copied = 0;
    for (HANDLE event : {g_mediaStopEvent, g_mediaChangedEvent,
                         g_mediaCommandEvent, g_mediaStoppedEvent}) {
        if (!DuplicateHandle(GetCurrentProcess(), event, GetCurrentProcess(),
                             &own->events[copied], 0, FALSE,
                             DUPLICATE_SAME_ACCESS)) {
            break;
        }
        copied++;
    }
    if (copied == ARRAYSIZE(own->events)) {
        g_mediaThread =
            CreateThread(nullptr, 0, MediaThreadProc, own, 0, nullptr);
    }
    if (!g_mediaThread) {
        for (int i = 0; i < copied; i++) {
            CloseHandle(own->events[i]);
        }
        delete own;
    }
}

void StopMediaWatch() {
    if (g_mediaThread) {
        SetEvent(g_mediaStopEvent);
        // Until it stops (it ends a while later, letting its sessions go).
        // (A media app's call that hangs: the thread ends by itself later,
        // with its own events.)
        const HANDLE stopped[] = {g_mediaThread, g_mediaStoppedEvent};
        WaitForMultipleObjects(ARRAYSIZE(stopped), stopped, FALSE, 5000);
        CloseHandle(g_mediaThread);
        g_mediaThread = nullptr;
    }
    AcquireSRWLockExclusive(&g_mediaEventsLock);
    CloseHandles({&g_mediaStopEvent, &g_mediaChangedEvent,
                  &g_mediaCommandEvent, &g_mediaStoppedEvent});
    ReleaseSRWLockExclusive(&g_mediaEventsLock);
    AcquireSRWLockExclusive(&g_mediaLock);
    g_media = {};
    g_mediaCommands.clear();
    g_mediaChosenApp.clear();
    g_mediaChosenOccurrence = 0;
    ReleaseSRWLockExclusive(&g_mediaLock);
}

std::wstring AppDisplayName(const std::wstring& appId);

// How far a text too long for its place has scrolled `elapsed` seconds after
// it started: a pause, on to its end, a pause, back, like on macOS.
double MarqueeShift(double elapsed, double distance, float scale) {
    const double speed = 30 * scale;
    const double pause = 1.5;
    const double travel = distance / speed;
    const double cycle = (pause + travel) * 2;
    const double t = std::fmod(std::max(elapsed, 0.0), cycle);
    double shift;
    if (t < pause) {
        shift = 0;
    } else if (t < pause + travel) {
        shift = (t - pause) * speed;
    } else if (t < pause * 2 + travel) {
        shift = distance;
    } else {
        shift = distance - (t - pause * 2 - travel) * speed;
    }
    return std::clamp(shift, 0.0, distance);
}

// "3:07", or "1:02:45".
std::wstring FormatMediaTime(double seconds) {
    const int total = (int)std::max(0.0, seconds);
    WCHAR text[32];
    if (total >= 3600) {
        swprintf_s(text, L"%d:%02d:%02d", total / 3600, total / 60 % 60,
                   total % 60);
    } else {
        swprintf_s(text, L"%d:%02d", total / 60, total % 60);
    }
    return text;
}

// How far the media panel's timeline times show: Pixel's only while it's
// dragged or under the mouse (`hover`, 0 to 1), like Android's, or as far
// as they're shown always (`always`, 0 to 1: islandMediaTimesAlways, fading
// as it changes); the other styles' always.
float MediaTimesShown(int style, float hover, float always) {
    return style == kMediaStylePixel ? std::max(hover, always) : 1.0f;
}

// The time at the right of the media panel's timeline: the time left
// ("-2:22"), or the song's whole length ("3:26") with islandMediaTotalTime.
std::wstring MediaRightTime(double position, double duration) {
    return g_settings.islandMediaTotalTime
               ? FormatMediaTime(duration)
               : L"-" + FormatMediaTime(duration - position);
}

// Identifies writes from this panel; output notifications carry their state,
// so they need no microphone enumeration or endpoint activation on the UI.
constexpr GUID kMediaVolumeContext{
    0xd90aca71, 0x9f42, 0x4a21, {0xb3, 0x09, 0x57, 0x60, 0xe1, 0x9d, 0x65, 0x12}};

// A single lazy worker per panel. Only device/session IDs cross threads;
// every audio interface is created, used and released on the worker's MTA.
// Pending moves replace each other; the final position is never discarded.
class MediaVolumeWriter {
   public:
    static constexpr DWORD kBatchMilliseconds = 16;
    struct Write {
        std::wstring deviceId;
        std::vector<std::wstring> sessionIds;
        bool device = false;
        float level = 0;
        bool muted = false;
        bool setLevel = true;
        bool SameTarget(const Write& other) const {
            return device == other.device && deviceId == other.deviceId &&
                   sessionIds == other.sessionIds;
        }
    };

    static void KeepLatest(std::vector<Write>& pending, Write write) {
        auto old = std::find_if(pending.begin(), pending.end(),
            [&](const Write& item) { return item.SameTarget(write); });
        if (old != pending.end()) {
            if (!write.setLevel && old->setLevel) {
                write.level = old->level;
                write.setLevel = true;
            }
            *old = std::move(write);
        } else {
            pending.push_back(std::move(write));
        }
    }

    ~MediaVolumeWriter() { Stop(); }
    bool Busy() {
        AcquireSRWLockShared(&m_lock);
        const bool busy = m_writing || !m_pending.empty();
        ReleaseSRWLockShared(&m_lock);
        return busy;
    }
    bool Submit(Write write) {
        if (m_thread && WaitForSingleObject(m_thread, 0) == WAIT_OBJECT_0) {
            Stop();
            return false;
        }
        if (write.deviceId.empty() || (!write.device && write.sessionIds.empty())) {
            return false;
        }
        if (!m_thread) {
            m_wake = CreateEvent(nullptr, FALSE, FALSE, nullptr);
            m_stop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
            if (m_wake && m_stop) {
                m_thread = CreateThread(nullptr, 0, ThreadProc, this, 0, nullptr);
            }
            if (!m_thread) {
                Stop();
                IslandLog(L"Media volume worker could not start");
                return false;
            }
        }
        AcquireSRWLockExclusive(&m_lock);
        KeepLatest(m_pending, std::move(write));
        ReleaseSRWLockExclusive(&m_lock);
        SetEvent(m_wake);
        return true;
    }
    void Stop() {
        if (m_thread) {
            SetEvent(m_stop);
            SetEvent(m_wake);
            // No callback into the UI and no lock held across this join.
            // The worker flushes its pending final values before returning.
            JoinThread(m_thread);
        }
        if (m_wake) {
            CloseHandle(m_wake);
            m_wake = nullptr;
        }
        if (m_stop) {
            CloseHandle(m_stop);
            m_stop = nullptr;
        }
    }

   private:
    static DWORD WINAPI ThreadProc(void* param) {
        auto* self = static_cast<MediaVolumeWriter*>(param);
        const HRESULT initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (SUCCEEDED(initialized)) {
            self->Run();
            // Run's local interfaces have already been released.
            CoUninitialize();
        } else {
            IslandLog(L"Media volume COM initialization failed: %08X",
                      (unsigned)initialized);
        }
        AcquireSRWLockExclusive(&self->m_lock);
        self->m_pending.clear();
        self->m_writing = false;
        ReleaseSRWLockExclusive(&self->m_lock);
        return 0;
    }
    void Run() {
        winrt::com_ptr<IMMDeviceEnumerator> devices;
        CoCreateInstance(kCLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL,
                         kIID_IMMDeviceEnumerator, devices.put_void());
        winrt::com_ptr<IMMDevice> endpoint;
        winrt::com_ptr<IAudioEndpointVolume> master;
        std::vector<winrt::com_ptr<ISimpleAudioVolume>> volumes;
        Write cached;
        for (;;) {
            WaitForSingleObject(m_wake, INFINITE);
            // At most one batch per 16 ms. This wait is on the worker only;
            // with no writes queued it sleeps indefinitely, without polling.
            const bool stopping = WaitForSingleObject(m_stop, kBatchMilliseconds) == WAIT_OBJECT_0;
            std::vector<Write> writes;
            AcquireSRWLockExclusive(&m_lock);
            writes.swap(m_pending);
            m_writing = !writes.empty();
            ReleaseSRWLockExclusive(&m_lock);
            for (const auto& write : writes) {
                if (!write.SameTarget(cached) || !endpoint) {
                    endpoint = nullptr;
                    master = nullptr;
                    volumes.clear();
                    cached = write;
                    if (devices && SUCCEEDED(devices->GetDevice(
                            write.deviceId.c_str(), endpoint.put()))) {
                        if (write.device) {
                            endpoint->Activate(kIID_IAudioEndpointVolume,
                                CLSCTX_ALL, nullptr, master.put_void());
                        } else {
                            winrt::com_ptr<IAudioSessionManager2> manager;
                            winrt::com_ptr<IAudioSessionEnumerator> sessions;
                            int count = 0;
                            if (SUCCEEDED(endpoint->Activate(
                                    kIID_IAudioSessionManager2, CLSCTX_ALL,
                                    nullptr, manager.put_void())) &&
                                SUCCEEDED(manager->GetSessionEnumerator(sessions.put())) &&
                                SUCCEEDED(sessions->GetCount(&count))) {
                                for (int n = 0; n < count; n++) {
                                    winrt::com_ptr<IAudioSessionControl> control;
                                    if (FAILED(sessions->GetSession(n, control.put()))) {
                                        continue;
                                    }
                                    auto control2 = control.try_as<IAudioSessionControl2>();
                                    LPWSTR id = nullptr;
                                    if (control2 && SUCCEEDED(
                                            control2->GetSessionInstanceIdentifier(&id))) {
                                        const bool matches = std::find(
                                            write.sessionIds.begin(),
                                            write.sessionIds.end(), id) !=
                                                write.sessionIds.end();
                                        CoTaskMemFree(id);
                                        if (matches) {
                                            if (auto volume = control.try_as<ISimpleAudioVolume>()) {
                                                volumes.push_back(std::move(volume));
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (write.device && master) {
                    if (write.setLevel) {
                        master->SetMasterVolumeLevelScalar(write.level, &kMediaVolumeContext);
                    }
                    BOOL muted = FALSE;
                    if (SUCCEEDED(master->GetMute(&muted)) && !!muted != write.muted) {
                        master->SetMute(write.muted, &kMediaVolumeContext);
                    }
                }
                for (const auto& volume : volumes) {
                    if (write.setLevel) {
                        volume->SetMasterVolume(write.level, &kMediaVolumeContext);
                    }
                    BOOL muted = FALSE;
                    if (SUCCEEDED(volume->GetMute(&muted)) && !!muted != write.muted) {
                        volume->SetMute(write.muted, &kMediaVolumeContext);
                    }
                }
            }
            AcquireSRWLockExclusive(&m_lock);
            m_writing = false;
            ReleaseSRWLockExclusive(&m_lock);
            if (stopping) {
                return;
            }
        }
    }
    SRWLOCK m_lock = SRWLOCK_INIT;
    HANDLE m_thread = nullptr, m_wake = nullptr, m_stop = nullptr;
    bool m_writing = false;
    std::vector<Write> m_pending;
};

////////////////////////////////////////////////////////////////////////////////
// The media panel's looks and sizes (islandMediaStyle, islandMediaPanelSize,
// islandMediaButtonsSize), worked out apart from any window.

// The media panel's scale: the panels' (the screen's, times their chosen
// size) times its own size, in % (islandMediaPanelSize), but never past what
// the screen's work area (`workHeight`, 0 if unknown) leaves it: a panel
// can't be shorter than 240 at its scale (see Panel::MaxHeight), so its
// scale stops where that is a fifth short of the whole height. It's never
// below the panels' own.
constexpr float kMediaPanelRoom = 300;
float MediaPanelScale(float panelScale, int percent, float workHeight) {
    const float wanted = panelScale *
                         std::clamp(percent, kMediaBigMin, kMediaBigMax) /
                         100.0f;
    if (workHeight <= 0) {
        return wanted;
    }
    return std::max(panelScale,
                    std::min(wanted, workHeight / kMediaPanelRoom));
}

// How many times bigger than usual the pill's media buttons can draw: the
// pill's height, less `margin`, over a button's glyph (never below 1).
float MediaButtonsFit(float height, float glyph, float margin) {
    return glyph > 0 ? std::max(1.0f, (height - margin) / glyph) : 1.0f;
}

// The room the cover and title take on the pill: the cover, and, times
// `textRoom` (1 with the title, 0 with only the cover), the title's text.
float MediaTitleSlotWidth(float scale, float textWidth, float textRoom) {
    return std::round(18 * scale) + std::round(8 * scale) * textRoom +
           textWidth * textRoom + std::round(4 * scale) * textRoom;
}

// Android's wavy progress line (SystemUI's SquigglyProgress, Android 13 to
// 15), at scale 1 (Android's dp): its wavelength, height, speed (px a
// second) and the stroke it's drawn with.
constexpr float kSquiggleWavelength = 20;
constexpr float kSquiggleAmplitude = 1.5f;
constexpr float kSquiggleSpeed = 8;
constexpr float kSquiggleStroke = 2;

// The wavy line's path as Android builds it, relative to the bar's left end
// and middle: from half a wavelength before the start (moved left by
// `phase` px) to past the bar's `width`, one cubic curve each half
// wavelength, `height` high (0 paused: straight). Its height fades out over
// 1.5 wavelengths around a point near the played part's end (ahead of it in
// the song's first part), so the line after the handle is straight.
// `points` gets the start, then three points (two controls and the end) for
// each curve; the controls keep the curves flat where they meet.
void SquigglePoints(float width,
                    float progress,
                    float phase,
                    float height,
                    float wavelength,
                    std::vector<D2D1_POINT_2F>& points) {
    points.clear();
    if (width <= 0 || wavelength <= 0) {
        return;
    }
    progress = std::clamp(progress, 0.0f, 1.0f);
    const float waveEnd = progress > 0.6f
                              ? width * progress
                              : width * (0.2f + 0.4f * progress / 0.6f);
    const float fade = 1.5f * wavelength;
    const auto amplitude = [&](float x, float sign) {
        return sign * height *
               std::clamp((waveEnd + fade / 2 - x) / fade, 0.0f, 1.0f);
    };
    const float half = wavelength / 2;
    float x = -std::fmod(std::max(phase, 0.0f), wavelength) - half;
    float sign = 1;
    float y = amplitude(x, sign);
    points.push_back({x, y});
    for (int i = 0; x < width && i < 1024; i++) {
        sign = -sign;
        const float nextX = x + half;
        const float nextY = amplitude(nextX, sign);
        points.push_back({x + half / 2, y});
        points.push_back({x + half / 2, nextY});
        points.push_back({nextX, nextY});
        x = nextX;
        y = nextY;
    }
}

// A color with the hue of `seed` (the cover's average color, or the
// highlight) and the `lightness` asked (HSL, 0 to 1), its saturation the
// seed's doubled, up to `saturation`: the way Android's player takes its
// tones from the art (Material You's palettes), without all their maths.
// A grey seed gives greys.
D2D1_COLOR_F MediaTone(const D2D1_COLOR_F& seed,
                       float saturation,
                       float lightness) {
    const float r = std::clamp(seed.r, 0.0f, 1.0f);
    const float g = std::clamp(seed.g, 0.0f, 1.0f);
    const float b = std::clamp(seed.b, 0.0f, 1.0f);
    const float top = std::max({r, g, b});
    const float chroma = top - std::min({r, g, b});
    const float light = top - chroma / 2;
    // (In sixths of a turn.)
    float hue = 0;
    float seedSaturation = 0;
    if (chroma > 0.0001f) {
        hue = top == r   ? std::fmod((g - b) / chroma + 6, 6.0f)
              : top == g ? (b - r) / chroma + 2
                         : (r - g) / chroma + 4;
        seedSaturation =
            chroma / std::max(0.0001f, 1 - std::fabs(2 * light - 1));
    }
    const float s = std::min(std::min(seedSaturation, 1.0f) * 2, saturation);
    const float l = std::clamp(lightness, 0.0f, 1.0f);
    const float c = (1 - std::fabs(2 * l - 1)) * s;
    const float x = c * (1 - std::fabs(std::fmod(hue, 2.0f) - 1));
    const float parts[6][3] = {{c, x, 0}, {x, c, 0}, {0, c, x},
                               {0, x, c}, {x, 0, c}, {c, 0, x}};
    const float* p = parts[std::clamp((int)hue, 0, 5)];
    const float m = l - c / 2;
    return {p[0] + m, p[1] + m, p[2] + m, 1};
}

// Pixel's colors from the art (Android's MediaColorSchemes): the shade over
// the cover (accent 2 and accent 1 at tone 700), the card with no cover
// (accent 2, 800), the play button (accent 1, 100) and its glyph (neutral
// 900), the texts, the line and its handle (neutral 50; 200 for the
// artist and the times). Always light texts on a dark card, like Android's
// in both themes.
struct MediaArtColors {
    D2D1_COLOR_F shadeMiddle{}, shadeEdge{}, surface{};
    D2D1_COLOR_F button{}, buttonInk{}, text{}, textDim{};
};

MediaArtColors MediaArtColorsFrom(const D2D1_COLOR_F& seed) {
    MediaArtColors colors;
    colors.shadeMiddle = MediaTone(seed, 0.25f, 0.3f);
    colors.shadeEdge = MediaTone(seed, 0.55f, 0.3f);
    colors.surface = MediaTone(seed, 0.25f, 0.2f);
    colors.button = MediaTone(seed, 0.65f, 0.86f);
    colors.buttonInk = MediaTone(seed, 0.1f, 0.1f);
    colors.text = MediaTone(seed, 0.1f, 0.96f);
    colors.textDim = MediaTone(seed, 0.12f, 0.8f);
    return colors;
}

// A player's text (the title, the artist) too long for its room in the
// media panel scrolls to its end and back (MarqueeShift, like the pill's
// title) while the song plays, and under the mouse, with animations on;
// otherwise it's cut with "...".
bool PlayerTextScrolls(float textWidth,
                       float room,
                       bool playing,
                       bool hovered,
                       bool animated) {
    return animated && textWidth > room && (playing || hovered);
}

// The cover's corners for a style (Pixel's cover is its whole card).
float MediaCoverRadius(int style, float s) {
    switch (style) {
        case kMediaStylePixel:
            return std::round(28 * s);
        case kMediaStyleOneUi:
            return std::round(14 * s);
        case kMediaStyleWindows:
            return std::round(4 * s);
        case kMediaStyleCompact:
            return std::round(20 * s);
        default:
            return std::round(10 * s);
    }
}

// Where the media panel ends under its player: the volume part (from
// `volumeTop` to `volumeEnd`: the playing app's slider down to the mixer's
// list) and the two pill switches (a gap and two rows) can each be left out
// (islandMediaPanelVolume, islandMediaPanelPillSwitches); `volumeShow` and
// `switchesShow` go from 1 (all of it) to 0 (gone) as they ease. Under the
// last part is the panel's margin; with none, the player's own gap under it
// is most of it.
struct MediaPanelTail {
    // Where the volume part's shown stretch ends, where the switches' first
    // row starts, where their shown stretch ends, and the panel's end.
    float volumeBottom = 0, switchesTop = 0, switchesBottom = 0, bottom = 0;
};

MediaPanelTail MediaPanelTailLayout(float volumeTop,
                                    float volumeEnd,
                                    float volumeShow,
                                    float switchesShow,
                                    float s) {
    MediaPanelTail tail;
    const float row = std::round(30 * s);
    // (Under the volume part the switches keep a gap; under the player
    // alone, its own is enough.)
    const float gap = std::round(std::round(10 * s) * volumeShow);
    tail.volumeBottom =
        volumeTop + std::round((volumeEnd - volumeTop) * volumeShow);
    tail.switchesTop = tail.volumeBottom + gap;
    tail.switchesBottom =
        tail.volumeBottom + std::round((gap + row * 2) * switchesShow);
    const float most = std::max(volumeShow, switchesShow);
    tail.bottom = tail.switchesBottom + std::round(16 * s) -
                  std::round(12 * s) * (1 - most);
    return tail;
}

// Where the player's parts go in the media panel for a style: in the panel's
// coordinates, from `top` down, `width` wide, at scale `s` (with or without a
// timeline). The usual style is today's layout, number for number.
struct MediaPlayerRects {
    // One UI's card behind everything, and the compact style's strip over
    // the cover's bottom (empty in the others).
    D2D1_RECT_F card{}, strip{};
    D2D1_RECT_F cover{}, title{}, artist{}, app{};
    // The timeline and the times (elapsed, remaining) under it.
    D2D1_RECT_F timeline{}, times{};
    D2D1_RECT_F previous{}, playPause{}, next{};
    // Shuffle and repeat (laid out always; the panel shows them only when
    // the app has them, so nothing else moves).
    D2D1_RECT_F shuffle{}, repeat{};
    float coverRadius = 0;
    // Where the player ends.
    float bottom = 0;
};

MediaPlayerRects MediaPlayerLayout(int style,
                                   float s,
                                   float width,
                                   float top,
                                   bool timeline) {
    MediaPlayerRects r;
    const float pad = std::round(16 * s);
    const float inner = std::max(1.0f, width - pad * 2);
    float y = top;
    // The three buttons in a row, in the middle, shrunk together if they
    // don't fit; returns the row's height.
    auto buttons = [&](float rowTop, float side, float sideHeight, float play,
                       float playHeight, float gap) {
        const float total = side * 2 + play + gap * 2;
        const float k = total > inner ? inner / total : 1.0f;
        side *= k;
        sideHeight *= k;
        play *= k;
        playHeight *= k;
        gap *= k;
        const float band = std::max(sideHeight, playHeight);
        const float middle = width / 2;
        r.playPause = {middle - play / 2, rowTop + (band - playHeight) / 2,
                       middle + play / 2, rowTop + (band + playHeight) / 2};
        r.previous = {r.playPause.left - gap - side,
                      rowTop + (band - sideHeight) / 2, r.playPause.left - gap,
                      rowTop + (band + sideHeight) / 2};
        r.next = {r.playPause.right + gap, rowTop + (band - sideHeight) / 2,
                  r.playPause.right + gap + side,
                  rowTop + (band + sideHeight) / 2};
        return band;
    };
    // Shuffle and repeat: round buttons of `size` on a row's `middle`, shuffle
    // from `left` and repeat ending at `right`, kept clear of the buttons
    // between `from` and `to`.
    auto extras = [&](float middle, float size, float left, float right,
                      float from, float to) {
        const float room = std::round(2 * s);
        size = std::max(0.0f, std::min({size, from - left - room,
                                        right - to - room}));
        r.shuffle = {left, middle - size / 2, left + size, middle + size / 2};
        r.repeat = {right - size, middle - size / 2, right,
                    middle + size / 2};
    };
    // The title, the artist and the app, one under the other.
    auto lines = [&](float left, float lineTop, float titleHeight, float line,
                     float appHeight) {
        r.title = {left, lineTop, width - pad, lineTop + titleHeight};
        r.artist = {left, r.title.bottom, width - pad, r.title.bottom + line};
        r.app = {left, r.artist.bottom, width - pad,
                 r.artist.bottom + appHeight};
    };
    switch (style) {
        case kMediaStylePixel: {
            // Android's media player (13 to 15, 184 dp high): the cover
            // fills a card with very round corners (a shade over it), the
            // app's icon at the top left, the song at the bottom left with
            // a big play button on its right, and previous, the wavy line
            // and next along the bottom.
            const float side = pad - std::round(6 * s);
            const float edge = std::round(16 * s);
            const float button = std::round(48 * s);
            const float gap = std::round(4 * s);
            r.card = {side, y, width - side, y + std::round(184 * s)};
            r.cover = r.card;
            const float icon = std::round(24 * s);
            r.app = {side + edge, y + edge, side + edge + icon,
                     y + edge + icon};
            const float row = r.card.bottom - std::round(8 * s) - button;
            r.previous = {side + gap, row, side + gap + button, row + button};
            r.next = {r.card.right - gap - button, row, r.card.right - gap,
                      row + button};
            r.playPause = {r.card.right - edge - button, row - edge - button,
                           r.card.right - edge, row - edge};
            const float textRight =
                std::max(side + edge + 1, r.playPause.left - edge);
            r.artist = {side + edge, row - edge - std::round(20 * s),
                        textRight, row - edge};
            r.title = {side + edge, r.artist.top - std::round(24 * s),
                       textRight, r.artist.top};
            if (timeline) {
                // (The times show under the line's ends while it's dragged
                // or under the mouse, or always: below the handle's end, 8
                // dp down, so the one under it stays readable.)
                r.timeline = {r.previous.right + gap, row, r.next.left - gap,
                              row + button};
                const float middle = row + button / 2;
                r.times = {r.timeline.left, middle + std::round(10 * s),
                           r.timeline.right, middle + std::round(24 * s)};
            }
            // Shuffle and repeat: small chips at the card's top right, level
            // with the app's icon (the bottom row has no room).
            const float chip = std::round(36 * s);
            const float chipTop = r.app.top + (icon - chip) / 2;
            r.repeat = {r.card.right - edge - chip, chipTop,
                        r.card.right - edge, chipTop + chip};
            r.shuffle = {r.repeat.left - gap - chip, chipTop,
                         r.repeat.left - gap, chipTop + chip};
            y = r.card.bottom + std::round(12 * s);
            break;
        }
        case kMediaStyleOneUi: {
            // Samsung's player (One UI 7's quick panel): a card with very
            // round corners in the cover's color, a small rounded cover on
            // the left with the song beside it, a thin line with the
            // times, and plain previous / play / next spread below.
            const float side = pad - std::round(6 * s);
            const float edge = std::round(20 * s);
            r.card = {side, y, width - side, y};
            float cy = y + edge;
            const float cover = std::round(56 * s);
            r.cover = {side + edge, cy, side + edge + cover, cy + cover};
            const float textLeft = r.cover.right + std::round(14 * s);
            const float textRight =
                std::max(textLeft + 1, width - side - edge);
            r.title = {textLeft, cy + std::round(6 * s), textRight,
                       cy + std::round(30 * s)};
            r.artist = {textLeft, r.title.bottom, textRight,
                        r.title.bottom + std::round(20 * s)};
            cy += cover + std::round(18 * s);
            if (timeline) {
                r.timeline = {side + edge, cy, width - side - edge,
                              cy + std::round(4 * s)};
                r.times = {side + edge, r.timeline.bottom + std::round(6 * s),
                           width - side - edge,
                           r.timeline.bottom + std::round(22 * s)};
                cy = r.times.bottom + std::round(6 * s);
            }
            const float row =
                buttons(cy, std::round(48 * s), std::round(48 * s),
                        std::round(56 * s), std::round(56 * s),
                        std::round(36 * s));
            extras(cy + row / 2, std::round(40 * s), side + edge,
                   width - side - edge, r.previous.left, r.next.right);
            cy += row + std::round(14 * s);
            r.card.bottom = cy;
            y = cy + std::round(12 * s);
            break;
        }
        case kMediaStyleWindows: {
            // Windows 11's media controls (Quick Settings): a card like
            // its flyouts', the app at the top, the song on the left with
            // the cover on the right, small plain buttons under the song;
            // the line (a Windows slider) and the times at the bottom.
            const float side = pad - std::round(6 * s);
            const float edge = std::round(14 * s);
            r.card = {side, y, width - side, y};
            const float cy = y + edge;
            const float cover = std::round(88 * s);
            r.cover = {width - side - edge - cover, cy, width - side - edge,
                       cy + cover};
            const float left = side + edge;
            const float textRight =
                std::max(left + 1, r.cover.left - std::round(12 * s));
            r.app = {left, cy, textRight, cy + std::round(18 * s)};
            r.title = {left, r.app.bottom + std::round(6 * s), textRight,
                       r.app.bottom + std::round(28 * s)};
            r.artist = {left, r.title.bottom, textRight,
                        r.title.bottom + std::round(20 * s)};
            const float button = std::round(40 * s);
            const float buttonHeight = std::round(34 * s);
            const float gap = std::round(4 * s);
            const float buttonTop = r.artist.bottom + std::round(4 * s);
            const float buttonLeft = left - std::round(8 * s);
            r.previous = {buttonLeft, buttonTop, buttonLeft + button,
                          buttonTop + buttonHeight};
            r.playPause = {r.previous.right + gap, buttonTop,
                           r.previous.right + gap + button,
                           buttonTop + buttonHeight};
            r.next = {r.playPause.right + gap, buttonTop,
                      r.playPause.right + gap + button,
                      buttonTop + buttonHeight};
            // Shuffle and repeat go on after next, a little apart (the
            // three before them stay where they are).
            r.shuffle = {r.next.right + std::round(12 * s), buttonTop,
                         r.next.right + std::round(12 * s) + button,
                         buttonTop + buttonHeight};
            r.repeat = {r.shuffle.right + gap, buttonTop,
                        r.shuffle.right + gap + button,
                        buttonTop + buttonHeight};
            float bottom =
                std::max(r.cover.bottom, r.next.bottom) + std::round(12 * s);
            if (timeline) {
                r.timeline = {left, bottom + std::round(8 * s),
                              width - side - edge,
                              bottom + std::round(12 * s)};
                r.times = {left, r.timeline.bottom + std::round(8 * s),
                           width - side - edge,
                           r.timeline.bottom + std::round(24 * s)};
                bottom = r.times.bottom + std::round(4 * s);
            }
            r.card.bottom = bottom + edge - std::round(4 * s);
            y = r.card.bottom + std::round(12 * s);
            break;
        }
        case kMediaStyleCompact: {
            // Only the big cover: the buttons in a semi-transparent strip
            // over its bottom, the line along the strip's foot, the title
            // and the artist along its top (shown under the mouse).
            const float side = std::min(inner, std::round(256 * s));
            const float left = std::round((width - side) / 2);
            r.cover = {left, y, left + side, y + side};
            const float strip = std::min(std::round(64 * s), side / 2);
            r.strip = {r.cover.left, r.cover.bottom - strip, r.cover.right,
                       r.cover.bottom};
            const float edge = std::round(14 * s);
            r.title = {r.cover.left + edge, r.cover.top + std::round(10 * s),
                       r.cover.right - edge,
                       r.cover.top + std::round(32 * s)};
            r.artist = {r.title.left, r.title.bottom, r.title.right,
                        r.title.bottom + std::round(20 * s)};
            if (timeline) {
                r.timeline = {r.cover.left + edge,
                              r.cover.bottom - std::round(12 * s),
                              r.cover.right - edge,
                              r.cover.bottom - std::round(8 * s)};
            }
            const float band = std::round(44 * s);
            const float rowTop =
                r.strip.top + (strip - std::round(12 * s) - band) / 2;
            const float row =
                buttons(rowTop, std::round(40 * s), std::round(40 * s),
                        std::round(44 * s), std::round(44 * s),
                        std::round(20 * s));
            extras(rowTop + row / 2, std::round(36 * s),
                   r.strip.left + std::round(6 * s),
                   r.strip.right - std::round(6 * s), r.previous.left,
                   r.next.right);
            y = r.cover.bottom + std::round(12 * s);
            break;
        }
        default: {
            const float cover = std::round(96 * s);
            r.cover = {pad, y, pad + cover, y + cover};
            lines(r.cover.right + std::round(14 * s),
                  r.cover.top + std::round(14 * s), std::round(20 * s),
                  std::round(20 * s), std::round(20 * s));
            y += cover + std::round(18 * s);
            if (timeline) {
                r.timeline = {pad, y, width - pad, y + std::round(6 * s)};
                r.times = {pad, r.timeline.bottom + std::round(4 * s),
                           width - pad, r.timeline.bottom + std::round(20 * s)};
                y += std::round(28 * s);
            }
            const float row = buttons(y, std::round(44 * s), std::round(44 * s),
                                      std::round(52 * s), std::round(52 * s),
                                      std::round(18 * s));
            extras(y + row / 2, std::round(40 * s), pad, width - pad,
                   r.previous.left, r.next.right);
            y += row + std::round(12 * s);
            break;
        }
    }
    r.coverRadius = MediaCoverRadius(style, s);
    r.bottom = y;
    return r;
}

////////////////////////////////////////////////////////////////////////////////
// The media controls, under the island: the cover, the song, a timeline to
// jump in it, previous / play / next, the volume (the wheel too), and the
// volume mixer for all the apps on the default output.

