#pragma once
// Muted or not, as the default one is: every microphone plugged in (an app
// may record from another one than the default, like a webcam's while a
// headset is the default). Some apps record a muted microphone anyway (they
// take its sound before Windows mutes it): muted, its level goes to 0 too,
// while the island runs, and back to what it was when it's unmuted or the
// island stops (still muted then). One muted on purpose before is
// left alone (and stays muted).
void Island::ToggleMicrophone() {
    const int muted = MicrophoneMuted();
    if (muted < 0 || !m_devices) {
        return;
    }
    if (muted) {
        RestoreMicrophoneLevels(m_devices.get(), true, true);
        // (The default ones too, if they were muted elsewhere.)
        for (const auto& microphone : GetMicrophones()) {
            microphone->SetMute(FALSE, nullptr);
        }
        OnVolumeChanged();
        return;
    }
    std::vector<ActiveMicrophone> microphones;
    if (!ActiveMicrophones(m_devices.get(), &microphones)) {
        return;
    }
    auto& levels = MicrophoneLevels();
    for (const ActiveMicrophone& microphone : microphones) {
        IAudioEndpointVolume* volume = microphone.volume.get();
        const std::wstring& deviceId = microphone.id;
        BOOL wasMuted = FALSE;
        if (FAILED(volume->GetMute(&wasMuted)) || wasMuted) {
            continue;
        }
        // Its level (never a 0 over one kept from before).
        float level = 0;
        volume->GetMasterVolumeLevelScalar(&level);
        auto it = MicrophoneLevelOf(levels, deviceId);
        const int kept = level >= 0.0005f ? (int)std::lround(level * 1000)
                         : it != levels.end() ? it->second
                                              : -1;
        if (it == levels.end()) {
            if (levels.size() >= 32) {
                levels.erase(levels.begin());
            }
            levels.push_back({deviceId, kept});
        } else {
            it->second = kept;
        }
        volume->SetMute(TRUE, nullptr);
        volume->SetMasterVolumeLevelScalar(0, nullptr);
    }
    SaveMicrophoneLevels();
    OnVolumeChanged();
}

// From the microphone already watched (the default one), not looked up
// again on every change.
std::wstring Island::MicrophoneGlyph() {
    winrt::com_ptr<IAudioEndpointVolume> microphone = m_watchedMicrophone;
    // (A notch without the bell watches none: the default one, read now.)
    if (!microphone && !m_statusEvents) {
        const auto microphones = GetMicrophones();
        if (!microphones.empty()) {
            microphone = microphones.front();
        }
    }
    BOOL muted = FALSE;
    if (!microphone || FAILED(microphone->GetMute(&muted))) {
        return {};
    }
    return {muted ? (WCHAR)0xF781 : (WCHAR)0xE720};
}

void Island::WatchMicrophone() {
    if (!m_statusEvents) {
        return;
    }
    if (m_watchedMicrophone) {
        m_watchedMicrophone->UnregisterControlChangeNotify(m_statusEvents);
        m_watchedMicrophone = nullptr;
    }
    const auto microphones = GetMicrophones();
    if (!microphones.empty() &&
        SUCCEEDED(
            microphones[0]->RegisterControlChangeNotify(m_statusEvents))) {
        m_watchedMicrophone = microphones[0];
    }
}

NetworkInfo Island::QueryNetwork() {
    NetworkInfo info;
    NLM_CONNECTIVITY connectivity;
    if (m_network && SUCCEEDED(m_network->GetConnectivity(&connectivity))) {
        info.internet = connectivity & (NLM_CONNECTIVITY_IPV4_INTERNET |
                                        NLM_CONNECTIVITY_IPV6_INTERNET);
        info.connected = connectivity != NLM_CONNECTIVITY_DISCONNECTED;
    }
    // The physical adapters (cable, Wi-Fi, mobile broadband): with some and
    // none of them connected, nothing is (whatever virtual adapters say).
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) == NO_ERROR && table) {
        bool any = false;
        bool up = false;
        for (ULONG i = 0; i < table->NumEntries; i++) {
            const MIB_IF_ROW2& row = table->Table[i];
            if (!row.InterfaceAndOperStatusFlags.HardwareInterface ||
                row.InterfaceAndOperStatusFlags.FilterInterface ||
                (row.Type != IF_TYPE_ETHERNET_CSMACD &&
                 row.Type != IF_TYPE_IEEE80211 && row.Type != 243 &&
                 row.Type != 244)) {
                continue;
            }
            any = true;
            if (row.OperStatus == IfOperStatusUp &&
                row.MediaConnectState == MediaConnectStateConnected) {
                up = true;
                if (row.Type == IF_TYPE_IEEE80211) {
                    info.wifiAdapterUp = true;
                } else if (row.Type == IF_TYPE_ETHERNET_CSMACD) {
                    info.cableUp = true;
                }
            }
        }
        FreeMibTable(table);
        // (A physical adapter connected: virtual ones, VPNs and Hyper-V's
        // switch, stay connected without any, so the network list manager
        // alone can't tell a cable pulled out.)
        const bool physical = up || !any;
        if (!physical && !info.internet) {
            info.connected = false;
        }
    }

    // A connected Wi-Fi network shows its name and signal.
    PWLAN_INTERFACE_INFO_LIST interfaces = nullptr;
    if (m_wlan && WlanEnumInterfaces(m_wlan, nullptr, &interfaces) ==
                      ERROR_SUCCESS) {
        for (DWORD i = 0; i < interfaces->dwNumberOfItems && !info.wifi; i++) {
            const auto& adapter = interfaces->InterfaceInfo[i];
            if (adapter.isState == wlan_interface_state_associating ||
                adapter.isState == wlan_interface_state_discovering ||
                adapter.isState == wlan_interface_state_authenticating) {
                info.wifiConnecting = true;
            }
            if (adapter.isState != wlan_interface_state_connected) {
                continue;
            }
            info.wifi = true;
            // Read again only for another adapter, after a connection's
            // change, or after kWifiReadSeconds: on newer Windows 11 builds
            // each read counts as using the location (its icon in the tray).
            const double now = NowSeconds();
            if (m_wifiReadAt > 0 && now - m_wifiReadAt < kWifiReadSeconds &&
                IsEqualGUID(m_wifiReadInterface, adapter.InterfaceGuid)) {
                info.wifiName = m_wifiName;
                info.signal = m_wifiSignal;
                continue;
            }
            m_wifiReadInterface = adapter.InterfaceGuid;
            m_wifiReadAt = now;
            m_wifiName.clear();
            m_wifiSignal = -1;
            DWORD size = 0;
            PWLAN_CONNECTION_ATTRIBUTES attributes = nullptr;
            const DWORD queried =
                WlanQueryInterface(m_wlan, &adapter.InterfaceGuid,
                                   wlan_intf_opcode_current_connection, nullptr,
                                   &size, (PVOID*)&attributes, nullptr);
            // Refused without the location: the profile's name stands in.
            m_wifiDenied = queried == ERROR_ACCESS_DENIED;
            if (m_wifiDenied) {
                StartWifiProfileRead(adapter.InterfaceGuid);
            }
            // (Once per answer: this runs on every network change.)
            static DWORD loggedQuery = ERROR_SUCCESS;
            if (queried != loggedQuery) {
                loggedQuery = queried;
                if (queried != ERROR_SUCCESS) {
                    IslandLog(L"The Wi-Fi network couldn't be read: 0x%08X",
                           queried);
                }
            }
            if (queried == ERROR_SUCCESS) {
                info.signal =
                    attributes->wlanAssociationAttributes.wlanSignalQuality;
                const auto& ssid = attributes->wlanAssociationAttributes.dot11Ssid;
                WCHAR name[64] = L"";
                MultiByteToWideChar(CP_UTF8, 0, (LPCCH)ssid.ucSSID,
                                    (int)std::min<ULONG>(ssid.uSSIDLength, 32),
                                    name, ARRAYSIZE(name) - 1);
                info.wifiName = name;
                m_wifiName = name;
                m_wifiSignal = info.signal;
                WlanFreeMemory(attributes);
            }
        }
        WlanFreeMemory(interfaces);
    }
    if (m_wifiDenied) {
        UseWifiProfile(&info);
    }
    // (Off Wi-Fi: read at once when it connects.)
    if (!info.wifi) {
        m_wifiReadAt = 0;
    }
    // The WLAN API can say no Wi-Fi is connected while its adapter is (no
    // cable plugged in, #6361): the adapter table decides then (no name,
    // full bars).
    const bool wifiByTable = !info.wifi && info.wifiAdapterUp && !info.cableUp;
    static bool loggedTable = false;
    if (wifiByTable != loggedTable) {
        loggedTable = wifiByTable;
        if (wifiByTable) {
            IslandLog(L"Wi-Fi taken from the adapter table (WLAN: %s)",
                   m_wlan ? L"not connected" : L"not open");
        }
    }
    info.wifi = info.wifi || wifiByTable;
    return info;
}

// The network's state (see NetState), and its glyph.
std::wstring Island::NetworkGlyph() {
    const NetworkInfo info = QueryNetwork();
    const double now = NowSeconds();
    const NetState before = m_netState;
    // Connected without internet right after being off (or connecting):
    // Windows is still checking for it.
    if (!info.connected || info.internet) {
        m_netLocalSince = 0;
    } else if (!m_netLocalSince && (before == NetState::Off ||
                                    before == NetState::Connecting)) {
        m_netLocalSince = now;
    }
    // Connected again from nothing: "connecting" shows a moment at least,
    // even when the internet is there at once (not at the start).
    if (info.internet && before == NetState::Off && !m_networkGlyph.empty()) {
        m_netShowConnectingUntil = now + 1.4;
    }
    NetState state;
    if (info.internet && now >= m_netShowConnectingUntil) {
        state = NetState::Online;
    } else if (info.internet) {
        state = NetState::Connecting;
    } else if (info.wifiConnecting ||
               (m_netLocalSince &&
                now - m_netLocalSince < kNetworkCheckSeconds)) {
        state = NetState::Connecting;
    } else {
        state = info.connected ? NetState::NoInternet : NetState::Off;
    }
    if (state == NetState::Connecting) {
        if (!m_netConnectingSince) {
            m_netConnectingSince = now;
        } else if (now - m_netConnectingSince > kNetworkConnectingMax) {
            state = info.connected ? NetState::NoInternet : NetState::Off;
        }
    } else {
        m_netConnectingSince = 0;
    }
    m_netWifi = info.wifi || (info.wifiConnecting && !info.connected);
    m_netBars = info.signal >= 0 ? std::clamp(info.signal / 25, 0, 3) : 3;
    m_netState = state;
    switch (state) {
        case NetState::Online:
            return {m_netWifi ? kGlyphWifi[m_netBars] : kGlyphEthernet};
        case NetState::Connecting:
            // (Drawn moving, see DrawNetwork.)
            return {m_netWifi ? kGlyphWifi[3] : kGlyphEthernet, L'~'};
        case NetState::NoInternet:
            return {m_netWifi ? kGlyphWifiWarning[m_netBars]
                              : kGlyphEthernetWarning};
        default:
            return {kGlyphNoInternet};
    }
}

// The network's state now: its glyph (changing smoothly), checked again
// every second while connecting, and what waited for the internet once it
// comes.
void Island::UpdateNetwork() {
    const NetState before = m_netState;
    SetNetworkGlyph(NetworkGlyph());
    if (m_hwnd) {
        if (m_netState == NetState::Connecting) {
            SetTimer(m_hwnd, kNetworkTimerId, 1000, nullptr);
            SetTimer(m_hwnd, kNetworkFrameTimerId, kNetworkFrameMs, nullptr);
        } else {
            KillTimer(m_hwnd, kNetworkTimerId);
            KillTimer(m_hwnd, kNetworkFrameTimerId);
        }
    }
    if (m_netState == NetState::Online && before != NetState::Online) {
        OnInternetBack();
    }
    PetNetworkStep();
}

void Island::SetNetworkGlyph(std::wstring glyph) {
    if (glyph == m_networkGlyph) {
        return;
    }
    // The one before fades out as the new one grows in (not at the start).
    if (!m_networkGlyph.empty()) {
        m_networkFrom = m_networkGlyph;
        m_networkSwap = 1;
        m_networkSwapVelocity = 0;
        StartAnimating();
    }
    m_networkGlyph = std::move(glyph);
}

// The internet came (after the island started, or back after it went):
// the weather, if it's old or failed.
void Island::OnInternetBack() {
    if (!m_hwnd || !m_main || !AnyWeatherWanted()) {
        return;
    }
    const WeatherData weather = GetWeather();
    if (!weather.valid || m_weatherRetries > 0 ||
        NowSeconds() - weather.fetchedAt > 10 * 60) {
        KillTimer(m_hwnd, kWeatherRetryTimerId);
        StartWeather({});
    }
}

// The network's glyph on the pill (Wi-Fi's button): connecting moves
// (Wi-Fi's bars filling one after another over a faint full one, or the
// cable pulsing), and a change fades the glyph before out while the new one
// grows in.
void Island::DrawNetwork(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush,
                         const IslandSlot& slot,
                         float opacity) {
    IDWriteTextFormat* format = m_iconFormat.get();
    if (!format) {
        return;
    }
    const D2D1_POINT_2F center{(slot.rect.left + slot.rect.right) / 2,
                               (slot.rect.top + slot.rect.bottom) / 2};
    const float full = std::round(kIslandIconSlot * IconScale());
    const D2D1_RECT_F rect{center.x - full / 2, slot.rect.top,
                           center.x + full / 2, slot.rect.bottom};
    auto drawGlyph = [&](const std::wstring& text, float alpha, float size) {
        if (text.empty() || alpha <= 0.004f) {
            return;
        }
        const float scale = std::max(size, 0.0f);
        target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale, center));
        if (text.size() > 1 && text[1] == L'~') {
            const double now = NowSeconds();
            if (text[0] == kGlyphEthernet) {
                // The cable, pulsing.
                const float pulse =
                    0.35f + 0.65f * (0.5f + 0.5f * (float)std::cos(now * 4.2));
                brush->SetColor(FgIcon(0.95f * alpha * pulse));
                DrawGlyph(target, &kGlyphEthernet, 1, format, rect, brush);
            } else {
                // Wi-Fi: a faint full one, its bars filling one after another.
                brush->SetColor(FgIcon(0.25f * alpha));
                DrawGlyph(target, &kGlyphWifi[3], 1, format, rect, brush);
                const int bar = (int)(now / 0.32) % 4;
                brush->SetColor(FgIcon(0.95f * alpha));
                DrawGlyph(target, &kGlyphWifi[bar], 1, format, rect, brush);
            }
        } else {
            brush->SetColor(FgIcon(0.95f * alpha));
            DrawGlyph(target, text.c_str(), 1, format, rect, brush);
        }
        target->SetTransform(D2D1::Matrix3x2F::Identity());
    };
    const float shown = std::max(slot.scale, 0.0f);
    const float swap = (float)std::clamp(m_networkSwap, 0.0, 1.0);
    const float alpha = opacity * std::clamp(slot.scale, 0.0f, 1.0f);
    // The one before fades and shrinks a little as the new one grows in.
    const float grow = 1 - swap;
    if (swap > 0.001f) {
        drawGlyph(m_networkFrom, alpha * swap * swap,
                  shown * (0.8f + 0.2f * swap));
    }
    drawGlyph(m_networkGlyph, alpha * (1 - swap * swap),
              shown * (0.8f + 0.2f * grow));
}

// (`volume`: the default output's, read once by the caller; null: none.)
std::wstring Island::VolumeGlyph(IAudioEndpointVolume* volume) {
    float level = 0;
    BOOL muted = FALSE;
    if (!volume || FAILED(volume->GetMasterVolumeLevelScalar(&level)) ||
        FAILED(volume->GetMute(&muted))) {
        return {};
    }
    if (muted) {
        return {kGlyphMute};
    }
    if (level <= 0.001f) {
        return {kGlyphVolume[0]};
    }
    return {kGlyphVolume[std::clamp((int)(level * 3) + 1, 1, 3)]};
}

void Island::OnDoNotDisturbChanged() {
    UpdateStatus();
    Render();
}

// Win+N and Win+A for the island (options): Windows' own shortcuts, so
// only a low-level keyboard hook can take them first; the minimize
// shortcut's keys too (any app may use them). It's on only while one of
// them is chosen or new keys are being recorded, on a thread of its own
// that does nothing else (it only looks at the keys and posts to the
// island). The key's press and release are kept from the app in front, and
// with Win or Alt a key nothing uses (0xFF) goes in between, so the Windows
// key (or Alt) let go alone doesn't open Start (or the menu bar), as
// PowerToys does.
constexpr UINT WM_APP_SHORTCUT = WM_APP + 83;
// The ones chosen (bit 0 Win+N, bit 1 Win+A, bit 2 the minimize shortcut,
// see g_minimizeShortcut; bit 3 Caps Lock told, see islandCapsLock; bit 4 the
// one letting clicks through, see g_clickThroughShortcut; bit 5 some command
// has keys, see g_commandShortcuts; bit 6 Num Lock told, see
// islandNumLock; bit 7 the one opening the apps launcher, see
// g_launcherShortcut), read by the hook.
std::atomic<int> g_shortcutKeys;
HANDLE g_shortcutThread;
DWORD g_shortcutThreadId;

// The keys of the commands that have some (UserCommand::shortcut, the first
// kMaxCommandShortcuts; 0 for a place left), read by the hook.
std::atomic<int> g_commandShortcuts[kMaxCommandShortcuts];

// The place of the command with this key and the modifiers held now (-1: any
// modifiers), or -1.
int CommandShortcutSlot(DWORD vk, int held = -1) {
    for (int slot = 0; slot < kMaxCommandShortcuts; slot++) {
        const int combo = g_commandShortcuts[slot].load();
        if (combo && (DWORD)(combo & 0xFF) == vk &&
            (held < 0 || combo >> 8 == held)) {
            return slot;
        }
    }
    return -1;
}

// The keys taken by the hook (Win+N's, Win+A's, the minimize shortcut's,
// one recorded, the click-through shortcut's, then one for each command's,
// then the launcher shortcut's), until let go (the hook's thread only).
DWORD g_shortcutTaken[6 + kMaxCommandShortcuts];

// Win, Ctrl, Alt and Shift as they're held now (kShortcutWin...): every key
// before this one counted, nothing remembered here, so a Win let go where
// the hook doesn't see it, like on the lock screen, can't stay "held".
int HeldShortcutModifiers() {
    auto held = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
    return (held(VK_LWIN) || held(VK_RWIN) ? kShortcutWin : 0) |
           (held(VK_CONTROL) ? kShortcutCtrl : 0) |
           (held(VK_MENU) ? kShortcutAlt : 0) |
           (held(VK_SHIFT) ? kShortcutShift : 0);
}

void PressUnusedKey() {
    INPUT dummy[2]{};
    dummy[0].type = dummy[1].type = INPUT_KEYBOARD;
    dummy[0].ki.wVk = dummy[1].ki.wVk = 0xFF;
    dummy[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, dummy, sizeof(INPUT));
}

// The bit of g_shortcutKeys a lock key's bubble is told by (0: not one).
int LockKeyBit(DWORD vk) {
    return vk == VK_CAPITAL ? 8 : vk == VK_NUMLOCK ? 64 : 0;
}

// The programs showing Windows' own panels (the quick settings, the
// notification center), by the version of Windows.
constexpr std::initializer_list<PCWSTR> kWindowsPanelPrograms = {
    L"ShellExperienceHost.exe", L"ShellHost.exe"};

// Whether one of Windows' own panels is in front: they take the focus
// (a banner never does), so the hook's thread can tell by the window.
bool WindowsPanelInFront() {
    const HWND front = GetForegroundWindow();
    DWORD processId = 0;
    int cloaked = 0;
    return front && IsWindowVisible(front) &&
           SUCCEEDED(DwmGetWindowAttribute(front, DWMWA_CLOAKED, &cloaked,
                                           sizeof(cloaked))) &&
           !cloaked && GetWindowThreadProcessId(front, &processId) &&
           ProcessIsOneOf(processId, kWindowsPanelPrograms);
}

LRESULT CALLBACK ShortcutKeyProc(int code, WPARAM wParam, LPARAM lParam) {
    if (code != HC_ACTION) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    const auto* key = (const KBDLLHOOKSTRUCT*)lParam;
    if (key->flags & LLKHF_INJECTED) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    const bool down = wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
    // Caps Lock or Num Lock let go: the island says how it is now (the key
    // goes on).
    const int lockBit = LockKeyBit(key->vkCode);
    if (!down && lockBit && (g_shortcutKeys.load() & lockBit)) {
        if (HWND island = g_islandWnd) {
            PostMessage(island, WM_APP_SHORTCUT, 3, (LPARAM)key->vkCode);
        }
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    // A key taken: its repeats and its release too, until it's let go (the
    // app in front never sees it held).
    for (DWORD& taken : g_shortcutTaken) {
        if (taken && taken == key->vkCode) {
            if (!down) {
                taken = 0;
            }
            return 1;
        }
    }
    if (!down || IsModifierKey(key->vkCode)) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    const int keys = g_shortcutKeys.load();
    const int minimize = g_minimizeShortcut.load();
    const int clickThrough = g_clickThroughShortcut.load();
    const int launcher = g_launcherShortcut.load();
    // (The modifiers read only for a key that may be a shortcut's: every key
    // typed comes here.)
    if (!g_shortcutRecording && !((keys & 1) && key->vkCode == 'N') &&
        !((keys & 2) && key->vkCode == 'A') &&
        !((keys & 4) && key->vkCode == (DWORD)(minimize & 0xFF)) &&
        !((keys & 16) && clickThrough &&
          key->vkCode == (DWORD)(clickThrough & 0xFF)) &&
        !((keys & 128) && launcher &&
          key->vkCode == (DWORD)(launcher & 0xFF)) &&
        !((keys & 32) && CommandShortcutSlot(key->vkCode) >= 0)) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    const int held = HeldShortcutModifiers();
    // Recording: Escape alone cancels; any other key goes to the settings
    // (recorded with Win, Ctrl or Alt; without, they say it needs one and
    // wait for another). Another window in front (the settings left): it
    // stops, and the keys go there as usual.
    if (g_shortcutRecording) {
        const HWND recorder = g_shortcutRecorder;
        if (!recorder || GetAncestor(GetForegroundWindow(), GA_ROOT) !=
                             GetAncestor(recorder, GA_ROOT)) {
            g_shortcutRecording = false;
            if (recorder) {
                PostMessage(recorder, WM_APP_SHORTCUT_RECORDED, 0, -1);
            }
            return CallNextHookEx(nullptr, code, wParam, lParam);
        }
        const bool escape = key->vkCode == VK_ESCAPE && !held;
        if (escape || (held & (kShortcutWin | kShortcutCtrl | kShortcutAlt))) {
            g_shortcutRecording = false;
        }
        g_shortcutTaken[3] = key->vkCode;
        if (held & (kShortcutWin | kShortcutAlt)) {
            PressUnusedKey();
        }
        PostMessage(recorder, WM_APP_SHORTCUT_RECORDED, 0,
                    escape ? -1 : held << 8 | (int)key->vkCode);
        return 1;
    }
    const int which =
        (keys & 1) && held == kShortcutWin && key->vkCode == 'N'   ? 0
        : (keys & 2) && held == kShortcutWin && key->vkCode == 'A' ? 1
        : (keys & 4) && held == minimize >> 8 &&
                key->vkCode == (DWORD)(minimize & 0xFF)
            ? 2
        : (keys & 16) && clickThrough && held == clickThrough >> 8 &&
                key->vkCode == (DWORD)(clickThrough & 0xFF)
            ? 4
        : (keys & 128) && launcher && held == launcher >> 8 &&
                key->vkCode == (DWORD)(launcher & 0xFF)
            ? 6
            : -1;
    // (Or a command's: told with its keys.)
    const int commandSlot =
        which < 0 && (keys & 32) ? CommandShortcutSlot(key->vkCode, held) : -1;
    // Windows' own quick settings or notification center open (#7226): the
    // keys go to it, which closes it; the island's would open over it.
    if ((which == 0 || which == 1) && WindowsPanelInFront()) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    if (which < 0 && commandSlot < 0) {
        return CallNextHookEx(nullptr, code, wParam, lParam);
    }
    g_shortcutTaken[which == 6  ? 5 + kMaxCommandShortcuts
                    : which < 0 ? 5 + commandSlot
                                : which] = key->vkCode;
    if (held & (kShortcutWin | kShortcutAlt)) {
        PressUnusedKey();
    }
    if (HWND island = g_islandWnd) {
        if (which >= 0) {
            PostMessage(island, WM_APP_SHORTCUT, which, 0);
        } else {
            PostMessage(island, WM_APP_SHORTCUT, 5,
                        g_commandShortcuts[commandSlot].load());
        }
    }
    return 1;
}

DWORD WINAPI ShortcutThreadProc(LPVOID parameter) {
    std::fill(std::begin(g_shortcutTaken), std::end(g_shortcutTaken), 0);
    // (Its queue made before it says it's ready, for its WM_QUIT.)
    MSG msg;
    PeekMessage(&msg, nullptr, 0, 0, PM_NOREMOVE);
    SetEvent((HANDLE)parameter);
    HHOOK hook = SetWindowsHookEx(WH_KEYBOARD_LL, ShortcutKeyProc,
                                  g_module, 0);
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
    }
    if (hook) {
        UnhookWindowsHookEx(hook);
    }
    return 0;
}

void StopShortcutKeys() {
    if (!g_shortcutThread) {
        return;
    }
    PostThreadMessage(g_shortcutThreadId, WM_QUIT, 0, 0);
    JoinThread(g_shortcutThread);
}

void Island::ApplyClickThrough() {
    const LONG_PTR style = GetWindowLongPtr(m_hwnd, GWL_EXSTYLE);
    SetWindowLongPtr(m_hwnd, GWL_EXSTYLE,
                     g_clickThrough ? style | WS_EX_TRANSPARENT
                                    : style & ~WS_EX_TRANSPARENT);
    if (g_clickThrough) {
        CloseAllPanels();
        // (A line auto-hide made, or the Bar hidden to its small pill with
        // the time, comes back: letting clicks through, the window gets no
        // hover to bring it back.)
        if (m_minimized && m_autoHidden) {
            SetMinimized(false, false);
        }
        if (m_bar && m_barHidden && BarHiddenShows()) {
            SetBarHidden(false);
        }
    }
}

void Island::SetClickThrough(bool on) {
    if (on == g_clickThrough) {
        return;
    }
    g_clickThrough = on;
    ForEachIsland(&Island::ApplyClickThrough);
    if (m_visible) {
        ShowTextBubble(on ? Tr(L"Clicks go through the pill",
                               L"Cliques passam pela pílula")
                          : Tr(L"The pill takes clicks again",
                               L"A pílula volta a receber cliques"),
                       -1);
    }
}

// The ones chosen (the main island's).
void Island::UpdateShortcutKeys() {
    if (!m_main) {
        return;
    }
    // The commands' (#6165), while some island has the commands on (the hook
    // stays off with no keys chosen at all).
    int commandKeys = 0;
    if (AnyIslandLook([](Island&) { return g_settings.islandCommands; })) {
        for (const auto& command : Commands()) {
            if (command.shortcut && commandKeys < kMaxCommandShortcuts) {
                g_commandShortcuts[commandKeys++] = command.shortcut;
            }
        }
    }
    for (int slot = commandKeys; slot < kMaxCommandShortcuts; slot++) {
        g_commandShortcuts[slot] = 0;
    }
    g_shortcutKeys = (g_settings.islandWinN ? 1 : 0) |
                     (g_settings.islandWinA ? 2 : 0) |
                     (g_settings.islandMinimizeKey ? 4 : 0) |
                     (g_settings.islandCapsLock ? 8 : 0) |
                     (g_settings.islandClickThroughKey ? 16 : 0) |
                     (commandKeys ? 32 : 0) |
                     (g_settings.islandNumLock ? 64 : 0) |
                     (g_settings.islandLauncherKey ? 128 : 0);
    UpdateShortcutHook();
}

std::wstring ShortcutText(int combo, bool spaced) {
    static constexpr std::pair<int, PCWSTR> kModifiers[] = {
        {kShortcutWin, L"Win"},
        {kShortcutCtrl, L"Ctrl"},
        {kShortcutAlt, L"Alt"},
        {kShortcutShift, L"Shift"},
    };
    std::wstring text;
    for (const auto& [bit, name] : kModifiers) {
        if ((combo >> 8) & bit) {
            text += std::wstring(name) + (spaced ? L" + " : L"+");
        }
    }
    return text + KeyName(combo & 0xFF);
}

// Whether Windows or another app uses the keys too: registered by it
// (RegisterHotKey refuses them), or one of Windows' own Win+key shortcuts
// that it doesn't register.
bool ShortcutTaken(int combo) {
    const int modifiers = combo >> 8;
    const UINT vk = combo & 0xFF;
    // (Any id of the thread's own; let go at once.)
    constexpr int kProbeHotKey = 0x4D49;
    const UINT flags = MOD_NOREPEAT |
                       (modifiers & kShortcutWin ? MOD_WIN : 0) |
                       (modifiers & kShortcutCtrl ? MOD_CONTROL : 0) |
                       (modifiers & kShortcutAlt ? MOD_ALT : 0) |
                       (modifiers & kShortcutShift ? MOD_SHIFT : 0);
    if (!RegisterHotKey(nullptr, kProbeHotKey, flags, vk)) {
        return GetLastError() == ERROR_HOTKEY_ALREADY_REGISTERED;
    }
    UnregisterHotKey(nullptr, kProbeHotKey);
    if (modifiers != kShortcutWin) {
        return false;
    }
    if ((vk >= 'A' && vk <= 'Z' && wcschr(L"ABCDEFGHIKLMNPQRSTUVWXZ", (WCHAR)vk)) ||
        (vk >= '0' && vk <= '9')) {
        return true;
    }
    switch (vk) {
        case VK_OEM_PERIOD:
        case VK_OEM_COMMA:
        case VK_OEM_PLUS:
        case VK_OEM_MINUS:
        case VK_TAB:
        case VK_SPACE:
        case VK_HOME:
        case VK_LEFT:
        case VK_RIGHT:
        case VK_UP:
        case VK_DOWN:
        case VK_PAUSE:
        case VK_SNAPSHOT:
            return true;
        default:
            return false;
    }
}

// New keys for a shortcut of the settings (slot 0 minimizes, 1 lets clicks
// through, 2 opens the apps launcher; 0 keys: none), kept (and taken by the
// hook from then on) unless Windows keeps them (Win+L), the island's Win+N
// or Win+A or one of its other shortcuts has them; what to tell about them
// (empty: nothing).
std::wstring SetIslandShortcut(int slot, int combo) {
    for (int other = 0; other < kShortcutSlots; other++) {
        if (combo && other != slot && combo == ShortcutOfSlot(other)) {
            return Tr(L"taken by another of the island's shortcuts",
                      L"já usado por outro atalho da ilha");
        }
    }
    for (const auto& command : Commands()) {
        if (combo && command.shortcut == combo) {
            return Tr(L"taken by one of your commands",
                      L"já usado por um dos seus comandos");
        }
    }
    const int modifiers = combo >> 8;
    const UINT vk = combo & 0xFF;
    if (modifiers == kShortcutWin && vk == 'L') {
        return Tr(L"Win+L stays Windows' (it locks the PC)",
                  L"Win+L fica com o Windows (ele bloqueia o PC)");
    }
    if (modifiers == kShortcutWin && ((vk == 'N' && g_settings.islandWinN) ||
                                      (vk == 'A' && g_settings.islandWinA))) {
        return Tr(L"taken by the island's Win+N or Win+A",
                  L"já usado pelo Win+N ou Win+A da ilha");
    }
    if (slot == 0) {
        g_minimizeShortcut = combo;
    } else if (slot == 2) {
        g_launcherShortcut = combo;
    } else {
        g_clickThroughShortcut = combo;
        // (No keys left to take them back: clicks back.)
        if (!combo && g_clickThrough) {
            if (Island* main = MainIsland()) {
                IslandScope scope(main);
                main->SetClickThrough(false);
            }
        }
    }
    Wh_SetIntValue(slot == 0   ? L"islandMinimizeShortcut"
                   : slot == 1 ? L"islandShortcut1"
                               : L"islandShortcut2",
                   combo);
    return combo && combo != kDefaultMinimizeShortcut && ShortcutTaken(combo)
               ? Tr(L"Windows or another app uses them too, the island takes "
                    L"them first",
                    L"o Windows ou outro app também usa, a ilha pega antes")
               : L"";
}

void UpdateShortcutHook() {
    if (!g_shortcutKeys && !g_shortcutRecording) {
        StopShortcutKeys();
        return;
    }
    if (g_shortcutThread) {
        return;
    }
    HANDLE ready = CreateEvent(nullptr, TRUE, FALSE, nullptr);
    if (!ready) {
        return;
    }
    g_shortcutThread = CreateThread(nullptr, 0, ShortcutThreadProc, ready, 0,
                                    &g_shortcutThreadId);
    if (g_shortcutThread) {
        WaitForSingleObject(ready, INFINITE);
    }
    CloseHandle(ready);
}

void Island::OpenFromShortcut(bool control) {
    // Hidden (a full-screen app): Windows' own panel, as without the island
    // (sent as a new shortcut, which the hook lets through).
    if (!m_visible) {
        PressKeys({VK_LWIN, (WORD)(control ? 'A' : 'N')});
        return;
    }
    if (m_minimized) {
        SetMinimized(false);
    }
    HideGearBubble();
    if (!control) {
        TogglePanel(m_notifications, IslandItem::Bell);
    } else if (!m_control.SetOnly(ControlPanel::Only::All) ||
               !m_control.IsOpen()) {
        TogglePanel(m_control, IslandItem::Network);
    }
}

void Island::OpenLauncherFromShortcut() {
    // Hidden (a full-screen app): nothing to open it from, so its keys are
    // pressed again for the app in front, as without the island (injected,
    // which the hook lets through, like OpenFromShortcut's).
    if (!m_visible) {
        const int combo = g_launcherShortcut.load();
        const int modifiers = combo >> 8;
        std::vector<INPUT> inputs;
        auto press = [&](WORD vk, bool up) {
            INPUT input{INPUT_KEYBOARD};
            input.ki.wVk = vk;
            input.ki.dwFlags = up ? KEYEVENTF_KEYUP : 0;
            inputs.push_back(input);
        };
        const std::pair<int, WORD> held[] = {{kShortcutWin, VK_LWIN},
                                             {kShortcutCtrl, VK_CONTROL},
                                             {kShortcutAlt, VK_MENU},
                                             {kShortcutShift, VK_SHIFT}};
        for (const auto& [bit, vk] : held) {
            if (modifiers & bit) {
                press(vk, false);
            }
        }
        if (combo & 0xFF) {
            press((WORD)(combo & 0xFF), false);
            press((WORD)(combo & 0xFF), true);
            for (auto it = std::rbegin(held); it != std::rend(held); ++it) {
                if (modifiers & it->first) {
                    press(it->second, true);
                }
            }
            SendInput((UINT)inputs.size(), inputs.data(), sizeof(INPUT));
        }
        return;
    }
    if (m_minimized) {
        SetMinimized(false);
    }
    HideGearBubble();
    TogglePanel(m_launcherPanel, IslandItem::Launcher);
}

void Island::OpenNotifications() {
    if (!m_notifications.IsOpen()) {
        TogglePanel(m_notifications, IslandItem::Bell);
    }
}

// The bell with islandBellWindows: Windows' own notification center, opened
// with the Win+N it has for it. The island presses it, as the link in its
// list does (an injected key, which the hook for the island's own Win+N lets
// through, see ShortcutKeyProc), so it works the same on every Windows 11
// build and nothing undocumented is called. The bell's dot is seen then.
void Island::OpenWindowsNotifications() {
    HideGearBubble();
    CloseAllPanels();
    OnNotificationsSeen();
    PressKeys({VK_LWIN, 'N'});
}

void Island::OnNetworkChanged() {
    UpdateNetwork();
    Render();
}

void Island::OnVolumeChanged(bool levelChanged) {
    // (Told to her below, if the pill's volume changes.)
    const std::wstring before =
        levelChanged ? PetVolumeKey() : std::wstring();
    // A microphone the island muted, unmuted elsewhere: its level back.
    if (m_main && m_devices && !MicrophoneLevels().empty()) {
        RestoreMicrophoneLevels(m_devices.get(), false, false);
    }
    const auto volume = GetVolume(nullptr);
    m_volumeGlyph = VolumeGlyph(volume.get());
    m_microphoneGlyph = MicrophoneGlyph();
    UpdateVolumePercent(volume.get());
    Render();
    PetVolumeHeard(before);
}

void Island::StartBrightnessThread(LPTHREAD_START_ROUTINE proc) {
    m_brightnessJob->notify = m_hwnd;
    auto* held = new std::shared_ptr<BrightnessJob>(m_brightnessJob);
    if (!StartOwningThread(m_brightnessThreads, proc, held)) {
        delete held;
        if (proc == BrightnessThreadProc) {
            m_brightnessJob->running = false;
        }
    }
}

// A screen's brightness changed here: every island on it and every control
// center showing it take it.
void Island::ShareBrightness(HMONITOR screen, int level) {
    ForEachIsland([&](Island& island) {
        bool changed = island.m_control.TakeBrightness(screen, level);
        if (island.m_monitorHandle == screen && island.m_brightness >= 0 &&
            island.m_brightness != level) {
            island.m_brightness = level;
            changed = true;
        }
        if (changed) {
            StartIslandAnimation();
        }
    });
}

// (Changed elsewhere meanwhile, like with the keyboard's keys.)
void Island::ReadBrightnessSoon() {
    if (!g_settings.islandBrightness || m_brightnessJob->running ||
        NowSeconds() - m_brightnessReadAt < 10) {
        return;
    }
    m_brightnessReadAt = NowSeconds();
    m_brightnessJob->screen = m_monitorHandle;
    StartBrightnessThread(BrightnessQueryProc);
}

void Island::SetBrightness(int level) {
    m_brightness = std::clamp(level, 0, 100);
    m_brightnessReadAt = NowSeconds();
    // (Its own monitor's: an island on each monitor changes each one.)
    m_brightnessJob->AskScreen(m_monitorHandle, m_brightness);
    if (!m_brightnessJob->running.exchange(true)) {
        StartBrightnessThread(BrightnessThreadProc);
    }
    ShareBrightness(m_monitorHandle, m_brightness);
    ShowTextBubble(std::wstring(Tr(L"Brightness", L"Brilho")) + L" " +
                       std::to_wstring(m_brightness) + L"%",
                   SlotMiddle(IslandItem::Brightness));
}

// How far the drawing of a volume glyph stops short of its box's right
// edge (a fraction of the box; Segoe Fluent Icons' glyphs, Segoe MDL2's
// differ a little): the speaker without waves is half as wide as the one
// with all of them.
float VolumeGlyphGap(WCHAR glyph) {
    const bool mdl2 = wcscmp(IconFont(), kWindows10IconFont) == 0;
    if (glyph == kGlyphVolume[0]) {
        return mdl2 ? 0.625f : 0.5625f;
    }
    if (glyph == kGlyphVolume[1]) {
        return 0.375f;
    }
    if (glyph == kGlyphVolume[2]) {
        return 0.1875f;
    }
    if (glyph == kGlyphMute) {
        return mdl2 ? 0.134f : 0.0625f;
    }
    return 0;
}

// How far the volume's percentage moves towards its glyph, so that its gap
// to the drawing is the battery's to its own (#6199; the battery's drawing
// stops short of its box by 1/16, in Segoe MDL2 3/32). Only for the font's
// own icons: another pack's pictures fill their box.
float VolumeTextPull(const std::wstring& glyph, float iconSlot) {
    if (glyph.size() != 1 || g_settings.islandIconPack != kIconPackWindows ||
        !g_iconFiles.files.empty()) {
        return 0;
    }
    const bool mdl2 = wcscmp(IconFont(), kWindows10IconFont) == 0;
    const float battery = mdl2 ? 0.094f : 0.0625f;
    return (VolumeGlyphGap(glyph[0]) - battery) * iconSlot *
           kIslandIconSize / kIslandIconSlot;
}

