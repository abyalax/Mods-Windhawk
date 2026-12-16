#pragma once
// A property's TZID ("DTSTART;TZID=...;VALUE=...:", `colon` being where its
// value starts), without its quotes; empty without one.
std::wstring IcsZoneParameter(const std::wstring& line, size_t colon) {
    for (size_t at = line.find(L';'); at < colon;) {
        const size_t from = at + 1;
        size_t end = from;
        bool quoted = false;
        for (; end < colon && (quoted || line[end] != L';'); end++) {
            quoted = line[end] == L'"' ? !quoted : quoted;
        }
        if (_wcsnicmp(line.c_str() + from, L"TZID=", 5) == 0) {
            std::wstring value = line.substr(from + 5, end - from - 5);
            std::erase(value, L'"');
            return value.substr(0, kMaxIcsZoneName);
        }
        at = end;
    }
    return {};
}

// A time as written (in UTC, in `zone`, or local) on an event's own days:
// UTC ones when its start is in UTC, its zone's when it has one, otherwise
// local ones.
bool IcsEventTime(bool eventUtc,
                  const IcsZone* eventZone,
                  const std::wstring& text,
                  const IcsZone* zone,
                  int* number,
                  int* minute) {
    bool utc = false;
    if (!ParseIcsTime(text, number, minute, &utc)) {
        return false;
    }
    if (*minute < 0 || (!utc && (!zone || zone == eventZone))) {
        return true;
    }
    if (!utc) {
        IcsZoneToUtc(*zone, number, minute);
    }
    if (eventZone) {
        UtcToIcsZone(*eventZone, number, minute);
    } else if (!eventUtc) {
        UtcToLocal(number, minute);
    }
    return true;
}

// An event as read from the file.
struct IcsEvent {
    std::wstring uid;
    std::wstring title;
    std::wstring rule;
    // Its first day (a day number), its minute (-1 for the whole day), and
    // how many days it lasts.
    int start = 0;
    int minute = -1;
    int span = 1;
    int end = 0;
    int endMinute = -1;
    int durationDays = 0;
    // Days taken out of its rule (EXDATE, or moved).
    std::vector<int> excluded;
    // An occurrence of another event, moved (RECURRENCE-ID): the day it
    // was on.
    int moved = 0;
    bool cancelled = false;
    // Its start is in UTC: its days are UTC ones (its rule's days fall on
    // them), turned into local ones only as they're shown.
    bool utc = false;
    // Or in a time zone of its own, the same way.
    const IcsZone* zone = nullptr;
    // Its times as written with their zones' names (TZID), read once the
    // whole event is (its start says on which days the others are).
    std::wstring startText;
    std::wstring startZone;
    std::wstring endText;
    std::wstring endZone;
    std::wstring movedText;
    std::wstring movedZone;
    std::vector<std::pair<std::wstring, std::wstring>> excludedTexts;
};

// The days an event starts on (day numbers), up to `last` (from `first`,
// counting the days it lasts): its own, or its rule's, without the ones
// taken out.
std::vector<int> IcsEventDays(const IcsEvent& event, int first, int last) {
    std::vector<int> days;
    const int from = first - event.span + 1;
    IcsRule rule;
    if (event.moved || event.rule.empty() ||
        !ParseIcsRule(event.rule, &rule, event.utc || event.zone)) {
        if (event.start >= from && event.start <= last) {
            days.push_back(event.start);
        }
        return days;
    }
    // (Its last day comes in UTC: counted in the event's zone.)
    if (event.zone && rule.until && rule.untilUtc && rule.untilMinute >= 0) {
        UtcToIcsZone(*event.zone, &rule.until, &rule.untilMinute);
    }
    int taken = 0;
    // Past `last` or its end: its last day, or on that day a start after
    // its last minute (UNTIL takes the starts up to its time).
    auto past = [&](int day) {
        return day > last ||
               (rule.until &&
                (day > rule.until ||
                 (day == rule.until && rule.untilMinute >= 0 &&
                  event.minute > rule.untilMinute)));
    };
    // False once past its end (its last day, its count, or `last`).
    auto take = [&](int day) {
        if (day < event.start) {
            return true;
        }
        if (past(day)) {
            return false;
        }
        taken++;
        if (day >= from &&
            std::find(event.excluded.begin(), event.excluded.end(), day) ==
                event.excluded.end()) {
            days.push_back(day);
        }
        return !rule.count || taken < rule.count;
    };
    auto inMonths = [&](int day) {
        int year;
        int month;
        int date;
        DayFromNumber(day, &year, &month, &date);
        return rule.months.empty() ||
               std::find(rule.months.begin(), rule.months.end(), month) !=
                   rule.months.end();
    };
    int year;
    int month;
    int day;
    DayFromNumber(event.start, &year, &month, &day);
    int fromYear;
    int fromMonth;
    int fromDay;
    DayFromNumber(std::max(from, event.start), &fromYear, &fromMonth, &fromDay);
    const int step = rule.interval;
    // Without a count, the periods long before `first` are skipped.
    const bool skip = !rule.count;
    constexpr int kMaxPeriods = 5000;
    if (rule.frequency == 1) {
        int k = skip ? std::max(0, (from - event.start) / step - 1) : 0;
        for (int n = 0; n < kMaxPeriods; n++, k++) {
            const int one = event.start + k * step;
            if (past(one)) {
                break;
            }
            const bool weekday =
                rule.days.empty() ||
                std::any_of(rule.days.begin(), rule.days.end(),
                            [&](const std::pair<int, int>& entry) {
                                return entry.second == NumberWeekday(one);
                            });
            if (weekday && inMonths(one) && !take(one)) {
                break;
            }
        }
    } else if (rule.frequency == 2) {
        // Weeks from Monday.
        const int base = event.start - (NumberWeekday(event.start) + 6) % 7;
        std::vector<int> offsets;
        for (const auto& entry : rule.days) {
            offsets.push_back((entry.second + 6) % 7);
        }
        if (offsets.empty()) {
            offsets.push_back((NumberWeekday(event.start) + 6) % 7);
        }
        std::sort(offsets.begin(), offsets.end());
        offsets.erase(std::unique(offsets.begin(), offsets.end()),
                      offsets.end());
        int k = skip ? std::max(0, (from - base) / (7 * step) - 1) : 0;
        bool going = true;
        for (int n = 0; n < kMaxPeriods && going; n++, k++) {
            const int week = base + k * 7 * step;
            if (past(week)) {
                break;
            }
            for (const int offset : offsets) {
                if (inMonths(week + offset) && !take(week + offset)) {
                    going = false;
                    break;
                }
            }
        }
    } else if (rule.frequency == 3) {
        const int startIndex = year * 12 + month - 1;
        int k =
            skip ? std::max(
                       0,
                       (fromYear * 12 + fromMonth - 1 - startIndex) / step - 1)
                 : 0;
        bool going = true;
        for (int n = 0; n < kMaxPeriods && going; n++, k++) {
            const int index = startIndex + k * step;
            const int y = index / 12;
            const int m = index % 12 + 1;
            const int firstDay = DayNumber(y, m, 1);
            if (!firstDay || past(firstDay)) {
                break;
            }
            if (!rule.months.empty() &&
                std::find(rule.months.begin(), rule.months.end(), m) ==
                    rule.months.end()) {
                continue;
            }
            for (const int one : IcsMonthDays(rule, y, m, day)) {
                if (!take(one)) {
                    going = false;
                    break;
                }
            }
        }
    } else if (rule.frequency == 4) {
        std::vector<int> months = rule.months;
        if (months.empty()) {
            months.push_back(month);
        }
        std::sort(months.begin(), months.end());
        int k = skip ? std::max(0, (fromYear - year) / step - 1) : 0;
        bool going = true;
        for (int n = 0; n < kMaxPeriods && going; n++, k++) {
            const int y = year + k * step;
            const int firstDay = DayNumber(y, 1, 1);
            if (!firstDay || past(firstDay)) {
                break;
            }
            for (const int m : months) {
                for (const int one : IcsMonthDays(rule, y, m, day)) {
                    if (!take(one)) {
                        going = false;
                        break;
                    }
                }
                if (!going) {
                    break;
                }
            }
        }
    }
    return days;
}

// The events of an .ics file's text between `first` and `last` (day
// numbers; up to kMaxAgendaEvents, the nearest to today), and the
// calendar's name. Nothing once g_agendaStop is set (the calendar going
// away). Its lines, lists and occurrences are bounded: a file from the web
// can say anything.
std::vector<AgendaEvent> ParseIcs(const std::wstring& text,
                                  int first,
                                  int last,
                                  std::wstring* name) {
    // A long line goes on in the next ones, after a space or a tab (up to a
    // length no calendar needs).
    constexpr size_t kMaxIcsLine = 16 * 1024;
    std::vector<std::wstring> lines;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find(L'\n', at);
        if (end == std::wstring::npos) {
            end = text.size();
        }
        std::wstring line = text.substr(at, std::min(end - at, kMaxIcsLine));
        at = end + 1;
        if (!line.empty() && line.back() == L'\r') {
            line.pop_back();
        }
        if (!line.empty() && (line[0] == L' ' || line[0] == L'\t') &&
            !lines.empty()) {
            if (lines.back().size() < kMaxIcsLine) {
                lines.back() +=
                    line.substr(1, kMaxIcsLine - lines.back().size());
            }
        } else {
            lines.push_back(std::move(line));
        }
    }
    const auto described = ReadIcsZones(lines);
    // The zones its events' times are in, each looked up once (see
    // FindIcsZone; none for a zone not known).
    // (Never more than kMaxIcsZones, room made for all: the events keep
    // pointers into it.)
    std::vector<std::pair<std::wstring, std::optional<IcsZone>>> zones;
    zones.reserve(kMaxIcsZones);
    auto zoneOf = [&](const std::wstring& id) -> const IcsZone* {
        if (id.empty()) {
            return nullptr;
        }
        std::pair<std::wstring, std::optional<IcsZone>>* kept = nullptr;
        for (auto& entry : zones) {
            if (entry.first == id) {
                kept = &entry;
                break;
            }
        }
        if (!kept) {
            if (zones.size() >= kMaxIcsZones) {
                return nullptr;
            }
            kept = &zones.emplace_back(id, FindIcsZone(id, described));
        }
        return kept->second ? &*kept->second : nullptr;
    };
    constexpr size_t kMaxIcsExcluded = 366;
    std::vector<IcsEvent> events;
    IcsEvent event;
    bool inEvent = false;
    // Inside an event's own parts (its alarms).
    int nested = 0;
    size_t read = 0;
    for (const auto& line : lines) {
        if (++read % 4096 == 0 && g_agendaStop) {
            return {};
        }
        const size_t colon = IcsLineColon(line);
        if (colon == std::wstring::npos) {
            continue;
        }
        const std::wstring key =
            IcsKey(line, std::min(colon, line.find(L';')));
        const std::wstring value = line.substr(colon + 1);
        if (key == L"BEGIN") {
            if (inEvent) {
                nested++;
            } else if (_wcsicmp(value.c_str(), L"VEVENT") == 0) {
                inEvent = true;
                event = {};
            }
            continue;
        }
        if (key == L"END") {
            if (nested) {
                nested--;
            } else if (inEvent && _wcsicmp(value.c_str(), L"VEVENT") == 0) {
                inEvent = false;
                // Its times: on its start's days (in UTC, in its zone, or
                // local).
                bool utc = false;
                if (!ParseIcsTime(event.startText, &event.start, &event.minute,
                                  &utc)) {
                    event.start = 0;
                }
                event.utc = utc;
                event.zone = !utc && event.minute >= 0
                                 ? zoneOf(event.startZone)
                                 : nullptr;
                if (!IcsEventTime(event.utc, event.zone, event.endText,
                                  zoneOf(event.endZone), &event.end,
                                  &event.endMinute)) {
                    event.end = 0;
                }
                int minute;
                if (!IcsEventTime(event.utc, event.zone, event.movedText,
                                  zoneOf(event.movedZone), &event.moved,
                                  &minute)) {
                    event.moved = 0;
                }
                for (const auto& [one, zone] : event.excludedTexts) {
                    int day;
                    if (IcsEventTime(event.utc, event.zone, one, zoneOf(zone),
                                     &day, &minute)) {
                        event.excluded.push_back(day);
                    }
                }
                event.excludedTexts.clear();
                if (event.minute < 0) {
                    event.span = event.end > event.start
                                     ? event.end - event.start
                                 : event.durationDays > 0 ? event.durationDays
                                                          : 1;
                } else if (event.end > event.start) {
                    // On its next days too only when it lasts a day or more.
                    const int days = event.end - event.start;
                    const bool lasting =
                        days >= 2 || event.endMinute >= event.minute;
                    event.span =
                        lasting ? days + (event.endMinute > 0 ? 1 : 0) : 1;
                }
                event.span = std::clamp(event.span, 1, 60);
                if (event.start) {
                    events.push_back(std::move(event));
                }
            }
            continue;
        }
        if (!inEvent) {
            if (key == L"X-WR-CALNAME" && name->empty()) {
                *name = UnescapeIcsText(value).substr(0, 60);
            }
            continue;
        }
        if (nested) {
            continue;
        }
        if (key == L"SUMMARY") {
            event.title = UnescapeIcsText(value);
        } else if (key == L"UID") {
            event.uid = value;
        } else if (key == L"DTSTART") {
            event.startText = value;
            event.startZone = IcsZoneParameter(line, colon);
        } else if (key == L"DTEND") {
            event.endText = value;
            event.endZone = IcsZoneParameter(line, colon);
        } else if (key == L"DURATION") {
            // "P2D" or "P1W" (whole days).
            const size_t p = value.find(L'P');
            if (p != std::wstring::npos) {
                wchar_t* after = nullptr;
                const long number = wcstol(value.c_str() + p + 1, &after, 10);
                if (after && (*after == L'D' || *after == L'W')) {
                    event.durationDays = (int)std::clamp(number, 0L, 60L) *
                                         (*after == L'W' ? 7 : 1);
                }
            }
        } else if (key == L"RRULE") {
            event.rule = value;
        } else if (key == L"EXDATE") {
            const std::wstring zone = IcsZoneParameter(line, colon);
            for (size_t from = 0;
                 from < value.size() &&
                 event.excludedTexts.size() < kMaxIcsExcluded;) {
                size_t comma = value.find(L',', from);
                if (comma == std::wstring::npos) {
                    comma = value.size();
                }
                event.excludedTexts.push_back(
                    {value.substr(from, comma - from), zone});
                from = comma + 1;
            }
        } else if (key == L"RECURRENCE-ID") {
            event.movedText = value;
            event.movedZone = IcsZoneParameter(line, colon);
        } else if (key == L"STATUS") {
            event.cancelled = _wcsicmp(value.c_str(), L"CANCELLED") == 0;
        }
    }
    // A moved occurrence (or a cancelled one) takes its event's place on
    // the day it was on.
    std::unordered_map<std::wstring, std::vector<size_t>> byUid;
    for (size_t i = 0; i < events.size(); i++) {
        if (!events[i].moved && !events[i].uid.empty()) {
            byUid[events[i].uid].push_back(i);
        }
    }
    for (const auto& moved : events) {
        if (!moved.moved) {
            continue;
        }
        if (const auto it = byUid.find(moved.uid); it != byUid.end()) {
            for (const size_t i : it->second) {
                // (On that event's own days.)
                int day;
                int minute;
                if (IcsEventTime(events[i].utc, events[i].zone, moved.movedText,
                                 zoneOf(moved.movedZone), &day, &minute)) {
                    events[i].excluded.push_back(day);
                }
            }
        }
    }
    // Every occurrence (up to many more than are kept), on its local day,
    // then the ones nearest to today kept.
    struct Occurrence {
        int day;
        int minute;
        size_t event;
    };
    constexpr size_t kMaxOccurrences = 10 * kMaxAgendaEvents;
    std::vector<Occurrence> occurrences;
    for (size_t e = 0;
         e < events.size() && occurrences.size() < kMaxOccurrences; e++) {
        if (g_agendaStop) {
            return {};
        }
        const IcsEvent& one = events[e];
        if (one.cancelled) {
            continue;
        }
        // (In UTC or in its zone: a day more on each side, its local days may
        // be those. Each occurrence turned on its own: the zones' clock
        // changes fall between them.)
        const bool notLocal = one.utc || one.zone;
        for (const int start : IcsEventDays(one, notLocal ? first - 1 : first,
                                            notLocal ? last + 1 : last)) {
            int day = start;
            int minute = one.minute;
            if (one.zone) {
                IcsZoneToUtc(*one.zone, &day, &minute);
            }
            if (notLocal) {
                UtcToLocal(&day, &minute);
            }
            for (int i = 0;
                 i < one.span && occurrences.size() < kMaxOccurrences; i++) {
                if (day + i >= first && day + i <= last) {
                    occurrences.push_back({day + i, i == 0 ? minute : -1, e});
                }
            }
        }
    }
    if (occurrences.size() > kMaxAgendaEvents) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        const int today = DayNumber(now.wYear, now.wMonth, now.wDay);
        std::nth_element(
            occurrences.begin(), occurrences.begin() + kMaxAgendaEvents,
            occurrences.end(), [&](const Occurrence& a, const Occurrence& b) {
                return std::abs(a.day - today) < std::abs(b.day - today);
            });
        occurrences.resize(kMaxAgendaEvents);
    }
    std::vector<AgendaEvent> found;
    found.reserve(occurrences.size());
    for (const auto& one : occurrences) {
        AgendaEvent item;
        DayFromNumber(one.day, &item.year, &item.month, &item.day);
        item.minute = one.minute;
        item.title = events[one.event].title;
        found.push_back(std::move(item));
    }
    return found;
}

struct AgendaRequest {
    HWND notify = nullptr;
    std::vector<std::wstring> sources;
};

// An .ics text's folded lines joined in place while still UTF-8 (a fold can
// split a character's bytes, RFC 5545 3.1): a line break followed by a space
// or a tab goes. Returns its new size. (ParseIcs joins them in the text too:
// a UTF-16 file's.)
size_t UnfoldIcsBytes(char* data, size_t size) {
    size_t kept = 0;
    for (size_t i = 0; i < size; i++) {
        if (data[i] == '\n' && i + 1 < size &&
            (data[i + 1] == ' ' || data[i + 1] == '\t')) {
            if (kept && data[kept - 1] == '\r') {
                kept--;
            }
            i++;
            continue;
        }
        data[kept++] = data[i];
    }
    return kept;
}

// Reads the agendas asked for, one at a time: the calendar is told as each
// comes.
DWORD WINAPI AgendaThreadProc(LPVOID parameter) {
    std::unique_ptr<AgendaRequest> request((AgendaRequest*)parameter);
    SYSTEMTIME today;
    GetLocalTime(&today);
    const int first = DayNumber(today.wYear - 1, 1, 1);
    const int last = DayNumber(today.wYear + 1, 12, 31);
    for (const auto& source : request->sources) {
        if (g_agendaStop) {
            break;
        }
        std::wstring text;
        bool ok;
        // (Why it failed, for the log.)
        DWORD answer = 0;
        const ULONGLONG askedAt = GetTickCount64();
        if (source.starts_with(L"https://")) {
            std::vector<BYTE> data;
            ok = HttpsGet(source, &data, kMaxAgendaBytes, 10000, &g_agendaStop,
                          &g_agendaCancel, &answer);
            // Its folded lines joined while still UTF-8 (a file's too, see
            // ReadTextFile).
            data.resize(UnfoldIcsBytes((char*)data.data(), data.size()));
            if (ok) {
                text = DecodeUtf8((const char*)data.data(), data.size());
            }
        } else {
            ok = ReadTextFile(source.c_str(), kMaxAgendaBytes, &text, true);
        }
        const bool fetched = ok;
        ok = ok && text.find(L"BEGIN:VCALENDAR") != std::wstring::npos;
        if (!ok && !g_agendaStop) {
            // Only its host: the address can be a secret one.
            std::wstring where = L"a file";
            if (source.starts_with(L"https://")) {
                where = source.substr(8, source.find(L'/', 8) - 8);
            }
            std::wstring start = text.substr(0, 40);
            std::replace_if(
                start.begin(), start.end(), [](WCHAR c) { return c < 0x20; },
                L' ');
            if (fetched) {
                IslandLog(L"Agenda from %s isn't a calendar: %u characters, "
                          L"it starts with \"%s\"",
                          where.c_str(), (unsigned)text.size(), start.c_str());
            } else if (source.starts_with(L"https://")) {
                // (No answer within the wait, an error, or a whole answer
                // cut off or over kMaxAgendaBytes.)
                IslandLog(L"Agenda from %s not read: %s %u after %.1f s",
                          where.c_str(),
                          !answer         ? L"no answer, status"
                          : answer == 200 ? L"cut off or too big, HTTP"
                                          : L"HTTP",
                          (unsigned)answer,
                          (GetTickCount64() - askedAt) / 1000.0);
            } else {
                IslandLog(L"Agenda from a file not read");
            }
        }
        std::wstring name;
        std::vector<AgendaEvent> events;
        if (ok) {
            events = ParseIcs(text, first, last, &name);
        }
        // (Stopped: nothing kept, nobody told.)
        if (g_agendaStop) {
            break;
        }
        AcquireSRWLockExclusive(&g_agendasLock);
        for (auto& agenda : g_agendas) {
            if (agenda.source != source) {
                continue;
            }
            agenda.reading = false;
            agenda.readAt = GetTickCount64();
            agenda.failed = !ok;
            agenda.notIcs = fetched && !ok;
            if (ok) {
                agenda.read = true;
                agenda.name = std::move(name);
                agenda.events = std::move(events);
            }
            break;
        }
        IndexAgendaDays();
        ReleaseSRWLockExclusive(&g_agendasLock);
        if (&source != &request->sources.back()) {
            PostMessage(request->notify, WM_APP_AGENDAS, 0, 0);
        }
    }
    g_agendaBusy = false;
    if (!g_agendaStop) {
        PostMessage(request->notify, WM_APP_AGENDAS, 1, 0);
    }
    return 0;
}

// Reads the agendas not read yet, or read 15 minutes ago (10, after
// failing), on a thread (one at a time); `notify` is told as each comes.
void RequestAgendas(HWND notify) {
    if (g_agendaBusy) {
        return;
    }
    if (g_agendaThread) {
        CloseHandle(g_agendaThread);
        g_agendaThread = nullptr;
    }
    const ULONGLONG now = GetTickCount64();
    auto request = std::make_unique<AgendaRequest>();
    request->notify = notify;
    AcquireSRWLockExclusive(&g_agendasLock);
    for (auto& agenda : g_agendas) {
        const ULONGLONG wait = (agenda.failed ? 10 : 15) * 60 * 1000;
        if (!agenda.readAt || now - agenda.readAt >= wait) {
            agenda.reading = true;
            request->sources.push_back(agenda.source);
        }
    }
    ReleaseSRWLockExclusive(&g_agendasLock);
    if (request->sources.empty()) {
        return;
    }
    g_agendaBusy = true;
    g_agendaStop = false;
    ResetHttpsCancel(&g_agendaCancel);
    g_agendaThread =
        CreateThread(nullptr, 0, AgendaThreadProc, request.get(), 0, nullptr);
    if (g_agendaThread) {
        request.release();
        return;
    }
    g_agendaBusy = false;
    AcquireSRWLockExclusive(&g_agendasLock);
    for (auto& agenda : g_agendas) {
        agenda.reading = false;
    }
    ReleaseSRWLockExclusive(&g_agendasLock);
}

bool HasEvents(int year, int month, int day) {
    return std::any_of(g_events.begin(), g_events.end(),
                       [&](const CalendarEvent& event) {
                           return event.year == year && event.month == month &&
                                  event.day == day;
                       });
}

// A local time as minutes since 1601, to compare.
long long LocalMinutes(int year, int month, int day, int minute) {
    SYSTEMTIME time{(WORD)year, (WORD)month, 0, (WORD)day,
                    (WORD)(minute / 60), (WORD)(minute % 60)};
    FILETIME file;
    if (!SystemTimeToFileTime(&time, &file)) {
        return 0;
    }
    return (((long long)file.dwHighDateTime << 32) | file.dwLowDateTime) /
           (60LL * 10000000);
}

// What a reminder due `late` minutes ago does (negative: not due yet). A few
// minutes late is still on time (a slow PC). One the PC slept through, or the
// island wasn't running or was hidden for, shows once as missed, up to 12
// hours late (an all-day event's, until its day ends); older ones are only
// marked done (#6156).
enum class ReminderDue { Wait, OnTime, Missed, TooOld };
constexpr long long kReminderOnTimeMinutes = 2;
constexpr long long kReminderMissedMinutes = 12 * 60;

ReminderDue ClassifyReminder(long long late, bool allDay) {
    if (late < 0) {
        return ReminderDue::Wait;
    }
    if (late <= kReminderOnTimeMinutes) {
        return ReminderDue::OnTime;
    }
    const long long most =
        allDay ? 24 * 60 - kAllDayReminderMinute : kReminderMissedMinutes;
    return late <= most ? ReminderDue::Missed : ReminderDue::TooOld;
}

// When an event's reminder is due, in LocalMinutes.
long long ReminderMinutes(const CalendarEvent& event) {
    return LocalMinutes(
        event.year, event.month, event.day,
        event.minute >= 0 ? event.minute : kAllDayReminderMinute);
}

struct DueReminder {
    CalendarEvent event;
    bool missed;
};

// The reminders due now (marked as done), each with whether it is a missed
// one. Ones too old are marked done without reminding.
std::vector<DueReminder> TakeDueReminders() {
    LoadEvents();
    SYSTEMTIME now;
    GetLocalTime(&now);
    const long long current = LocalMinutes(now.wYear, now.wMonth, now.wDay,
                                           now.wHour * 60 + now.wMinute);
    std::vector<DueReminder> due;
    bool changed = false;
    for (auto& event : g_events) {
        if (!event.remind || event.fired) {
            continue;
        }
        const long long late = current - ReminderMinutes(event);
        const ReminderDue verdict = ClassifyReminder(late, event.minute < 0);
        if (verdict == ReminderDue::Wait) {
            continue;
        }
        event.fired = true;
        changed = true;
        // (Logged without its title, to see why one wasn't seen: #6156.)
        if (verdict == ReminderDue::TooOld) {
            IslandLog(L"Reminder missed by %lld min: too old, not shown",
                      late);
            continue;
        }
        due.push_back({event, verdict == ReminderDue::Missed});
        IslandLog(L"Reminder due %lld min ago%s", late,
                  verdict == ReminderDue::Missed ? L" (shown as missed)" : L"");
    }
    if (changed) {
        SaveEvents();
    }
    return due;
}

// Past events hidden from their day's list a while after their day
// (calendarHidePastAfter: 0 never, 1 after a day, 2 a week, 3 thirty days),
// one choice for every island (the events are the same for all), made in the
// main island's calendar. Still marked on their day, and shown when asked
// for (see CalendarPanel::DayEvents).
int g_hidePastAfter = 0;

// The days a calendarHidePastAfter choice waits (0: never hidden).
int HidePastDays(int choice) {
    return choice == 1 ? 1 : choice == 2 ? 7 : choice == 3 ? 30 : 0;
}

// Whether an event's day is at least `days` days before `today` (in
// LocalMinutes, at midnight).
bool EventIsPast(const CalendarEvent& event, long long today, int days) {
    const long long day = LocalMinutes(event.year, event.month, event.day, 0);
    return days > 0 && day && today - day >= days * 24LL * 60;
}

// Today in LocalMinutes, at midnight.
long long TodayMinutes() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    return LocalMinutes(now.wYear, now.wMonth, now.wDay, 0);
}

// The events before today (see DeletePastEvents).
size_t PastEventCount() {
    const long long today = TodayMinutes();
    return std::count_if(g_events.begin(), g_events.end(),
                         [&](const CalendarEvent& event) {
                             return EventIsPast(event, today, 1);
                         });
}

// Changed when the events or their hiding change elsewhere (see
// SetHidePastAfter, DeletePastEvents): an open calendar lays itself out
// again.
int g_eventsDropped = 0;

void SetHidePastAfter(int choice) {
    g_hidePastAfter = std::clamp(choice, 0, 3);
    Wh_SetIntValue(L"calendarHidePastAfter", g_hidePastAfter);
    g_eventsDropped++;
}

// Every event before today deleted (the calendar's "Delete past events").
void DeletePastEvents() {
    const long long today = TodayMinutes();
    if (std::erase_if(g_events, [&](const CalendarEvent& event) {
            return EventIsPast(event, today, 1);
        })) {
        SaveEvents();
        g_eventsDropped++;
    }
}

// Whether the island shows the main island's settings (see
// Island::HasMainSettings); defined further down.
bool IslandHasMainSettings(const Island* island);

// A time as the clock's format says (see clockFormat), everywhere the island
// shows one. With 12 hours, AM or PM (the regional format's words, or these)
// goes in `marker` when it's drawn apart (smaller, on the pill), otherwise
// after the time.
std::wstring FormatClockTime(const SYSTEMTIME& time,
                             bool seconds,
                             std::wstring* marker = nullptr) {
    WCHAR text[64] = L"";
    const int format = g_settings.clockFormat;
    if (format == 0) {
        GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, seconds ? 0 : TIME_NOSECONDS,
                        &time, nullptr, text, ARRAYSIZE(text));
        return text;
    }
    PCWSTR picture = format == 1 ? (seconds ? L"HH:mm:ss" : L"HH:mm")
                                 : (seconds ? L"h:mm:ss" : L"h:mm");
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &time, picture, text,
                    ARRAYSIZE(text));
    std::wstring result = text;
    if (format == 2) {
        WCHAR designator[16] = L"";
        GetTimeFormatEx(DateLocale(), 0, &time, L"tt", designator,
                        ARRAYSIZE(designator));
        const std::wstring words =
            designator[0] ? designator : time.wHour < 12 ? L"AM" : L"PM";
        if (marker) {
            *marker = words;
        } else {
            result += L" " + words;
        }
    }
    return result;
}

// With 12 hours, the clock's AM or PM (its last word) smaller, like the
// iPhone's.
void SmallClockMarker(IDWriteTextLayout* layout, const std::wstring& text) {
    const size_t space = text.rfind(L' ');
    if (g_settings.clockFormat != 2 || space == std::wstring::npos ||
        space + 1 >= text.size()) {
        return;
    }
    const DWRITE_TEXT_RANGE range{(UINT32)space + 1,
                                  (UINT32)(text.size() - space - 1)};
    FLOAT size = 0;
    layout->GetFontSize(0, &size);
    layout->SetFontSize(size * 0.68f, range);
}

// "14:30", or "All day".
std::wstring EventTimeText(int minute) {
    if (minute < 0) {
        return Tr(L"All day", L"Dia todo");
    }
    SYSTEMTIME time{2000, 1, 0, 1, (WORD)(minute / 60), (WORD)(minute % 60)};
    return FormatClockTime(time, false);
}

// What's on the clipboard added to a text being typed (on one line, up to
// `limit` characters).
void PasteText(HWND hwnd, std::wstring* text, size_t limit) {
    if (!OpenClipboard(hwnd)) {
        return;
    }
    if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
        if (auto pasted = (PCWSTR)GlobalLock(data)) {
            const PCWSTR end = pasted + GlobalSize(data) / sizeof(WCHAR);
            for (PCWSTR p = pasted; p < end && *p && text->size() < limit;
                 p++) {
                if (*p >= 0x20 && *p != L'\t') {
                    *text += *p;
                }
            }
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
}

// A task with a day, as the calendar shows it (islandCalendarTasks); read
// from the tasks (see TasksWithDates, SetTaskDone), which come further down.
struct TaskDay {
    long long id;
    // The day it is due, yyyymmdd.
    int due;
    bool done;
    std::wstring title;
    // Its own color (0xRRGGBB, #7776), or -1 for none.
    int color = -1;
};
std::vector<TaskDay> TasksWithDates();
void SetTaskDone(long long id, bool done);
// How long a ticked task's circle takes to fill.
constexpr double kTaskTickSeconds = 0.28;
// The check's ink on a task's own color (0xRRGGBB): dark on the light
// ones (yellow), white on the others.
D2D1_COLOR_F TaskCheckInk(int rgb, float alpha) {
    float parts[3];
    CustomColorParts(rgb, parts);
    return Luminance(parts[0], parts[1], parts[2]) > 0.6f
               ? D2D1::ColorF(0.1f, 0.1f, 0.1f, alpha)
               : D2D1::ColorF(1, 1, 1, alpha);
}
constexpr WCHAR kGlyphCheck = 0xE73E;
constexpr WCHAR kGlyphBack = 0xE72B;
constexpr WCHAR kGlyphClose = 0xE711;

// The week's first day in Windows' settings (0 Sunday, as wDayOfWeek), read
// each time (a change shows at once).
int LocaleFirstDay() {
    WCHAR text[4] = L"6";
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IFIRSTDAYOFWEEK, text,
                    ARRAYSIZE(text));
    // (LOCALE_IFIRSTDAYOFWEEK: 0 is Monday.)
    return (_wtoi(text) + 1) % 7;
}

// The days of the week before a month's first, in its first week.
int MonthLead(int year, int month) {
    return (DayOfWeek(year, month, 1) - LocaleFirstDay() + 7) % 7;
}

// A month's six weeks, a cell (`index`, 0 to 41) at a time: its day, in the
// month, or (`inMonth` false) in the one before or after.
int MonthCellDay(int index,
                 int lead,
                 int days,
                 int previousDays,
                 bool* inMonth) {
    int day = index - lead + 1;
    *inMonth = true;
    if (day < 1) {
        day += previousDays;
        *inMonth = false;
    } else if (day > days) {
        day -= days;
        *inMonth = false;
    }
    return day;
}

