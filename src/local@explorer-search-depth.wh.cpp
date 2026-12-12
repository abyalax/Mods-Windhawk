// ==WindhawkMod==
// @id              explorer_search_depth
// @name            Explorer Search Depth
// @description     Overrides Explorer's internal search-depth value when constructing a search
// @version         1.0.0
// @author          abya
// @include         explorer.exe
// @compilerOptions -lole32 -lshell32 -luuid
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Explorer Search Depth

This mod injects an override into File Explorer's internal search-depth
pipeline. It changes the depth value used when Explorer constructs a search;
it does not change the current folder, redirect navigation, or modify the
search query.

## How it works

The mod hooks Explorer's internal search-depth functions:

* `GetSearchDepth(obj, int* depth)` exposes the depth through its second
  argument. The mod can replace the returned depth value before Explorer uses it.
* `CDefView::_CreateSearchOnAnyFolder(..., depth, ...)` receives the depth
  used to create the search. The mod applies the configured depth here as well.
* `CSearchDepthCommand::Invoke` detects when the user explicitly selects a
  depth from Explorer's Search options menu. After that selection, the mod
  leaves the user's choice alone for the rest of the Explorer session.

The observed `SCOPE_ITEM_DEPTH` values are:

* `1` = Current folder
* `2` = All subfolders

The **Default depth** setting controls which value is injected when Explorer
would otherwise use its default all-subfolders depth.

## Settings and behavior

* **Default depth**: `1` injects Current folder; `2` keeps All subfolders.
* **Only change searches that start in a real file system folder**: when enabled,
  the override is limited to paths such as `C:\\...` and `\\\\server\\share`.
  Locations such as Home, This PC, and Libraries are not intentionally limited.
* **Verbose logging**: logs depth overrides and hook status.
* Selecting a depth manually in the Search options menu disables the automatic
  override for that Explorer session.
* The setting is applied through Explorer's internal search-depth pipeline;
  it does not set or navigate to a current folder.

This mod depends on undocumented Explorer internals. A Windows update may
change the relevant symbols or behavior. If the mod stops working, enable
verbose logging and check which hooks are reported as missing.

To stop the mod, disable it in Windhawk or restart Explorer from Task Manager.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- defaultDepth: 1
  $name: Injected search depth
  $description: 1 = Current folder, 2 = All subfolders (keeps Explorer's default depth)
- onlyFileSystemFolders: true
  $name: Limit depth override to file system folders
- debugLog: false
  $name: Verbose logging
*/
// ==/WindhawkModSettings==

#include <windows.h>
#include <shlobj.h>
#include <windhawk_utils.h>

#include <atomic>

#include "explorer_search_depth/utils.hpp"
#include "explorer_search_depth/hooks.hpp"
#include "explorer_search_depth/settings.hpp"
#include "explorer_search_depth/main.hpp"
