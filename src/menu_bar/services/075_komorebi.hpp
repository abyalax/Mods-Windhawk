#pragma once
// A workspace of a monitor: its name ("" without one) and whether it has
// windows.
struct KomorebiWorkspace {
    std::wstring name;
    bool windows = false;
    bool operator==(const KomorebiWorkspace&) const = default;
};

// A monitor komorebi manages, as the pill and the menu show it.
struct KomorebiMonitor {
    // Its place in komorebi's list (its commands take it), its screen as
    // komorebi tells it ("size": left and top, then the width and height),
    // and its device's name ("DISPLAY1").
    int index = 0;
    LONG left = 0;
    LONG top = 0;
    LONG right = 0;
    LONG bottom = 0;
    std::wstring device;
    // Its workspaces (up to 9), the one shown on it, and that workspace's
    // layout (komorebi's name: "BSP", "Grid"..., or "Custom"), tiling and
    // monocle.
    std::vector<KomorebiWorkspace> workspaces;
    int workspace = 0;
    std::wstring layout;
    bool tiling = true;
    bool monocle = false;
    bool operator==(const KomorebiMonitor&) const = default;
};

struct KomorebiState {
    // Subscribed (otherwise nothing of komorebi's shows).
    bool connected = false;
    bool paused = false;
    int focusedMonitor = 0;
    std::vector<KomorebiMonitor> monitors;
    // Its tool, for the menu's commands.
    std::wstring komorebic;
    bool operator==(const KomorebiState&) const = default;
};
SRWLOCK g_komorebiLock = SRWLOCK_INIT;
KomorebiState g_komorebiState;
// The islands' copy (their thread's), taken at each WM_APP_KOMOREBI.
KomorebiState g_komorebiShown;
// Wakes the thread at once (komorebi started from the island).
HANDLE g_komorebiKick = nullptr;

void KickKomorebiWatch() {
    if (g_komorebiKick) {
        SetEvent(g_komorebiKick);
    }
}

// The most of komorebi's state read (its windows' titles are in it too).
constexpr size_t kKomorebiMaxText = 16 * 1024 * 1024;
constexpr DWORD kKomorebiPipeBuffer = 64 * 1024;
// Subscribing again to the same komorebi after failing (it may not take
// commands yet as it starts): this many times, a second apart.
constexpr int kKomorebiTries = 3;

// A whole number from komorebi's state, within a sane range (it's another
// program's data).
int KomorebiInt(const Json& value, int otherwise = 0) {
    return value.type == Json::Type::Number && value.number > -1e6 &&
                   value.number < 1e6
               ? (int)value.number
               : otherwise;
}

// How many a ring of komorebi's state holds (a list, or {"elements": [...]}).
size_t KomorebiCount(const Json& ring) {
    return ring.type == Json::Type::Array ? ring.Size()
                                          : ring[L"elements"].Size();
}

// komorebi's state (its JSON) as the island keeps it; false if it isn't one.
bool ReadKomorebiState(const Json& state, KomorebiState* read) {
    const Json& monitors = state[L"monitors"];
    if (monitors.type != Json::Type::Object) {
        return false;
    }
    read->paused = state[L"is_paused"].type == Json::Type::Bool &&
                   state[L"is_paused"].boolean;
    read->focusedMonitor = KomorebiInt(monitors[L"focused"]);
    const Json& elements = monitors[L"elements"];
    for (size_t i = 0; i < elements.Size() && i < 16; i++) {
        const Json& monitor = elements[i];
        KomorebiMonitor entry;
        entry.index = (int)i;
        const Json& size = monitor[L"size"];
        entry.left = KomorebiInt(size[L"left"]);
        entry.top = KomorebiInt(size[L"top"]);
        entry.right = KomorebiInt(size[L"right"]);
        entry.bottom = KomorebiInt(size[L"bottom"]);
        if (monitor[L"name"].type == Json::Type::String) {
            entry.device = monitor[L"name"].string.substr(0, 64);
        }
        const Json& workspaces = monitor[L"workspaces"];
        for (size_t j = 0; j < workspaces[L"elements"].Size() && j < 9; j++) {
            const Json& one = workspaces[L"elements"][j];
            KomorebiWorkspace workspace;
            if (one[L"name"].type == Json::Type::String) {
                workspace.name = one[L"name"].string.substr(0, 32);
            }
            workspace.windows =
                KomorebiCount(one[L"containers"]) > 0 ||
                KomorebiCount(one[L"floating_windows"]) > 0 ||
                one[L"monocle_container"].type == Json::Type::Object ||
                one[L"maximized_window"].type == Json::Type::Object;
            entry.workspaces.push_back(std::move(workspace));
        }
        entry.workspace = std::max(0, KomorebiInt(workspaces[L"focused"]));
        const Json& workspace = workspaces[L"elements"][entry.workspace];
        // {"Default": "BSP"}, or {"Custom": ...}.
        const Json& layout = workspace[L"layout"];
        if (layout.type == Json::Type::Object) {
            const Json& known = layout[L"Default"];
            entry.layout = known.type == Json::Type::String
                               ? known.string.substr(0, 64)
                               : L"Custom";
        } else if (layout.type == Json::Type::String) {
            entry.layout = layout.string.substr(0, 64);
        }
        entry.tiling = workspace[L"tile"].type != Json::Type::Bool ||
                       workspace[L"tile"].boolean;
        entry.monocle =
            workspace[L"monocle_container"].type == Json::Type::Object;
        read->monitors.push_back(std::move(entry));
    }
    return true;
}

// A JSON text (UTF-8) from komorebi: its state, under "state" in what it
// writes into the pipe; false if it isn't one.
bool ReadKomorebiText(const char* text,
                      size_t size,
                      bool notification,
                      KomorebiState* state) {
    if (!size || size > kKomorebiMaxText) {
        return false;
    }
    const std::wstring wide = DecodeUtf8(text, size);
    if (wide.empty()) {
        return false;
    }
    Json json;
    return JsonReader(wide).Read(&json) &&
           ReadKomorebiState(notification ? json[L"state"] : json, state);
}

// komorebi's layouts, in the menu's order: its name in the state, in its
// commands, and shown.
struct KomorebiLayoutInfo {
    PCWSTR id;
    PCWSTR command;
    PCWSTR english;
    PCWSTR portuguese;
};
constexpr KomorebiLayoutInfo kKomorebiLayouts[] = {
    {L"Columns", L"columns", L"Columns", L"Colunas"},
    {L"Rows", L"rows", L"Rows", L"Linhas"},
    {L"Grid", L"grid", L"Grid", L"Grade"},
    {L"BSP", L"bsp", L"BSP", L"BSP"},
    {L"VerticalStack", L"vertical-stack", L"Vertical stack",
     L"Pilha vertical"},
    {L"HorizontalStack", L"horizontal-stack", L"Horizontal stack",
     L"Pilha horizontal"},
    {L"UltrawideVerticalStack", L"ultrawide-vertical-stack",
     L"Ultrawide vertical stack", L"Pilha vertical ultrawide"},
    {L"RightMainVerticalStack", L"right-main-vertical-stack",
     L"Vertical stack, main on the right",
     L"Pilha vertical, principal à direita"},
    {L"Scrolling", L"scrolling", L"Scrolling", L"Rolagem"},
};
constexpr int kKomorebiLayoutCount = (int)ARRAYSIZE(kKomorebiLayouts);
// The menu's rows after the layouts (see KomorebiPanel).
constexpr int kKomorebiRowTiling = kKomorebiLayoutCount;
constexpr int kKomorebiRowMonocle = kKomorebiLayoutCount + 1;
constexpr int kKomorebiRowPause = kKomorebiLayoutCount + 2;
constexpr int kKomorebiRows = kKomorebiLayoutCount + 3;
// (A menu command's KomorebiJob::button.)
constexpr int kKomorebiMenuButton = 3;

// What the pill shows for a monitor: komorebi paused, then monocle, then
// tiling off, then the layout.
std::wstring KomorebiLayoutName(const KomorebiMonitor& monitor, bool paused) {
    if (paused) {
        return Tr(L"Paused", L"Pausado");
    }
    if (monitor.monocle) {
        return L"Monocle";
    }
    if (!monitor.tiling) {
        return Tr(L"Floating", L"Flutuante");
    }
    for (const auto& info : kKomorebiLayouts) {
        if (monitor.layout == info.id) {
            return Tr(info.english, info.portuguese);
        }
    }
    if (monitor.layout == L"Custom") {
        return Tr(L"Custom", L"Personalizado");
    }
    return monitor.layout;
}

// The icons of komorebi's menu rows (a layout's place in kKomorebiLayouts,
// then tiling, monocle and pause) and of tiling off (floating).
constexpr int kKomorebiIconFloating = kKomorebiRows;

// What the pill shows for a monitor, as an icon (see KomorebiLayoutName); -1
// for a layout without one (a custom one).
int KomorebiIconOf(const KomorebiMonitor& monitor, bool paused) {
    if (paused) {
        return kKomorebiRowPause;
    }
    if (monitor.monocle) {
        return kKomorebiRowMonocle;
    }
    if (!monitor.tiling) {
        return kKomorebiIconFloating;
    }
    for (int i = 0; i < kKomorebiLayoutCount; i++) {
        if (monitor.layout == kKomorebiLayouts[i].id) {
            return i;
        }
    }
    return -1;
}

// A komorebi icon (see KomorebiIconOf) around `middle`: a small screen split
// the way the layout places the windows (like yasb's), in the brush's color.
void DrawKomorebiIcon(ID2D1RenderTarget* target,
                      ID2D1SolidColorBrush* brush,
                      D2D1_POINT_2F middle,
                      float scale,
                      int icon) {
    const float w = std::round(16 * scale);
    const float h = std::round(12 * scale);
    const float stroke = std::max(1.0f, 1.2f * scale);
    const D2D1_RECT_F frame{std::round(middle.x - w / 2) + 0.5f,
                            std::round(middle.y - h / 2) + 0.5f,
                            std::round(middle.x - w / 2) + 0.5f + w,
                            std::round(middle.y - h / 2) + 0.5f + h};
    const float radius = 2 * scale;
    auto x = [&](float f) { return frame.left + (frame.right - frame.left) * f; };
    auto y = [&](float f) { return frame.top + (frame.bottom - frame.top) * f; };
    // A line across the frame at `at`, from `from` to `to` (fractions).
    auto vertical = [&](float at, float from = 0, float to = 1) {
        target->DrawLine({x(at), y(from)}, {x(at), y(to)}, brush, stroke);
    };
    auto horizontal = [&](float at, float from = 0, float to = 1) {
        target->DrawLine({x(from), y(at)}, {x(to), y(at)}, brush, stroke);
    };
    if (icon == kKomorebiRowPause) {
        const float bar = std::round(3 * scale);
        const float gap = std::round(3 * scale);
        const float top = middle.y - h / 2;
        target->FillRectangle({middle.x - gap / 2 - bar, top,
                               middle.x - gap / 2, top + h},
                              brush);
        target->FillRectangle({middle.x + gap / 2, top,
                               middle.x + gap / 2 + bar, top + h},
                              brush);
        return;
    }
    if (icon == kKomorebiIconFloating) {
        // Two windows over each other, not tiled.
        const D2D1_RECT_F back{frame.left, frame.top, x(0.7f), y(0.7f)};
        const D2D1_RECT_F front{x(0.3f), y(0.3f), frame.right, frame.bottom};
        target->DrawRoundedRectangle({back, radius, radius}, brush, stroke);
        target->FillRoundedRectangle({front, radius, radius}, brush);
        return;
    }
    // Scrolling: columns going past the screen's sides (no sides drawn).
    if (icon == 8) {
        horizontal(0);
        horizontal(1);
        vertical(0.18f);
        vertical(0.82f);
        return;
    }
    target->DrawRoundedRectangle({frame, radius, radius}, brush, stroke);
    switch (icon) {
        case 0:  // Columns.
            vertical(1 / 3.0f);
            vertical(2 / 3.0f);
            break;
        case 1:  // Rows.
            horizontal(1 / 3.0f);
            horizontal(2 / 3.0f);
            break;
        case 2:  // Grid.
            vertical(0.5f);
            horizontal(0.5f);
            break;
        case 3:  // BSP: each half split again.
            vertical(0.5f);
            horizontal(0.5f, 0.5f, 1);
            vertical(0.75f, 0.5f, 1);
            break;
        case 4:  // Vertical stack: the main one on the left.
            vertical(0.5f);
            horizontal(0.5f, 0.5f, 1);
            break;
        case 5:  // Horizontal stack: the main one on top.
            horizontal(0.5f);
            vertical(0.5f, 0.5f, 1);
            break;
        case 6:  // Ultrawide: the main one in the middle.
            vertical(0.25f);
            vertical(0.75f);
            horizontal(0.5f, 0.75f, 1);
            break;
        case 7:  // The main one on the right.
            vertical(0.5f);
            horizontal(0.5f, 0, 0.5f);
            break;
        case kKomorebiRowTiling: {
            // Tiled: the screen split, one tile filled.
            vertical(0.5f);
            horizontal(0.5f, 0.5f, 1);
            const float inset = stroke * 1.5f;
            target->FillRectangle({frame.left + inset, frame.top + inset,
                                   x(0.5f) - inset, frame.bottom - inset},
                                  brush);
            break;
        }
        case kKomorebiRowMonocle: {
            // One window filling the screen.
            const float inset = std::round(2.5f * scale);
            target->FillRoundedRectangle(
                {{frame.left + inset, frame.top + inset, frame.right - inset,
                  frame.bottom - inset},
                 radius / 2,
                 radius / 2},
                brush);
            break;
        }
        default:
            break;
    }
}

// A menu row's command for a monitor (its shown workspace), without moving
// the focus; monocle takes the window in focus, so this monitor's first
// when another one has it.
std::wstring KomorebiMenuCommand(const std::wstring& komorebic,
                                 const KomorebiMonitor& monitor,
                                 int focusedMonitor,
                                 int row) {
    const std::wstring tool = L"\"" + komorebic + L"\"";
    const std::wstring place = std::to_wstring(monitor.index) + L" " +
                               std::to_wstring(monitor.workspace);
    if (row >= 0 && row < kKomorebiLayoutCount) {
        return tool + L" workspace-layout " + place + L" " +
               kKomorebiLayouts[row].command;
    }
    switch (row) {
        case kKomorebiRowTiling:
            return tool + L" workspace-tiling " + place +
                   (monitor.tiling ? L" disable" : L" enable");
        case kKomorebiRowMonocle:
            return (focusedMonitor == monitor.index
                        ? std::wstring()
                        : tool + L" focus-monitor " +
                              std::to_wstring(monitor.index) + L" && ") +
                   tool + L" toggle-monocle";
        case kKomorebiRowPause:
            return tool + L" toggle-pause";
        default:
            return {};
    }
}

// A workspace of a monitor shown (its dot on the pill clicked).
std::wstring KomorebiWorkspaceCommand(const std::wstring& komorebic,
                                      const KomorebiMonitor& monitor,
                                      int workspace) {
    return L"\"" + komorebic + L"\" focus-monitor-workspace " +
           std::to_wstring(monitor.index) + L" " + std::to_wstring(workspace);
}

// A workspace's name, as its dot's tip says it.
std::wstring KomorebiWorkspaceName(const KomorebiMonitor& monitor,
                                   int workspace) {
    if (workspace >= 0 && workspace < (int)monitor.workspaces.size() &&
        !monitor.workspaces[workspace].name.empty()) {
        return monitor.workspaces[workspace].name;
    }
    return std::wstring(Tr(L"Workspace", L"Área de trabalho")) + L" " +
           std::to_wstring(workspace + 1);
}

// Whether a device's name ends with a monitor's own ("DISPLAY1"), case
// aside; an empty name never matches.
bool DeviceNameEnds(PCWSTR device, const std::wstring& name) {
    const size_t length = wcslen(device);
    return !name.empty() && name.size() <= length &&
           _wcsicmp(device + length - name.size(), name.c_str()) == 0;
}

// The monitor komorebi knows as this screen: by its place and size (as
// komorebi gives it, or as a rectangle), else by its device's name
// ("DISPLAY1" in "\\.\DISPLAY1").
const KomorebiMonitor* FindKomorebiMonitor(const KomorebiState& state,
                                           const RECT& rect,
                                           PCWSTR device) {
    for (const auto& monitor : state.monitors) {
        if (monitor.left == rect.left && monitor.top == rect.top &&
            (monitor.right == rect.right - rect.left ||
             monitor.right == rect.right) &&
            (monitor.bottom == rect.bottom - rect.top ||
             monitor.bottom == rect.bottom)) {
            return &monitor;
        }
    }
    for (const auto& monitor : state.monitors) {
        if (DeviceNameEnds(device, monitor.device)) {
            return &monitor;
        }
    }
    return nullptr;
}

// The monitor komorebi manages on an island's screen (none while komorebi
// isn't subscribed to).
const KomorebiMonitor* KomorebiMonitorOf(HMONITOR screen) {
    if (!g_komorebiShown.connected || !screen) {
        return nullptr;
    }
    MONITORINFOEX info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfo(screen, &info)) {
        return nullptr;
    }
    return FindKomorebiMonitor(g_komorebiShown, info.rcMonitor, info.szDevice);
}

struct KomorebiWatchJob {
    HWND notify;
    // Its own copies (closed by the thread).
    HANDLE stop;
    HANDLE kick;
};

// A command line run hidden and waited for (up to `timeout`, or until the
// stop): its exit code, or -1.
DWORD RunKomorebiHidden(const std::wstring& line, HANDLE stop, DWORD timeout) {
    PROCESS_INFORMATION process{};
    if (!StartKomorebiCommand(line, false, &process)) {
        return (DWORD)-1;
    }
    DWORD exitCode = (DWORD)-1;
    const HANDLE waits[] = {process.hProcess, stop};
    if (WaitForMultipleObjects(ARRAYSIZE(waits), waits, FALSE, timeout) !=
            WAIT_OBJECT_0 ||
        !GetExitCodeProcess(process.hProcess, &exitCode)) {
        exitCode = (DWORD)-1;
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return exitCode;
}

// Kept for the islands; told to them only when it changed.
void PublishKomorebiState(HWND notify, KomorebiState state) {
    AcquireSRWLockExclusive(&g_komorebiLock);
    const bool changed = !(state == g_komorebiState);
    g_komorebiState = std::move(state);
    ReleaseSRWLockExclusive(&g_komorebiLock);
    if (changed) {
        PostMessage(notify, WM_APP_KOMOREBI, 0, 0);
    }
}

// One subscription: the island's pipe (komorebi connects to it and writes
// its state at every change), komorebi told about it and its state read now
// (into a file of the mod's storage, deleted after), then what komorebi
// writes until it goes (it stopped) or the thread is told to stop. False if
// komorebi never connected.
bool KomorebiSession(const KomorebiWatchJob& job,
                     const std::wstring& komorebic,
                     int session) {
    const std::wstring name = L"mac-island-dock-" +
                              std::to_wstring(GetCurrentProcessId()) + L"-" +
                              std::to_wstring(session);
    HANDLE pipe = CreateNamedPipe(
        (L"\\\\.\\pipe\\" + name).c_str(),
        PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED |
            FILE_FLAG_FIRST_PIPE_INSTANCE,
        PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT |
            PIPE_REJECT_REMOTE_CLIENTS,
        1, kKomorebiPipeBuffer, kKomorebiPipeBuffer, 0, nullptr);
    if (pipe == INVALID_HANDLE_VALUE) {
        return false;
    }
    OVERLAPPED overlapped{};
    overlapped.hEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!overlapped.hEvent) {
        CloseHandle(pipe);
        return false;
    }
    // The pipe's operation done (true), or not by `timeout` or the stop: then
    // cancelled and waited for, so nothing writes into `overlapped` after.
    auto finish = [&](DWORD timeout) {
        const HANDLE waits[] = {overlapped.hEvent, job.stop};
        if (WaitForMultipleObjects(ARRAYSIZE(waits), waits, FALSE, timeout) ==
            WAIT_OBJECT_0) {
            return true;
        }
        DWORD bytes = 0;
        CancelIoEx(pipe, &overlapped);
        GetOverlappedResult(pipe, &overlapped, &bytes, TRUE);
        return false;
    };
    bool connected = ConnectNamedPipe(pipe, &overlapped) != FALSE;
    const DWORD error = connected ? ERROR_SUCCESS : GetLastError();
    connected = connected || error == ERROR_PIPE_CONNECTED;
    const bool pending = error == ERROR_IO_PENDING;
    WCHAR folder[MAX_PATH];
    WCHAR output[MAX_PATH] = L"";
    if ((connected || pending) &&
        Wh_GetModStoragePath(folder, ARRAYSIZE(folder))) {
        CreateDirectory(folder, nullptr);
        if (!GetTempFileName(folder, L"kms", 0, output)) {
            output[0] = L'\0';
        }
    }
    if (connected || pending) {
        const std::wstring tool = L"\"" + komorebic + L"\"";
        const DWORD exitCode = RunKomorebiHidden(
            tool + L" subscribe-pipe " + name +
                (output[0] ? L" && " + tool + L" state > \"" + output + L"\""
                           : std::wstring()),
            job.stop, 10000);
        if (pending) {
            DWORD bytes = 0;
            connected =
                exitCode == 0 && finish(5000) &&
                GetOverlappedResult(pipe, &overlapped, &bytes, FALSE);
            if (exitCode != 0) {
                CancelIoEx(pipe, &overlapped);
                GetOverlappedResult(pipe, &overlapped, &bytes, TRUE);
            }
        }
        connected = connected && exitCode == 0;
    }
    // Its state now (then each change).
    if (connected && output[0]) {
        HANDLE file = CreateFile(output, GENERIC_READ, FILE_SHARE_READ,
                                 nullptr, OPEN_EXISTING, 0, nullptr);
        LARGE_INTEGER size{};
        if (file != INVALID_HANDLE_VALUE && GetFileSizeEx(file, &size) &&
            size.QuadPart > 0 && (size_t)size.QuadPart <= kKomorebiMaxText) {
            std::string text((size_t)size.QuadPart, '\0');
            DWORD read = 0;
            KomorebiState state;
            if (ReadFile(file, text.data(), (DWORD)text.size(), &read,
                         nullptr) &&
                ReadKomorebiText(text.data(), read, false, &state)) {
                state.connected = true;
                state.komorebic = komorebic;
                PublishKomorebiState(job.notify, std::move(state));
            }
        }
        if (file != INVALID_HANDLE_VALUE) {
            CloseHandle(file);
        }
    }
    if (output[0]) {
        DeleteFile(output);
    }
    // Each message is a change (in pieces when longer than the buffer).
    std::string message;
    std::vector<char> buffer(kKomorebiPipeBuffer);
    bool tooLong = false;
    while (connected) {
        DWORD bytes = 0;
        ResetEvent(overlapped.hEvent);
        if (!ReadFile(pipe, buffer.data(), (DWORD)buffer.size(), nullptr,
                      &overlapped)) {
            const DWORD readError = GetLastError();
            if (readError == ERROR_IO_PENDING) {
                if (!finish(INFINITE)) {
                    break;
                }
            } else if (readError != ERROR_MORE_DATA) {
                break;
            }
        }
        const bool whole =
            GetOverlappedResult(pipe, &overlapped, &bytes, FALSE) != FALSE;
        if (!whole && GetLastError() != ERROR_MORE_DATA) {
            break;
        }
        if (message.size() + bytes > kKomorebiMaxText) {
            tooLong = true;
        } else {
            message.append(buffer.data(), bytes);
        }
        if (whole) {
            KomorebiState state;
            if (!tooLong && ReadKomorebiText(message.data(), message.size(),
                                             true, &state)) {
                state.connected = true;
                state.komorebic = komorebic;
                PublishKomorebiState(job.notify, std::move(state));
            }
            message.clear();
            tooLong = false;
        }
    }
    CloseHandle(overlapped.hEvent);
    CloseHandle(pipe);
    // (Gone: nothing of komorebi's shows until it's back.)
    if (connected && WaitForSingleObject(job.stop, 0) != WAIT_OBJECT_0) {
        PublishKomorebiState(job.notify, {});
    }
    return connected;
}

DWORD WINAPI KomorebiWatchThreadProc(LPVOID parameter) {
    std::unique_ptr<KomorebiWatchJob> job((KomorebiWatchJob*)parameter);
    const std::wstring local = KnownFolderPath(kFOLDERID_LocalAppData);
    const std::wstring data = local + L"\\komorebi";
    // (State files left by an earlier run that didn't end.)
    WCHAR storage[MAX_PATH];
    if (Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
        const std::wstring base = std::wstring(storage) + L"\\";
        WIN32_FIND_DATA found;
        HANDLE find = FindFirstFile((base + L"kms*.tmp").c_str(), &found);
        if (find != INVALID_HANDLE_VALUE) {
            do {
                DeleteFile((base + found.cFileName).c_str());
            } while (FindNextFile(find, &found));
            FindClose(find);
        }
    }
    int sessions = 0;
    DWORD failedProcess = 0;
    int failures = 0;
    while (WaitForSingleObject(job->stop, 0) == WAIT_TIMEOUT) {
        // Given up on this komorebi for now (it didn't take the subscription,
        // like one still starting at sign-in): tried again every 30 seconds,
        // at once when it ends or the island starts it (not woken by its
        // folder, where it keeps writing its log).
        if (failures >= kKomorebiTries) {
            // (Gone: looked at again at once. One that can't be opened, like
            // komorebi run as administrator, is waited for all the same.)
            HANDLE running = OpenProcess(SYNCHRONIZE, FALSE, failedProcess);
            const bool gone =
                !running && GetLastError() == ERROR_INVALID_PARAMETER;
            DWORD woken = WAIT_TIMEOUT;
            if (!gone) {
                const HANDLE waits[] = {job->stop, job->kick, running};
                woken = WaitForMultipleObjects(running ? 3 : 2, waits, FALSE,
                                               30000);
            }
            if (running) {
                CloseHandle(running);
            }
            if (woken != WAIT_OBJECT_0) {
                failures = 0;
                failedProcess = 0;
            }
            continue;
        }
        // Watched before looking, so komorebi starting in between isn't
        // missed: its folder (or, before it has one, where it'll be made).
        const DWORD attributes = GetFileAttributes(data.c_str());
        const bool hasData = attributes != INVALID_FILE_ATTRIBUTES &&
                             (attributes & FILE_ATTRIBUTE_DIRECTORY);
        HANDLE change =
            local.empty()
                ? INVALID_HANDLE_VALUE
                : FindFirstChangeNotification(
                      (hasData ? data : local).c_str(), FALSE,
                      hasData ? FILE_NOTIFY_CHANGE_FILE_NAME |
                                    FILE_NOTIFY_CHANGE_LAST_WRITE
                              : FILE_NOTIFY_CHANGE_DIR_NAME);
        const DWORD process = KomorebiProcessId();
        if (process != failedProcess) {
            failures = 0;
        }
        const std::wstring komorebic =
            process ? FindKomorebic() : std::wstring();
        if (process) {
            if (change != INVALID_HANDLE_VALUE) {
                FindCloseChangeNotification(change);
            }
            // (Running without its komorebic found: as given up.)
            if (komorebic.empty()) {
                failedProcess = process;
                failures = kKomorebiTries;
                continue;
            }
            // (A subscription komorebi drops at once counts as failed: no
            // command run over and over.)
            const ULONGLONG start = GetTickCount64();
            if (KomorebiSession(*job, komorebic, ++sessions) &&
                GetTickCount64() - start > 5000) {
                failures = 0;
            } else {
                failedProcess = process;
                failures++;
                const HANDLE waits[] = {job->stop, job->kick};
                WaitForMultipleObjects(ARRAYSIZE(waits), waits, FALSE, 1000);
            }
            continue;
        }
        // Until komorebi starts (or the island starts it).
        HANDLE waits[3] = {job->stop, job->kick, change};
        const DWORD count = change != INVALID_HANDLE_VALUE ? 3 : 2;
        if (WaitForMultipleObjects(count, waits, FALSE, INFINITE) ==
            WAIT_OBJECT_0 + 1) {
            failures = 0;
            failedProcess = 0;
        }
        if (change != INVALID_HANDLE_VALUE) {
            FindCloseChangeNotification(change);
        }
    }
    CloseHandle(job->stop);
    CloseHandle(job->kick);
    return 0;
}

// GlazeWM's workspaces on the pill (an option, #7116), like komorebi's:
// GlazeWM has a WebSocket server on this computer (ws://127.0.0.1:6123, its
// IPC; nothing leaves the PC), which a thread of the main island talks to
// through WinHTTP. It subscribes to GlazeWM's changes and asks for its
// monitors (with their workspaces) again at each one; nothing is polled.
// While GlazeWM doesn't run, it tries again slowly. A click on a dot sends
// GlazeWM's command for that workspace, on a thread of its own.

// Tells the island GlazeWM's state changed (see g_glazeState).
constexpr UINT WM_APP_GLAZEWM = WM_APP + 160;

// A workspace of a monitor: its name (what GlazeWM's commands take), the one
// its tip says ("" without one) and whether it has windows.
struct GlazeWorkspace {
    std::wstring name;
    std::wstring display;
    bool windows = false;
    bool operator==(const GlazeWorkspace&) const = default;
};

// A monitor GlazeWM manages: its handle (0 if it doesn't tell), its screen
// as it tells it (place and size, in pixels), its device's name, its active
// workspaces and the one shown on it (-1 for none).
struct GlazeMonitor {
    LONGLONG handle = 0;
    LONG left = 0;
    LONG top = 0;
    LONG width = 0;
    LONG height = 0;
    std::wstring device;
    std::vector<GlazeWorkspace> workspaces;
    int workspace = -1;
    bool operator==(const GlazeMonitor&) const = default;
};

struct GlazeState {
    // Read from GlazeWM (otherwise nothing of it shows).
    bool connected = false;
    std::vector<GlazeMonitor> monitors;
    bool operator==(const GlazeState&) const = default;
};
SRWLOCK g_glazeLock = SRWLOCK_INIT;
GlazeState g_glazeState;
// The islands' copy (their thread's), taken at each WM_APP_GLAZEWM.
GlazeState g_glazeShown;

constexpr INTERNET_PORT kGlazePort = 6123;
// The most of an answer read (the windows' titles are in it too), and how
// many monitors and workspaces are kept (it's another program's data).
constexpr size_t kGlazeMaxMessage = 4 * 1024 * 1024;
constexpr size_t kGlazeMaxMonitors = 16;
constexpr size_t kGlazeMaxWorkspaces = 32;
// What GlazeWM is asked for: its monitors, and the changes that matter, one
// message each (a version that doesn't know one still takes the others).
constexpr char kGlazeQuery[] = "query monitors";
constexpr PCSTR kGlazeSubscriptions[] = {
    "sub --events workspace_activated",
    "sub --events workspace_deactivated",
    "sub --events workspace_updated",
    "sub --events focus_changed",
    "sub --events focused_container_moved",
    "sub --events window_managed",
    "sub --events window_unmanaged",
    "sub --events monitor_added",
    "sub --events monitor_updated",
    "sub --events monitor_removed",
    "sub --events application_exiting",
};

// GlazeWM's monitors (its answer to the query, as JSON) as the island keeps
// them; false if it isn't one. Only the active workspaces are in it (the
// ones with windows, the ones shown and the ones kept alive).
bool ReadGlazeMonitors(const Json& answer, GlazeState* read) {
    const Json& monitors = answer[L"data"][L"monitors"];
    if (monitors.type != Json::Type::Array) {
        return false;
    }
    for (size_t i = 0; i < monitors.Size() && i < kGlazeMaxMonitors; i++) {
        const Json& monitor = monitors[i];
        GlazeMonitor entry;
        const Json& handle = monitor[L"handle"];
        if (handle.type == Json::Type::Number &&
            std::fabs(handle.number) < 1e15) {
            entry.handle = (LONGLONG)handle.number;
        }
        entry.left = KomorebiInt(monitor[L"x"]);
        entry.top = KomorebiInt(monitor[L"y"]);
        entry.width = KomorebiInt(monitor[L"width"]);
        entry.height = KomorebiInt(monitor[L"height"]);
        if (monitor[L"deviceName"].type == Json::Type::String) {
            entry.device = monitor[L"deviceName"].string.substr(0, 64);
        }
        const Json& children = monitor[L"children"];
        for (size_t j = 0; j < children.Size() &&
                           entry.workspaces.size() < kGlazeMaxWorkspaces;
             j++) {
            const Json& one = children[j];
            GlazeWorkspace workspace;
            if (one[L"type"].string != L"workspace" ||
                one[L"name"].type != Json::Type::String) {
                continue;
            }
            workspace.name = one[L"name"].string.substr(0, 32);
            if (one[L"displayName"].type == Json::Type::String) {
                workspace.display = one[L"displayName"].string.substr(0, 32);
            }
            workspace.windows = one[L"children"].Size() > 0;
            if (one[L"isDisplayed"].type == Json::Type::Bool &&
                one[L"isDisplayed"].boolean) {
                entry.workspace = (int)entry.workspaces.size();
            }
            if (!workspace.name.empty()) {
                entry.workspaces.push_back(std::move(workspace));
            }
        }
        read->monitors.push_back(std::move(entry));
    }
    return true;
}

// A message of GlazeWM's server (UTF-8) as JSON; false if it isn't one.
bool ParseGlazeMessage(const std::string& text, Json* json) {
    const std::wstring wide = DecodeUtf8(text);
    if (wide.empty()) {
        return false;
    }
    return JsonReader(wide).Read(json);
}

// The monitor GlazeWM knows as this screen: by its handle, else by its place
// and size, else by its device's name ("DISPLAY1" in "\\.\DISPLAY1").
const GlazeMonitor* FindGlazeMonitor(const GlazeState& state,
                                     HMONITOR screen,
                                     const RECT& rect,
                                     PCWSTR device) {
    for (const auto& monitor : state.monitors) {
        if (monitor.handle && monitor.handle == (LONGLONG)(LONG_PTR)screen) {
            return &monitor;
        }
    }
    for (const auto& monitor : state.monitors) {
        if (monitor.left == rect.left && monitor.top == rect.top &&
            monitor.width == rect.right - rect.left &&
            monitor.height == rect.bottom - rect.top) {
            return &monitor;
        }
    }
    for (const auto& monitor : state.monitors) {
        if (DeviceNameEnds(device, monitor.device)) {
            return &monitor;
        }
    }
    return nullptr;
}

// The monitor GlazeWM manages on an island's screen (none while it isn't
// read).
const GlazeMonitor* GlazeMonitorOf(HMONITOR screen) {
    if (!g_glazeShown.connected || !screen) {
        return nullptr;
    }
    MONITORINFOEX info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfo(screen, &info)) {
        return nullptr;
    }
    return FindGlazeMonitor(g_glazeShown, screen, info.rcMonitor,
                            info.szDevice);
}

// A workspace's name, as its dot's tip says it ("Workspace 2" for a number).
std::wstring GlazeWorkspaceName(const GlazeMonitor& monitor, int workspace) {
    if (workspace < 0 || workspace >= (int)monitor.workspaces.size()) {
        return std::wstring();
    }
    const GlazeWorkspace& one = monitor.workspaces[workspace];
    if (!one.display.empty()) {
        return one.display;
    }
    if (std::all_of(one.name.begin(), one.name.end(),
                    [](WCHAR c) { return c >= L'0' && c <= L'9'; })) {
        return std::wstring(Tr(L"Workspace", L"Área de trabalho")) + L" " +
               one.name;
    }
    return one.name;
}

// Whether a workspace's name can go in a command: GlazeWM reads its server's
// messages like a command line (split at any space), so a name with one, or
// starting with a dash (an option), would be read as something else.
bool GlazeNameSendable(const std::wstring& name) {
    if (name.empty() || name[0] == L'-') {
        return false;
    }
    return std::none_of(name.begin(), name.end(), [](WCHAR c) {
        return c <= L' ' || (c >= 0x7F && c <= 0xA0) || c == 0x1680 ||
               (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 ||
               c == 0x202F || c == 0x205F || c == 0x3000;
    });
}

// The command that shows a workspace of a monitor (UTF-8), or "" for one
// that can't be asked for.
std::string GlazeWorkspaceCommand(const GlazeMonitor& monitor, int workspace) {
    if (workspace < 0 || workspace >= (int)monitor.workspaces.size() ||
        !GlazeNameSendable(monitor.workspaces[workspace].name)) {
        return std::string();
    }
    const std::wstring& name = monitor.workspaces[workspace].name;
    const std::string utf8 = EncodeUtf8(name);
    if (utf8.empty()) {
        return std::string();
    }
    return "command focus --workspace " + utf8;
}

// Kept for the islands; told to them only when it changed.
void PublishGlazeState(HWND notify, GlazeState state) {
    AcquireSRWLockExclusive(&g_glazeLock);
    const bool changed = !(state == g_glazeState);
    g_glazeState = std::move(state);
    ReleaseSRWLockExclusive(&g_glazeLock);
    if (changed) {
        PostMessage(notify, WM_APP_GLAZEWM, 0, 0);
    }
}

// Whether a cancel came. A GlazeWM thread's HttpsCancel (see CancelHttps) is
// shared by the thread and the island that started it.
bool GlazeCanceled(HttpsCancel* cancel) {
    AcquireSRWLockShared(&cancel->lock);
    const bool canceled = cancel->canceled;
    ReleaseSRWLockShared(&cancel->lock);
    return canceled;
}

// A WebSocket to GlazeWM's server, closed with the object. WinHTTP's calls
// here wait (the thread's own); a cancel ends them.
class GlazeSocket {
   public:
    explicit GlazeSocket(HttpsCancel* cancel) : m_cancel(cancel) {}
    GlazeSocket(const GlazeSocket&) = delete;
    GlazeSocket& operator=(const GlazeSocket&) = delete;
    ~GlazeSocket() {
        if (m_socket) {
            Release(m_socket);
        }
        for (HINTERNET handle : {m_connection, m_session}) {
            if (handle) {
                WinHttpCloseHandle(handle);
            }
        }
    }

    // Connected, and the upgrade done. `receiveMs` is how long a read may
    // wait for the next message (0: as long as it takes).
    bool Open(DWORD receiveMs) {
        m_patient = receiveMs == 0;
        m_session = WinHttpOpen(L"Windhawk", WINHTTP_ACCESS_TYPE_NO_PROXY,
                                WINHTTP_NO_PROXY_NAME,
                                WINHTTP_NO_PROXY_BYPASS, 0);
        if (!m_session) {
            return false;
        }
        WinHttpSetTimeouts(m_session, 2000, 2000, 2000, 2000);
        m_connection = WinHttpConnect(m_session, L"127.0.0.1", kGlazePort, 0);
        HINTERNET request =
            m_connection
                ? WinHttpOpenRequest(m_connection, L"GET", L"/", nullptr,
                                     WINHTTP_NO_REFERER,
                                     WINHTTP_DEFAULT_ACCEPT_TYPES, 0)
                : nullptr;
        if (!request || !Keep(request)) {
            return false;
        }
        HINTERNET socket = nullptr;
        if (WinHttpSetOption(request, WINHTTP_OPTION_UPGRADE_TO_WEB_SOCKET,
                             nullptr, 0) &&
            WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                               WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
            WinHttpReceiveResponse(request, nullptr)) {
            socket = WinHttpWebSocketCompleteUpgrade(request, 0);
        }
        Release(request);
        if (!socket || !Keep(socket)) {
            return false;
        }
        m_socket = socket;
        // (Best effort: a timeout that stays is waited through, see
        // Receive.)
        WinHttpSetOption(socket, WINHTTP_OPTION_RECEIVE_TIMEOUT, &receiveMs,
                         sizeof(receiveMs));
        return true;
    }

    bool Send(const std::string& text) {
        return m_socket &&
               WinHttpWebSocketSend(m_socket,
                                    WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE,
                                    (PVOID)text.data(),
                                    (DWORD)text.size()) == ERROR_SUCCESS;
    }

    // The next message, its pieces joined; false when the socket ended or
    // failed, the cancel came, or the message is too long.
    bool Receive(std::string* message) {
        message->clear();
        for (;;) {
            DWORD read = 0;
            WINHTTP_WEB_SOCKET_BUFFER_TYPE type{};
            const DWORD error = WinHttpWebSocketReceive(
                m_socket, m_buffer.data(), (DWORD)m_buffer.size(), &read,
                &type);
            if (error == ERROR_WINHTTP_TIMEOUT && m_patient &&
                !GlazeCanceled(m_cancel)) {
                continue;
            }
            if (error != ERROR_SUCCESS ||
                type == WINHTTP_WEB_SOCKET_CLOSE_BUFFER_TYPE ||
                message->size() + read > kGlazeMaxMessage) {
                return false;
            }
            message->append(m_buffer.data(), read);
            if (type == WINHTTP_WEB_SOCKET_UTF8_MESSAGE_BUFFER_TYPE ||
                type == WINHTTP_WEB_SOCKET_BINARY_MESSAGE_BUFFER_TYPE) {
                return true;
            }
        }
    }

   private:
    // The handle a cancel closes: this one (closed here instead, if the
    // cancel is there already: false).
    bool Keep(HINTERNET handle) {
        AcquireSRWLockExclusive(&m_cancel->lock);
        const bool canceled = m_cancel->canceled;
        if (!canceled) {
            m_cancel->request = handle;
        }
        ReleaseSRWLockExclusive(&m_cancel->lock);
        if (canceled) {
            WinHttpCloseHandle(handle);
        }
        return !canceled;
    }

    // A handle no longer waited on, closed unless the cancel closed it.
    void Release(HINTERNET handle) {
        AcquireSRWLockExclusive(&m_cancel->lock);
        const bool mine = m_cancel->request == handle;
        if (mine) {
            m_cancel->request = nullptr;
        }
        ReleaseSRWLockExclusive(&m_cancel->lock);
        if (mine) {
            WinHttpCloseHandle(handle);
        }
    }

    HttpsCancel* m_cancel;
    HINTERNET m_session = nullptr;
    HINTERNET m_connection = nullptr;
    HINTERNET m_socket = nullptr;
    bool m_patient = false;
    std::vector<char> m_buffer = std::vector<char>(16 * 1024);
};

struct GlazeWatchJob {
    HWND notify;
    // Its own copy (closed by the thread).
    HANDLE stop;
    std::shared_ptr<HttpsCancel> cancel;
};

// One connection: subscribed to the changes, the monitors asked for now and
// again after each change (one question at a time, the changes meanwhile
// counting as one more), until GlazeWM goes or the thread is told to stop.
// True if its monitors were read at least once.
bool GlazeSession(const GlazeWatchJob& job) {
    GlazeSocket socket(job.cancel.get());
    if (!socket.Open(0)) {
        return false;
    }
    for (PCSTR subscription : kGlazeSubscriptions) {
        if (!socket.Send(subscription)) {
            return false;
        }
    }
    if (!socket.Send(kGlazeQuery)) {
        return false;
    }
    bool asking = true;
    bool again = false;
    bool read = false;
    std::string message;
    while (socket.Receive(&message)) {
        Json json;
        if (!ParseGlazeMessage(message, &json)) {
            continue;
        }
        const std::wstring& kind = json[L"messageType"].string;
        if (kind == L"client_response") {
            if (json[L"clientMessage"].string != L"query monitors") {
                continue;
            }
            asking = false;
            GlazeState state;
            if (ReadGlazeMonitors(json, &state)) {
                state.connected = true;
                read = true;
                PublishGlazeState(job.notify, std::move(state));
            }
            if (again) {
                again = false;
                asking = socket.Send(kGlazeQuery);
            }
        } else if (kind == L"event_subscription") {
            if (json[L"data"][L"eventType"].string == L"application_exiting") {
                break;
            }
            if (asking) {
                again = true;
            } else {
                asking = socket.Send(kGlazeQuery);
            }
        }
    }
    // (Gone: nothing of GlazeWM's shows until it's back.)
    if (read && !GlazeCanceled(job.cancel.get())) {
        PublishGlazeState(job.notify, {});
    }
    return read;
}

// While GlazeWM doesn't run, it is tried again every few seconds at first,
// then every 30 (a connection to this computer that is refused costs
// nothing).
DWORD WINAPI GlazeWatchThreadProc(LPVOID parameter) {
    std::unique_ptr<GlazeWatchJob> job((GlazeWatchJob*)parameter);
    int failures = 0;
    while (WaitForSingleObject(job->stop, 0) == WAIT_TIMEOUT) {
        failures = GlazeSession(*job) ? 0 : failures + 1;
        if (WaitForSingleObject(job->stop, failures < 6 ? 5000 : 30000) !=
            WAIT_TIMEOUT) {
            break;
        }
    }
    CloseHandle(job->stop);
    return 0;
}

struct GlazeCommandJob {
    std::shared_ptr<HttpsCancel> cancel;
    std::string command;
};

// One command to GlazeWM on a socket of its own, its answer waited for (so
// the command isn't cut off); the changes it makes come to the watch.
DWORD WINAPI GlazeCommandThreadProc(LPVOID parameter) {
    std::unique_ptr<GlazeCommandJob> job((GlazeCommandJob*)parameter);
    GlazeSocket socket(job->cancel.get());
    std::string answer;
    if (socket.Open(2000) && socket.Send(job->command)) {
        socket.Receive(&answer);
    }
    return 0;
}

// The menu of komorebi's layout item: the layouts (the one shown marked),
// then tiling, monocle and pause (marked when on), for the island's monitor.
// A click runs its command and closes the menu; the pill shows the result
// when komorebi tells it.
constexpr float kKomorebiMenuWidth = 280;

class KomorebiPanel : public Panel {
   public:
    // The screen of the island it opens from (its commands go there).
    void SetScreen(HMONITOR screen) { m_screen = screen; }
    // A command for komorebi, hidden (not while another one runs).
    void RunCommand(const std::wstring& command) {
        if (!m_thread && !command.empty()) {
            StartKomorebiJob(command, kKomorebiMenuButton, m_hwnd, &m_thread,
                             &m_stop);
        }
    }
    // komorebi's state changed: drawn again, or closed when komorebi no
    // longer manages this monitor.
    void Refresh() {
        if (!IsOpen()) {
            return;
        }
        if (!KomorebiMonitorOf(m_screen)) {
            Close();
            return;
        }
        StartIslandAnimation();
    }

   protected:
    void Prepare(float scale) override {
        if (FormatsStale(scale)) {
            m_iconFormat = MakeFormat(IconFont(),
                                      DWRITE_FONT_WEIGHT_NORMAL, 14 * scale);
            m_textFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           13 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            if (m_textFormat) {
                DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER,
                                         0, 0};
                m_textFormat->SetTrimming(&trimming, nullptr);
            }
        }
        Layout();
    }

    void OnOpen() override {
        m_hover = -1;
        Layout();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }

    bool OnMouseLeave() override {
        return SetHover(m_hover, -1);
    }

    bool OnMouseUp(POINT pt) override {
        const int hit = HitTest(pt);
        const KomorebiMonitor* monitor = KomorebiMonitorOf(m_screen);
        // (One command at a time.)
        if (hit < 0 || !monitor || m_thread) {
            return false;
        }
        const std::wstring command =
            KomorebiMenuCommand(g_komorebiShown.komorebic, *monitor,
                                g_komorebiShown.focusedMonitor, hit);
        Close();
        RunCommand(command);
        return false;
    }

    // Its command ended (a failure is shown in a terminal).
    bool OnAppMessage(UINT msg, WPARAM, LPARAM) override {
        if (msg == WM_APP_KOMOREBI_DONE) {
            EndKomorebiJob(&m_thread, &m_stop);
        }
        return false;
    }

    void OnDestroy() override { EndKomorebiJob(&m_thread, &m_stop); }

   private:
    void Layout() {
        const float s = m_scale;
        const float width = std::round(kKomorebiMenuWidth * s);
        const float padding = std::round(6 * s);
        const float row = std::round(34 * s);
        const float separator = std::round(9 * s);
        float y = padding;
        m_rows.clear();
        for (int i = 0; i < kKomorebiRows; i++) {
            if (i == kKomorebiRowTiling) {
                m_separatorY = y + separator / 2;
                y += separator;
            }
            m_rows.push_back({padding, y, width - padding, y + row});
            y += row;
        }
        y += padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    int HitTest(POINT pt) const { return RectIndexAt(m_rows, pt); }

    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_textFormat;
    std::vector<D2D1_RECT_F> m_rows;
    float m_separatorY = 0;
    int m_hover = -1;
    HMONITOR m_screen = nullptr;
    // The command running (see StartKomorebiJob).
    HANDLE m_thread = nullptr;
    HANDLE m_stop = nullptr;
};

void KomorebiPanel::Draw(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush) {
    if (!m_iconFormat || !m_textFormat) {
        return;
    }
    const KomorebiMonitor* monitor = KomorebiMonitorOf(m_screen);
    const float s = m_scale;
    const float radius = std::round(9 * s);
    const float icon = std::round(34 * s);
    // Each row: its icon, its name, and a check at the end when on.
    auto drawRow = [&](int row, PCWSTR name, bool checked) {
        if (row >= (int)m_rows.size()) {
            return;
        }
        const D2D1_RECT_F& rect = m_rows[row];
        const float lit = Hover(HoverKey(6200, row), m_hover == row);
        if (lit > 0.01f) {
            brush->SetColor(Fg(0.09f * lit));
            GlassFill(target, {rect, radius, radius}, brush);
        }
        brush->SetColor(checked ? Accent(1) : Fg(0.85f));
        DrawKomorebiIcon(target, brush,
                         {rect.left + icon / 2, (rect.top + rect.bottom) / 2},
                         s, row);
        const float checkWidth = std::round(28 * s);
        if (checked) {
            const WCHAR check = 0xE73E;
            brush->SetColor(Accent(1));
            DrawGlyph(target, &check, 1, m_iconFormat.get(),
                      {rect.right - checkWidth, rect.top, rect.right,
                       rect.bottom},
                      brush);
        }
        brush->SetColor(Fg(0.95f));
        target->DrawText(name, (UINT32)wcslen(name), m_textFormat.get(),
                         {rect.left + icon, rect.top,
                          rect.right - checkWidth, rect.bottom},
                         brush);
    };
    for (int i = 0; i < kKomorebiLayoutCount; i++) {
        drawRow(i,
                Tr(kKomorebiLayouts[i].english, kKomorebiLayouts[i].portuguese),
                monitor && monitor->layout == kKomorebiLayouts[i].id);
    }
    brush->SetColor(Fg(0.10f));
    target->FillRectangle({std::round(14 * s), m_separatorY,
                           (float)m_size.cx - std::round(14 * s),
                           m_separatorY + std::max(1.0f, std::round(s))},
                          brush);
    drawRow(kKomorebiRowTiling, Tr(L"Tiling", L"Tiling (organizar as janelas)"),
            monitor && monitor->tiling);
    drawRow(kKomorebiRowMonocle,
            Tr(L"Monocle (the window in focus fills the screen)",
               L"Monocle (a janela em foco ocupa a tela)"),
            monitor && monitor->monocle);
    drawRow(kKomorebiRowPause,
            Tr(L"Paused (every monitor)", L"Pausado (todos os monitores)"),
            g_komorebiShown.paused);
}

// An item's width on the pill following its name's (see Island::Layout):
// shown (growing or shrinking), wanted, and the name measured last; and the
// name with its icon (an app's key, or "" for the item's glyph) shown, the
// one before sliding up and out as it comes up from below (0 to 1).
struct ItemWidth {
    double shown = -1;
    double velocity = 0;
    float target = 0;
    std::wstring measuredKey;
    float measured = 0;
    std::wstring name;
    std::wstring icon;
    std::wstring nameBefore;
    std::wstring iconBefore;
    double swap = 0;
    double swapVelocity = 0;
};

// Whether a window is hidden by Windows (another virtual desktop, a
// suspended app).
bool IsCloakedWindow(HWND window) {
    BOOL cloaked = FALSE;
    return SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked,
                                           sizeof(cloaked))) &&
           cloaked;
}

// The desktop's windows (its icons' window behind the apps).
bool IsDesktopWindow(HWND window) {
    WCHAR className[16] = L"";
    GetClassName(window, className, ARRAYSIZE(className));
    return _wcsicmp(className, L"Progman") == 0 ||
           _wcsicmp(className, L"WorkerW") == 0;
}

HWND FindTopAppWindow(HMONITOR screen);

// Virtual desktops (an option): Windows keeps them in the registry (their
// IDs in order, the current one's, and the names given to them), watched
// for changes on a thread (RegNotifyChangeKeyValue, no polling). Switching
// is Windows' own shortcut (Ctrl+Win+Left or Right), pressed as many times as
// it takes; nothing undocumented is called, but to rename one (see
// DesktopRenameThreadProc) and to check the list read (see
// ReadVirtualDesktops).
constexpr WCHAR kVirtualDesktopsKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\VirtualDesktops";

struct VirtualDesktops {
    int current = -1;
    // The current one's ID (as text), to tell a switch from a desktop closed
    // before it, which only moves its number.
    std::wstring currentId;
    // Each one's ID (as text), in Windows' order: the one to rename.
    std::vector<std::wstring> ids;
    // Each one's name ("" for one without a name of its own).
    std::vector<std::wstring> names;
    bool operator==(const VirtualDesktops&) const = default;
};
SRWLOCK g_desktopsLock = SRWLOCK_INIT;
VirtualDesktops g_desktops;
// Tells the island they changed (see g_desktops).
constexpr UINT WM_APP_DESKTOPS = WM_APP + 78;

// The island's process runs elevated, and there the registry's list can keep
// desktops closed long ago (build 26300: 3 IDs for the island, 1 for Explorer
// and every other program, even read through HKEY_USERS). With more than one
// read, each ID is asked to Windows' desktops service (see DesktopService):
// 1 it knows the desktop, 0 it doesn't, -1 the call failed (Explorer gone).
winrt::com_ptr<IUnknown> DesktopService();
int DesktopServiceFind(IUnknown* service, const GUID& id);

// Which of the IDs read stay (their places): the ones the service knows and
// the current one; all of them when it knows none (no answer to trust).
std::vector<size_t> DesktopsKept(const std::vector<bool>& known, int current) {
    const bool any = std::find(known.begin(), known.end(), true) != known.end();
    std::vector<size_t> kept;
    for (size_t i = 0; i < known.size(); i++) {
        if (!any || known[i] || (int)i == current) {
            kept.push_back(i);
        }
    }
    return kept;
}

// `service` is made when it's needed (and let go when a call fails, to be
// made again next time), on the desktops' watch thread (in COM).
VirtualDesktops ReadVirtualDesktops(winrt::com_ptr<IUnknown>& service) {
    VirtualDesktops desktops;
    BYTE ids[64 * sizeof(GUID)];
    DWORD size = sizeof(ids);
    if (RegGetValue(HKEY_CURRENT_USER, kVirtualDesktopsKey,
                    L"VirtualDesktopIDs", RRF_RT_REG_BINARY, nullptr, ids,
                    &size) != ERROR_SUCCESS) {
        return desktops;
    }
    GUID current{};
    DWORD currentSize = sizeof(current);
    const bool hasCurrent =
        RegGetValue(HKEY_CURRENT_USER, kVirtualDesktopsKey,
                    L"CurrentVirtualDesktop", RRF_RT_REG_BINARY, nullptr,
                    &current, &currentSize) == ERROR_SUCCESS &&
        currentSize == sizeof(current);
    std::vector<GUID> listed;
    int currentAt = -1;
    for (DWORD at = 0; at + sizeof(GUID) <= size; at += sizeof(GUID)) {
        GUID id;
        memcpy(&id, ids + at, sizeof(id));
        if (hasCurrent && IsEqualGUID(id, current)) {
            currentAt = (int)listed.size();
        }
        listed.push_back(id);
    }
    // (One desktop read: nothing to ask.)
    std::vector<bool> known(listed.size(), false);
    if (listed.size() > 1) {
        if (!service) {
            service = DesktopService();
        }
        for (size_t i = 0; service && i < listed.size(); i++) {
            const int found = DesktopServiceFind(service.get(), listed[i]);
            if (found < 0) {
                service = nullptr;
                known.assign(listed.size(), false);
                break;
            }
            known[i] = found == 1;
        }
    }
    for (const size_t i : DesktopsKept(known, currentAt)) {
        WCHAR text[64];
        StringFromGUID2(listed[i], text, ARRAYSIZE(text));
        if ((int)i == currentAt) {
            desktops.current = (int)desktops.names.size();
            desktops.currentId = text;
        }
        const std::wstring key =
            std::wstring(kVirtualDesktopsKey) + L"\\Desktops\\" + text;
        WCHAR name[256] = L"";
        DWORD nameSize = sizeof(name);
        RegGetValue(HKEY_CURRENT_USER, key.c_str(), L"Name", RRF_RT_REG_SZ,
                    nullptr, name, &nameSize);
        desktops.ids.push_back(text);
        desktops.names.push_back(name);
    }
    // One desktop only: Windows may not list it.
    if (desktops.names.empty()) {
        desktops.ids.push_back({});
        desktops.names.push_back({});
        desktops.current = 0;
    }
    return desktops;
}

// A desktop's name: its own, or "Desktop 2".
std::wstring DesktopName(const VirtualDesktops& desktops, int index) {
    if (index < 0 || index >= (int)desktops.names.size()) {
        return {};
    }
    if (!desktops.names[index].empty()) {
        return desktops.names[index];
    }
    return std::wstring(Tr(L"Desktop", L"Área de trabalho")) + L" " +
           std::to_wstring(index + 1);
}

// How long the notice of a desktop switched to stays (ms).
constexpr UINT kDesktopNoticeMs = 1500;

// The notice of the desktop at `index`: "Desktop 2" over its own name, or,
// without one, its place among them ("2 / 4").
void DesktopNoticeText(const VirtualDesktops& desktops,
                       int index,
                       std::wstring* title,
                       std::wstring* text) {
    *title = std::wstring(Tr(L"Desktop", L"Área de trabalho")) + L" " +
             std::to_wstring(index + 1);
    const bool named = index >= 0 && index < (int)desktops.names.size() &&
                       !desktops.names[index].empty();
    *text = named ? desktops.names[index]
                  : std::to_wstring(index + 1) + L" / " +
                        std::to_wstring(desktops.names.size());
}

struct DesktopsJob {
    HWND notify;
    HANDLE stop;
};

void WatchVirtualDesktops(DesktopsJob* job) {
    winrt::com_ptr<IUnknown> service;
    auto tell = [&] {
        VirtualDesktops desktops = ReadVirtualDesktops(service);
        AcquireSRWLockExclusive(&g_desktopsLock);
        const bool different = !(desktops == g_desktops);
        g_desktops = std::move(desktops);
        ReleaseSRWLockExclusive(&g_desktopsLock);
        if (different) {
            PostMessage(job->notify, WM_APP_DESKTOPS, 0, 0);
        }
    };
    HANDLE changed = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    if (!changed) {
        return;
    }
    // Windows makes its key once a desktop is added: until then it's looked
    // for again every few seconds (the one desktop shown meanwhile).
    HKEY key = nullptr;
    while (RegOpenKeyEx(HKEY_CURRENT_USER, kVirtualDesktopsKey, 0,
                        KEY_READ | KEY_NOTIFY, &key) != ERROR_SUCCESS) {
        key = nullptr;
        tell();
        if (WaitForSingleObject(job->stop, 5000) != WAIT_TIMEOUT) {
            CloseHandle(changed);
            return;
        }
    }
    for (;;) {
        // (Asked before reading, so no change is missed.)
        RegNotifyChangeKeyValue(
            key, TRUE, REG_NOTIFY_CHANGE_NAME | REG_NOTIFY_CHANGE_LAST_SET,
            changed, TRUE);
        tell();
        const HANDLE events[] = {job->stop, changed};
        if (WaitForMultipleObjects(ARRAYSIZE(events), events, FALSE,
                                   INFINITE) != WAIT_OBJECT_0 + 1) {
            break;
        }
    }
    RegCloseKey(key);
    CloseHandle(changed);
}

