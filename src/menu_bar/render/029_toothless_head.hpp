#pragma once
// Toothless' head, wrapped around the dragon eyes (see docs/dragon_eyes.md
// and design/ToothlessHead.html). The eyes themselves are untouched: this
// only adds the head shape behind/around what DrawEyes already draws.
//
// design/ToothlessHead.html draws a large, hand-inked illustration (its
// own canvas is roughly 650x500) meant to be looked at up close. On the
// pill, this head is a few dozen pixels tall, so the fine hatching, the
// forehead's diamond markings and the muzzle's freckles would just be
// noise at that size -- only what still reads as a silhouette at a glance
// survives here: the head's outline (horns, ears, cheeks, jaw), the two
// cheek fins, and a single smile line. The path data below (coordinates
// and curve kinds) is copied as-is from that file's HEAD_SILHOUETTE,
// CHEEK_FINS and the first entry of MUZZLE_PATHS.

// One command of a path, in design/ToothlessHead.html's own coordinates.
// 'M' move (a,b), 'L' line (a,b), 'Q' quadratic (ctrl a,b; end c,d),
// 'C' cubic (ctrl1 a,b; ctrl2 c,d; end e,f), 'Z' close (no numbers).
struct HeadCmd {
    char op;
    float a, b, c, d, e, f;
};

// The silhouette's own bounding box in design/ToothlessHead.html's canvas:
// every other path below shares this same coordinate space, so one scale
// and offset (see ToothlessHeadTransform) places all of them together.
constexpr float kToothlessHeadDesignLeft = 69;
constexpr float kToothlessHeadDesignTop = 40;
constexpr float kToothlessHeadDesignWidth = 515;
constexpr float kToothlessHeadDesignHeight = 442;

// Main head silhouette: tall horns, ears, broad cheeks, jawline.
constexpr HeadCmd kToothlessHeadSilhouette[] = {
    {'M', 112, 327, 0, 0, 0, 0},
    {'C', 103, 281, 109, 222, 128, 167},
    {'C', 146, 116, 178, 70, 211, 51},
    {'C', 230, 40, 243, 42, 237, 66},
    {'L', 235, 76, 0, 0, 0, 0},
    {'Q', 244, 78, 235, 87, 0, 0},
    {'Q', 242, 91, 231, 99, 0, 0},
    {'Q', 239, 104, 227, 112, 0, 0},
    {'Q', 234, 119, 223, 126, 0, 0},
    {'L', 216, 168, 0, 0, 0, 0},
    {'Q', 208, 173, 198, 176, 0, 0},
    {'C', 226, 169, 247, 165, 263, 156},
    {'C', 275, 145, 288, 121, 301, 105},
    {'C', 316, 91, 308, 133, 307, 150},
    {'Q', 306, 159, 315, 159, 0, 0},
    {'L', 324, 147, 0, 0, 0, 0},
    {'L', 331, 159, 0, 0, 0, 0},
    {'Q', 340, 161, 348, 156, 0, 0},
    {'C', 351, 133, 353, 99, 369, 108},
    {'C', 395, 122, 405, 151, 413, 170},
    {'C', 427, 178, 441, 186, 455, 194},
    {'C', 446, 188, 440, 183, 438, 174},
    {'L', 441, 128, 0, 0, 0, 0},
    {'Q', 434, 120, 442, 115, 0, 0},
    {'Q', 434, 108, 444, 102, 0, 0},
    {'Q', 437, 95, 447, 89, 0, 0},
    {'Q', 440, 81, 451, 76, 0, 0},
    {'C', 447, 52, 458, 52, 475, 60},
    {'C', 511, 78, 532, 125, 540, 178},
    {'C', 547, 229, 531, 278, 520, 323},
    {'C', 541, 296, 552, 274, 566, 277},
    {'C', 583, 280, 584, 304, 575, 333},
    {'C', 565, 368, 543, 393, 521, 408},
    {'C', 512, 434, 492, 449, 461, 459},
    {'C', 415, 474, 352, 481, 296, 482},
    {'C', 235, 477, 183, 465, 148, 445},
    {'C', 125, 431, 111, 412, 104, 387},
    {'C', 86, 374, 75, 356, 72, 329},
    {'C', 69, 304, 75, 280, 87, 276},
    {'C', 98, 272, 105, 294, 112, 327},
    {'Z', 0, 0, 0, 0, 0, 0},
};

// Lower cheek fins, left and right (open strokes in the original; filled
// here, since a thin stroke is lost at the pill's size).
constexpr HeadCmd kToothlessCheekFinLeft[] = {
    {'M', 108, 382, 0, 0, 0, 0},
    {'C', 93, 378, 82, 379, 84, 391},
    {'C', 91, 409, 110, 422, 132, 420},
};
constexpr HeadCmd kToothlessCheekFinRight[] = {
    {'M', 500, 404, 0, 0, 0, 0},
    {'C', 519, 399, 539, 400, 544, 410},
    {'C', 544, 421, 523, 435, 497, 433},
};

// The muzzle's main smile curve (MUZZLE_PATHS' first entry): stroked.
constexpr HeadCmd kToothlessSmile[] = {
    {'M', 127, 382, 0, 0, 0, 0},
    {'C', 145, 405, 180, 422, 218, 434},
    {'C', 251, 445, 279, 450, 296, 451},
    {'C', 326, 448, 366, 441, 402, 430},
    {'C', 444, 418, 477, 400, 493, 381},
};

// Width for a head this tall: the design's own aspect ratio (its
// silhouette's bounding box, 515 wide by 442 tall).
float ToothlessHeadWidth(float height) {
    return std::round(
        height * (kToothlessHeadDesignWidth / kToothlessHeadDesignHeight));
}

// A path geometry from `cmds` (see HeadCmd), in design/ToothlessHead.html's
// own coordinates (apply the transform with SetTransform before drawing,
// not here, so the same geometry can be reused at any size or place).
// `closed` is whether the list already ends with 'Z' (a filled shape) or
// needs an open ending added for it (a line to stroke).
winrt::com_ptr<ID2D1PathGeometry> BuildHeadPath(ID2D1Factory* factory,
                                                const HeadCmd* cmds,
                                                int count,
                                                bool closed) {
    winrt::com_ptr<ID2D1PathGeometry> path;
    winrt::com_ptr<ID2D1GeometrySink> sink;
    if (!factory || FAILED(factory->CreatePathGeometry(path.put())) ||
        FAILED(path->Open(sink.put()))) {
        return nullptr;
    }
    // 'Z' isn't handled here: every figure gets exactly one EndFigure,
    // below, after the loop, in `closed`'s mode -- a trailing 'Z' in the
    // data (as in kToothlessHeadSilhouette) is only there to read like
    // design/ToothlessHead.html's own path data; it does nothing itself.
    for (int i = 0; i < count; i++) {
        const HeadCmd& c = cmds[i];
        switch (c.op) {
            case 'M':
                sink->BeginFigure({c.a, c.b}, closed
                                                  ? D2D1_FIGURE_BEGIN_FILLED
                                                  : D2D1_FIGURE_BEGIN_HOLLOW);
                break;
            case 'L':
                sink->AddLine({c.a, c.b});
                break;
            case 'Q': {
                const D2D1_QUADRATIC_BEZIER_SEGMENT seg{{c.a, c.b},
                                                        {c.c, c.d}};
                sink->AddQuadraticBezier(&seg);
                break;
            }
            case 'C': {
                const D2D1_BEZIER_SEGMENT seg{{c.a, c.b}, {c.c, c.d},
                                              {c.e, c.f}};
                sink->AddBezier(&seg);
                break;
            }
        }
    }
    sink->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
    if (FAILED(sink->Close())) {
        return nullptr;
    }
    return path;
}

// The transform taking design/ToothlessHead.html's coordinates onto
// `rect` alone (its silhouette's bounding box exactly filling it); the
// caller composes this with whatever transform is already set on the
// target (so it still turns upright on a vertical bar, same as DrawEyes
// relies on the caller's transform for) -- this doesn't fetch or include
// that transform itself, to avoid applying it twice.
D2D1::Matrix3x2F ToothlessHeadTransform(const D2D1_RECT_F& rect) {
    const float scale =
        (rect.bottom - rect.top) / kToothlessHeadDesignHeight;
    return D2D1::Matrix3x2F::Translation(
               -kToothlessHeadDesignLeft, -kToothlessHeadDesignTop) *
           D2D1::Matrix3x2F::Scale(scale, scale) *
           D2D1::Matrix3x2F::Translation(rect.left, rect.top);
}

// Toothless' head, wrapped around the dragon eyes (`eyes`, drawn exactly
// as DrawEyes always does, in kEyeThemes[0]/kEyeShapes[0]): the
// silhouette, cheek fins and a smile line from design/ToothlessHead.html,
// simplified for the pill's size (see this file's own comment above).
void DrawToothlessHead(ID2D1RenderTarget* target,
                       ID2D1Factory* factory,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& rect,
                       const EyesState& eyes,
                       float opacity,
                       double now) {
    if (opacity <= 0.01f || !factory) {
        return;
    }
    const float scale =
        (rect.bottom - rect.top) / kToothlessHeadDesignHeight;
    D2D1::Matrix3x2F was;
    target->GetTransform(&was);
    target->SetTransform(ToothlessHeadTransform(rect) * was);
    if (auto head = BuildHeadPath(factory, kToothlessHeadSilhouette,
                                  (int)std::size(kToothlessHeadSilhouette),
                                  true)) {
        brush->SetColor(RgbColor(0x064E3B, opacity));
        target->FillGeometry(head.get(), brush);
    }
    for (const auto* fin : {&kToothlessCheekFinLeft[0],
                            &kToothlessCheekFinRight[0]}) {
        const int count = fin == &kToothlessCheekFinLeft[0]
                              ? (int)std::size(kToothlessCheekFinLeft)
                              : (int)std::size(kToothlessCheekFinRight);
        if (auto shape = BuildHeadPath(factory, fin, count, true)) {
            brush->SetColor(RgbColor(0x047857, opacity));
            target->FillGeometry(shape.get(), brush);
        }
    }
    if (auto smile = BuildHeadPath(factory, kToothlessSmile,
                                   (int)std::size(kToothlessSmile), false)) {
        brush->SetColor(RgbColor(0x020617, opacity));
        target->DrawGeometry(smile.get(), brush, std::max(1.0f, 3.5f * scale));
    }
    target->SetTransform(was);
    // The two eye sockets' combined box in the same design coordinates
    // (left 149..252, right 379..479, both 291..396 tall): DrawEyes
    // centers its pair in whatever rect it's given, by its own height, so
    // passing that box mapped onto `rect` lands the eyes where the head's
    // face has room for them.
    const D2D1_RECT_F eyeBox = {
        rect.left + (149 - kToothlessHeadDesignLeft) * scale,
        rect.top + (291 - kToothlessHeadDesignTop) * scale,
        rect.left + (479 - kToothlessHeadDesignLeft) * scale,
        rect.top + (396 - kToothlessHeadDesignTop) * scale};
    DrawEyes(target, factory, brush, eyeBox, eyes, kEyeThemes[0],
            kEyeShapes[0], opacity, now);
}
