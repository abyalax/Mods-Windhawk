#pragma once
// The list open from a choice's field (see OpenDrop): under it (over it
// when there's more room above), as wide as it, each name as the field
// shows it, the chosen one marked in the accent, an icon pack's bin on its
// row; at most kDropShown rows, the rest scrolled by the wheel or the
// arrows. It grows out of the field and fades as it opens and shuts.
void ControlPanel::DrawDrop(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush) {
    m_dropRect = {};
    m_dropRows.clear();
    const int id = m_dropId;
    if (id < 0) {
        return;
    }
    // (Its row gone (another tab, a search) or dimmed: shut at once. The
    // color themes' list is the Colors option's, see kChoiceTheme.)
    bool shown = false;
    for (const auto& entry : m_settings) {
        const bool its = id == kChoiceTheme
                             ? entry.kind == SettingKind::Theme
                             : entry.kind == SettingKind::Choice &&
                                   entry.value == id;
        shown = shown || (its && entry.shown && entry.alpha >= 0.5);
    }
    if (!shown || m_choiceSegments[id].empty() || ChoiceDisabled(id)) {
        m_dropId = -1;
        m_dropOpen = false;
        m_dropAmount = m_dropVelocity = 0;
        return;
    }
    const float s = m_scale;
    const float amount = (float)std::clamp(m_dropAmount, 0.0, 1.0);
    const D2D1_RECT_F field = m_choiceSegments[id].front();
    const int count = ChoiceCount(id);
    const float row = std::round(36 * s);
    const float pad = std::round(4 * s);
    const float gap = std::round(6 * s);
    // Where it fits in the page as it shows (in the list's coordinates).
    const float viewTop = (float)m_settingsScroll.Offset();
    const float viewBottom =
        viewTop + (m_settingsViewport.bottom - m_settingsViewport.top);
    const float below = viewBottom - field.bottom - gap * 2;
    const float above = field.top - viewTop - gap * 2;
    const int most = std::min(count, kDropShown);
    const float whole = row * most + pad * 2;
    const bool up = whole > below && above > below;
    const int rows = std::clamp(
        (int)std::floor((std::min(whole, up ? above : below) - pad * 2) / row),
        1, std::max(1, most));
    m_dropShownCount = rows;
    const int last = std::max(0, count - rows);
    if (m_dropFirst < 0) {
        // (Its first frame: on the chosen one, in its middle.)
        m_dropFirst = std::clamp(ChoiceValue(id) - rows / 2, 0, last);
        m_dropScroll = m_dropFirst;
        m_dropScrollVelocity = 0;
    }
    m_dropFirst = std::clamp(m_dropFirst, 0, last);
    const float height = row * rows + pad * 2;
    const float top = up ? field.top - gap - height : field.bottom + gap;
    // (The icon packs' list wider than their field, to its left: whose each
    // pack is beside its name; the languages' too: who translated each.)
    const float wider = id == kChoiceIconPack ? 440.0f
                        : id == kChoiceLanguage || id == kChoiceNotesLanguage
                            ? 380.0f
                            : 0.0f;
    const float left =
        wider > 0
            ? std::max(m_settingsViewport.left + std::round(8 * s),
                       std::min(field.left,
                                field.right - std::round(wider * s)))
            : field.left;
    m_dropRect = {left, top, field.right, top + height};
    // The row the mouse came onto takes the arrows' place.
    const int hovered = m_hover.part == Part::DropItem ? m_hover.index : -1;
    if (hovered >= 0 && hovered != m_dropHovered) {
        m_dropKey = hovered;
    }
    m_dropHovered = hovered;
    D2D1_MATRIX_3X2_F was;
    target->GetTransform(&was);
    const float grow = 0.9f + 0.1f * amount;
    target->SetTransform(
        D2D1::Matrix3x2F::Scale(1, grow,
                                {field.left, up ? m_dropRect.bottom
                                                : m_dropRect.top}) *
        was);
    const winrt::com_ptr<ID2D1Layer> layer = LayerFor(target, kLayerPopup);
    target->PushLayer(
        D2D1::LayerParameters(RectOutset(m_dropRect, std::round(10 * s)),
                              nullptr, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                              D2D1::IdentityMatrix(), amount),
        layer.get());
    const float radius = std::round(10 * s);
    // (A soft shadow under it.)
    for (int i = 1; i <= 3; i++) {
        const float spread = std::round(2.0f * i * s);
        brush->SetColor(D2D1::ColorF(0, 0, 0, 0.05f));
        target->FillRoundedRectangle(
            {{m_dropRect.left - spread / 2, m_dropRect.top + spread / 2,
              m_dropRect.right + spread / 2, m_dropRect.bottom + spread},
             radius + spread / 2,
             radius + spread / 2},
            brush);
    }
    brush->SetColor(BgSolid(1));
    target->FillRoundedRectangle({m_dropRect, radius, radius}, brush);
    brush->SetColor(Fg(0.14f));
    target->DrawRoundedRectangle(
        {RectOutset(m_dropRect, -0.5f), radius, radius}, brush, 1);
    const bool scrolls = count > rows;
    const D2D1_RECT_F clip{m_dropRect.left, m_dropRect.top + pad,
                           m_dropRect.right, m_dropRect.bottom - pad};
    target->PushAxisAlignedClip(clip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    const int value = ChoiceValue(id);
    const float scrolled = (float)m_dropScroll;
    const int first = std::max(0, (int)std::floor(scrolled));
    for (int i = first; i < count && i <= first + rows; i++) {
        const float y = clip.top + (i - scrolled) * row;
        const D2D1_RECT_F rect{
            m_dropRect.left + pad, y,
            m_dropRect.right - pad - (scrolls ? std::round(10 * s) : 0),
            y + row};
        const bool chosen = value == i;
        const float lit = Hover(HoverKey(6820, id * 16 + i), i == m_dropKey);
        const float round = std::round(6 * s);
        if (chosen || lit > 0.01f) {
            brush->SetColor(Fg(chosen ? 0.1f + 0.05f * lit : 0.08f * lit));
            target->FillRoundedRectangle({rect, round, round}, brush);
        }
        if (id == kChoiceIconPack) {
            if (const float progress = IconPackProgress(i); progress >= 0) {
                DrawIconPackProgress(target, brush, rect, round, progress, 1);
            }
        }
        // (The chosen one: the accent's mark at its start, like Windows'.)
        if (chosen) {
            const float mark = std::round(16 * s);
            const float thick = std::max(2.0f, std::round(3 * s));
            const float middle = (rect.top + rect.bottom) / 2;
            brush->SetColor(Accent(1));
            target->FillRoundedRectangle(
                {{rect.left + std::round(2 * s), middle - mark / 2,
                  rect.left + std::round(2 * s) + thick, middle + mark / 2},
                 thick / 2,
                 thick / 2},
                brush);
        }
        // An icon pack downloaded (not downloading): its bin at the end.
        D2D1_RECT_F bin{};
        if (id == kChoiceIconPack && m_iconPackOnDisk[i] &&
            IconPackProgress(i) < 0) {
            const float inset = std::round(6 * s);
            const float size = row - 2 * inset;
            bin = {rect.right - inset - size, rect.top + inset,
                   rect.right - inset, rect.bottom - inset};
        }
        DrawChoiceName(target, brush, id, i,
                       {rect.left + std::round(12 * s), rect.top,
                        bin.right > bin.left ? bin.left - std::round(6 * s)
                                             : rect.right - std::round(8 * s),
                        rect.bottom},
                       chosen ? 0.95f : 0.75f, 1);
        if (bin.right > bin.left) {
            const float glow =
                Hover(HoverKey(6810, i), m_hover.part == Part::IconPackDelete &&
                                             m_hover.index == i);
            const float binRound = (bin.bottom - bin.top) / 2;
            brush->SetColor(Fg(0.06f + 0.14f * glow));
            GlassFill(target, {bin, binRound, binRound}, brush);
            const WCHAR trash = 0xE74D;
            brush->SetColor(Fg(0.6f + 0.35f * glow));
            DrawGlyph(target, &trash, 1, m_smallIconFormat.get(), bin, brush);
        }
        // (Only what shows of it takes the mouse.)
        const D2D1_RECT_F seen{rect.left, std::max(rect.top, clip.top),
                               rect.right, std::min(rect.bottom, clip.bottom)};
        if (seen.bottom > seen.top) {
            m_dropRows.push_back({i, seen, bin});
        }
    }
    target->PopAxisAlignedClip();
    // (More than it shows: a bar like the page's, a faint track and its
    // thumb, wider with the mouse near it or holding it; see DragDropBar.)
    m_dropBar = {};
    if (scrolls) {
        const float track = clip.bottom - clip.top;
        const float thumb =
            std::max(std::round(16 * s), track * rows / (float)count);
        const float at =
            clip.top + (track - thumb) * (float)(m_dropScroll / last);
        const float wide =
            Hover(HoverKey(6822, id),
                  m_hover.part == Part::DropBar || m_dropBarDrag);
        const float width = std::round((3 + 4 * wide) * s);
        const float right = m_dropRect.right - pad;
        brush->SetColor(Fg(0.06f + 0.06f * wide));
        target->FillRoundedRectangle(
            {{right - width, clip.top, right, clip.bottom},
             width / 2,
             width / 2},
            brush);
        brush->SetColor(Fg(0.3f + 0.25f * wide));
        target->FillRoundedRectangle(
            {{right - width, at, right, at + thumb}, width / 2, width / 2},
            brush);
        m_dropBar = {right - std::round(14 * s), clip.top, m_dropRect.right,
                     clip.bottom};
        m_dropThumbTop = at;
        m_dropThumbHeight = thumb;
    }
    target->PopLayer();
    target->SetTransform(was);
    // (Shutting: it takes the mouse no more.)
    if (!m_dropOpen) {
        m_dropRect = m_dropBar = {};
        m_dropRows.clear();
    }
}

// A choice's list opened from its field (the bubbles shut): on the chosen
// row, placed where it shows on its first frame (see DrawDrop).
void ControlPanel::OpenDrop(int id) {
    if (m_dropId != id) {
        m_dropAmount = m_dropVelocity = 0;
    }
    m_dropId = id;
    m_dropOpen = true;
    m_dropFirst = -1;
    m_dropKey = ChoiceValue(id);
    m_dropHovered = -1;
    m_dropWheel = 0;
    OpenReasonTip(-1);
    m_needsEntry = -1;
    StartIslandAnimation();
}

void ControlPanel::CloseDrop() {
    m_dropOpen = false;
    StartIslandAnimation();
}

// The list scrolled as little as it takes to show `index`.
void ControlPanel::ScrollDropTo(int index) {
    if (m_dropFirst < 0) {
        return;
    }
    const int rows = std::max(1, m_dropShownCount);
    if (index < m_dropFirst) {
        m_dropFirst = index;
    } else if (index >= m_dropFirst + rows) {
        m_dropFirst = index - rows + 1;
    }
    m_dropFirst =
        std::clamp(m_dropFirst, 0, std::max(0, ChoiceCount(m_dropId) - rows));
}

void ControlPanel::DrawButton(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              const D2D1_RECT_F& rect,
                              PCWSTR text,
                              bool main,
                              bool hover) {
    const float round = (rect.bottom - rect.top) / 2;
    const float lit = Hover(rect, hover);
    brush->SetColor(main ? Accent(0.85f + 0.15f * lit)
                         : Fg(0.1f + 0.08f * lit));
    GlassFill(target, {rect, round, round}, brush);
    brush->SetColor(main ? AccentInk(1) : Fg(0.9f));
    target->DrawText(text, (UINT32)wcslen(text), m_linkFormat.get(), rect,
                     brush);
}

void ControlPanel::SwitchTab(int tab) {
    m_settingsTab = tab;
    m_search.clear();
    m_searchEdit.Reset();
    SettleNewPage();
}

void ControlPanel::SettleNewPage() {
    m_settingsScroll.Reset();
    OnSearchChanged();
    SettleSettings();
    m_tabFade = 0;
    m_tabFadeVelocity = 0;
}

// Shows an option: its tab, scrolled to it, its card glowing a moment.
void ControlPanel::GoToSetting(const SettingTarget& target) {
    for (size_t i = 0; i < m_settings.size(); i++) {
        const SettingEntry& entry = m_settings[i];
        if (entry.kind != target.kind || entry.value != target.value) {
            continue;
        }
        SwitchTab(SettingSectionTab(entry.section));
        // (The order is the strip on top of the page, always in view: its
        // "+ Line" chip glows instead of a card.)
        if (target.kind == SettingKind::Order) {
            m_addGlowAt = NowSeconds();
            StartIslandAnimation();
            return;
        }
        const double top = m_settings[i].rect.top - m_cardPad -
                           std::round(24 * m_scale);
        m_settingsScroll.target =
            std::clamp(top, 0.0, (double)m_settingsScroll.Max());
        m_flashEntry = (int)i;
        m_flashAt = NowSeconds();
        StartIslandAnimation();
        return;
    }
}

// What a step of the setup assistant shows: its text, its own choice, and
// a few options of other tabs as they are there.
bool ControlPanel::SetupShows(int step, const SettingEntry& entry) {
    struct Shown {
        int step;
        SettingKind kind;
        int value;
    };
    using Kind = SettingKind;
    static constexpr Shown kShown[] = {
        {kSetupStyle, Kind::Choice, kChoiceSetupStyle},
        {kSetupPill, Kind::Choice, kChoiceSetupItems},
        {kSetupHiding, Kind::Choice, kChoiceSetupHide},
        {kSetupHiding, Kind::Pref, (int)IslandPref::ShortcutNotifications},
        {kSetupHiding, Kind::Pref, (int)IslandPref::ShortcutControl},
        {kSetupHiding, Kind::Pref, (int)IslandPref::Banner},
        {kSetupHiding, Kind::Pref, (int)IslandPref::HideWindowsBanners},
        {kSetupLook, Kind::Choice, kChoiceSetupTheme},
        {kSetupLook, Kind::Pref, (int)IslandPref::WindowColor},
        {kSetupLook, Kind::Pref, (int)IslandPref::LiquidGlass},
        {kSetupLook, Kind::Dock, 0},
    };
    return entry.kind == SettingKind::Setup ||
           std::any_of(std::begin(kShown), std::end(kShown),
                       [&](const Shown& shown) {
                           return shown.step == step &&
                                  shown.kind == entry.kind &&
                                  shown.value == entry.value;
                       });
}

// The setup assistant's text for its step: what it's about, a line each,
// the last one where to find more; on the last step, what was chosen, each
// line a link to its option.
std::vector<ControlPanel::NoteLine> ControlPanel::SetupLines() const {
    std::vector<NoteLine> lines;
    auto add = [&](PCWSTR english, PCWSTR portuguese) {
        lines.push_back({Tr(english, portuguese), false, {}});
    };
    auto more = [&](std::initializer_list<int> tabs) {
        std::wstring names;
        for (int tab : tabs) {
            names += (names.empty() ? L"" : L", ") +
                     std::wstring(SettingTabTitle(tab));
        }
        std::wstring text = Tr(L"More options in: %s", L"Mais opções em: %s");
        if (const size_t at = text.find(L"%s"); at != std::wstring::npos) {
            text.replace(at, 2, names);
        }
        lines.push_back({text, false, {}});
    };
    switch (m_setup.step) {
        case kSetupWelcome:
            add(L"The island is the pill at the top of the screen: the clock, "
                L"the control center, your notifications and what's playing",
                L"A ilha é a pílula no topo da tela: o relógio, a central de "
                L"controle, suas notificações e o que está tocando");
            add(L"A click on an item opens it; when you don't use it, the "
                L"pill can shrink into a thin line",
                L"Um clique num item abre ele; quando você não a usa, a "
                L"pílula pode encolher numa linha fina");
            add(L"A right click on the island shows a gear: it opens these "
                L"settings",
                L"Um clique com o botão direito na ilha mostra uma "
                L"engrenagem: ela abre estas configurações");
            add(L"The dock is optional: it takes the taskbar's place, and "
                L"it's chosen in Windhawk",
                L"A dock é opcional: ela fica no lugar da barra de tarefas, e "
                L"é escolhida no Windhawk");
            add(L"This assistant sets the main choices in a few steps, and "
                L"each one changes the island at once; everything else is in "
                L"the tabs on the left",
                L"Este assistente define as escolhas principais em poucos "
                L"passos, e cada uma muda a ilha na hora; todo o resto fica "
                L"nas abas à esquerda");
            break;
        case kSetupStyle:
            add(L"Island: a pill floating at the top, the windows go under it",
                L"Ilha: uma pílula flutuando no topo, as janelas passam por "
                L"baixo dela");
            add(L"Fixed: joined to the top edge, keeping its room (the "
                L"windows stay below it)",
                L"Fixa: presa na borda de cima, guardando o espaço dela (as "
                L"janelas ficam abaixo)");
            add(L"Bar: along the whole top edge, like macOS' menu bar",
                L"Barra: ao longo de toda a borda de cima, como a barra de "
                L"menus do macOS");
            more({kTabStyle, kTabPlace});
            break;
        case kSetupPill:
            add(L"Essential: the clock, the battery, the control center, the "
                L"volume, the notifications' bell and what's playing",
                L"Essencial: o relógio, a bateria, a central de controle, o "
                L"volume, o sino das notificações e o que está tocando");
            add(L"Everyday: also the next event, the weather (goes online), "
                L"the timer, your folders, the apps with notifications and "
                L"the song's cover",
                L"Dia a dia: também o próximo evento, o clima (acessa a "
                L"internet), o timer, suas pastas, os apps com notificações e "
                L"a capa da música");
            add(L"Everything: most of the items, from notes and tasks to the "
                L"network's speed",
                L"Tudo: quase todos os itens, de anotações e tarefas à "
                L"velocidade da rede");
            add(L"Keep as it is: the items the pill had before",
                L"Manter como está: os itens que a pílula tinha antes");
            more({kTabSystem, kTabDesktop, kTabTools});
            break;
        case kSetupHiding:
            add(L"The pill can stay, or become a thin line while the mouse is "
                L"away or while a window is maximized; the mouse on the line "
                L"brings it back",
                L"A pílula pode ficar, ou virar uma linha fina enquanto o "
                L"mouse está longe ou enquanto uma janela está maximizada; o "
                L"mouse na linha a traz de volta");
            add(L"Banners show each new notification coming out of the pill",
                L"Os avisos mostram cada notificação nova saindo da pílula");
            add(L"Win+N and Win+A can open the island's notifications and "
                L"control center instead of Windows'",
                L"Win+N e Win+A podem abrir as notificações e a central de "
                L"controle da ilha no lugar das do Windows");
            more({kTabHide, kTabNotifications, kTabBanners});
            break;
        case kSetupLook:
            add(L"Colors: like Windows (light or dark with it), always light "
                L"or always dark, or the colors of the app in front",
                L"Cores: como o Windows (claro ou escuro junto com ele), "
                L"sempre claro ou sempre escuro, ou as cores do app da "
                L"frente");
            add(L"Glass: see-through and blurred, like on macOS",
                L"Vidro: transparente e desfocado, como no macOS");
            add(L"The dock is chosen in Windhawk, in this mod's settings: "
                L"Taskbar (the dock, the Windows taskbar transparent or with "
                L"only the apps, or unchanged); the island can't change it",
                L"A dock é escolhida no Windhawk, nas configurações deste "
                L"mod: Barra de tarefas (a dock, a barra do Windows "
                L"transparente ou só com os apps, ou sem mudanças); a ilha "
                L"não consegue mudar isso");
            more({kTabLook, kTabIcons});
            break;
        default: {
            auto chosen = [&](const std::wstring& name,
                              const std::wstring& value,
                              SettingTarget target) {
                lines.push_back({name + L": " + value, false, target});
            };
            auto onOff = [](IslandPref pref) {
                return GetIslandPref(pref) ? Tr(L"on", L"ligado")
                                           : Tr(L"off", L"desligado");
            };
            auto pref = [&](IslandPref option) {
                const IslandPrefInfo& info = kIslandPrefs[(int)option];
                chosen(Tr(info.english, info.portuguese), onOff(option),
                       {SettingKind::Pref, (int)option});
            };
            chosen(Tr(L"Style", L"Estilo"),
                   ChoiceOption(kChoiceSetupStyle,
                                ChoiceValue(kChoiceSetupStyle)),
                   {SettingKind::Style, 0});
            chosen(Tr(L"Items on the pill", L"Itens na pílula"),
                   ChoiceOption(kChoiceSetupItems,
                                ChoiceValue(kChoiceSetupItems)),
                   {SettingKind::Pref, (int)IslandPref::Network});
            const int hide = ChoiceValue(kChoiceSetupHide);
            chosen(SettingTabTitle(kTabHide),
                   ChoiceDisabled(kChoiceSetupHide)
                       ? DisabledReason(kDisabledChoice + kChoiceSetupHide)
                   : hide >= 0
                       ? ChoiceOption(kChoiceSetupHide, hide)
                       : ChoiceOption(kChoiceHideWhen,
                                      g_settings.islandHideWhen),
                   {SettingKind::Pref, (int)IslandPref::AutoHide});
            pref(IslandPref::Banner);
            pref(IslandPref::HideWindowsBanners);
            pref(IslandPref::ShortcutNotifications);
            pref(IslandPref::ShortcutControl);
            chosen(Tr(L"Colors", L"Cores"), ThemeName(g_themeIndex),
                   {SettingKind::Theme, 0});
            pref(IslandPref::WindowColor);
            chosen(Tr(L"Glass", L"Vidro"), onOff(IslandPref::LiquidGlass),
                   {SettingKind::Pref, (int)IslandPref::LiquidGlass});
            add(L"Finish keeps all of it; Cancel puts back what was there "
                L"before",
                L"Concluir mantém tudo isso; Cancelar volta o que havia "
                L"antes");
            break;
        }
    }
    return lines;
}

// A step of the setup assistant, shown like another tab: its options in
// place at once, fading in together.
void ControlPanel::ShowSetupStep(int step) {
    m_setup.step = std::clamp(step, 0, kSetupSteps - 1);
    SettleNewPage();
}

// A set of the pill's items (see kSetupItems), or "Keep as it is": the
// items as the assistant found them.
void ControlPanel::ChooseSetupItems(int set) {
    for (size_t i = 0; i < std::size(kSetupItems); i++) {
        const IslandPref pref = kSetupItems[i];
        const int value = set < (int)std::size(kSetupItemSets)
                              ? (int)(i < kSetupItemSets[set])
                              : m_setup.from[(int)pref];
        if (GetIslandPref(pref) != value) {
            SetIslandPref(pref, value);
        }
    }
}

// The setup assistant's buttons (Enter is its next one, Escape its
// Cancel): a step back or on; Finish keeps what was chosen, Skip and Cancel
// put it back, both then on the first tab.
void ControlPanel::PressSetupButton(int button) {
    if (button == kSetupBack && m_setup.step > kSetupWelcome) {
        ShowSetupStep(m_setup.step - 1);
        return;
    }
    if (button == kSetupNext && m_setup.step < kSetupDone) {
        ShowSetupStep(m_setup.step + 1);
        return;
    }
    if (button != kSetupBack) {
        EndSetup(button == kSetupCancel);
        GoToTab(kTabGeneral);
    }
}

// The setup assistant ended: with `cancel`, every option it found otherwise
// is put back, the last first (not into another profile that took over
// meanwhile, by its app or by hand). Either way, it's done on this account:
// it doesn't open by itself again.
void ControlPanel::EndSetup(bool cancel) {
    if (cancel && m_setup.profile == g_activeProfile) {
        for (size_t i = m_setup.from.size(); i-- > 0;) {
            if (GetIslandPref((IslandPref)i) != m_setup.from[i]) {
                SetIslandPref((IslandPref)i, m_setup.from[i]);
            }
        }
        StartIslandAnimation();
    }
    m_setup.from.clear();
    SetUserStringValue(L"setupDone", L"" WH_MOD_VERSION);
}

// The search box: a magnifier, what's typed (or a hint) with the caret, and
// an "x" to clear it. Typing anywhere in the settings goes there.
void ControlPanel::DrawSearchField(ID2D1RenderTarget* target,
                                   ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    const D2D1_RECT_F& field = m_searchField;
    const float radius = (field.bottom - field.top) / 2;
    brush->SetColor(
        Fg(0.08f + 0.03f * Hover(field, m_hover.part == Part::SearchField)));
    GlassFill(target, {field, radius, radius}, brush);
    if (!m_search.empty()) {
        brush->SetColor(Accent(0.9f));
        DrawInsetEdge(target, field, radius, brush, 1.5f, 0.75f);
    }
    const float icon = std::round(30 * s);
    const WCHAR magnifier = 0xE721;
    brush->SetColor(Fg(0.5f));
    DrawGlyph(target, &magnifier, 1, m_smallIconFormat.get(),
              {field.left + std::round(2 * s), field.top,
               field.left + std::round(2 * s) + icon, field.bottom},
              brush);
    const D2D1_RECT_F textRect{
        field.left + icon, field.top,
        m_search.empty() ? field.right - radius : m_searchClear.left,
        field.bottom};
    float caretX = textRect.left;
    if (m_search.empty()) {
        PCWSTR hint = Tr(L"Search", L"Buscar");
        brush->SetColor(Fg(0.4f));
        target->DrawText(hint, (UINT32)wcslen(hint), m_subtitleFormat.get(),
                         textRect, brush);
        m_searchEdit.layout = nullptr;
    } else {
        caretX = DrawLineEdit(target, brush, m_dwrite,
                              m_subtitleFormat.get(), textRect, m_search,
                              m_searchEdit, Fg(0.95f));
        const float circle = std::round(8 * s);
        const D2D1_POINT_2F center{
            (m_searchClear.left + m_searchClear.right) / 2,
            (m_searchClear.top + m_searchClear.bottom) / 2};
        brush->SetColor(Fg(
            0.2f + 0.15f * Hover(m_searchClear, m_hover.part == Part::SearchClear)));
        GlassFillEllipse(target, {center, circle, circle}, brush);
        const WCHAR clear = 0xE894;
        brush->SetColor(Fg(0.95f));
        DrawGlyph(target, &clear, 1, m_badgeFormat.get(),
                  {center.x - circle, center.y - circle,
                   center.x + circle, center.y + circle},
                  brush);
    }
    const float middle = (field.top + field.bottom) / 2;
    brush->SetColor(CaretColor());
    target->FillRectangle({caretX + 1, middle - std::round(7 * s),
                           caretX + 2.5f, middle + std::round(7 * s)},
                          brush);
}

// One entry of the settings, at its place in the list.
void ControlPanel::DrawSettingEntry(ID2D1RenderTarget* target,
                                    ID2D1SolidColorBrush* brush,
                                    const SettingEntry& entry) {
    const float s = m_scale;
    const float icon = std::round(36 * s);
    // The name on its lines: over a selector or a slider (entry.head), or
    // beside its control (up to `right`).
    const std::wstring entryName = SettingName(entry);
    const std::wstring entryDescription = SettingDescription(entry);
    // (Shortened: where they're drawn kept, for the bubble with the whole
    // ones, see FollowInfoHover.)
    const bool shortened =
        m_windowed && (SettingName(entry, true) != entryName ||
                       SettingDescription(entry, true) != entryDescription);
    const int entryIndex = (int)(&entry - m_settings.data());
    // Each option on a card of its own (the one gone to glowing a moment).
    if (entry.kind != SettingKind::Label) {
        const D2D1_RECT_F card = CardOf(entry.rect);
        const float radius = std::round(6 * s);
        DrawSettingCard(target, brush, card);
        const double since = NowSeconds() - m_flashAt;
        if (m_flashEntry == entryIndex && since < kFlashSeconds) {
            brush->SetColor(Accent(1 - (float)(since / kFlashSeconds)));
            target->DrawRoundedRectangle(
                {{card.left + 1, card.top + 1, card.right - 1,
                  card.bottom - 1},
                 radius,
                 radius},
                brush, 2);
        }
    }
    auto label = [&](const D2D1_RECT_F& row, WCHAR glyph, float right,
                     D2D1_COLOR_F color) {
        const D2D1_RECT_F head{
            row.left, row.top, entry.head > 0 ? row.right : right,
            entry.head > 0 ? row.top + entry.head : row.bottom};
        brush->SetColor(color);
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {head.left, head.top, head.left + icon, head.bottom},
                  brush);
        const D2D1_RECT_F text{head.left + icon, head.top,
                               head.right - std::round(8 * s), head.bottom};
        // (A dimmed option's name leaves room for its lock, see
        // DrawReasonMark.)
        const float mark = ReasonMarkRoom(entry);
        if (entryDescription.empty()) {
            const D2D1_RECT_F name{text.left, text.top, text.right - mark,
                                   text.bottom};
            if (shortened) {
                m_infoTexts.push_back({entryIndex, name});
            }
            DrawWrapped(target, brush, entryName, m_subtitleFormat.get(), name);
            DrawReasonMark(target, brush, entry, entryName, name);
            DrawRestoreMark(target, brush, entry, entryName, name);
            return;
        }
        // The name with what it does under it, together in the middle.
        const float width = text.right - text.left;
        const float gap = std::round(2 * s);
        const float nameHeight =
            WrappedHeight(entryName, m_subtitleFormat.get(), width - mark);
        const float descriptionHeight =
            gap + WrappedHeight(entryDescription, m_smallFormat.get(), width);
        const float top = std::round(
            (text.top + text.bottom - nameHeight - descriptionHeight) / 2);
        const D2D1_RECT_F name{text.left, top, text.right - mark,
                               top + nameHeight};
        if (shortened) {
            m_infoTexts.push_back(
                {entryIndex, {text.left, top, text.right,
                         top + nameHeight + descriptionHeight}});
        }
        DrawWrapped(target, brush, entryName, m_subtitleFormat.get(), name);
        DrawReasonMark(target, brush, entry, entryName, name);
        DrawRestoreMark(target, brush, entry, entryName, name);
        brush->SetColor({color.r, color.g, color.b, color.a * 0.62f});
        DrawWrapped(target, brush, entryDescription, m_smallFormat.get(),
                    {text.left, top + nameHeight + gap, text.right,
                     top + nameHeight + descriptionHeight});
    };
    switch (entry.kind) {
        case SettingKind::Label: {
            PCWSTR text = Tr(SettingSectionTitle(entry.section, true),
                             SettingSectionTitle(entry.section, false));
            const D2D1_RECT_F& row = entry.rect;
            // (In the window: a group's title, like Windows' Settings.)
            brush->SetColor(Fg(m_windowed ? 0.9f : 0.5f));
            target->DrawText(
                text, (UINT32)wcslen(text),
                m_windowed ? m_sectionFormat.get() : m_smallFormat.get(),
                {row.left + std::round(6 * s), row.top + std::round(6 * s),
                 row.right, row.bottom},
                brush);
            // The profiles' "+".
            if (entry.section == kSectionProfiles &&
                m_profileAdd.right > m_profileAdd.left) {
                const D2D1_POINT_2F center{
                    (m_profileAdd.left + m_profileAdd.right) / 2,
                    (m_profileAdd.top + m_profileAdd.bottom) / 2};
                const float radius =
                    (m_profileAdd.right - m_profileAdd.left) / 2;
                const float lit = Hover(m_profileAdd,
                                        m_hover.part == Part::ProfileAdd);
                brush->SetColor(Fg(0.08f + 0.1f * lit));
                GlassFillEllipse(target, {center, radius, radius}, brush);
                const WCHAR plus = 0xE710;
                brush->SetColor(Fg(0.9f));
                DrawGlyph(target, &plus, 1, m_badgeFormat.get(), m_profileAdd,
                          brush);
            }
            break;
        }
        case SettingKind::Style:
            // The style: the pill, the pill keeping its room or the bar, the
            // chosen one lit (sliding).
            {
                const IslandPrefInfo& info = kIslandPrefs[(int)IslandPref::Bar];
                label(m_styleRow, info.glyph,
                      m_styleSegments[0].left - std::round(8 * s), Fg(0.95f));
                const int chosenSegment =
                    StyleSegmentStyle(GetIslandPref(IslandPref::Bar));
                const float knob = (float)std::clamp(
                    m_styleKnob < 0 ? (double)chosenSegment : m_styleKnob,
                    -0.05, 2.05);
                DrawSegmentTrack(target, brush, m_styleSegments[0],
                                 m_styleSegments[2], knob,
                                 m_hover.part == Part::StyleSegment, true, 1);
                for (int i = 0; i < 3; i++) {
                    PCWSTR name = i == 0   ? Tr(L"Pill", L"Pílula")
                                  : i == 1 ? Tr(L"Fixed", L"Fixa")
                                           : Tr(L"Bar", L"Barra");
                    const bool chosen = chosenSegment == i;
                    const D2D1_RECT_F& part = m_styleSegments[i];
                    const float middle = (part.top + part.bottom) / 2;
                    const D2D1_RECT_F sketch{
                        part.left + std::round(10 * s),
                        middle - std::round(8 * s),
                        part.left + std::round(34 * s),
                        middle + std::round(8 * s)};
                    DrawShapeSketch(target, brush, sketch,
                                    (ShapeSketch)i, chosen ? 1.0f : 0.6f);
                    brush->SetColor(Fg(chosen ? 0.95f : 0.55f));
                    target->DrawText(
                        name, (UINT32)wcslen(name), m_linkFormat.get(),
                        {sketch.right + std::round(2 * s), part.top,
                         part.right - std::round(6 * s), part.bottom},
                        brush);
                }
            }
            break;
        case SettingKind::Choice:
            // A few choices, the chosen one lit (sliding), like the style.
            {
                const int id = entry.value;
                const auto& segments = m_choiceSegments[id];
                if (segments.empty()) {
                    break;
                }
                const float opacity = ChoiceDisabled(id) ? 0.4f : 1.0f;
                // Your own colors hard to read: said instead of the name.
                const bool hardToRead =
                    id == kChoiceColors && CustomColorsHardToRead();
                const WCHAR glyph = hardToRead                  ? 0xE7BA
                                    : id == kChoiceAnimationLevel ? 0xE9E9
                                    : id == kChoiceFrameRate    ? 0xE916
                                    : id == kChoiceBackup       ? 0xE8F1
                                    : id == kChoiceColors       ? 0xE790
                                    : id == kChoiceDateOrder    ? 0xE787
                                    : id == kChoiceClockFormat  ? 0xE823
                                    : id == kChoiceWeatherUnit  ? 0xE753
                                    : id == kChoiceWeatherIcons ? 0xE753
                                    : id == kChoiceIconPack     ? 0xE91B
                                    : id == kChoiceIconColors   ? 0xE790
                                    : id == kChoiceIconFolder   ? 0xE8B7
                                    : id == kChoiceTrayStyle    ? 0xE712
                                    : id == kChoiceWallpaper    ? 0xE8B9
                                    : id == kChoiceNotches      ? 0xECA5
                                    : id == kChoiceNotchOpen    ? 0xE8A7
                                    : id == kChoiceHideWhen     ? 0xE89F
                                    : id == kChoiceLineClick    ? 0xE962
                                    : id == kChoiceLineFade     ? 0xE7B3
                                    : id == kChoiceBarSide      ? 0xE8E4
                                    : id == kChoiceTextFont     ? 0xE8D2
                                    : id == kChoiceClockFont    ? 0xE823
                                    : id == kChoiceBatteryRing  ? 0xE83F
                                    : id == kChoiceBarAlign     ? 0xE8E2
                                    : id == kChoiceMediaStyle   ? 0xE790
                                    : id == kChoiceBarInnerCorners ? 0xE71A
                                    : id == kChoiceBannerSize ||
                                              id == kChoiceBannerWidth
                                        ? 0xE8E9
                                    : id == kChoiceBannerCorners ? 0xE71A
                                    : id == kChoiceBannerPlace  ? 0xE81E
                                    : id == kChoiceBannerTime   ? 0xE916
                                    : id == kChoiceBrightnessStep ? 0xE706
                                    : id == kChoiceShelfLimit   ? 0xE7B8
                                    : id == kChoiceEyeTheme ||
                                              id == kChoiceToothlessEyeTheme ||
                                              id == kChoiceToothlessBody
                                        ? 0xE790
                                    : id == kChoiceEyeShape     ? 0xE7B3
                                    : id == kChoiceAiPillLimit ||
                                              id == kChoiceAiPillShows
                                        ? kGlyphAiUsage
                                    : id == kChoiceFolderDrag   ? 0xE8C8
                                    : id == kChoiceLanguage ||
                                              id == kChoiceNotesLanguage ||
                                              id == kChoiceTranslate
                                        ? 0xE774
                                    : id == kChoiceFillColor    ? 0xE896
                                    : id == kChoiceFillCopyColor ? 0xE8C8
                                    : id == kChoiceFillChargeColor ? 0xE83E
                                    : id == kChoicePetColor ? 0xE790
                                    : id == kChoiceViceColors ? 0xE790
                                    : id == kChoicePetPersonality ? 0xE76E
                                    : id == kChoicePetCarePace ? 0xEB52
                                    : id == kChoiceBatteryChargeColor ? 0xE83E
                                    : id == kChoiceFillStyle    ? 0xE9E9
                                    : id == kChoiceLyricsSize   ? 0xE8E9
                                    : id == kChoiceLyricsWidth  ? 0xE8E9
                                    : id == kChoiceLyricsColor  ? 0xE790
                                    : id == kChoiceVisualizerColor ? 0xE790
                                    : id == kChoiceRecycleMinSize ? 0xE74D
                                    : id == kChoiceSetupStyle   ? 0xE7C4
                                    : id == kChoiceSetupItems   ? 0xE8FD
                                    : id == kChoiceSetupHide    ? 0xE89F
                                    : id == kChoiceSetupTheme   ? 0xE790
                                                                : 0;
                // (Hard to read: in orange, like a warning.)
                label(m_choiceRow[id], glyph,
                      ChoiceBeside(id) || id == kChoiceBannerPlace
                          ? segments.front().left - std::round(8 * s)
                          : m_choiceRow[id].right,
                      hardToRead ? D2D1::ColorF(1.0f, 0.62f, 0.04f, opacity)
                                 : Fg(0.95f * opacity));
                if (id == kChoiceBannerPlace || PictureChoice(id)) {
                    DrawChoicePictures(target, brush, id, opacity);
                    break;
                }
                if (DropdownChoice(id)) {
                    DrawChoiceField(target, brush, id, opacity);
                    break;
                }
                // A choice whose names took more than one row: buttons side
                // by side, each with its whole name, the chosen one ringed.
                if (segments.back().top > segments.front().top) {
                    const float between = std::round(6 * s);
                    for (size_t i = 0; i < segments.size(); i++) {
                        const D2D1_RECT_F button{
                            segments[i].left + between / 2, segments[i].top,
                            segments[i].right - between / 2,
                            segments[i].bottom};
                        const float radius = (button.bottom - button.top) / 2;
                        const bool chosen = ChoiceValue(id) == (int)i;
                        const float hover = Hover(
                            button, m_hover.part == Part::ChoiceSegment &&
                                        m_hover.index == id * 16 + (int)i);
                        brush->SetColor(Fg((chosen ? 0.16f : 0.08f + 0.06f * hover) *
                                           opacity));
                        GlassFill(target, {button, radius, radius}, brush);
                        const float chosenAmount =
                            Hover(HoverKey(6800, id * 16 + (int)i), chosen,
                                  chosen ? 1 : 0);
                        if (chosenAmount > 0.01f) {
                            DrawChosenRing(target, brush, button, radius,
                                           chosenAmount * opacity);
                        }
                        const float textLeft = button.left + std::round(8 * s);
                        const std::wstring option = ChoiceOption(id, (int)i);
                        brush->SetColor(Fg((chosen ? 0.95f : 0.7f) * opacity));
                        DrawMarquee(target, brush, option, m_linkFormat.get(),
                                    {textLeft, button.top,
                                     button.right - std::round(8 * s),
                                     button.bottom},
                                    false);
                    }
                    break;
                }
                const bool hover = m_hover.part == Part::ChoiceSegment &&
                                   m_hover.index / 16 == id;
                // Buttons (none chosen): lit under the mouse only.
                const bool buttons = ChoiceValue(id) < 0;
                const float knob =
                    buttons ? (float)(m_hover.index % 16)
                            : (float)std::clamp(
                                  m_choiceKnob[id] < 0 ? (double)ChoiceValue(id)
                                                       : m_choiceKnob[id],
                                  -0.05, segments.size() - 0.95);
                DrawSegmentTrack(target, brush, segments.front(),
                                 segments.back(), knob, hover,
                                 !buttons || hover, opacity);
                for (size_t i = 0; i < segments.size(); i++) {
                    const std::wstring option = ChoiceOption(id, (int)i);
                    const bool chosen = buttons || ChoiceValue(id) == (int)i;
                    D2D1_RECT_F textRect = segments[i];
                    // The custom colors: a dot of each before its name.
                    if (id == kChoiceColors) {
                        const float dot = std::round(4 * s);
                        const D2D1_POINT_2F at{
                            segments[i].left + std::round(9 * s),
                            (segments[i].top + segments[i].bottom) / 2};
                        float parts[3];
                        CustomColorParts(g_customColors[i], parts);
                        brush->SetColor(D2D1::ColorF(parts[0], parts[1],
                                                     parts[2], opacity));
                        target->FillEllipse({at, dot, dot}, brush);
                        brush->SetColor(Fg(0.4f * opacity));
                        target->DrawEllipse({at, dot, dot}, brush, 1);
                        textRect.left = at.x + dot;
                        // The one hard to read on the fill: ringed in orange.
                        if (CustomColorHardToRead((int)i)) {
                            const float inset = std::round(2 * s);
                            const D2D1_RECT_F ring{
                                segments[i].left + inset,
                                segments[i].top + inset,
                                segments[i].right - inset,
                                segments[i].bottom - inset};
                            const float ringRadius =
                                (ring.bottom - ring.top) / 2;
                            brush->SetColor(
                                D2D1::ColorF(1.0f, 0.62f, 0.04f, opacity));
                            target->DrawRoundedRectangle(
                                {ring, ringRadius, ringRadius}, brush,
                                std::max(1.0f, std::round(1.5f * s)));
                        }
                    }
                    brush->SetColor(Fg((chosen ? 0.95f : 0.55f) * opacity));
                    target->DrawText(option.c_str(), (UINT32)option.size(),
                                     m_linkFormat.get(), textRect, brush);
                }
            }
            break;
        case SettingKind::Theme:
            // The colors: the chosen one in its list's field (its swatch
            // and its name, see DrawChoiceName).
            {
                const IslandPrefInfo& info =
                    kIslandPrefs[(int)IslandPref::Theme];
                const auto& field = m_choiceSegments[kChoiceTheme];
                if (field.empty()) {
                    break;
                }
                label(m_themeRow, info.glyph,
                      field[0].left - std::round(8 * s), Fg(0.95f));
                DrawChoiceField(target, brush, kChoiceTheme, 1.0f);
            }
            break;
        case SettingKind::Place:
            // The place, for all apps (not for the bar or the notches,
            // always at the top).
            {
                const bool bar = g_settings.islandBar;
                const bool notches = NotchCountWanted() > 0;
                const float opacity = bar || notches ? 0.4f : 1.0f;
                label(m_placeRow, 0xE81E, m_placeGrid.left,
                      Fg(0.95f * opacity));
                DrawPlaceGrid(
                    target, brush, m_placeGrid, g_islandPlace.x,
                    g_islandPlace.y,
                    m_hover.part == Part::PlaceDot ? m_hover.index : -1,
                    opacity);
            }
            break;
        case SettingKind::AppPlaces:
            // The places per app (not for the Island style's notches, see
            // PerAppPlacesOn).
            {
                const bool bar = !PerAppPlacesOn();
                const float opacity = bar ? 0.4f : 1.0f;
                DrawLitBack(target, brush, m_appPlacesRow, std::round(10 * s),
                            Hover(m_appPlacesRow,
                                  !bar && m_hover.part == Part::AppPlacesRow));
                label(m_appPlacesRow, 0xE8A9,
                      m_appPlacesRow.right - std::round(24 * s),
                      Fg(0.95f * opacity));
                brush->SetColor(Fg(0.5f * opacity));
                const WCHAR chevron = kGlyphNext;
                DrawGlyph(target, &chevron, 1, m_iconFormat.get(),
                          {m_appPlacesRow.right - std::round(28 * s),
                           m_appPlacesRow.top, m_appPlacesRow.right,
                           m_appPlacesRow.bottom},
                          brush);
            }
            break;
        case SettingKind::Icons: {
            // Each icon as the island draws it now (its pack's, or a
            // picture of its own: ringed, with an "x" back to the pack's),
            // a bit bigger, its name under it.
            label(entry.rect, IconGroupGlyph(entry.value), entry.rect.right,
                  Fg(0.95f));
            for (const auto& cell : m_iconCells) {
                const IconInfo& icon = kIcons[cell.icon];
                if ((int)icon.group != entry.value) {
                    continue;
                }
                const bool own = HasOwnIconLook(icon.glyph);
                const bool hover = (m_hover.part == Part::IconCell ||
                                    m_hover.part == Part::IconCellReset ||
                                    m_hover.part == Part::IconCellColor) &&
                                   m_hover.index == cell.icon;
                const float lit = Hover(HoverKey(4150, cell.icon), hover);
                const float radius = std::round(8 * s);
                brush->SetColor(Fg(0.05f + 0.06f * lit));
                GlassFill(target, {cell.rect, radius, radius}, brush);
                if (own) {
                    brush->SetColor(Accent(0.6f));
                    DrawInsetEdge(target, cell.rect, radius - 0.5f, brush);
                }
                const float iconSize = std::round(32 * s);
                const D2D1_POINT_2F middle{
                    std::round((cell.rect.left + cell.rect.right) / 2),
                    cell.rect.top + std::round(6 * s) + iconSize / 2};
                D2D1_MATRIX_3X2_F before;
                target->GetTransform(&before);
                target->SetTransform(
                    D2D1::Matrix3x2F::Scale(kIconCellZoom, kIconCellZoom,
                                            middle) *
                    before);
                brush->SetColor(Fg(0.92f));
                DrawGlyph(target, &icon.glyph, 1, m_iconFormat.get(),
                          {middle.x - iconSize / 2, middle.y - iconSize / 2,
                           middle.x + iconSize / 2, middle.y + iconSize / 2},
                          brush);
                target->SetTransform(before);
                brush->SetColor(Fg(0.6f));
                DrawMarquee(target, brush, icon.name, m_smallFormat.get(),
                            {cell.rect.left + std::round(4 * s),
                             cell.rect.bottom - std::round(20 * s),
                             cell.rect.right - std::round(4 * s),
                             cell.rect.bottom - std::round(4 * s)},
                            true);
                // Its brush: under the mouse, or with a color chosen (a dot
                // of it).
                const int color = IconColorOf(icon.glyph);
                if (lit > 0.01f || color >= 0) {
                    const float glow = Hover(
                        HoverKey(4152, cell.icon),
                        m_hover.part == Part::IconCellColor &&
                            m_hover.index == cell.icon);
                    const float round =
                        (cell.paint.bottom - cell.paint.top) / 2;
                    const float shown = color >= 0 ? 1.0f : lit;
                    brush->SetColor(Fg((0.12f + 0.12f * glow) * shown));
                    GlassFill(target, {cell.paint, round, round}, brush);
                    if (color >= 0) {
                        const float dot = std::round(4 * s);
                        brush->SetColor(D2D1::ColorF(
                            ((color >> 16) & 0xFF) / 255.0f,
                            ((color >> 8) & 0xFF) / 255.0f,
                            (color & 0xFF) / 255.0f));
                        target->FillEllipse(
                            {{(cell.paint.left + cell.paint.right) / 2,
                              (cell.paint.top + cell.paint.bottom) / 2},
                             dot,
                             dot},
                            brush);
                    } else {
                        // (Personalize's brush.)
                        const WCHAR paint = 0xE771;
                        brush->SetColor(Fg(0.85f * shown));
                        DrawGlyph(target, &paint, 1, m_smallIconFormat.get(),
                                  cell.paint, brush);
                    }
                }
                if (own) {
                    const float glow = Hover(
                        HoverKey(4151, cell.icon),
                        m_hover.part == Part::IconCellReset &&
                            m_hover.index == cell.icon);
                    const float round =
                        (cell.reset.bottom - cell.reset.top) / 2;
                    brush->SetColor(Fg(0.12f + 0.12f * glow));
                    GlassFill(target, {cell.reset, round, round}, brush);
                    const WCHAR close = kGlyphClose;
                    brush->SetColor(Fg(0.85f));
                    DrawGlyph(target, &close, 1, m_smallIconFormat.get(),
                              cell.reset, brush);
                }
            }
            break;
        }
        case SettingKind::LyricsApps: {
            const bool disabled = DisabledIndex(entry) >= 0;
            const float opacity = disabled ? 0.4f : 1.0f;
            // (The pet's list has the visualizer's note, and lines of its
            // own.)
            const bool pet = entry.value >= 2;
            const bool viz = entry.value >= 1;
            label(entry.rect, viz ? 0xE8D6 : 0xEC4F, entry.rect.right,
                  Fg(0.95f * opacity));
            const auto& apps = AppSwitchesOf(entry.value);
            const auto& chips = AppChips(entry.value);
            const Part chipPart = AppChipPart(entry.value);
            // (Their own hover keys: the lists show on one tab.)
            const int keys = pet ? 4146 : viz ? 4143 : 4140;
            if (apps.empty()) {
                PCWSTR none =
                    pet ? Tr(L"An app appears here once it plays music; only "
                             L"the ones you check make her dance",
                             L"Um app aparece aqui quando tocar m\u00fasica; "
                             L"s\u00f3 os marcados a fazem dan\u00e7ar")
                        : Tr(L"An app appears here once it plays something",
                             L"Um app aparece aqui quando tocar algo");
                brush->SetColor(Fg(0.5f * opacity));
                DrawMarquee(target, brush, none, m_smallFormat.get(),
                            {entry.rect.left + std::round(10 * s),
                             entry.rect.top + entry.head,
                             entry.rect.right - std::round(8 * s),
                             entry.rect.top + entry.head + std::round(32 * s)},
                            true);
                break;
            }
            // A card each: the app's icon, its name, what happens to its
            // songs, and a switch. Turned on or off, the switch slides, the
            // card's tint and ring and the icon fade, and the line under the
            // name changes over; a new app's card rises in. (Keyed by the
            // app, not its place: one let go moves the others up.)
            for (size_t i = 0; i < chips.size() && i < apps.size(); i++) {
                const D2D1_RECT_F& card = chips[i];
                const long long id =
                    (long long)(std::hash<std::wstring>{}(apps[i].appId) &
                                0xFFFFFFFFFFull);
                const bool hover = !disabled &&
                                   m_hover.part == chipPart &&
                                   m_hover.index == (int)i;
                const float lit = Hover(HoverKey(keys, id), hover);
                const float on = Hover(HoverKey(keys + 1, id), !apps[i].off,
                                       apps[i].off ? 0.0f : 1.0f);
                const float in = Hover(HoverKey(keys + 2, id), true);
                const float rise = std::round((1 - in) * 8 * s);
                const D2D1_RECT_F shown{card.left, card.top + rise, card.right,
                                        card.bottom + rise};
                const winrt::com_ptr<ID2D1Layer> layer =
                    PushSwitchCard(target, brush, shown, opacity * in, lit, on);
                const float inset = std::round(10 * s);
                const float middle = std::round((shown.top + shown.bottom) / 2);
                const float iconSize = std::round(24 * s);
                const D2D1_RECT_F icon{shown.left + inset,
                                       middle - iconSize / 2,
                                       shown.left + inset + iconSize,
                                       middle + iconSize / 2};
                if (ID2D1Bitmap* bitmap = LyricsAppBitmap(apps[i].appId)) {
                    DrawBitmapSmooth(target, bitmap, icon, 0.45f + 0.55f * on);
                } else {
                    brush->SetColor(Fg(0.12f));
                    GlassFill(target,
                              {icon, std::round(6 * s), std::round(6 * s)},
                              brush);
                    const WCHAR note = viz ? 0xE8D6 : 0xEC4F;
                    brush->SetColor(Fg(0.4f + 0.4f * on));
                    DrawGlyph(target, &note, 1, m_smallIconFormat.get(), icon,
                              brush);
                }
                const float switchWidth = std::round(36 * s);
                const float switchHeight = std::round(20 * s);
                const D2D1_RECT_F toggle{
                    shown.right - inset - switchWidth,
                    std::round(middle - switchHeight / 2),
                    shown.right - inset,
                    std::round(middle - switchHeight / 2) + switchHeight};
                const float textLeft = icon.right + inset;
                const float textRight = toggle.left - inset;
                brush->SetColor(Fg(0.6f + 0.35f * on));
                DrawMarquee(target, brush, AppDisplayName(apps[i].appId),
                            m_subtitleFormat.get(),
                            {textLeft, shown.top + std::round(4 * s), textRight,
                             middle + std::round(1 * s)},
                            false);
                // (What it does now, the old line sliding out as the new
                // one comes in.)
                const float lineHeight = middle - shown.top - std::round(4 * s);
                const auto line = [&](PCWSTR text, float amount, float from) {
                    if (amount < 0.01f) {
                        return;
                    }
                    const float shift = std::round((1 - amount) * from * s);
                    brush->SetColor(Fg(0.55f * amount));
                    DrawMarquee(target, brush, text, m_smallFormat.get(),
                                {textLeft, middle + shift, textRight,
                                 middle + lineHeight + shift},
                                false);
                };
                line(pet   ? Tr(L"Makes her dance and react",
                                L"A faz dan\u00e7ar e reagir")
                     : viz ? Tr(L"Brings the visualizer",
                                L"Traz o visualizador")
                           : Tr(L"Looks for lyrics", L"Busca letras"),
                     on, -6);
                line(viz ? Tr(L"Not chosen", L"Não escolhido")
                         : Tr(L"Off: nothing is sent",
                              L"Desligado: nada \u00e9 enviado"),
                     1 - on, 6);
                DrawToggle(target, brush, toggle, on);
                if (layer) {
                    target->PopLayer();
                }
            }
            break;
        }
        case SettingKind::PetSounds: {
            // A card for each event: its name and switch, and under them
            // where its sound comes from (three icons, a mark sliding to the
            // one chosen), what it is and a play button. Turned on or off,
            // the switch slides and the card's tint and ring fade; a card
            // rises in.
            const bool disabled = DisabledIndex(entry) >= 0;
            const float opacity = disabled ? 0.4f : 1.0f;
            label(entry.rect, 0xE767, entry.rect.right, Fg(0.95f * opacity));
            const PetSoundList& sounds = CurrentPetSounds((PetId)entry.value);
            for (int i = 0; i < kPetSounds; i++) {
                const int slotAt = entry.value * kPetSounds + i;
                const PetSoundSlot& slot = sounds[i];
                const bool here = !disabled && m_hover.index == slotAt;
                const bool choiceHere =
                    !disabled && m_hover.part == Part::PetSoundChoice &&
                    m_hover.index / 4 == slotAt;
                const float lit = Hover(
                    HoverKey(4150, slotAt),
                    choiceHere ||
                        (here && (m_hover.part == Part::PetSoundSwitch ||
                                  m_hover.part == Part::PetSoundPlay)));
                const float on = Hover(HoverKey(4151, slotAt), slot.on,
                                       slot.on ? 1.0f : 0.0f);
                const float in = Hover(HoverKey(4152, slotAt), true);
                const float rise = std::round((1 - in) * 8 * s);
                const auto lower = [&](const D2D1_RECT_F& r) {
                    return D2D1_RECT_F{r.left, r.top + rise, r.right,
                                       r.bottom + rise};
                };
                const D2D1_RECT_F shown = lower(m_petSoundCards[slotAt]);
                const winrt::com_ptr<ID2D1Layer> layer =
                    PushSwitchCard(target, brush, shown, opacity * in, lit, on);
                const D2D1_RECT_F toggle = lower(m_petSoundSwitches[slotAt]);
                const D2D1_RECT_F play = lower(m_petSoundPlays[slotAt]);
                const D2D1_RECT_F source = lower(m_petSoundSources[slotAt]);
                const D2D1_RECT_F caption = lower(m_petSoundCaptions[slotAt]);
                const float inset = std::round(10 * s);
                // The name, beside the switch.
                brush->SetColor(Fg(0.6f + 0.35f * on));
                DrawMarquee(target, brush,
                            Tr(kPetSoundInfo[i].english,
                               kPetSoundInfo[i].portuguese),
                            m_subtitleFormat.get(),
                            {shown.left + inset, toggle.top - std::round(3 * s),
                             toggle.left - inset / 2,
                             toggle.bottom + std::round(3 * s)},
                            false);
                // The play button: a round one that lights under the mouse.
                const float push = Hover(HoverKey(4153, slotAt),
                                         here && m_hover.part ==
                                                     Part::PetSoundPlay);
                const float half = (play.right - play.left) / 2;
                brush->SetColor(Fg(0.08f + 0.12f * push));
                target->FillEllipse({{(play.left + play.right) / 2,
                                      (play.top + play.bottom) / 2},
                                     half,
                                     half},
                                    brush);
                const WCHAR arrow = 0xE768;
                brush->SetColor(Fg(0.6f + 0.35f * push));
                DrawGlyph(target, &arrow, 1, m_smallIconFormat.get(), play,
                          brush);
                DrawToggle(target, brush, toggle, on);
                // Where the sound comes from: the three icons on a bar, a
                // mark sliding to the one chosen (between two while it
                // moves), the one under the mouse lit. What it is (the
                // file's name, the pack's download) beside them: when it
                // changes, it slides up and out as the new one comes in.
                const int chosen = slot.source == kPetSourceFile ? 2
                                   : slot.source >= kPetSourcePack ? 1
                                                                   : 0;
                const float chip = std::round(8 * s);
                brush->SetColor(Fg(0.07f));
                GlassFill(target, {source, chip, chip}, brush);
                float markLeft = 0, markWeight = 0;
                for (int k = 0; k < kPetSoundChoices; k++) {
                    const float at = Hover(HoverKey(4156, slotAt * 4 + k),
                                           chosen == k,
                                           chosen == k ? 1.0f : 0.0f);
                    markLeft += at * m_petSoundChoices[slotAt][k].left;
                    markWeight += at;
                }
                const float icon = m_petSoundChoices[slotAt][0].right -
                                   m_petSoundChoices[slotAt][0].left;
                if (markWeight > 0.01f) {
                    const float l = markLeft / markWeight;
                    const D2D1_RECT_F mark{l + 1, source.top + 1,
                                           l + icon - 1, source.bottom - 1};
                    brush->SetColor(Accent(0.35f + 0.35f * on));
                    target->FillRoundedRectangle({mark, chip - 1, chip - 1},
                                                 brush);
                }
                for (int k = 0; k < kPetSoundChoices; k++) {
                    const float over = Hover(
                        HoverKey(4157, slotAt * 4 + k),
                        choiceHere && m_hover.index % 4 == k);
                    const D2D1_RECT_F place = lower(m_petSoundChoices[slotAt][k]);
                    brush->SetColor(chosen == k
                                        ? AccentInk(0.95f)
                                        : Fg(0.5f + 0.4f * over));
                    DrawGlyph(target, &kPetSoundChoiceGlyphs[k], 1,
                              m_smallIconFormat.get(), place, brush);
                }
                const float choose = Hover(HoverKey(4154, slotAt), choiceHere);
                const std::wstring where = PetSoundSourceText(slot);
                const unsigned long long identity =
                    ((unsigned long long)(slot.source + 1) << 32) ^
                    (std::hash<std::wstring>{}(slot.path) & 0xFFFFFFFFull);
                if (m_petSoundIdentity[slotAt] != identity) {
                    m_petSoundOld[slotAt] =
                        m_petSoundIdentity[slotAt] ? m_petSoundText[slotAt] : L"";
                    m_petSoundIdentity[slotAt] = identity;
                    m_petSoundEpoch[slotAt]++;
                }
                m_petSoundText[slotAt] = where;
                const float fresh = Hover(
                    HoverKey(4155, (long long)slotAt * 1048576 +
                                       (m_petSoundEpoch[slotAt] & 0xFFFFF)),
                    true);
                if (fresh > 0.999f) {
                    m_petSoundOld[slotAt].clear();
                }
                const float shade =
                    (0.5f + 0.35f * on) * (0.8f + 0.2f * choose);
                const D2D1_RECT_F words = caption;
                const auto text = [&](const std::wstring& what, float amount,
                                      float shift) {
                    if (amount < 0.01f || what.empty()) {
                        return;
                    }
                    brush->SetColor(Fg(shade * amount));
                    DrawMarquee(target, brush, what, m_smallFormat.get(),
                                {words.left, words.top + shift, words.right,
                                 words.bottom + shift},
                                false);
                };
                text(m_petSoundOld[slotAt], 1 - fresh,
                     std::round(-fresh * 6 * s));
                text(where, fresh, std::round((1 - fresh) * 6 * s));
                if (layer) {
                    target->PopLayer();
                }
            }
            break;
        }
        case SettingKind::Size:
            // The size (or the room from the edges): its value, a slider
            // (the knob in steps), and a button to restore it, dimmed while
            // it's the usual one.
            {
                const int slider = entry.value;
                const IslandSlider& info = kIslandSliders[slider];
                const D2D1_RECT_F& sizeRow = m_sizeRow[slider];
                const D2D1_RECT_F& sizeSlider = m_sizeSlider[slider];
                const D2D1_RECT_F& sizeReset = m_sizeReset[slider];
                const int size = IslandSliderValue(slider);
                const bool bar = SliderDisabled(slider);
                label(sizeRow,
                      slider == 22   ? 0xE1D3
                      : slider == 21 ? 0xE784
                      : slider == 20 ? 0xECE7
                      : slider == kSliderPetSoundVolume ? 0xE767
                      : slider == kSliderPetBusy ? 0xE9D9
                      : slider == kSliderPetSize ? 0xE740
                      : slider == kSliderPetRoom ? 0xE9A6
                      : slider == kSliderPetLineShift ? 0xE74B
                      : slider == kSliderToothlessPetSoundVolume ? 0xE767
                      : slider == kSliderToothlessPetBusy ? 0xE9D9
                      : slider == kSliderToothlessPetSize ? 0xE740
                      : slider == kSliderToothlessPetRoom ? 0xE9A6
                      : slider == kSliderToothlessPetLineShift ? 0xE74B
                      : slider == kSliderViceSpeed ? 0xE916
                      : slider == kSliderViceStrength ? 0xE706
                      : slider == kSliderMediaButtons ? 0xE768
                      : slider == kSliderMediaPanel   ? 0xE8A3
                      : slider == 19 ? 0xE8D2
                      : slider == 18 ? 0xE8D6
                      : slider == 17 ? 0xF0E2
                      : slider == 16 ? 0xEDA8
                      : slider == 15 ? 0xEA3A
                      : slider == 14 ? 0xE90C
                      : slider == 13 ? 0xE71A
                      : slider == 12 ? 0xE9A6
                      : slider == 11 ? 0xE8D6
                      : slider == 10 ? 0xE8A3
                      : slider == 9  ? 0xE7C9
                      : slider == 8  ? 0xE7B3
                      : slider == 7  ? 0xE8E9
                      : slider == 6  ? 0xE8B4
                      : slider == 5  ? 0xE916
                      : slider == 4  ? 0xE790
                      : slider == 3  ? 0xE8FD
                      : slider == 2  ? 0xEC4A
                      : slider == 1  ? 0xE9A6
                                     : 0xE740,
                      sizeRow.right, Fg(bar ? 0.38f : 0.95f));
                DrawSliderTrack(
                    target, brush, sizeSlider, info.min, info.max, info.usual,
                    size,
                    (m_dragging && m_dragIndex == kDragIslandSize - slider) ||
                        (m_hover.part == Part::SizeSlider &&
                         m_hover.index == slider));

                DrawRestoreButton(target, brush, sizeReset,
                                  m_hover.part == Part::SizeReset &&
                                      m_hover.index == slider,
                                  size == info.usual, 1);
            }
            break;
        case SettingKind::Order:  // (Never in the list, see kSpecs.)
            break;
        case SettingKind::Monitors:
            DrawMonitors(target, brush);
            break;
        case SettingKind::Profiles:
            DrawProfiles(target, brush, entry.rect);
            break;
        case SettingKind::Pref:
            // An option's switch; one that depends on another being on is
            // dimmed while it's off.
            {
                const int item = entry.value;
                const D2D1_RECT_F& row = entry.rect;
                const IslandPref pref = (IslandPref)item;
                const IslandPrefInfo& info = kIslandPrefs[item];
                const bool disabled = PrefDisabled(pref);
                const bool hover = !disabled &&
                                   m_hover.part == Part::SettingToggle &&
                                   m_hover.index == item;
                // (In the window, all of its card.)
                DrawLitBack(target, brush, CardOf(row),
                            std::round((m_windowed ? 6 : 10) * s),
                            Hover(row, hover));
                const float toggleWidth = std::round(36 * s);
                const float toggleHeight = std::round(20 * s);
                const D2D1_RECT_F toggle{
                    row.right - std::round(8 * s) - toggleWidth,
                    std::round((row.top + row.bottom - toggleHeight) / 2),
                    row.right - std::round(8 * s),
                    std::round((row.top + row.bottom - toggleHeight) / 2) +
                        toggleHeight};
                const float opacity = disabled ? 0.4f : 1.0f;
                const bool custom = pref == IslandPref::AiCustom;
                const D2D1_RECT_F pick = AiCustomButtonRect(row, s);
                label(row, info.glyph, custom ? pick.left : toggle.left,
                      Fg(0.95f * opacity));
                if (custom) {
                    const float radius = (pick.bottom - pick.top) / 2;
                    const float lit =
                        Hover(pick, !disabled &&
                                        m_hover.part == Part::AiCustomFile);
                    brush->SetColor(Fg((0.08f + 0.06f * lit) * opacity));
                    GlassFill(target, {pick, radius, radius}, brush);
                    brush->SetColor(Fg(0.9f * opacity));
                    const std::wstring btnText =
                        g_aiCustomFile.empty()
                            ? Tr(L"Choose...", L"Escolher...")
                            : std::wstring(
                                  PathFindFileName(g_aiCustomFile.c_str()));
                    DrawMarquee(target, brush, btnText, m_smallFormat.get(),
                                pick, true);
                }
                winrt::com_ptr<ID2D1Layer> layer;
                if (disabled) {
                    layer = LayerFor(target, kLayerRow);
                    target->PushLayer(
                        D2D1::LayerParameters(RectOutset(toggle,
                                                         std::round(8 * s)),
                                              nullptr,
                                              D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                              D2D1::IdentityMatrix(), opacity),
                        layer.get());
                }
                DrawToggle(target, brush, toggle,
                           KnobFor(100 + item, GetIslandPref(pref) != 0));
                if (layer) {
                    target->PopLayer();
                }
            }
            break;
        case SettingKind::WhatsNew:
        case SettingKind::Setup: {
            const D2D1_RECT_F& row = entry.rect;
            brush->SetColor(Fg(0.95f));
            target->DrawText(entryName.c_str(), (UINT32)entryName.size(),
                             m_titleFormat.get(),
                             {row.left + std::round(4 * s), row.top,
                              row.right - std::round(4 * s),
                              row.top + std::round(30 * s)},
                             brush);
            float top = row.top + std::round(34 * s);
            const float left = row.left + std::round(4 * s);
            const float textLeft = left + std::round(24 * s);
            const float arrow = std::round(kNoteArrow * s);
            // (One line's height: the dot beside an item's first line.)
            const float lineHeight =
                WrappedHeight(L"A", m_subtitleFormat.get(), 1000 * s);
            bool first = true;
            for (const auto& [line, heading, link] :
                 entry.kind == SettingKind::Setup ? SetupLines()
                                                  : NotesLines(entry.value)) {
                const float gap = std::round(NoteGap(heading, first) * s);
                // A thin line between two items.
                if (!heading && !first) {
                    brush->SetColor(Fg(0.06f));
                    target->FillRectangle(
                        {textLeft, std::round(top + gap / 2),
                         row.right - std::round(4 * s),
                         std::round(top + gap / 2) + 1},
                        brush);
                }
                top += gap;
                first = heading;
                IDWriteTextFormat* format =
                    heading ? m_sectionFormat.get() : m_subtitleFormat.get();
                const float textRight =
                    heading ? row.right : row.right - arrow;
                const float height =
                    WrappedHeight(line, format, textRight - textLeft);
                if (heading) {
                    brush->SetColor(Accent(1));
                    DrawWrapped(target, brush, line, format,
                                {left, top, row.right, top + height});
                    top += height;
                    continue;
                }
                // An item with its option: all of it a button, lit under
                // the mouse, its small arrow at the end of its first line
                // sliding a little to the right; a click shows the option
                // (an earlier version's: "open", its notes on the site).
                if (link.kind != SettingKind::Label) {
                    const D2D1_RECT_F item{left, top - std::round(5 * s),
                                           row.right,
                                           top + height + std::round(5 * s)};
                    const int index = (int)m_noteLinks.size();
                    const float lit =
                        Hover(item, m_hover.part == Part::NoteLink &&
                                        m_hover.index == index);
                    if (lit > 0.01f) {
                        const float radius = std::round(8 * s);
                        brush->SetColor(Accent(0.1f * lit));
                        target->FillRoundedRectangle({item, radius, radius},
                                                     brush);
                    }
                    const WCHAR go = link.kind == SettingKind::WhatsNew
                                         ? (WCHAR)0xE8A7
                                         : (WCHAR)0xE76C;
                    const float slide = std::round(4 * s) * lit;
                    brush->SetColor(Accent(0.55f + 0.45f * lit));
                    DrawGlyph(target, &go, 1, m_smallIconFormat.get(),
                              {textRight + slide, top,
                               row.right - std::round(4 * s) + slide,
                               top + lineHeight},
                              brush);
                    m_noteLinks.push_back({link, item});
                }
                brush->SetColor(Fg(0.5f));
                target->FillEllipse(
                    {{left + std::round(10 * s), top + lineHeight / 2},
                     std::round(2 * s), std::round(2 * s)},
                    brush);
                brush->SetColor(Fg(0.85f));
                DrawWrapped(target, brush, line, format,
                            {textLeft, top, textRight, top + height});
                top += height;
            }
            break;
        }
        case SettingKind::Dock:
        case SettingKind::About:
        case SettingKind::Logs: {
            const D2D1_RECT_F& row = entry.rect;
            // The logs themselves.
            if (entry.kind == SettingKind::Logs && entry.value == 1) {
                brush->SetColor(Fg(0.75f));
                DrawWrapped(target, brush, m_logsShown, m_smallFormat.get(),
                            {row.left + std::round(4 * s),
                             row.top + std::round(6 * s),
                             row.right - std::round(4 * s),
                             row.bottom - std::round(6 * s)});
                break;
            }
            // About's rows open a page: all of the card, an arrow at the
            // right.
            float right = row.right;
            if (entry.kind == SettingKind::About) {
                DrawLitBack(target, brush, CardOf(row), std::round(6 * s),
                            Hover(row, m_hover.part == Part::PageButton &&
                                           m_hover.index ==
                                               kPageLink + entry.value));
                const WCHAR open = 0xE8A7;
                brush->SetColor(Fg(0.6f));
                DrawGlyph(target, &open, 1, m_smallIconFormat.get(),
                          {row.right - std::round(28 * s), row.top,
                           row.right, row.bottom},
                          brush);
                right = row.right - std::round(30 * s);
            }
            // (The mod's and Instagram's own logos are drawn, no font has
            // them.)
            static constexpr WCHAR kAboutGlyphs[] = {L' ', 0xE774, 0xEBE8,
                                                     L' ', 0xE909};
            const WCHAR glyph =
                entry.kind == SettingKind::Dock    ? (WCHAR)0xE7C4
                : entry.kind == SettingKind::Logs ? (WCHAR)0xE9F9
                                                  : kAboutGlyphs[std::clamp(
                                                        entry.value, 0, 4)];
            for (const auto& [id, rect] : m_pageButtons) {
                if (rect.top >= row.top && rect.bottom <= row.bottom) {
                    right = std::min(right, rect.left);
                }
            }
            label(row, glyph, right, Fg(0.95f));
            if (entry.kind == SettingKind::About && entry.value == 0) {
                const float logo = std::round(24 * s);
                const float x = row.left + (icon - logo) / 2;
                const float y = std::round((row.top + row.bottom - logo) / 2);
                DrawModLogo(target, {x, y, x + logo, y + logo});
            }
            if (entry.kind == SettingKind::About && entry.value == 3) {
                brush->SetColor(Fg(0.95f));
                DrawInstagramLogo(target, brush,
                                  {row.left + icon / 2,
                                   (row.top + row.bottom) / 2},
                                  m_iconFormat->GetFontSize() * 0.86f);
            }
            for (const auto& [id, rect] : m_pageButtons) {
                if (rect.top < row.top || rect.bottom > row.bottom) {
                    continue;
                }
                const float radius = (rect.bottom - rect.top) / 2;
                const float lit = Hover(rect, m_hover.part == Part::PageButton &&
                                                  m_hover.index == id);
                brush->SetColor(Fg(0.08f + 0.06f * lit));
                GlassFill(target, {rect, radius, radius}, brush);
                PCWSTR name = id == kPageWindhawk
                                  ? Tr(L"Open Windhawk", L"Abrir o Windhawk")
                              : id == kPageCopyLogs ? Tr(L"Copy", L"Copiar")
                                                    : Tr(L"Save...", L"Salvar...");
                brush->SetColor(Fg(0.95f));
                target->DrawText(name, (UINT32)wcslen(name), m_linkFormat.get(),
                                 rect, brush);
            }
            break;
        }
        case SettingKind::PetName: {
            // The name in a box (ringed while it's typed), "Faísca"
            // faint when none is chosen.
            const D2D1_RECT_F& field = m_petNameField;
            label(entry.rect, 0xE8AC, field.left, Fg(0.95f));
            const float radius = std::round(8 * s);
            const float lit =
                Hover(field, m_hover.part == Part::PetName ||
                             m_hover.part == Part::ToothlessPetName);
            brush->SetColor(Fg(0.07f + 0.04f * lit));
            GlassFill(target, {field, radius, radius}, brush);
            if (m_petNameTyping) {
                brush->SetColor(Accent(0.9f));
                DrawInsetEdge(target, field, radius, brush,
                              std::max(1.0f, std::round(1.5f * s)), 0.75f);
            }
            const D2D1_RECT_F text{field.left + std::round(10 * s),
                                   field.top,
                                   field.right - std::round(10 * s),
                                   field.bottom};
            TextEdit shownEdit;
            const bool toothless = (entry.value == 1);
            const float caret = DrawLineEdit(
                target, brush, m_dwrite, m_smallFormat.get(), text,
                m_petNameTyping ? m_petNameText
                                : PetName(toothless ? kPetToothless : kPetFaisca),
                m_petNameTyping ? m_petNameEdit : shownEdit,
                Fg(!m_petNameTyping &&
                       (toothless ? g_settings.islandToothlessPetName
                                   : g_settings.islandPetName)
                           .empty()
                       ? 0.45f
                       : 0.95f));
            if (m_petNameTyping) {
                brush->SetColor(CaretColor());
                target->FillRectangle(
                    {caret + 1, field.top + std::round(7 * s),
                     caret + 1 + std::max(1.0f, std::round(1.5f * s)),
                     field.bottom - std::round(7 * s)},
                    brush);
            }
            break;
        }
        case SettingKind::Shortcut:
            // The keys in a chip (ringed while recording), and a button to
            // put Win+J back (or take the keys away), dimmed when there's
            // nothing to do.
            {
                const int slot = entry.value;
                const bool disabled = ShortcutDisabled(slot);
                const bool recording =
                    m_recordingShortcut && m_recordingSlot == slot;
                const bool hovered = m_hover.index == slot;
                const float opacity = disabled ? 0.4f : 1.0f;
                label(entry.rect, 0xE765, m_shortcutChips[slot].left,
                      Fg(0.95f * opacity));
                const D2D1_RECT_F& chip = m_shortcutChips[slot];
                const D2D1_RECT_F& resetRect = m_shortcutResets[slot];
                const float radius = (chip.bottom - chip.top) / 2;
                const float lit =
                    Hover(chip, !disabled && hovered &&
                                    m_hover.part == Part::ShortcutRecord);
                brush->SetColor(Fg((0.08f + 0.06f * lit) * opacity));
                GlassFill(target, {chip, radius, radius}, brush);
                if (recording) {
                    brush->SetColor(Accent(0.9f));
                    DrawInsetEdge(target, chip, radius, brush, 1.5f, 0.75f);
                }
                const std::wstring keys =
                    recording ? std::wstring(Tr(L"Press the keys",
                                                L"Pressione as teclas"))
                    : ShortcutOfSlot(slot)
                        ? ShortcutText(ShortcutOfSlot(slot))
                        : std::wstring(Tr(L"Click to record",
                                          L"Clique para gravar"));
                brush->SetColor(Fg((recording ? 0.6f : 0.95f) * opacity));
                target->DrawText(keys.c_str(), (UINT32)keys.size(),
                                 m_linkFormat.get(),
                                 {chip.left + std::round(6 * s), chip.top,
                                  chip.right - std::round(6 * s), chip.bottom},
                                 brush);
                const bool usual =
                    ShortcutOfSlot(slot) ==
                    (slot == 0 ? kDefaultMinimizeShortcut : 0);
                DrawRestoreButton(target, brush, resetRect,
                                  !disabled && hovered &&
                                      m_hover.part == Part::ShortcutReset,
                                  usual, opacity);
            }
            break;
    }
}

// The order strip: a little pill with the items' icons (the hidden ones
// dimmed), the one under the mouse lit, the one dragged lifted; under it, what
// the one under the mouse is, or how it works.
void ControlPanel::DrawOrderStrip(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  const D2D1_RECT_F& row,
                                  int stripIndex) {
    const float s = m_scale;
    const D2D1_RECT_F& strip = StripRect(stripIndex);
    const float radius = (strip.bottom - strip.top) / 2;
    const bool notches = stripIndex < 0 && !m_notchParts.empty();
    if (notches) {
        // The notches, shaped like on the screen: the strip's top is the
        // screen's edge.
        winrt::com_ptr<ID2D1Factory> factory;
        target->GetFactory(factory.put());
        const float curve = NotchShoulder(strip.bottom - strip.top);
        const float corner = NotchRadius(strip.bottom - strip.top);
        brush->SetColor(Fg(0.04f));
        target->FillRectangle({strip.left, strip.top, strip.right,
                               strip.top + std::round(2 * s)},
                              brush);
        brush->SetColor(Fg(0.09f));
        for (const auto& entry : m_notchParts) {
            if (auto shape = NotchGeometry(factory.get(), entry.second, corner,
                                           curve, false, false, true)) {
                target->FillGeometry(shape.get(), brush);
            }
        }
    } else {
        brush->SetColor(Fg(0.07f));
        GlassFill(target, {strip, radius, radius}, brush);
    }
    // The hint (see m_orderHintAt): the icons jiggle, and a hand carries one
    // over the next one and back, again and again.
    const double now = NowSeconds();
    const float hintAmount =
        stripIndex < 0 && m_orderDrag < 0 ? OrderHintAmount(now) : 0;
    const bool jiggle = hintAmount > 0 && AnimationLevel() == 0;
    const OrderChip* demo = nullptr;
    const OrderChip* neighbor = nullptr;
    float demoShift = 0;
    float neighborShift = 0;
    bool demoHeld = false;
    float handX = 0;
    float handY = 0;
    float handAlpha = 0;
    if (hintAmount > 0 && AnimationLevel() < 2) {
        std::vector<const OrderChip*> row;
        for (const auto& chip : m_orderChips) {
            if (chip.strip == stripIndex) {
                row.push_back(&chip);
            }
        }
        std::sort(row.begin(), row.end(),
                  [](const OrderChip* a, const OrderChip* b) {
                      return a->rect.left < b->rect.left;
                  });
        if (row.size() >= 2) {
            // (The second one and the third, or the only two.)
            const size_t first = row.size() >= 3 ? 1 : 0;
            demo = row[first];
            neighbor = row[first + 1];
            auto ease = [](double x) {
                x = std::clamp(x, 0.0, 1.0);
                return x * x * (3 - 2 * x);
            };
            // A round: the hand comes, takes it, carries it past the next
            // one (which makes way), brings it back, lets go and goes.
            const double t = std::fmod(now - m_orderHintAt, kOrderHintLoop);
            double reach = 0;
            double carried = 0;
            if (t < 0.35) {
                reach = ease(t / 0.35);
            } else if (t < 2.05) {
                reach = 1;
                demoHeld = true;
                carried = t < 0.55   ? 0
                          : t < 1.15 ? ease((t - 0.55) / 0.6)
                          : t < 1.45 ? 1
                                     : ease(1 - (t - 1.45) / 0.6);
            } else if (t < 2.3) {
                reach = 1 - ease((t - 2.05) / 0.25);
            }
            demoShift =
                (float)carried * (neighbor->rect.right - demo->rect.right);
            neighborShift =
                -(float)carried * (neighbor->rect.left - demo->rect.left);
            const float away = std::round(16 * s);
            handX = (demo->rect.left + demo->rect.right) / 2 + demoShift +
                    (float)(1 - reach) * away;
            handY = (demo->rect.top + demo->rect.bottom) / 2 +
                    (float)(1 - reach) * away;
            handAlpha = hintAmount * (float)reach;
        }
    }
    const OrderChip* dragged = nullptr;
    auto drawChip = [&](const OrderChip& chip) {
        const int pref = PillGroupPref(chip.group);
        const bool shown =
            stripIndex >= 0 ? true
            : pref >= 0     ? GetIslandPref((IslandPref)pref) != 0
            : chip.group == PillGroup::Usage ? AnyUsageShown()
                                             : true;
        const bool lifted = m_orderMoved && (int)chip.group == m_orderDrag &&
                            chip.strip == m_orderDragStrip;
        const bool hover =
            m_hover.part == Part::OrderChip &&
            m_hover.index == OrderChipIndex(stripIndex, chip.group);
        float dx = (float)chip.x - chip.rect.left;
        // (The hint's: carried by its hand, or making way.)
        bool held = false;
        if (&chip == demo) {
            dx += demoShift;
            held = demoHeld;
        } else if (&chip == neighbor) {
            dx += neighborShift;
        }
        const bool raised = lifted || held;
        D2D1_RECT_F rect{chip.rect.left + dx, chip.rect.top,
                         chip.rect.right + dx, chip.rect.bottom};
        if (raised) {
            const float grow = std::round(2 * s);
            rect = {rect.left - grow, rect.top - grow, rect.right + grow,
                    rect.bottom + grow};
        }
        // Jiggling (the hint): a little back and forth around its middle.
        D2D1_MATRIX_3X2_F turned = D2D1::IdentityMatrix();
        const bool turning = jiggle && !raised;
        if (turning) {
            target->GetTransform(&turned);
            const float angle =
                hintAmount * 2.5f *
                (float)std::sin(now * 20.1 + (int)chip.group * 1.7);
            target->SetTransform(
                D2D1::Matrix3x2F::Rotation(angle,
                                           {(rect.left + rect.right) / 2,
                                            (rect.top + rect.bottom) / 2}) *
                turned);
        }
        const float chipRadius = (rect.bottom - rect.top) / 2;
        const float lit = Hover(
            HoverKey(4002, OrderChipIndex(stripIndex, chip.group)), hover);
        if (lit > 0.01f || raised) {
            brush->SetColor(Fg(raised ? 0.22f : 0.12f * lit));
            GlassFill(target, {rect, chipRadius, chipRadius}, brush);
        }
        brush->SetColor(Fg(shown ? 0.95f : 0.3f));
        if (IsPillSeparator(chip.group)) {
            // A thin line, like the one on the pill (the one just added
            // glows, the pill's too).
            const float fresh =
                (int)chip.group == m_separatorNew &&
                        stripIndex == m_separatorNewStrip
                    ? GlowAmount(now, m_separatorNewAt, kFlashSeconds)
                    : 0;
            if (fresh > 0) {
                brush->SetColor(Accent(0.4f * fresh));
                GlassFill(target, {rect, chipRadius, chipRadius}, brush);
                brush->SetColor(Accent(0.6f + 0.4f * fresh));
            }
            const float line = std::max(1.0f, std::round(s));
            const float lineX =
                std::floor((rect.left + rect.right - line) / 2 + 0.5f);
            const float inset = std::round((rect.bottom - rect.top) * 0.25f);
            target->FillRectangle(
                {lineX, rect.top + inset, lineX + line, rect.bottom - inset},
                brush);
        } else if (chip.group == kAddSeparatorChip) {
            // "+ Line" in a thin outline, so it reads as a button; glowing
            // when a link or a search sent the eye here.
            const float glow =
                stripIndex < 0 ? GlowAmount(now, m_addGlowAt, kAddGlowSeconds)
                               : 0;
            if (glow > 0) {
                brush->SetColor(Accent(0.3f * glow));
                GlassFill(target, {rect, chipRadius, chipRadius}, brush);
            }
            brush->SetColor(glow > 0 ? Accent(0.5f + 0.5f * glow) : Fg(0.2f));
            DrawInsetEdge(target, rect, chipRadius, brush);
            brush->SetColor(Fg(0.95f));
            const PCWSTR label = Tr(L"+ Line", L"+ Linha");
            target->DrawText(label, (UINT32)wcslen(label), m_linkFormat.get(),
                             rect, brush);
        } else if (chip.group == PillGroup::Clock) {
            target->DrawText(L"12:00", 5, m_linkFormat.get(), rect, brush);
        } else {
            const WCHAR glyph = kPillGroupInfo[(int)chip.group].glyph;
            DrawGlyph(target, &glyph, 1, m_smallIconFormat.get(), rect, brush);
        }
        if (turning) {
            target->SetTransform(turned);
        }
    };
    for (const auto& chip : m_orderChips) {
        if (chip.strip != stripIndex || &chip == demo) {
            continue;
        }
        if (m_orderMoved && (int)chip.group == m_orderDrag &&
            chip.strip == m_orderDragStrip) {
            dragged = &chip;
            continue;
        }
        drawChip(chip);
    }
    if (demo) {
        drawChip(*demo);
    }
    if (dragged) {
        drawChip(*dragged);
    }
    // The hint's hand, its finger on the icon it carries (a ring under it
    // while it holds it).
    if (demo && handAlpha > 0.01f) {
        if (demoHeld) {
            const float ring = std::round(9 * s);
            brush->SetColor(Accent(0.35f * handAlpha));
            target->FillEllipse({{handX, handY}, ring, ring}, brush);
        }
        const float em = m_iconFormat->GetFontSize();
        const float cx = handX + 0.1f * em;
        const float cy = handY + 0.42f * em;
        const D2D1_RECT_F hand{cx - em, cy - em, cx + em, cy + em};
        const WCHAR glyph = 0xF271;
        brush->SetColor(Fg(0.95f * handAlpha));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(), hand, brush);
    }
    // (An app's strip has no line under it.)
    if (stripIndex >= 0) {
        return;
    }
    std::wstring hint;
    // The separator lines' hints (in the accent color when they are news):
    // right after adding one, and while its "+ Line" chip glows (a link or
    // a search sent the eye to it).
    const PCWSTR addHint = Tr(
        L"Add a separator line · drag it between icons, click it to remove",
        L"Adicionar uma linha separadora · arraste-a entre os ícones, clique "
        L"para remover");
    const PCWSTR addedHint = Tr(
        L"Line added · drag it between icons, click it to remove",
        L"Linha adicionada · arraste-a entre os ícones, clique para remover");
    const bool lineAdded =
        m_separatorNewStrip < 0 && m_separatorNewAt > 0 &&
        now >= m_separatorNewAt &&
        now - m_separatorNewAt < kSeparatorHintSeconds;
    bool lineNote = false;
    if (m_hover.part == Part::OrderChip && m_hover.index >= kPillGroups &&
        m_hover.index <= (int)kAddSeparatorChip) {
        if (m_hover.index == (int)kAddSeparatorChip) {
            hint = lineAdded ? addedHint : addHint;
            lineNote = lineAdded;
        } else {
            hint = Tr(L"Separator line · drag to move · click to remove",
                      L"Linha separadora · arraste para mover · clique para "
                      L"remover");
        }
    } else if (m_hover.part == Part::OrderChip && m_hover.index >= 0 &&
               m_hover.index < kPillGroups) {
        const PillGroupInfo& info = kPillGroupInfo[m_hover.index];
        hint = Tr(info.english, info.portuguese);
        const int pref = PillGroupPref((PillGroup)m_hover.index);
        // (Any of them is dragged, shown or hidden.)
        hint += Tr(L" · drag to move", L" · arraste para mover");
        if (pref >= 0) {
            hint += GetIslandPref((IslandPref)pref)
                        ? Tr(L" · click to hide", L" · clique para esconder")
                        : Tr(L" · hidden, click to show",
                             L" · escondido, clique para mostrar");
        }
    } else if (lineAdded || GlowAmount(now, m_addGlowAt, kAddGlowSeconds) > 0) {
        hint = lineAdded ? addedHint : addHint;
        lineNote = true;
    } else if (hintAmount > 0) {
        hint = notches ? Tr(L"Drag an icon to another notch or place",
                            L"Arraste um ícone para outro entalhe ou lugar")
                       : Tr(L"Drag an icon to change the order",
                            L"Arraste um ícone para mudar a ordem");
        if (g_settings.islandOrderDrag) {
            hint += Tr(L" · on the island, Ctrl+drag works too",
                       L" · na ilha, Ctrl+arrastar também funciona");
        }
    } else if (notches) {
        hint = Tr(L"Drag from one notch to another · click to hide",
                  L"Arraste de um entalhe para outro · clique para esconder");
    } else {
        hint = Tr(L"Drag to change the order · click to hide",
                  L"Arraste para mudar a ordem · clique para esconder");
    }
    // (The hint's line pulsing in the accent color while it lasts.)
    const bool onGroup = m_hover.part == Part::OrderChip &&
                         m_hover.index >= 0 && m_hover.index < kPillGroups;
    const bool hintLine = lineNote || (hintAmount > 0 && !onGroup);
    brush->SetColor(
        hintLine
            ? Accent((lineNote ? 1.0f : hintAmount) *
                     (0.7f + 0.3f * (float)std::sin(now * 6.9)))
            : Fg(0.6f));
    DrawMarquee(target, brush, hint, m_smallFormat.get(),
                {row.left + std::round(6 * s), strip.bottom + std::round(3 * s),
                 row.right - std::round(6 * s), row.bottom - std::round(2 * s)},
                true);
}

void ControlPanel::DrawAccessibility(ID2D1RenderTarget* target,
                                     ID2D1SolidColorBrush* brush) {
    DrawHeader(target, brush, Tr(L"Accessibility", L"Acessibilidade"));
    for (size_t i = 0; i < m_accessibility.size() && i < m_rows.size(); i++) {
        const AccessibilityItem& item = m_accessibility[i];
        DrawRowToggle(target, brush, m_rows[i], item.glyph, item.name, item.on,
                      m_hover.part == Part::AccessibilityRow &&
                          m_hover.index == (int)i,
                      !item.button);
    }
}

void ControlPanel::DrawPassword(ID2D1RenderTarget* target,
                                ID2D1SolidColorBrush* brush) {
    DrawHeader(target, brush, m_joining.name.c_str());

    // The field: dots (or the text), a caret, and the eye to show it.
    const std::wstring shown =
        m_showPassword ? m_password
                       : std::wstring(m_password.size(), L'\u2022');
    DrawTextField(target, brush, m_field, shown, m_passwordEdit,
                  Tr(L"Password", L"Senha"), true, m_eye.left);
    const WCHAR eye = m_showPassword ? kGlyphHide : kGlyphShow;
    brush->SetColor(
        Fg(0.55f + 0.4f * Hover(m_eye, m_hover.part == Part::ShowPassword)));
    DrawGlyph(target, &eye, 1, m_iconFormat.get(), m_eye, brush);

    // "Connect", blue.
    const float buttonRadius = (m_connect.bottom - m_connect.top) / 2;
    brush->SetColor(Accent(
        m_connecting
            ? 0.5f
            : 1.0f - 0.15f * Hover(m_connect, m_hover.part == Part::Connect)));
    target->FillRoundedRectangle({m_connect, buttonRadius, buttonRadius},
                                 brush);
    PCWSTR connect = Tr(L"Connect", L"Conectar");
    brush->SetColor(AccentInk(1));
    target->DrawText(connect, (UINT32)wcslen(connect), m_linkFormat.get(),
                     m_connect, brush);
    DrawStatus(target, brush);
}

// The hotspot's page: its network name and its password (dots, or the
// text with the eye), the one typed in framed in the accent color with the
// caret, and "Save".
void ControlPanel::DrawHotspot(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawHeader(target, brush, Tr(L"Mobile hotspot", L"Hotspot móvel"));
    DrawTextField(target, brush, m_hotspotField, m_hotspotName,
                  m_hotspotNameEdit, Tr(L"Network name", L"Nome da rede"),
                  m_hotspotTypingName,
                  m_hotspotField.right - std::round(12 * s));
    DrawTextField(target, brush, m_field,
                  m_showPassword ? m_password
                                 : std::wstring(m_password.size(), L'•'),
                  m_passwordEdit, Tr(L"Password", L"Senha"),
                  !m_hotspotTypingName, m_eye.left);
    const WCHAR eye = m_showPassword ? kGlyphHide : kGlyphShow;
    brush->SetColor(
        Fg(0.55f + 0.4f * Hover(m_eye, m_hover.part == Part::ShowPassword)));
    DrawGlyph(target, &eye, 1, m_iconFormat.get(), m_eye, brush);

    // "Save", blue (dimmed while a read or a change is under way).
    const float buttonRadius = (m_connect.bottom - m_connect.top) / 2;
    const float lit = Hover(m_connect, m_hover.part == Part::HotspotSave);
    brush->SetColor(Accent(m_hotspotBusy ? 0.5f : 1.0f - 0.15f * lit));
    target->FillRoundedRectangle({m_connect, buttonRadius, buttonRadius},
                                 brush);
    PCWSTR save = Tr(L"Save", L"Salvar");
    brush->SetColor(AccentInk(1));
    target->DrawText(save, (UINT32)wcslen(save), m_linkFormat.get(),
                     m_connect, brush);
    DrawStatus(target, brush);
}

// The hotspot's page opened: its name and password read first (the fields
// empty until then).
void ControlPanel::OpenHotspot() {
    m_hotspotName.clear();
    m_hotspotNameEdit.Reset();
    m_password.clear();
    m_passwordEdit.Reset();
    m_showPassword = false;
    m_hotspotTypingName = true;
    m_hotspotStatus = Tr(L"Reading…", L"Lendo…");
    SetView(View::Hotspot);
    StartHotspotWorker(new HotspotRequest{m_hwnd});
}

// Its name (1 to 32 bytes in UTF-8, as a network's name is kept) and
// password (8 to 63 letters, numbers or symbols without accents, as WPA2
// takes them) checked, then changed.
void ControlPanel::SaveHotspot() {
    if (m_hotspotBusy) {
        return;
    }
    const int bytes = WideCharToMultiByte(
        CP_UTF8, 0, m_hotspotName.data(), (int)m_hotspotName.size(), nullptr,
        0, nullptr, nullptr);
    if (m_hotspotName.empty() || bytes < 1 || bytes > 32) {
        m_hotspotStatus =
            Tr(L"The name has 1 to 32 characters (a letter outside English, "
               L"like an accented one, counts as two or three).",
               L"O nome tem de 1 a 32 caracteres (uma letra fora do inglês, "
               L"como uma acentuada, conta como duas ou três).");
        return;
    }
    if (m_password.size() < 8 || m_password.size() > 63 ||
        std::any_of(m_password.begin(), m_password.end(),
                    [](WCHAR c) { return c < 0x20 || c > 0x7E; })) {
        m_hotspotStatus =
            Tr(L"The password has 8 to 63 letters, numbers or symbols, "
               L"without accents.",
               L"A senha tem de 8 a 63 letras, números ou símbolos, sem "
               L"acentos.");
        return;
    }
    m_hotspotStatus = Tr(L"Saving…", L"Salvando…");
    StartHotspotWorker(new HotspotRequest{m_hwnd, m_hotspotName, m_password});
}

void ControlPanel::StartHotspotWorker(HotspotRequest* request) {
    if (StartWorker(HotspotConfigThreadProc, request)) {
        m_hotspotBusy = true;
    } else {
        delete request;
        m_hotspotStatus = Tr(L"Couldn't change the hotspot.",
                             L"Não foi possível mudar o hotspot.");
    }
    Layout();
}

// The "Disconnect" button at a device row's end (see DrawBluetooth).
D2D1_RECT_F ControlPanel::BluetoothButtonRect(const D2D1_RECT_F& row) const {
    const float s = m_scale;
    const float height = std::round(26 * s);
    const float middle = (row.top + row.bottom) / 2;
    return {row.right - std::round(102 * s), std::round(middle - height / 2),
            row.right - std::round(8 * s), std::round(middle + height / 2)};
}

void ControlPanel::DrawBluetooth(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawHeader(target, brush, L"Bluetooth", m_bluetoothRadio);
    const float icon = std::round(36 * s);
    for (size_t i = 0; i < m_bluetoothDevices.size() && i < m_rows.size();
         i++) {
        const BluetoothDevice& device = m_bluetoothDevices[i];
        const D2D1_RECT_F& row = m_rows[i];
        const bool hover =
            m_hover.part == Part::BluetoothRow && m_hover.index == (int)i;
        DrawLitBack(target, brush, row, std::round(10 * s), Hover(row, hover));
        brush->SetColor(device.connected ? Accent(1) : Fg(0.95f));
        DrawGlyph(target, &device.glyph, 1, m_iconFormat.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        const float right = row.right - std::round(96 * s);
        brush->SetColor(Fg(0.95f));
        target->DrawText(device.name.c_str(), (UINT32)device.name.size(),
                         m_subtitleFormat.get(),
                         {row.left + icon, row.top, right, row.bottom}, brush);
        const BluetoothStep step =
            device.address == m_bluetoothAddress
                ? LiveBluetoothStep(m_bluetoothStep, m_bluetoothStepAt)
                : BluetoothStep::None;
        // Headphones or speakers connected: a button that disconnects them
        // (as the row's click does).
        if (device.audio && device.connected && step == BluetoothStep::None) {
            PCWSTR text = Tr(L"Disconnect", L"Desconectar");
            const D2D1_RECT_F button = BluetoothButtonRect(row);
            const float round = (button.bottom - button.top) / 2;
            brush->SetColor(Fg(0.10f + 0.08f * Hover(button, hover)));
            GlassFill(target, {button, round, round}, brush);
            brush->SetColor(Fg(0.95f));
            target->DrawText(text, (UINT32)wcslen(text), m_linkFormat.get(),
                             button, brush);
            continue;
        }
        if (PCWSTR status = BluetoothStatusText(device.connected, step)) {
            brush->SetColor(Fg(0.5f));
            target->DrawText(status, (UINT32)wcslen(status),
                             m_linkFormat.get(),
                             {right, row.top, row.right - std::round(8 * s),
                              row.bottom},
                             brush);
        }
    }
    DrawStatus(target, brush);
}

WCHAR VolumeGlyphFor(float level, bool muted) {
    if (muted) {
        return kGlyphMute;
    }
    if (level <= 0.001f) {
        return kGlyphVolume[0];
    }
    return kGlyphVolume[std::clamp((int)(level * 3) + 1, 1, 3)];
}

