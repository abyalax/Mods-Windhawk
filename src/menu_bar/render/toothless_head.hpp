#pragma once
// Toothless' head around the dragon's eyes: the line art of
// design/ToothlessHead.html (see kHeadSilhouette and the others in
// 028_toothless_head_art.hpp) drawn in the pill's foreground, with the eyes
// (DrawEye, in the colors and shape given) in its two sockets. The eyes'
// own state (EyesState) is all there is to it: the head leans towards where
// they look and bounces when they get excited, so nothing here runs a timer
// or needs a frame of its own.

// The head's width in its height (the box of its silhouette), and how much
// of its slot's height it takes.
constexpr float kToothlessHeadAspect =
    (kHeadMaxX - kHeadMinX) / (kHeadMaxY - kHeadMinY);
// The skin of the head (islandToothlessBody), as in the design's color modes:
// black (Hitam, Night Fury), white (Putih, Light Fury) or only the lines.
enum ToothlessBody {
    kToothlessBlack,
    kToothlessWhite,
    kToothlessLines,
    kToothlessBodies
};

constexpr float kToothlessHeadShare = 0.96f;
// How far the head leans (degrees) when the eyes look all the way to a side.
constexpr float kToothlessHeadLean = 3.4f;
// The finer lines (everything but the head's outline and the sockets') show
// from this scale of the design (pixels in a unit of it) and fully at the
// second one: smaller, they'd only be noise.
constexpr float kToothlessFineFrom = 0.035f;
constexpr float kToothlessFineFull = 0.09f;

// What the head is drawn from, made once for a factory and kept: its lines
// as geometries (the silhouette and the sockets filled) and the round caps
// their strokes have.
struct ToothlessHeadArt {
    winrt::com_ptr<ID2D1Factory> factory;
    winrt::com_ptr<ID2D1StrokeStyle> caps;
    winrt::com_ptr<ID2D1PathGeometry> silhouette;
    winrt::com_ptr<ID2D1PathGeometry> sockets[2];
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> fins;
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> horns;
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> ridges;
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> creases;
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> brows;
    std::vector<winrt::com_ptr<ID2D1PathGeometry>> muzzles;
};

// A path from drawing commands (see HeadCmd), its figures filled or only
// lines.
winrt::com_ptr<ID2D1PathGeometry> HeadGeometry(ID2D1Factory* factory,
                                               const HeadCmd* cmds,
                                               int count,
                                               bool filled) {
    winrt::com_ptr<ID2D1PathGeometry> path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(path.put())) ||
        FAILED(path->Open(sink.put()))) {
        return nullptr;
    }
    bool open = false;
    for (int i = 0; i < count; i++) {
        const HeadCmd& c = cmds[i];
        switch (c.op) {
            case 'M':
                if (open) {
                    sink->EndFigure(D2D1_FIGURE_END_OPEN);
                }
                sink->BeginFigure({c.v[0], c.v[1]},
                                  filled ? D2D1_FIGURE_BEGIN_FILLED
                                         : D2D1_FIGURE_BEGIN_HOLLOW);
                open = true;
                break;
            case 'L':
                if (open) {
                    sink->AddLine({c.v[0], c.v[1]});
                }
                break;
            case 'Q':
                if (open) {
                    const D2D1_QUADRATIC_BEZIER_SEGMENT segment{
                        {c.v[0], c.v[1]}, {c.v[2], c.v[3]}};
                    sink->AddQuadraticBezier(&segment);
                }
                break;
            case 'C':
                if (open) {
                    const D2D1_BEZIER_SEGMENT segment{{c.v[0], c.v[1]},
                                                      {c.v[2], c.v[3]},
                                                      {c.v[4], c.v[5]}};
                    sink->AddBezier(&segment);
                }
                break;
            case 'Z':
                if (open) {
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    open = false;
                }
                break;
        }
    }
    if (open) {
        sink->EndFigure(D2D1_FIGURE_END_OPEN);
    }
    if (FAILED(sink->Close())) {
        return nullptr;
    }
    return path;
}

// The head's art for a factory (made again if the factory is another one),
// or nullptr if it couldn't be made.
ToothlessHeadArt* ToothlessHeadArtFor(ID2D1Factory* factory) {
    static ToothlessHeadArt art;
    if (!factory) {
        return nullptr;
    }
    if (art.factory.get() == factory && art.silhouette) {
        return &art;
    }
    art = ToothlessHeadArt();
    art.factory.copy_from(factory);
    bool ok =
        SUCCEEDED(factory->CreateStrokeStyle(
            D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND,
                                        D2D1_CAP_STYLE_ROUND,
                                        D2D1_CAP_STYLE_ROUND,
                                        D2D1_LINE_JOIN_ROUND),
            nullptr, 0, art.caps.put()));
    art.silhouette = HeadGeometry(factory, kHeadSilhouette,
                                  (int)std::size(kHeadSilhouette), true);
    art.sockets[0] = HeadGeometry(factory, kHeadLeftSocket,
                                  (int)std::size(kHeadLeftSocket), true);
    art.sockets[1] = HeadGeometry(factory, kHeadRightSocket,
                                  (int)std::size(kHeadRightSocket), true);
    auto lines = [&](const HeadPath* paths, int count,
                     std::vector<winrt::com_ptr<ID2D1PathGeometry>>& out) {
        for (int i = 0; i < count; i++) {
            out.push_back(HeadGeometry(factory, paths[i].cmds, paths[i].count,
                                       false));
        }
    };
    lines(kHeadFins, (int)std::size(kHeadFins), art.fins);
    lines(kHeadHorns, (int)std::size(kHeadHorns), art.horns);
    lines(kHeadRidges, (int)std::size(kHeadRidges), art.ridges);
    lines(kHeadCreases, (int)std::size(kHeadCreases), art.creases);
    lines(kHeadBrows, (int)std::size(kHeadBrows), art.brows);
    lines(kHeadMuzzles, (int)std::size(kHeadMuzzles), art.muzzles);
    ok = ok && art.silhouette && art.sockets[0] && art.sockets[1];
    if (!ok) {
        art = ToothlessHeadArt();
        return nullptr;
    }
    return &art;
}

// A slot's width for the head (at a height).
float ToothlessHeadWidth(float height) {
    return std::round(height * kToothlessHeadShare * kToothlessHeadAspect) + 2;
}

// Pixels in one unit of the design, for the head in a slot.
float ToothlessHeadScale(const D2D1_RECT_F& rect) {
    const float width = rect.right - rect.left - 2;
    const float height = rect.bottom - rect.top;
    return std::max(0.0f,
                    std::min(height * kToothlessHeadShare / (kHeadMaxY - kHeadMinY),
                             width / (kHeadMaxX - kHeadMinX)));
}

// Where an eye (0 the left one, 1 the right one) of the head in a slot is
// (the head upright: it leans only a little).
D2D1_POINT_2F ToothlessEyeCenter(const D2D1_RECT_F& rect, int e) {
    const float scale = ToothlessHeadScale(rect);
    return {(rect.left + rect.right) / 2 + (kHeadEyeX[e] - kHeadMiddleX) * scale,
            (rect.top + rect.bottom) / 2 + (kHeadEyeY - kHeadMiddleY) * scale};
}

// The skin's shading, as the design's head gradient (a radial one from the
// brow to the chin, in the design's coordinates), or none.
winrt::com_ptr<ID2D1RadialGradientBrush> ToothlessSkinBrush(
    ID2D1RenderTarget* target,
    int body,
    float opacity) {
    static constexpr int kBlack[4] = {0x3F3F46, 0x222226, 0x111114, 0x050507};
    static constexpr int kWhite[4] = {0xFFFFFF, 0xE2E8F0, 0x94A3B8, 0x475569};
    static constexpr float kAt[4] = {0.1f, 0.52f, 0.85f, 1.0f};
    const int* colors = body == kToothlessWhite ? kWhite : kBlack;
    D2D1_GRADIENT_STOP stops[5];
    stops[0] = {0.0f, RgbColor(colors[0], opacity)};
    for (int i = 0; i < 4; i++) {
        stops[i + 1] = {kAt[i], RgbColor(colors[i], opacity)};
    }
    winrt::com_ptr<ID2D1GradientStopCollection> collection;
    winrt::com_ptr<ID2D1RadialGradientBrush> skin;
    if (FAILED(target->CreateGradientStopCollection(stops, 5, collection.put())) ||
        FAILED(target->CreateRadialGradientBrush(
            D2D1::RadialGradientBrushProperties({322, 265}, {0, -27}, 225, 225),
            collection.get(), skin.put()))) {
        return nullptr;
    }
    return skin;
}

// Draw the head with the middle of its silhouette at `middle`, `scale`
// pixels in one unit of the design, leaning `lean` degrees and raised
// `lift` units of the design, with the eyes in it (their wobble, `wide` and
// `tall`, from EyesState::Wobble). In the target's transform as it is.
void DrawToothlessHeadAt(ID2D1RenderTarget* target,
                         ID2D1Factory* factory,
                         ID2D1SolidColorBrush* brush,
                         D2D1_POINT_2F middle,
                         float scale,
                         float lean,
                         float lift,
                         float wide,
                         float tall,
                         const EyesState& eyes,
                         const EyeTheme& theme,
                         const EyeShape& shape,
                         float opacity) {
    if (opacity <= 0.01f || scale < 0.02f) {
        return;
    }
    ToothlessHeadArt* art = ToothlessHeadArtFor(factory);
    if (!art) {
        return;
    }
    D2D1_MATRIX_3X2_F saved{};
    target->GetTransform(&saved);
    const D2D1_MATRIX_3X2_F base =
        D2D1::Matrix3x2F::Translation(-kHeadMiddleX, -kHeadMiddleY) *
        D2D1::Matrix3x2F::Scale(scale, scale) *
        D2D1::Matrix3x2F::Rotation(lean, D2D1::Point2F(0, 0)) *
        D2D1::Matrix3x2F::Translation(middle.x, middle.y + lift * scale) *
        saved;
    target->SetTransform(base);

    // The skin (islandToothlessBody) and the color of the lines on it: white
    // on the black skin, slate on the white one, the foreground's when there
    // is only the lines.
    const int body = std::clamp(g_settings.islandToothlessBody, 0,
                                (int)kToothlessBodies - 1);
    auto ink = [&](float alpha) {
        return body == kToothlessLines   ? Fg(alpha)
               : body == kToothlessWhite ? RgbColor(0x334155, alpha)
                                         : D2D1_COLOR_F{1, 1, 1, alpha};
    };

    const float fine = std::clamp((scale - kToothlessFineFrom) /
                                      (kToothlessFineFull - kToothlessFineFrom),
                                  0.0f, 1.0f);
    // A line's width: the design's, or a pixel's part if that's thinner.
    auto width = [&](float designWidth, float minPixels) {
        return std::max(designWidth, minPixels / scale);
    };
    auto lines = [&](const std::vector<winrt::com_ptr<ID2D1PathGeometry>>& paths,
                     const HeadPath* widths, float minPixels, float alpha) {
        if (alpha <= 0.01f) {
            return;
        }
        brush->SetColor(ink(alpha * opacity));
        for (size_t i = 0; i < paths.size(); i++) {
            if (paths[i]) {
                target->DrawGeometry(paths[i].get(), brush,
                                     width(widths[i].width, minPixels),
                                     art->caps.get());
            }
        }
    };
    auto dots = [&](const HeadDot* list, int count, float designWidth,
                    float alpha) {
        if (alpha <= 0.01f) {
            return;
        }
        brush->SetColor(ink(alpha * opacity));
        for (int i = 0; i < count; i++) {
            const HeadDot& dot = list[i];
            if (dot.rot != 0) {
                target->SetTransform(
                    D2D1::Matrix3x2F::Rotation(dot.rot * 57.29578f,
                                               {dot.x, dot.y}) *
                    base);
            }
            target->DrawEllipse({{dot.x, dot.y}, dot.rx, dot.ry}, brush,
                                width(designWidth, 0.5f), art->caps.get());
            if (dot.rot != 0) {
                target->SetTransform(base);
            }
        }
    };

    // The head: its skin (none with only the lines) and its outline.
    if (body != kToothlessLines) {
        if (auto skin = ToothlessSkinBrush(target, body, opacity)) {
            target->FillGeometry(art->silhouette.get(), skin.get());
        }
    }
    brush->SetColor(ink(0.92f * opacity));
    target->DrawGeometry(art->silhouette.get(), brush, width(4.2f, 1.0f),
                         art->caps.get());

    lines(art->fins, kHeadFins, 0.8f, 0.85f);
    lines(art->horns, kHeadHorns, 0.5f, 0.7f * fine);
    lines(art->ridges, kHeadRidges, 0.5f, 0.7f * fine);
    lines(art->muzzles, kHeadMuzzles, 0.7f, 0.85f);
    dots(&kHeadForeheadMark, 1, 1.8f, 0.7f * fine);
    dots(kHeadFreckles, (int)std::size(kHeadFreckles), 1.8f, 0.6f * fine);
    dots(kHeadScales, (int)std::size(kHeadScales), 1.7f, 0.6f * fine);

    // The sockets, and the eyes in them (the dragon's, as they are).
    for (int e = 0; e < 2; e++) {
        brush->SetColor(RgbColor(theme.socket, opacity));
        target->FillGeometry(art->sockets[e].get(), brush);
    }
    for (int e = 0; e < 2; e++) {
        DrawEye(target, factory, brush, e, kHeadEyeX[e], kHeadEyeY,
                kHeadEyeUnit, wide, tall, eyes, theme, shape, opacity);
    }
    brush->SetColor(ink(0.92f * opacity));
    for (int e = 0; e < 2; e++) {
        target->DrawGeometry(art->sockets[e].get(), brush, width(3.3f, 0.8f),
                             art->caps.get());
    }
    lines(art->creases, kHeadCreases, 0.5f, 0.7f * fine);
    lines(art->brows, kHeadBrows, 0.6f, 0.8f);

    target->SetTransform(saved);
}

// Draw the head, with the eyes in it, in a slot: it leans towards where the
// eyes look and rises with their excited bounce (the eyes' lift, in the
// design's units).
void DrawToothlessHead(ID2D1RenderTarget* target,
                       ID2D1Factory* factory,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& rect,
                       const EyesState& eyes,
                       const EyeTheme& theme,
                       const EyeShape& shape,
                       float opacity,
                       double now) {
    float lift = 0;
    float wide = 1;
    float tall = 1;
    eyes.Wobble(now, &lift, &wide, &tall);
    const double look = std::clamp(
        (eyes.pupilX[0] + eyes.pupilX[1]) / 2 / kEyesMaxLook, -1.0, 1.0);
    DrawToothlessHeadAt(
        target, factory, brush,
        {(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2},
        ToothlessHeadScale(rect), (float)look * kToothlessHeadLean,
        lift * kHeadEyeUnit * 1.5f, wide, tall, eyes, theme, shape, opacity);
}
