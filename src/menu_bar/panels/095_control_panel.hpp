#pragma once
// The apps with a place of their own, and the open ones to add.
void ControlPanel::DrawAppPlaces(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawHeader(target, brush, AppPlacesTitle());
    // The list is laid out where it starts: moved up by its scroll only.
    const D2D1_RECT_F& viewport = m_appPlacesViewport;
    BeginScrollArea(target, viewport, m_appPlacesScroll);
    D2D1_MATRIX_3X2_F list;
    target->GetTransform(&list);
    target->SetTransform(D2D1::Matrix3x2F::Translation(0, -viewport.top) *
                         *D2D1::Matrix3x2F::ReinterpretBaseType(&list));
    for (size_t i = 0; i < m_appPlaceRows.size() && i < AppPlaces().size();
         i++) {
        const D2D1_RECT_F& row = m_appPlaceRows[i];
        const IslandPlace& place = AppPlaces()[i];
        const bool hover = (m_hover.part == Part::AppPlaceDot &&
                            m_hover.index / 9 == (int)i) ||
                           (m_hover.part == Part::AppPlaceRemove &&
                            m_hover.index == (int)i);
        if (const float lit = Hover(row, hover); lit > 0.01f) {
            const float radius = std::round(10 * s);
            brush->SetColor(Fg(0.06f * lit));
            GlassFill(target, {row, radius, radius}, brush);
        }
        const float nameBottom = m_appPlaceRemoves[i].bottom;
        brush->SetColor(Fg(0.92f));
        DrawMarquee(target, brush, AppDisplayName(place.appId),
                    m_subtitleFormat.get(),
                    {row.left + std::round(10 * s), row.top,
                     m_appPlaceGrids[i].left - std::round(8 * s), nameBottom});
        // Its order, then its icons: lit when shown while it's in front,
        // dimmed and struck through when hidden (fading between the two).
        if (i < m_appOrderStrips.size()) {
            DrawOrderStrip(target, brush, {}, (int)i);
        }
        for (const auto& [index, chip] : m_appItemChips) {
            if (index / kAppChipStride != (int)i) {
                continue;
            }
            const int group = index % kAppChipStride;
            const bool lit =
                m_hover.part == Part::AppItemChip && m_hover.index == index;
            const float round = std::round(8 * s);
            // A chip that switches something for this app: brighter as it's
            // on, struck through while off.
            auto drawSwitchChip = [&](const D2D1_RECT_F& area, float on,
                                      WCHAR glyph) {
                brush->SetColor(
                    Fg((0.08f + 0.08f * Hover(area, lit)) * (0.5f + on / 2)));
                GlassFill(target, {area, round, round}, brush);
                brush->SetColor(Fg(0.3f + 0.65f * on));
                DrawGlyph(target, &glyph, 1, m_smallIconFormat.get(), area,
                          brush);
                if (on < 0.99f) {
                    const float strike = std::round(8 * s);
                    brush->SetColor(Fg(0.6f * (1 - on)));
                    target->DrawLine({area.left + strike, area.bottom - strike},
                                     {area.right - strike, area.top + strike},
                                     brush,
                                     std::max(1.0f, std::round(1.5f * s)));
                }
            };
            if (group >= kStepChipFirst) {
                // Its room from the edges and size: its name and value (its
                // own, or the one for all apps), the slider, and the button
                // back to the one for all apps (dimmed while it is).
                const int step = group - kStepChipFirst;
                const int which = step / 3;
                const int value = which ? place.size : place.gap;
                const IslandSlider& info = kIslandSliders[which ? 0 : 1];
                const int usual = IslandSliderValue(which ? 0 : 1);
                const bool own = value >= 0;
                const int shownValue = own ? value : usual;
                if (step % 3 == 0) {
                    const std::wstring text =
                        (which ? std::wstring(Tr(L"Size", L"Tamanho")) +
                                     L" \u00B7 " + std::to_wstring(shownValue) +
                                     L"%"
                               : std::wstring(Tr(L"Edge", L"Borda")) +
                                     L" \u00B7 " + std::to_wstring(shownValue) +
                                     L" px") +
                        (own ? L"" : Tr(L" (all apps)", L" (todos)"));
                    brush->SetColor(Fg(own ? 0.9f : 0.55f));
                    D2D1_RECT_F name = chip;
                    for (const auto& [other, otherRect] : m_appItemChips) {
                        if (other == index + 1) {
                            name.right = otherRect.left - std::round(6 * s);
                        }
                    }
                    DrawMarquee(target, brush, text, m_smallFormat.get(), name);
                } else if (step % 3 == 1) {
                    DrawSliderTrack(target, brush, chip, info.min, info.max,
                                    info.usual, shownValue,
                                    lit || (m_dragging &&
                                            m_dragIndex ==
                                                kDragAppSlider -
                                                    ((int)i * 2 + which)));
                } else {
                    if (const float glow = Hover(chip, own && lit);
                        glow > 0.01f) {
                        const float radius = (chip.bottom - chip.top) / 2;
                        brush->SetColor(Fg(0.12f * glow));
                        GlassFill(target, {chip, radius, radius}, brush);
                    }
                    brush->SetColor(Fg(own ? 0.85f : 0.25f));
                    const WCHAR restore = 0xE72C;
                    DrawGlyph(target, &restore, 1, m_smallIconFormat.get(),
                              chip, brush);
                }
                continue;
            }
            if (group >= kMediaChipFirst && group < kClockChipFirst) {
                // What's playing's buttons, or its cover and title: lit when
                // shown for this app (each on its own, like its note).
                const int part = group == kMediaChipFirst ? kAppMediaButtons
                                                          : kAppMediaTitle;
                const int parts =
                    place.media >= 0
                        ? place.media
                        : (g_mediaButtonsInPill ? kAppMediaButtons : 0) |
                              (g_mediaTitleInPill ? kAppMediaTitle : 0);
                const float on = std::clamp(
                    KnobFor(5000 + index, (parts & part) != 0), 0.0f, 1.0f);
                drawSwitchChip(chip, on,
                               part == kAppMediaButtons ? kGlyphPlay
                                                        : (WCHAR)0xE93C);
                continue;
            }
            if (group >= kClockChipFirst) {
                // The clock's parts and the clock in the middle: lit when so
                // for this app.
                const int part = group - kClockChipFirst;
                const int parts =
                    place.clock >= 0 ? place.clock : GlobalClockParts();
                const bool partOn = group == kClockCenterChip
                                        ? PlaceClockCenter(&place)
                                        : ((parts >> part) & 1) != 0;
                const float on =
                    std::clamp(KnobFor(5000 + index, partOn), 0.0f, 1.0f);
                brush->SetColor(
                    Fg((0.08f + 0.08f * Hover(chip, lit)) * (0.5f + on / 2)));
                GlassFill(target, {chip, round, round}, brush);
                static const PCWSTR kNames[kClockParts + 1][2] = {
                    {L"Seconds", L"Segundos"},
                    {L"Weekday", L"Dia sem."},
                    {L"Date", L"Data"},
                    {L"Year", L"Ano"},
                    {L"Middle", L"No meio"}};
                PCWSTR name = Tr(kNames[part][0], kNames[part][1]);
                brush->SetColor(Fg(0.3f + 0.65f * on));
                target->DrawText(name, (UINT32)wcslen(name), m_smallFormat.get(),
                                 chip, brush);
                continue;
            }
            const float shown = std::clamp(
                KnobFor(5000 + index,
                        !((place.own ? place.hidden
                                     : place.hidden | GloballyHiddenGroups()) &
                          (PillMask{1} << group)) &&
                            OnlineGroupAllowed((PillGroup)group)),
                0.0f,
                1.0f);
            drawSwitchChip(chip, shown, kPillGroupInfo[group].glyph);
        }
        if (m_appPlaceGrids[i].right > m_appPlaceGrids[i].left) {
            DrawPlaceGrid(target, brush, m_appPlaceGrids[i], place.x, place.y,
                          m_hover.part == Part::AppPlaceDot &&
                                  m_hover.index / 9 == (int)i
                              ? m_hover.index % 9
                              : -1,
                          1);
        }
        const WCHAR close = kGlyphClose;
        brush->SetColor(Fg(0.45f + 0.5f * Hover(m_appPlaceRemoves[i],
                                                m_hover.part ==
                                                        Part::AppPlaceRemove &&
                                                    m_hover.index == (int)i)));
        DrawGlyph(target, &close, 1, m_iconFormat.get(), m_appPlaceRemoves[i],
                  brush);
    }
    PCWSTR add = m_openApps.empty()
                     ? Tr(L"Open an app to give it a place",
                          L"Abra um app para dar uma posição a ele")
                     : Tr(L"Add an open app", L"Adicionar um app aberto");
    brush->SetColor(Fg(0.5f));
    target->DrawText(add, (UINT32)wcslen(add), m_smallFormat.get(),
                     m_addAppsHeader, brush);
    for (size_t i = 0; i < m_openAppChips.size() && i < m_openApps.size();
         i++) {
        const D2D1_RECT_F& chip = m_openAppChips[i];
        const bool hover =
            m_hover.part == Part::AppPlaceAdd && m_hover.index == (int)i;
        const float radius = std::round(10 * s);
        brush->SetColor(Fg(0.07f + 0.07f * Hover(chip, hover)));
        GlassFill(target, {chip, radius, radius}, brush);
        brush->SetColor(Fg(0.85f));
        const std::wstring name = L"+  " + AppDisplayName(m_openApps[i]);
        DrawMarquee(target, brush, name, m_smallFormat.get(),
                    {chip.left + std::round(10 * s), chip.top,
                     chip.right - std::round(8 * s), chip.bottom});
    }
    PCWSTR hint =
        g_settings.islandFreeDrag
            ? Tr(L"While the app is in front, the pill moves there and shows "
                 L"only the lit icons. Dragging it then changes its place too.",
                 L"Com o app na frente, a pílula vai para lá e mostra só os "
                 L"ícones acesos. Arrastar a pílula também muda a posição.")
            : Tr(L"While the app is in front, the pill moves there and shows "
                 L"only the lit icons.",
                 L"Com o app na frente, a pílula vai para lá e mostra só os "
                 L"ícones acesos.");
    brush->SetColor(Fg(0.45f));
    DrawMarquee(target, brush, hint, m_smallFormat.get(), m_status, true);
    EndScrollArea(target);
    DrawScrollBar(target, brush, viewport, m_appPlacesScroll);
}

// A look's slider moved (see kLookNumbers): its value shown right away, and
// kept when `keep` (once the slider is let go).
void SetLookNumber(int slider, int value, bool keep) {
    for (const LookNumber& look : kLookNumbers) {
        if (look.slider != slider) {
            continue;
        }
        const IslandSlider& range = kIslandSliders[slider];
        value = std::clamp(value, range.min, range.max);
        if (keep) {
            StoreProfileInt(look.key, value);
        }
        if (look.effect == LookEffect::Panels) {
            *look.value = value;
            if (keep && g_island && !g_applyingProfile) {
                ForEachIsland(&Island::RescalePanels);
            }
        } else if (value != *look.value) {
            *look.value = value;
            if (look.effect == LookEffect::Redraw) {
                ShowPrefsChanged();
            }
        }
        return;
    }
}

// The sliders of Faísca's and Vice's options: the option kept once let go
// (her volume heard then); while they move, in memory only, every island
// laid out again with `redraw` (Vice's neon, her size and room).
struct PrefSlider {
    int slider;
    IslandPref pref;
    bool redraw;
};
constexpr PrefSlider kPrefSliders[] = {
    {kSliderPetSoundVolume, IslandPref::PetSoundVolume, false},
    {kSliderViceSpeed, IslandPref::ViceSpeed, true},
    {kSliderViceStrength, IslandPref::ViceStrength, true},
    {kSliderPetSize, IslandPref::PetSize, true},
    {kSliderPetRoom, IslandPref::PetRoom, true},
    {kSliderPetLineShift, IslandPref::PetLineShift, true},
    {kSliderPetBusy, IslandPref::PetBusyLimit, false},
    {kSliderToothlessPetSoundVolume, IslandPref::ToothlessPetSoundVolume, false},
    {kSliderToothlessPetSize, IslandPref::ToothlessPetSize, true},
    {kSliderToothlessPetRoom, IslandPref::ToothlessPetRoom, true},
    {kSliderToothlessPetLineShift, IslandPref::ToothlessPetLineShift, true},
    {kSliderToothlessPetBusy, IslandPref::ToothlessPetBusyLimit, false},
};

// The island's own options: its style, its colors, and what it shows.
// A slider moved: its value set (kept when `keep`).
void SetIslandSlider(int slider, int value, bool keep) {
    for (const PrefSlider& option : kPrefSliders) {
        if (option.slider != slider) {
            continue;
        }
        if (keep) {
            SetIslandPref(option.pref, value);
            if (slider == kSliderPetSoundVolume) {
                PetPreviewSound(kPetFaisca, PetSound::Notify);
            }
            if (slider == kSliderToothlessPetSoundVolume) {
                PetPreviewSound(kPetToothless, PetSound::Notify);
            }
        } else {
            PutPrefField(option.pref, value);
            if (option.redraw) {
                ShowPrefsChanged();
            }
        }
        return;
    }
    if (slider == 2) {
        AnimationChoice choice = g_animationChoice;
        choice.speed = value;
        SetAnimationChoice(choice, keep);
        StartIslandAnimation();
    } else {
        SetLookNumber(slider, value, keep);
    }
}

float PillHeightScale() {
    return g_settings.islandPillHeight / 100.0f;
}

float EdgeAmount() {
    return g_settings.islandEdge / 100.0f;
}

int IslandSliderValue(int slider) {
    for (const PrefSlider& option : kPrefSliders) {
        if (option.slider == slider) {
            return GetIslandPref(option.pref);
        }
    }
    for (const LookNumber& look : kLookNumbers) {
        if (look.slider == slider) {
            return *look.value;
        }
    }
    return slider == 2 ? g_animationChoice.speed : g_settings.islandSize;
}

