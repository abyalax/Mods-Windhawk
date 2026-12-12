// ==WindhawkModCode==
// explorer_search_depth/hooks.hpp
// ==/WindhawkModCode==

#pragma once

#include "utils.hpp"

const int kDepthAllSubfolders = 2;

std::atomic<int> g_defaultDepth{1};
std::atomic<bool> g_onlyFs{true};
std::atomic<bool> g_debug{false};
std::atomic<bool> g_userChosen{false};
std::atomic<bool> g_overriddenDepth{false};

typedef UINT_PTR(WINAPI* Raw4_t)(UINT_PTR, UINT_PTR, UINT_PTR, UINT_PTR);

Raw4_t GetSearchDepthShell_Orig;
Raw4_t GetSearchDepthEF_Orig;

typedef long(WINAPI* CreateSearchOnAnyFolder_t)(void* self, IShellItem* item,
                                                const GUID* guid,
                                                const PROPERTYKEY* key, int depth,
                                                PIDLIST_ABSOLUTE* out);
CreateSearchOnAnyFolder_t CreateSearchOnAnyFolder_Orig;

typedef long(WINAPI* DepthCmdInvoke_t)(void* self, void* items, void* bindCtx);
DepthCmdInvoke_t DepthCmdInvoke_Orig;

static UINT_PTR GetSearchDepthCommon(const wchar_t* tag, Raw4_t orig, UINT_PTR a,
                                     UINT_PTR b, UINT_PTR c, UINT_PTR d) {
    UINT_PTR r = orig(a, b, c, d);

    int want = g_defaultDepth.load();
    if ((DWORD)r == 0 && !g_userChosen.load() && want != kDepthAllSubfolders) {
        DWORD v = 0;
        if (SafeRead((const void*)b, &v, sizeof(v)) &&
            (int)v == kDepthAllSubfolders) {
            *(volatile int*)b = want;
            g_overriddenDepth = true;
            DLOG(L"[%s] depth %d -> %d", tag, (int)v, want);
        }
    }
    return r;
}

static UINT_PTR WINAPI GetSearchDepthShell_Hook(UINT_PTR a, UINT_PTR b, UINT_PTR c,
                                                 UINT_PTR d) {
    return GetSearchDepthCommon(L"shell32!GetSearchDepth", GetSearchDepthShell_Orig,
                                a, b, c, d);
}

static UINT_PTR WINAPI GetSearchDepthEF_Hook(UINT_PTR a, UINT_PTR b, UINT_PTR c,
                                             UINT_PTR d) {
    return GetSearchDepthCommon(L"explorerframe!GetSearchDepth",
                                GetSearchDepthEF_Orig, a, b, c, d);
}

static long WINAPI CreateSearchOnAnyFolder_Hook(void* self, IShellItem* item,
                                                 const GUID* guid,
                                                 const PROPERTYKEY* key, int depth,
                                                 PIDLIST_ABSOLUTE* out) {
    int useDepth = depth;
    int want = g_defaultDepth.load();

    if (!g_userChosen.load() && want != kDepthAllSubfolders) {
        bool fs = !g_onlyFs.load() || IsFileSystemFolder(item);
        if (fs && depth == kDepthAllSubfolders) {
            useDepth = want;
        } else if (!fs && depth == want && g_overriddenDepth.load()) {
            useDepth = kDepthAllSubfolders;
        }
        if (useDepth != depth) {
            DLOG(L"[CreateSearchOnAnyFolder] depth %d -> %d (fileSystemFolder=%d)",
                 depth, useDepth, (int)fs);
        }
    }
    return CreateSearchOnAnyFolder_Orig(self, item, guid, key, useDepth, out);
}

static long WINAPI DepthCmdInvoke_Hook(void* self, void* items, void* bindCtx) {
    g_userChosen = true;
    DLOG(L"[CSearchDepthCommand::Invoke] user picked a depth, mod steps aside");
    return DepthCmdInvoke_Orig(self, items, bindCtx);
}
