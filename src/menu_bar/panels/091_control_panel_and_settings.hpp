#pragma once
// A choice's longest name (with what's drawn before it: a color's dot, a
// language's flag), in the settings' text.
float ControlPanel::ChoiceWidest(int id) const {
    const float s = m_scale;
    const int language = (int)IslandTextLanguage();
    if (m_choiceWidestScale != s || m_choiceWidestLanguage != language ||
        m_choiceWidest.size() != kChoiceCount) {
        m_choiceWidest.assign(kChoiceCount, -1);
        m_choiceWidestScale = s;
        m_choiceWidestLanguage = language;
    }
    // (Not these: the icon pack's last name is the folder chosen, and the
    // backup's last says "Sure?" or "Reset"; they change with no new scale
    // or language.)
    const bool kept = id != kChoiceIconPack && id != kChoiceBackup;
    if (kept && m_choiceWidest[id] >= 0) {
        return m_choiceWidest[id];
    }
    float widest = 0;
    if (m_dwrite && m_linkFormat) {
        for (int i = 0; i < ChoiceCount(id); i++) {
            const std::wstring name = ChoiceOption(id, i);
            winrt::com_ptr<IDWriteTextLayout> layout;
            DWRITE_TEXT_METRICS metrics{};
            if (SUCCEEDED(m_dwrite->CreateTextLayout(
                    name.c_str(), (UINT32)name.size(), m_linkFormat.get(),
                    2000, 100, layout.put())) &&
                SUCCEEDED(layout->GetMetrics(&metrics))) {
                widest = std::max(widest, metrics.width);
            }
        }
    }
    const float before =
        ChoiceHasDots(id) ? 22
        : id == kChoiceLanguage || id == kChoiceNotesLanguage   ? 30
        : id == kChoiceColors                                   ? 14
        : id == kChoiceNotches                                  ? 30
        : id == kChoiceTheme                                    ? 22
                                                                : 0;
    widest = std::ceil(widest) + std::round((24 + before) * s);
    // (Kept only once measured: before its text is made, it's measured again.)
    if (kept && m_dwrite && m_linkFormat) {
        m_choiceWidest[id] = widest;
    }
    return widest;
}

// A choice's buttons (one not a list, see DropdownChoice): each as wide as
// its longest name needs (no name cut), in as many rows as they need.
ControlPanel::ChoiceFit ControlPanel::FitChoice(int id, float width) const {
    const float s = m_scale;
    const int count = std::max(1, ChoiceCount(id));
    const float room = std::max(1.0f, width - std::round(8 * s));
    const float need = std::max(std::round(80 * s), ChoiceWidest(id));
    int across = (int)std::floor(room / std::min(need, room));
    across = std::clamp(across, 1, count);
    const int rows = (count + across - 1) / across;
    return {std::min(need, std::floor(room / across)), across, rows};
}

float ControlPanel::ChoiceControlHeight(int id, float width) const {
    if (id == kChoiceBannerPlace) {
        return std::round(132 * m_scale);
    }
    if (PictureChoice(id)) {
        return std::round(84 * m_scale);
    }
    return std::round((40 + 36 * (FitChoice(id, width).rows - 1)) * m_scale);
}

// Beside its name: all but the pictures (and the banners' place, a little
// screen of its own) and the setup assistant's own steps (big buttons under
// each question, on a page one card wide).
bool ControlPanel::ChoiceBeside(int id) {
    return !PictureChoice(id) && id != kChoiceBannerPlace &&
           id != kChoiceSetupItems && id != kChoiceSetupHide &&
           id != kChoiceSetupTheme;
}

// A list's field as wide as its longest name with its arrow (120 to 280 px;
// the icon packs' shows the name only, its list says whose each is); the
// buttons each as wide as the longest name.
float ControlPanel::ChoiceBesideWidth(int id) const {
    const float s = m_scale;
    if (DropdownChoice(id)) {
        return std::clamp(ChoiceWidest(id) + std::round(36 * s),
                          std::round(120 * s), std::round(280 * s));
    }
    return (float)std::max(1, ChoiceCount(id)) *
           std::max(std::round(80 * s), ChoiceWidest(id));
}

float ControlPanel::SettingHeight(const SettingEntry& entry,
                                  float width) const {
    const float s = m_scale;
    // The name beside its control (as tall as it needs), or over it (with
    // what it does under it, in the window).
    auto beside = [&](float control, float least) {
        const float room =
            width - std::round(36 * s) - std::round(8 * s) - control;
        const float text =
            WrappedHeight(SettingName(entry), m_subtitleFormat.get(),
                          room - ReasonMarkRoom(entry)) +
            DescriptionHeight(entry, room);
        return std::max(std::round(least * s), text + std::round(14 * s));
    };
    switch (entry.kind) {
        case SettingKind::Profiles: {
            // Its chips, three on a line (the profiles; "+" on its title
            // adds one), the one being edited, and a line of help (as tall
            // as its longest).
            // (Another island than the main one: a chip for the main one's
            // settings; on the main one, a line for each other monitor.)
            const bool main = !g_island || g_island->HasMainSettings();
            const size_t chips = g_profiles.size() + (main ? 0 : 1);
            float hint = 0;
            for (int i = 0; i < kProfilesHints; i++) {
                hint = std::max(
                    hint, WrappedHeight(ProfilesHint(i), m_smallFormat.get(),
                                        width - std::round(4 * s)));
            }
            // (Editing on the main one: a line of styles, its apps' lines,
            // and staying or not.)
            const float automatic =
                m_profileEdit >= 0 && main
                    ? 38 * (float)(2 + ProfileAppRows())
                    : 0;
            return std::round((4 + (float)((chips + 2) / 3) * 38 +
                               (m_profileEdit >= 0 ? 80 : 0) + automatic) *
                              s) +
                   std::max(std::round(22 * s), hint + std::round(4 * s));
        }
        case SettingKind::Monitors: {
            // (See LayoutMonitors: where it appears, the map, then with an
            // island on each monitor, a card for each.)
            const float rows = (float)((g_profiles.size() + 3) / 3);
            return std::round(
                (kMonitorsTop +
                 (g_settings.islandAllMonitors
                      ? kMonitorsMainCard +
                            (float)OtherIslands().size() *
                                (kMonitorsCardBase + rows * 38)
                      : 0)) *
                s);
        }
        case SettingKind::Label:
            return std::round(26 * s);
        case SettingKind::Style:
        case SettingKind::Theme:
        case SettingKind::Size:
        case SettingKind::Choice:
            // The style: its three choices beside its name (see
            // PlaceSettingParts); the color themes' list too.
            if (entry.kind == SettingKind::Style) {
                return beside(std::round((3 * 112 + 16) * s), 40);
            }
            if (entry.kind == SettingKind::Theme) {
                return beside(ChoiceBesideWidth(kChoiceTheme) +
                                  std::round(16 * s),
                              34);
            }
            // The banners' place: its name beside the bell and the little
            // screen (see PlaceChoicePictures), as tall as they are.
            if (entry.kind == SettingKind::Choice &&
                entry.value == kChoiceBannerPlace) {
                return std::max(beside(std::round(310 * s), 34),
                                std::round(108 * s));
            }
            // A choice beside its name: as tall as the name needs (its
            // control at the right, see ChoiceBeside).
            if (entry.kind == SettingKind::Choice &&
                ChoiceBeside(entry.value)) {
                return beside(ChoiceBesideWidth(entry.value) +
                                  std::round(16 * s),
                              34);
            }
            // The name, then its selector or slider under it (a choice's
            // buttons in rows when they don't fit one, see FitChoice).
            return SettingNameHeight(entry, width) +
                   (entry.kind == SettingKind::Choice
                        ? ChoiceControlHeight(entry.value, width)
                        : std::round(40 * s));
        case SettingKind::Place:
            return beside(std::round(60 * s), 44);
        case SettingKind::AppPlaces:
            return beside(std::round(28 * s), 34);
        case SettingKind::Icons: {
            // Its name over its icons' cells, as many on a line as fit.
            const size_t count = IconGroupSize(entry.value);
            const size_t columns = IconCellColumns(width, s);
            return SettingNameHeight(entry, width) +
                   std::round((4 + (float)((count + columns - 1) / columns) *
                                       (kIconCellHeight + kIconCellGap)) *
                              s);
        }
        case SettingKind::LyricsApps: {
            // Its name over its cards, one or two on a line (one line saying
            // there's none yet).
            const size_t columns = LyricsAppsColumns(width, s);
            const size_t rows = std::max<size_t>(
                1, (AppSwitchesOf(entry.value).size() + columns - 1) /
                       columns);
            return SettingNameHeight(entry, width) +
                   std::round((4 + (float)rows * (kLyricsAppCard + 6)) * s);
        }
        case SettingKind::PetSounds: {
            // Its name over its cards, one or two on a line.
            const size_t columns = PetSoundsColumns(width, s);
            const size_t rows = (kPetSounds + columns - 1) / columns;
            return SettingNameHeight(entry, width) +
                   std::round((4 + (float)rows * (kPetSoundCard + 6)) * s);
        }
        case SettingKind::Pref:
            return beside(
                std::round(
                    (entry.value == (int)IslandPref::AiCustom ? 156 : 52) * s),
                34);
        case SettingKind::Shortcut:
        case SettingKind::PetName:
            return beside(std::round(176 * s), 34);
        case SettingKind::Dock:
            return beside(std::round(150 * s), 44);
        case SettingKind::About:
            return beside(std::round(30 * s), 44);
        case SettingKind::Logs:
            return entry.value == 1
                       ? WrappedHeight(m_logsShown, m_smallFormat.get(),
                                       width - std::round(8 * s)) +
                             std::round(12 * s)
                       : beside(std::round(236 * s), 44);
        case SettingKind::WhatsNew:
        case SettingKind::Setup: {
            // (Each item's text leaves room for its option's small arrow,
            // see kNoteArrow.)
            float height = std::round(34 * s);
            bool first = true;
            for (const auto& [line, heading, link] :
                 entry.kind == SettingKind::Setup ? SetupLines()
                                                  : NotesLines(entry.value)) {
                const float text = WrappedHeight(
                    line,
                    heading ? m_sectionFormat.get() : m_subtitleFormat.get(),
                    width - std::round((heading ? 28 : 28 + kNoteArrow) * s));
                height += std::round(NoteGap(heading, first) * s) + text;
                first = heading;
            }
            return height + std::round(10 * s);
        }
        default:
            return std::round(34 * s);
    }
}

// The name over a selector or a slider: across the whole row.
float ControlPanel::SettingNameHeight(const SettingEntry& entry,
                                      float width) const {
    const float s = m_scale;
    const float room = width - std::round(36 * s) - std::round(8 * s);
    const float text = WrappedHeight(SettingName(entry), m_subtitleFormat.get(),
                                     room - ReasonMarkRoom(entry)) +
                       DescriptionHeight(entry, room);
    return std::max(std::round(30 * s), text + std::round(10 * s));
}

// A slider's name, the unit after its value (the hiding delay's in
// seconds, see SettingName) and its words for the search (see SettingText),
// in the sliders' order.
struct SliderText {
    PCWSTR english;
    PCWSTR portuguese;
    PCWSTR unit;
    PCWSTR words;
};
constexpr SliderText kSliderTexts[kIslandSliderCount] = {
    // 0
    {L"Size", L"Tamanho", L"%", L" Size bigger smaller Tamanho maior menor"},
    // 1
    {L"Edge distance", L"Distância da borda", L" px",
     L" Distance from the edges gap margin room space "
     L"Distância das bordas espaço margem"},
    // 2
    {L"Speed", L"Velocidade", L"%",
     L" Animation speed faster slower Velocidade das "
     L"animações mais rápido devagar"},
    // 3
    {L"Other apps' icons before scrolling",
     L"Ícones de outros apps antes de rolar", L"",
     L" Tray icons list scroll how many Ícones da "
     L"bandeja lista rolar quantos"},
    // 4
    {L"Opacity", L"Opacidade", L"%",
     L" Opacity transparency transparent see-through "
     L"Opacidade transparência transparente"},
    // 5 (in seconds, see SettingName)
    {L"Hide after", L"Esconder depois de", L"",
     L" Hide after seconds delay auto-hide line Esconder "
     L"depois segundos linha"},
    // 6
    {L"Notch curves", L"Curvas dos entalhes", L"%",
     L" Notch curves round corners MacBook Curvas dos "
     L"entalhes cantos redondos"},
    // 7
    {L"Icon size", L"Tamanho dos ícones", L"%",
     L" Icon size icons symbols buttons small big "
     L"Tamanho dos ícones símbolos botões pequenos "
     L"grandes"},
    // 8
    {L"Line opacity", L"Opacidade da linha", L"%",
     L" Line opacity transparent invisible auto-hide "
     L"Opacidade da linha transparente invisível"},
    // 9
    {L"Area that brings it back", L"Área que traz de volta", L" px",
     L" Area that brings it back activation hot corner "
     L"line auto-hide Área que traz de volta ativação "
     L"canto linha"},
    // 10
    {L"Panels size", L"Tamanho dos painéis", L"%",
     L" Panels size settings text zoom bigger 4K "
     L"Tamanho dos painéis configurações texto maior"},
    // 11
    {L"Title width", L"Largura do título", L" px",
     L" Title width length song scroll What's playing "
     L"Largura do título comprimento música rolar"},
    // 12
    {L"Pill height", L"Altura da pílula", L"%",
     L" Pill height thin fat tall Altura da pílula "
     L"fina gorda alta"},
    // 13
    {L"Pill corners", L"Cantos da pílula", L"%",
     L" Pill corners round square radius Cantos da "
     L"pílula redondos quadrados"},
    // 14
    {L"Room at the pill's ends", L"Espaço nas pontas da pílula", L"%",
     L" Room at the pill's ends width wide narrow "
     L"Espaço nas pontas da pílula largura larga "
     L"estreita"},
    // 15
    {L"Edge around", L"Borda em volta", L"%",
     L" Edge around border outline line glow rim "
     L"Borda em volta contorno linha brilho"},
    // 16
    {L"Glass blur", L"Desfoque do vidro", L"%",
     L" Glass blur blurred frosted strength Liquid "
     L"Desfoque do vidro desfocado fosco força"},
    // 17
    {L"Grid columns", L"Colunas da grade", L"",
     L" Distance from the edges gap margin room space "
     L"Distância das bordas espaço margem"},
    // 18
    {L"Visualizer sensitivity", L"Sensibilidade do visualizador", L"%",
     L" Visualizer sensitivity bars sound audio level "
     L"Sensibilidade do visualizador barras som áudio"},
    // 19
    {L"Text size", L"Tamanho dos textos", L"%",
     L" Text size texts font clock date percentage "
     L"small big Tamanho dos textos fonte relógio data "
     L"percentual pequenos grandes"},
    // 20
    {L"Bars' height", L"Altura das barras", L"%",
     L" Visualizer bars height width spacing room size "
     L"Visualizador barras altura largura espaço "
     L"tamanho"},
    // 21
    {L"Bars' width", L"Largura das barras", L"%",
     L" Visualizer bars height width spacing room size "
     L"Visualizador barras altura largura espaço "
     L"tamanho"},
    // 22
    {L"Room between the bars", L"Espaço entre as barras", L"%",
     L" Visualizer bars height width spacing room size "
     L"Visualizador barras altura largura espaço "
     L"tamanho"},
    // 23 (kSliderMediaButtons)
    {L"Media buttons size", L"Tamanho dos botões de mídia", L"%",
     L" Media buttons panel size bigger larger "
     L"What's playing Tamanho dos botões painel de "
     L"mídia maior O que está tocando"},
    // 24 (kSliderMediaPanel)
    {L"Media panel size", L"Tamanho do painel de mídia", L"%",
     L" Media buttons panel size bigger larger "
     L"What's playing Tamanho dos botões painel de "
     L"mídia maior O que está tocando"},
    // 25 (kSliderPetBusy)
    {L"Working hard from", L"Trabalhando pesado a partir de", L"%",
     L" Faísca pet busy working hard processor "
     L"memory graphics Bichinho trabalho pesado "
     L"processador memória"},
    // 26 (kSliderPetSoundVolume)
    {L"Her volume", L"O volume dela", L"%",
     L" Faísca pet sounds volume loud quiet Bichinho "
     L"sons volume"},
    // 27 (kSliderPetSize)
    {L"Her size", L"O tamanho dela", L"%",
     L" Faísca pet size bigger smaller Bichinho "
     L"tamanho maior menor"},
    // 28 (kSliderViceSpeed)
    {L"Neon speed", L"Velocidade do neon", L"%",
     L" Neon Vice speed fast slow strength glow strong "
     L"Velocidade rápido lento intensidade brilho forte"},
    // 29 (kSliderViceStrength)
    {L"Neon strength", L"Intensidade do neon", L"%",
     L" Neon Vice speed fast slow strength glow strong "
     L"Velocidade rápido lento intensidade brilho forte"},
    // 30 (kSliderPetRoom)
    {L"Room on her small pill", L"Espaço na pílula pequena dela", L"%",
     L" Faísca pet line pill width room narrow wide "
     L"Bichinho linha pílula largura espaço estreita "
     L"larga"},
    // 31 (kSliderPetLineShift)
    {L"Her height on the hidden island", L"Altura dela na ilha escondida",
     L" px",
     L" Faísca pet line height position lower higher down up edge glow "
     L"Bichinho linha altura posição descer subir borda brilho"},
    // Placeholder entries for future use (indices 28-31 already used, skip to 32-36)
    // 32 (kSliderToothlessPetRoom)
    {L"Room on Toothless' pet's small pill",
     L"Espaço na pílula pequena do bichinho do Banguela", L"%",
     L" Toothless pet line pill width room narrow wide "
     L"Bichinho linha pílula largura espaço estreita larga"},
    // 33 (kSliderToothlessPetLineShift)
    {L"Toothless' pet's height on the hidden island",
     L"Altura do bichinho do Banguela na ilha escondida", L" px",
     L" Toothless pet line height position lower higher down up edge glow "
     L"Bichinho linha altura posição descer subir borda brilho"},
    // 34 (kSliderToothlessPetBusy)
    {L"Toothless' pet working hard from",
     L"Bichinho do Banguela trabalhando pesado a partir de", L"%",
     L" Toothless pet busy working hard processor memory graphics "
     L"Bichinho trabalho pesado processador memória"},
    // 35 (kSliderToothlessPetSize)
    {L"Toothless' pet's size", L"Tamanho do bichinho do Banguela", L"%",
     L" Toothless pet size bigger smaller Bichinho tamanho maior menor"},
    // 36 (kSliderToothlessPetSoundVolume)
    {L"Toothless' pet's volume", L"Volume do bichinho do Banguela", L"%",
     L" Toothless pet sounds volume loud quiet Bichinho sons volume"},
};

// A choice's name and its words for the search (see SettingName and
// SettingText), the ones that don't change: none (nullptr) for the ones
// said there.
struct ChoiceText {
    int id;
    PCWSTR english;
    PCWSTR portuguese;
    PCWSTR words;
};
constexpr ChoiceText kChoiceTexts[] = {
    {kChoiceAnimationLevel, L"How many", L"Quantas",
     L" Level how many all partial none slower computer "
     L"Nível quantas todas parciais nenhuma computador "
     L"lento"},
    {kChoiceFrameRate, L"Frames a second", L"Quadros por segundo",
     L" Frame rate limit FPS Limite de quadros por "
     L"segundo"},
    {kChoiceDateOrder, L"Date order", L"Ordem da data",
     L" Date order day month year Ordem da data dia mês "
     L"ano"},
    {kChoiceClockFormat, L"Time format", L"Formato da hora",
     L" Time format 24 12 hours AM PM Formato da hora "
     L"horas"},
    {kChoiceWeatherUnit, L"Temperature unit", L"Unidade de temperatura",
     L" Temperature unit Celsius Fahrenheit weather "
     L"Unidade de temperatura clima"},
    {kChoiceIconColors, L"Icon colors", L"Cores dos ícones",
     L" Icon colors tint original monochrome Cores dos "
     L"ícones originais"},
    {kChoiceTrayStyle, L"Icons that aren't pinned", L"Ícones não fixados",
     L" Tray icons hidden list grid names Ícones "
     L"bandeja ocultos lista grade nomes"},
    {kChoiceWallpaper, L"Wallpaper transition",
     L"Transição do papel de parede",
     L" Wallpaper transition fade circle slide zoom "
     L"Papel de parede transição esmaecer círculo "
     L"deslizar"},
    {kChoiceNotches, L"Notches", L"Entalhes",
     L" Notches notch MacBook corners middle three Fixed "
     L"Entalhes entalhe cantos meio três Fixa"},
    {kChoiceNotchOpen, L"Line that opens the island", L"Linha que abre a ilha",
     L" Line opens island notch left middle right "
     L"Linha abre ilha entalhe esquerda meio direita"},
    {kChoiceHideWhen, L"When it hides", L"Quando esconder",
     L" When hides smart auto-hide maximized window over "
     L"covering Quando esconder automático maximizada "
     L"janela por cima cobrindo"},
    {kChoiceLineClick, L"Opens the line", L"Abre a linha",
     L" Line click open mouse hover pill Linha clique "
     L"abrir mouse pílula"},
    {kChoiceLineFade, L"Fade the line after", L"Apagar a linha depois de",
     L" Fade line OLED burn-in screen minimized Apagar "
     L"linha tela queimar minimizada"},
    {kChoiceBarSide, L"The bar's side", L"Lado da barra",
     L" Bar vertical side left right upright Barra "
     L"vertical lado esquerda direita em pé"},
    {kChoiceTextFont, L"Island font", L"Fonte da ilha", nullptr},
    {kChoiceClockFont, L"Clock font", L"Fonte do relógio", nullptr},
    {kChoiceBatteryRing, L"Ring with the battery's charge",
     L"Anel com a carga da bateria",
     L" Battery ring charge edge notch "
     L"Bateria anel carga borda entalhe"},
    {kChoiceMediaStyle, L"Media panel style", L"Estilo do painel de mídia",
     L" Media panel style Pixel Android One UI "
     L"Samsung Windows 11 cover compact What's "
     L"playing Estilo do painel de mídia capa "
     L"compacto O que está tocando"},
    {kChoiceBarAlign, L"Items in the bar", L"Itens na barra",
     L" Bar items position left center right align "
     L"Barra itens posição esquerda centro direita"},
    {kChoiceBarInnerCorners, L"The bar's inner corners",
     L"Cantos de dentro da barra",
     L" Bar corners round radius Barra cantos "
     L"arredondados raio"},
    {kChoiceBannerSize, L"Banner size", L"Tamanho do aviso", nullptr},
    {kChoiceBannerTime, L"Banner time", L"Tempo do aviso", nullptr},
    {kChoiceBrightnessStep, L"Brightness wheel step",
     L"Passo do brilho na roda",
     L" Brightness wheel step scroll notch percent "
     L"Brilho roda passo rolar clique por cento"},
    {kChoiceAiPillLimit, L"AI limits on the pill", L"Limites de IA na pílula",
     L" AI usage limits pill session week both Claude Codex IA uso "
     L"limites pílula sessão semana"},
    {kChoiceAiPillShows, L"Each AI limit shows", L"Cada limite de IA mostra",
     L" AI usage percent time left IA uso por cento tempo restante"},
    {kChoiceShelfLimit, L"Shelf holds", L"A prateleira guarda",
     L" Shelf files how many limit Prateleira arquivos "
     L"quantos limite"},
    {kChoiceEyeTheme, L"Dragon eyes' colors", L"Cores dos olhos de dragão",
     L" Dragon eyes colors theme emerald ocean amber violet crimson ice "
     L"Olhos de dragão cores tema"},
    {kChoiceEyeShape, L"Dragon eyes' shape", L"Formato dos olhos de dragão",
     L" Dragon eyes shape round oval almond triangle Olhos de dragão "
     L"formato redondo oval amêndoa triângulo"},
    {kChoiceToothlessEyeTheme, L"Toothless' eyes' colors",
     L"Cores dos olhos do Banguela",
     L" Toothless head dragon eyes colors theme emerald ocean amber violet "
     L"crimson ice Banguela cabeça olhos de dragão cores tema"},
    {kChoiceToothlessBody, L"Toothless' color", L"Cor do Banguela",
     L" Toothless head dragon color skin black white Night Fury Light Fury "
     L"lines only transparent Banguela cabeça cor pele preto branco "
     L"Fúria da Noite Fúria da Luz linhas"},
    {kChoiceBannerWidth, L"Banner width", L"Largura do aviso", nullptr},
    {kChoiceBannerCorners, L"Banner corners", L"Cantos do aviso", nullptr},
    {kChoiceBannerPlace, L"Where banners show", L"Onde os avisos aparecem",
     nullptr},
    {kChoiceFolderDrag, L"Files dragged out", L"Arquivos arrastados para fora",
     L" Folders drag files copy move ask Pastas arrastar "
     L"arquivos copiar mover perguntar"},
    {kChoiceLanguage, L"Language of the island's texts (it starts again)",
     L"Idioma dos textos da ilha (ela reinicia)",
     L" Language English Portuguese Chinese German "
     L"Spanish Russian Japanese Vietnamese translation "
     L"Idioma inglês português chinês alemão espanhol "
     L"russo japonês vietnamita tradução 语言 Sprache "
     L"Язык 言語 Tiếng Việt ngôn ngữ French Turkish "
     L"Korean francês turco coreano Français langue "
     L"Türkçe dil 한국어 언어 Indonesian Polish "
     L"Thai Traditional indonésio polonês tailandês "
     L"tradicional Bahasa Indonesia bahasa Polski "
     L"język ไทย ภาษา 繁體中文 語言"},
    {kChoiceNotesLanguage, L"Language of the notes", L"Idioma das notas",
     nullptr},
    {kChoiceFillColor, L"Color for downloads and other apps",
     L"Cor dos downloads e outros apps", nullptr},
    {kChoiceFillCopyColor, L"Color for file copies",
     L"Cor das cópias de arquivos", nullptr},
    {kChoiceFillChargeColor, L"Color for the battery charging",
     L"Cor da carga da bateria", nullptr},
    {kChoiceFillStyle, L"Fill animation", L"Animação do preenchimento",
     L" Fill animation liquid wave glow particles simple "
     L"Animação preenchimento onda líquida brilho "
     L"partículas simples"},
    {kChoiceLyricsSize, L"Lyrics size on the pill",
     L"Tamanho da letra na pílula", nullptr},
    {kChoiceLyricsWidth, L"Longest line on the pill",
     L"Comprimento da linha na pílula", nullptr},
    {kChoiceLyricsColor, L"Lyrics color", L"Cor da letra", nullptr},
    {kChoicePetColor, L"Her color", L"A cor dela", nullptr},
    {kChoiceViceColors, L"Neon colors", L"Cores do Neon",
     L" Neon Vice palette sunset Miami synthwave toxic "
     L"inferno own color Paleta pôr do sol tóxico cor "
     L"própria"},
    {kChoicePetPersonality, L"Personality", L"Personalidade", nullptr},
    {kChoicePetCarePace, L"Care pace", L"Ritmo dos cuidados",
     L" Faísca pet care pace calm normal attentive food "
     L"water love Bichinho cuidados ritmo calmo atento "
     L"comida água carinho"},
    {kChoiceBatteryChargeColor, L"Charging battery color",
     L"Cor da bateria carregando",
     L" Charging battery color green accent customize "
     L"Bateria carregando cor verde destaque personalizar"},
    {kChoiceVisualizerColor, L"Visualizer color", L"Cor do visualizador",
     L" Visualizer audio bars color rainbow accent "
     L"customize Visualizador áudio barras cor arco-íris "
     L"destaque personalizar"},
    {kChoiceRecycleMinSize, L"Recycle Bin appears", L"A lixeira aparece",
     L" Recycle Bin size MB GB always Lixeira tamanho "
     L"peso sempre"},
    {kChoiceSetupStyle, L"Style", L"Estilo", nullptr},
    {kChoiceSetupItems, L"Items on the pill", L"Itens na pílula", nullptr},
    {kChoiceSetupHide, L"Hiding", L"Esconder", nullptr},
    {kChoiceSetupTheme, L"Colors", L"Cores", nullptr},
    {kChoiceBackup, nullptr, nullptr,
     L" Export import backup file save restore Exportar "
     L"importar arquivo salvar restaurar cópia"},
    {kChoiceColors, nullptr, nullptr,
     L" Your own colors custom background text icons "
     L"Cores próprias personalizadas fundo texto ícones"},
    {kChoiceWeatherIcons, nullptr, nullptr,
     L" Weather icons emoji Meteocons Weather Icons "
     L"pictures sky Ícones do clima céu imagens"},
    {kChoiceIconPack, nullptr, nullptr,
     L" Icon pack icons theme emoji Ionicons Lucide "
     L"iPhone Mac online download folder Pacote de "
     L"ícones tema baixar pasta"},
    {kChoiceIconFolder, nullptr, nullptr,
     L" Icon folder own pictures custom SVG PNG save "
     L"Pasta de ícones imagens próprias salvar"},
    {kChoiceTranslate, nullptr, nullptr,
     L" Help translate translation texts file export "
     L"JSON review Ajudar traduzir tradução textos "
     L"arquivo exportar revisar 翻译 Übersetzen "
     L"traducir перевод 翻訳 dịch"},
};

// A choice's texts in kChoiceTexts, or none.
const ChoiceText* ChoiceTextOf(int id) {
    for (const ChoiceText& text : kChoiceTexts) {
        if (text.id == id) {
            return &text;
        }
    }
    return nullptr;
}

