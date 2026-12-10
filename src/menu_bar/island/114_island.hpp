#pragma once
// The banner at its point of the screen (islandBannerPlace 1-9: the work
// area's top left to its bottom right, a gap from its edges, not over the
// pill against the same edge), in the island's coordinates. Coming in
// (m_bannerAmount under 1, a little past it as it bounces), from the side it's
// against (the left or the right, the top or the bottom in the middle
// column); the one in the middle grows out of its middle.
D2D1_RECT_F Island::PlacedBannerRect(float width, float height) const {
    const int point = std::clamp(g_settings.islandBannerPlace - 1, 0, 8);
    const int column = point % 3;
    const int row = point / 3;
    const float gap = std::round(16 * m_scale);
    const RECT& work = m_workArea;
    const float left =
        column == 0   ? work.left + gap
        : column == 1 ? std::round((work.left + work.right - width) / 2)
                      : work.right - gap - width;
    float top = row == 0   ? work.top + gap
                : row == 1 ? std::round((work.top + work.bottom - height) / 2)
                           : work.bottom - gap - height;
    if (row == 0 && !AtBottom()) {
        top = std::max(top, m_position.y + m_pill.bottom + gap);
    } else if (row == 2 && AtBottom()) {
        top = std::min(top, m_position.y + m_pill.top - gap - height);
    }
    const float away = 1 - (float)std::clamp(m_bannerAmount, 0.0, 1.08);
    float dx = 0;
    float dy = 0;
    if (column != 1) {
        dx = (column == 0 ? -1 : 1) * (width + gap) * away;
    } else if (row != 1) {
        dy = (row == 0 ? -1 : 1) * (height + gap) * away;
    }
    D2D1_RECT_F rect{left + dx - m_position.x, top + dy - m_position.y,
                     left + dx + width - m_position.x,
                     top + dy + height - m_position.y};
    if (point == 4) {
        const float inX = width * 0.1f * std::max(away, 0.0f);
        const float inY = height * 0.1f * std::max(away, 0.0f);
        rect = {rect.left + inX, rect.top + inY, rect.right - inX,
                rect.bottom - inY};
    }
    return rect;
}

void Island::BannerParts(D2D1_RECT_F* field,
                         D2D1_RECT_F* send,
                         D2D1_RECT_F* open) const {
    const D2D1_RECT_F banner = BannerRect();
    const float inner = std::round(14 * BannerScale());
    const float top = banner.top +
                      std::round(BannerBaseHeight() * BannerScale()) +
                      BannerTextExtra();
    const float height = std::round(32 * BannerScale());
    const float openWidth = std::round(76 * BannerScale());
    *open = {banner.right - inner - openWidth, top, banner.right - inner,
             top + height};
    // Taller with a reply on more lines; its send button at the bottom.
    *field = {banner.left + inner, top,
              open->left - std::round(8 * BannerScale()),
              top + height + BannerReplyExtra()};
    *send = {field->right - height, field->bottom - height, field->right,
             field->bottom};
}

D2D1_RECT_F Island::BannerActionRect(size_t index) const {
    const D2D1_RECT_F banner = BannerRect();
    const float inner = std::round(14 * BannerScale());
    const float gap = std::round(8 * BannerScale());
    const float top = banner.top +
                      std::round(BannerBaseHeight() * BannerScale()) +
                      BannerTextExtra();
    const float height = std::round(32 * BannerScale());
    const float count =
        (float)std::max<size_t>(1, m_banner.reply.actions.size());
    const float width =
        (banner.right - banner.left - inner * 2 - gap * (count - 1)) / count;
    const float left = banner.left + inner + (width + gap) * index;
    return {std::round(left), top, std::round(left + width), top + height};
}

// (Found again only when its title or text change.)
const std::wstring& Island::BannerCode() const {
    const size_t of = std::hash<std::wstring>{}(m_banner.title) * 31 +
                      std::hash<std::wstring>{}(m_banner.fullText) + 1;
    if (of != m_bannerCodeOf) {
        m_bannerCodeOf = of;
        m_bannerCode = FindOneTimeCode(m_banner.title, m_banner.fullText);
    }
    return m_bannerCode;
}

// Where the reply box would be (see BannerParts), one line high.
D2D1_RECT_F Island::BannerCodeRect() const {
    D2D1_RECT_F field, send, open;
    BannerParts(&field, &send, &open);
    return {field.left, field.top, field.right,
            field.top + std::round(32 * BannerScale())};
}

void Island::CopyCode(long long id, const std::wstring& code) {
    if (code.empty() || !m_hwnd) {
        return;
    }
    KillTimer(m_hwnd, kCodeTimerId);
    m_codePending = code;
    m_codePendingId = id;
    m_codeTries = 0;
    m_codeCopiedId = -1;
    TryCopyCode();
}

void Island::TryCopyCode() {
    if (CopyTextToClipboard(m_hwnd, m_codePending, true)) {
        m_codeCopiedId = m_codePendingId;
        m_codePending.clear();
        SetTimer(m_hwnd, kCodeTimerId, kCodeCopiedMs, nullptr);
        StartIslandAnimation();
    } else if (++m_codeTries < kCodeCopyTries) {
        SetTimer(m_hwnd, kCodeTimerId, kCodeRetryMs, nullptr);
    } else {
        m_codePending.clear();
        IslandLog(L"The clipboard stayed busy: a code wasn't copied");
    }
}

float Island::BannerTextExtra() const {
    return (m_bannerTextLines - 1) * std::round(18 * BannerScale()) *
           (float)std::clamp(m_bannerExpand, 0.0, 1.05);
}

float Island::BannerReplyExtra() const {
    return (m_bannerReplyLines - 1) * std::round(17 * BannerScale());
}

// How many lines the banner's text and its reply take, as wide as they're
// shown (measured again only when they change).
void Island::MeasureBanner() {
    const bool content = g_showNotificationContent;
    // As wide as it's shown (see BannerRect).
    const float width =
        g_settings.islandPanelsFollow && !m_vertical && !m_bar &&
                !BannerPlaced()
            ? std::max(std::round(BannerWidthAt(m_scale)),
                       m_pill.right - m_pill.left)
            : std::round(BannerWidthAt(m_scale));
    const bool oneLine = BannerTextScrolls();
    const std::wstring key = (content ? m_banner.fullText : std::wstring()) +
                             L"\n" + m_bannerReplyText + L"\n" +
                             std::to_wstring(width) + L"\n" +
                             std::to_wstring(BannerScale()) +
                             (oneLine ? L"\n1" : L"");
    if (key == m_bannerMeasured) {
        return;
    }
    m_bannerMeasured = key;
    m_bannerTextLines =
        content && !oneLine && !m_banner.fullText.empty()
            ? std::min(3, WrappedLineCount(m_dwrite.get(),
                                           m_bannerTextFormat.get(),
                                           m_banner.fullText,
                                           width -
                                               std::round(86 * BannerScale()),
                                           std::round(18 * BannerScale())))
            : 1;
    // A new line just started counts (the caret goes there).
    const std::wstring reply =
        m_bannerReplyText +
        (!m_bannerReplyText.empty() && m_bannerReplyText.back() == L'\n'
             ? L" "
             : L"");
    m_bannerReplyLines =
        reply.empty()
            ? 1
            : std::min(5, WrappedLineCount(m_dwrite.get(),
                                           m_bannerTextFormat.get(), reply,
                                           width -
                                               std::round(156 * BannerScale()),
                                           std::round(17 * BannerScale())));
}

D2D1_RECT_F Island::BannerCloseRect() const {
    const D2D1_RECT_F banner = BannerRect();
    const float size = std::round(20 * BannerScale());
    // (A compact notice, a capsule: in the middle of its round end.)
    const float inner =
        ActivityLayout() == 2
            ? std::round((kActivityNoticeHeight * BannerScale() - size) / 2)
            : std::round(12 * BannerScale());
    return {banner.right - inner - size, banner.top + inner,
            banner.right - inner, banner.top + inner + size};
}

D2D1_RECT_F Island::EdgeLineRect(float length, float thickness) const {
    if (m_vertical) {
        const float middle = (m_pill.top + m_pill.bottom) / 2;
        const float left = m_sideLeft ? 0 : (float)m_size.cx - thickness;
        return {left, middle - length / 2, left + thickness,
                middle + length / 2};
    }
    const float middle = LineMiddle(length);
    const float top = AtBottom() ? (float)m_size.cy - thickness : 0;
    return {middle - length / 2, top, middle + length / 2, top + thickness};
}

// The middle of the minimized line, or of something `width` wide on it (the
// small pill taking its place, the strip that brings it back), along the top
// or bottom: the pill's middle, but on a notch at a screen's corner it stays
// near that corner as the notch grows with what it shows (#7359), as long as
// it fits in the notch.
float Island::LineMiddle(float width) const {
    const float middle = (m_pill.left + m_pill.right) / 2;
    const float room = std::round(kLineCornerRoom * m_scale);
    const float toCorner =
        std::max(room + std::round(kLineHoverWidth * m_scale) / 2,
                 room + width / 2);
    if (m_notch == 0) {
        return std::min(middle, m_pill.left + toCorner);
    }
    if (m_notch == 2) {
        return std::max(middle, m_pill.right - toCorner);
    }
    return middle;
}

bool Island::MinimizableAt(const IslandPlace& place) const {
    if (m_bar) {
        return false;
    }
    if (place.y < 0.001 || place.y > 0.999) {
        return true;
    }
    return g_settings.islandVerticalSides &&
           (place.x < 0.001 || place.x > 0.999);
}

D2D1_RECT_F Island::BannerMinimizeRect() const {
    const D2D1_RECT_F close = BannerCloseRect();
    const float gap = std::round(6 * BannerScale());
    const float size = close.right - close.left;
    return {close.left - gap - size, close.top, close.left - gap,
            close.bottom};
}

// Typing a reply: the island takes the keyboard, and the banner stays until
// clicking somewhere else.
void Island::StartBannerTyping() {
    if (m_bannerTyping || !BannerCanReply()) {
        return;
    }
    m_bannerTyping = true;
    // What was typed before a call, an alarm or a reminder took the pill.
    m_bannerReplyText = std::move(m_banner.draft);
    m_banner.draft.clear();
    m_bannerEdit.Reset();
    m_bannerEdit.caret = m_bannerReplyText.size();
    KillTimer(m_hwnd, kBannerTimerId);
    SetWindowLongPtr(m_hwnd, GWL_EXSTYLE,
                     GetWindowLongPtr(m_hwnd, GWL_EXSTYLE) & ~WS_EX_NOACTIVATE);
    SetForegroundWindow(m_hwnd);
    SetFocus(m_hwnd);
    StartAnimating();
    Render(true);
}

void Island::EndBannerTyping() {
    if (!m_bannerTyping) {
        return;
    }
    m_bannerTyping = false;
    m_bannerReplyText.clear();
    m_bannerEdit.Reset();
    SetWindowLongPtr(m_hwnd, GWL_EXSTYLE,
                     GetWindowLongPtr(m_hwnd, GWL_EXSTYLE) | WS_EX_NOACTIVATE);
    StartAnimating();
    // The notifications that came meanwhile show now, one by one.
    if (!m_waitingToasts.empty()) {
        SetTimer(m_hwnd, kBannerNextTimerId, kBannerNextMs, nullptr);
    }
}

void Island::SendBannerReply() {
    if (m_bannerReplyText.empty()) {
        return;
    }
    const bool sent =
        ActivateToast(m_banner.appId, m_banner.reply.arguments,
                      m_banner.reply.activationType, m_banner.reply.inputId,
                      m_bannerReplyText);
    IslandLog(L"Reply from the pill: %s", sent ? L"sent" : L"no activator");
    EndBannerTyping();
    HideBanner();
}

// Typing in the reply box: Enter sends, Escape cancels, Ctrl+V pastes.
bool Island::OnBannerChar(WCHAR c) {
    if (!m_bannerTyping) {
        return false;
    }
    constexpr size_t kMaxReply = 2000;
    // Enter sends; Shift+Enter starts a new line.
    if (c == L'\r' && GetKeyState(VK_SHIFT) >= 0) {
        SendBannerReply();
    } else if (c == 0x1B) {
        EndBannerTyping();
        HideBanner();
    } else {
        EditTextChar(m_bannerReplyText, m_bannerEdit,
                     c == L'\r' ? L'\n' : c, kMaxReply, m_hwnd);
    }
    Render(true);
    return true;
}

// The calendar reminders among `toasts` that can't show now: one line each
// with why (#6156).
void NoteHeldReminders(const std::vector<IslandToast>& toasts, PCWSTR why) {
    for (const auto& toast : toasts) {
        if (toast.reminder) {
            IslandLog(L"Reminder held back: %s", why);
        }
    }
}

// Defined further down.
bool AppShowsBanners(const std::wstring& appId);
bool WindowsShowsBanners();
void NoteToastsSeen(const std::vector<IslandToast>& toasts);

