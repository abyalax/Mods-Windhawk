#pragma once
// An island's window (none without one).
HWND IslandWindow(const Island* island);

// A list taller than the room it has in a panel, scrolled with the mouse
// wheel: it glides to where the wheel sends it (a spring, so a notch never
// jumps), and a thin bar shows while it moves (see Panel::DrawScrollBar).
struct SmoothScroll {
    double offset = 0;
    double velocity = 0;
    double target = 0;
    // The room shown, and the list's whole height.
    float viewport = 0;
    float content = 0;
    // The bar's opacity (0 to 1), and when the wheel last turned.
    double bar = 0;
    double barVelocity = 0;
    double lastWheel = -10;

    float Max() const { return std::max(0.0f, content - viewport); }
    float Offset() const { return (float)offset; }
    void Reset() {
        offset = velocity = target = 0;
        bar = barVelocity = 0;
        lastWheel = -10;
    }
    // A new layout: the list may be shorter now.
    void SetSizes(float viewportHeight, float contentHeight) {
        viewport = viewportHeight;
        content = contentHeight;
        target = std::clamp(target, 0.0, (double)Max());
    }
    // Returns true if it's going somewhere else.
    bool Wheel(int delta, float step) {
        if (Max() <= 0) {
            return false;
        }
        lastWheel = NowSeconds();
        StartIslandAnimation();
        const double to = std::clamp(
            target - (double)delta / WHEEL_DELTA * step, 0.0, (double)Max());
        if (to == target) {
            return false;
        }
        target = to;
        return true;
    }
    // Brings a part of the list (from `top` to `bottom`) into view.
    void ShowRange(float top, float bottom) {
        if (top < target) {
            target = top;
        } else if (bottom > target + viewport) {
            target = bottom - viewport;
        }
        target = std::clamp(target, 0.0, (double)Max());
        StartIslandAnimation();
    }
    // Returns true while it moves (or its bar is still to fade away).
    bool Animate(double dt) {
        target = std::clamp(target, 0.0, (double)Max());
        const bool moving = SpringTowards(offset, velocity, target, 0.32, dt);
        const bool recent = NowSeconds() - lastWheel < 0.8;
        const bool fading = SpringTowards(
            bar, barVelocity, (moving || recent) && Max() > 0 ? 1 : 0, 0.3, dt);
        return moving || fading || recent;
    }
};

// A list's scroll bar without the panel (see Panel::ScrollThumb): its
// thumb in a bar as tall as the list's room (`room`, its ends `inset` in),
// as tall as the part in view (`minimum` at least) and as far down as the
// list is scrolled (`offset`, of the most it scrolls, `max`). `top` is from
// the bar's top.
struct ScrollThumbSpot {
    float top;
    float height;
};
ScrollThumbSpot ScrollThumbIn(float room,
                              float inset,
                              float minimum,
                              float content,
                              float max,
                              float offset) {
    const float track = room - inset * 2;
    const float height =
        content > 0 ? std::max(minimum, track * room / content) : track;
    const float travel = track - height;
    return {inset + (max > 0 ? travel * std::clamp(offset / max, 0.0f, 1.0f)
                             : 0),
            height};
}

// Where the list goes with its thumb (`thumb` tall) dragged to `thumbTop`
// (from the bar's top): from its start to its end as the thumb goes down.
double ScrollOffsetForThumb(float room,
                            float inset,
                            float thumb,
                            float max,
                            float thumbTop) {
    const float travel = room - inset * 2 - thumb;
    if (travel <= 0 || max <= 0) {
        return 0;
    }
    return std::clamp((double)(thumbTop - inset) / travel, 0.0, 1.0) * max;
}

// A click on the bar above or below its thumb: a page up or down (most of
// the room, so what was at its edge stays in view), within the list.
double ScrollPageTarget(double target, float room, float max, bool down) {
    const double page = room * 0.9;
    return std::clamp(target + (down ? page : -page), 0.0,
                      (double)std::max(0.0f, max));
}

// Things under the mouse light up smoothly (and back): each is known by a
// key (or its place), with how lit it is (0 to 1), following the mouse with a
// spring. Asked while drawing; the animation moves them.
struct HoverFades {
    struct Entry {
        unsigned long long key;
        double amount;
        double velocity;
        bool on;
        int unseen;
    };
    std::vector<Entry> entries;

    // (`start`: where a new one starts, like a switch shown as it is.)
    float Get(unsigned long long key, bool on, double start = 0) {
        for (auto& entry : entries) {
            if (entry.key == key) {
                entry.unseen = 0;
                if (entry.on != on) {
                    entry.on = on;
                    StartIslandAnimation();
                }
                return (float)std::clamp(entry.amount, 0.0, 1.0);
            }
        }
        entries.push_back({key, start, 0, on, 0});
        if (on != (start >= 1)) {
            StartIslandAnimation();
        }
        return (float)start;
    }
    // Known by its place (to the pixel).
    float Get(const D2D1_RECT_F& rect, bool on) {
        const auto round = [](float v) {
            return (unsigned long long)(long long)std::lround(v) & 0xFFFF;
        };
        return Get((round(rect.left) << 48) | (round(rect.top) << 32) |
                       (round(rect.right) << 16) | round(rect.bottom),
                   on);
    }
    // Returns true while one moves.
    bool Animate(double dt) {
        bool moving = false;
        for (auto& entry : entries) {
            // Not drawn for a long while (another view): it goes out.
            if (++entry.unseen > 600) {
                entry.on = false;
            }
            if (SpringDecoration(entry.amount, entry.velocity,
                                 entry.on ? 1 : 0, 0.2, dt)) {
                moving = true;
            }
        }
        std::erase_if(entries, [](const Entry& entry) {
            return !entry.on && entry.amount <= 0;
        });
        return moving;
    }
    // How lit each one is, for a window that draws again only when what it
    // shows changes.
    std::wstring Signature() const {
        std::wstring signature;
        for (const auto& entry : entries) {
            signature += std::to_wstring(entry.key % 100000) + L":" +
                         std::to_wstring((int)(entry.amount * 60)) + L",";
        }
        return signature;
    }
};

// A key for HoverFades from two numbers.
unsigned long long HoverKey(int a, long long b) {
    return ((unsigned long long)(unsigned)a << 40) ^ (unsigned long long)b;
}

// The weekday a week starts on in the user's region, and the weekdays'
// names (0 is Sunday); the alarms' tab has them, further down.
int FirstWeekday();
std::wstring WeekdayName(int day, bool shortest);

////////////////////////////////////////////////////////////////////////////////
// Panels: windows that open out of the island and close when clicking anywhere
// else. Out of the pill, the pill itself stretches into the panel, like the
// iPhone's Dynamic Island: sideways first, then down, its contents shrinking
// away as the panel's fade in. On the bar, the panel drops out of the clicked
// item.

// The island's font (islandTextFont; empty: Windows' Segoe UI Variable)
// and the clock's (islandClockFont; empty: the island's), from the fonts on
// the PC, kept in the profile (#6648, #6609).
std::wstring g_textFont;
std::wstring g_clockFont;

// The Vice theme's font, without one of your own: Windows' Bahnschrift
// (a road sign's lettering), semi-condensed (see UiStretch).
constexpr WCHAR kViceFont[] = L"Bahnschrift";

// `family` (one of Windows' the island draws with) as chosen: only Segoe UI
// Variable's (its texts) is swapped, never the icons' fonts.
PCWSTR UiFont(PCWSTR family) {
    const bool texts = wcscmp(family, L"Segoe UI Variable Text") == 0 ||
                       wcscmp(family, L"Segoe UI Variable Display") == 0;
    if (texts && !g_textFont.empty()) {
        return g_textFont.c_str();
    }
    if (texts && ViceThemeOn()) {
        return kViceFont;
    }
    return family;
}

// How wide the letters of a font UiFont gave are: the Vice theme's own
// semi-condensed (condensed, its capitals nearly touched at the pill's size;
// this still a fifth narrower than Segoe UI), any other as it is.
DWRITE_FONT_STRETCH UiStretch(PCWSTR font) {
    return font == kViceFont ? DWRITE_FONT_STRETCH_SEMI_CONDENSED
                             : DWRITE_FONT_STRETCH_NORMAL;
}

// The clock's font: its own, or the island's.
PCWSTR ClockFont(PCWSTR family) {
    return g_clockFont.empty() ? UiFont(family) : g_clockFont.c_str();
}

// The fonts chosen, as one number: texts made with others are made again
// (see Panel::m_preparedFonts, Island::UpdateFormats).
size_t FontsKey() {
    const std::hash<std::wstring> hash;
    return (hash(g_textFont) * 31 + hash(g_clockFont)) * 2 +
           (ViceThemeOn() ? 1 : 0);
}

// A panel opening without taking the focus (opened by the mouse resting on
// its item, see Island::HoverOpen): the app in front keeps it.
bool g_panelOpenQuiet = false;

// The Vice theme's neon line (see DrawViceNeon): its brushes and the layer
// that keeps it inside a notch, kept for the target they were made on (the
// target too, so the address of one gone is never taken for a new one's),
// and the colors its gradients were made with (made again for others, see
// IslandTheme::neon).
struct ViceNeonPaint {
    winrt::com_ptr<ID2D1RenderTarget> target;
    winrt::com_ptr<ID2D1LinearGradientBrush> line;
    winrt::com_ptr<ID2D1LinearGradientBrush> glow;
    // A notch's glow, in strokes along its outline, and the real neon's
    // bright core.
    winrt::com_ptr<ID2D1SolidColorBrush> soft;
    winrt::com_ptr<ID2D1Layer> layer;
    float colors[3][3] = {};
    // A notch's glow drawn once (see DrawViceNeon): the picture, where it
    // goes, the outline and the values it was drawn for (stripe, glow,
    // strongest alpha, color); the outline and values of the last frame,
    // to know the shape has stopped moving.
    winrt::com_ptr<ID2D1Bitmap> glowPicture;
    D2D1_RECT_F glowPlace{};
    winrt::com_ptr<ID2D1Geometry> glowOutline;
    float glowKey[6] = {};
    ID2D1Geometry* seenOutline = nullptr;
    float seenKey[6] = {};
};

// The real neon (islandViceFlow): its colors go once along the line in this
// long (mirrored past its ends, so they come back with no seam), and its
// glow breathes in and out in this long.
constexpr double kViceFlowSeconds = 6;
constexpr double kViceBreathSeconds = 4;

// The neon's speed and strength (islandViceSpeed, islandViceStrength,
// percent): 50 is the usual; the speed a third at 0 and three times at
// 100, the strength half at 0 and twice at 100.
constexpr int kViceSliderMin = 0;
constexpr int kViceSliderMax = 100;
constexpr int kViceSliderDefault = 50;
constexpr int kViceSliderStep = 5;

double ViceSpeedFactor() {
    return std::pow(3.0, (g_settings.islandViceSpeed - 50) / 50.0);
}

float ViceStrengthFactor() {
    return (float)std::pow(2.0, (g_settings.islandViceStrength - 50) / 50.0);
}

// The edge of a shape the neon line goes along: the one facing the
// screen's middle (away from the edge the island is against).
enum class ViceSide { Bottom, Top, Right, Left };

// The Vice theme's neon line inside a shape of the island or a panel
// (`shape`, a notch's; else `rect` with its `radius`), along its `side`: a
// thin stripe in its palette's colors (see IslandTheme::neon), and a soft
// glow of its middle color going inward from it, as much as `amount`. Each
// is the shape filled inside its band, so it follows the round corners. A
// notch's stripe and glow go along its `outline` (away from the screen's
// edges) instead, down its curves too. As real neon (islandViceFlow, see
// IslandTheme::realNeon): a bright whitish core in the stripe and a
// stronger, wider glow breathing, the colors as far along the line as it
// has flowed (`flow`, seconds: the island's; a panel's stays still).
void DrawViceNeon(ID2D1RenderTarget* target,
                  ViceNeonPaint& paint,
                  const D2D1_RECT_F& rect,
                  float radius,
                  ID2D1Geometry* shape,
                  ViceSide side,
                  float scale,
                  float amount,
                  ID2D1Geometry* outline = nullptr,
                  double flow = 0,
                  double breathAt = -1) {
    // (Made once for the target, placed and dimmed each time, the gradients
    // made again for other colors; another target's, after the device was
    // lost, let go even when not drawn.)
    if (paint.target && paint.target.get() != target) {
        paint = {};
    }
    if (amount <= 0.01f || rect.right - rect.left < 1 ||
        rect.bottom - rect.top < 1) {
        return;
    }
    const float(&neon)[4][3] = g_theme.neon;
    const bool made =
        paint.target.get() == target && paint.line && paint.glow &&
        std::equal(&neon[0][0], &neon[0][0] + 9, &paint.colors[0][0]);
    if (!made) {
        // (Mirrored past their ends: the line's colors come back as they
        // flow.)
        auto make = [&](const D2D1_GRADIENT_STOP* stops, UINT32 count,
                        winrt::com_ptr<ID2D1LinearGradientBrush>& brush) {
            brush = LinearGradient(target, stops, count, {}, {},
                                   D2D1_EXTEND_MODE_MIRROR);
        };
        const D2D1_GRADIENT_STOP lineStops[] = {
            {0, ViceColor(neon[0], 1)},
            {0.45f, ViceColor(neon[1], 1)},
            {1, ViceColor(neon[2], 1)}};
        const D2D1_GRADIENT_STOP glowStops[] = {{0, ViceColor(neon[1], 1)},
                                                {1, ViceColor(neon[1], 0)}};
        make(lineStops, 3, paint.line);
        make(glowStops, 2, paint.glow);
        if (!paint.line || !paint.glow) {
            paint = {};
            return;
        }
        if (!paint.target) {
            // (Without them, a notch's neon only along its bottom.)
            target->CreateLayer(nullptr, paint.layer.put());
            target->CreateSolidColorBrush(ViceColor(neon[1], 1),
                                          paint.soft.put());
            paint.target.copy_from(target);
        }
        std::copy(&neon[0][0], &neon[0][0] + 9, &paint.colors[0][0]);
    }
    const float real = std::clamp(g_theme.realNeon, 0.0f, 1.0f);
    // The glow breathing (0 to 1), and how far round the colors are (half
    // a round of the mirrored gradient either way: they slide back the
    // short way as the real neon goes).
    // (`breathAt`: its own clock, the same pace whatever the speed.)
    const float breath = (float)(0.5 - 0.5 * std::cos(
        2 * kPi * (breathAt < 0 ? flow : breathAt) / kViceBreathSeconds));
    double turn = std::fmod(flow / kViceFlowSeconds, 1.0);
    if (turn >= 0.5) {
        turn -= 1;
    }
    const bool upright = side == ViceSide::Right || side == ViceSide::Left;
    // Where the edge is across the shape, which way is inward, and where
    // the stripe and the glow end (real neon: a stripe wider by its core,
    // a wider glow).
    const float edge = side == ViceSide::Bottom  ? rect.bottom
                       : side == ViceSide::Top   ? rect.top
                       : side == ViceSide::Right ? rect.right
                                                 : rect.left;
    const float inward =
        side == ViceSide::Bottom || side == ViceSide::Right ? -1.0f : 1.0f;
    const float stripeWidth =
        std::max(1.0f, std::round(2 * scale)) +
        (real > 0.5f ? std::max(1.0f, std::round(scale)) : 0.0f);
    const float stripeEnd = edge + inward * stripeWidth;
    const float strength = ViceStrengthFactor();
    const float glowEnd =
        stripeEnd + inward * std::round((10 + 6 * real) *
                                        (0.7f + 0.3f * strength) * scale);
    // The core: whitish, across the stripe's middle.
    const float coreFrom = std::round(stripeWidth / 3);
    const float coreTo = coreFrom + std::max(1.0f, std::round(scale));
    const D2D1_COLOR_F core =
        PetMix(ViceColor(neon[1], 1), D2D1::ColorF(1, 1, 1), 0.7f);
    const float glowAlpha = std::min(
        0.6f, (0.16f + (0.07f + 0.07f * breath) * real) * strength);
    // (Along the whole shape: a notch's curves reach past `rect`.)
    D2D1_RECT_F along = rect;
    if (shape) {
        shape->GetBounds(nullptr, &along);
    }
    auto fill = [&](float from, float to, ID2D1Brush* brush) {
        const float a = std::min(from, to);
        const float b = std::max(from, to);
        target->PushAxisAlignedClip(
            upright ? D2D1_RECT_F{a, along.top, b, along.bottom}
                    : D2D1_RECT_F{along.left, a, along.right, b},
            D2D1_ANTIALIAS_MODE_ALIASED);
        if (shape) {
            target->FillGeometry(shape, brush);
        } else {
            target->FillRoundedRectangle({rect, radius, radius}, brush);
        }
        target->PopAxisAlignedClip();
    };
    auto point = [upright](float alongIt, float across) {
        return upright ? D2D1_POINT_2F{across, alongIt}
                       : D2D1_POINT_2F{alongIt, across};
    };
    // (Flowing: the gradient slid along by up to its own length.)
    const float from = upright ? rect.top : rect.left;
    const float to = upright ? rect.bottom : rect.right;
    const float slide = (float)(turn * 2) * (to - from) * real;
    paint.line->SetStartPoint(point(from + slide, edge));
    paint.line->SetEndPoint(point(to + slide, edge));
    paint.line->SetOpacity((0.95f + 0.05f * real) * amount);
    if (shape && outline && paint.layer && paint.soft) {
        // Each stroke twice as wide, its outer half left out by the shape;
        // the glow in wider and wider faint ones, so it fades inward (about
        // as strong by the stripe as the band's).
        const float stripe = std::abs(stripeEnd - edge);
        const float glow = std::abs(glowEnd - stripeEnd);
        target->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), shape),
                          paint.layer.get());
        // The glow, the costly part (wide strokes of the whole outline),
        // drawn once into a picture at its strongest breath, then only the
        // picture each frame, dimmed by the breathing; the shape moving
        // (its outline made again each frame), 5 strokes straight away.
        const float strongest =
            std::max(0.01f, std::min(0.6f, (0.16f + 0.14f * real) * strength));
        const float key[6] = {stripe,    glow,      strongest,
                              neon[1][0], neon[1][1], neon[1][2]};
        auto drawnFor = [&](const float(&other)[6]) {
            return std::equal(key, key + 6, other);
        };
        const bool still =
            paint.seenOutline == outline && drawnFor(paint.seenKey);
        paint.seenOutline = outline;
        std::copy(key, key + 6, paint.seenKey);
        bool cached =
            paint.glowPicture && paint.glowOutline.get() == outline &&
            drawnFor(paint.glowKey);
        if (!cached && still) {
            paint.glowPicture = nullptr;
            paint.glowOutline = nullptr;
            D2D1_RECT_F place{};
            winrt::com_ptr<ID2D1BitmapRenderTarget> canvas;
            winrt::com_ptr<ID2D1SolidColorBrush> soft;
            winrt::com_ptr<ID2D1Bitmap> picture;
            if (SUCCEEDED(outline->GetWidenedBounds(2 * (stripe + glow),
                                                    nullptr, nullptr,
                                                    &place))) {
                place = {std::floor(place.left) - 1,
                         std::floor(place.top) - 1,
                         std::ceil(place.right) + 1,
                         std::ceil(place.bottom) + 1};
            }
            if (place.right - place.left >= 1 &&
                place.bottom - place.top >= 1 &&
                SUCCEEDED(target->CreateCompatibleRenderTarget(
                    D2D1::SizeF(place.right - place.left,
                                place.bottom - place.top),
                    canvas.put())) &&
                SUCCEEDED(canvas->CreateSolidColorBrush(
                    ViceColor(neon[1], 1), soft.put()))) {
                // (About one stroke a pixel of the glow, 6 to 20, each
                // fainter: as strong together by the stripe as 5 of 0.2
                // each, no step to be seen even when strong.)
                const int strokes =
                    std::clamp((int)std::lround(glow / scale), 6, 20);
                soft->SetOpacity(
                    1 - std::pow(1 - 0.2f * strongest, 5.0f / strokes));
                canvas->BeginDraw();
                canvas->Clear(D2D1::ColorF(0, 0, 0, 0));
                canvas->SetTransform(
                    D2D1::Matrix3x2F::Translation(-place.left, -place.top));
                for (int k = 1; k <= strokes; k++) {
                    canvas->DrawGeometry(outline, soft.get(),
                                         2 * (stripe + glow * k / strokes));
                }
                if (SUCCEEDED(canvas->EndDraw()) &&
                    SUCCEEDED(canvas->GetBitmap(picture.put()))) {
                    paint.glowPicture = picture;
                    paint.glowPlace = place;
                    paint.glowOutline.copy_from(outline);
                    std::copy(key, key + 6, paint.glowKey);
                    cached = true;
                }
            }
        }
        if (cached) {
            target->DrawBitmap(
                paint.glowPicture.get(), paint.glowPlace,
                std::clamp(glowAlpha * amount / strongest, 0.0f, 1.0f),
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        } else {
            paint.soft->SetColor(ViceColor(neon[1], 1));
            paint.soft->SetOpacity(0.2f * glowAlpha * amount);
            for (int k = 1; k <= 5; k++) {
                target->DrawGeometry(outline, paint.soft.get(),
                                     2 * (stripe + glow * k / 5));
            }
        }
        target->DrawGeometry(outline, paint.line.get(), 2 * stripe);
        // (The core over the stripe, then the stripe again outside it.)
        if (real > 0.01f) {
            paint.soft->SetColor(core);
            paint.soft->SetOpacity(
                std::min(1.0f, 0.9f * std::sqrt(strength)) * real * amount);
            target->DrawGeometry(outline, paint.soft.get(), 2 * coreTo);
            if (coreFrom > 0) {
                target->DrawGeometry(outline, paint.line.get(), 2 * coreFrom);
            }
        }
        target->PopLayer();
        return;
    }
    paint.glow->SetStartPoint(point(0, stripeEnd));
    paint.glow->SetEndPoint(point(0, glowEnd));
    paint.glow->SetOpacity(glowAlpha * amount);
    fill(stripeEnd, glowEnd, paint.glow.get());
    fill(edge, stripeEnd, paint.line.get());
    if (real > 0.01f && paint.soft) {
        paint.soft->SetColor(core);
        paint.soft->SetOpacity(std::min(1.0f, 0.9f * std::sqrt(strength)) *
                               real * amount);
        fill(edge + inward * coreFrom, edge + inward * coreTo,
             paint.soft.get());
    }
}

// The minimized line's color: a light gray, seen over dark and light windows
// alike, going to a light tint of the Vice theme's neon (its middle color,
// as easy to see) as it shows.
D2D1_COLOR_F MinimizedLineColor(float alpha) {
    const float vice = ViceAmount();
    const float* middle = g_theme.neon[1];
    auto part = [&](int i) {
        return 0.55f + (middle[i] + (1 - middle[i]) * 0.25f - 0.55f) * vice;
    };
    return {part(0), part(1), part(2), alpha};
}

// A panel's paced frames (see Panel::m_idleMotion): about 30 a second, a
// hair under a 30th so that every second frame of a 60 Hz screen, a little
// early, passes (exactly a 30th dropped some to 20 a second).
constexpr double kIdleFrameSeconds = 1.0 / 30 - 0.004;

