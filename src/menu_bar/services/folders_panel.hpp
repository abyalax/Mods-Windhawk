#pragma once
class FoldersPanel : public EditingPanel, public DropTarget::Receiver {
   public:
    // Opened under files dragged out of another app, it doesn't take the
    // focus (a click elsewhere wouldn't close it): closed once they left it
    // without being dropped (dropped, it stays to show them; a click in it
    // and then elsewhere, or on the item, closes it).
    void CloseIfDragLeft() {
        if (IsOpen() && !m_filesOver && !m_keepOpen &&
            GetForegroundWindow() != m_hwnd) {
            Close();
        }
    }

   protected:
    void Prepare(float scale) override {
        Wic();
        PrepareFormats(scale);
        if (scale != m_rowScale) {
            m_rowScale = scale;
            m_rowFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           12.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_rowDateFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11.5f * scale, DWRITE_TEXT_ALIGNMENT_TRAILING);
            m_rowIconFormat = MakeFormat(IconFont(),
                                      DWRITE_FONT_WEIGHT_NORMAL, 14 * scale);
            m_rowSmallIconFormat = MakeFormat(IconFont(),
                                           DWRITE_FONT_WEIGHT_NORMAL,
                                           10 * scale);
            m_icons.clear();
            m_thumbs.ForgetBitmaps();
        }
        if (m_columns.empty()) {
            LoadPins();
        }
        Layout();
    }

    void OnOpen() override {
        m_icons.clear();
        m_thumbs.ForgetBitmaps();
        m_thumbs.ForgetFailed();
        m_previewSpot = {-1, -1};
        m_previewShown = false;
        m_order = FolderOrderOf(GetUserIntValue(L"folderOrder", 0, true));
        LoadPins();
        m_hover = {-1, -1};
        m_buttonHover = RowButton::None;
        EndPinDrag();
        EndFileDrag();
        ClearSearch();
        m_asking = false;
        m_askRemember = true;
        m_dragOnce = 0;
        m_arrivals.clear();
        m_dropped.clear();
        m_keepOpen = false;
        m_slideFrom = 0;
        m_leavingAt = 0;
        m_dropSpot = {-1, -1};
        m_drop.Register(m_hwnd, this);
        m_shown = true;
        Layout();
    }

    // Files just dropped in it: it stays though the window they came from
    // takes the focus (see DropAt), until it's clicked.
    bool StaysWhenDeactivated() const override { return m_keepOpen; }

    void OnClose() override {
        m_shown = false;
        m_keepOpen = false;
        StopWatching();
        KillTimer(m_hwnd, kFolderOpenTimerId);
        KillTimer(m_hwnd, kFolderChangeTimerId);
        m_changePending = false;
    }

    // A pinned row held: dragged up or down, it goes where it's let go (see
    // OnMouseMove, OnMouseUp).
    bool OnMouseDown(POINT pt) override {
        // (Clicked: a panel like the others again, see m_keepOpen.)
        m_keepOpen = false;
        if (SearchShown() && PointInRect(pt, m_searchBox)) {
            EditTextClick(m_search, m_searchEdit, pt);
            g_lastTyped = NowSeconds();
            return true;
        }
        RowButton button = RowButton::None;
        const Spot spot = HitTest(pt, &button);
        const FolderEntry* item = ItemAt(spot);
        // A file or a folder held in a folder's column: dragged out once the
        // mouse moves (see StartFileDrag).
        if (spot.column > 0 && item && button == RowButton::None &&
            (item->kind == FolderKind::File ||
             item->kind == FolderKind::Folder) &&
            !m_asking) {
            m_fileDrag = spot;
            // (On the screen: the panel still growing or sliding under a
            // mouse that stays isn't a drag.)
            GetCursorPos(&m_fileFrom);
            SetCapture(m_hwnd);
            return false;
        }
        if (spot.column != 0 || !item || !item->pinned ||
            button != RowButton::None) {
            return false;
        }
        m_dragRow = spot.row;
        m_dropRow = spot.row;
        m_dragFrom = pt;
        m_dragging = false;
        SetCapture(m_hwnd);
        return false;
    }

    void OnCaptureLost() override {
        if (m_dragRow >= 0) {
            EndPinDrag();
            Render();
        }
        m_fileDrag = {-1, -1};
    }

    // Typing searches the folder shown last (Escape clears it first).
    bool OnKey(WPARAM key) override {
        if (!SearchShown()) {
            return false;
        }
        if (key == VK_ESCAPE) {
            if (m_search.empty()) {
                return false;
            }
            ClearSearch();
            SearchAgain();
            return true;
        }
        const std::wstring before = m_search;
        const bool taken = EditTextKey(m_search, m_searchEdit, key);
        if (taken && m_search != before) {
            SearchAgain();
        }
        return taken;
    }
    bool OnChar(WCHAR c) override {
        if (!SearchShown() || c == L'\r' || c == L'\n' || c == L'\t' ||
            c == 0x1B) {
            return false;
        }
        const bool taken = EditTextChar(m_search, m_searchEdit, c, 80, m_hwnd);
        if (taken) {
            SearchAgain();
        }
        return taken;
    }
    bool AnimateContents(double) override {
        const bool typing = AnimateTyping(SearchShown(), false);
        const double now = NowSeconds();
        bool moving = false;
        for (const auto& column : m_columns) {
            moving = moving || now - column.shownAt < kRowsInSeconds ||
                     (column.loading &&
                      now - column.loadingSince < kReadingDelay);
        }
        std::erase_if(m_arrivals, [now](const auto& arrival) {
            return now - arrival.second >= kRowInSeconds;
        });
        // (Dropped files never shown are let go after a minute.)
        std::erase_if(m_dropped, [now](const Dropped& dropped) {
            return dropped.seenAt ? now - dropped.seenAt >= kDroppedSeconds
                                  : now - dropped.droppedAt > 60;
        });
        moving = moving || now - m_slideAt < kSlideSeconds ||
                 now - m_leavingAt < kSlideSeconds ||
                 std::any_of(m_dropped.begin(), m_dropped.end(),
                             [](const Dropped& dropped) {
                                 return dropped.seenAt > 0;
                             });
        return typing || moving || !m_arrivals.empty();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    // Files dragged over the panel (out of it, or out of Explorer, the
    // desktop...): dropped on a folder (its row, or a column's own folder
    // around its files), by that folder's own drop target. A folder held
    // under them a moment opens beside it.
    DWORD DragOverAt(IDataObject* data,
                     POINT screen,
                     DWORD keys,
                     DWORD allowed) override {
        IslandScope scope(Owner());
        m_filesOver = true;
        // (A column's order menu goes: its rows are where the files go.)
        if (CloseMenus()) {
            Layout();
        }
        const POINT pt = ScreenToContent(screen);
        Spot spot{-1, -1};
        const std::wstring folder = DropFolderAt(pt, &spot);
        if (!(spot == m_dropSpot)) {
            m_dropSpot = spot;
            m_hover = {-1, -1};
            KillTimer(m_hwnd, kFolderOpenTimerId);
            if (Navigable(spot) && m_columns[spot.column].opened != spot.row) {
                SetTimer(m_hwnd, kFolderOpenTimerId, kFolderOpenMs, nullptr);
            }
            Render();
        }
        const POINTL at{screen.x, screen.y};
        if (folder != m_dropFolder) {
            if (m_dropTarget) {
                m_dropTarget->DragLeave();
            }
            m_dropTarget = nullptr;
            m_dropFolder = folder;
            DWORD effect = allowed;
            if (!folder.empty()) {
                const winrt::com_ptr<IDropTarget> target =
                    FolderDropTargetOf(folder);
                if (target &&
                    SUCCEEDED(target->DragEnter(data, keys, at, &effect))) {
                    m_dropTarget = target;
                }
            }
        }
        DWORD effect = allowed;
        const winrt::com_ptr<IDropTarget> target = m_dropTarget;
        if (!target || FAILED(target->DragOver(keys, at, &effect))) {
            effect = DROPEFFECT_NONE;
        }
        return effect;
    }
    void DragGone() override {
        IslandScope scope(Owner());
        if (m_dropTarget) {
            m_dropTarget->DragLeave();
        }
        EndDropHover();
        CloseIfDragLeft();
    }
    DWORD DropAt(IDataObject* data,
                 POINT screen,
                 DWORD keys,
                 DWORD allowed) override {
        IslandScope scope(Owner());
        DWORD effect = allowed;
        // (Kept open from before: Windows' drop brings the window the files
        // came from to the front meanwhile.)
        const bool keptOpen = m_keepOpen;
        m_keepOpen = true;
        // (A move within a drive comes back as DROPEFFECT_NONE: Windows'
        // "optimized move", telling the source not to delete them again.
        // Dropped all the same.)
        // (A copy: the panel going while the folder's drop asks something
        // lets go of m_dropTarget, its Drop still running.)
        const winrt::com_ptr<IDropTarget> target = m_dropTarget;
        const bool dropped =
            target && SUCCEEDED(target->Drop(data, keys, {screen.x, screen.y},
                                             &effect));
        if (!m_hwnd) {
            return dropped ? effect : DROPEFFECT_NONE;
        }
        if (!dropped) {
            effect = DROPEFFECT_NONE;
            m_keepOpen = keptOpen;
        }
        // Dropped: the panel stays, the folder they went in opens beside its
        // row, and they're lit as they show up there.
        const Spot spot = m_dropSpot;
        const std::wstring folder = m_dropFolder;
        if (dropped) {
            NoteDropped(data, folder);
        }
        EndDropHover();
        if (dropped && spot.row >= 0 && Navigable(spot) &&
            m_columns[spot.column].opened != spot.row) {
            OpenColumn(spot);
        }
        CloseIfDragLeft();
        Render();
        return effect;
    }

    bool OnMouseMove(POINT pt) override {
        if (m_fileDrag.column >= 0) {
            const float reach = std::round(6 * m_scale);
            POINT cursor{};
            GetCursorPos(&cursor);
            if (std::abs(cursor.x - m_fileFrom.x) < reach &&
                std::abs(cursor.y - m_fileFrom.y) < reach) {
                return false;
            }
            const Spot spot = m_fileDrag;
            EndFileDrag();
            StartFileDrag(spot.column, spot.row);
            return true;
        }
        if (m_asking) {
            const int hover = AskHit(pt);
            if (hover == m_askHover) {
                return false;
            }
            m_askHover = hover;
            return true;
        }
        if (m_dragRow >= 0 && !m_columns.empty()) {
            if (!m_dragging && std::abs(pt.y - m_dragFrom.y) <
                                   std::round(5 * m_scale)) {
                return false;
            }
            m_dragging = true;
            const Column& pins = m_columns[0];
            const int row =
                pins.top + (int)std::floor((pt.y - pins.rect.top) / m_rowHeight);
            const int drop =
                std::clamp(row, 0, std::max(0, (int)m_pins.size() - 1));
            if (drop == m_dropRow) {
                return false;
            }
            m_dropRow = drop;
            return true;
        }
        RowButton button = RowButton::None;
        const Spot hover = HitTest(pt, &button);
        if (hover == m_hover && button == m_buttonHover) {
            return false;
        }
        m_hover = hover;
        m_buttonHover = button;
        FollowPreview();
        return true;
    }

    bool OnMouseLeave() override {
        m_hover = {-1, -1};
        m_buttonHover = RowButton::None;
        FollowPreview();
        return true;
    }

    bool OnMouseUp(POINT pt) override;
    bool OnTimer(UINT_PTR id) override;

    // The wheel scrolls the column under the mouse.
    bool OnWheel(int delta) override {
        const POINT pt = CursorInContent();
        for (size_t i = m_first; i < m_columns.size(); i++) {
            Column& column = m_columns[i];
            if (pt.x >= column.rect.left && pt.x < column.rect.right) {
                // (Its menu or a pin's icons shown: they all fit.)
                if (column.menu || !column.lookPin.empty()) {
                    return false;
                }
                // 3 rows a notch; a touchpad's smaller steps add up.
                m_wheelRest += delta;
                const int steps = m_wheelRest / (WHEEL_DELTA / 3);
                m_wheelRest -= steps * (WHEEL_DELTA / 3);
                // The rows it shows (the columns after the first start with
                // "Open in Explorer").
                const int shown =
                    (int)std::lround((column.rect.bottom - column.rect.top) /
                                     m_rowHeight) -
                    (i > 0 ? 1 : 0);
                const int rows = (int)column.items.size();
                const int top = std::clamp(column.top - steps, 0,
                                           std::max(0, rows - shown));
                if (top == column.top) {
                    return false;
                }
                column.top = top;
                m_hover = {-1, -1};
                return true;
            }
        }
        return false;
    }

    bool OnAppMessage(UINT msg, WPARAM wParam, LPARAM lParam) override;

    void OnDestroy() override {
        // The folders being read give up first, so the waits below are
        // short (another panel later gets a flag of its own).
        *m_readStop = true;
        m_readStop = std::make_shared<std::atomic<bool>>(false);
        m_drop.Revoke();
        m_dropTarget = nullptr;
        StopWatching();
        m_thumbs.Stop();
        EndLookColorDialog();
        // (A folder dialog still open is closed, see EndFileDialogThread;
        // all of them waited 5 seconds at most together, not each: reads
        // stuck on sleeping network drives are let go.) What the threads
        // posted to this window, about to go, is freed here.
        const ULONGLONG until = GetTickCount64() + 5000;
        for (HANDLE thread : m_threads) {
            do {
                EnumThreadWindows(GetThreadId(thread), CloseFileDialog, 0);
            } while (GetTickCount64() < until &&
                     WaitForSingleObject(thread, 100) == WAIT_TIMEOUT);
            CloseHandle(thread);
        }
        m_threads.clear();
        // (A network favorite still being looked at: canceled; it holds its
        // own copy of what it needs.)
        for (HANDLE thread : m_lookThreads) {
            CancelSynchronousIo(thread);
            WaitForSingleObject(thread, 5000);
            CloseHandle(thread);
        }
        m_lookThreads.clear();
        MSG msg;
        while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_FOLDER_LIST,
                                     WM_APP_FOLDER_PICKED, PM_REMOVE)) {
            if (msg.message == WM_APP_FOLDER_LIST) {
                delete (FolderListJob*)msg.lParam;
            } else {
                delete (FolderPickJob*)msg.lParam;
            }
        }
    }

   private:
    // Where a favorite file is, on a click (see FavoriteFilePlace): one on a
    // network share looked at on a thread, a moment at most (a server that's
    // off takes up to a minute to say so, and the island would stand still
    // meanwhile); no answer by then: away, its look canceled.
    FavoritePlace FavoritePlaceNow(const std::wstring& path) {
        const bool remote =
            path.starts_with(L"\\\\") ||
            (path.size() >= 3 &&
             GetDriveType(path.substr(0, 3).c_str()) == DRIVE_REMOTE);
        if (!remote) {
            return FavoriteFilePlace(path, true);
        }
        auto look = std::make_shared<FavoriteLook>();
        look->path = path;
        auto* own = new std::shared_ptr<FavoriteLook>(look);
        HANDLE thread =
            CreateThread(nullptr, 0, FavoriteLookProc, own, 0, nullptr);
        if (!thread) {
            delete own;
            return FavoritePlace::Away;
        }
        if (WaitForSingleObject(thread, kFavoriteLookMs) == WAIT_OBJECT_0) {
            CloseHandle(thread);
            return (FavoritePlace)look->place.load();
        }
        CancelSynchronousIo(thread);
        // (Still going: waited for when the panel goes; the ones done by
        // now let go.)
        DropFinishedThreads(m_lookThreads);
        m_lookThreads.push_back(thread);
        return FavoritePlace::Away;
    }
    std::vector<HANDLE> m_lookThreads;

    void EndFileDrag() {
        const bool held = m_fileDrag.column >= 0;
        m_fileDrag = {-1, -1};
        if (held && GetCapture() == m_hwnd) {
            ReleaseCapture();
        }
    }

    // A file or a folder dragged out, copied or moved as chosen (asked the
    // first time: the question shows under the columns, then it's dragged
    // again); Windows' own drag (its picture, the target's highlight).
    void StartFileDrag(int column, int row) {
        const FolderEntry* item = ItemAt({column, row});
        if (!item) {
            return;
        }
        const int choice =
            m_dragOnce ? m_dragOnce : g_settings.islandFolderDrag;
        if (FolderDragAsks(choice)) {
            m_asking = true;
            m_askHover = 0;
            m_askRemember = choice == 0;
            Layout();
            return;
        }
        m_dragOnce = 0;
        // (Under System32, found with the redirection off for a moment, as
        // the list was read: the 32-bit Windhawk process would look in
        // SysWOW64. The app it's dropped on gets the System32 path.)
        PVOID redirection = nullptr;
        const bool unredirected =
            !Wow64WindowsFolderOf(item->path).empty() &&
            Wow64DisableWow64FsRedirection(&redirection) != FALSE;
        winrt::com_ptr<IShellItem> shellItem;
        winrt::com_ptr<IDataObject> data;
        const bool found =
            SUCCEEDED(SHCreateItemFromParsingName(
                item->path.c_str(), nullptr, IID_PPV_ARGS(shellItem.put()))) &&
            SUCCEEDED(shellItem->BindToHandler(nullptr, kBHID_DataObject,
                                               IID_PPV_ARGS(data.put())));
        if (unredirected) {
            Wow64RevertWow64FsRedirection(redirection);
        }
        if (!found) {
            return;
        }
        // (Its column may change while it's dragged: a folder opening under
        // it, the list read again. The moved file's column follows by
        // itself, see WatchColumns.)
        m_dragOut = item->path;
        DWORD effect = DROPEFFECT_NONE;
        SHDoDragDrop(m_hwnd, data.get(), nullptr,
                     choice == 2 ? DROPEFFECT_MOVE : DROPEFFECT_COPY, &effect);
        if (effect == DROPEFFECT_MOVE ||
            (choice == 2 && IsLocalDrivePath(m_dragOut) &&
             GetFileAttributes(m_dragOut.c_str()) == INVALID_FILE_ATTRIBUTES)) {
            PetHearsFileMove();
        }
        m_dragOut.clear();
    }

    // The question's parts: its buttons and its box (0: none).
    int AskHit(POINT pt) const {
        return CopyMoveAskHit(pt, m_askCopy, m_askMove, m_askRememberRect);
    }

    // The list threads that ended let go (each read starts one).
    void ForgetEndedThreads() {
        DropFinishedThreads(m_threads);
    }

    // A folder's column read again (its rows as they are now; shown as they
    // were until then, the new ones coming in).
    void ReloadColumn(int index) {
        Column& column = m_columns[index];
        if (column.path.empty() || column.loading) {
            return;
        }
        if (column.reading) {
            column.readAgain = true;
            return;
        }
        auto* job = new FolderListJob{m_hwnd,        column.path,  index,
                                      m_generation,  {},           column.order,
                                      column.filter, true};
        job->stop = m_readStop;
        ForgetEndedThreads();
        if (HANDLE thread =
                CreateThread(nullptr, 0, FolderListThreadProc, job, 0, nullptr)) {
            m_threads.push_back(thread);
            column.reading = true;
        } else {
            delete job;
        }
    }

    // The folders shown are watched while the panel is open (only those, and
    // only then, on a thread of their own): a file added, removed or renamed
    // in one, by anything, reads its column again (see OnAppMessage,
    // OnTimer).
    void WatchColumns() {
        std::vector<std::wstring> paths;
        for (size_t i = 1; m_shown && i < m_columns.size(); i++) {
            const std::wstring& path = m_columns[i].path;
            if (!path.empty() && !path.starts_with(kPlacePrefix)) {
                paths.push_back(path);
            }
        }
        // And the folders of the favorite files on this computer's drives:
        // one deleted, moved or renamed leaves the list (see CheckFavorites),
        // nothing looked at meanwhile (a disk that's stopped stays so). With
        // favorites, the thread also notices a drive coming or going.
        bool favorites = m_shown && !m_hiddenPins.empty();
        for (const auto& pin : m_pins) {
            if (!m_shown || !pin.starts_with(kFilePinPrefix)) {
                continue;
            }
            favorites = true;
            const std::wstring path = pin.substr(wcslen(kFilePinPrefix));
            const size_t slash = path.find_last_of(L'\\');
            if (slash == std::wstring::npos || !IsLocalDrivePath(path)) {
                continue;
            }
            const std::wstring folder = path.substr(0, slash + 1);
            if (std::none_of(paths.begin(), paths.end(),
                             [&](const std::wstring& each) {
                                 return _wcsicmp(FolderKey(each).c_str(),
                                                 FolderKey(folder).c_str()) ==
                                        0;
                             })) {
                paths.push_back(folder);
            }
        }
        const bool wanted = !paths.empty() || favorites;
        if (paths == m_watchedPaths && wanted == m_watchWanted) {
            return;
        }
        if (!wanted) {
            StopWatching();
            return;
        }
        m_watchWanted = true;
        m_watchedPaths = paths;
        if (m_watchThread) {
            AcquireSRWLockExclusive(&m_watch->lock);
            m_watch->paths = std::move(paths);
            m_watchSet = ++m_watch->set;
            ReleaseSRWLockExclusive(&m_watch->lock);
            SetEvent(m_watch->kick);
            return;
        }
        m_watch = std::make_shared<FolderWatch>();
        m_watch->panel = m_hwnd;
        m_watch->paths = std::move(paths);
        m_watchSet = m_watch->set;
        m_watch->stop = CreateEvent(nullptr, TRUE, FALSE, nullptr);
        m_watch->kick = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        if (m_watch->stop && m_watch->kick) {
            auto* held = new std::shared_ptr<FolderWatch>(m_watch);
            m_watchThread = CreateThread(nullptr, 0, FolderWatchThreadProc,
                                         held, 0, nullptr);
            if (!m_watchThread) {
                delete held;
            }
        }
        if (!m_watchThread) {
            const std::vector<std::wstring> wanted = m_watchedPaths;
            StopWatching();
            // (Not tried again for the same folders.)
            m_watchedPaths = wanted;
            m_watchWanted = true;
        }
    }
    void StopWatching() {
        if (m_watchThread) {
            SetEvent(m_watch->stop);
            // (Let go after kFolderWatchStopMs: it holds the watch.)
            WaitForSingleObject(m_watchThread, kFolderWatchStopMs);
            CloseHandle(m_watchThread);
            m_watchThread = nullptr;
        }
        m_watch.reset();
        m_watchedPaths.clear();
        m_watchWanted = false;
    }

    // The column's opened row found again by the folder shown beside it (its
    // order or its contents changed); that folder gone, the columns after it
    // go too. `scroll`: the row brought into view.
    void FindOpened(size_t index, bool scroll) {
        Column& column = m_columns[index];
        if (index + 1 >= m_columns.size()) {
            column.opened = -1;
            return;
        }
        const std::wstring& path = m_columns[index + 1].path;
        column.opened = -1;
        for (size_t i = 0; i < column.items.size(); i++) {
            if (!path.empty() && ItemPath(column.items[i]) == path) {
                column.opened = (int)i;
                break;
            }
        }
        if (column.opened < 0) {
            m_columns.resize(index + 1);
            m_generation++;
            m_first = m_columns.size() > kShownColumns
                          ? m_columns.size() - kShownColumns
                          : 0;
            return;
        }
        if (scroll) {
            const int shown = std::max(1, m_visibleRows - 1);
            const int rows = (int)column.items.size();
            column.top = std::clamp(column.opened - shown / 2, 0,
                                    std::max(0, rows - shown));
        }
    }

    // The search: in the folder shown last (the box beside "Back"), by name
    // ("report") or by type ("*.pdf" or ".pdf").
    bool SearchShown() const {
        return m_columns.size() > 1 && m_columns.back().lookPin.empty();
    }
    void ClearSearch() {
        m_search.clear();
        m_searchEdit.Reset();
    }
    void ApplySearch() {
        std::wstring query = m_search;
        while (!query.empty() && query.back() == L' ') {
            query.pop_back();
        }
        while (!query.empty() && query.front() == L' ') {
            query.erase(0, 1);
        }
        std::wstring type;
        if (query.starts_with(L"*.")) {
            type = query.substr(1);
        } else if (query.starts_with(L".") && query.size() > 1) {
            type = query;
        }
        // (And each column's own filter.)
        for (size_t i = 1; i < m_columns.size(); i++) {
            Column& column = m_columns[i];
            const bool searched = i + 1 == m_columns.size() && !query.empty();
            column.items.clear();
            for (const auto& item : column.all) {
                if (!FolderFilterShows(column.filter, item)) {
                    continue;
                }
                const bool found =
                    !searched || item.kind == FolderKind::More ||
                    (!type.empty()
                         ? item.name.size() >= type.size() &&
                               _wcsicmp(item.name.c_str() + item.name.size() -
                                            type.size(),
                                        type.c_str()) == 0
                         : MatchesSearch(item.name, query));
                if (found) {
                    column.items.push_back(item);
                }
            }
            if (searched) {
                column.top = 0;
            }
        }
    }

    void EndPinDrag() {
        const bool held = m_dragRow >= 0;
        m_dragRow = m_dropRow = -1;
        m_dragging = false;
        if (held && GetCapture() == m_hwnd) {
            ReleaseCapture();
        }
    }

    // The pin shown on a row of the first column while one is dragged (the
    // dragged one at the row it would go to).
    int PinShownAt(int row) const {
        if (!m_dragging || m_dragRow < 0 || row >= (int)m_pins.size()) {
            return row;
        }
        if (row == m_dropRow) {
            return m_dragRow;
        }
        int from = row;
        if (m_dragRow < m_dropRow && row >= m_dragRow && row < m_dropRow) {
            from = row + 1;
        } else if (m_dragRow > m_dropRow && row > m_dropRow &&
                   row <= m_dragRow) {
            from = row - 1;
        }
        return from;
    }

    // At most this many columns shown (the first ones slide away).
    static constexpr size_t kShownColumns = 3;
    static constexpr int kPickPin = 1;

    // Row -2 of a column: "Open in Explorer"; column -2: the button back.
    struct Spot {
        int column;
        int row;
        bool operator==(const Spot&) const = default;
    };
    // The buttons at a row's end, under the mouse: a pinned one's "x" and
    // pencil (its icon and color), a folder's pin, the order of a folder's
    // items (its menu) and its direction (on "Open in Explorer").
    enum class RowButton {
        None,
        Remove,
        Pin,
        Sort,
        Direction,
        Edit,
        // A file's, under the mouse: the file itself, or its path, copied.
        CopyFile,
        CopyPath,
    };
    // A column's order menu (its rows shown instead of its items, see
    // MenuRows): row kMenuRow - k of a Spot is its row k.
    static constexpr int kMenuRow = -10;
    enum class MenuPart { Caption, Sort, Mixed, Filter };
    struct MenuRow {
        MenuPart part;
        int value;
    };
    // A pin's icons and colors (a column of their own, see LookCell): row
    // kLookRow - k of a Spot is its cell k.
    static constexpr int kLookRow = -100;
    struct Column {
        // The folder it lists ("" for the pins).
        std::wstring path;
        // What it shows (the search's matches in the last one, its kind of
        // file), and all of what's in it.
        std::vector<FolderEntry> items;
        std::vector<FolderEntry> all;
        bool loading = false;
        // Its items' order and the kind shown (each column its own), its
        // menu open, and the filter its items were cut with (see
        // FolderListJob::filtered).
        FolderOrder order;
        FolderFilter filter = FolderFilter::All;
        bool menu = false;
        FolderFilter readFilter = FolderFilter::All;
        // A pin's icons and colors instead (that pin).
        std::wstring lookPin;
        // Since when it's read, and when its rows came in (see RowIn).
        double loadingSince = 0;
        double shownAt = 0;
        // Changed meanwhile: read again (see MarkChanged).
        bool changed = false;
        // Read again quietly now (one at a time: a folder busy with changes,
        // like Downloads, isn't read many times at once, an older read
        // finishing last), and once more after it.
        bool reading = false;
        bool readAgain = false;
        // The row opened beside it, and the first row shown.
        int opened = -1;
        int top = 0;
        D2D1_RECT_F rect{};
    };

    const FolderEntry* ItemAt(const Spot& spot) const {
        if (spot.column < 0 || spot.column >= (int)m_columns.size()) {
            return nullptr;
        }
        const Column& column = m_columns[spot.column];
        return spot.row >= 0 && spot.row < (int)column.items.size()
                   ? &column.items[spot.row]
                   : nullptr;
    }

    bool Navigable(const Spot& spot) const {
        const FolderEntry* item = ItemAt(spot);
        if (!item) {
            return false;
        }
        if (item->kind == FolderKind::Place ||
            item->kind == FolderKind::PlaceToPin) {
            const FolderPlace* place = FindFolderPlace(item->path);
            return place && (!place->open || item->path == L"thispc");
        }
        return item->kind == FolderKind::Folder ||
               item->kind == FolderKind::Drive ||
               item->kind == FolderKind::WindowsPlaces;
    }

    // A folder's (or a place's) path to list or open.
    static std::wstring ItemPath(const FolderEntry& item) {
        if (item.kind != FolderKind::Place &&
            item.kind != FolderKind::PlaceToPin) {
            return item.path;
        }
        const FolderPlace* place = FindFolderPlace(item.path);
        if (!place) {
            return {};
        }
        if (item.path == L"thispc") {
            return std::wstring(kPlacePrefix) + L"thispc";
        }
        return place->open ? place->open : KnownFolderPath(place->folder);
    }

    // The search changed: the rows it brings in come in (the ones kept stay
    // still).
    void SearchAgain() {
        std::vector<std::wstring> before;
        if (!m_columns.empty()) {
            for (const auto& item : m_columns.back().items) {
                before.push_back(item.path);
            }
        }
        ApplySearch();
        const double now = NowSeconds();
        if (!m_columns.empty()) {
            for (const auto& item : m_columns.back().items) {
                if (std::find(before.begin(), before.end(), item.path) ==
                    before.end()) {
                    m_arrivals.push_back({item.path, now});
                }
            }
        }
        StartIslandAnimation();
        Layout();
    }

    // Rows coming in: a column's, one after the other (opened, read, sorted;
    // see Column::shownAt), or single ones (new in a folder, found by the
    // search; see m_arrivals). From 0 to 1.
    static constexpr double kRowInSeconds = 0.18;
    static constexpr double kRowInStep = 0.015;
    static constexpr int kRowInCascade = 10;
    static constexpr double kRowsInSeconds =
        kRowInSeconds + kRowInCascade * kRowInStep;
    // "Reading..." only for a folder that takes this long (no flash).
    static constexpr double kReadingDelay = 0.15;
    float RowIn(const Column& column,
                int shown,
                const std::wstring& path,
                double now) const {
        double since =
            now - column.shownAt - std::min(shown, kRowInCascade) * kRowInStep;
        for (const auto& [arrived, at] : m_arrivals) {
            if (arrived == path) {
                since = std::min(since, now - at);
            }
        }
        const double t = std::clamp(since / kRowInSeconds, 0.0, 1.0);
        return (float)(1 - (1 - t) * (1 - t) * (1 - t));
    }

    // Where files dragged over the panel would go: a folder's row (a pinned
    // one, a drive), or the column's own folder around its files; spot: the
    // row (or {column, -3}: the whole column), also a row that only opens
    // (This PC). Never where the file dragged out of the panel already is,
    // or into itself.
    std::wstring DropFolderAt(POINT pt, Spot* spot) const {
        *spot = {-1, -1};
        for (size_t i = m_first; i < m_columns.size(); i++) {
            const Column& column = m_columns[i];
            if (pt.x < column.rect.left || pt.x >= column.rect.right ||
                pt.y < column.rect.top || pt.y >= column.rect.bottom) {
                continue;
            }
            const int header = i > 0 ? 1 : 0;
            const int shown = (int)((pt.y - column.rect.top) / m_rowHeight);
            const int row = column.top + shown - header;
            const FolderEntry* item =
                shown >= header ? ItemAt({(int)i, row}) : nullptr;
            std::wstring folder;
            if (item && Navigable({(int)i, row})) {
                *spot = {(int)i, row};
                const FolderPlace* place =
                    item->kind == FolderKind::Place ||
                            item->kind == FolderKind::PlaceToPin
                        ? FindFolderPlace(item->path)
                        : nullptr;
                if (item->kind == FolderKind::Folder ||
                    item->kind == FolderKind::Drive ||
                    (place && !place->open)) {
                    folder = ItemPath(*item);
                }
            } else if (i > 0 && !column.loading && !column.path.empty() &&
                       !column.path.starts_with(kPlacePrefix) &&
                       (!item || item->kind == FolderKind::File ||
                        item->kind == FolderKind::More)) {
                *spot = {(int)i, -3};
                folder = column.path;
            }
            if (!m_dragOut.empty() && !folder.empty()) {
                const std::wstring key = FolderKey(folder);
                const std::wstring out = FolderKey(m_dragOut);
                const size_t slash = out.find_last_of(L'\\');
                const std::wstring parent = slash == std::wstring::npos
                                                ? std::wstring()
                                                : out.substr(0, slash);
                if (_wcsicmp(key.c_str(), parent.c_str()) == 0 ||
                    _wcsicmp(key.c_str(), out.c_str()) == 0 ||
                    (key.size() > out.size() && key[out.size()] == L'\\' &&
                     _wcsnicmp(key.c_str(), out.c_str(), out.size()) == 0)) {
                    *spot = {-1, -1};
                    folder.clear();
                }
            }
            return folder;
        }
        return {};
    }
    void EndDropHover() {
        m_filesOver = false;
        m_dropTarget = nullptr;
        m_dropFolder.clear();
        KillTimer(m_hwnd, kFolderOpenTimerId);
        if (!(m_dropSpot == Spot{-1, -1})) {
            m_dropSpot = {-1, -1};
            Render();
        }
    }

    // The columns shown slid by as many as went out of view on a side
    // (opening a folder past the third column, or going back), from where
    // they were (see ColumnSlide).
    static constexpr double kSlideSeconds = 0.24;
    void SlideColumns(size_t firstBefore) {
        if (m_first == firstBefore) {
            return;
        }
        m_slideFrom = ((float)m_first - (float)firstBefore) * m_columnStep;
        m_slideAt = NowSeconds();
        StartIslandAnimation();
    }
    float ColumnSlide(double now) const {
        const double t =
            std::clamp((now - m_slideAt) / kSlideSeconds, 0.0, 1.0);
        return (float)(m_slideFrom * (1 - t) * (1 - t) * (1 - t));
    }

    // Files dropped in `folder` (their names, from Windows' list of them).
    static constexpr double kDroppedSeconds = 1.6;
    void NoteDropped(IDataObject* data, const std::wstring& folder) {
        if (folder.empty()) {
            return;
        }
        const std::wstring key = FolderKey(folder);
        const double now = NowSeconds();
        int noted = 0;
        for (const std::wstring& path : DraggedPaths(data)) {
            if (noted++ == 100) {
                break;
            }
            const std::wstring full = FolderKey(path);
            const size_t slash = full.find_last_of(L'\\');
            m_dropped.push_back(
                {key,
                 slash == std::wstring::npos ? path : full.substr(slash + 1),
                 now});
        }
    }
    // A column read: the files dropped in its folder lit now, the first of
    // them brought into view.
    void RevealDropped(size_t index) {
        Column& column = m_columns[index];
        const std::wstring folder = FolderKey(column.path);
        bool shown = false;
        for (auto& dropped : m_dropped) {
            if (dropped.seenAt || _wcsicmp(dropped.folder.c_str(),
                                           folder.c_str()) != 0) {
                continue;
            }
            for (size_t k = 0; k < column.items.size(); k++) {
                if (_wcsicmp(column.items[k].name.c_str(),
                             dropped.name.c_str()) != 0) {
                    continue;
                }
                dropped.seenAt = NowSeconds();
                const int rows = std::max(1, m_visibleRows - 1);
                const int row = (int)k;
                if (!shown &&
                    (row < column.top || row >= column.top + rows)) {
                    column.top = std::clamp(
                        row - rows / 2, 0,
                        std::max(0, (int)column.items.size() - rows));
                }
                shown = true;
                break;
            }
        }
        if (shown) {
            StartIslandAnimation();
        }
    }
    // How lit a row is for a file just dropped (0 to 1).
    float DroppedLit(const Column& column,
                     const FolderEntry& item,
                     double now) const {
        for (const auto& dropped : m_dropped) {
            if (dropped.seenAt > 0 &&
                _wcsicmp(dropped.name.c_str(), item.name.c_str()) == 0 &&
                _wcsicmp(dropped.folder.c_str(),
                         FolderKey(column.path).c_str()) == 0) {
                return (float)std::clamp(
                    1 - (now - dropped.seenAt) / kDroppedSeconds, 0.0, 1.0);
            }
        }
        return 0;
    }

    void LoadPins() {
        // (Only the ones still known, so a row is its pin; a favorite file on
        // a drive not there now kept apart, see m_hiddenPins.)
        m_pins.clear();
        m_hiddenPins.clear();
        m_looks = LoadFolderLooks();
        Column pins;
        bool gone = false;
        m_pinsKept = LoadFolderPins();
        for (const auto& pin : m_pinsKept) {
            if (pin.starts_with(kFilePinPrefix)) {
                const std::wstring path = pin.substr(wcslen(kFilePinPrefix));
                switch (FavoriteFilePlace(path, false)) {
                    case FavoritePlace::Here: {
                        m_pins.push_back(pin);
                        const size_t slash = path.find_last_of(L'\\');
                        FolderEntry entry{
                            FolderKind::File,
                            slash == std::wstring::npos ? path
                                                        : path.substr(slash + 1),
                            path, true};
                        pins.items.push_back(std::move(entry));
                        break;
                    }
                    case FavoritePlace::Away:
                        m_hiddenPins.push_back(pin);
                        break;
                    case FavoritePlace::Gone:
                        gone = true;
                        break;
                }
            } else if (pin.starts_with(kPlacePrefix)) {
                const std::wstring token = pin.substr(wcslen(kPlacePrefix));
                if (const FolderPlace* place = FindFolderPlace(token)) {
                    m_pins.push_back(pin);
                    pins.items.push_back({FolderKind::Place,
                                          Tr(place->english, place->portuguese),
                                          token, true});
                }
            } else {
                m_pins.push_back(pin);
                const size_t slash = pin.find_last_of(L'\\', pin.size() - 2);
                std::wstring name = slash == std::wstring::npos
                                        ? pin
                                        : pin.substr(slash + 1);
                if (!name.empty() && name.back() == L'\\') {
                    name.pop_back();
                }
                pins.items.push_back({FolderKind::Folder, name, pin, true});
            }
        }
        // (The favorite files' types, for their icons.)
        NameFolderTypes(pins.items);
        ApplyLooks(pins);
        pins.items.push_back({FolderKind::AddFolder,
                              Tr(L"Add a folder", L"Adicionar pasta"), L""});
        pins.items.push_back({FolderKind::WindowsPlaces,
                              Tr(L"Windows places", L"Locais do Windows"),
                              L""});
        m_columns.clear();
        m_columns.push_back(std::move(pins));
        m_first = 0;
        m_generation++;
        if (gone) {
            SavePins();
        }
    }

    // The pins kept: the ones shown, and the favorite files on a drive not
    // there now (see LoadPins). Another island's panel may have changed them
    // since this one read them (m_pinsKept): this one's, in its order,
    // without the ones the other took out, then the ones it added.
    void SavePins() {
        std::vector<std::wstring> pins = m_pins;
        pins.insert(pins.end(), m_hiddenPins.begin(), m_hiddenPins.end());
        if (std::vector<std::wstring> now = LoadFolderPins();
            now != m_pinsKept) {
            auto has = [](const std::vector<std::wstring>& list,
                          const std::wstring& pin) {
                return std::find(list.begin(), list.end(), pin) != list.end();
            };
            std::vector<std::wstring> merged;
            for (const auto& pin : pins) {
                if (has(now, pin) || !has(m_pinsKept, pin)) {
                    merged.push_back(pin);
                }
            }
            for (const auto& pin : now) {
                if (!has(m_pinsKept, pin) && !has(merged, pin)) {
                    merged.push_back(pin);
                }
            }
            pins = std::move(merged);
        }
        SaveFolderPins(pins);
        m_pinsKept = std::move(pins);
    }

    // The first column made again (the pins read), the others as they were,
    // the last ones in view.
    void ReloadFirstColumn() {
        std::vector<Column> rest(
            m_columns.begin() + (m_columns.empty() ? 0 : 1), m_columns.end());
        LoadPins();
        m_columns.insert(m_columns.end(), rest.begin(), rest.end());
        m_first = m_columns.size() > kShownColumns
                      ? m_columns.size() - kShownColumns
                      : 0;
    }

    // The first column made again (a pin added or gone), the others as they
    // were, the row they came from still lit.
    void ReloadPinsKeepingColumns() {
        const std::wstring opened =
            m_columns.size() > 1 ? m_columns[1].path : std::wstring();
        ReloadFirstColumn();
        if (!opened.empty()) {
            const auto& items = m_columns[0].items;
            for (size_t i = 0; i < items.size(); i++) {
                if (items[i].pinned && ItemPath(items[i]) == opened) {
                    m_columns[0].opened = (int)i;
                }
            }
        }
        m_hover = {-1, -1};
        m_buttonHover = RowButton::None;
    }

    // While it's open (see WatchColumns): a favorite file of `folder`, a
    // folder watched that changed, deleted, moved or renamed goes from the
    // list (only that folder's are looked at: no other disk woken). No
    // `folder`: a drive came or went, the favorites shown again (the ones on
    // it come or go). True if the list changed (drawn again).
    bool CheckFavorites(const std::wstring& folder) {
        if (m_dragging || m_dragRow >= 0 || m_fileDrag.column >= 0 ||
            m_asking) {
            return false;
        }
        bool changed = folder.empty() && !m_hiddenPins.empty();
        for (const auto& pin : m_pins) {
            if (changed || !pin.starts_with(kFilePinPrefix)) {
                continue;
            }
            const std::wstring path = pin.substr(wcslen(kFilePinPrefix));
            const size_t slash = path.find_last_of(L'\\');
            changed =
                folder.empty() ||
                (slash != std::wstring::npos &&
                 _wcsicmp(FolderKey(path.substr(0, slash)).c_str(),
                          folder.c_str()) == 0 &&
                 FavoriteFilePlace(path, false) != FavoritePlace::Here);
        }
        if (changed) {
            ReloadPinsKeepingColumns();
            StartIslandAnimation();
            Layout();
        }
        return changed;
    }

    // A file's star (in a folder): a favorite now, or not anymore.
    void ToggleFavorite(const std::wstring& path) {
        const std::wstring pin = kFilePinPrefix + path;
        if (const auto it = std::find(m_pins.begin(), m_pins.end(), pin);
            it != m_pins.end()) {
            m_pins.erase(it);
        } else {
            const size_t files =
                std::count_if(m_pins.begin(), m_pins.end(),
                              [](const std::wstring& each) {
                                  return each.starts_with(kFilePinPrefix);
                              }) +
                m_hiddenPins.size();
            if (files >= kMostFavoriteFiles) {
                ShowIslandNotice(0xE734, 0xFF9F0A,
                                 Tr(L"Favorites are full",
                                    L"Os favoritos estão cheios"),
                                 Tr(L"Up to 40 favorite files",
                                    L"Até 40 arquivos favoritos"));
                return;
            }
            m_pins.push_back(pin);
        }
        SavePins();
        ReloadPinsKeepingColumns();
        StartIslandAnimation();
        Layout();
    }

    bool IsFavorite(const std::wstring& path) const {
        return std::find(m_pins.begin(), m_pins.end(),
                         kFilePinPrefix + path) != m_pins.end();
    }

    // The pins' own icons and colors on their rows (see m_looks).
    void ApplyLooks(Column& pins) const {
        for (size_t i = 0; i < pins.items.size() && i < m_pins.size(); i++) {
            pins.items[i].glyph = 0;
            pins.items[i].color = -1;
            for (const auto& look : m_looks) {
                if (look.pin == m_pins[i]) {
                    pins.items[i].glyph = look.glyph;
                    pins.items[i].color = look.color;
                }
            }
        }
    }

    // A pin's icon or color chosen (`glyph` 0: its usual one; `color` -1:
    // none), kept; both reset by its "Back to default".
    void SetLook(const std::wstring& pin, WCHAR glyph, int color) {
        // (Read again, with the pins: another island's panel may have
        // changed them since.)
        m_looks = LoadFolderLooks();
        const std::vector<std::wstring> pins = LoadFolderPins();
        std::erase_if(m_looks, [&](const FolderLook& look) {
            return look.pin == pin ||
                   std::find(pins.begin(), pins.end(), look.pin) == pins.end();
        });
        if ((glyph || color >= 0) &&
            std::find(m_pins.begin(), m_pins.end(), pin) != m_pins.end()) {
            m_looks.push_back({pin, glyph, color});
        }
        SaveFolderLooks(m_looks);
        if (!m_columns.empty()) {
            ApplyLooks(m_columns[0]);
        }
    }
    const FolderLook* LookOf(const std::wstring& pin) const {
        for (const auto& look : m_looks) {
            if (look.pin == pin) {
                return &look;
            }
        }
        return nullptr;
    }

    // A pin's icons and colors closed (its pencil again, or "Apply").
    void CloseLook() {
        m_columns.resize(1);
        m_columns[0].opened = -1;
        m_generation++;
        Layout();
    }

    // A pin's icons and colors, in a column beside it (its pencil).
    void OpenLook(int row) {
        if (row < 0 || row >= (int)m_pins.size()) {
            return;
        }
        m_columns.resize(1);
        m_columns[0].opened = row;
        Column column;
        column.lookPin = m_pins[row];
        column.shownAt = NowSeconds();
        m_generation++;
        m_columns.push_back(std::move(column));
        m_first = 0;
        ClearSearch();
        ApplySearch();
        StartIslandAnimation();
        Layout();
    }

    // The order menus closed (true if one was open).
    bool CloseMenus() {
        bool closed = false;
        for (auto& column : m_columns) {
            closed = closed || column.menu;
            column.menu = false;
        }
        return closed;
    }

    // A column's menu: the orders (the one chosen again goes the other way),
    // folders mixed with the files, and the kinds shown.
    static const std::vector<MenuRow>& MenuRows() {
        static const std::vector<MenuRow> rows = [] {
            std::vector<MenuRow> rows{{MenuPart::Caption, 0}};
            for (int i = 0; i < (int)FolderSort::Count; i++) {
                rows.push_back({MenuPart::Sort, i});
            }
            rows.push_back({MenuPart::Mixed, 0});
            rows.push_back({MenuPart::Caption, 1});
            for (int i = 0; i < (int)FolderFilter::Count; i++) {
                rows.push_back({MenuPart::Filter, i});
            }
            return rows;
        }();
        return rows;
    }
    static PCWSTR SortName(FolderSort sort) {
        switch (sort) {
            case FolderSort::Date:
                return Tr(L"Date modified", L"Data de modificação");
            case FolderSort::Type:
                return Tr(L"Type", L"Tipo");
            case FolderSort::Size:
                return Tr(L"Size", L"Tamanho");
            default:
                return Tr(L"Name", L"Nome");
        }
    }
    static PCWSTR FilterName(FolderFilter filter) {
        switch (filter) {
            case FolderFilter::Folders:
                return Tr(L"Folders", L"Pastas");
            case FolderFilter::Pictures:
                return Tr(L"Pictures", L"Imagens");
            case FolderFilter::Videos:
                return Tr(L"Videos", L"Vídeos");
            case FolderFilter::Documents:
                return Tr(L"Documents", L"Documentos");
            case FolderFilter::Music:
                return Tr(L"Music", L"Músicas");
            case FolderFilter::Compressed:
                return Tr(L"Compressed", L"Compactados");
            case FolderFilter::Other:
                return Tr(L"Other files", L"Outros arquivos");
            default:
                return Tr(L"Everything", L"Tudo");
        }
    }
    // Which come first, the way a column is sorted (its arrow's tip).
    static PCWSTR OrderWay(const FolderOrder& order) {
        switch (order.sort) {
            case FolderSort::Date:
                return order.descending
                           ? Tr(L"Newest first", L"Mais recentes primeiro")
                           : Tr(L"Oldest first", L"Mais antigos primeiro");
            case FolderSort::Size:
                return order.descending
                           ? Tr(L"Largest first", L"Maiores primeiro")
                           : Tr(L"Smallest first", L"Menores primeiro");
            default:
                return order.descending ? Tr(L"Z to A", L"De Z a A")
                                        : Tr(L"A to Z", L"De A a Z");
        }
    }

    // A column's order or kind shown changed: sorted again, its folder
    // opened beside it kept (found again, brought into view), and read
    // again when it was cut (the first ones in the new order or kind). The
    // order is the one for the folders opened next too.
    void Reorder(int index, const FolderOrder& order, FolderFilter filter) {
        Column& column = m_columns[index];
        const bool filtered = filter != column.filter;
        column.order = order;
        column.filter = filter;
        if (m_order != order) {
            m_order = order;
            SetUserIntValue(L"folderOrder", FolderOrderValue(order));
        }
        SortFolderItems(column.all, column.order);
        column.top = 0;
        column.shownAt = NowSeconds();
        ApplySearch();
        if ((size_t)index + 1 < m_columns.size()) {
            FindOpened(index, true);
        }
        if (Cut(column.all) ||
            (filtered && column.readFilter != FolderFilter::All)) {
            ReloadColumn(index);
        }
        StartIslandAnimation();
        Layout();
    }

    // What's in a folder, in a column beside it (the ones after it go).
    void OpenColumn(Spot spot) {
        if (const FolderEntry* found = ItemAt(spot);
            found && !m_search.empty() && spot.column > 0) {
            const std::wstring path = found->path;
            ClearSearch();
            ApplySearch();
            const auto& all = m_columns[spot.column].items;
            for (size_t i = 0; i < all.size(); i++) {
                if (all[i].path == path) {
                    spot.row = (int)i;
                }
            }
        }
        const FolderEntry* item = ItemAt(spot);
        if (!item || m_columns[spot.column].opened == spot.row) {
            return;
        }
        m_columns.resize(spot.column + 1);
        m_columns[spot.column].opened = spot.row;
        Column column;
        m_generation++;
        if (item->kind == FolderKind::WindowsPlaces) {
            // The places not pinned yet.
            for (const auto& place : kFolderPlaces) {
                const std::wstring pin =
                    std::wstring(kPlacePrefix) + place.token;
                if (std::find(m_pins.begin(), m_pins.end(), pin) ==
                    m_pins.end()) {
                    column.items.push_back(
                        {FolderKind::PlaceToPin,
                         Tr(place.english, place.portuguese), place.token});
                }
            }
            column.all = column.items;
            column.shownAt = NowSeconds();
        } else {
            column = ReadColumn(ItemPath(*item), spot.column + 1);
        }
        AddColumn(std::move(column));
    }

    // A folder's column at `index`, read on a thread of its own (loading
    // until then).
    Column ReadColumn(const std::wstring& path, int index) {
        Column column;
        column.path = path;
        column.loading = true;
        column.loadingSince = NowSeconds();
        // (In the order chosen last.)
        column.order = m_order;
        auto* job = new FolderListJob{m_hwnd, column.path, index, m_generation,
                                      {}, column.order};
        job->stop = m_readStop;
        ForgetEndedThreads();
        if (HANDLE thread = CreateThread(nullptr, 0, FolderListThreadProc, job,
                                         0, nullptr)) {
            m_threads.push_back(thread);
        } else {
            delete job;
            column.loading = false;
        }
        return column;
    }

    // A new last column, sliding in (the first ones slide away past
    // kShownColumns).
    void AddColumn(Column column) {
        const size_t first = m_first;
        m_columns.push_back(std::move(column));
        m_first = m_columns.size() > kShownColumns
                      ? m_columns.size() - kShownColumns
                      : 0;
        ClearSearch();
        ApplySearch();
        StartIslandAnimation();
        Layout();
        SlideColumns(first);
    }

    void Layout() {
        const float s = m_scale;
        const float padding = std::round(8 * s);
        const float row = std::round(30 * s);
        const float gap = std::round(4 * s);
        // (Narrower on a screen without room for the columns shown.)
        const float fit =
            ((float)(m_workRect.right - m_workRect.left) -
             std::round(24 * s) - padding * 2) /
                kShownColumns -
            gap;
        const float width =
            std::max(std::round(200 * s),
                     std::min(std::round(360 * s), std::floor(fit)));
        // As tall as the longest column shown (its menu, or a pin's icons
        // and colors), up to the screen's room.
        m_rowHeight = row;
        size_t longest = 1;
        for (size_t i = m_first; i < m_columns.size(); i++) {
            const Column& column = m_columns[i];
            const size_t rows = column.menu ? MenuRows().size()
                                : !column.lookPin.empty()
                                    ? (size_t)LookRows(width)
                                    : column.items.size();
            longest = std::max(longest, rows + (i > 0 ? 1 : 0));
        }
        // A folder open: a button back above the columns.
        const float back = m_columns.size() > 1 ? row : 0;
        const float room =
            std::max(MaxHeight() - padding * 2 - back, row * 4);
        m_visibleRows = std::max(4, (int)(room / row));
        const int rows = std::min((int)longest, m_visibleRows);
        float x = padding;
        for (size_t i = m_first; i < m_columns.size(); i++) {
            m_columns[i].rect = {x, padding + back, x + width,
                                 padding + back + rows * row};
            x += width + gap;
        }
        m_back = back > 0 ? D2D1_RECT_F{padding, padding,
                                        padding + std::round(120 * s),
                                        padding + back}
                          : D2D1_RECT_F{};
        // The search beside "Back", as long as the columns.
        m_searchBox = back > 0 ? D2D1_RECT_F{m_back.right + gap * 2,
                                             padding + std::round(2 * s),
                                             x - gap,
                                             padding + back - std::round(2 * s)}
                               : D2D1_RECT_F{};
        float height = padding * 2 + back + rows * row;
        // The question about files dragged out, under the columns.
        m_askRect = m_askCopy = m_askMove = m_askRememberRect = {};
        if (m_asking) {
            const float top = height - padding + gap;
            const float button = std::round(30 * s);
            const float right = x - gap;
            m_askRect = {padding, top, right, top + std::round(96 * s)};
            const float buttons = top + std::round(30 * s);
            const float half = (right - padding - gap) / 2;
            m_askCopy = {padding, buttons, padding + half, buttons + button};
            m_askMove = {padding + half + gap, buttons, right, buttons + button};
            m_askRememberRect = {padding, buttons + button + std::round(4 * s),
                             right, top + std::round(96 * s)};
            height = m_askRect.bottom + padding;
        }
        m_size = {(LONG)(x - gap + padding), (LONG)std::ceil(height)};
        m_columnStep = width + gap;
        WatchColumns();
    }

    Spot HitTest(POINT pt, RowButton* button) const {
        *button = RowButton::None;
        if (m_back.right > m_back.left && PointInRect(pt, m_back)) {
            return {-2, -2};
        }
        for (size_t i = m_first; i < m_columns.size(); i++) {
            const Column& column = m_columns[i];
            if (pt.x < column.rect.left || pt.x >= column.rect.right ||
                pt.y < column.rect.top || pt.y >= column.rect.bottom) {
                continue;
            }
            const int shown = (int)((pt.y - column.rect.top) / m_rowHeight);
            // A pin's icons and colors: their cells (the title does
            // nothing).
            if (!column.lookPin.empty()) {
                for (int k = 0; k <= kLookApply; k++) {
                    if (PointInRect(pt, LookCell(column.rect, k))) {
                        return {(int)i, kLookRow - k};
                    }
                }
                return {-1, -1};
            }
            // Row -2: "Open in Explorer" (above the items), the order at its
            // end (its menu, then its direction).
            const int header = i > 0 ? 1 : 0;
            if (shown < header) {
                if (pt.x >= column.rect.right - DirectionButtonWidth()) {
                    *button = RowButton::Direction;
                } else if (pt.x >= column.rect.right - HeaderButtonsWidth()) {
                    *button = RowButton::Sort;
                }
                return {(int)i, -2};
            }
            // Its menu open: the menu's rows.
            if (column.menu) {
                const int k = shown - header;
                return k < (int)MenuRows().size() &&
                               MenuRows()[k].part != MenuPart::Caption
                           ? Spot{(int)i, kMenuRow - k}
                           : Spot{-1, -1};
            }
            const int row = column.top + shown - header;
            if (row >= (int)column.items.size()) {
                return {-1, -1};
            }
            const FolderEntry& item = column.items[row];
            const bool atEnd =
                pt.x >= column.rect.right - std::round(28 * m_scale);
            const bool file = item.kind == FolderKind::File;
            if (item.pinned && atEnd) {
                *button = RowButton::Remove;
            } else if (item.pinned && file &&
                       pt.x >= column.rect.right - std::round(52 * m_scale)) {
                *button = RowButton::CopyPath;
            } else if (item.pinned && file &&
                       pt.x >= column.rect.right - std::round(76 * m_scale)) {
                *button = RowButton::CopyFile;
            } else if (item.pinned && !file &&
                       pt.x >= column.rect.right - std::round(52 * m_scale)) {
                *button = RowButton::Edit;
            } else if ((item.kind == FolderKind::Folder ||
                        item.kind == FolderKind::PlaceToPin) &&
                       !item.pinned &&
                       pt.x >= column.rect.right - std::round(50 * m_scale) &&
                       !atEnd) {
                *button = RowButton::Pin;
            } else if (item.kind == FolderKind::File && atEnd) {
                *button = RowButton::CopyPath;
            } else if (item.kind == FolderKind::File &&
                       pt.x >= column.rect.right - std::round(52 * m_scale)) {
                *button = RowButton::CopyFile;
            } else if (item.kind == FolderKind::File && !item.pinned &&
                       pt.x >= column.rect.right - std::round(76 * m_scale)) {
                *button = RowButton::Pin;
            }
            return {(int)i, row};
        }
        return {-1, -1};
    }

    ID2D1Bitmap* TypeIcon(ID2D1RenderTarget* target, const FolderEntry& item);

    float SortButtonWidth() const { return std::round(90 * m_scale); }
    float DirectionButtonWidth() const { return std::round(30 * m_scale); }
    // A folder with more than kFolderListMax (its rows end in "More in
    // Explorer").
    static bool Cut(const std::vector<FolderEntry>& items) {
        return !items.empty() && items.back().kind == FolderKind::More;
    }
    // The order's buttons at the end of a column's "Open in Explorer".
    float HeaderButtonsWidth() const {
        return SortButtonWidth() + DirectionButtonWidth() +
               std::round(4 * m_scale);
    }

    // A pin's icons and colors (see OpenLook): cells as tall as a row under
    // its title, the icons, then the colors and one for any other, then
    // "Back to default" and "Apply" (they're kept as they're chosen: it
    // closes them) as rows.
    static constexpr int kLookGlyphs = (int)std::size(kFolderLookGlyphs);
    static constexpr int kLookColors = (int)std::size(kFolderLookColors) + 1;
    static constexpr int kLookReset = kLookGlyphs + kLookColors;
    static constexpr int kLookApply = kLookReset + 1;
    int LookPerRow(float width) const {
        return std::max(1, (int)(width / m_rowHeight));
    }
    // Its rows under the title.
    int LookRows(float width) const {
        const int perRow = LookPerRow(width);
        return (kLookGlyphs + perRow - 1) / perRow +
               (kLookColors + perRow - 1) / perRow + 2;
    }
    D2D1_RECT_F LookCell(const D2D1_RECT_F& area, int k) const {
        const int perRow = LookPerRow(area.right - area.left);
        const int glyphRows = (kLookGlyphs + perRow - 1) / perRow;
        float top = area.top + m_rowHeight;
        if (k >= kLookReset) {
            top += (glyphRows + (kLookColors + perRow - 1) / perRow +
                    (k - kLookReset)) *
                   m_rowHeight;
            return {area.left, top, area.right, top + m_rowHeight};
        }
        int at = k;
        if (k >= kLookGlyphs) {
            top += glyphRows * m_rowHeight;
            at -= kLookGlyphs;
        }
        const float x = area.left + (at % perRow) * m_rowHeight;
        const float y = top + (float)(at / perRow) * m_rowHeight;
        return {x, y, x + m_rowHeight, y + m_rowHeight};
    }

    winrt::com_ptr<IDWriteTextFormat> m_rowFormat;
    // An item's date at its row's end (sorted by date).
    winrt::com_ptr<IDWriteTextFormat> m_rowDateFormat;
    // The order arrow's tip laid out (see Draw), for those texts and format.
    winrt::com_ptr<IDWriteTextLayout> m_tipFirst;
    winrt::com_ptr<IDWriteTextLayout> m_tipWhich;
    PCWSTR m_tipText = nullptr;
    PCWSTR m_tipWhichText = nullptr;
    IDWriteTextFormat* m_tipFormat = nullptr;
    winrt::com_ptr<IDWriteTextFormat> m_rowIconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_rowSmallIconFormat;
    float m_rowScale = 0;
    // The order chosen last (folderOrder), for the folders opened next.
    FolderOrder m_order;
    std::vector<std::wstring> m_pins;
    // The pins' own icons and colors (see SetLook).
    std::vector<FolderLook> m_looks;
    // Windows' color dialog for a pin's color (see StartLookColorDialog),
    // and that pin.
    HANDLE m_colorThread = nullptr;
    std::wstring m_colorPin;
    void StartLookColorDialog(const std::wstring& pin);
    bool OnLookColorDone(LPARAM lParam);
    void EndLookColorDialog();
    std::vector<Column> m_columns;
    size_t m_first = 0;
    UINT m_generation = 0;
    int m_visibleRows = 12;
    float m_rowHeight = 30;
    int m_wheelRest = 0;
    Spot m_hover{-1, -1};
    RowButton m_buttonHover = RowButton::None;
    // A file just copied (or its path): a check on that button for a moment.
    std::wstring m_copiedPath;
    RowButton m_copiedButton = RowButton::None;
    static constexpr UINT_PTR kCopiedTimerId = 43;
    static constexpr UINT kCopiedMs = 1500;
    // The favorite files on a drive not there now (see LoadPins).
    std::vector<std::wstring> m_hiddenPins;
    // The pins as read or saved last (see SavePins).
    std::vector<std::wstring> m_pinsKept;
    D2D1_RECT_F m_back{};
    // The search in the folder shown last (see ApplySearch).
    std::wstring m_search;
    TextEdit m_searchEdit;
    D2D1_RECT_F m_searchBox{};
    // A file or a folder held (to drag out), and where the mouse went down
    // (on the screen).
    Spot m_fileDrag{-1, -1};
    POINT m_fileFrom{};
    // The question shown (copy or move?), its box and parts, the part under
    // the mouse, "Remember my choice", and a choice for the next drag only.
    bool m_asking = false;
    D2D1_RECT_F m_askRect{}, m_askCopy{}, m_askMove{}, m_askRememberRect{};
    int m_askHover = 0;
    bool m_askRemember = true;
    int m_dragOnce = 0;
    // A pin held (its row), where it would go, and whether it moved yet.
    int m_dragRow = -1;
    int m_dropRow = -1;
    POINT m_dragFrom{};
    bool m_dragging = false;
    // Open (its folders watched), and their watch: the thread, the folders
    // and their set's number (see WatchColumns).
    bool m_shown = false;
    std::shared_ptr<FolderWatch> m_watch;
    HANDLE m_watchThread = nullptr;
    std::vector<std::wstring> m_watchedPaths;
    UINT m_watchSet = 0;
    // Watched (or tried) for the favorite files too, even without folders.
    bool m_watchWanted = false;
    // A change seen: the columns read again in a moment (once for many).
    static constexpr UINT_PTR kFolderChangeTimerId = 42;
    static constexpr UINT kFolderChangeMs = 300;
    bool m_changePending = false;
    // Files dragged over it: the window taking them, the folder they'd go
    // in, its drop target, the row lit (opened after kFolderOpenMs), and the
    // file dragged out of the panel itself.
    static constexpr UINT_PTR kFolderOpenTimerId = 41;
    DropRegistration m_drop;
    std::wstring m_dropFolder;
    winrt::com_ptr<IDropTarget> m_dropTarget;
    Spot m_dropSpot{-1, -1};
    bool m_filesOver = false;
    std::wstring m_dragOut;
    // Single rows coming in (their paths), since when (see RowIn).
    std::vector<std::pair<std::wstring, double>> m_arrivals;
    // Files dropped (on a folder of the panel): it stays open, and they're
    // lit as they show up there (see NoteDropped, RevealDropped).
    bool m_keepOpen = false;
    struct Dropped {
        std::wstring folder;
        std::wstring name;
        double droppedAt;
        // When it showed in its folder's column (0: not yet).
        double seenAt = 0;
    };
    std::vector<Dropped> m_dropped;
    // The columns sliding by one (see SlideColumns), the step between two
    // columns, and the column going back out (see OnMouseUp, Draw).
    float m_slideFrom = 0;
    double m_slideAt = 0;
    float m_columnStep = 0;
    Column m_leaving;
    double m_leavingAt = 0;
    std::vector<HANDLE> m_threads;
    // The folders' reads give up once it's set (see OnDestroy).
    std::shared_ptr<std::atomic<bool>> m_readStop =
        std::make_shared<std::atomic<bool>>(false);
    // Icons by type (an extension, or "\\" for folders).
    std::vector<std::pair<std::wstring, winrt::com_ptr<ID2D1Bitmap>>> m_icons;
    // The files' thumbnails (islandFolderThumbnails), and a big one beside a
    // file the mouse rests on (after kFolderPreviewMs), like macOS' Quick
    // Look.
    ThumbnailCache m_thumbs;
    static constexpr UINT_PTR kFolderPreviewTimerId = 44;
    static constexpr UINT kFolderPreviewMs = 500;
    Spot m_previewSpot{-1, -1};
    bool m_previewShown = false;
    void FollowPreview() {
        if (m_hover == m_previewSpot) {
            return;
        }
        KillTimer(m_hwnd, kFolderPreviewTimerId);
        m_previewShown = false;
        m_previewSpot = {-1, -1};
        const FolderEntry* item = ItemAt(m_hover);
        // (Not for a shortcut or a program: its icon, not a picture of it.)
        if (g_settings.islandFolderThumbnails && item &&
            item->kind == FolderKind::File && !HasOwnFileIcon(item->path)) {
            m_previewSpot = m_hover;
            SetTimer(m_hwnd, kFolderPreviewTimerId, kFolderPreviewMs, nullptr);
        }
    }
};

ID2D1Bitmap* FoldersPanel::TypeIcon(ID2D1RenderTarget* target,
                                    const FolderEntry& item) {
    return CachedTypeIcon(m_icons, target, Wic(),
                          FileTypeKey(item.name, item.kind != FolderKind::File),
                          false);
}

bool FoldersPanel::OnAppMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_APP_FILE_THUMBNAIL) {
        m_thumbs.Take(lParam);
        return true;
    }
    if (msg == WM_APP_FOLDER_LIST) {
        std::unique_ptr<FolderListJob> job((FolderListJob*)lParam);
        // (Read again: for the folder still shown there, whatever opened
        // meanwhile.)
        if (job->column >= (int)m_columns.size() ||
            (job->quiet ? m_columns[job->column].path != job->path
                        : job->generation != m_generation)) {
            return false;
        }
        Column& column = m_columns[job->column];
        // (Its quiet read done: another one wanted meanwhile goes now, below.)
        bool again = false;
        if (job->quiet) {
            column.reading = false;
            again = std::exchange(column.readAgain, false);
        }
        // (The order or the kind shown switched while it was read: a folder
        // cut is read again, for the first ones in the new order or kind.)
        const bool reorder = job->order != column.order;
        if (reorder) {
            SortFolderItems(job->items, column.order);
        }
        const bool readAgain =
            (reorder && Cut(job->items)) ||
            (job->filter != column.filter &&
             (Cut(job->items) || job->filtered != FolderFilter::All));
        column.readFilter = job->filtered;
        const double now = NowSeconds();
        if (job->quiet) {
            for (const auto& item : job->items) {
                if (std::none_of(column.all.begin(), column.all.end(),
                                 [&](const FolderEntry& old) {
                                     return old.path == item.path &&
                                            old.kind == item.kind;
                                 })) {
                    m_arrivals.push_back({item.path, now});
                }
            }
        } else {
            column.shownAt = now;
        }
        const int top = column.top;
        column.all = std::move(job->items);
        SYSTEMTIME today;
        GetLocalTime(&today);
        for (auto& item : column.all) {
            if (item.kind == FolderKind::File ||
                item.kind == FolderKind::Folder) {
                item.date = FolderItemDate(item.modified, today);
            }
            // (Folders have none, as in Explorer.)
            if (item.kind == FolderKind::File) {
                WCHAR size[32] = L"";
                StrFormatByteSizeW((LONGLONG)item.size, size, ARRAYSIZE(size));
                item.sizeText = size;
            }
        }
        column.loading = false;
        ApplySearch();
        if (job->quiet) {
            column.top =
                std::clamp(top, 0, std::max(0, (int)column.items.size() - 1));
            FindOpened(job->column, false);
        }
        if ((size_t)job->column < m_columns.size()) {
            RevealDropped(job->column);
            if (readAgain || again) {
                ReloadColumn(job->column);
            }
        }
        StartIslandAnimation();
        Layout();
        return true;
    }
    if (msg == WM_APP_FOLDER_CHANGED) {
        // (From the folders watched now: their columns read again.)
        if (!m_watch || (UINT)wParam != m_watchSet) {
            return false;
        }
        // A drive came or went: the favorite files on it.
        if (lParam == -1) {
            return m_shown && CheckFavorites(L"");
        }
        if ((size_t)lParam >= m_watchedPaths.size()) {
            return false;
        }
        const std::wstring changed =
            FolderKey(m_watchedPaths[(size_t)lParam]);
        // A favorite file in it gone (and its column, if shown, read again).
        const bool favorites = m_shown && CheckFavorites(changed);
        bool marked = false;
        for (size_t i = 1; i < m_columns.size(); i++) {
            if (_wcsicmp(FolderKey(m_columns[i].path).c_str(),
                         changed.c_str()) == 0) {
                m_columns[i].changed = true;
                marked = true;
            }
        }
        if (marked && !m_changePending && m_shown) {
            m_changePending = true;
            SetTimer(m_hwnd, kFolderChangeTimerId, kFolderChangeMs, nullptr);
        }
        return favorites;
    }
    if (msg == WM_APP_COLOR_DONE) {
        return OnLookColorDone(lParam);
    }
    if (msg == WM_APP_FOLDER_PICKED) {
        std::unique_ptr<FolderPickJob> job((FolderPickJob*)lParam);
        m_dialogShown = false;
        if (!job->path.empty() &&
            std::find(m_pins.begin(), m_pins.end(), job->path) ==
                m_pins.end()) {
            m_pins.push_back(job->path);
            SavePins();
            LoadPins();
            Layout();
        }
        return true;
    }
    return false;
}

bool FoldersPanel::OnTimer(UINT_PTR id) {
    // The mouse rested on a file: its big thumbnail.
    if (id == kFolderPreviewTimerId) {
        KillTimer(m_hwnd, kFolderPreviewTimerId);
        m_previewShown = m_hover == m_previewSpot && m_previewSpot.column >= 0;
        return m_previewShown;
    }
    // The check on a copy button goes.
    if (id == kCopiedTimerId) {
        m_copiedPath.clear();
        m_copiedButton = RowButton::None;
        return true;
    }
    // Files held on a folder: it opens beside it.
    if (id == kFolderOpenTimerId) {
        if (Navigable(m_dropSpot) &&
            m_columns[m_dropSpot.column].opened != m_dropSpot.row) {
            OpenColumn(m_dropSpot);
            return true;
        }
        return false;
    }
    if (id == kFolderChangeTimerId) {
        m_changePending = false;
        for (size_t i = 1; i < m_columns.size(); i++) {
            if (m_columns[i].changed) {
                m_columns[i].changed = false;
                ReloadColumn((int)i);
            }
        }
    }
    return false;
}

bool FoldersPanel::OnMouseUp(POINT pt) {
    // Copy or move, asked once: kept if chosen to be remembered (in the
    // island's settings too), otherwise for the next drag only.
    if (m_asking) {
        switch (AskHit(pt)) {
            case kAskRemember:
                m_askRemember = !m_askRemember;
                return true;
            case kAskCopy:
            case kAskMove:
                ApplyCopyMoveChoice(AskHit(pt), m_askRemember, &m_dragOnce);
                m_asking = false;
                Layout();
                return true;
            default:
                break;
        }
    }
    if (m_fileDrag.column >= 0) {
        EndFileDrag();
    }
    // A pin let go after a drag: in its new place (kept).
    if (m_dragRow >= 0) {
        const int from = m_dragRow;
        const int to = m_dropRow;
        const bool dragged = m_dragging;
        EndPinDrag();
        if (dragged) {
            if (from != to && from < (int)m_pins.size() &&
                to < (int)m_pins.size()) {
                std::wstring pin = std::move(m_pins[from]);
                m_pins.erase(m_pins.begin() + from);
                m_pins.insert(m_pins.begin() + to, std::move(pin));
                SavePins();
                // The first column again, the rest as it was (an open
                // pin's column follows it).
                const int opened = m_columns[0].opened;
                ReloadFirstColumn();
                if (opened >= 0) {
                    m_columns[0].opened = opened == from ? to
                                          : from < opened && opened <= to
                                              ? opened - 1
                                          : to <= opened && opened < from
                                              ? opened + 1
                                              : opened;
                }
                Layout();
            }
            return true;
        }
    }
    RowButton button = RowButton::None;
    const Spot spot = HitTest(pt, &button);
    // A column's menu open: a click elsewhere only closes it.
    const bool inMenu = spot.row <= kMenuRow && spot.row > kLookRow;
    if (!inMenu && !(spot.row == -2 && button == RowButton::Sort) &&
        CloseMenus()) {
        Layout();
        return true;
    }
    // Back: the last column goes (the ones before it come back into view).
    if (spot.column == -2) {
        if (m_columns.size() > 1) {
            // (It goes out sliding with the others, or fading where it was.)
            m_leaving = std::move(m_columns.back());
            m_leavingAt = NowSeconds();
            m_columns.pop_back();
            m_columns.back().opened = -1;
            m_generation++;
            ClearSearch();
            ApplySearch();
            const size_t first = m_first;
            m_first = m_columns.size() > kShownColumns
                          ? m_columns.size() - kShownColumns
                          : 0;
            Layout();
            SlideColumns(first);
            if (m_first != first) {
                const D2D1_RECT_F& last = m_columns.back().rect;
                m_leaving.rect = {last.left + m_columnStep, last.top,
                                  last.right + m_columnStep, last.bottom};
            }
            StartIslandAnimation();
        }
        return true;
    }
    if (spot.column < 0) {
        return false;
    }
    // The order of a folder's items (that column's own): its menu, opened or
    // closed, and its direction, switched.
    if (spot.row == -2 && button == RowButton::Sort) {
        const bool open = !m_columns[spot.column].menu;
        CloseMenus();
        m_columns[spot.column].menu = open;
        m_hover = {-1, -1};
        Layout();
        return true;
    }
    if (spot.row == -2 && button == RowButton::Direction) {
        FolderOrder order = m_columns[spot.column].order;
        order.descending = !order.descending;
        Reorder(spot.column, order, m_columns[spot.column].filter);
        return true;
    }
    // A row of the menu: an order (the one already chosen goes the other
    // way; a new one starts as Explorer's does, dates and sizes the newest
    // and largest first), folders mixed with the files or not, or the kind
    // shown. It closes.
    if (inMenu) {
        const MenuRow& choice = MenuRows()[kMenuRow - spot.row];
        Column& column = m_columns[spot.column];
        FolderOrder order = column.order;
        FolderFilter filter = column.filter;
        switch (choice.part) {
            case MenuPart::Sort:
                if ((int)order.sort == choice.value) {
                    order.descending = !order.descending;
                } else {
                    order.sort = (FolderSort)choice.value;
                    order.descending = order.sort == FolderSort::Date ||
                                       order.sort == FolderSort::Size;
                }
                break;
            case MenuPart::Mixed:
                order.mixed = !order.mixed;
                break;
            case MenuPart::Filter:
                filter = (FolderFilter)choice.value;
                break;
            default:
                break;
        }
        column.menu = false;
        Reorder(spot.column, order, filter);
        return true;
    }
    // A pin's icons and colors: one chosen (chosen again: its usual one),
    // any other color (Windows' dialog), both back to default, or closed.
    if (spot.row <= kLookRow) {
        const int k = kLookRow - spot.row;
        if (k == kLookApply) {
            CloseLook();
            return true;
        }
        const std::wstring pin = m_columns[spot.column].lookPin;
        const FolderLook* look = LookOf(pin);
        WCHAR glyph = look ? look->glyph : 0;
        int color = look ? look->color : -1;
        if (k < kLookGlyphs) {
            glyph = kFolderLookGlyphs[k] == glyph ? 0 : kFolderLookGlyphs[k];
        } else if (k < kLookReset - 1) {
            const int chosen = kFolderLookColors[k - kLookGlyphs];
            color = chosen == color ? -1 : chosen;
        } else if (k == kLookReset - 1) {
            StartLookColorDialog(pin);
            return false;
        } else {
            glyph = 0;
            color = -1;
        }
        SetLook(pin, glyph, color);
        return true;
    }
    // "Open in Explorer": the column's folder.
    if (spot.row == -2) {
        const std::wstring path = m_columns[spot.column].path;
        Close();
        OpenPath(path.starts_with(kPlacePrefix) ? L"shell:MyComputerFolder"
                                                : path);
        return false;
    }
    const FolderEntry* item = ItemAt(spot);
    if (!item) {
        return false;
    }
    switch (item->kind) {
        case FolderKind::AddFolder: {
            if (m_dialogShown) {
                return false;
            }
            auto* job = new FolderPickJob{
                m_hwnd, Tr(L"Pin a folder to the island",
                           L"Fixar uma pasta na ilha"),
                kPickPin, {}};
            if (HANDLE thread = StartDialogThread(FolderPickThreadProc, job)) {
                m_threads.push_back(thread);
            }
            return false;
        }
        case FolderKind::WindowsPlaces:
            OpenColumn(spot);
            return true;
        // A Windows place: its pin pins it; a click elsewhere on it opens it
        // like a pinned one (below).
        case FolderKind::PlaceToPin:
            if (button != RowButton::Pin) {
                break;
            }
            m_pins.push_back(std::wstring(kPlacePrefix) + item->path);
            SavePins();
            LoadPins();
            Layout();
            return true;
        default:
            break;
    }
    // A favorite file, used (opened, copied): still there? Gone from its
    // place, it's let go; on a drive not there now, said so. (Its "x" takes
    // it out either way.)
    if (item->pinned && item->kind == FolderKind::File &&
        button != RowButton::Remove) {
        const FavoritePlace place = FavoritePlaceNow(item->path);
        if (place != FavoritePlace::Here) {
            const std::wstring name = item->name;
            if (place == FavoritePlace::Gone) {
                m_pins.erase(m_pins.begin() + spot.row);
                SavePins();
                ReloadPinsKeepingColumns();
                StartIslandAnimation();
                Layout();
            }
            ShowIslandNotice(
                0xE734, 0xFF9F0A,
                place == FavoritePlace::Gone
                    ? Tr(L"Favorite moved or deleted",
                         L"Favorito movido ou excluído")
                    : Tr(L"The favorite's drive isn't connected",
                         L"A unidade do favorito não está conectada"),
                name);
            return true;
        }
    }
    // A file's star: a favorite (with the pins), or not anymore.
    if (button == RowButton::Pin && item->kind == FolderKind::File) {
        ToggleFavorite(item->path);
        return true;
    }
    // A pin's pencil: its icons and colors beside it (again: they go).
    if (button == RowButton::Edit && item->pinned) {
        if (m_columns.size() > 1 &&
            m_columns[1].lookPin == m_pins[spot.row]) {
            CloseLook();
        } else {
            OpenLook(spot.row);
        }
        return true;
    }
    if (button == RowButton::Remove && item->pinned) {
        // Unpinned (one row of the first column), its icon and color gone.
        const std::wstring pin = m_pins[spot.row];
        m_pins.erase(m_pins.begin() + spot.row);
        SavePins();
        SetLook(pin, 0, -1);
        LoadPins();
        Layout();
        return true;
    }
    if (button == RowButton::Pin) {
        if (std::find(m_pins.begin(), m_pins.end(), item->path) ==
            m_pins.end()) {
            m_pins.push_back(item->path);
            SavePins();
            // The first column again, the rest as it was.
            ReloadFirstColumn();
            Layout();
        }
        return true;
    }
    // A file's copy buttons: a check on the one used a moment.
    if (button == RowButton::CopyFile || button == RowButton::CopyPath) {
        const bool copied =
            button == RowButton::CopyFile
                ? CopyFileToClipboard(m_hwnd, item->path)
                : CopyTextToClipboard(m_hwnd, item->path);
        if (copied) {
            m_copiedPath = item->path;
            m_copiedButton = button;
            SetTimer(m_hwnd, kCopiedTimerId, kCopiedMs, nullptr);
        }
        return true;
    }
    // A folder (or a drive, This PC): what's in it, beside it.
    if (Navigable(spot)) {
        OpenColumn(spot);
        return true;
    }
    const std::wstring path = ItemPath(*item);
    if (path.empty()) {
        return false;
    }
    Close();
    OpenPath(path.starts_with(kPlacePrefix) ? L"shell:MyComputerFolder" : path);
    return false;
}

void FoldersPanel::Draw(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush) {
    if (!m_rowFormat || !m_rowDateFormat || !m_rowIconFormat ||
        !m_rowSmallIconFormat) {
        return;
    }
    const float s = m_scale;
    const float radius = std::round(8 * s);
    const float icon = std::round(30 * s);
    const float iconSize = std::round(16 * s);
    const double now = NowSeconds();
    // (`tint`: a pin's own color for its icon, 0xRRGGBB, or -1.)
    auto drawRow = [&](const D2D1_RECT_F& row, bool lit, bool opened,
                       WCHAR glyph, ID2D1Bitmap* bitmap,
                       const std::wstring& text, bool arrow, float alpha,
                       float endRoom = 0, int tint = -1) {
        const float shown = Hover(row, lit);
        if (opened || shown > 0.01f) {
            brush->SetColor(opened ? Accent(0.2f) : Fg(0.09f * shown));
            GlassFill(target, {row, radius, radius}, brush);
        }
        if (bitmap) {
            // (A thumbnail keeps its proportions.)
            const float x = row.left + (icon - iconSize) / 2;
            const float y = (row.top + row.bottom - iconSize) / 2;
            DrawBitmapSmooth(target, bitmap,
                             FitInBox(bitmap->GetSize(),
                                      {x, y, x + iconSize, y + iconSize}),
                             alpha);
        } else if (glyph) {
            brush->SetColor(tint >= 0 ? RgbColor(tint, alpha)
                                      : Fg(0.85f * alpha));
            DrawGlyph(target, &glyph, 1, m_rowIconFormat.get(),
                      {row.left, row.top, row.left + icon, row.bottom},
                      brush);
        }
        brush->SetColor(Fg(0.92f * alpha));
        // (Room for a folder's pin under the mouse.)
        const float end =
            row.right - std::round(arrow ? (lit ? 50 : 22) : 8) * s;
        const float right = std::min(end, row.right - endRoom);
        target->DrawText(text.c_str(), (UINT32)text.size(), m_rowFormat.get(),
                         {row.left + icon + std::round(2 * s), row.top, right,
                          row.bottom},
                         brush);
        if (arrow) {
            const WCHAR next = 0xE76C;
            brush->SetColor(Fg(0.45f * alpha));
            DrawGlyph(target, &next, 1, m_rowSmallIconFormat.get(),
                      {end, row.top, row.right - std::round(4 * s),
                       row.bottom},
                      brush);
        }
    };
    // The search in the folder shown last.
    if (SearchShown()) {
        DrawTextBox(target, brush, m_searchBox, m_search, m_searchEdit,
                    Tr(L"Search here (a name or *.pdf)",
                       L"Buscar aqui (um nome ou *.pdf)"),
                    true);
    }
    // Copy or move? (the first file dragged out).
    if (m_asking) {
        const float s = m_scale;
        const float r = std::round(10 * s);
        brush->SetColor(Fg(0.06f));
        GlassFill(target, {m_askRect, r, r}, brush);
        PCWSTR question = Tr(L"Files dragged out of the island are:",
                             L"Arquivos arrastados para fora da ilha são:");
        brush->SetColor(Fg(0.9f));
        target->DrawText(question, (UINT32)wcslen(question),
                         m_rowFormat.get(),
                         {m_askRect.left + std::round(10 * s), m_askRect.top,
                          m_askRect.right - std::round(10 * s),
                          m_askRect.top + std::round(28 * s)},
                         brush);
        DrawButton(target, brush, m_askCopy, Tr(L"Copied", L"Copiados"), true,
                   m_askHover == kAskCopy);
        DrawButton(target, brush, m_askMove, Tr(L"Moved", L"Movidos"), true,
                   m_askHover == kAskMove);
        DrawRememberChoice(target, brush, m_askRememberRect, m_askRemember,
                           m_askHover == kAskRemember, s,
                           m_rowSmallIconFormat.get(), m_rowFormat.get());
    }
    // The button back, with the folder shown last.
    if (m_back.right > m_back.left) {
        const std::wstring back =
            std::wstring(Tr(L"Back", L"Voltar"));
        drawRow(m_back, m_hover == Spot{-2, -2}, false, (WCHAR)0xE72B, nullptr,
                back, false, 0.85f);
    }
    // The arrow under the mouse (which come first): its tip, drawn over the
    // columns once they're drawn.
    D2D1_RECT_F tipButton{};
    float tipShown = 0;
    PCWSTR tipFirst = nullptr;
    PCWSTR tipWhich = nullptr;
    // A column at `area` (`i`: its place, -1 for the one going out).
    auto drawColumn = [&](const Column& column, int i,
                          const D2D1_RECT_F& area) {
        float y = area.top;
        if (i != 0) {
            // A faint line between the columns.
            brush->SetColor(Fg(0.1f));
            target->FillRectangle({area.left - std::round(3 * s), area.top,
                                   area.left - std::round(2 * s), area.bottom},
                                  brush);
        }
        // A pin's icons and colors: their title, the icons (in its color),
        // the colors (the one chosen ringed; the last one any other),
        // "Back to default" and "Apply".
        if (!column.lookPin.empty()) {
            drawRow({area.left, y, area.right, y + m_rowHeight}, false, false,
                    (WCHAR)0xE790, nullptr,
                    Tr(L"Icon and color", L"Ícone e cor"), false, 0.75f);
            const FolderLook* look = LookOf(column.lookPin);
            const WCHAR current = look ? look->glyph : 0;
            const int tint = look ? look->color : -1;
            const bool custom =
                tint >= 0 && std::find(std::begin(kFolderLookColors),
                                       std::end(kFolderLookColors),
                                       tint) == std::end(kFolderLookColors);
            for (int k = 0; k <= kLookApply; k++) {
                const D2D1_RECT_F cell = LookCell(area, k);
                if (cell.bottom > area.bottom + 0.5f) {
                    continue;
                }
                const bool lit = i >= 0 && m_hover == Spot{i, kLookRow - k};
                if (k >= kLookReset) {
                    const bool apply = k == kLookApply;
                    drawRow(cell, lit, false,
                            apply ? (WCHAR)0xE73E : (WCHAR)0xE7A7, nullptr,
                            apply ? Tr(L"Apply", L"Aplicar")
                                  : Tr(L"Back to default", L"Restaurar padrão"),
                            false, 0.85f);
                    continue;
                }
                const float shown = Hover(cell, lit);
                const float inset = std::round(2 * s);
                const D2D1_RECT_F inner{cell.left + inset, cell.top + inset,
                                        cell.right - inset,
                                        cell.bottom - inset};
                const bool chosen =
                    k < kLookGlyphs && kFolderLookGlyphs[k] == current;
                if (chosen || shown > 0.01f) {
                    brush->SetColor(chosen ? Accent(0.25f)
                                           : Fg(0.09f * shown));
                    GlassFill(target, {inner, radius, radius}, brush);
                }
                if (k < kLookGlyphs) {
                    brush->SetColor(tint >= 0 ? RgbColor(tint, 1)
                                              : Fg(0.85f));
                    DrawGlyph(target, &kFolderLookGlyphs[k], 1,
                              m_rowIconFormat.get(), cell, brush);
                    continue;
                }
                const D2D1_POINT_2F middle{(cell.left + cell.right) / 2,
                                           (cell.top + cell.bottom) / 2};
                const float dot = std::round(8 * s);
                const bool last = k == kLookReset - 1;
                const int color =
                    last ? (custom ? tint : -1)
                         : kFolderLookColors[k - kLookGlyphs];
                if (color >= 0) {
                    brush->SetColor(RgbColor(color, 1));
                    target->FillEllipse({middle, dot, dot}, brush);
                } else {
                    // (Any other color: the palette.)
                    const WCHAR palette = 0xE790;
                    brush->SetColor(Fg(0.7f));
                    DrawGlyph(target, &palette, 1, m_rowSmallIconFormat.get(),
                              cell, brush);
                }
                if (color >= 0 && color == tint) {
                    brush->SetColor(Fg(0.9f));
                    target->DrawEllipse(
                        {middle, dot + std::round(3 * s),
                         dot + std::round(3 * s)},
                        brush, std::max(1.0f, 1.5f * s));
                }
            }
            return;
        }
        if (i != 0) {
            const D2D1_RECT_F header{area.left, y, area.right,
                                     y + m_rowHeight};
            const bool onHeader = m_hover == Spot{(int)i, -2};
            drawRow(header, onHeader && m_buttonHover == RowButton::None, false,
                    (WCHAR)0xE8A7, nullptr,
                    Tr(L"Open in Explorer", L"Abrir no Explorador"), false,
                    0.75f, HeaderButtonsWidth());
            // The order: its menu (with the order's name, a funnel while one
            // kind is shown), and beside it an arrow for its direction (down:
            // Z to A, the newest, the largest first).
            {
                const float buttonTop = header.top + std::round(4 * s);
                const float buttonBottom = header.bottom - std::round(4 * s);
                const float sortRight = header.right - HeaderButtonsWidth() +
                                        SortButtonWidth();
                const D2D1_RECT_F sort{sortRight - SortButtonWidth(),
                                       buttonTop, sortRight, buttonBottom};
                const bool sortLit =
                    (onHeader && m_buttonHover == RowButton::Sort) ||
                    column.menu;
                const float sortRadius = (sort.bottom - sort.top) / 2;
                brush->SetColor(Fg(0.06f + 0.08f * Hover(sort, sortLit)));
                GlassFill(target, {sort, sortRadius, sortRadius}, brush);
                const bool filtered = column.filter != FolderFilter::All;
                const WCHAR glyph = filtered ? 0xE71C : 0xE8CB;
                brush->SetColor(filtered ? Accent(1) : Fg(0.7f));
                DrawGlyph(target, &glyph, 1, m_rowSmallIconFormat.get(),
                          {sort.left + std::round(4 * s), sort.top,
                           sort.left + std::round(22 * s), sort.bottom},
                          brush);
                PCWSTR order =
                    column.order.sort == FolderSort::Date ? Tr(L"Date", L"Data")
                    : column.order.sort == FolderSort::Type
                        ? Tr(L"Type", L"Tipo")
                    : column.order.sort == FolderSort::Size
                        ? Tr(L"Size", L"Tamanho")
                        : Tr(L"Name", L"Nome");
                brush->SetColor(Fg(0.7f));
                target->DrawText(order, (UINT32)wcslen(order),
                                 m_rowFormat.get(),
                                 {sort.left + std::round(24 * s), sort.top,
                                  sort.right - std::round(4 * s), sort.bottom},
                                 brush);
                const D2D1_RECT_F direction{
                    header.right - DirectionButtonWidth(), buttonTop,
                    header.right, buttonBottom};
                const bool directionLit =
                    onHeader && m_buttonHover == RowButton::Direction;
                brush->SetColor(
                    Fg(0.06f + 0.08f * Hover(direction, directionLit)));
                GlassFill(target, {direction, sortRadius, sortRadius}, brush);
                // (Arrow up / arrow down.)
                const WCHAR arrow = column.order.descending ? 0xE74B : 0xE74A;
                brush->SetColor(Fg(0.7f));
                DrawGlyph(target, &arrow, 1, m_rowSmallIconFormat.get(),
                          direction, brush);
                if (i >= 0) {
                    const float tip = Hover(HoverKey(7300, i), directionLit);
                    if (tip > 0.01f) {
                        tipButton = direction;
                        tipShown = tip;
                        tipFirst = OrderWay(column.order);
                        tipWhich =
                            column.order.sort == FolderSort::Date
                                ? Tr(L"By date modified",
                                     L"Pela data de modificação")
                            : column.order.sort == FolderSort::Type
                                ? Tr(L"By type", L"Pelo tipo")
                            : column.order.sort == FolderSort::Size
                                ? Tr(L"By size", L"Pelo tamanho")
                                : Tr(L"By name", L"Pelo nome");
                    }
                }
            }
            y += m_rowHeight;
        }
        // Its menu open: the orders (the one chosen ticked, with its
        // direction), folders mixed with the files, and the kinds shown.
        if (column.menu) {
            const auto& rows = MenuRows();
            for (size_t k = 0; k < rows.size(); k++) {
                if (y + m_rowHeight > area.bottom + 0.5f) {
                    break;
                }
                const D2D1_RECT_F rect{area.left, y, area.right,
                                       y + m_rowHeight};
                y += m_rowHeight;
                const MenuRow& row = rows[k];
                if (row.part == MenuPart::Caption) {
                    PCWSTR caption = row.value == 0
                                         ? Tr(L"Sort by", L"Ordenar por")
                                         : Tr(L"Show", L"Mostrar");
                    brush->SetColor(Fg(0.5f));
                    target->DrawText(caption, (UINT32)wcslen(caption),
                                     m_rowFormat.get(),
                                     {rect.left + std::round(10 * s), rect.top,
                                      rect.right, rect.bottom},
                                     brush);
                    continue;
                }
                const bool lit =
                    i >= 0 && m_hover == Spot{i, kMenuRow - (int)k};
                const bool sorted = row.part == MenuPart::Sort &&
                                    (int)column.order.sort == row.value;
                const bool ticked =
                    sorted ||
                    (row.part == MenuPart::Mixed && column.order.mixed) ||
                    (row.part == MenuPart::Filter &&
                     (int)column.filter == row.value);
                PCWSTR text =
                    row.part == MenuPart::Sort
                        ? SortName((FolderSort)row.value)
                    : row.part == MenuPart::Mixed
                        ? Tr(L"Folders mixed with files",
                             L"Pastas junto com os arquivos")
                        : FilterName((FolderFilter)row.value);
                drawRow(rect, lit, false, ticked ? (WCHAR)0xE73E : 0, nullptr,
                        text, false, 1.0f, sorted ? std::round(30 * s) : 0);
                if (sorted) {
                    const WCHAR arrow =
                        column.order.descending ? 0xE74B : 0xE74A;
                    brush->SetColor(Fg(0.6f));
                    DrawGlyph(target, &arrow, 1, m_rowSmallIconFormat.get(),
                              {rect.right - std::round(28 * s),
                               rect.top, rect.right - std::round(4 * s),
                               rect.bottom},
                              brush);
                }
            }
            return;
        }
        // Files held over the column's own folder: the column outlined.
        if (m_dropSpot == Spot{(int)i, -3}) {
            brush->SetColor(Accent(0.9f));
            target->DrawRoundedRectangle(
                {{area.left + s, area.top + s, area.right - s, area.bottom - s},
                 radius, radius},
                brush, std::max(1.0f, 1.5f * s));
        }
        if (column.loading) {
            // (Only for a folder that takes a while.)
            if (now - column.loadingSince >= kReadingDelay) {
                brush->SetColor(Fg(0.5f));
                PCWSTR text = Tr(L"Reading…", L"Lendo…");
                target->DrawText(text, (UINT32)wcslen(text), m_rowFormat.get(),
                                 {area.left + icon, y, area.right,
                                  y + m_rowHeight},
                                 brush);
            }
            return;
        }
        if (column.items.empty() && i != 0) {
            brush->SetColor(Fg(0.5f));
            PCWSTR text = !column.all.empty()
                              ? Tr(L"Nothing found", L"Nada encontrado")
                              : Tr(L"Empty", L"Vazia");
            target->DrawText(text, (UINT32)wcslen(text), m_rowFormat.get(),
                             {area.left + icon, y, area.right,
                              y + m_rowHeight},
                             brush);
            return;
        }
        for (int row = column.top; row < (int)column.items.size(); row++) {
            if (y + m_rowHeight > area.bottom + 0.5f) {
                break;
            }
            // (The pins in the order they'd have, one being dragged.)
            const int source = i == 0 ? PinShownAt(row) : row;
            const FolderEntry& item = column.items[source];
            // (Coming in: fading in as it rises into place.)
            const float in = RowIn(column, row - column.top, item.path, now);
            const float rise = (1 - in) * std::round(6 * s);
            const D2D1_RECT_F rect{area.left, y + rise, area.right,
                                   y + m_rowHeight + rise};
            const bool held = i == 0 && m_dragging && row == m_dropRow;
            // (Files held over it: lit too.)
            const bool lit = held ||
                             (!m_dragging && m_hover == Spot{(int)i, row}) ||
                             m_dropSpot == Spot{(int)i, row};
            // (A row's buttons only under the mouse, not under files.)
            const bool buttons = lit && m_dropSpot == Spot{-1, -1};
            const FolderPlace* place =
                item.kind == FolderKind::Place ||
                        item.kind == FolderKind::PlaceToPin
                    ? FindFolderPlace(item.path)
                    : nullptr;
            // (A pin: its own icon, or a folder's.)
            const WCHAR glyph = item.glyph ? item.glyph
                                : place    ? place->glyph
                                : item.kind == FolderKind::Folder && item.pinned
                                    ? (WCHAR)0xE8B7
                                : item.kind == FolderKind::Drive
                                    ? (WCHAR)0xEDA2
                                : item.kind == FolderKind::AddFolder
                                    ? (WCHAR)0xE710
                                : item.kind == FolderKind::WindowsPlaces
                                    ? (WCHAR)0xE80F
                                : item.kind == FolderKind::More
                                    ? (WCHAR)0xE712
                                : item.kind == FolderKind::PlaceToPin
                                    ? (WCHAR)0xE718
                                    : (WCHAR)0;
            ID2D1Bitmap* thumbnail =
                item.kind == FolderKind::File &&
                        (g_settings.islandFolderThumbnails ||
                         HasOwnFileIcon(item.path))
                    ? m_thumbs.Get(target, Wic(), m_hwnd, item.path,
                                   (int)std::ceil(iconSize))
                    : nullptr;
            ID2D1Bitmap* bitmap =
                thumbnail ? thumbnail
                : item.kind == FolderKind::File ||
                        (item.kind == FolderKind::Folder && !item.pinned)
                    ? TypeIcon(target, item)
                    : nullptr;
            const bool navigable = i >= 0 && Navigable({(int)i, source});
            // (Just dropped here: lit a moment as it shows.)
            if (const float dropped = DroppedLit(column, item, now);
                dropped > 0) {
                brush->SetColor(Accent(0.35f * dropped));
                target->FillRoundedRectangle({rect, radius, radius}, brush);
            }
            // Sorted by date, type or size: that at the end (a folder has no
            // size), in one column for files and folders, the name cut
            // before it. A folder's arrow shows there only under the mouse
            // (with its pin, the date left of them).
            const std::wstring* info =
                column.order.sort == FolderSort::Date   ? &item.date
                : column.order.sort == FolderSort::Type ? &item.type
                : column.order.sort == FolderSort::Size ? &item.sizeText
                                                        : nullptr;
            const bool dated = info && !info->empty();
            const bool arrow = navigable && !(buttons && item.pinned) &&
                               (!dated || lit);
            // (A file's star and copy buttons under the mouse, see below.)
            const bool copyButtons =
                buttons && item.kind == FolderKind::File && !m_dragging;
            const float dateRight =
                rect.right - std::round(arrow ? 50 : copyButtons ? 80 : 8) * s;
            const float dateLeft =
                dateRight -
                std::round(
                    (column.order.sort == FolderSort::Type ? 130 : 112) * s);
            // (A pin's buttons under the mouse: its name cut before them.)
            const float endRoom =
                dated ? rect.right - dateLeft + std::round(4 * s)
                : copyButtons ? std::round(80 * s)
                : buttons && item.pinned && !m_dragging ? std::round(56 * s)
                : buttons && item.kind == FolderKind::PlaceToPin
                    ? std::round(50 * s)
                    : 0;
            drawRow(rect, lit, column.opened == source, bitmap ? 0 : glyph,
                    bitmap, item.name, arrow, in, endRoom,
                    item.pinned ? item.color : -1);
            if (dated) {
                brush->SetColor(Fg(0.5f * in));
                target->DrawText(info->c_str(), (UINT32)info->size(),
                                 m_rowDateFormat.get(),
                                 {dateLeft, rect.top, dateRight, rect.bottom},
                                 brush);
            }
            // A file: copy it (pasted in a folder, it goes there), and copy
            // its path (the one just used shows a check a moment), ending
            // `right` (its path's button there).
            auto drawCopyButtons = [&](float right) {
                const RowButton kinds[2] = {RowButton::CopyFile,
                                            RowButton::CopyPath};
                const WCHAR glyphs[2] = {0xE8C8, 0xE71B};
                for (int k = 0; k < 2; k++) {
                    const bool done = m_copiedButton == kinds[k] &&
                                      m_copiedPath == item.path;
                    const WCHAR shown = done ? (WCHAR)0xE73E : glyphs[k];
                    brush->SetColor(done ? Accent(0.95f)
                                    : m_buttonHover == kinds[k] ? Fg(0.95f)
                                                                : Fg(0.5f));
                    const float end = right - std::round(24 * (1 - k) * s);
                    DrawGlyph(target, &shown, 1, m_rowSmallIconFormat.get(),
                              {end - std::round(24 * s), rect.top, end,
                               rect.bottom},
                              brush);
                }
            };
            // A pinned row under the mouse: its "x" and its pencil (its icon
            // and color), a favorite file's copy buttons instead; a folder or
            // a Windows place: its pin; a file: its star, then its copy
            // buttons.
            if (buttons && item.pinned && !m_dragging) {
                const WCHAR close = 0xE711;
                brush->SetColor(m_buttonHover == RowButton::Remove
                                    ? D2D1::ColorF(1, 0.36f, 0.3f, 1)
                                    : Fg(0.55f));
                DrawGlyph(target, &close, 1, m_rowSmallIconFormat.get(),
                          {rect.right - std::round(28 * s), rect.top,
                           rect.right - std::round(4 * s), rect.bottom},
                          brush);
                if (item.kind == FolderKind::File) {
                    drawCopyButtons(rect.right - std::round(28 * s));
                    y += m_rowHeight;
                    continue;
                }
                const WCHAR edit = 0xE70F;
                brush->SetColor(m_buttonHover == RowButton::Edit ? Fg(0.95f)
                                                                 : Fg(0.55f));
                DrawGlyph(target, &edit, 1, m_rowSmallIconFormat.get(),
                          {rect.right - std::round(52 * s), rect.top,
                           rect.right - std::round(28 * s), rect.bottom},
                          brush);
            } else if (buttons && (item.kind == FolderKind::Folder ||
                                   item.kind == FolderKind::PlaceToPin)) {
                const bool pinned =
                    std::find(m_pins.begin(), m_pins.end(), item.path) !=
                    m_pins.end();
                const WCHAR pin = kGlyphPin;
                brush->SetColor(pinned ? Accent(0.9f)
                                : m_buttonHover == RowButton::Pin
                                    ? Fg(0.95f)
                                    : Fg(0.5f));
                DrawGlyph(target, &pin, 1, m_rowSmallIconFormat.get(),
                          {rect.right - std::round(50 * s), rect.top,
                           rect.right - std::round(26 * s), rect.bottom},
                          brush);
            } else if (copyButtons) {
                // (Its star lit in the accent color while it's a favorite.)
                const bool favorite = IsFavorite(item.path);
                const WCHAR star = favorite ? (WCHAR)0xE735 : (WCHAR)0xE734;
                brush->SetColor(favorite ? Accent(0.95f)
                                : m_buttonHover == RowButton::Pin ? Fg(0.95f)
                                                                  : Fg(0.5f));
                DrawGlyph(target, &star, 1, m_rowSmallIconFormat.get(),
                          {rect.right - std::round(76 * s), rect.top,
                           rect.right - std::round(52 * s), rect.bottom},
                          brush);
                drawCopyButtons(rect.right - std::round(4 * s));
            }
            y += m_rowHeight;
        }
    };
    // The columns, sliding while one goes out of view on a side (the one
    // leaving drawn too), kept between the panel's sides.
    const float slide = ColumnSlide(now);
    const bool leaving = now - m_leavingAt < kSlideSeconds;
    const bool moving = slide != 0 || leaving;
    D2D1_MATRIX_3X2_F base;
    target->GetTransform(&base);
    if (moving && m_first < m_columns.size()) {
        const D2D1_RECT_F& first = m_columns[m_first].rect;
        target->PushAxisAlignedClip(
            {first.left - std::round(4 * s), first.top,
             (float)m_size.cx - std::round(4 * s), (float)m_size.cy},
            D2D1_ANTIALIAS_MODE_ALIASED);
        target->SetTransform(D2D1::Matrix3x2F::Translation(slide, 0) * base);
    }
    if (slide > 0 && m_first > 0 && m_first < m_columns.size()) {
        const D2D1_RECT_F& first = m_columns[m_first].rect;
        drawColumn(m_columns[m_first - 1], (int)m_first - 1,
                   {first.left - m_columnStep, first.top,
                    first.right - m_columnStep, first.bottom});
    }
    for (size_t i = m_first; i < m_columns.size(); i++) {
        drawColumn(m_columns[i], (int)i, m_columns[i].rect);
    }
    if (leaving) {
        // (Fading where it was, when the others stay.)
        const float alpha =
            slide != 0
                ? 1.0f
                : (float)std::clamp(1 - (now - m_leavingAt) / kSlideSeconds,
                                    0.0, 1.0);
        const bool columnFading = alpha < 0.999f;
        if (columnFading) {
            target->PushLayer(
                D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr,
                                      D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                      D2D1::IdentityMatrix(), alpha),
                nullptr);
        }
        drawColumn(m_leaving, -1, m_leaving.rect);
        if (columnFading) {
            target->PopLayer();
        }
    }
    if (moving && m_first < m_columns.size()) {
        target->SetTransform(base);
        target->PopAxisAlignedClip();
    }
    // The arrow's tip: which come first, and by what, in a bubble under it
    // (its right side at the arrow's).
    if (tipShown > 0.01f && !moving && tipFirst && tipWhich) {
        PCWSTR first = tipFirst;
        PCWSTR which = tipWhich;
        // (Laid out again only for other texts or size.)
        if (m_tipText != first || m_tipWhichText != which ||
            m_tipFormat != m_rowFormat.get()) {
            m_tipText = first;
            m_tipWhichText = which;
            m_tipFormat = m_rowFormat.get();
            m_tipFirst = m_tipWhich = nullptr;
            if (SUCCEEDED(m_dwrite->CreateTextLayout(
                    first, (UINT32)wcslen(first), m_rowFormat.get(), 1000,
                    m_rowHeight, m_tipFirst.put())) &&
                SUCCEEDED(m_dwrite->CreateTextLayout(
                    which, (UINT32)wcslen(which), m_rowDateFormat.get(), 1000,
                    m_rowHeight, m_tipWhich.put()))) {
                m_tipWhich->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                m_tipFirst->SetParagraphAlignment(
                    DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
                m_tipWhich->SetParagraphAlignment(
                    DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            } else {
                m_tipFirst = m_tipWhich = nullptr;
            }
        }
        IDWriteTextLayout* firstLayout = m_tipFirst.get();
        IDWriteTextLayout* whichLayout = m_tipWhich.get();
        DWRITE_TEXT_METRICS firstMetrics{}, whichMetrics{};
        if (firstLayout && whichLayout) {
            firstLayout->GetMetrics(&firstMetrics);
            whichLayout->GetMetrics(&whichMetrics);
            const float pad = std::round(8 * s);
            const float width =
                std::ceil(std::max(firstMetrics.width, whichMetrics.width)) +
                pad * 2;
            const float height = std::ceil(firstMetrics.height +
                                           whichMetrics.height) +
                                 pad * 1.5f;
            const float top = tipButton.bottom + std::round(6 * s);
            const D2D1_RECT_F bubble{tipButton.right - width, top,
                                     tipButton.right, top + height};
            DrawTipBubble(target, brush, bubble, std::round(6 * s), tipShown,
                          s);
            brush->SetColor(Fg(0.92f * tipShown));
            target->DrawTextLayout({bubble.left + pad,
                                    bubble.top + pad * 0.75f},
                                   firstLayout, brush);
            brush->SetColor(Fg(0.55f * tipShown));
            target->DrawTextLayout(
                {bubble.left + pad,
                 bubble.top + pad * 0.75f + firstMetrics.height},
                whichLayout, brush);
        }
    }
    // The file the mouse rests on: its thumbnail big beside its column (or
    // before it, without room after it), inside the columns.
    if (m_previewShown && m_hover == m_previewSpot &&
        g_settings.islandFolderThumbnails && !m_dragging) {
        const FolderEntry* item = ItemAt(m_previewSpot);
        ID2D1Bitmap* big =
            item && m_previewSpot.column < (int)m_columns.size()
                ? m_thumbs.Get(target, Wic(), m_hwnd, item->path,
                               (int)std::round(200 * s))
                : nullptr;
        if (big) {
            const Column& column = m_columns[m_previewSpot.column];
            const float pad = std::round(8 * s);
            const D2D1_SIZE_F size = big->GetSize();
            const float most = std::round(200 * s);
            const float fit =
                std::min(1.0f, most / std::max(size.width, size.height));
            const float w = std::round(size.width * fit) + pad * 2;
            const float h = std::round(size.height * fit) + pad * 2;
            const float areaLeft = m_columns[m_first].rect.left;
            const float areaRight = m_columns.back().rect.right;
            const float areaTop = m_columns[m_first].rect.top;
            const float areaBottom = column.rect.bottom;
            const int header = m_previewSpot.column > 0 ? 1 : 0;
            const float rowTop =
                column.rect.top +
                (header + m_previewSpot.row - column.top) * m_rowHeight;
            float left = column.rect.right + std::round(6 * s);
            if (left + w > areaRight) {
                left = column.rect.left - std::round(6 * s) - w;
            }
            left = std::clamp(left, areaLeft, std::max(areaLeft, areaRight - w));
            const float top = std::clamp(rowTop, areaTop,
                                         std::max(areaTop, areaBottom - h));
            const D2D1_RECT_F box{left, top, left + w, top + h};
            const float r = std::round(10 * s);
            brush->SetColor(Bg(1));
            target->FillRoundedRectangle({box, r, r}, brush);
            brush->SetColor(Fg(0.15f));
            target->DrawRoundedRectangle({box, r, r}, brush,
                                         std::max(1.0f, s));
            DrawBitmapSmooth(target, big,
                             FitInBox(size, {box.left + pad, box.top + pad,
                                             box.right - pad,
                                             box.bottom - pad}));
        }
    }
}

