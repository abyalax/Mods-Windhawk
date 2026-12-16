#pragma once
LRESULT Panel::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam,
                             LPARAM lParam) {
    // (Maximized: its caption buttons by hand, see CaptionButtonMessage.)
    if (LRESULT result = 0;
        m_windowed &&
        CaptionButtonMessage(hWnd, msg, wParam, lParam, &result)) {
        return result;
    }
    // (A window of its own: Windows' caption buttons, over its title bar.)
    if (LRESULT result = 0;
        m_windowed && DwmDefWindowProc(hWnd, msg, wParam, lParam, &result)) {
        return result;
    }
    const POINT pt{(short)LOWORD(lParam) - m_contentOffset.x,
                   (short)HIWORD(lParam) - m_contentOffset.y};
    // (Where it is in the window, for the lists' bars.)
    const POINT inWindow{(short)LOWORD(lParam), (short)HIWORD(lParam)};
    bool redraw = false;
    if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN ||
        msg == WM_MBUTTONDOWN) {
        m_presses++;
    }
    switch (msg) {
        case WM_ACTIVATE:
            // Clicked somewhere else (not a dialog of its own). Another
            // window taking the focus by itself, no button down and the
            // mouse still on the panel (a game in borderless full screen
            // taking it back): it stays until the mouse goes away, while
            // that window covers its monitor (see KeptTick).
            if (LOWORD(wParam) == WA_INACTIVE && !m_dialogShown &&
                !StaysWhenDeactivated()) {
                if (FocusTakenWithoutClick()) {
                    m_keptWithoutFocus = true;
                    m_keptAwaySince = 0;
                    SetTimer(hWnd, kPanelKeptTimerId, kPanelKeptTickMs,
                             nullptr);
                } else {
                    Close();
                }
            }
            if (LOWORD(wParam) != WA_INACTIVE && m_keptWithoutFocus) {
                m_keptWithoutFocus = false;
                KillTimer(hWnd, kPanelKeptTimerId);
            }
            if (m_windowed) {
                m_windowActive = LOWORD(wParam) != WA_INACTIVE;
                redraw = true;
            }
            if (m_windowed && LOWORD(wParam) != WA_INACTIVE && m_target > 0) {
                OnActivated();
            }
            break;

        // A window of its own: Alt or F10 alone doesn't go into Windows'
        // menu mode (it has no menu bar: a modal loop that stopped every
        // island's frames, its first click taken by the menu); Alt+Space
        // still opens its system menu.
        case WM_SYSCOMMAND:
            if (m_windowed && (wParam & 0xFFF0) == SC_KEYMENU && lParam == 0) {
                return 0;
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);

        // Moved, sized or its system menu open (Windows' own modal loops):
        // the islands' frames on a timer meanwhile.
        case WM_ENTERSIZEMOVE:
        case WM_ENTERMENULOOP:
            if (m_windowed) {
                SetTimer(hWnd, kPanelModalFramesTimerId, kPanelModalFramesMs,
                         nullptr);
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);
        case WM_EXITSIZEMOVE:
        case WM_EXITMENULOOP:
            if (m_windowed) {
                KillTimer(hWnd, kPanelModalFramesTimerId);
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);

        // A window of its own: Windows' caption taken off (its borders kept,
        // inside the screen when maximized), its own title bar there.
        case WM_NCCALCSIZE:
            if (!m_windowed || !wParam) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            {
                auto* sizes = (NCCALCSIZE_PARAMS*)lParam;
                const LONG top = sizes->rgrc[0].top;
                const LRESULT result =
                    DefWindowProc(hWnd, msg, wParam, lParam);
                sizes->rgrc[0].top =
                    top + (IsZoomed(hWnd) ? WindowFrameThickness(hWnd) : 0);
                return result;
            }

        case WM_NCHITTEST:
            if (!m_windowed) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            {
                const LRESULT hit = DefWindowProc(hWnd, msg, wParam, lParam);
                if (hit != HTCLIENT) {
                    return hit;
                }
                POINT at{(short)LOWORD(lParam), (short)HIWORD(lParam)};
                ScreenToClient(hWnd, &at);
                // Its top border (taken off with the caption) still resizes
                // it; the rest of the title bar moves it.
                const int frame = WindowFrameThickness(hWnd);
                if (!IsZoomed(hWnd) && at.y < frame) {
                    RECT client{};
                    GetClientRect(hWnd, &client);
                    return at.x < frame * 2                  ? HTTOPLEFT
                           : at.x >= client.right - frame * 2 ? HTTOPRIGHT
                                                              : HTTOP;
                }
                return at.y < CaptionHeight() ? HTCAPTION : HTCLIENT;
            }

        case WM_KEYDOWN:
            g_lastTyped = NowSeconds();
            redraw = OnKey(wParam);
            // (A window of its own closes with its "x", or Alt+F4.)
            if (wParam == VK_ESCAPE && !redraw && !m_windowed) {
                Close();
            }
            break;

        // A window of its own: sized, painted, moved to another DPI.
        case WM_SIZE:
            if (!m_windowed) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            if (m_target > 0 && wParam != SIZE_MINIMIZED) {
                OnResized();
                redraw = true;
            }
            break;

        case WM_GETMINMAXINFO:
            if (m_windowed) {
                auto* info = (MINMAXINFO*)lParam;
                // (Wide enough for a name beside the widest control,
                // the style's three choices, with the side bar's icons.)
                info->ptMinTrackSize = {MulDiv(660, m_windowDpi, 96),
                                        MulDiv(460, m_windowDpi, 96)};
                return 0;
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);

        case WM_PAINT:
            if (!m_windowed) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            {
                PAINTSTRUCT paint;
                BeginPaint(hWnd, &paint);
                EndPaint(hWnd, &paint);
            }
            redraw = true;
            break;

        case WM_ERASEBKGND:
            if (m_windowed) {
                return 1;
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);

        case WM_DPICHANGED:
            if (!m_windowed) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            {
                const UINT dpi = HIWORD(wParam);
                m_scale = dpi / 96.0f * m_windowSize;
                m_windowDpi = dpi;
                const RECT* suggested = (const RECT*)lParam;
                SetWindowPos(hWnd, nullptr, suggested->left, suggested->top,
                             suggested->right - suggested->left,
                             suggested->bottom - suggested->top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
                if (m_target > 0) {
                    Prepare(m_scale);
                    redraw = true;
                }
            }
            break;

        // Alt+F4 (the panel has the focus): closed like Esc, never
        // destroyed (it's opened again with the same window).
        case WM_CLOSE:
            Close();
            return 0;

        case WM_CHAR:
            g_lastTyped = NowSeconds();
            redraw = OnChar((WCHAR)wParam);
            break;

        case WM_SYSKEYDOWN:
            if (!OnSysKey(wParam)) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            g_lastTyped = NowSeconds();
            redraw = true;
            break;

        case WM_KEYUP:
        case WM_SYSKEYUP:
            if (!OnKeyUp(wParam)) {
                return DefWindowProc(hWnd, msg, wParam, lParam);
            }
            redraw = true;
            break;

        case WM_TIMER:
            // (Repeating, unlike the panels' own timers.)
            if (wParam == kPanelModalFramesTimerId) {
                RunIslandFrames();
                return 0;
            }
            if (wParam == kPanelKeptTimerId) {
                KeptTick();
                return 0;
            }
            KillTimer(hWnd, wParam);
            if (wParam == kPanelScreenshotTimerId) {
                redraw = OnAppMessage(WM_APP_SCREENSHOT, 0, 0);
            } else {
                redraw = OnTimer(wParam);
            }
            break;

        case WM_MOUSEMOVE:
            if (!m_tracking) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hWnd, 0};
                m_tracking = TrackMouseEvent(&track);
            }
            // On a list's bar (or holding it): not the panel's.
            if (!ScrollBarMouse(inWindow, wParam, &redraw) &&
                OnMouseMove(pt)) {
                redraw = true;
            }
            if ((wParam & MK_LBUTTON) && EditTextDrag(hWnd, pt)) {
                redraw = true;
            }
            if (TrackScrollSpot(&pt)) {
                redraw = true;
            }
            break;

        case WM_MOUSELEAVE:
            m_tracking = false;
            redraw = OnMouseLeave();
            if (m_scrollBarHover) {
                m_scrollBarHover = nullptr;
                redraw = true;
            }
            if (TrackScrollSpot(nullptr)) {
                redraw = true;
            }
            break;

        case WM_LBUTTONDOWN:
            g_editDrag.edit = nullptr;
            // A list's bar: its thumb held or a page further, never the
            // row under it.
            if (PressScrollBar(inWindow)) {
                redraw = true;
                break;
            }
            redraw = OnMouseDown(pt);
            StartEditDrag(hWnd, pt);
            break;

        case WM_LBUTTONUP:
            if (m_scrollBarHeld) {
                // (Still held: its WM_CAPTURECHANGED isn't the panel's.)
                ReleaseCapture();
                m_scrollBarHeld = nullptr;
                redraw = true;
                break;
            }
            if (EndEditDrag(hWnd)) {
                redraw = true;
                break;
            }
            redraw = OnMouseUp(pt);
            break;

        case WM_CAPTURECHANGED:
            // (A list's bar let go: no drag of the panel's own was on.)
            if ((HWND)lParam != hWnd && m_scrollBarHeld) {
                m_scrollBarHeld = nullptr;
                m_moved = true;
                StartPanelAnimation(m_owner);
            } else if ((HWND)lParam != hWnd) {
                EndEditDrag(hWnd);
                OnCaptureLost();
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);

        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            redraw = OnOtherButton(msg, pt);
            break;

        case WM_MOUSEWHEEL:
            redraw = OnWheel(GET_WHEEL_DELTA_WPARAM(wParam));
            if (!redraw && !m_windowed &&
                m_panelScroll.Wheel(GET_WHEEL_DELTA_WPARAM(wParam),
                                    std::round(60 * m_scale))) {
                redraw = true;
            }
            break;

        default:
            if (msg >= WM_APP && msg <= 0xBFFF) {
                redraw = OnAppMessage(msg, wParam, lParam);
                break;
            }
            return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    if (redraw && m_open > 0) {
        if (DeferInputDraw()) {
            m_moved = true;
            StartPanelAnimation(m_owner);
        } else {
            Render();
        }
    }
    return 0;
}

float Panel::MaxHeight() const {
    const float margin = std::round(12 * m_scale);
    // (A window of its own: its height, under where the view starts.)
    if (m_windowed) {
        RECT client{};
        GetClientRect(m_hwnd, &client);
        return std::max(
            (float)(client.bottom - ContentOffset().y) - margin * 2,
            std::round(240 * m_scale));
    }
    float room;
    switch (m_direction) {
        case Direction::Down:
            room = (float)(m_workRect.bottom - m_anchor.y);
            break;
        case Direction::Up:
            room = (float)(m_anchor.y - m_workRect.top);
            break;
        default:
            room = (float)(m_workRect.bottom - m_workRect.top);
            break;
    }
    return std::max(room - margin * 2, std::round(240 * m_scale));
}

LONG Panel::ShownHeight() const {
    if (m_windowed) {
        return m_size.cy;
    }
    // (A few pixels over, from a list's rounding, aren't worth a bar.)
    const LONG most = (LONG)MaxHeight();
    return m_size.cy > most + std::lround(4 * m_scale) ? most : m_size.cy;
}

bool Panel::PanelCanScroll(int delta) const {
    return !m_windowed && m_panelScroll.Max() > 0 &&
           (delta < 0 ? m_panelScroll.target < m_panelScroll.Max()
                      : m_panelScroll.target > 0);
}

// A layer to push. The window keeps its own between frames (one allocated
// again every frame stalls the GPU; a layer resizes itself as needed): `key`
// is kLayerEntry, kLayerRow or kLayerPopup. The panels drawn on a canvas
// make one each time. (A scroll area's is Direct2D's own: nullptr.)
winrt::com_ptr<ID2D1Layer> Panel::LayerFor(ID2D1RenderTarget* target,
                                           UINT_PTR key) {
    if (m_windowed) {
        for (const auto& [kept, held] : m_windowLayers) {
            if (kept == key) {
                return held;
            }
        }
    }
    winrt::com_ptr<ID2D1Layer> layer;
    target->CreateLayer(nullptr, layer.put());
    if (m_windowed && layer) {
        m_windowLayers.emplace_back(key, layer);
    }
    return layer;
}

void Panel::BeginScrollArea(ID2D1RenderTarget* target,
                            const D2D1_RECT_F& viewport,
                            const SmoothScroll& scroll,
                            float opacity) {
    D2D1_MATRIX_3X2_F transform;
    target->GetTransform(&transform);
    // Faded at the edges with more beyond them: an opacity mask going from
    // transparent to opaque over a short distance.
    const float height = std::max(viewport.bottom - viewport.top, 1.0f);
    const float fade = std::min(std::round(16 * m_scale) / height, 0.45f);
    const float offset = scroll.Offset();
    const float top = offset > 0.5f ? 0.0f : 1.0f;
    const float bottom = offset < scroll.Max() - 0.5f ? 0.0f : 1.0f;
    const D2D1_GRADIENT_STOP stops[] = {
        {0, D2D1::ColorF(1, 1, 1, top)},
        {fade, D2D1::ColorF(1, 1, 1, 1)},
        {1 - fade, D2D1::ColorF(1, 1, 1, 1)},
        {1, D2D1::ColorF(1, 1, 1, bottom)},
    };
    winrt::com_ptr<ID2D1LinearGradientBrush> mask =
        LinearGradient(target, stops, ARRAYSIZE(stops), {0, viewport.top},
                       {0, viewport.bottom});
    target->PushLayer(D2D1::LayerParameters(
                          viewport, nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                          D2D1::IdentityMatrix(), opacity, mask.get()),
                      nullptr);
    m_scrollAreas.push_back(transform);
    target->SetTransform(
        D2D1::Matrix3x2F::Translation(0, std::round(viewport.top - offset)) *
        *D2D1::Matrix3x2F::ReinterpretBaseType(&transform));
}

void Panel::EndScrollArea(ID2D1RenderTarget* target) {
    if (m_scrollAreas.empty()) {
        return;
    }
    target->SetTransform(m_scrollAreas.back());
    target->PopLayer();
    m_scrollAreas.pop_back();
}

void Panel::ScrollThumb(const D2D1_RECT_F& viewport,
                        const SmoothScroll& scroll,
                        float* top,
                        float* height) const {
    const ScrollThumbSpot thumb = ScrollThumbIn(
        viewport.bottom - viewport.top, std::round(3 * m_scale),
        std::round(28 * m_scale), scroll.content, scroll.Max(),
        scroll.Offset());
    *top = viewport.top + thumb.top;
    *height = thumb.height;
}

const Panel::ScrollBarSpot* Panel::ScrollBarAt(POINT inWindow) const {
    // (A list's bar before the panel's own, drawn over it at its edge.)
    for (const auto& spot : m_scrollBars) {
        if (spot.scroll->Max() > 0 &&
            PointInRect(inWindow, ScrollBarStrip(spot.viewport))) {
            return &spot;
        }
    }
    return nullptr;
}

bool Panel::ScrollBarMouse(POINT inWindow, WPARAM buttons, bool* redraw) {
    if (m_scrollBarHeld) {
        if (m_scrollBarGrab >= 0) {
            DragScrollBarTo(inWindow.y);
            *redraw = true;
        }
        return true;
    }
    // (Not with a button held: a drag of the panel's own goes on.)
    const bool pressed = buttons & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON);
    const ScrollBarSpot* spot = pressed ? nullptr : ScrollBarAt(inWindow);
    SmoothScroll* over = spot ? spot->scroll : nullptr;
    if (over != m_scrollBarHover) {
        // Onto it: what the panel lit under the mouse goes out.
        if (over && !m_scrollBarHover) {
            OnMouseLeave();
        }
        m_scrollBarHover = over;
        *redraw = true;
    }
    return over != nullptr;
}

bool Panel::PressScrollBar(POINT inWindow) {
    const ScrollBarSpot* found = ScrollBarAt(inWindow);
    if (!found) {
        return false;
    }
    const ScrollBarSpot spot = *found;
    SmoothScroll& scroll = *spot.scroll;
    float top = 0;
    float thumb = 0;
    ScrollThumb(spot.viewport, scroll, &top, &thumb);
    if (inWindow.y >= top && inWindow.y < top + thumb) {
        m_scrollBarGrab = inWindow.y - top;
    } else {
        m_scrollBarGrab = -1;
        scroll.target = ScrollPageTarget(
            scroll.target, spot.viewport.bottom - spot.viewport.top,
            scroll.Max(), inWindow.y >= top + thumb);
        scroll.lastWheel = NowSeconds();
        StartIslandAnimation();
    }
    m_scrollBarHeld = &scroll;
    m_scrollBarHeldView = spot.viewport;
    SetCapture(m_hwnd);
    return true;
}

void Panel::DragScrollBarTo(LONG y) {
    SmoothScroll& scroll = *m_scrollBarHeld;
    const D2D1_RECT_F& view = m_scrollBarHeldView;
    float top = 0;
    float thumb = 0;
    ScrollThumb(view, scroll, &top, &thumb);
    scroll.target = scroll.offset = ScrollOffsetForThumb(
        view.bottom - view.top, std::round(3 * m_scale), thumb, scroll.Max(),
        y - m_scrollBarGrab - view.top);
    scroll.velocity = 0;
    scroll.lastWheel = NowSeconds();
    StartIslandAnimation();
}

void Panel::DrawScrollBar(ID2D1RenderTarget* target,
                          ID2D1SolidColorBrush* brush,
                          const D2D1_RECT_F& viewport,
                          SmoothScroll& scroll,
                          float rest,
                          float wide) {
    const float max = scroll.Max();
    // Kept where it is in the window for the mouse (see ScrollBarAt),
    // wider while under it or held.
    if (max > 0 && scroll.content > 0 && !OwnScrollBar(scroll)) {
        D2D1_MATRIX_3X2_F transform;
        target->GetTransform(&transform);
        const D2D1_RECT_F inWindow{
            viewport.left * transform._11 + transform._31,
            viewport.top * transform._22 + transform._32,
            viewport.right * transform._11 + transform._31,
            viewport.bottom * transform._22 + transform._32};
        m_scrollBars.push_back({inWindow, &scroll});
        if (m_scrollBarHeld == &scroll) {
            m_scrollBarHeldView = inWindow;
        }
        wide = std::max(wide, Hover(ScrollBarStrip(viewport),
                                    m_scrollBarHover == &scroll ||
                                        m_scrollBarHeld == &scroll));
    }
    const float shown = std::max(
        {(float)std::clamp(scroll.bar, 0.0, 1.0), rest, wide});
    if (max <= 0 || shown < 0.01f || scroll.content <= 0) {
        return;
    }
    const float s = m_scale;
    const float inset = std::round(3 * s);
    float top = 0;
    float thumb = 0;
    ScrollThumb(viewport, scroll, &top, &thumb);
    const float width = std::round((4 + 4 * wide) * s);
    const float right = viewport.right - std::round(3 * s);
    if (rest > 0 || wide > 0) {
        brush->SetColor(Fg(0.1f * rest + 0.06f * wide));
        target->FillRoundedRectangle(
            {{right - width, viewport.top + inset, right,
              viewport.bottom - inset},
             width / 2,
             width / 2},
            brush);
    }
    brush->SetColor(Fg(0.5f * shown + 0.25f * wide));
    target->FillRoundedRectangle(
        {{right - width, top, right, top + thumb}, width / 2, width / 2},
        brush);
}

////////////////////////////////////////////////////////////////////////////////
// The calendar, like the one in the macOS notification center: the month,
// today marked, arrows (or the mouse wheel) to change the month, and the
// agendas (.ics) in a view of their own.

