// ==WindhawkModCode==
// explorer_search_depth/main.hpp
// ==/WindhawkModCode==

#include "hooks.hpp"
#include "settings.hpp"

static void HookModule(const wchar_t* name, const WindhawkUtils::SYMBOL_HOOK* hooks,
                       size_t count) {
    HMODULE mod = GetModuleHandleW(name);
    if (!mod) {
        mod = LoadLibraryW(name);
    }
    if (!mod) {
        Wh_Log(L"%s could not be loaded", name);
        return;
    }
    bool ok = WindhawkUtils::HookSymbols(mod, hooks, count);
    Wh_Log(L"%s hooks %s", name, ok ? L"installed" : L"FAILED");
}

static void LogIfMissing(const wchar_t* what, const void* original) {
    if (!original) {
        Wh_Log(L"  missing hook target: %s", what);
    }
}

BOOL Wh_ModInit() {
    Wh_Log(L"Explorer Search Depth 1.0.0 init");
    LoadSettings();

    {
        WindhawkUtils::SYMBOL_HOOK hooks[] = {
            {{L"private: long __cdecl CDefView::_CreateSearchOnAnyFolder(struct IShellItem *,struct _GUID,struct _tagpropertykey const &,enum SCOPE_ITEM_DEPTH,struct _ITEMIDLIST_ABSOLUTE * *)"},
             (void**)&CreateSearchOnAnyFolder_Orig,
             (void*)CreateSearchOnAnyFolder_Hook, true},
            {{L"GetSearchDepth"},
             (void**)&GetSearchDepthShell_Orig,
             (void*)GetSearchDepthShell_Hook, true},
        };
        HookModule(L"shell32.dll", hooks, ARRAYSIZE(hooks));
    }
    {
        WindhawkUtils::SYMBOL_HOOK hooks[] = {
            {{L"GetSearchDepth"},
             (void**)&GetSearchDepthEF_Orig, (void*)GetSearchDepthEF_Hook, true},
            {{L"public: virtual long __cdecl CSearchDepthCommand::Invoke(struct IShellItemArray *,struct IBindCtx *)"},
             (void**)&DepthCmdInvoke_Orig, (void*)DepthCmdInvoke_Hook, true},
        };
        HookModule(L"explorerframe.dll", hooks, ARRAYSIZE(hooks));
    }

    LogIfMissing(L"shell32!CDefView::_CreateSearchOnAnyFolder",
                 (const void*)CreateSearchOnAnyFolder_Orig);
    LogIfMissing(L"shell32!GetSearchDepth", (const void*)GetSearchDepthShell_Orig);
    LogIfMissing(L"explorerframe!GetSearchDepth",
                 (const void*)GetSearchDepthEF_Orig);
    LogIfMissing(L"explorerframe!CSearchDepthCommand::Invoke",
                 (const void*)DepthCmdInvoke_Orig);
    return TRUE;
}

void Wh_ModSettingsChanged() {
    LoadSettings();
}

void Wh_ModUninit() {}
