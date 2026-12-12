// ==WindhawkModCode==
// explorer_search_depth/utils.hpp
// ==/WindhawkModCode==

#pragma once

extern std::atomic<bool> g_debug;

#define DLOG(...)                \
    do {                         \
        if (g_debug.load()) {    \
            Wh_Log(__VA_ARGS__); \
        }                        \
    } while (0)

static bool SafeRead(const void* p, void* out, SIZE_T size) {
    UINT_PTR v = (UINT_PTR)p;
    if (v < 0x10000) return false;
#ifdef _WIN64
    if (v > 0x00007FFFFFFFFFFFull) return false;
#endif
    SIZE_T n = 0;
    return ReadProcessMemory(GetCurrentProcess(), p, out, size, &n) && n == size;
}

static bool IsFileSystemFolder(IShellItem* item) {
    if (!item) return false;
    void* vt = nullptr;
    if (!SafeRead(item, &vt, sizeof(vt))) return false;
    PWSTR name = nullptr;
    bool result = false;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_DESKTOPABSOLUTEPARSING, &name)) &&
        name) {
        size_t len = wcslen(name);
        if (len >= 3 && iswalpha(name[0]) && name[1] == L':' && name[2] == L'\\') {
            result = true;  // C:\...
        } else if (len >= 3 && name[0] == L'\\' && name[1] == L'\\' &&
                   name[2] != L'?') {
            result = true;  // \\server\share
        }
        CoTaskMemFree(name);
    }
    return result;
}
