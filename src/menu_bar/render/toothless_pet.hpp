#pragma once
// Faísca's body as Toothless' head (see DrawPetFaisca, which calls this in
// place of her lit ball and her eyes): the head from DrawToothlessHeadAt with
// the dragon's eyes in it, shown from what she feels (her PetAnim) instead of
// from the dragon's own eyes (EyesState): where she looks, her blinks, how
// open her eyes are. The squash, hops, turns, rings and everything else
// she does stay hers, drawn by DrawPetFaisca around it.

// How tall the head is in her radius.
constexpr float kToothlessPetHeight = 2.9f;
// How far (in units of the eyes' shape) her pupils go when she looks all the
// way to a side or up and down.
constexpr double kToothlessPetLookX = 8;
constexpr double kToothlessPetLookY = 6.5;

// The dragon's eyes as she has them now: the pupils where she looks, the lids
// as her blink and her mood's heavy lids leave them (asleep, all the way
// down), the pupils wide when her eyes are (surprised, asking to play).
EyesState ToothlessPetEyes(const PetAnim& anim, bool still) {
    const PetLookParams& a = anim.look;
    EyesState eyes;
    // (The mouse near them: the pupils the plain eyes would have, as much as
    // gazeWeight says; else hers, where her mood or her acts look.)
    const double mouse = std::clamp((double)anim.gazeWeight, 0.0, 1.0);
    const EyeShape& shape = kEyeShapes[0];
    const float big = std::max(0.0f, a.open - 1);
    const double width = std::clamp(kEyePupilWidth + big * 40 + a.wide * 10,
                                    kEyePupilWidth, 12.0);
    const double height = std::clamp(kEyePupilHeight + big * 15 + a.wide * 2,
                                     kEyePupilHeight, 16.0);
    const double roomX = std::max(0.0, shape.rx - 1 - width);
    const double roomY = std::max(0.0, shape.ry - 1 - height);
    // Additional hard limit to prevent pupils from moving too far
    // This is a safety measure in case the dragon eyes state has incorrect values
    const double hardLimitX = kEyesMaxLook;  // 9 units
    const double hardLimitY = kEyesMaxLook;
    for (int e = 0; e < 2; e++) {
        const double herX =
            std::clamp((double)anim.eyeX, -1.2, 1.2) * kToothlessPetLookX;
        const double herY =
            std::clamp((double)anim.eyeY, -1.2, 1.2) * kToothlessPetLookY;
        const double gazeX = std::clamp(anim.gazeX[e], -roomX, roomX);
        const double gazeY = std::clamp(anim.gazeY[e], -roomY, roomY);
        // Clamp the final blended position to ensure it doesn't exceed reasonable limits
        eyes.pupilX[e] = std::clamp(herX + (gazeX - herX) * mouse, -hardLimitX, hardLimitX);
        eyes.pupilY[e] = std::clamp(herY + (gazeY - herY) * mouse, -hardLimitY, hardLimitY);
    }
    const float blink = still ? 1 : anim.blink;
    const float open = std::clamp(blink * (1 - a.lid * 0.9f), 0.0f, 1.0f);
    eyes.lid = 1 - open;
    eyes.width = std::clamp(kEyePupilWidth + big * 40 + a.wide * 10,
                            kEyePupilWidth, 12.0);
    eyes.height = std::clamp(kEyePupilHeight + big * 15 + a.wide * 2,
                             kEyePupilHeight, 16.0);
    return eyes;
}

// Her eyes' colors: the ones chosen for Toothless' heads, but crimson when
// she's angry and ocean blue when she's down.
const EyeTheme& ToothlessPetTheme(const PetLookParams& a) {
    if (a.red > 0.5f) {
        return kEyeThemes[4];
    }
    if (a.cool > 0.35f) {
        return kEyeThemes[1];
    }
    return ChosenToothlessEyeTheme();
}

// The head in her body's place: its middle on the body's (the target's
// transform has the body's squash, turn and place) for a body of radius `r`.
void DrawToothlessPetBody(ID2D1RenderTarget* target,
                          ID2D1SolidColorBrush* brush,
                          float r,
                          const PetAnim& anim,
                          bool still,
                          float opacity) {
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    if (!factory) {
        return;
    }
    const EyesState eyes = ToothlessPetEyes(anim, still);
    // (She leans towards where her body goes; the squash and the turn are
    // in the transform already.)
    DrawToothlessHeadAt(target, factory.get(), brush, {0, 0},
                        r * kToothlessPetHeight / (kHeadMaxY - kHeadMinY),
                        anim.bodyX * kToothlessHeadLean, 0, 1, 1, eyes,
                        ToothlessPetTheme(anim.look), kEyeShapes[0], opacity);
}
