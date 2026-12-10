#pragma once
// The files and folders a drag carries (Explorer's CF_HDROP), or none.
std::vector<std::wstring> DraggedPaths(IDataObject* data) {
    std::vector<std::wstring> paths;
    FORMATETC format{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    STGMEDIUM medium{};
    if (!data || FAILED(data->GetData(&format, &medium))) {
        return paths;
    }
    if (HDROP drop = (HDROP)GlobalLock(medium.hGlobal)) {
        const UINT count = DragQueryFile(drop, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < count; i++) {
            const UINT length = DragQueryFile(drop, i, nullptr, 0);
            std::wstring path(length, L'\0');
            if (length &&
                DragQueryFile(drop, i, path.data(), length + 1) == length) {
                paths.push_back(std::move(path));
            }
        }
        GlobalUnlock(medium.hGlobal);
    }
    ReleaseStgMedium(&medium);
    return paths;
}

// Whether a drag carries files (asked as it comes, before it's let go).
bool DragHasFiles(IDataObject* data) {
    FORMATETC format{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
    return data && data->QueryGetData(&format) == S_OK;
}

// A browser's link (or address) dragged: its format.
CLIPFORMAT LinkDragFormat() {
    static const CLIPFORMAT format =
        (CLIPFORMAT)RegisterClipboardFormat(CFSTR_INETURLW);
    return format;
}

// Whether a drag carries a link (asked as it comes, before it's let go).
bool DragHasLink(IDataObject* data) {
    FORMATETC format{LinkDragFormat(), nullptr, DVASPECT_CONTENT, -1,
                     TYMED_HGLOBAL};
    return data && format.cfFormat && data->QueryGetData(&format) == S_OK;
}

// The web link a drag carries (only http and https), or none.
std::wstring DraggedLink(IDataObject* data) {
    FORMATETC format{LinkDragFormat(), nullptr, DVASPECT_CONTENT, -1,
                     TYMED_HGLOBAL};
    STGMEDIUM medium{};
    if (!data || !format.cfFormat || FAILED(data->GetData(&format, &medium))) {
        return {};
    }
    std::wstring link;
    if (const auto* text = (const WCHAR*)GlobalLock(medium.hGlobal)) {
        link.assign(text, wcsnlen(text, GlobalSize(medium.hGlobal) /
                                            sizeof(WCHAR)));
        GlobalUnlock(medium.hGlobal);
    }
    ReleaseStgMedium(&medium);
    // (Its first line: some put the page's title after it.)
    link = link.substr(0, link.find_first_of(L"\r\n"));
    if (link.size() > kMaxCommandText ||
        (_wcsnicmp(link.c_str(), L"https://", 8) != 0 &&
         _wcsnicmp(link.c_str(), L"http://", 7) != 0)) {
        return {};
    }
    return link;
}

// A dropped command's name: a link's site (without "www."); a file's or a
// shortcut's name without its extension; a folder's name (a drive's path).
std::wstring DroppedCommandName(const std::wstring& target) {
    if (const size_t scheme = target.find(L"://");
        scheme != std::wstring::npos) {
        const size_t start = scheme + 3;
        const size_t end = target.find_first_of(L"/?#:", start);
        std::wstring site = target.substr(
            start, end == std::wstring::npos ? end : end - start);
        if (_wcsnicmp(site.c_str(), L"www.", 4) == 0) {
            site.erase(0, 4);
        }
        return site.empty() ? target : site;
    }
    std::wstring path = target;
    while (path.size() > 3 && (path.back() == L'\\' || path.back() == L'/')) {
        path.pop_back();
    }
    std::wstring name = PathFindFileName(path.c_str());
    if (name.empty() || name.size() == path.size()) {
        return target;
    }
    // (Only a file has an extension to leave out; a network path isn't
    // looked at, which can hang.)
    const DWORD attributes = IsLocalDrivePath(path)
                                 ? GetFileAttributes(path.c_str())
                                 : INVALID_FILE_ATTRIBUTES;
    if (attributes != INVALID_FILE_ATTRIBUTES &&
        !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        const size_t dot = name.rfind(L'.');
        if (dot != std::wstring::npos && dot > 0) {
            name.erase(dot);
        }
    }
    return name;
}

////////////////////////////////////////////////////////////////////////////////
// Sharing the shelf's files with Windows' own share window (Nearby sharing,
// Phone Link, Quick Share and the other share targets show in it, #7133).
// The files are made into StorageFiles on a thread of their own (a drive may
// be slow to answer), then the window shows on the island's thread. It has to
// belong to a real top-level window of this process: a nearly invisible one
// of ours, put under the button that was clicked.

// The files among these that can be shared: on this computer (never a
// share: the island doesn't connect to another computer) and not folders.
std::vector<std::wstring> ShareableFiles(
    const std::vector<std::wstring>& paths) {
    std::vector<std::wstring> files;
    for (const auto& path : paths) {
        if (IsLocalDrivePath(path) && !PathIsDirectory(path.c_str())) {
            files.push_back(path);
        }
    }
    return files;
}

// IDataTransferManagerInterop, not in the compiler's headers: the share
// window's manager for a window, and showing the window.
struct IDataTransferManagerInteropLocal : ::IUnknown {
    virtual HRESULT __stdcall GetForWindow(HWND window,
                                           REFIID iid,
                                           void** manager) = 0;
    virtual HRESULT __stdcall ShowShareUIForWindow(HWND window) = 0;
};
template <>
inline constexpr winrt::guid
    winrt::impl::guid_v<IDataTransferManagerInteropLocal>{
        0x3A3DCD6C,
        0x3EAB,
        0x43DC,
        {0xBC, 0xDE, 0x45, 0x67, 0x1C, 0xE8, 0x00, 0xC8}};

// The files made into StorageFiles (by ShareThreadProc), posted back to the
// panel that asked, with where the share window shows.
constexpr UINT WM_APP_SHELF_SHARE = WM_APP + 161;
struct ShareJob {
    HWND panel = nullptr;
    std::vector<std::wstring> paths;
    POINT anchor{};
    std::vector<winrt::Windows::Storage::IStorageItem> items;
};

DWORD WINAPI ShareThreadProc(LPVOID parameter) {
    auto* job = (ShareJob*)parameter;
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    for (const auto& path : job->paths) {
        try {
            job->items.push_back(
                winrt::Windows::Storage::StorageFile::GetFileFromPathAsync(
                    path)
                    .get());
        } catch (winrt::hresult_error const& e) {
            // (Gone, or not to be read: left out.)
            IslandLog(L"Share: a file couldn't be opened: %08X",
                      (unsigned)e.code());
        }
    }
    if (!PostMessage(job->panel, WM_APP_SHELF_SHARE, 0, (LPARAM)job)) {
        delete job;
    }
    winrt::uninit_apartment();
    return 0;
}

// The helper window, and the share window's manager with the handler that
// gives it the files (the island's thread).
struct ShareWindow {
    HWND window = nullptr;
    winrt::Windows::ApplicationModel::DataTransfer::DataTransferManager
        manager{nullptr};
    winrt::event_token token{};
};
[[clang::no_destroy]] ShareWindow g_share;

// Shows Windows' share window with these files, its helper window at
// `anchor` (on the screen). False if it couldn't be shown.
bool ShowShareWindow(std::vector<winrt::Windows::Storage::IStorageItem> items,
                     POINT anchor) {
    using namespace winrt::Windows::ApplicationModel::DataTransfer;
    using winrt::Windows::Storage::IStorageItem;
    if (items.empty()) {
        return false;
    }
    if (!g_share.window) {
        g_share.window = CreateWindowEx(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW |
                WS_EX_TOPMOST,
            L"STATIC", nullptr, WS_POPUP, 0, 0, 1, 1, nullptr, nullptr,
            nullptr, nullptr);
        if (!g_share.window) {
            return false;
        }
        // (Nearly see-through: it only has to exist, shown.)
        SetLayeredWindowAttributes(g_share.window, 0, 1, LWA_ALPHA);
    }
    // (Never activated: the focus stays where it was, also once the share
    // window closes.)
    SetWindowPos(g_share.window, HWND_TOPMOST, anchor.x, anchor.y, 1, 1,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    try {
        auto interop = winrt::get_activation_factory<
            DataTransferManager, IDataTransferManagerInteropLocal>();
        DataTransferManager manager{nullptr};
        winrt::check_hresult(interop->GetForWindow(
            g_share.window, winrt::guid_of<DataTransferManager>(),
            winrt::put_abi(manager)));
        // (One handler at a time: the last share window had its own.)
        if (g_share.manager) {
            g_share.manager.DataRequested(g_share.token);
        }
        // Its title: the file's name, with how many more there are.
        std::wstring name = items.front().Name().c_str();
        if (items.size() > 1) {
            name += L" (+" + std::to_wstring(items.size() - 1) + L")";
        }
        const winrt::hstring title{name};
        auto kept =
            std::make_shared<std::vector<IStorageItem>>(std::move(items));
        g_share.token = manager.DataRequested(
            [kept, title](DataTransferManager const&,
                          DataRequestedEventArgs const& args) {
                const DataPackage data = args.Request().Data();
                data.Properties().Title(title);
                data.SetStorageItems(
                    winrt::single_threaded_vector<IStorageItem>(
                        std::vector<IStorageItem>(*kept)));
            });
        g_share.manager = manager;
        winrt::check_hresult(interop->ShowShareUIForWindow(g_share.window));
        return true;
    } catch (winrt::hresult_error const& e) {
        IslandLog(L"Share window: %08X", (unsigned)e.code());
        return false;
    }
}

// The helper window and the handler gone (the island's thread ends).
void ReleaseShareWindow() {
    if (g_share.manager) {
        g_share.manager.DataRequested(g_share.token);
        g_share.manager = nullptr;
    }
    if (g_share.window) {
        DestroyWindow(g_share.window);
        g_share.window = nullptr;
    }
}

// A file moved out of the shelf or the folders panel by dragging: Faísca
// hears it ("File moved"; Windows' copy dialog can't tell a move).
void PetHearsFileMove();

