#pragma once
std::wstring ProfileValueName(int id) {
    return L"profile" + std::to_wstring(id);
}

// "profiles": an id and a name per line (tab-separated).
void LoadProfiles() {
    g_profiles.clear();
    const std::wstring value = GetWholeStringValue(L"profiles", 1024);
    for (PCWSTR line = value.c_str();
         *line && g_profiles.size() < kMaxProfiles;) {
        PCWSTR end = wcschr(line, L'\n');
        const std::wstring text =
            end ? std::wstring(line, end) : std::wstring(line);
        const size_t tab = text.find(L'\t');
        if (tab != std::wstring::npos && tab + 1 < text.size()) {
            const int id = _wtoi(text.c_str());
            if (id > 0) {
                g_profiles.push_back({id, text.substr(tab + 1)});
            }
        }
        if (!end) {
            break;
        }
        line = end + 1;
    }
    g_activeProfile = Wh_GetIntValue(L"profileActive", -1);
    g_autoProfileRulesRead = false;
}

void SaveProfiles() {
    std::wstring value;
    for (const auto& profile : g_profiles) {
        value += std::to_wstring(profile.id) + L"\t" + profile.name + L"\n";
    }
    SetStoredString(L"profiles", value.c_str());
    Wh_SetIntValue(L"profileActive", g_activeProfile);
}

// "Profile 1", or the first number not taken.
std::wstring NewProfileName() {
    for (int number = 1;; number++) {
        const std::wstring name =
            Tr(L"Profile ", L"Perfil ") + std::to_wstring(number);
        if (std::none_of(g_profiles.begin(), g_profiles.end(),
                         [&](const IslandProfile& profile) {
                             return profile.name == name;
                         })) {
            return name;
        }
    }
}

// A profile's settings as text, a line each: "i" or "s" (a number or a
// text), the value's name, "=", and the value (a text with its tabs, line
// breaks and backslashes escaped).
std::wstring EscapeProfileText(const std::wstring& text) {
    std::wstring escaped;
    for (WCHAR c : text) {
        escaped += c == L'\\'  ? L"\\\\"
                   : c == L'\n' ? L"\\n"
                   : c == L'\t' ? L"\\t"
                                : std::wstring(1, c);
    }
    return escaped;
}

std::wstring UnescapeProfileText(std::wstring_view text) {
    std::wstring plain;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'\\' && i + 1 < text.size()) {
            i++;
            plain += text[i] == L'n'   ? L'\n'
                     : text[i] == L't' ? L'\t'
                                       : text[i];
        } else {
            plain += text[i];
        }
    }
    return plain;
}

// The texts a profile keeps, and the room to read each.
struct ProfileText {
    PCWSTR name;
    size_t room;
};
constexpr ProfileText kProfileTexts[] = {
    {L"islandOrder", 64},    {L"monitorPlaces", 2048}, {L"appPlaces", 16384},
    {L"appPlacesFixed", 16384}, {L"appPlacesBar", 16384},
    {L"controls", 1024},     {L"islandMonitor", 64},   {L"islandNotchSides", 64},
    {L"trayPinned", 8192},   {L"trayOrder", 8192},     {L"trayAnchors", 8192},
    {L"islandIconFolder", 1024}, {L"islandIconFiles", kIconFilesRoom},
    {L"islandTextFont", 256},    {L"islandClockFont", 256},
    {L"islandPetName", 64},
    {L"islandPetSoundList", kPetSoundListRoom},
    {L"islandToothlessPetName", 64},
    {L"islandToothlessPetSoundList", kPetSoundListRoom},
};

// Everything the island's settings choose, the tray icons pinned and their
// places too (not its notifications, notes or tasks).
// `texts`: the texts kept (another monitor's profile), not the stored ones.
std::wstring CaptureProfile(
    const std::unordered_map<std::wstring, std::wstring>* texts = nullptr) {
    std::wstring data;
    auto number = [&](PCWSTR name, int value) {
        data += L"i" + std::wstring(name) + L"=" + std::to_wstring(value) +
                L"\n";
    };
    for (const auto& info : kIslandPrefs) {
        if (info.key) {
            number(info.key, GetIslandPref(info.pref));
        }
    }
    for (const LookNumber& look : kLookNumbers) {
        if (look.value != &g_trayListIcons) {
            number(look.key, *look.value);
        }
    }
    for (int i = 0; i < kCustomColors; i++) {
        number(kCustomColorKeys[i], g_customColors[i]);
    }
    number(L"trayListIsland", g_trayListIcons);
    number(L"animationsIsland", EncodeAnimations(g_animationChoice));
    number(L"placeX", (int)std::lround(g_islandPlace.x * 1000));
    number(L"placeY", (int)std::lround(g_islandPlace.y * 1000));
    for (const auto& text : kProfileTexts) {
        std::wstring kept = GetWholeStringValue(text.name, text.room);
        if (texts) {
            if (const auto it = texts->find(text.name); it != texts->end()) {
                kept = it->second;
            }
        }
        data += L"s" + std::wstring(text.name) + L"=" +
                EscapeProfileText(kept) + L"\n";
    }
    return data;
}

void ParseProfileLines(PCWSTR data,
                       std::unordered_map<std::wstring, int>* numbers,
                       std::unordered_map<std::wstring, std::wstring>* texts);

// A profile's text, whole (it grows with the tray icons' places).
std::wstring ReadProfileText(int id) {
    return GetWholeStringValue(ProfileValueName(id).c_str(), 64 * 1024);
}

// What the current island shows (another monitor's look, or the main
// settings), as profile `id`'s new text: its own texts kept (they're the
// main island's on the others), with the pill's order it shows.
std::wstring CaptureShownProfile(int id) {
    const std::wstring value = ReadProfileText(id);
    std::unordered_map<std::wstring, int> numbers;
    std::unordered_map<std::wstring, std::wstring> texts;
    ParseProfileLines(value.data(), &numbers, &texts);
    if (!OwnLookShown()) {
        return CaptureProfile();
    }
    texts[L"islandOrder"] = EncodePillOrder(g_pillOrder);
    std::wstring sides;
    for (uint8_t side : g_notchSides) {
        sides += (WCHAR)(L'0' + side);
    }
    texts[L"islandNotchSides"] = sides;
    texts[L"trayPinned"] = EncodeTrayKeys(g_trayPinned);
    texts[L"trayOrder"] = EncodeTrayKeys(g_trayOrder);
    texts[L"trayAnchors"] = EncodeTrayAnchors(g_trayAnchors);
    texts[L"islandIconFolder"] = g_iconFolder;
    texts[L"islandIconFiles"] = g_iconFiles.text;
    texts[L"islandTextFont"] = g_textFont;
    texts[L"islandClockFont"] = g_clockFont;
    texts[L"islandPetName"] = g_settings.islandPetName;
    texts[L"islandPetSoundList"] = g_settings.islandPetSoundList;
    texts[L"islandToothlessPetName"] = g_settings.islandToothlessPetName;
    texts[L"islandToothlessPetSoundList"] =
        g_settings.islandToothlessPetSoundList;
    return CaptureProfile(&texts);
}

int AddProfile(const std::wstring& name) {
    if (g_profiles.size() >= kMaxProfiles) {
        return -1;
    }
    // Another monitor's island: a copy of what it shows, used by it alone
    // from then on (the main island's profile in use stays).
    Island* monitor = g_island && !g_island->HasMainSettings()
                          ? g_island->SettingsIsland()
                          : nullptr;
    if (!monitor) {
        SaveActiveProfile();
    }
    // (Never one used before: a monitor unplugged when its profile was
    // deleted mustn't find another one under its id later.)
    int id = std::max(1, Wh_GetIntValue(L"profileNextId", 1));
    for (const auto& profile : g_profiles) {
        id = std::max(id, profile.id + 1);
    }
    Wh_SetIntValue(L"profileNextId", id + 1);
    SetStoredString(ProfileValueName(id).c_str(),
                    CaptureShownProfile(ChosenProfile()).c_str());
    g_profiles.push_back({id, name});
    if (monitor) {
        SaveProfiles();
        IslandScope scope(monitor);
        monitor->SetMonitorProfile(id);
        return id;
    }
    g_activeProfile = id;
    SaveProfiles();
    return id;
}

void ShowSavedProfile(int id, Island* from);

// Another monitor's island: what it shows now, saved in profile `id`, which
// it uses from then on (and every island with it shows).
void SaveShownInProfile(int id) {
    if (!g_island || g_island->HasMainSettings() || !ProfileExists(id)) {
        return;
    }
    Island* monitor = g_island->SettingsIsland();
    g_island->SaveOwnProfile();
    SetStoredString(ProfileValueName(id).c_str(),
                    CaptureShownProfile(id).c_str());
    {
        IslandScope scope(monitor);
        monitor->SetMonitorProfile(id);
    }
    ShowSavedProfile(id, monitor);
}

// The profile in use follows the settings: changed (see StoreProfileInt), it's
// saved a moment later, once for a batch of changes (a slider dragged), on
// the main island's window; not while a profile is being applied.
void SaveActiveProfileSoon() {
    if (g_applyingProfile || g_activeProfile < 0) {
        return;
    }
    if (Island* main = MainIsland()) {
        main->SaveProfileSoon();
    }
}

// Now (before another profile is applied, added or exported), if its
// settings changed since.
void SaveActiveProfile() {
    Island* main = MainIsland();
    if (main) {
        main->CancelProfileSave();
    }
    // (The main island's settings, whichever island is the current one.)
    IslandScope scope(main);
    if (g_activeProfile >= 0 && !g_applyingProfile &&
        ProfileChanged(g_activeProfile)) {
        UpdateProfile(g_activeProfile);
    }
}

// The main island's settings saved in profile `id`, now the one in use there
// (and shown by every other island with it).
void UpdateProfile(int id) {
    Island* main = MainIsland();
    IslandScope scope(main);
    for (const auto& profile : g_profiles) {
        if (profile.id == id) {
            SetStoredString(ProfileValueName(id).c_str(),
                            CaptureProfile().c_str());
            g_activeProfile = id;
            SaveProfiles();
            ShowSavedProfile(id, main);
            return;
        }
    }
}

// Without tabs and line breaks (they separate the list), trimmed; an empty
// name keeps the one it had.
void RenameProfile(int id, const std::wstring& name) {
    std::wstring clean;
    for (WCHAR c : name) {
        clean += c < 0x20 ? L' ' : c;
    }
    clean.erase(0, clean.find_first_not_of(L' '));
    clean.erase(clean.find_last_not_of(L' ') + 1);
    if (clean.size() > kMaxProfileName) {
        clean.resize(kMaxProfileName);
    }
    if (clean.empty()) {
        return;
    }
    for (auto& profile : g_profiles) {
        if (profile.id == id && profile.name != clean) {
            profile.name = clean;
            SaveProfiles();
            return;
        }
    }
}

void DeleteProfile(int id) {
    const size_t before = g_profiles.size();
    std::erase_if(g_profiles, [id](const IslandProfile& profile) {
        return profile.id == id;
    });
    if (g_profiles.size() == before) {
        return;
    }
    Wh_DeleteValue(ProfileValueName(id).c_str());
    if (g_activeProfile == id) {
        g_activeProfile = -1;
    }
    SaveProfiles();
    // The monitors that used it: the main island's settings again.
    ForEachIsland([id](Island& island) {
        if (!island.IsNotchSibling() && !island.IsMainIsland() &&
            island.MonitorProfile() == id) {
            island.SetMonitorProfile(-1);
        }
    });
}

// Reads a profile's lines (see CaptureProfile) into its numbers and texts;
// other lines are skipped.
void ParseProfileLines(PCWSTR data,
                       std::unordered_map<std::wstring, int>* numbers,
                       std::unordered_map<std::wstring, std::wstring>* texts) {
    for (PCWSTR line = data; *line;) {
        PCWSTR end = wcschr(line, L'\n');
        const std::wstring_view text =
            end ? std::wstring_view(line, end - line) : std::wstring_view(line);
        const size_t equals = text.find(L'=');
        if (text.size() > 1 && equals != std::wstring_view::npos) {
            const std::wstring name(text.substr(1, equals - 1));
            const std::wstring_view value = text.substr(equals + 1);
            if (text[0] == L'i') {
                (*numbers)[name] = _wtoi(std::wstring(value).c_str());
            } else if (text[0] == L's') {
                (*texts)[name] = UnescapeProfileText(value);
            }
        }
        if (!end) {
            break;
        }
        line = end + 1;
    }
}

// (Only what the profile keeps: options added since it was saved don't
// count.)
bool ProfileChanged(int id) {
    if (!ProfileExists(id)) {
        return false;
    }
    const std::wstring value = ReadProfileText(id);
    std::unordered_map<std::wstring, int> savedNumbers, numbers;
    std::unordered_map<std::wstring, std::wstring> savedTexts, texts;
    ParseProfileLines(value.data(), &savedNumbers, &savedTexts);
    ParseProfileLines(CaptureProfile().c_str(), &numbers, &texts);
    for (const auto& [name, number] : savedNumbers) {
        if (const auto it = numbers.find(name);
            it != numbers.end() && it->second != number) {
            return true;
        }
    }
    for (const auto& [name, text] : savedTexts) {
        if (const auto it = texts.find(name);
            it != texts.end() && it->second != text) {
            return true;
        }
    }
    return false;
}

// The look's texts read from what is stored: the icons' folder and pictures,
// the fonts, Faísca's name and her sounds.
void LoadLookTexts() {
    g_iconFolder = GetWholeStringValue(L"islandIconFolder", 1024);
    g_iconFiles = DecodeIconFiles(
        GetWholeStringValue(L"islandIconFiles", kIconFilesRoom));
    g_textFont = GetWholeStringValue(L"islandTextFont", 256);
    g_clockFont = GetWholeStringValue(L"islandClockFont", 256);
    g_settings.islandPetName = GetWholeStringValue(L"islandPetName", 64);
    g_settings.islandPetSoundList = GetWholeStringValue(
        L"islandPetSoundList", kPetSoundListRoom);
    g_settings.islandToothlessPetName =
        GetWholeStringValue(L"islandToothlessPetName", 64);
    g_settings.islandToothlessPetSoundList = GetWholeStringValue(
        L"islandToothlessPetSoundList", kPetSoundListRoom);
}

// Puts settings captured by CaptureProfile back: each option the way it's
// changed in the island's settings (with what each does when changed), then
// the order and the places read again.
bool ApplyProfileSettings(
    const std::unordered_map<std::wstring, int>& numbers,
    const std::unordered_map<std::wstring, std::wstring>& texts) {
    if (numbers.empty()) {
        return false;
    }
    g_applyingProfile = true;
    // The custom colors first: the theme (maybe them) comes after.
    for (int i = 0; i < kCustomColors; i++) {
        if (const auto it = numbers.find(kCustomColorKeys[i]);
            it != numbers.end() && it->second != g_customColors[i]) {
            g_customColors[i] = it->second & 0xFFFFFF;
            Wh_SetIntValue(kCustomColorKeys[i], g_customColors[i]);
            ApplyThemeIndex(true);
        }
    }
    // (Not the profiles' button: the one switching profiles stays.)
    for (const auto& info : kIslandPrefs) {
        if (!info.key || info.pref == IslandPref::Profiles) {
            continue;
        }
        if (const auto it = numbers.find(info.key);
            it != numbers.end() && GetIslandPref(info.pref) != it->second) {
            SetIslandPref(info.pref, it->second);
        }
    }
    for (const LookNumber& look : kLookNumbers) {
        if (const auto it = numbers.find(look.key); it != numbers.end()) {
            SetLookNumber(look.slider, it->second, true);
        }
    }
    // (A backup made before the texts' own size: they grew with the icons.)
    if (const auto it = numbers.find(L"islandIconSize");
        it != numbers.end() && !numbers.contains(L"islandTextSize")) {
        SetLookNumber(19, it->second, true);
    }
    if (const auto it = numbers.find(L"animationsIsland");
        it != numbers.end() &&
        it->second != EncodeAnimations(g_animationChoice)) {
        SetAnimationChoice(DecodeAnimations(it->second), true);
    }
    for (PCWSTR name : {L"placeX", L"placeY"}) {
        if (const auto it = numbers.find(name); it != numbers.end()) {
            Wh_SetIntValue(name, std::clamp(it->second, 0, 1000));
        }
    }
    for (const auto& text : kProfileTexts) {
        if (const auto it = texts.find(text.name); it != texts.end()) {
            SetStoredString(text.name, it->second.c_str());
        }
    }
    g_applyingProfile = false;
    LoadPillOrder();
    LoadNotchSides();
    LoadTrayArrangement();
    LoadPlaces();
    LoadLookTexts();
    g_iconLook++;
    if (const auto it = texts.find(L"islandMonitor"); it != texts.end()) {
        g_islandMonitor = it->second;
    }
    return true;
}

// Profile `id`'s values put in the main settings.
bool LoadProfileSettings(int id) {
    const std::wstring value = ReadProfileText(id);
    std::unordered_map<std::wstring, int> numbers;
    std::unordered_map<std::wstring, std::wstring> texts;
    ParseProfileLines(value.data(), &numbers, &texts);
    return ApplyProfileSettings(numbers, texts);
}

bool ApplyProfile(int id) {
    if (!ProfileExists(id)) {
        return false;
    }
    if (g_island && !g_island->HasMainSettings()) {
        g_island->SetMonitorProfile(id);
        return true;
    }
    // (The one in use keeps its last changes.)
    SaveActiveProfile();
    if (!LoadProfileSettings(id)) {
        return false;
    }
    g_activeProfile = id;
    SaveProfiles();
    if (g_island) {
        ForEachIsland([&](Island& island) { island.OnProfileApplied(); });
    }
    return true;
}

// Profile `id` just saved from island `from`: every other island with it
// shows it again, the main island's settings too if it's the one in use
// there.
void ShowSavedProfile(int id, Island* from) {
    // (Not the ones already gone, as the islands stop.)
    for (Island* island : std::vector<Island*>(g_islands)) {
        if (island != from && island->Window() && !island->IsMainIsland() &&
            island->MonitorProfile() == id) {
            IslandScope scope(island);
            island->ReloadLook();
        }
    }
    Island* main = MainIsland();
    if (main && main->Window() && from != main && g_activeProfile == id) {
        IslandScope scope(main);
        main->CancelProfileSave();
        if (LoadProfileSettings(id)) {
            ForEachIsland(&Island::OnProfileApplied);
        }
    }
}

// What a backup keeps besides the settings (CaptureProfile) and the
// profiles: the user's own notes, tasks, shortcuts and events, and a few
// choices made on the pill. Not passing states (unread apps, notifications
// seen, what the island turned on).
// A NEW VALUE STORED FOR THE USER GOES HERE (or in CaptureProfile), so it's
// backed up too.
struct BackupValue {
    PCWSTR name;
    // The room to read it, or 0 for a number (with its default).
    size_t room;
    int number;
    // Kept for each account (see UserValueName); in the file by its plain
    // name, so a backup goes to another account or computer.
    bool user = false;
};
constexpr BackupValue kBackupValues[] = {
    {L"notes", 512 * 1024},     {L"tasks", 256 * 1024},
    {L"shortcuts", 256 * 1024}, {L"events", 64 * 1024},
    {L"weatherPlace", 1024},    {L"weatherMyLocation", 0, 0},
    {L"updatesIgnored", 4096},  {L"profiles", 1024},
    {L"monitorProfiles", 2048}, {L"folderPins", 16 * 1024, 0, true},
    {L"wallpaperFolder", 1024}, {L"aiCustomFile", 1024, 0, true},
    {L"aiCustomList", 64 * 1024, 0, true}, {L"agendas", 32 * 1024},
    {L"profileActive", 0, -1},  {L"islandMinimized", 0, 0},
    {L"islandMinimizedNotch0", 0, 0}, {L"islandMinimizedNotch1", 0, 0},
    {L"islandMinimizedNotch2", 0, 0},
    {L"islandQuiet", 0, 0},     {L"notificationContent", 0, 1},
    {L"calendarToday", 0, 0},   {L"calendarTodayColor", 0, kTodayRed},
    {L"notifyScreens", 2048},   {L"notifyMainIsland", 0, 1},
    {L"folderLooks", 16 * 1024, 0, true}, {L"folderOrder", 0, 0, true},
    {L"islandMinimizeShortcut", 0, kDefaultMinimizeShortcut},
    {L"islandShortcut1", 0, 0},
    {L"islandShortcut2", 0, 0},
    {L"timerLength", 0, 5 * 60, true},
    {L"pomodoroFocus", 0, 25 * 60, true},
    {L"pomodoroBreak", 0, 5 * 60, true},
    {L"alarms", 4096, 0, true},
    {L"lyricsApps", kLyricsAppsRoom, 0, true},
    {L"vizApps", kLyricsAppsRoom, 0, true},
    {L"petMusicApps", kLyricsAppsRoom, 0, true},
    {L"toothlessPetMusicApps", kLyricsAppsRoom, 0, true},
    {L"commands", 1024 * 1024, 0, true},
    {L"autoProfiles", 8192},
    {kPetSinceKey, 0, 0},       {kPetRecordsKey, 4096},
    {kToothlessPetSinceKey, 0, 0}, {kToothlessPetRecordsKey, 4096},
};
constexpr WCHAR kBackupHeader[] = L"Mac Island & Dock backup";

// The settings' Logs page: the mod's version, Windows' build, the monitors,
// the island's settings (as a profile keeps them) and the last lines the
// island logged; copied or saved to a file the user picks.
std::wstring LogsText() {
    std::wstring text = L"Mac Island & Dock " WH_MOD_VERSION L"\r\n";
    WCHAR build[32] = L"";
    DWORD size = sizeof(build);
    DWORD update = 0;
    DWORD updateSize = sizeof(update);
    RegGetValue(HKEY_LOCAL_MACHINE,
                L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion",
                L"CurrentBuild", RRF_RT_REG_SZ, nullptr, build, &size);
    RegGetValue(HKEY_LOCAL_MACHINE,
                L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion", L"UBR",
                RRF_RT_REG_DWORD, nullptr, &update, &updateSize);
    text += L"Windows build " + std::wstring(build) + L"." +
            std::to_wstring(update) + L"\r\n";
    text += L"Monitors " + std::to_wstring(MonitorCount()) + L", islands " +
            std::to_wstring(OtherIslands().size() + 1) + L"\r\n\r\n";
    text += L"Settings\r\n";
    const std::wstring settings = CaptureProfile();
    for (WCHAR c : settings) {
        if (c == L'\n') {
            text += L'\r';
        }
        text += c;
    }
    text += L"\r\nLast lines logged\r\n" + KeptLogText();
    return text;
}

// Windhawk's own window (where the dock's options are), from the folder
// the island's process runs from (windhawk.exe on Windhawk 1.7.3; on 2.0,
// windhawk-mod.exe, with windhawk.exe beside it).
void OpenWindhawk() {
    WCHAR path[MAX_PATH];
    const DWORD length = GetModuleFileName(nullptr, path, ARRAYSIZE(path));
    if (!length || length >= ARRAYSIZE(path)) {
        return;
    }
    if (PWSTR name = wcsrchr(path, L'\\')) {
        *(name + 1) = 0;
    }
    if (wcscat_s(path, L"windhawk.exe") == 0) {
        ShellExecute(nullptr, L"open", path, nullptr, nullptr, SW_SHOWNORMAL);
    }
}

std::wstring CaptureBackup() {
    std::wstring data = std::wstring(kBackupHeader) + L"\n" + CaptureProfile();
    for (const auto& value : kBackupValues) {
        if (!value.room) {
            const int number = value.user
                                   ? GetUserIntValue(value.name, value.number,
                                                     true)
                                   : Wh_GetIntValue(value.name, value.number);
            data += L"i" + std::wstring(value.name) + L"=" +
                    std::to_wstring(number) + L"\n";
            continue;
        }
        data += L"s" + std::wstring(value.name) + L"=" +
                EscapeProfileText(
                    value.user ? GetWholeUserStringValue(value.name, value.room)
                               : GetWholeStringValue(value.name, value.room)) +
                L"\n";
    }
    for (const auto& profile : g_profiles) {
        data += L"s" + ProfileValueName(profile.id) + L"=" +
                EscapeProfileText(ReadProfileText(profile.id).c_str()) + L"\n";
    }
    return data;
}

bool RestoreBackup(const std::wstring& text) {
    if (!text.starts_with(kBackupHeader)) {
        return false;
    }
    std::unordered_map<std::wstring, int> numbers;
    std::unordered_map<std::wstring, std::wstring> texts;
    ParseProfileLines(text.c_str(), &numbers, &texts);
    // (A save of the profile in use still waiting would write the imported
    // settings over it as the island restarts.)
    if (Island* main = MainIsland()) {
        main->CancelProfileSave();
    }
    // The settings first (they're what a profile keeps).
    if (!ApplyProfileSettings(numbers, texts)) {
        return false;
    }
    for (const auto& value : kBackupValues) {
        if (!value.room) {
            if (const auto it = numbers.find(value.name); it != numbers.end()) {
                if (value.user) {
                    SetUserIntValue(value.name, it->second);
                } else {
                    Wh_SetIntValue(value.name, it->second);
                }
            }
        } else if (const auto it = texts.find(value.name); it != texts.end()) {
            if (value.user) {
                SetUserStringValue(value.name, it->second.c_str());
                // (Its own now, even empty: not seeded again.)
                Wh_SetIntValue(UserSeededName(value.name).c_str(), 1);
            } else {
                SetStoredString(value.name, it->second.c_str());
            }
        }
    }
    // The profiles here go; the backup's come (a backup without its list
    // of profiles keeps these).
    if (texts.contains(L"profiles")) {
        for (const auto& profile : g_profiles) {
            Wh_DeleteValue(ProfileValueName(profile.id).c_str());
        }
        LoadProfiles();
        for (const auto& profile : g_profiles) {
            const std::wstring name = ProfileValueName(profile.id);
            if (const auto it = texts.find(name); it != texts.end()) {
                SetStoredString(name.c_str(), it->second.c_str());
            }
        }
    }
    // Notes, tasks, the calendar's events, the alarms, the timer's lengths,
    // the lyrics' apps, Faísca's sounds: read again as the island starts
    // again.
    g_eventsLoaded = false;
    g_alarmsRead = false;
    g_timer.lengthsLoaded = false;
    for (AppSwitchList& switches : g_appSwitches) {
        switches.read = false;
    }
    std::fill(std::begin(g_petSoundsRead), std::end(g_petSoundsRead), false);
    LoadIgnoredUpdates();
    RestartIslandSoon();
    return true;
}

// The island's settings back to their defaults (#6164: "Reset" beside the
// backup, asked twice): every value a profile keeps (see CaptureProfile)
// deleted, so each reads its default again, with no profile in use. The
// notes, tasks, events, agendas, profiles, alarms and notifications stay.
void ResetIslandSettings() {
    if (Island* main = MainIsland()) {
        main->CancelProfileSave();
    }
    for (const auto& info : kIslandPrefs) {
        if (info.key) {
            Wh_DeleteValue(info.key);
        }
    }
    for (const LookNumber& look : kLookNumbers) {
        Wh_DeleteValue(look.key);
    }
    for (PCWSTR name : {L"animationsIsland", L"placeX", L"placeY"}) {
        Wh_DeleteValue(name);
    }
    for (int i = 0; i < kCustomColors; i++) {
        Wh_DeleteValue(kCustomColorKeys[i]);
    }
    for (const auto& text : kProfileTexts) {
        Wh_DeleteValue(text.name);
    }
    g_activeProfile = -1;
    SaveProfiles();
    LoadSettings();
    LoadPillOrder();
    RestartIslandSoon();
}

IslandLook CaptureLook() {
    IslandLook look{g_settings,
                    g_themeIndex,
                    g_theme,
                    g_themeTarget,
                    g_themeFrom,
                    g_themeChangeStart,
                    g_mediaButtonsInPill,
                    g_mediaTitleInPill,
                    g_bannerEnabled,
                    g_bannerWhenMinimized,
                    g_islandOpacity,
                    g_trayListIcons,
                    g_pillOrder,
                    g_customColors,
                    {}};
    std::copy(std::begin(g_notchSides), std::end(g_notchSides),
              look.notchSides.begin());
    look.trayPinned = g_trayPinned;
    look.trayOrder = g_trayOrder;
    look.trayAnchors = g_trayAnchors;
    look.iconFolder = g_iconFolder;
    look.iconFiles = g_iconFiles;
    look.textFont = g_textFont;
    look.clockFont = g_clockFont;
    return look;
}

void PutLook(const IslandLook& look) {
    g_settings = look.settings;
    g_themeIndex = look.themeIndex;
    g_theme = look.theme;
    g_themeTarget = look.themeTarget;
    g_themeFrom = look.themeFrom;
    g_themeChangeStart = look.themeChangeStart;
    g_mediaButtonsInPill = look.mediaButtons;
    g_mediaTitleInPill = look.mediaTitle;
    g_bannerEnabled = look.banner;
    g_bannerWhenMinimized = look.bannerMinimized;
    g_islandOpacity = look.opacity;
    g_trayListIcons = look.trayList;
    g_pillOrder = look.order;
    g_customColors = look.colors;
    std::copy(look.notchSides.begin(), look.notchSides.end(), g_notchSides);
    g_trayPinned = look.trayPinned;
    g_trayOrder = look.trayOrder;
    g_trayAnchors = look.trayAnchors;
    g_iconFolder = look.iconFolder;
    g_iconFiles = look.iconFiles;
    g_textFont = look.textFont;
    g_clockFont = look.clockFont;
}

// A look made again (from its profile) keeps the colors shown before it:
// still blending into the same ones, or blending from them into its own
// (made again, it would show them at once). Returns whether they blend.
bool KeepThemeBlend(const IslandLook& before, IslandLook& look) {
    auto same = [](const IslandTheme& a, const IslandTheme& b) {
        return std::equal(a.background, a.background + 3, b.background) &&
               std::equal(a.foreground, a.foreground + 3, b.foreground) &&
               std::equal(a.icon, a.icon + 3, b.icon) &&
               a.backgroundAlpha == b.backgroundAlpha && a.light == b.light &&
               std::equal(&a.neon[0][0], &a.neon[0][0] + 12, &b.neon[0][0]) &&
               a.realNeon == b.realNeon;
    };
    if (before.themeChangeStart && same(before.themeTarget, look.themeTarget)) {
        look.theme = before.theme;
        look.themeFrom = before.themeFrom;
        look.themeChangeStart = before.themeChangeStart;
        return true;
    }
    if (same(before.theme, look.themeTarget)) {
        return false;
    }
    look.theme = look.themeFrom = before.theme;
    look.themeChangeStart = NowSeconds();
    return true;
}

// An option's value put in memory only (not kept, nothing else done), for a
// monitor's look. The ones for all the islands at once (where they are,
// the animations, who handles the notifications) aren't a monitor's.
void SetIslandPrefValue(IslandPref pref, int value) {
    const bool on = value != 0;
    switch (pref) {
        case IslandPref::Bar:
            g_settings.islandBar = value == 1;
            g_settings.islandReserve = value == 2;
            break;
        case IslandPref::Theme:
            g_themeIndex = std::clamp(value, 0, (int)ThemeId::Count - 1);
            ApplyThemeIndex(false);
            break;
        case IslandPref::ViceColors:
        case IslandPref::ViceOwnColor:
        case IslandPref::ViceFlow:
        case IslandPref::ViceBlack:
        case IslandPref::ViceOwnBack:
        case IslandPref::VicePause:
            PutIslandPref(pref, value);
            ApplyThemeIndex(false);
            break;
        case IslandPref::MediaButtons:
            g_mediaButtonsInPill = on;
            break;
        case IslandPref::MediaTitle:
            g_mediaTitleInPill = on;
            break;
        case IslandPref::Banner:
            g_bannerEnabled = on;
            break;
        case IslandPref::BannerMinimized:
            g_bannerWhenMinimized = on;
            break;
        case IslandPref::ClockSeconds:
            g_settings.clockSeconds = on ? 1 : 0;
            break;
        case IslandPref::WindowColor:
            g_settings.islandWindowColor = on;
            // (The colors depend on it: a profile's look, put together option
            // by option, mustn't keep the colors made while it still had the
            // main island's choice.)
            ApplyThemeIndex(false);
            break;
        case IslandPref::HideWindowsBanners:
        case IslandPref::OwnNotifications:
        case IslandPref::Animations:
        case IslandPref::FollowMouse:
        case IslandPref::AllMonitors:
            break;
        // (The others are each monitor's own, GroupApps too: a profile's
        // value is its island's.)
        default:
            PutIslandPref(pref, value);
            break;
    }
}

// The main island's settings with a profile's put over them, in memory (the
// main settings are back in memory after); only the options the profile
// lacks are written into it.
IslandLook LookFromProfile(int id) {
    const IslandLook main = CaptureLook();
    const std::wstring value = ReadProfileText(id);
    std::unordered_map<std::wstring, int> numbers;
    std::unordered_map<std::wstring, std::wstring> texts;
    ParseProfileLines(value.data(), &numbers, &texts);
    // (The custom colors before the theme, which may be them.)
    for (int i = 0; i < kCustomColors; i++) {
        if (const auto it = numbers.find(kCustomColorKeys[i]);
            it != numbers.end()) {
            g_customColors[i] = it->second & 0xFFFFFF;
        }
    }
    // An option the profile doesn't have (saved before the option came):
    // what it shows now (the main island's) is written into it, so the main
    // island changing it later doesn't change this profile's monitor.
    std::wstring missing;
    for (const auto& info : kIslandPrefs) {
        if (!info.key || IsSharedPref(info.pref)) {
            continue;
        }
        if (const auto it = numbers.find(info.key); it != numbers.end()) {
            SetIslandPrefValue(info.pref, it->second);
        } else if (!value.empty()) {
            missing += L"i" + std::wstring(info.key) + L"=" +
                       std::to_wstring(GetIslandPref(info.pref)) + L"\n";
        }
    }
    if (!missing.empty()) {
        std::wstring text = value;
        if (text.back() != L'\n') {
            text += L'\n';
        }
        SetStoredString(ProfileValueName(id).c_str(),
                        (text + missing).c_str());
    }
    for (const LookNumber& look : kLookNumbers) {
        const IslandSlider& range = kIslandSliders[look.slider];
        if (const auto it = numbers.find(look.key); it != numbers.end()) {
            *look.value = std::clamp(it->second, range.min, range.max);
        } else if (look.value == &g_settings.islandTextSize &&
                   numbers.contains(L"islandIconSize")) {
            // (Saved before the texts' own size: they grew with the icons.)
            *look.value =
                std::clamp(g_settings.islandIconSize, range.min, range.max);
        }
    }
    if (const auto it = texts.find(L"islandOrder"); it != texts.end()) {
        if (std::vector<PillGroup> order = DecodePillOrder(it->second);
            !order.empty()) {
            g_pillOrder = std::move(order);
        }
    }
    if (const auto it = texts.find(L"islandNotchSides"); it != texts.end()) {
        for (size_t i = 0; i < kPillGroups; i++) {
            const WCHAR c = i < it->second.size() ? it->second[i] : 0;
            g_notchSides[i] = c >= L'0' && c <= L'2'
                                  ? (uint8_t)(c - L'0')
                                  : DefaultNotchSide((PillGroup)i);
        }
    }
    // (A profile saved before it kept them: the main look's.)
    if (const auto it = texts.find(L"trayPinned"); it != texts.end()) {
        g_trayPinned = DecodeTrayKeys(it->second);
    }
    if (const auto it = texts.find(L"trayOrder"); it != texts.end()) {
        g_trayOrder = DecodeTrayKeys(it->second);
    }
    if (const auto it = texts.find(L"trayAnchors"); it != texts.end()) {
        g_trayAnchors = DecodeTrayAnchors(it->second);
    }
    if (const auto it = texts.find(L"islandIconFolder"); it != texts.end()) {
        g_iconFolder = it->second;
    }
    if (const auto it = texts.find(L"islandIconFiles"); it != texts.end()) {
        g_iconFiles = DecodeIconFiles(it->second);
    }
    if (const auto it = texts.find(L"islandTextFont"); it != texts.end()) {
        g_textFont = it->second;
    }
    if (const auto it = texts.find(L"islandClockFont"); it != texts.end()) {
        g_clockFont = it->second;
    }
    if (const auto it = texts.find(L"islandPetName"); it != texts.end()) {
        g_settings.islandPetName = it->second;
    }
    if (const auto it = texts.find(L"islandPetSoundList");
        it != texts.end()) {
        g_settings.islandPetSoundList = it->second;
    }
    if (const auto it = texts.find(L"islandToothlessPetName");
        it != texts.end()) {
        g_settings.islandToothlessPetName = it->second;
    }
    if (const auto it = texts.find(L"islandToothlessPetSoundList");
        it != texts.end()) {
        g_settings.islandToothlessPetSoundList = it->second;
    }
    IslandLook look = CaptureLook();
    PutLook(main);
    return look;
}

// The islands chosen to show the notifications (see g_notifyScreens).
void LoadNotificationScreens() {
    g_notifyMain = Wh_GetIntValue(L"notifyMainIsland", 1) != 0;
    // (Kept under 1500 characters, see SetNotificationScreen: one read.)
    g_notifyScreens =
        SplitTextLines(GetStringValueIn(L"notifyScreens", 2048));
}

// An island chosen to show them or not: a monitor's by its device, the main
// one's with none.
void SetNotificationScreen(const std::wstring& device, bool on) {
    if (device.empty()) {
        g_notifyMain = on;
        Wh_SetIntValue(L"notifyMainIsland", on ? 1 : 0);
        return;
    }
    std::erase(g_notifyScreens, device);
    if (on) {
        g_notifyScreens.push_back(device);
    }
    std::wstring value;
    for (const auto& screen : g_notifyScreens) {
        if (value.size() + screen.size() < 1500) {
            value += screen + L"\n";
        }
    }
    SetStoredString(L"notifyScreens", value.c_str());
}

// Each monitor's own profile: "id\tdevice" lines.
int LoadMonitorProfile(const std::wstring& device) {
    const std::wstring value = GetWholeStringValue(L"monitorProfiles", 2048);
    for (const std::wstring& text : SplitTextLines(value)) {
        const size_t tab = text.find(L'\t');
        if (tab != std::wstring::npos && text.substr(tab + 1) == device) {
            const int id = _wtoi(text.c_str());
            return ProfileExists(id) ? id : -1;
        }
    }
    return -1;
}

void SaveMonitorProfile(const std::wstring& device, int id) {
    const std::wstring value = GetWholeStringValue(L"monitorProfiles", 2048);
    std::wstring kept;
    for (const std::wstring& text : SplitTextLines(value)) {
        const size_t tab = text.find(L'\t');
        if (tab != std::wstring::npos && text.substr(tab + 1) != device &&
            kept.size() < 1500) {
            kept += text + L"\n";
        }
    }
    if (id >= 0) {
        kept += std::to_wstring(id) + L"\t" + device + L"\n";
    }
    SetStoredString(L"monitorProfiles", kept.c_str());
}

void Island::SetMonitorProfile(int id) {
    // (A notch: its monitor's island's profile.)
    if (m_notchBase) {
        IslandScope scope(m_notchBase);
        m_notchBase->SetMonitorProfile(id);
        return;
    }
    if (m_main) {
        return;
    }
    // (Its own changes still waiting go in the profile it had, its notches'
    // too.)
    if (m_profileSavePending) {
        SaveOwnProfile();
    }
    for (Island* notch : m_notchSiblings) {
        if (notch->m_profileSavePending) {
            IslandScope scope(notch);
            notch->SaveOwnProfile();
        }
    }
    SaveMonitorProfile(m_ownDevice, id);
    m_profileId = id;
    // Its notches show it too.
    for (Island* notch : m_notchSiblings) {
        notch->m_profileId = id;
    }
    ReloadLook();
    for (Island* notch : m_notchSiblings) {
        IslandScope scope(notch);
        notch->ReloadLook();
    }
}

void Island::ReloadLook() {
    const bool grouped = g_settings.islandGroupApps;
    RefreshLook();
    // Another style (the pill, the fixed pill, the bar), or other notches:
    // they start again. (A notch beside its base keeps no strip: the base
    // does, see RegisterAppBar.)
    if (m_bar != g_settings.islandBar ||
        m_appBar != ((g_settings.islandBar || g_settings.islandReserve) &&
                     !m_notchBase) ||
        m_notchCount != NotchCountWanted()) {
        RestartIslandSoon();
        return;
    }
    // ("One icon per app" changed with its profile: its icons regroup now,
    // as when it's changed in the settings.)
    if (g_settings.islandGroupApps != grouped) {
        RegroupUnread();
    }
    OnOrderChanged();
    OnPlacesChanged();
    // (What it watches with this look, and the main island's watches for all
    // of them: see RefreshWatches.)
    OnPreferencesChanged();
    RunOnMain(&Island::RefreshWatches);
    UpdateClock();
    Render(true);
}

void Island::SaveOwnProfile(bool show) {
    CancelProfileSave();
    const int id = m_profileId;
    if (m_main || id < 0 || !ProfileExists(id)) {
        return;
    }
    {
        IslandScope scope(this);
        SetStoredString(ProfileValueName(id).c_str(),
                        CaptureShownProfile(id).c_str());
    }
    if (show) {
        ShowSavedProfile(id, this);
    }
}

void Island::RefreshLook() {
    g_windowsAccentColor = ReadWindowsAccentColor();
    if (m_main) {
        return;
    }
    // (Its own changes still waiting are kept first.)
    if (m_profileSavePending) {
        SaveOwnProfile();
    }
    // (The colors shown, to keep blending from them.)
    const bool shown = g_island == this || m_profileId >= 0;
    const IslandLook before = g_island == this ? CaptureLook() : m_look;
    // (Made from the main settings: those go in memory meanwhile.)
    const bool applied = m_lookApplied;
    if (applied) {
        PutLook(g_mainLook);
        m_lookApplied = false;
    }
    if (m_profileId >= 0 && !ProfileExists(m_profileId)) {
        // Its profile was deleted: the main settings again.
        m_profileId = -1;
        SaveMonitorProfile(m_ownDevice, -1);
    }
    if (m_profileId >= 0) {
        m_look = LookFromProfile(m_profileId);
        if (shown && KeepThemeBlend(before, m_look)) {
            StartAnimating();
        }
    }
    if ((applied || g_island == this) && m_profileId >= 0) {
        g_mainLook = CaptureLook();
        PutLook(m_look);
        m_lookApplied = true;
    }
}

void Island::OnProfileApplied() {
    // The bell moved to another notch, or the profile chose another monitor
    // while there's an island on each one (or notches, made on the chosen
    // one): they start again, as ChooseMonitor does (two islands would end
    // up on the same monitor otherwise).
    if (NotchBaseMoved() ||
        (m_main &&
         (g_settings.islandAllMonitors || NotchCountWanted() > 0) &&
         IslandMonitorsChanged())) {
        RestartIslandSoon();
        return;
    }
    m_control.ReloadControls();
    OnOrderChanged();
    OnPlacesChanged();
    OnMonitorChoiceChanged();
    OnPreferencesChanged();
}

void OpenIslandSettingsFromPanel() {
    if (g_island) {
        g_island->OpenSettingsWindow();
    }
}

////////////////////////////////////////////////////////////////////////////////
// The island.

////////////////////////////////////////////////////////////////////////////////
// The island is told when what it shows changes, instead of asking: the
// volume and the default output device (Core Audio), the network (the network
// list manager, and Wi-Fi's own notifications for its signal), the battery
// (power setting notifications) and "Do not disturb" (its WNF state, see
// IsDoNotDisturbOn). Each posts WM_APP_STATUS to the island's window, from
// whatever thread it comes on.

constexpr GUID kGUID_BatteryPercentageRemaining = {
    0xa7ad8041,
    0xb45a,
    0x4cae,
    {0x87, 0xa3, 0xee, 0xcb, 0xb4, 0x68, 0xa9, 0xe1}};
constexpr GUID kGUID_AcDcPowerSource = {
    0x5d3e9a59,
    0xe9d5,
    0x4b00,
    {0xa6, 0xbd, 0xff, 0x34, 0xff, 0x51, 0x65, 0x48}};
// GUID_POWER_SAVING_STATUS: Windows' energy saver (battery saver) on or off.
constexpr GUID kGUID_PowerSavingStatus = {
    0xe00958c0,
    0xc213,
    0x4ace,
    {0xac, 0x77, 0xfe, 0xcc, 0xed, 0x2e, 0xee, 0xa5}};
constexpr ULONGLONG kWnfQuietHoursState = 0x0D83063EA3BF1C75;

class StatusEvents final : public IAudioEndpointVolumeCallback,
                           public IMMNotificationClient,
                           public INetworkListManagerEvents {
   public:
    explicit StatusEvents(HWND hwnd) : m_hwnd(hwnd) {}

    // IUnknown (the three interfaces share it).
    IFACEMETHODIMP QueryInterface(REFIID riid, void** object) override {
        if (riid == IID_IUnknown ||
            riid == __uuidof(IAudioEndpointVolumeCallback)) {
            *object = static_cast<IAudioEndpointVolumeCallback*>(this);
        } else if (riid == __uuidof(IMMNotificationClient)) {
            *object = static_cast<IMMNotificationClient*>(this);
        } else if (riid == __uuidof(INetworkListManagerEvents)) {
            *object = static_cast<INetworkListManagerEvents*>(this);
        } else {
            *object = nullptr;
            return E_NOINTERFACE;
        }
        AddRef();
        return S_OK;
    }
    IFACEMETHODIMP_(ULONG) AddRef() override {
        return InterlockedIncrement(&m_refs);
    }
    IFACEMETHODIMP_(ULONG) Release() override {
        const ULONG refs = InterlockedDecrement(&m_refs);
        if (!refs) {
            delete this;
        }
        return refs;
    }

    // The volume or the mute changed.
    IFACEMETHODIMP OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA data) override {
        if (data && IsEqualGUID(data->guidEventContext, kMediaVolumeContext)) {
            const unsigned packed =
                (unsigned)std::lround(std::clamp(data->fMasterVolume, 0.0f, 1.0f) * 10000) |
                (data->bMuted ? 0x10000u : 0u);
            m_mediaVolume.store(packed);
            if (!m_mediaVolumePending.exchange(true)) {
                Post(kStatusMediaVolume);
            }
            return S_OK;
        }
        // (One waiting at a time: the handler reads the state then.)
        if (!m_volumePending.exchange(true)) {
            Post(kStatusVolume);
        }
        return S_OK;
    }

    // Another default output device, or one added or removed.
    IFACEMETHODIMP OnDefaultDeviceChanged(EDataFlow flow,
                                          ERole role,
                                          LPCWSTR) override {
        if (flow == eRender && role == eMultimedia) {
            Post(kStatusAudioDevice);
        }
        if (flow == eCapture && role == eConsole) {
            Post(kStatusMicrophoneDevice);
        }
        return S_OK;
    }
    IFACEMETHODIMP OnDeviceAdded(LPCWSTR) override { return S_OK; }
    IFACEMETHODIMP OnDeviceRemoved(LPCWSTR) override { return S_OK; }
    IFACEMETHODIMP OnDeviceStateChanged(LPCWSTR, DWORD) override {
        Post(kStatusAudioDevices);
        return S_OK;
    }
    IFACEMETHODIMP OnPropertyValueChanged(LPCWSTR,
                                          const PROPERTYKEY) override {
        return S_OK;
    }

    // Connected, disconnected, with or without internet.
    IFACEMETHODIMP ConnectivityChanged(NLM_CONNECTIVITY) override {
        Post(kStatusNetwork);
        return S_OK;
    }

    // From the island's thread before it closes its window.
    void Detach() { m_hwnd = nullptr; }
    unsigned TakeMediaVolume() {
        m_mediaVolumePending = false;
        return m_mediaVolume.load();
    }
    void TakeVolume() { m_volumePending = false; }

   private:
    std::atomic<unsigned> m_mediaVolume{0};
    std::atomic<bool> m_mediaVolumePending{false};
    std::atomic<bool> m_volumePending{false};
    void Post(StatusChange change) {
        if (HWND hwnd = m_hwnd) {
            PostMessage(hwnd, WM_APP_STATUS, change, 0);
        }
    }

    LONG m_refs = 1;
    std::atomic<HWND> m_hwnd;
};

// Wi-Fi: connected, disconnected, or its signal changed.
void WINAPI IslandWlanCallback(PWLAN_NOTIFICATION_DATA data, PVOID context) {
    const bool msm =
        data->NotificationSource == WLAN_NOTIFICATION_SOURCE_MSM &&
        (data->NotificationCode == wlan_notification_msm_signal_quality_change ||
         data->NotificationCode == wlan_notification_msm_associating ||
         data->NotificationCode == wlan_notification_msm_authenticating ||
         data->NotificationCode == wlan_notification_msm_connected ||
         data->NotificationCode == wlan_notification_msm_disconnected);
    const bool acm =
        data->NotificationSource == WLAN_NOTIFICATION_SOURCE_ACM &&
        (data->NotificationCode == wlan_notification_acm_connection_start ||
         data->NotificationCode == wlan_notification_acm_connection_complete ||
         data->NotificationCode ==
             wlan_notification_acm_connection_attempt_fail ||
         data->NotificationCode == wlan_notification_acm_disconnected);
    if (msm || acm) {
        // (The signal comes with its change: the network isn't read again
        // for it, see Island::QueryNetwork.)
        LPARAM told = kWifiConnectionChanged;
        if (msm &&
            data->NotificationCode ==
                wlan_notification_msm_signal_quality_change &&
            data->pData && data->dwDataSize >= sizeof(ULONG)) {
            told = kWifiSignalTold |
                   (LPARAM)std::min<ULONG>(*(const ULONG*)data->pData, 100);
        }
        PostMessage((HWND)context, WM_APP_STATUS, kStatusNetwork, told);
    }
}

// The connected Wi-Fi network from its connection profile, which Windows
// gives without the location (its WLAN API refuses the name and the signal
// then, see Island::QueryNetwork). Read on a thread, since the calls wait on
// another process: one at a time for every island, and asked again while
// it runs (the connection changed), it reads once more.
struct WifiProfile {
    GUID adapter{};
    std::wstring name;
    int signal = -1;
};
SRWLOCK g_wifiProfileLock = SRWLOCK_INIT;
WifiProfile g_wifiProfile;
std::atomic<bool> g_wifiProfileRunning;
std::atomic<bool> g_wifiProfileAsked;
HANDLE g_wifiProfileThread = nullptr;

// A profile's signal bars (0-5) as the 0-100 signal the glyphs go by.
int SignalFromBars(int bars) {
    return std::clamp(bars, 0, 5) * 20;
}

// The Wi-Fi network `adapter` is connected to: its name (the SSID) and
// signal, or false if there is none. Another adapter's network counts only
// if it's the one connected.
bool ReadWifiProfile(const GUID& adapter, std::wstring* name, int* signal) {
    namespace connectivity = winrt::Windows::Networking::Connectivity;
    name->clear();
    *signal = -1;
    try {
        for (const auto& profile :
             connectivity::NetworkInformation::GetConnectionProfiles()) {
            if (!profile.IsWlanConnectionProfile() ||
                profile.GetNetworkConnectivityLevel() ==
                    connectivity::NetworkConnectivityLevel::None) {
                continue;
            }
            const auto network = profile.NetworkAdapter();
            const winrt::guid id =
                network ? network.NetworkAdapterId() : winrt::guid{};
            const bool mine = IsEqualGUID(id, adapter);
            if (!mine && !name->empty()) {
                continue;
            }
            // (The SSID itself; the profile's name is the fallback.)
            const auto details = profile.WlanConnectionProfileDetails();
            winrt::hstring text =
                details ? details.GetConnectedSsid() : winrt::hstring{};
            if (text.empty()) {
                text = profile.ProfileName();
            }
            name->assign(text.c_str(), std::min<size_t>(text.size(), 63));
            const auto bars = profile.GetSignalBars();
            *signal = bars ? SignalFromBars(bars.Value()) : -1;
            if (mine) {
                break;
            }
        }
    } catch (winrt::hresult_error const& e) {
        IslandLog(L"The Wi-Fi profile couldn't be read: %08X",
                  (unsigned)e.code());
        name->clear();
        *signal = -1;
    }
    return !name->empty();
}

DWORD WINAPI WifiProfileThreadProc(LPVOID) {
    winrt::init_apartment(winrt::apartment_type::multi_threaded);
    for (;;) {
        g_wifiProfileAsked = false;
        AcquireSRWLockShared(&g_wifiProfileLock);
        const GUID adapter = g_wifiProfile.adapter;
        ReleaseSRWLockShared(&g_wifiProfileLock);
        std::wstring name;
        int signal = -1;
        ReadWifiProfile(adapter, &name, &signal);
        AcquireSRWLockExclusive(&g_wifiProfileLock);
        g_wifiProfile.name = std::move(name);
        g_wifiProfile.signal = signal;
        ReleaseSRWLockExclusive(&g_wifiProfileLock);
        if (HWND island = g_islandWnd) {
            PostMessage(island, WM_APP_STATUS, kStatusNetwork,
                        kWifiProfileRead);
        }
        g_wifiProfileRunning = false;
        // Asked again meanwhile: once more (not when the mod is leaving).
        if (!g_wifiProfileAsked || g_unloading ||
            g_wifiProfileRunning.exchange(true)) {
            break;
        }
    }
    winrt::uninit_apartment();
    return 0;
}

// Reads the connected network of `adapter` from its profile (on a thread).
void StartWifiProfileRead(const GUID& adapter) {
    if (g_unloading) {
        return;
    }
    AcquireSRWLockExclusive(&g_wifiProfileLock);
    g_wifiProfile.adapter = adapter;
    ReleaseSRWLockExclusive(&g_wifiProfileLock);
    g_wifiProfileAsked = true;
    if (g_wifiProfileRunning.exchange(true)) {
        return;
    }
    // (The last one is past its loop, leaving: waited for before its handle
    // goes, so none is left running unseen.)
    if (g_wifiProfileThread) {
        WaitForSingleObject(g_wifiProfileThread, 1000);
        CloseHandle(g_wifiProfileThread);
    }
    g_wifiProfileThread =
        CreateThread(nullptr, 0, WifiProfileThreadProc, nullptr, 0, nullptr);
    if (!g_wifiProfileThread) {
        g_wifiProfileRunning = false;
    }
}

// Waits for the read (a few calls to another process: for a while at most).
void StopWifiProfileRead() {
    if (g_wifiProfileThread) {
        WaitForSingleObject(g_wifiProfileThread, 5000);
        CloseHandle(g_wifiProfileThread);
        g_wifiProfileThread = nullptr;
    }
}

// A connected network whose name the WLAN API refused (no location): the
// profile's name and signal, as last read.
void UseWifiProfile(NetworkInfo* info) {
    if (!info->wifi || !info->wifiName.empty()) {
        return;
    }
    AcquireSRWLockShared(&g_wifiProfileLock);
    info->wifiName = g_wifiProfile.name;
    info->signal = g_wifiProfile.signal;
    ReleaseSRWLockShared(&g_wifiProfileLock);
}

// "Do not disturb" switched (on any thread).
LONG NTAPI IslandDndCallback(ULONGLONG, ULONG, void*, void*, const void*,
                             ULONG) {
    if (HWND island = g_islandWnd) {
        PostMessage(island, WM_APP_STATUS, kStatusDoNotDisturb, 0);
    }
    return 0;
}

void Island::StartStatusWatch() {
    // A notch without the bell: told by the one with it (see WM_APP_STATUS).
    if (m_notchBase) {
        m_microphoneGlyph = MicrophoneGlyph();
        return;
    }
    m_statusEvents = new StatusEvents(m_hwnd);

    // The volume, the microphone, and the default devices changing.
    if (m_devices) {
        m_devices->RegisterEndpointNotificationCallback(m_statusEvents);
        WatchVolume();
        WatchMicrophone();
        m_microphoneGlyph = MicrophoneGlyph();
    }

    // The network.
    winrt::com_ptr<IConnectionPointContainer> container;
    if (m_network &&
        SUCCEEDED(m_network->QueryInterface(
            __uuidof(IConnectionPointContainer), container.put_void())) &&
        SUCCEEDED(container->FindConnectionPoint(
            __uuidof(INetworkListManagerEvents), m_networkPoint.put())) &&
        FAILED(m_networkPoint->Advise(
            static_cast<INetworkListManagerEvents*>(m_statusEvents),
            &m_networkCookie))) {
        m_networkPoint = nullptr;
        m_networkCookie = 0;
    }
    // (Without the location Windows refuses the signal's notices; the
    // connections' alone it gives.)
    if (m_wlan &&
        (WlanRegisterNotification(
             m_wlan,
             WLAN_NOTIFICATION_SOURCE_MSM | WLAN_NOTIFICATION_SOURCE_ACM, TRUE,
             IslandWlanCallback, m_hwnd, nullptr, nullptr) == ERROR_SUCCESS ||
         WlanRegisterNotification(m_wlan, WLAN_NOTIFICATION_SOURCE_ACM, TRUE,
                                  IslandWlanCallback, m_hwnd, nullptr,
                                  nullptr) == ERROR_SUCCESS)) {
        m_wlanWatched = true;
    }

    // The battery, if there's one.
    if (!BatteryGlyph().empty()) {
        m_powerNotifications[0] = RegisterPowerSettingNotification(
            m_hwnd, &kGUID_BatteryPercentageRemaining,
            DEVICE_NOTIFY_WINDOW_HANDLE);
        m_powerNotifications[1] = RegisterPowerSettingNotification(
            m_hwnd, &kGUID_AcDcPowerSource, DEVICE_NOTIFY_WINDOW_HANDLE);
    }
    // The energy saver (which the Liquid Glass gives way to), told at once.
    m_powerNotifications[2] = RegisterPowerSettingNotification(
        m_hwnd, &kGUID_PowerSavingStatus, DEVICE_NOTIFY_WINDOW_HANDLE);

    // "Do not disturb": the main island's only (the callback tells it,
    // and it tells every island, see StatusToEveryIsland).
    using Subscribe_t = LONG(NTAPI*)(void**, ULONGLONG, ULONG, void*, void*,
                                     const void*, ULONG, ULONG);
    using Query_t = LONG(NTAPI*)(const ULONGLONG*, const void*, const void*,
                                 ULONG*, void*, ULONG*);
    HMODULE ntdll = GetModuleHandle(L"ntdll.dll");
    auto subscribe = (Subscribe_t)GetProcAddress(
        ntdll, "RtlSubscribeWnfStateChangeNotification");
    auto query = (Query_t)GetProcAddress(ntdll, "NtQueryWnfStateData");
    if (m_main && subscribe && query) {
        ULONG changeStamp = 0;
        BYTE buffer[16];
        ULONG size = sizeof(buffer);
        query(&kWnfQuietHoursState, nullptr, nullptr, &changeStamp, buffer,
              &size);
        if (subscribe(&m_dndSubscription, kWnfQuietHoursState, changeStamp,
                      (void*)IslandDndCallback, nullptr, nullptr, 0, 0) < 0) {
            m_dndSubscription = nullptr;
        }
    }
}

// The default output device's volume (again when the device changes).
void Island::WatchVolume() {
    if (!m_statusEvents) {
        return;
    }
    if (m_watchedVolume) {
        m_watchedVolume->UnregisterControlChangeNotify(m_statusEvents);
        m_watchedVolume = nullptr;
    }
    if (auto volume = GetVolume(nullptr);
        volume && SUCCEEDED(volume->RegisterControlChangeNotify(m_statusEvents))) {
        m_watchedVolume = volume;
    }
}

void Island::StopStatusWatch() {
    if (m_dndSubscription) {
        using Unsubscribe_t = LONG(NTAPI*)(void*);
        if (auto unsubscribe = (Unsubscribe_t)GetProcAddress(
                GetModuleHandle(L"ntdll.dll"),
                "RtlUnsubscribeWnfStateChangeNotification")) {
            unsubscribe(m_dndSubscription);
        }
        m_dndSubscription = nullptr;
    }
    for (HPOWERNOTIFY& notification : m_powerNotifications) {
        if (notification) {
            UnregisterPowerSettingNotification(notification);
            notification = nullptr;
        }
    }
    if (m_wlanWatched && m_wlan) {
        WlanRegisterNotification(m_wlan, WLAN_NOTIFICATION_SOURCE_NONE, TRUE,
                                 nullptr, nullptr, nullptr, nullptr);
        m_wlanWatched = false;
    }
    if (m_networkPoint) {
        m_networkPoint->Unadvise(m_networkCookie);
        m_networkPoint = nullptr;
        m_networkCookie = 0;
    }
    if (!m_statusEvents) {
        return;
    }
    if (m_watchedVolume) {
        m_watchedVolume->UnregisterControlChangeNotify(m_statusEvents);
        m_watchedVolume = nullptr;
    }
    if (m_watchedMicrophone) {
        m_watchedMicrophone->UnregisterControlChangeNotify(m_statusEvents);
        m_watchedMicrophone = nullptr;
    }
    if (m_devices) {
        m_devices->UnregisterEndpointNotificationCallback(m_statusEvents);
    }
    m_statusEvents->Detach();
    m_statusEvents->Release();
    m_statusEvents = nullptr;
}

// What's playing, as the pill shows it: its title, or its app's name.
std::wstring Island::MediaTitleText() const {
    return m_mediaShown.title.empty() ? m_mediaAppName : m_mediaShown.title;
}

// Whether the line sung now shows in the song title's place (its option,
// the title shown on the pill: on any of its notches, the line's item on
// another one steps aside too), rather than as its own item; between lines
// the title comes back.
bool Island::LyricsInTitle() const {
    return g_settings.islandLyrics && g_settings.islandLyricsInTitle &&
           !m_lyricsLine.empty() && !m_vertical &&
           MediaPartWanted(kAppMediaTitle);
}

// #7105: whether the pill's title already shows the line sung now (the
// option's swap, or a player that writes the line in its own title): the
// lyrics item then steps aside instead of showing it twice.
bool SameLyricsLine(const std::wstring& a, const std::wstring& b) {
    auto trimmed = [](const std::wstring& text) {
        const size_t first = text.find_first_not_of(L" \t");
        const size_t last = text.find_last_not_of(L" \t");
        return first == std::wstring::npos
                   ? std::wstring()
                   : text.substr(first, last - first + 1);
    };
    const std::wstring x = trimmed(a);
    const std::wstring y = trimmed(b);
    return !x.empty() && x.size() == y.size() &&
           CompareStringOrdinal(x.c_str(), (int)x.size(), y.c_str(),
                                (int)y.size(), TRUE) == CSTR_EQUAL;
}

bool Island::LyricsLineInTitle() const {
    return LyricsInTitle() ||
           (m_mediaTitleRoom > 0.001 &&
            (SameLyricsLine(m_mediaTitleShown, m_lyricsLine) ||
             SameLyricsLine(MediaTitleText(), m_lyricsLine)));
}

// The cover of what's playing, decoded once per cover.
ID2D1Bitmap* Island::MediaCover() {
    // (VLC 3 tells no cover: its icon, sharp, in its place.)
    if (m_mediaShown.fromTitle && m_mediaShown.thumbnail.empty()) {
        if (m_mediaCoverSerial != m_mediaShown.thumbnailSerial) {
            m_mediaCoverSerial = m_mediaShown.thumbnailSerial;
            m_mediaCover = nullptr;
            m_mediaCoverRgb = -1;
        }
        return GetAppBitmap(m_mediaShown.appId);
    }
    if (m_mediaCoverSerial == m_mediaShown.thumbnailSerial) {
        return m_mediaCover.get();
    }
    m_mediaCoverSerial = m_mediaShown.thumbnailSerial;
    if (m_mediaCover && m_mediaTitleRoom > 0.01 && m_mediaAmount > 0.01) {
        m_mediaCoverBefore = m_mediaCover;
        m_mediaCoverSwap = 1;
        m_mediaCoverSwapVelocity = 0;
        StartAnimating();
    }
    m_mediaCover = nullptr;
    m_mediaCoverRgb = -1;
    if (m_mediaShown.thumbnail.empty() || !m_wic || !m_canvas.target) {
        return nullptr;
    }
    winrt::com_ptr<IStream> stream;
    stream.attach(SHCreateMemStream(m_mediaShown.thumbnail.data(),
                                    (UINT)m_mediaShown.thumbnail.size()));
    winrt::com_ptr<IWICBitmapDecoder> decoder;
    winrt::com_ptr<IWICBitmapFrameDecode> frame;
    winrt::com_ptr<IWICFormatConverter> converter;
    if (stream &&
        SUCCEEDED(m_wic->CreateDecoderFromStream(
            stream.get(), nullptr, WICDecodeMetadataCacheOnLoad,
            decoder.put())) &&
        SUCCEEDED(decoder->GetFrame(0, frame.put())) &&
        SUCCEEDED(m_wic->CreateFormatConverter(converter.put())) &&
        SUCCEEDED(converter->Initialize(
            frame.get(), GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone, nullptr, 0,
            WICBitmapPaletteTypeMedianCut))) {
        m_canvas.target->CreateBitmapFromWicBitmap(converter.get(), nullptr,
                                                   m_mediaCover.put());
        // (As bright as it goes, its hue kept: a dark cover's bars still
        // show on the pill.)
        const D2D1_COLOR_F color = AverageColor(m_wic.get(), converter.get());
        const float most = std::max({color.r, color.g, color.b});
        if (color.a > 0 && most > 0.02f) {
            m_mediaCoverRgb = (int)std::lround(color.r / most * 255) << 16 |
                              (int)std::lround(color.g / most * 255) << 8 |
                              (int)std::lround(color.b / most * 255);
        }
    }
    return m_mediaCover.get();
}

// The playing song's cover's color on the island drawn now (see
// kVisualizerCover), -1 without a cover.
int MediaCoverRgb() {
    if (!g_island) {
        return -1;
    }
    g_island->MediaCover();
    return g_island->m_mediaCoverRgb;
}

// Whether the strip told for the monitor `told` is told again for it at
// `now`: its size or place changed since (another resolution, like a
// game's 4:3 and back), and the work area read with the old one would keep
// the Bar under its own strip (see ReservedInsets). Not without a monitor
// (gone).
bool AppBarMonitorChanged(const RECT& told, const RECT& now) {
    return !IsRectEmpty(&now) && !EqualRect(&told, &now);
}

