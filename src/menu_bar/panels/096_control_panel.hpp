#pragma once
// Editing a profile: its name typed in the box (`fresh`: a new one, whose
// name starts selected, so typing replaces it).
void ControlPanel::StartProfileEdit(int id, bool fresh) {
    for (const auto& profile : g_profiles) {
        if (profile.id == id) {
            m_profileEdit = id;
            m_profileName = profile.name;
            m_profileNameEdit.Reset();
            m_profileNameEdit.caret = m_profileName.size();
            if (fresh) {
                m_profileNameEdit.anchor = 0;
            }
            m_profileTyping = true;
            m_profileDeleteArmed = false;
            Layout();
            StartIslandAnimation();
            return;
        }
    }
}

// Done editing: the name typed kept (`keep`, if there's one), or not.
void ControlPanel::EndProfileEdit(bool keep) {
    if (m_profileEdit < 0) {
        return;
    }
    if (keep) {
        RenameProfile(m_profileEdit, m_profileName);
    }
    m_profileEdit = -1;
    m_profileTyping = false;
    m_profileDeleteArmed = false;
    Layout();
    StartIslandAnimation();
}

// Faísca's name typed in its box (see SettingKind::PetName): the one
// chosen, selected, so typing replaces it.
void ControlPanel::StartPetNameEdit(bool toothless) {
    if (m_petNameTyping) {
        return;
    }
    m_profileTyping = false;
    m_petNameTyping = true;
    m_petNameToothless = toothless;
    m_petNameText = toothless ? g_settings.islandToothlessPetName
                              : g_settings.islandPetName;
    m_petNameEdit.Reset();
    m_petNameEdit.caret = m_petNameText.size();
    m_petNameEdit.anchor = 0;
    g_lastTyped = NowSeconds();
    Layout();
    StartIslandAnimation();
}

// Done typing it: kept (`keep`) in the profile, or left as it was.
void ControlPanel::EndPetNameEdit(bool keep) {
    if (!m_petNameTyping) {
        return;
    }
    m_petNameTyping = false;
    if (keep) {
        if (m_petNameToothless) {
            SetToothlessPetName(m_petNameText);
        } else {
            SetPetName(m_petNameText);
        }
    }
    Layout();
    StartIslandAnimation();
}

// The profiles: a chip each (the one applied last lit, a pencil to edit it;
// a new one comes from the "+" beside the title), the one being edited (its
// name, "save the current settings in it", "delete", "done"), and how it
// works.
void ControlPanel::DrawProfiles(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush,
                                const D2D1_RECT_F& row) {
    const float s = m_scale;
    const D2D1_COLOR_F accent = Accent(1);
    // Another island than the main one: its monitor's profile is chosen
    // here.
    const bool monitor = g_island && !g_island->HasMainSettings();
    const int chosen = ChosenProfile();
    for (size_t i = 0; i < m_profileChips.size(); i++) {
        const D2D1_RECT_F& chip = m_profileChips[i];
        const float radius = (chip.bottom - chip.top) / 2;
        const bool hover = (m_hover.part == Part::ProfileChip ||
                            m_hover.part == Part::ProfileEditButton) &&
                           m_hover.index == (int)i;
        const float lit = Hover(HoverKey(4100, (int)i), hover);
        if (i >= g_profiles.size()) {
            const bool main = monitor && chosen < 0;
            brush->SetColor(main ? D2D1::ColorF(accent.r, accent.g, accent.b,
                                                0.85f + 0.15f * lit)
                                 : Fg(0.05f + 0.06f * lit));
            GlassFill(target, {chip, radius, radius}, brush);
            brush->SetColor(main ? AccentInk(1) : Fg(0.7f));
            DrawMarquee(target, brush,
                        Tr(L"Same as the main one", L"Igual à principal"),
                        m_smallFormat.get(), chip, true);
            continue;
        }
        const IslandProfile& profile = g_profiles[i];
        const bool active = profile.id == chosen;
        const bool editing = profile.id == m_profileEdit;
        if (active) {
            brush->SetColor(D2D1::ColorF(accent.r, accent.g, accent.b,
                                         0.85f + 0.15f * lit));
        } else {
            brush->SetColor(Fg(0.08f + 0.07f * lit + (editing ? 0.06f : 0)));
        }
        GlassFill(target, {chip, radius, radius}, brush);
        const D2D1_RECT_F& pencil = m_profilePencils[i];
        brush->SetColor(active ? AccentInk(1) : Fg(0.92f));
        DrawMarquee(target, brush,
                    editing && !m_profileName.empty() ? m_profileName
                                                      : profile.name,
                    m_smallFormat.get(),
                    {chip.left + std::round(10 * s), chip.top,
                     pencil.left + std::round(2 * s), chip.bottom});
        // The pencil, clearer under the mouse.
        const bool pencilHover = m_hover.part == Part::ProfileEditButton &&
                                 m_hover.index == (int)i;
        const float pencilLit =
            Hover(HoverKey(4101, (int)i), pencilHover || editing);
        const WCHAR glyph = 0xE70F;
        brush->SetColor(active ? AccentInk(0.55f + 0.45f * pencilLit)
                               : Fg(0.35f + 0.6f * pencilLit));
        DrawGlyph(target, &glyph, 1, m_smallIconFormat.get(), pencil, brush);
    }
    float hintTop = m_profileChips.empty() ? row.top
                                           : m_profileChips.back().bottom +
                                                 std::round(6 * s);
    if (m_profileEdit >= 0) {
        // The name, typed in its box.
        const D2D1_RECT_F& field = m_profileNameField;
        const float fieldRadius = std::round(8 * s);
        brush->SetColor(Fg(0.07f));
        GlassFill(target, {field, fieldRadius, fieldRadius}, brush);
        if (m_profileTyping) {
            brush->SetColor(accent);
            DrawInsetEdge(target, field, fieldRadius, brush,
                          std::max(1.0f, std::round(1.5f * s)));
        }
        const D2D1_RECT_F text{field.left + std::round(10 * s), field.top,
                               field.right - std::round(10 * s), field.bottom};
        const float caret =
            DrawLineEdit(target, brush, m_dwrite, m_smallFormat.get(),
                         text, m_profileName, m_profileNameEdit, Fg(0.95f));
        if (m_profileTyping) {
            brush->SetColor(CaretColor());
            target->FillRectangle(
                {caret + 1, field.top + std::round(9 * s),
                 caret + 1 + std::max(1.0f, std::round(1.5f * s)),
                 field.bottom - std::round(9 * s)},
                brush);
        }
        // Its buttons.
        auto button = [&](const D2D1_RECT_F& rect, Part part, PCWSTR label,
                          bool danger) {
            const float buttonRadius = (rect.bottom - rect.top) / 2;
            const float lit =
                Hover(HoverKey(4102, (int)part), m_hover.part == part);
            if (danger) {
                brush->SetColor(
                    D2D1::ColorF(0.86f, 0.2f, 0.18f, 0.85f + 0.15f * lit));
            } else {
                brush->SetColor(Fg(0.09f + 0.07f * lit));
            }
            GlassFill(target, {rect, buttonRadius, buttonRadius}, brush);
            brush->SetColor(danger ? D2D1::ColorF(1, 1, 1, 1) : Fg(0.9f));
            DrawMarquee(target, brush, label, m_smallFormat.get(), rect, true);
        };
        button(m_profileUpdate, Part::ProfileUpdate,
               Tr(L"Save current here", L"Salvar o atual nele"), false);
        button(m_profileDelete, Part::ProfileDelete,
               m_profileDeleteArmed ? Tr(L"Delete it?", L"Excluir mesmo?")
                                    : Tr(L"Delete", L"Excluir"),
               m_profileDeleteArmed);
        button(m_profileDone, Part::ProfileDone, Tr(L"Done", L"Pronto"),
               false);
        hintTop = m_profileDone.bottom + std::round(6 * s);
        // What turns it on by itself: lit when it does.
        auto choice = [&](const D2D1_RECT_F& rect, int key, bool hover,
                          const std::wstring& label, bool on) {
            const float chipRadius = (rect.bottom - rect.top) / 2;
            const float lit = Hover(HoverKey(4103, key), hover);
            brush->SetColor(on ? D2D1::ColorF(accent.r, accent.g, accent.b,
                                              0.85f + 0.15f * lit)
                               : Fg(0.07f + 0.07f * lit));
            target->FillRoundedRectangle({rect, chipRadius, chipRadius},
                                         brush);
            brush->SetColor(on ? AccentInk(1) : Fg(0.85f));
            DrawMarquee(target, brush, label, m_smallFormat.get(),
                        {rect.left + std::round(8 * s), rect.top,
                         rect.right - std::round(8 * s), rect.bottom},
                        true);
            hintTop = std::max(hintTop, rect.bottom + std::round(6 * s));
        };
        for (size_t i = 0; i < m_profileStyleChips.size(); i++) {
            choice(m_profileStyleChips[i], (int)i,
                   m_hover.part == Part::ProfileStyleChip &&
                       m_hover.index == (int)i,
                   i == 0   ? Tr(L"With the Island style",
                                 L"Com o estilo Ilha")
                   : i == 1 ? Tr(L"With the Fixed style", L"Com o estilo Fixa")
                            : Tr(L"With the Bar style", L"Com o estilo Barra"),
                   AutoProfileHas(m_profileEdit, L's',
                                  std::to_wstring(StyleSegmentStyle((int)i))));
        }
        for (size_t i = 0; i < m_profileAppChips.size(); i++) {
            choice(m_profileAppChips[i], 10 + (int)i,
                   m_hover.part == Part::ProfileAppChip &&
                       m_hover.index == (int)i,
                   AppDisplayName(m_profileApps[i]) + L"  \u00D7", true);
        }
        if (!m_profileAddApp.empty()) {
            choice(m_profileAppAdd, 9, m_hover.part == Part::ProfileAppAdd,
                   L"+ " + AppDisplayName(m_profileAddApp), false);
        }
        if (m_profileKeep[0].right > m_profileKeep[0].left) {
            const bool stays = AutoProfileHas(m_profileEdit, L'k', L"1");
            choice(m_profileKeep[0], 7,
                   m_hover.part == Part::ProfileKeepChip &&
                       m_hover.index == 0,
                   Tr(L"After its app: the one before",
                      L"Depois do app: o de antes"),
                   !stays);
            choice(m_profileKeep[1], 8,
                   m_hover.part == Part::ProfileKeepChip &&
                       m_hover.index == 1,
                   Tr(L"After its app: stays", L"Depois do app: fica"), stays);
        }
    }
    const int hint = monitor              ? (g_island->HasOwnLook() ? 0 : 1)
                     : g_profiles.empty() ? 2
                     : NowSeconds() - m_profileSavedAt < 1.5 ? 3
                     : g_activeProfile < 0                   ? 4
                                                             : 5;
    brush->SetColor(Fg(0.45f));
    DrawWrapped(target, brush, ProfilesHint(hint), m_smallFormat.get(),
                {row.left + std::round(4 * s), hintTop, row.right,
                 std::max(hintTop + std::round(18 * s), row.bottom)});
}

// Where the island appears (three big buttons, each saying what it does),
// the screens as a map (big numbers, the islands marked), and with an
// island on each monitor, a card for each: its notifications, its profile.
void ControlPanel::LayoutMonitors(const D2D1_RECT_F& row) {
    const float s = m_scale;
    m_monitorParts.clear();
    m_monitorLabels.clear();
    m_monitorCards.clear();
    m_monitorTitles.clear();
    const auto monitors = ListMonitors();
    bool notches = false;
    {
        IslandScope scope(MainIsland());
        notches = NotchCountWanted() > 0;
    }
    const bool all = g_settings.islandAllMonitors;
    const bool follow = g_settings.islandFollowMouse && !all && !notches;
    const int mode = all ? 1 : follow ? 2 : 0;
    const float left = row.left + std::round(4 * s);
    const float right = row.right - std::round(4 * s);
    const float gap = std::round(8 * s);
    float top = row.top + std::round(4 * s);
    m_monitorTitles.push_back(
        {{left, top, right, top + 24 * s},
         Tr(L"Where the island appears", L"Onde a ilha aparece")});
    top += 28 * s;
    // (Its name, then a line saying what it does.)
    const float third = (right - left - gap * 2) / 3;
    for (int i = 0; i < 3; i++) {
        m_monitorParts.push_back(
            {{left + (third + gap) * i, top, left + (third + gap) * i + third,
              top + 58 * s},
             Part::MonitorMode,
             i,
             {},
             i == 0 ? std::wstring(Tr(L"On one monitor", L"Num monitor")) +
                          L"\n" +
                          Tr(L"The one chosen on the map",
                             L"A tela escolhida no mapa")
             : i == 1
                 ? std::wstring(Tr(L"On every monitor", L"Em todos os monitores")) +
                       L"\n" +
                       Tr(L"Each screen has its own island",
                          L"Cada tela tem a sua ilha")
                 : std::wstring(Tr(L"Follows the mouse", L"Segue o mouse")) +
                       L"\n" +
                       Tr(L"It goes to the screen with the mouse",
                          L"Vai para a tela onde está o mouse"),
             mode == i,
             i == 2 && notches});
    }
    top += 68 * s;
    m_monitorTitles.push_back(
        {{left, top, right, top + 24 * s}, Tr(L"Screens", L"Telas")});
    top += 26 * s;
    RECT bounds{};
    if (!monitors.empty()) {
        bounds = monitors.front().rect;
        for (const auto& monitor : monitors) {
            bounds.left = std::min(bounds.left, monitor.rect.left);
            bounds.top = std::min(bounds.top, monitor.rect.top);
            bounds.right = std::max(bounds.right, monitor.rect.right);
            bounds.bottom = std::max(bounds.bottom, monitor.rect.bottom);
        }
    }
    const float mapWidth = right - left;
    const float mapHeight = 180 * s;
    const float scale =
        std::min(mapWidth / std::max(1L, bounds.right - bounds.left),
                 mapHeight / std::max(1L, bounds.bottom - bounds.top));
    const float mapLeft =
        left + (mapWidth - (bounds.right - bounds.left) * scale) / 2;
    const float mapTop =
        top + (mapHeight - (bounds.bottom - bounds.top) * scale) / 2;
    const int chosen = ChosenMonitorIndex();
    for (size_t i = 0; i < monitors.size(); i++) {
        const auto& monitor = monitors[i];
        const D2D1_RECT_F screen{
            mapLeft + (monitor.rect.left - bounds.left) * scale + 3 * s,
            mapTop + (monitor.rect.top - bounds.top) * scale + 3 * s,
            mapLeft + (monitor.rect.right - bounds.left) * scale - 3 * s,
            mapTop + (monitor.rect.bottom - bounds.top) * scale - 3 * s};
        m_monitorParts.push_back({screen, Part::MonitorMap, (int)i,
                                  monitor.device,
                                  MonitorNumber(monitor.device),
                                  all || (int)i == chosen, follow});
        // (The main island's: the monitor chosen, not Windows' primary.)
        if ((int)i == chosen || all) {
            m_monitorParts.back().label =
                (int)i == chosen ? Tr(L"Main island", L"Ilha principal")
                                 : Tr(L"Island", L"Ilha");
        }
    }
    top += mapHeight + 8 * s;
    PCWSTR hint =
        all ? Tr(L"Click a screen to place the main island there (alerts and "
                 L"tray).",
                 L"Clique numa tela para pôr a ilha principal nela (avisos e "
                 L"bandeja).")
        : follow ? Tr(L"The island follows the mouse between screens.",
                      L"A ilha segue o mouse entre as telas.")
                 : Tr(L"Click a screen to choose where the island appears.",
                      L"Clique numa tela para escolher onde a ilha aparece.");
    m_monitorLabels.push_back({{left, top, right, top + 20 * s}, hint});
    top += 22 * s;
    if (notches) {
        m_monitorLabels.push_back({{left, top, right, top + 20 * s},
                                   Tr(L"Following the mouse is unavailable "
                                      L"with notches on the main island.",
                                      L"Segue o mouse fica indisponível com "
                                      L"entalhes na ilha principal.")});
    }
    top = row.top + kMonitorsTop * s;
    if (!all) {
        return;
    }
    // A card for the main island: whether it shows the notifications (it
    // does by default).
    const float pad = 12 * s;
    m_monitorCards.push_back({left, top, right, top + (kMonitorsMainCard - 10) * s});
    m_monitorTitles.push_back(
        {{left + pad, top + pad, right - pad, top + pad + 22 * s},
         std::wstring(Tr(L"Monitor ", L"Monitor ")) +
             (chosen >= 0 && chosen < (int)monitors.size()
                  ? MonitorNumber(monitors[chosen].device)
                  : L"") +
             Tr(L" · main island", L" · ilha principal")});
    m_monitorParts.push_back(
        {{left + pad, top + pad + 28 * s, right - pad, top + pad + 60 * s},
         Part::MonitorNotify,
         0,
         {},
         Tr(L"Shows the notifications", L"Mostra as notificações"),
         g_notifyMain,
         false});
    top += kMonitorsMainCard * s;
    // A card for each other island: its notifications, then its profile.
    const float chipThird = (right - left - pad * 2 - gap * 2) / 3;
    for (Island* other : OtherIslands()) {
        const std::wstring& device = other->OwnDevice();
        const float rows = (float)((g_profiles.size() + 3) / 3);
        const float bottom = top + (kMonitorsCardBase + rows * 38 - 10) * s;
        m_monitorCards.push_back({left, top, right, bottom});
        // (The island these settings belong to, marked.)
        const bool own = other == Owner();
        m_monitorTitles.push_back(
            {{left + pad, top + pad, right - pad, top + pad + 22 * s},
             std::wstring(Tr(L"Monitor ", L"Monitor ")) +
                 MonitorNumber(device) +
                 (own ? Tr(L" · this island", L" · esta ilha") : L"")});
        float y = top + pad + 28 * s;
        m_monitorParts.push_back(
            {{left + pad, y, right - pad, y + 32 * s},
             Part::MonitorNotify,
             0,
             device,
             Tr(L"Shows the notifications", L"Mostra as notificações"),
             other->ShowsNotifications(),
             false});
        y += 40 * s;
        m_monitorLabels.push_back(
            {{left + pad, y, right - pad, y + 20 * s},
             Tr(L"Its look (profile):", L"A aparência dela (perfil):")});
        y += 24 * s;
        for (size_t i = 0; i <= g_profiles.size(); i++) {
            const int id = i == 0 ? -1 : g_profiles[i - 1].id;
            const float x = left + pad + (chipThird + gap) * (float)(i % 3);
            const float chipY = y + 38 * s * (float)(i / 3);
            m_monitorParts.push_back(
                {{x, chipY, x + chipThird, chipY + 32 * s},
                 Part::MonitorProfile,
                 id,
                 device,
                 i == 0 ? std::wstring(
                              Tr(L"Same as the main one", L"Igual à principal"))
                        : g_profiles[i - 1].name,
                 other->MonitorProfile() == id,
                 false});
        }
        top = bottom + 10 * s;
    }
}

void ControlPanel::DrawMonitors(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    for (const auto& card : m_monitorCards) {
        const float radius = std::round(10 * s);
        brush->SetColor(Fg(0.045f));
        GlassFill(target, {card, radius, radius}, brush);
    }
    for (const auto& [rect, text] : m_monitorTitles) {
        brush->SetColor(Fg(0.95f));
        DrawMarquee(target, brush, text, m_titleFormat.get(), rect);
    }
    for (size_t i = 0; i < m_monitorParts.size(); i++) {
        const auto& part = m_monitorParts[i];
        const float opacity = part.disabled ? 0.4f : 1.0f;
        const float lit = Hover(HoverKey(4120, (int)i),
                                !part.disabled && m_hover.part == part.part &&
                                    m_hover.index == (int)i);
        const bool screen = part.part == Part::MonitorMap;
        const float radius = std::round((screen ? 8 : 10) * s);
        const float chosen =
            Hover(HoverKey(4121, (int)i), part.chosen, part.chosen ? 1 : 0);
        // A screen: dark like a monitor, the chosen ones tinted and ringed;
        // a button: lit in the accent color's tint when chosen, ringed; an
        // on/off: its name and a switch, like the settings' rows.
        brush->SetColor(screen ? Fg((0.12f + 0.06f * lit) * opacity)
                               : Fg((0.07f + 0.06f * lit) * opacity));
        GlassFill(target, {part.rect, radius, radius}, brush);
        if (part.part == Part::MonitorNotify) {
            const float inset = 12 * s;
            const float middle = (part.rect.top + part.rect.bottom) / 2;
            const float switchWidth = std::round(36 * s);
            const float switchHeight = std::round(20 * s);
            const D2D1_RECT_F toggle{
                part.rect.right - inset - switchWidth,
                std::round(middle - switchHeight / 2),
                part.rect.right - inset,
                std::round(middle - switchHeight / 2) + switchHeight};
            brush->SetColor(Fg(0.9f * opacity));
            DrawMarquee(target, brush, part.text, m_smallFormat.get(),
                        {part.rect.left + inset, part.rect.top,
                         toggle.left - inset, part.rect.bottom});
            DrawToggle(target, brush, toggle,
                       KnobFor(9000 + (int)i, part.chosen));
            continue;
        }
        if (chosen > 0.01f) {
            brush->SetColor(Accent(0.18f * chosen * opacity));
            target->FillRoundedRectangle({part.rect, radius, radius}, brush);
            DrawChosenRing(target, brush, part.rect, radius, chosen * opacity);
        } else if (screen) {
            brush->SetColor(Fg(0.25f * opacity));
            target->DrawRoundedRectangle({part.rect, radius, radius}, brush, 1);
        }
        if (screen) {
            // Its number, big, a little over its middle; its island under
            // it, centered.
            const float middle = (part.rect.top + part.rect.bottom) / 2;
            brush->SetColor(Fg(0.7f * opacity));
            DrawMarquee(target, brush, part.label, m_smallFormat.get(),
                        {part.rect.left + 6 * s, middle + 12 * s,
                         part.rect.right - 6 * s, middle + 30 * s},
                        true);
            brush->SetColor(Fg(0.95f * opacity));
            DrawWrapped(target, brush, part.text, m_pageTitleFormat.get(),
                        {part.rect.left, middle - 20 * s, part.rect.right,
                         middle - 20 * s + 30 * s},
                        true);
            continue;
        }
        // Its name; a mode's line about it under the name.
        const size_t split = part.text.find(L'\n');
        if (split == std::wstring::npos) {
            brush->SetColor(Fg(0.9f * opacity));
            DrawMarquee(target, brush, part.text, m_smallFormat.get(),
                        {part.rect.left + 6 * s, part.rect.top,
                         part.rect.right - 6 * s, part.rect.bottom},
                        true);
            continue;
        }
        const float inset = 12 * s;
        brush->SetColor(Fg(0.95f * opacity));
        DrawMarquee(target, brush, part.text.substr(0, split),
                    m_titleFormat.get(),
                    {part.rect.left + inset, part.rect.top + 8 * s,
                     part.rect.right - inset, part.rect.top + 28 * s});
        brush->SetColor(Fg(0.6f * opacity));
        DrawMarquee(target, brush, part.text.substr(split + 1),
                    m_subtitleFormat.get(),
                    {part.rect.left + inset, part.rect.top + 30 * s,
                     part.rect.right - inset, part.rect.bottom - 6 * s});
    }
    for (const auto& [rect, text] : m_monitorLabels) {
        brush->SetColor(Fg(0.6f));
        DrawMarquee(target, brush, text, m_smallFormat.get(), rect);
    }
}

// A slider: its track, filled up to the knob, the usual value marked on it,
// and the knob (bigger while dragged or under the mouse).
void ControlPanel::DrawSliderTrack(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   const D2D1_RECT_F& slider,
                                   int min,
                                   int max,
                                   int usual,
                                   int value,
                                   bool active) {
    const float s = m_scale;
    const float inset = std::round(10 * s);
    const float middle = (slider.top + slider.bottom) / 2;
    const float thickness = std::round(4 * s);
    const D2D1_RECT_F track{slider.left + inset, middle - thickness / 2,
                            slider.right - inset, middle + thickness / 2};
    const float fraction =
        std::clamp((float)(value - min) / (max - min), 0.0f, 1.0f);
    const float knobX = track.left + (track.right - track.left) * fraction;
    brush->SetColor(Fg(0.15f));
    target->FillRoundedRectangle({track, thickness / 2, thickness / 2}, brush);
    brush->SetColor(Accent(1));
    target->FillRoundedRectangle(
        {{track.left, track.top, knobX, track.bottom},
         thickness / 2,
         thickness / 2},
        brush);
    // The usual value, marked on the track.
    const float usualX = track.left + (track.right - track.left) *
                                          (float)(usual - min) / (max - min);
    brush->SetColor(Fg(0.35f));
    target->FillRectangle(
        {usualX - std::round(1 * s), middle - std::round(6 * s),
         usualX + std::round(1 * s), middle + std::round(6 * s)},
        brush);
    const float knob = std::round((active ? 9 : 8) * s);
    brush->SetColor(AccentInk(1));
    target->FillEllipse({{knobX, middle}, knob, knob}, brush);
    brush->SetColor(D2D1::ColorF(0, 0, 0, 0.25f));
    target->DrawEllipse({{knobX, middle}, knob, knob}, brush, 1);
}

bool ControlPanel::SliderValueAt(const D2D1_RECT_F& track, int slider, LONG x,
                                 int* value) const {
    const IslandSlider& info = kIslandSliders[slider];
    const float inset = std::round(10 * m_scale);
    const float left = track.left + inset;
    const float right = track.right - inset;
    if (right <= left) {
        return false;
    }
    const float fraction =
        std::clamp((x - left) / (right - left), 0.0f, 1.0f);
    const int steps = (info.max - info.min) / info.step;
    *value = info.min + (int)std::lround(fraction * steps) * info.step;
    return true;
}

void ControlPanel::SetAppSliderAt(int entry, int which, POINT pt, bool keep) {
    if (entry < 0 || entry >= (int)AppPlaces().size()) {
        return;
    }
    const int index = entry * kAppChipStride + kStepChipFirst + which * 3 + 1;
    for (const auto& [chipIndex, slider] : m_appItemChips) {
        if (chipIndex != index) {
            continue;
        }
        int value = 0;
        if (!SliderValueAt(slider, which ? 0 : 1, pt.x, &value)) {
            return;
        }
        IslandPlace& place = AppPlaces()[entry];
        (which ? place.size : place.gap) = value;
        if (keep) {
            SavePlaces();
        }
        ShowPlacesChanged(true);
        StartIslandAnimation();
        return;
    }
}

void ControlPanel::SetIslandSizeAt(int slider, POINT pt, bool keep) {
    pt = ToSettingsList(pt);
    int value = 0;
    if (SliderValueAt(m_sizeSlider[slider], slider, pt.x, &value)) {
        SetIslandSlider(slider, value, keep);
    }
}

void ControlPanel::DrawSettings(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawSettingsNav(target, brush);
    m_reasonLinks.clear();
    m_restoreLink = {};
    m_noteLinks.clear();
    m_infoTexts.clear();

    const D2D1_RECT_F& viewport = m_settingsViewport;
    BeginScrollArea(target, viewport, m_settingsScroll,
                    (float)std::clamp(m_tabFade, 0.0, 1.0));
    const float offset = m_settingsScroll.Offset();
    const float height = viewport.bottom - viewport.top;
    D2D1_MATRIX_3X2_F list;
    target->GetTransform(&list);
    for (const auto& entry : m_settings) {
        const float alpha = (float)std::clamp(entry.alpha, 0.0, 1.0);
        const float entryHeight = entry.rect.bottom - entry.rect.top;
        if (alpha < 0.01f ||
            entry.y + entryHeight < offset - 2 - m_cardPad ||
            entry.y > offset + height + 2 + m_cardPad) {
            continue;
        }
        // Where it's drawn now, fading in or out.
        target->SetTransform(
            D2D1::Matrix3x2F::Translation((float)entry.x - entry.rect.left,
                                          (float)entry.y - entry.rect.top) *
            *D2D1::Matrix3x2F::ReinterpretBaseType(&list));
        // (Its layer only as big as it: one as big as the target for each
        // entry made fading ones slow.)
        winrt::com_ptr<ID2D1Layer> layer;
        if (alpha < 0.999f) {
            const float margin = std::round(4 * s) + m_cardPad;
            layer = LayerFor(target, kLayerEntry);
            target->PushLayer(
                D2D1::LayerParameters(
                    {entry.rect.left - margin, entry.rect.top - margin,
                     entry.rect.right + margin, entry.rect.bottom + margin},
                    nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                    D2D1::IdentityMatrix(), alpha),
                layer.get());
        }
        DrawSettingEntry(target, brush, entry);
        if (layer) {
            target->PopLayer();
        }
    }
    target->SetTransform(list);
    DrawNeeds(target, brush);
    DrawReasonTip(target, brush);
    DrawRestoreTip(target, brush);
    DrawInfoTip(target, brush);
    DrawDrop(target, brush);
    if (m_nothingAlpha > 0.01) {
        PCWSTR nothing = Tr(L"No settings match the search",
                            L"Nenhuma configuração encontrada");
        brush->SetColor(Fg(0.5f * (float)std::clamp(m_nothingAlpha, 0.0, 1.0)));
        target->DrawText(nothing, (UINT32)wcslen(nothing), m_linkFormat.get(),
                         {0, 0, (float)m_size.cx, std::round(64 * s)}, brush);
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, viewport, m_settingsScroll, 0.6f,
                  Hover(ScrollBarStrip(viewport),
                        m_barHover == 1 || m_barDrag == 1));
    // The setup assistant's buttons under a thin line, and its step between
    // them ("2 of 6").
    const D2D1_RECT_F& cancel = m_setupButtons[kSetupCancel];
    const D2D1_RECT_F& next = m_setupButtons[kSetupNext];
    if (next.right > next.left) {
        brush->SetColor(Fg(0.07f));
        target->FillRectangle(
            {cancel.left, viewport.bottom, next.right, viewport.bottom + 1},
            brush);
        const int step = m_setup.step;
        const PCWSTR names[kSetupButtons] = {
            step == kSetupWelcome ? Tr(L"Skip", L"Pular")
                                  : Tr(L"Cancel", L"Cancelar"),
            Tr(L"Back", L"Voltar"),
            step == kSetupWelcome ? Tr(L"Start", L"Iniciar")
            : step == kSetupDone  ? Tr(L"Finish", L"Concluir")
                                  : Tr(L"Next", L"Avançar")};
        for (int i = 0; i < kSetupButtons; i++) {
            if (m_setupButtons[i].right > m_setupButtons[i].left) {
                DrawButton(target, brush, m_setupButtons[i], names[i],
                           i == kSetupNext,
                           m_hover.part == Part::SetupButton &&
                               m_hover.index == i);
            }
        }
        WCHAR where[32];
        swprintf_s(where, Tr(L"%d of %d", L"%d de %d"), step + 1, kSetupSteps);
        const D2D1_RECT_F& back = m_setupButtons[kSetupBack];
        brush->SetColor(Fg(0.55f));
        target->DrawText(where, (UINT32)wcslen(where), m_smallFormat.get(),
                         {cancel.right + std::round(8 * s), cancel.top,
                          (back.right > back.left ? back.left : next.left) -
                              std::round(8 * s),
                          cancel.bottom},
                         brush);
    }
}

// The frosted glass dimmed only for Windows' transparency effects being off
// (everything else it needs is there): its reason says where to turn them
// on, and a click opens that page.
bool FrostedNeedsOnlyTransparency() {
    return !g_transparencyEffects && !g_settings.islandLiquidGlass &&
           GetIslandPref(IslandPref::Bar) && NotchCountWanted() == 0 &&
           !(GetIslandPref(IslandPref::Bar) == 2 &&
             GetIslandPref(IslandPref::AutoHide));
}

std::wstring ControlPanel::DisabledReason(int index) {
    // "Needs <the option> on", "Off while <the option> is on", with the
    // option's own name.
    // (Each "%s" in turn: `first`, then `second` when there's one.)
    auto with = [](PCWSTR english, PCWSTR portuguese, IslandPref first,
                   int second = -1) {
        std::wstring text = Tr(english, portuguese);
        const int prefs[] = {(int)first, second};
        for (const int pref : prefs) {
            const size_t at = text.find(L"%s");
            if (pref < 0 || at == std::wstring::npos) {
                break;
            }
            const IslandPrefInfo& info = kIslandPrefs[pref];
            text.replace(at, 2, Tr(info.english, info.portuguese));
        }
        return text;
    };
    auto needs = [&](IslandPref pref) {
        return with(L"Needs “%s” on",
                    L"Precisa de “%s” ligado", pref);
    };
    // (Either one turns it on: the media panel opens from both.)
    auto needsEither = [&](IslandPref first, IslandPref second) {
        return with(L"Needs “%s” or “%s” on",
                    L"Precisa de “%s” ou “%s” ligado", first, (int)second);
    };
    auto offWhile = [&](IslandPref pref) {
        return with(L"Off while “%s” is on",
                    L"Desligado enquanto “%s” está ligado", pref);
    };
    if (index >= kDisabledShortcut &&
        index < kDisabledShortcut + kShortcutSlots) {
        const IslandPref key = ShortcutPref(index - kDisabledShortcut);
        return OtherIslandShown() ? DisabledReason((int)key) : needs(key);
    }
    // (An option that only needs another one on; an IslandPref's after the
    // main island's own, below.)
    if (index >= kDisabledChoice) {
        if (const int need = NeededOption(index); need >= 0) {
            return needs((IslandPref)need);
        }
    }
    if (index >= kDisabledChoice && index < kDisabledAppPlaces) {
        switch (index - kDisabledChoice) {
            case kChoiceToothlessEyeTheme:
            case kChoiceToothlessBody:
                return Tr(L"Needs a Toothless head on the pill",
                          L"Precisa de uma cabeça do Banguela na pílula");
            case kChoiceDateOrder:
                return Tr(L"Needs the date or the year on the clock",
                          L"Precisa da data ou do ano no relógio");
            case kChoiceIconColors:
                return Tr(L"Only for emoji and pictures of your own",
                          L"Só para emoji e imagens suas");
            case kChoiceIconFolder:
                return Tr(L"Only with Your folder as the pack",
                          L"Só com Sua pasta como pacote");
            case kChoiceNotches:
                return Tr(L"Not for the Bar style", L"Não no estilo Barra");
            case kChoiceNotchOpen:
                return g_settings.islandBar
                           ? Tr(L"Not for the Bar style", L"Não no estilo Barra")
                           : Tr(L"Needs the notches", L"Precisa dos entalhes");
            case kChoiceLineFade:
            case kChoiceSetupHide:
                return Tr(L"The bar doesn't minimize", L"A barra não minimiza");
            case kChoiceBatteryRing:
                return g_settings.islandBar
                           ? Tr(L"Not for the Bar style",
                                L"Não no estilo Barra")
                           : Tr(L"This computer has no battery",
                                L"Este computador não tem bateria");
            case kChoiceBarAlign:
                return !g_settings.islandBar
                           ? Tr(L"Only for the Bar style",
                                L"Só no estilo Barra")
                           : Tr(L"Off with the items at the screen's "
                                L"corners",
                                L"Desligado com os itens nos cantos "
                                L"da tela");
            case kChoiceBarSide:
                return Tr(L"Only for the Bar style", L"Só no estilo Barra");
            case kChoiceBarInnerCorners:
                return !g_settings.islandBar
                           ? Tr(L"Only for the Bar style",
                                L"Só no estilo Barra")
                       : LiquidGlassOn()
                           ? Tr(L"Not with the Liquid Glass",
                                L"Não com o Liquid Glass")
                           : offWhile(IslandPref::BarClear);
            case kChoiceHideWhen:
                return !g_settings.islandAutoHide
                           ? needs(IslandPref::AutoHide)
                       : g_settings.islandBar
                           ? needs(IslandPref::BarAutoHide)
                       : g_settings.islandReserve
                           ? Tr(L"Only for the Island style",
                                L"Só no estilo Ilha")
                           : Tr(L"Not with the notches", L"Não com os entalhes");
            case kChoiceViceColors:
                return Tr(L"Only for the Neon theme", L"Só no tema Neon");
            case kChoicePetCarePace:
                return needs(g_settings.islandPet ? IslandPref::PetCare : IslandPref::Pet);
            case kChoiceMediaStyle:
                return needsEither(IslandPref::Media,
                                   IslandPref::MediaTitle);
            case kChoiceFillStyle:
                return Tr(L"Needs a fill on (downloads or charging)",
                          L"Precisa de um preenchimento ligado (downloads ou "
                          L"carga)");
            default:
                return {};
        }
    }
    // (The notches: chosen on their own row.)
    const std::wstring notches =
        Tr(L"Off with the notches (Fixed style)",
           L"Desligado com os entalhes (estilo Fixa)");
    if (index >= kDisabledSlider) {
        const int slider = index - kDisabledSlider;
        const std::wstring bar =
            Tr(L"Off with the bar style", L"Desligado no estilo barra");
        switch (slider) {
            case 1:
            case 13:
                return g_settings.islandBar ? bar : notches;
            case 2:
                return !g_animationChoice.on
                           ? needs(IslandPref::Animations)
                           : Tr(L"Off with no animations (“None”)",
                                L"Desligado sem animações (“Nenhuma”)");
            case 6:
                return Tr(L"Needs the notches (Fixed style)",
                          L"Precisa dos entalhes (estilo Fixa)");
            case 8:
            case 9:
                return needs(g_settings.islandAutoHide
                                 ? IslandPref::BarAutoHide
                                 : IslandPref::AutoHide);
            case 11:
                return g_mediaTitleInPill
                           ? Tr(L"Off with only the cover on the pill",
                                L"Desligado com só a capa na pílula")
                           : needs(IslandPref::MediaTitle);
            case 12:
                return bar;
            case 17:
                return Tr(L"Only with the Grid style",
                          L"Só com o estilo Grade");
            case 3:
                return Tr(L"Only with the icons opening in the pill",
                          L"Só com os ícones abrindo na pílula");
            case kSliderPetSoundVolume:
                return needs(g_settings.islandPet ? IslandPref::PetSounds
                                     : IslandPref::Pet);
            case kSliderPetBusy:
                return needs(g_settings.islandPet ? IslandPref::PetReacts
                                     : IslandPref::Pet);
            case kSliderPetRoom:
            case kSliderPetLineShift:
                return needs(g_settings.islandPet ? IslandPref::PetLine
                                                  : IslandPref::Pet);
            case kSliderViceSpeed:
                return ViceThemeOn() ? needs(IslandPref::ViceFlow)
                                     : Tr(L"Only for the Neon theme",
                                          L"Só no tema Neon");
            case kSliderViceStrength:
                return Tr(L"Only for the Neon theme", L"Só no tema Neon");
            case kSliderMediaPanel:
                return needsEither(IslandPref::Media,
                                   IslandPref::MediaTitle);
            default:
                return {};
        }
    }
    if (index == kDisabledAppPlaces) {
        return Tr(L"Not with the notches: each one keeps its place and "
                  L"items for every app",
                  L"Não com os entalhes: cada um fica no seu lugar, com "
                  L"os mesmos itens para todos os apps");
    }
    if (OtherIslandShown() && MainIslandOnly((IslandPref)index)) {
        return Tr(L"Only on the main island: change it in its settings",
                  L"Só na ilha principal: mude nas configurações dela");
    }
    if (const int need = NeededOption(index); need >= 0) {
        return needs((IslandPref)need);
    }
    switch ((IslandPref)index) {
        case IslandPref::UsageCpuTemp:
            return Tr(L"Windows doesn't report a temperature on this PC",
                      L"O Windows não informa a temperatura neste PC");
        case IslandPref::KomorebiLayout:
            return Tr(L"komorebi isn't installed",
                      L"O komorebi não está instalado");
        case IslandPref::FollowMouse:
            return GetIslandPref(IslandPref::AllMonitors)
                       ? offWhile(IslandPref::AllMonitors)
                       : notches;
        case IslandPref::FreeDrag:
        case IslandPref::VerticalSides:
            return notches;
        case IslandPref::NotchEach:
        case IslandPref::NotchHideEmpty:
            return Tr(L"Needs the notches (Fixed style)",
                      L"Precisa dos entalhes (estilo Fixa)");
        case IslandPref::MinimizeButton:
            return Tr(L"The bar doesn't minimize", L"A barra não minimiza");
        case IslandPref::ZoneAsPill:
            return needs(IslandPref::BarAutoHide);
        case IslandPref::BarCorners:
            return Tr(L"Only for the Bar style", L"Só no estilo Barra");
        case IslandPref::BarFixedSides:
            return Tr(L"Needs the bar style and the clock in the middle",
                      L"Precisa do estilo barra e do relógio no meio");
        case IslandPref::BarAutoHide:
            return GetIslandPref(IslandPref::Bar) != 1
                       ? Tr(L"Only for the Bar style", L"Só no estilo Barra")
                       : needs(IslandPref::AutoHide);
        case IslandPref::ArrowPins:
            if (g_settings.islandBar) {
                return Tr(L"The bar doesn't minimize", L"A barra não minimiza");
            }
            return needs(GetIslandPref(IslandPref::AutoHide)
                             ? IslandPref::MinimizeButton
                             : IslandPref::AutoHide);
        case IslandPref::MediaTimesAlways:
            return !MediaPanelCanOpen()
                       ? needsEither(IslandPref::Media, IslandPref::MediaTitle)
                       : Tr(L"Only for the Pixel style", L"Só no estilo Pixel");
        case IslandPref::MediaTotalTime:
            return needsEither(IslandPref::Media, IslandPref::MediaTitle);
        case IslandPref::ViceFlow:
        case IslandPref::ViceOwnBack:
        case IslandPref::VicePause:
            return Tr(L"Only for the Neon theme", L"Só no tema Neon");
        case IslandPref::ViceBlack:
            return !ViceThemeOn()
                       ? Tr(L"Only for the Neon theme", L"Só no tema Neon")
                       : offWhile(IslandPref::ViceOwnBack);
        case IslandPref::CountdownTimer:
        case IslandPref::CountdownPomodoro:
            return !GetIslandPref(IslandPref::Countdown)
                       ? needs(IslandPref::Countdown)
                       : offWhile(IslandPref::Timer);
        case IslandPref::TrayOpen:
            return !GetIslandPref(IslandPref::Tray)
                       ? needs(IslandPref::Tray)
                       : Tr(L"Only with the icons opening in the pill",
                            L"Só com os ícones abrindo na pílula");
        case IslandPref::Frosted:
            if (FrostedNeedsOnlyTransparency()) {
                return Tr(
                    L"Needs Windows' transparency effects: click to "
                    L"open Personalization > Colors",
                    L"Precisa dos efeitos de transparência do Windows: "
                    L"clique para abrir Personalização > Cores");
            }
            return Tr(
                L"Only with the Glass off (it blurs them already), on "
                L"the bar or on the Fixed style without notches and "
                L"not hiding as a line",
                L"Só com o Vidro desligado (ele já desfoca), na barra "
                L"ou no estilo Fixa sem entalhes e sem esconder como "
                L"linha");
        case IslandPref::BarClear:
            return GetIslandPref(IslandPref::Bar) != 1
                       ? Tr(L"Only for the Bar style", L"Só no estilo Barra")
                       : Tr(L"Not with the Liquid Glass",
                            L"Não com o Liquid Glass");
        case IslandPref::HideClock:
            return !g_settings.islandAutoHide
                       ? needs(IslandPref::AutoHide)
                       : Tr(L"Not with the notches", L"Não com os entalhes");
        case IslandPref::LyricsInTitle:
            return needs(GetIslandPref(IslandPref::Lyrics)
                             ? IslandPref::MediaTitle
                             : IslandPref::Lyrics);
        default:
            return {};
    }
}

// The window's side bar: the search box, and a row for each tab (its icon
// and name; the one shown lit, with an accent mark at its left, like
// Windows' Settings; only the icons when narrow), scrolling when the window
// is short; the page's title, and the island's preview.
void ControlPanel::DrawSettingsNav(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawSearchField(target, brush);
    BeginScrollArea(target, m_navViewport, m_navScroll);
    // (The scroll area's coordinates start at the side bar's top.)
    const float top = m_navViewport.top;
    for (size_t i = 0; i < m_tabs.size(); i++) {
        const D2D1_RECT_F tab{m_tabs[i].left, m_tabs[i].top - top,
                              m_tabs[i].right, m_tabs[i].bottom - top};
        const int id = m_tabIds[i];
        const bool chosen = m_search.empty() && id == m_settingsTab;
        const float lit = Hover(HoverKey(4110, id),
                                m_hover.part == Part::SettingsTab &&
                                    m_hover.index == id);
        const float radius = std::round(5 * s);
        if (id == kTabDock) {
            brush->SetColor(Fg(0.08f));
            target->FillRectangle(
                {tab.left + std::round(8 * s), tab.top - std::round(8 * s),
                 tab.right - std::round(8 * s), tab.top - std::round(7 * s)},
                brush);
        }
        if (chosen || lit > 0.01f) {
            brush->SetColor(Fg(chosen ? 0.08f + 0.03f * lit : 0.06f * lit));
            GlassFill(target, {tab, radius, radius}, brush);
        }
        if (chosen) {
            const float middle = (tab.top + tab.bottom) / 2;
            const float mark = std::round(1.5f * s);
            brush->SetColor(Accent(1));
            target->FillRoundedRectangle(
                {{tab.left, middle - std::round(8 * s), tab.left + mark * 2,
                  middle + std::round(8 * s)},
                 mark,
                 mark},
                brush);
        }
        const float icon = std::round(40 * s);
        const float iconLeft =
            m_navNarrow ? std::round((tab.left + tab.right - icon) / 2)
                        : tab.left + std::round(4 * s);
        const WCHAR glyph = SettingTabGlyph(id);
        brush->SetColor(Fg(chosen ? 0.95f : 0.8f));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {iconLeft, tab.top, iconLeft + icon, tab.bottom},
                  brush);
        if (!m_navNarrow) {
            DrawWrapped(target, brush, SettingTabTitle(id),
                        m_subtitleFormat.get(),
                        {iconLeft + icon, tab.top, tab.right - std::round(6 * s),
                         tab.bottom});
        }
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_navViewport, m_navScroll, 0.6f,
                  Hover(ScrollBarStrip(m_navViewport, kNavBarStrip),
                        m_barHover == 2 || m_barDrag == 2));
    const std::wstring title =
        m_search.empty() ? std::wstring(SettingTabTitle(m_settingsTab))
                         : std::wstring(Tr(L"Search results",
                                           L"Resultados da busca"));
    brush->SetColor(Fg(0.95f));
    target->DrawText(title.c_str(), (UINT32)title.size(),
                     m_pageTitleFormat.get(), m_pageTitle, brush);
    // The island's preview: its items in their order, on a card.
    if (m_previewShown) {
        DrawSettingCard(target, brush, CardOf(m_previewRow));
        DrawOrderStrip(target, brush, m_previewRow);
    }
}

// The option a dimmed one waits for (see DisabledReason), to go to it from
// its reason; Label: nothing to go to.
ControlPanel::SettingTarget ControlPanel::DisabledTarget(int index) {
    auto pref = [](IslandPref option) {
        return SettingTarget{SettingKind::Pref, (int)option};
    };
    const SettingTarget none{SettingKind::Label, -1};
    const SettingTarget style{SettingKind::Style, 0};
    const SettingTarget notches{SettingKind::Choice, kChoiceNotches};
    const SettingTarget trayStyle{SettingKind::Choice, kChoiceTrayStyle};
    if (index >= kDisabledShortcut &&
        index < kDisabledShortcut + kShortcutSlots) {
        return OtherIslandShown()
                   ? none
                   : pref(ShortcutPref(index - kDisabledShortcut));
    }
    if (index == kDisabledAppPlaces) {
        return notches;
    }
    // (An option that only needs another one on; an IslandPref's after the
    // main island's own, below.)
    if (index >= kDisabledChoice) {
        if (const int need = NeededOption(index); need >= 0) {
            return pref((IslandPref)need);
        }
    }
    if (index >= kDisabledChoice && index < kDisabledAppPlaces) {
        switch (index - kDisabledChoice) {
            case kChoiceToothlessEyeTheme:
            case kChoiceToothlessBody:
                return pref(IslandPref::ToothlessEyes);
            case kChoiceDateOrder:
                return pref(IslandPref::ClockDate);
            case kChoiceIconColors:
            case kChoiceIconFolder:
                return {SettingKind::Choice, kChoiceIconPack};
            case kChoiceNotches:
                return style;
            case kChoiceNotchOpen:
                return g_settings.islandBar ? style : notches;
            case kChoiceHideWhen:
                return !g_settings.islandAutoHide ? pref(IslandPref::AutoHide)
                       : g_settings.islandBar ? pref(IslandPref::BarAutoHide)
                       : g_settings.islandReserve ? style
                                                  : notches;
            case kChoiceBatteryRing:
                return style;
            case kChoiceBarAlign:
                return !g_settings.islandBar ? style
                       : g_settings.islandBarCorners
                           ? pref(IslandPref::BarCorners)
                           : pref(IslandPref::BarFixedSides);
            case kChoiceLineFade:
            case kChoiceBarSide:
                return style;
            case kChoiceBarInnerCorners:
                return !g_settings.islandBar ? style
                       : LiquidGlassOn()     ? pref(IslandPref::LiquidGlass)
                                             : pref(IslandPref::BarClear);
            case kChoiceViceColors:
                return {SettingKind::Theme, 0};
            case kChoicePetCarePace:
                return pref(g_settings.islandPet ? IslandPref::PetCare : IslandPref::Pet);
            case kChoiceFillStyle:
                return pref(IslandPref::DownloadFill);
            case kChoiceMediaStyle:
                return pref(IslandPref::Media);
            default:
                return none;
        }
    }
    if (index >= kDisabledSlider) {
        switch (index - kDisabledSlider) {
            case 1:
            case 13:
                return g_settings.islandBar ? style : notches;
            case 2:
                return !g_animationChoice.on
                           ? pref(IslandPref::Animations)
                           : SettingTarget{SettingKind::Choice,
                                           kChoiceAnimationLevel};
            case 6:
                return notches;
            case 8:
            case 9:
                return pref(g_settings.islandAutoHide ? IslandPref::BarAutoHide
                                                      : IslandPref::AutoHide);
            case 12:
                return style;
            case 11:
                return g_mediaTitleInPill
                           ? pref(IslandPref::MediaCoverOnly)
                           : pref(IslandPref::MediaTitle);
            case 17:
                return trayStyle;
            case 3:
                return trayStyle;
            case kSliderPetSoundVolume:
                return pref(g_settings.islandPet ? IslandPref::PetSounds
                                    : IslandPref::Pet);
            case kSliderPetBusy:
                return pref(g_settings.islandPet ? IslandPref::PetReacts
                                    : IslandPref::Pet);
            case kSliderPetRoom:
            case kSliderPetLineShift:
                return pref(g_settings.islandPet ? IslandPref::PetLine
                                                 : IslandPref::Pet);
            case kSliderViceSpeed:
                return ViceThemeOn() ? pref(IslandPref::ViceFlow)
                                     : SettingTarget{SettingKind::Theme, 0};
            case kSliderViceStrength:
                return {SettingKind::Theme, 0};
            case kSliderMediaPanel:
                return pref(IslandPref::Media);
            default:
                return none;
        }
    }
    if (OtherIslandShown() && MainIslandOnly((IslandPref)index)) {
        return none;
    }
    if (const int need = NeededOption(index); need >= 0) {
        return pref((IslandPref)need);
    }
    switch ((IslandPref)index) {
        case IslandPref::FollowMouse:
            return GetIslandPref(IslandPref::AllMonitors)
                       ? SettingTarget{SettingKind::Monitors, 0}
                       : notches;
        case IslandPref::FreeDrag:
        case IslandPref::VerticalSides:
        case IslandPref::NotchEach:
        case IslandPref::NotchHideEmpty:
            return notches;
        case IslandPref::MinimizeButton:
        case IslandPref::BarCorners:
        case IslandPref::BarFixedSides:
            return style;
        case IslandPref::ZoneAsPill:
            return pref(IslandPref::BarAutoHide);
        case IslandPref::BarAutoHide:
            return GetIslandPref(IslandPref::Bar) != 1
                       ? style
                       : pref(IslandPref::AutoHide);
        case IslandPref::ArrowPins:
            if (g_settings.islandBar) {
                return style;
            }
            return pref(GetIslandPref(IslandPref::AutoHide)
                            ? IslandPref::MinimizeButton
                            : IslandPref::AutoHide);
        case IslandPref::MediaTimesAlways:
            return !MediaPanelCanOpen()
                       ? pref(IslandPref::Media)
                       : SettingTarget{SettingKind::Choice, kChoiceMediaStyle};
        case IslandPref::MediaTotalTime:
            return pref(IslandPref::Media);
        case IslandPref::ViceFlow:
        case IslandPref::ViceOwnBack:
        case IslandPref::VicePause:
            return {SettingKind::Theme, 0};
        case IslandPref::ViceBlack:
            return !ViceThemeOn() ? SettingTarget{SettingKind::Theme, 0}
                                  : pref(IslandPref::ViceOwnBack);
        case IslandPref::CountdownTimer:
        case IslandPref::CountdownPomodoro:
            return pref(GetIslandPref(IslandPref::Countdown)
                            ? IslandPref::Timer
                            : IslandPref::Countdown);
        case IslandPref::TrayOpen:
            return !GetIslandPref(IslandPref::Tray) ? pref(IslandPref::Tray)
                                                    : trayStyle;
        case IslandPref::Frosted:
            return g_settings.islandLiquidGlass ? pref(IslandPref::LiquidGlass)
                                                : style;
        case IslandPref::BarClear:
            return GetIslandPref(IslandPref::Bar) != 1
                       ? style
                       : pref(IslandPref::LiquidGlass);
        case IslandPref::HideClock:
            return !g_settings.islandAutoHide ? pref(IslandPref::AutoHide)
                                              : notches;
        case IslandPref::LyricsInTitle:
            return pref(GetIslandPref(IslandPref::Lyrics)
                            ? IslandPref::MediaTitle
                            : IslandPref::Lyrics);
        default:
            return none;
    }
}

// An entry's index for DisabledReason while it's dimmed, or -1.
int ControlPanel::DisabledIndex(const SettingEntry& entry) {
    switch (entry.kind) {
        case SettingKind::Pref:
            return PrefDisabled((IslandPref)entry.value) ? entry.value : -1;
        case SettingKind::Choice:
            return ChoiceDisabled(entry.value) ? kDisabledChoice + entry.value
                                               : -1;
        case SettingKind::Size:
            return SliderDisabled(entry.value) ? kDisabledSlider + entry.value
                                               : -1;
        case SettingKind::AppPlaces:
            return PerAppPlacesOn() ? -1 : kDisabledAppPlaces;
        case SettingKind::LyricsApps:
            // (The pet's waits for her, as her dance does.)
            if (entry.value == kToothlessPetAppList) {
                return -1;
            }
            if (entry.value == kPetAppList) {
                return PrefDisabled(IslandPref::PetDance)
                           ? (int)IslandPref::PetDance
                           : -1;
            }
            // (The visualizer's waits for it, as its sliders do.)
            if (entry.value == 1) {
                return SliderDisabled(18) ? kDisabledSlider + 18 : -1;
            }
            // (Waits for the lyrics, as their size does.)
            return ChoiceDisabled(kChoiceLyricsSize)
                       ? kDisabledChoice + kChoiceLyricsSize
                       : -1;
        case SettingKind::PetSounds:
            // (Waits for her sounds, as their volume does.)
            return entry.value == kPetFaisca &&
                           SliderDisabled(kSliderPetSoundVolume)
                       ? kDisabledSlider + kSliderPetSoundVolume
                       : -1;
        case SettingKind::Shortcut:
            return ShortcutDisabled(entry.value)
                       ? kDisabledShortcut + entry.value
                       : -1;
        default:
            return -1;
    }
}

// The room a dimmed option's name leaves for its lock (see DrawReasonMark):
// none without a reason to show.
float ControlPanel::ReasonMarkRoom(const SettingEntry& entry) const {
    const int index = DisabledIndex(entry);
    const bool restore = m_restoreEntry == (int)(&entry - m_settings.data());
    return restore || (index >= 0 && !DisabledReason(index).empty())
               ? std::round(24 * m_scale)
               : 0;
}

bool ControlPanel::ReasonLinks(int index) {
    return DisabledTarget(index).kind != SettingKind::Label ||
           (index == (int)IslandPref::Frosted && FrostedNeedsOnlyTransparency());
}

// Which options are dimmed now (their locks' room changes their names'
// lines, see ReasonMarkRoom).
std::string ControlPanel::DisabledKey() const {
    std::string key;
    key.reserve(m_settings.size());
    for (const auto& entry : m_settings) {
        key += DisabledIndex(entry) >= 0 ? '1' : '0';
    }
    // (And the one with an undo arrow, see DrawRestoreMark.)
    key += std::to_string(m_restoreEntry);
    return key;
}

// The change that takes away one reason an entry is dimmed (its
// DisabledReason index): an option turned on or off; the style or the
// notches set to the first value that takes that reason away (tried in
// memory). False when it's something else (a choice, Windows' own setting).
bool ControlPanel::NeedOf(const SettingEntry& entry,
                          int disabled,
                          NeedChange* change) {
    const SettingTarget target = DisabledTarget(disabled);
    if (target.kind == SettingKind::Pref) {
        const auto pref = (IslandPref)target.value;
        const int from = GetIslandPref(pref);
        *change = {pref, from, from ? 0 : 1};
        return true;
    }
    IslandPref pref;
    std::vector<int> values;
    if (target.kind == SettingKind::Style) {
        // (The Island style first, then Fixed, then the bar.)
        pref = IslandPref::Bar;
        values = {0, 2, 1};
    } else if (target.kind == SettingKind::Choice &&
               target.value == kChoiceNotches) {
        pref = g_settings.islandReserve ? IslandPref::Notches
                                        : IslandPref::PillNotches;
        values = {1, 2, 3, 0};
    } else {
        return false;
    }
    const int from = GetIslandPref(pref);
    for (int value : values) {
        if (value == from) {
            continue;
        }
        SetIslandPrefValue(pref, value);
        const bool helps = DisabledIndex(entry) != disabled;
        SetIslandPrefValue(pref, from);
        if (helps) {
            *change = {pref, from, value};
            return true;
        }
    }
    return false;
}

// Everything an entry needs, found by making each change in memory (then
// putting every option back as it was): `complete` when that's all of it.
std::vector<ControlPanel::NeedChange> ControlPanel::NeedsFor(int index,
                                                             bool* complete) {
    std::vector<NeedChange> needs;
    *complete = false;
    if (index < 0 || index >= (int)m_settings.size()) {
        return needs;
    }
    const SettingEntry entry = m_settings[index];
    const auto saved = g_settings;
    for (int step = 0; step < 8; step++) {
        const int disabled = DisabledIndex(entry);
        if (disabled < 0) {
            *complete = true;
            break;
        }
        NeedChange change;
        if (!NeedOf(entry, disabled, &change) ||
            std::any_of(needs.begin(), needs.end(), [&](const NeedChange& n) {
                return n.pref == change.pref;
            })) {
            break;
        }
        SetIslandPrefValue(change.pref, change.to);
        // (One kept for all islands isn't set in memory: listed, the rest
        // found once it's made.)
        needs.push_back(change);
        if (GetIslandPref(change.pref) != change.to) {
            break;
        }
    }
    // (Each put back, the last first: some options (the banners') aren't in
    // g_settings, which is put back whole.)
    for (auto it = needs.rbegin(); it != needs.rend(); ++it) {
        SetIslandPrefValue(it->pref, it->from);
    }
    g_settings = saved;
    return needs;
}

void ControlPanel::OpenNeeds(int index) {
    m_needs = NeedsFor(index, &m_needsComplete);
    m_needsEntry = m_needs.empty() ? -1 : index;
    // (Another option's: it comes in from its card.)
    if (m_needsEntry >= 0 && m_needsShown != index) {
        m_needsAmount = 0;
        m_needsVelocity = 0;
    }
    if (m_needsEntry >= 0) {
        m_needsShown = index;
    }
    StartIslandAnimation();
}

// "Yes, change": each change made for real, found again after each one
// (some show only then), then the option itself turned on; all of them
// kept for "Restore what changed".
void ControlPanel::ApplyNeeds() {
    const int index = m_needsEntry;
    m_needsEntry = -1;
    if (index < 0 || index >= (int)m_settings.size()) {
        return;
    }
    const SettingEntry entry = m_settings[index];
    std::vector<NeedChange> made;
    for (int step = 0; step < 8; step++) {
        const int disabled = DisabledIndex(entry);
        NeedChange change;
        if (disabled < 0 || !NeedOf(entry, disabled, &change) ||
            std::any_of(made.begin(), made.end(), [&](const NeedChange& n) {
                return n.pref == change.pref;
            })) {
            break;
        }
        SetIslandPref(change.pref, change.to);
        made.push_back(change);
    }
    if (entry.kind == SettingKind::Pref && DisabledIndex(entry) < 0 &&
        !GetIslandPref((IslandPref)entry.value)) {
        SetIslandPref((IslandPref)entry.value, 1);
        made.push_back({(IslandPref)entry.value, 0, 1});
    }
    if (!made.empty()) {
        m_restore = std::move(made);
        m_restoreEntry = index;
    }
    StartIslandAnimation();
}

// Each change put back, the last one first (one changed again since, as
// chosen elsewhere, is left as it is).
void ControlPanel::RestoreNeeds() {
    for (auto it = m_restore.rbegin(); it != m_restore.rend(); ++it) {
        if (GetIslandPref(it->pref) == it->to) {
            SetIslandPref(it->pref, it->from);
        }
    }
    m_restore.clear();
    m_restoreEntry = -1;
    StartIslandAnimation();
}

// "Name: from → to", and its tab when it isn't this one.
std::wstring ControlPanel::NeedText(const NeedChange& change) const {
    auto value = [&](int v) -> std::wstring {
        if (change.pref == IslandPref::Bar) {
            return v == 1   ? Tr(L"Bar", L"Barra")
                   : v == 2 ? Tr(L"Fixed", L"Fixa")
                            : Tr(L"Island", L"Ilha");
        }
        if (change.pref == IslandPref::Notches ||
            change.pref == IslandPref::PillNotches) {
            return ChoiceOption(kChoiceNotches, v);
        }
        return v ? Tr(L"on", L"ligado") : Tr(L"off", L"desligado");
    };
    const IslandPrefInfo& info = kIslandPrefs[(int)change.pref];
    std::wstring name =
        change.pref == IslandPref::Bar ? std::wstring(Tr(L"Style", L"Estilo"))
        : change.pref == IslandPref::Notches ||
                change.pref == IslandPref::PillNotches
            ? std::wstring(Tr(L"Notches", L"Entalhes"))
            : std::wstring(Tr(info.english, info.portuguese));
    std::wstring text = L"• " + name + L": " + value(change.from) +
                        L" → " + value(change.to);
    // (Where it is, in another tab.)
    const SettingKind kind = change.pref == IslandPref::Bar
                                 ? SettingKind::Style
                                 : SettingKind::Pref;
    for (const auto& entry : m_settings) {
        if (entry.kind == kind &&
            (kind == SettingKind::Style || entry.value == (int)change.pref)) {
            const int tab = SettingSectionTab(entry.section);
            if (tab != m_settingsTab) {
                text += std::wstring(L"  (") + Tr(L"tab", L"aba") + L" " +
                        SettingTabTitle(tab) + L")";
            }
            break;
        }
    }
    return text;
}

// The bubble under the option's card, over the ones after it, growing out
// of the card's edge and fading as it comes and goes (only the one open
// takes the mouse).
void ControlPanel::DrawNeeds(ID2D1RenderTarget* target,
                             ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    m_needsRect = m_needsYes = m_needsNo = {};
    if (m_needsShown < 0 || m_needsShown >= (int)m_settings.size() ||
        !m_settings[m_needsShown].shown) {
        return;
    }
    const SettingEntry& entry = m_settings[m_needsShown];
    const float amount = (float)std::clamp(m_needsAmount, 0.0, 1.0);
    const D2D1_RECT_F card = CardOf(entry.rect);
    const float pad = std::round(14 * s);
    const float left = card.left + std::round(16 * s);
    // Its lines: what's asked, each change, and what may come after.
    std::wstring name;
    if (entry.kind == SettingKind::Pref) {
        const IslandPrefInfo& info = kIslandPrefs[entry.value];
        name = Tr(info.english, info.portuguese);
    } else if (entry.kind == SettingKind::Choice) {
        // (Some rows have no name of their own, their row shows a status:
        // the weather icons, the one of those that can be dimmed, are named
        // as their row does.)
        if (const ChoiceText* known = ChoiceTextOf(entry.value);
            known && known->english) {
            name = Tr(known->english, known->portuguese);
        } else if (entry.value == kChoiceWeatherIcons) {
            name = Tr(L"Weather icons", L"Ícones do clima");
        }
    }
    std::wstring title = Tr(L"To use “%s”, change:", L"Para usar “%s”, mude:");
    if (const size_t at = title.find(L"%s"); at != std::wstring::npos) {
        title.replace(at, 2, name.empty() ? Tr(L"this", L"isto") : name);
    }
    std::vector<std::wstring> lines{title};
    for (const auto& change : m_needs) {
        lines.push_back(NeedText(change));
    }
    if (!m_needsComplete) {
        lines.push_back(Tr(L"…and then what else it says it needs",
                           L"…e depois o que mais ela disser que precisa"));
    }
    // (How to go back, under them.)
    lines.push_back(Tr(L"“Restore what changed” on this option undoes it later",
                       L"“Restaurar o que mudou”, nesta opção, desfaz depois"));
    // As wide as its longest line (no wider than the card), at least as
    // its buttons.
    float widest = 0;
    for (size_t i = 0; i < lines.size(); i++) {
        widest = std::max(
            widest, LineWidth(lines[i], i == 0 ? m_subtitleFormat.get()
                                               : m_smallFormat.get()));
    }
    const float most = std::min(card.right - card.left - std::round(32 * s),
                                std::round(560 * s));
    const float least = std::round((150 + 8 + 110) * s) + pad * 2;
    const float width = std::clamp(std::ceil(widest) + pad * 2 + std::round(4 * s),
                                   std::min(least, most), most);
    const float textWidth = width - pad * 2;
    std::vector<float> heights;
    float textHeight = 0;
    for (const auto& line : lines) {
        heights.push_back(std::max(std::round(20 * s),
                                   WrappedHeight(line, m_smallFormat.get(),
                                                 textWidth)));
        textHeight += heights.back();
    }
    const float button = std::round(32 * s);
    const float top = card.bottom - std::round(6 * s);
    m_needsRect = {left, top, left + width,
                   top + pad * 2 + textHeight + std::round(10 * s) + button};
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    const float grow = 0.94f + 0.06f * amount;
    target->SetTransform(
        D2D1::Matrix3x2F::Scale(grow, grow,
                                {m_needsRect.left, m_needsRect.top}) *
        D2D1::Matrix3x2F::Translation(0, -(1 - amount) * std::round(8 * s)) *
        was);
    const winrt::com_ptr<ID2D1Layer> layer = LayerFor(target, kLayerPopup);
    target->PushLayer(
        D2D1::LayerParameters(RectOutset(m_needsRect, std::round(4 * s)),
                              nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                              D2D1::IdentityMatrix(), amount),
        layer.get());
    const float radius = std::round(12 * s);
    brush->SetColor(BgSolid(1));
    target->FillRoundedRectangle({m_needsRect, radius, radius}, brush);
    brush->SetColor(Accent(0.9f));
    target->DrawRoundedRectangle({m_needsRect, radius, radius}, brush,
                                 std::max(1.0f, 1.5f * s));
    float y = top + pad;
    for (size_t i = 0; i < lines.size(); i++) {
        brush->SetColor(Fg(i == 0 ? 0.95f : i + 1 == lines.size() ? 0.5f : 0.8f));
        DrawWrapped(target, brush, lines[i],
                    i == 0 ? m_subtitleFormat.get() : m_smallFormat.get(),
                    {left + pad, y, left + pad + textWidth, y + heights[i]});
        y += heights[i];
    }
    const float buttonsTop = y + std::round(10 * s);
    const float half = std::round(150 * s);
    m_needsYes = {left + pad, buttonsTop, left + pad + half,
                  buttonsTop + button};
    m_needsNo = {m_needsYes.right + std::round(8 * s), buttonsTop,
                 m_needsYes.right + std::round(8 * s) + std::round(110 * s),
                 buttonsTop + button};
    DrawButton(target, brush, m_needsYes, Tr(L"Yes, change", L"Sim, alterar"),
               true, m_hover.part == Part::NeedsYes);
    DrawButton(target, brush, m_needsNo, Tr(L"Cancel", L"Cancelar"), false,
               m_hover.part == Part::NeedsNo);
    target->PopLayer();
    target->SetTransform(was);
    if (m_needsEntry < 0) {
        m_needsRect = m_needsYes = m_needsNo = {};
    }
}

float ControlPanel::LineWidth(std::wstring_view line,
                              IDWriteTextFormat* format) const {
    winrt::com_ptr<IDWriteTextLayout> layout;
    DWRITE_TEXT_METRICS metrics{};
    return m_dwrite && format &&
                   SUCCEEDED(m_dwrite->CreateTextLayout(
                       line.data(), (UINT32)line.size(), format, 4000, 100,
                       layout.put())) &&
                   SUCCEEDED(layout->GetMetrics(&metrics))
               ? metrics.widthIncludingTrailingWhitespace
               : 0.0f;
}

ControlPanel::TipBubble ControlPanel::PushTipBubble(
    ID2D1RenderTarget* target,
    ID2D1SolidColorBrush* brush,
    const std::vector<std::wstring>& lines,
    float least,
    float most,
    float lineGap,
    float extra,
    const D2D1_RECT_F& anchor,
    bool fromLeft,
    float amount,
    const D2D1_COLOR_F& ring,
    const D2D1_COLOR_F& first,
    const D2D1_COLOR_F& rest) {
    const float s = m_scale;
    float widest = least;
    for (const auto& line : lines) {
        widest = std::max(widest, LineWidth(line, m_smallFormat.get()));
    }
    const float pad = std::round(10 * s);
    const float width = std::min(std::ceil(widest) + std::round(2 * s), most);
    std::vector<float> heights;
    float height = pad * 2 + extra;
    for (const auto& line : lines) {
        if (!heights.empty()) {
            height += lineGap;
        }
        heights.push_back(WrappedHeight(line, m_smallFormat.get(), width));
        height += heights.back();
    }
    // (In the list's coordinates: its bottom where the page shows it.)
    const float bottom = (float)m_settingsScroll.Offset() +
                         (m_settingsViewport.bottom - m_settingsViewport.top);
    const float gap = std::round(6 * s);
    const float center = (anchor.left + anchor.right) / 2;
    const float edge = std::round(8 * s);
    const float left = std::clamp(
        std::round(fromLeft ? anchor.left - pad : center - width / 2 - pad),
        m_settingsViewport.left + edge,
        std::max(m_settingsViewport.left + edge,
                 m_settingsViewport.right - edge - width - pad * 2));
    const bool up = anchor.bottom + gap + height > bottom;
    const float top = up ? anchor.top - gap - height : anchor.bottom + gap;
    TipBubble bubble;
    bubble.rect = {left, top, left + width + pad * 2, top + height};
    target->GetTransform(&bubble.was);
    const float grow = 0.92f + 0.08f * amount;
    const float growX =
        fromLeft ? std::clamp(anchor.left, bubble.rect.left, bubble.rect.right)
                 : center;
    target->SetTransform(
        D2D1::Matrix3x2F::Scale(
            grow, grow, {growX, up ? bubble.rect.bottom : bubble.rect.top}) *
        bubble.was);
    bubble.layer = LayerFor(target, kLayerPopup);
    target->PushLayer(
        D2D1::LayerParameters(RectOutset(bubble.rect, std::round(4 * s)),
                              nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                              D2D1::IdentityMatrix(), amount),
        bubble.layer.get());
    const float radius = std::round(8 * s);
    brush->SetColor(BgSolid(1));
    target->FillRoundedRectangle({bubble.rect, radius, radius}, brush);
    brush->SetColor(ring);
    target->DrawRoundedRectangle(
        {RectOutset(bubble.rect, -0.5f), radius, radius}, brush, 1);
    float y = top + pad;
    for (size_t i = 0; i < lines.size(); i++) {
        brush->SetColor(i == 0 ? first : rest);
        DrawWrapped(target, brush, lines[i], m_smallFormat.get(),
                    {bubble.rect.left + pad, y, bubble.rect.right - pad,
                     y + heights[i]});
        y += heights[i] + lineGap;
    }
    bubble.linesBottom = y;
    return bubble;
}

void ControlPanel::PopTipBubble(ID2D1RenderTarget* target,
                                const TipBubble& bubble) {
    target->PopLayer();
    target->SetTransform(bubble.was);
}

// Why a dimmed option is (see OpenReasonTip): a bubble under its "?" (over
// it near the list's bottom) with the reason and, when a click on it shows
// what to change (see OpenNeeds), a "Change" button in the accent; it grows
// out of the "?" and fades in and out.
void ControlPanel::DrawReasonTip(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush) {
    m_tipRect = {};
    const int index = m_tipShown;
    D2D1_RECT_F mark{};
    bool drawn = false;
    for (const auto& [linked, rect] : m_reasonLinks) {
        if (linked == index) {
            mark = rect;
            drawn = true;
        }
    }
    // (Its option scrolled away, hidden or not dimmed any more: gone.)
    const int disabled = drawn ? DisabledIndex(m_settings[index]) : -1;
    if (disabled < 0) {
        m_tipEntry = m_tipShown = -1;
        return;
    }
    const float s = m_scale;
    const float amount = (float)std::clamp(m_tipAmount, 0.0, 1.0);
    const bool link = ReasonLinks(disabled);
    const std::vector<std::wstring> lines{DisabledReason(disabled)};
    const PCWSTR change = Tr(L"Change", L"Alterar");
    const float button = link ? std::round(30 * s) : 0;
    const float changeWidth =
        link ? LineWidth(change, m_smallFormat.get()) + std::round(28 * s)
             : 0;
    const float lit =
        link ? Hover(HoverKey(6831, index), m_hover.part == Part::ReasonTip)
             : 0.0f;
    const TipBubble bubble = PushTipBubble(
        target, brush, lines, changeWidth, std::round(300 * s), 0,
        link ? button + std::round(8 * s) : 0, mark, false, amount,
        link ? Accent(0.5f + 0.4f * lit) : Fg(0.14f), Fg(0.9f), Fg(0.9f));
    // "Change": a button at the bubble's right, in the accent (lighter with
    // the mouse on the bubble: all of it opens what it needs).
    if (link) {
        const float pad = std::round(10 * s);
        const float y = bubble.linesBottom + std::round(8 * s);
        DrawButton(target, brush,
                   {bubble.rect.right - pad - changeWidth, y,
                    bubble.rect.right - pad, y + button},
                   change, true, lit > 0.5f);
    }
    PopTipBubble(target, bubble);
    if (m_tipEntry >= 0) {
        m_tipRect = bubble.rect;
    }
}

// Where a name's last line ends (it's in the middle of its rect, see
// DrawWrapped): a mark's square there, a little after it.
D2D1_RECT_F ControlPanel::NameEndMark(const std::wstring& name,
                                      const D2D1_RECT_F& rect) const {
    if (name.empty() || !m_dwrite || !m_subtitleFormat) {
        return {};
    }
    const float s = m_scale;
    IDWriteTextFormat* format = m_subtitleFormat.get();
    const float fontSize = format->GetFontSize();
    const float width = std::max(1.0f, rect.right - rect.left);
    const NameEndMeasure* measure = nullptr;
    for (const auto& cached : m_nameEndMeasures) {
        // (The size too: a format made again can have the same address.)
        if (cached.format == format && cached.width == width &&
            cached.fontSize == fontSize && cached.name == name) {
            measure = &cached;
            break;
        }
    }
    if (!measure) {
        winrt::com_ptr<IDWriteTextLayout> layout;
        DWRITE_TEXT_METRICS text{};
        DWRITE_HIT_TEST_METRICS end{};
        float x = 0;
        float y = 0;
        if (FAILED(m_dwrite->CreateTextLayout(name.c_str(),
                                              (UINT32)name.size(), format,
                                              width, 10000, layout.put()))) {
            return {};
        }
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        // (From the layout's top: the format puts its text in the middle of
        // the layout's 10000 px, and the mark went that far down, off the
        // page.)
        layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        if (FAILED(layout->GetMetrics(&text)) ||
            FAILED(layout->HitTestTextPosition((UINT32)name.size() - 1, TRUE,
                                               &x, &y, &end))) {
            return {};
        }
        // (Names change with the language and the search: the old ones go.)
        if (m_nameEndMeasures.size() >= 256) {
            m_nameEndMeasures.clear();
        }
        m_nameEndMeasures.push_back(
            {name, format, fontSize, width, text.height, x, y, end.height});
        measure = &m_nameEndMeasures.back();
    }
    const float top =
        rect.top + (rect.bottom - rect.top - measure->height) / 2;
    const float size = std::round(20 * s);
    const float left = rect.left + measure->x + std::round(4 * s);
    const float middle = top + measure->y + measure->lineHeight / 2;
    return {left, middle - size / 2, left + size, middle + size / 2};
}

// The option whose needs were made: an undo arrow where its name ends, in
// the accent; the mouse on it says what goes back (see DrawRestoreTip), a
// click puts it back (see RestoreNeeds).
void ControlPanel::DrawRestoreMark(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   const SettingEntry& entry,
                                   const std::wstring& name,
                                   const D2D1_RECT_F& rect) {
    if (m_restoreEntry != (int)(&entry - m_settings.data())) {
        return;
    }
    // (Dimmed again: its "?" there instead, see DrawReasonMark.)
    if (const int disabled = DisabledIndex(entry);
        disabled >= 0 && !DisabledReason(disabled).empty()) {
        return;
    }
    const D2D1_RECT_F mark = NameEndMark(name, rect);
    if (mark.right <= mark.left) {
        return;
    }
    const float lit = Hover(HoverKey(6832, m_restoreEntry),
                            m_hover.part == Part::RestoreNeeds);
    brush->SetColor(Accent(0.75f + 0.25f * lit));
    const WCHAR undo = 0xE7A7;
    DrawGlyph(target, &undo, 1, m_smallIconFormat.get(), mark, brush);
    m_restoreLink = mark;
}

// The undo arrow's bubble (with the mouse on it, growing and fading in and
// out): "Restore what changed" and each change as it goes back.
void ControlPanel::DrawRestoreTip(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush) {
    const float amount = (float)std::clamp(m_restoreTipAmount, 0.0, 1.0);
    if (amount < 0.01f || m_restore.empty() ||
        m_restoreLink.right <= m_restoreLink.left || !m_smallFormat) {
        return;
    }
    const float s = m_scale;
    std::vector<std::wstring> lines{
        Tr(L"Restore what changed", L"Restaurar o que mudou")};
    for (auto it = m_restore.rbegin(); it != m_restore.rend(); ++it) {
        lines.push_back(NeedText({it->pref, it->to, it->from}));
    }
    PopTipBubble(target, PushTipBubble(target, brush, lines, 0,
                                       std::round(320 * s), 0, 0,
                                       m_restoreLink, false, amount,
                                       Accent(0.6f), Accent(1), Fg(0.9f)));
}

// An option shown shortened (see FollowInfoHover): its whole name and line
// in a bubble under them (over them near the list's end), like the undo
// arrow's, a moment after the mouse rests there.
void ControlPanel::DrawInfoTip(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush) {
    const float amount = (float)std::clamp(m_infoAmount, 0.0, 1.0);
    if (amount < 0.01f || m_infoShown < 0 ||
        m_infoShown >= (int)m_settings.size() || !m_smallFormat) {
        return;
    }
    const D2D1_RECT_F* text = nullptr;
    for (const auto& [index, rect] : m_infoTexts) {
        if (index == m_infoShown) {
            text = &rect;
        }
    }
    if (!text) {
        return;
    }
    const float s = m_scale;
    const SettingEntry& entry = m_settings[m_infoShown];
    std::vector<std::wstring> lines{SettingName(entry, true)};
    if (std::wstring line = SettingDescription(entry, true); !line.empty()) {
        lines.push_back(std::move(line));
    }
    PopTipBubble(target, PushTipBubble(target, brush, lines, 0,
                                       std::round(340 * s),
                                       std::round(4 * s), 0, *text, true,
                                       amount, Fg(0.14f), Fg(0.95f),
                                       Fg(0.7f)));
}

// A dimmed option's "?", where its name's last line ends (see
// ReasonMarkRoom), in the accent and never dimmed with its row: the mouse
// on it or a click shows why (see DrawReasonTip).
void ControlPanel::DrawReasonMark(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  const SettingEntry& entry,
                                  const std::wstring& name,
                                  const D2D1_RECT_F& rect) {
    const int disabled = DisabledIndex(entry);
    if (disabled < 0 || DisabledReason(disabled).empty()) {
        return;
    }
    const D2D1_RECT_F mark = NameEndMark(name, rect);
    if (mark.right <= mark.left) {
        return;
    }
    const int index = (int)(&entry - m_settings.data());
    const float lit = Hover(
        HoverKey(6830, index),
        m_tipEntry == index || (m_hover.part == Part::DisabledLink &&
                                m_hover.index / kDisabledStride == index));
    brush->SetColor(Accent(0.75f + 0.25f * lit));
    const WCHAR help = 0xE9CE;
    DrawGlyph(target, &help, 1, m_smallIconFormat.get(), mark, brush);
    m_reasonLinks.push_back({index, mark});
}

// Why an option is dimmed, from its lock or its card (-1: closed); another
// option's comes in from its own lock.
void ControlPanel::OpenReasonTip(int entry) {
    if (entry >= 0 && entry != m_tipShown) {
        m_tipAmount = 0;
        m_tipVelocity = 0;
    }
    // (Shut: the mouse's "?" forgotten until it comes onto one again.)
    if (entry < 0) {
        m_tipHover = -1;
    }
    m_tipByHover = false;
    m_tipEntry = entry;
    if (entry >= 0) {
        m_tipShown = entry;
    }
    StartIslandAnimation();
}

// An icon pack downloading, on its row or the field: filled as far as it
// is, in the island's download color, a sheen going over it (like the
// pill's fill).
void ControlPanel::DrawIconPackProgress(ID2D1RenderTarget* target,
                                        ID2D1SolidColorBrush* brush,
                                        const D2D1_RECT_F& rect,
                                        float radius,
                                        float progress,
                                        float opacity) {
    const float s = m_scale;
    const D2D1_COLOR_F fill = RgbColor(FillColorRgb(kFillDownloads), opacity);
    const float width =
        std::max(2 * radius, (rect.right - rect.left) * progress);
    const D2D1_RECT_F done{rect.left, rect.top, rect.left + width, rect.bottom};
    brush->SetColor({fill.r, fill.g, fill.b, 0.35f * opacity});
    target->FillRoundedRectangle({done, radius, radius}, brush);
    const float band = std::round(60 * s);
    const float at = done.left - band +
                     (width + band) * (float)std::fmod(NowSeconds() / 1.4, 1.0);
    target->PushAxisAlignedClip(done, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    brush->SetColor({1, 1, 1, 0.18f * opacity});
    target->FillRectangle({at, done.top, at + band, done.bottom}, brush);
    target->PopAxisAlignedClip();
}

ID2D1LinearGradientBrush* ControlPanel::DotGradientFor(
    ID2D1RenderTarget* target,
    int id,
    int index) {
    const bool rainbow =
        id == kChoiceVisualizerColor && index == kVisualizerRainbow;
    if (!rainbow && id != kChoiceViceColors) {
        return nullptr;
    }
    const int key = id * 16 + index;
    const int own = rainbow ? 0 : g_settings.islandViceOwnColor;
    for (const auto& kept : m_dotGradients) {
        if (kept.key == key && kept.own == own) {
            return kept.brush.get();
        }
    }
    D2D1_GRADIENT_STOP hues[6];
    UINT32 hueCount = 0;
    if (rainbow) {
        hueCount = 6;
        for (int h = 0; h < 6; h++) {
            hues[h] = {h / 5.0f, RgbColor(RainbowRgb(h / 6.0), 1)};
        }
    } else {
        float palette[4][3] = {};
        VicePaletteOf(index, own, palette);
        hueCount = 3;
        for (int h = 0; h < 3; h++) {
            hues[h] = {h / 2.0f, ViceColor(palette[h], 1)};
        }
    }
    winrt::com_ptr<ID2D1LinearGradientBrush> gradient =
        LinearGradient(target, hues, hueCount, {0, 0}, {1, 1});
    if (!gradient) {
        return nullptr;
    }
    // (Drawn on a canvas, not the window: made each time, like a layer, see
    // Panel::LayerFor; the old ones of this key go.)
    std::erase_if(m_dotGradients,
                  [&](const DotGradient& kept) { return kept.key == key; });
    if (!m_windowed) {
        m_dotGradients.clear();
    }
    m_dotGradients.push_back({key, own, gradient});
    return gradient.get();
}

// A color theme's swatch: its color; the automatic ones half black, half
// light (the other way around for the inverted one); Vice a sun of its
// neon's middle color setting into a sea of its icons'; your own colors
// their background with a dot of their icons' color.
void ControlPanel::DrawThemeSwatch(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   D2D1_POINT_2F center,
                                   float radius,
                                   int index,
                                   float opacity) {
    const float s = m_scale;
    auto faded = [&](D2D1_COLOR_F color) {
        color.a *= opacity;
        return color;
    };
    brush->SetColor(faded(ThemeSwatchColor(index)));
    target->FillEllipse({center, radius, radius}, brush);
    if (index == (int)ThemeId::Auto || index == (int)ThemeId::AutoInverted) {
        brush->SetColor(faded(ThemeSwatchColor(
            (int)(index == (int)ThemeId::Auto ? ThemeId::Light
                                              : ThemeId::Black))));
        target->PushAxisAlignedClip(
            {center.x, center.y - radius - 1, center.x + radius + 1,
             center.y + radius + 1},
            D2D1_ANTIALIAS_MODE_ALIASED);
        target->FillEllipse({center, radius, radius}, brush);
        target->PopAxisAlignedClip();
    }
    if (index == (int)ThemeId::Vice) {
        brush->SetColor(ViceColor(g_theme.neon[1], opacity));
        target->FillEllipse({{center.x, center.y - radius * 0.12f},
                             radius * 0.42f,
                             radius * 0.42f},
                            brush);
        brush->SetColor(ViceColor(g_theme.neon[3], opacity));
        target->FillRectangle(
            {center.x - radius * 0.62f, center.y + radius * 0.34f,
             center.x + radius * 0.62f,
             center.y + radius * 0.34f + std::max(1.0f, std::round(1.5f * s))},
            brush);
    }
    if (index == (int)ThemeId::Custom) {
        float parts[3];
        CustomColorParts(g_customColors[kColorIcons], parts);
        brush->SetColor(D2D1::ColorF(parts[0], parts[1], parts[2], opacity));
        target->FillEllipse({center, radius * 0.45f, radius * 0.45f}, brush);
    }
    brush->SetColor(Fg(0.3f * opacity));
    target->DrawEllipse({center, radius, radius}, brush, 1);
}

// A choice's name as its list and its field show it: a color's dot or a
// language's flag before it, an icon pack's detail beside it (see
// IconPackDetail), scrolling when it doesn't fit.
void ControlPanel::DrawChoiceName(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  int id,
                                  int index,
                                  const D2D1_RECT_F& rect,
                                  float ink,
                                  float opacity) {
    const float s = m_scale;
    float textLeft = rect.left;
    if (ChoiceHasDots(id)) {
        const float dot = std::round(7 * s);
        const D2D1_POINT_2F at{textLeft + dot, (rect.top + rect.bottom) / 2};
        // (The rainbow: its hues across the dot; a Vice palette: its line's
        // colors.)
        if (ID2D1LinearGradientBrush* gradient =
                DotGradientFor(target, id, index)) {
            gradient->SetStartPoint({at.x - dot, at.y - dot});
            gradient->SetEndPoint({at.x + dot, at.y + dot});
            gradient->SetOpacity(opacity);
            target->FillEllipse({at, dot, dot}, gradient);
        } else {
            const int kind = FillChoiceKind(id);
            brush->SetColor(RgbColor(
                kind >= 0 ? FillChoiceRgb(kind, index)
                : id == kChoiceBatteryChargeColor
                    ? BatteryChargeChoiceRgb(index)
                : id == kChoicePetColor || id == kChoiceToothlessPetColor
                    ? PetColorRgb(index,
                                  id == kChoicePetColor
                                      ? g_settings.islandPetOwnColor
                                      : g_settings.islandToothlessPetOwnColor,
                                  WindowsAccentColor())
                    : VisualizerChoiceRgb(index),
                opacity));
            target->FillEllipse({at, dot, dot}, brush);
        }
        brush->SetColor(Fg(0.35f * opacity));
        target->DrawEllipse({at, dot, dot}, brush, 1);
        textLeft = at.x + dot + std::round(6 * s);
    }
    // A language's flag (none for "Automatic").
    const int language = id == kChoiceNotesLanguage ? index
                         : id == kChoiceLanguage    ? index - 1
                                                    : -1;
    if (language >= 0) {
        const D2D1_RECT_F flag = ChoiceFlagRect(textLeft, rect, s);
        DrawFlag(target, brush, flag, (TextLanguage)language, opacity);
        textLeft = flag.right + std::round(6 * s);
    }
    // A color theme: its swatch.
    if (id == kChoiceTheme) {
        const float dot = std::round(7 * s);
        DrawThemeSwatch(target, brush,
                        {textLeft + dot, (rect.top + rect.bottom) / 2}, dot,
                        index, opacity);
        textLeft += dot * 2 + std::round(6 * s);
    }
    // The notches: a drawing of each (none: the pill alone).
    if (id == kChoiceNotches) {
        const float middle = (rect.top + rect.bottom) / 2;
        const D2D1_RECT_F sketch{textLeft, middle - std::round(8 * s),
                                 textLeft + std::round(24 * s),
                                 middle + std::round(8 * s)};
        DrawShapeSketch(target, brush, sketch,
                        index == 1   ? ShapeSketch::Middle
                        : index == 2 ? ShapeSketch::Corners
                        : index == 3 ? ShapeSketch::Three
                                     : ShapeSketch::Pill,
                        opacity);
        textLeft = sketch.right + std::round(6 * s);
    }
    // (An icon pack's detail only with room for it: in its list, not its
    // field; a language's: its translator's GitHub name.)
    const PCWSTR translator =
        language >= 0 ? TranslatorOf((TextLanguage)language) : nullptr;
    const bool detail = (id == kChoiceIconPack || translator) &&
                        rect.right - textLeft > std::round(300 * s);
    const float nameRight =
        detail ? std::round(textLeft + (rect.right - textLeft) * 0.45f)
               : rect.right;
    brush->SetColor(Fg(ink * opacity));
    DrawMarquee(target, brush, ChoiceOption(id, index), m_linkFormat.get(),
                {textLeft, rect.top, nameRight, rect.bottom}, false);
    if (detail) {
        brush->SetColor(Fg(0.5f * opacity));
        DrawMarquee(target, brush,
                    translator ? L"@" + std::wstring(translator)
                               : IconPackDetail(index),
                    m_linkFormat.get(),
                    {nameRight + std::round(8 * s), rect.top, rect.right,
                     rect.bottom},
                    false);
    }
}

// A little screen's top (its frame) with the island on it: the pill
// floating under the edge, kept in its room (a line under it, where windows
// start), the bar along the edge, or notches hanging from it.
void ControlPanel::DrawShapeSketch(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   const D2D1_RECT_F& rect,
                                   ShapeSketch shape,
                                   float opacity) {
    const float s = m_scale;
    const float corner = std::round(3 * s);
    const float line = std::max(1.0f, s);
    brush->SetColor(Fg(0.4f * opacity));
    target->DrawRoundedRectangle(
        {RectOutset(rect, -line / 2), corner, corner}, brush, line);
    const float width = rect.right - rect.left;
    const float tall = std::round(4 * s);
    brush->SetColor(Fg(0.9f * opacity));
    auto pill = [&](float left, float right, float top) {
        target->FillRoundedRectangle(
            {{left, top, right, top + tall}, tall / 2, tall / 2}, brush);
    };
    switch (shape) {
        case ShapeSketch::Pill:
        case ShapeSketch::Fixed:
            pill(rect.left + width * 0.3f, rect.right - width * 0.3f,
                 rect.top + std::round(3 * s));
            if (shape == ShapeSketch::Fixed) {
                brush->SetColor(Fg(0.4f * opacity));
                const float y = rect.top + std::round(9 * s);
                target->DrawLine({rect.left + line, y},
                                 {rect.right - line, y}, brush, line);
            }
            break;
        case ShapeSketch::Bar:
            target->FillRectangle(
                {rect.left + line, rect.top + line, rect.right - line,
                 rect.top + line + tall},
                brush);
            break;
        case ShapeSketch::Middle:
        case ShapeSketch::Corners:
        case ShapeSketch::Three: {
            const float notch = std::round(width * 0.24f);
            const float top = rect.top + line;
            const float middleLeft =
                std::round(rect.left + (width - notch) / 2);
            if (shape != ShapeSketch::Corners) {
                pill(middleLeft, middleLeft + notch, top);
            }
            if (shape != ShapeSketch::Middle) {
                const float side = std::round(2 * s);
                pill(rect.left + side, rect.left + side + notch, top);
                pill(rect.right - side - notch, rect.right - side, top);
            }
            break;
        }
    }
}

// A list's field (see DropdownChoice): what's chosen, as its list shows it
// (a list of actions, nothing chosen: its first one), ringed in the accent
// and its arrow turning over while the list is open.
void ControlPanel::DrawChoiceField(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   int id,
                                   float opacity) {
    const float s = m_scale;
    const D2D1_RECT_F field = m_choiceSegments[id].front();
    const float radius = (field.bottom - field.top) / 2;
    const float open =
        m_dropId == id ? (float)std::clamp(m_dropAmount, 0.0, 1.0) : 0.0f;
    const float lit = Hover(HoverKey(6821, id),
                            m_hover.part == Part::ChoiceField &&
                                m_hover.index == id);
    brush->SetColor(Fg((0.08f + 0.06f * std::max(lit, open)) * opacity));
    GlassFill(target, {field, radius, radius}, brush);
    const int value = std::max(0, ChoiceValue(id));
    const bool known = value < ChoiceCount(id);
    if (known && id == kChoiceIconPack) {
        if (const float progress = IconPackProgress(value); progress >= 0) {
            DrawIconPackProgress(target, brush, field, radius, progress,
                                 opacity);
        }
    }
    if (open > 0.01f) {
        DrawChosenRing(target, brush, field, radius, open * opacity);
    }
    const float arrow = std::round(28 * s);
    const D2D1_RECT_F chevron{field.right - std::round(8 * s) - arrow,
                              field.top, field.right - std::round(8 * s),
                              field.bottom};
    if (known) {
        DrawChoiceName(target, brush, id, value,
                       {field.left + std::round(16 * s), field.top,
                        chevron.left, field.bottom},
                       0.95f, opacity);
    }
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    target->SetTransform(
        D2D1::Matrix3x2F::Rotation(180 * open,
                                   {(chevron.left + chevron.right) / 2,
                                    (chevron.top + chevron.bottom) / 2}) *
        was);
    const WCHAR down = 0xE70D;
    brush->SetColor(Fg((0.6f + 0.3f * std::max(lit, open)) * opacity));
    DrawGlyph(target, &down, 1, m_smallIconFormat.get(), chevron, brush);
    target->SetTransform(was);
}

