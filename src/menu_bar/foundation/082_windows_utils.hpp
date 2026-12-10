#pragma once
// System.Link.TargetParsingPath (the program a shortcut opens) and
// BHID_EnumItems (a folder's items, one by one).
constexpr PROPERTYKEY kPKEY_Link_TargetParsingPath = {
    {0xb9b4b3fc,
     0x2b51,
     0x4a42,
     {0xb5, 0xd8, 0x32, 0x41, 0x46, 0xaf, 0xcf, 0x25}},
    2};
constexpr GUID kBHID_EnumItems = {
    0x94f60519,
    0x2850,
    0x4924,
    {0xaa, 0x5a, 0xd1, 0x5e, 0x84, 0x86, 0x80, 0x39}};

// Whether an app's name comes before another's, as Start sorts them: in
// the user's language, ignoring case and accents, numbers by their value.
bool LauncherNameBefore(const std::wstring& a, const std::wstring& b) {
    return CompareStringEx(LOCALE_NAME_USER_DEFAULT,
                           LINGUISTIC_IGNORECASE | NORM_IGNORENONSPACE |
                               SORT_DIGITSASNUMBERS,
                           a.c_str(), (int)a.size(), b.c_str(),
                           (int)b.size(), nullptr, nullptr,
                           0) == CSTR_LESS_THAN;
}

// Whether a name starts with what's typed (ignoring case and accents).
bool LauncherNameStarts(const std::wstring& name, const std::wstring& query) {
    const size_t first = query.find_first_not_of(L' ');
    if (first == std::wstring::npos) {
        return true;
    }
    return FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                           FIND_STARTSWITH | LINGUISTIC_IGNORECASE |
                               LINGUISTIC_IGNOREDIACRITIC,
                           name.c_str(), (int)name.size(),
                           query.c_str() + first, (int)(query.size() - first),
                           nullptr, nullptr, nullptr, 0) >= 0;
}

// The apps shown for what's typed, as places in `apps` (sorted by name):
// with nothing typed, the favorites (`favoritesShown` says how many), then
// all of them; typed, the ones with each of its words in their name (see
// MatchesSearch), the favorites first, then the names starting with it.
std::vector<size_t> LauncherResults(const std::vector<LauncherApp>& apps,
                                    const std::vector<std::wstring>& favorites,
                                    const std::wstring& query,
                                    size_t* favoritesShown) {
    auto favorite = [&](const LauncherApp& app) {
        return std::find(favorites.begin(), favorites.end(), app.id) !=
               favorites.end();
    };
    std::vector<size_t> shown;
    *favoritesShown = 0;
    if (query.find_first_not_of(L' ') == std::wstring::npos) {
        for (size_t i = 0; i < apps.size(); i++) {
            if (favorite(apps[i])) {
                shown.push_back(i);
            }
        }
        *favoritesShown = shown.size();
        for (size_t i = 0; i < apps.size(); i++) {
            shown.push_back(i);
        }
        return shown;
    }
    // (Rank, then place: the same rank keeps the order of `apps`.)
    std::vector<std::pair<size_t, size_t>> ranked;
    for (size_t i = 0; i < apps.size(); i++) {
        if (MatchesSearch(apps[i].name, query)) {
            const size_t rank =
                (favorite(apps[i]) ? 0 : 2) +
                (LauncherNameStarts(apps[i].name, query) ? 0 : 1);
            ranked.push_back({rank, i});
        }
    }
    std::sort(ranked.begin(), ranked.end());
    for (const auto& entry : ranked) {
        shown.push_back(entry.second);
    }
    return shown;
}

// The favorites kept (see kLauncherFavoritesName): each once, the first
// kMaxLauncherFavorites.
std::vector<std::wstring> ParseLauncherFavorites(const std::wstring& text) {
    std::vector<std::wstring> favorites;
    for (std::wstring& id : SplitTextLines(text)) {
        if (favorites.size() >= kMaxLauncherFavorites) {
            break;
        }
        if (std::find(favorites.begin(), favorites.end(), id) ==
            favorites.end()) {
            favorites.push_back(std::move(id));
        }
    }
    return favorites;
}

std::wstring LauncherFavoritesText(const std::vector<std::wstring>& favorites) {
    std::wstring text;
    for (const auto& id : favorites) {
        text += id + L"\n";
    }
    return text;
}

// The Apps folder read on a thread of its own (its panel's), the apps
// sorted, posted back to the panel (WM_APP_LAUNCHER_LIST); it gives up when
// its panel goes (`stop`).
struct LauncherListJob {
    HWND panel;
    std::vector<LauncherApp> apps;
    std::shared_ptr<std::atomic<bool>> stop;
};

DWORD WINAPI LauncherListThreadProc(LPVOID parameter) {
    std::unique_ptr<LauncherListJob> job((LauncherListJob*)parameter);
    const HRESULT com = CoInitializeEx(
        nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    {
        winrt::com_ptr<IShellItem> folder;
        winrt::com_ptr<IEnumShellItems> items;
        if (SUCCEEDED(SHGetKnownFolderItem(kFOLDERID_AppsFolder,
                                           KF_FLAG_DEFAULT, nullptr,
                                           IID_PPV_ARGS(folder.put()))) &&
            SUCCEEDED(folder->BindToHandler(nullptr, kBHID_EnumItems,
                                            IID_PPV_ARGS(items.put())))) {
            winrt::com_ptr<IShellItem> item;
            while (!*job->stop && items->Next(1, item.put(), nullptr) == S_OK) {
                LauncherApp app;
                PWSTR text = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY,
                                                   &text))) {
                    app.name = text;
                    CoTaskMemFree(text);
                }
                text = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_PARENTRELATIVEPARSING,
                                                   &text))) {
                    app.id = text;
                    CoTaskMemFree(text);
                }
                // (A shortcut's program; a web link's or a packaged app's
                // has none on a drive.)
                if (const auto item2 = item.try_as<IShellItem2>()) {
                    text = nullptr;
                    if (SUCCEEDED(item2->GetString(kPKEY_Link_TargetParsingPath,
                                                   &text))) {
                        if (IsLocalDrivePath(text)) {
                            app.file = text;
                        } else if (text && (wcsncmp(text, L"\\\\", 2) == 0 ||
                                            (iswalpha(text[0]) &&
                                             text[1] == L':'))) {
                            app.remote = true;
                        }
                        CoTaskMemFree(text);
                    }
                }
                if (!app.name.empty() && !app.id.empty()) {
                    job->apps.push_back(std::move(app));
                }
                item = nullptr;
            }
        }
    }
    std::stable_sort(job->apps.begin(), job->apps.end(),
                     [](const LauncherApp& a, const LauncherApp& b) {
                         return LauncherNameBefore(a.name, b.name);
                     });
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    if (PostMessage(job->panel, WM_APP_LAUNCHER_LIST, 0, (LPARAM)job.get())) {
        job.release();
    }
    return 0;
}

// An app started: by Explorer, as the user and unelevated, when Windhawk
// runs as administrator (as OpenApp does); otherwise on a thread of its
// own, like an opening command (see RunUserCommand). False if it can't be.
bool StartLauncherApp(const LauncherApp& app) {
    const std::wstring target = L"shell:AppsFolder\\" + app.id;
    static const bool elevated = ProcessElevated(GetCurrentProcessId());
    if (elevated) {
        return ShellExecuteAsUser(target);
    }
    UserCommand command;
    command.target = target;
    return RunUserCommand(command);
}

// A file shown selected in Explorer.
bool ShowFileInExplorer(const std::wstring& file) {
    WCHAR windows[MAX_PATH];
    if (file.empty() || !GetWindowsDirectory(windows, ARRAYSIZE(windows))) {
        return false;
    }
    UserCommand command;
    command.target = std::wstring(windows) + L"\\explorer.exe";
    command.arguments = L"/select,\"" + file + L"\"";
    return RunUserCommand(command);
}

// Its panel: the search box (it has the keys as the panel opens), then a
// row for each app (its icon and name; its star, and a shortcut's folder
// button, under the mouse; a favorite's star always), under "Favorites"
// and "All apps" with nothing typed. The arrows move the one chosen (lit;
// the mouse chooses too), Enter or a click opens it, and the panel closes.
// The rows Page Up and Page Down move the launcher's choice by: those in
// view but one (the last one seen stays in view), one at least.
int LauncherPageRows(float room, float rowHeight) {
    return rowHeight > 0 ? std::max(1, (int)(room / rowHeight) - 1) : 1;
}

class LauncherPanel : public EditingPanel {
   protected:
    void Prepare(float scale) override {
        Wic();
        if (scale != m_iconScale) {
            m_iconScale = scale;
            m_icons.ForgetBitmaps();
        }
        PrepareFormats(scale);
        Layout();
    }

    void OnOpen() override {
        m_icons.ForgetBitmaps();
        m_icons.ForgetFailed();
        m_query.clear();
        m_queryEdit.Reset();
        m_hover = {};
        m_favorites = ParseLauncherFavorites(GetWholeStringValue(
            UserValueName(kLauncherFavoritesName).c_str(), 4096));
        g_lastTyped = NowSeconds();
        ReadList();
        Filter(false);
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        const Hit hit = HitTest(pt);
        if (hit == m_hover) {
            return false;
        }
        m_hover = hit;
        if (hit.entry >= 0) {
            m_selected = hit.entry;
        }
        return true;
    }
    bool OnMouseLeave() override {
        m_hover = {};
        return true;
    }
    bool OnMouseDown(POINT pt) override {
        if (!PointInRect(pt, m_searchBox)) {
            return false;
        }
        EditTextClick(m_query, m_queryEdit, pt);
        g_lastTyped = NowSeconds();
        return true;
    }
    bool OnMouseUp(POINT pt) override {
        const Hit hit = HitTest(pt);
        if (hit.entry < 0) {
            return false;
        }
        const LauncherApp app = m_apps[m_shown[hit.entry]];
        if (hit.part == Part::Star) {
            ToggleFavorite(app.id);
        } else if (hit.part == Part::Folder) {
            // (Its program shown selected in Explorer.)
            if (ShowFileInExplorer(app.file)) {
                Close();
            }
        } else {
            Open(hit.entry);
        }
        return true;
    }
    bool OnWheel(int delta) override {
        return m_scroll.Wheel(delta, std::round(60 * m_scale));
    }
    // Escape clears what's typed first; the arrows choose another app,
    // Page Up and Page Down a page further, Ctrl+Home and Ctrl+End the
    // first and the last (Home and End too with nothing typed; they move
    // the caret otherwise).
    bool OnKey(WPARAM key) override {
        if (key == VK_ESCAPE) {
            if (m_query.empty()) {
                return false;
            }
            m_query.clear();
            m_queryEdit.Reset();
            Filter(false);
            return true;
        }
        const bool ends = (key == VK_HOME || key == VK_END) &&
                          (m_query.empty() || GetKeyState(VK_CONTROL) < 0);
        if (key == VK_UP || key == VK_DOWN || key == VK_PRIOR ||
            key == VK_NEXT || ends) {
            if (m_rows.empty()) {
                return true;
            }
            const int page = LauncherPageRows(
                m_listViewport.bottom - m_listViewport.top,
                m_rows.front().rect.bottom - m_rows.front().rect.top);
            Select(key == VK_UP      ? m_selected - 1
                   : key == VK_DOWN  ? m_selected + 1
                   : key == VK_PRIOR ? m_selected - page
                   : key == VK_NEXT  ? m_selected + page
                   : key == VK_HOME  ? 0
                                     : (int)m_shown.size() - 1);
            return true;
        }
        const std::wstring before = m_query;
        const bool taken = EditTextKey(m_query, m_queryEdit, key);
        if (taken && m_query != before) {
            Filter(false);
        }
        return taken;
    }
    bool OnChar(WCHAR c) override {
        if (c == L'\r' || c == 0x0A) {
            Open(m_selected);
            return true;
        }
        if (c == L'\t' || c == 0x1B) {
            return false;
        }
        const std::wstring before = m_query;
        const bool taken = EditTextChar(m_query, m_queryEdit, c, 80, m_hwnd);
        if (taken && m_query != before) {
            Filter(false);
        }
        return taken;
    }
    bool AnimateContents(double dt) override {
        const bool scrolling = m_scroll.Animate(dt);
        return AnimateTyping(true, scrolling);
    }
    // The list read (the first time, it comes in), and an icon made.
    bool OnAppMessage(UINT msg, WPARAM, LPARAM lParam) override {
        if (msg == WM_APP_FILE_THUMBNAIL) {
            m_icons.Take(lParam);
            return true;
        }
        if (msg != WM_APP_LAUNCHER_LIST) {
            return false;
        }
        std::unique_ptr<LauncherListJob> job((LauncherListJob*)lParam);
        EndReading();
        m_readAt = NowSeconds();
        const bool first = m_apps.empty();
        m_apps = std::move(job->apps);
        Filter(!first);
        if (first) {
            PulseContents();
        }
        return true;
    }
    void OnDestroy() override { Forget(); }

   public:
    // The option turned off: closed, and what it read let go (read again
    // when it's on and opened again).
    void Release() {
        Close();
        Forget();
    }

   private:
    enum class Part { None, Row, Star, Folder };
    struct Hit {
        Part part = Part::None;
        int entry = -1;
        bool operator==(const Hit&) const = default;
    };
    struct Row {
        // Its place in m_shown.
        int entry;
        D2D1_RECT_F rect;
        D2D1_RECT_F star;
        D2D1_RECT_F folder;
    };

    bool Typed() const {
        return m_query.find_first_not_of(L' ') != std::wstring::npos;
    }
    bool IsFavorite(const std::wstring& id) const {
        return std::find(m_favorites.begin(), m_favorites.end(), id) !=
               m_favorites.end();
    }

    // The Apps folder read, if never yet or a while ago (the list shown
    // meanwhile is the one read before).
    void ReadList() {
        const bool fresh =
            m_readAt > 0 && NowSeconds() - m_readAt < kLauncherRereadSeconds;
        if (m_thread || fresh) {
            return;
        }
        auto* job = new LauncherListJob{m_hwnd, {}, m_readStop};
        m_thread =
            CreateThread(nullptr, 0, LauncherListThreadProc, job, 0, nullptr);
        if (!m_thread) {
            delete job;
        }
    }
    void EndReading() {
        JoinThread(m_thread);
    }
    // The list's thread told to give up and ended, what it posted freed
    // (the window may be about to go), the icons' thread stopped, and the
    // apps and their icons let go.
    void Forget() {
        *m_readStop = true;
        m_readStop = std::make_shared<std::atomic<bool>>(false);
        EndReading();
        MSG msg;
        while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_LAUNCHER_LIST,
                                     WM_APP_LAUNCHER_LIST, PM_REMOVE)) {
            delete (LauncherListJob*)msg.lParam;
        }
        m_icons.Stop();
        m_apps.clear();
        m_shown.clear();
        m_rows.clear();
        m_headers.clear();
        m_favoritesShown = 0;
        m_readAt = 0;
    }

    // The rows for what's typed (`keepPlace`: a star clicked, the list stays
    // where it is; otherwise back to its top, the first one chosen).
    void Filter(bool keepPlace) {
        m_shown =
            LauncherResults(m_apps, m_favorites, m_query, &m_favoritesShown);
        if (!keepPlace) {
            m_selected = 0;
            m_hover = {};
            m_scroll.Reset();
        }
        m_selected =
            std::clamp(m_selected, 0, std::max(0, (int)m_shown.size() - 1));
        Layout();
    }

    void ToggleFavorite(const std::wstring& id) {
        const auto it = std::find(m_favorites.begin(), m_favorites.end(), id);
        if (it != m_favorites.end()) {
            m_favorites.erase(it);
        } else if (m_favorites.size() < kMaxLauncherFavorites) {
            m_favorites.push_back(id);
        }
        SetStoredString(UserValueName(kLauncherFavoritesName).c_str(),
                        LauncherFavoritesText(m_favorites).c_str());
        Filter(true);
    }

    void Open(int entry) {
        if (entry < 0 || entry >= (int)m_shown.size()) {
            return;
        }
        if (StartLauncherApp(m_apps[m_shown[entry]])) {
            Close();
        } else {
            IslandLog(L"An app of the launcher couldn't start");
        }
    }

    // Another row chosen (within the list) and brought into view (the
    // first one with its section's name over it).
    void Select(int entry) {
        m_selected = std::clamp(entry, 0, (int)m_shown.size() - 1);
        for (const auto& row : m_rows) {
            if (row.entry == m_selected) {
                m_scroll.ShowRange(m_selected == 0 ? 0 : row.rect.top,
                                   row.rect.bottom);
            }
        }
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kLauncherWidth * s);
        const float padding = std::round(12 * s);
        m_searchBox = {padding, padding, width - padding,
                       padding + std::round(36 * s)};
        const float y = m_searchBox.bottom + std::round(8 * s);
        m_rows.clear();
        m_headers.clear();
        const float rowHeight = std::round(40 * s);
        const float header = std::round(30 * s);
        const float button = std::round(28 * s);
        const bool typed = Typed();
        float listY = 0;
        for (size_t i = 0; i < m_shown.size(); i++) {
            // (With nothing typed: the favorites' name over theirs, if
            // any, then "All apps".)
            for (const bool favorites : {true, false}) {
                if (!typed && i == (favorites ? 0 : m_favoritesShown) &&
                    (!favorites || m_favoritesShown > 0)) {
                    m_headers.push_back({{padding, listY, width - padding,
                                          listY + header},
                                         favorites});
                    listY += header;
                }
            }
            const D2D1_RECT_F rect{padding, listY, width - padding,
                                   listY + rowHeight};
            const float middle = listY + rowHeight / 2;
            const float right = rect.right - std::round(6 * s);
            const D2D1_RECT_F star{right - button, middle - button / 2, right,
                                   middle + button / 2};
            const float gap = std::round(2 * s);
            const D2D1_RECT_F folder{star.left - gap - button, star.top,
                                     star.left - gap, star.bottom};
            m_rows.push_back({(int)i, rect, star, folder});
            listY += rowHeight;
        }
        // (As tall whatever is typed, so the panel doesn't jump while
        // typing; up to the room the screen has.)
        const float room =
            std::max(std::round(160 * s),
                     std::min(std::round(440 * s),
                              ListMaxHeight() - y - padding));
        m_listViewport = {0, y, width, y + room};
        m_scroll.SetSizes(room, listY);
        m_size = {(LONG)width,
                  (LONG)std::ceil(m_listViewport.bottom + padding)};
    }

    Hit HitTest(POINT pt) const {
        POINT inList;
        if (!ListPoint(pt, &inList)) {
            return {};
        }
        for (const auto& row : m_rows) {
            if (!PointInRect(inList, row.rect)) {
                continue;
            }
            if (PointInRect(inList, row.star)) {
                return {Part::Star, row.entry};
            }
            if (!m_apps[m_shown[row.entry]].file.empty() &&
                PointInRect(inList, row.folder)) {
                return {Part::Folder, row.entry};
            }
            return {Part::Row, row.entry};
        }
        return {};
    }

    // The apps (sorted by name), the favorites' IDs, and the rows shown (as
    // places in m_apps; with nothing typed, the favorites' first).
    std::vector<LauncherApp> m_apps;
    std::vector<std::wstring> m_favorites;
    std::vector<size_t> m_shown;
    size_t m_favoritesShown = 0;
    std::wstring m_query;
    TextEdit m_queryEdit;
    // The row chosen (Enter opens it), and the one under the mouse.
    int m_selected = 0;
    Hit m_hover;
    // The list being read (its thread, which gives up when told), and when
    // it was read last.
    HANDLE m_thread = nullptr;
    std::shared_ptr<std::atomic<bool>> m_readStop =
        std::make_shared<std::atomic<bool>>(false);
    double m_readAt = 0;
    // The apps' icons, by ID (for this scale).
    ThumbnailCache m_icons{true};
    float m_iconScale = 0;
    D2D1_RECT_F m_searchBox{};
    std::vector<Row> m_rows;
    // The sections' names over their rows (true: the favorites').
    std::vector<std::pair<D2D1_RECT_F, bool>> m_headers;
};

void LauncherPanel::Draw(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush) {
    if (!Ready()) {
        return;
    }
    const float s = m_scale;
    DrawTextBox(target, brush, m_searchBox, m_query, m_queryEdit,
                Tr(L"Search apps", L"Buscar apps"), true);
    BeginScrollArea(target, m_listViewport, m_scroll);
    // Only the rows in view (their icons asked for as they show).
    const float top = m_scroll.Offset();
    const float bottom = top + (m_listViewport.bottom - m_listViewport.top);
    for (const auto& [rect, favorites] : m_headers) {
        if (rect.bottom < top || rect.top > bottom) {
            continue;
        }
        PCWSTR text = favorites ? Tr(L"Favorites", L"Favoritos")
                                : Tr(L"All apps", L"Todos os apps");
        brush->SetColor(Fg(0.5f));
        target->DrawText(text, (UINT32)wcslen(text), m_smallFormat.get(),
                         {rect.left + std::round(6 * s),
                          rect.top + std::round(10 * s), rect.right,
                          rect.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    if (m_shown.empty()) {
        PCWSTR text = m_thread && m_apps.empty()
                          ? Tr(L"Loading...", L"Carregando...")
                          : Tr(L"No apps found", L"Nenhum app encontrado");
        brush->SetColor(Fg(0.45f));
        DrawAlignedText(target, brush, m_smallFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_CENTER, text,
                        {0, std::round(24 * s),
                         m_listViewport.right - m_listViewport.left,
                         std::round(60 * s)},
                        D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    const float iconSize = std::round(24 * s);
    for (const auto& row : m_rows) {
        if (row.rect.bottom < top || row.rect.top > bottom) {
            continue;
        }
        const LauncherApp& app = m_apps[m_shown[row.entry]];
        const bool hover = m_hover.entry == row.entry;
        const float lit = Hover(row.rect, row.entry == m_selected);
        if (lit > 0.01f) {
            const float radius = std::round(10 * s);
            brush->SetColor(Fg(0.09f * lit));
            GlassFill(target, {row.rect, radius, radius}, brush);
        }
        // Its icon (the launcher's glyph until it comes, or without one).
        const float middle = (row.rect.top + row.rect.bottom) / 2;
        const float left = row.rect.left + std::round(8 * s);
        const D2D1_RECT_F icon{left, middle - iconSize / 2, left + iconSize,
                               middle + iconSize / 2};
        if (ID2D1Bitmap* bitmap =
                app.remote ? nullptr
                           : m_icons.Get(target, Wic(), m_hwnd, app.id,
                                         (int)iconSize)) {
            DrawBitmapSmooth(target, bitmap, icon);
        } else {
            brush->SetColor(Fg(0.35f));
            DrawGlyph(target, &kGlyphLauncher, 1, m_bigIconFormat.get(), icon,
                      brush);
        }
        const bool favorite = IsFavorite(app.id);
        const bool folder = hover && !app.file.empty();
        const float textRight =
            (folder              ? row.folder.left
             : hover || favorite ? row.star.left
                                 : row.rect.right - std::round(4 * s)) -
            std::round(4 * s);
        brush->SetColor(Fg(0.95f));
        target->DrawText(app.name.c_str(), (UINT32)app.name.size(),
                         m_textFormat.get(),
                         {icon.right + std::round(10 * s),
                          middle - std::round(9 * s), textRight,
                          middle + std::round(10 * s)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        // Its star (lit in the accent color while it's a favorite), and a
        // shortcut's folder button.
        if (hover || favorite) {
            const WCHAR star = favorite ? (WCHAR)0xE735 : (WCHAR)0xE734;
            brush->SetColor(favorite ? Accent(0.95f)
                            : hover && m_hover.part == Part::Star
                                ? Fg(0.95f)
                                : Fg(0.5f));
            DrawGlyph(target, &star, 1, m_iconFormat.get(), row.star, brush);
        }
        if (folder) {
            DrawIconButton(target, brush, row.folder, kGlyphFolderOpen,
                           m_hover.part == Part::Folder);
        }
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_listViewport, m_scroll);
}

