#pragma once
DWORD Island::DragOverAt(IDataObject* data,
                         POINT screen,
                         DWORD,
                         DWORD allowed) {
    IslandScope scope(this);
    // (Faísca holds it while it's over the island.)
    m_petHolding = PetOn();
    POINT pt = screen;
    ScreenToClient(m_hwnd, &pt);
    std::wstring key;
    const IslandItem hit = HitTest(pt, &key);
    const bool over = hit == IslandItem::Folders;
    if (over != m_dropOnFolders) {
        m_dropOnFolders = over;
        KillTimer(m_hwnd, kFoldersDropTimerId);
        if (over && !m_foldersPanel.IsOpen()) {
            SetTimer(m_hwnd, kFoldersDropTimerId, kFolderOpenMs, nullptr);
        }
        // (Lit while the files are on it.)
        if (over) {
            m_hover = IslandItem::Folders;
        } else if (m_hover == IslandItem::Folders) {
            m_hover = IslandItem::None;
        }
        StartAnimating();
    }
    // Files on the rest of the pill (the folders' item opens its panel):
    // the shelf takes them when they're let go, as a bubble says.
    const bool shelfTakes = g_settings.islandShelf &&
                            ShelfDropEffect(allowed) != DROPEFFECT_NONE &&
                            DragHasFiles(data);
    // Files, folders, shortcuts or a web link on the commands (their icon
    // or a button of one), or on the rest of the pill when the shelf
    // doesn't take them: commands of their own, buttons on the pill (only
    // with the commands on the pill, here).
    const bool command =
        !over && g_settings.islandCommands &&
        InThisNotch(PillGroup::Commands) &&
        CommandDropEffect(allowed) != DROPEFFECT_NONE &&
        (DragHasFiles(data) || DragHasLink(data)) &&
        (hit == IslandItem::Commands || !shelfTakes);
    const bool shelf = !over && !command && shelfTakes;
    if (shelf != m_dropOnShelf || command != m_dropOnCommands) {
        m_dropOnShelf = shelf;
        m_dropOnCommands = command;
        if (shelf) {
            ShowTextBubble(Tr(L"Let go to put it on the shelf",
                              L"Solte para pôr na prateleira"),
                           -1);
        } else if (command) {
            ShowTextBubble(Tr(L"Let go to add it to your commands",
                              L"Solte para adicionar aos seus comandos"),
                           -1);
        } else {
            HideShelfBubble();
        }
    }
    return shelf     ? ShelfDropEffect(allowed)
           : command ? CommandDropEffect(allowed)
                     : DROPEFFECT_NONE;
}

// The bubble asking to let go goes with the files.
void Island::HideShelfBubble() {
    const double now = NowSeconds();
    if ((m_gearText == Tr(L"Let go to put it on the shelf",
                          L"Solte para pôr na prateleira") ||
         m_gearText == Tr(L"Let go to add it to your commands",
                          L"Solte para adicionar aos seus comandos")) &&
        m_gearHideAt > now) {
        m_gearHideAt = now;
        StartAnimating();
    }
}

void Island::DragGone() {
    IslandScope scope(this);
    m_petHolding = false;
    KillTimer(m_hwnd, kFoldersDropTimerId);
    if (m_foldersPanel.IsOpen()) {
        SetTimer(m_hwnd, kFoldersDragLeftTimerId, kFoldersDragLeftMs, nullptr);
    }
    if (m_dropOnFolders) {
        m_dropOnFolders = false;
        if (m_hover == IslandItem::Folders) {
            m_hover = IslandItem::None;
        }
        StartAnimating();
    }
    if (m_dropOnShelf || m_dropOnCommands) {
        m_dropOnShelf = false;
        m_dropOnCommands = false;
        HideShelfBubble();
    }
}

DWORD Island::DropAt(IDataObject* data, POINT, DWORD, DWORD allowed) {
    const bool shelf = m_dropOnShelf;
    const bool command = m_dropOnCommands;
    DragGone();
    if (command) {
        IslandScope scope(this);
        const size_t added =
            AddDroppedCommands(DraggedPaths(data), DraggedLink(data));
        if (!added) {
            return DROPEFFECT_NONE;
        }
        // (Their panels open elsewhere list them too.)
        ForEachIsland([](Island& island) { island.m_commandsPanel.Reload(); });
        ShowTextBubble(std::wstring(Tr(L"Added to your commands",
                                       L"Adicionado aos seus comandos")) +
                           L": " + std::to_wstring(added),
                       -1);
        return CommandDropEffect(allowed);
    }
    if (!shelf) {
        return DROPEFFECT_NONE;
    }
    IslandScope scope(this);
    const std::vector<std::wstring> paths = DraggedPaths(data);
    if (paths.empty()) {
        return DROPEFFECT_NONE;
    }
    if (!AddToShelf(paths)) {
        return DROPEFFECT_NONE;
    }
    ShowTextBubble(std::wstring(Tr(L"On the shelf", L"Na prateleira")) +
                       L": " + std::to_wstring(Shelf().size()),
                   -1);
    ForEachIsland([](Island& island) { island.FollowShelf(true); });
    return ShelfDropEffect(allowed);
}

// What's playing on the pill, or one of its buttons.
bool IsMediaControl(IslandItem item) {
    return item == IslandItem::Media || item == IslandItem::MediaPrevious ||
           item == IslandItem::MediaPlayPause ||
           item == IslandItem::MediaNext;
}

// Mouse buttons: on a tray icon, passed on to its app (see ClickTrayIcon).
// Elsewhere, a click (on release) is the island's own.
void Island::OnMouseButton(UINT msg, LPARAM lParam) {
    // (Pressed: what the mouse rests on doesn't open by itself any more.)
    KillTimer(m_hwnd, kHoverOpenTimerId);
    std::wstring key;
    const IslandItem item =
        HitTest({(short)LOWORD(lParam), (short)HIWORD(lParam)}, &key);
    if (item == IslandItem::TrayIcon) {
        ShowTrayTip({});
        ClickTrayIcon(key, msg);
        return;
    }
    const bool pressable = IsMediaControl(item) ||
                           item == IslandItem::ThemeSwitch ||
                           item == IslandItem::Microphone;
    if (msg == WM_LBUTTONDOWN || msg == WM_LBUTTONDBLCLK) {
        if (pressable) {
            m_press.Press((int)item);
            StartAnimating();
        }
    }
    if (msg == WM_LBUTTONUP) {
        if (m_press.held) {
            m_press.Release();
            StartAnimating();
        }
        if (item == IslandItem::TrayPin) {
            SetTrayPinned(key, !IsTrayPinned(key));
            return;
        }
        // The panel the mouse opened, clicked on its item: kept open (it
        // takes the focus, and closes as one clicked open).
        if (m_hoverPanel && m_hoverPanel->IsOpen() &&
            item == m_hoverPanelItem && key == m_hoverPanelKey) {
            Panel* panel = m_hoverPanel;
            EndHoverPanel(false);
            SetForegroundWindow(panel->Window());
            panel->Raise();
            return;
        }
        OnClick(item, key);
    }
    // The middle button: a quick action on some items (the bell switches "Do
    // not disturb", the volume and the microphone mute).
    if (msg == WM_MBUTTONUP) {
        switch (item) {
            case IslandItem::Bell:
                ToggleIslandQuiet(!IsIslandQuiet());
                break;
            case IslandItem::Volume:
                if (auto volume = GetVolume(nullptr)) {
                    BOOL muted = FALSE;
                    if (SUCCEEDED(volume->GetMute(&muted))) {
                        volume->SetMute(!muted, nullptr);
                    }
                }
                break;
            case IslandItem::Microphone:
                ToggleMicrophone();
                m_control.Refresh();
                break;
            default:
                break;
        }
    }
    // A control center button's right click, with islandActionPages: its
    // page in Windows' Settings (Wi-Fi: Network & internet), not the
    // settings bubble (see PillActionPage).
    if (msg == WM_RBUTTONUP && item == IslandItem::QuickAction &&
        g_settings.islandActionPages) {
        const int action = key.empty() ? -1 : _wtoi(key.c_str());
        const PCWSTR page =
            action >= 0 && action < (int)ARRAYSIZE(kPillActions)
                ? PillActionPage(kPillActions[action].id)
                : nullptr;
        if (page) {
            HideGearBubble();
            ShowTrayTip({});
            OpenUri(page);
            return;
        }
    }
    // The bell's right click: the notifications, with their switches open
    // (the middle button still switches "Do not disturb").
    if (msg == WM_RBUTTONUP && item == IslandItem::Bell) {
        m_notifications.ShowSettings();
        if (!m_notifications.IsOpen()) {
            TogglePanel(m_notifications, item);
        }
        return;
    }
    // A right click anywhere else on the island (not on another app's icon
    // or a notification): the settings bubble.
    // (Between two items too: anywhere on the pill.)
    const bool onIsland =
        item != IslandItem::None ||
        PointInRect({(short)LOWORD(lParam), (short)HIWORD(lParam)}, m_pill);
    if (msg == WM_RBUTTONUP && onIsland &&
        item != IslandItem::Overflow && item != IslandItem::TrayIcon &&
        item != IslandItem::TrayPin && item != IslandItem::SettingsBubble &&
        item != IslandItem::Banner && item != IslandItem::BannerReply &&
        item != IslandItem::BannerOpen && item != IslandItem::BannerClose &&
        item != IslandItem::BannerMinimize &&
        item != IslandItem::BannerAction &&
        item != IslandItem::BannerCode &&
        item != IslandItem::ActivityButton) {
        if (m_bar) {
            OpenSettingsWindow();
        } else {
            ShowGearBubble();
        }
    }
    // The arrow's right click keeps the list open, or not (in the pill).
    if (msg == WM_RBUTTONUP && item == IslandItem::Overflow &&
        g_settings.islandTrayStyle == 0) {
        m_trayKeepOpen = !m_trayKeepOpen;
        g_settings.islandTrayOpen = m_trayKeepOpen;
        StoreProfileInt(L"trayKeepOpen", m_trayKeepOpen);
        m_trayOpen = m_trayKeepOpen;
        KillTimer(m_hwnd, kTrayCloseTimerId);
        StartAnimating();
    }
}

IslandItem Island::HitTest(POINT pt, std::wstring* appId) const {
    if (!m_bar && m_gearText.empty() && GearAmount(NowSeconds()) > 0.5f &&
        PointInRect(pt, GearBubbleRect())) {
        return IslandItem::SettingsBubble;
    }
    if (m_bannerAmount > 0.5 && PointInRect(pt, BannerRect())) {
        if (BannerHasButtons() && PointInRect(pt, BannerCloseRect())) {
            return IslandItem::BannerClose;
        }
        if (BannerHasButtons() && PointInRect(pt, BannerMinimizeRect())) {
            return IslandItem::BannerMinimize;
        }
        if (m_bannerOpen > 0.5 && BannerHasActions()) {
            for (size_t i = 0; i < m_banner.reply.actions.size(); i++) {
                if (PointInRect(pt, BannerActionRect(i))) {
                    if (appId) {
                        *appId = std::to_wstring(i);
                    }
                    return IslandItem::BannerAction;
                }
            }
        }
        if (m_bannerOpen > 0.5 && BannerHasCode()) {
            if (PointInRect(pt, BannerCodeRect())) {
                return IslandItem::BannerCode;
            }
            D2D1_RECT_F field, send, open;
            BannerParts(&field, &send, &open);
            if (PointInRect(pt, open)) {
                return IslandItem::BannerOpen;
            }
        }
        if (m_bannerOpen > 0.5 && BannerCanReply()) {
            D2D1_RECT_F field, send, open;
            BannerParts(&field, &send, &open);
            if (PointInRect(pt, field)) {
                return IslandItem::BannerReply;
            }
            if (PointInRect(pt, open)) {
                return IslandItem::BannerOpen;
            }
        }
        // An activity's card: its buttons, and the music's bar (a click
        // there seeks; its place for the mouse is taller than the bar).
        for (int part = 0; m_banner.card && part < 4; part++) {
            if (!CardHasPart(part)) {
                continue;
            }
            D2D1_RECT_F rect = CardPartRect(part);
            if (part == 3) {
                const float grow = std::round(8 * BannerScale());
                rect.top -= grow;
                rect.bottom += grow;
            }
            if (PointInRect(pt, rect)) {
                if (appId) {
                    *appId = part == 3
                                 ? L"s" + std::to_wstring(std::clamp(
                                              (int)std::lround(
                                                  (pt.x - rect.left) * 1000 /
                                                  (rect.right - rect.left)),
                                              0, 1000))
                                 : std::to_wstring(part);
                }
                return IslandItem::ActivityButton;
            }
        }
        return IslandItem::Banner;
    }
    if (!m_bar && m_minimized) {
        return LineOpens() ? IslandItem::Line : IslandItem::None;
    }
    // (The Bar hidden: its small pill with the time, like the line.)
    if (m_bar && m_barHidden) {
        return IslandItem::Line;
    }
    const IslandSlot* trayList = TrayListSlot();
    for (const auto& slot : m_slots) {
        if (slot.font == kTrayListFont ||
            (slot.inList && trayList && !PointInRect(pt, trayList->rect))) {
            continue;
        }
        if (pt.x >= slot.rect.left && pt.x < slot.rect.right &&
            pt.y >= slot.rect.top && pt.y < slot.rect.bottom) {
            if (appId && (slot.item == IslandItem::App ||
                          slot.item == IslandItem::TrayIcon ||
                          HasItemTip(slot.item))) {
                *appId = SlotKey(slot);
            }
            // What's playing: its note or its cover and title (each lit on
            // its own).
            if (appId && slot.item == IslandItem::Media) {
                *appId = MediaSlotPart(slot);
            }
            if (slot.item == IslandItem::TrayIcon &&
                slot.text == m_pinShownKey &&
                PointInRect(pt, TrayPinRect(slot.rect))) {
                return IslandItem::TrayPin;
            }
            return slot.item;
        }
    }
    // In the room between two tray icons: the nearer one (a right click
    // there opens its app's menu, not the island's settings).
    const IslandSlot* nearest = nullptr;
    float nearestDistance = std::round(8 * m_scale);
    for (const auto& slot : m_slots) {
        if (slot.item != IslandItem::TrayIcon ||
            (slot.inList && trayList && !PointInRect(pt, trayList->rect))) {
            continue;
        }
        // (Upright, the icons go down the pill.)
        const float across = m_vertical ? (float)pt.x : (float)pt.y;
        const float acrossFrom = m_vertical ? slot.rect.left : slot.rect.top;
        const float acrossTo = m_vertical ? slot.rect.right : slot.rect.bottom;
        if (across < acrossFrom || across >= acrossTo) {
            continue;
        }
        const float along = m_vertical ? (float)pt.y : (float)pt.x;
        const float alongFrom = m_vertical ? slot.rect.top : slot.rect.left;
        const float alongTo = m_vertical ? slot.rect.bottom : slot.rect.right;
        const float distance =
            along < alongFrom ? alongFrom - along : along - alongTo;
        if (distance < nearestDistance) {
            nearest = &slot;
            nearestDistance = distance;
        }
    }
    if (nearest) {
        if (appId) {
            *appId = nearest->text;
        }
        return IslandItem::TrayIcon;
    }
    return IslandItem::None;
}

// When the island last restarted for a lost device (kept across restarts).
double g_deviceRestartAt = -100;

void OnDrawingDeviceLost() {
    if (g_island) {
        g_island->OnDeviceLost();
    }
}

// The graphics driver was updated or reset (the island's drawing target
// fails from then on): the island starts over, which makes its targets and
// every picture kept for them again. Not more than every 2 seconds, while
// the driver may still be installing.
void Island::OnDeviceLost() {
    if (m_deviceRetryPending) {
        return;
    }
    const double now = NowSeconds();
    if (now - g_deviceRestartAt < kDeviceRetrySeconds) {
        m_deviceRetryPending = true;
        SetTimer(m_hwnd, kDeviceRetryTimerId,
                 (UINT)(kDeviceRetrySeconds * 1000), nullptr);
        return;
    }
    g_deviceRestartAt = now;
    m_deviceRetryPending = true;
    IslandLog(L"The graphics device was lost, restarting the island");
    RestartIslandSoon();
}

// Where a panel opens for the item clicked (the one with the key, or under
// the mouse, or the first of its kind), the same in every style: under it,
// out of the pill (over it, growing up, on the lower half of the screen);
// on the bar, dropping out of the item; upright on a side, beside it.
bool Island::PanelPlace(IslandItem item,
                        const std::wstring& key,
                        POINT* anchor,
                        D2D1_RECT_F* source,
                        Panel::Direction* direction,
                        bool* fromPill,
                        bool* behind) {
    const IslandSlot* clicked = nullptr;
    POINT cursor;
    GetCursorPos(&cursor);
    cursor.x -= m_position.x;
    cursor.y -= m_position.y;
    for (const auto& slot : m_slots) {
        if (item != IslandItem::None && slot.item == item &&
            (!clicked || (key.empty() ? PointInRect(cursor, slot.rect)
                                      : SlotKey(slot) == key))) {
            clicked = &slot;
        }
    }
    const D2D1_RECT_F pill{m_position.x + m_pill.left,
                           m_position.y + m_pill.top,
                           m_position.x + m_pill.right,
                           m_position.y + m_pill.bottom};
    const float gap = kPanelGap * m_scale;
    if (m_vertical) {
        // Upright on a side: beside the pill, towards the middle of the
        // screen, on its own (the shape that grows out of the pill is made
        // for it lying down), coming out from behind the item (not the
        // whole pill: along a bar, that's the screen's height), beside it.
        *anchor = {
            m_position.x + (LONG)(m_sideLeft ? m_pill.right + gap
                                             : m_pill.left - gap),
            m_position.y +
                (LONG)(clicked ? (clicked->rect.top + clicked->rect.bottom) / 2
                               : (m_pill.top + m_pill.bottom) / 2)};
        // (Without one, like the settings: a square in the pill's middle.)
        const float across = pill.right - pill.left;
        const float middle = (pill.top + pill.bottom) / 2;
        *source = clicked ? D2D1_RECT_F{m_position.x + clicked->rect.left,
                                        m_position.y + clicked->rect.top,
                                        m_position.x + clicked->rect.right,
                                        m_position.y + clicked->rect.bottom}
                          : D2D1_RECT_F{pill.left, middle - across / 2,
                                        pill.right, middle + across / 2};
        *direction =
            m_sideLeft ? Panel::Direction::Right : Panel::Direction::Left;
        *fromPill = false;
        *behind = true;
        return true;
    }
    if (!m_bar) {
        // Under the pill, under the item clicked (its middle for the
        // settings), coming out from behind it.
        *anchor = {
            m_position.x +
                (LONG)(clicked ? (clicked->rect.left + clicked->rect.right) / 2
                               : (m_pill.left + m_pill.right) / 2),
            m_position.y +
                (LONG)(AtBottom() ? m_pill.top - gap : m_pill.bottom + gap)};
        *source = pill;
        *direction =
            AtBottom() ? Panel::Direction::Up : Panel::Direction::Down;
        *fromPill = true;
        *behind = true;
        return true;
    }
    // Out of the item clicked (the clock if it isn't shown), or out of the
    // bar's middle.
    D2D1_RECT_F from{};
    if (clicked) {
        from = clicked->rect;
    } else if (item != IslandItem::None) {
        for (const auto& slot : m_slots) {
            if (slot.item == IslandItem::Clock) {
                from = slot.rect;
                break;
            }
        }
    }
    // (No item, or neither its icon nor the clock on the bar, like the
    // launcher's shortcut: its middle.)
    if (from.right <= from.left) {
        const float middle = (m_pill.left + m_pill.right) / 2;
        const float half = std::round(kIslandIconSlot * IconScale()) / 2;
        from = {middle - half, m_pill.top, middle + half, m_pill.bottom};
    }
    *anchor = {m_position.x + (LONG)((from.left + from.right) / 2),
               m_position.y + (LONG)(m_pill.bottom + gap)};
    *source = {m_position.x + from.left, m_position.y + from.top,
               m_position.x + from.right, m_position.y + from.bottom};
    *direction = Panel::Direction::Down;
    *fromPill = false;
    *behind = false;
    return true;
}

// Opens a panel out of the island (see PanelPlace), or closes it if it's
// open. Only one panel is open at a time.
void Island::TogglePanel(Panel& panel,
                         IslandItem item,
                         const std::wstring& key) {
    HideGearBubble();
    EndBannerTyping();
    // A reminder isn't in the list: a panel opening over it (also the mouse
    // resting on an item, with the panels opening on hover) doesn't lose it,
    // it shows again once the panels are closed (#6156).
    if (m_bannerWanted && m_banner.reminder && !panel.IsOpen()) {
        IslandLog(L"Reminder held back: a panel opened over it, it shows when "
                  L"the panels are closed");
        m_waitingToasts.insert(
            std::find_if(m_waitingToasts.begin(), m_waitingToasts.end(),
                         [](const IslandToast& toast) {
                             return !toast.urgent;
                         }),
            m_banner);
    }
    // A banner shown: it shrinks back into the pill (behind the panel); the
    // panel opens under the pill as it'll be without it (laid out so, then
    // the banner goes on from where it was).
    double bannerLeft = 0;
    if (m_bannerWanted || m_bannerAmount > 0) {
        HideBanner();
        bannerLeft = m_bannerAmount;
        m_bannerAmount = 0;
        Render(true);
    }
    for (Panel* other : Panels()) {
        if (other != &panel) {
            other->Close();
        }
    }
    POINT anchor;
    D2D1_RECT_F source;
    Panel::Direction direction;
    bool fromPill;
    bool behind;
    if (panel.IsOpen()) {
        panel.Close();
    } else if (PanelPlace(item, key, &anchor, &source, &direction, &fromPill,
                          &behind)) {
        panel.SetDirection(direction);
        panel.Open(anchor, PanelScaleFor(panel), source, fromPill, behind);
    }
    if (bannerLeft > 0) {
        m_bannerAmount = bannerLeft;
        Render(true);
    }
    StartAnimating();
}

void Island::MovePanel(Panel& panel,
                       IslandItem item,
                       const std::wstring& key) {
    POINT anchor;
    D2D1_RECT_F source;
    Panel::Direction direction;
    bool fromPill;
    bool behind;
    if (panel.IsOpen() && PanelPlace(item, key, &anchor, &source, &direction,
                                     &fromPill, &behind)) {
        panel.MoveTo(anchor, source);
    }
}

// Only items whose click does nothing but open a panel: never one that
// runs, starts or switches something (the media buttons, a pinned command,
// the microphone, a quick action, the power button running its only action).
bool Island::HoverPanel(IslandItem item, const std::wstring& key) {
    switch (item) {
        case IslandItem::Network:
        case IslandItem::Volume:
        case IslandItem::Battery:
        case IslandItem::Brightness:
        case IslandItem::Clock:
        case IslandItem::Lyrics:
        case IslandItem::Media:
        case IslandItem::Visualizer:
        case IslandItem::InputMethod:
        case IslandItem::Notes:
        case IslandItem::Tasks:
        case IslandItem::Shortcuts:
        case IslandItem::Weather:
        case IslandItem::Updates:
        case IslandItem::Profiles:
        case IslandItem::Drives:
        case IslandItem::Timer:
        case IslandItem::Countdown:
        case IslandItem::RecycleBin:
        case IslandItem::AiUsage:
        case IslandItem::Shelf:
        case IslandItem::Desktops:
        case IslandItem::Folders:
        case IslandItem::Wallpaper:
        case IslandItem::KomorebiLayout:
        case IslandItem::UsageCpu:
        case IslandItem::UsageRam:
        case IslandItem::UsageVram:
        case IslandItem::UsageGpu:
        case IslandItem::UsageGpuTemp:
        case IslandItem::UsageCpuTemp:
        case IslandItem::NetSpeed:
            return true;
        // (Windows' own center isn't a panel of the island.)
        case IslandItem::Bell:
            return !g_settings.islandBellWindows;
        // (Opening sideways on the pill isn't a panel.)
        case IslandItem::Overflow:
            return g_settings.islandTrayStyle != 0;
        // (Its only action on, run without asking: a click's.)
        case IslandItem::Power: {
            const int only = OnlyPowerAction();
            return only < 0 || PowerAsks((PowerAction)only);
        }
        // Their icon, not a pinned one (it runs).
        case IslandItem::Commands:
            return key.empty() || !iswdigit(key[0]);
        default:
            return false;
    }
}

// The mouse rested on an item a moment: its panel opens, without the focus
// (the app in front keeps it), as a click would open it. Not while another
// panel is open (a click's: left alone); one the mouse opened gives way to
// this item's.
void Island::HoverOpen() {
    KillTimer(m_hwnd, kHoverOpenTimerId);
    if (!g_settings.islandHoverOpen || !HoverPanel(m_hover, m_hoverApp) ||
        GetKeyState(VK_LBUTTON) < 0 || GetKeyState(VK_RBUTTON) < 0) {
        return;
    }
    if (m_hoverPanel && !m_hoverPanel->IsOpen()) {
        EndHoverPanel(false);
    }
    for (const Panel* panel : Panels()) {
        if (panel->IsOpen() && panel != m_hoverPanel) {
            return;
        }
    }
    if (m_hoverPanel) {
        if (m_hoverPanelItem == m_hover && m_hoverPanelKey == m_hoverApp) {
            return;
        }
        // (Closed first: another item's view of the same panel opens it
        // again instead of closing it.)
        EndHoverPanel(true);
    }
    const IslandItem item = m_hover;
    const std::wstring key = m_hoverApp;
    g_panelOpenQuiet = true;
    OnClick(item, key);
    g_panelOpenQuiet = false;
    for (Panel* panel : Panels()) {
        if (panel->IsOpen()) {
            m_hoverPanel = panel;
            m_hoverPanelItem = item;
            m_hoverPanelKey = key;
            m_hoverPanelPresses = panel->Presses();
            m_hoverAwaySince = 0;
            SetTimer(m_hwnd, kHoverCloseTimerId, kHoverCloseTickMs, nullptr);
            break;
        }
    }
}

// While the panel the mouse opened is open: pressed in, it stays like one
// clicked open (it has the focus then, and closes as those do); with the
// option turned off, or the mouse off the pill and the panel a moment, it
// closes.
void Island::HoverCloseTick() {
    if (!m_hoverPanel || !m_hoverPanel->IsOpen() ||
        m_hoverPanel->Presses() != m_hoverPanelPresses) {
        EndHoverPanel(false);
        return;
    }
    if (!g_settings.islandHoverOpen) {
        EndHoverPanel(true);
        return;
    }
    POINT cursor;
    GetCursorPos(&cursor);
    RECT panel{};
    GetWindowRect(m_hoverPanel->Window(), &panel);
    const RECT pill = PillOnScreen();
    if (PtInRect(&panel, cursor) || PtInRect(&pill, cursor)) {
        m_hoverAwaySince = 0;
        return;
    }
    const double now = NowSeconds();
    if (m_hoverAwaySince <= 0) {
        m_hoverAwaySince = now;
    } else if (now - m_hoverAwaySince >= kHoverCloseSeconds) {
        EndHoverPanel(true);
    }
}

void Island::EndHoverPanel(bool close) {
    KillTimer(m_hwnd, kHoverCloseTimerId);
    if (close && m_hoverPanel && m_hoverPanel->IsOpen()) {
        m_hoverPanel->Close();
        StartAnimating();
    }
    m_hoverPanel = nullptr;
    m_hoverPanelKey.clear();
    m_hoverAwaySince = 0;
}

// What's playing as its panel opens from the pill: the media now, or the one
// still shown while it leaves; once it's gone, nothing (#7301: a closed
// player's cover and buttons stayed under "Nothing playing", and its buttons
// can't do anything without its session). A paused player is still there.
MediaState PanelMedia(const MediaState& now, const MediaState& shown) {
    return now.present ? now : shown.present ? shown : MediaState{};
}

void Island::OnClick(IslandItem item, const std::wstring& appId) {
    switch (item) {
        case IslandItem::App: {
            // An app with a badge on the taskbar opens; one with unread
            // notifications opens at its latest one, or, with nothing to
            // open, its notifications are shown in the list. The Widgets
            // button's badge opens the Widgets board (Win+W, its own
            // shortcut).
            if (appId == kWidgetsBadgeId) {
                PressKeys({VK_LWIN, 'W'});
                break;
            }
            const UnreadApp* unread = FindUnread(appId);
            const bool badge = std::find(m_badgeApps.begin(), m_badgeApps.end(),
                                         appId) != m_badgeApps.end();
            if (badge || !unread) {
                OpenApp(appId);
                MarkAppRead(appId);
                m_notifications.ClearApp(appId);
                if (badge) {
                    ClearBadgeEverywhere(appId);
                }
                break;
            }
            const ToastReply reply = unread->reply;
            if (OpenNotification(appId, reply)) {
                MarkAppRead(appId);
                m_notifications.ClearApp(appId);
            } else {
                m_notifications.FocusApp(appId);
                if (!m_notifications.IsOpen()) {
                    TogglePanel(m_notifications, IslandItem::Bell);
                }
            }
            break;
        }
        case IslandItem::Banner:
        case IslandItem::BannerOpen:
            if (!m_banner.appId.empty()) {
                const std::wstring bannerApp = m_banner.appId;
                const ToastReply reply = m_banner.reply;
                // (Windows' banner for it goes too.)
                CloseBannerEverywhere();
                if (OpenNotification(bannerApp, reply)) {
                    MarkAppRead(bannerApp);
                    m_notifications.ClearApp(bannerApp);
                } else {
                    // Nothing to open: the list, at its notifications.
                    m_notifications.FocusApp(bannerApp);
                    TogglePanel(m_notifications, IslandItem::Bell);
                }
            } else if (m_banner.card) {
                // An activity's card: its panel opens.
                OpenActivityPanel();
            } else if (m_banner.song) {
                // A song change notice: What's playing opens.
                HideBanner();
                if (!m_mediaPanel.IsOpen()) {
                    OnClick(IslandItem::Media, {});
                }
            } else if (m_banner.glyph) {
                // A status notice: it only goes. One whose first button
                // opens What's new (the version's, the taskbar's without
                // its symbols) opens it too; never a timer's or an alarm's
                // button (a click there isn't a choice).
                const bool whatsNew =
                    !m_banner.reply.actions.empty() &&
                    m_banner.reply.actions[0].activationType == L"island" &&
                    m_banner.reply.actions[0].arguments == L"whats-new";
                HideBanner();
                if (whatsNew) {
                    OpenWhatsNew();
                }
            } else if (!m_banner.openPath.empty()) {
                // A drive: opened in Explorer.
                const std::wstring path = m_banner.openPath;
                HideBanner();
                ShellExecute(nullptr, L"open", path.c_str(), nullptr, nullptr,
                             SW_SHOWNORMAL);
            } else {
                // A reminder: the calendar, on its day.
                m_calendar.SelectDay(m_reminderDay.year, m_reminderDay.month,
                                     m_reminderDay.day);
                HideBanner();
                TogglePanel(m_calendar, IslandItem::Clock);
            }
            break;
        case IslandItem::ActivityButton:
            OnActivityButton(appId);
            break;
        case IslandItem::BannerClose: {
            // Deleted: gone from the pill and the list (and its app from the
            // island, if nothing else of it is left). Windows' banner for a
            // call, an alarm or a reminder goes to the notification center.
            const long long id = m_banner.id;
            const std::wstring bannerApp = m_banner.appId;
            CloseBannerEverywhere();
            m_notifications.DismissById(id);
            if (!bannerApp.empty()) {
                MarkAppRead(bannerApp);
            }
            break;
        }
        case IslandItem::BannerMinimize:
            // Minimized: it stays in the list, and its app is ignored for a
            // moment (only its icon on the island moves); a call's, an
            // alarm's or a reminder's Windows banner goes to the
            // notification center (it stops ringing), not ignored.
            // (On every island: the others ignore it too.)
            if (!m_banner.appId.empty() && !m_banner.urgent) {
                const std::wstring app = m_banner.appId;
                const double until = NowSeconds() + kBannerSnoozeSeconds;
                ForEachIsland([&](Island& island) {
                    if (!island.IsSnoozed(app)) {
                        island.m_snoozedApps.push_back({app, until});
                    }
                    std::erase_if(island.m_waitingToasts,
                                  [&](const IslandToast& t) {
                                      return _wcsicmp(t.appId.c_str(),
                                                      app.c_str()) == 0;
                                  });
                });
            }
            CloseBannerEverywhere();
            break;
        case IslandItem::BannerCode:
            // Copied, the banner staying (its button says so).
            if (BannerHasCode()) {
                CopyCode(m_banner.id, BannerCode());
            }
            break;
        case IslandItem::BannerAction: {
            // A call's, an alarm's or a reminder's button: pressed like
            // Windows does ("Dismiss" just closes it).
            const size_t index = (size_t)_wtoi(appId.c_str());
            if (index < m_banner.reply.actions.size()) {
                const ToastReply::Action action =
                    m_banner.reply.actions[index];
                const std::wstring bannerApp = m_banner.appId;
                // Windows' own button (taken over), or the island's.
                if (action.activationType == L"windows") {
                    PressWindowsBanner(_wtoi(action.arguments.c_str()),
                                       action.label);
                }
                const IslandToast snoozed = m_banner;
                HideBanner();
                if (action.activationType == L"system" &&
                    action.arguments == L"snooze") {
                    SnoozeToast(snoozed);
                } else if (action.activationType == L"island") {
                    OnOwnNoticeAction(action.arguments);
                } else if (action.activationType != L"system" &&
                           action.activationType != L"windows") {
                    ActivateToast(bannerApp, action.arguments,
                                  action.activationType);
                }
                MarkAppRead(bannerApp);
            }
            break;
        }
        case IslandItem::BannerReply: {
            // In the box: typing; on the send button: sending.
            D2D1_RECT_F field, send, open;
            BannerParts(&field, &send, &open);
            POINT pt;
            GetCursorPos(&pt);
            pt.x -= m_position.x;
            pt.y -= m_position.y;
            if (m_bannerTyping && !m_bannerReplyText.empty() &&
                PointInRect(pt, send)) {
                SendBannerReply();
            } else {
                const bool typing = m_bannerTyping;
                StartBannerTyping();
                // Already typing: the caret goes where it's clicked.
                if (typing) {
                    EditTextClick(m_bannerReplyText, m_bannerEdit, pt);
                    Render(true);
                }
            }
            break;
        }
        case IslandItem::Overflow:
            // In a list of their own, or opening sideways (and staying, if
            // kept open).
            if (g_settings.islandTrayStyle != 0) {
                UpdateTrayList();
                TogglePanel(m_trayListPanel, item);
                break;
            }
            m_trayOpen = !m_trayOpen;
            // (No longer kept open: stored as the arrow's right click does.)
            if (!m_trayOpen && m_trayKeepOpen) {
                m_trayKeepOpen = false;
                g_settings.islandTrayOpen = false;
                StoreProfileInt(L"trayKeepOpen", 0);
            }
            StartAnimating();
            break;
        case IslandItem::TrayIcon:
        case IslandItem::TrayPin:
            break;
        case IslandItem::SettingsBubble:
            OpenSettingsWindow();
            break;
        case IslandItem::InputMethod: {
            // The keyboards' list, for the app in front.
            HWND foreground = GetForegroundWindow();
            DWORD processId = 0;
            GetWindowThreadProcessId(foreground, &processId);
            m_keyboardPanel.SetTarget(processId == GetCurrentProcessId()
                                          ? m_appWindow
                                          : foreground);
            TogglePanel(m_keyboardPanel, item);
            break;
        }
        case IslandItem::PrivacyMicrophone:
        case IslandItem::PrivacyCamera:
        case IslandItem::PrivacyLocation:
            // (Which apps use it shows under the mouse.) Windows' page for
            // it, to choose which apps may.
            ShowTrayTip({});
            ShellExecute(nullptr, L"open",
                         item == IslandItem::PrivacyMicrophone
                             ? L"ms-settings:privacy-microphone"
                         : item == IslandItem::PrivacyCamera
                             ? L"ms-settings:privacy-webcam"
                             : L"ms-settings:privacy-location",
                         nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case IslandItem::Network:
        case IslandItem::Volume:
        case IslandItem::Battery:
        case IslandItem::Brightness:
            // The volume opens only the sound, the battery only itself and
            // the power mode, the brightness only itself; the control
            // center's item, all of it (open already the other way: it
            // switches, going under this item).
            if (!m_control.SetOnly(item == IslandItem::Volume
                                       ? ControlPanel::Only::Sound
                                   : item == IslandItem::Battery
                                       ? ControlPanel::Only::Battery
                                   : item == IslandItem::Brightness
                                       ? ControlPanel::Only::Display
                                       : ControlPanel::Only::All) ||
                !m_control.IsOpen()) {
                TogglePanel(m_control, item);
            } else {
                MovePanel(m_control, item);
            }
            break;
        case IslandItem::Clock:
            TogglePanel(m_calendar, item);
            break;
        case IslandItem::Lyrics:
            m_lyricsPanel.SetSong(m_mediaShown, m_lyrics, m_lyricsSearching);
            TogglePanel(m_lyricsPanel, item);
            break;
        case IslandItem::Media:
        case IslandItem::Visualizer:
            m_mediaPanel.SetState(PanelMedia(m_mediaState, m_mediaShown));
            TogglePanel(m_mediaPanel, item);
            break;
        case IslandItem::MediaPrevious:
            SendMediaCommand(MediaCommand::Previous);
            break;
        case IslandItem::MediaPlayPause:
            SendMediaCommand(MediaCommand::PlayPause);
            break;
        case IslandItem::MediaNext:
            SendMediaCommand(MediaCommand::Next);
            break;
        case IslandItem::Bell:
            if (g_settings.islandBellWindows) {
                OpenWindowsNotifications();
                break;
            }
            TogglePanel(m_notifications, item);
            break;
        case IslandItem::Minimize:
            if (ArrowPinsOn()) {
                Island* owner = m_notchBase && !g_settings.islandNotchEach
                                    ? m_notchBase
                                    : this;
                owner->m_pinned = !owner->m_pinned;
                Wh_SetIntValue(owner->PinnedKey().c_str(), owner->m_pinned);
                owner->m_autoHideAwaySince = 0;
                Relayout();
                StartAnimating();
                break;
            }
            SetMinimized(true);
            break;
        case IslandItem::Line:
            if (m_bar) {
                SetBarHidden(false);
            } else {
                // (Hidden by the auto-hide: open until the mouse leaves, as
                // when the mouse opens it.)
                SetMinimized(false, !m_autoHidden);
            }
            break;
        case IslandItem::Power:
            // (Only one action on: the button runs it.)
            if (const int only = OnlyPowerAction();
                only >= 0 && !PowerAsks((PowerAction)only)) {
                RunPowerAction((PowerAction)only, m_hwnd);
                break;
            }
            TogglePanel(m_power, item);
            break;
        case IslandItem::Microphone:
            ToggleMicrophone();
            m_control.Refresh();
            break;
        case IslandItem::Notes:
        case IslandItem::Tasks:
        case IslandItem::Shortcuts:
            OpenListPanel(item);
            break;
        case IslandItem::Weather:
            OpenWeather();
            break;
        case IslandItem::Updates:
            OpenUpdates();
            break;
        case IslandItem::Profiles:
            TogglePanel(m_profilesPanel, item);
            break;
        case IslandItem::Drives:
            TogglePanel(m_drivesPanel, item);
            break;
        case IslandItem::AppsFold:
            OpenFoldedApps(kAppsFoldMs);
            break;
        case IslandItem::Timer:
            // (A timer's time: its Live Activity; the icon: the panel.)
            if (!appId.empty()) {
                m_timerPanel.ShowActivity(
                    (TimerMode)std::clamp(_wtoi(appId.c_str()), 0,
                                          kTimerModes - 1));
            } else {
                m_timerPanel.ShowTab(-1);
            }
            TogglePanel(m_timerPanel, item);
            break;
        case IslandItem::WorldClock:
            // Windows' own list of them, to add or change one.
            ShellExecute(nullptr, L"open", L"control.exe", L"timedate.cpl,,1",
                         nullptr, SW_SHOWNORMAL);
            break;
        case IslandItem::Countdown:
            // An alarm or a timer: their panel, on its tab.
            if (!m_countdownText.empty() &&
                m_countdownKind != kCountdownEvent) {
                m_timerPanel.ShowTab(m_countdownKind == kCountdownAlarm   ? 3
                                     : m_countdownKind == kCountdownTimer ? 0
                                                                          : 2);
                TogglePanel(m_timerPanel, item);
                break;
            }
            // The calendar, on the event's day.
            if (!m_calendar.IsOpen()) {
                m_calendar.SelectDay(m_countdownDay[0], m_countdownDay[1],
                                     m_countdownDay[2]);
            }
            TogglePanel(m_calendar, item);
            break;
        case IslandItem::RecycleBin:
            m_recyclePanel.SetContents(g_recycleItems, g_recycleKilobytes);
            TogglePanel(m_recyclePanel, item);
            // Counted again as it opens (a change Windows didn't tell, #7048).
            if (Island* main = MainIsland(); main && m_recyclePanel.IsOpen()) {
                IslandScope scope(main);
                main->StartRecycleCount();
            }
            break;
        case IslandItem::AiUsage:
            TogglePanel(m_aiUsagePanel, item);
            break;
        case IslandItem::Launcher:
            TogglePanel(m_launcherPanel, item);
            break;
        case IslandItem::Shelf:
            TogglePanel(m_shelfPanel, item);
            break;
        case IslandItem::Eyes:
            BlinkEyes();
            break;
        case IslandItem::ToothlessEyes:
            BlinkToothlessEyes();
            break;
        case IslandItem::Commands: {
            // A pinned one runs; the icon opens their panel.
            const auto& commands = Commands();
            const size_t index = appId.empty() || !iswdigit(appId[0])
                                     ? commands.size()
                                     : _wtoi(appId.c_str());
            if (index < commands.size()) {
                if (!RunUserCommand(commands[index])) {
                    IslandLog(L"A pinned command couldn't start");
                }
            } else {
                TogglePanel(m_commandsPanel, item);
            }
            break;
        }
        case IslandItem::Desktops:
            TogglePanel(m_desktopsPanel, item);
            break;
        case IslandItem::Folders:
            TogglePanel(m_foldersPanel, item);
            break;
        case IslandItem::Wallpaper:
            TogglePanel(m_wallpaperPanel, item);
            break;
        case IslandItem::KomorebiLayout:
            m_komorebiPanel.SetScreen(m_monitorHandle);
            TogglePanel(m_komorebiPanel, item);
            break;
        case IslandItem::KomorebiWorkspace:
            // Another workspace on this monitor (the one shown: nothing).
            if (const KomorebiMonitor* monitor =
                    KomorebiMonitorOf(m_monitorHandle);
                monitor && !appId.ends_with(L"*")) {
                m_komorebiPanel.RunCommand(KomorebiWorkspaceCommand(
                    g_komorebiShown.komorebic, *monitor, _wtoi(appId.c_str())));
            }
            break;
        case IslandItem::GlazeWorkspace:
            // Another workspace on this monitor (the one shown: nothing).
            if (const GlazeMonitor* monitor = GlazeMonitorOf(m_monitorHandle);
                monitor && !appId.ends_with(L"*")) {
                RunGlazeCommand(
                    GlazeWorkspaceCommand(*monitor, _wtoi(appId.c_str())));
            }
            break;
        case IslandItem::Pet:
        case IslandItem::ToothlessPet:
            OpenPetPanel(item);
            break;
        case IslandItem::FocusedApp:
            // (The desktop: nothing to bring.)
            if (m_focusWindow) {
                ActivateApp(m_focusWindow);
            }
            break;
        case IslandItem::QuickAction: {
            const int action = appId.empty() ? -1 : _wtoi(appId.c_str());
            if (action >= 0 && action < (int)ARRAYSIZE(kPillActions)) {
                ShowTrayTip({});
                RunPillAction(action);
            }
            break;
        }
        case IslandItem::ThemeSwitch:
            m_darkMode = !m_darkMode;
            m_control.SwitchDarkMode(m_darkMode);
            FollowWindowsMode();
            StartAnimating();
            break;
        case IslandItem::NetSpeed:
        case IslandItem::UsageCpu:
        case IslandItem::UsageRam:
        case IslandItem::UsageVram:
        case IslandItem::UsageGpu:
        case IslandItem::UsageGpuTemp:
        case IslandItem::UsageCpuTemp: {
            // Its tab of the usage panel. (The graphics card's items open
            // its tab, like the VRAM's.)
            const auto kind = item == IslandItem::NetSpeed
                                  ? UsagePanel::Kind::Net
                              : item == IslandItem::UsageCpu ||
                                      item == IslandItem::UsageCpuTemp
                                  ? UsagePanel::Kind::Cpu
                              : item == IslandItem::UsageRam
                                  ? UsagePanel::Kind::Ram
                                  : UsagePanel::Kind::Gpu;
            // Open on another one: it shows that one.
            const bool other =
                m_usagePanel.IsOpen() && m_usagePanel.GetKind() != kind;
            m_usagePanel.SetKind(kind);
            if (!other) {
                TogglePanel(m_usagePanel, item);
            }
            OnUsagePanelChanged();
            break;
        }
        case IslandItem::TraySeparator:
        case IslandItem::None:
            break;
    }
}

Island* Island::ShortcutNotch(PillGroup group) {
    const Island* main = MainIsland();
    const RECT monitor = main ? main->m_monitor : m_monitor;
    Island* target = nullptr;
    Island* fallback = this;
    ForEachIsland([&](Island& island) {
        if (!EqualRect(&island.m_monitor, &monitor)) {
            return;
        }
        if (!island.m_notchBase) {
            fallback = &island;
        }
        if (island.InThisNotch(group)) {
            target = &island;
        }
    });
    return target ? target : fallback;
}

// The status notices the main island passes to every island itself (see
// Island::HandleMessage): "Do not disturb", and the Wi-Fi's profile read.
bool StatusToEveryIsland(WPARAM wParam, LPARAM lParam) {
    return wParam == kStatusDoNotDisturb ||
           (wParam == kStatusNetwork && lParam == kWifiProfileRead);
}

LRESULT Island::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam,
                              LPARAM lParam) {
    // The minimize shortcut (Win+J unless other keys were recorded): every
    // island that can be minimized goes to its line, or (all of them there
    // already) comes back, like a click on its line.
    if (msg == WM_APP_SHORTCUT && wParam == 3) {
        // (lParam: the key, Caps Lock or Num Lock.)
        if (LockKeyBit((DWORD)lParam)) {
            m_lockKey = (UINT)lParam;
            SetTimer(m_hwnd, kCapsLockTimerId, kCapsLockWaitMs, nullptr);
        }
        return 0;
    }
    if (msg == WM_APP_SHORTCUT && wParam == 4) {
        SetClickThrough(!g_clickThrough);
        return 0;
    }
    // The apps launcher's keys (see ShortcutKeyProc): on the main island's
    // monitor, the notch with the launcher's icon (or the middle one).
    if (msg == WM_APP_SHORTCUT && wParam == 6) {
        Island* chosen = ShortcutNotch(PillGroup::Launcher);
        IslandScope scope(chosen);
        chosen->OpenLauncherFromShortcut();
        return 0;
    }
    if (msg == WM_APP_SHORTCUT && wParam == 2) {
        // (A Bar has no line: it hides altogether, see SetBarHidden.)
        bool anyOpen = false;
        ForEachIsland([&](Island& island) {
            anyOpen = anyOpen ||
                      (island.m_bar ? !island.m_barHidden
                                    : !island.m_minimized &&
                                          island.MinimizableAt(
                                              island.CurrentPlace()));
        });
        ForEachIsland([&](Island& island) {
            if (island.m_bar) {
                island.SetBarHidden(anyOpen);
            } else if (island.m_minimized != anyOpen &&
                       island.MinimizableAt(island.CurrentPlace())) {
                island.SetMinimized(anyOpen);
            }
        });
        return 0;
    }
    // A command's keys (see ShortcutKeyProc, lParam: the keys): it runs,
    // wherever the mouse is, as a click on its button would.
    if (msg == WM_APP_SHORTCUT && wParam == 5) {
        for (const auto& command : Commands()) {
            if (command.shortcut && command.shortcut == (int)lParam) {
                if (!RunUserCommand(command)) {
                    IslandLog(L"A command's shortcut couldn't start it");
                }
                break;
            }
        }
        return 0;
    }
    // Win+N or Win+A (see ShortcutKeyProc): the main island opens its
    // notifications or its control center (or closes them, like Windows'
    // own), out of its line if it's minimized, wherever the mouse is.
    if (msg == WM_APP_SHORTCUT) {
        // (Of the notches there, the one with the bell or the control
        // center.)
        Island* chosen = ShortcutNotch(wParam == 1 ? PillGroup::Network
                                                   : PillGroup::Bell);
        IslandScope scope(chosen);
        chosen->OpenFromShortcut(wParam == 1);
        return 0;
    }
    // Explorer restarted (or asked the apps for their tray icons): it's told
    // the island is here.
    static const UINT taskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
    if (msg == taskbarCreated && taskbarCreated) {
        if (m_main) {
            SayHello();
            // (Windows' notices of the Recycle Bin's changes come through
            // explorer: watched again from the new one, and counted again;
            // after a restart of the PC the island may have started first.)
            if (m_recycleNotify) {
                SHChangeNotifyDeregister(m_recycleNotify);
                m_recycleNotify = 0;
            }
            UpdateRecycleWatch();
        }
        m_appBarRetries = 0;
        RegisterAppBar();
        // (Windows' input indicator is in the new explorer.)
        if (m_inputMethodHooks[1]) {
            UnhookWinEvent(m_inputMethodHooks[1]);
            m_inputMethodHooks[1] = nullptr;
        }
        UpdateInputMethodWatch();
        return 0;
    }
    // What the main island hears for all of them (from explorer, the shared
    // jobs, Windhawk): the others hear it too. Not the input method, the
    // privacy, the lyrics, the drives and the notification center's
    // changes: their handlers go through every island themselves.
    if (m_main && g_islands.size() > 1 &&
        (msg == WM_APP_USAGE || msg == WM_APP_WEATHER ||
         msg == WM_APP_UPDATES || msg == WM_APP_BADGES || msg == WM_APP_TRAY ||
         msg == WM_APP_MEDIA || msg == WM_APP_RELOAD_SETTINGS ||
         (msg == WM_APP_STATUS && StatusToEveryIsland(wParam, lParam)))) {
        for (Island* other : g_islands) {
            if (other != this) {
                PostMessage(other->m_hwnd, msg, wParam, lParam);
            }
        }
    }
    switch (msg) {
        case WM_APP_USAGE:
            OnUsage();
            return 0;
        case WM_APP_USAGE_PANEL:
            OnUsagePanelChanged();
            return 0;
        case WM_APP_BRIGHTNESS:
            // Read (-1: no monitor tells it, the item isn't shown), unless
            // it's being changed here.
            if (!m_brightnessJob->running &&
                (int)(INT_PTR)wParam != m_brightness) {
                m_brightness = (int)(INT_PTR)wParam;
                Relayout();
            }
            return 0;
        case WM_APP_WEATHER:
            OnWeather((int)wParam);
            return 0;
        case WM_APP_UPDATES:
            OnUpdates();
            return 0;
        case WM_APP_RELOAD_SETTINGS:
            LoadSettings();
            // (Its own monitor's place, read again.)
            if (!m_placeDevice.empty()) {
                UseMonitorPlace(m_placeDevice);
            }
            OnPreferencesChanged();
            UpdateMonitorWatch();
            CheckMonitor();
            return 0;
        case WM_DISPLAYCHANGE:
            if (m_main) {
                g_displayChanges++;
            }
            // A monitor plugged in or out (or its handle changed): with one
            // on each monitor, they start again for the monitors there are
            // now. Another resolution only lays them out again.
            if (m_main &&
                ((g_settings.islandAllMonitors &&
                  (MonitorCount() > 1 || g_islands.size() > 1)) ||
                 m_notchCount > 0) &&
                IslandMonitorsChanged()) {
                RestartIslandSoon();
            }
            UpdateMonitorWatch();
            CheckMonitor();
            m_control.ReloadControls();
            Relayout();
            if (m_main) {
                RenewAllGlass();
            }
            break;
        case WM_DWMCOLORIZATIONCOLORCHANGED:
        case WM_THEMECHANGED:
            g_windowsAccentColor = ReadWindowsAccentColor();
            UpdateFill();
            StartIslandAnimation();
            break;
        case WM_SETTINGCHANGE:
            // (The week's first day, or the language of Windows' dates.)
            ForgetWeekdays();
            // The taskbar moved to another edge (or a bar came or went): the
            // pill's room is another.
            if (wParam == SPI_SETWORKAREA) {
                CheckAppBarRoom();
                Relayout();
            }
            // Light or dark mode switched (here or elsewhere): the button
            // turns to it.
            if (lParam &&
                wcscmp((PCWSTR)lParam, L"ImmersiveColorSet") == 0) {
                if (IsDarkMode() != m_darkMode) {
                    m_darkMode = !m_darkMode;
                    StartAnimating();
                }
                g_windowsAccentColor = ReadWindowsAccentColor();
                UpdateFill();
                StartIslandAnimation();
                FollowWindowsMode();
                // Windows' transparency effects (the frosted glass needs
                // them) may have been switched.
                // (Back on: Windows' blur too, see RenewAllGlass. This comes
                // often with nothing switched, like as the work area changes.)
                const bool effects = TransparencyEffectsOn();
                const bool effectsBack = effects && !g_transparencyEffects;
                g_transparencyEffects = effects;
                Render(true);
                if (effectsBack) {
                    RenewAllGlass();
                }
            }
            break;
        // The icons' thread read pictures (see TellIconsRead).
        case WM_APP_ICONS:
            OnIconsRead();
            return 0;
        case WM_APP_INPUT_METHOD:
            // The thread's answer. (One asked before another question, or
            // before the app in front had no input modes: left, it would
            // show the old app's.)
            if ((lParam & kInputMethodAsked) &&
                (((UINT)lParam >> kInputMethodIdShift) & kInputMethodIdMask) !=
                    (m_inputMethodId & kInputMethodIdMask)) {
                return 0;
            }
            // (Each island showing the item, as itself.)
            ForEachIsland([&](Island& island) {
                if (g_settings.islandInputMethod) {
                    island.OnInputMethod(wParam, lParam & 0xFFFF);
                }
            });
            return 0;
        case WM_APP_RECYCLE_CHANGED: {
            // (Windows' shared memory for the change, given back; what
            // changed doesn't matter: the bin is counted again.)
            PIDLIST_ABSOLUTE* items = nullptr;
            LONG event = 0;
            if (HANDLE lock = SHChangeNotification_Lock(
                    (HANDLE)wParam, (DWORD)lParam, &items, &event)) {
                SHChangeNotification_Unlock(lock);
            }
            SetTimer(m_hwnd, kRecycleTimerId, kRecycleSettleMs, nullptr);
            return 0;
        }
        case WM_APP_RECYCLE_BIN:
            OnRecycleCounted(wParam, lParam);
            return 0;
        case WM_APP_TIMER_CHANGED:
            ForEachIsland(&Island::FollowTimer);
            return 0;
        case WM_APP_PRIVACY:
            // (Read by the main island's thread; the others follow.)
            ForEachIsland(&Island::OnPrivacy);
            return 0;
        case WM_APP_WALLPAPER_LIST: {
            std::unique_ptr<WallpaperListJob> job((WallpaperListJob*)lParam);
            JoinThread(m_wallpaperListThread);
            // No pictures there (or no folder chosen yet): its panel, to
            // choose one.
            if (job->paths.empty()) {
                TogglePanel(m_wallpaperPanel, IslandItem::Wallpaper);
                return 0;
            }
            m_wallpapers = std::move(job->paths);
            m_wallpaperIndex = -1;
            StepWallpaper(job->step);
            return 0;
        }
        case WM_APP_WALLPAPER_DONE:
            JoinThread(m_wallpaperThread);
            return 0;
        case WM_APP_GLAZEWM: {
            // (Read by the main island's thread; the others follow.)
            AcquireSRWLockShared(&g_glazeLock);
            const GlazeState state = g_glazeState;
            ReleaseSRWLockShared(&g_glazeLock);
            if (!(state == g_glazeShown)) {
                g_glazeShown = state;
                ForEachIsland(&Island::Relayout);
            }
            return 0;
        }
        case WM_APP_KOMOREBI: {
            // (Read by the main island's thread; the others follow.)
            AcquireSRWLockShared(&g_komorebiLock);
            const KomorebiState state = g_komorebiState;
            ReleaseSRWLockShared(&g_komorebiLock);
            if (!(state == g_komorebiShown)) {
                g_komorebiShown = state;
                ForEachIsland([](Island& island) {
                    island.m_komorebiPanel.Refresh();
                    island.Relayout();
                });
            }
            return 0;
        }
        case WM_APP_PROGRESS: {
            // From explorer (see PublishProgress): checked, every island.
            const int state = std::clamp((int)(wParam & 0xFF), 0, 8);
            const int permille = std::clamp((int)lParam, 0, 1000);
            if (state != g_downloadState || permille != g_downloadPermille) {
                g_downloadMovedAt = NowSeconds();
            }
            const PetProgressStep step = PetProgressStepOf(
                g_downloadState, g_downloadPermille,
                g_downloadKind == kProgressKindCopy, state,
                (int)(wParam >> 8 & 0xF) == kProgressKindCopy);
            g_downloadState = state;
            g_downloadKind = (int)(wParam >> 8 & 0xF);
            g_downloadBrowsers = (wParam >> 8 & kProgressFromBrowsers) != 0;
            g_downloadPermille = permille;
            // (Told to her once, here, not per island's fill; not in the
            // first seconds after Windows starts, see g_progressFrom.)
            if (step != PetProgressStep::None &&
                NowSeconds() >= g_progressFrom) {
                PetHearsAll(step == PetProgressStep::CopyStarted
                                ? PetReaction::FileCopy
                                : PetReaction::Download);
            }
            ForEachIsland(&Island::UpdateFill);
            return 0;
        }
        case WM_APP_LYRICS:
            // A song's lyrics came (the main island's search, see
            // UpdateLyrics); another song waiting: looked for now.
            JoinThread(m_lyricsThread);
            // (Every island looking takes them; one looking for another
            // song asks for it now.)
            ForEachIsland([](Island& island) {
                if (!island.m_lyricsSearching) {
                    return;
                }
                if (!island.m_lyricsKey.empty()) {
                    island.m_lyricsSearching =
                        !CopyLyrics(island.m_lyricsKey, &island.m_lyrics);
                }
                if (island.m_lyricsSearching) {
                    island.m_lyricsKey.clear();
                }
                island.UpdateLyrics();
            });
            return 0;
        case WM_APP_AI_USAGE: {
            // The agents' limits, read by the thread watching their files.
            std::unique_ptr<AiUsageRead> read((AiUsageRead*)lParam);
            if (read) {
                OnAiUsageRead(*read);
            }
            return 0;
        }
        case WM_APP_WORLD_CLOCKS:
            // Windows' additional clocks changed: read again now.
            ForEachIsland([](Island& island) {
                island.m_extrasKey = -1;
                island.UpdateExtraItems();
            });
            return 0;
        case WM_APP_DESKTOPS: {
            // (Read by the main island's thread; the others follow.)
            AcquireSRWLockShared(&g_desktopsLock);
            const VirtualDesktops desktops = g_desktops;
            ReleaseSRWLockShared(&g_desktopsLock);
            ForEachIsland([&](Island& island) {
                if (!(island.m_desktops == desktops)) {
                    island.m_desktops = desktops;
                    if (HWND panel = island.m_desktopsPanel.Window()) {
                        PostMessage(panel, WM_APP_DESKTOPS, 0, 0);
                    }
                    island.Relayout();
                }
            });
            NoteDesktopSwitch(desktops);
            // A desktop closed from the list: once on it, closed (see
            // g_desktopCloseAt); then back to where the user was.
            if (g_desktopCloseAt >= 0) {
                if (NowSeconds() > g_desktopReturnUntil) {
                    g_desktopCloseAt = -1;
                    g_desktopReturnTo = -1;
                } else if (desktops.current == g_desktopCloseAt) {
                    g_desktopCloseAt = -1;
                    PressKeys({VK_CONTROL, VK_LWIN, VK_F4});
                }
            }
            if (g_desktopReturnTo >= 0 &&
                (NowSeconds() > g_desktopReturnUntil ||
                 (desktops.names.size() == g_desktopReturnCount &&
                  desktops.current >= 0))) {
                if (NowSeconds() <= g_desktopReturnUntil) {
                    SwitchVirtualDesktop(g_desktopReturnTo);
                }
                g_desktopReturnTo = -1;
            }
            return 0;
        }
        case WM_APP_DRIVES: {
            // The listing's end: the one asked meanwhile runs now.
            if (m_main && wParam == kDrivesListed && m_driveThread &&
                (UINT)lParam == m_drivesId) {
                JoinThread(m_driveThread);
                if (m_drivesAgain && UsbDrivesWatched()) {
                    const DWORD arrived = m_drivesArrived;
                    m_drivesAgain = false;
                    m_drivesArrived = 0;
                    ListDrives(arrived);
                }
            }
            AcquireSRWLockShared(&g_drivesLock);
            const std::vector<RemovableDrive> drives = g_drives;
            ReleaseSRWLockShared(&g_drivesLock);
            // (Listed by the main island; the others follow.)
            ForEachIsland([&](Island& island) {
                island.m_drives = drives;
                island.m_drivesPanel.SetDrives(drives);
                island.Relayout();
            });
            return 0;
        }
        case WM_DEVICECHANGE:
            PetDeviceStep(wParam, lParam);
            if (m_main && UsbDrivesWatched()) {
                OnDeviceChange(wParam, lParam);
            }
            // (A drive that came holds its own part of the Recycle Bin:
            // counted again a moment later.)
            if (wParam == DBT_DEVICEARRIVAL && m_recycleNotify) {
                SetTimer(m_hwnd, kRecycleTimerId, kRecycleSettleMs, nullptr);
            }
            break;
        case WM_CLIPBOARDUPDATE:
            m_clipboardTries = 0;
            PetClipboardStep();
            OnClipboardChanged();
            return 0;
        case WM_APP_CLIPBOARD_READ:
            OnClipboardRead((ClipboardRead*)lParam);
            return 0;
        case WM_TIMER: {
            if (wParam == kIslandTimerId) {
                Tick();
                ScheduleTick();
                return 0;
            }
            // The timers that only call a method (`once`: stopped first; a
            // song change's, kSongTimerId, waited long enough for its
            // cover).
            struct TimerCall {
                UINT_PTR id;
                void (Island::*call)();
                bool once;
            };
            static constexpr TimerCall kTimerCalls[] = {
                {kMonitorTimerId, &Island::CheckMonitor, false},
                {kInputMethodTimerId, &Island::StartInputMethodQuery, true},
                {kAutoHideTimerId, &Island::CheckAutoHide, false},
                {kPetTimerId, &Island::PetTick, false},
                {kViceFlowTimerId, &Island::ViceFlowTick, false},
                {kTrayAppTimerId, &Island::StopWatchingTrayAppWindows, false},
                {kLyricsTimerId, &Island::StepLyrics, false},
                {kPlaceRecheckTimerId, &Island::RecheckPlaceApp, true},
                {kChargeFillTimerId, &Island::StartAnimating, false},
                {kAlarmSoundStopTimerId, &Island::StopAlarmSound, false},
                {kNetSpeedTimerId, &Island::OnNetSpeedTimer, false},
                {kAiUsageTimerId, &Island::OnAiUsageMinute, false},
                {kNetworkTimerId, &Island::OnNetworkChanged, false},
                {kMediaTimerId, &Island::UpdateMediaShown, true},
                {kSongTimerId, &Island::ShowSongNotice, false},
                {kBannerNextTimerId, &Island::ShowBanner, true},
                {kClipboardTimerId, &Island::OnClipboardChanged, true},
                {kUrgentSoundTimerId, &Island::PlayUrgentSound, false},
                {kBannerRestoreTimerId, &Island::OnBannerRestoreTimer, false},
                {kActivityDwellTimerId, &Island::ActivityDwell, false},
                {kActivityTickTimerId, &Island::ActivityTick, false},
                {kHoverOpenTimerId, &Island::HoverOpen, false},
                {kHoverCloseTimerId, &Island::HoverCloseTick, false},
                {kOrderKeysTimerId, &Island::CheckOrderKeys, false},
                {kEyesTimerId, &Island::OnEyesTimer, false},
                {kToothlessEyesTimerId, &Island::OnToothlessEyesTimer,
                 false},
                {kToothlessPetEyesTimerId, &Island::OnToothlessPetEyesTimer,
                 false}};
            for (const TimerCall& timer : kTimerCalls) {
                if (wParam == timer.id) {
                    if (timer.once) {
                        KillTimer(m_hwnd, wParam);
                    }
                    (this->*timer.call)();
                    return 0;
                }
            }
            if (wParam == kInputMethodPollTimerId) {
                // (Not while no island showing it is there: a full-screen
                // app; the app in front changing asks again.)
                if (AnyIslandLook([](Island& island) {
                        return island.m_visible &&
                               g_settings.islandInputMethod;
                    })) {
                    StartInputMethodQuery();
                }
                return 0;
            }
            if (wParam == kFoldersDropTimerId) {
                KillTimer(m_hwnd, kFoldersDropTimerId);
                if (m_dropOnFolders && !m_foldersPanel.IsOpen()) {
                    TogglePanel(m_foldersPanel, IslandItem::Folders);
                }
                return 0;
            }
            if (wParam == kFoldersDragLeftTimerId) {
                KillTimer(m_hwnd, kFoldersDragLeftTimerId);
                m_foldersPanel.CloseIfDragLeft();
                return 0;
            }
            if (wParam == kProfileSaveTimerId) {
                if (m_main) {
                    SaveActiveProfile();
                } else {
                    SaveOwnProfile();
                }
                return 0;
            }
            if (wParam == kAutoProfileTimerId) {
                KillTimer(m_hwnd, kAutoProfileTimerId);
                CheckAutoProfile();
                return 0;
            }
            if (wParam == kCapsLockTimerId) {
                KillTimer(m_hwnd, kCapsLockTimerId);
                // (Each island, as itself: a notch's from the middle one.)
                const UINT key = m_lockKey;
                ForEachIsland(
                    [key](Island& island) { island.ShowLockKey(key); });
                return 0;
            }
            if (wParam == kDeviceRetryTimerId) {
                KillTimer(m_hwnd, kDeviceRetryTimerId);
                m_deviceRetryPending = false;
                OnDeviceLost();
                return 0;
            }
            if (wParam == kGlassRenewTimerId) {
                KillTimer(m_hwnd, kGlassRenewTimerId);
                RenewAllGlass();
                if (++m_glassRenewals < (int)std::size(kGlassRenewMs)) {
                    SetTimer(m_hwnd, kGlassRenewTimerId,
                             kGlassRenewMs[m_glassRenewals], nullptr);
                }
                return 0;
            }
            if (wParam == kWhatsNewTimerId) {
                KillTimer(m_hwnd, kWhatsNewTimerId);
                if (g_ddcCrashNotice) {
                    g_ddcCrashNotice = false;
                    ShowDdcCrashNotice();
                }
                if (g_firstInstall) {
                    OpenSetup();
                } else if (WhatsNewPending()) {
                    ShowWhatsNewNotice();
                }
                return 0;
            }
            if (wParam == kRecycleTimerId) {
                KillTimer(m_hwnd, kRecycleTimerId);
                // (Its watch failed, or it's watched anew after a start or a
                // wake: watched again, which counts it too.)
                if (m_recycleRewatch && m_recycleNotify) {
                    SHChangeNotifyDeregister(m_recycleNotify);
                    m_recycleNotify = 0;
                }
                m_recycleRewatch = false;
                if (!m_recycleNotify) {
                    UpdateRecycleWatch();
                } else {
                    StartRecycleCount();
                }
                return 0;
            }
            if (wParam == kWeatherTimerId) {
                StartWeather({});
                return 0;
            }
            if (wParam == kWeatherRetryTimerId) {
                KillTimer(m_hwnd, kWeatherRetryTimerId);
                if (AnyWeatherWanted()) {
                    StartWeather({});
                }
                return 0;
            }
            if (wParam == kNetworkFrameTimerId) {
                if (m_visible) {
                    Render();
                }
                return 0;
            }
            if (wParam == kUpdatesTimerId) {
                // Looked for a moment ago (before a restart of the island):
                // not again until it's due.
                const UpdatesData updates = GetUpdates();
                const double since = NowSeconds() - updates.checkedAt;
                if (updates.checked && since >= 0 &&
                    since < UpdatesCheckSeconds()) {
                    SetTimer(m_hwnd, kUpdatesTimerId,
                             (UINT)((UpdatesCheckSeconds() - since) * 1000) +
                                 1000,
                             nullptr);
                    return 0;
                }
                SetTimer(m_hwnd, kUpdatesTimerId,
                         (UINT)(UpdatesCheckSeconds() * 1000), nullptr);
                StartUpdatesJob();
                return 0;
            }
            if (wParam == kMediaOpenTimerId) {
                // Its window came; or the app didn't answer its tray icon's
                // click (like Spotify from the Store): started by its ID.
                const bool came = FindMediaWindow(m_mediaOpenApp) != nullptr;
                if (came || NowSeconds() - m_mediaOpenAt >= kMediaOpenSeconds) {
                    KillTimer(m_hwnd, kMediaOpenTimerId);
                    if (!came) {
                        LaunchMediaApp(m_mediaOpenApp);
                    }
                    m_mediaOpenApp.clear();
                }
                return 0;
            }
            if (wParam == kCodeTimerId) {
                // A code's copy tried again, or its "Copied" over.
                KillTimer(m_hwnd, kCodeTimerId);
                if (!m_codePending.empty()) {
                    TryCopyCode();
                } else {
                    m_codeCopiedId = -1;
                    StartIslandAnimation();
                }
                return 0;
            }
            if (wParam == kShiftStepTimerId) {
                // Shift let go: what was chosen is applied.
                if (!(GetAsyncKeyState(VK_SHIFT) & 0x8000)) {
                    ApplyShiftChoice();
                }
                return 0;
            }
            if (wParam == kUrgentSoundStopTimerId) {
                KillTimer(m_hwnd, kUrgentSoundStopTimerId);
                if (m_urgentRinging) {
                    m_urgentRinging = false;
                    StopToastSound();
                }
                return 0;
            }
            if (wParam == kPinTimerId) {
                KillTimer(m_hwnd, kPinTimerId);
                if (m_hover == IslandItem::TrayIcon && !m_hoverApp.empty()) {
                    m_pinShownKey = m_hoverApp;
                    m_pinShownAt = NowSeconds();
                    StartAnimating();
                }
                return 0;
            }
            if (wParam == kTipTimerId) {
                KillTimer(m_hwnd, kTipTimerId);
                if (!m_pendingTipKey.empty() && !TextBubbleShown() &&
                    ((m_hover == IslandItem::TrayIcon &&
                      m_hoverApp == m_pendingTipKey) ||
                     (m_hover == IslandItem::App &&
                      kAppTipPrefix + m_hoverApp == m_pendingTipKey) ||
                     (HasItemTip(m_hover) &&
                      ItemTipKey(m_hover, m_hoverApp) == m_pendingTipKey))) {
                    ShowTrayTip(m_pendingTipKey);
                }
                m_pendingTipKey.clear();
                return 0;
            }
            if (wParam == kAppsFoldTimerId) {
                // (The mouse still on them: again later.)
                if (m_hover == IslandItem::AppsFold ||
                    m_hover == IslandItem::App) {
                    return 0;
                }
                KillTimer(m_hwnd, kAppsFoldTimerId);
                m_appsOpen = false;
                Relayout();
                StartAnimating();
                return 0;
            }
            if (wParam == kTrayCloseTimerId) {
                KillTimer(m_hwnd, kTrayCloseTimerId);
                if (m_trayOpen) {
                    m_trayOpen = false;
                    StartAnimating();
                }
                return 0;
            }
            if (wParam == kBannerTimerId) {
                // Stays while the mouse is on it, or while typing.
                if (m_bannerTyping || BannerHovered()) {
                    return 0;
                }
                HideBanner();
                return 0;
            }
            if (wParam == kBannerClickTimerId) {
                CheckBannerClick();
                return 0;
            }
            break;
        }

        case WM_APP_BADGES: {
            // A count changed with the same apps: drawn again too.
            const std::vector<int> counts = m_badgeCounts;
            UpdateApps();
            Render(counts != m_badgeCounts);
            return 0;
        }

        // From explorer: the apps with a badge, and the tray icons.
        case WM_COPYDATA: {
            const auto* copyData = (const COPYDATASTRUCT*)lParam;
            if (!copyData || !IsIpcSender((HWND)wParam, L"Shell_TrayWnd")) {
                break;
            }
            // Taken now (the icons are copied while explorer waits), shown
            // a moment later: this may arrive while the island is itself
            // sending explorer something. Explorer finds any island's window
            // (a notch's, another monitor's): told to the main one, which
            // tells them all.
            const Island* main = MainIsland();
            const HWND told = main && main->m_hwnd ? main->m_hwnd : hWnd;
            if (copyData->dwData == kIpcBadgeApps) {
                std::vector<std::wstring> apps;
                std::vector<int> counts;
                for (const auto& line : SplitLines(copyData)) {
                    const size_t tab = line.find(L'\t');
                    apps.push_back(line.substr(0, tab));
                    counts.push_back(
                        tab == std::wstring::npos
                            ? 0
                            : std::max(0, _wtoi(line.c_str() + tab + 1)));
                }
                AcquireSRWLockExclusive(&g_badgeAppsLock);
                g_badgeApps = std::move(apps);
                g_badgeCounts = std::move(counts);
                ReleaseSRWLockExclusive(&g_badgeAppsLock);
                PostMessage(told, WM_APP_BADGES, 0, 0);
                return TRUE;
            }
            if (copyData->dwData == kIpcTrayIcons) {
                ReceiveTrayIcons(copyData);
                PostMessage(told, WM_APP_TRAY, 0, 0);
                return TRUE;
            }
            break;
        }

        case WM_APP_STATUS:
            if (wParam == kStatusMediaVolume && m_statusEvents) {
                lParam = m_statusEvents->TakeMediaVolume();
            } else if (wParam == kStatusVolume && m_statusEvents) {
                m_statusEvents->TakeVolume();
            }
            // (Its notches without the bell hear it from here; "Do not
            // disturb" and the Wi-Fi's profile go to every island already,
            // see above.)
            if (!StatusToEveryIsland(wParam, lParam)) {
                for (Island* notch : m_notchSiblings) {
                    PostMessage(notch->m_hwnd, msg, wParam, lParam);
                }
            }
            switch (wParam) {
                case kStatusMediaVolume: {
                    const float level = (lParam & 0xFFFF) / 10000.0f;
                    const bool muted = (lParam & 0x10000) != 0;
                    const std::wstring before = PetVolumeKey();
                    m_volumeGlyph = muted ? std::wstring{kGlyphMute}
                        : std::wstring{kGlyphVolume[level <= 0.001f ? 0 :
                            std::clamp((int)(level * 3) + 1, 1, 3)]};
                    const std::wstring text =
                        std::to_wstring((int)std::lround(level * 100)) + L"%";
                    if (m_volumeText.text != text) {
                        m_volumeText.text = text;
                        if (g_settings.islandVolumePercent) {
                            Relayout();
                        }
                    }
                    PetVolumeHeard(before);
                    StartAnimating();
                    break;
                }
                case kStatusMicrophoneDevice:
                    WatchMicrophone();
                    OnVolumeChanged();
                    m_control.Refresh();
                    break;
                case kStatusAudioDevice:
                    WatchVolume();
                    // (The visualizer's meter: the new output's.)
                    m_vizMeter = nullptr;
                    m_vizSessionMeters.clear();
                    m_vizApp.clear();
                    m_vizLookAt = 0;
                    [[fallthrough]];
                case kStatusVolume:
                    // (The microphone's mute too. A new output device isn't
                    // a volume change for her.)
                    OnVolumeChanged(wParam != kStatusAudioDevice);
                    m_control.Refresh();
                    break;
                case kStatusNetwork:
                    // (The signal kept only for a network that was read.)
                    if (lParam & kWifiSignalTold) {
                        if (m_wifiSignal >= 0) {
                            m_wifiSignal = (int)(lParam & 0xFF);
                        }
                    } else if (lParam == kWifiConnectionChanged ||
                               (lParam == 0 && m_wifiDenied)) {
                        m_wifiReadAt = 0;
                    }
                    OnNetworkChanged();
                    m_control.Refresh();
                    break;
                case kStatusBattery:
                    m_batteryGlyph = BatteryGlyph();
                    UpdateBatteryPercent();
                    UpdateRingPercent();
                    Render();
                    m_control.Refresh();
                    CheckPowerNotices();
                    break;
                case kStatusDoNotDisturb:
                    OnDoNotDisturbChanged();
                    m_control.Refresh();
                    m_notifications.Refresh();
                    if (!g_settings.islandOwnsNotifications) {
                        NoteQuiet(QuietForNotice());
                    }
                    break;
                case kStatusAudioDevices:
                    CheckBluetoothOutputs();
                    break;
            }
            return 0;

        // Windows ending the session (shut down, restart, sign-out): a call
        // to a monitor going on is waited for and none starts after it, so
        // its mark isn't taken for a crash at the next start (see
        // CheckDdcCrash).
        case WM_ENDSESSION:
            if (wParam) {
                g_ddcSessionEnding = true;
                AcquireSRWLockExclusive(&g_ddcLock);
                ReleaseSRWLockExclusive(&g_ddcLock);
            }
            return 0;

        // Faísca's care pauses while the session is locked (see
        // UpdateCareWatch).
        case WM_WTSSESSION_CHANGE:
            for (const PetId pet : {kPetFaisca, kPetToothless}) {
                PetCareState& care = g_petCare[pet];
                if (care.running && wParam == WTS_SESSION_LOCK) {
                    PetCareSave(pet);
                    care.paused = true;
                } else if (care.running && wParam == WTS_SESSION_UNLOCK &&
                           care.paused) {
                    care.paused = false;
                    care.at = PetCareClock();
                }
            }
            return 0;

        case WM_POWERBROADCAST:
            if (wParam == PBT_POWERSETTINGCHANGE) {
                const auto* setting = (const POWERBROADCAST_SETTING*)lParam;
                if (setting &&
                    IsEqualGUID(setting->PowerSetting,
                                kGUID_PowerSavingStatus) &&
                    setting->DataLength >= sizeof(DWORD)) {
                    const bool saver = *(const DWORD*)setting->Data != 0;
                    if (saver != g_energySaver) {
                        g_energySaver = saver;
                        ForEachIsland(&Island::Relayout);
                        RenewAllGlass();
                        StartIslandAnimation();
                    }
                    return TRUE;
                }
                PetPowerStep(setting);
                PostMessage(hWnd, WM_APP_STATUS, kStatusBattery, 0);
                return TRUE;
            }
            // (Waking up: what Windows tells then isn't news to her.)
            if (wParam == PBT_APMRESUMEAUTOMATIC ||
                wParam == PBT_APMRESUMESUSPEND ||
                wParam == PBT_APMRESUMECRITICAL) {
                g_petResumedAt = NowSeconds();
                // (The Recycle Bin watched and counted again in the minutes
                // after, see kRecycleWarmupMs.)
                if (m_recycleNotify) {
                    m_recycleWarmup = 0;
                    m_recycleRewatch = true;
                    SetTimer(m_hwnd, kRecycleTimerId,
                             kRecycleWarmupMs[m_recycleWarmup++], nullptr);
                }
            }
            break;

        case WM_APP_TOAST:
            ShowBanner();
            return 0;

        case WM_APP_TOASTS_CHANGED:
            UpdateAppCounts();
            OnToastsChanged();
            return 0;

        case WM_APP_BANNER_READ:
            OnWindowsBannersRead();
            return 0;

        case WM_APP_TOAST_FALLBACK: {
            // A notification's handler failed after its click: its app's
            // window, tray icon or the app itself (no handler this time).
            // (Not one queued while the island's window was being made
            // again, long after its click.)
            std::vector<ToastFallback> apps;
            AcquireSRWLockExclusive(&g_toastFallbacksLock);
            apps.swap(g_toastFallbacks);
            ReleaseSRWLockExclusive(&g_toastFallbacksLock);
            const ULONGLONG now = GetTickCount64();
            for (const auto& app : apps) {
                if (now - app.clickedAt >= kToastFallbackMs * 2) {
                    continue;
                }
                IslandLog(L"Notification handler failed, opening \"%s\"",
                          app.appId.c_str());
                OpenNotification(app.appId, ToastReply{});
            }
            return 0;
        }

        case WM_APP_BLUETOOTH_BATTERY: {
            std::unique_ptr<BluetoothBatteryJob> job(
                (BluetoothBatteryJob*)lParam);
            // (The level read as it connected counts for the low battery
            // notice too, without one of its own: it's in this one.)
            NoteBluetoothBattery(*job, job->check);
            if (job->check) {
                return 0;
            }
            ShowStatusNotice(0xE7F6, 0x0A84FF, job->name,
                             BluetoothNoticeText(job->percent),
                             NoticeKind::Bluetooth);
            return 0;
        }

        case WM_APP_MEDIA:
            AcquireSRWLockShared(&g_mediaLock);
            m_mediaState = g_media;
            ReleaseSRWLockShared(&g_mediaLock);
            {
                const bool playing =
                    m_mediaState.present && m_mediaState.playing;
                if (playing || g_mediaWasPlaying) {
                    g_mediaPlayedAt = NowSeconds();
                }
                g_mediaWasPlaying = playing;
            }
            // (VLC 3 from its window's title, if chosen and nothing else
            // plays, or it played after the other paused.)
            m_vlcSeen = g_settings.islandVlcTitle ? g_vlc.serial : 0;
            AddVlcMedia(&m_mediaState);
            m_mediaPanel.SetState(m_mediaState);
            UpdateMediaShown();
            PetNoteMusicApp();
            PetSongStep();
            NoteSongChange();
            Render();
            return 0;

        case WM_APP_APPBAR:
            if (wParam == ABN_POSCHANGED) {
                SetAppBarPosition(true);
            }
            return 0;

        case WM_MOUSEACTIVATE:
            return m_bannerTyping ? MA_ACTIVATE : MA_NOACTIVATE;

        case WM_ACTIVATE:
            // Clicked somewhere else while typing a reply.
            if (LOWORD(wParam) == WA_INACTIVE && m_bannerTyping) {
                EndBannerTyping();
                HideBanner();
            }
            return 0;

        // Alt+F4 while typing a reply: the reply is left, the island stays.
        case WM_CLOSE:
            if (m_bannerTyping) {
                EndBannerTyping();
                HideBanner();
            }
            return 0;

        case WM_CHAR:
            g_lastTyped = NowSeconds();
            if (OnBannerChar((WCHAR)wParam)) {
                return 0;
            }
            break;

        case WM_KEYDOWN:
            g_lastTyped = NowSeconds();
            // The arrows, Home, End and Delete in the reply.
            if (m_bannerTyping &&
                EditTextKey(m_bannerReplyText, m_bannerEdit, wParam)) {
                Render(true);
                return 0;
            }
            break;

        case WM_MOUSEMOVE: {
            if (!m_tracking) {
                TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hWnd, 0};
                m_tracking = TrackMouseEvent(&track);
            }
            if (!g_trayDrag.key.empty() && !g_trayDrag.fromList &&
                g_trayDrag.owner == this) {
                if (wParam & MK_LBUTTON) {
                    DragTrayIcon();
                }
                return 0;
            }
            // An item held with Ctrl (see GroupDrag).
            if (g_groupDrag.owner == this) {
                if (wParam & MK_LBUTTON) {
                    DragGroup();
                }
                return 0;
            }
            // Ctrl looked at while the mouse is on the pill (its items
            // jiggle while it's held).
            if (g_settings.islandOrderDrag && !m_orderKeysWatch) {
                m_orderKeysWatch = true;
                SetTimer(m_hwnd, kOrderKeysTimerId, kOrderKeysMs, nullptr);
            }
            CheckOrderKeys();
            // Selecting in the reply box.
            if (m_replyPressed && (wParam & MK_LBUTTON)) {
                if (EditTextDrag(hWnd, {(short)LOWORD(lParam),
                                        (short)HIWORD(lParam)})) {
                    Render(true);
                }
                return 0;
            }
            // Its tray icons are the ones explorer is told about now (a
            // notch's, when they're in it).
            if (g_trayIsland != this && InThisNotch(PillGroup::Tray)) {
                g_trayIsland = this;
                m_sentTrayPlaces.clear();
            }
            // Dragging the pill: it follows the mouse once it has moved a
            // little.
            if (m_dragArmed && (wParam & MK_LBUTTON)) {
                POINT cursor;
                GetCursorPos(&cursor);
                const int threshold = (int)std::round(6 * m_scale);
                if (!m_dragMoved &&
                    (std::abs(cursor.x - m_dragFrom.x) > threshold ||
                     std::abs(cursor.y - m_dragFrom.y) > threshold)) {
                    m_dragMoved = true;
                    CloseAllPanels();
                    ShowTrayTip({});
                    m_press.Release();
                    m_hover = IslandItem::None;
                    m_hoverApp.clear();
                }
                if (m_dragMoved) {
                    if (m_roomWidth > 0) {
                        m_placeX = std::clamp(
                            (cursor.x - m_dragGrab.x - m_roomLeft) / m_roomWidth,
                            0.0f, 1.0f);
                    }
                    if (m_roomHeight > 0) {
                        m_placeY = std::clamp(
                            (cursor.y - m_dragGrab.y - m_roomTop) / m_roomHeight,
                            0.0f, 1.0f);
                    }
                    m_placeVelocityX = m_placeVelocityY = 0;
                    Render();
                    return 0;
                }
            }
            std::wstring hoverApp;
            const IslandItem hover = HitTest(
                {(short)LOWORD(lParam), (short)HIWORD(lParam)}, &hoverApp);
            if (hover != m_hover || hoverApp != m_hoverApp) {
                m_hover = hover;
                m_hoverApp = hoverApp;
                // The folded apps out under the mouse, back a moment after
                // it leaves them.
                if (hover == IslandItem::AppsFold || hover == IslandItem::App) {
                    OpenFoldedApps(kAppsFoldMs);
                }
                // Another icon (or none): its pin waits.
                const bool onTrayIcon = hover == IslandItem::TrayIcon ||
                                        hover == IslandItem::TrayPin;
                if (!onTrayIcon || hoverApp != m_pinShownKey) {
                    m_pinShownKey.clear();
                    KillTimer(m_hwnd, kPinTimerId);
                    if (onTrayIcon) {
                        SetTimer(m_hwnd, kPinTimerId, kPinDelayMs, nullptr);
                    }
                }
                // Resting on an item that only opens a panel: it opens
                // after a moment (see HoverOpen).
                KillTimer(m_hwnd, kHoverOpenTimerId);
                // (And a card, on a live one: the wait starts again.)
                KillTimer(m_hwnd, kActivityDwellTimerId);
                m_cardDwell = false;
                if (g_settings.islandHoverOpen && HoverPanel(hover, hoverApp)) {
                    SetTimer(m_hwnd, kHoverOpenTimerId, kHoverOpenMs, nullptr);
                }
                // The name shows after a moment, or right away when moving
                // from one icon to the next.
                std::wstring tipKey =
                    hover == IslandItem::TrayIcon ? hoverApp
                    : hover == IslandItem::App    ? kAppTipPrefix + hoverApp
                    : HasItemTip(hover) ? ItemTipKey(hover, hoverApp)
                                        : std::wstring{};
                // (A card about to open on this item takes the name's place.)
                if (!tipKey.empty() && hover != IslandItem::TrayIcon &&
                    hover != IslandItem::App &&
                    CardWanted(hover, hoverApp) != ActivityCard::None) {
                    tipKey.clear();
                }
                KillTimer(m_hwnd, kTipTimerId);
                if (TextBubbleShown()) {
                    m_pendingTipKey.clear();
                    ShowTrayTip({});
                } else if (tipKey.empty() || !m_tooltipKey.empty()) {
                    m_pendingTipKey.clear();
                    ShowTrayTip(tipKey);
                } else {
                    m_pendingTipKey = tipKey;
                    SetTimer(m_hwnd, kTipTimerId, GetDoubleClickTime(),
                             nullptr);
                }
                Render();
            }
            KillTimer(m_hwnd, kTrayCloseTimerId);
            // The mouse resting on a live item (or on the pill, with one
            // live): its card opens in a moment.
            WatchActivityDwell();
            // The line and the banner's reply row follow the mouse.
            if (m_bannerWanted || m_minimized || (m_bar && m_barHidden)) {
                StartAnimating();
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            m_tracking = false;
            CheckOrderKeys();
            // The banner goes a moment after the mouse leaves it, and the
            // tray icons' list a bit later.
            if (m_bannerWanted && !m_bannerTyping && !m_banner.sticky) {
                SetTimer(m_hwnd, kBannerTimerId, 2000, nullptr);
                StartAnimating();
            }
            if (m_trayOpen && !m_trayKeepOpen) {
                SetTimer(m_hwnd, kTrayCloseTimerId, 4000, nullptr);
            }
            if (m_appsOpen) {
                SetTimer(m_hwnd, kAppsFoldTimerId, kAppsFoldMs, nullptr);
            }
            KillTimer(m_hwnd, kTipTimerId);
            KillTimer(m_hwnd, kHoverOpenTimerId);
            KillTimer(m_hwnd, kActivityDwellTimerId);
            m_cardDwell = false;
            m_pendingTipKey.clear();
            ShowTrayTip({});
            if (m_press.held) {
                m_press.Release();
                StartAnimating();
            }
            if (m_hover != IslandItem::None) {
                m_hover = IslandItem::None;
                m_hoverApp.clear();
                StartAnimating();
                Render();
            }
            return 0;

        case WM_LBUTTONDOWN: {
            if (PressBannerReply({(short)LOWORD(lParam),
                                  (short)HIWORD(lParam)})) {
                return 0;
            }
            // Another app's tray icon: its app gets the click as the button
            // comes up; moved a little, it's dragged to another place (see
            // DragTrayIcon).
            std::wstring itemKey;
            const IslandItem item = HitTest(
                {(short)LOWORD(lParam), (short)HIWORD(lParam)}, &itemKey);
            // With Ctrl, an item is dragged to another place (islandOrderDrag;
            // a click still clicks).
            if (g_settings.islandOrderDrag && GetKeyState(VK_CONTROL) < 0 &&
                !m_bannerTyping && m_bannerAmount <= 0.01 && !m_minimized &&
                !(m_bar && m_barHidden)) {
                const int group =
                    GroupAt({(short)LOWORD(lParam), (short)HIWORD(lParam)});
                if (group >= 0) {
                    g_groupDrag = {};
                    g_groupDrag.group = group;
                    g_groupDrag.owner = this;
                    GetCursorPos(&g_groupDrag.from);
                    SetCapture(m_hwnd);
                    OnMouseButton(msg, lParam);
                    return 0;
                }
            }
            if (item == IslandItem::TrayIcon) {
                g_trayDrag = {itemKey, this};
                GetCursorPos(&g_trayDrag.from);
                SetCapture(m_hwnd);
                return 0;
            }
            // The pill can be dragged from anywhere but the tray icons (their
            // apps get the click) and the line; a click still clicks.
            if (g_settings.islandFreeDrag && !m_bar && m_notch < 0 &&
                !m_bannerTyping && m_bannerAmount <= 0.01 && !m_minimized &&
                item != IslandItem::TrayIcon && item != IslandItem::TrayPin) {
                m_dragArmed = true;
                m_dragMoved = false;
                GetCursorPos(&m_dragFrom);
                m_dragGrab = {
                    m_dragFrom.x - (m_position.x + (LONG)std::lround(m_pill.left)),
                    m_dragFrom.y - (m_position.y + (LONG)std::lround(m_pill.top))};
                SetCapture(m_hwnd);
            }
            OnMouseButton(msg, lParam);
            return 0;
        }

        case WM_LBUTTONUP:
            if (!g_trayDrag.key.empty() && !g_trayDrag.fromList &&
                g_trayDrag.owner == this) {
                FinishTrayDrag(true);
                return 0;
            }
            // An item held with Ctrl: dropped (not moved, a click).
            if (g_groupDrag.owner == this) {
                const bool moved = g_groupDrag.moved;
                FinishGroupDrag(true);
                if (moved) {
                    return 0;
                }
            }
            // (The press in the reply box was its click.)
            if (m_replyPressed) {
                m_replyPressed = false;
                EndEditDrag(hWnd);
                return 0;
            }
            if (m_dragArmed) {
                m_dragArmed = false;
                const bool moved = m_dragMoved;
                if (GetCapture() == m_hwnd) {
                    ReleaseCapture();
                }
                if (moved) {
                    m_dragMoved = false;
                    FinishDrag();
                    return 0;
                }
            }
            OnMouseButton(msg, lParam);
            return 0;

        case WM_CAPTURECHANGED:
            if (!g_trayDrag.key.empty() && !g_trayDrag.fromList &&
                g_trayDrag.owner == this && (HWND)lParam != m_hwnd) {
                FinishTrayDrag(false);
            }
            if (g_groupDrag.owner == this && (HWND)lParam != m_hwnd) {
                FinishGroupDrag(false);
            }
            if (m_replyPressed && (HWND)lParam != m_hwnd) {
                m_replyPressed = false;
                EndEditDrag(m_hwnd);
            }
            if (m_dragArmed && (HWND)lParam != m_hwnd) {
                m_dragArmed = false;
                if (m_dragMoved) {
                    m_dragMoved = false;
                    FinishDrag();
                }
            }
            break;

        case WM_LBUTTONDBLCLK:
            // (A word in the reply box: see EditTextClick.)
            if (PressBannerReply({(short)LOWORD(lParam),
                                  (short)HIWORD(lParam)})) {
                return 0;
            }
            OnMouseButton(msg, lParam);
            return 0;

        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            OnMouseButton(msg, lParam);
            return 0;

        case WM_APP_TRAY:
            UpdateTrayIcons();
            Render();
            return 0;

        case WM_MOUSEHWHEEL:
            if (ScrollTrayList(GET_WHEEL_DELTA_WPARAM(wParam) / 120.0)) {
                return 0;
            }
            if (m_hover == IslandItem::Media &&
                m_mediaShown.sources.size() > 1) {
                StepMediaSource(GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? 1 : -1);
                return 0;
            }
            if (!m_bannerWanted) {
                ScrollPill(GET_WHEEL_DELTA_WPARAM(wParam) / 120.0);
            }
            return 0;
        case WM_MOUSEWHEEL:
            // The wheel on a long tray list: it scrolls.
            if (ScrollTrayList(-GET_WHEEL_DELTA_WPARAM(wParam) / 120.0)) {
                return 0;
            }
            // Shift and the wheel on what's playing: another app's media.
            if ((GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT) &&
                m_hover == IslandItem::Media &&
                m_mediaShown.sources.size() > 1) {
                StepMediaSource(GET_WHEEL_DELTA_WPARAM(wParam) < 0 ? 1 : -1);
                return 0;
            }
            // Shift and the wheel on the profiles' button: another profile;
            // on the volume, another output device.
            if ((GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT) &&
                ((m_hover == IslandItem::Profiles && !g_profiles.empty()) ||
                 m_hover == IslandItem::Volume)) {
                StepShiftChoice(m_hover == IslandItem::Profiles
                                    ? ShiftChoice::Profile
                                    : ShiftChoice::Output,
                                GET_WHEEL_DELTA_WPARAM(wParam) < 0 ? 1 : -1);
                return 0;
            }
            // A pill longer than its screen: the wheel slides along it (with
            // Shift anywhere, or off the items whose wheel does something;
            // not while a notification is open on it).
            if (!m_bannerWanted &&
                ((GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT) ||
                 (m_hover != IslandItem::Volume &&
                  m_hover != IslandItem::Desktops &&
                  m_hover != IslandItem::Wallpaper &&
                  m_hover != IslandItem::Brightness &&
                  !IsMediaControl(m_hover) &&
                  m_hover != IslandItem::BannerReply)) &&
                ScrollPill(-GET_WHEEL_DELTA_WPARAM(wParam) / 120.0)) {
                return 0;
            }
            // Over a reply on more lines than shown: it scrolls.
            if (m_hover == IslandItem::BannerReply && m_bannerReplyLines >= 5) {
                EditTextWheel(m_bannerEdit, GET_WHEEL_DELTA_WPARAM(wParam));
                Render(true);
                return 0;
            }
            // The wheel on the wallpaper: the folder's next or previous one.
            if (m_hover == IslandItem::Wallpaper) {
                StepWallpaper(GET_WHEEL_DELTA_WPARAM(wParam) < 0 ? 1 : -1);
                return 0;
            }
            // The wheel on the desktops goes to the next or previous one.
            if (m_hover == IslandItem::Desktops) {
                StepVirtualDesktop(GET_WHEEL_DELTA_WPARAM(wParam) < 0 ? 1
                                                                      : -1);
                return 0;
            }
            // The wheel on the brightness changes it, the chosen step a
            // notch (see BrightnessWheelSteps).
            if (m_hover == IslandItem::Brightness && m_brightness >= 0) {
                if (const int steps = BrightnessWheelSteps(
                        m_brightnessWheel, GET_WHEEL_DELTA_WPARAM(wParam))) {
                    SetBrightness(m_brightness + steps);
                }
                return 0;
            }
            // The wheel on what's playing, when chosen: the next song (down)
            // or the one before (up; the other way round when reversed),
            // once a notch however fast it turns.
            if (g_settings.islandMediaWheel && IsMediaControl(m_hover)) {
                const double now = NowSeconds();
                if (now - m_mediaWheelAt > kMediaWheelSeconds) {
                    m_mediaWheelDelta = 0;
                }
                m_mediaWheelAt = now;
                m_mediaWheelDelta += GET_WHEEL_DELTA_WPARAM(wParam);
                if (std::abs(m_mediaWheelDelta) >= WHEEL_DELTA &&
                    now - m_mediaSkippedAt >= kMediaWheelSeconds) {
                    SendMediaCommand(
                        MediaWheelGoesNext(m_mediaWheelDelta,
                                           g_settings.islandMediaWheelReverse)
                            ? MediaCommand::Next
                            : MediaCommand::Previous);
                    m_mediaSkippedAt = now;
                    m_mediaWheelDelta = 0;
                }
                return 0;
            }
            // The wheel on the volume changes it, 2% a notch.
            if (m_hover == IslandItem::Volume || IsMediaControl(m_hover)) {
                if (auto volume = GetVolume(nullptr)) {
                    float level = 0;
                    volume->GetMasterVolumeLevelScalar(&level);
                    const float step =
                        0.02f * GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
                    volume->SetMasterVolumeLevelScalar(
                        std::clamp(level + step, 0.0f, 1.0f), nullptr);
                    if (level + step > 0) {
                        volume->SetMute(FALSE, nullptr);
                    }
                }
                OnVolumeChanged();
                m_control.Refresh();
                // Without the percentage beside it: shown under it a moment.
                if (m_hover == IslandItem::Volume &&
                    !g_settings.islandVolumePercent &&
                    !m_volumeText.text.empty()) {
                    ShowTextBubble(m_volumeText.text,
                                   SlotMiddle(IslandItem::Volume));
                }
            }
            return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

void StartPanelAnimation(Island* owner) {
    if (owner) {
        owner->StartAnimating();
    }
}

void StartIslandAnimation() {
    g_frameRequests++;
    ForEachIsland(&Island::StartAnimating);
}

void RunIslandFrames() {
    for (Island* island : std::vector<Island*>(g_islands)) {
        if (island->Animating()) {
            IslandScope scope(island);
            island->AnimationFrame();
        }
    }
}

// The icons' thread read pictures (see IconThreadProc): every island drawn
// again (told to the main island's window, or to the thread before it has
// one: see TellIconsRead).
void OnIconsRead() {
    ForEachIsland(&Island::RedrawIcons);
}

// Handles messages, and returns false on WM_QUIT.
bool PumpMessages() {
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            return false;
        }
        if (msg.message == WM_APP_ICONS && !msg.hwnd) {
            OnIconsRead();
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return true;
}

// The islands' and their panels' window classes, registered once for all of
// them by the island's thread (and unregistered after the last one is gone):
// double clicks passed on to the tray icons, and on a banner selecting a
// word of the reply, as on the pill; the glass without a cursor.
struct IslandClass {
    PCWSTR name;
    WNDPROC proc;
    UINT style;
    bool cursor;
};
constexpr IslandClass kIslandClasses[] = {
    {kIslandClassName, IslandWndProc, CS_DBLCLKS, true},
    {kPanelClassName, PanelWndProc, 0, true},
    {kBannerClassName, BannerWndProc, CS_DBLCLKS, true},
    {kGlassClassName, GlassWndProc, 0, false}};

bool RegisterIslandClasses() {
    WNDCLASS windowClass{};
    windowClass.hInstance = g_module;
    const HCURSOR arrow = LoadCursor(nullptr, IDC_ARROW);
    for (size_t i = 0; i < std::size(kIslandClasses); i++) {
        windowClass.hCursor = kIslandClasses[i].cursor ? arrow : nullptr;
        windowClass.lpfnWndProc = kIslandClasses[i].proc;
        windowClass.lpszClassName = kIslandClasses[i].name;
        windowClass.style = kIslandClasses[i].style;
        if (!RegisterClass(&windowClass)) {
            IslandLog(L"RegisterClass failed: %u", GetLastError());
            // (The ones before it undone.)
            while (i-- > 0) {
                UnregisterClass(kIslandClasses[i].name, g_module);
            }
            return false;
        }
    }
    return true;
}

void UnregisterIslandClasses() {
    for (const IslandClass& islandClass : kIslandClasses) {
        UnregisterClass(islandClass.name, g_module);
    }
}

// The settings' window open as the islands started again (a moment ago):
// back, on the island of the same monitor (the main one if it's gone).
void ReopenSettingsWindow() {
    const std::vector<SettingsWindowState> states =
        std::move(g_settingsWindowStates);
    g_settingsWindowStates.clear();
    for (const SettingsWindowState& state : states) {
        if (NowSeconds() - state.at > 10) {
            continue;
        }
        Island* chosen = state.device.empty() ? MainIsland() : nullptr;
        ForEachIsland([&](Island& island) {
            if (!state.device.empty() && !island.IsNotchSibling() &&
                island.OwnDevice() == state.device) {
                chosen = &island;
            }
        });
        if (!chosen) {
            chosen = MainIsland();
        }
        if (chosen) {
            chosen->OpenSettingsWindow(&state);
        }
    }
}

// Times in a row the main island couldn't be made (see IslandThreadProc).
int g_islandTries = 0;

