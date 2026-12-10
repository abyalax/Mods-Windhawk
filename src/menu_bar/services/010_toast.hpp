#pragma once
// Whether notifications show their title and text (on the island), or only
// their app. Switched in the island's notifications, and remembered.
std::atomic<bool> g_showNotificationContent{true};
// New notifications in the pill (instead of the Windows banner), and also
// with the pill minimized. Their settings, switched in the island too.
std::atomic<bool> g_bannerEnabled{true};
std::atomic<bool> g_bannerWhenMinimized{false};
// The islands that show new notifications (chosen in the Monitors section,
// with islands on all monitors): the main one unless turned off
// ("notifyMainIsland"), and other monitors' ones by their device
// ("notifyScreens", one a line). Calls, alarms and reminders stay on the
// main island (it rings them and takes Windows' banner over for their
// buttons).
bool g_notifyMain = true;
std::vector<std::wstring> g_notifyScreens;
void SetNotificationScreen(const std::wstring& device, bool on);

// What a notification offers besides its text: opening it (its own
// arguments, for the app to open the right place, like a chat), and a reply
// box with the button that sends it (like messaging apps' notifications).
struct ToastReply {
    std::wstring launch;
    // How it opens ("protocol": `launch` is a link to open).
    std::wstring launchType;
    std::wstring inputId;
    std::wstring placeholder;
    // The button that sends the reply.
    std::wstring arguments;
    std::wstring activationType;
    std::wstring label;
    // Its other buttons that the island can press too (shown on a call, an
    // alarm or a reminder, see IslandToast::urgent, and in the list): the
    // app's own, a link, or Windows' "Snooze" and "Dismiss".
    struct Action {
        std::wstring label;
        std::wstring arguments;
        std::wstring activationType;
    };
    std::vector<Action> actions;
    // Windows' own notification (like Nearby sharing's) with buttons the
    // island can't press (Windows runs them): its banner stays, and a
    // click opens Windows' notification center, where they work.
    bool windowsButtons = false;
    bool CanReply() const { return !inputId.empty() && !arguments.empty(); }
};

// Defined further down.
ToastReply ParseToastReply(const std::wstring& appId,
                           const char* xml,
                           int size);

// A new notification, for the island to show (see Island::ShowBanner).
struct IslandToast {
    std::wstring appId;
    // Its ID in the notification database (0 for the island's own, like a
    // calendar reminder), and when it came there (its ArrivalTime).
    long long id = 0;
    long long arrival = 0;
    std::wstring title;
    std::wstring text;
    // With its own lines (see SplitToastTexts).
    std::wstring fullText;
    ToastReply reply;
    // Stays until closed or clicked (a reminder).
    bool sticky = false;
    // The picture replacing the app's icon (like a contact's photo), as a
    // file, and whether it's cut round.
    std::wstring image;
    bool imageCircle = false;
    // A picture on the web, downloaded (see islandWebPictures).
    std::vector<BYTE> imageData;
    // A call, an alarm or a reminder (its scenario). Usually Windows' banner
    // shows it, with its buttons; with the island's own notifications, the
    // pill shows it first, ahead of the others (see Island::ShowBanner).
    bool urgent = false;
    // Its sound (its <audio> element): a Windows sound
    // ("ms-winsoundevent:..."), a file in its app's package ("ms-appx:///"),
    // "silent", or empty for the usual one; and whether it repeats (a call
    // ringing, an alarm).
    std::wstring sound;
    bool loop = false;
    // A reply being typed when a call, an alarm or a reminder took the pill:
    // kept for when it shows again.
    std::wstring draft;
    // The island's own about a drive plugged in: the drive, opened when it's
    // clicked (see Island::OnDeviceChange).
    std::wstring openPath;
    // A status notice (see Island::ShowStatusNotice): its glyph in a circle
    // of its color (0xRRGGBB).
    WCHAR glyph = 0;
    int glyphColor = 0;
    // How long a status notice stays (ms), 0 for the usual time.
    UINT shownMs = 0;
    // A calendar reminder (see Island::ShowReminder): marked to tell in the
    // log why one is held back (#6156).
    bool reminder = false;
    // A song change notice (see Island::ShowSongNotice): a click opens
    // What's playing.
    bool song = false;
    // Live activities (islandLiveActivities): the kind of a status notice
    // (a NoticeKind, 0 for none: the usual layout), and, for an activity's
    // card on the pill, which one (an ActivityCard, 0 for none).
    int noticeKind = 0;
    int card = 0;
};
SRWLOCK g_islandToastsLock = SRWLOCK_INIT;
std::vector<IslandToast> g_islandToasts;
// A notification of the island's own, for the island to show (any thread).
void QueueIslandToast(IslandToast toast) {
    AcquireSRWLockExclusive(&g_islandToastsLock);
    g_islandToasts.push_back(std::move(toast));
    ReleaseSRWLockExclusive(&g_islandToastsLock);
}
// The notifications as they came, kept for when their app takes them out of
// Windows' list itself (like Discord) while its taskbar button still counts
// them: they stay in the island's list as long as that count does (see
// NotificationPanel::MergeKeptToasts). With when they were kept.
struct KeptToast {
    IslandToast toast;
    double since;
};
SRWLOCK g_keptToastsLock = SRWLOCK_INIT;
std::vector<KeptToast> g_keptToasts;
// Tells the island there are new ones.
constexpr UINT WM_APP_TOAST = WM_APP + 52;
// Tells the island the notification center changed (some may be gone).
constexpr UINT WM_APP_TOASTS_CHANGED = WM_APP + 56;

// Defined further down.
std::vector<std::wstring> ToastTexts(const char* xml, int size);

// A toast's texts as shown: the title and the text on one line each, and the
// text with its own lines (a line per <text>, and the message's), for when
// it opens on more lines.
void SplitToastTexts(const std::vector<std::wstring>& texts,
                     std::wstring* title,
                     std::wstring* text,
                     std::wstring* fullText) {
    auto oneLine = [](std::wstring line) {
        std::replace(line.begin(), line.end(), L'\n', L' ');
        return line;
    };
    if (!texts.empty()) {
        *title = oneLine(texts[0]);
    }
    for (size_t i = 1; i < texts.size(); i++) {
        *fullText += (i > 1 ? L"\n" : L"") + texts[i];
    }
    *text = oneLine(*fullText);
}

// One-time codes in notifications (islandCopyCodes, see FindOneTimeCode): the
// words that name one, in lower case, a whole word or also inside a longer
// one (like German's "Bestätigungscode"); the codes that aren't one-time
// codes, named right before or after the word (a postal code, a bar code, an
// error's, a discount's); a price's signs and words; and how far from the
// word the code may be (characters).
struct CodeWord {
    PCWSTR word;
    bool whole;
};
constexpr CodeWord kCodeWords[] = {
    {L"code", false},         {L"código", false},       {L"codigo", false},
    {L"verification", false}, {L"one-time", false},     {L"one time", false},
    {L"otp", true},           {L"pin", true},           {L"tan", true},
    {L"2fa", true},           {L"verify", true},        {L"senha", true},
    {L"clave", true},         {L"contraseña", true},    {L"verificação", false},
    {L"verificacao", false},  {L"verificación", false}, {L"код", false},
    {L"пароль", false},       {L"пин", true},           {L"mã", true},
    {L"xác minh", false},     {L"xác thực", false},     {L"验证码", false},
    {L"驗證碼", false},       {L"校验码", false},       {L"动态码", false},
    {L"动态密码", false},     {L"确认码", false},       {L"安全码", false},
    {L"コード", false},       {L"認証", false},         {L"確認番号", false},
    {L"暗証番号", false},     {L"ワンタイム", false},   {L"パスコード", false},
};
constexpr PCWSTR kNotCodeBefore[] = {
    L"bar",    L"post",  L"zip",      L"area",   L"postal", L"promo",
    L"country", L"qr",   L"error",    L"status", L"dress",  L"source",
    L"discount", L"coupon", L"промо", L"штрих"};
constexpr PCWSTR kNotCodeAfter[] = {L" de barras", L" postal", L"-postal"};
constexpr WCHAR kCodeCurrencySigns[] = L"$€£¥₽₫₩₹¢฿₺";
constexpr PCWSTR kCodeCurrencyWords[] = {L"usd", L"eur", L"brl", L"vnd",
                                         L"rub", L"руб", L"đ",   L"円",
                                         L"元",  L"块"};
constexpr size_t kCodeWordReach = 40;

// A letter of a script written with spaces between its words (Latin, Greek,
// Cyrillic, Vietnamese): a code is never part of a word. (It may touch
// Chinese or Japanese ones, written without spaces.)
bool CodeWordLetter(WCHAR c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') ||
           (c >= 0xC0 && c <= 0x24F && c != 0xD7 && c != 0xF7) ||
           (c >= 0x370 && c <= 0x52F) || (c >= 0x1E00 && c <= 0x1EFF);
}

// A digit's value (as typed or full width), -1 for anything else.
int CodeDigit(WCHAR c) {
    if (c >= L'0' && c <= L'9') {
        return c - L'0';
    }
    return c >= 0xFF10 && c <= 0xFF19 ? c - 0xFF10 : -1;
}

bool CodeCharIn(WCHAR c, PCWSTR set) {
    return c != 0 && wcschr(set, c) != nullptr;
}

// Whether `lower` ends with `word` at `end`.
bool CodeTextBefore(const std::wstring& lower, size_t end, PCWSTR word) {
    const size_t length = wcslen(word);
    return end >= length && lower.compare(end - length, length, word) == 0;
}

// A one-time code in a notification's title or text (islandCopyCodes), or
// nothing: 4 to 8 digits, alone or in two or three groups of the same size
// split by a space or a dash ("123 456", "12-34-56"), at most kCodeWordReach
// characters from a word that names one (code, PIN, OTP, código, 验证码, код,
// コード, mã...). Not part of a word or of a longer number, a phone number, a
// price, a date, a time, a number inside a link or after "#"; a year (like
// 2026) only when there's nothing else. Comes back as its digits.
std::wstring FindOneTimeCode(const std::wstring& title,
                             const std::wstring& text) {
    const std::wstring all = title + L"\n" + text;
    std::wstring lower = all;
    CharLowerBuffW(lower.data(), (DWORD)lower.size());
    const size_t n = all.size();
    // Where the words are.
    std::vector<std::pair<size_t, size_t>> words;
    for (const CodeWord& entry : kCodeWords) {
        const size_t length = wcslen(entry.word);
        for (size_t at = lower.find(entry.word); at != std::wstring::npos;
             at = lower.find(entry.word, at + 1)) {
            const size_t end = at + length;
            if (entry.whole &&
                ((at > 0 && CodeWordLetter(lower[at - 1])) ||
                 (end < n && CodeWordLetter(lower[end])))) {
                continue;
            }
            // (Right before it, or with a space or a dash between.)
            size_t start = at;
            if (start > 0 && (lower[start - 1] == L' ' ||
                              lower[start - 1] == L'-')) {
                start--;
            }
            const bool other =
                std::any_of(std::begin(kNotCodeBefore),
                            std::end(kNotCodeBefore),
                            [&](PCWSTR word) {
                                return CodeTextBefore(lower, start, word);
                            }) ||
                std::any_of(std::begin(kNotCodeAfter), std::end(kNotCodeAfter),
                            [&](PCWSTR word) {
                                return lower.compare(end, wcslen(word),
                                                     word) == 0;
                            });
            if (!other) {
                words.push_back({at, end});
            }
        }
    }
    if (words.empty()) {
        return {};
    }
    std::wstring best;
    size_t bestScore = std::wstring::npos;
    for (size_t i = 0; i < n; i++) {
        if (CodeDigit(all[i]) < 0 || (i > 0 && CodeDigit(all[i - 1]) >= 0)) {
            continue;
        }
        // Its digits, maybe in groups split by a space or a dash (the same
        // each time; a group of one digit isn't joined).
        const size_t start = i;
        std::wstring digits;
        std::vector<size_t> groups;
        WCHAR split = 0;
        size_t end = i;
        for (;;) {
            size_t k = end;
            while (k < n && CodeDigit(all[k]) >= 0) {
                digits += (WCHAR)(L'0' + CodeDigit(all[k]));
                k++;
            }
            groups.push_back(k - end);
            end = k;
            size_t next = k + 1;
            while (next < n && CodeDigit(all[next]) >= 0) {
                next++;
            }
            const bool joins =
                k < n && CodeCharIn(all[k], L" -\u00A0") &&
                (split == 0 || all[k] == split) && next - (k + 1) >= 2;
            if (!joins) {
                break;
            }
            split = all[k];
            end = k + 1;
        }
        i = end - 1;
        bool fine = digits.size() >= 4 && digits.size() <= 8 &&
                    groups.size() <= 3;
        for (size_t group : groups) {
            fine = fine && (groups.size() == 1 ||
                            (group == groups[0] && group >= 2));
        }
        // Part of a word, of a decimal or a longer number, a time, a date, a
        // path, an order's number, a phone's, an address.
        const WCHAR prior = start > 0 ? all[start - 1] : L' ';
        const bool digitBefore = start > 1 && CodeDigit(all[start - 2]) >= 0;
        const WCHAR following = end < n ? all[end] : L' ';
        const bool digitAfter = end + 1 < n && CodeDigit(all[end + 1]) >= 0;
        if (CodeWordLetter(prior) || CodeWordLetter(following) ||
            CodeCharIn(prior,L"#№+/\\=&_@") ||
            CodeCharIn(following, L"/\\%@_") ||
            (CodeCharIn(prior, L".,:-") && digitBefore) ||
            (CodeCharIn(following, L".,:-") && digitAfter)) {
            fine = false;
        }
        // A price: its sign before or after (a space between), or its word
        // after.
        const size_t left = start > 0 && all[start - 1] == L' ' ? start - 1
                                                               : start;
        const size_t right = end < n && all[end] == L' ' ? end + 1 : end;
        if ((left > 0 && CodeCharIn(all[left - 1], kCodeCurrencySigns)) ||
            (right < n && CodeCharIn(all[right], kCodeCurrencySigns)) ||
            std::any_of(std::begin(kCodeCurrencyWords),
                        std::end(kCodeCurrencyWords), [&](PCWSTR word) {
                            const size_t length = wcslen(word);
                            return lower.compare(right, length, word) == 0 &&
                                   (right + length >= n ||
                                    !CodeWordLetter(lower[right + length]));
                        })) {
            fine = false;
        }
        // Inside a link or an e-mail address (its piece of text between
        // spaces, or Chinese and Japanese characters).
        size_t from = start;
        while (from > 0 && !iswspace(all[from - 1]) && all[from - 1] < 0x3000) {
            from--;
        }
        size_t to = end;
        while (to < n && !iswspace(all[to]) && all[to] < 0x3000) {
            to++;
        }
        const std::wstring piece = lower.substr(from, to - from);
        if (piece.find(L"://") != std::wstring::npos ||
            piece.find(L"www.") != std::wstring::npos ||
            piece.find(L'@') != std::wstring::npos) {
            fine = false;
        }
        if (!fine) {
            continue;
        }
        size_t distance = std::wstring::npos;
        for (const auto& [wordStart, wordEnd] : words) {
            distance = std::min(distance, start >= wordEnd ? start - wordEnd
                                          : wordStart >= end
                                              ? wordStart - end
                                              : 0);
        }
        if (distance > kCodeWordReach) {
            continue;
        }
        const bool year = digits.size() == 4 && groups.size() == 1 &&
                          (digits.starts_with(L"19") ||
                           digits.starts_with(L"20"));
        const size_t score = distance + (year ? 1000 : 0);
        if (score < bestScore) {
            bestScore = score;
            best = digits;
        }
    }
    return best;
}
bool ToastImage(const std::wstring& appId,
                const char* xml,
                int size,
                std::wstring* path,
                bool* circle);
bool DownloadPicture(const std::wstring& url, std::vector<BYTE>* data);
bool PackageGoesOnline(const std::wstring& appId);
std::wstring ToastSound(const char* xml, int size);
bool ToastSoundLoops(const char* xml, int size);
bool IsUrgentToast(const char* xml, int size);
std::wstring PackageFolder(const std::wstring& appId);
void StartToastShortcutsRead();
void WaitForToastShortcutsRead();

