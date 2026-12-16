#pragma once
// The list opened from the desktops' dots: each desktop (the current one
// checked; a click goes there; a pencil renames it), a new one and the task
// view.
class DesktopsPanel : public EditingPanel {
   public:
    ~DesktopsPanel() override { JoinOwningThreads(m_workers, 3000); }

   protected:
    void Prepare(float scale) override {
        const bool fresh = PrepareFormats(scale);
        if (fresh || !m_rowIcons) {
            m_rowIcons = MakeFormat(IconFont(), DWRITE_FONT_WEIGHT_NORMAL,
                                    14 * scale);
        }
        Load();
        Layout();
    }

    void OnOpen() override {
        m_hover = -1;
        m_pencilHover = false;
        m_renaming = -1;
        m_name.clear();
        Load();
        Layout();
        ProbeRename();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        const int hover = HitTest(pt);
        const bool remove =
            hover >= 0 && hover < (int)m_desktops.names.size() && CanRemove() &&
            PointInRect(pt, RemoveRect(m_rows[hover]));
        const bool pencil = hover >= 0 && hover != m_renaming &&
                            hover < (int)m_desktops.names.size() &&
                            RenameShown() &&
                            PointInRect(pt, PencilRect(m_rows[hover]));
        if (hover == m_hover && remove == m_removeHover &&
            pencil == m_pencilHover) {
            return false;
        }
        m_hover = hover;
        m_removeHover = remove;
        m_pencilHover = pencil;
        return true;
    }

    bool OnMouseLeave() override {
        m_hover = -1;
        m_pencilHover = false;
        return true;
    }

    bool OnMouseDown(POINT pt) override {
        if (m_renaming >= 0 && PointInRect(pt, m_nameBox)) {
            EditTextClick(m_name, m_nameEdit, pt);
            return true;
        }
        return false;
    }

    bool OnMouseUp(POINT pt) override {
        const int hit = HitTest(pt);
        const int count = (int)m_desktops.names.size();
        // Renaming: a click in the box was the caret's (placed when pressed);
        // anywhere else it ends unsaved (on another's pencil, it goes on
        // there), and does nothing else.
        if (m_renaming >= 0) {
            if (PointInRect(pt, m_nameBox)) {
                return true;
            }
            const bool again = hit >= 0 && hit < count && hit != m_renaming &&
                               RenameShown() &&
                               PointInRect(pt, PencilRect(m_rows[hit]));
            StopRenaming();
            if (again) {
                StartRenaming(hit);
            }
            return true;
        }
        if (hit < 0) {
            return false;
        }
        // The pencil: that desktop's name typed in its row.
        if (hit < count && RenameShown() &&
            PointInRect(pt, PencilRect(m_rows[hit]))) {
            StartRenaming(hit);
            return true;
        }
        // Its "x": that desktop closed (Windows moves its windows to the
        // one beside it), going to it first; then, once Windows has closed
        // it, back to the one the user was on (see WM_APP_DESKTOPS).
        const bool remove = hit < count && CanRemove() &&
                            PointInRect(pt, RemoveRect(m_rows[hit]));
        Close();
        if (remove) {
            const int current = m_desktops.current;
            if (current >= 0 && current != hit) {
                g_desktopReturnTo = current > hit ? current - 1 : current;
                g_desktopReturnCount = (size_t)count - 1;
                g_desktopReturnUntil = NowSeconds() + 5;
                g_desktopCloseAt = hit;
                SwitchVirtualDesktop(hit);
            } else {
                PressKeys({VK_CONTROL, VK_LWIN, VK_F4});
            }
        } else if (hit < count) {
            SwitchVirtualDesktop(hit);
        } else if (hit == count) {
            PressKeys({VK_CONTROL, VK_LWIN, 'D'});
        } else {
            PressKeys({VK_LWIN, VK_TAB});
        }
        return false;
    }

    // Changed while open (switched with the keyboard, renamed).
    bool OnAppMessage(UINT msg, WPARAM, LPARAM) override {
        if (msg != WM_APP_DESKTOPS) {
            return false;
        }
        Load();
        // (A desktop closed or moved meanwhile: the row follows the one
        // being renamed, and renaming stops if it's gone.)
        if (m_renaming >= 0) {
            const int row = VirtualDesktopIndexOf(m_renamingId);
            if (row < 0 || row >= (int)m_desktops.names.size()) {
                StopRenaming();
            } else {
                m_renaming = row;
            }
        }
        Layout();
        return true;
    }

    // Renaming: Escape cancels (and doesn't close the list), Enter saves.
    bool OnKey(WPARAM key) override {
        if (m_renaming < 0) {
            return false;
        }
        if (key == VK_ESCAPE) {
            StopRenaming();
            return true;
        }
        return EditTextKey(m_name, m_nameEdit, key);
    }
    bool OnChar(WCHAR c) override {
        if (m_renaming < 0) {
            return false;
        }
        if (c == L'\r' || c == L'\n') {
            SaveName();
            return true;
        }
        if (c == 0x1B || c == L'\t') {
            return false;
        }
        return EditTextChar(m_name, m_nameEdit, c, kMaxDesktopName, m_hwnd);
    }
    bool AnimateContents(double) override {
        return AnimateTyping(m_renaming >= 0, false);
    }

   private:
    bool RenameShown() const {
        return DesktopRenameShown(WindowsBuildNumber(), g_desktopRenameState);
    }

    // The pencil, beside the "x" (or where it would be, with one desktop).
    D2D1_RECT_F PencilRect(const D2D1_RECT_F& row) const {
        const float width = std::round((CanRemove() ? 60 : 30) * m_scale);
        return {row.right - width, row.top,
                row.right - width + std::round(30 * m_scale), row.bottom};
    }

    void StartRenaming(int row) {
        // (Its ID kept: the one renamed even if the rows change meanwhile.)
        if (!VirtualDesktopIdAt(row, &m_renamingId)) {
            return;
        }
        m_renaming = row;
        m_name = m_desktops.names[row];
        m_nameEdit.Reset();
        m_nameEdit.anchor = 0;
        m_nameEdit.caret = m_name.size();
        g_lastTyped = NowSeconds();
        m_pencilHover = false;
        Layout();
        StartIslandAnimation();
    }

    void StopRenaming() {
        m_renaming = -1;
        m_name.clear();
        m_nameEdit.Reset();
        Layout();
        StartIslandAnimation();
    }

    // Enter: the new name goes to Windows (on a thread of its own); the list
    // shows it once Windows has it, through the desktops' watch.
    void SaveName() {
        const int row = m_renaming;
        const GUID id = m_renamingId;
        const std::wstring name = CleanDesktopName(m_name);
        StopRenaming();
        if (row < 0 || row >= (int)m_desktops.names.size() ||
            name == m_desktops.names[row] || VirtualDesktopIndexOf(id) < 0) {
            return;
        }
        StartRenameThread(new DesktopRenameRequest{id, name, false, m_hwnd});
    }

    // Asked once, when the list first opens on a build that may have it.
    void ProbeRename() {
        int unknown = 0;
        if (DesktopRenameBuild(WindowsBuildNumber()) &&
            g_desktopRenameState.compare_exchange_strong(unknown, 3) &&
            !StartRenameThread(
                new DesktopRenameRequest{{}, {}, true, m_hwnd})) {
            g_desktopRenameState = 0;
        }
    }

    // (False when the thread couldn't start: the request is let go.)
    bool StartRenameThread(DesktopRenameRequest* request) {
        if (StartOwningThread(m_workers, DesktopRenameThreadProc, request)) {
            return true;
        }
        delete request;
        return false;
    }

    void Load() {
        AcquireSRWLockShared(&g_desktopsLock);
        m_desktops = g_desktops;
        ReleaseSRWLockShared(&g_desktopsLock);
    }

    void Layout() {
        const float s = m_scale;
        const float padding = std::round(8 * s);
        const float width = std::round(260 * s);
        const float row = std::round(36 * s);
        float y = padding;
        m_rows.clear();
        // The desktops, then a line, "New desktop" and "Task view".
        const size_t rows = m_desktops.names.size() + 2;
        for (size_t i = 0; i < rows; i++) {
            if (i == m_desktops.names.size()) {
                y += std::round(7 * s);
            }
            m_rows.push_back({padding, y, width - padding, y + row});
            y += row;
        }
        m_size = {(LONG)width, (LONG)std::ceil(y + padding)};
        // The box of the name being typed, in its row.
        m_nameBox = {};
        if (m_renaming >= 0 && m_renaming < (int)m_rows.size()) {
            const D2D1_RECT_F& at = m_rows[m_renaming];
            m_nameBox = {at.left + std::round(36 * s),
                         at.top + std::round(4 * s),
                         at.right - std::round(8 * s),
                         at.bottom - std::round(4 * s)};
        }
    }

    int HitTest(POINT pt) const { return RectIndexAt(m_rows, pt); }

    // The rows' icons (a little bigger than the texts' ones).
    winrt::com_ptr<IDWriteTextFormat> m_rowIcons;
    VirtualDesktops m_desktops;
    std::vector<D2D1_RECT_F> m_rows;
    int m_hover = -1;
    bool m_removeHover = false;
    bool m_pencilHover = false;
    // The row being renamed (-1 none), its desktop's ID, its text, caret
    // and box.
    int m_renaming = -1;
    GUID m_renamingId{};
    std::wstring m_name;
    TextEdit m_nameEdit;
    D2D1_RECT_F m_nameBox{};
    // The threads asking Windows (see DesktopRenameThreadProc).
    std::vector<HANDLE> m_workers;

    // Not the last one; not while the current one isn't known (Windows'
    // shortcut closes the current one, after going to the one clicked).
    bool CanRemove() const {
        return m_desktops.names.size() > 1 && m_desktops.current >= 0;
    }

    D2D1_RECT_F RemoveRect(const D2D1_RECT_F& row) const {
        return {row.right - std::round(30 * m_scale), row.top, row.right,
                row.bottom};
    }
};

void DesktopsPanel::Draw(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush) {
    if (!m_textFormat || !m_rowIcons) {
        return;
    }
    const float s = m_scale;
    const float radius = std::round(8 * s);
    const float icon = std::round(36 * s);
    const int count = (int)m_desktops.names.size();
    for (int i = 0; i < (int)m_rows.size(); i++) {
        const D2D1_RECT_F& row = m_rows[i];
        const bool current = i == m_desktops.current;
        const float lit = Hover(HoverKey(6500, i), m_hover == i);
        if (current || lit > 0.01f) {
            brush->SetColor(current ? Accent(0.18f + 0.08f * lit)
                                    : Fg(0.09f * lit));
            GlassFill(target, {row, radius, radius}, brush);
        }
        const WCHAR glyph = i < count        ? (WCHAR)0xE7F4
                            : i == count     ? (WCHAR)0xE710
                                             : (WCHAR)0xE7C4;
        brush->SetColor(current ? Accent(1) : Fg(0.8f));
        DrawGlyph(target, &glyph, 1, m_rowIcons.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        // Being renamed: its box in place of the name (its default name as
        // the hint, for an empty one).
        if (i == m_renaming) {
            const std::wstring hint =
                std::wstring(Tr(L"Desktop", L"Área de trabalho")) + L" " +
                std::to_wstring(i + 1);
            DrawTextBox(target, brush, m_nameBox, m_name, m_nameEdit,
                        hint.c_str(), true);
            continue;
        }
        const std::wstring text =
            i < count    ? DesktopName(m_desktops, i)
            : i == count ? std::wstring(Tr(L"New desktop",
                                           L"Nova área de trabalho"))
                         : std::wstring(Tr(L"Task view",
                                           L"Visão de tarefas"));
        // (Room for the pencil too, under the mouse.)
        const bool pencilRoom =
            m_hover == i && i < count && CanRemove() && RenameShown();
        brush->SetColor(Fg(0.92f));
        target->DrawText(text.c_str(), (UINT32)text.size(), m_textFormat.get(),
                         {row.left + icon, row.top,
                          row.right - std::round((pencilRoom ? 62 : 32) * s),
                          row.bottom},
                         brush);
        // Under the mouse, an "x" to close it (not the last one).
        if (m_hover == i && i < count && CanRemove()) {
            const WCHAR close = 0xE711;
            brush->SetColor(m_removeHover ? D2D1::ColorF(1, 0.36f, 0.3f, 1)
                                          : Fg(0.55f));
            DrawGlyph(target, &close, 1, m_rowIcons.get(), RemoveRect(row),
                      brush);
        }
        // And a pencil beside it, to rename it (where Windows lets it).
        if (m_hover == i && i < count && RenameShown()) {
            const WCHAR pencilGlyph = kGlyphPencil;
            brush->SetColor(m_pencilHover ? Fg(0.95f) : Fg(0.55f));
            DrawGlyph(target, &pencilGlyph, 1, m_rowIcons.get(),
                      PencilRect(row), brush);
        }
    }
    // The line before "New desktop".
    if (count < (int)m_rows.size()) {
        const float lineY = m_rows[count].top - std::round(4 * s);
        brush->SetColor(Fg(0.12f));
        target->FillRectangle({m_rows[count].left + std::round(12 * s), lineY,
                               m_rows[count].right - std::round(12 * s),
                               lineY + 1},
                              brush);
    }
}

