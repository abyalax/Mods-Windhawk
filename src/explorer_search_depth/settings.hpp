// ==WindhawkModCode==
// explorer_search_depth/settings.hpp
// ==/WindhawkModCode==

#include "hooks.hpp"

static void LoadSettings() {
    int depth = Wh_GetIntSetting(L"defaultDepth");
    if (depth != 1 && depth != 2) {
        depth = 1;
    }
    g_defaultDepth = depth;
    g_onlyFs = Wh_GetIntSetting(L"onlyFileSystemFolders") != 0;
    g_debug = Wh_GetIntSetting(L"debugLog") != 0;
}
