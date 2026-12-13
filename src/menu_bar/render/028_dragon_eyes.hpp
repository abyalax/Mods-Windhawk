#pragma once
// Dragon eyes for the island pill - light version
// Based on the dragon-eyes-pill-item patch from mac-island-dock-fork

// Forward declaration for RgbColor (defined in 039_icons.hpp)
D2D1_COLOR_F RgbColor(int rgb, float alpha);

// Constants for the dragon eyes
constexpr UINT_PTR kEyesTimerId = 62;
constexpr UINT kEyesWatchMs = 80;
// The duplicate wrapped in Toothless' head: watched the same way, its own
// timer so it can run independently of the plain eyes.
constexpr UINT_PTR kToothlessEyesTimerId = 103;
// Toothless' pet (the duplicate of Faísca): the dragon's eyes in it follow the
// mouse the way the plain eyes do (see Island::StepToothlessPetEyes), watched
// by their own timer.
constexpr UINT_PTR kToothlessPetEyesTimerId = 104;
constexpr double kEyesFrameSeconds = 1.0 / 30;
constexpr float kEyesRadius = 280;
// However big the screen's DPI and the island's own size scale it, the
// "nearby" circle never shrinks below kEyesRadiusMin nor grows past
// kEyesRadiusMax, in real screen pixels (see EyesLook/ToothlessEyesLook).
constexpr double kEyesRadiusMin = 200;
constexpr double kEyesRadiusMax = 500;
constexpr double kEyesExcitedSeconds = 1.6;
constexpr double kEyesRelaxSeconds = 2.0;
constexpr double kEyesMaxLook = 9;
constexpr double kEyePupilWidth = 3.5;
constexpr double kEyePupilHeight = 14;
constexpr float kEyesUnitOfHeight = 0.0141f;

// Eye theme structure
struct EyeTheme {
    int stops[4];  // The iris, from its bright middle to its edge (0xRRGGBB)
    int socket;
    int pupil;
    int lid;
};

// Eye shape structure
struct EyeShape {
    float rx;      // The eye's half width, in the units
    float ry;      // The eye's half height, in the units
    bool triangle; // A soft triangle, not an ellipse
};

// Eye themes (color schemes)
constexpr EyeTheme kEyeThemes[] = {
    {{0xB5FF36, 0x10B981, 0x047857, 0x022C22}, 0x020617, 0x020617, 0x05070A},  // Emerald (Toothless)
    {{0xD8FBFF, 0x38BDF8, 0x0369A1, 0x082F49}, 0x020617, 0x020617, 0x061827},  // Ocean blue
    {{0xFFF1A8, 0xF59E0B, 0xC2410C, 0x431407}, 0x1C1008, 0x160B05, 0x160B05},  // Sunset amber
    {{0xF5D0FE, 0xC084FC, 0x7E22CE, 0x2E1065}, 0x10051D, 0x090313, 0x090313},  // Mystic violet
    {{0xFECACA, 0xEF4444, 0x991B1B, 0x450A0A}, 0x180606, 0x100303, 0x100303},  // Crimson
    {{0xFFFFFF, 0xA5F3FC, 0x0891B2, 0x164E63}, 0x03151B, 0x020B10, 0x020B10},  // Arctic ice
};

// Eye shapes
constexpr EyeShape kEyeShapes[] = {
    {16, 22, false},  // Toothless
    {20, 20, false},  // Round
    {22, 14, false},  // Wide oval
    {23, 12, false},  // Almond
    {22, 19, true},   // Soft triangle
};

// What the eyes see in a step
struct EyesView {
    bool nearby = false;        // The mouse is within the radius
    double distance = 0;        // How far it is from the middle of the eyes
    double closeness = 0;       // How close of the radius (0 at its edge, 1 on them)
    double dx[2]{};             // From each eye to the mouse, in pixels
    double dy[2]{};
    bool excite = false;        // A notification came now
};

// The eyes' state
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
    double lid = 0;              // How closed the lid is: 0 open, 1 closed
    double bounce = 0;           // The wobble's strength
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

    void Reset() {
        const uint64_t kept = seed;
        *this = EyesState();
        seed = kept;
    }

    double Random() {
        seed ^= seed >> 12;
        seed ^= seed << 25;
        seed ^= seed >> 27;
        return (double)((seed * 0x2545F4914F6CDD1Dull) >> 11) / 9007199254740992.0;
    }

    void Plan(double now) {
        seed ^= (uint64_t)(now * 1000000.0) | 1;
        blinkAt = now + 1.8 + Random() * 3.5;
        glanceAt = now + 3.0 + Random() * 4.0;
        planned = true;
    }

    bool WasNear() const { return wasNear; }

    bool Due(double now) const {
        return !planned || now >= blinkAt || now >= glanceAt ||
               (relaxAt > 0 && now >= relaxAt) ||
               (glanceUntil > 0 && now >= glanceUntil) ||
               (wasExcited && now >= excitedUntil);
    }

    void Blink() {
        if (!blinking && AnimationLevel() < 2) {
            blinking = true;
            blinkTime = 0;
        }
    }

    static double BlinkLid(double t) {
        struct Stage {
            double close;
            double hold;
            double open;
        };
        constexpr Stage first{0.08, 0.05, 0.12};
        constexpr Stage second{0.07, 0.05, 0.10};
        constexpr double gap = 0.17;
        auto one = [](const Stage& stage, double u) {
            if (u < stage.close) {
                return EaseInOutCubic(u / stage.close);
            }
            u -= stage.close;
            if (u < stage.hold) {
                return 1.0;
            }
            u -= stage.hold;
            if (u < stage.open) {
                const double rest = 1 - u / stage.open;
                return rest * rest * rest;
            }
            return -1.0;
        };
        const double firstEnd = first.close + first.hold + first.open;
        if (t < firstEnd) {
            return one(first, t);
        }
        t -= firstEnd;
        if (t < gap) {
            return 0;
        }
        return one(second, t - gap);
    }

    void StartGlance(double now, const EyeShape& shape) {
        const double angle = Random() * 6.283185307179586;
        const double reach = std::min(kEyesMaxLook, 0.6 * std::min<double>(shape.rx, shape.ry));
        const double span = std::min(reach, 4.5 + Random() * 3.5);
        glanceX = std::cos(angle) * span;
        glanceY = std::sin(angle) * span * 0.8;
        glanceSkew = 0.94 + Random() * 0.12;
        glanceUntil = now + 0.9 + Random() * 0.8;
        targetWidth = 8;
        targetHeight = 12;
        relaxAt = 0;
    }

    static bool Settled(bool moving, double& value, double& velocity, double target) {
        if (moving && std::fabs(target - value) < 0.05 && std::fabs(velocity) < 0.5) {
            value = target;
            velocity = 0;
            return false;
        }
        return moving;
    }

    bool Step(double now, double dt, const EyesView& view, const EyeShape& shape) {
        const int level = AnimationLevel();
        const bool still = level >= 2;
        if (!planned) {
            Plan(now);
        }
        bool excited = false;
        if (still) {
            // (Open, looking ahead.)
            blinking = false;
            glanceUntil = 0;
            relaxAt = 0;
            excitedUntil = 0;
            wasExcited = false;
            wasNear = false;
            targetWidth = kEyePupilWidth;
            targetHeight = kEyePupilHeight;
        } else {
        if (view.excite) {
            excitedFrom = now;
            excitedUntil = now + kEyesExcitedSeconds;
            glanceUntil = 0;
            relaxAt = 0;
        }
        excited = now < excitedUntil;
        if (excited) {
            wasExcited = true;
            targetWidth = 12;
            targetHeight = 16;
        } else if (wasExcited) {
            wasExcited = false;
            targetWidth = kEyePupilWidth;
            targetHeight = kEyePupilHeight;
        }
        if (view.nearby && !excited) {
            wasNear = true;
            relaxAt = 0;
            glanceUntil = 0;
            targetWidth = kEyePupilWidth + view.closeness * 4.5;
            targetHeight = kEyePupilHeight - view.closeness * 2;
        } else if (wasNear) {
            wasNear = false;
            relaxAt = now + kEyesRelaxSeconds;
        }
        if (glanceUntil > 0 && now >= glanceUntil) {
            glanceUntil = 0;
            relaxAt = now + kEyesRelaxSeconds;
        }
        if (relaxAt > 0 && now >= relaxAt) {
            relaxAt = 0;
            if (!excited && !view.nearby && glanceUntil == 0) {
                targetWidth = kEyePupilWidth;
                targetHeight = kEyePupilHeight;
            }
        }
        if (now >= glanceAt) {
            glanceAt = now + 5.5 + Random() * 5.5;
            if (!excited && !view.nearby && glanceUntil == 0 && Random() < 0.78) {
                StartGlance(now, shape);
            }
        }
        if (!blinking && now >= blinkAt) {
            blinkAt = now + 1.8 + Random() * 3.5;
            if (!excited) {
                blinking = true;
                blinkTime = 0;
            }
        }
        }

        double goX[2]{};
        double goY[2]{};
        if (!excited) {
            if (view.nearby) {
                const double reach = std::min(view.distance / 16.0,
                                             std::min(kEyesMaxLook,
                                                      0.6 * std::min<double>(shape.rx, shape.ry)));
                for (int e = 0; e < 2; e++) {
                    const double length = std::hypot(view.dx[e], view.dy[e]);
                    if (length > 0.001) {
                        goX[e] = view.dx[e] / length * reach;
                        goY[e] = view.dy[e] / length * reach;
                    }
                }
            } else if (glanceUntil > 0) {
                goX[0] = glanceX;
                goY[0] = glanceY;
                goX[1] = glanceX * glanceSkew;
                goY[1] = glanceY * glanceSkew;
            }
        }
        bool moving = false;
        for (int e = 0; e < 2; e++) {
            if (Settled(SpringTowards(pupilX[e], velocityX[e], goX[e], 0.25, dt),
                        pupilX[e], velocityX[e], goX[e])) {
                moving = true;
            }
            if (Settled(SpringTowards(pupilY[e], velocityY[e], goY[e], 0.25, dt),
                        pupilY[e], velocityY[e], goY[e])) {
                moving = true;
            }
        }
        if (Settled(SpringTowards(width, widthVelocity, targetWidth, 0.3, dt),
                    width, widthVelocity, targetWidth)) {
            moving = true;
        }
        if (Settled(SpringTowards(height, heightVelocity, targetHeight, 0.3, dt),
                    height, heightVelocity, targetHeight)) {
            moving = true;
        }

        if (blinking) {
            blinkTime += dt;
            lid = BlinkLid(blinkTime);
            if (lid < 0) {
                lid = 0;
                blinking = false;
            } else {
                moving = true;
            }
        } else {
            lid = 0;
        }

        // The wobble of excitement: a decoration, so not from the "partial"
        // level on (the eyes only open their pupils wide).
        const bool bubbly = excited && level == 0;
        if (Settled(SpringTowards(bounce, bounceVelocity, bubbly ? 1 : 0, 0.2, dt),
                    bounce, bounceVelocity, bubbly ? 1 : 0)) {
            moving = true;
        }
        if (bubbly) {
            moving = true;
        }
        return moving;
    }

    void Wobble(double now, float* lift, float* wide, float* tall) const {
        *lift = 0;
        *wide = 1;
        *tall = 1;
        if (bounce <= 0.001) {
            return;
        }
        static constexpr double kLift[] = {0, -6, 0, -3, 0};
        static constexpr double kWide[] = {1, 1.15, 1, 0.95, 1};
        static constexpr double kTall[] = {1, 0.9, 1, 1.05, 1};
        const double phase = std::fmod(std::max(0.0, now - excitedFrom), 0.35) / 0.35;
        const int part = std::min(3, (int)(phase * 4));
        const double t = phase * 4 - part;
        const double ease = t * t * (3 - 2 * t);
        *lift = (float)(bounce * (kLift[part] + (kLift[part + 1] - kLift[part]) * ease));
        *wide = (float)(1 + bounce * (kWide[part] - 1 + (kWide[part + 1] - kWide[part]) * ease));
        *tall = (float)(1 + bounce * (kTall[part] - 1 + (kTall[part + 1] - kTall[part]) * ease));
    }

    std::wstring Signature(double now) const {
        float lift, wide, tall;
        Wobble(now, &lift, &wide, &tall);
        std::wstring key = L"y";
        for (int e = 0; e < 2; e++) {
            key += std::to_wstring((int)std::lround(pupilX[e] * 8)) + L"," +
                   std::to_wstring((int)std::lround(pupilY[e] * 8)) + L",";
        }
        key += std::to_wstring((int)std::lround(width * 8)) + L"," +
               std::to_wstring((int)std::lround(height * 8)) + L"," +
               std::to_wstring((int)std::lround(lid * 50)) + L"," +
               std::to_wstring((int)std::lround(lift * 8)) + L"," +
               std::to_wstring((int)std::lround(wide * 50)) + L"," +
               std::to_wstring((int)std::lround(tall * 50)) + L"|";
        return key;
    }
};

// Helper functions
const EyeTheme& ChosenEyeTheme() {
    return kEyeThemes[std::clamp(g_settings.islandEyeTheme, 0,
                                 (int)std::size(kEyeThemes) - 1)];
}

const EyeShape& ChosenEyeShape() {
    return kEyeShapes[std::clamp(g_settings.islandEyeShape, 0,
                                 (int)std::size(kEyeShapes) - 1)];
}

// The colors of the eyes in Toothless' heads (islandToothlessEyeTheme).
const EyeTheme& ChosenToothlessEyeTheme() {
    return kEyeThemes[std::clamp(g_settings.islandToothlessEyeTheme, 0,
                                 (int)std::size(kEyeThemes) - 1)];
}

float EyesWidth(const EyeShape& shape, float height) {
    return std::round((4 * shape.rx + 10) * height * kEyesUnitOfHeight);
}

float EyesUnit(const D2D1_RECT_F& rect, const EyeShape& shape) {
    const float width = rect.right - rect.left;
    const float height = rect.bottom - rect.top;
    return std::min(width / (4 * shape.rx + 10),
                    std::min(width, height) * kEyesUnitOfHeight);
}

// A soft triangle for an eye's body
winrt::com_ptr<ID2D1PathGeometry> SoftTriangleGeometry(ID2D1Factory* factory,
                                                       float cx,
                                                       float cy,
                                                       float rx,
                                                       float ry) {
    winrt::com_ptr<ID2D1PathGeometry> path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(path.put())) ||
        FAILED(path->Open(sink.put()))) {
        return nullptr;
    }
    auto at = [&](float x, float y) {
        return D2D1_POINT_2F{cx + x * rx, cy + y * ry};
    };
    static constexpr float kCurves[4][6] = {
        {0.30f, -1.02f, 0.72f, -0.48f, 0.91f, 0.30f},
        {1.04f, 0.76f, 0.60f, 1.02f, 0.0f, 0.94f},
        {-0.60f, 1.02f, -1.04f, 0.76f, -0.91f, 0.30f},
        {-0.72f, -0.48f, -0.30f, -1.02f, 0.0f, -1.0f}};
    sink->BeginFigure(at(0, -1), D2D1_FIGURE_BEGIN_FILLED);
    for (const auto& curve : kCurves) {
        const D2D1_BEZIER_SEGMENT segment{at(curve[0], curve[1]),
                                          at(curve[2], curve[3]),
                                          at(curve[4], curve[5])};
        sink->AddBezier(&segment);
    }
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    if (FAILED(sink->Close())) {
        return nullptr;
    }
    return path;
}

// An iris' color at offset of its gradient
int EyeIrisColor(const EyeTheme& theme, float offset) {
    static constexpr float kAt[4] = {0, 0.45f, 0.85f, 1};
    int part = 0;
    while (part < 2 && offset > kAt[part + 1]) {
        part++;
    }
    const float t = std::clamp((offset - kAt[part]) / (kAt[part + 1] - kAt[part]), 0.0f, 1.0f);
    int rgb = 0;
    for (int shift = 16; shift >= 0; shift -= 8) {
        const int from = (theme.stops[part] >> shift) & 0xFF;
        const int to = (theme.stops[part + 1] >> shift) & 0xFF;
        rgb |= (int)std::lround(from + (to - from) * t) << shift;
    }
    return rgb;
}

// One eye's body (an ellipse, or a soft triangle) at (x, y).
void DrawEyeBody(ID2D1RenderTarget* target,
                 ID2D1Factory* factory,
                 ID2D1SolidColorBrush* brush,
                 const EyeShape& shape,
                 float x,
                 float y,
                 float rx,
                 float ry) {
    if (shape.triangle) {
        if (auto path = SoftTriangleGeometry(factory, x, y, rx, ry)) {
            target->FillGeometry(path.get(), brush);
        }
    } else {
        target->FillEllipse({{x, y}, rx, ry}, brush);
    }
}

// One eye (e: 0 the left one, 1 the right one) with its middle at (cx, cy),
// `unit` the size of one unit of its shape (see EyesUnit) and `wide`, `tall`
// its wobble (see EyesState::Wobble): the socket, the iris, the pupil, its
// two highlights and the lid. Drawn on its own so the eyes can be put
// somewhere else than side by side (see DrawToothlessHead).
void DrawEye(ID2D1RenderTarget* target,
             ID2D1Factory* factory,
             ID2D1SolidColorBrush* brush,
             int e,
             float cx,
             float cy,
             float unit,
             float wide,
             float tall,
             const EyesState& eyes,
             const EyeTheme& theme,
             const EyeShape& shape,
             float opacity) {
    const float rx = shape.rx * unit * wide;
    const float ry = shape.ry * unit * tall;
    constexpr int kRings = 6;

    brush->SetColor(RgbColor(theme.socket, opacity));
    DrawEyeBody(target, factory, brush, shape, cx, cy, rx + unit, ry + unit);

    for (int ring = 0; ring < kRings; ring++) {
        const float size = 1.0f - (float)ring / kRings;
        brush->SetColor(RgbColor(EyeIrisColor(theme, size * 0.9f), opacity));
        DrawEyeBody(target, factory, brush, shape,
                    cx - (1 - size) * 0.30f * rx, cy - (1 - size) * 0.35f * ry,
                    rx * size, ry * size);
    }

    const float roomX = std::max(0.0f, shape.rx - 1 - (float)eyes.width);
    const float roomY = std::max(0.0f, shape.ry - 1 - (float)eyes.height);
    const float px = cx + std::clamp((float)eyes.pupilX[e], -roomX, roomX) * unit * wide;
    const float py = cy + std::clamp((float)eyes.pupilY[e], -roomY, roomY) * unit * tall;

    brush->SetColor(RgbColor(theme.pupil, opacity));
    target->FillEllipse({{px, py},
                         (float)eyes.width * unit * wide,
                         (float)eyes.height * unit * tall},
                        brush);

    brush->SetColor({1, 1, 1, 0.95f * opacity});
    target->FillEllipse({{px - 5 * unit * wide, py - 8 * unit * tall},
                         3.5f * unit * wide,
                         3.5f * unit * tall},
                        brush);

    brush->SetColor({1, 1, 1, 0.75f * opacity});
    target->FillEllipse({{px + 3 * unit * wide, py + 5 * unit * tall},
                         1.8f * unit * wide,
                         1.8f * unit * tall},
                        brush);

    if (eyes.lid > 0.001) {
        const float pad = shape.triangle ? 1.8f : 1.5f;
        const float full = (shape.ry + pad) * unit * tall;
        const float shown = full * (float)eyes.lid;
        brush->SetColor(RgbColor(theme.lid, opacity));
        DrawEyeBody(target, factory, brush, shape, cx, cy - full + shown,
                    (shape.rx + pad) * unit * wide, shown);
    }
}

// Draw the eyes
void DrawEyes(ID2D1RenderTarget* target,
              ID2D1Factory* factory,
              ID2D1SolidColorBrush* brush,
              const D2D1_RECT_F& rect,
              const EyesState& eyes,
              const EyeTheme& theme,
              const EyeShape& shape,
              float opacity,
              double now) {
    const float unit = EyesUnit(rect, shape);
    if (opacity <= 0.01f || unit < 0.05f) {
        return;
    }
    float lift = 0;
    float wide = 1;
    float tall = 1;
    eyes.Wobble(now, &lift, &wide, &tall);
    const float middleX = (rect.left + rect.right) / 2;
    const float cy = (rect.top + rect.bottom) / 2 + lift * unit;

    for (int e = 0; e < 2; e++) {
        const float cx = middleX + (e == 0 ? -1.0f : 1.0f) * (shape.rx + 4) * unit * wide;
        DrawEye(target, factory, brush, e, cx, cy, unit, wide, tall, eyes, theme,
                shape, opacity);
    }
}
