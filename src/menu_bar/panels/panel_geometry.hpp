#pragma once
LONG Panel::CaptionHeight() const {
    return m_windowed ? MulDiv(kCaptionHeight, m_windowDpi, 96) : 0;
}

void Panel::DrawCaption(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush) {
    const float scale = m_windowDpi / 96.0f;
    if (!m_captionFormat || m_captionDpi != m_windowDpi) {
        m_captionDpi = m_windowDpi;
        m_captionFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       12 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
    }
    if (!m_captionFormat) {
        return;
    }
    const float height = (float)CaptionHeight();
    const float dim = m_windowActive ? 1.0f : 0.5f;
    const float left = std::round(16 * scale);
    const float icon = std::round(16 * scale);
    const float iconTop = std::round((height - icon) / 2);
    if (!m_captionLogo || m_captionLogo->GetSize().width != icon) {
        m_captionLogo = nullptr;
        if (auto canvas = IconCanvas(target, (int)icon)) {
            canvas->BeginDraw();
            canvas->Clear(D2D1::ColorF(0, 0, 0, 0));
            DrawModLogo(canvas.get(), {0, 0, icon, icon});
            if (SUCCEEDED(canvas->EndDraw())) {
                canvas->GetBitmap(m_captionLogo.put());
            }
        }
    }
    if (m_captionLogo) {
        target->DrawBitmap(m_captionLogo.get(),
                           {left, iconTop, left + icon, iconTop + icon},
                           m_windowActive ? 1.0f : 0.6f);
    }
    WCHAR title[128];
    const int length = GetWindowText(m_hwnd, title, ARRAYSIZE(title));
    // (Up to Windows' caption buttons.)
    RECT client{};
    GetClientRect(m_hwnd, &client);
    brush->SetColor(Fg(0.85f * dim));
    target->DrawText(title, (UINT32)std::max(length, 0),
                     m_captionFormat.get(),
                     {left + icon + std::round(12 * scale), 0,
                      (float)client.right - std::round(160 * scale), height},
                     brush);
}

void Panel::OpenWindowed(float size, PCWSTR title) {
    if (!m_hwnd) {
        return;
    }
    SetWindowText(m_hwnd, title);
    m_windowSize = size;
    // Like Windows' Settings, a little wider for the island's preview and
    // taller so most tabs need no scrolling: about 1440 x 980, up to most of
    // the work area.
    if (!m_windowPlaced) {
        m_windowPlaced = true;
        const HMONITOR here = MonitorFromWindow(IslandWindow(m_owner),
                                                MONITOR_DEFAULTTONEAREST);
        MONITORINFO monitor{sizeof(monitor)};
        GetMonitorInfo(here, &monitor);
        const float scale = MonitorDpi(here) / 96.0f * size;
        const RECT& work = monitor.rcWork;
        const int width = std::min((int)std::round(1440 * scale),
                                   (int)((work.right - work.left) * 0.92f));
        const int height = std::min((int)std::round(980 * scale),
                                    (int)((work.bottom - work.top) * 0.94f));
        const int left = work.left + (work.right - work.left - width) / 2;
        const int top = work.top + (work.bottom - work.top - height) / 2;
        // Onto that monitor first (made on the default one, it gets that
        // monitor's scale there, WM_DPICHANGED resizing it), then its size,
        // already in that scale: not scaled twice.
        SetWindowPos(m_hwnd, nullptr, left, top, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        SetWindowPos(m_hwnd, nullptr, left, top, width, height,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
    // Its own monitor's scale (where it was put back after a restart too),
    // never one carried over.
    m_windowDpi = GetDpiForWindow(m_hwnd);
    m_scale = m_windowDpi / 96.0f * m_windowSize;
    TakeMonitor(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST));
    m_scrollSpot = -1;
    Prepare(m_scale);
    OnOpen();
    m_target = m_open = m_openX = 1;
    m_contentsIn = 1;
    ShowWindow(m_hwnd, IsIconic(m_hwnd) ? SW_RESTORE : SW_SHOW);
    SetForegroundWindow(m_hwnd);
    Render();
    StartIslandAnimation();
}

void Panel::Destroy() {
    OnDestroy();
    m_captionLogo = nullptr;
    // (Faísca's paints for its targets let go with them, the Vice theme's
    // neon's too.)
    ForgetPetPaint(m_windowTarget.get());
    ForgetPetPaint(m_canvas.target.get());
    m_viceNeon = {};
    m_windowTarget = nullptr;
    m_windowBrush = nullptr;
    m_liquid.Destroy();
    if (m_hwnd) {
        SetWindowLongPtr(m_hwnd, GWLP_USERDATA, 0);
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    for (HICON& icon : m_windowIcons) {
        if (icon) {
            DestroyIcon(icon);
            icon = nullptr;
        }
    }
    m_canvas.Destroy();
}

// A text format of the panels and the games: one line, centered up and down,
// ending with "..." when too long; `font` as UiFont gave it.
winrt::com_ptr<IDWriteTextFormat> MakeUiTextFormat(
    IDWriteFactory* dwrite,
    PCWSTR font,
    DWRITE_FONT_WEIGHT weight,
    float size,
    DWRITE_TEXT_ALIGNMENT alignment) {
    winrt::com_ptr<IDWriteTextFormat> format;
    if (SUCCEEDED(dwrite->CreateTextFormat(
            font, nullptr, weight, DWRITE_FONT_STYLE_NORMAL, UiStretch(font),
            size, L"", format.put()))) {
        format->SetTextAlignment(alignment);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        // Too long texts end with "...".
        const DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER,
                                       0, 0};
        winrt::com_ptr<IDWriteInlineObject> ellipsis;
        dwrite->CreateEllipsisTrimmingSign(format.get(), ellipsis.put());
        format->SetTrimming(&trimming, ellipsis.get());
    }
    return format;
}

winrt::com_ptr<IDWriteTextFormat> Panel::MakeFormat(
    PCWSTR family,
    DWRITE_FONT_WEIGHT weight,
    float size,
    DWRITE_TEXT_ALIGNMENT alignment) {
    return MakeUiTextFormat(m_dwrite, UiFont(family), weight, size, alignment);
}

void Panel::Open(POINT anchor,
                 float scale,
                 D2D1_RECT_F source,
                 bool fromPill,
                 bool behind) {
    if (!m_hwnd) {
        return;
    }
    m_scrollSpot = -1;
    m_scrollBarHover = nullptr;
    m_source = source;
    m_fromPill = fromPill;
    // Out of the pill, it grows out of the pill's body from behind the
    // island (its window right under the island's), and closes back behind
    // it; stretched to the pill's width, if chosen.
    m_underIsland = behind || fromPill;
    m_minWidth = fromPill && g_settings.islandPanelsFollow
                     ? source.right - source.left
                     : 0;
    // Where it opens, first: its layout depends on the room there.
    m_anchor = anchor;
    TakeMonitor(MonitorFromPoint(anchor, MONITOR_DEFAULTTONEAREST));
    m_scale = FitScale(scale);
    // (Clicks go to it again; see Close.)
    SetWindowLongPtr(m_hwnd, GWL_EXSTYLE,
                     GetWindowLongPtr(m_hwnd, GWL_EXSTYLE) & ~WS_EX_TRANSPARENT);
    // (At the scale it opens at: maybe less than the island's.)
    Prepare(m_scale);
    OnOpen();

    // Closed (not still closing): starts from the island part, at its size.
    if (m_open <= 0.01 && m_openX <= 0.01) {
        m_open = m_openX = 0;
        m_velocity = m_velocityX = 0;
        m_shownCenter = CenterWanted();
        m_centerVelocity = 0;
        m_shownWidth = std::max((float)m_size.cx, m_minWidth);
        m_panelScroll.Reset();
        m_shownHeight = ShownHeight();
        m_widthVelocity = m_heightVelocity = 0;
        m_heightDelay = m_fromPill ? kPanelHeightDelay : 0;
    }

    m_target = 1;
    // Under the island: shown see-through until it's back under it (coming
    // to the front puts it over the island for a moment, which showed as the
    // pill blinking empty).
    m_placing = m_underIsland;
    Render();
    SetWindowPos(m_hwnd, ZOrderPlace(), 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW |
                     (g_panelOpenQuiet ? SWP_NOACTIVATE : 0));
    if (!g_panelOpenQuiet) {
        SetForegroundWindow(m_hwnd);
    }
    if (m_underIsland) {
        SetWindowPos(m_hwnd, ZOrderPlace(), 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        m_placing = false;
        Render();
    }
    StartIslandAnimation();
}

void Panel::MoveTo(POINT anchor, D2D1_RECT_F source) {
    if (!m_hwnd || m_target <= 0) {
        return;
    }
    m_anchor = anchor;
    m_source = source;
    if (m_fromPill && g_settings.islandPanelsFollow) {
        m_minWidth = source.right - source.left;
    }
    // (The springs take it there, see Render.)
    StartIslandAnimation();
}

void Panel::Rescale(float scale) {
    scale = FitScale(scale);
    if (!m_hwnd || m_target <= 0 || scale == m_scale) {
        return;
    }
    m_scale = scale;
    // (The springs take it to its new size, see Render.)
    Prepare(scale);
    StartIslandAnimation();
}

void Panel::Reformat() {
    if (!m_hwnd || m_target <= 0) {
        return;
    }
    Prepare(m_scale);
    StartIslandAnimation();
}

// Whether the mouse is on the window.
bool CursorInWindow(HWND hwnd) {
    POINT cursor;
    RECT rect{};
    return GetCursorPos(&cursor) && GetWindowRect(hwnd, &rect) &&
           PtInRect(&rect, cursor);
}

// Whether the focus went to another window with nobody clicking outside the
// panel: no mouse button down and the mouse on it (not a window of its own).
bool Panel::FocusTakenWithoutClick() const {
    if (m_windowed || MouseButtonsHeld()) {
        return false;
    }
    return CursorInWindow(m_hwnd);
}

// The panel left open without the focus (see kPanelKeptTimerId): closed once
// the mouse has been off it a moment; the watch ends when it closed
// meanwhile.
void Panel::KeptTick() {
    if (!m_keptWithoutFocus || !IsOpen()) {
        m_keptWithoutFocus = false;
        KillTimer(m_hwnd, kPanelKeptTimerId);
        return;
    }
    // (Kept only while the window in front covers the panel's monitor, a
    // game in full screen: Alt+Tab or the Win key to another window closes
    // it.)
    const HMONITOR monitor =
        MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO info{sizeof(info)};
    if (GetMonitorInfo(monitor, &info) &&
        !CoversMonitor(GetAncestor(GetForegroundWindow(), GA_ROOT), monitor,
                       info.rcMonitor)) {
        m_keptWithoutFocus = false;
        KillTimer(m_hwnd, kPanelKeptTimerId);
        Close();
        StartIslandAnimation();
        return;
    }
    if (CursorInWindow(m_hwnd)) {
        m_keptAwaySince = 0;
        return;
    }
    const double now = NowSeconds();
    if (m_keptAwaySince <= 0) {
        m_keptAwaySince = now;
    } else if (now - m_keptAwaySince >= kPanelKeptAwaySeconds) {
        m_keptWithoutFocus = false;
        KillTimer(m_hwnd, kPanelKeptTimerId);
        Close();
        StartIslandAnimation();
    }
}

void Panel::Close() {
    // (A window of its own: hidden at once, kept for the next time.)
    if (m_windowed) {
        if (m_target > 0) {
            m_target = m_open = m_openX = 0;
            OnClose();
            ShowWindow(m_hwnd, SW_HIDE);
        }
        if (GetCapture() == m_hwnd) {
            ReleaseCapture();
        }
        return;
    }
    if (m_target > 0) {
        m_target = 0;
        OnClose();
        // Back behind the island (clicks in it may have brought it over).
        if (m_underIsland) {
            Raise();
        }
        // Clicks go through it while it closes (to the island or what's
        // under it), never to what it showed.
        SetWindowLongPtr(m_hwnd, GWL_EXSTYLE,
                         GetWindowLongPtr(m_hwnd, GWL_EXSTYLE) |
                             WS_EX_TRANSPARENT);
        StartIslandAnimation();
    }
    if (GetCapture() == m_hwnd) {
        ReleaseCapture();
    }
}

// A window that moves draws no more often than this (a little under a 60th
// of a second, so the frames of a 60 Hz screen, a hair early, all pass; a
// faster screen gets every second or third one).
constexpr double kWindowFrameSeconds = 0.0125;

// Whether the next frame of a window that moves is due: `gap` seconds after
// the last one.
bool WindowFrameDue(double now, double last, double gap) {
    return now - last >= gap;
}

// A rect grown by `by` on every side: a layer's bounds around what it holds.
D2D1_RECT_F RectOutset(const D2D1_RECT_F& rect, float by) {
    return {rect.left - by, rect.top - by, rect.right + by, rect.bottom + by};
}

// A rect scaled by `by` around its middle (a button growing in).
D2D1_RECT_F RectScaled(const D2D1_RECT_F& rect, float by) {
    const float middleX = (rect.left + rect.right) / 2;
    const float middleY = (rect.top + rect.bottom) / 2;
    const float halfWidth = (rect.right - rect.left) / 2 * by;
    const float halfHeight = (rect.bottom - rect.top) / 2 * by;
    return {middleX - halfWidth, middleY - halfHeight, middleX + halfWidth,
            middleY + halfHeight};
}

// The window's layers (see Panel::LayerFor): the settings' entries fading,
// the rows with an opacity of their own, and the settings' bubbles and lists
// coming in and going.
constexpr UINT_PTR kLayerEntry = 1;
constexpr UINT_PTR kLayerRow = 2;
constexpr UINT_PTR kLayerPopup = 3;

