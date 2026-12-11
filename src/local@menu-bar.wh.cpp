// ==WindhawkMod==
// @id              menu-bar
// @name            Menu Bar
// @description     An island at the top of the screen like the macOS menu bar and the iPhone's Dynamic Island (clock, control center, notifications, media, tray icons), and a macOS-like dock instead of the taskbar (or the Windows taskbar, transparent or as it is)
// @version         3.4.1
// @author          abyalaxx
// @github          https://github.com/abyalax/Mods-Windhawk
// @homepage        https://github.com/abyalax/Mods-Windhawk
// @donateUrl       https://github.com/abyalax
// @include         windhawk.exe
// @include         explorer.exe
// @compilerOptions -DWIN32_LEAN_AND_MEAN -lole32 -loleaut32 -lruntimeobject -lshell32 -ldwmapi -lcomctl32 -lgdi32 -lmsimg32 -ld2d1 -ldwrite -lwlanapi -luuid -lversion -lbthprops -ldxva2 -lshlwapi -lwinhttp -lwinmm -liphlpapi -lshcore -lcomdlg32 -limm32 -lsetupapi -lcfgmgr32 -luserenv -lbcrypt
// @license         GPL-3.0
// ==/WindhawkMod==

// Mac Island & Dock
// Copyright (C) 2026 caliberda (https://github.com/cesarkali)
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation, version 3 of the License. It is distributed in the
// hope that it will be useful, but WITHOUT ANY WARRANTY; without even the
// implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU General Public License for more details:
// https://www.gnu.org/licenses/gpl-3.0.html
//
// The code that reaches the taskbar's XAML tree is based on "Taskbar tray
// auto-hide (show on hover)" by m417z, published under the same license; that
// part keeps m417z's copyright.
//
// If you reuse this mod's code, or it inspired your work, credit to "Mac
// Island & Dock by caliberda" with a link to it would be appreciated (and to
// m417z's mod for the taskbar XAML code). This is a request, not a license
// condition.

#include "menu_bar/meta/readme.hpp"

#include "menu_bar/meta/settings.hpp"

#include "menu_bar/foundation/000_prelude.hpp"
#include "menu_bar/foundation/001_island_theme.hpp"
#include "menu_bar/taskbar/002_taskbar_and_island_theme.hpp"
#include "menu_bar/taskbar/003_taskbar.hpp"
#include "menu_bar/taskbar/004_taskbar.hpp"
#include "menu_bar/taskbar/005_taskbar.hpp"
#include "menu_bar/taskbar/006_taskbar.hpp"
#include "menu_bar/taskbar/007_taskbar.hpp"
#include "menu_bar/taskbar/008_tray.hpp"
#include "menu_bar/taskbar/009_taskbar.hpp"
#include "menu_bar/services/010_toast.hpp"
#include "menu_bar/services/011_toast.hpp"
#include "menu_bar/foundation/012_windows_utils.hpp"
#include "menu_bar/i18n/013_i18n_tables.hpp"
#include "menu_bar/i18n/014_i18n_tables.hpp"
#include "menu_bar/i18n/015_i18n_tables.hpp"
#include "menu_bar/i18n/016_i18n_tables.hpp"
#include "menu_bar/i18n/017_i18n_tables.hpp"
#include "menu_bar/i18n/018_i18n_tables.hpp"
#include "menu_bar/i18n/019_i18n_tables.hpp"
#include "menu_bar/i18n/020_release_notes.hpp"
#include "menu_bar/foundation/021_windows_utils.hpp"
#include "menu_bar/services/022_brightness.hpp"
#include "menu_bar/foundation/023_windows_utils.hpp"
#include "menu_bar/foundation/024_windows_utils.hpp"
#include "menu_bar/services/025_media.hpp"
#include "menu_bar/foundation/026_windows_utils.hpp"
#include "menu_bar/foundation/027_windows_utils.hpp"
#include "menu_bar/render/028_eyes.hpp"
#include "menu_bar/render/028_dragon_eyes.hpp"
#include "menu_bar/render/028_toothless_head_art.hpp"
#include "menu_bar/render/028_toothless_head.hpp"
#include "menu_bar/render/028_toothless_pet.hpp"
#include "menu_bar/render/029_text_edit.hpp"
#include "menu_bar/render/030_glass.hpp"
#include "menu_bar/panels/031_panel_base.hpp"
#include "menu_bar/foundation/032_windows_utils.hpp"
#include "menu_bar/panels/033_panel_base.hpp"
#include "menu_bar/panels/034_panel_base.hpp"
#include "menu_bar/panels/035_panel_base.hpp"
#include "menu_bar/panels/036_panel_base.hpp"
#include "menu_bar/services/037_calendar.hpp"
#include "menu_bar/render/038_icons.hpp"
#include "menu_bar/render/039_icons.hpp"
#include "menu_bar/services/040_calendar.hpp"
#include "menu_bar/services/041_calendar.hpp"
#include "menu_bar/services/042_calendar.hpp"
#include "menu_bar/services/043_komorebi.hpp"
#include "menu_bar/settings/044_settings.hpp"
#include "menu_bar/taskbar/045_tray.hpp"
#include "menu_bar/settings/046_settings.hpp"
#include "menu_bar/settings/047_settings.hpp"
#include "menu_bar/settings/048_settings.hpp"
#include "menu_bar/panels/049_control_panel.hpp"
#include "menu_bar/panels/050_notification_panel.hpp"
#include "menu_bar/foundation/051_windows_utils.hpp"
#include "menu_bar/services/052_media.hpp"
#include "menu_bar/panels/053_media_panel.hpp"
#include "menu_bar/services/054_power_and_windows_utils.hpp"
#include "menu_bar/services/055_power.hpp"
#include "menu_bar/services/056_usage.hpp"
#include "menu_bar/services/057_usage_and_shortcuts.hpp"
#include "menu_bar/panels/058_timer_tasks.hpp"
#include "menu_bar/services/059_commands.hpp"
#include "menu_bar/services/060_shortcuts.hpp"
#include "menu_bar/services/061_weather_and_lyrics.hpp"
#include "menu_bar/services/062_lyrics.hpp"
#include "menu_bar/services/063_weather.hpp"
#include "menu_bar/settings/064_settings.hpp"
#include "menu_bar/foundation/065_windows_utils.hpp"
#include "menu_bar/services/066_privacy.hpp"
#include "menu_bar/services/067_drives.hpp"
#include "menu_bar/services/068_recycle_bin.hpp"
#include "menu_bar/panels/069_timer_tasks.hpp"
#include "menu_bar/services/070_recycle_bin.hpp"
#include "menu_bar/services/071_ai_usage.hpp"
#include "menu_bar/services/072_usage.hpp"
#include "menu_bar/taskbar/073_tray.hpp"
#include "menu_bar/services/074_input_method.hpp"
#include "menu_bar/services/075_komorebi.hpp"
#include "menu_bar/foundation/076_windows_utils.hpp"
#include "menu_bar/services/077_desktops.hpp"
#include "menu_bar/services/078_folders.hpp"
#include "menu_bar/services/079_folders_and_taskbar.hpp"
#include "menu_bar/foundation/080_windows_utils.hpp"
#include "menu_bar/services/081_folders.hpp"
#include "menu_bar/foundation/082_windows_utils.hpp"
#include "menu_bar/services/083_folders.hpp"
#include "menu_bar/services/084_wallpaper.hpp"
#include "menu_bar/services/085_toast.hpp"
#include "menu_bar/foundation/086_windows_utils.hpp"
#include "menu_bar/island/087_island.hpp"
#include "menu_bar/foundation/088_windows_utils_and_control_panel.hpp"
#include "menu_bar/panels/089_control_panel.hpp"
#include "menu_bar/panels/090_control_panel.hpp"
#include "menu_bar/panels/091_control_panel_and_settings.hpp"
#include "menu_bar/panels/092_control_panel.hpp"
#include "menu_bar/panels/093_control_panel.hpp"
#include "menu_bar/panels/094_control_panel.hpp"
#include "menu_bar/panels/095_control_panel.hpp"
#include "menu_bar/panels/096_control_panel.hpp"
#include "menu_bar/panels/097_control_panel.hpp"
#include "menu_bar/panels/098_control_panel.hpp"
#include "menu_bar/panels/099_control_panel.hpp"
#include "menu_bar/services/100_toast.hpp"
#include "menu_bar/panels/101_notification_panel.hpp"
#include "menu_bar/panels/102_notification_panel.hpp"
#include "menu_bar/panels/103_media_panel.hpp"
#include "menu_bar/panels/104_media_panel.hpp"
#include "menu_bar/settings/105_settings.hpp"
#include "menu_bar/settings/106_profiles.hpp"
#include "menu_bar/island/107_island_and_profiles.hpp"
#include "menu_bar/island/108_island.hpp"
#include "menu_bar/island/109_island.hpp"
#include "menu_bar/island/110_island.hpp"
#include "menu_bar/island/111_island.hpp"
#include "menu_bar/island/112_island_and_shortcuts.hpp"
#include "menu_bar/island/113_island.hpp"
#include "menu_bar/island/114_island.hpp"
#include "menu_bar/island/115_island.hpp"
#include "menu_bar/island/116_island.hpp"
#include "menu_bar/island/117_island.hpp"
#include "menu_bar/island/118_island.hpp"
#include "menu_bar/island/119_island.hpp"
#include "menu_bar/island/120_island.hpp"
#include "menu_bar/island/121_island.hpp"
#include "menu_bar/island/122_island.hpp"
#include "menu_bar/island/123_island.hpp"
#include "menu_bar/foundation/124_windows_utils.hpp"
