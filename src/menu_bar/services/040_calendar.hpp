#pragma once
// A link or a path as typed or pasted (quotes and spaces around it gone,
// webcal:// read as https://, a Google Calendar page's link as its iCal
// address); nothing when it's neither an https link nor a file's path on a
// drive.
std::wstring AgendaSource(std::wstring text) {
    const size_t start = text.find_first_not_of(L" \t\"'");
    if (start == std::wstring::npos) {
        return {};
    }
    text = text.substr(start, text.find_last_not_of(L" \t\"'") - start + 1);
    if (_wcsnicmp(text.c_str(), L"webcal://", 9) == 0) {
        text = L"https://" + text.substr(9);
    }
    const bool link =
        _wcsnicmp(text.c_str(), L"https://", 8) == 0 && text.size() > 8;
    if (link) {
        text = L"https://" + text.substr(8);
        if (const std::wstring google = GooglePublicIcs(text);
            !google.empty()) {
            text = google;
        }
    }
    // (A drive's path: not a network share's, which would connect to the
    // computer named with the user's sign-in, nor a device's.)
    const bool path = text.size() > 3 && iswalpha(text[0]) && text[1] == L':' &&
                      (text[2] == L'\\' || text[2] == L'/');
    return (link || path) && text.size() <= kMaxAgendaSource ? text
                                                             : std::wstring();
}

// What an agenda is called before it's read: its link's host, or its
// file's name.
std::wstring AgendaShortName(const std::wstring& source) {
    if (source.starts_with(L"https://")) {
        const size_t end = source.find(L'/', 8);
        return source.substr(8, end == std::wstring::npos ? end : end - 8);
    }
    const size_t slash = source.find_last_of(L"\\/");
    return slash == std::wstring::npos ? source : source.substr(slash + 1);
}

// A color for a new agenda: the first one none has.
int NextAgendaColor(const std::vector<Agenda>& agendas) {
    for (const int color : kAgendaColors) {
        if (std::none_of(
                agendas.begin(), agendas.end(),
                [&](const Agenda& agenda) { return agenda.color == color; })) {
            return color;
        }
    }
    return kAgendaColors[agendas.size() % std::size(kAgendaColors)];
}

// (Under the lock, exclusive.)
void IndexAgendaDays() {
    g_agendaDays.clear();
    for (const auto& agenda : g_agendas) {
        for (const auto& event : agenda.events) {
            g_agendaDays.try_emplace(
                event.year * 10000 + event.month * 100 + event.day,
                agenda.color);
        }
    }
}

// The calendar's agendas: the ones added in it (value "agendas": a line
// each, "u", its color and its source, tab-separated), then the settings'
// ones (whose colors "s" lines keep). Read as the calendar opens: what's
// already read stays.
void LoadAgendas() {
    const std::wstring value = GetWholeStringValue(L"agendas", 32 * 1024);
    std::vector<Agenda> wanted;
    std::vector<std::pair<std::wstring, int>> settingsColors;
    auto known = [&](const std::wstring& source) {
        return std::any_of(
            wanted.begin(), wanted.end(),
            [&](const Agenda& agenda) { return agenda.source == source; });
    };
    for (PCWSTR line = value.data(); *line;) {
        PCWSTR end = wcschr(line, L'\n');
        const std::wstring text =
            end ? std::wstring(line, end) : std::wstring(line);
        line = end ? end + 1 : line + wcslen(line);
        const size_t tab = text.find(L'\t');
        const size_t second =
            tab == std::wstring::npos ? tab : text.find(L'\t', tab + 1);
        if (second == std::wstring::npos) {
            continue;
        }
        const int color =
            (int)wcstoul(text.substr(tab + 1, second - tab - 1).c_str(),
                         nullptr, 16) &
            0xFFFFFF;
        const std::wstring source = AgendaSource(text.substr(second + 1));
        if (source.empty()) {
            continue;
        }
        if (text[0] == L's') {
            settingsColors.push_back({source, color});
        } else if (!known(source) && wanted.size() < kMaxAgendas) {
            Agenda agenda;
            agenda.source = source;
            agenda.color = color;
            wanted.push_back(std::move(agenda));
        }
    }
    for (const auto& source : g_calendarIcs) {
        if (known(source) || wanted.size() >= kMaxAgendas) {
            continue;
        }
        Agenda agenda;
        agenda.source = source;
        agenda.fromSettings = true;
        agenda.color = -1;
        for (const auto& [kept, color] : settingsColors) {
            if (kept == source) {
                agenda.color = color;
            }
        }
        if (agenda.color < 0) {
            agenda.color = NextAgendaColor(wanted);
        }
        wanted.push_back(std::move(agenda));
    }
    AcquireSRWLockExclusive(&g_agendasLock);
    for (auto& agenda : wanted) {
        for (auto& old : g_agendas) {
            if (old.source == agenda.source) {
                agenda.name = std::move(old.name);
                agenda.events = std::move(old.events);
                agenda.read = old.read;
                agenda.failed = old.failed;
                agenda.notIcs = old.notIcs;
                agenda.reading = old.reading;
                agenda.readAt = old.readAt;
                break;
            }
        }
    }
    g_agendas = std::move(wanted);
    IndexAgendaDays();
    ReleaseSRWLockExclusive(&g_agendasLock);
}

void SaveAgendas() {
    std::wstring value;
    AcquireSRWLockShared(&g_agendasLock);
    for (const auto& agenda : g_agendas) {
        WCHAR color[8];
        swprintf_s(color, L"%06X", agenda.color & 0xFFFFFF);
        value += std::wstring(agenda.fromSettings ? L"s\t" : L"u\t") + color +
                 L"\t" + agenda.source + L"\n";
    }
    ReleaseSRWLockShared(&g_agendasLock);
    SetStoredString(L"agendas", value.c_str());
}

// The color of a day with agenda events, if it has some.
bool AgendaDayColor(int year, int month, int day, int* color) {
    AcquireSRWLockShared(&g_agendasLock);
    const auto it = g_agendaDays.find(year * 10000 + month * 100 + day);
    const bool found = it != g_agendaDays.end();
    if (found) {
        *color = it->second;
    }
    ReleaseSRWLockShared(&g_agendasLock);
    return found;
}

// A day's agenda events: the whole-day ones, then by time.
std::vector<AgendaItem> AgendaEventsOn(int year, int month, int day) {
    std::vector<AgendaItem> items;
    AcquireSRWLockShared(&g_agendasLock);
    for (const auto& agenda : g_agendas) {
        for (const auto& event : agenda.events) {
            if (event.year == year && event.month == month &&
                event.day == day) {
                items.push_back({event, agenda.color});
            }
        }
    }
    ReleaseSRWLockShared(&g_agendasLock);
    // (At the same time in the order found: pointers into `items` sorted,
    // the address breaking the tie.)
    std::vector<AgendaItem*> order;
    order.reserve(items.size());
    for (AgendaItem& item : items) {
        order.push_back(&item);
    }
    std::sort(order.begin(), order.end(),
              [](const AgendaItem* a, const AgendaItem* b) {
                  return a->event.minute != b->event.minute
                             ? a->event.minute < b->event.minute
                             : a < b;
              });
    std::vector<AgendaItem> sorted;
    sorted.reserve(items.size());
    for (AgendaItem* item : order) {
        sorted.push_back(std::move(*item));
    }
    return sorted;
}

// The next `count` agenda events from now (today's whole-day ones too); the
// same one in two agendas counts once.
std::vector<AgendaItem> UpcomingAgendaEvents(size_t count) {
    SYSTEMTIME now;
    GetLocalTime(&now);
    const int today = now.wYear * 10000 + now.wMonth * 100 + now.wDay;
    const int minute = now.wHour * 60 + now.wMinute;
    auto day = [](const AgendaEvent& event) {
        return event.year * 10000 + event.month * 100 + event.day;
    };
    struct Candidate {
        const AgendaEvent* event;
        int color;
    };
    auto earlier = [&](const Candidate& a, const Candidate& b) {
        const int dayA = day(*a.event);
        const int dayB = day(*b.event);
        if (dayA != dayB) {
            return dayA < dayB;
        }
        if (a.event->minute != b.event->minute) {
            return a.event->minute < b.event->minute;
        }
        return a.event->title < b.event->title;
    };
    std::vector<AgendaItem> upcoming;
    AcquireSRWLockShared(&g_agendasLock);
    std::vector<Candidate> candidates;
    for (const auto& agenda : g_agendas) {
        for (const auto& event : agenda.events) {
            const int on = day(event);
            if (on > today ||
                (on == today && (event.minute < 0 || event.minute >= minute))) {
                candidates.push_back({&event, agenda.color});
            }
        }
    }
    const size_t kept = std::min(candidates.size(), count * 3);
    std::partial_sort(candidates.begin(), candidates.begin() + kept,
                      candidates.end(), earlier);
    for (size_t i = 0; i < kept && upcoming.size() < count; i++) {
        if (i && !earlier(candidates[i - 1], candidates[i])) {
            continue;
        }
        upcoming.push_back({*candidates[i].event, candidates[i].color});
    }
    ReleaseSRWLockShared(&g_agendasLock);
    return upcoming;
}

// A day as a number, to count days with (days since 1601; 0 for none).
int DayNumber(int year, int month, int day) {
    SYSTEMTIME time{(WORD)year, (WORD)month, 0, (WORD)day};
    FILETIME file;
    if (year < 1601 || year > 30000 || !SystemTimeToFileTime(&time, &file)) {
        return 0;
    }
    return (int)((((ULONGLONG)file.dwHighDateTime << 32) | file.dwLowDateTime) /
                 (24ULL * 60 * 60 * 10000000));
}

void DayFromNumber(int number, int* year, int* month, int* day) {
    const ULONGLONG ticks = (ULONGLONG)number * 24 * 60 * 60 * 10000000;
    const FILETIME file{(DWORD)ticks, (DWORD)(ticks >> 32)};
    SYSTEMTIME time{};
    FileTimeToSystemTime(&file, &time);
    *year = time.wYear;
    *month = time.wMonth;
    *day = time.wDay;
}

// 0 is Sunday (1601 started on a Monday).
int NumberWeekday(int number) {
    return (number + 1) % 7;
}

// A day number and a minute in UTC as local ones.
void UtcToLocal(int* number, int* minute) {
    int year;
    int month;
    int day;
    DayFromNumber(*number, &year, &month, &day);
    SYSTEMTIME utc{(WORD)year, (WORD)month,          0,
                   (WORD)day,  (WORD)(*minute / 60), (WORD)(*minute % 60)};
    SYSTEMTIME local;
    if (SystemTimeToTzSpecificLocalTime(nullptr, &utc, &local)) {
        *number = DayNumber(local.wYear, local.wMonth, local.wDay);
        *minute = local.wHour * 60 + local.wMinute;
    }
}

// An iCalendar date ("20261012") or time ("20261012T143000", in UTC with a
// "Z" at its end), as a day number and minute (-1 for a date): a time in
// UTC turned into a local one, or kept in UTC when `utc` is given (and set:
// a rule's days are counted in UTC then).
bool ParseIcsTime(const std::wstring& value,
                  int* number,
                  int* minute,
                  bool* utc = nullptr) {
    int year = 0;
    int month = 0;
    int day = 0;
    if (value.size() < 8 ||
        swscanf_s(value.c_str(), L"%4d%2d%2d", &year, &month, &day) != 3) {
        return false;
    }
    *minute = -1;
    if (value.size() >= 13 && value[8] == L'T') {
        int hour = 0;
        int minutes = 0;
        if (swscanf_s(value.c_str() + 9, L"%2d%2d", &hour, &minutes) != 2 ||
            hour < 0 || hour > 23 || minutes < 0 || minutes > 59) {
            return false;
        }
        *minute = hour * 60 + minutes;
    }
    *number = DayNumber(year, month, day);
    if (!*number) {
        return false;
    }
    if (*minute >= 0 && value.size() >= 16 && towupper(value[15]) == L'Z') {
        if (utc) {
            *utc = true;
        } else {
            UtcToLocal(number, minute);
        }
    }
    return true;
}

// A text with its escapes ("\," "\;" "\n"), on one line.
std::wstring UnescapeIcsText(const std::wstring& text) {
    std::wstring result;
    for (size_t i = 0; i < text.size() && result.size() < 200; i++) {
        if (text[i] == L'\\' && i + 1 < text.size()) {
            const WCHAR next = text[++i];
            result += next == L'n' || next == L'N' ? L' ' : next;
        } else if (text[i] >= 0x20) {
            result += text[i];
        }
    }
    return result;
}

// A repeating event's rule (RRULE): what the island understands of it.
struct IcsRule {
    // 1 daily, 2 weekly, 3 monthly, 4 yearly.
    int frequency = 0;
    int interval = 1;
    int count = 0;
    // The last day (a day number), or 0; its minute (-1 with only a date),
    // and whether they're still in UTC.
    int until = 0;
    int untilMinute = -1;
    bool untilUtc = false;
    // BYDAY: which one in the month (0 for each one, from the end when
    // negative) and the weekday (0 for Sunday).
    std::vector<std::pair<int, int>> days;
    std::vector<int> monthDays;
    std::vector<int> months;
    int position = 0;
};

// The first `length` characters of `text` in upper case (a property's or a
// rule's name).
std::wstring IcsKey(const std::wstring& text, size_t length) {
    std::wstring key = text.substr(0, length);
    for (auto& c : key) {
        c = towupper(c);
    }
    return key;
}

// (`utc`: the event's days aren't local ones, so its last day stays in UTC, see
// ParseIcsTime. Its lists are bounded and without repeats: a file from the web
// can say anything.)
bool ParseIcsRule(const std::wstring& text, IcsRule* rule, bool utc = false) {
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find(L';', at);
        if (end == std::wstring::npos) {
            end = text.size();
        }
        const std::wstring part = text.substr(at, end - at);
        at = end + 1;
        const size_t equals = part.find(L'=');
        if (equals == std::wstring::npos) {
            continue;
        }
        const std::wstring key = IcsKey(part, equals);
        const std::wstring value = part.substr(equals + 1);
        std::vector<std::wstring> items;
        constexpr size_t kMaxRuleItems = 400;
        for (size_t from = 0;
             from <= value.size() && items.size() < kMaxRuleItems;) {
            size_t comma = value.find(L',', from);
            if (comma == std::wstring::npos) {
                comma = value.size();
            }
            items.push_back(value.substr(from, comma - from));
            from = comma + 1;
        }
        if (key == L"FREQ") {
            static constexpr PCWSTR kFrequencies[] = {L"DAILY", L"WEEKLY",
                                                      L"MONTHLY", L"YEARLY"};
            for (int i = 0; i < 4; i++) {
                if (_wcsicmp(value.c_str(), kFrequencies[i]) == 0) {
                    rule->frequency = i + 1;
                }
            }
        } else if (key == L"INTERVAL") {
            rule->interval = std::clamp(_wtoi(value.c_str()), 1, 1000);
        } else if (key == L"COUNT") {
            rule->count = std::clamp(_wtoi(value.c_str()), 0, 100000);
        } else if (key == L"UNTIL") {
            bool inUtc = false;
            if (!ParseIcsTime(value, &rule->until, &rule->untilMinute,
                              utc ? &inUtc : nullptr)) {
                rule->until = 0;
            }
            rule->untilUtc = inUtc;
        } else if (key == L"BYDAY") {
            static constexpr PCWSTR kWeekdays[] = {L"SU", L"MO", L"TU", L"WE",
                                                   L"TH", L"FR", L"SA"};
            for (const auto& item : items) {
                if (item.size() < 2) {
                    continue;
                }
                const std::wstring name = item.substr(item.size() - 2);
                // (Which one in a month or a year: at most the 53rd.)
                const int nth =
                    item.size() > 2
                        ? _wtoi(item.substr(0, item.size() - 2).c_str())
                        : 0;
                if (nth < -53 || nth > 53) {
                    continue;
                }
                for (int weekday = 0; weekday < 7; weekday++) {
                    const std::pair<int, int> entry{nth, weekday};
                    if (_wcsicmp(name.c_str(), kWeekdays[weekday]) == 0 &&
                        rule->days.size() < 35 &&
                        std::find(rule->days.begin(), rule->days.end(),
                                  entry) == rule->days.end()) {
                        rule->days.push_back(entry);
                    }
                }
            }
        } else if (key == L"BYMONTHDAY") {
            for (const auto& item : items) {
                const int day = _wtoi(item.c_str());
                if (day && day >= -31 && day <= 31 &&
                    std::find(rule->monthDays.begin(), rule->monthDays.end(),
                              day) == rule->monthDays.end()) {
                    rule->monthDays.push_back(day);
                }
            }
        } else if (key == L"BYMONTH") {
            for (const auto& item : items) {
                const int month = _wtoi(item.c_str());
                if (month >= 1 && month <= 12 &&
                    std::find(rule->months.begin(), rule->months.end(),
                              month) == rule->months.end()) {
                    rule->months.push_back(month);
                }
            }
        } else if (key == L"BYSETPOS") {
            rule->position = std::clamp(_wtoi(value.c_str()), -366, 366);
        }
    }
    return rule->frequency != 0;
}

// The days a monthly or yearly rule picks in a month (day numbers, sorted):
// its days of the month, its weekdays (each one, or the nth one), the days
// that are both (with both: BYDAY limits BYMONTHDAY, RFC 5545), or the
// event's own day.
std::vector<int> IcsMonthDays(const IcsRule& rule,
                              int year,
                              int month,
                              int ownDay) {
    std::vector<int> days;
    const int first = DayNumber(year, month, 1);
    if (!first) {
        return days;
    }
    const int count = DaysInMonth(year, month);
    std::vector<int> monthDays;
    for (const int day : rule.monthDays) {
        const int one = day > 0 ? day : count + day + 1;
        if (one >= 1 && one <= count) {
            monthDays.push_back(first + one - 1);
        }
    }
    if (!rule.monthDays.empty() && rule.days.empty()) {
        days = std::move(monthDays);
    } else if (!rule.days.empty()) {
        for (const auto& [nth, weekday] : rule.days) {
            std::vector<int> all;
            for (int day = first + (weekday - NumberWeekday(first) + 7) % 7;
                 day < first + count; day += 7) {
                all.push_back(day);
            }
            if (nth == 0) {
                days.insert(days.end(), all.begin(), all.end());
            } else if (nth > 0 && nth <= (int)all.size()) {
                days.push_back(all[nth - 1]);
            } else if (nth < 0 && -nth <= (int)all.size()) {
                days.push_back(all[(int)all.size() + nth]);
            }
        }
        if (!rule.monthDays.empty()) {
            std::vector<int> both;
            for (const int day : monthDays) {
                if (std::find(days.begin(), days.end(), day) != days.end()) {
                    both.push_back(day);
                }
            }
            days = std::move(both);
        }
    } else if (ownDay <= count) {
        days.push_back(first + ownDay - 1);
    }
    std::sort(days.begin(), days.end());
    days.erase(std::unique(days.begin(), days.end()), days.end());
    if (rule.position && !days.empty()) {
        const int index = rule.position > 0 ? rule.position - 1
                                            : (int)days.size() + rule.position;
        const int one =
            index >= 0 && index < (int)days.size() ? days[index] : 0;
        days.clear();
        if (one) {
            days.push_back(one);
        }
    }
    return days;
}

// A time zone an event's times are in (its TZID): one of Windows', or the
// rules its file gives for it.
struct IcsZone {
    bool windows = false;
    DYNAMIC_TIME_ZONE_INFORMATION dynamic{};
    TIME_ZONE_INFORMATION rules{};
};

SYSTEMTIME IcsSystemTime(int number, int minute) {
    int year;
    int month;
    int day;
    DayFromNumber(number, &year, &month, &day);
    return SYSTEMTIME{(WORD)year, (WORD)month,         0,
                      (WORD)day,  (WORD)(minute / 60), (WORD)(minute % 60)};
}

// A day number and a minute in a zone as UTC ones (as they were if it can't).
void IcsZoneToUtc(const IcsZone& zone, int* number, int* minute) {
    const SYSTEMTIME local = IcsSystemTime(*number, *minute);
    SYSTEMTIME utc;
    if (zone.windows
            ? TzSpecificLocalTimeToSystemTimeEx(&zone.dynamic, &local, &utc)
            : TzSpecificLocalTimeToSystemTime(&zone.rules, &local, &utc)) {
        *number = DayNumber(utc.wYear, utc.wMonth, utc.wDay);
        *minute = utc.wHour * 60 + utc.wMinute;
    }
}

// The other way round.
void UtcToIcsZone(const IcsZone& zone, int* number, int* minute) {
    const SYSTEMTIME utc = IcsSystemTime(*number, *minute);
    SYSTEMTIME local;
    if (zone.windows
            ? SystemTimeToTzSpecificLocalTimeEx(&zone.dynamic, &utc, &local)
            : SystemTimeToTzSpecificLocalTime(&zone.rules, &utc, &local)) {
        *number = DayNumber(local.wYear, local.wMonth, local.wDay);
        *minute = local.wHour * 60 + local.wMinute;
    }
}

// A change of offset in a file's VTIMEZONE (a STANDARD or a DAYLIGHT part).
struct IcsZoneChange {
    bool valid = false;
    // Its offset from UTC, in minutes.
    int offset = 0;
    // When it first happened (a day number and a minute).
    int start = 0;
    int minute = -1;
    std::wstring rule;
};

// An offset as written ("+0100", "-0330"), in minutes.
bool ParseIcsOffset(const std::wstring& value, int* minutes) {
    if (value.size() < 5 || (value[0] != L'+' && value[0] != L'-')) {
        return false;
    }
    int hours = 0;
    int rest = 0;
    if (swscanf_s(value.c_str() + 1, L"%2d%2d", &hours, &rest) != 2 ||
        hours < 0 || hours > 14 || rest < 0 || rest > 59) {
        return false;
    }
    *minutes = (value[0] == L'-' ? -1 : 1) * (hours * 60 + rest);
    return true;
}

// A change that happens every year, on the nth weekday of a month, as Windows
// keeps those (wDay 5 for the last one). Others can't be kept that way.
bool IcsYearlyChange(const IcsZoneChange& change, SYSTEMTIME* date) {
    IcsRule rule;
    if (change.minute < 0 || !ParseIcsRule(change.rule, &rule) ||
        rule.frequency != 4 || rule.months.size() != 1 ||
        rule.days.size() != 1) {
        return false;
    }
    const auto [nth, weekday] = rule.days[0];
    if (nth == 0 || nth < -1) {
        return false;
    }
    *date = {};
    date->wMonth = (WORD)rule.months[0];
    date->wDayOfWeek = (WORD)weekday;
    date->wDay = (WORD)(nth < 0 ? 5 : std::min(nth, 5));
    date->wHour = (WORD)(change.minute / 60);
    date->wMinute = (WORD)(change.minute % 60);
    return true;
}

// A VTIMEZONE as Windows keeps a zone: with its two yearly changes, or at its
// newest offset when it doesn't have them.
bool IcsZoneRules(const IcsZoneChange& standard,
                  const IcsZoneChange& daylight,
                  TIME_ZONE_INFORMATION* zone) {
    *zone = {};
    if (standard.valid && daylight.valid &&
        IcsYearlyChange(standard, &zone->StandardDate) &&
        IcsYearlyChange(daylight, &zone->DaylightDate)) {
        zone->Bias = -standard.offset;
        zone->DaylightBias = standard.offset - daylight.offset;
        return true;
    }
    zone->StandardDate = {};
    zone->DaylightDate = {};
    const IcsZoneChange& newest =
        !standard.valid || (daylight.valid && daylight.start > standard.start)
            ? daylight
            : standard;
    zone->Bias = -newest.offset;
    return newest.valid;
}

// Where a line's value starts ("NAME;PARAMETERS:VALUE"; a colon in quotes is a
// parameter's), or npos.
size_t IcsLineColon(const std::wstring& line) {
    bool quoted = false;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == L'"') {
            quoted = !quoted;
        } else if (line[i] == L':' && !quoted) {
            return i;
        }
    }
    return std::wstring::npos;
}

// The most time zones a calendar's times are looked up in, and the longest
// name: a file from the web can say anything.
constexpr size_t kMaxIcsZones = 64;
constexpr size_t kMaxIcsZoneName = 128;

// The zones a file describes (VTIMEZONE), by their TZID. A zone can have many
// changes over the years: its newest of each kind counts.
using IcsZoneDescriptions =
    std::vector<std::pair<std::wstring, TIME_ZONE_INFORMATION>>;
IcsZoneDescriptions ReadIcsZones(const std::vector<std::wstring>& lines) {
    IcsZoneDescriptions zones;
    std::wstring id;
    IcsZoneChange changes[2];
    IcsZoneChange change;
    bool inZone = false;
    // The part being read: 0 STANDARD, 1 DAYLIGHT, -1 none.
    int kind = -1;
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
        const bool opens = key == L"BEGIN";
        const bool closes = key == L"END";
        if (!inZone) {
            if (opens && _wcsicmp(value.c_str(), L"VTIMEZONE") == 0) {
                inZone = true;
                kind = -1;
                id.clear();
                changes[0] = {};
                changes[1] = {};
            }
            continue;
        }
        if (opens) {
            kind = _wcsicmp(value.c_str(), L"STANDARD") == 0   ? 0
                   : _wcsicmp(value.c_str(), L"DAYLIGHT") == 0 ? 1
                                                               : -1;
            change = {};
        } else if (closes && _wcsicmp(value.c_str(), L"VTIMEZONE") == 0) {
            inZone = false;
            TIME_ZONE_INFORMATION zone;
            if (!id.empty() && zones.size() < kMaxIcsZones &&
                IcsZoneRules(changes[0], changes[1], &zone)) {
                // (The first of a name counts.)
                bool known = false;
                for (const auto& entry : zones) {
                    known = known || entry.first == id;
                }
                if (!known) {
                    zones.emplace_back(id, zone);
                }
            }
        } else if (closes) {
            if (kind >= 0 && change.valid &&
                change.start >= changes[kind].start) {
                changes[kind] = change;
            }
            kind = -1;
        } else if (kind < 0) {
            if (key == L"TZID") {
                id = value.substr(0, kMaxIcsZoneName);
            }
        } else if (key == L"TZOFFSETTO") {
            change.valid = ParseIcsOffset(value, &change.offset);
        } else if (key == L"DTSTART") {
            // (Outlook's "16010101T030000" is before any day number: only its
            // hour counts, kept by ParseIcsTime.)
            if (!ParseIcsTime(value, &change.start, &change.minute)) {
                change.start = 0;
            }
        } else if (key == L"RRULE") {
            change.rule = value;
        }
    }
    return zones;
}

// One of Windows' time zones by its name ("W. Europe Standard Time").
bool FindWindowsZone(const std::wstring& name,
                     DYNAMIC_TIME_ZONE_INFORMATION* zone) {
    for (DWORD i = 0; EnumDynamicTimeZoneInformation(i, zone) == ERROR_SUCCESS;
         i++) {
        if (_wcsicmp(zone->TimeZoneKeyName, name.c_str()) == 0) {
            return true;
        }
    }
    return false;
}

// Windows' name for an IANA one ("America/New_York"), by Windows' own ICU
// (from Windows 10 1903 on; without it, none).
std::wstring WindowsZoneOfIana(const std::wstring& name) {
    HMODULE icu =
        LoadLibraryExW(L"icu.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!icu) {
        return {};
    }
    using GetWindowsId_t = int(__cdecl*)(const WCHAR*, int, WCHAR*, int, int*);
    const auto getWindowsId =
        (GetWindowsId_t)GetProcAddress(icu, "ucal_getWindowsTimeZoneID");
    std::wstring result;
    if (getWindowsId) {
        WCHAR windows[128];
        // (ICU's status: above 0 is a failure.)
        int status = 0;
        const int length =
            getWindowsId(name.c_str(), (int)name.size(), windows,
                         ARRAYSIZE(windows), &status);
        if (status <= 0 && length > 0 && length < (int)ARRAYSIZE(windows)) {
            result.assign(windows, length);
        }
    }
    FreeLibrary(icu);
    return result;
}

// The zone of a TZID: Windows' name (Outlook's), an IANA one (Apple's and most
// others'), or what the file itself says of it (a zone Outlook made its own,
// "(UTC+01:00) Amsterdam, Berlin..."). Without any, its times stay as they are
// written, as local ones: one zone never fails the whole file.
std::optional<IcsZone> FindIcsZone(const std::wstring& id,
                                   const IcsZoneDescriptions& described) {
    IcsZone zone;
    // (Outlook's name for UTC, "tzone://Microsoft/Utc".)
    constexpr std::wstring_view kMicrosoft = L"tzone://Microsoft/";
    const std::wstring name =
        _wcsnicmp(id.c_str(), kMicrosoft.data(), kMicrosoft.size()) == 0
            ? id.substr(kMicrosoft.size())
            : id;
    if (FindWindowsZone(name, &zone.dynamic)) {
        zone.windows = true;
        return zone;
    }
    if (const std::wstring windows = WindowsZoneOfIana(name);
        !windows.empty() && FindWindowsZone(windows, &zone.dynamic)) {
        zone.windows = true;
        return zone;
    }
    for (const auto& entry : described) {
        if (entry.first == id) {
            zone.rules = entry.second;
            return zone;
        }
    }
    IslandLog(L"Agenda: time zone '%s' not known, taken as local", id.c_str());
    return std::nullopt;
}

