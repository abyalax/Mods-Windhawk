#pragma once
// One eye's shape (see PetEyePoints), kept while it doesn't change: what
// it was made from, how far its middle is open and where its top is.
struct PetEyeShape {
    std::array<float, 8> key{};
    winrt::com_ptr<ID2D1PathGeometry> path;
    float top = 0;
    float open = 0;
    float half = 0;
};

// What the pet is drawn with on one drawing target, made once and kept
// (see PetPaintFor), so a frame makes nothing new: a brush, round caps,
// the halo's, the body's and the pill's glow gradients (made again only
// when her color, or the body's hot spot, changes enough to see; their
// size, place and strength are set as drawn), the shapes drawn at a unit
// size under a transform, and the last eyes' shapes (made again only when
// an eye changes its shape: a blink, a feeling).
struct PetPaint {
    winrt::com_ptr<ID2D1RenderTarget> target;
    winrt::com_ptr<ID2D1SolidColorBrush> brush;
    winrt::com_ptr<ID2D1StrokeStyle> caps;
    winrt::com_ptr<ID2D1RadialGradientBrush> halo;
    winrt::com_ptr<ID2D1RadialGradientBrush> core;
    winrt::com_ptr<ID2D1RadialGradientBrush> wash;
    winrt::com_ptr<ID2D1RadialGradientBrush> wave;
    // (The reflex game's glow, see PetGames::DrawReflex.)
    winrt::com_ptr<ID2D1RadialGradientBrush> reflex;
    uint64_t haloKey = 0;
    uint64_t coreKey = 0;
    uint64_t washKey = 0;
    uint64_t waveKey = 0;
    uint64_t reflexKey = 0;
    winrt::com_ptr<ID2D1PathGeometry> rim;
    winrt::com_ptr<ID2D1PathGeometry> fanArc;
    winrt::com_ptr<ID2D1PathGeometry> wifiArc;
    winrt::com_ptr<ID2D1PathGeometry> soundArc;
    winrt::com_ptr<ID2D1PathGeometry> heart;
    winrt::com_ptr<ID2D1PathGeometry> sweat;
    winrt::com_ptr<ID2D1PathGeometry> bolt;
    winrt::com_ptr<ID2D1PathGeometry> question;
    winrt::com_ptr<ID2D1PathGeometry> tail;
    winrt::com_ptr<ID2D1PathGeometry> stem;
    winrt::com_ptr<ID2D1PathGeometry> drop;
    std::array<PetEyeShape, 4> eyes;
    size_t nextEye = 0;
    unsigned long long usedAt = 0;
};
// (The island's targets, its panels', her window's; on the island's
// thread only, let go with it, see ReleasePetPaints, and with a panel's
// window, see ForgetPetPaint; room for all made at once.)
constexpr size_t kPetPaintsMost = 8;
[[clang::no_destroy]] std::optional<std::vector<PetPaint>> g_petPaints;
unsigned long long g_petPaintUses = 0;

// The paint kept for `target` (made the first time; the one least used
// lately makes room), null if it couldn't be made. It holds the target,
// so its address can't be another target's while kept.
PetPaint* PetPaintFor(ID2D1RenderTarget* target) {
    g_petPaintUses++;
    if (!g_petPaints) {
        g_petPaints.emplace().reserve(kPetPaintsMost);
    }
    std::vector<PetPaint>& paints = *g_petPaints;
    for (PetPaint& paint : paints) {
        if (paint.target.get() == target) {
            paint.usedAt = g_petPaintUses;
            return &paint;
        }
    }
    PetPaint made;
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    if (!factory ||
        FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0, 0),
                                             made.brush.put())) ||
        FAILED(factory->CreateStrokeStyle(
            D2D1::StrokeStyleProperties(
                D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
            nullptr, 0, made.caps.put()))) {
        return nullptr;
    }
    made.target.copy_from(target);
    made.usedAt = g_petPaintUses;
    made.rim = PetUnitArc(target, 1.05f * kPi, 1.6f * kPi);
    made.fanArc = PetUnitArc(target, 0, 0.9f);
    made.wifiArc = PetUnitArc(target, 1.2f * kPi, 1.8f * kPi);
    made.soundArc = PetUnitArc(target, -0.6f, 0.6f);
    made.heart = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({0, 0.35f}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddBezier({{-0.55f, 0}, {-0.3f, -0.45f}, {0, -0.15f}});
        sink->AddBezier({{0.3f, -0.45f}, {0.55f, 0}, {0, 0.35f}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    made.sweat = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({0, -0.2f}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddQuadraticBezier({{0.13f, 0}, {0, 0.07f}});
        sink->AddQuadraticBezier({{-0.13f, 0}, {0, -0.2f}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    made.bolt = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({0.1f, -0.6f}, D2D1_FIGURE_BEGIN_FILLED);
        for (const D2D1_POINT_2F at : {D2D1_POINT_2F{-0.35f, 0.08f},
                                       D2D1_POINT_2F{0, 0.08f},
                                       D2D1_POINT_2F{-0.12f, 0.6f},
                                       D2D1_POINT_2F{0.38f, -0.1f},
                                       D2D1_POINT_2F{0.02f, -0.1f}}) {
            sink->AddLine(at);
        }
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    made.question = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({-0.22f, -0.22f}, D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddBezier({{-0.22f, -0.5f}, {0.24f, -0.5f}, {0.24f, -0.24f}});
        sink->AddBezier({{0.24f, -0.06f}, {0, -0.04f}, {0, 0.16f}});
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    });
    made.tail = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({-0.4f, -0.46f}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddQuadraticBezier({{-0.3f, -0.62f}, {-0.25f, -0.82f}});
        sink->AddQuadraticBezier({{-0.14f, -0.6f}, {-0.06f, -0.46f}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    made.stem = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({0, -0.16f}, D2D1_FIGURE_BEGIN_HOLLOW);
        sink->AddQuadraticBezier({{0.04f, -0.32f}, {0.16f, -0.36f}});
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    });
    made.drop = PetPath(target, [](ID2D1GeometrySink* sink) {
        sink->BeginFigure({0, -0.34f}, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddBezier({{0.27f, -0.02f}, {0.22f, 0.3f}, {0, 0.3f}});
        sink->AddBezier({{-0.22f, 0.3f}, {-0.27f, -0.02f}, {0, -0.34f}});
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    if (paints.size() < kPetPaintsMost) {
        paints.push_back(std::move(made));
        return &paints.back();
    }
    PetPaint* oldest = &paints.front();
    for (PetPaint& paint : paints) {
        if (paint.usedAt < oldest->usedAt) {
            oldest = &paint;
        }
    }
    *oldest = std::move(made);
    return oldest;
}

// (When the island's thread ends.)
void ReleasePetPaints() {
    g_petPaints.reset();
}

// A target let go by its owner (a panel's window gone): its paint too, so
// the cache doesn't keep it (and its device) alive.
void ForgetPetPaint(ID2D1RenderTarget* target) {
    if (g_petPaints && target) {
        std::erase_if(*g_petPaints, [target](const PetPaint& paint) {
            return paint.target.get() == target;
        });
    }
}

// A color in steps fine enough not to be seen (64 a channel), and its key.
D2D1_COLOR_F PetStepped(D2D1_COLOR_F color, uint64_t* key) {
    const int r = std::clamp((int)std::lround(color.r * 63), 0, 63);
    const int g = std::clamp((int)std::lround(color.g * 63), 0, 63);
    const int b = std::clamp((int)std::lround(color.b * 63), 0, 63);
    *key = 1ull << 40 | (uint64_t)r << 12 | (uint64_t)g << 6 | (uint64_t)b;
    return {r / 63.0f, g / 63.0f, b / 63.0f, 1};
}

// The gradient `brush` with these stops (made again only for another
// `key`); its size, place and strength are set as it's drawn.
ID2D1RadialGradientBrush* PetGradient(
    PetPaint& paint,
    winrt::com_ptr<ID2D1RadialGradientBrush>& brush,
    uint64_t& made,
    uint64_t key,
    const D2D1_GRADIENT_STOP* stops,
    UINT32 count) {
    if (!brush || made != key) {
        brush = PetGlowBrush(paint.target.get(), stops, count, 1, {0, 0});
        made = brush ? key : 0;
    }
    return brush.get();
}

// Her color now: chosen, toward blue, amber or gray with the mood
// (islandPetMoodColor), and most of the way to red when angry (half way
// between a cool color and red would be gray).
D2D1_COLOR_F PetShownColor(const PetLookParams& a, const PetStyle& style) {
    D2D1_COLOR_F color = style.color;
    color.a = 1;
    if (style.moodColor) {
        color = PetMix(color, {0.478f, 0.655f, 1, 1}, a.cool);
        color = PetMix(color, {1, 0.702f, 0.278f, 1}, a.warm * 0.6f);
        color = PetGray(color, a.sat);
    }
    return PetMix(color, {1, 0.329f, 0.282f, 1},
                  std::min(0.95f, std::clamp(a.red, 0.0f, 1.0f) * 1.5f));
}

// One eye (`side` -1 left, 1 right), `ew` wide and `eh` tall: its
// ellipse cut by the top lid (down with `lid`, tilted with the slant: up
// toward the middle when angry, down when sad) and the lower lid (up with
// `happy`: the smile), bent into a V when squeezed, wider when wide open;
// closed, a thin rounded line (along the top when smiling, along the
// bottom when the lid came down). 19 points along its top and its bottom.
constexpr int kPetEyePoints = 19;
void PetEyePoints(float side,
                  float ew,
                  float eh,
                  const PetLookParams& a,
                  float happy,
                  float blink,
                  D2D1_POINT_2F* top,
                  D2D1_POINT_2F* bottom) {
    const float wideA = ew / 2 * (1 + a.wide * 0.25f);
    const float wideB =
        std::max(0.01f, eh / 2 * std::clamp(a.open, 0.0f, 1.35f) * blink *
                            (1 + a.wide * 0.18f));
    const float thin = ew * 0.3f;
    for (int i = 0; i < kPetEyePoints; i++) {
        const float u = -1 + 2.0f * i / (kPetEyePoints - 1);
        const float x = u * wideA;
        const float e = std::sqrt(std::max(0.0f, 1 - u * u));
        const float yTop = -wideB * e;
        const float yBottom = wideB * e;
        const float lidY = -wideB + a.lid * 2 * wideB +
                           a.slant * wideB * (-side * u) * 1.1f;
        const float lowY = wideB - happy * 2.4f * wideB * (1 - u * u * 0.78f);
        float t0 = std::max(yTop, lidY);
        float b0 = std::min(yBottom, lowY);
        if (a.squeeze > 0.01f) {
            const float v = a.squeeze * wideB * 0.7f * (1 - std::fabs(u));
            t0 += v;
            b0 += v;
        }
        const float thick = thin * std::sqrt(e) + 0.3f;
        if (b0 - t0 < thick) {
            const float middle = happy >= a.lid ? yTop + thick / 2
                                 : a.lid > 0.5f ? yBottom - thick / 2
                                                : (t0 + b0) / 2;
            t0 = middle - thick / 2;
            b0 = middle + thick / 2;
        }
        top[i] = {x, t0};
        bottom[i] = {x, b0};
    }
}

// The eye's shape from the paint's last ones, or made (see PetEyePoints).
const PetEyeShape* PetEyeFor(PetPaint& paint,
                             float side,
                             float ew,
                             float eh,
                             const PetLookParams& a,
                             float happy,
                             float blink) {
    auto step = [](float v) { return std::round(v * 64) / 64; };
    const std::array<float, 8> key{
        side,          step(ew),     step(eh * std::clamp(a.open, 0.0f, 1.35f) *
                                          blink),
        step(a.lid),   step(a.slant), step(happy),
        step(a.squeeze), step(a.wide)};
    for (const PetEyeShape& shape : paint.eyes) {
        if (shape.path && shape.key == key) {
            return &shape;
        }
    }
    D2D1_POINT_2F top[kPetEyePoints];
    D2D1_POINT_2F bottom[kPetEyePoints];
    PetEyePoints(side, ew, eh, a, happy, blink, top, bottom);
    PetEyeShape& shape = paint.eyes[paint.nextEye];
    paint.nextEye = (paint.nextEye + 1) % paint.eyes.size();
    shape.key = key;
    shape.path = PetPath(paint.target.get(), [&](ID2D1GeometrySink* sink) {
        sink->BeginFigure(top[0], D2D1_FIGURE_BEGIN_FILLED);
        for (int i = 1; i < kPetEyePoints; i++) {
            sink->AddLine(top[i]);
        }
        for (int i = kPetEyePoints - 1; i >= 0; i--) {
            sink->AddLine(bottom[i]);
        }
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
    });
    shape.top = top[kPetEyePoints / 2].y;
    shape.open = bottom[kPetEyePoints / 2].y - shape.top;
    shape.half = std::fabs(top[0].x);
    return shape.path ? &shape : nullptr;
}

// The marks of working hard, around the body (the target already at its
// middle, `place`): the processor's heat rising and a drop of sweat, the
// memory's blocks circling, the graphics card's fan spinning.
void DrawPetStress(ID2D1RenderTarget* target,
                   PetPaint& paint,
                   const D2D1::Matrix3x2F& place,
                   float h,
                   float r,
                   D2D1_COLOR_F color,
                   double t,
                   PetMood mood,
                   bool leak,
                   float opacity) {
    ID2D1SolidColorBrush* brush = paint.brush.get();
    ID2D1StrokeStyle* caps = paint.caps.get();
    const float line = std::max(0.8f, h * 0.035f);
    if (mood == PetMood::Cpu) {
        // (Each stroke as short lines with round ends: nothing made.)
        for (int i = 0; i < 3; i++) {
            const float p = (float)std::fmod(t * 0.9 + i / 3.0, 1.0);
            const float x0 = (i - 1) * r * 0.5f;
            const float y0 = -r * 1.05f - p * r * (leak ? 0.9f : 0.45f);
            brush->SetColor(D2D1::ColorF(
                1, 0.667f, 0.353f,
                (float)std::sin(p * kPi) * 0.8f * opacity));
            D2D1_POINT_2F from{};
            for (int k = 0; k <= 6; k++) {
                const D2D1_POINT_2F at{
                    x0 + (float)std::sin(k * 1.1 + t * 7 + i) * r * 0.07f,
                    y0 - k * r * 0.07f};
                if (k > 0) {
                    target->DrawLine(from, at, brush, line, caps);
                }
                from = at;
            }
        }
        const float p = (float)(std::fmod(t, 2.2) / 2.2);
        if (p < 0.7f && paint.sweat) {
            const float k = p / 0.7f;
            target->SetTransform(D2D1::Matrix3x2F::Scale(r, r) *
                                 D2D1::Matrix3x2F::Translation(
                                     r * 0.92f, -r * 0.35f + k * r * 0.8f) *
                                 place);
            brush->SetColor(D2D1::ColorF(
                0.784f, 0.922f, 1,
                0.9f * (float)std::sin(k * kPi) * opacity));
            target->FillGeometry(paint.sweat.get(), brush);
            target->SetTransform(place);
        }
    } else if (mood == PetMood::Ram) {
        for (int i = 0; i < 5; i++) {
            const double angle = t * 0.7 + i * 2 * kPi / 5;
            const float bx = (float)std::cos(angle) * r * 1.5f;
            const float by = (float)std::sin(angle) * r * 1.5f * 0.42f -
                             r * 0.1f;
            const bool front = std::sin(angle) > 0;
            const float size = r * (front ? 0.26f : 0.2f);
            brush->SetColor(PetAlpha(PetMix(color, {1, 1, 1, 1}, 0.3f),
                                     (front ? 0.9f : 0.45f) * opacity));
            target->FillRoundedRectangle(
                {{bx - size / 2, by - size / 2, bx + size / 2, by + size / 2},
                 size * 0.25f,
                 size * 0.25f},
                brush);
        }
    } else if (mood == PetMood::Gpu && paint.fanArc) {
        static constexpr D2D1_COLOR_F kHues[3] = {{1, 0.431f, 0.667f, 1},
                                                  {0.353f, 0.824f, 1, 1},
                                                  {1, 0.839f, 0.353f, 1}};
        const float radius = r * 1.38f;
        for (int i = 0; i < 3; i++) {
            const double from = t * 7 + i * 2 * kPi / 3;
            target->SetTransform(
                D2D1::Matrix3x2F::Rotation(
                    (float)std::fmod(from * 180 / kPi, 360.0)) *
                D2D1::Matrix3x2F::Scale(radius, radius) * place);
            brush->SetColor(
                PetAlpha(PetMix(color, kHues[i], 0.55f), 0.85f * opacity));
            target->DrawGeometry(paint.fanArc.get(), brush,
                                 line * 1.2f / radius, caps);
        }
        target->SetTransform(place);
    }
}

// A reaction's picture beside her, `h` her height and `r` her radius (the
// target at her middle, `place`): it comes in over its first fifth and
// goes over its last quarter. Documents copying or moving, the download's
// arrow dropping in, the screenshot's flash, sound waves, a plug coming
// up, a bolt, "?" (the Wi-Fi gone), Wi-Fi's arcs, a note, a check drawn in
// and a ringing "!".
void DrawPetProp(ID2D1RenderTarget* target,
                 PetPaint& paint,
                 const D2D1::Matrix3x2F& place,
                 const PetPropShown& prop,
                 double now,
                 float h,
                 float r,
                 D2D1_COLOR_F color,
                 float seen) {
    const float e = (float)((now - prop.at) / prop.life);
    if (e < 0 || e > 1) {
        return;
    }
    ID2D1SolidColorBrush* brush = paint.brush.get();
    ID2D1StrokeStyle* caps = paint.caps.get();
    const float shown =
        (float)PetEase(e / 0.2f) * (1 - (float)PetEase((e - 0.75f) / 0.25f)) *
        seen;
    const float s = h * 0.2f;
    auto lerp = [](float a, float b, float k) { return a + (b - a) * k; };
    const D2D1_COLOR_F light = PetMix(color, {1, 1, 1, 1}, 0.4f);
    auto doc = [&](float x, float y, float turn) {
        target->SetTransform(D2D1::Matrix3x2F::Rotation(turn * 180 / kPi) *
                             D2D1::Matrix3x2F::Translation(x, y) * place);
        brush->SetColor(D2D1::ColorF(0.957f, 0.969f, 0.973f, shown));
        target->FillRoundedRectangle({{-s * 0.4f, -s * 0.52f, s * 0.4f,
                                       s * 0.52f},
                                      s * 0.12f,
                                      s * 0.12f},
                                     brush);
        brush->SetColor(D2D1::ColorF(0.118f, 0.157f, 0.176f, 0.35f * shown));
        for (int i = 0; i < 3; i++) {
            const float y0 = -s * 0.25f + i * s * 0.2f;
            target->FillRectangle({-s * 0.24f, y0, s * 0.24f, y0 + s * 0.07f},
                                  brush);
        }
        target->SetTransform(place);
    };
    switch (prop.kind) {
        case PetProp::Copy: {
            const float k = (float)PetEase((e - 0.1f) / 0.5f);
            doc(r * 1.2f, -r * 0.4f, -0.1f);
            doc(r * 1.2f + k * r * 0.9f, -r * 0.4f - k * r * 0.5f, 0.15f);
            break;
        }
        case PetProp::Move: {
            const float k = (float)PetEase(e / 0.8f);
            doc(lerp(-r * 1.6f, r * 1.6f, k),
                -r * 1.15f - std::sin(k * kPi) * r * 0.3f,
                std::sin(k * 10) * 0.1f);
            break;
        }
        case PetProp::Download: {
            const float k = std::clamp(e / 0.55f, 0.0f, 1.0f);
            if (k < 1) {
                const float y = lerp(-r * 2.2f, -r * 0.4f, (float)PetEase(k));
                const float width = h * 0.06f;
                brush->SetColor(PetAlpha(light, shown));
                target->DrawLine({0, y - s * 0.5f}, {0, y + s * 0.4f}, brush,
                                 width, caps);
                target->DrawLine({-s * 0.35f, y + s * 0.05f},
                                 {0, y + s * 0.4f}, brush, width, caps);
                target->DrawLine({0, y + s * 0.4f},
                                 {s * 0.35f, y + s * 0.05f}, brush, width,
                                 caps);
            }
            break;
        }
        case PetProp::Flash: {
            const float k = std::clamp(e / 0.3f, 0.0f, 1.0f);
            const float radius = r * (1 + k * 2.2f);
            brush->SetColor(D2D1::ColorF(1, 1, 1, 0.85f * (1 - k) * shown));
            target->FillEllipse({{0, 0}, radius, radius}, brush);
            break;
        }
        case PetProp::Waves:
            if (!paint.soundArc) {
                break;
            }
            for (int i = 0; i < 3; i++) {
                const float k = std::fmod(e * 2 + i / 3.0f, 1.0f);
                const float radius = r * (0.6f + k * 1.1f);
                target->SetTransform(
                    D2D1::Matrix3x2F::Scale(radius, radius) *
                    D2D1::Matrix3x2F::Translation(r * 0.6f, 0) * place);
                brush->SetColor(PetAlpha(color, (1 - k) * 0.8f * shown));
                target->DrawGeometry(paint.soundArc.get(), brush,
                                     h * 0.04f / radius, caps);
            }
            target->SetTransform(place);
            break;
        case PetProp::Plug: {
            const float k = (float)PetEase(e / 0.35f);
            const float x = r * 1.25f;
            const float y = lerp(r * 0.8f, 0, k);
            brush->SetColor(D2D1::ColorF(0.788f, 0.824f, 0.839f, shown));
            target->FillRoundedRectangle(
                {{x - s * 0.3f, y - s * 0.25f, x + s * 0.3f, y + s * 0.25f},
                 s * 0.08f,
                 s * 0.08f},
                brush);
            brush->SetColor(D2D1::ColorF(0.545f, 0.592f, 0.612f, shown));
            target->FillRectangle(
                {x - s * 0.18f, y - s * 0.48f, x - s * 0.08f, y - s * 0.23f},
                brush);
            target->FillRectangle(
                {x + s * 0.08f, y - s * 0.48f, x + s * 0.18f, y - s * 0.23f},
                brush);
            break;
        }
        case PetProp::Bolt: {
            const float k =
                std::sin(std::clamp(e / 0.3f, 0.0f, 1.0f) * kPi / 2) * s;
            if (paint.bolt && k > 0.01f) {
                target->SetTransform(D2D1::Matrix3x2F::Scale(k, k) *
                                     D2D1::Matrix3x2F::Translation(
                                         0, -r * 1.5f) *
                                     place);
                brush->SetColor(D2D1::ColorF(1, 0.827f, 0.302f, shown));
                target->FillGeometry(paint.bolt.get(), brush);
                target->SetTransform(place);
            }
            break;
        }
        case PetProp::Question:
        case PetProp::Alarm: {
            const bool alarm = prop.kind == PetProp::Alarm;
            const float k = std::sin(std::clamp(e / 0.25f, 0.0f, 1.0f) * kPi /
                                     2) *
                            h * 0.42f;
            if (k < 0.01f) {
                break;
            }
            const float wobble =
                alarm ? (float)std::sin(now * 30) * 0.2f * (1 - e) : 0;
            target->SetTransform(
                D2D1::Matrix3x2F::Scale(k, k) *
                D2D1::Matrix3x2F::Rotation(wobble * 180 / kPi) *
                D2D1::Matrix3x2F::Translation(r * 0.2f, -r * 1.55f) * place);
            brush->SetColor(alarm ? D2D1::ColorF(1, 0.761f, 0.294f, shown)
                                  : D2D1::ColorF(0.933f, 0.953f, 0.961f,
                                                 shown));
            if (alarm) {
                target->DrawLine({0, -0.45f}, {0, 0.14f}, brush, 0.16f, caps);
            } else if (paint.question) {
                target->DrawGeometry(paint.question.get(), brush, 0.15f, caps);
            }
            target->FillEllipse({{0, 0.4f}, 0.09f, 0.09f}, brush);
            target->SetTransform(place);
            break;
        }
        case PetProp::Wifi:
            if (!paint.wifiArc) {
                break;
            }
            for (int i = 1; i <= 3; i++) {
                const float k = std::clamp(e * 4 - i * 0.4f, 0.0f, 1.0f);
                const float radius = i * s * 0.32f;
                target->SetTransform(
                    D2D1::Matrix3x2F::Scale(radius, radius) *
                    D2D1::Matrix3x2F::Translation(0, -r * 0.9f) * place);
                brush->SetColor(PetAlpha(light, shown * k));
                target->DrawGeometry(paint.wifiArc.get(), brush,
                                     h * 0.045f / radius, caps);
            }
            target->SetTransform(place);
            break;
        case PetProp::Note: {
            const float x = r * (1 + e * 0.6f);
            const float y = -r * (0.8f + e * 1.2f);
            brush->SetColor(PetAlpha(PetMix(color, {1, 1, 1, 1}, 0.5f), shown));
            target->FillRectangle(
                {x + s * 0.16f, y - s * 0.7f, x + s * 0.24f, y}, brush);
            target->SetTransform(D2D1::Matrix3x2F::Rotation(-0.4f * 180 / kPi) *
                                 D2D1::Matrix3x2F::Translation(x, y) * place);
            target->FillEllipse({{0, 0}, s * 0.22f, s * 0.16f}, brush);
            target->SetTransform(place);
            break;
        }
        case PetProp::Check: {
            const float k = std::clamp(e / 0.4f, 0.0f, 1.0f);
            const D2D1_POINT_2F p1{-s * 0.4f, -r * 1.5f};
            const D2D1_POINT_2F p2{-s * 0.1f, -r * 1.5f + s * 0.3f};
            const D2D1_POINT_2F p3{s * 0.45f, -r * 1.5f - s * 0.35f};
            const float width = h * 0.07f;
            brush->SetColor(D2D1::ColorF(0.373f, 0.878f, 0.541f, shown));
            if (k < 0.4f) {
                const float q = k / 0.4f;
                target->DrawLine(p1,
                                 {lerp(p1.x, p2.x, q), lerp(p1.y, p2.y, q)},
                                 brush, width, caps);
            } else {
                const float q = (k - 0.4f) / 0.6f;
                target->DrawLine(p1, p2, brush, width, caps);
                target->DrawLine(p2,
                                 {lerp(p2.x, p3.x, q), lerp(p2.y, p3.y, q)},
                                 brush, width, caps);
            }
            break;
        }
    }
}

// Toothless' head in the place of her body (see 028_toothless_pet.hpp, later
// in the order): the head with the dragon's eyes, shown from what she feels.
void DrawToothlessPetBody(ID2D1RenderTarget* target,
                          ID2D1SolidColorBrush* brush,
                          float r,
                          const PetAnim& anim,
                          bool still,
                          float opacity);

// Draws the pet in the middle of `center` for a pet height `h` (pixels),
// with its rings, particles, the marks of working hard, the reactions'
// pictures and, asleep, a z drifting up. (Not clipped: see
// Island::DrawPillPet for the pill.) Nothing is made per frame: see
// PetPaint. With `toothless`, her lit ball and her eyes are Toothless' head
// (with the dragon's eyes) instead; all she does around it stays.
void DrawPetFaisca(ID2D1RenderTarget* target,
                   D2D1_POINT_2F center,
                   float h,
                   const PetAnim& anim,
                   double now,
                   PetMood mood,
                   const PetStyle& style,
                   bool toothless = false) {
    const float seen = std::clamp(style.opacity, 0.0f, 1.0f);
    if (h < 4 || seen < 0.01f) {
        return;
    }
    PetPaint* paint = PetPaintFor(target);
    if (!paint) {
        return;
    }
    ID2D1SolidColorBrush* brush = paint->brush.get();
    ID2D1StrokeStyle* caps = paint->caps.get();
    const PetLookParams& a = anim.look;
    const int level = style.animationLevel;
    const bool still = level >= 2;
    const bool full = level == 0;
    const double t = now;
    D2D1_COLOR_F color = PetShownColor(a, style);
    const float r0 = h * 0.3f;
    // (Hops and jumps reach higher when she may leave the pill.)
    const float lift = style.leak ? 1.0f : 0.4f;
    float x = 0;
    float y = a.y * h;
    float sx = 1;
    float sy = 1;
    float rot = 0;
    float glow = a.glow * anim.flick;
    // Breathing and a slow float (in the frames that run anyway).
    if (!still) {
        const float breath = (float)std::sin(t * 1.6);
        y += breath * h * 0.012f;
        sx += breath * 0.015f;
        sy -= breath * 0.015f;
        glow *= 0.94f + 0.06f * breath;
    }
    // The dance: the bar's move, its size; landings squashed (a plain bob
    // with the partial animations).
    if (mood == PetMood::Music && anim.dance && !still) {
        const float ph = (float)anim.beatPhase;
        const float hop = 4 * ph * (1 - ph);
        const float size = anim.amp;
        const long long index = anim.beatIndex;
        const float side = index % 2 ? 1.0f : -1.0f;
        const float b = (float)(((index % 4) + 4) % 4) + ph;
        const float bar = b / 4;
        auto land = [&](float p) {
            if (p < 0.13f) {
                const float k = 1 - p / 0.13f;
                sx += 0.14f * k * size;
                sy -= 0.16f * k * size;
            }
        };
        if (!full) {
            y -= hop * h * 0.12f * lift;
        } else {
            switch (anim.move) {
                case kPetSway:
                    x = std::sin(b * kPi) * h * 0.12f * size;
                    rot = std::sin(b * kPi) * 0.26f * size;
                    y -= std::fabs(std::cos(b * kPi)) * h * 0.04f;
                    break;
                case kPetDouble: {
                    const float p2 = std::fmod(ph * 2, 1.0f);
                    y -= 4 * p2 * (1 - p2) * h * 0.15f * lift * size;
                    land(p2);
                    break;
                }
                case kPetSpin:
                    rot = (float)PetEase(bar) * 2 * kPi * anim.turn;
                    y -= hop * h * 0.1f * lift;
                    break;
                case kPetSideHop:
                    y -= hop * h * 0.24f * lift * size;
                    x = (-side + 2 * side * (float)PetEase(ph)) * h * 0.1f *
                        size;
                    land(ph);
                    break;
                case kPetWiggle: {
                    const float w = std::sin(b * kPi * 2);
                    sx += 0.13f * w * size;
                    sy -= 0.13f * w * size;
                    y -= std::max(0.0f, w) * h * 0.035f;
                    break;
                }
                case kPetShimmy:
                    x = (float)std::sin(t * 38) * h * 0.03f * size;
                    sy += 0.04f * std::sin(b * kPi * 2);
                    rot = (float)std::sin(t * 19) * 0.08f;
                    break;
                case kPetNod: {
                    const float p2 = std::fmod(ph * 2, 1.0f);
                    const float k = (1 - p2) * (1 - p2) * (1 - p2);
                    y += k * h * 0.07f * size;
                    sy -= 0.06f * k;
                    break;
                }
                case kPetTwirl: {
                    const float k = std::sin(bar * kPi);
                    rot = k * kPi * anim.turn;
                    y -= k * h * 0.22f * lift;
                    sx -= 0.05f * k;
                    break;
                }
                case kPetWave:
                    x = std::sin(b * kPi * 0.5f) * h * 0.14f * size;
                    y -= std::fabs(std::sin(b * kPi)) * h * 0.1f * lift;
                    rot = std::cos(b * kPi * 0.5f) * 0.2f;
                    break;
                case kPetJoy:
                    y -= hop * h * 0.14f * lift;
                    land(ph);
                    break;
                default:
                    y -= hop * h * 0.3f * lift * size;
                    land(ph);
                    if (ph >= 0.13f) {
                        sx -= 0.04f * hop;
                        sy += 0.06f * hop;
                    }
                    break;
            }
        }
    }
    // Working hard: the processor pants, the memory puffs up and sways
    // heavily, the graphics card's light shifts.
    if (full && mood == PetMood::Cpu) {
        y += (float)std::sin(t * 38) * h * 0.007f;
        const float pant = (float)std::sin(t * 9) * 0.035f;
        sx += pant;
        sy -= pant;
    } else if (full && mood == PetMood::Ram) {
        rot = (float)std::sin(t * 1.3) * 0.08f;
        y += (float)std::fabs(std::sin(t * 1.3)) * h * 0.02f;
        sx += 0.04f;
        sy -= 0.03f;
    } else if (full && mood == PetMood::Gpu) {
        glow += 0.08f * (float)std::sin(t * 12);
    }
    // A feeling's motion, fading over its last 0.3 s: angry shakes,
    // frustrated sinks and flattens, proud bounces, bliss sways, startled
    // jumps, giggles shake little hops, a yawn stretches, a sneeze winds up
    // and bursts, curious tilts, sad sinks.
    const bool feeling = anim.EmotionPlaying(now);
    if (feeling && !still) {
        const float e = (float)(now - anim.emotionAt);
        const float fade =
            1 - (float)PetEase((e - anim.emotionLife + 0.3) / 0.3);
        switch ((PetEmotion)anim.emotion) {
            case PetEmotion::Angry:
                x += std::sin(e * 46) * h * 0.025f * fade;
                sy -= 0.04f * fade;
                break;
            case PetEmotion::Frustrated:
                y += h * 0.04f * fade;
                sx += 0.06f * fade;
                sy -= 0.06f * fade;
                break;
            case PetEmotion::Proud:
                y -= std::fabs(std::sin(e * 7)) * h * 0.12f * lift * fade;
                break;
            case PetEmotion::Bliss:
                rot += std::sin(e * 3) * 0.12f * fade;
                y -= std::sin(e * 3) * h * 0.03f;
                break;
            case PetEmotion::Startled:
                if (e < 0.1f) {
                    sy -= 0.2f * e / 0.1f;
                    sx += 0.14f * e / 0.1f;
                } else {
                    const float q = e - 0.1f;
                    const float spring = std::exp(-q * 6) * std::cos(q * 18);
                    sy += 0.22f * spring;
                    sx -= 0.12f * spring;
                    y -= h * 0.18f * lift *
                         std::max(0.0f, std::sin(std::min(1.0f, q / 0.5f) *
                                                 kPi));
                }
                break;
            case PetEmotion::Giggle:
                y -= std::fabs(std::sin(e * 22)) * h * 0.04f * fade;
                rot += std::sin(e * 22) * 0.05f * fade;
                break;
            case PetEmotion::Yawn: {
                const float k =
                    std::sin(std::clamp(e / 1.4f, 0.0f, 1.0f) * kPi);
                sy += 0.14f * k;
                sx -= 0.08f * k;
                break;
            }
            case PetEmotion::Sneeze:
                if (e < 0.45f) {
                    sy += 0.08f * e / 0.45f;
                    y -= h * 0.03f * e / 0.45f;
                } else if (e < 0.55f) {
                    sy -= 0.2f;
                    sx += 0.14f;
                } else {
                    const float q = e - 0.55f;
                    sy += 0.12f * std::exp(-q * 6) * std::cos(q * 18);
                }
                break;
            case PetEmotion::Curious:
                rot += std::sin(std::clamp(e / 0.4f, 0.0f, 1.0f) * kPi / 2) *
                       0.22f * fade;
                break;
            case PetEmotion::Sad:
                y += h * 0.05f * fade;
                break;
            default:
                break;
        }
    }
    // The event playing: notified (squash, a spring jump, a flash of
    // light), fed (a gulp), given water (her light rising), loved (pink, a
    // flutter), made happy (a hop).
    const float e = (float)(now - anim.eventAt);
    if (anim.EventOn(now) && e >= 0 && !still) {
        switch ((PetEvent)anim.event) {
            case PetEvent::Notify:
                if (e < 0.15f) {
                    const float k = e / 0.15f;
                    sy -= 0.2f * k;
                    sx += 0.14f * k;
                    y += h * 0.04f * k;
                } else {
                    const float k = e - 0.15f;
                    const float spring = std::exp(-k * 5) * std::cos(k * 16);
                    sy += 0.22f * spring;
                    sx -= 0.12f * spring;
                    y -= h * 0.22f * lift *
                         std::max(0.0f, std::sin(std::min(1.0f, k / 0.55f) *
                                                 kPi));
                }
                glow += 0.35f * std::exp(-e * 2.5f);
                break;
            case PetEvent::Eat:
                if (e < 0.3f) {
                    sx += 0.18f * e / 0.3f;
                    sy -= 0.1f * e / 0.3f;
                } else if (e < 0.7f) {
                    const float k = std::sin((e - 0.3f) / 0.4f * kPi);
                    sy += 0.14f * k;
                    sx -= 0.08f * k;
                }
                break;
            case PetEvent::Drink:
                glow += 0.4f * std::sin(std::min(1.0f, e / 1.3f) * kPi);
                break;
            case PetEvent::Love:
                color = PetMix(
                    color, {1, 0.494f, 0.714f, 1},
                    0.35f * std::sin(std::min(1.0f, e / 1.6f) * kPi));
                y -= h * 0.03f * std::fabs(std::sin(e * 9));
                break;
            case PetEvent::Happy:
                y -= h * 0.14f * lift *
                     std::max(0.0f, std::sin(std::min(1.0f, e / 0.6f) * kPi));
                break;
            default:
                break;
        }
    }
    // Asking to play: two little hops.
    const float plea = (float)(now - anim.pleadAt);
    if (plea >= 0 && plea < 0.9f && !still) {
        y -= h * 0.12f * lift * std::fabs(std::sin(plea / 0.45f * kPi));
    }
    // Petted: happy eyes and a small wiggle.
    float happy = a.happy;
    if (anim.stroke > 0) {
        happy = std::max(happy, std::min(1.0f, anim.stroke * 2));
        sx += 0.03f * (float)std::sin(t * 8) * anim.stroke;
    }
    happy = std::clamp(happy, 0.0f, 1.0f);
    // Her acts: a hop, a turn, a stretch, a wiggle, a peek (down out of
    // sight and back up).
    if (full && anim.act) {
        const float since = (float)(now - anim.actStart);
        switch (anim.act) {
            case kPetHop:
                y -= h * 0.22f * lift *
                     std::max(0.0f, std::sin(since / 0.8f * 2 * kPi));
                break;
            case kPetTurn:
                rot += (float)PetEase(since / 1.1f) * 2 * kPi;
                break;
            case kPetStretch: {
                const float k = std::sin(std::min(1.0f, since / 1.4f) * kPi);
                sy += 0.14f * k;
                sx -= 0.09f * k;
                break;
            }
            case kPetShake: {
                const float k =
                    std::sin(since * 25) * std::max(0.0f, 1 - since);
                sx += 0.1f * k;
                sy -= 0.1f * k;
                break;
            }
            case kPetPeek: {
                const float k = since < 0.5f   ? (float)PetEase(since / 0.5f)
                                : since < 1.4f ? 1.0f
                                    : 1 - (float)PetEase((since - 1.4f) / 0.6f);
                y += h * 0.4f * k;
                sy -= 0.25f * k;
                break;
            }
            default:
                break;
        }
    }
    const float r = r0 * a.size;
    D2D1::Matrix3x2F base;
    target->GetTransform(&base);
    const D2D1::Matrix3x2F place =
        D2D1::Matrix3x2F::Translation(center.x + anim.bodyX * h * 0.06f + x,
                                      center.y + y + anim.bodyY * h * 0.035f) *
        base;
    target->SetTransform(place);
    // Rings, behind the body.
    for (const PetRing& ring : anim.rings) {
        const float k = (float)((now - ring.at) / ring.life);
        if (k < 0 || k >= 1) {
            continue;
        }
        const D2D1_COLOR_F ringColor =
            ring.water ? D2D1::ColorF(0.349f, 0.722f, 1) : color;
        brush->SetColor(
            PetAlpha(ringColor, (1 - k) * (ring.need ? 0.5f : 0.65f) * seen));
        const float radius =
            r * (1.05f + k * (style.leak ? 1.6f : 0.7f) * ring.width);
        target->DrawEllipse(
            {{0, 0}, radius, radius}, brush,
            std::max(1.0f, h * 0.045f * ring.width * (1 - k * 0.6f)));
    }
    // The halo: her color, kept as a gradient (see PetPaint), sized and
    // made as strong as her light now.
    uint64_t colorKey = 0;
    const D2D1_COLOR_F stepped = PetStepped(color, &colorKey);
    {
        const float haloRadius = r * (style.leak ? 2.3f : 1.55f);
        const float inner = 0.3f / (style.leak ? 2.3f : 1.55f);
        const D2D1_GRADIENT_STOP stops[] = {
            {0, stepped},
            {inner, stepped},
            {inner + (1 - inner) * 0.5f, PetAlpha(stepped, 0.32f)},
            {1, PetAlpha(stepped, 0)}};
        if (ID2D1RadialGradientBrush* halo =
                PetGradient(*paint, paint->halo, paint->haloKey,
                            colorKey | (uint64_t)style.leak << 20, stops, 4)) {
            halo->SetCenter({0, 0});
            halo->SetGradientOriginOffset({0, 0});
            halo->SetRadiusX(haloRadius);
            halo->SetRadiusY(haloRadius);
            halo->SetOpacity(std::clamp(0.5f * glow, 0.0f, 0.8f) * seen);
            target->FillEllipse({{0, 0}, haloRadius, haloRadius}, halo);
        }
    }
    // The body: lit from its top left (its hot spot as bright as her
    // light, in steps), turned and squashed.
    const D2D1::Matrix3x2F body = D2D1::Matrix3x2F::Scale(sx, sy) *
                                  D2D1::Matrix3x2F::Rotation(rot * 180 / kPi) *
                                  place;
    target->SetTransform(body);
    const D2D1_COLOR_F light = PetMix(stepped, {1, 1, 1, 1}, 0.62f);
    if (!toothless) {
        const int hot = std::clamp(
            (int)std::lround((0.55f + 0.45f * a.glow) * 16), 0, 16);
        const D2D1_COLOR_F deep = PetMix(stepped, {0, 0, 0, 1}, 0.12f);
        const D2D1_GRADIENT_STOP stops[] = {
            {0, D2D1::ColorF(1, 1, 1, hot / 16.0f)},
            {0.38f, PetAlpha(light, 1)},
            {1, PetAlpha(deep, 1)}};
        if (ID2D1RadialGradientBrush* core =
                PetGradient(*paint, paint->core, paint->coreKey,
                            colorKey | (uint64_t)hot << 24, stops, 3)) {
            core->SetCenter({0, 0});
            core->SetGradientOriginOffset({-r * 0.32f, -r * 0.38f});
            core->SetRadiusX(r);
            core->SetRadiusY(r);
            core->SetOpacity(std::clamp(0.55f + 0.5f * glow, 0.45f, 1.0f) *
                             seen);
            target->FillEllipse({{0, 0}, r, r}, core);
        }
    }
    // A thin bright rim on the lit side.
    if (!toothless && paint->rim) {
        const float rim = r * 0.93f;
        target->SetTransform(D2D1::Matrix3x2F::Scale(rim, rim) * body);
        brush->SetColor(D2D1::ColorF(1, 1, 1, 0.25f * glow * seen));
        target->DrawGeometry(paint->rim.get(), brush,
                             std::max(0.6f, h * 0.02f) / rim, caps);
        target->SetTransform(body);
    }
    // The eyes: one shape each that morphs (see PetEyePoints), leading the
    // look; a glint while open enough.
    const D2D1_COLOR_F ink = PetMix(color, {0.016f, 0.047f, 0.055f, 1}, 0.86f);
    const float ex = r * 0.34f;
    const float ey = -r * 0.04f;
    const float ew = r * 0.21f;
    const float eh = r * 0.54f;
    const float blink = still ? 1 : anim.blink;
    if (toothless) {
        DrawToothlessPetBody(target, brush, r, anim, still, seen);
    }
    for (const float s : {-1.0f, 1.0f}) {
        // (Her own eyes only without the head.)
        if (toothless) {
            break;
        }
        const PetEyeShape* eye = PetEyeFor(*paint, s, ew, eh, a, happy, blink);
        if (!eye) {
            continue;
        }
        target->SetTransform(
            D2D1::Matrix3x2F::Rotation(s * a.squeeze * 0.42f * 180 / kPi) *
            D2D1::Matrix3x2F::Translation(s * ex + anim.eyeX * r * 0.17f,
                                          ey + anim.eyeY * r * 0.13f) *
            body);
        brush->SetColor(PetAlpha(ink, seen));
        target->FillGeometry(eye->path.get(), brush);
        if (eye->open > ew * 0.7f) {
            brush->SetColor(D2D1::ColorF(
                1, 1, 1,
                std::clamp((eye->open - ew * 0.7f) / (ew * 0.5f), 0.0f, 1.0f) *
                    0.85f * seen));
            const float glint = ew * 0.19f;
            target->FillEllipse(
                {{-eye->half * 0.22f, eye->top + eye->open * 0.28f},
                 glint,
                 glint},
                brush);
        }
    }
    target->SetTransform(body);
    // A tear catching the light now and then, when lonely or sad.
    if (!toothless && full && now - anim.tearAt < 1.6 &&
        (mood == PetMood::Lonely ||
         (feeling && anim.emotion == (int)PetEmotion::Sad))) {
        const float k = (float)((now - anim.tearAt) / 1.6);
        brush->SetColor(D2D1::ColorF(0.824f, 0.922f, 1, 0.9f * (1 - k) * seen));
        target->FillEllipse({{-ex + anim.eyeX * r * 0.17f,
                              ey + r * 0.25f + k * r * 0.55f},
                             ew * 0.3f,
                             ew * 0.42f},
                            brush);
    }
    // Rosy cheeks when blissful, proud or giggling.
    if (!toothless && feeling && happy > 0.5f &&
        (anim.emotion == (int)PetEmotion::Bliss ||
         anim.emotion == (int)PetEmotion::Proud ||
         anim.emotion == (int)PetEmotion::Giggle)) {
        brush->SetColor(D2D1::ColorF(1, 0.51f, 0.588f, 0.35f * happy * seen));
        for (const float s : {-1.0f, 1.0f}) {
            target->FillEllipse({{s * r * 0.55f, r * 0.22f}, r * 0.13f,
                                 r * 0.08f},
                                brush);
        }
    }
    target->SetTransform(place);
    // Sparks, hearts and puffs, and the motes circling while it dances.
    for (const PetSpark& spark : anim.sparks) {
        const float k = (float)((now - spark.at) / spark.life);
        if (k < 0 || k >= 1) {
            continue;
        }
        const float d =
            r * (1.1f + k * 1.7f * spark.speed * (style.leak ? 1 : 0.55f));
        const float dot = std::max(0.8f, h * 0.03f * (1 - k * 0.5f));
        brush->SetColor(
            PetAlpha(PetMix(color, {1, 1, 1, 1}, 0.5f), (1 - k) * seen));
        target->FillEllipse({{std::cos(spark.angle) * d,
                              std::sin(spark.angle) * d},
                             dot,
                             dot},
                            brush);
    }
    if (paint->heart) {
        for (const PetHeart& heart : anim.hearts) {
            const float k = (float)((now - heart.at) / heart.life);
            if (k < 0 || k >= 1) {
                continue;
            }
            const float size = h * 0.14f * (1 - k * 0.3f);
            target->SetTransform(
                D2D1::Matrix3x2F::Scale(size, size) *
                D2D1::Matrix3x2F::Translation(
                    heart.x * r + std::sin(k * 6) * r * 0.1f,
                    -r * (1.1f + k * 2)) *
                place);
            brush->SetColor(D2D1::ColorF(1, 0.435f, 0.612f, (1 - k) * seen));
            target->FillGeometry(paint->heart.get(), brush);
        }
        target->SetTransform(place);
    }
    for (const PetPuff& puff : anim.puffs) {
        const float k = (float)((now - puff.at) / puff.life);
        if (k < 0 || k >= 1) {
            continue;
        }
        brush->SetColor(puff.steam
                            ? D2D1::ColorF(1, 0.549f, 0.471f,
                                           0.7f * (1 - k) * seen)
                            : D2D1::ColorF(0.667f, 0.706f, 0.729f,
                                           0.6f * (1 - k) * seen));
        const float px = puff.x * r * 1.4f +
                         (puff.steam ? (puff.x > 0 ? 1 : -1) * k * r * 0.8f
                                     : 0);
        const float py = -r * (1 + k * 1.3f);
        const float big = r * (0.14f + k * 0.14f);
        const float little = r * (0.1f + k * 0.1f);
        target->FillEllipse({{px, py}, big, big}, brush);
        target->FillEllipse({{px + r * 0.16f, py + r * 0.06f}, little, little},
                            brush);
    }
    if (mood == PetMood::Music && anim.dance && full) {
        const float dot = std::max(0.7f, h * 0.022f);
        brush->SetColor(
            PetAlpha(PetMix(color, {1, 1, 1, 1}, 0.4f), 0.7f * seen));
        for (int i = 0; i < 3; i++) {
            const double angle = t * 1.4 + i * 2.09;
            target->FillEllipse({{(float)std::cos(angle) * r * 1.55f,
                                  (float)std::sin(angle) * r * 1.55f * 0.5f},
                                 dot,
                                 dot},
                                brush);
        }
    }
    if (full) {
        DrawPetStress(target, *paint, place, h, r, color, t, mood, style.leak,
                      seen);
    }
    for (const PetPropShown& prop : anim.props) {
        DrawPetProp(target, *paint, place, prop, now, h, r, color, seen);
    }
    target->SetTransform(base);
    // Asleep: a z drifting up beside it (still, half way, without the full
    // animations; none once resting).
    if (mood == PetMood::Sleep && !anim.resting) {
        const D2D1_COLOR_F pale = PetMix(color, {1, 1, 1, 1}, 0.6f);
        for (int i = 0; i < (full ? 2 : 1); i++) {
            const float k =
                full ? (float)(std::fmod(t + i * 1.2, 2.4) / 2.4) : 0.5f;
            const float size = h * (0.16f + 0.1f * k);
            const float zx = center.x + h * 0.38f + k * h * 0.3f;
            const float zy = center.y - h * 0.25f - k * h * 0.54f - size;
            const float line = std::max(1.0f, h * 0.045f);
            brush->SetColor(
                PetAlpha(pale, std::sin(k * kPi) * 0.9f * seen));
            target->DrawLine({zx, zy}, {zx + size, zy}, brush, line);
            target->DrawLine({zx + size, zy}, {zx, zy + size}, brush, line);
            target->DrawLine({zx, zy + size}, {zx + size, zy + size}, brush,
                             line);
        }
    }
}

// Her light in the pill's own background (islandPetGlow): a soft wash of
// her color around her that breathes with her light, and the color waves
// going out from her through the pill (see PetAnim::Kick), drawn in the
// pill's shape (`shape`, a notch's; else `rounded`) as much as `amount`.
// Low enough for the pill's texts and icons to stay easy to read. How far
// from her it reached comes back (0: nothing drawn): while a wave goes, as
// far as it goes at its end, the same each frame (see Island::NotePetArea).
float DrawPetWash(ID2D1RenderTarget* target,
                  const PetAnim& anim,
                  D2D1_POINT_2F center,
                  float h,
                  double now,
                  const PetStyle& style,
                  const D2D1_ROUNDED_RECT& rounded,
                  ID2D1Geometry* shape,
                  float amount) {
    amount *= std::clamp(style.opacity, 0.0f, 1.0f);
    PetPaint* paint = amount > 0.01f && h >= 4 ? PetPaintFor(target) : nullptr;
    if (!paint) {
        return 0;
    }
    auto fill = [&](ID2D1Brush* brush) {
        if (shape) {
            target->FillGeometry(shape, brush);
        } else {
            target->FillRoundedRectangle(rounded, brush);
        }
    };
    uint64_t key = 0;
    const D2D1_COLOR_F color =
        PetStepped(PetShownColor(anim.look, style), &key);
    float glow = anim.look.glow * anim.flick;
    if (style.animationLevel < 2) {
        glow *= 0.94f + 0.06f * (float)std::sin(now * 1.6);
    }
    const D2D1_GRADIENT_STOP washStops[] = {{0, color},
                                            {0.5f, PetAlpha(color, 0.4f)},
                                            {1, PetAlpha(color, 0)}};
    float reach = 0;
    if (ID2D1RadialGradientBrush* wash = PetGradient(
            *paint, paint->wash, paint->washKey, key, washStops, 3)) {
        const float radius = h * 1.7f;
        wash->SetCenter(center);
        wash->SetGradientOriginOffset({0, 0});
        wash->SetRadiusX(radius);
        wash->SetRadiusY(radius);
        wash->SetOpacity(std::clamp(0.2f * glow, 0.0f, 0.28f) * amount);
        fill(wash);
        reach = radius;
    }
    if (anim.waves.empty()) {
        return reach;
    }
    const D2D1_GRADIENT_STOP waveStops[] = {{0, PetAlpha(color, 0)},
                                            {0.62f, PetAlpha(color, 0)},
                                            {0.8f, color},
                                            {1, PetAlpha(color, 0)}};
    ID2D1RadialGradientBrush* wave = PetGradient(
        *paint, paint->wave, paint->waveKey, key, waveStops, 4);
    if (!wave) {
        return reach;
    }
    wave->SetCenter(center);
    wave->SetGradientOriginOffset({0, 0});
    // (A wave grows from kWaveFrom to kWaveFrom + kWaveGrow times her
    // height.)
    constexpr float kWaveFrom = 0.6f;
    constexpr float kWaveGrow = 3.6f;
    for (const PetWave& one : anim.waves) {
        const float k = (float)((now - one.at) / kPetWaveSeconds);
        if (k < 0 || k >= 1) {
            continue;
        }
        const float radius = h * (kWaveFrom + kWaveGrow * (float)PetEase(k));
        wave->SetRadiusX(radius);
        wave->SetRadiusY(radius);
        wave->SetOpacity(0.32f * one.strength * (1 - k) * amount);
        fill(wave);
        reach = std::max(reach, h * (kWaveFrom + kWaveGrow));
    }
    return reach;
}

// What it asks for, in a small rounded bubble under it (the pet is at the
// top of the screen) with its tail pointing up at it: fruit when hungry, a
// drop when thirsty, a heart when lonely. It springs in and shows 3.5 s of
// each `period` (see PetBubbleShown), `since` the need came.
void DrawPetBubble(ID2D1RenderTarget* target,
                   D2D1_POINT_2F petCenter,
                   float h,
                   PetNeed need,
                   double now,
                   double since,
                   double period) {
    const float out = PetBubbleShown(now - since, period);
    PetPaint* paint = need != PetNeed::None && out > 0 && h >= 4
                          ? PetPaintFor(target)
                          : nullptr;
    if (!paint) {
        return;
    }
    ID2D1SolidColorBrush* brush = paint->brush.get();
    const bool still = AnimationLevel() >= 2;
    const double at =
        std::fmod(std::fmod(now - since, period) + period, period);
    const float e = std::min(1.0f, (float)(at / 0.5));
    const float grow =
        still ? 1.0f
              : std::max(0.01f, 1 - std::exp(-e * 6) * std::cos(e * 11));
    const float s = h * 0.62f;
    const float wobble = still ? 0 : (float)std::sin(now * 2.2) * h * 0.02f;
    const D2D1_POINT_2F tip{petCenter.x, petCenter.y + h * 0.5f + wobble};
    D2D1::Matrix3x2F base;
    target->GetTransform(&base);
    // (Its shapes are a unit's: `unit` scales them to the bubble.)
    const D2D1::Matrix3x2F bubble =
        D2D1::Matrix3x2F::Translation(s * 0.25f, s * 0.82f) *
        D2D1::Matrix3x2F::Scale(grow, grow) *
        D2D1::Matrix3x2F::Translation(tip.x, tip.y) * base;
    const D2D1::Matrix3x2F unit = D2D1::Matrix3x2F::Scale(s, s) * bubble;
    target->SetTransform(bubble);
    brush->SetColor(D2D1::ColorF(0.957f, 0.969f, 0.973f, out));
    target->FillRoundedRectangle(
        {{-s * 0.62f, -s * 0.5f, s * 0.62f, s * 0.5f}, s * 0.42f, s * 0.42f},
        brush);
    target->SetTransform(unit);
    if (paint->tail) {
        target->FillGeometry(paint->tail.get(), brush);
    }
    if (need == PetNeed::Hungry) {
        brush->SetColor(D2D1::ColorF(1, 0.541f, 0.361f, out));
        target->FillEllipse({{-0.12f, 0.04f}, 0.22f, 0.22f}, brush);
        target->FillEllipse({{0.12f, 0.04f}, 0.22f, 0.22f}, brush);
        if (paint->stem) {
            brush->SetColor(D2D1::ColorF(0.31f, 0.749f, 0.424f, out));
            target->DrawGeometry(paint->stem.get(), brush, 0.07f,
                                 paint->caps.get());
        }
    } else if (need == PetNeed::Thirsty) {
        if (paint->drop) {
            brush->SetColor(D2D1::ColorF(0.349f, 0.722f, 1, out));
            target->FillGeometry(paint->drop.get(), brush);
        }
    } else if (paint->heart) {
        target->SetTransform(D2D1::Matrix3x2F::Scale(0.62f, 0.62f) *
                             D2D1::Matrix3x2F::Translation(0, 0.02f) * unit);
        brush->SetColor(D2D1::ColorF(1, 0.435f, 0.612f, out));
        target->FillGeometry(paint->heart.get(), brush);
    }
    target->SetTransform(base);
}

// On the minimized line too (islandPetLine, under islandPet).
bool PetOnLine() {
    return g_settings.islandPet && g_settings.islandPetLine;
}

// The room on her small pill (islandPetRoom) as a share of the usual room
// (see PetLineRect).
float PetRoomShare() {
    return std::clamp(g_settings.islandPetRoom, kPetRoomMin, kPetRoomMax) /
           100.0f;
}

// Her size (islandPetSize) as a share of her item's height.
float PetSizeShare(PetId pet = kPetFaisca) {
    return std::clamp(g_settings.*kPetKeys[pet].size, kPetSizeMin,
                      kPetSizeMax) /
           100.0f;
}

// The pet on the line: as wide as it is, with the room around it (her
// size in both, see PetSizeShare).
float PetContent(float scale) {
    return std::round(kPetLineSize * 1.05f * scale * PetSizeShare());
}
float PetHeight(float scale) {
    return std::round(kPetLineSize * scale * PetSizeShare());
}

// Her center on the hidden island's line moved away from the screen's edge
// by islandPetLineShift (pixels at 100%, towards it below 0), as it is at
// 0, and kept inside the island's window (`window`): along x upright (the
// edge on the left when `edgeAtStart`), along y otherwise (on top).
D2D1_POINT_2F LinePetPlace(D2D1_POINT_2F center,
                           float scale,
                           SIZE window,
                           bool upright,
                           bool edgeAtStart) {
    const int shift = std::clamp(g_settings.islandPetLineShift,
                                 kPetLineShiftMin, kPetLineShiftMax);
    if (shift == 0) {
        return center;
    }
    const float by = std::round(shift * scale) * (edgeAtStart ? 1 : -1);
    const float half = PetHeight(scale) / 2;
    auto inside = [half](float at, LONG size) {
        return std::clamp(at, half, std::max(half, (float)size - half));
    };
    return upright
               ? D2D1_POINT_2F{inside(center.x + by, window.cx), center.y}
               : D2D1_POINT_2F{center.x, inside(center.y + by, window.cy)};
}

// Alone on the line: centered on it, against its edge (`edgeY`, the
// window's top or bottom) and as far past it as it's thick, like
// MusicLineRect; `content` is the pet with what's playing beside it.
D2D1_RECT_F PetLineRect(float centerX,
                        float edgeY,
                        float content,
                        float scale) {
    const float width = content + std::round(20 * scale * PetRoomShare());
    const float thin =
        std::round(kPetThickness * scale * std::max(1.0f, PetSizeShare()));
    return {centerX - width / 2, edgeY - thin, centerX + width / 2,
            edgeY + thin};
}

// The same against a screen's side (the upright island): `edgeX` is the
// window's left or right, `content` the pet's height.
D2D1_RECT_F PetSideRect(float edgeX,
                        float centerY,
                        float content,
                        float scale) {
    const float length = content + std::round(16 * scale * PetRoomShare());
    const float thin = std::round(kPetSideThickness * scale *
                                  std::max(1.0f, PetSizeShare()));
    return {edgeX - thin, centerY - length / 2, edgeX + thin,
            centerY + length / 2};
}
// The next line of a song's lyrics (see Island::StepLyrics).
constexpr UINT_PTR kLyricsTimerId = 54;
// What's new's notice, a moment after the island starts (see
// Island::StartWhatsNewNotice); on a first install, the setup assistant
// instead.
constexpr UINT_PTR kWhatsNewTimerId = 55;
constexpr UINT kWhatsNewDelayMs = 10000;
// The battery charge's fill moving (see Island::UpdateFillTimer): a frame
// this often, not every one (it changes over minutes).
constexpr UINT_PTR kChargeFillTimerId = 56;
constexpr UINT kChargeFillMs = 66;
// An alarm's sound, over and over until its Stop, at most this long (like a
// call's, see kUrgentSoundMaxMs).
constexpr UINT_PTR kAlarmSoundStopTimerId = 57;
// The window in front wasn't an app's (the taskbar, one not shown yet):
// looked at once more a moment later, for the places per app (#6692).
constexpr UINT_PTR kPlaceRecheckTimerId = 60;
constexpr UINT kPlaceRecheckMs = 400;
// The app in front looked at for its profile once it stayed a moment (see
// CheckAutoProfile).
constexpr UINT_PTR kAutoProfileTimerId = 61;
constexpr UINT kAutoProfileWaitMs = 700;
// A panel opened by the mouse resting on its item (islandHoverOpen, see
// Island::HoverOpen): after this long on it; closed once the mouse has been
// off the pill and the panel this long (looked at on a timer).
constexpr UINT_PTR kHoverOpenTimerId = 62;
constexpr UINT kHoverOpenMs = 450;
constexpr UINT_PTR kHoverCloseTimerId = 63;
constexpr UINT kHoverCloseTickMs = 150;
constexpr double kHoverCloseSeconds = 0.6;
// Ctrl looked at while the mouse is on the pill (islandOrderDrag): its items
// jiggle while it's held (see Island::CheckOrderKeys).
constexpr UINT_PTR kOrderKeysTimerId = 64;
constexpr UINT kOrderKeysMs = 100;
constexpr UINT kGlassRenewMs[] = {15000, 30000, 75000};
constexpr UINT kUrgentSoundMaxMs = 60000;
constexpr UINT kPinDelayMs = 2000;
constexpr double kPinGrowSeconds = 0.22;
// What's playing stays on the pill at least this long, and this long after it
// stops (seconds).
constexpr double kMediaMinShown = 2.0;
// The title on the pill: a short one gets its artist next to it (so the
// island doesn't shrink to a sliver), and a long one is cut (with "...")
// past the width chosen (see islandMediaTitleLimit).
constexpr float kMediaTitleShortWidth = 90;
constexpr float kMediaTitleMinWidth = 60;
constexpr double kMediaLinger = 1.5;
// The wheel on what's playing changing the song: at most once in this long
// (a touchpad sends many small steps).
constexpr double kMediaWheelSeconds = 0.4;
// Whether a turn of the wheel goes to the next song: down, or up when
// reversed (islandMediaWheelReverse).
constexpr bool MediaWheelGoesNext(int delta, bool reverse) {
    return (delta < 0) != reverse;
}
// A song change notice waits this long for the new cover (an app like
// Spotify gives the title first), and a cover that came this recently is the
// new song's (see Island::NoteSongChange).
constexpr UINT_PTR kSongTimerId = 85;
constexpr UINT kSongCoverWaitMs = 1500;
constexpr double kSongCoverFreshSeconds = 1.5;
// A banner closing on a click outside it (islandBannerClickOutside): looked
// at this often while it shows; a click this soon after it came is the one
// that brought it (see Island::CheckBannerClick).
constexpr UINT_PTR kBannerClickTimerId = 86;
constexpr UINT kBannerClickMs = 50;
constexpr double kBannerClickGraceSeconds = 0.4;
// The cloaking and uncloaking events (not in older headers).
constexpr DWORD kEventObjectCloaked = 0x8017;
constexpr DWORD kEventObjectUncloaked = 0x8018;

bool PointInRect(POINT pt, const D2D1_RECT_F& rect) {
    return pt.x >= rect.left && pt.x < rect.right && pt.y >= rect.top &&
           pt.y < rect.bottom;
}

// The index of the rectangle the point is in, or -1.
int RectIndexAt(const std::vector<D2D1_RECT_F>& rects, POINT pt) {
    for (size_t i = 0; i < rects.size(); i++) {
        if (PointInRect(pt, rects[i])) {
            return (int)i;
        }
    }
    return -1;
}

// Stores the hover a panel just found; says whether it changed (so whether
// to draw again).
bool SetHover(int& hover, int now) {
    if (hover == now) {
        return false;
    }
    hover = now;
    return true;
}

template <typename T>
bool SetHover(T& hover, const T& now) {
    if (hover == now) {
        return false;
    }
    hover = now;
    return true;
}

// The mouse buttons held now (a bit each: left, right, middle).
int MouseButtonsHeld() {
    int buttons = 0;
    int bit = 1;
    for (int key : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON}) {
        if (GetAsyncKeyState(key) < 0) {
            buttons |= bit;
        }
        bit <<= 1;
    }
    return buttons;
}

// Text on lines `lineHeight` apart, wrapping at `width` (long words too),
// from the top; past `height`, the last line ends with "..." (the format's
// trimming).
winrt::com_ptr<IDWriteTextLayout> WrappedLayout(IDWriteFactory* dwrite,
                                                IDWriteTextFormat* format,
                                                const std::wstring& text,
                                                float width,
                                                float height,
                                                float lineHeight) {
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (!dwrite || !format ||
        FAILED(dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                        format, std::max(width, 1.0f),
                                        std::max(height, 1.0f),
                                        layout.put()))) {
        return nullptr;
    }
    layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    layout->SetWordWrapping(DWRITE_WORD_WRAPPING_EMERGENCY_BREAK);
    layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    layout->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, lineHeight,
                           lineHeight * 0.8f);
    return layout;
}

// How many lines that text takes (at least one).
int WrappedLineCount(IDWriteFactory* dwrite,
                     IDWriteTextFormat* format,
                     const std::wstring& text,
                     float width,
                     float lineHeight) {
    DWRITE_TEXT_METRICS metrics{};
    auto layout =
        WrappedLayout(dwrite, format, text, width, 100000, lineHeight);
    if (!layout || FAILED(layout->GetMetrics(&metrics))) {
        return 1;
    }
    return std::max(1, (int)metrics.lineCount);
}

// The text boxes' caret: blue, steady while typing (or just clicked), then
// blinking softly, fading in and out, for a few seconds (kCaretBlinkSeconds:
// four blinks), then steady again, so nothing is drawn while nothing happens.
double g_lastTyped;
constexpr double kCaretBlinkSeconds = 5;

bool CaretBlinking() {
    return NowSeconds() - g_lastTyped < kCaretBlinkSeconds;
}

D2D1_COLOR_F CaretColor(float opacity = 1) {
    const double since = NowSeconds() - g_lastTyped;
    const double shown =
        since < 0.6 || since >= kCaretBlinkSeconds
            ? 1.0
            : 0.5 + 0.5 * std::cos((since - 0.6) * 2 * kPi / 1.1);
    return Accent((float)shown * opacity);
}

