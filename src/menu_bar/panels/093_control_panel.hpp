#pragma once
// What finds an entry: its names in both languages, a few words for what it
// does, and its section's title.
std::wstring ControlPanel::SettingText(const SettingEntry& entry) const {
    // (In Chinese too, when the island's texts are: see Tr.)
    std::wstring text = std::wstring(SettingSectionTitle(entry.section, true)) +
                        L" " + SettingSectionTitle(entry.section, false) +
                        L" " +
                        Tr(SettingSectionTitle(entry.section, true),
                           SettingSectionTitle(entry.section, false));
    // (A text in English, in Portuguese and as shown, after a space.)
    auto both = [&text](PCWSTR english, PCWSTR portuguese) {
        text += L' ';
        text += english;
        text += L' ';
        text += portuguese;
        text += L' ';
        text += Tr(english, portuguese);
    };
    switch (entry.kind) {
        case SettingKind::Label:
        case SettingKind::Setup:
            break;
        case SettingKind::Style:
            text += L" Style pill fixed keep room reserve maximized bar Estilo "
                    L"pílula fixa reservar espaço maximizadas barra";
            break;
        case SettingKind::Theme:
            text +=
                L" Colors theme black graphite light accent glass auto dark "
                L"mode inverted own custom Cores tema preto grafite claro "
                L"destaque vidro automático escuro modo invertido próprias "
                L"personalizadas";
            break;
        case SettingKind::Size:
            text += kSliderTexts[entry.value].words;
            break;
        case SettingKind::Place:
            text += L" Place where position Posição onde lugar";
            break;
        case SettingKind::Choice: {
            const ChoiceText* known = ChoiceTextOf(entry.value);
            text += known && known->words
                        ? known->words
                    : entry.value == kChoiceTextFont ||
                            entry.value == kChoiceClockFont
                        ? L" Font typeface text clock Fonte letra texto "
                          L"relógio"
                    : entry.value == kChoiceBannerSize ||
                            entry.value == kChoiceBannerTime ||
                            entry.value == kChoiceBannerWidth ||
                            entry.value == kChoiceBannerCorners ||
                            entry.value == kChoiceBannerPlace
                        ? L" Banner notification size width corners place "
                          L"position screen Aviso notificação tamanho "
                          L"largura cantos lugar posição tela"
                    : FillChoiceKind(entry.value) >= 0
                        ? L" Fill color progress download copy charge green "
                          L"blue accent customize Cor preenchimento progresso "
                          L"cópia carga verde azul destaque personalizar"
                    : entry.value == kChoiceLyricsSize ||
                            entry.value == kChoiceLyricsColor ||
                            entry.value == kChoiceLyricsWidth
                        ? L" Lyrics song words size color karaoke Letra "
                          L"música tamanho cor karaokê"
                    : entry.value == kChoicePetColor ||
                            entry.value == kChoicePetPersonality
                        ? L" Faísca pet color personality calm lively "
                          L"Bichinho cor personalidade calma animada"
                        : L"";
            break;
        }
        case SettingKind::AppPlaces:
            text += L" Place and icons per app Posição e ícones por app";
            break;
        case SettingKind::Icons:
            text += L" Icons pictures own Ícones imagens próprias";
            for (const auto& icon : kIcons) {
                if ((int)icon.group == entry.value) {
                    text += L" " + std::wstring(icon.name);
                }
            }
            break;
        case SettingKind::LyricsApps:
            text += entry.value == 2
                        ? L" Faisca pet dance dances music songs apps Faisca "
                          L"dan\u00e7a m\u00fasica m\u00fasicas apps"
                    : entry.value == 1
                        ? L" Visualizer apps players bars sound Visualizador "
                          L"apps barras som"
                        : L" Lyrics apps songs lrclib Letras apps músicas";
            for (const auto& app : AppSwitchesOf(entry.value)) {
                text += L" " + AppDisplayName(app.appId);
            }
            break;
        case SettingKind::Monitors:
            text +=
                L" Monitors screens follow mouse all profile notifications "
                L"Monitor telas segue mouse todos perfil notificações";
            break;
        case SettingKind::Profiles:
            text += L" Profiles save apply rename delete Perfis salvar aplicar "
                    L"renomear excluir app style estilo automatic "
                    L"automático";
            for (const auto& profile : g_profiles) {
                text += L" " + profile.name;
            }
            break;
        case SettingKind::Order:
            text += L" Order of the items move Ordem dos itens mover" +
                    SeparatorSearchWords();
            for (const auto& info : kPillGroupInfo) {
                both(info.english, info.portuguese);
            }
            break;
        case SettingKind::Pref: {
            const IslandPrefInfo& info = kIslandPrefs[entry.value];
            both(info.english, info.portuguese);
            break;
        }
        case SettingKind::Dock:
            text += L" Dock Windhawk taskbar barra de tarefas";
            break;
        case SettingKind::About:
            text += L" About version author Instagram GitHub site bugs ideas "
                    L"Sobre versão autor ideias " +
                    SettingName(entry);
            break;
        case SettingKind::Logs:
            text += L" Logs log diagnostic copy save registro diagnóstico "
                    L"copiar salvar";
            break;
        case SettingKind::WhatsNew:
            text += L" What's new changelog version notes Novidades versão "
                    L"notas " +
                    SettingName(entry);
            for (const auto& note : NotesLines(entry.value)) {
                text += L" " + note.text;
            }
            break;
        case SettingKind::PetSounds:
            text += L" Faísca pet sounds each event play pack file wav mp3 "
                    L"Bichinho sons cada evento tocar pacote arquivo";
            for (const auto& info : kPetSoundInfo) {
                both(info.english, info.portuguese);
            }
            break;
        case SettingKind::PetName:
            text += L" Faísca pet name rename Bichinho nome renomear " +
                    (entry.value == 1 ? ToothlessPetName() : PetName());
            break;
        case SettingKind::Shortcut:
            text += L" Keys shortcut minimize record Win+J Teclas atalho "
                    L"minimizar gravar " +
                    (ShortcutOfSlot(entry.value)
                         ? ShortcutText(ShortcutOfSlot(entry.value))
                         : std::wstring()) +
                    L" " + Tr(L"Keys", L"Teclas");
            break;
    }
    return text;
}

// How wide a chip of the order strip is (at 100%): the clock's time, a
// separator's line narrower, the "+ Line" label wider, the icons.
float OrderChipWidth(PillGroup group) {
    return group == PillGroup::Clock       ? 50.0f
           : IsPillSeparator(group)        ? 14.0f
           : group == kAddSeparatorChip    ? 64.0f
                                           : 30.0f;
}

ControlPanel::OrderChip* ControlPanel::FindOrderChip(PillGroup group,
                                                    int strip) {
    for (auto& chip : m_orderChips) {
        if (chip.group == group && chip.strip == strip) {
            return &chip;
        }
    }
    return nullptr;
}

std::vector<PillGroup> ControlPanel::StripOrder(int strip) const {
    return strip >= 0 && strip < (int)AppPlaces().size()
               ? PlaceOrder(AppPlaces()[strip])
               : g_pillOrder;
}

bool ControlPanel::StripShows(int strip, PillGroup group) const {
    // (A separator is always there.)
    if ((int)group >= kPillGroups) {
        return true;
    }
    if (strip < 0 || strip >= (int)AppPlaces().size()) {
        return PillGroupOn(group);
    }
    const IslandPlace& place = AppPlaces()[strip];
    return !((place.own ? place.hidden
                        : place.hidden | GloballyHiddenGroups()) &
             (PillMask{1} << (int)group)) &&
           OnlineGroupAllowed(group);
}

void ControlPanel::SetStripOrder(int strip,
                                 const std::vector<PillGroup>& order) {
    if (strip < 0 || strip >= (int)AppPlaces().size()) {
        SetPillOrder(order);
        return;
    }
    AppPlaces()[strip].order = order;
    if (g_island) {
        ForEachIsland([&](Island& island) { island.Relayout(); });
    }
}

void ControlPanel::ToggleAppGroup(size_t entry, int group) {
    if (entry >= AppPlaces().size()) {
        return;
    }
    IslandPlace& place = AppPlaces()[entry];
    if (!place.own) {
        place.hidden |= GloballyHiddenGroups();
        place.own = true;
    }
    place.hidden ^= PillMask{1} << group;
    SavePlaces();
    ShowPlacesChanged(true);
}

// The order strip's items, side by side in the chosen order, centered.
void ControlPanel::LayoutOrderChips(int strip) {
    const D2D1_RECT_F& stripRect = StripRect(strip);
    // (The settings' strip with notches: a part for each.)
    const int notches = strip < 0 ? NotchCountWanted() : 0;
    // Only the items on the pill (the others are turned on in the list), and
    // the notch each is in (a separator's, its group before's).
    const std::vector<PillGroup> full = StripOrder(strip);
    std::vector<PillGroup> shown;
    std::vector<int> shownNotch;
    for (size_t i = 0; i < full.size(); i++) {
        const PillGroup group = full[i];
        // (Not the clock while it's kept in the middle: it goes there; with
        // notches, it's moved to one like the others.)
        if (StripShows(strip, group) &&
            !(group == PillGroup::Clock && notches == 0 &&
              PlaceClockCenter(strip >= 0 && strip < (int)AppPlaces().size()
                                   ? &AppPlaces()[strip]
                                   : nullptr))) {
            shown.push_back(group);
            shownNotch.push_back(notches > 0 ? PillEntryNotch(full, i, notches)
                                             : 1);
        }
    }
    // The "+" that adds a separator, after the others (in the last notch).
    if (std::count_if(full.begin(), full.end(), IsPillSeparator) <
        kMaxPillSeparators) {
        shown.push_back(kAddSeparatorChip);
        shownNotch.push_back(-1);
    }
    std::erase_if(m_orderChips, [&](const OrderChip& chip) {
        return chip.strip == strip &&
               std::find(shown.begin(), shown.end(), chip.group) == shown.end();
    });
    if (strip < 0) {
        m_notchParts.clear();
    }
    if (notches == 0) {
        PlaceOrderChips(shown, stripRect, strip);
        return;
    }
    // The notches side by side (one: in the middle), each with its items;
    // a notch with many takes more of the strip (they're alike otherwise).
    const float s = m_scale;
    const std::vector<int> places = NotchPlaces(notches);
    const float between = std::round(12 * s);
    const float room = stripRect.right - stripRect.left;
    // (Their curves inside their part.)
    const float curve = NotchShoulder(stripRect.bottom - stripRect.top);
    std::vector<std::vector<PillGroup>> groups(places.size());
    std::vector<float> wanted(places.size());
    float available = room - between * (places.size() - 1);
    float total = 0;
    for (size_t i = 0; i < places.size(); i++) {
        float need = std::round(6 * s) + curve * 2;
        for (size_t k = 0; k < shown.size(); k++) {
            if (shownNotch[k] == places[i] ||
                (shownNotch[k] < 0 && i + 1 == places.size())) {
                groups[i].push_back(shown[k]);
                need += std::round(OrderChipWidth(shown[k]) * s) +
                        std::round(2 * s);
            }
        }
        wanted[i] = std::max(need, available / places.size() * 0.6f);
        total += wanted[i];
    }
    float left = stripRect.left;
    if (places.size() == 1) {
        const float width = std::round(room * 0.85f);
        left = std::round(stripRect.left + (room - width) / 2);
        wanted[0] = total = available = width;
    }
    for (size_t i = 0; i < places.size(); i++) {
        const float width = std::floor(available * wanted[i] / total);
        const D2D1_RECT_F part{left + curve, stripRect.top,
                               left + width - curve, stripRect.bottom};
        m_notchParts.push_back({places[i], part});
        PlaceOrderChips(groups[i], part, strip);
        left += width + between;
    }
}

void ControlPanel::PlaceOrderChips(const std::vector<PillGroup>& groups,
                                   const D2D1_RECT_F& rect,
                                   int strip) {
    const float s = m_scale;
    const float gap = std::round(2 * s);
    const float inset = std::round(3 * s);
    // Narrower when they don't all fit.
    float full = -gap;
    for (PillGroup group : groups) {
        full += std::round(OrderChipWidth(group) * s) + gap;
    }
    const float room = rect.right - rect.left - inset * 2;
    const float squeeze =
        full > room && groups.size() > 1
            ? (room - gap * (groups.size() - 1)) /
                  (full - gap * (groups.size() - 1))
            : 1.0f;
    auto widthOf = [s, squeeze](PillGroup group) {
        return std::floor(OrderChipWidth(group) * s * squeeze);
    };
    float total = -gap;
    for (PillGroup group : groups) {
        total += widthOf(group) + gap;
    }
    float x = std::round((rect.left + rect.right - total) / 2);
    for (PillGroup group : groups) {
        const float width = widthOf(group);
        const D2D1_RECT_F chipRect{x, rect.top + inset, x + width,
                                   rect.bottom - inset};
        if (OrderChip* chip = FindOrderChip(group, strip)) {
            chip->rect = chipRect;
        } else {
            m_orderChips.push_back({group, chipRect, chipRect.left, 0, strip});
        }
        x += width + gap;
    }
}

// The pictures' places: a card for each choice, side by side from the
// text's left (the setup assistant's styles in the middle of its page); for
// the banners' place, at the card's right, "Following the bell" beside a
// little screen with its nine points (the chosen one's name under it).
void ControlPanel::PlaceChoicePictures(int id,
                                       const D2D1_RECT_F& rect,
                                       float top,
                                       float bottom) {
    const float s = m_scale;
    auto& segments = m_choiceSegments[id];
    if (id == kChoiceBannerPlace) {
        const float gap = std::round(16 * s);
        const float bell = std::round(150 * s);
        const float screenHeight = std::round(72 * s);
        const float screenWidth = std::round(126 * s);
        const float left =
            rect.right - std::round(8 * s) - (bell + gap + screenWidth);
        // (With room for the chosen point's name under the screen.)
        const float screenTop = std::round(
            (rect.top + rect.bottom - screenHeight - std::round(26 * s)) / 2);
        const float middle = screenTop + screenHeight / 2;
        const float button = std::round(34 * s);
        segments.push_back(
            {left, middle - button / 2, left + bell, middle + button / 2});
        const D2D1_RECT_F screen{left + bell + gap, screenTop,
                                 left + bell + gap + screenWidth,
                                 screenTop + screenHeight};
        const float inset = std::round(5 * s);
        const float cellWidth = (screen.right - screen.left - inset * 2) / 3;
        const float cellHeight = (screen.bottom - screen.top - inset * 2) / 3;
        for (int i = 0; i < 9; i++) {
            const float x = screen.left + inset + cellWidth * (float)(i % 3);
            const float y = screen.top + inset + cellHeight * (float)(i / 3);
            segments.push_back({x, y, x + cellWidth, y + cellHeight});
        }
        return;
    }
    const int count = ChoiceCount(id);
    const float gap = std::round(8 * s);
    const bool middle = id == kChoiceSetupStyle;
    const float from = middle ? rect.left : rect.left + std::round(36 * s);
    const float card = std::min(
        std::round(112 * s),
        std::floor((rect.right - from - gap * (float)(count - 1)) /
                   (float)count));
    const float left =
        middle ? std::round((rect.left + rect.right) / 2 -
                            (card * count + gap * (count - 1)) / 2)
               : from;
    for (int i = 0; i < count; i++) {
        const float x = left + (card + gap) * (float)i;
        segments.push_back({x, top, x + card, bottom});
    }
}

// The pictures (see PlaceChoicePictures): the chosen one ringed in the
// accent, the one under the mouse lighter.
void ControlPanel::DrawChoicePictures(ID2D1RenderTarget* target,
                                      ID2D1SolidColorBrush* brush,
                                      int id,
                                      float opacity) {
    const float s = m_scale;
    const auto& segments = m_choiceSegments[id];
    const int value = ChoiceValue(id);
    auto lit = [&](int i) {
        return Hover(segments[i], m_hover.part == Part::ChoiceSegment &&
                                      m_hover.index == id * 16 + i);
    };
    auto card = [&](const D2D1_RECT_F& rect, bool chosen, float hover) {
        const float radius = std::round(10 * s);
        brush->SetColor(Fg((chosen ? 0.14f : 0.06f + 0.06f * hover) * opacity));
        GlassFill(target, {rect, radius, radius}, brush);
        if (chosen) {
            DrawChosenRing(target, brush, rect, radius, opacity);
        }
    };
    if (id == kChoiceBannerPlace && segments.size() == 10) {
        // "Following the bell": a button with the bell.
        const D2D1_RECT_F& bell = segments[0];
        card(bell, value == 0, lit(0));
        const WCHAR glyph = 0xEA8F;
        const float icon = bell.bottom - bell.top;
        brush->SetColor(Fg((value == 0 ? 0.95f : 0.7f) * opacity));
        DrawGlyph(target, &glyph, 1, m_smallIconFormat.get(),
                  {bell.left + std::round(4 * s), bell.top,
                   bell.left + std::round(4 * s) + icon, bell.bottom},
                  brush);
        DrawMarquee(target, brush, ChoiceOption(id, 0), m_linkFormat.get(),
                    {bell.left + icon, bell.top,
                     bell.right - std::round(8 * s), bell.bottom},
                    false);
        // The little screen, a banner at each of its nine points.
        const D2D1_RECT_F screen{segments[1].left - std::round(5 * s),
                                 segments[1].top - std::round(5 * s),
                                 segments[9].right + std::round(5 * s),
                                 segments[9].bottom + std::round(5 * s)};
        const float corner = std::round(8 * s);
        brush->SetColor(Fg(0.05f * opacity));
        GlassFill(target, {screen, corner, corner}, brush);
        brush->SetColor(Fg(0.3f * opacity));
        target->DrawRoundedRectangle({screen, corner, corner}, brush,
                                     std::max(1.0f, s));
        for (int i = 1; i <= 9; i++) {
            const D2D1_RECT_F& cell = segments[i];
            const float width = (cell.right - cell.left) * 0.62f;
            const float height = (cell.bottom - cell.top) * 0.5f;
            const int column = (i - 1) % 3;
            const int row = (i - 1) / 3;
            const float pad = std::round(2 * s);
            const float x = column == 0 ? cell.left + pad
                            : column == 2
                                ? cell.right - pad - width
                                : (cell.left + cell.right - width) / 2;
            const float y = row == 0 ? cell.top + pad
                            : row == 2 ? cell.bottom - pad - height
                                       : (cell.top + cell.bottom - height) / 2;
            const D2D1_RECT_F banner{x, y, x + width, y + height};
            const float round = height / 2;
            const float hover = lit(i);
            brush->SetColor(value == i ? Accent(opacity)
                                       : Fg((0.2f + 0.3f * hover) * opacity));
            target->FillRoundedRectangle({banner, round, round}, brush);
        }
        // The chosen point's name under the screen.
        if (value >= 1 && value <= 9) {
            const std::wstring name = ChoiceOption(id, value);
            brush->SetColor(Fg(0.75f * opacity));
            target->DrawText(name.c_str(), (UINT32)name.size(),
                             m_linkFormat.get(),
                             {screen.left - std::round(20 * s), screen.bottom,
                              screen.right + std::round(20 * s),
                              screen.bottom + std::round(26 * s)},
                             brush);
        }
        return;
    }
    for (size_t i = 0; i < segments.size(); i++) {
        const D2D1_RECT_F& rect = segments[i];
        const bool chosen = value == (int)i;
        card(rect, chosen, lit((int)i));
        // The drawing over the name: a little screen.
        const float label = std::round(24 * s);
        const float pictureBottom = rect.bottom - label;
        const float w = std::round(56 * s);
        const float h = std::round(36 * s);
        const float cx = (rect.left + rect.right) / 2;
        const float cy = (rect.top + pictureBottom) / 2 + std::round(3 * s);
        const D2D1_RECT_F screen{cx - w / 2, cy - h / 2, cx + w / 2,
                                 cy + h / 2};
        const D2D1_COLOR_F ink = chosen ? Accent(opacity) : Fg(0.7f * opacity);
        const float thick = std::round(6 * s);
        if (id == kChoiceBannerCorners) {
            // A banner with those corners.
            const float radius = i == 0   ? std::round(10 * s)
                                 : i == 1 ? std::round(5 * s)
                                          : 0.0f;
            const D2D1_RECT_F banner{screen.left, cy - std::round(12 * s),
                                     screen.right, cy + std::round(12 * s)};
            brush->SetColor(ink);
            target->FillRoundedRectangle({banner, radius, radius}, brush);
        } else {
            brush->SetColor(Fg(0.3f * opacity));
            target->DrawRectangle(screen, brush, std::max(1.0f, s));
            if (id == kChoiceBarSide) {
                // The bar along its edge.
                const D2D1_RECT_F bar =
                    i == 0   ? D2D1_RECT_F{screen.left, screen.top,
                                         screen.right, screen.top + thick}
                    : i == 1 ? D2D1_RECT_F{screen.left, screen.top,
                                           screen.left + thick, screen.bottom}
                             : D2D1_RECT_F{screen.right - thick, screen.top,
                                           screen.right, screen.bottom};
                brush->SetColor(ink);
                target->FillRectangle(bar, brush);
            } else if (id == kChoiceSetupStyle) {
                // The pill floating under the top edge, the pill joined to
                // it, or the bar along it.
                const float pill = std::round(9 * s);
                const float half = std::round(w * 0.3f);
                const D2D1_RECT_F shape =
                    i == 0   ? D2D1_RECT_F{cx - half, screen.top + thick,
                                         cx + half, screen.top + thick + pill}
                    : i == 1 ? D2D1_RECT_F{cx - half, screen.top - pill,
                                           cx + half, screen.top + pill}
                             : D2D1_RECT_F{screen.left, screen.top,
                                           screen.right, screen.top + thick};
                const float radius = i == 2 ? 0.0f : pill / 2;
                target->PushAxisAlignedClip(screen,
                                            D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                brush->SetColor(ink);
                target->FillRoundedRectangle({shape, radius, radius}, brush);
                target->PopAxisAlignedClip();
            } else {
                // The bar at the top, and the screen under it with the
                // corners rounded where they meet (the bar's color in them).
                brush->SetColor(ink);
                target->FillRectangle(screen, brush);
                const float radius = std::round(4 * s) * (float)i;
                brush->SetColor(Bg(1));
                target->FillRoundedRectangle(
                    {{screen.left, screen.top + thick, screen.right,
                      screen.bottom + radius},
                     radius,
                     radius},
                    brush);
                brush->SetColor(Fg(0.3f * opacity));
                target->DrawRectangle(screen, brush, std::max(1.0f, s));
            }
        }
        const std::wstring name = ChoiceOption(id, (int)i);
        brush->SetColor(Fg((chosen ? 0.95f : 0.7f) * opacity));
        DrawMarquee(target, brush, name, m_linkFormat.get(),
                    {rect.left + std::round(6 * s), pictureBottom,
                     rect.right - std::round(6 * s),
                     rect.bottom - std::round(2 * s)},
                    false);
    }
}

void ControlPanel::LayoutSettings() {
    if (!m_toolsLooked) {
        m_toolsLooked = true;
        LookForKomorebi();
        // (Windows' temperature, found out on a thread of its own.)
        if (g_cpuTempFound == -1 && !g_cpuTempProbing.exchange(true) &&
            !StartWorker(CpuTempProbeProc, nullptr)) {
            g_cpuTempProbing = false;
        }
    }
    {
        m_settings.clear();
        static const SettingSpec kSpecs[] = {
            // The setup assistant's page: its text, then its own choices
            // (the other tabs' options it shows come after them, see
            // SetupShows).
            {(int)SettingKind::Setup, 0, kSectionSetup},
            {(int)SettingKind::Choice, kChoiceSetupStyle, kSectionSetup},
            {(int)SettingKind::Choice, kChoiceSetupItems, kSectionSetup},
            {(int)SettingKind::Choice, kChoiceSetupHide, kSectionSetup},
            {(int)SettingKind::Choice, kChoiceSetupTheme, kSectionSetup},
            {(int)SettingKind::Label, 0, kSectionProfiles},
            {(int)SettingKind::Profiles, 0, kSectionProfiles},
            {(int)SettingKind::Label, 0, kSectionBackup},
            {(int)SettingKind::Choice, kChoiceBackup, kSectionBackup},
            {(int)SettingKind::Label, 0, kSectionLanguage},
            {(int)SettingKind::Choice, kChoiceLanguage, kSectionLanguage},
            {(int)SettingKind::Choice, kChoiceTranslate, kSectionLanguage},
            {(int)SettingKind::Label, 0, kSectionStyle},
            {(int)SettingKind::Style, 0, kSectionStyle},
            {(int)SettingKind::Choice, kChoiceNotches, kSectionStyle},
            {(int)SettingKind::Choice, kChoiceNotchOpen, kSectionStyle},
            {(int)SettingKind::Size, 6, kSectionStyle},
            {(int)SettingKind::Pref, (int)IslandPref::NotchEach, kSectionStyle},
            {(int)SettingKind::Pref, (int)IslandPref::NotchHideEmpty,
             kSectionStyle},
            {(int)SettingKind::Pref, (int)IslandPref::FreeDrag, kSectionStyle},
            {(int)SettingKind::Pref, (int)IslandPref::OrderDrag, kSectionStyle},
            {(int)SettingKind::Pref, (int)IslandPref::VerticalSides,
             kSectionStyle},
            {(int)SettingKind::Label, 0, kSectionPlace},
            {(int)SettingKind::Place, 0, kSectionPlace},
            {(int)SettingKind::AppPlaces, 0, kSectionPlace},
            {(int)SettingKind::Size, 1, kSectionPlace},
            {(int)SettingKind::Label, 0, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::AutoHide, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::BarAutoHide,
             kSectionHide},
            {(int)SettingKind::Choice, kChoiceHideWhen, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::HideClock, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::HideClockEdge,
             kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::TimerLine, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::MusicLine, kSectionHide},
            {(int)SettingKind::Size, 5, kSectionHide},
            {(int)SettingKind::Size, 8, kSectionHide},
            {(int)SettingKind::Choice, kChoiceLineFade, kSectionHide},
            {(int)SettingKind::Choice, kChoiceLineClick, kSectionHide},
            {(int)SettingKind::Size, 9, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::ZoneAsPill, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::OverFullscreen,
             kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::MinimizeButton,
             kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::ArrowPins, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::MinimizeKey,
             kSectionHide},
            {(int)SettingKind::Shortcut, 0, kSectionHide},
            {(int)SettingKind::Pref, (int)IslandPref::ClickThroughKey,
             kSectionHide},
            {(int)SettingKind::Shortcut, 1, kSectionHide},
            {(int)SettingKind::Label, 0, kSectionColors},
            {(int)SettingKind::Theme, 0, kSectionColors},
            {(int)SettingKind::Choice, kChoiceViceColors, kSectionColors},
            {(int)SettingKind::Pref, (int)IslandPref::ViceFlow, kSectionColors},
            {(int)SettingKind::Pref, (int)IslandPref::ViceBlack,
             kSectionColors},
            {(int)SettingKind::Pref, (int)IslandPref::ViceOwnBack,
             kSectionColors},
            {(int)SettingKind::Pref, (int)IslandPref::VicePause,
             kSectionColors},
            {(int)SettingKind::Size, kSliderViceSpeed, kSectionColors},
            {(int)SettingKind::Size, kSliderViceStrength, kSectionColors},
            {(int)SettingKind::Choice, kChoiceColors, kSectionColors},
            {(int)SettingKind::Pref, (int)IslandPref::WindowColor,
             kSectionColors},
            {(int)SettingKind::Size, 4, kSectionColors},
            {(int)SettingKind::Label, 0, kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::LiquidGlass,
             kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::GlassTranslucent,
             kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::GlassLight,
             kSectionGlass},
            {(int)SettingKind::Size, 16, kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::Frosted, kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::BarClear, kSectionGlass},
            {(int)SettingKind::Pref, (int)IslandPref::BarClearDesktop,
             kSectionGlass},
            {(int)SettingKind::Label, 0, kSectionShape},
            {(int)SettingKind::Size, 12, kSectionShape},
            {(int)SettingKind::Size, 13, kSectionShape},
            {(int)SettingKind::Size, 14, kSectionShape},
            {(int)SettingKind::Size, 15, kSectionShape},
            {(int)SettingKind::Label, 0, kSectionLook},
            {(int)SettingKind::Size, 0, kSectionLook},
            {(int)SettingKind::Size, 7, kSectionLook},
            {(int)SettingKind::Size, 19, kSectionLook},
            {(int)SettingKind::Choice, kChoiceTextFont, kSectionLook},
            {(int)SettingKind::Choice, kChoiceClockFont, kSectionLook},
            {(int)SettingKind::Size, 10, kSectionLook},
            {(int)SettingKind::Pref, (int)IslandPref::PanelsFollow,
             kSectionLook},
            {(int)SettingKind::Label, 0, kSectionBar},
            {(int)SettingKind::Choice, kChoiceBarSide, kSectionBar},
            {(int)SettingKind::Choice, kChoiceBarInnerCorners, kSectionBar},
            {(int)SettingKind::Choice, kChoiceBarAlign, kSectionBar},
            {(int)SettingKind::Pref, (int)IslandPref::BarCorners, kSectionBar},
            {(int)SettingKind::Pref, (int)IslandPref::BarFixedSides,
             kSectionBar},
            {(int)SettingKind::Label, 0, kSectionDetails},
            {(int)SettingKind::Pref, (int)IslandPref::Tips, kSectionDetails},
            {(int)SettingKind::Pref, (int)IslandPref::HoverHighlight,
             kSectionDetails},
            {(int)SettingKind::Pref, (int)IslandPref::HoverOpen,
             kSectionDetails},
            {(int)SettingKind::Label, 0, kSectionIcons},
            {(int)SettingKind::Choice, kChoiceIconPack, kSectionIcons},
            {(int)SettingKind::Choice, kChoiceIconColors, kSectionIcons},
            {(int)SettingKind::Choice, kChoiceIconFolder, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Status, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Media, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Controls, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Pill, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Buttons, kSectionIcons},
            {(int)SettingKind::Icons, (int)IconGroup::Other, kSectionIcons},
            {(int)SettingKind::Label, 0, kSectionAnimations},
            {(int)SettingKind::Pref, (int)IslandPref::Animations,
             kSectionAnimations},
            {(int)SettingKind::Choice, kChoiceAnimationLevel,
             kSectionAnimations},
            {(int)SettingKind::Size, 2, kSectionAnimations},
            {(int)SettingKind::Choice, kChoiceFrameRate, kSectionAnimations},
            {(int)SettingKind::Pref, (int)IslandPref::Eyes, kSectionAnimations},
            {(int)SettingKind::Choice, kChoiceEyeTheme, kSectionAnimations},
            {(int)SettingKind::Choice, kChoiceEyeShape, kSectionAnimations},
            {(int)SettingKind::Label, 0, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Network, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Volume, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::VolumePercent,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Battery, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::BatteryPercent,
             kSectionSystem},
            {(int)SettingKind::Choice, kChoiceBatteryChargeColor,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Brightness,
             kSectionSystem},
            {(int)SettingKind::Choice, kChoiceBrightnessStep, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Microphone,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Privacy, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::InputMethod,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::ThemeButton,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Power, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerSleep,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerHibernate,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerRestart,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerShutDown,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerLock,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerSignOut,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::PowerConfirm,
             kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::Bell, kSectionSystem},
            {(int)SettingKind::Pref, (int)IslandPref::BellWindows,
             kSectionSystem},
            {(int)SettingKind::Label, 0, kSectionFill},
            {(int)SettingKind::Pref, (int)IslandPref::DownloadFill,
             kSectionFill},
            {(int)SettingKind::Pref, (int)IslandPref::DownloadStalled,
             kSectionFill},
            {(int)SettingKind::Choice, kChoiceFillColor, kSectionFill},
            {(int)SettingKind::Choice, kChoiceFillCopyColor, kSectionFill},
            {(int)SettingKind::Pref, (int)IslandPref::ChargeFill, kSectionFill},
            {(int)SettingKind::Choice, kChoiceBatteryRing, kSectionFill},
            {(int)SettingKind::Choice, kChoiceFillChargeColor, kSectionFill},
            {(int)SettingKind::Choice, kChoiceFillStyle, kSectionFill},
            {(int)SettingKind::Label, 0, kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::Desktops,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::FocusedApp,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::FocusedTitle,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::Folders, kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::FolderThumbnails,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::Shelf, kSectionDesktop},
            {(int)SettingKind::Choice, kChoiceShelfLimit, kSectionDesktop},
            {(int)SettingKind::Choice, kChoiceFolderDrag, kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::Wallpaper,
             kSectionDesktop},
            {(int)SettingKind::Choice, kChoiceWallpaper, kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::UsbDrives,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::UsbNotify,
             kSectionDesktop},
            {(int)SettingKind::Pref, (int)IslandPref::RecycleBin,
             kSectionDesktop},
            {(int)SettingKind::Choice, kChoiceRecycleMinSize, kSectionDesktop},
            {(int)SettingKind::Label, 0, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Notes, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Tasks, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::TaskDates, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Shortcuts, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Weather, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::WeatherCards,
             kSectionTools},
            {(int)SettingKind::Choice, kChoiceWeatherUnit, kSectionTools},
            {(int)SettingKind::Choice, kChoiceWeatherIcons, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Updates, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Profiles, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageCpu, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageCpuTemp,
             kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageRam, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageVram, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageGpu, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::UsageGpuTemp,
             kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::NetSpeed, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Timer, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::TimerFill, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::TimerFillOnly,
             kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::AiUsage, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::AiClaude, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::AiCodex, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::AiCustom, kSectionTools},
            {(int)SettingKind::Choice, kChoiceAiPillLimit, kSectionTools},
            {(int)SettingKind::Choice, kChoiceAiPillShows, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Commands, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::Launcher, kSectionTools},
            {(int)SettingKind::Pref, (int)IslandPref::LauncherKey,
             kSectionTools},
            {(int)SettingKind::Shortcut, 2, kSectionTools},
            {(int)SettingKind::Label, 0, kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionPages,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionNetwork,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionBluetooth,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionNightLight,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionHotspot,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionAirplane,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionProject,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionCast,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionCaptions,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionAccessibility,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionScreenshot,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionLock,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionEmoji,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionClipboard,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionTaskManager,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionCalculator,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionExplorer,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionShowDesktop,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionOnScreenKeyboard,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionTouchKeyboard,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionWindowsSettings,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionStartMenuKeys,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ActionKomorebi,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::KomorebiWhkd,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::KomorebiMasir,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::KomorebiLayout,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::KomorebiHideEmpty,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::GlazeHideEmpty,
             kSectionActions},
            {(int)SettingKind::Pref, (int)IslandPref::ExternalBrightness,
             kSectionActions},
            {(int)SettingKind::Label, 0, kSectionTray},
            {(int)SettingKind::Pref, (int)IslandPref::Tray, kSectionTray},
            {(int)SettingKind::Choice, kChoiceTrayStyle, kSectionTray},
            {(int)SettingKind::Pref, (int)IslandPref::TrayOpen, kSectionTray},
            {(int)SettingKind::Size, 3, kSectionTray},
            {(int)SettingKind::Size, 17, kSectionTray},
            {(int)SettingKind::Label, 0, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::Media, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaAlways,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaButtons,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaPlayOnly,
             kSectionMedia},
            {(int)SettingKind::Size, kSliderMediaButtons, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaTitle,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaCoverOnly,
             kSectionMedia},
            {(int)SettingKind::Size, 11, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaMarquee,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaWheel,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaWheelReverse,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::SongNotice,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::VlcTitle, kSectionMedia},
            {(int)SettingKind::Choice, kChoiceMediaStyle, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaTotalTime,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaTimesAlways,
             kSectionMedia},
            {(int)SettingKind::Size, kSliderMediaPanel, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaPanelVolume,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::MediaPanelPillSwitches,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::Visualizer,
             kSectionMedia},
            {(int)SettingKind::Size, 18, kSectionMedia},
            {(int)SettingKind::Size, 20, kSectionMedia},
            {(int)SettingKind::Size, 21, kSectionMedia},
            {(int)SettingKind::Size, 22, kSectionMedia},
            {(int)SettingKind::LyricsApps, 1, kSectionMedia},
            {(int)SettingKind::Choice, kChoiceVisualizerColor, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::VisualizerSmooth,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::Lyrics, kSectionMedia},
            {(int)SettingKind::Choice, kChoiceLyricsSize, kSectionMedia},
            {(int)SettingKind::Choice, kChoiceLyricsWidth, kSectionMedia},
            {(int)SettingKind::Choice, kChoiceLyricsColor, kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::LyricsInTitle,
             kSectionMedia},
            {(int)SettingKind::Pref, (int)IslandPref::LyricsIcon,
             kSectionMedia},
            {(int)SettingKind::LyricsApps, 0, kSectionMedia},
            {(int)SettingKind::Label, 0, kSectionClock},
            // (The items' order is the preview over the tabs, not a row.)
            {(int)SettingKind::Order, 0, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::Clock, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::ClockCenter,
             kSectionClock},
            {(int)SettingKind::Choice, kChoiceClockFormat, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::ClockSeconds,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::ClockWeekday,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::WeekdayFull,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::ClockDate, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::ClockYear, kSectionClock},
            {(int)SettingKind::Choice, kChoiceDateOrder, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::MonthNumber,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::Holidays, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CalendarEvents,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CalendarTasks,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CalendarBigDay,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::WorldClocks,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::WorldClocksInClock,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::Countdown, kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CountdownEvents,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CountdownAlarms,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CountdownTimer,
             kSectionClock},
            {(int)SettingKind::Pref, (int)IslandPref::CountdownPomodoro,
             kSectionClock},
            {(int)SettingKind::Label, 0, kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::OwnNotifications,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::DndSilent,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::ShortcutNotifications,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::ShortcutControl,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::FoldApps,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::NotificationApps,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::GroupApps,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::CopyCodes,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::Clipboard,
             kSectionNotifications},
            {(int)SettingKind::Pref, (int)IslandPref::ScreenshotFolder,
             kSectionNotifications},
            {(int)SettingKind::Label, 0, kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::Banner, kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::BannerMinimized,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::BannerMarquee,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::BannerClickOutside,
             kSectionBanners},
            {(int)SettingKind::Choice, kChoiceBannerSize, kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::BannerApart,
             kSectionBanners},
            {(int)SettingKind::Choice, kChoiceBannerWidth, kSectionBanners},
            {(int)SettingKind::Choice, kChoiceBannerCorners, kSectionBanners},
            {(int)SettingKind::Choice, kChoiceBannerPlace, kSectionBanners},
            {(int)SettingKind::Choice, kChoiceBannerTime, kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::HideWindowsBanners,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::WebPictures,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::CapsLock,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NumLock, kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::StatusNotices,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeCharger,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeLowBattery,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeBluetooth,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeBluetoothLow,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeDnd,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::NoticeDesktop,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::LiveActivities,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::ActivityNotices,
             kSectionBanners},
            {(int)SettingKind::Pref, (int)IslandPref::ActivityCards,
             kSectionBanners},
            {(int)SettingKind::Label, 0, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::Pet, kSectionPet},
            {(int)SettingKind::Size, kSliderPetSize, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetLine, kSectionPet},
            {(int)SettingKind::Size, kSliderPetRoom, kSectionPet},
            {(int)SettingKind::Size, kSliderPetLineShift, kSectionPet},
            {(int)SettingKind::PetName, 0, kSectionPet},
            {(int)SettingKind::Choice, kChoicePetColor, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetMoodColor,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetFollow, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetDance, kSectionPet},
            {(int)SettingKind::LyricsApps, 2, kSectionPet},
            {(int)SettingKind::Choice, kChoicePetPersonality, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReacts, kSectionPet},
            {(int)SettingKind::Size, kSliderPetBusy, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactAll, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactNotify,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactFiles,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactDownload,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactScreenshot,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactVolume,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactUsb, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactCharger,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactWifiDown,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactWifiUp,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactSong,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactPomodoro,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetReactReminder,
             kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetLeak, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetGlow, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetCare, kSectionPet},
            {(int)SettingKind::Choice, kChoicePetCarePace, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetAskPlay, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetGames, kSectionPet},
            {(int)SettingKind::Pref, (int)IslandPref::PetSounds, kSectionPet},
            {(int)SettingKind::Size, kSliderPetSoundVolume, kSectionPet},
            {(int)SettingKind::PetSounds, 0, kSectionPet},
            {(int)SettingKind::Label, 0, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessEyes, kSectionToothless},
            {(int)SettingKind::Choice, kChoiceToothlessEyeTheme, kSectionToothless},
            {(int)SettingKind::Choice, kChoiceToothlessBody, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPet, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetEyes,
             kSectionToothless},
            {(int)SettingKind::Size, kSliderToothlessPetSize, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::PetLine, kSectionToothless},
            {(int)SettingKind::Size, kSliderToothlessPetRoom, kSectionToothless},
            {(int)SettingKind::Size, kSliderToothlessPetLineShift, kSectionToothless},
            {(int)SettingKind::PetName, 1, kSectionToothless},
            {(int)SettingKind::Choice, kChoiceToothlessPetColor, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetMoodColor,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetFollow,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetDance,
             kSectionToothless},
            {(int)SettingKind::LyricsApps, 3, kSectionToothless},
            {(int)SettingKind::Choice, kChoiceToothlessPetPersonality, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReacts,
             kSectionToothless},
            {(int)SettingKind::Size, kSliderToothlessPetBusy, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactAll,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactNotify,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactFiles,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactDownload,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactScreenshot,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactVolume,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactUsb,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactCharger,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactWifiDown,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactWifiUp,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactSong,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactPomodoro,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetReactReminder,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetLeak,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetGlow,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetCare,
             kSectionToothless},
            {(int)SettingKind::Choice, kChoiceToothlessPetCarePace, kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetAskPlay,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetGames,
             kSectionToothless},
            {(int)SettingKind::Pref, (int)IslandPref::ToothlessPetSounds,
             kSectionToothless},
            {(int)SettingKind::Size, kSliderToothlessPetSoundVolume, kSectionToothless},
            {(int)SettingKind::PetSounds, 0, kSectionToothless},
            {(int)SettingKind::Label, 0, kSectionMonitors},
            {(int)SettingKind::Monitors, 0, kSectionMonitors},
            {(int)SettingKind::Dock, 0, kSectionDock},
            {(int)SettingKind::About, 0, kSectionAbout},
            {(int)SettingKind::About, 4, kSectionAbout},
            {(int)SettingKind::About, 1, kSectionAbout},
            {(int)SettingKind::About, 2, kSectionAbout},
            {(int)SettingKind::About, 3, kSectionAbout},
            {(int)SettingKind::Pref, (int)IslandPref::WhatsNewNotice,
             kSectionWhatsNew},
            {(int)SettingKind::Choice, kChoiceNotesLanguage, kSectionWhatsNew},
            // (A card for each version of kReleaseNotes and a last one for
            // the earlier versions, see the assert after this list.)
            {(int)SettingKind::WhatsNew, 0, kSectionWhatsNew},
            {(int)SettingKind::WhatsNew, 1, kSectionWhatsNew},
            {(int)SettingKind::WhatsNew, 2, kSectionWhatsNew},
            {(int)SettingKind::Logs, 0, kSectionLogs},
            {(int)SettingKind::Logs, 1, kSectionLogs},
        };
        static_assert(kReleaseNotesCount == 2,
                      "a What's new card above for each version");
        for (const auto& spec : kSpecs) {
            m_settings.push_back(
                {(SettingKind)spec.kind, spec.value, spec.section});
        }
    }

    LayoutSettingsWindow();
}

void ControlPanel::PlaceSettingParts(SettingEntry& entry,
                                     const D2D1_RECT_F& rect,
                                     float column) {
    const float s = m_scale;
    const float top = rect.top;
    const float height = rect.bottom - rect.top;
    entry.rect = rect;
    const bool under = entry.kind == SettingKind::Size ||
                       (entry.kind == SettingKind::Choice &&
                        !ChoiceBeside(entry.value) &&
                        entry.value != kChoiceBannerPlace) ||
                       entry.kind == SettingKind::LyricsApps ||
                       entry.kind == SettingKind::PetSounds ||
                       entry.kind == SettingKind::Icons;
    entry.head = under ? SettingNameHeight(entry, column) : 0;
    // A selector's or a slider's row, under its name.
    const float controlTop = top + entry.head;
    const float controlBottom = rect.bottom - std::round(6 * s);
    // The parts of the rows that have some.
    switch (entry.kind) {
        case SettingKind::Label:
            if (entry.section == kSectionProfiles &&
                g_profiles.size() < kMaxProfiles) {
                const float add = std::round(22 * s);
                const float addTop = top + (height - add) / 2;
                m_profileAdd = {rect.right - std::round(4 * s) - add,
                                addTop, rect.right - std::round(4 * s),
                                addTop + add};
            }
            break;
        case SettingKind::Style: {
            // Its three choices at the right, in the card's middle, each
            // with its drawing (see DrawShapeSketch).
            m_styleRow = rect;
            const float segment = std::min(
                std::round(112 * s),
                std::floor((rect.right - rect.left - std::round(60 * s)) /
                           3));
            const float tall = std::round(34 * s);
            const float right = rect.right - std::round(8 * s);
            const float left = right - segment * 3;
            const float middleTop =
                std::round((rect.top + rect.bottom - tall) / 2);
            for (int i = 0; i < 3; i++) {
                m_styleSegments[i] = {left + segment * i, middleTop,
                                      left + segment * (i + 1),
                                      middleTop + tall};
            }
            break;
        }
        case SettingKind::Theme: {
            // Its list's field at the card's right, in its middle (see
            // DropdownChoice, kChoiceTheme).
            m_themeRow = rect;
            m_choiceRow[kChoiceTheme] = rect;
            const float width =
                std::min(ChoiceBesideWidth(kChoiceTheme),
                         rect.right - rect.left - std::round(60 * s));
            const float tall = std::round(32 * s);
            const float right = rect.right - std::round(8 * s);
            const float fieldTop =
                std::round((rect.top + rect.bottom - tall) / 2);
            m_choiceSegments[kChoiceTheme] = {
                {right - width, fieldTop, right, fieldTop + tall}};
            break;
        }
        case SettingKind::Size: {
            // The slider in the middle, its "restore" at the right.
            const int slider = entry.value;
            m_sizeRow[slider] = rect;
            const float reset = std::round(28 * s);
            const float middle = (controlTop + controlBottom) / 2;
            m_sizeReset[slider] = {rect.right - std::round(2 * s) - reset,
                                   middle - reset / 2,
                                   rect.right - std::round(2 * s),
                                   middle + reset / 2};
            m_sizeSlider[slider] = {
                rect.left + reset + std::round(12 * s), controlTop,
                m_sizeReset[slider].left - std::round(10 * s),
                controlBottom};
            break;
        }
        case SettingKind::Place: {
            m_placeRow = rect;
            const float gridWidth = std::round(54 * s);
            const float gridHeight = std::round(32 * s);
            m_placeGrid = {rect.right - std::round(6 * s) - gridWidth,
                           top + (height - gridHeight) / 2,
                           rect.right - std::round(6 * s),
                           top + (height + gridHeight) / 2};
            break;
        }
        case SettingKind::AppPlaces:
            m_appPlacesRow = rect;
            break;
        case SettingKind::Icons: {
            // (This group's cells made again; the other groups' kept.)
            std::erase_if(m_iconCells, [&](const IconCell& cell) {
                return (int)kIcons[cell.icon].group == entry.value;
            });
            const float cellHeight = std::round(kIconCellHeight * s);
            const float gap = std::round(kIconCellGap * s);
            const size_t columns = IconCellColumns(column, s);
            const float left = rect.left + std::round(4 * s);
            const float cellWidth = std::floor(
                (rect.right - std::round(4 * s) - left -
                 gap * (float)(columns - 1)) /
                (float)columns);
            const float reset = std::round(18 * s);
            size_t i = 0;
            for (size_t index = 0; index < std::size(kIcons); index++) {
                if ((int)kIcons[index].group != entry.value) {
                    continue;
                }
                const float cellLeft =
                    left + (cellWidth + gap) * (float)(i % columns);
                const float cellTop =
                    controlTop + (cellHeight + gap) * (float)(i / columns);
                const D2D1_RECT_F cell{cellLeft, cellTop,
                                       cellLeft + cellWidth,
                                       cellTop + cellHeight};
                m_iconCells.push_back(
                    {(int)index, cell,
                     {cell.right - reset - std::round(3 * s),
                      cell.top + std::round(3 * s),
                      cell.right - std::round(3 * s),
                      cell.top + std::round(3 * s) + reset},
                     {cell.left + std::round(3 * s),
                      cell.top + std::round(3 * s),
                      cell.left + std::round(3 * s) + reset,
                      cell.top + std::round(3 * s) + reset}});
                i++;
            }
            break;
        }
        case SettingKind::LyricsApps: {
            const float card = std::round(kLyricsAppCard * s);
            const float gap = std::round(6 * s);
            const size_t columns = LyricsAppsColumns(column, s);
            const float left = rect.left + std::round(4 * s);
            const float cardWidth = std::floor(
                (rect.right - std::round(4 * s) - left -
                 gap * (float)(columns - 1)) /
                (float)columns);
            auto& chips = AppChips(entry.value);
            chips.clear();
            for (size_t i = 0; i < AppSwitchesOf(entry.value).size(); i++) {
                const float cardLeft =
                    left + (cardWidth + gap) * (float)(i % columns);
                const float cardTop =
                    controlTop + (card + gap) * (float)(i / columns);
                chips.push_back(
                    {cardLeft, cardTop, cardLeft + cardWidth, cardTop + card});
            }
            PrepareLyricsAppIcons();
            break;
        }
        case SettingKind::PetSounds: {
            // The cards (up to four on a line): the name and the switch on
            // the first line; the source's three icons, what it is and the
            // play button on the second.
            const float card = std::round(kPetSoundCard * s);
            const float gap = std::round(6 * s);
            const size_t columns = PetSoundsColumns(column, s);
            const float left = rect.left + std::round(4 * s);
            const float cardWidth = std::floor(
                (rect.right - std::round(4 * s) - left -
                 gap * (float)(columns - 1)) /
                (float)columns);
            const float inset = std::round(10 * s);
            for (int i = 0; i < kPetSounds; i++) {
                const float cardLeft =
                    left + (cardWidth + gap) * (float)(i % (int)columns);
                const float cardTop =
                    controlTop + (card + gap) * (float)(i / (int)columns);
                const D2D1_RECT_F box{cardLeft, cardTop, cardLeft + cardWidth,
                                      cardTop + card};
                const float middle = cardTop + std::round(15 * s);
                const float lower = cardTop + std::round(35 * s);
                m_petSoundCards[i] = box;
                m_petSoundSwitches[i] = {
                    box.right - inset - std::round(32 * s),
                    middle - std::round(9 * s), box.right - inset,
                    middle + std::round(9 * s)};
                m_petSoundPlays[i] = {box.right - inset - std::round(22 * s),
                                      lower - std::round(11 * s),
                                      box.right - inset,
                                      lower + std::round(11 * s)};
                const float icon = std::round(26 * s);
                m_petSoundSources[i] = {
                    box.left + inset - std::round(2 * s),
                    lower - std::round(11 * s),
                    box.left + inset - std::round(2 * s) +
                        icon * kPetSoundChoices,
                    lower + std::round(11 * s)};
                for (int k = 0; k < kPetSoundChoices; k++) {
                    const float l = m_petSoundSources[i].left + icon * k;
                    m_petSoundChoices[i][k] = {l, m_petSoundSources[i].top,
                                               l + icon,
                                               m_petSoundSources[i].bottom};
                }
                m_petSoundCaptions[i] = {
                    m_petSoundSources[i].right + std::round(6 * s),
                    m_petSoundSources[i].top,
                    m_petSoundPlays[i].left - std::round(6 * s),
                    m_petSoundSources[i].bottom};
            }
            break;
        }
        case SettingKind::Monitors:
            LayoutMonitors(rect);
            break;
        case SettingKind::Profiles: {
            const float chip = std::round(32 * s);
            const float gap = std::round(6 * s);
            const float chipWidth =
                std::floor((rect.right - rect.left - gap * 2) / 3);
            // On another island than the main one: its monitor's
            // profile, or the main island's settings (the last chip).
            const bool monitor = g_island && !g_island->HasMainSettings();
            const size_t count = g_profiles.size();
            const size_t chips = count + (monitor ? 1 : 0);
            m_profileChips.clear();
            m_profilePencils.clear();
            float chipsBottom = top + std::round(4 * s);
            for (size_t i = 0; i < chips; i++) {
                const float left =
                    rect.left + (chipWidth + gap) * (float)(i % 3);
                const float chipTop =
                    top + std::round(4 * s) + (chip + gap) * (float)(i / 3);
                const D2D1_RECT_F chipRect{left, chipTop, left + chipWidth,
                                           chipTop + chip};
                m_profileChips.push_back(chipRect);
                if (i < count) {
                    m_profilePencils.push_back({chipRect.right - chip,
                                                chipRect.top,
                                                chipRect.right,
                                                chipRect.bottom});
                }
                chipsBottom = chipTop + chip + gap;
            }
            m_profileNameField = m_profileUpdate = m_profileDelete =
                m_profileDone = {};
            if (m_profileEdit >= 0) {
                const float field = std::round(34 * s);
                m_profileNameField = {rect.left, chipsBottom, rect.right,
                                      chipsBottom + field};
                const float buttonsTop = chipsBottom + field + gap;
                const float third =
                    std::floor((rect.right - rect.left - gap * 2) / 3);
                m_profileUpdate = {rect.left, buttonsTop,
                                   rect.left + third, buttonsTop + field};
                m_profileDelete = {rect.left + third + gap, buttonsTop,
                                   rect.left + third * 2 + gap,
                                   buttonsTop + field};
                m_profileDone = {rect.right - third, buttonsTop,
                                 rect.right, buttonsTop + field};
            }
            m_profileStyleChips.clear();
            m_profileAppChips.clear();
            m_profileApps.clear();
            m_profileAddApp.clear();
            m_profileAppAdd = m_profileKeep[0] = m_profileKeep[1] = {};
            if (m_profileEdit >= 0 && !monitor) {
                // A line of styles, its apps (and the one to add) three on
                // a line, and staying after its app or not.
                const float third =
                    std::floor((rect.right - rect.left - gap * 2) / 3);
                float y = m_profileDone.bottom + gap;
                for (int i = 0; i < 3; i++) {
                    const float left = rect.left + (third + gap) * (float)i;
                    m_profileStyleChips.push_back(
                        {left, y, left + third, y + chip});
                }
                y += chip + gap;
                m_profileApps = AutoProfileApps(m_profileEdit);
                m_profileAddApp = AutoProfileAppToAdd(m_profileEdit);
                const size_t count =
                    m_profileApps.size() + (m_profileAddApp.empty() ? 0 : 1);
                for (size_t i = 0; i < count; i++) {
                    const float left =
                        rect.left + (third + gap) * (float)(i % 3);
                    const float chipTop = y + (chip + gap) * (float)(i / 3);
                    const D2D1_RECT_F chipRect{left, chipTop, left + third,
                                               chipTop + chip};
                    if (i < m_profileApps.size()) {
                        m_profileAppChips.push_back(chipRect);
                    } else {
                        m_profileAppAdd = chipRect;
                    }
                }
                y += (chip + gap) * (float)ProfileAppRows();
                const float half =
                    std::floor((rect.right - rect.left - gap) / 2);
                m_profileKeep[0] = {rect.left, y, rect.left + half, y + chip};
                m_profileKeep[1] = {rect.right - half, y, rect.right,
                                    y + chip};
            }
            break;
        }
        case SettingKind::Choice: {
            // Segments in the middle, each as wide as its names need (in
            // rows when they don't fit one, see FitChoice); pictures for
            // the places and shapes; a list's field (see DropdownChoice).
            const int id = entry.value;
            const int count = ChoiceCount(id);
            m_choiceRow[id] = rect;
            m_choiceSegments[id].clear();
            if (id == kChoiceBannerPlace || PictureChoice(id)) {
                PlaceChoicePictures(id, rect, controlTop, controlBottom);
                break;
            }
            // Beside its name (see ChoiceBeside): a list's field, or the
            // buttons side by side, at the card's right, in its middle;
            // which icon packs are on the disk looked at again when they
            // changed (their bins in the list).
            if (ChoiceBeside(id)) {
                const float width = std::min(
                    ChoiceBesideWidth(id),
                    rect.right - rect.left - std::round(60 * s));
                const float tall = std::round(32 * s);
                const float right = rect.right - std::round(8 * s);
                const float top =
                    std::round((rect.top + rect.bottom - tall) / 2);
                if (DropdownChoice(id)) {
                    m_choiceSegments[id].push_back(
                        {right - width, top, right, top + tall});
                } else {
                    const float segment = width / (float)std::max(1, count);
                    for (int i = 0; i < count; i++) {
                        m_choiceSegments[id].push_back(
                            {std::round(right - width + segment * i), top,
                             std::round(right - width + segment * (i + 1)),
                             top + tall});
                    }
                }
                if (id == kChoiceIconPack &&
                    m_iconPackDiskSeen != g_iconDiskChanges) {
                    m_iconPackDiskSeen = g_iconDiskChanges;
                    for (int i = 0; i < count; i++) {
                        m_iconPackOnDisk[i] = IconPackOnDisk(i);
                    }
                }
                break;
            }
            const ChoiceFit fit = FitChoice(id, rect.right - rect.left);
            const int rows = fit.rows;
            const int across = fit.across;
            const float segment = fit.segment;
            const float first = std::round((rect.left + rect.right) / 2 -
                                           segment * across / 2);
            const float rowGap = std::round(6 * s);
            const float rowHeight =
                (controlBottom - controlTop - rowGap * (rows - 1)) / rows;
            for (int i = 0; i < count; i++) {
                const float left = first + segment * (i % across);
                const float rowTop =
                    controlTop + (rowHeight + rowGap) * (float)(i / across);
                m_choiceSegments[id].push_back(
                    {left, rowTop, left + segment, rowTop + rowHeight});
            }
            break;
        }
        case SettingKind::Dock:
        case SettingKind::Logs: {
            // Its buttons at the right (not on the logs' text).
            if (entry.kind == SettingKind::Logs && entry.value == 1) {
                break;
            }
            const float button = std::round(30 * s);
            const float middle = (rect.top + rect.bottom) / 2;
            float right = rect.right - std::round(2 * s);
            const int buttons[2] = {
                entry.kind == SettingKind::Dock ? (int)kPageWindhawk
                                                : (int)kPageSaveLogs,
                entry.kind == SettingKind::Dock ? -1 : (int)kPageCopyLogs};
            for (int id : buttons) {
                if (id < 0) {
                    continue;
                }
                const float buttonWidth =
                    std::round((id == kPageWindhawk ? 140 : 110) * s);
                m_pageButtons.push_back({id,
                                         {right - buttonWidth,
                                          middle - button / 2, right,
                                          middle + button / 2}});
                right -= buttonWidth + std::round(8 * s);
            }
            break;
        }
        case SettingKind::PetName: {
            // The name's box at the right.
            const float middle = (rect.top + rect.bottom) / 2;
            const float box = std::round(30 * s);
            m_petNameField = {
                rect.right - std::round(192 * s), middle - box / 2,
                rect.right - std::round(2 * s), middle + box / 2};
            break;
        }
        case SettingKind::Shortcut: {
            // The keys' chip, its "restore" at the right (like a
            // slider's).
            const float reset = std::round(28 * s);
            const float middle = (rect.top + rect.bottom) / 2;
            D2D1_RECT_F& resetRect = m_shortcutResets[entry.value];
            resetRect = {rect.right - std::round(2 * s) - reset,
                         middle - reset / 2, rect.right - std::round(2 * s),
                         middle + reset / 2};
            const float chip = std::round(28 * s);
            m_shortcutChips[entry.value] = {
                resetRect.left - std::round(6 * s) - std::round(138 * s),
                middle - chip / 2, resetRect.left - std::round(6 * s),
                middle + chip / 2};
            break;
        }
        default:
            break;
    }
}

// The settings' window, like Windows' Settings: a side bar with the search
// box and the tabs (only their icons when the window is narrow, the search
// box over the page then; it scrolls when the window is short), and the tab
// shown at the right under its title: the island's preview (its items in
// their order, dragged to change it; not for the monitors and the pages
// about the mod), then its sections' titles and its options, each on a card
// with what it does under its name (and why it's dimmed, when it is), as
// wide as the window allows up to about 1100 DIPs. The setup assistant's
// tab shows its step, with its buttons under it.
void ControlPanel::LayoutSettingsWindow() {
    const float s = m_scale;
    RECT client{};
    GetClientRect(m_hwnd, &client);
    // (Under its title bar.)
    const float width = (float)std::max(client.right, 1L);
    const float height =
        (float)std::max(client.bottom - CaptionHeight(), 1L);
    m_size = {(LONG)width, (LONG)height};
    m_back = m_profileAdd = {};
    m_pageButtons.clear();
    // (Read as the page opens, not each time it's laid out: it copies the
    // kept lines and reads the registry.)
    if (m_settingsTab != kTabLogs) {
        m_logsShown.clear();
    } else if (m_logsShown.empty()) {
        m_logsShown = LogsText();
    }
    // The setup assistant from its first step as its tab shows, with every
    // option as it is then; left for another tab (or one of its links), it's
    // done, with what was chosen.
    if (m_settingsTab == kTabSetup && m_setup.from.empty()) {
        m_setup = {kSetupWelcome, g_activeProfile, IslandPrefValues()};
    } else if (m_settingsTab != kTabSetup && !m_setup.from.empty()) {
        EndSetup(false);
    }
    const float padding = std::round(16 * s);
    const float field = std::round(32 * s);
    m_navNarrow = width < std::round(900 * s);
    const float nav =
        m_navNarrow ? std::round(60 * s)
                    : std::clamp(std::round(width * 0.21f), std::round(240 * s),
                                 std::round(320 * s));
    float navTop = padding;
    if (!m_navNarrow) {
        m_searchField = {padding, navTop, nav - padding / 2, navTop + field};
        navTop += field + std::round(14 * s);
    }
    // The tabs shown (the monitors' with two or more), the mod's own pages
    // after a line.
    m_tabs.clear();
    m_tabIds.clear();
    const float tabHeight = std::round(34 * s);
    const float tabGap = std::round(2 * s);
    if (!SettingTabShown(m_settingsTab)) {
        m_settingsTab = kTabGeneral;
    }
    float tabTop = navTop;
    for (int tab = 0; tab < kTabCount; tab++) {
        if (!SettingTabShown(tab)) {
            continue;
        }
        if (tab == kTabDock) {
            tabTop += std::round(13 * s);
        }
        m_tabs.push_back({std::round(8 * s), tabTop, nav - std::round(4 * s),
                          tabTop + tabHeight});
        m_tabIds.push_back(tab);
        tabTop += tabHeight + tabGap;
    }
    m_navViewport = {0, navTop, nav, height};
    m_navScroll.SetSizes(height - navTop, tabTop - navTop + padding);
    const float pageLeft = nav + std::round((m_navNarrow ? 8 : 12) * s);
    const float pageRight = width - padding * 1.5f;
    float pageTop = padding;
    if (m_navNarrow) {
        m_searchField = {pageLeft, pageTop, pageRight, pageTop + field};
        pageTop += field + std::round(12 * s);
    }
    m_searchClear = {m_searchField.right - field, m_searchField.top,
                     m_searchField.right, m_searchField.bottom};
    m_pageTitle = {pageLeft, pageTop, pageRight, pageTop + std::round(40 * s)};
    m_cardPad = std::round(12 * s);
    const float cardGap = std::round(4 * s);
    // In a wide window, the small options two on a line (see LineShare),
    // so the page grows wider then.
    // (Not on the setup assistant's steps.)
    const bool columns = !m_search.empty() || m_settingsTab != kTabSetup;
    const float cardWidth = std::max(
        std::round(200 * s),
        std::min(pageRight - pageLeft, std::round((columns ? 1500 : 1100) * s)));
    const float inner = cardWidth - m_cardPad * 2;
    // The island's preview, across the whole page (the pill can be long).
    // (A search for the separator lines shows it on any tab, and its "+
    // Line" chip glows.)
    const bool orderFound = SeparatorSearch(m_search);
    m_previewShown = (m_settingsTab != kTabMonitors &&
                      m_settingsTab < kTabDock) ||
                     orderFound;
    if (orderFound && m_search != m_orderFoundFor) {
        m_addGlowAt = NowSeconds();
    }
    m_orderFoundFor = orderFound ? m_search : std::wstring();
    float listTop = m_pageTitle.bottom + std::round(10 * s);
    m_previewRow = {};
    if (m_previewShown) {
        m_previewRow = {pageLeft + m_cardPad, listTop + m_cardPad,
                        pageRight - m_cardPad,
                        listTop + m_cardPad + std::round(66 * s)};
        m_orderStrip = {m_previewRow.left + std::round(4 * s),
                        m_previewRow.top + std::round(6 * s),
                        m_previewRow.right - std::round(4 * s),
                        m_previewRow.top + std::round(42 * s)};
        LayoutOrderChips();
        listTop = m_previewRow.bottom + m_cardPad + std::round(12 * s);
    }

    // What's shown: the tab's options, or what matches the search (not the
    // setup assistant's), and the titles of their sections (the order of the
    // items is the preview); the setup assistant's step, without titles.
    const bool setupPage = m_search.empty() && m_settingsTab == kTabSetup;
    bool sectionShown[kSectionCount] = {};
    for (auto& entry : m_settings) {
        if (entry.kind == SettingKind::Label) {
            continue;
        }
        entry.shown = entry.kind != SettingKind::Order &&
                      (setupPage ? SetupShows(m_setup.step, entry)
                       : m_search.empty()
                           ? SettingSectionTab(entry.section) == m_settingsTab
                           : entry.section != kSectionSetup &&
                                 MatchesSearch(SettingText(entry), m_search));
        if (entry.section == kSectionMonitors && MonitorCount() < 2) {
            entry.shown = false;
        }
        if (entry.kind == SettingKind::Pref &&
            g_settings.islandPetReactAll &&
            PetReactionPref((IslandPref)entry.value)) {
            entry.shown = false;
        }
        sectionShown[entry.section] |= entry.shown;
    }
    float y = 0;
    bool any = false;
    // Two on a line (as wide as half the page each) only with room for it
    // (see LineShare): the line as tall as the taller one. One left alone
    // keeps half the page, at the left.
    const float columnGap = std::round(8 * s);
    const float half = std::floor((cardWidth - columnGap) / 2);
    const float halfInner = half - m_cardPad * 2;
    const bool paired = columns && cardWidth >= std::round(1000 * s);
    SettingEntry* waiting = nullptr;
    auto placeWhole = [&](SettingEntry& entry) {
        const float row = SettingHeight(entry, inner);
        PlaceSettingParts(entry,
                          {pageLeft + m_cardPad, y + m_cardPad,
                           pageLeft + cardWidth - m_cardPad,
                           y + m_cardPad + row},
                          inner);
        y += row + m_cardPad * 2 + cardGap;
    };
    auto placeWaiting = [&] {
        if (waiting) {
            const float row = SettingHeight(*waiting, halfInner);
            PlaceSettingParts(*waiting,
                              {pageLeft + m_cardPad, y + m_cardPad,
                               pageLeft + half - m_cardPad,
                               y + m_cardPad + row},
                              halfInner);
            y += row + m_cardPad * 2 + cardGap;
            waiting = nullptr;
        }
    };
    for (auto& entry : m_settings) {
        if (entry.kind == SettingKind::Label) {
            entry.shown = sectionShown[entry.section] && !setupPage;
        }
        if (!entry.shown) {
            continue;
        }
        if (entry.kind == SettingKind::Label) {
            placeWaiting();
            // (Room over a section's title, but at the top.)
            if (y > 0) {
                y += std::round(14 * s);
            }
            const float label = std::round(30 * s);
            PlaceSettingParts(entry,
                              {pageLeft, y, pageLeft + cardWidth, y + label},
                              cardWidth);
            y += label;
            continue;
        }
        any = true;
        const bool share = paired && LineShare(entry);
        if (share && waiting) {
            const float leftRow = SettingHeight(*waiting, halfInner);
            const float rightRow = SettingHeight(entry, halfInner);
            const float line = std::max(leftRow, rightRow);
            const float right = pageLeft + half + columnGap;
            PlaceSettingParts(*waiting,
                              {pageLeft + m_cardPad, y + m_cardPad,
                               pageLeft + half - m_cardPad,
                               y + m_cardPad + line},
                              halfInner);
            PlaceSettingParts(entry,
                              {right + m_cardPad, y + m_cardPad,
                               pageLeft + cardWidth - m_cardPad,
                               y + m_cardPad + line},
                              halfInner);
            waiting = nullptr;
            y += line + m_cardPad * 2 + cardGap;
            continue;
        }
        placeWaiting();
        if (share) {
            waiting = &entry;
            continue;
        }
        placeWhole(entry);
    }
    placeWaiting();
    m_nothingFound = !any && !orderFound;
    m_disabledKey = DisabledKey();
    const float content = any ? y + padding : std::round(64 * s);
    // The setup assistant's buttons on a line under its page, as wide as its
    // cards: Skip or Cancel at the left, Back and the next step at the
    // right (see PressSetupButton).
    float listBottom = height;
    for (auto& button : m_setupButtons) {
        button = {};
    }
    if (setupPage) {
        const float button = std::round(32 * s);
        const float gap = std::round(8 * s);
        const float right = pageLeft + cardWidth;
        const float buttonWidth = std::min(
            std::round(120 * s), std::floor((cardWidth - gap * 3) / 4));
        const float top = height - padding - button;
        m_setupButtons[kSetupCancel] = {pageLeft, top, pageLeft + buttonWidth,
                                        top + button};
        m_setupButtons[kSetupNext] = {right - buttonWidth, top, right,
                                      top + button};
        if (m_setup.step > kSetupWelcome) {
            m_setupButtons[kSetupBack] = {right - buttonWidth * 2 - gap, top,
                                          right - buttonWidth - gap,
                                          top + button};
        }
        listBottom = top - padding;
    }
    m_settingsViewport = {nav, listTop, width, listBottom};
    m_settingsScroll.SetSizes(listBottom - listTop, content);

    // An entry coming back slides in a little from below, the others glide
    // to their new places.
    bool moving = false;
    for (auto& entry : m_settings) {
        if (entry.shown && entry.alpha < 0.05) {
            entry.x = entry.rect.left;
            entry.y = entry.rect.top + std::round(10 * s);
            entry.vx = entry.vy = 0;
        }
        moving = moving || (entry.shown ? 1.0 : 0.0) != entry.alpha ||
                 std::fabs(entry.x - entry.rect.left) > 0.5 ||
                 std::fabs(entry.y - entry.rect.top) > 0.5;
    }
    if (moving) {
        StartIslandAnimation();
    }
}

// Whether an option shares its line with the next one (any two of these
// pair, the line as tall as the taller; the others take the whole line): a
// switch, keys, the pet's name, a slider, a choice beside its name with a
// control up to about 260 px (see DESIGN.md), the pictures.
bool ControlPanel::LineShare(const SettingEntry& entry) const {
    switch (entry.kind) {
        case SettingKind::Pref:
        case SettingKind::Shortcut:
        case SettingKind::PetName:
        case SettingKind::Size:
            return true;
        case SettingKind::Choice:
            // (The pictures too, but the setup assistant's styles, see
            // PlaceChoicePictures. The icon packs take the whole line, their
            // text being long: their colors and your folder pair under it.)
            if (PictureChoice(entry.value)) {
                return entry.value != kChoiceSetupStyle;
            }
            if (entry.value == kChoiceIconPack) {
                return false;
            }
            return ChoiceBeside(entry.value) &&
                   ChoiceBesideWidth(entry.value) <=
                       std::round(260 * m_scale);
        default:
            return false;
    }
}

// The list's thumb where the mouse holds it: the list as far down as the
// thumb is (its rows following at once).
void ControlPanel::DragDropBar(POINT pt) {
    const int count = m_dropId >= 0 ? ChoiceCount(m_dropId) : 0;
    const int last = std::max(0, count - std::max(1, m_dropShownCount));
    const float travel = m_dropBar.bottom - m_dropBar.top - m_dropThumbHeight;
    if (last <= 0 || travel <= 0) {
        return;
    }
    const double at = std::clamp(
        (ToSettingsList(pt).y - m_dropBarGrab - m_dropBar.top) / travel, 0.0f,
        1.0f);
    m_dropScroll = at * last;
    m_dropScrollVelocity = 0;
    m_dropFirst = (int)std::lround(at * last);
    m_hover = {Part::DropBar};
    StartIslandAnimation();
}

void ControlPanel::DragScrollBar(POINT pt) {
    const D2D1_RECT_F& viewport =
        m_barDrag == 2 ? m_navViewport : m_settingsViewport;
    SmoothScroll& scroll = m_barDrag == 2 ? m_navScroll : m_settingsScroll;
    float top = 0;
    float thumb = 0;
    ScrollThumb(viewport, scroll, &top, &thumb);
    const float inset = std::round(3 * m_scale);
    const float travel = viewport.bottom - viewport.top - inset * 2 - thumb;
    const double at =
        travel > 0 ? (pt.y - m_barGrab - viewport.top - inset) / travel : 0;
    scroll.target = scroll.offset = std::clamp(at, 0.0, 1.0) * scroll.Max();
    scroll.velocity = 0;
    scroll.lastWheel = NowSeconds();
    m_hover = {};
    StartIslandAnimation();
}

void ControlPanel::SettleSettings() {
    for (auto& entry : m_settings) {
        entry.x = entry.rect.left;
        entry.y = entry.rect.top;
        entry.vx = entry.vy = entry.valpha = 0;
        entry.alpha = entry.shown ? 1 : 0;
    }
    for (auto& chip : m_orderChips) {
        chip.x = chip.rect.left;
        chip.vx = 0;
    }
    m_nothingAlpha = m_nothingFound ? 1 : 0;
    m_nothingAlphaVelocity = 0;
}

// The preview's hint (see ControlPanel::m_orderHintAt): how long it lasts,
// and a round of its hand carrying an icon over the next one and back.
constexpr double kOrderHintSeconds = 10;
constexpr double kOrderHintLoop = 2.6;

void ControlPanel::StartOrderHint() {
    m_orderHintAt = NowSeconds();
    StartIslandAnimation();
}

// How much of it shows: fading in, and out at its end.
float ControlPanel::OrderHintAmount(double now) const {
    if (m_orderHintAt <= 0) {
        return 0;
    }
    const double t = now - m_orderHintAt;
    if (t < 0 || t >= kOrderHintSeconds) {
        return 0;
    }
    return (float)std::min({1.0, t / 0.3, (kOrderHintSeconds - t) / 0.8});
}

bool ControlPanel::AnimateSettings(double dt) {
    // (An option dimmed or back: its reason comes or goes.)
    if (m_view == View::Settings && DisabledKey() != m_disabledKey) {
        Layout();
    }
    bool moving = m_settingsScroll.Animate(dt);
    // The decorations that only fade or pulse (a setting found; the
    // separator chips' glows, drawn once more as they end; the preview's
    // hint while it lasts): paced, see m_settingsPaced.
    bool paced =
        m_flashEntry >= 0 && NowSeconds() - m_flashAt < kFlashSeconds;
    paced |= (m_addGlowAt > 0 &&
              NowSeconds() - m_addGlowAt < kAddGlowSeconds + 0.1) ||
             (m_separatorNewAt > 0 &&
              NowSeconds() - m_separatorNewAt < kSeparatorHintSeconds + 0.1);
    moving |= m_appPlacesScroll.Animate(dt);
    if (m_orderHintAt > 0) {
        if (NowSeconds() - m_orderHintAt >= kOrderHintSeconds) {
            m_orderHintAt = 0;
        }
        paced = true;
    }
    m_settingsPaced = paced;
    for (auto& entry : m_settings) {
        moving |= SpringTowards(entry.alpha, entry.valpha, entry.shown ? 1 : 0,
                                0.24, dt);
        if (entry.shown) {
            moving |= SpringTowards(entry.x, entry.vx, entry.rect.left, 0.42,
                                    dt, 0.86);
            moving |= SpringTowards(entry.y, entry.vy, entry.rect.top, 0.42, dt,
                                    0.86);
        }
    }
    for (auto& chip : m_orderChips) {
        if (m_orderMoved && (int)chip.group == m_orderDrag &&
            chip.strip == m_orderDragStrip) {
            // Under the mouse.
            chip.x = m_orderDragLeft;
            chip.vx = 0;
            moving = true;
            continue;
        }
        moving |= SpringTowards(chip.x, chip.vx, chip.rect.left, 0.36, dt, 0.8);
    }
    moving |= m_navScroll.Animate(dt);
    moving |= SpringTowards(m_nothingAlpha, m_nothingAlphaVelocity,
                            m_nothingFound ? 1 : 0, 0.3, dt);
    moving |= SpringTowards(m_tabFade, m_tabFadeVelocity, 1, 0.24, dt);
    return moving;
}

void ControlPanel::OnSearchChanged() {
    m_settingsScroll.target = 0;
    m_hover = {};
    Layout();
    StartIslandAnimation();
}

ControlPanel::Motion* ControlPanel::FindMotion(ControlId id) {
    for (auto& motion : m_motions) {
        if (motion.id == id) {
            return &motion;
        }
    }
    return nullptr;
}

void ControlPanel::SetEditing(bool editing) {
    m_editing = editing;
    m_dragId = -1;
    m_dragMoved = false;
    m_hover = {};
    Layout();
    StartIslandAnimation();
}

// The controls chosen, or the usual ones.
void ControlPanel::LoadControls() {
    if (m_controlsLoaded) {
        return;
    }
    m_controlsLoaded = true;
    m_controls.clear();
    const std::wstring value = GetWholeStringValue(L"controls", 1024);
    if (value.empty()) {
        for (const auto& info : kControls) {
            if (info.shownByDefault) {
                m_controls.push_back(info.id);
            }
        }
        return;
    }
    for (PCWSTR p = value.c_str(); *p;) {
        PCWSTR end = wcschr(p, L',');
        const std::wstring key = end ? std::wstring(p, end) : std::wstring(p);
        for (const auto& info : kControls) {
            if (key == info.key &&
                std::find(m_controls.begin(), m_controls.end(), info.id) ==
                    m_controls.end()) {
                m_controls.push_back(info.id);
            }
        }
        if (!end) {
            break;
        }
        p = end + 1;
    }
}

void ControlPanel::SaveControls() {
    std::wstring value;
    for (ControlId id : m_controls) {
        value += (value.empty() ? L"" : L",") +
                 std::wstring(GetControlInfo(id).key);
    }
    // Nothing chosen is still something chosen.
    StoreProfileString(L"controls", value.empty() ? L"none" : value.c_str());
}

ControlPanel::Hit ControlPanel::HitTest(POINT pt) const {
    if (m_view == View::Wifi || m_view == View::Bluetooth) {
        if (ShowsBack() && PointInRect(pt, m_back)) {
            return {Part::Back};
        }
        const bool wifi = m_view == View::Wifi;
        if ((wifi ? m_wifiRadio : m_bluetoothRadio) >= 0 &&
            PointInRect(pt, m_toggle)) {
            return {wifi ? Part::WifiToggle : Part::BluetoothToggle};
        }
        for (size_t i = 0; i < m_rows.size(); i++) {
            if (!PointInRect(pt, m_rows[i])) {
                continue;
            }
            if (!wifi) {
                return {Part::BluetoothRow, (int)i};
            }
            // Its buttons (all shown with the mouse on the row).
            for (const auto& button : m_rowButtons) {
                if (button.row == i && PointInRect(pt, button.rect)) {
                    return {button.part, (int)i};
                }
            }
            return {Part::WifiRow, (int)i};
        }
        if (wifi && m_wifiRefused && m_wifiStatus.empty() &&
            PointInRect(pt, m_status)) {
            return {Part::WifiLocation};
        }
        if (wifi && m_hotspot >= 0 && PointInRect(pt, m_hotspotRow)) {
            return {Part::HotspotToggle};
        }
        if (wifi && m_airplane >= 0 && PointInRect(pt, m_airplaneRow)) {
            return {Part::AirplaneToggle};
        }
        return {};
    }
    if (m_view == View::Settings) {
        if (!m_search.empty() && PointInRect(pt, m_searchClear)) {
            return {Part::SearchClear};
        }
        // (The side bar scrolls: its tabs at their place in it.)
        if (PointInRect(pt, m_navViewport)) {
            const POINT nav{pt.x,
                            (LONG)std::lround(pt.y + m_navScroll.Offset())};
            for (size_t i = 0; i < m_tabs.size(); i++) {
                if (PointInRect(nav, m_tabs[i])) {
                    return {Part::SettingsTab, m_tabIds[i]};
                }
            }
        }
        // The island's preview (it doesn't scroll).
        if (m_previewShown && PointInRect(pt, m_previewRow)) {
            for (const auto& chip : m_orderChips) {
                if (chip.strip < 0 && PointInRect(pt, chip.rect)) {
                    return {Part::OrderChip, OrderChipIndex(-1, chip.group)};
                }
            }
            return {};
        }
        if (PointInRect(pt, m_searchField)) {
            return {Part::SearchField};
        }
        // The setup assistant's buttons, under its page.
        for (int i = 0; i < kSetupButtons; i++) {
            if (PointInRect(pt, m_setupButtons[i])) {
                return {Part::SetupButton, i};
            }
        }
        if (!PointInRect(pt, m_settingsViewport)) {
            return {};
        }
        const POINT list = ToSettingsList(pt);
        // A list open, over everything (see DrawDrop): its rows, an icon
        // pack's bin on its own.
        if (m_dropOpen && PointInRect(list, m_dropRect)) {
            if (PointInRect(list, m_dropBar)) {
                return {Part::DropBar};
            }
            for (const auto& row : m_dropRows) {
                if (PointInRect(list, row.bin)) {
                    return {Part::IconPackDelete, row.index};
                }
                if (PointInRect(list, row.rect)) {
                    return {Part::DropItem, row.index};
                }
            }
            return {Part::DropList};
        }
        if (m_needsEntry >= 0 && PointInRect(list, m_needsRect)) {
            return {PointInRect(list, m_needsYes)  ? Part::NeedsYes
                    : PointInRect(list, m_needsNo) ? Part::NeedsNo
                                                   : Part::NeedsBox};
        }
        if (m_tipEntry >= 0 && PointInRect(list, m_tipRect)) {
            return {Part::ReasonTip, m_tipEntry};
        }
        if (m_restoreEntry >= 0 && PointInRect(list, m_restoreLink)) {
            return {Part::RestoreNeeds};
        }
        for (const auto& entry : m_settings) {
            // (Anywhere on its card; a section's title has none.)
            if (!entry.shown || entry.alpha < 0.5 ||
                !PointInRect(list, entry.kind == SettingKind::Label
                                       ? entry.rect
                                       : CardOf(entry.rect))) {
                continue;
            }
            for (const auto& [linked, rect] : m_reasonLinks) {
                if (linked == (int)(&entry - m_settings.data()) &&
                    PointInRect(list, rect)) {
                    return {Part::DisabledLink,
                            linked * kDisabledStride + DisabledIndex(entry)};
                }
            }
            if (entry.kind == SettingKind::WhatsNew ||
                entry.kind == SettingKind::Setup) {
                for (size_t i = 0; i < m_noteLinks.size(); i++) {
                    if (PointInRect(list, m_noteLinks[i].second)) {
                        return {Part::NoteLink, (int)i};
                    }
                }
            }
            switch (entry.kind) {
                case SettingKind::Style:
                    for (int i = 0; i < 3; i++) {
                        if (PointInRect(list, m_styleSegments[i])) {
                            return {Part::StyleSegment, i};
                        }
                    }
                    break;
                case SettingKind::Theme: {
                    const auto& field = m_choiceSegments[kChoiceTheme];
                    if (!field.empty() && PointInRect(list, field[0])) {
                        return {Part::ChoiceField, kChoiceTheme};
                    }
                    break;
                }
                case SettingKind::Size: {
                    const int slider = entry.value;
                    if (PointInRect(list, m_sizeReset[slider])) {
                        return {Part::SizeReset, slider};
                    }
                    if (PointInRect(list, m_sizeSlider[slider])) {
                        return {Part::SizeSlider, slider};
                    }
                    if (SliderDisabled(slider)) {
                        return {Part::DisabledSetting,
                                kDisabledSlider + slider};
                    }
                    break;
                }
                case SettingKind::Place:
                    if (!g_settings.islandBar && NotchCountWanted() == 0) {
                        const int dot = PlaceDotAt(m_placeGrid, list);
                        if (dot >= 0) {
                            return {Part::PlaceDot, dot};
                        }
                    }
                    break;
                case SettingKind::AppPlaces:
                    if (PerAppPlacesOn()) {
                        return {Part::AppPlacesRow};
                    }
                    return {Part::DisabledSetting, kDisabledAppPlaces};
                case SettingKind::Icons:
                    for (const auto& cell : m_iconCells) {
                        if ((int)kIcons[cell.icon].group != entry.value ||
                            !PointInRect(list, cell.rect)) {
                            continue;
                        }
                        return {HasOwnIconLook(kIcons[cell.icon].glyph) &&
                                        PointInRect(list, cell.reset)
                                    ? Part::IconCellReset
                                : PointInRect(list, cell.paint)
                                    ? Part::IconCellColor
                                    : Part::IconCell,
                                cell.icon};
                    }
                    break;
                case SettingKind::LyricsApps:
                    if (const int disabled = DisabledIndex(entry);
                        disabled >= 0) {
                        return {Part::DisabledSetting, disabled};
                    }
                    for (size_t i = 0; i < AppChips(entry.value).size();
                         i++) {
                        if (PointInRect(list, AppChips(entry.value)[i])) {
                            return {AppChipPart(entry.value), (int)i};
                        }
                    }
                    break;
                case SettingKind::PetSounds:
                    if (const int disabled = DisabledIndex(entry);
                        disabled >= 0) {
                        return {Part::DisabledSetting, disabled};
                    }
                    for (int i = 0; i < kPetSounds; i++) {
                        if (PointInRect(list, m_petSoundPlays[i])) {
                            return {Part::PetSoundPlay, i};
                        }
                        for (int k = 0; k < kPetSoundChoices; k++) {
                            if (PointInRect(list, m_petSoundChoices[i][k])) {
                                return {Part::PetSoundChoice, i * 4 + k};
                            }
                        }
                        // (The switch, and the rest of the card.)
                        if (PointInRect(list, m_petSoundCards[i])) {
                            return {Part::PetSoundSwitch, i};
                        }
                    }
                    break;
                case SettingKind::Monitors:
                    for (size_t i = 0; i < m_monitorParts.size(); i++) {
                        const auto& part = m_monitorParts[i];
                        if (!part.disabled && PointInRect(list, part.rect)) {
                            return {part.part, (int)i};
                        }
                    }
                    break;
                case SettingKind::Profiles:
                    for (size_t i = 0; i < m_profilePencils.size(); i++) {
                        if (PointInRect(list, m_profilePencils[i])) {
                            return {Part::ProfileEditButton, (int)i};
                        }
                    }
                    for (size_t i = 0; i < m_profileChips.size(); i++) {
                        if (PointInRect(list, m_profileChips[i])) {
                            return {Part::ProfileChip, (int)i};
                        }
                    }
                    if (m_profileEdit >= 0) {
                        if (PointInRect(list, m_profileNameField)) {
                            return {Part::ProfileName};
                        }
                        if (PointInRect(list, m_profileUpdate)) {
                            return {Part::ProfileUpdate};
                        }
                        if (PointInRect(list, m_profileDelete)) {
                            return {Part::ProfileDelete};
                        }
                        if (PointInRect(list, m_profileDone)) {
                            return {Part::ProfileDone};
                        }
                        for (size_t i = 0; i < m_profileStyleChips.size();
                             i++) {
                            if (PointInRect(list, m_profileStyleChips[i])) {
                                return {Part::ProfileStyleChip, (int)i};
                            }
                        }
                        for (size_t i = 0; i < m_profileAppChips.size(); i++) {
                            if (PointInRect(list, m_profileAppChips[i])) {
                                return {Part::ProfileAppChip, (int)i};
                            }
                        }
                        if (PointInRect(list, m_profileAppAdd)) {
                            return {Part::ProfileAppAdd};
                        }
                        for (int i = 0; i < 2; i++) {
                            if (PointInRect(list, m_profileKeep[i])) {
                                return {Part::ProfileKeepChip, i};
                            }
                        }
                    }
                    break;
                case SettingKind::Order:  // (Never in the list.)
                    break;
                case SettingKind::Pref:
                    if (!PrefDisabled((IslandPref)entry.value)) {
                        if (entry.value == (int)IslandPref::AiCustom &&
                            PointInRect(list, AiCustomButtonRect(
                                                  entry.rect, m_scale))) {
                            return {Part::AiCustomFile};
                        }
                        return {Part::SettingToggle, entry.value};
                    }
                    return {Part::DisabledSetting, entry.value};
                case SettingKind::Choice:
                    if (ChoiceDisabled(entry.value)) {
                        return {Part::DisabledSetting,
                                kDisabledChoice + entry.value};
                    }
                    if (DropdownChoice(entry.value)) {
                        const auto& field = m_choiceSegments[entry.value];
                        if (!field.empty() && PointInRect(list, field[0])) {
                            return {Part::ChoiceField, entry.value};
                        }
                        break;
                    }
                    {
                        const auto& segments = m_choiceSegments[entry.value];
                        for (size_t i = 0; i < segments.size(); i++) {
                            if (PointInRect(list, segments[i])) {
                                return {Part::ChoiceSegment,
                                        entry.value * 16 + (int)i};
                            }
                        }
                    }
                    break;
                case SettingKind::Label:
                    if (PointInRect(list, m_profileAdd)) {
                        return {Part::ProfileAdd};
                    }
                    break;
                case SettingKind::Dock:
                case SettingKind::Logs:
                    for (const auto& [id, rect] : m_pageButtons) {
                        if (PointInRect(list, rect)) {
                            return {Part::PageButton, id};
                        }
                    }
                    break;
                case SettingKind::About:
                    // (All of its card.)
                    return {Part::PageButton, kPageLink + entry.value};
                case SettingKind::WhatsNew:
                case SettingKind::Setup:
                    // (Only read, but its items with an option, above.)
                    break;
                case SettingKind::PetName:
                    if (PointInRect(list, m_petNameField)) {
                        return {entry.value == 1 ? Part::ToothlessPetName
                                                 : Part::PetName};
                    }
                    break;
                case SettingKind::Shortcut:
                    if (ShortcutDisabled(entry.value)) {
                        return {Part::DisabledSetting,
                                kDisabledShortcut + entry.value};
                    }
                    if (PointInRect(list, m_shortcutResets[entry.value])) {
                        return {Part::ShortcutReset, entry.value};
                    }
                    if (PointInRect(list, m_shortcutChips[entry.value])) {
                        return {Part::ShortcutRecord, entry.value};
                    }
                    break;
            }
            return {};
        }
        return {};
    }
    if (m_view == View::AppPlaces) {
        if (ShowsBack() && PointInRect(pt, m_back)) {
            return {Part::Back};
        }
        if (!PointInRect(pt, m_appPlacesViewport)) {
            return {};
        }
        pt = ToAppPlacesList(pt);
        for (const auto& chip : m_orderChips) {
            if (chip.strip >= 0 && PointInRect(pt, chip.rect)) {
                return {Part::OrderChip,
                        OrderChipIndex(chip.strip, chip.group)};
            }
        }
        for (const auto& [index, rect] : m_appItemChips) {
            if (PointInRect(pt, rect)) {
                return {Part::AppItemChip, index};
            }
        }
        for (size_t i = 0; i < m_appPlaceRows.size(); i++) {
            if (PointInRect(pt, m_appPlaceRemoves[i])) {
                return {Part::AppPlaceRemove, (int)i};
            }
            const int dot = PlaceDotAt(m_appPlaceGrids[i], pt);
            if (dot >= 0) {
                return {Part::AppPlaceDot, (int)i * 9 + dot};
            }
        }
        for (size_t i = 0; i < m_openAppChips.size(); i++) {
            if (PointInRect(pt, m_openAppChips[i])) {
                return {Part::AppPlaceAdd, (int)i};
            }
        }
        return {};
    }
    if (m_view == View::Project || m_view == View::Accessibility) {
        if (ShowsBack() && PointInRect(pt, m_back)) {
            return {Part::Back};
        }
        for (size_t i = 0; i < m_rows.size(); i++) {
            if (PointInRect(pt, m_rows[i])) {
                return {m_view == View::Project ? Part::ProjectRow
                                                : Part::AccessibilityRow,
                        (int)i};
            }
        }
        return {};
    }
    if (m_view == View::Password || m_view == View::Hotspot) {
        if (ShowsBack() && PointInRect(pt, m_back)) {
            return {Part::Back};
        }
        if (PointInRect(pt, m_eye)) {
            return {Part::ShowPassword};
        }
        if (PointInRect(pt, m_field)) {
            return {Part::PasswordField};
        }
        if (m_view == View::Hotspot && PointInRect(pt, m_hotspotField)) {
            return {Part::HotspotName};
        }
        if (PointInRect(pt, m_connect)) {
            return {m_view == View::Hotspot ? Part::HotspotSave
                                            : Part::Connect};
        }
        return {};
    }
    if (m_view != View::Main) {
        if (ShowsBack() && PointInRect(pt, m_back)) {
            return {Part::Back};
        }
        for (size_t i = 0; i < m_rows.size(); i++) {
            if (!PointInRect(pt, m_rows[i])) {
                continue;
            }
            if (m_view == View::Output) {
                return {Part::Output, (int)i};
            }
            if (m_view == View::PowerPlans) {
                return {Part::PowerPlanRow, (int)i};
            }
            // Row 0 is the device's volume (index -1).
            const int index = (int)i - 1;
            if (PointInRect(pt, m_rowIcons[i])) {
                return index < 0 ? Hit{Part::VolumeIcon} : Hit{Part::AppIcon,
                                                                index};
            }
            return {Part::AppSlider, index};
        }
        return {};
    }
    // Editing: the "-" first (it sticks out of the corner), the controls, the
    // ones to add, "Done".
    if (m_editing) {
        const float badge = std::round(11 * m_scale);
        for (const auto& [id, rect] : m_controlRects) {
            if (PointInRect(pt, {rect.left - badge, rect.top - badge,
                                 rect.left + badge * 1.4f,
                                 rect.top + badge * 1.4f})) {
                return {Part::EditRemove, (int)id};
            }
        }
        for (const auto& [id, rect] : m_controlRects) {
            if (PointInRect(pt, rect)) {
                return {Part::EditControl, (int)id};
            }
        }
        for (const auto& [id, rect] : m_addRects) {
            if (PointInRect(pt, rect)) {
                return {Part::EditAdd, (int)id};
            }
        }
        if (PointInRect(pt, m_done)) {
            return {Part::EditDone};
        }
        return {};
    }
    for (const auto& [id, rect] : m_controlRects) {
        if (!PointInRect(pt, rect)) {
            continue;
        }
        switch (id) {
            case ControlId::Network:
                return {m_wifiRadio >= 0 && PointInRect(pt, m_networkIcon)
                            ? Part::WifiToggle
                            : Part::Network};
            case ControlId::Bluetooth:
                return {m_bluetoothRadio >= 0 &&
                                PointInRect(pt, m_bluetoothIcon)
                            ? Part::BluetoothToggle
                            : Part::Bluetooth};
            case ControlId::DoNotDisturb:
                return {PointInRect(pt, m_dndIcon) ? Part::DndToggle
                                                   : Part::DoNotDisturb};
            case ControlId::NightLight:
                return {Part::NightLight};
            case ControlId::Hotspot:
                // (Its icon switches it, the rest opens its page.)
                return {m_hotspot < 0 ? Part::None
                        : PointInRect(pt, m_hotspotIcon) ? Part::HotspotToggle
                                                         : Part::HotspotEdit};
            case ControlId::Airplane:
                return {m_airplane >= 0 ? Part::AirplaneToggle : Part::None};
            case ControlId::MobileData:
                return {m_mobileRadio >= 0 ? Part::MobileDataToggle
                                           : Part::None};
            case ControlId::Display: {
                // (The row under the mouse: its name and its slider.)
                int row = 0;
                for (size_t i = 1; i < m_brightnessSliders.size(); i++) {
                    if (pt.y >= m_brightnessSliders[i - 1].bottom) {
                        row = (int)i;
                    }
                }
                return {Part::BrightnessSlider, row};
            }
            case ControlId::Sound:
                if (PointInRect(pt, m_volumeIcon)) {
                    return {Part::VolumeIcon};
                }
                if (PointInRect(pt, m_slider)) {
                    return {Part::Slider};
                }
                if (PointInRect(pt, m_deviceRow)) {
                    return {Part::Device};
                }
                if (PointInRect(pt, m_mixerButton)) {
                    return {Part::MixerButton};
                }
                return {};
            case ControlId::Battery:
                return {Part::Battery};
            case ControlId::PowerMode:
                for (int i = 0; i < 3; i++) {
                    if (PointInRect(pt, m_powerModeChoices[i])) {
                        return {Part::PowerModeSegment, i};
                    }
                }
                if (PointInRect(pt, m_powerPlanRow)) {
                    return {Part::PowerPlan};
                }
                return {};
            case ControlId::Komorebi:
                for (int i = 0; i < 3; i++) {
                    if (PointInRect(pt, m_komorebiButtons[i])) {
                        return {KomorebiEnabled(i) ? Part::KomorebiButton
                                                   : Part::None,
                                i};
                    }
                }
                return {};
            default:
                return {Part::Shortcut, (int)id};
        }
    }
    if (PointInRect(pt, m_edit)) {
        return {Part::EditButton};
    }
    if (PointInRect(pt, m_settingsButton)) {
        return {Part::SettingsButton};
    }
    if (PointInRect(pt, m_more)) {
        return {Part::More};
    }
    return {};
}

// A control's icon in its circle: in the accent when it's on; with the
// light, on, a white circle with the icon in the accent color.
bool ControlPanel::DrawIconCircle(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  D2D1_POINT_2F center,
                                  float circle,
                                  WCHAR glyph,
                                  bool active) {
    // (With the light, on: a white circle with the icon in the accent
    // color, like macOS 27's; Thiago Silva's.)
    const bool white = active && GlassLightOn();
    brush->SetColor(white    ? D2D1::ColorF(1, 1, 1, 0.96f)
                    : active ? Accent(1)
                             : Fg(0.18f));
    GlassFillEllipse(target, {center, circle, circle}, brush);
    // (The icon on it: the highlight's ink, readable when your own colors
    // make the highlight light (#7431); on the light's white circle, the
    // highlight, or that ink when the highlight is too light for white.)
    const D2D1_COLOR_F ink = AccentInk(1);
    brush->SetColor(!active        ? Fg(0.95f)
                    : !white       ? ink
                    : ink.r < 0.5f ? ink
                                   : Accent(1));
    DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
              {center.x - circle, center.y - circle, center.x + circle,
               center.y + circle},
              brush);
    return white;
}

void ControlPanel::DrawRowBack(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const D2D1_RECT_F& row,
                               float lit,
                               bool current) {
    if (lit > 0.01f || current) {
        const float radius = std::round(10 * m_scale);
        const float rest = current ? 0.08f : 0.0f;
        brush->SetColor(Fg(rest + (0.14f - rest) * lit));
        GlassFill(target, {row, radius, radius}, brush);
    }
}

void ControlPanel::DrawRowCheck(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush,
                                const D2D1_RECT_F& row) {
    const float check = std::round(36 * m_scale);
    brush->SetColor(Accent(1));
    DrawGlyph(target, &kGlyphCheck, 1, m_iconFormat.get(),
              {row.right - check, row.top, row.right, row.bottom}, brush);
}

void ControlPanel::DrawLitBack(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const D2D1_RECT_F& rect,
                               float radius,
                               float lit) {
    if (lit > 0.01f) {
        brush->SetColor(Fg(0.08f * lit));
        GlassFill(target, {rect, radius, radius}, brush);
    }
}

void ControlPanel::DrawSettingCard(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush,
                                   const D2D1_RECT_F& card) {
    const float radius = std::round(6 * m_scale);
    brush->SetColor(Fg(0.05f));
    GlassFill(target, {card, radius, radius}, brush);
    brush->SetColor(Fg(0.07f));
    DrawInsetEdge(target, card, radius, brush);
}

void ControlPanel::DrawChosenRing(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  const D2D1_RECT_F& rect,
                                  float radius,
                                  float alpha) {
    brush->SetColor(Accent(alpha));
    target->DrawRoundedRectangle(
        {{rect.left + 1, rect.top + 1, rect.right - 1, rect.bottom - 1},
         radius - 1,
         radius - 1},
        brush, std::max(1.5f, std::round(2 * m_scale)));
}

winrt::com_ptr<ID2D1Layer> ControlPanel::PushSwitchCard(
    ID2D1RenderTarget* target,
    ID2D1SolidColorBrush* brush,
    const D2D1_RECT_F& shown,
    float alpha,
    float lit,
    float on) {
    const float s = m_scale;
    winrt::com_ptr<ID2D1Layer> layer;
    if (alpha < 0.999f) {
        layer = LayerFor(target, kLayerRow);
        target->PushLayer(
            D2D1::LayerParameters(RectOutset(shown, std::round(8 * s)),
                                  nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                  D2D1::IdentityMatrix(), alpha),
            layer.get());
    }
    const float radius = std::round(12 * s);
    brush->SetColor(Fg(0.06f + 0.05f * lit));
    GlassFill(target, {shown, radius, radius}, brush);
    if (on > 0.01f) {
        brush->SetColor(Accent(0.12f * on));
        target->FillRoundedRectangle({shown, radius, radius}, brush);
        brush->SetColor(Accent(0.45f * on));
        DrawInsetEdge(target, shown, radius - 0.5f, brush);
    }
    return layer;
}

void ControlPanel::DrawRestoreButton(ID2D1RenderTarget* target,
                                     ID2D1SolidColorBrush* brush,
                                     const D2D1_RECT_F& rect,
                                     bool hover,
                                     bool usual,
                                     float opacity) {
    if (const float lit = Hover(rect, !usual && hover); lit > 0.01f) {
        const float radius = (rect.right - rect.left) / 2;
        brush->SetColor(Fg(0.12f * lit));
        GlassFill(target, {rect, radius, radius}, brush);
    }
    brush->SetColor(Fg((usual ? 0.25f : 0.85f) * opacity));
    const WCHAR restore = 0xE72C;
    DrawGlyph(target, &restore, 1, m_iconFormat.get(), rect, brush);
}

void ControlPanel::DrawTextField(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush,
                                 const D2D1_RECT_F& box,
                                 const std::wstring& shown,
                                 TextEdit& edit,
                                 PCWSTR placeholder,
                                 bool typing,
                                 float right) {
    const float s = m_scale;
    const float radius = std::round(10 * s);
    brush->SetColor(Fg(0.10f));
    GlassFill(target, {box, radius, radius}, brush);
    brush->SetColor(typing ? Accent(1) : Fg(0.12f));
    DrawInsetEdge(target, box, radius, brush, typing ? 1.5f : 1.0f);
    const D2D1_RECT_F textRect{box.left + std::round(12 * s), box.top, right,
                               box.bottom};
    float caretX = textRect.left;
    if (shown.empty()) {
        brush->SetColor(Fg(0.4f));
        target->DrawText(placeholder, (UINT32)wcslen(placeholder),
                         m_subtitleFormat.get(), textRect, brush);
        edit.layout = nullptr;
    } else {
        caretX = DrawLineEdit(target, brush, m_dwrite, m_subtitleFormat.get(),
                              textRect, shown, edit, Fg(0.95f));
    }
    if (typing) {
        brush->SetColor(CaretColor());
        const float middle = (box.top + box.bottom) / 2;
        target->FillRectangle({caretX + 1, middle - std::round(8 * s),
                               caretX + 2.5f, middle + std::round(8 * s)},
                              brush);
    }
}

void ControlPanel::DrawSegmentTrack(ID2D1RenderTarget* target,
                                    ID2D1SolidColorBrush* brush,
                                    const D2D1_RECT_F& first,
                                    const D2D1_RECT_F& last,
                                    float knob,
                                    bool hover,
                                    bool shown,
                                    float opacity) {
    const D2D1_RECT_F track{first.left, first.top, last.right, last.bottom};
    const float radius = (track.bottom - track.top) / 2;
    brush->SetColor(Fg(0.08f * opacity));
    GlassFill(target, {track, radius, radius}, brush);
    if (!shown) {
        return;
    }
    const float segmentWidth = first.right - first.left;
    const float inset = std::round(2 * m_scale);
    const D2D1_RECT_F lit{first.left + segmentWidth * knob + inset,
                          track.top + inset,
                          first.right + segmentWidth * knob - inset,
                          track.bottom - inset};
    const float litRadius = (lit.bottom - lit.top) / 2;
    brush->SetColor(Fg((hover ? 0.26f : 0.2f) * opacity));
    GlassFill(target, {lit, litRadius, litRadius}, brush);
}

void ControlPanel::DrawTile(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush,
                            const D2D1_RECT_F& rect,
                            WCHAR glyph,
                            bool active,
                            PCWSTR title,
                            const std::wstring& subtitle,
                            bool hover) {
    const float s = m_scale;
    const float radius = ControlRadius(rect, s);
    brush->SetColor(Fg(0.08f + 0.06f * Hover(rect, hover)));
    GlassFill(target, {rect, radius, radius}, brush);

    // The icon in a circle, blue when it's on.
    const float circle = std::round(17 * s);
    const D2D1_POINT_2F center{rect.left + std::round(12 * s) + circle,
                               (rect.top + rect.bottom) / 2};
    const bool white =
        DrawIconCircle(target, brush, center, circle, glyph, active);

    const float textLeft = center.x + circle + std::round(9 * s);
    const float middle = (rect.top + rect.bottom) / 2;
    // Long names scroll (under the mouse) instead of being cut.
    brush->SetColor(white ? Accent(1) : Fg(0.95f));
    DrawMarquee(target, brush, title, m_titleFormat.get(),
                {textLeft, middle - std::round(17 * s),
                 rect.right - std::round(8 * s), middle});
    brush->SetColor(Fg(0.55f));
    DrawMarquee(target, brush, subtitle, m_subtitleFormat.get(),
                {textLeft, middle, rect.right - std::round(8 * s),
                 middle + std::round(16 * s)});
}

// Text that doesn't fit scrolls to its end and back while the mouse is over
// it, with a pause at each end, like on macOS (otherwise its start shows);
// text that fits is drawn as it is. Uses the brush's color.
void ControlPanel::DrawMarquee(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const std::wstring& text,
                               IDWriteTextFormat* format,
                               const D2D1_RECT_F& rect,
                               bool centered) {
    if (text.empty() || !format) {
        return;
    }
    const float width = rect.right - rect.left;
    const float height = rect.bottom - rect.top;
    winrt::com_ptr<IDWriteTextLayout> layout;
    float textWidth = 0;
    for (const auto& cached : m_marqueeLayouts) {
        // The size too: a format made again (another scaling) can have the
        // same address.
        if (cached.format == format && cached.height == height &&
            cached.fontSize == format->GetFontSize() && cached.text == text) {
            layout = cached.layout;
            textWidth = cached.width;
            break;
        }
    }
    if (!layout) {
        if (FAILED(m_dwrite->CreateTextLayout(text.c_str(),
                                              (UINT32)text.size(), format,
                                              10000, height, layout.put()))) {
            return;
        }
        layout->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        DWRITE_TEXT_METRICS metrics;
        layout->GetMetrics(&metrics);
        textWidth = metrics.widthIncludingTrailingWhitespace;
        // Texts change (like a network's name): the old ones go. (The
        // settings' window shows more of them at once: the icons' names.)
        if (m_marqueeLayouts.size() >= (m_windowed ? 512u : 96u)) {
            m_marqueeLayouts.clear();
        }
        m_marqueeLayouts.push_back(
            {text, format, format->GetFontSize(), height, layout, textWidth});
    }
    float x = rect.left;
    if (textWidth <= width) {
        if (centered) {
            x += (width - textWidth) / 2;
        }
    } else if (ScrollsHere(target, rect) && AnimationLevel() == 0) {
        m_marqueeActive = true;
        x -= (float)MarqueeShift(NowSeconds() - m_scrollSince,
                                 textWidth - width, m_scale);
    }
    target->PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_ALIASED);
    target->DrawTextLayout({x, rect.top}, layout.get(), brush,
                           D2D1_DRAW_TEXT_OPTIONS_NO_SNAP);
    target->PopAxisAlignedClip();
}

// A text this long (the logs) isn't kept whole for each width it's wrapped
// at (see DrawWrapped, WrappedHeight): resizing the window makes many.
constexpr size_t kLongWrappedText = 2048;

void ControlPanel::DrawWrapped(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush,
                               const std::wstring& text,
                               IDWriteTextFormat* format,
                               const D2D1_RECT_F& rect,
                               bool centered) {
    const float width = rect.right - rect.left;
    const float height = rect.bottom - rect.top;
    if (text.empty() || !format || width <= 1 || height <= 1) {
        return;
    }
    winrt::com_ptr<IDWriteTextLayout> layout;
    for (const auto& cached : m_wrappedLayouts) {
        if (cached.format == format && cached.width == width &&
            cached.height == height && cached.centered == centered &&
            cached.fontSize == format->GetFontSize() && cached.text == text) {
            layout = cached.layout;
            break;
        }
    }
    if (!layout) {
        if (FAILED(m_dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                              format, width, height,
                                              layout.put()))) {
            return;
        }
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        layout->SetTextAlignment(centered ? DWRITE_TEXT_ALIGNMENT_CENTER
                                          : DWRITE_TEXT_ALIGNMENT_LEADING);
        layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (m_wrappedLayouts.size() >= (m_windowed ? 512u : 96u)) {
            m_wrappedLayouts.clear();
        } else if (text.size() > kLongWrappedText) {
            std::erase_if(m_wrappedLayouts, [&](const auto& cached) {
                return cached.text == text;
            });
        }
        m_wrappedLayouts.push_back({text, format, format->GetFontSize(), width,
                                    height, centered, layout});
    }
    target->DrawTextLayout({rect.left, rect.top}, layout.get(), brush);
}

float ControlPanel::WrappedHeight(const std::wstring& text,
                                  IDWriteTextFormat* format,
                                  float width) const {
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (!format) {
        return 0;
    }
    // (Measured once: the settings measure every row as they're laid out
    // and drawn.)
    WCHAR tail[48];
    swprintf_s(tail, L"\x1F%p\x1F%.1f\x1F%.2f", (void*)format,
               format->GetFontSize(), width);
    const std::wstring key =
        (text.size() > kLongWrappedText
             ? L"\x1E" + std::to_wstring(std::hash<std::wstring>{}(text))
             : text) +
        tail;
    if (const auto it = m_wrappedHeights.find(key);
        it != m_wrappedHeights.end()) {
        return it->second;
    }
    float height;
    if (text.empty() || width <= 1 ||
        FAILED(m_dwrite->CreateTextLayout(text.c_str(), (UINT32)text.size(),
                                          format, width, 10000,
                                          layout.put()))) {
        height = std::ceil(format->GetFontSize() * 1.33f);
    } else {
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        height = std::ceil(metrics.height);
    }
    if (m_wrappedHeights.size() >= 4096) {
        m_wrappedHeights.clear();
    }
    m_wrappedHeights.emplace(key, height);
    return height;
}

// Scrolling texts move while the control center is open; so do switches,
// the controls while editing (sliding to their places), and
// removed ones shrinking away.
bool ControlPanel::AnimateContents(double dt) {
    // A text scrolling under the mouse never stops (see m_idleMotion), nor
    // a text box's caret while it blinks (a few seconds after typing).
    // (Nor an icon pack's download in the settings, see IconPackProgress.)
    const bool idle = m_marqueeActive ||
                      ((m_view == View::Settings || m_view == View::Password ||
                        m_view == View::Hotspot) &&
                       CaretBlinking()) ||
                      (m_view == View::Settings &&
                       (IconPacksDownloading() ||
                        PetSoundPackDownloading()));
    bool moving = false;
    if (SpringTowards(m_viewIn, m_viewInVelocity, 1, 0.42, dt)) {
        moving = true;
    }
    if (SpringTowards(m_editAmount, m_editAmountVelocity, m_editing ? 1 : 0,
                      0.32, dt)) {
        moving = true;
    }
    for (auto& knob : m_knobs) {
        if (SpringTowards(knob.value, knob.velocity, knob.target, 0.3, dt,
                          kBounceDamping)) {
            moving = true;
        }
    }
    for (int id = 0; id < kChoiceCount; id++) {
        // Lists and pictures draw no track: their knob is never read.
        if (DropdownChoice(id) || PictureChoice(id) ||
            id == kChoiceBannerPlace) {
            continue;
        }
        const double chosen = ChoiceValue(id);
        // Buttons only (the backup's): no knob.
        if (chosen < 0) {
            continue;
        }
        if (m_choiceKnob[id] < 0) {
            m_choiceKnob[id] = chosen;
        }
        if (SpringTowards(m_choiceKnob[id], m_choiceKnobVelocity[id], chosen,
                          0.35, dt, kBounceDamping)) {
            moving = true;
        }
    }
    const double style = StyleSegmentStyle(GetIslandPref(IslandPref::Bar));
    if (m_styleKnob < 0) {
        m_styleKnob = style;
    }
    if (SpringTowards(m_styleKnob, m_styleKnobVelocity, style, 0.35, dt,
                      kBounceDamping)) {
        moving = true;
    }
    for (auto& motion : m_motions) {
        if (m_dragMoved && (int)motion.id == m_dragId) {
            // Under the mouse.
            motion.x = m_dragPoint.x - m_dragGrab.x;
            motion.y = m_dragPoint.y - m_dragGrab.y;
            motion.vx = motion.vy = 0;
            moving = true;
            continue;
        }
        for (const auto& [id, rect] : m_controlRects) {
            if (id != motion.id) {
                continue;
            }
            if (SpringTowards(motion.x, motion.vx, rect.left, 0.42, dt, 0.8)) {
                moving = true;
            }
            if (SpringTowards(motion.y, motion.vy, rect.top, 0.42, dt, 0.8)) {
                moving = true;
            }
        }
        if (SpringTowards(motion.scale, motion.vscale, 1, 0.38, dt,
                          kBounceDamping)) {
            moving = true;
        }
    }
    for (auto& ghost : m_ghosts) {
        if (SpringTowards(ghost.amount, ghost.velocity, 0, 0.26, dt)) {
            moving = true;
        }
    }
    std::erase_if(m_ghosts,
                  [](const Ghost& ghost) { return ghost.amount <= 0; });
    // A list open from a choice (see DrawDrop), the bubble of why an option
    // is dimmed and the one of what it needs: springing in and out, each
    // gone once it's out.
    if (m_dropId >= 0) {
        if (SpringTowards(m_dropAmount, m_dropVelocity, m_dropOpen ? 1 : 0,
                          0.2, dt)) {
            moving = true;
        }
        if (m_dropFirst >= 0 &&
            SpringTowards(m_dropScroll, m_dropScrollVelocity, m_dropFirst,
                          0.22, dt)) {
            moving = true;
        }
        if (!m_dropOpen && m_dropAmount <= 0) {
            m_dropId = -1;
        }
    }
    // (The undo arrow's bubble with the mouse on the arrow.)
    if (SpringTowards(m_restoreTipAmount, m_restoreTipVelocity,
                      m_hover.part == Part::RestoreNeeds ? 1 : 0, 0.18, dt)) {
        moving = true;
    }
    // (The mouse 600 ms on a shortened name or line: the whole ones in a
    // bubble, one at a time (the last one gone first), none over another
    // bubble or a list.)
    const bool infoWanted = m_infoHover >= 0 && !m_dropOpen &&
                            m_needsEntry < 0 && m_tipShown < 0 &&
                            NowSeconds() - m_infoHoverAt >= 0.6;
    if (m_infoHover >= 0 && NowSeconds() - m_infoHoverAt < 0.6) {
        moving = true;
    }
    if (infoWanted && m_infoAmount < 0.02) {
        m_infoShown = m_infoHover;
    }
    if (SpringTowards(m_infoAmount, m_infoVelocity,
                      infoWanted && m_infoShown == m_infoHover ? 1 : 0, 0.18,
                      dt)) {
        moving = true;
    }
    // (The mouse on a "?" for 300 ms: its bubble; off it and the bubble
    // for 250 ms: shut, if the mouse opened it. Not over the bubble of what
    // an option needs: the mouse is still where "Change" was.)
    // (Only a "?" drawn now: one scrolled away or gone with the mouse left
    // where it was doesn't open it again.)
    const bool tipHovered =
        m_tipHover >= 0 &&
        std::any_of(m_reasonLinks.begin(), m_reasonLinks.end(),
                    [&](const auto& link) { return link.first == m_tipHover; });
    if (tipHovered && m_tipHover != m_tipEntry && m_needsEntry < 0) {
        if (NowSeconds() - m_tipHoverAt >= 0.3) {
            OpenReasonTip(m_tipHover);
            m_tipByHover = true;
        }
        moving = true;
    } else if (!tipHovered && m_tipByHover && m_tipEntry >= 0) {
        if (NowSeconds() - m_tipHoverAt >= 0.25) {
            OpenReasonTip(-1);
        }
        moving = true;
    }
    if (m_tipShown >= 0) {
        // (Out faster when the bubble of what it needs takes its place.)
        if (SpringTowards(m_tipAmount, m_tipVelocity, m_tipEntry >= 0 ? 1 : 0,
                          m_needsEntry >= 0 ? 0.1 : 0.2, dt)) {
            moving = true;
        }
        if (m_tipEntry < 0 && m_tipAmount <= 0) {
            m_tipShown = -1;
        }
    }
    if (m_needsShown >= 0) {
        // (Growing once the "?" bubble is gone: one, then the other.)
        if (SpringTowards(m_needsAmount, m_needsVelocity,
                          m_needsEntry >= 0 && m_tipShown < 0 ? 1 : 0, 0.24,
                          dt)) {
            moving = true;
        }
        if (m_needsEntry < 0 && m_needsAmount <= 0) {
            m_needsShown = -1;
        }
    }
    const bool settingsView =
        m_view == View::Settings || m_view == View::AppPlaces;
    if (settingsView && AnimateSettings(dt)) {
        moving = true;
    }
    // What only fades or pulses, at most 30 frames a second like the texts
    // scrolling (the settings window is large: at the display's rate it
    // took most of a core): the settings' decorations, a profile just saved
    // saying so for a moment, a thin slider's icons bouncing (see
    // DrawSlider).
    const bool paced =
        idle || (settingsView && m_settingsPaced) ||
        (m_view == View::Settings && NowSeconds() - m_profileSavedAt < 1.6) ||
        NowSeconds() < g_sliderPulseUntil;
    m_idleMotion = paced && !moving;
    return moving || paced;
}

float ControlPanel::KnobFor(int key, bool on) {
    const double target = on ? 1 : 0;
    for (auto& knob : m_knobs) {
        if (knob.key == key) {
            if (knob.target != target) {
                knob.target = target;
                StartIslandAnimation();
            }
            return (float)knob.value;
        }
    }
    m_knobs.push_back({key, target, 0, target});
    return (float)target;
}

// A small button: an icon in a circle (blue when it's on), its name under it.
void ControlPanel::DrawShortcut(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush,
                                const D2D1_RECT_F& rect,
                                WCHAR glyph,
                                PCWSTR name,
                                bool active,
                                bool hover) {
    const float s = m_scale;
    const float tileRadius = ControlRadius(rect, s);
    brush->SetColor(Fg(0.08f + 0.06f * Hover(rect, hover)));
    GlassFill(target, {rect, tileRadius, tileRadius}, brush);
    const float circle = std::round(14 * s);
    const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                               rect.top + std::round(8 * s) + circle};
    DrawIconCircle(target, brush, center, circle, glyph, active);
    brush->SetColor(Fg(0.75f));
    DrawMarquee(target, brush, name, m_smallFormat.get(),
                {rect.left + std::round(4 * s), center.y + circle,
                 rect.right - std::round(4 * s),
                 rect.bottom - std::round(2 * s)},
                true);
}

// A thick slider like on macOS: filled up to the level, with a round knob,
// and optionally an icon inside its start. With the light, a thin one like
// macOS 27's (Thiago Silva's): a line filled up to the level, the icon in
// front of it (growing with the level, the sun turning) and a larger one at
// its end; both bounce a moment as the level changes. The level goes along
// SliderTrack, as for the mouse.
WCHAR VolumeGlyphFor(float level, bool muted);
