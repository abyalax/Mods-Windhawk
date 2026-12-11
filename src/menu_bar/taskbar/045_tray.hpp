#pragma once
// A pinned icon's place: -1 with the tray, a group's number after that
// group, or TrayAnchorBefore(group) before it.
int TrayAnchorBefore(PillGroup group) {
    return -(int)group - 2;
}

int TrayAnchor(const std::wstring& key) {
    for (const auto& [anchored, anchor] : g_trayAnchors) {
        if (anchored == key) {
            return anchor;
        }
    }
    return -1;
}

std::vector<std::wstring> DecodeTrayKeys(std::wstring_view text) {
    return SplitTextLines(text);
}

std::wstring EncodeTrayKeys(const std::vector<std::wstring>& keys) {
    std::wstring text;
    for (const auto& key : keys) {
        text += (text.empty() ? L"" : L"\n") + key;
    }
    return text;
}

// "anchor<TAB>key" lines.
std::vector<std::pair<std::wstring, int>> DecodeTrayAnchors(
    std::wstring_view text) {
    std::vector<std::pair<std::wstring, int>> anchors;
    for (const auto& line : DecodeTrayKeys(text)) {
        const size_t tab = line.find(L'\t');
        const int anchor = _wtoi(line.c_str());
        // (Beside the tray's own items: with the tray.)
        if (tab != std::wstring::npos && anchor != -1 &&
            anchor != (int)PillGroup::Tray &&
            anchor != TrayAnchorBefore(PillGroup::Tray) &&
            anchor >= TrayAnchorBefore((PillGroup)(kPillGroups - 1)) &&
            anchor < kPillGroups) {
            anchors.push_back({line.substr(tab + 1), anchor});
        }
    }
    return anchors;
}

std::wstring EncodeTrayAnchors(
    const std::vector<std::pair<std::wstring, int>>& anchors) {
    std::wstring text;
    for (const auto& [key, anchor] : anchors) {
        text += (text.empty() ? L"" : L"\n") + std::to_wstring(anchor) + L"\t" +
                key;
    }
    return text;
}

void LoadTrayArrangement() {
    g_trayPinned = DecodeTrayKeys(GetWholeStringValue(L"trayPinned", 8192));
    g_trayOrder = DecodeTrayKeys(GetWholeStringValue(L"trayOrder", 8192));
    g_trayAnchors =
        DecodeTrayAnchors(GetWholeStringValue(L"trayAnchors", 8192));
}

void SaveTrayArrangement() {
    StoreProfileString(L"trayPinned", EncodeTrayKeys(g_trayPinned).c_str());
    StoreProfileString(L"trayOrder", EncodeTrayKeys(g_trayOrder).c_str());
    StoreProfileString(L"trayAnchors",
                       EncodeTrayAnchors(g_trayAnchors).c_str());
}

// Another app's tray icon dragged to another place (on the pill, or in the
// list of the ones not pinned): where it would go.
struct TrayDrop {
    // The island it goes on (none: back where it was).
    Island* island = nullptr;
    bool pinned = false;
    int anchor = -1;
    // Put before this icon, or after `after`, or after the ones there.
    std::wstring before;
    std::wstring after;
    // The line showing where, in that island's window.
    D2D1_RECT_F mark{};
};

// The icon held (see Island::DragTrayIcon and TrayListPanel::DragIcon): its
// key, the island whose icons they are, from its panel's list or not, where
// it was pressed, and whether it moved far enough to be dragged.
struct TrayDrag {
    std::wstring key;
    Island* owner = nullptr;
    bool fromList = false;
    POINT from{};
    bool moved = false;
    TrayDrop drop;
};
TrayDrag g_trayDrag;

// An item of the pill held with Ctrl and dragged to another place (see
// Island::DragGroup, islandOrderDrag): its group, the island it's from,
// where it was pressed, whether it moved far enough, and where it would go:
// the island under the mouse (another notch's too), the group it goes after
// or before there (none: alone there), and the line showing where, in that
// island's window.
struct GroupDrag {
    int group = -1;
    Island* owner = nullptr;
    POINT from{};
    bool moved = false;
    Island* island = nullptr;
    int after = -1;
    int before = -1;
    D2D1_RECT_F mark{};
};
GroupDrag g_groupDrag;

// The battery's charge now, or -1 on a computer without one.
int BatteryPercentNow() {
    SYSTEM_POWER_STATUS power;
    return GetSystemPowerStatus(&power) && !(power.BatteryFlag & 128) &&
                   power.BatteryFlag != 255 &&
                   power.BatteryLifePercent <= 100
               ? power.BatteryLifePercent
               : -1;
}

// The notches (the Fixed style's, see islandNotches): one in the middle,
// two at the screen's corners, or three. Each group goes in the left (0),
// middle (1) or right (2) one, kept as a figure per group in
// "islandNotchSides"; with two, the middle's go in the left one; with one,
// all of them in it. In each notch, the groups keep the pill's order.
constexpr int kMaxNotches = 3;
uint8_t g_notchSides[kPillGroups];

// The media's parts (new groups, see PillGroup::MediaTitle) in the note's
// notch, for sides kept before them (`length`: how many were kept).
void FollowMediaNotch(size_t length) {
    for (PillGroup part : {PillGroup::MediaTitle, PillGroup::MediaButtons}) {
        if ((size_t)part >= length) {
            g_notchSides[(int)part] = g_notchSides[(int)PillGroup::Media];
        }
    }
}

uint8_t DefaultNotchSide(PillGroup group) {
    switch (group) {
        case PillGroup::Clock:
        case PillGroup::Bell:
        case PillGroup::Media:
        case PillGroup::Pet:
        case PillGroup::ToothlessPet:
            return 1;
        case PillGroup::Apps:
        case PillGroup::Usage:
        case PillGroup::Notes:
        case PillGroup::Tasks:
        case PillGroup::Shortcuts:
        case PillGroup::Weather:
        case PillGroup::Updates:
        case PillGroup::Profiles:
        case PillGroup::Desktops:
        case PillGroup::Folders:
        case PillGroup::Wallpaper:
        case PillGroup::KomorebiLayout:
        case PillGroup::FocusedApp:
        case PillGroup::WorldClocks:
        case PillGroup::Countdown:
            return 0;
        default:
            return 2;
    }
}

void LoadNotchSides() {
    const std::wstring value =
        GetWholeStringValue(L"islandNotchSides", kPillGroups + 1);
    const size_t length = value.size();
    for (int i = 0; i < kPillGroups; i++) {
        const WCHAR c = (size_t)i < length ? value[i] : 0;
        g_notchSides[i] = c >= L'0' && c <= L'2'
                              ? (uint8_t)(c - L'0')
                              : DefaultNotchSide((PillGroup)i);
    }
    FollowMediaNotch(length);
}

void SaveNotchSides() {
    std::wstring text;
    for (int i = 0; i < kPillGroups; i++) {
        text += (WCHAR)(L'0' + g_notchSides[i]);
    }
    StoreProfileString(L"islandNotchSides", text.c_str());
}

// How many notches the island has (none: not the Fixed style, or its pill).
int NotchCountWanted() {
    return g_settings.islandBar       ? 0
           : g_settings.islandReserve ? g_settings.islandNotches
                                      : g_settings.islandPillNotches;
}

// The per-app lists (see IslandPlace): one for each style, each keeping what
// that style can change for the app in front (see AppPlaceKeepsSpot).
constexpr int kAppPlacesIsland = 0;
constexpr int kAppPlacesFixed = 1;
constexpr int kAppPlacesBar = 2;

// The list a style uses; none for the Island style with notches (each notch
// keeps its place and items for every app).
int AppPlacesStyleOf(bool bar, bool fixed, int notches) {
    return bar            ? kAppPlacesBar
           : fixed        ? kAppPlacesFixed
           : notches == 0 ? kAppPlacesIsland
                          : -1;
}

int AppPlacesStyle() {
    return AppPlacesStyleOf(g_settings.islandBar, g_settings.islandReserve,
                            NotchCountWanted());
}

// The places, icons and order per app: in every style but the Island one
// with notches.
bool PerAppPlacesOn() {
    return AppPlacesStyle() >= 0;
}

// Where the notches are (0 left, 1 middle, 2 right), left to right.
std::vector<int> NotchPlaces(int count) {
    return count >= 3   ? std::vector<int>{0, 1, 2}
           : count == 2 ? std::vector<int>{0, 2}
           : count == 1 ? std::vector<int>{1}
                        : std::vector<int>{};
}

// The notch a group is in, with that many.
int NotchOfGroup(PillGroup group, int count) {
    // (Not a separator: see PillEntryNotch.)
    if ((int)group >= kPillGroups) {
        return count <= 1 ? 1 : 0;
    }
    const int side = g_notchSides[(int)group];
    return count <= 1 ? 1 : count == 2 ? (side == 2 ? 2 : 0) : side;
}

// The notch of an item of an order: a group's own, a separator's the one of
// the group before it (the one after it, at the start), so it stays with
// that group's items.
int PillEntryNotch(const std::vector<PillGroup>& order,
                   size_t index,
                   int count) {
    if (!IsPillSeparator(order[index])) {
        return NotchOfGroup(order[index], count);
    }
    for (size_t i = index; i-- > 0;) {
        if (!IsPillSeparator(order[i])) {
            return NotchOfGroup(order[i], count);
        }
    }
    for (size_t i = index + 1; i < order.size(); i++) {
        if (!IsPillSeparator(order[i])) {
            return NotchOfGroup(order[i], count);
        }
    }
    return count <= 1 ? 1 : 0;
}

// How much each separator of an order shows (0: not at all): one between two
// groups that show, as much as the one before it does (it grows in and out
// with them); not one at an end, with nothing shown between it and the
// next, or after another one. `shown`: how much each group shows (0 for
// none), and for a separator whether it's this island's (above 0) or
// another notch's.
std::vector<float> PillSeparatorAmounts(const std::vector<PillGroup>& order,
                                        const std::vector<float>& shown) {
    std::vector<float> amounts(order.size(), 0.0f);
    float shownBefore = 0;
    size_t waiting = order.size();
    for (size_t i = 0; i < order.size(); i++) {
        if (IsPillSeparator(order[i])) {
            if (shown[i] > 0 && shownBefore > 0 && waiting == order.size()) {
                waiting = i;
            }
        } else if (shown[i] > 0.001f) {
            if (waiting < order.size()) {
                amounts[waiting] = std::min(shownBefore, 1.0f);
                waiting = order.size();
            }
            shownBefore = shown[i];
        }
    }
    return amounts;
}

void SetPillOrder(const std::vector<PillGroup>& order);

// How big the notches' curves are, in percent: the round corners under them
// (a quarter of their height times the strength, at 100%), and the curves
// beside them, growing faster (wide and sweeping at 200%). The strength
// makes 100% half again as big as a quarter of their height (the default,
// 75%, a little more than that quarter).
constexpr int kNotchCurveMin = 0;
constexpr int kNotchCurveMax = 200;
constexpr int kNotchCurveDefault = 75;
constexpr int kNotchCurveStep = 5;
constexpr float kNotchCurveStrength = 1.5f;

float NotchCurveAmount() {
    return g_settings.islandNotchCurve / 100.0f * kNotchCurveStrength;
}

float NotchRadius(float height) {
    return std::round(height / 4 * NotchCurveAmount());
}

float NotchShoulder(float height) {
    const float amount = NotchCurveAmount();
    return std::round(height / 4 * amount * amount);
}

// The island's size, in percent: the slider's ends, and the size it's
// restored to.
constexpr int kIslandSizeMin = 70;
constexpr int kIslandSizeMax = 150;
constexpr int kIslandSizeDefault = 100;
constexpr int kIslandSizeStep = 5;
// The icons' own size, in percent (see islandIconSize).
constexpr int kIconSizeMin = 70;
constexpr int kIconSizeMax = 150;
constexpr int kIconSizeDefault = 100;
constexpr int kIconSizeStep = 5;
// The pill's texts' own size, in percent (see islandTextSize; a profile
// saved before it came has its icons' size).
constexpr int kTextSizeMin = 70;
constexpr int kTextSizeMax = 150;
constexpr int kTextSizeDefault = 100;
constexpr int kTextSizeStep = 5;
constexpr int kIslandGapMin = 0;
constexpr int kIslandGapMax = 48;
constexpr int kIslandGapDefault = 6;
constexpr int kIslandGapStep = 2;
// How long the mouse is away before the island hides as its line (tenths of
// a second), not following the animations' speed.
constexpr int kAutoHideDelayMin = 2;
constexpr int kAutoHideDelayMax = 50;
constexpr int kAutoHideDelayDefault = 8;
constexpr int kAutoHideDelayStep = 1;
// The minimized line's opacity, in percent (0: unseen, see
// islandLineOpacity).
constexpr int kLineOpacityMin = 0;
constexpr int kLineOpacityMax = 100;
constexpr int kLineOpacityDefault = 100;
constexpr int kLineOpacityStep = 10;
// The strip along the edge that brings the minimized line back (px at
// 100%): at least the line under the mouse and a margin on each side.
constexpr int kActivationWidthMin = 120;
constexpr int kActivationWidthMax = 600;
constexpr int kActivationWidthDefault = 120;
constexpr int kActivationWidthStep = 20;
// The panels' size, in percent of the screen's scaling (a 4K screen at
// 100%: the settings' text was small).
constexpr int kPanelSizeMin = 100;
constexpr int kPanelSizeMax = 150;
constexpr int kPanelSizeDefault = 100;
constexpr int kPanelSizeStep = 10;
// The pill's media buttons and the media panel, bigger than usual (%).
constexpr int kMediaBigMin = 100;
constexpr int kMediaBigMax = 200;
constexpr int kMediaBigDefault = 100;
constexpr int kMediaBigStep = 10;
// The What's playing panel's looks (islandMediaStyle): the usual one,
// then like Android's Pixel, Samsung's One UI, Windows 11's media
// flyout, and only the cover with the buttons over it.
enum MediaPanelStyle {
    kMediaStyleCurrent,
    kMediaStylePixel,
    kMediaStyleOneUi,
    kMediaStyleWindows,
    kMediaStyleCompact,
    kMediaStyles
};
// The widest the playing title gets on the pill (px at 100%), cut or
// scrolling past it.
constexpr int kMediaTitleLimitMin = 100;
constexpr int kMediaTitleLimitMax = 400;
constexpr int kMediaTitleLimitDefault = 150;
constexpr int kMediaTitleLimitStep = 10;
// The pill's height (and the Fixed style's room, the notches'), how round
// its corners are (100: round ends) and the room at its ends, in % of the
// usual.
constexpr int kPillHeightPctMin = 70;
constexpr int kPillHeightPctMax = 130;
constexpr int kPillHeightPctDefault = 100;
constexpr int kPillHeightPctStep = 5;
constexpr int kPillCornersMin = 0;
constexpr int kPillCornersMax = 100;
constexpr int kPillCornersDefault = 100;
constexpr int kPillCornersStep = 10;
constexpr int kPillEndsMin = 50;
constexpr int kPillEndsMax = 200;
constexpr int kPillEndsDefault = 100;
constexpr int kPillEndsStep = 10;
constexpr int kEdgeMin = 0;
constexpr int kEdgeMax = 100;
constexpr int kEdgeDefault = 100;
constexpr int kEdgeStep = 10;
// More blur on the glass (see kGlassBlurMost).
constexpr int kGlassBlurMin = 0;
constexpr int kGlassBlurMax = 100;
constexpr int kGlassBlurDefault = 0;
constexpr int kGlassBlurStep = 10;
// The tray's grid of icons (see TrayListPanel).
constexpr int kTrayColumnsMin = 2;
constexpr int kTrayColumnsMax = 12;
constexpr int kTrayColumnsDefault = 6;
constexpr int kTrayColumnsStep = 1;
// The visualizer's sensitivity (see Island::StepVisualizer).
constexpr int kVizSensitivityMin = 25;
constexpr int kVizSensitivityMax = 300;
constexpr int kVizSensitivityDefault = 100;
constexpr int kVizSensitivityStep = 25;
// The bars' height, width and spacing (%).
constexpr int kVizLookMin = 50;
constexpr int kVizLookMax = 200;
constexpr int kVizLookDefault = 100;
constexpr int kVizLookStep = 10;

// A reaction's own switch: shown only with "All reactions" off (see
// ControlPanel::Layout, PetReactionOn).
bool PetReactionPref(IslandPref pref) {
    // (The enum's contiguous block, see PetReactNotify.)
    return pref >= IslandPref::PetReactNotify &&
           pref <= IslandPref::PetReactReminder;
}

