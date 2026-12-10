#pragma once
// The mark's file, this Windows session's (each session's island makes its
// own calls).
std::wstring DdcMarkPath() {
    WCHAR storage[MAX_PATH];
    DWORD session = 0;
    if (!Wh_GetModStoragePath(storage, ARRAYSIZE(storage)) ||
        !ProcessIdToSessionId(GetCurrentProcessId(), &session)) {
        return {};
    }
    return std::wstring(storage) + L"\\ddc-call-" + std::to_wstring(session) +
           L".mark";
}

// When this start of Windows began, in seconds (the same through its whole
// run, sleep included; a clock change moves it a little).
long long WindowsStartSeconds() {
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    const long long seconds =
        (long long)(((ULONGLONG)now.dwHighDateTime << 32 |
                     now.dwLowDateTime) /
                    10000000);
    return seconds - (long long)(GetTickCount64() / 1000);
}

// The mark: "1" while a call runs, "0" after, with this start of Windows.
void DdcMark(bool calling) {
    static const std::wstring path = DdcMarkPath();
    if (path.empty()) {
        return;
    }
    const HANDLE file =
        CreateFile(path.c_str(), GENERIC_WRITE,
                   FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                   FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    char text[40];
    const int size = sprintf_s(text, "%d %lld\n", calling ? 1 : 0,
                               WindowsStartSeconds());
    DWORD written = 0;
    if (size > 0) {
        WriteFile(file, text, (DWORD)size, &written, nullptr);
        SetEndOfFile(file);
        FlushFileBuffers(file);
    }
    CloseHandle(file);
}

// A DDC/CI call (`call` returns its BOOL), one at a time, marked.
template <typename F>
BOOL DdcCall(F&& call) {
    AcquireSRWLockExclusive(&g_ddcLock);
    if (g_ddcSessionEnding) {
        ReleaseSRWLockExclusive(&g_ddcLock);
        return FALSE;
    }
    DdcMark(true);
    const BOOL result = call();
    DdcMark(false);
    ReleaseSRWLockExclusive(&g_ddcLock);
    return result;
}

// At the start: a call's mark left from an earlier start of Windows (not a
// process that ended in the middle of one: the same start) turns DDC/CI off
// for good, stored, and the main island tells it (see g_ddcCrashNotice).
void CheckDdcCrash() {
    WCHAR storage[MAX_PATH];
    if (!Wh_GetModStoragePath(storage, ARRAYSIZE(storage))) {
        return;
    }
    // (Every session's mark, and the older single one: a stop of Windows
    // ends them all.)
    const std::wstring folder = std::wstring(storage) + L"\\";
    WIN32_FIND_DATA found;
    const HANDLE search =
        FindFirstFile((folder + L"ddc-call*.mark").c_str(), &found);
    if (search == INVALID_HANDLE_VALUE) {
        return;
    }
    bool crashed = false;
    do {
        const std::wstring path = folder + found.cFileName;
        const HANDLE file = CreateFile(path.c_str(), GENERIC_READ,
                                       FILE_SHARE_READ | FILE_SHARE_WRITE,
                                       nullptr, OPEN_EXISTING,
                                       FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE) {
            continue;
        }
        char text[40] = {};
        DWORD read = 0;
        ReadFile(file, text, sizeof(text) - 1, &read, nullptr);
        CloseHandle(file);
        int calling = 0;
        long long start = 0;
        if (sscanf_s(text, "%d %lld", &calling, &start) != 2 || calling != 1) {
            continue;
        }
        if (std::llabs(start - WindowsStartSeconds()) > 120) {
            crashed = true;
            DeleteFile(path.c_str());
        } else if (_wcsicmp(path.c_str(), DdcMarkPath().c_str()) == 0) {
            // (This session's process that ended in the middle of a call,
            // in this same start of Windows: not a stop. Another session's
            // call may still be running: left alone.)
            DdcMark(false);
        }
    } while (FindNextFile(search, &found));
    FindClose(search);
    if (crashed) {
        Wh_SetIntValue(L"islandExternalBrightness", 0);
        Wh_SetIntValue(L"ddcCrashed", 1);
        g_ddcCrashed = true;
        g_ddcCrashNotice = true;
    }
}

// Collects the monitors (see ForEachPhysicalMonitor).
BOOL CALLBACK CollectMonitorProc(HMONITOR monitor,
                                 HDC,
                                 LPRECT,
                                 LPARAM parameter) {
    ((std::vector<HMONITOR>*)parameter)->push_back(monitor);
    return TRUE;
}

// The display monitors, in the order Windows lists them.
std::vector<HMONITOR> DisplayMonitors() {
    std::vector<HMONITOR> monitors;
    EnumDisplayMonitors(nullptr, nullptr, CollectMonitorProc,
                        (LPARAM)&monitors);
    return monitors;
}

// Each physical monitor, with its place in this order (counted over all of
// them), its display monitor, and its place among that one's. Even asking
// for them talks to the monitors, so with g_externalBrightness off there are
// none (see ForEachBrightnessMonitor for the ones that don't need it).
template <typename F>
void ForEachPhysicalMonitor(F&& f) {
    if (!g_externalBrightness) {
        return;
    }
    const std::vector<HMONITOR> monitors = DisplayMonitors();
    int index = 0;
    for (HMONITOR monitor : monitors) {
        // (Turned off meanwhile: no more calls over the cables.)
        if (!g_externalBrightness) {
            return;
        }
        DWORD count = 0;
        if (!GetNumberOfPhysicalMonitorsFromHMONITOR(monitor, &count) ||
            !count) {
            continue;
        }
        std::vector<PHYSICAL_MONITOR> physical(count);
        if (!GetPhysicalMonitorsFromHMONITOR(monitor, count,
                                             physical.data())) {
            continue;
        }
        for (DWORD within = 0; within < count && g_externalBrightness;
             within++) {
            f(physical[within], index++, monitor, (int)within);
        }
        DestroyPhysicalMonitors(count, physical.data());
    }
}

// How many physical monitors there are (as ForEachPhysicalMonitor goes over
// them), without asking for each one; none with g_externalBrightness off.
int PhysicalMonitorCount() {
    if (!g_externalBrightness) {
        return 0;
    }
    const std::vector<HMONITOR> monitors = DisplayMonitors();
    int total = 0;
    for (HMONITOR monitor : monitors) {
        // (Turned off meanwhile: no more calls over the cables.)
        if (!g_externalBrightness) {
            break;
        }
        DWORD count = 0;
        if (GetNumberOfPhysicalMonitorsFromHMONITOR(monitor, &count)) {
            total += (int)count;
        }
    }
    return total;
}

// The displays in use (Windows' display configuration).
std::vector<DISPLAYCONFIG_PATH_INFO> ActiveDisplayPaths() {
    UINT32 pathCount = 0;
    UINT32 modeCount = 0;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &pathCount,
                                    &modeCount) != ERROR_SUCCESS) {
        return {};
    }
    std::vector<DISPLAYCONFIG_PATH_INFO> paths(pathCount);
    std::vector<DISPLAYCONFIG_MODE_INFO> modes(modeCount);
    if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &pathCount, paths.data(),
                           &modeCount, modes.data(),
                           nullptr) != ERROR_SUCCESS) {
        return {};
    }
    paths.resize(pathCount);
    return paths;
}

// The display device a path shows ("\\.\DISPLAY1"), empty if unknown.
std::wstring DisplayPathDevice(const DISPLAYCONFIG_PATH_INFO& path) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME source{};
    source.header = {DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME, sizeof(source),
                     path.sourceInfo.adapterId, path.sourceInfo.id};
    return DisplayConfigGetDeviceInfo(&source.header) == ERROR_SUCCESS
               ? source.viewGdiDeviceName
               : L"";
}

// The monitors' names as Windows' display settings show them, each with
// the display device it shows ("\\.\DISPLAY1"; one per screen showing it).
std::vector<std::pair<std::wstring, std::wstring>> MonitorFriendlyNames() {
    std::vector<std::pair<std::wstring, std::wstring>> names;
    for (const auto& path : ActiveDisplayPaths()) {
        DISPLAYCONFIG_TARGET_DEVICE_NAME target{};
        target.header = {DISPLAYCONFIG_DEVICE_INFO_GET_TARGET_NAME,
                         sizeof(target), path.targetInfo.adapterId,
                         path.targetInfo.id};
        std::wstring device = DisplayPathDevice(path);
        if (!device.empty() &&
            DisplayConfigGetDeviceInfo(&target.header) == ERROR_SUCCESS &&
            target.monitorFriendlyDeviceName[0]) {
            names.push_back(
                {std::move(device), target.monitorFriendlyDeviceName});
        }
    }
    return names;
}

// Whether a display path shows the built-in screen (a laptop's).
bool IsBuiltInPath(const DISPLAYCONFIG_PATH_INFO& path) {
    const auto technology = path.targetInfo.outputTechnology;
    return technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_INTERNAL ||
           technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_DISPLAYPORT_EMBEDDED ||
           technology == DISPLAYCONFIG_OUTPUT_TECHNOLOGY_UDI_EMBEDDED;
}

// The built-in screen (a laptop's), or null. It has no DDC/CI: its
// brightness goes through WMI, as for Windows' own slider.
HMONITOR BuiltInScreen() {
    std::wstring device;
    for (const auto& path : ActiveDisplayPaths()) {
        if (IsBuiltInPath(path)) {
            device = DisplayPathDevice(path);
            break;
        }
    }
    if (device.empty()) {
        return nullptr;
    }
    for (HMONITOR monitor : DisplayMonitors()) {
        MONITORINFOEX info{};
        info.cbSize = sizeof(info);
        if (GetMonitorInfo(monitor, &info) &&
            _wcsicmp(info.szDevice, device.c_str()) == 0) {
            return monitor;
        }
    }
    return nullptr;
}

// A screen with HDR on: the panel's brightness (DDC/CI) no longer changes
// what the desktop looks like there, Windows' "SDR content brightness"
// (Settings > Display > HDR) does, so that is what its slider sets. It's read
// and set through the display configuration, like the monitors' names: not
// over the cable (no flicker), and for any external screen that has HDR on.
// The built-in screen keeps WMI, which is Windows' own brightness slider.

