#pragma once
DWORD WINAPI DesktopsThreadProc(LPVOID parameter) {
    std::unique_ptr<DesktopsJob> job((DesktopsJob*)parameter);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    WatchVirtualDesktops(job.get());
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    CloseHandle(job->stop);
    return 0;
}

// Presses Ctrl+Win+Left or Right (Windows' shortcut for the next desktop)
// `times` times.
void StepVirtualDesktop(int times) {
    std::vector<INPUT> inputs;
    const WORD arrow = times > 0 ? VK_RIGHT : VK_LEFT;
    for (int i = std::abs(times); i > 0; i--) {
        for (WORD key : {(WORD)VK_CONTROL, (WORD)VK_LWIN, arrow}) {
            INPUT input{INPUT_KEYBOARD};
            input.ki.wVk = key;
            input.ki.dwFlags = key == arrow ? KEYEVENTF_EXTENDEDKEY : 0;
            inputs.push_back(input);
        }
        for (WORD key : {arrow, (WORD)VK_LWIN, (WORD)VK_CONTROL}) {
            INPUT input{INPUT_KEYBOARD};
            input.ki.wVk = key;
            input.ki.dwFlags =
                KEYEVENTF_KEYUP | (key == arrow ? KEYEVENTF_EXTENDEDKEY : 0);
            inputs.push_back(input);
        }
    }
    if (!inputs.empty()) {
        SendInput((UINT)inputs.size(), inputs.data(), sizeof(INPUT));
    }
}

// After closing another desktop than the current one (see DesktopsPanel):
// the desktop to go back to, once Windows has closed it (this many left),
// until when it's waited for, on the island's thread; -1 none.
int g_desktopReturnTo = -1;
size_t g_desktopReturnCount = 0;
double g_desktopReturnUntil = 0;
// The desktop to close (Windows closes the current one): closed once
// Windows says it's there (going there takes a step per desktop, and a
// close pressed meanwhile closed the wrong one), until the same time; -1
// none.
int g_desktopCloseAt = -1;

// Goes to a desktop from the current one.
void SwitchVirtualDesktop(int index) {
    AcquireSRWLockShared(&g_desktopsLock);
    const int current = g_desktops.current;
    const int count = (int)g_desktops.names.size();
    ReleaseSRWLockShared(&g_desktopsLock);
    if (current >= 0 && index >= 0 && index < count && index != current) {
        StepVirtualDesktop(index - current);
    }
}

// Renaming a desktop (and checking the list read, see ReadVirtualDesktops)
// calls what Windows doesn't document: the service its own Task view uses to
// name them (IVirtualDesktopManagerInternal, from the
// shell's service provider; the island's 32-bit process reaches it through
// Windows' own proxy for it). Its IID is Windows 11 24H2's (build 26100) and
// the later ones'. After IUnknown's three methods, FindDesktop (a desktop's
// ID in, the desktop out) is the 12th and SetDesktopName (the desktop and its
// name, an HSTRING) the 14th; the arguments of both were checked against
// Windows' own proxy for it on build 26300. Older builds have another IID:
// the pencil stays away there (and anywhere the service answers no or the
// name can't be set, see g_desktopRenameState).
// Everything is on a thread of its own; the registry change it makes is what
// the desktops' watch tells the island (no polling).
constexpr GUID kVdImmersiveShell = {
    0xC2F03A33,
    0x21F5,
    0x47FA,
    {0xB4, 0xBB, 0x15, 0x63, 0x62, 0xA2, 0xF2, 0x39}};
constexpr GUID kVdManagerService = {
    0xC5E0CDCA,
    0x7B6E,
    0x41B2,
    {0x9F, 0xC4, 0xD9, 0x39, 0x75, 0xCC, 0x46, 0x7B}};
constexpr GUID kVdManagerIid = {
    0x53F5CA0B,
    0x158F,
    0x4124,
    {0x90, 0x0C, 0x05, 0x71, 0x58, 0x06, 0x0B, 0x27}};
constexpr int kVdFindDesktopSlot = 14;
constexpr int kVdSetDesktopNameSlot = 16;
constexpr DWORD kDesktopRenameFirstBuild = 26100;
constexpr size_t kMaxDesktopName = 64;

// Whether this build has the IID above.
constexpr bool DesktopRenameBuild(DWORD build) {
    return build >= kDesktopRenameFirstBuild;
}

// 0 not asked yet, 1 the service is there, 2 it isn't (or a call failed),
// 3 being asked.
std::atomic<int> g_desktopRenameState{0};

// Whether the pencil shows: this build, and the service said yes.
bool DesktopRenameShown(DWORD build, int state) {
    return DesktopRenameBuild(build) && state == 1;
}

// The Windows build (0 if unknown), read once.
DWORD WindowsBuildNumber() {
    static const DWORD build = [] {
        OSVERSIONINFOW version{};
        version.dwOSVersionInfoSize = sizeof(version);
        using RtlGetVersion_t = LONG(WINAPI*)(OSVERSIONINFOW*);
        auto getVersion = (RtlGetVersion_t)GetProcAddress(
            GetModuleHandle(L"ntdll.dll"), "RtlGetVersion");
        return getVersion && getVersion(&version) == 0 ? version.dwBuildNumber
                                                       : 0;
    }();
    return build;
}

// A name as typed, for a desktop: no spaces around it, up to
// kMaxDesktopName characters.
std::wstring CleanDesktopName(std::wstring name) {
    const size_t first = name.find_first_not_of(L" \t");
    if (first == std::wstring::npos) {
        return {};
    }
    name.erase(0, first);
    if (name.size() > kMaxDesktopName) {
        name.resize(kMaxDesktopName);
    }
    name.erase(name.find_last_not_of(L" \t") + 1);
    return name;
}

// The ID of the desktop at `index` in the list shown (see g_desktops; the
// registry's may keep closed ones, see ReadVirtualDesktops).
bool VirtualDesktopIdAt(int index, GUID* id) {
    AcquireSRWLockShared(&g_desktopsLock);
    const std::wstring text = index >= 0 && index < (int)g_desktops.ids.size()
                                  ? g_desktops.ids[index]
                                  : std::wstring();
    ReleaseSRWLockShared(&g_desktopsLock);
    return !text.empty() && SUCCEEDED(CLSIDFromString(text.c_str(), id));
}

// Where the desktop with that ID is now in the list shown (-1: gone).
int VirtualDesktopIndexOf(const GUID& id) {
    WCHAR text[64];
    StringFromGUID2(id, text, ARRAYSIZE(text));
    AcquireSRWLockShared(&g_desktopsLock);
    const std::vector<std::wstring>& ids = g_desktops.ids;
    const auto found = std::find(ids.begin(), ids.end(), text);
    const int index = found == ids.end() ? -1 : (int)(found - ids.begin());
    ReleaseSRWLockShared(&g_desktopsLock);
    return index;
}

// A desktop to rename, or only the question whether the service is there
// (`probe`); `notify` is told when it's answered (the panel draws again).
struct DesktopRenameRequest {
    GUID id;
    std::wstring name;
    bool probe;
    HWND notify;
};

// The service, or null where it isn't there (an older build, or no answer).
// On a thread in COM.
winrt::com_ptr<IUnknown> DesktopService() {
    winrt::com_ptr<IServiceProvider> shell;
    winrt::com_ptr<IUnknown> manager;
    if (DesktopRenameBuild(WindowsBuildNumber()) &&
        SUCCEEDED(CoCreateInstance(kVdImmersiveShell, nullptr,
                                   CLSCTX_LOCAL_SERVER,
                                   __uuidof(IServiceProvider),
                                   shell.put_void()))) {
        shell->QueryService(kVdManagerService, kVdManagerIid,
                            manager.put_void());
    }
    return manager;
}

// The service's FindDesktop (a slot of its table): the desktop with an ID
// (`desktop` stays empty if there's none).
HRESULT VdFindDesktop(IUnknown* service,
                      const GUID& id,
                      winrt::com_ptr<IUnknown>* desktop) {
    using FindDesktop_t = HRESULT(STDMETHODCALLTYPE*)(void*, REFGUID, void**);
    void** table = *(void***)service;
    return ((FindDesktop_t)table[kVdFindDesktopSlot])(service, id,
                                                      desktop->put_void());
}

// Whether the service knows a desktop's ID (FindDesktop): 1 yes, 0 no, -1
// the call failed (the service gone with Explorer).
int DesktopServiceFind(IUnknown* service, const GUID& id) {
    winrt::com_ptr<IUnknown> desktop;
    const HRESULT result = VdFindDesktop(service, id, &desktop);
    if (SUCCEEDED(result) && desktop) {
        return 1;
    }
    return HRESULT_FACILITY(result) == FACILITY_RPC ||
                   result == HRESULT_FROM_WIN32(RPC_S_SERVER_UNAVAILABLE) ||
                   result == HRESULT_FROM_WIN32(RPC_S_CALL_FAILED)
               ? -1
               : 0;
}

// Asks the service (and renames the desktop, unless it's only the question):
// the state to keep (see g_desktopRenameState). Its COM objects are let go
// before the thread leaves COM.
int AskDesktopService(const DesktopRenameRequest& request) {
    winrt::com_ptr<IUnknown> manager = DesktopService();
    if (!manager) {
        IslandLog(L"The virtual desktops' service isn't available");
        return 2;
    }
    if (request.probe) {
        return 1;
    }
    void** table = *(void***)manager.get();
    using SetDesktopName_t = HRESULT(STDMETHODCALLTYPE*)(void*, void*, void*);
    winrt::com_ptr<IUnknown> desktop;
    HRESULT result = VdFindDesktop(manager.get(), request.id, &desktop);
    // (A desktop closed meanwhile isn't found: no reason to stop renaming.)
    if (FAILED(result) || !desktop) {
        IslandLog(L"Finding the desktop to rename failed: %08X",
                  (unsigned)result);
        return 1;
    }
    const winrt::hstring name{request.name};
    result = ((SetDesktopName_t)table[kVdSetDesktopNameSlot])(
        manager.get(), desktop.get(), winrt::get_abi(name));
    if (FAILED(result)) {
        IslandLog(L"Renaming a desktop failed: %08X", (unsigned)result);
        return 2;
    }
    return 1;
}

DWORD WINAPI DesktopRenameThreadProc(LPVOID parameter) {
    std::unique_ptr<DesktopRenameRequest> request(
        (DesktopRenameRequest*)parameter);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    g_desktopRenameState = AskDesktopService(*request);
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    if (request->notify) {
        PostMessage(request->notify, WM_APP_DESKTOPS, 0, 0);
    }
    return 0;
}

