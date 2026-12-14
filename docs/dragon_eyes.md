# Dragon Eyes Feature Integration

This document describes the process of integrating the dragon-eyes-pill-item patch into the menu_bar_v2 codebase. This feature adds animated dragon eyes to the island pill that follow the mouse, blink, glance around, and get excited with notifications.

## Architecture Overview

The menu_bar_v2 codebase is organized into the following layers:

```
menu_bar_v2/
├── foundation/    # Core utilities, enums, and constants
├── settings/      # Settings definitions and UI
├── island/        # Island class implementation
├── render/        # Drawing and rendering functions
├── panels/        # Panel implementations
├── services/      # External service integrations
├── i18n/          # Internationalization
└── meta/          # Metadata and settings schema
```

## Important Constraints

### PillGroup Limit (Maximum 128 Groups)

The `PillGroup` enum is limited to **128 groups maximum** due to the use of `PillMask` (two `uint64_t` words in a struct, settings/044_settings.hpp; `unsigned __int128` doesn't compile in Windhawk's 32-bit build) for bit masks in per-app hidden group settings. It was widened from `uint64_t` when the 64-group limit was reached. This is enforced by a static assertion (settings/048_settings.hpp):

```cpp
static_assert(kPillGroups <= 128 && kPillGroups <= kMediaChipFirst &&
              kMediaChipFirst + 2 <= kClockChipFirst &&
              kClockCenterChip < kStepChipFirst &&
              kStepChipFirst + 6 <= kAppChipStride);
```

**Before adding a new PillGroup:**
1. Count the current number of groups in the `PillGroup` enum (excluding `Count`)
2. If it's already 128, you must remove an existing group first
3. Update all references to the removed group throughout the codebase
4. Remove the group from: enum, `kPillGroupInfo`, `kGroupPrefs`, `kIslandPrefs`, settings structure, and all switch cases

**Current count:** 66 groups (as of this documentation update)

## Integration Steps

### 1. Settings Layer (settings/044_settings.hpp)

**Purpose:** Define the pill group enum, display info, and preference mappings.

#### Add PillGroup::Eyes Enum
```cpp
enum class PillGroup {
    // ... existing groups ...
    Shelf,
    // (The dragon's eyes: after the others.)
    Eyes,
    // ... other groups ...
};
```

#### Add PillGroupInfo Entry
```cpp
const PillGroupInfo kPillGroupInfo[kPillGroups] = {
    // ... existing entries ...
    {0xE7B8, L"Shelf", L"Prateleira"},
    {0xE7B3, L"Dragon eyes", L"Olhos de dragão"},
    // ... other entries ...
};
```

#### Add PillGroupPref Mapping
```cpp
static constexpr PillGroupPrefInfo kGroupPrefs[] = {
    // ... existing mappings ...
    {PillGroup::Shelf, IslandPref::Shelf},
    {PillGroup::Eyes, IslandPref::Eyes},
    {PillGroup::Launcher, IslandPref::Launcher},
    // ... other mappings ...
};
```

---

### 2. Foundation Layer (foundation/012_windows_utils.hpp)

**Purpose:** Define the IslandItem enum and constants.

#### Add IslandItem::Eyes Enum
```cpp
enum class IslandItem {
    // ... existing items ...
    // The shelf's files (its icon and how many, see ShelfPanel).
    Shelf,
    // The dragon's eyes (see kEyesFont and Island::StepEyes).
    Eyes,
    // ... other items ...
};
```

#### Add Eyes to HasItemTip
```cpp
bool HasItemTip(IslandItem item) {
    switch (item) {
        // ... existing cases ...
        case IslandItem::Commands:
        case IslandItem::Shelf:
        case IslandItem::Eyes:
        case IslandItem::Pet:
            return true;
        // ... other cases ...
    }
}
```

#### Add kEyesFont Constant
```cpp
// Faísca, the pet (see Island::DrawPillPet).
constexpr int kPetFont = 28;
// The dragon's eyes (see EyesState): drawn by DrawEyes.
constexpr int kEyesFont = 29;
```

---

### 3. Settings Schema (foundation/001_island_theme.hpp)

**Purpose:** Define settings structure for eyes.

#### Add Settings Fields
```cpp
struct {
    // ... existing fields ...
    // The shelf: files dropped on the pill kept there.
    bool islandShelf;
    // The dragon's eyes on the pill: they follow the mouse, blink and glance
    // around on their own (see Island::StepEyes), in the colors of an index of
    // kEyeThemes and the shape of an index of kEyeShapes.
    bool islandEyes;
    int islandEyeTheme;
    int islandEyeShape;
    // ... other fields ...
};
```

---

### 4. Render Layer (render/028_dragon_eyes.hpp)

**Purpose:** Implement the eyes rendering logic and state management.

#### Define Constants
```cpp
constexpr UINT_PTR kEyesTimerId = 62;
constexpr UINT kEyesWatchMs = 80;
constexpr double kEyesFrameSeconds = 1.0 / 30;
constexpr float kEyesRadius = 280;
constexpr double kEyesExcitedSeconds = 1.6;
constexpr double kEyesRelaxSeconds = 2.0;
constexpr double kEyesMaxLook = 9;
constexpr double kEyePupilWidth = 3.5;
constexpr double kEyePupilHeight = 14;
constexpr float kEyesUnitOfHeight = 0.0141f;
```

#### Define Data Structures
```cpp
struct EyeTheme {
    int stops[4];  // The iris, from its bright middle to its edge (0xRRGGBB)
    int socket;
    int pupil;
    int lid;
};

struct EyeShape {
    float rx;      // The eye's half width, in the units
    float ry;      // The eye's half height, in the units
    bool triangle; // A soft triangle, not an ellipse
};

struct EyesView {
    bool nearby = false;
    double distance = 0;
    double closeness = 0;
    double dx[2]{};
    double dy[2]{};
    bool excite = false;
};

struct EyesState {
    double pupilX[2]{};
    double pupilY[2]{};
    double velocityX[2]{};
    double velocityY[2]{};
    double width = kEyePupilWidth;
    double widthVelocity = 0;
    double height = kEyePupilHeight;
    double heightVelocity = 0;
    double targetWidth = kEyePupilWidth;
    double targetHeight = kEyePupilHeight;
    double lid = 0;
    double bounce = 0;
    double bounceVelocity = 0;
    bool blinking = false;
    double blinkTime = 0;
    double blinkAt = 0;
    double glanceAt = 0;
    double glanceUntil = 0;
    double glanceX = 0;
    double glanceY = 0;
    double glanceSkew = 1;
    double relaxAt = 0;
    double excitedFrom = 0;
    double excitedUntil = 0;
    bool wasExcited = false;
    bool wasNear = false;
    bool planned = false;
    uint64_t seed = 0x9E3779B97F4A7C15ull;

    void Reset();
    double Random();
    void Plan(double now);
    bool WasNear() const;
    bool Due(double now) const;
    void Blink();
    static double BlinkLid(double t);
    void StartGlance(double now, const EyeShape& shape);
    static bool Settled(bool moving, double& value, double& velocity, double target);
    bool Step(double now, double dt, const EyesView& view, const EyeShape& shape);
    void Wobble(double now, float* lift, float* wide, float* tall) const;
    std::wstring Signature(double now) const;
};
```

#### Define Themes and Shapes
```cpp
constexpr EyeTheme kEyeThemes[] = {
    {{0xB5FF36, 0x10B981, 0x047857, 0x022C22}, 0x020617, 0x020617, 0x05070A},  // Emerald (Toothless)
    {{0xD8FBFF, 0x38BDF8, 0x0369A1, 0x082F49}, 0x020617, 0x020617, 0x061827},  // Ocean blue
    {{0xFFF1A8, 0xF59E0B, 0xC2410C, 0x431407}, 0x1C1008, 0x160B05, 0x160B05},  // Sunset amber
    {{0xF5D0FE, 0xC084FC, 0x7E22CE, 0x2E1065}, 0x10051D, 0x090313, 0x090313},  // Mystic violet
    {{0xFECACA, 0xEF4444, 0x991B1B, 0x450A0A}, 0x180606, 0x100303, 0x100303},  // Crimson
    {{0xFFFFFF, 0xA5F3FC, 0x0891B2, 0x164E63}, 0x03151B, 0x020B10, 0x020B10},  // Arctic ice
};

constexpr EyeShape kEyeShapes[] = {
    {16, 22, false},  // Toothless
    {20, 20, false},  // Round
    {22, 14, false},  // Wide oval
    {23, 12, false},  // Almond
    {22, 19, true},   // Soft triangle
};
```

#### Update Helper Functions to Use g_settings
```cpp
const EyeTheme& ChosenEyeTheme() {
    return kEyeThemes[std::clamp(g_settings.islandEyeTheme, 0,
                                 (int)std::size(kEyeThemes) - 1)];
}

const EyeShape& ChosenEyeShape() {
    return kEyeShapes[std::clamp(g_settings.islandEyeShape, 0,
                                 (int)std::size(kEyeShapes) - 1)];
}
```

#### Add Drawing Function
```cpp
void DrawEyes(ID2D1RenderTarget* target,
              ID2D1Factory* factory,
              ID2D1SolidColorBrush* brush,
              const D2D1_RECT_F& rect,
              const EyesState& eyes,
              const EyeTheme& theme,
              const EyeShape& shape,
              float opacity,
              double now);
```

---

### 5. Island Class Declaration (island/087_island.hpp)

**Purpose:** Add member variables and method declarations to the Island class.

#### Add Member Variables
```cpp
class Island final : public DropTarget::Receiver {
    // ... existing members ...
    // The dragon's eyes (islandEyes, see EyesState): whether they're on the
    // pill and seen (their watch timer runs), whether something moves (and
    // frames run for it), the time gathered towards their next step, where the
    // mouse was when the timer last saw it move, and whether a notification
    // already excited them.
    EyesState m_eyes;
    bool m_eyesRunning = false;
    bool m_eyesMoving = false;
    bool m_eyesNotified = false;
    double m_eyesSince = 0;
    POINT m_eyesCursor{-1, -1};
    // ... other members ...
};
```

#### Add Method Declarations
```cpp
void UpdateEyesTimer();
void OnEyesTimer();
bool StepEyes(double dt);
void BlinkEyes();
const IslandSlot* EyesSlot() const;
bool EyesAlerted() const;
EyesView EyesLook(const IslandSlot& slot) const;
```

---

### 6. Island Implementation - GroupWanted (island/108_island.hpp)

**Purpose:** Determine when the eyes should be shown.

#### Add GroupWanted Case
```cpp
bool Island::GroupWanted(PillGroup group) const {
    // ... existing logic ...
    switch (group) {
        // ... existing cases ...
        case PillGroup::Shelf:
            return g_settings.islandShelf && !Shelf().empty();
        case PillGroup::Eyes:
            return g_settings.islandEyes;
        case PillGroup::Pet:
            return g_settings.islandPet || g_settings.islandEyes;
        // ... other cases ...
    }
}
```

---

### 7. Island Implementation - Destroy (island/110_island.hpp)

**Purpose:** Clean up resources when the island is destroyed.

#### Add Timer Kill
```cpp
void Island::Destroy() {
    // ... existing cleanup ...
    if (m_hwnd) {
        KillTimer(m_hwnd, kBannerTimerId);
        KillTimer(m_hwnd, kBannerClickTimerId);
        KillTimer(m_hwnd, kMediaTimerId);
        KillTimer(m_hwnd, kEyesTimerId);  // Added for eyes
        KillTimer(m_hwnd, kSongTimerId);
    }
    // ... other cleanup ...
}
```

---

### 8. Island Implementation - Layout (island/113_island.hpp)

**Purpose:** Create the eyes slot in the pill layout.

#### Add Layout Case
```cpp
void Island::Layout() {
    // ... existing layout logic ...
    switch (group) {
        // ... existing cases ...
        case PillGroup::Eyes: {
            // Two eyes, as wide as their shape asks (see EyesWidth).
            const float eyesWidth = EyesWidth(ChosenEyeShape(), height);
            m_slots.push_back({IslandItem::Eyes,
                               {x, 0, x + eyesWidth, height},
                               L"",
                               kEyesFont});
            x += eyesWidth + spacing;
            break;
        }
        // ... other cases ...
    }
}
```

---

### 9. Island Implementation - Render (island/115_island.hpp)

**Purpose:** Add eyes to the render pipeline.

#### Add Timer Update
```cpp
void Island::Render(bool force) {
    // ... existing logic ...
    UpdateVisualizerTimer();
    UpdateFillTimer();
    UpdateEyesTimer();  // Added for eyes
    UpdatePetTimer();
    // ... other updates ...
}
```

#### Add Render Signature
```cpp
// The eyes' look (the colors and shape too), when they're on the pill.
if (EyesSlot()) {
    key += m_eyes.Signature(NowSeconds());
}
```

#### Add Drawing Case
```cpp
// In the render loop over slots:
if (slot.font == kEyesFont) {
    DrawEyes(target, m_d2d.get(), brush.get(), slot.rect, m_eyes,
             ChosenEyeTheme(), ChosenEyeShape(),
             contentOpacity * std::clamp(slot.scale, 0.0f, 1.0f),
             NowSeconds());
    continue;
}
```

---

### 10. Island Implementation - AnimationFrame (island/117_island.hpp)

**Purpose:** Step the eyes animation during each frame.

#### Add Animation Step
```cpp
void Island::AnimationFrame() {
    // ... existing animation logic ...
    // The visualizer's bars, while they're on the pill.
    if (m_vizRunning) {
        StepVisualizer(dt);
        apps = true;
    }
    // The dragon's eyes, only while something moves (they ask to go on).
    if (m_eyesRunning && StepEyes(dt)) {
        apps = true;
    }
    // ... other animation ...
}
```

---

### 11. Island Implementation - ItemTip (island/116_island.hpp)

**Purpose:** Provide tooltip text for the eyes.

#### Add Tooltip Case
```cpp
std::wstring Island::ItemTip(IslandItem item, const std::wstring& text) const {
    // ... existing cases ...
    if (item == IslandItem::Visualizer) {
        return Tr(L"Audio visualizer", L"Visualizador de áudio");
    }
    if (item == IslandItem::Eyes) {
        return Tr(L"Dragon eyes (click to blink)",
                  L"Olhos de dragão (clique para piscar)");
    }
    // ... other cases ...
}
```

---

### 12. Island Implementation - OnClick (island/123_island.hpp)

**Purpose:** Handle click events on the eyes.

#### Add Click Handler
```cpp
void Island::OnClick(IslandItem item, const std::wstring& appId) {
    switch (item) {
        // ... existing cases ...
        case IslandItem::Shelf:
            TogglePanel(m_shelfPanel, item);
            break;
        case IslandItem::Eyes:
            BlinkEyes();
            break;
        // ... other cases ...
    }
}
```

#### Add Timer Handler
```cpp
static constexpr TimerCall kTimerCalls[] = {
    // ... existing timers ...
    {kHoverOpenTimerId, &Island::HoverOpen, false},
    {kHoverCloseTimerId, &Island::HoverCloseTick, false},
    {kOrderKeysTimerId, &Island::CheckOrderKeys, false},
    {kEyesTimerId, &Island::OnEyesTimer, false}  // Added for eyes
};
```

---

### 13. Island Implementation - Eyes Methods (island/118_island.hpp)

**Purpose:** Implement the eyes-specific methods.

#### Implement EyesSlot
```cpp
const IslandSlot* Island::EyesSlot() const {
    for (const auto& slot : m_slots) {
        if (slot.item == IslandItem::Eyes) {
            return &slot;
        }
    }
    return nullptr;
}
```

#### Implement EyesAlerted
```cpp
bool Island::EyesAlerted() const {
    return m_unseen || m_bannerAmount > 0.5;
}
```

#### Implement EyesLook
```cpp
EyesView Island::EyesLook(const IslandSlot& slot) const {
    EyesView view;
    POINT cursor{};
    if (!GetCursorPos(&cursor) || !ScreenToClient(m_hwnd, &cursor)) {
        return view;
    }
    const EyeShape& shape = ChosenEyeShape();
    const float unit = EyesUnit(slot.rect, shape);
    const float middleX = (slot.rect.left + slot.rect.right) / 2;
    const float middleY = (slot.rect.top + slot.rect.bottom) / 2;
    const double away = std::hypot((double)cursor.x - middleX,
                                   (double)cursor.y - middleY);
    const double radius = kEyesRadius * (double)m_scale;
    if (away > radius) {
        return view;
    }
    view.nearby = true;
    view.distance = away / m_scale;
    view.closeness = std::clamp(1 - away / radius, 0.0, 1.0);
    for (int e = 0; e < 2; e++) {
        const float x =
            middleX + (e == 0 ? -1.0f : 1.0f) * (shape.rx + 4) * unit;
        view.dx[e] = cursor.x - x;
        view.dy[e] = cursor.y - middleY;
    }
    return view;
}
```

#### Implement UpdateEyesTimer
```cpp
void Island::UpdateEyesTimer() {
    const bool shown = m_hwnd && !m_away && !m_minimized && !m_barHidden &&
                       AnimationLevel() < 2 && EyesSlot();
    if (shown == m_eyesRunning) {
        return;
    }
    m_eyesRunning = shown;
    m_eyes.Reset();
    if (shown) {
        m_eyesNotified = EyesAlerted();
        m_eyesMoving = true;
        m_eyesSince = kEyesFrameSeconds;
        SetTimer(m_hwnd, kEyesTimerId, kEyesWatchMs, nullptr);
        StartAnimating();
    } else {
        m_eyesMoving = false;
        if (m_hwnd) {
            KillTimer(m_hwnd, kEyesTimerId);
        }
    }
}
```

#### Implement StepEyes
```cpp
bool Island::StepEyes(double dt) {
    m_eyesSince += dt;
    if (m_eyesSince < kEyesFrameSeconds) {
        return m_eyesMoving;
    }
    const double elapsed = std::min(m_eyesSince, 0.1);
    m_eyesSince = 0;
    const IslandSlot* slot = EyesSlot();
    if (!slot) {
        m_eyesMoving = false;
        return false;
    }
    EyesView view = EyesLook(*slot);
    const bool alerted = EyesAlerted();
    view.excite = alerted && !m_eyesNotified;
    m_eyesNotified = alerted;
    m_eyesMoving =
        m_eyes.Step(NowSeconds(), elapsed, view, ChosenEyeShape());
    return m_eyesMoving;
}
```

#### Implement OnEyesTimer
```cpp
void Island::OnEyesTimer() {
    const IslandSlot* slot = m_eyesRunning ? EyesSlot() : nullptr;
    if (!slot) {
        return;
    }
    if (m_eyesMoving) {
        if (!Animating()) {
            StartAnimating();
        }
        return;
    }
    bool wake = m_eyes.Due(NowSeconds()) || EyesAlerted() != m_eyesNotified;
    POINT cursor{};
    if (!wake && GetCursorPos(&cursor) &&
        (cursor.x != m_eyesCursor.x || cursor.y != m_eyesCursor.y)) {
        m_eyesCursor = cursor;
        wake = m_eyes.WasNear() || EyesLook(*slot).nearby;
    }
    if (wake) {
        m_eyesMoving = true;
        m_eyesSince = kEyesFrameSeconds;
        StartAnimating();
    }
}
```

#### Implement BlinkEyes
```cpp
void Island::BlinkEyes() {
    if (!m_eyesRunning) {
        return;
    }
    m_eyes.Blink();
    m_eyesMoving = true;
    m_eyesSince = kEyesFrameSeconds;
    StartAnimating();
}
```

---

## Settings Integration (settings/046_settings.hpp, 047_settings.hpp, 105_settings.hpp)

**Purpose:** Add settings UI and choice handlers.

#### Add IslandPref Enums
```cpp
enum class IslandPref {
    // ... existing prefs ...
    // The dragon's eyes, and their colors and shape (kChoiceEyeTheme,
    // kChoiceEyeShape).
    Eyes,
    EyeTheme,
    EyeShape,
    // ... other prefs ...
};
```

#### Add IslandPrefInfo
```cpp
const IslandPrefInfo kIslandPrefs[] = {
    // ... existing entries ...
    {IslandPref::Eyes, L"islandEyes", 0xE7B3,
     L"Dragon eyes that follow the mouse", L"Olhos de dragão que seguem o mouse"},
    {IslandPref::EyeTheme, L"islandEyeTheme", 0xE790, L"Eyes' colors",
     L"Cores dos olhos"},
    {IslandPref::EyeShape, L"islandEyeShape", 0xE7B3, L"Eyes' shape",
     L"Formato dos olhos"},
    // ... other entries ...
};
```

#### Add Choice Enums
```cpp
enum ChoiceId {
    // ... existing choices ...
    // The dragon eyes' colors and shape (islandEyeTheme, islandEyeShape).
    kChoiceEyeTheme,
    kChoiceEyeShape,
    // ... other choices ...
};
```

#### Add Choice Options
```cpp
std::wstring ChoiceOption(int id, int index) {
    // ... existing options ...
    case kChoiceEyeTheme:
        return index == 0   ? Tr(L"Emerald (Toothless)", L"Esmeralda (Banguela)")
               : index == 1 ? Tr(L"Ocean blue", L"Azul oceano")
               : index == 2 ? Tr(L"Sunset amber", L"Âmbar do pôr do sol")
               : index == 3 ? Tr(L"Mystic violet", L"Violeta místico")
               : index == 4 ? Tr(L"Crimson", L"Carmesim")
                            : Tr(L"Arctic ice", L"Gelo do Ártico");
    case kChoiceEyeShape:
        return index == 0   ? Tr(L"Toothless", L"Banguela")
               : index == 1 ? Tr(L"Round", L"Redondo")
               : index == 2 ? Tr(L"Wide oval", L"Oval largo")
               : index == 3 ? Tr(L"Almond", L"Amêndoa")
                            : Tr(L"Soft triangle", L"Triângulo suave");
    // ... other options ...
}
```

#### Add Choice Count
```cpp
int ChoiceCount(int id) {
    // ... existing counts ...
    case kChoiceEyeTheme:
        return (int)std::size(kEyeThemes);
    case kChoiceEyeShape:
        return (int)std::size(kEyeShapes);
    // ... other counts ...
}
```

#### Add Choice Value
```cpp
int ChoiceValue(int id) {
    // ... existing values ...
    case kChoiceEyeTheme:
        return g_settings.islandEyeTheme;
    case kChoiceEyeShape:
        return g_settings.islandEyeShape;
    // ... other values ...
}
```

#### Add Choice Disabled
```cpp
bool ChoiceDisabled(int id) {
    // ... existing checks ...
    case kChoiceEyeTheme:
    case kChoiceEyeShape:
        return !g_settings.islandEyes;
    // ... other checks ...
}
```

#### Add Settings Field Mapping
```cpp
static constexpr PrefField kPrefFields[] = {
    // ... existing fields ...
    {IslandPref::Eyes, &IslandSettings::islandEyes, 0},
    {IslandPref::EyeTheme, &IslandSettings::islandEyeTheme, 0,
     (int)std::size(kEyeThemes) - 1},
    {IslandPref::EyeShape, &IslandSettings::islandEyeShape, 0,
     (int)std::size(kEyeShapes) - 1},
    // ... other fields ...
};
```

---

## Checklist for Adding New Features

When adding a new feature similar to dragon eyes, follow this checklist:

### 1. Foundation Layer
- [ ] Add enum value to `IslandItem` (foundation/012_windows_utils.hpp)
- [ ] Add to `HasItemTip` if needed
- [ ] Add font constant (if rendering is custom)
- [ ] Add settings fields to IslandSettings (foundation/001_island_theme.hpp)

### 2. Settings Layer
- [ ] **CRITICAL:** Check current PillGroup count (must be ≤ 128)
- [ ] If at 128, remove an existing group first (see "Removing a PillGroup" below)
- [ ] Add enum to `PillGroup` (settings/044_settings.hpp)
- [ ] Add `PillGroupInfo` entry
- [ ] Add `PillGroupPref` mapping
- [ ] Add `IslandPref` enum
- [ ] Add `IslandPrefInfo` entry
- [ ] Add `ChoiceId` enum for any options
- [ ] Implement `ChoiceOption` for display names
- [ ] Implement `ChoiceCount` for number of options
- [ ] Implement `ChoiceValue` to get current value
- [ ] Implement `ChoiceDisabled` for conditional UI
- [ ] Add field to `kPrefFields` mapping (settings/105_settings.hpp)

### 3. Render Layer
- [ ] Create or extend render file (render/XXX.hpp)
- [ ] Define constants and data structures
- [ ] Implement drawing functions
- [ ] Add helper functions using g_settings

### 4. Island Class (087_island.hpp)
- [ ] Add member variables
- [ ] Add method declarations

### 5. Island Implementation
- [ ] Add `GroupWanted` case (island/108_island.hpp)
- [ ] Add timer cleanup in `Destroy` (island/110_island.hpp)
- [ ] Add layout case in `Layout` (island/113_island.hpp)
- [ ] Add render signature and drawing in `Render` (island/115_island.hpp)
- [ ] Add animation step in `AnimationFrame` (island/117_island.hpp)
- [ ] Add tooltip in `ItemTip` (island/116_island.hpp)
- [ ] Add click handler in `OnClick` (island/123_island.hpp)
- [ ] Add timer handler in `HandleMessage` (island/123_island.hpp)
- [ ] Implement helper methods (island/118_island.hpp or appropriate file)

### 6. Main File (local@menu-bar-v2.wh.cpp)
- [ ] Include the new render file if created

---

## Removing a PillGroup

When the PillGroup limit is reached (it was 64 when this was written, before `PillMask` was widened to 128 bits), you must remove an existing group before adding a new one. Below is the process used to remove `GlazeWorkspaces` (a niche feature for GlazeWM users).

### Files to Update

#### 1. settings/044_settings.hpp
- Remove from `PillGroup` enum
- Remove from `IslandPref` enum
- Remove from `kPillGroupInfo` array
- Remove from `kIslandPrefs` array
- Remove from `kGroupPrefs` array
- Remove from `GroupBefore` function (if present)

#### 2. foundation/001_island_theme.hpp
- Remove the corresponding boolean field from `IslandSettings` struct
- Remove related preference dependencies in panel control files

#### 3. settings/105_settings.hpp
- Remove the entry from `kPrefFields` array

#### 4. island/XXX_island.hpp files
- Remove switch case from `GroupWanted` (island/108_island.hpp)
- Remove layout case from `Layout` (island/113_island.hpp)
- Remove any watch/update logic if the group had external dependencies (island/116_island.hpp)

#### 5. taskbar/045_tray.hpp
- Remove from any switch statements for notch or tray logic

#### 6. panels/092_control_panel.hpp & 093_control_panel.hpp
- Remove UI description strings
- Remove from settings sections
- Remove from dependency mappings (049_control_panel.hpp)

#### 7. foundation/012_windows_utils.hpp
- Update comments if they reference the removed group

### Example: GlazeWorkspaces Removal

The `GlazeWorkspaces` group was removed because:
- It was a niche feature (GlazeWM window manager integration)
- It had external dependencies (GlazeWM IPC)
- The codebase had reached 65 groups, exceeding the 64 limit of the time

**Removed from:**
- `PillGroup::GlazeWorkspaces` enum value
- `IslandPref::GlazeWorkspaces` enum value
- `IslandSettings::islandGlazeWorkspaces` field
- All switch cases in layout and rendering
- GlazeWM watch thread logic (disabled in UpdateGlazeWatch)
- Settings UI entries

**Kept:**
- `IslandPref::GlazeHideEmpty` (still used for GlazeWM compatibility if re-added later)
- `IslandItem::GlazeWorkspace` (enum value kept for potential future use)
- GlazeWM IPC infrastructure (kept for potential future use)

### After Removal

1. Delete the generated output file to force regeneration:
   ```bash
   del output\local@menu-bar-v2.wh.cpp
   ```

2. Regenerate and build:
   ```bash
   python tools/mods.py generate menu-bar-v2
   python tools/mods.py build menu-bar-v2
   ```

3. Verify the static assertion passes:
   ```
   static_assert(kPillGroups <= 128 && ...);
   ```

---

## Key Patterns

### Timer Pattern
```cpp
// 1. Define timer ID constant
constexpr UINT_PTR kFeatureTimerId = 63;

// 2. Add to Island class member variables
bool m_featureRunning = false;

// 3. Kill in Destroy
KillTimer(m_hwnd, kFeatureTimerId);

// 4. Add to timer calls array
{kFeatureTimerId, &Island::OnFeatureTimer, false}

// 5. Implement update method
void Island::UpdateFeatureTimer() {
    const bool shown = /* condition to show */;
    if (shown == m_featureRunning) return;
    m_featureRunning = shown;
    if (shown) {
        SetTimer(m_hwnd, kFeatureTimerId, kIntervalMs, nullptr);
        StartAnimating();
    } else {
        KillTimer(m_hwnd, kFeatureTimerId);
    }
}
```

### Animation Pattern
```cpp
// 1. Add to AnimationFrame
if (m_featureRunning && StepFeature(dt)) {
    apps = true;
}

// 2. Implement step method
bool Island::StepFeature(double dt) {
    // Update state
    // Return true if still animating
}
```

---

## Toothless Duplicates (PillGroup::ToothlessEyes, PillGroup::ToothlessPet)

Two more pills are duplicates of the ones above, wrapped in Toothless' head
(the line art of `design/ToothlessHead.html`). Each is its own group, setting,
item and font, so it can be switched on, moved and hidden on its own, and the
originals are untouched.

| Pill                    | Group / pref / setting                                                         | Item                        | Font                      | Drawn by                       |
| ----------------------- | ------------------------------------------------------------------------------ | --------------------------- | ------------------------- | ------------------------------ |
| Dragon eyes in the head | `PillGroup::ToothlessEyes`, `IslandPref::ToothlessEyes`, `islandToothlessEyes` | `IslandItem::ToothlessEyes` | `kToothlessEyesFont` (30) | `DrawToothlessHead`            |
| Faísca in the head      | `PillGroup::ToothlessPet`, `IslandPref::ToothlessPet`, `islandToothlessPet`    | `IslandItem::ToothlessPet`  | `kToothlessPetFont` (31)  | `Island::DrawPillToothlessPet` |

### Render files (render/)

| File                         | Purpose                                                                                                                          |
| ---------------------------- | -------------------------------------------------------------------------------------------------------------------------------- |
| `028_eyes.hpp`               | `DrawPetFaisca`; calls `DrawToothlessPetBody` in place of her ball and eyes when drawing the duplicate                           |
| `028_dragon_eyes.hpp`        | `DrawEye` (one eye on its own, so the eyes can sit in the head's sockets); `DrawEyes` calls it for both eyes                     |
| `028_toothless_head_art.hpp` | The head's line art as drawing commands (silhouette, sockets, fins, horns, ridges, creases, brows, muzzle)                       |
| `028_toothless_head.hpp`     | `DrawToothlessHeadAt` (head at a point, any scale/lean/lift, with eyes in it) and `DrawToothlessHead` (head in a slot)           |
| `028_toothless_pet.hpp`      | `DrawToothlessPetBody`: Faísca's `PetAnim` turned into `EyesState` (where she looks, blinks, how open her eyes are) for the head |

### ToothlessEyes

Same pattern as the dragon eyes above, with its own copies of everything:
`kToothlessEyesTimerId` (103), `m_toothlessEyes` (`EyesState`) and the
`m_toothlessEyesRunning/Moving/Notified/Since/Cursor` members,
`UpdateToothlessEyesTimer`, `OnToothlessEyesTimer`, `StepToothlessEyes`,
`BlinkToothlessEyes`, `ToothlessEyesSlot`, `ToothlessEyesAlerted` and
`ToothlessEyesLook` (island/118_island.hpp). The eyes' look is measured from
their sockets in the head, not from side by side in the slot. Colors and shape
are fixed (`kEyeThemes[0]`, `kEyeShapes[0]`); the head leans towards where the
eyes look and bounces when they get excited.

### ToothlessPet

Reuses Faísca's whole animation (`PetAnim`, `m_petToothless`, stepped by
`StepPets` with the other two pets) and only changes how the body is drawn.
It is simpler than the pill pet: no window to leave the pill for and no bubble
(`Island::DrawPillToothlessPet`, island/111_island.hpp). Her eyes are crimson
when she is angry and ocean blue when she is down (`ToothlessPetTheme`).

With `islandToothlessPetEyes` the pill shows the dragon's eyes
(`Island::DrawToothlessPetEyes`, the same eyes the head has, looking and
blinking as the pet does) and the head fades in while the mouse is over it or
while it reacts (`Island::ToothlessPetHeadWanted`); without it the head is
always shown.

#### Each pet its own, and the Toothless tab

Faísca and Toothless' pet are separate instances in what they read: each
reacts to the PC by its own switches (`PetReactionOn(which, toothless)`,
`islandToothlessPetReacts`, `...ReactAll` and the `islandToothlessPetReact*`
ones; `PetListens` is true while any pet that's on reacts), and dances and
has its personality by its own (`islandToothlessPetDance`,
`islandToothlessPetPersonality`; the panel's pet by `m_toothless`). The
Toothless tab no longer shows Faísca's `islandPetLine` (Toothless has no pet
on the hidden island, so his room and height there are not shown either), and
has the plain dragon eyes (`islandEyes`, their colors and shape), as an
instance of their own beside his head's (`islandToothlessEyes`) and his
pet's. The tab's icon is `kGlyphToothless`, the crescent moon (a Night
Fury): Segoe's icon fonts have no dragon.

Their runtime state is separate too, picked by a `PetId`
(`foundation/001_pet_id.hpp`; `kPetKeys` maps it to that pet's settings):

* mood, need, boredom, sleep, notification and PC load (`PetMind`,
  `m_petMinds`);
* care, first day and game records (`g_petCare`, stored under
  `toothlessPet...` keys for Toothless, who starts fresh);
* sounds, their throttle and log (`g_petSoundSetup`, `g_petLogs`), and each
  tab's sound cards;
* the music apps it dances to, its colors, size, glow and panel
  (`m_petPanel`, `m_toothlessPetPanel`).

What both see of the PC (asleep, Do not disturb, a file held over the island)
is one state.

#### Eyes following the mouse

A pet's own look (`PetAnim::eyeX`/`eyeY`) goes where her mood and her acts look
(lonely, focus and sleep even pin it), so the eyes on the pill did not follow
the mouse the way the plain dragon eyes do. They now do it the same way
`islandEyes` does (`EyesLook`, `StepEyes`, `OnEyesTimer`), for Toothless' pet
only:

* `m_toothlessPetEyes` (`EyesState`) is stepped from `AnimationFrame`
  (`Island::StepToothlessPetEyes`) and watched by its own timer
  (`kToothlessPetEyesTimerId`, 104, `OnToothlessPetEyesTimer`), which wakes it
  only when the mouse moves near the eyes (or just left them). It runs and
  stops with the pet (`UpdateToothlessPetEyesTimer`, from `UpdatePetTimer`)
  and only with `islandToothlessPetFollow` on.
* Only its pupils are used: `PetAnim::gazeX/gazeY`, as much as
  `PetAnim::gazeWeight` says (1 while the mouse is within the same radius as
  the plain eyes, 0 otherwise and asleep). `ToothlessPetEyes` blends them over
  the pet's own look, so the blinks, the lids and the moods stay hers and the
  head that fades in on hover looks the same way.
* A step that moves the pupils enough to see gives the pet a new picture
  (`m_petPicture`), so only where the pet is drawn is drawn again.
* `StepPets` and `PetPanel::StepPet` read `islandToothlessPetFollow` for
  Toothless (they read Faísca's `islandPetFollow` before, so his own tab's
  switch did nothing).

#### Panel and games

A click opens the same `PetPanel` as Faísca's, told which one it is with
`PetPanel::SetToothless` right before it opens (`m_toothless`). Everything the
panel draws for the pet reads `m_toothless` (through `Color()`, `GamesOn()`
and the mood-color setting) instead of Faísca's settings:

| What                       | Faísca               | Toothless (`m_toothless`)       |
| -------------------------- | -------------------- | ------------------------------- |
| Home view pet (`DrawMain`) | her ball and eyes    | the head with the dragon's eyes |
| Games' pet (`DrawGamePet`) | her ball and eyes    | the head with the dragon's eyes |
| Color (`Color()`)          | `PetColor()`         | `ToothlessPetColor()`           |
| Mood color                 | `islandPetMoodColor` | `islandToothlessPetMoodColor`   |
| Games on                   | `islandPetGames`     | `islandToothlessPetGames`       |

The games are the same ones (`PetGames`) and play the same; only the
character changes. `DrawGamePet` is static and gets the panel as `host`, so
it reads `panel->m_toothless` and passes it to `DrawPetFaisca`. The games'
chrome (the tabs' pill, the stage handed to `PetGames::Select`, the Play
button in `DrawSide`) takes `Color()`, so it is tinted with Toothless' color,
not Faísca's. Any new drawing in the panel that wants "her color" must use
`Color()`, never `PetColor()` directly. (The pill's `Island::PetStyleNow`
still gives every pill pet, Toothless' too, Faísca's color and mood-color
setting; only the panel uses Toothless' own.)

### Where each one is wired in

Settings: `PillGroup`, `kPillGroupInfo`, `IslandPref`, `kIslandPrefs` and
`kGroupPrefs` (settings/044), `GroupBefore` (placed after `Eyes` / `Pet`),
`kPrefFields` (settings/105), the Tools section of the control panel
(panels/093). Foundation: `IslandSettings` fields (foundation/001),
`IslandItem`, `HasItemTip`, the font constants (foundation/012). Island:
`GroupWanted` (108), `Destroy` (110), `Layout` (113), `Render` (115),
`AnimationFrame` (117), `ItemTip` (116), `OnClick` and the timer table (123),
the members and declarations (087). Tray: `DefaultNotchSide` (taskbar/045),
where `ToothlessPet` goes with `Pet`.

---

## Related Files Summary

| File                             | Purpose                    | Changes Made                                        |
| -------------------------------- | -------------------------- | --------------------------------------------------- |
| settings/044_settings.hpp        | Pill groups and mappings   | Added Eyes enum, info, pref mapping                 |
| foundation/012_windows_utils.hpp | Core enums and constants   | Added IslandItem::Eyes, kEyesFont                   |
| foundation/001_island_theme.hpp  | Settings structure         | Added islandEyes, islandEyeTheme, islandEyeShape    |
| render/028_dragon_eyes.hpp       | Eyes rendering             | Complete implementation of eyes rendering           |
| island/087_island.hpp            | Island class declaration   | Added member variables and method declarations      |
| island/108_island.hpp            | GroupWanted logic          | Added Eyes case                                     |
| island/110_island.hpp            | Cleanup logic              | Added timer kill                                    |
| island/113_island.hpp            | Layout logic               | Added Eyes slot creation                            |
| island/115_island.hpp            | Render logic               | Added timer update, signature, drawing              |
| island/117_island.hpp            | Animation logic            | Added eyes stepping                                 |
| island/116_island.hpp            | Tooltip logic              | Added Eyes tooltip                                  |
| island/123_island.hpp            | Click and message handling | Added click handler, timer handler                  |
| island/118_island.hpp            | Helper methods             | Implemented all eyes methods                        |
| settings/046_settings.hpp        | Choice enums               | Added kChoiceEyeTheme, kChoiceEyeShape              |
| settings/047_settings.hpp        | Choice implementations     | Added option names, counts, values, disabled checks |
| settings/105_settings.hpp        | Settings field mapping     | Added eyes fields to kPrefFields                    |

---

## Final Notes

### PillGroup Count Management

**ALWAYS check the PillGroup count before adding a new feature:**

1. Open `src/menu_bar_v2/settings/044_settings.hpp`
2. Count the entries in the `PillGroup` enum (excluding `Count`)
3. If count == 128, you MUST remove an existing group first
4. Document which group was removed and why in this file
5. Update the "Current count" in the "Important Constraints" section

**Why this matters:**
- The codebase uses `PillMask` (a struct of two `uint64_t` words) for bit masks to track per-app hidden groups
- This limits the number of groups to 128 (the number of bits in a `PillMask`)
- Exceeding this limit causes a static assertion failure at compile time
- The assertion is: `static_assert(kPillGroups <= 128 && ...)`

**History of PillGroup removals:**
- **2026-12-09:** Removed `GlazeWorkspaces` (GlazeWM window manager integration) to make room for new features. This was a niche feature with external dependencies.

**Future considerations:**
- Consider removing niche features before widely-used ones
- Features with external dependencies (like GlazeWM, komorebi) are good candidates for removal
- Infrastructure (IPC code, enum values) can be kept to make re-adding easier later
