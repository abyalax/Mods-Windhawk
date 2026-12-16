#pragma once
class Panel {
   public:
    // The island it belongs to.
    Island* Owner() const { return m_owner; }
    HWND Window() const { return m_hwnd; }
    virtual ~Panel() = default;
    bool Create(ID2D1Factory* factory, IDWriteFactory* dwrite);
    void Destroy();
    // `source` is the part of the island it grows out of, on the screen, and
    // `anchor` the middle of the panel's top (of its bottom when it opens
    // up). `fromPill`: it grows out of the pill to under it (over it, on the
    // lower half of the screen), under the item it opened from (otherwise it
    // drops out of an item of the bar). `behind`: under the island's window,
    // so it comes out from behind it (always, out of the pill).
    void Open(POINT anchor,
              float scale,
              D2D1_RECT_F source,
              bool fromPill,
              bool behind = false);
    // Open, it glides to another place (another item's view, see
    // Island::MovePanel); it closes back into `source` then.
    void MoveTo(POINT anchor, D2D1_RECT_F source);
    void Close();
    bool IsOpen() const { return m_target > 0; }
    // Presses on it (any button), counted: a panel opened by the mouse
    // resting on its item stays open once pressed (see Island::HoverOpen).
    unsigned Presses() const { return m_presses; }
    // Another font chosen (see UiFont): open, its texts made again.
    void Reformat();
    // Out of the pill and on the screen (open, or still closing): the pill
    // keeps its width under it (see Island::Layout).
    bool ShownFromPill() const {
        return m_fromPill && !m_windowed &&
               (m_target > 0 || m_open > 0 || m_openX > 0);
    }
    // Which way it opens out of the island: down, up (on the lower half of
    // the screen), right or left (upright on the left or right edge).
    enum class Direction { Down, Up, Right, Left };
    void SetDirection(Direction direction) { m_direction = direction; }
    // Keeps it above the island, which is put back on top now and then.
    void Raise() {
        if (m_hwnd && (m_open > 0 || m_openX > 0)) {
            SetWindowPos(m_hwnd, ZOrderPlace(), 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            m_liquid.FollowOwner();
        }
    }
    // Over everything, or, out from under a wider pill, right under its
    // island (so it comes out from behind it and goes back behind it).
    HWND ZOrderPlace() const {
        HWND island = IslandWindow(m_owner);
        return m_underIsland && island ? island : HWND_TOPMOST;
    }
    // Being put under the island as it opens: drawn see-through meanwhile.
    bool m_placing = false;
    bool Animate(double dt);
    void Render();
    // Gets ready to open without a hitch: drawn once, off the screen, so its
    // fonts and pictures are made beforehand (for one slow to draw the first
    // time).
    void WarmUp(float scale);
    // Laid out again at another scale while open (another panel size).
    void Rescale(float scale);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    // A window of its own instead (the settings' window, see
    // ControlPanel::LayoutSettingsWindow): a normal one the user moves and
    // sizes, over Windows 11's Mica, drawn at its whole size; it shows and
    // hides at once, and stays when another window takes the focus.
    bool CreateWindowed(ID2D1Factory* factory, IDWriteFactory* dwrite);
    // Shown with `title` (in front, if it is already), in the middle of the
    // island's monitor the first time.
    // (`size`: the panels' chosen size, islandPanelSize / 100; its scale is
    // that times its own monitor's.)
    void OpenWindowed(float size, PCWSTR title);
    // What it draws on: its window's own target once made (see
    // RenderWindowed), or the layered canvas'. Pictures are made on it.
    ID2D1RenderTarget* DrawingTarget() const {
        return m_windowed ? (ID2D1RenderTarget*)m_windowTarget.get()
                          : m_canvas.target.get();
    }
    // Its window's target just made (pictures made before it can't be drawn
    // on it).
    virtual void OnWindowTargetMade() {}

   protected:
    // (A window of its own:) its size changed, or it's in front again
    // (what it shows may have changed elsewhere meanwhile).
    virtual void OnResized() {}
    virtual void OnActivated() {}
    unsigned m_presses = 0;
    bool m_windowed = false;
    // Placed once (then where the user leaves it), over Mica (Windows 11
    // 22H2 on), its title bar dark (see RenderWindowed), and its DPI.
    bool m_windowPlaced = false;
    bool m_mica = false;
    int m_windowDark = -1;
    UINT m_windowDpi = 96;
    float m_windowSize = 1;
    // Its icons (the mod's logo, big and small), freed with it.
    HICON m_windowIcons[2]{};
    // Its own title bar, like Windows 11's apps: Windows' caption taken off
    // (see WM_NCCALCSIZE), the Mica across the whole window, its icon and
    // name drawn over it (dimmed while another window is in front), and
    // Windows' own caption buttons (DwmDefWindowProc, its snap layouts with
    // them). The contents under it.
    bool m_windowActive = true;
    // Maximized, its caption buttons are answered by hand: the one a click
    // started on (HTCLOSE...), see CaptionButtonMessage.
    int m_captionPressed = 0;
    bool CaptionButtonMessage(HWND hWnd, UINT msg, WPARAM wParam,
                              LPARAM lParam, LRESULT* result);
    winrt::com_ptr<IDWriteTextFormat> m_captionFormat;
    UINT m_captionDpi = 0;
    // The logo as drawn for its size (the window target's: made again with
    // it).
    winrt::com_ptr<ID2D1Bitmap> m_captionLogo;
    // Its layers, kept between frames (see LayerFor), made again with its
    // target.
    std::vector<std::pair<UINT_PTR, winrt::com_ptr<ID2D1Layer>>>
        m_windowLayers;
    winrt::com_ptr<ID2D1Layer> LayerFor(ID2D1RenderTarget* target,
                                        UINT_PTR key);
    LONG CaptionHeight() const;
    void DrawCaption(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush);
    // Where its contents are drawn in the window: under its title bar.
    POINT ContentOffset() const {
        POINT offset = WindowContentOffset();
        offset.y += CaptionHeight();
        return offset;
    }
    // Drawn on the GPU straight onto it (its see-through parts show the
    // Mica), made with its first frame.
    ID2D1Factory* m_factory = nullptr;
    winrt::com_ptr<ID2D1HwndRenderTarget> m_windowTarget;
    // Its one solid brush, made again with it (see KeptBrush).
    winrt::com_ptr<ID2D1SolidColorBrush> m_windowBrush;
    // The shape its contents are clipped to on the canvas, kept while it
    // stays the same (see KeptRoundedShape).
    winrt::com_ptr<ID2D1RoundedRectangleGeometry> m_shapeClip;
    D2D1_ROUNDED_RECT m_shapeClipRect{};
    void RenderWindowed();
    // Drawn while it moves, once more as it stops, and after frames were
    // asked for; `moving` is told back.
    bool DrawIfMoved(bool moving);
    // The monitor it opens on (its rects).
    void TakeMonitor(HMONITOR monitor);
    // Where its contents are drawn in it (a view smaller than the window, in
    // its middle).
    virtual POINT WindowContentOffset() const { return {}; }
    // Sets up the fonts and the size for this scale.
    virtual void Prepare(float scale) = 0;
    // The scale it opens at on its screen (m_workRect): the island's, or
    // less for a panel wider than a small screen.
    virtual float FitScale(float scale) const { return scale; }
    // Called when opening, before the first frame.
    virtual void OnOpen() {}
    virtual void Draw(ID2D1RenderTarget* target,
                      ID2D1SolidColorBrush* brush) = 0;
    // A panel with animated controls batches input into its next frame.
    virtual bool DeferInputDraw() const { return false; }
    // These return true to draw a new frame.
    virtual bool OnMouseMove(POINT) { return false; }
    virtual bool OnMouseLeave() { return false; }
    virtual bool OnMouseDown(POINT) { return false; }
    virtual bool OnMouseUp(POINT) { return false; }
    // The right button (down and up) and the middle one (up).
    virtual bool OnOtherButton(UINT, POINT) { return false; }
    virtual bool OnWheel(int) { return false; }
    // Escape closes the panel unless this returns true.
    virtual bool OnKey(WPARAM) { return false; }
    // A key with Alt (or F10): true if taken (otherwise Windows' own use).
    virtual bool OnSysKey(WPARAM) { return false; }
    // A key let go (with Alt too).
    virtual bool OnKeyUp(WPARAM) { return false; }
    virtual bool OnChar(WCHAR) { return false; }
    // Messages from WM_APP up, posted to the panel's window.
    virtual bool OnAppMessage(UINT, WPARAM, LPARAM) { return false; }
    // Before the window goes away.
    virtual void OnDestroy() {}
    // Starting to close.
    virtual void OnClose() {}
    // Whether it stays open when another window takes the focus (closed
    // otherwise, like a menu).
    virtual bool StaysWhenDeactivated() const { return false; }
    // The mouse held by the window taken away (it closed, or another window
    // took it).
    virtual void OnCaptureLost() {}
    // A timer set on the panel's window (other than the screenshot's); it
    // runs once.
    virtual bool OnTimer(UINT_PTR) { return false; }
    // Animates the contents while open; returns true while it moves.
    virtual bool AnimateContents(double) { return false; }
    // The most the panel can be tall: from where it opens to the far edge of
    // the screen's work area (the whole height, opening sideways). Known
    // from Prepare on.
    float MaxHeight() const;
    // How tall it shows: a panel taller than MaxHeight stops there and its
    // contents scroll with what the wheel isn't used for (see OnWheel), on
    // every screen and scale, however much it has (#7046).
    LONG ShownHeight() const;
    // Whether that wheel would move it: for a panel whose own use of the wheel
    // gives way to it.
    bool PanelCanScroll(int delta) const;
    // A scrolled list: its contents are drawn between these two calls, at
    // the list's own coordinates (0 at its top), clipped to `viewport` and
    // fading out at an edge with more to see beyond it.
    // (`opacity`: the whole list's, fading in.)
    void BeginScrollArea(ID2D1RenderTarget* target,
                         const D2D1_RECT_F& viewport,
                         const SmoothScroll& scroll,
                         float opacity = 1);
    void EndScrollArea(ID2D1RenderTarget* target);
    // The thin bar at the list's right, full while it scrolls, and always
    // a little (`rest` of it, with a faint track) so the list shows it has
    // more; wider (`wide`, 0 to 1) with the mouse on it. It takes the mouse
    // (see m_scrollBars) unless the panel handles it (OwnScrollBar).
    void DrawScrollBar(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& viewport,
                       SmoothScroll& scroll,
                       float rest = 0.6f,
                       float wide = 0);
    // Where a list's bar takes the mouse (a strip at its right, `width`
    // wide: narrower beside the settings' tabs, which go up to it), and its
    // thumb's top and height.
    D2D1_RECT_F ScrollBarStrip(const D2D1_RECT_F& viewport,
                               float width = 14) const {
        return {viewport.right - std::round(width * m_scale), viewport.top,
                viewport.right, viewport.bottom};
    }
    void ScrollThumb(const D2D1_RECT_F& viewport,
                     const SmoothScroll& scroll,
                     float* top,
                     float* height) const;
    // The lists' bars drawn last, where they are in the window (found
    // again while drawing, like m_scrollSpots), so every list's bar takes
    // the mouse like Windows 11's: its thumb dragged, its track clicked a
    // page up or down, wider under the mouse; never the row under it.
    struct ScrollBarSpot {
        D2D1_RECT_F viewport;
        SmoothScroll* scroll;
    };
    std::vector<ScrollBarSpot> m_scrollBars;
    // The bar under the mouse, and the one held: by its thumb (grabbed
    // m_scrollBarGrab below its top) or on its track (m_scrollBarGrab < 0).
    SmoothScroll* m_scrollBarHover = nullptr;
    SmoothScroll* m_scrollBarHeld = nullptr;
    D2D1_RECT_F m_scrollBarHeldView{};
    float m_scrollBarGrab = 0;
    // A list whose bar the panel handles itself (the settings' lists).
    virtual bool OwnScrollBar(const SmoothScroll&) const { return false; }
    const ScrollBarSpot* ScrollBarAt(POINT inWindow) const;
    // The mouse moved: true if a bar takes it (held, or under it), with
    // `redraw` set when that changed.
    bool ScrollBarMouse(POINT inWindow, WPARAM buttons, bool* redraw);
    // A press: true if on a bar.
    bool PressScrollBar(POINT inWindow);
    void DragScrollBarTo(LONG y);
    // A dialog of its own is shown (the panel stays open behind it).
    bool m_dialogShown = false;
    // A dialog's thread started (the panel stays open behind it, see
    // m_dialogShown); null, and no dialog shown, when it can't be. `proc`
    // runs on the panel's window, or on a job made for it (its thread frees
    // it; freed here when the thread can't start).
    HANDLE StartDialogThread(LPTHREAD_START_ROUTINE proc, HWND panel) {
        m_dialogShown = true;
        HANDLE thread = CreateThread(nullptr, 0, proc, panel, 0, nullptr);
        m_dialogShown = thread != nullptr;
        return thread;
    }
    template <typename Job>
    HANDLE StartDialogThread(LPTHREAD_START_ROUTINE proc, Job* job) {
        m_dialogShown = true;
        HANDLE thread = CreateThread(nullptr, 0, proc, job, 0, nullptr);
        if (!thread) {
            m_dialogShown = false;
            delete job;
        }
        return thread;
    }
    // A dialog's thread done, as its answer comes (see StartDialogThread):
    // false if none was running (the answer isn't for it); else the dialog is
    // no longer shown and the thread joined.
    bool DialogDone(HANDLE& thread) {
        if (!thread) {
            return false;
        }
        m_dialogShown = false;
        JoinThread(thread);
        return true;
    }
    // Left open when another window took the focus by itself (see
    // kPanelKeptTimerId), and since when the mouse is off it.
    bool m_keptWithoutFocus = false;
    double m_keptAwaySince = 0;
    bool FocusTakenWithoutClick() const;
    void KeptTick();
    // Its contents changed a lot (another state, new data): they dip and
    // come back (0 to 1), as the panel stretches to its new size.
    void PulseContents() {
        m_contentsIn = 0;
        m_contentsInVelocity = 0;
        StartIslandAnimation();
    }
    double m_contentsIn = 1;
    double m_contentsInVelocity = 0;
    // Set by AnimateContents when only something that never stops moves
    // (scrolling text): drawn at a lower frame rate then, which
    // looks the same and costs much less.
    bool m_idleMotion = false;
    // Moving on the last frame, and the frames asked for when last drawn
    // (see Animate).
    bool m_moved = false;
    unsigned long long m_drawnRequest = 0;
    // Texts too long for their place scroll only under the mouse (see
    // ScrollsHere), so a panel left open draws nothing: the ones drawn last
    // time (where they are in the panel), the one under the mouse, and since
    // when.
    std::vector<D2D1_RECT_F> m_scrollSpots;
    int m_scrollSpot = -1;
    double m_scrollSince = 0;
    // A text too long for `rect` (drawn with the target's transform): true
    // while the mouse is over it (it scrolls from m_scrollSince).
    bool ScrollsHere(ID2D1RenderTarget* target, const D2D1_RECT_F& rect) {
        D2D1_MATRIX_3X2_F transform;
        target->GetTransform(&transform);
        m_scrollSpots.push_back(
            {rect.left * transform._11 + transform._31 - m_contentOffset.x,
             rect.top * transform._22 + transform._32 - m_contentOffset.y,
             rect.right * transform._11 + transform._31 - m_contentOffset.x,
             rect.bottom * transform._22 + transform._32 - m_contentOffset.y});
        return m_scrollSpot == (int)m_scrollSpots.size() - 1;
    }
    // The mouse moved in the panel (or left it: nullptr): true when it went
    // onto a long text or off one (drawn again).
    bool TrackScrollSpot(const POINT* pt) {
        int spot = -1;
        for (size_t i = 0; pt && i < m_scrollSpots.size(); i++) {
            if (PointInRect(*pt, m_scrollSpots[i])) {
                spot = (int)i;
                break;
            }
        }
        if (spot == m_scrollSpot) {
            return false;
        }
        m_scrollSpot = spot;
        m_scrollSince = NowSeconds();
        return true;
    }
    // What's under the mouse, lighting up smoothly (see HoverFades).
    HoverFades m_hoverFades;
    float Hover(const D2D1_RECT_F& rect, bool on) {
        return m_hoverFades.Get(rect, on);
    }
    float Hover(unsigned long long key, bool on, double start = 0) {
        return m_hoverFades.Get(key, on, start);
    }
    double m_lastIdleFrame = 0;
    // The interval of those frames (see m_idleMotion): 30 a second, or what
    // the panel's contents ask (a game being played, see PetPanel).
    double m_idleFrameSeconds = kIdleFrameSeconds;

    winrt::com_ptr<IDWriteTextFormat> MakeFormat(
        PCWSTR family,
        DWRITE_FONT_WEIGHT weight,
        float size,
        DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_CENTER);

    // The imaging factory of the panels that make bitmaps (icons, pictures),
    // made when first asked for (as they open, see their Prepare); null if
    // it can't be made.
    IWICImagingFactory* Wic() {
        if (!m_wicFactory) {
            CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                             CLSCTX_INPROC_SERVER,
                             IID_PPV_ARGS(m_wicFactory.put()));
        }
        return m_wicFactory.get();
    }
    winrt::com_ptr<IWICImagingFactory> m_wicFactory;

    // A screen point, and the mouse, in the panel's content (see
    // m_contentOffset).
    POINT ScreenToContent(POINT screen) const {
        ScreenToClient(m_hwnd, &screen);
        return {screen.x - m_contentOffset.x, screen.y - m_contentOffset.y};
    }
    POINT CursorInContent() const {
        POINT cursor{};
        GetCursorPos(&cursor);
        return ScreenToContent(cursor);
    }

    // The seven days as circles from the week's first day (lit when `days`
    // has it: a bit a day, from Sunday), each with its initial, and what they
    // mean under them. `rects`: the seven circles; `hovered`: the one under
    // the mouse (or -1), its fade keyed by HoverKey(hoverBase, its place).
    void DrawWeekdays(ID2D1RenderTarget* target,
                      ID2D1SolidColorBrush* brush,
                      IDWriteTextFormat* chipFormat,
                      IDWriteTextFormat* meaningFormat,
                      int days,
                      const D2D1_RECT_F* rects,
                      int hovered,
                      int hoverBase,
                      const std::wstring& meaning,
                      const D2D1_RECT_F& meaningRect) {
        const int first = FirstWeekday();
        for (int i = 0; i < 7; i++) {
            const int day = (first + i) % 7;
            const bool on = days >> day & 1;
            const D2D1_RECT_F& rect = rects[i];
            const float lit = Hover(HoverKey(hoverBase, i), hovered == i);
            const float radius = (rect.bottom - rect.top) / 2;
            brush->SetColor(on ? Accent(1.0f - 0.15f * lit)
                               : Fg(0.08f + 0.07f * lit));
            GlassFillEllipse(
                target,
                {{(rect.left + rect.right) / 2, rect.top + radius},
                 radius,
                 radius},
                brush);
            const std::wstring name = WeekdayName(day, true);
            brush->SetColor(on ? AccentInk(1) : Fg(0.8f));
            target->DrawText(name.c_str(), (UINT32)name.size(), chipFormat,
                             rect, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        brush->SetColor(Fg(0.55f));
        target->DrawText(meaning.c_str(), (UINT32)meaning.size(),
                         meaningFormat, meaningRect, brush,
                         D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    // A box: its frame (blue while typing in it), what's typed (wrapped,
    // following the caret) or its hint, and the caret. `oneLine`: a line that
    // slides sideways (an alarm's name), not wrapped.
    void DrawEditBox(ID2D1RenderTarget* target,
                     ID2D1SolidColorBrush* brush,
                     const D2D1_RECT_F& box,
                     const std::wstring& text,
                     TextEdit& edit,
                     PCWSTR hint,
                     bool focused,
                     IDWriteTextFormat* format,
                     bool oneLine) {
        const float s = m_scale;
        const float radius = std::round(9 * s);
        brush->SetColor(Fg(0.07f));
        GlassFill(target, {box, radius, radius}, brush);
        brush->SetColor(focused ? Accent(0.9f)
                                : Fg(0.12f));
        DrawInsetEdge(target, box, radius, brush, focused ? 1.5f : 1.0f);
        const float line = std::round(18 * s);
        const float inner = std::round(10 * s);
        const float room = std::round((box.bottom - box.top - line) / 2);
        const float padTop = oneLine ? room : std::min(std::round(8 * s), room);
        const D2D1_RECT_F textRect{
            box.left + inner, box.top + padTop, box.right - inner,
            oneLine ? box.top + padTop + line : box.bottom - padTop};
        float caretX = textRect.left;
        float caretTop = textRect.top;
        float caretHeight = line;
        if (text.empty()) {
            brush->SetColor(Fg(0.4f));
            target->DrawText(hint, (UINT32)wcslen(hint), format,
                             {textRect.left, textRect.top, textRect.right,
                              textRect.top + line},
                             brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
            edit.layout = nullptr;
            edit.origin = {textRect.left, textRect.top};
        } else {
            if (oneLine) {
                format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            }
            const EditCaret caret = DrawEditText(
                target, brush, m_dwrite, format, text, edit, textRect,
                oneLine ? line : textRect.bottom - textRect.top, line);
            if (oneLine) {
                format->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
            }
            caretX = caret.x;
            caretTop = caret.top;
            caretHeight = caret.height;
        }
        // The caret, where the box shows it.
        const bool inView = oneLine
                                ? caretX <= textRect.right + 1
                                : caretTop >= textRect.top - 1 &&
                                      caretTop + caretHeight <=
                                          textRect.bottom + 1;
        if (focused && inView) {
            brush->SetColor(NowSeconds() - g_lastTyped < 5
                                ? CaretColor()
                                : Accent(1));
            target->FillRectangle({caretX + 1, caretTop + 1, caretX + 2.5f,
                                   caretTop + caretHeight - 1},
                                  brush);
        }
    }

    // Whether the formats must be made again: the scale or the fonts are not
    // the ones they were made for. Records the ones asked for, so call it
    // once per Prepare and make the formats when it says true.
    bool FormatsStale(float scale) {
        if (scale == m_preparedScale && m_preparedFonts == FontsKey()) {
            return false;
        }
        m_preparedScale = scale;
        m_preparedFonts = FontsKey();
        return true;
    }

    Island* m_owner = nullptr;
    HWND m_hwnd = nullptr;
    IDWriteFactory* m_dwrite = nullptr;
    LayeredCanvas m_canvas;
    // Its Liquid Glass (islandLiquidGlass, see GlassLayer).
    GlassLayer m_liquid;
    // The Vice theme's neon line's brushes (see DrawViceNeon).
    ViceNeonPaint m_viceNeon;
    // The scale and the fonts its texts were made with (see FontsKey and
    // FormatsStale).
    float m_preparedScale = 0;
    size_t m_preparedFonts = 0;
    float m_scale = 0;
    // The panel's place on the screen when open, and its size.
    POINT m_position{};
    SIZE m_size{};
    bool m_tracking = false;
    // The island part it grows out of. The window covers both, and the panel
    // is drawn at `m_contentOffset` in it.
    D2D1_RECT_F m_source{};
    POINT m_contentOffset{};

    // Opening: 0 (closed) to 1 (open), animated downwards (m_open) and
    // sideways (m_openX); downwards starts a moment later (with animations).
    double m_open = 0;
    double m_velocity = 0;
    double m_openX = 0;
    double m_velocityX = 0;
    double m_heightDelay = 0;
    double m_target = 0;
    // Out of the pill, to under it (see CenterWanted).
    bool m_fromPill = false;
    // Coming out from behind the island (see Open).
    bool m_underIsland = false;
    Direction m_direction = Direction::Down;
    // Out of the pill with panels following the island's width: at least as
    // wide as it.
    float m_minWidth = 0;
    POINT m_anchor{};
    RECT m_monitorRect{};
    RECT m_workRect{};
    // The transforms BeginScrollArea replaced, for EndScrollArea.
    std::vector<D2D1_MATRIX_3X2_F> m_scrollAreas;
    // The size shown, following m_size when it changes (another view), so the
    // panel stretches to it.
    double m_shownWidth = 0;
    double m_shownHeight = 0;
    // Its contents, when they're taller than it shows (see ShownHeight).
    SmoothScroll m_panelScroll;
    double m_widthVelocity = 0;
    double m_heightVelocity = 0;
    // Its middle, gliding to another place (another item, see MoveTo).
    double m_shownCenter = 0;
    double m_centerVelocity = 0;
    float CenterWanted() const;
};

LRESULT CALLBACK PanelWndProc(HWND hWnd, UINT msg, WPARAM wParam,
                              LPARAM lParam) {
    if (auto* panel = (Panel*)GetWindowLongPtr(hWnd, GWLP_USERDATA)) {
        IslandScope scope(panel->Owner());
        return panel->HandleMessage(hWnd, msg, wParam, lParam);
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

bool Panel::Create(ID2D1Factory* factory, IDWriteFactory* dwrite) {
    m_dwrite = dwrite;
    // Takes the focus when open, so clicking anywhere else closes it.
    m_hwnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
                            kPanelClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr,
                            nullptr, g_module, nullptr);
    if (!m_hwnd) {
        return false;
    }
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, (LONG_PTR)this);
    m_owner = g_island;
    return m_canvas.Create(factory);
}

bool Panel::CreateWindowed(ID2D1Factory* factory, IDWriteFactory* dwrite) {
    m_dwrite = dwrite;
    m_factory = factory;
    m_windowed = true;
    m_hwnd = CreateWindowEx(WS_EX_APPWINDOW, kPanelClassName, L"",
                            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                            CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr,
                            g_module, nullptr);
    if (!m_hwnd) {
        return false;
    }
    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, (LONG_PTR)this);
    m_owner = g_island;
    m_windowDpi = GetDpiForWindow(m_hwnd);
    // Mica behind all of it (the frame stretched over the whole window),
    // showing where it's drawn see-through; without it (Windows 10, older
    // Windows 11), drawn on the island's own color.
    const MARGINS all{-1, -1, -1, -1};
    DwmExtendFrameIntoClientArea(m_hwnd, &all);
    const int mica = DWMSBT_MAINWINDOW;
    m_mica = SUCCEEDED(DwmSetWindowAttribute(
        m_hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &mica, sizeof(mica)));
    // Its title bar its own (no color of Windows' caption over it), its
    // frame measured again without Windows' caption (see WM_NCCALCSIZE).
    const COLORREF noCaption = DWMWA_COLOR_NONE;
    DwmSetWindowAttribute(m_hwnd, DWMWA_CAPTION_COLOR, &noCaption,
                          sizeof(noCaption));
    SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                     SWP_NOACTIVATE);
    // Its icons: the mod's logo, big and small, at its monitor's scale.
    for (int i = 0; i < 2; i++) {
        const int size = GetSystemMetricsForDpi(
            i == 0 ? SM_CXICON : SM_CXSMICON, m_windowDpi);
        if (HICON icon = MakeLogoIcon(factory, size)) {
            m_windowIcons[i] = icon;
            SendMessage(m_hwnd, WM_SETICON, i == 0 ? ICON_BIG : ICON_SMALL,
                        (LPARAM)icon);
        }
    }
    return true;
}

// A bitmap `pixels` big to draw on (at 96 DPI: its DIPs are its pixels);
// nullptr if it can't be.
winrt::com_ptr<ID2D1BitmapRenderTarget> IconCanvas(ID2D1RenderTarget* target,
                                                   int pixels) {
    const D2D1_SIZE_F size{(float)pixels, (float)pixels};
    const D2D1_SIZE_U pixelSize{(UINT32)pixels, (UINT32)pixels};
    winrt::com_ptr<ID2D1BitmapRenderTarget> canvas;
    if (FAILED(target->CreateCompatibleRenderTarget(
            &size, &pixelSize, nullptr,
            D2D1_COMPATIBLE_RENDER_TARGET_OPTIONS_NONE, canvas.put()))) {
        return nullptr;
    }
    return canvas;
}

