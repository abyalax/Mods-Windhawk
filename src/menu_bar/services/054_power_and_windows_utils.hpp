#pragma once
void RunPowerAction(PowerAction action, HWND window) {
    constexpr DWORD kReason = SHTDN_REASON_MAJOR_OTHER |
                              SHTDN_REASON_MINOR_OTHER |
                              SHTDN_REASON_FLAG_PLANNED;
    switch (action) {
        case PowerAction::Lock:
            LockWorkStation();
            break;
        case PowerAction::Sleep:
        case PowerAction::Hibernate: {
            // Returns once the PC wakes up (the island has nothing to do
            // meanwhile).
            const bool hibernate = action == PowerAction::Hibernate;
            EnableShutdownPrivilege();
            using SetSuspendState_t =
                BOOLEAN(WINAPI*)(BOOLEAN, BOOLEAN, BOOLEAN);
            bool slept = false;
            DWORD error = ERROR_PROC_NOT_FOUND;
            // Modern Standby: no SetSuspendState (it would hibernate), the
            // screen off below.
            const bool canSuspend = hibernate || HasClassicSleep();
            if (!canSuspend) {
                error = ERROR_NOT_SUPPORTED;
            } else if (HMODULE powrprof = Powrprof()) {
                if (auto suspend = (SetSuspendState_t)GetProcAddress(
                        powrprof, "SetSuspendState")) {
                    slept = suspend(hibernate, FALSE, FALSE) != FALSE;
                    error = GetLastError();
                }
            }
            if (!slept && hibernate) {
                IslandLog(L"SetSuspendState (hibernate) failed (%u)", error);
            } else if (!slept) {
                // PCs with Modern Standby don't sleep that way: turning the
                // screen off is what puts them to sleep.
                IslandLog(L"Sleep: no S1-S3 or SetSuspendState failed (%u), "
                          L"turning the screen off",
                          error);
                DefWindowProc(window, WM_SYSCOMMAND, SC_MONITORPOWER, 2);
            }
            break;
        }
        case PowerAction::Restart:
        case PowerAction::ShutDown:
        case PowerAction::SignOut: {
            const bool signOut = action == PowerAction::SignOut;
            const UINT flags =
                action == PowerAction::Restart ? EWX_REBOOT
                : signOut ? EWX_LOGOFF
                          : EWX_SHUTDOWN | EWX_POWEROFF |
                                (IsFastStartupOn() ? EWX_HYBRID_SHUTDOWN : 0);
            if (!signOut) {
                EnableShutdownPrivilege();
            }
            if (!ExitWindowsEx(flags, signOut ? 0 : kReason)) {
                IslandLog(L"ExitWindowsEx failed: %u", GetLastError());
            }
            break;
        }
        case PowerAction::UpdateRestart:
        case PowerAction::UpdateShutDown: {
            // Like the Start menu's: the updates installed as Windows
            // restarts or shuts down (a full shutdown, as they need), the
            // apps asked to close as usual. Without it, the plain action;
            // with other accounts signed in, nothing, and a notice.
            const bool restart = action == PowerAction::UpdateRestart;
            EnableShutdownPrivilege();
            const DWORD error = InitiateShutdownW(
                nullptr, nullptr, 0,
                SHUTDOWN_INSTALL_UPDATES |
                    (restart ? SHUTDOWN_RESTART : SHUTDOWN_POWEROFF),
                SHTDN_REASON_MAJOR_OPERATINGSYSTEM |
                    SHTDN_REASON_MINOR_UPGRADE | SHTDN_REASON_FLAG_PLANNED);
            if (error == ERROR_SHUTDOWN_USERS_LOGGED_ON) {
                // (Windows installs them only with the others signed out, or
                // forced out as Start warns: their work isn't lost here.)
                IslandLog(L"InitiateShutdown with updates: other accounts "
                          L"signed in");
                ShowIslandNotice(
                    0xE716, 0xFF9F0A,
                    Tr(L"Other people are signed in",
                       L"Outras pessoas estão conectadas"),
                    Tr(L"Installing updates needs them signed out first. "
                       L"Restart and Shut down still work",
                       L"Para instalar as atualizações, elas precisam sair "
                       L"antes. Reiniciar e Desligar continuam funcionando"));
            } else if (error != ERROR_SUCCESS) {
                IslandLog(L"InitiateShutdown with updates failed: %u", error);
                RunPowerAction(
                    restart ? PowerAction::Restart : PowerAction::ShutDown,
                    window);
            }
            break;
        }
        case PowerAction::Count:
            break;
    }
}

// A short text in capitals, as the language it is written in writes them:
// the island's for its own texts (the Vice theme's pause menu and its
// WASTED), the dates' for the clock (see DateLocale).
std::wstring CapitalsOf(PCWSTR text, PCWSTR locale = TextLocale()) {
    const int length = (int)wcslen(text);
    const DWORD flags = LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING;
    const int needed = LCMapStringEx(locale, flags, text, length, nullptr, 0,
                                     nullptr, nullptr, 0);
    if (needed <= 0) {
        return text;
    }
    std::wstring capitals(needed, L'\0');
    if (LCMapStringEx(locale, flags, text, length, capitals.data(), needed,
                      nullptr, nullptr, 0) != needed) {
        return text;
    }
    return capitals;
}

// A pill text in capitals while the Vice theme is chosen (like its neon bar's
// texts), as it is otherwise; the same string is measured and drawn.
std::wstring ViceCaps(const std::wstring& text,
                      PCWSTR locale = TextLocale()) {
    return ViceThemeOn() ? CapitalsOf(text.c_str(), locale) : text;
}

// The Vice theme's Wasted (kept in English: players know it so).
PCWSTR WastedText() {
    return Tr(L"Wasted", L"Wasted");
}

// The Vice theme's Wasted, the pause menu's last row: every screen fades to
// gray, a big red WASTED comes in over the main one, then the PC shuts down
// the menu's way (RunPowerAction). Esc, any key or a click stops it: it
// fades away and nothing happens. Two windows of the island's thread: the
// veil over the whole desktop (one gray that Windows fades), which takes the
// keyboard and the mouse, and the word over it, drawn only while it moves.
class WastedScreen {
   public:
    // `owner`: the menu's window (for RunPowerAction).
    void Show(ID2D1Factory* factory, IDWriteFactory* dwrite, HWND owner);
    // Gone at once, with all it made (also when the island goes away).
    void Destroy();

   private:
    static LRESULT CALLBACK VeilProc(HWND hWnd,
                                     UINT msg,
                                     WPARAM wParam,
                                     LPARAM lParam,
                                     UINT_PTR,
                                     DWORD_PTR data);
    // The word laid out for the main monitor (false if it can't be).
    bool MakeWord(IDWriteFactory* dwrite);
    // Shows the moment it's at: true while something still moves.
    bool Frame();
    // Esc, a key or a click: no shutdown, it fades away.
    void Stop();

    static constexpr UINT_PTR kFrameTimer = 1;
    static constexpr UINT_PTR kShutDownTimer = 2;
    static constexpr UINT kFrameMs = 15;
    HWND m_owner = nullptr;
    HWND m_veil = nullptr;
    HWND m_word = nullptr;
    LayeredCanvas m_canvas;
    // Made with its first frame, for the canvas' target.
    winrt::com_ptr<ID2D1SolidColorBrush> m_brush;
    winrt::com_ptr<IDWriteTextLayout> m_layout;
    // The word's window (on the main monitor), where the word is drawn in
    // it, and its outline's width.
    POINT m_wordAt{};
    SIZE m_wordSize{};
    D2D1_POINT_2F m_wordOrigin{};
    float m_edge = 0;
    double m_start = 0;
    // When it was stopped (0: it wasn't), and whether it shows without
    // animations (all at once).
    double m_stopped = 0;
    bool m_still = false;
};

void WastedScreen::Show(ID2D1Factory* factory,
                        IDWriteFactory* dwrite,
                        HWND owner) {
    if (m_veil) {
        return;
    }
    m_owner = owner;
    m_start = NowSeconds();
    m_stopped = 0;
    // The veil over every monitor: not a full-screen app to Windows (see the
    // wallpaper's transition).
    m_veil = CreateWindowEx(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                            kPanelClassName, L"", WS_POPUP,
                            GetSystemMetrics(SM_XVIRTUALSCREEN),
                            GetSystemMetrics(SM_YVIRTUALSCREEN),
                            GetSystemMetrics(SM_CXVIRTUALSCREEN),
                            GetSystemMetrics(SM_CYVIRTUALSCREEN), nullptr,
                            nullptr, g_module, nullptr);
    if (!m_veil || !SetWindowSubclass(m_veil, VeilProc, 0, (DWORD_PTR)this) ||
        !SetTimer(m_veil, kShutDownTimer, 4200, nullptr)) {
        // (Nothing to show it on: the shutdown chosen, as the menu's.)
        IslandLog(L"Wasted: its screen failed (%u)", GetLastError());
        Destroy();
        RunPowerAction(PowerAction::ShutDown, owner);
        return;
    }
    SetProp(m_veil, L"NonRudeHWND", (HANDLE)TRUE);
    SetLayeredWindowAttributes(m_veil, 0, 0, LWA_ALPHA);
    // The word over it, the mouse going through. (Drawn only for it: a
    // failure loses a frame, it never starts the island over.)
    m_word = CreateWindowEx(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
                                WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                            kPanelClassName, L"", WS_POPUP, 0, 0, 0, 0,
                            nullptr, nullptr, g_module, nullptr);
    m_canvas.tellsLostDevice = false;
    if (!m_word || !factory || !dwrite || !m_canvas.Create(factory) ||
        !MakeWord(dwrite)) {
        m_layout = nullptr;
    }
    // In front of everything, with the keyboard (Esc), its gray painted
    // before it shows.
    ShowWindow(m_veil, SW_SHOW);
    UpdateWindow(m_veil);
    SetForegroundWindow(m_veil);
    m_still = AnimationLevel() >= 2 ||
              !SetTimer(m_veil, kFrameTimer, kFrameMs, nullptr);
    Frame();
}

bool WastedScreen::MakeWord(IDWriteFactory* dwrite) {
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfo(MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY),
                        &monitor)) {
        return false;
    }
    const RECT& screen = monitor.rcMonitor;
    // Its capitals about a seventh of the screen's height, bold and
    // condensed.
    const float size = std::round((screen.bottom - screen.top) / 5.0f);
    const std::wstring word = CapitalsOf(WastedText());
    winrt::com_ptr<IDWriteTextFormat> format;
    DWRITE_TEXT_METRICS metrics{};
    DWRITE_LINE_METRICS line{};
    UINT32 lines = 0;
    if (size < 1 ||
        FAILED(dwrite->CreateTextFormat(
            kViceFont, nullptr, DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_CONDENSED, size, L"",
            format.put())) ||
        FAILED(dwrite->CreateTextLayout(word.c_str(), (UINT32)word.size(),
                                        format.get(), 100000, 100000,
                                        m_layout.put())) ||
        FAILED(m_layout->GetMetrics(&metrics)) ||
        FAILED(m_layout->GetLineMetrics(&line, 1, &lines))) {
        return false;
    }
    // Room for it at its biggest (it comes in bigger) with its outline, in
    // the middle of the screen; its capitals' middle on the window's.
    m_edge = std::max(2.0f, std::round(size * 0.025f));
    m_wordSize = {(LONG)std::ceil(metrics.width * 1.25f + m_edge * 8),
                  (LONG)std::ceil(size * 1.25f + m_edge * 8)};
    m_wordAt = {(screen.left + screen.right - m_wordSize.cx) / 2,
                (screen.top + screen.bottom - m_wordSize.cy) / 2};
    m_wordOrigin = {(m_wordSize.cx - metrics.width) / 2,
                    m_wordSize.cy / 2.0f - line.baseline + size * 0.35f};
    return true;
}

bool WastedScreen::Frame() {
    const double now = NowSeconds();
    // Stopped, it stays at that moment and all of it fades away.
    const double t = m_still ? 10 : (m_stopped > 0 ? m_stopped : now) - m_start;
    const float out =
        m_stopped <= 0
            ? 1
            : (float)std::clamp(1 - (now - m_stopped) / 0.3, 0.0, 1.0);
    auto easeOut = [](double x) {
        x = std::clamp(x, 0.0, 1.0);
        return (float)(1 - (1 - x) * (1 - x) * (1 - x));
    };
    // The gray over everything (0.8 seconds), then the word from 0.9: it
    // fades in, shrinking from a quarter bigger to its size.
    const float veil = 0.6f * easeOut(t / 0.8) * out;
    SetLayeredWindowAttributes(m_veil, 0, (BYTE)std::lround(veil * 255),
                               LWA_ALPHA);
    const float word = easeOut((t - 0.9) / 0.5) * out;
    if (m_layout && word > 0 && m_canvas.Begin(m_wordSize)) {
        ID2D1DCRenderTarget* target = m_canvas.target.get();
        const float grow = 1.25f - 0.25f * easeOut((t - 0.9) / 0.7);
        target->SetTransform(D2D1::Matrix3x2F::Scale(
            grow, grow, {m_wordSize.cx / 2.0f, m_wordSize.cy / 2.0f}));
        if (!m_brush) {
            target->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0, 0.5f),
                                          m_brush.put());
        }
        if (m_brush) {
            // A shadow under it and a dark outline all around (copies a
            // little off each way), so it reads on any screen; the red on
            // top.
            ID2D1SolidColorBrush* brush = m_brush.get();
            brush->SetColor(D2D1::ColorF(0, 0, 0, 0.5f));
            target->DrawTextLayout(
                {m_wordOrigin.x, m_wordOrigin.y + m_edge * 2.5f},
                m_layout.get(), brush);
            brush->SetColor(D2D1::ColorF(0.04f, 0.02f, 0.02f, 0.9f));
            for (int dx = -1; dx <= 1; dx++) {
                for (int dy = -1; dy <= 1; dy++) {
                    if (dx || dy) {
                        target->DrawTextLayout(
                            {m_wordOrigin.x + dx * m_edge,
                             m_wordOrigin.y + dy * m_edge},
                            m_layout.get(), brush);
                    }
                }
            }
            brush->SetColor(D2D1::ColorF(0.78f, 0.07f, 0.12f, 1));
            target->DrawTextLayout(m_wordOrigin, m_layout.get(), brush);
        }
        target->SetTransform(D2D1::Matrix3x2F::Identity());
        if (m_canvas.End(m_word, m_wordAt, word) && !IsWindowVisible(m_word)) {
            SetWindowPos(m_word, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE |
                             SWP_SHOWWINDOW);
        }
    }
    // Over the island, which comes back on top for some apps in front.
    const HWND above = GetWindow(m_veil, GW_HWNDPREV);
    if (above && above != m_word) {
        SetWindowPos(m_veil, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        if (m_word) {
            SetWindowPos(m_word, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    return m_stopped > 0 ? out > 0 : !m_still && t < 1.6;
}

void WastedScreen::Stop() {
    if (!m_veil || m_stopped > 0) {
        return;
    }
    m_stopped = NowSeconds();
    KillTimer(m_veil, kShutDownTimer);
    // (Without animations, or without its timer: gone at once.)
    if (m_still || !SetTimer(m_veil, kFrameTimer, kFrameMs, nullptr)) {
        Destroy();
    }
}

void WastedScreen::Destroy() {
    if (m_veil) {
        RemoveWindowSubclass(m_veil, VeilProc, 0);
        RemoveProp(m_veil, L"NonRudeHWND");
        DestroyWindow(m_veil);
        m_veil = nullptr;
    }
    if (m_word) {
        DestroyWindow(m_word);
        m_word = nullptr;
    }
    m_brush = nullptr;
    m_layout = nullptr;
    m_canvas.Destroy();
    // (Made again by the next one.)
    m_canvas.target = nullptr;
}

LRESULT CALLBACK WastedScreen::VeilProc(HWND hWnd,
                                        UINT msg,
                                        WPARAM wParam,
                                        LPARAM lParam,
                                        UINT_PTR,
                                        DWORD_PTR data) {
    auto* screen = (WastedScreen*)data;
    switch (msg) {
        // Its one gray (faded by Windows, see Frame).
        case WM_ERASEBKGND: {
            RECT rect{};
            GetClientRect(hWnd, &rect);
            SetDCBrushColor((HDC)wParam, RGB(56, 56, 58));
            FillRect((HDC)wParam, &rect, (HBRUSH)GetStockObject(DC_BRUSH));
            return 1;
        }
        case WM_TIMER:
            if (wParam == kShutDownTimer) {
                // Gone first: an app that stops the shutdown (unsaved work)
                // leaves nothing over the screen.
                const HWND owner = screen->m_owner;
                screen->Destroy();
                RunPowerAction(PowerAction::ShutDown, owner);
            } else if (wParam == kFrameTimer && !screen->Frame()) {
                if (screen->m_stopped > 0) {
                    screen->Destroy();
                } else {
                    KillTimer(hWnd, kFrameTimer);
                }
            }
            return 0;
        // Any key (not one still held from the menu, like its Enter), any
        // click or another window in front stops it.
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if (!(lParam & (1 << 30))) {
                screen->Stop();
            }
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_XBUTTONDOWN:
            screen->Stop();
            return 0;
        case WM_ACTIVATE:
            if (LOWORD(wParam) == WA_INACTIVE) {
                screen->Stop();
                return 0;
            }
            break;
        // (Alt+F4 and the like: stopped, never destroyed behind its back.)
        case WM_CLOSE:
            screen->Stop();
            return 0;
    }
    return DefSubclassProc(hWnd, msg, wParam, lParam);
}

// The menu's timer: the action runs once the menu has closed.
constexpr UINT_PTR kPowerTimerId = 40;
constexpr float kPowerWidth = 236;

