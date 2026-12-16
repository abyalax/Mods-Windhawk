#pragma once
// Claude Code's limits as its status line got them last ("rate_limits";
// only with a Pro or Max plan). False without the file, or while it's being
// written.
bool ReadClaudeUsage(AiUsage* usage) {
    const std::wstring path = ClaudeUsageFile();
    std::wstring text;
    long long writtenAt = 0;
    Json status;
    if (path.empty() || !ReadFileEnd(path, 256 * 1024, &text, &writtenAt) ||
        !JsonReader(text).Read(&status)) {
        return false;
    }
    const Json& limits = status[L"rate_limits"];
    usage->session = ClaudeLimit(limits[L"five_hour"], 5 * 60);
    usage->week = ClaudeLimit(limits[L"seven_day"], 7 * 24 * 60);
    usage->writtenAt = writtenAt;
    return true;
}

// The last limits in a Codex log's end (its token counts' "rate_limits":
// "primary" and "secondary", each "used_percent", "window_minutes" and
// "resets_at"). False if there are none.
bool ReadCodexLimits(const std::wstring& path, AiUsage* usage) {
    std::wstring text;
    long long writtenAt = 0;
    if (!ReadFileEnd(path, 256 * 1024, &text, &writtenAt)) {
        return false;
    }
    constexpr std::wstring_view kKey = L"\"rate_limits\":";
    for (size_t at = text.rfind(kKey); at != std::wstring::npos;
         at = at ? text.rfind(kKey, at - 1) : std::wstring::npos) {
        const size_t start = SkipJsonSpaces(text, at + kKey.size());
        const size_t end = start < text.size() && text[start] == L'{'
                               ? JsonValueEnd(text, start)
                               : std::wstring::npos;
        Json limits;
        if (end == std::wstring::npos ||
            !JsonReader(text.substr(start, end - start)).Read(&limits)) {
            continue;
        }
        AiUsage read;
        read.writtenAt = writtenAt;
        for (PCWSTR name : {L"primary", L"secondary"}) {
            const Json& window = limits[name];
            if (window.type != Json::Type::Object) {
                continue;
            }
            AiLimit limit;
            limit.used =
                std::clamp(window[L"used_percent"].Number(-1), -1.0, 100.0);
            limit.minutes = window[L"window_minutes"].Int(0, 100000);
            limit.resetsAt = (long long)std::clamp(
                window[L"resets_at"].Number(0), 0.0, 1e11);
            // (Older versions: how long until then, from the log's time.)
            if (!limit.resetsAt &&
                window[L"resets_in_seconds"].type == Json::Type::Number) {
                limit.resetsAt =
                    writtenAt + (long long)std::clamp(
                                    window[L"resets_in_seconds"].Number(0),
                                    0.0, 1e9);
            }
            // (Shorter than a day: the session's.)
            const bool session = limit.minutes > 0
                                     ? limit.minutes < 24 * 60
                                     : wcscmp(name, L"primary") == 0;
            (session ? read.session : read.week) = limit;
        }
        if (read.session.used >= 0 || read.week.used >= 0) {
            *usage = read;
            return true;
        }
    }
    return false;
}

bool ReadCodexUsage(AiUsage* usage) {
    int tried = 0;
    for (const std::wstring& log : NewestCodexLogs()) {
        if (ReadCodexLimits(log, usage)) {
            return true;
        }
        if (++tried == 4) {
            break;
        }
    }
    return false;
}

// How much of a limit is used now: nothing once it started over (-1 not
// known).
double AiUsedNow(const AiLimit& limit, long long now) {
    if (limit.used < 0) {
        return -1;
    }
    return limit.resetsAt > 0 && now >= limit.resetsAt ? 0 : limit.used;
}

// The limit that stops the agent first: the most used now (the session's
// when they're even).
const AiLimit& AiTightLimit(const AiUsage& usage, long long now) {
    return AiUsedNow(usage.week, now) > AiUsedNow(usage.session, now)
               ? usage.week
               : usage.session;
}

bool AiUsageKnown(const AiUsage& usage) {
    return usage.session.used >= 0 || usage.week.used >= 0;
}

// A time in a custom JSON file: Unix seconds, or milliseconds (as
// JavaScript gives them); 0 without one, or with one no time can be (not a
// number, Infinity), never cast out of range.
long long AiCustomSeconds(const Json& value) {
    double seconds = value.Number(0);
    if (seconds > 1e11) {
        seconds /= 1000;
    }
    return seconds > 0 && seconds < 1e11 ? (long long)seconds : 0;
}

// The services of one custom JSON file, on a drive of this PC only (never a
// network path): one object, a list of them, or {"providers": [...]}. False
// when it can't be read whole (being written: the ones read before kept).
bool ReadCustomAiUsage(const std::wstring& path,
                       std::vector<AiCustomUsage>* out) {
    out->clear();
    std::wstring text;
    long long writtenAt = 0;
    Json root;
    if (path.empty() || !IsLocalDrivePath(path) ||
        !ReadFileEnd(path, 256 * 1024, &text, &writtenAt) ||
        !JsonReader(text).Read(&root)) {
        return false;
    }
    auto parseOne = [&](const Json& item) {
        if (item.type != Json::Type::Object ||
            item[L"name"].type != Json::Type::String ||
            item[L"name"].string.empty() ||
            item[L"windows"].type != Json::Type::Array) {
            return;
        }
        AiCustomUsage custom;
        custom.name = item[L"name"].string.substr(0, kAiCustomTextMost);
        const Json& pill = item[L"pill_name"];
        custom.pillName =
            pill.type == Json::Type::String && !pill.string.empty()
                ? pill.string.substr(0, kAiCustomTextMost)
                : custom.name;
        const Json& icon = item[L"icon"];
        if (icon.type == Json::Type::String && !icon.string.empty()) {
            custom.icon = icon.string;
        }
        const long long itemAt = AiCustomSeconds(item[L"updated_at"]);
        custom.writtenAt = itemAt > 0 ? itemAt : writtenAt;
        for (const Json& w : item[L"windows"].items) {
            if (w.type != Json::Type::Object) {
                continue;
            }
            double used = w[L"used_percentage"].Number(-1);
            if (used < 0 && w[L"used"].type == Json::Type::Number) {
                used = w[L"used"].number;
            }
            // (Not a number too, as Python writes NaN.)
            if (!(used >= 0)) {
                continue;
            }
            AiCustomWindow win;
            if (w[L"label"].type == Json::Type::String) {
                win.label = w[L"label"].string.substr(0, kAiCustomTextMost);
            }
            win.limit.used = std::clamp(used, 0.0, 100.0);
            win.limit.resetsAt = AiCustomSeconds(w[L"resets_at"]);
            custom.windows.push_back(std::move(win));
            if ((int)custom.windows.size() >= kMaxCustomWindows) {
                break;
            }
        }
        if (!custom.windows.empty()) {
            out->push_back(std::move(custom));
        }
    };
    const Json* list = nullptr;
    if (root.type == Json::Type::Array) {
        list = &root;
    } else if (root.type == Json::Type::Object &&
               root[L"providers"].type == Json::Type::Array) {
        list = &root[L"providers"];
    }
    if (list) {
        for (const Json& item : list->items) {
            parseOne(item);
            if ((int)out->size() >= kMaxCustomAi) {
                break;
            }
        }
    } else {
        parseOne(root);
    }
    return true;
}

// A custom service's limit closest to its end (the pill's), or none.
const AiLimit* AiTightCustom(const AiCustomUsage& usage, long long now) {
    const AiLimit* tight = nullptr;
    double best = -1;
    for (const auto& w : usage.windows) {
        const double used = AiUsedNow(w.limit, now);
        if (used > best) {
            best = used;
            tight = &w.limit;
        }
    }
    return tight;
}

std::wstring TrimAiField(std::wstring text) {
    const size_t first = text.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos) {
        return {};
    }
    const size_t last = text.find_last_not_of(L" \t\r\n");
    return text.substr(first, last - first + 1);
}

int FindAiCustomEntryIndex(const std::wstring& name) {
    if (name.empty()) {
        return -1;
    }
    for (size_t i = 0; i < g_aiCustomEntries.size(); i++) {
        if (_wcsicmp(g_aiCustomEntries[i].name.c_str(), name.c_str()) == 0) {
            return (int)i;
        }
    }
    return -1;
}

void LoadAiCustomEntries() {
    g_aiCustomEntries.clear();
    const std::wstring list =
        GetWholeUserStringValue(L"aiCustomList", 64 * 1024);
    for (const auto& r : ParseRecords(list, 4, 4)) {
        AiCustomEntry entry{TrimAiField(r[0]), TrimAiField(r[1]),
                            TrimAiField(r[2]), TrimAiField(r[3])};
        if (!entry.name.empty() || !entry.file.empty()) {
            g_aiCustomEntries.push_back(std::move(entry));
        }
        if ((int)g_aiCustomEntries.size() >= kMaxCustomAi) {
            break;
        }
    }
    g_aiCustomEntriesVersion++;
}

// Every custom file (the one chosen in the settings, then the panel's),
// with the panel's names and pictures over the files' own. `anyRead` false
// when a file there couldn't be read whole (the ones read before kept).
void ReadAllCustomAiUsage(const std::wstring& mainFile,
                          const std::vector<AiCustomEntry>& entries,
                          std::vector<AiCustomUsage>* out,
                          bool* anyRead) {
    out->clear();
    *anyRead = true;
    auto readInto = [&](const std::wstring& path,
                        const AiCustomEntry* owner) {
        // (Not one on a share, nor a drive mapped to one: never looked at.)
        if (path.empty() || !IsLocalDrivePath(path)) {
            return;
        }
        std::vector<AiCustomUsage> part;
        if (!ReadCustomAiUsage(path, &part)) {
            if (GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
                *anyRead = false;
            }
            return;
        }
        for (auto& c : part) {
            if (owner && part.size() == 1) {
                if (!owner->name.empty()) {
                    c.name = owner->name;
                }
                if (!owner->pillName.empty()) {
                    c.pillName = owner->pillName;
                }
                if (!owner->icon.empty()) {
                    c.icon = owner->icon;
                }
            }
            if ((int)out->size() < kMaxCustomAi) {
                out->push_back(std::move(c));
            }
        }
    };
    readInto(mainFile, nullptr);
    for (const auto& entry : entries) {
        if (!entry.file.empty() &&
            _wcsicmp(entry.file.c_str(), mainFile.c_str()) != 0) {
            readInto(entry.file, &entry);
        }
    }
    for (const auto& entry : entries) {
        if (entry.name.empty()) {
            continue;
        }
        for (auto& c : *out) {
            if (_wcsicmp(c.name.c_str(), entry.name.c_str()) == 0 ||
                _wcsicmp(c.pillName.c_str(), entry.name.c_str()) == 0) {
                if (!entry.pillName.empty()) {
                    c.pillName = entry.pillName;
                }
                if (!entry.icon.empty()) {
                    c.icon = entry.icon;
                }
            }
        }
    }
}

// Its color as it fills (-1 the text's).
int AiUsageRgb(double used) {
    return used >= kAiUsageHigh   ? 0xFF453A
           : used >= kAiUsageWarn ? 0xFFD60A
                                  : -1;
}

// How long until a time ("45 min", "2h10", "3d 4h"); empty when it's past
// or not known.
std::wstring AiTimeLeft(long long resetsAt, long long now) {
    if (resetsAt <= now) {
        return {};
    }
    const long long minutes = (resetsAt - now + 59) / 60;
    WCHAR text[32];
    if (minutes < 60) {
        swprintf_s(text, L"%lld min", minutes);
    } else if (minutes < 24 * 60) {
        swprintf_s(text, L"%lldh%02lld", minutes / 60, minutes % 60);
    } else {
        swprintf_s(text, L"%lldd %lldh", minutes / (24 * 60),
                   minutes % (24 * 60) / 60);
    }
    return text;
}

// A limit's use on the pill and how long until it starts over, or only one
// of them (islandAiPillShows; the use while no time is known).
std::wstring AiPillLimitValue(const AiLimit& limit, long long now) {
    const double used = AiUsedNow(limit, now);
    if (used < 0) {
        return L"–";
    }
    WCHAR percent[16];
    swprintf_s(percent, L"%.0f%%", used);
    const int shows = g_settings.islandAiPillShows;
    const std::wstring left = used > 0 && shows != kAiPillUseOnly
                                  ? AiTimeLeft(limit.resetsAt, now)
                                  : std::wstring();
    return left.empty()                ? std::wstring(percent)
           : shows == kAiPillTimeOnly ? left
                                       : std::wstring(percent) + L" · " + left;
}

// The limit the pill shows of an agent (islandAiPillLimit): the session's,
// the week's, or the tighter one (with both, the session's: the week's is
// beside it, see AiPillWeekValue).
const AiLimit& AiPillLimit(const AiUsage& usage, long long now) {
    switch (g_settings.islandAiPillLimit) {
        case kAiPillSession:
        case kAiPillBoth:
            return usage.session;
        case kAiPillWeek:
            return usage.week;
        default:
            return AiTightLimit(usage, now);
    }
}

// A limit's short name before its value with both shown: its hours
// ("5h"), or the week's initial.
std::wstring AiLimitShortName(const AiLimit& limit, bool week) {
    if (week) {
        return Tr(L"W", L"S");
    }
    return std::to_wstring(limit.minutes > 0 ? limit.minutes / 60 : 5) + L"h";
}

// The pill's value: the chosen limit's (see AiPillLimitValue), with both the
// session's after its short name ("5h 66% · 3h01").
std::wstring AiPillValue(const AiUsage& usage, long long now) {
    const std::wstring value = AiPillLimitValue(AiPillLimit(usage, now), now);
    return g_settings.islandAiPillLimit == kAiPillBoth
               ? AiLimitShortName(usage.session, false) + L" " + value
               : value;
}

// With both, the week's beside the session's, after a bar and its short
// name ("| S 40% · 5d 2h", in its own color); none otherwise or while it
// isn't known.
std::wstring AiPillWeekValue(const AiUsage& usage, long long now) {
    if (g_settings.islandAiPillLimit != kAiPillBoth || usage.week.used < 0) {
        return {};
    }
    return L"| " + AiLimitShortName(usage.week, true) + L" " +
           AiPillLimitValue(usage.week, now);
}

// When a limit starts over, as the clock shows a time (with the day when
// it isn't today).
std::wstring AiResetTime(long long resetsAt) {
    ULARGE_INTEGER value;
    value.QuadPart = (ULONGLONG)resetsAt * 10000000 + 116444736000000000ULL;
    const FILETIME utc{value.LowPart, value.HighPart};
    SYSTEMTIME utcTime, local, today;
    if (resetsAt <= 0 || !FileTimeToSystemTime(&utc, &utcTime) ||
        !SystemTimeToTzSpecificLocalTime(nullptr, &utcTime, &local)) {
        return {};
    }
    GetLocalTime(&today);
    std::wstring text = FormatClockTime(local, false);
    if (local.wYear != today.wYear || local.wMonth != today.wMonth ||
        local.wDay != today.wDay) {
        text = DateText(local, L"ddd") + L" " + text;
    }
    return text;
}

// How long ago the limits were written.
std::wstring AiUpdatedText(long long writtenAt, long long now) {
    const long long minutes = std::max(0LL, (now - writtenAt) / 60);
    WCHAR text[64];
    if (minutes < 1) {
        return Tr(L"Updated now", L"Atualizado agora");
    }
    if (minutes < 60) {
        swprintf_s(text, Tr(L"Updated %lld min ago", L"Atualizado há %lld min"),
                   minutes);
    } else if (minutes < 48 * 60) {
        swprintf_s(text, Tr(L"Updated %lld h ago", L"Atualizado há %lld h"),
                   minutes / 60);
    } else {
        swprintf_s(text,
                   Tr(L"Updated %lld days ago", L"Atualizado há %lld dias"),
                   minutes / (24 * 60));
    }
    return text;
}

// The agents' limits read (lParam: an AiUsageRead the island deletes, see
// AiUsageThreadProc).
constexpr UINT WM_APP_AI_USAGE = WM_APP + 101;

// Both agents' limits as the watching thread read them. Claude Code's only
// when its file was read whole, or isn't there: while its status line
// writes it, the ones read before are kept.
struct AiUsageRead {
    bool claudeRead = false;
    bool customRead = false;
    AiUsage claude;
    AiUsage codex;
    std::vector<AiCustomUsage> custom;
};

// The folders their limits are written in, watched on a thread
// (FindFirstChangeNotification, like the folders' panel): the mod's storage
// (Claude Code's status line's file), Codex's sessions (all of its days'
// folders) and the custom JSON file's folder. All read there, once at the
// start and a moment after the first change of a burst (see kAiUsageGapMs),
// and posted to the island (the files' reading never on its thread). A
// folder not there yet is left out (see Island::OnAiUsageMinute).
struct AiUsageJob {
    HWND notify;
    HANDLE stop;
    std::wstring folders[kAiAgents + 1];
    std::wstring customFile;
    std::vector<std::wstring> extraFolders;
    std::vector<AiCustomEntry> customEntries;
};

DWORD WINAPI AiUsageThreadProc(LPVOID parameter) {
    std::unique_ptr<AiUsageJob> job((AiUsageJob*)parameter);
    HANDLE waits[MAXIMUM_WAIT_OBJECTS] = {job->stop};
    DWORD count = 1;
    auto watch = [&](const std::wstring& folder, BOOL subtree) {
        if (folder.empty() || count >= MAXIMUM_WAIT_OBJECTS) {
            return;
        }
        const HANDLE change = FindFirstChangeNotification(
            folder.c_str(), subtree,
            FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE);
        if (change != INVALID_HANDLE_VALUE) {
            waits[count++] = change;
        }
    };
    for (int agent = 0; agent <= kAiAgents; agent++) {
        watch(job->folders[agent], agent == (int)AiAgent::Codex);
    }
    for (const auto& folder : job->extraFolders) {
        watch(folder, FALSE);
    }
    ULONGLONG readAt = GetTickCount64();
    ULONGLONG readBefore = 0;
    for (;;) {
        DWORD timeout = INFINITE;
        if (readAt) {
            const ULONGLONG now = GetTickCount64();
            timeout = now >= readAt ? 0 : (DWORD)(readAt - now);
        }
        const DWORD woken =
            WaitForMultipleObjects(count, waits, FALSE, timeout);
        if (woken == WAIT_TIMEOUT) {
            readAt = 0;
            readBefore = GetTickCount64();
            auto read = std::make_unique<AiUsageRead>();
            read->claudeRead =
                ReadClaudeUsage(&read->claude) ||
                GetFileAttributes(ClaudeUsageFile().c_str()) ==
                    INVALID_FILE_ATTRIBUTES;
            ReadCodexUsage(&read->codex);
            ReadAllCustomAiUsage(job->customFile, job->customEntries,
                                 &read->custom, &read->customRead);
            // (Not once it's being stopped.)
            if (WaitForSingleObject(job->stop, 0) != WAIT_TIMEOUT) {
                break;
            }
            if (PostMessage(job->notify, WM_APP_AI_USAGE, 0,
                            (LPARAM)read.get())) {
                read.release();
            }
            continue;
        }
        const DWORD k = woken - WAIT_OBJECT_0;
        if (woken == WAIT_FAILED || k == 0 || k >= count) {
            break;
        }
        if (!readAt) {
            readAt = std::max(GetTickCount64() + kAiUsageReadMs,
                              readBefore + kAiUsageGapMs);
        }
        if (!FindNextChangeNotification(waits[k])) {
            break;
        }
    }
    for (DWORD k = 1; k < count; k++) {
        FindCloseChangeNotification(waits[k]);
    }
    return 0;
}

