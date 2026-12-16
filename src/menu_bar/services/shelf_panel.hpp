#pragma once
// The shelf's item clicked: its files, each with its thumbnail (or its
// type's icon), its name and its folder; one dragged out goes into the app
// it's dropped on (copied or moved as chosen for the folders' panel, or as
// the app does), a click opens it, its "x" takes it off; "Clear" empties
// the shelf. Its files stay where they are.
class ShelfPanel : public Panel {
   public:
    // Its files changed: shown as they are (`toTop`: from the newest, the
    // ones just dropped on the pill).
    void Refresh(bool toTop) {
        if (IsOpen()) {
            if (toTop) {
                m_top = 0;
            }
            Layout();
            Render();
        }
    }

   protected:
    void Prepare(float scale) override {
        Wic();
        if (FormatsStale(scale)) {
            m_iconFormat = MakeFormat(IconFont(), DWRITE_FONT_WEIGHT_NORMAL,
                                      14 * scale);
            m_bigIconFormat = MakeFormat(IconFont(), DWRITE_FONT_WEIGHT_NORMAL,
                                         26 * scale);
            m_titleFormat =
                MakeFormat(L"Segoe UI Variable Text",
                           DWRITE_FONT_WEIGHT_SEMI_BOLD, 13 * scale,
                           DWRITE_TEXT_ALIGNMENT_LEADING);
            m_nameFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           12.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_folderFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_buttonFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_CENTER);
            for (auto* format : {m_nameFormat.get(), m_folderFormat.get()}) {
                if (format) {
                    DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER,
                                             0, 0};
                    format->SetTrimming(&trimming, nullptr);
                }
            }
            m_icons.clear();
            m_thumbs.ForgetBitmaps();
        }
        Layout();
    }

    void OnOpen() override {
        if (PruneShelf()) {
            AfterPrune();
        }
        m_top = 0;
        m_hover = {};
        m_press = -1;
        m_asking = false;
        m_dragOnce = 0;
        m_icons.clear();
        m_kinds.clear();
        m_thumbs.ForgetBitmaps();
        m_thumbs.ForgetFailed();
        Layout();
    }

    // (Not closed while one of its files is being dragged into an app.)
    bool StaysWhenDeactivated() const override { return m_dragging; }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override {
        if (!m_titleFormat || !m_nameFormat || !m_folderFormat ||
            !m_buttonFormat || !m_iconFormat || !m_bigIconFormat) {
            return;
        }
        const float s = m_scale;
        const auto& files = Shelf();
        brush->SetColor(Fg(0.95f));
        PCWSTR title = Tr(L"Shelf", L"Prateleira");
        target->DrawText(title, (UINT32)wcslen(title), m_titleFormat.get(),
                         m_title, brush);
        // "Clear all" (only with something on it).
        if (!files.empty()) {
            const float lit = Hover(HoverKey(6600, 0), m_hover.clear);
            const float radius = (m_clear.bottom - m_clear.top) / 2;
            brush->SetColor(Fg(0.1f + 0.08f * lit));
            GlassFill(target, {m_clear, radius, radius}, brush);
            brush->SetColor(Fg(0.9f));
            PCWSTR clear = Tr(L"Clear all", L"Limpar tudo");
            target->DrawText(clear, (UINT32)wcslen(clear),
                             m_buttonFormat.get(), m_clear, brush);
            // "Share" beside it: Windows' share window for all of them.
            const float shared = Hover(HoverKey(6600, 1), m_hover.shareAll);
            brush->SetColor(Fg(0.1f + 0.08f * shared));
            GlassFill(target, {m_shareAll, radius, radius}, brush);
            brush->SetColor(Fg(0.9f));
            PCWSTR share = Tr(L"Share", L"Compartilhar");
            target->DrawText(share, (UINT32)wcslen(share),
                             m_buttonFormat.get(), m_shareAll, brush);
        }
        if (files.empty()) {
            const WCHAR glyph = 0xE7B8;
            brush->SetColor(Fg(0.35f));
            DrawGlyph(target, &glyph, 1, m_bigIconFormat.get(), m_emptyIcon,
                      brush);
            PCWSTR how = Tr(L"Drop files on the pill to keep them here, then "
                            L"drag them into another app",
                            L"Solte arquivos na pílula para guardá-los aqui, "
                            L"depois arraste para outro app");
            brush->SetColor(Fg(0.55f));
            target->DrawText(how, (UINT32)wcslen(how), m_folderFormat.get(),
                             m_emptyText, brush);
            return;
        }
        const float radius = std::round(8 * s);
        const float pad = std::round(8 * s);
        const float thumb = m_rowHeight - pad;
        target->PushAxisAlignedClip(m_list, D2D1_ANTIALIAS_MODE_ALIASED);
        for (int i = m_top; i < (int)files.size(); i++) {
            const D2D1_RECT_F row = RowRect(i);
            if (row.top >= m_list.bottom) {
                break;
            }
            const std::wstring& path = files[i];
            const bool lit = m_hover.row == i;
            const float shown = Hover(row, lit);
            if (shown > 0.01f) {
                brush->SetColor(Fg(0.09f * shown));
                GlassFill(target, {row, radius, radius}, brush);
            }
            const D2D1_RECT_F box{row.left + pad / 2, row.top + pad / 2,
                                  row.left + pad / 2 + thumb,
                                  row.bottom - pad / 2};
            ID2D1Bitmap* picture =
                g_settings.islandFolderThumbnails || HasOwnFileIcon(path)
                    ? m_thumbs.Get(target, Wic(), m_hwnd, path,
                                   (int)std::ceil(thumb))
                    : nullptr;
            if (!picture) {
                picture = TypeIcon(target, path, IsFolder(path));
            }
            if (picture) {
                // (A thumbnail at its proportions; an icon at its size, not
                // stretched blurry.)
                const D2D1_SIZE_F size = picture->GetSize();
                const D2D1_RECT_F inBox =
                    size.width >= thumb || size.height >= thumb
                        ? box
                        : D2D1_RECT_F{(box.left + box.right - size.width) / 2,
                                      (box.top + box.bottom - size.height) / 2,
                                      (box.left + box.right + size.width) / 2,
                                      (box.top + box.bottom + size.height) / 2};
                DrawBitmapSmooth(target, picture, FitInBox(size, inBox));
            }
            const size_t slash = path.find_last_of(L'\\');
            const std::wstring name =
                slash == std::wstring::npos ? path : path.substr(slash + 1);
            const std::wstring where =
                slash == std::wstring::npos ? L"" : path.substr(0, slash);
            const float textLeft = box.right + std::round(10 * s);
            const float textRight =
                row.right - std::round(lit ? 60 : 10) * s;
            const float middle = (row.top + row.bottom) / 2;
            brush->SetColor(Fg(0.95f));
            target->DrawText(name.c_str(), (UINT32)name.size(),
                             m_nameFormat.get(),
                             {textLeft, row.top + pad / 2, textRight, middle},
                             brush);
            brush->SetColor(Fg(0.5f));
            target->DrawText(where.c_str(), (UINT32)where.size(),
                             m_folderFormat.get(),
                             {textLeft, middle, textRight,
                              row.bottom - pad / 2},
                             brush);
            if (lit) {
                const WCHAR share = 0xE72D;
                brush->SetColor(m_hover.share ? Fg(0.95f) : Fg(0.55f));
                DrawGlyph(target, &share, 1, m_iconFormat.get(),
                          ShareRect(row), brush);
                const WCHAR close = 0xE711;
                brush->SetColor(m_hover.remove
                                    ? D2D1::ColorF(1, 0.36f, 0.3f, 1)
                                    : Fg(0.55f));
                DrawGlyph(target, &close, 1, m_iconFormat.get(),
                          RemoveRect(row), brush);
            }
        }
        target->PopAxisAlignedClip();
        if (m_asking) {
            DrawAsk(target, brush);
        }
    }

    // Copy or move? (a file dragged out, asked as the folders panel does.)
    void DrawAsk(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
        const float s = m_scale;
        const float r = std::round(10 * s);
        brush->SetColor(Fg(0.06f));
        GlassFill(target, {m_askRect, r, r}, brush);
        PCWSTR question = Tr(L"Files dragged out of the island are:",
                             L"Arquivos arrastados para fora da ilha são:");
        brush->SetColor(Fg(0.9f));
        target->DrawText(question, (UINT32)wcslen(question),
                         m_nameFormat.get(),
                         {m_askRect.left + std::round(10 * s),
                          m_askRect.top + std::round(6 * s),
                          m_askRect.right - std::round(10 * s),
                          m_askRect.top + std::round(28 * s)},
                         brush);
        auto button = [&](const D2D1_RECT_F& rect, PCWSTR text, bool lit) {
            const float radius = (rect.bottom - rect.top) / 2;
            brush->SetColor(lit ? Accent(1) : Fg(0.12f));
            GlassFill(target, {rect, radius, radius}, brush);
            brush->SetColor(lit ? AccentInk(1) : Fg(0.9f));
            target->DrawText(text, (UINT32)wcslen(text), m_buttonFormat.get(),
                             rect, brush);
        };
        button(m_askCopy, Tr(L"Copied", L"Copiados"),
               m_hover.ask == kAskCopy);
        button(m_askMove, Tr(L"Moved", L"Movidos"), m_hover.ask == kAskMove);
        DrawRememberChoice(target, brush, m_askRememberRect, m_askRemember,
                           m_hover.ask == kAskRemember, s, m_iconFormat.get(),
                           m_folderFormat.get());
    }

    bool OnMouseMove(POINT pt) override {
        // A file held: dragged out once the mouse moves a little.
        if (m_press >= 0 && !m_dragging) {
            POINT cursor{};
            GetCursorPos(&cursor);
            const float reach = std::round(6 * m_scale);
            if (std::abs(cursor.x - m_pressAt.x) >= reach ||
                std::abs(cursor.y - m_pressAt.y) >= reach) {
                const int row = m_press;
                m_press = -1;
                if (GetCapture() == m_hwnd) {
                    ReleaseCapture();
                }
                DragOut(row);
                return true;
            }
            return false;
        }
        return SetHover(m_hover, HitTest(pt));
    }

    bool OnMouseLeave() override {
        return SetHover(m_hover, Hit{});
    }

    bool OnMouseDown(POINT pt) override {
        const Hit hit = HitTest(pt);
        if (hit.row >= 0 && !hit.remove && !hit.share) {
            m_press = hit.row;
            GetCursorPos(&m_pressAt);
            SetCapture(m_hwnd);
        }
        return false;
    }

    void OnCaptureLost() override { m_press = -1; }

    bool OnMouseUp(POINT pt) override {
        const int pressed = m_press;
        m_press = -1;
        if (GetCapture() == m_hwnd) {
            ReleaseCapture();
        }
        const Hit hit = HitTest(pt);
        const auto& files = Shelf();
        // Copy or move, asked: kept if chosen to be remembered (in the
        // island's settings too), otherwise for the next drag only; the file
        // is dragged again.
        if (hit.ask == kAskRemember) {
            m_askRemember = !m_askRemember;
            return true;
        }
        if (hit.ask == kAskCopy || hit.ask == kAskMove) {
            ApplyCopyMoveChoice(hit.ask, m_askRemember, &m_dragOnce);
            m_asking = false;
            Layout();
            Render();
            return true;
        }
        if (hit.clear) {
            ClearShelf();
            AfterChange();
            return true;
        }
        if (hit.shareAll) {
            Share(files, m_shareAll);
            return false;
        }
        if (hit.row < 0 || hit.row >= (int)files.size()) {
            return false;
        }
        if (hit.remove) {
            RemoveFromShelf(files[hit.row]);
            AfterChange();
            return true;
        }
        if (hit.share) {
            Share({files[hit.row]}, ShareRect(RowRect(hit.row)));
            return false;
        }
        // A click (not a drag): it opens.
        if (pressed == hit.row) {
            const std::wstring path = files[hit.row];
            Close();
            OpenPath(path);
        }
        return false;
    }

    // The wheel scrolls a list longer than the panel.
    bool OnWheel(int delta) override {
        const int rows = (int)Shelf().size();
        m_wheelRest += delta;
        const int steps = m_wheelRest / (WHEEL_DELTA / 2);
        m_wheelRest -= steps * (WHEEL_DELTA / 2);
        const int top =
            std::clamp(m_top - steps, 0, std::max(0, rows - m_shownRows));
        if (top == m_top) {
            return false;
        }
        m_top = top;
        m_hover = {};
        return true;
    }

    bool OnAppMessage(UINT msg, WPARAM, LPARAM lParam) override {
        if (msg == WM_APP_SHELF_SHARE) {
            EndShareThread();
            ShowShare(std::unique_ptr<ShareJob>((ShareJob*)lParam));
            return false;
        }
        if (msg != WM_APP_FILE_THUMBNAIL) {
            return false;
        }
        m_thumbs.Take(lParam);
        return true;
    }

    // The island going away with the files still being made: the thread is
    // waited for, and what it posted (to this window, about to go) freed.
    void OnDestroy() override {
        m_thumbs.Stop();
        const bool sharing = m_shareThread != nullptr;
        EndShareThread();
        MSG msg;
        if (sharing && PeekMessage(&msg, m_hwnd, WM_APP_SHELF_SHARE,
                                   WM_APP_SHELF_SHARE, PM_REMOVE)) {
            delete (ShareJob*)msg.lParam;
        }
    }

   private:
    struct Hit {
        int row = -1;
        bool remove = false;
        // A row's share button, and the header's (all of them).
        bool share = false;
        bool shareAll = false;
        bool clear = false;
        // The question's parts (see kAskCopy).
        int ask = 0;
        bool operator==(const Hit&) const = default;
    };
    static constexpr int kShownMost = 7;

    // Its files changed here: the panel and the pill follow (closed once
    // it's empty).
    void AfterChange();
    // Files gone dropped as it opens: the pills' counts and items again.
    void AfterPrune();

    // Windows' share window for these files (the ones on this PC, no
    // folders), under `from`: they're made into StorageFiles on a thread,
    // then OnAppMessage shows the window.
    void Share(const std::vector<std::wstring>& paths,
               const D2D1_RECT_F& from) {
        // (One being made, or made with its window still to show: a click
        // again waits; OnAppMessage lets the thread go.)
        if (m_shareThread) {
            return;
        }
        auto job = std::make_unique<ShareJob>();
        job->paths = ShareableFiles(paths);
        if (job->paths.empty()) {
            NoticeNothingToShare();
            return;
        }
        job->panel = m_hwnd;
        job->anchor = {(LONG)std::round((from.left + from.right) / 2),
                       (LONG)std::round(from.bottom)};
        ClientToScreen(m_hwnd, &job->anchor);
        m_shareThread =
            CreateThread(nullptr, 0, ShareThreadProc, job.get(), 0, nullptr);
        if (m_shareThread) {
            job.release();
        }
    }

    static void NoticeNothingToShare() {
        ShowIslandNotice(
            0xE7BA, 0xFF9F0A,
            Tr(L"Nothing to share", L"Nada para compartilhar"),
            Tr(L"Only files on this PC can be shared, not folders",
               L"Só dá para compartilhar arquivos deste PC, não pastas"));
    }

    void EndShareThread() {
        if (m_shareThread) {
            WaitForSingleObject(m_shareThread, 5000);
            CloseHandle(m_shareThread);
            m_shareThread = nullptr;
        }
    }

    // The files are ready (or none could be opened): the window shows.
    void ShowShare(std::unique_ptr<ShareJob> job) {
        if (job->items.empty()) {
            NoticeNothingToShare();
        } else if (!ShowShareWindow(std::move(job->items), job->anchor)) {
            ShowIslandNotice(
                0xE7BA, 0xFF9F0A,
                Tr(L"Windows' share window didn't open",
                   L"A janela de compartilhar do Windows não abriu"),
                Tr(L"Try again, or share the file from Explorer",
                   L"Tente de novo, ou compartilhe o arquivo pelo "
                   L"Explorador"));
        }
    }

    // A file dragged into another app: copied or moved as chosen for the
    // folders' panel (asked like there); off the shelf once it's moved
    // away.
    void DragOut(int row) {
        const auto& files = Shelf();
        if (row < 0 || row >= (int)files.size()) {
            return;
        }
        const std::wstring path = files[row];
        // Asked first (the question shows under the list, then it's dragged
        // again).
        const int choice =
            m_dragOnce ? m_dragOnce : g_settings.islandFolderDrag;
        if (FolderDragAsks(choice)) {
            m_asking = true;
            m_askRemember = choice == 0;
            Layout();
            return;
        }
        m_dragOnce = 0;
        PVOID redirection = nullptr;
        const bool unredirected =
            !Wow64WindowsFolderOf(path).empty() &&
            Wow64DisableWow64FsRedirection(&redirection) != FALSE;
        winrt::com_ptr<IShellItem> item;
        winrt::com_ptr<IDataObject> data;
        const bool found =
            SUCCEEDED(SHCreateItemFromParsingName(path.c_str(), nullptr,
                                                  IID_PPV_ARGS(item.put()))) &&
            SUCCEEDED(item->BindToHandler(nullptr, kBHID_DataObject,
                                          IID_PPV_ARGS(data.put())));
        if (unredirected) {
            Wow64RevertWow64FsRedirection(redirection);
        }
        if (!found) {
            // (Gone from its place: off the shelf.)
            RemoveFromShelf(path);
            AfterChange();
            return;
        }
        const DWORD allowed =
            choice == 2 ? DROPEFFECT_MOVE : DROPEFFECT_COPY;
        m_dragging = true;
        DWORD effect = DROPEFFECT_NONE;
        SHDoDragDrop(m_hwnd, data.get(), nullptr, allowed, &effect);
        m_dragging = false;
        if (effect == DROPEFFECT_MOVE ||
            (IsLocalDrivePath(path) &&
             GetFileAttributes(path.c_str()) == INVALID_FILE_ATTRIBUTES)) {
            RemoveFromShelf(path);
            AfterChange();
            PetHearsFileMove();
        }
    }

    ID2D1Bitmap* TypeIcon(ID2D1RenderTarget* target,
                          const std::wstring& path,
                          bool folder) {
        // (The type of the name only, after the last backslash.)
        const size_t slash = path.find_last_of(L'\\');
        return CachedTypeIcon(
            m_icons, target, Wic(),
            FileTypeKey(std::wstring_view(path).substr(
                            slash == std::wstring::npos ? 0 : slash + 1),
                        folder),
            true);
    }

    // Whether a path is a folder, asked once (not each frame; one on
    // another computer is taken for a file).
    bool IsFolder(const std::wstring& path) {
        for (const auto& [kept, folder] : m_kinds) {
            if (kept == path) {
                return folder;
            }
        }
        const bool folder = IsLocalDrivePath(path) &&
                            PathIsDirectory(path.c_str()) != FALSE;
        m_kinds.push_back({path, folder});
        return folder;
    }

    D2D1_RECT_F RowRect(int i) const {
        const float top = m_list.top + (i - m_top) * m_rowHeight;
        return {m_list.left, top, m_list.right, top + m_rowHeight};
    }

    D2D1_RECT_F RemoveRect(const D2D1_RECT_F& row) const {
        return {row.right - std::round(30 * m_scale), row.top,
                row.right - std::round(4 * m_scale), row.bottom};
    }

    // A row's share button, left of its "x".
    D2D1_RECT_F ShareRect(const D2D1_RECT_F& row) const {
        return {row.right - std::round(56 * m_scale), row.top,
                row.right - std::round(30 * m_scale), row.bottom};
    }

    Hit HitTest(POINT pt) const {
        Hit hit;
        const auto& files = Shelf();
        if (m_asking) {
            hit.ask = CopyMoveAskHit(pt, m_askCopy, m_askMove,
                                     m_askRememberRect);
            if (hit.ask) {
                return hit;
            }
        }
        if (!files.empty() && PointInRect(pt, m_clear)) {
            hit.clear = true;
            return hit;
        }
        if (!files.empty() && PointInRect(pt, m_shareAll)) {
            hit.shareAll = true;
            return hit;
        }
        if (!PointInRect(pt, m_list)) {
            return hit;
        }
        const int row =
            m_top + (int)std::floor((pt.y - m_list.top) / m_rowHeight);
        if (row < 0 || row >= (int)files.size()) {
            return hit;
        }
        hit.row = row;
        hit.remove = PointInRect(pt, RemoveRect(RowRect(row)));
        hit.share = PointInRect(pt, ShareRect(RowRect(row)));
        return hit;
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(340 * s);
        const float padding = std::round(12 * s);
        m_rowHeight = std::round(52 * s);
        m_title = {padding + std::round(4 * s), padding, width - padding,
                   padding + std::round(26 * s)};
        // (Room for "Clear all" in the longer languages.)
        const float buttonWidth = std::round(96 * s);
        m_clear = {width - padding - buttonWidth, padding + std::round(1 * s),
                   width - padding, padding + std::round(25 * s)};
        // ("Share" beside it.)
        m_shareAll = {m_clear.left - std::round(6 * s) - std::round(80 * s),
                      m_clear.top, m_clear.left - std::round(6 * s),
                      m_clear.bottom};
        const float top = m_title.bottom + std::round(6 * s);
        const int rows = (int)Shelf().size();
        // (As many as fit on a short screen, at least one.)
        const int fit =
            std::max(1, (int)((MaxHeight() - top - padding) / m_rowHeight));
        m_shownRows = std::min({rows, kShownMost, fit});
        m_top = std::clamp(m_top, 0, std::max(0, rows - m_shownRows));
        if (rows == 0) {
            const float icon = std::round(40 * s);
            m_emptyIcon = {(width - icon) / 2, top, (width + icon) / 2,
                           top + icon};
            m_emptyText = {padding + std::round(6 * s),
                           m_emptyIcon.bottom + std::round(4 * s),
                           width - padding - std::round(6 * s),
                           m_emptyIcon.bottom + std::round(40 * s)};
            m_list = {};
            m_size = {(LONG)width, (LONG)std::ceil(m_emptyText.bottom + padding)};
            return;
        }
        m_list = {padding, top, width - padding,
                  top + m_shownRows * m_rowHeight};
        float bottom = m_list.bottom;
        // The question about files dragged out, under the list.
        m_askRect = m_askCopy = m_askMove = m_askRememberRect = {};
        if (m_asking) {
            const float gap = std::round(8 * s);
            const float askTop = bottom + gap;
            const float button = std::round(30 * s);
            const float right = width - padding;
            m_askRect = {padding, askTop, right, askTop + std::round(96 * s)};
            const float buttons = askTop + std::round(30 * s);
            const float half = (right - padding - gap) / 2;
            m_askCopy = {padding + std::round(8 * s), buttons, padding + half,
                         buttons + button};
            m_askMove = {padding + half + gap, buttons,
                         right - std::round(8 * s), buttons + button};
            m_askRememberRect = {padding, buttons + button + std::round(4 * s),
                                 right, m_askRect.bottom};
            bottom = m_askRect.bottom;
        }
        m_size = {(LONG)width, (LONG)std::ceil(bottom + padding)};
    }

    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_bigIconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_titleFormat;
    winrt::com_ptr<IDWriteTextFormat> m_nameFormat;
    winrt::com_ptr<IDWriteTextFormat> m_folderFormat;
    winrt::com_ptr<IDWriteTextFormat> m_buttonFormat;
    float m_rowHeight = 0;
    int m_top = 0;
    int m_shownRows = 0;
    int m_wheelRest = 0;
    Hit m_hover;
    // The file held (dragged out once the mouse moves), where it was held
    // (on the screen), and one being dragged now.
    int m_press = -1;
    POINT m_pressAt{};
    bool m_dragging = false;
    D2D1_RECT_F m_title{}, m_clear{}, m_list{}, m_emptyIcon{}, m_emptyText{};
    // "Share" in the header, and the thread making the StorageFiles to
    // share (see Share).
    D2D1_RECT_F m_shareAll{};
    HANDLE m_shareThread = nullptr;
    // Copy or move? asked (see DragOut): its parts, "Remember my choice"
    // ticked or not, and a choice for the next drag only.
    bool m_asking = false;
    bool m_askRemember = true;
    int m_dragOnce = 0;
    D2D1_RECT_F m_askRect{}, m_askCopy{}, m_askMove{}, m_askRememberRect{};
    // Types' icons (an extension, or "\\" for folders), and the files'
    // thumbnails.
    std::vector<std::pair<std::wstring, winrt::com_ptr<ID2D1Bitmap>>> m_icons;
    ThumbnailCache m_thumbs;
    std::vector<std::pair<std::wstring, bool>> m_kinds;
};

////////////////////////////////////////////////////////////////////////////////
// The apps launcher (islandLauncher, #7058), like the apps menu of macOS: a
// grid on the pill opening the apps of the Start menu's "All apps", with a
// box to search them (typing filters them, ignoring case and accents; Enter
// opens the first one), the favorites (a star on each row), then all of
// them in alphabetical order. They're the shell's Apps folder
// (shell:AppsFolder, what Start lists: its shortcuts and the Store's apps,
// each once, with its name), read on a thread of the panel's as it opens
// (again when it opens a while later); their icons come one by one on
// another (see ThumbnailCache). Nothing runs before it's opened.

struct LauncherApp {
    std::wstring name;
    // Its name in the Apps folder: a packaged app's AppUserModelID, a
    // shortcut's own ID, or its program's path under a known folder.
    std::wstring id;
    // The program a shortcut opens, on a drive (for its folder button);
    // empty for packaged apps.
    std::wstring file;
    // Its program on another computer (a share, a mapped drive): no icon
    // asked, an offline server would hold the icons' thread.
    bool remote = false;
};
constexpr float kLauncherWidth = 360;
constexpr size_t kMaxLauncherFavorites = 64;
// The favorites (their IDs, one a line), the account's own (see
// UserValueName).
constexpr WCHAR kLauncherFavoritesName[] = L"launcherFavorites";
// Read again when it opens this long after the last read (an app installed
// or removed meanwhile).
constexpr double kLauncherRereadSeconds = 60;
// The list read (lParam: a LauncherListJob the panel takes).
constexpr UINT WM_APP_LAUNCHER_LIST = WM_APP + 120;
constexpr WCHAR kGlyphFolderOpen = 0xE838;
