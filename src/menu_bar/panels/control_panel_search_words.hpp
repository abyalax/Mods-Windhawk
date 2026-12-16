#pragma once
std::wstring ControlPanel::SettingName(const SettingEntry& entry,
                                       bool whole) const {
    // (Shared with the other islands: said on theirs.)
    const bool otherIsland = g_island && !g_island->HasMainSettings();
    switch (entry.kind) {
        case SettingKind::Style: {
            const IslandPrefInfo& info = kIslandPrefs[(int)IslandPref::Bar];
            return Tr(info.english, info.portuguese);
        }
        case SettingKind::Theme: {
            // (The chosen one's name in its list's field.)
            const IslandPrefInfo& info = kIslandPrefs[(int)IslandPref::Theme];
            return Tr(info.english, info.portuguese);
        }
        case SettingKind::Place:
            return g_settings.islandBar ? Tr(L"Place (the bar is at the top)",
                                             L"Posição (a barra fica no topo)")
                   : NotchCountWanted() > 0
                       ? Tr(L"Place (the notches are at the top)",
                            L"Posição (os entalhes ficam no topo)")
                   : g_settings.islandFreeDrag
                       ? Tr(L"Place (or drag the pill)",
                            L"Posição (ou arraste a pílula)")
                       : Tr(L"Place", L"Posição");
        case SettingKind::LyricsApps:
            return entry.value == 2
                       ? Tr(L"Apps she dances to",
                            L"Apps com que ela dan\u00e7a")
                   : entry.value == 1
                       ? Tr(L"Apps that bring the visualizer",
                            L"Apps que trazem o visualizador")
                       : Tr(L"Apps that look for lyrics",
                            L"Apps que buscam letras");
        case SettingKind::Icons:
            return IconGroupName(entry.value);
        case SettingKind::AppPlaces:
            return std::wstring(AppPlacesTitle()) +
                   (AppPlaces().empty()
                        ? std::wstring()
                        : L"  (" + std::to_wstring(AppPlaces().size()) + L")");
        case SettingKind::Size: {
            const int slider = entry.value;
            const int size = IslandSliderValue(slider);
            const SliderText& sliderText = kSliderTexts[slider];
            std::wstring name =
                std::wstring(Tr(sliderText.english, sliderText.portuguese)) +
                L" \u00B7 ";
            if (slider == 5) {
                WCHAR seconds[16];
                swprintf_s(seconds, L"%.1f s", size / 10.0);
                name += seconds;
            } else {
                name += std::to_wstring(size) + sliderText.unit;
            }
            if (slider == 2 && otherIsland) {
                name += Tr(L" (all monitors)", L" (todos os monitores)");
            }
            return name;
        }
        case SettingKind::Choice: {
            const int id = entry.value;
            // Your own colors hard to read, or how the icon pack's download
            // goes: said instead of the name.
            const std::wstring packStatus =
                id == kChoiceIconPack ? IconPackStatus() : std::wstring();
            const std::wstring weatherStatus =
                id == kChoiceWeatherIcons ? WeatherIconsStatus()
                                          : std::wstring();
            const ChoiceText* known = ChoiceTextOf(id);
            std::wstring name =
                known && known->english
                    ? Tr(known->english, known->portuguese)
                : id == kChoiceBackup
                    ? (m_backupStatus.empty()
                           ? Tr(L"A file with all of it (agenda links too)",
                                L"Um arquivo com tudo (os links das agendas "
                                L"também)")
                           : m_backupStatus.c_str())
                : id == kChoiceColors && CustomColorsHardToRead()
                    ? Tr(L"Hard to read: too alike",
                         L"Difícil de ler: cores parecidas")
                : id == kChoiceColors
                    ? Tr(L"Your own colors", L"Cores próprias")
                : id == kChoiceIconPack
                    ? (packStatus.empty()
                           ? Tr(L"Icon pack", L"Pacote de ícones")
                           : packStatus.c_str())
                : id == kChoiceWeatherIcons
                    ? (weatherStatus.empty() ? Tr(L"Weather icons",
                                                  L"Ícones do clima")
                                             : weatherStatus.c_str())
                : id == kChoiceIconFolder
                    ? (!m_iconStatus.empty() ? m_iconStatus.c_str()
                       : g_iconFolder.empty()
                           ? Tr(L"Your folder (none chosen yet)",
                                L"Sua pasta (nenhuma escolhida ainda)")
                           : g_iconFolder.c_str())
                : id == kChoiceTranslate
                    ? TranslateRowName(m_translateStatus)
                    : L"";
            if (otherIsland &&
                (id == kChoiceAnimationLevel || id == kChoiceFrameRate ||
                 id == kChoiceLanguage)) {
                name += Tr(L" (all monitors)", L" (todos os monitores)");
            }
            return name;
        }
        case SettingKind::Pref: {
            const IslandPref pref = (IslandPref)entry.value;
            const IslandPrefInfo& info = kIslandPrefs[entry.value];
            std::wstring name = Tr(info.english, info.portuguese);
            // (A few long ones shortened in the window, whole in the bubble
            // from them: see DrawInfoTip.)
            struct ShortName {
                IslandPref pref;
                PCWSTR english;
                PCWSTR portuguese;
            };
            static const ShortName kShortNames[] = {
                {IslandPref::WindowColor,
                 L"Colors following the app in front",
                 L"Cores seguindo o app da frente"},
                {IslandPref::LiquidGlass,
                 L"Blurred glass with a bright edge",
                 L"Vidro desfocado com borda de luz"},
                {IslandPref::Tips,
                 L"Tips under the icons and buttons",
                 L"Dicas sob os ícones e botões"},
                {IslandPref::DownloadFill,
                 L"The pill fills with downloads",
                 L"A pílula enche com downloads"},
                {IslandPref::OwnNotifications,
                 L"The island handles notifications",
                 L"A ilha cuida das notificações"},
                {IslandPref::FoldApps,
                 L"Fold the apps into an arrow",
                 L"Recolher os apps numa seta"},
                {IslandPref::GroupApps,
                 L"One icon per app",
                 L"Um ícone por app"},
                {IslandPref::StatusNotices,
                 L"Status notices",
                 L"Avisos de status"},
            };
            if (!whole && m_windowed) {
                for (const auto& brief : kShortNames) {
                    if (brief.pref == pref) {
                        name = Tr(brief.english, brief.portuguese);
                    }
                }
            }
            if (otherIsland && IsSharedPref(pref) && !MainIslandOnly(pref)) {
                name += Tr(L" (all monitors)", L" (todos os monitores)");
            }
            // (Its keys as recorded, in every language.)
            if (pref == IslandPref::MinimizeKey && name.starts_with(L"Win+J")) {
                name.replace(0, 5, ShortcutText(g_minimizeShortcut, false));
            }
            // (komorebi starting with whkd, which isn't there: it'd fail.)
            // (The glass giving way to the plain color for now.)
            if (pref == IslandPref::LiquidGlass && g_settings.islandLiquidGlass &&
                g_energySaver) {
                name += Tr(L" · plain color while Windows' energy saver is on",
                           L" · cor lisa enquanto a economia de energia do Windows "
                           L"está ligada");
            } else if (pref == IslandPref::LiquidGlass &&
                       g_settings.islandLiquidGlass &&
                       !g_transparencyEffects) {
                name += Tr(L" · plain color: Windows' transparency effects are "
                           L"off (Personalization > Colors)",
                           L" · cor lisa: os efeitos de transparência do "
                           L"Windows estão desligados (Personalização > Cores)");
            }
            if (pref == IslandPref::KomorebiWhkd && g_settings.komorebiWhkd &&
                g_komorebiFound == 1 && g_whkdFound == 0) {
                name += Tr(L" · whkd isn't installed (winget install "
                           L"LGUG2Z.whkd)",
                           L" · o whkd não está instalado (winget install "
                           L"LGUG2Z.whkd)");
            }
            if (pref == IslandPref::AiCustom && !m_aiCustomStatus.empty()) {
                name += L" · " + m_aiCustomStatus;
            }
            return name;
        }
        case SettingKind::Dock:
            return Tr(L"The dock is set up in Windhawk",
                      L"A dock é configurada no Windhawk");
        case SettingKind::Setup: {
            static constexpr PCWSTR kTitles[kSetupSteps][2] = {
                {L"Welcome to Mac Island & Dock",
                 L"Boas-vindas ao Mac Island & Dock"},
                {L"Style", L"Estilo"},
                {L"Items on the pill", L"Itens na pílula"},
                {L"Hiding and notifications", L"Esconder e notificações"},
                {L"Look and dock", L"Aparência e dock"},
                {L"All set", L"Tudo pronto"},
            };
            const int step = std::clamp(m_setup.step, 0, kSetupSteps - 1);
            return Tr(kTitles[step][0], kTitles[step][1]);
        }
        case SettingKind::About:
            switch (entry.value) {
                case 0:
                    return std::wstring(L"Mac Island & Dock " WH_MOD_VERSION) +
                           Tr(L" by caliberda", L" por caliberda");
                case 1:
                    return std::wstring(Tr(L"Website", L"Site")) +
                           L" · caliberda.com.br";
                case 2:
                    return std::wstring(Tr(L"Report a bug", L"Relatar um bug")) +
                           L" · GitHub";
                case 4:
                    return std::wstring(Tr(L"The mod's site", L"Site do mod")) +
                           L" · island.caliberda.com.br";
                default:
                    return L"Instagram · @cesar.kali";
            }
        case SettingKind::Logs:
            if (entry.value == 1) {
                return {};
            }
            return std::wstring(Tr(L"The island's logs", L"Os logs da ilha")) +
                   (m_logsStatus.empty() ? L"" : L" · " + m_logsStatus);
        case SettingKind::WhatsNew: {
            if (entry.value == kReleaseNotesCount) {
                return Tr(L"Earlier versions, on the mod's site",
                          L"Versões anteriores, no site do mod");
            }
            if (entry.value < 0 || entry.value >= kReleaseNotesCount) {
                return {};
            }
            const std::wstring version = kReleaseNotes[entry.value].version;
            return L"Mac Island & Dock " + version +
                   (version == std::wstring(L"" WH_MOD_VERSION)
                        ? L" \u00B7 " + std::wstring(Tr(L"installed",
                                                         L"instalada"))
                        : std::wstring());
        }
        case SettingKind::PetSounds:
            return m_petSoundNote.empty()
                       ? std::wstring(Tr(L"Sounds of each event",
                                         L"Sons de cada evento"))
                       : std::wstring(Tr(L"Sounds of each event",
                                         L"Sons de cada evento")) +
                             L" \u00B7 " + m_petSoundNote;
        case SettingKind::PetName:
            return Tr(L"Name", L"Nome");
        case SettingKind::Shortcut: {
            std::wstring name = Tr(L"Keys", L"Teclas");
            if (m_recordingShortcut && entry.value == m_recordingSlot) {
                name += Tr(L" · press the new keys (Esc cancels)",
                           L" · pressione as novas teclas (Esc cancela)");
            }
            if (!m_shortcutNote.empty() && entry.value == m_recordingSlot) {
                name += L" · " + m_shortcutNote;
            }
            return name;
        }
        default:
            return {};
    }
}

// What an option does, in a line under its name (in the window only, see
// LayoutSettingsWindow), like Windows' Settings: a short one where the
// whole one is longer (that one in the bubble from it, see DrawInfoTip).
std::wstring ControlPanel::SettingDescription(const SettingEntry& entry,
                                              bool whole) const {
    if (!m_windowed) {
        return {};
    }
    struct Description {
        SettingKind kind;
        int value;
        PCWSTR english;
        PCWSTR portuguese;
    };
    static const Description kDescriptions[] = {
        {SettingKind::Profiles, 0,
         L"Switches, adds, renames, updates or deletes your profiles",
         L"Troca, adiciona, renomeia, atualiza ou exclui seus perfis"},
        {SettingKind::Choice, kChoiceBackup,
         L"Saves a backup file or loads one; Reset puts every setting back "
         L"to its default (clicked twice)",
         L"Salva um arquivo de backup ou carrega um; Redefinir volta todas as "
         L"configurações ao padrão (dois cliques)"},
        {SettingKind::Choice, kChoiceLanguage,
         L"Applies to every monitor, and the island restarts to apply it",
         L"Vale para todos os monitores, e a ilha reinicia para aplicar"},
        {SettingKind::Choice, kChoiceTranslate,
         L"Saves every text of the island in a file, in the language chosen "
         L"if it isn't English, to translate or fix. Send it in a new issue "
         L"at the Windhawk repository",
         L"Salva todos os textos da ilha em um arquivo, no idioma escolhido "
         L"se não for inglês, para traduzir ou corrigir. Envie em uma nova "
         L"issue no repositório do Windhawk"},
        {SettingKind::Place, 0,
         L"Picks the screen spot for the pill, on a grid",
         L"Escolhe o ponto da tela para a pílula, em uma grade"},
        {SettingKind::LyricsApps, 0,
         L"The apps seen playing; a click turns one's lyrics off, and "
         L"nothing of its songs is sent to lrclib.net",
         L"Os apps vistos tocando; um clique desliga as letras de um, e nada "
         L"das músicas dele é enviado ao lrclib.net"},
        {SettingKind::LyricsApps, 1,
         L"The apps heard playing, also players without Windows' media "
         L"controls; with some on, only they bring it. With none on, any "
         L"sound does",
         L"Os apps ouvidos tocando, também players sem os controles de "
         L"mídia do Windows; com alguns ligados, só eles o trazem. Sem "
         L"nenhum ligado, qualquer som traz"},
        {SettingKind::LyricsApps, 2,
         L"The apps seen playing; only the ones you check make her dance and "
         L"react to songs. Empty until an app plays",
         L"Os apps vistos tocando; s\u00f3 os que voc\u00ea marcar a fazem "
         L"dan\u00e7ar e reagir \u00e0s m\u00fasicas. Vazio at\u00e9 um app "
         L"tocar"},
        {SettingKind::AppPlaces, 0,
         L"Gives chosen apps their own icons, clock and order while they're in "
         L"front (in the Island style, their own spot too). Each style has "
         L"its own list",
         L"Dá a apps escolhidos ícones, relógio e ordem próprios enquanto "
         L"estão na frente (no estilo Ilha, um lugar próprio também). Cada "
         L"estilo tem a sua lista"},
        {SettingKind::Pref, (int)IslandPref::FreeDrag,
         L"Drag the pill to any spot on the screen (not with notches)",
         L"Arraste a pílula para qualquer ponto da tela (não com entalhes)"},
        {SettingKind::Pref, (int)IslandPref::VerticalSides,
         L"Stands the pill up on the left and right edges (not with notches)",
         L"Põe a pílula em pé nas bordas esquerda e direita (não com "
         L"entalhes)"},
        {SettingKind::Pref, (int)IslandPref::AutoHide,
         L"Shrinks the pill to a thin line on the screen edge when idle",
         L"Reduz a pílula a uma linha fina na borda da tela quando parada"},
        {SettingKind::Choice, kChoiceLineClick,
         L"With a click, the line only grows under the mouse and opens when "
         L"clicked (the hidden Bar's clock too)",
         L"Com um clique, a linha só cresce sob o mouse e abre quando "
         L"clicada (o relógio da Barra escondida também)"},
        {SettingKind::Choice, kChoiceLineFade,
         L"For OLED screens: the minimized line fades away after this long, "
         L"back when the mouse reaches it",
         L"Para telas OLED: a linha minimizada some depois desse tempo e "
         L"volta quando o mouse chega nela"},
        {SettingKind::Choice, kChoiceHideWhen,
         L"Hides when the mouse leaves, or only while a window is maximized "
         L"or over it",
         L"Esconde quando o mouse sai, ou só enquanto uma janela está "
         L"maximizada ou por cima"},
        {SettingKind::Pref, (int)IslandPref::HideClock,
         L"Hidden, a small pill with the time stays instead of the line (the "
         L"line while a window is under it). The Bar hidden with Win+J closes "
         L"into it too",
         L"Escondida, fica uma pílula pequena com a hora no lugar da linha (a "
         L"linha enquanto uma janela está embaixo dela). A Barra escondida com "
         L"Win+J também vira essa pílula"},
        {SettingKind::Size, 5,
         L"Seconds the pill waits after the mouse leaves before it hides",
         L"Segundos que a pílula espera após o mouse sair antes de esconder"},
        {SettingKind::Size, 8,
         L"How visible the thin line, or Faísca's small pill, is when the "
         L"pill is hidden",
         L"Quão visível é a linha fina, ou a pílula pequena da Faísca, quando "
         L"a pílula está escondida"},
        {SettingKind::Size, 9,
         L"Width of the edge zone where the mouse brings the pill back",
         L"Largura da zona na borda em que o mouse traz a pílula de volta"},
        {SettingKind::Pref, (int)IslandPref::MinimizeButton,
         L"Adds a small arrow at the pill's end that hides it to its line",
         L"Põe uma setinha na ponta da pílula que a esconde na linha"},
        {SettingKind::Size, 1,
         L"Gap between the pill and the screen edge (not with the bar or "
         L"notches)",
         L"Espaço entre a pílula e a borda da tela (não com a barra ou "
         L"entalhes)"},
        {SettingKind::Style, 0,
         L"Pill floats, Fixed keeps its room on the screen, Bar spans the "
         L"edge",
         L"Pílula flutua, Fixa guarda seu espaço na tela, Barra ocupa a borda"},
        {SettingKind::Choice, kChoiceNotches,
         L"Splits the island into notches against the top edge, around the "
         L"camera; the Island and Fixed styles each keep their own",
         L"Divide a ilha em entalhes na borda de cima, em volta da câmera; os "
         L"estilos Ilha e Fixa guardam cada um o seu"},
        {SettingKind::Choice, kChoiceNotchOpen,
         L"With the island hidden, only this notch's line shows and opens it",
         L"Com a ilha escondida, só a linha deste entalhe aparece e a abre"},
        {SettingKind::Size, 6,
         L"How round the notch curves are in the Fixed style",
         L"O quanto as curvas dos entalhes são arredondadas no estilo Fixa"},
        {SettingKind::Pref, (int)IslandPref::NotchEach,
         L"Each notch hides alone instead of all at once (Fixed only)",
         L"Cada entalhe se esconde sozinho em vez de todos juntos (só estilo "
         L"Fixa)"},
        {SettingKind::Theme, 0,
         L"The island's color theme",
         L"O tema de cores da ilha"},
        {SettingKind::Choice, kChoiceViceColors,
         L"Five neon palettes (the line, the highlight and the icons) or one "
         L"the island makes from a color of yours",
         L"Cinco paletas de neon (a linha, o destaque e os ícones) ou uma "
         L"que a ilha monta a partir de uma cor sua"},
        {SettingKind::Pref, (int)IslandPref::ViceFlow,
         L"The colors flow along the neon line and it glows like real neon. "
         L"Uses more of the PC: the island draws about 30 frames a second "
         L"while it shows",
         L"As cores correm pela linha neon e ela brilha como neon de "
         L"verdade. Usa mais o PC: a ilha desenha cerca de 30 quadros por "
         L"segundo enquanto aparece"},
        {SettingKind::Pref, (int)IslandPref::ViceBlack,
         L"The island's background solid black, good on OLED screens; the "
         L"neon stays",
         L"O fundo da ilha fica preto sólido, bom em telas OLED; o neon "
         L"continua"},
        {SettingKind::Pref, (int)IslandPref::ViceOwnBack,
         L"Fill, texts and icons in your own colors; the neon stays",
         L"Fundo, textos e ícones nas suas Cores próprias; o neon continua"},
        {SettingKind::Pref, (int)IslandPref::VicePause,
         L"PAUSED, Resume and Wasted in the power menu, like a game's",
         L"PAUSADO, Continuar e Wasted no menu de energia, como num jogo"},
        {SettingKind::Choice, kChoiceColors,
         L"Opens pickers for the fill, text and icon colors",
         L"Abre seletores para as cores de fundo, texto e ícones"},
        {SettingKind::Pref, (int)IslandPref::WindowColor,
         L"The island takes the color of the app in front",
         L"A ilha assume a cor do app que está na frente"},
        {SettingKind::Size, 4,
         L"How solid the island's fill is, from see-through to full",
         L"Quão sólido é o fundo da ilha, de transparente a total"},
        {SettingKind::Pref, (int)IslandPref::LiquidGlass,
         L"See-through blurred pill with a bright edge, needs Windows "
         L"transparency",
         L"Pílula transparente e desfocada com borda de luz, precisa da "
         L"transparência do Windows"},
        {SettingKind::Pref, (int)IslandPref::GlassTranslucent,
         L"Lighter tint and livelier colors on the glass",
         L"Tinta mais leve e cores mais vivas no vidro"},
        {SettingKind::Size, 16,
         L"How strongly the glass blurs what is behind it",
         L"O quanto o vidro desfoca o que está atrás"},
        {SettingKind::Pref, (int)IslandPref::Frosted,
         L"Frosted look for the bar and the Fixed strip, needs Windows "
         L"transparency",
         L"Aparência fosca na barra e na faixa Fixa, precisa da transparência "
         L"do Windows"},
        {SettingKind::Pref, (int)IslandPref::BarClear,
         L"Only the bar's items over what is behind it; with the frosted look, "
         L"only the blur",
         L"Só os itens da barra sobre o que está atrás; com a aparência "
         L"fosca, só o desfoque"},
        {SettingKind::Size, 12,
         L"Makes the pill taller or shorter (not with the bar)",
         L"Deixa a pílula mais alta ou mais baixa (não com a barra)"},
        {SettingKind::Size, 13,
         L"From square to fully round corners (not with the bar or notches)",
         L"De cantos retos a totalmente redondos (não com a barra ou "
         L"entalhes)"},
        {SettingKind::Size, 14,
         L"Padding before the first item and after the last one",
         L"Margem antes do primeiro item e depois do último"},
        {SettingKind::Size, 15,
         L"How visible the thin outline around the pill is",
         L"Quão visível é o contorno fino em volta da pílula"},
        {SettingKind::Size, 0,
         L"Scales the pill, icons and panels together",
         L"Dimensiona a pílula, os ícones e os painéis juntos"},
        {SettingKind::Size, 7,
         L"Scales only the icons on the pill (their room too)",
         L"Dimensiona só os ícones da pílula (o espaço deles também)"},
        {SettingKind::Size, 19,
         L"Scales only the texts on the pill: the clock, percentages and "
         L"titles",
         L"Dimensiona só os textos da pílula: o relógio, os percentuais e "
         L"os títulos"},
        {SettingKind::Choice, kChoiceIconPack,
         L"Windows, Windows 10 and Emoji are Windows' own fonts. The online "
         L"ones (all free to use: MIT, Apache 2.0 or ISC) go online once, "
         L"when chosen: about 150 small SVG pictures are downloaded from "
         L"cdn.jsdelivr.net (a plain request for each file, nothing about you "
         L"or your PC is sent), kept in the mod's folder, and never "
         L"downloaded again. An icon a pack hasn't stays Windows'. Your "
         L"folder: a picture (PNG, SVG, ICO...) per icon, named after it",
         L"Windows, Windows 10 e Emoji são fontes do próprio Windows. Os "
         L"online (todos de uso livre: MIT, Apache 2.0 ou ISC) usam a "
         L"internet uma vez, quando escolhidos: cerca de 150 imagens SVG "
         L"pequenas são baixadas de cdn.jsdelivr.net (um pedido simples por "
         L"arquivo, nada sobre você ou o seu PC é enviado), guardadas na "
         L"pasta do mod e nunca baixadas de novo. Um ícone que o pacote não "
         L"tem fica o do Windows. Sua pasta: uma imagem (PNG, SVG, ICO...) "
         L"por ícone, com o nome dele"},
        {SettingKind::Choice, kChoiceIconColors,
         L"Like the island: only the shapes of the emojis and of your "
         L"pictures, in the island's colors. Their own: as they are",
         L"Como a ilha: só o formato dos emojis e das suas imagens, nas "
         L"cores da ilha. As próprias: como são"},
        {SettingKind::Choice, kChoiceIconFolder,
         L"Save Windows' icons puts a picture of every icon in the folder, "
         L"named after it (wifi.png, battery-5.png...): replace the ones you "
         L"want, and they show a moment later",
         L"Salvar ícones do Windows coloca na pasta uma imagem de cada "
         L"ícone, com o nome dele (wifi.png, battery-5.png...): troque as que "
         L"quiser e elas aparecem logo depois"},
        {SettingKind::Icons, (int)IconGroup::Status,
         L"Wi-Fi, sound, battery, the bell and the clock, each step of them. "
         L"Click an icon to use a picture of your own for it, its brush (top "
         L"left) for a color of its own; the x goes back to the pack's",
         L"Wi-Fi, som, bateria, o sino e o relógio, cada etapa deles. Clique "
         L"num ícone para usar uma imagem sua nele, no pincel (em cima à "
         L"esquerda) para uma cor só dele; o x volta ao do pacote"},
        {SettingKind::Icons, (int)IconGroup::Media,
         L"What's playing's buttons and pictures",
         L"Os botões e as imagens do que está tocando"},
        {SettingKind::Icons, (int)IconGroup::Controls,
         L"The control center's buttons",
         L"Os botões da central de controle"},
        {SettingKind::Icons, (int)IconGroup::Pill,
         L"The pill's other items", L"Os outros itens da pílula"},
        {SettingKind::Icons, (int)IconGroup::Buttons,
         L"The buttons on the panels", L"Os botões dos painéis"},
        {SettingKind::Icons, (int)IconGroup::Other,
         L"The settings' own icons",
         L"Os ícones das próprias configurações"},
        {SettingKind::Size, 10,
         L"Scales the control center, calendar and other panels",
         L"Dimensiona a central de controle, o calendário e outros painéis"},
        {SettingKind::Pref, (int)IslandPref::PanelsFollow,
         L"Panels open as wide as the island is",
         L"Os painéis abrem com a mesma largura da ilha"},
        {SettingKind::Pref, (int)IslandPref::Tips,
         L"Shows small bubbles with names and app notifications on hover",
         L"Mostra balões com nomes e notificações de apps ao passar o mouse"},
        {SettingKind::Pref, (int)IslandPref::HoverHighlight,
         L"Lights up the item the mouse is over",
         L"Acende o item em que o mouse está"},
        {SettingKind::Pref, (int)IslandPref::Animations,
         L"Turns the island's animations on or off, on every monitor",
         L"Liga ou desliga as animações da ilha, em todos os monitores"},
        {SettingKind::Choice, kChoiceAnimationLevel,
         L"Chooses how many animations play, on every monitor",
         L"Escolhe quantas animações tocam, em todos os monitores"},
        {SettingKind::Size, 2,
         L"Speeds up or slows down the animations, on every monitor",
         L"Acelera ou desacelera as animações, em todos os monitores"},
        {SettingKind::Choice, kChoiceFrameRate,
         L"Smoothness of the animations, matching the screen or a fixed rate",
         L"Fluidez das animações, igual à tela ou em uma taxa fixa"},
        {SettingKind::Order, 0,
         L"Drag the groups to reorder them, the minimize arrow stays last",
         L"Arraste os grupos para reordenar, a seta de minimizar fica por "
         L"último"},
        {SettingKind::Pref, (int)IslandPref::ClockCenter,
         L"Puts the clock in the middle with the other items around it",
         L"Põe o relógio no meio com os outros itens em volta"},
        {SettingKind::Pref, (int)IslandPref::BarCorners,
         L"In the bar, sends items to the screen corners: with the clock in "
         L"the middle, the ones before it go to the left and the others to "
         L"the right; without it, the first separator line of the order "
         L"splits them. With two separator lines the bar has three parts "
         L"instead: left corner, middle of the screen (the clock joins it) "
         L"and right corner",
         L"Na barra, leva os itens aos cantos da tela: com o relógio no "
         L"meio, os de antes dele vão para a esquerda e os outros para a "
         L"direita; sem ele, a primeira linha separadora da ordem divide os "
         L"itens. Com duas linhas separadoras a barra tem três partes: canto "
         L"esquerdo, meio da tela (o relógio entra nele) e canto direito"},
        {SettingKind::Choice, kChoiceBarSide,
         L"The bar at the top, or upright on the left or the right edge, its "
         L"items one under the other; windows keep out of its strip",
         L"A barra no topo, ou em pé na borda esquerda ou direita, com os "
         L"itens um embaixo do outro; as janelas ficam fora da faixa dela"},
        {SettingKind::Choice, kChoiceTextFont,
         L"The pill's and the panels' texts, in a font from your PC (click "
         L"it again to pick another)",
         L"Os textos da pílula e dos painéis, numa fonte do seu PC (clique "
         L"de novo para escolher outra)"},
        {SettingKind::Choice, kChoiceClockFont,
         L"The clock on the pill and in the calendar, in a font of its own",
         L"O relógio na pílula e no calendário, numa fonte só dele"},
        {SettingKind::Choice, kChoiceBatteryRing,
         L"A ring along the edge shows the charge: green above 40%, yellow "
         L"down to 20%, red below. Not as the line, nor on the Bar style",
         L"Um anel na borda mostra a carga: verde acima de 40%, amarelo "
         L"até 20%, vermelho abaixo. Não na linha nem no estilo Barra"},
        {SettingKind::Choice, kChoiceMediaStyle,
         L"How the What's playing panel looks: the usual one, Pixel "
         L"(Android), One UI (Samsung), Windows 11, or only the cover "
         L"with the buttons over it. It opens from What's playing or "
         L"the cover on the pill",
         L"Como fica o painel do que está tocando: o de sempre, "
         L"Pixel (Android), One UI (Samsung), Windows 11, ou só a "
         L"capa com os botões por cima. Ele abre pelo O que está "
         L"tocando ou pela capa na pílula"},
        {SettingKind::Choice, kChoiceBarAlign,
         L"Where the items go along the bar. Automatic: around the clock "
         L"when it's in the middle, otherwise at the right end",
         L"Onde os itens ficam ao longo da barra. Automático: em volta do "
         L"relógio quando ele está no meio, senão na ponta direita"},
        {SettingKind::Choice, kChoiceBarInnerCorners,
         L"Rounds the corners where the bar meets the screen, like a "
         L"screen's own round corners",
         L"Arredonda os cantos onde a barra encontra a tela, como os cantos "
         L"redondos da própria tela"},
        {SettingKind::Pref, (int)IslandPref::Network,
         L"Shows the control center's icon, click for Wi-Fi, Bluetooth, "
         L"volume and more",
         L"Mostra o ícone da central de controle, clique para Wi-Fi, "
         L"Bluetooth, volume e mais"},
        {SettingKind::Pref, (int)IslandPref::Volume,
         L"Shows the volume icon, click for the volume panel",
         L"Mostra o ícone de volume, clique para abrir o painel"},
        {SettingKind::Pref, (int)IslandPref::VolumePercent,
         L"Writes the volume level as a number next to its icon",
         L"Escreve o nível do volume como número ao lado do ícone"},
        {SettingKind::Pref, (int)IslandPref::Battery,
         L"Shows the battery icon on the pill",
         L"Mostra o ícone da bateria na pílula"},
        {SettingKind::Pref, (int)IslandPref::BatteryPercent,
         L"Writes the charge level as a number next to its icon",
         L"Escreve o nível de carga como número ao lado do ícone"},
        {SettingKind::Choice, kChoicePetColor,
         L"Eight colors, Windows' accent or your own",
         L"Oito cores, o destaque do Windows ou a sua"},
        {SettingKind::Choice, kChoicePetPersonality,
         L"How often she does something by herself while idle (looks "
         L"around, hops, spins, stretches)",
         L"Com que frequência ela faz algo sozinha quando está parada "
         L"(olha em volta, pula, gira, se espreguiça)"},
        {SettingKind::Choice, kChoicePetCarePace,
         L"How fast her needs come back as you use the PC: calm (about "
         L"a day), normal (8 hours) or attentive (3 hours)",
         L"Com que rapidez ela volta a pedir enquanto você usa o PC: "
         L"calmo (cerca de um dia), normal (8 horas) ou atento (3 "
         L"horas)"},
        {SettingKind::Choice, kChoiceBatteryChargeColor,
         L"The battery icon's color while it charges; green is the usual, "
         L"like a phone's",
         L"A cor do ícone da bateria enquanto carrega; verde é o normal, "
         L"como num celular"},
        {SettingKind::Pref, (int)IslandPref::Brightness,
         L"Shows the screen brightness, scroll the wheel on it to change",
         L"Mostra o brilho da tela, role a roda sobre ele para mudar"},
        {SettingKind::Choice, kChoiceBrightnessStep,
         L"How much one notch of the mouse wheel changes the brightness, on "
         L"the pill and in the control center",
         L"Quanto um clique da roda do mouse muda o brilho, na pílula e na "
         L"central de controle"},
        {SettingKind::Pref, (int)IslandPref::Microphone,
         L"Adds a button that mutes and unmutes the microphone",
         L"Adiciona um botão que silencia e reativa o microfone"},
        {SettingKind::Pref, (int)IslandPref::Privacy,
         L"Shows a mark and the app name while the mic, camera or location is "
         L"used",
         L"Mostra uma marca e o nome do app enquanto microfone, câmera ou "
         L"localização estão em uso"},
        {SettingKind::Pref, (int)IslandPref::InputMethod,
         L"Shows the current keyboard language, like the Windows indicator",
         L"Mostra o idioma atual do teclado, como o indicador do Windows"},
        {SettingKind::Pref, (int)IslandPref::ThemeButton,
         L"Adds a button that switches Windows between light and dark",
         L"Adiciona um botão que alterna o Windows entre claro e escuro"},
        {SettingKind::Pref, (int)IslandPref::Power,
         L"Adds a button for sleep, restart and shut down",
         L"Adiciona um botão para suspender, reiniciar e desligar"},
        {SettingKind::Pref, (int)IslandPref::Bell,
         L"Adds the notifications bell to the pill",
         L"Adiciona o sino de notificações à pílula"},
        {SettingKind::Pref, (int)IslandPref::Desktops,
         L"Shows the virtual desktops, scroll the wheel on it to switch; a "
         L"click opens their list, where the pencil renames one (Windows 11 "
         L"24H2 and later)",
         L"Mostra as áreas de trabalho virtuais, role a roda sobre ele para "
         L"trocar; um clique abre a lista delas, onde o lápis renomeia uma "
         L"(Windows 11 24H2 ou mais novo)"},
        {SettingKind::Pref, (int)IslandPref::FocusedApp,
         L"Shows the icon and name of the app in focus on this monitor",
         L"Mostra o ícone e o nome do app em foco neste monitor"},
        {SettingKind::Pref, (int)IslandPref::Folders,
         L"Opens a panel with your folder and place shortcuts",
         L"Abre um painel com seus atalhos de pastas e locais"},
        {SettingKind::Choice, kChoiceFolderDrag,
         L"Files dragged out of the folders panel or the shelf into an app: "
         L"copied or moved, or asked (the first time, remembered, or every "
         L"time)",
         L"Arquivos arrastados do painel de pastas ou da prateleira para um "
         L"app: copiados ou movidos, ou perguntado (na primeira vez, e "
         L"lembrado, ou sempre)"},
        {SettingKind::Pref, (int)IslandPref::Wallpaper,
         L"Cycles through the pictures of a folder as your wallpaper",
         L"Alterna as imagens de uma pasta como papel de parede"},
        {SettingKind::Choice, kChoiceWallpaper,
         L"The effect shown when the wallpaper changes",
         L"O efeito mostrado quando o papel de parede muda"},
        {SettingKind::Pref, (int)IslandPref::UsbDrives,
         L"Shows an icon to open or eject plugged-in USB drives",
         L"Mostra um ícone para abrir ou ejetar pendrives conectados"},
        {SettingKind::Pref, (int)IslandPref::UsbNotify,
         L"Shows a notice each time a USB drive is plugged in",
         L"Mostra um aviso toda vez que um pendrive é conectado"},
        {SettingKind::Pref, (int)IslandPref::RecycleBin,
         L"Adds the Recycle Bin to the pill",
         L"Adiciona a Lixeira à pílula"},
        {SettingKind::Choice, kChoiceRecycleMinSize,
         L"Always, or only once what's in it weighs this much (it comes and "
         L"goes by itself)",
         L"Sempre, ou só quando o que tem nela pesar isso (ela aparece e some "
         L"sozinha)"},
        {SettingKind::Pref, (int)IslandPref::Notes,
         L"Adds a button that opens your quick notes",
         L"Adiciona um botão que abre suas anotações rápidas"},
        {SettingKind::Pref, (int)IslandPref::Tasks,
         L"Adds a button that opens your to-do list",
         L"Adiciona um botão que abre sua lista de tarefas"},
        {SettingKind::Pref, (int)IslandPref::Shortcuts,
         L"Adds a button that lists the keyboard shortcuts",
         L"Adiciona um botão que lista os atalhos do teclado"},
        {SettingKind::Pref, (int)IslandPref::Weather,
         L"Shows the weather, it needs an internet connection",
         L"Mostra o clima, precisa de conexão com a internet"},
        {SettingKind::Choice, kChoiceWeatherIcons,
         L"The sky as emoji, with the icon pack chosen in the Icons tab, or "
         L"with a set of weather pictures downloaded once when chosen "
         L"(Meteocons in color, Weather Icons in one color)",
         L"O céu como emoji, com o pacote de ícones escolhido na aba Ícones, "
         L"ou com um conjunto de imagens do clima baixado uma vez quando "
         L"escolhido (Meteocons coloridos, Weather Icons de uma cor)"},
        {SettingKind::Choice, kChoiceWeatherUnit,
         L"Follows Windows' measurement system or forces Celsius or Fahrenheit",
         L"Segue o sistema de medidas do Windows ou força Celsius ou "
         L"Fahrenheit"},
        {SettingKind::Pref, (int)IslandPref::Updates,
         L"Shows pending app and Windows updates from winget and Windows "
         L"Update",
         L"Mostra atualizações pendentes de apps e do Windows pelo winget e "
         L"Windows Update"},
        {SettingKind::Pref, (int)IslandPref::Profiles,
         L"Adds a button to switch profiles from the pill",
         L"Adiciona um botão para trocar de perfil pela pílula"},
        {SettingKind::Pref, (int)IslandPref::UsageCpu,
         L"Shows how busy the processor is",
         L"Mostra o quanto o processador está ocupado"},
        {SettingKind::Pref, (int)IslandPref::UsageRam,
         L"Shows how much memory is in use",
         L"Mostra quanta memória está em uso"},
        {SettingKind::Pref, (int)IslandPref::UsageVram,
         L"Shows how much video memory is in use",
         L"Mostra quanta memória de vídeo está em uso"},
        {SettingKind::Pref, (int)IslandPref::NetSpeed,
         L"Shows the current upload and download speed",
         L"Mostra a velocidade atual de envio e recebimento"},
        {SettingKind::Pref, (int)IslandPref::Timer,
         L"Adds a timer, a stopwatch and a Pomodoro to the pill",
         L"Adiciona timer, cronômetro e Pomodoro à pílula"},
        {SettingKind::Pref, (int)IslandPref::Visualizer,
         L"Shows bars that move with the sound that is playing",
         L"Mostra barras que se mexem com o som que está tocando"},
        {SettingKind::Choice, kChoiceVisualizerColor,
         L"The bars' color; the rainbow gives each bar its own, going around "
         L"slowly",
         L"A cor das barras; o arco-íris dá a cada barra a sua, girando "
         L"devagar"},
        {SettingKind::Pref, (int)IslandPref::VisualizerSmooth,
         L"Each bar sways on its own, softly, as loud as the sound; off, "
         L"they jump with the beat",
         L"Cada barra balança sozinha, suave, conforme o volume; desligado, "
         L"elas pulam com a batida"},
        {SettingKind::Pref, (int)IslandPref::ActionNetwork,
         L"Puts a one-click Wi-Fi and network button on the pill",
         L"Põe na pílula um botão de Wi-Fi e rede de um clique"},
        {SettingKind::Pref, (int)IslandPref::ActionPages,
         L"A right click on a control center button on the pill opens its "
         L"page in Windows' Settings instead of the island's settings "
         L"bubble",
         L"Um clique direito num botão da central de controle na pílula "
         L"abre a página dele nas Configurações do Windows, em vez do balão "
         L"de configurações da ilha"},
        {SettingKind::Pref, (int)IslandPref::ActionBluetooth,
         L"Puts a one-click Bluetooth button on the pill",
         L"Põe na pílula um botão de Bluetooth de um clique"},
        {SettingKind::Pref, (int)IslandPref::ActionNightLight,
         L"Puts a one-click Night light button on the pill",
         L"Põe na pílula um botão de Luz noturna de um clique"},
        {SettingKind::Pref, (int)IslandPref::ActionHotspot,
         L"Puts a one-click Mobile hotspot button on the pill",
         L"Põe na pílula um botão de Hotspot móvel de um clique"},
        {SettingKind::Pref, (int)IslandPref::ActionAirplane,
         L"Puts a one-click Airplane mode button on the pill",
         L"Põe na pílula um botão de Modo avião de um clique"},
        {SettingKind::Pref, (int)IslandPref::ActionProject,
         L"Puts a button on the pill to choose the display mode",
         L"Põe na pílula um botão para escolher o modo de exibição"},
        {SettingKind::Pref, (int)IslandPref::ActionCast,
         L"Puts a button on the pill to cast the screen",
         L"Põe na pílula um botão para transmitir a tela"},
        {SettingKind::Pref, (int)IslandPref::ActionCaptions,
         L"Puts a button on the pill that turns live captions on",
         L"Põe na pílula um botão que ativa as legendas ao vivo"},
        {SettingKind::Pref, (int)IslandPref::ActionAccessibility,
         L"Puts a button on the pill that opens the accessibility options",
         L"Põe na pílula um botão que abre as opções de acessibilidade"},
        {SettingKind::Pref, (int)IslandPref::ActionScreenshot,
         L"Puts a button on the pill that takes a screenshot",
         L"Põe na pílula um botão que captura a tela"},
        {SettingKind::Pref, (int)IslandPref::ActionLock,
         L"Puts a button on the pill that locks the PC",
         L"Põe na pílula um botão que bloqueia o PC"},
        {SettingKind::Pref, (int)IslandPref::ActionEmoji,
         L"Puts a button on the pill that opens the emoji panel",
         L"Põe na pílula um botão que abre o painel de emojis"},
        {SettingKind::Pref, (int)IslandPref::ActionClipboard,
         L"Puts a button on the pill that opens the clipboard history",
         L"Põe na pílula um botão que abre o histórico da área de "
         L"transferência"},
        {SettingKind::Pref, (int)IslandPref::ActionTaskManager,
         L"Puts a button on the pill that opens Task Manager",
         L"Põe na pílula um botão que abre o Gerenciador de Tarefas"},
        {SettingKind::Pref, (int)IslandPref::ActionCalculator,
         L"Puts a button on the pill that opens Calculator",
         L"Põe na pílula um botão que abre a Calculadora"},
        {SettingKind::Pref, (int)IslandPref::ActionExplorer,
         L"Puts a button on the pill that opens File Explorer",
         L"Põe na pílula um botão que abre o Explorador de Arquivos"},
        {SettingKind::Pref, (int)IslandPref::ActionShowDesktop,
         L"Puts a button on the pill that shows the desktop",
         L"Põe na pílula um botão que mostra a área de trabalho"},
        {SettingKind::Pref, (int)IslandPref::ActionOnScreenKeyboard,
         L"Puts a button on the pill that opens the on-screen keyboard",
         L"Põe na pílula um botão que abre o teclado virtual"},
        {SettingKind::Pref, (int)IslandPref::ActionTouchKeyboard,
         L"Puts a button on the pill that shows or hides the touch keyboard",
         L"Põe na pílula um botão que mostra ou esconde o teclado touch"},
        {SettingKind::Pref, (int)IslandPref::ActionWindowsSettings,
         L"Puts a button on the pill that opens Windows' Settings",
         L"Põe na pílula um botão que abre as Configurações do Windows"},
        {SettingKind::Pref, (int)IslandPref::ActionStartMenuKeys,
         L"Puts a button on the pill that opens the Start button's right-click "
         L"menu (the one of Win+X)",
         L"Põe na pílula um botão que abre o menu do botão direito do Iniciar "
         L"(o do Win+X)"},
        {SettingKind::Pref, (int)IslandPref::ActionKomorebi,
         L"Puts a button on the pill to start, stop or reload komorebi",
         L"Põe na pílula um botão para iniciar, parar ou recarregar o "
         L"komorebi"},
        {SettingKind::Pref, (int)IslandPref::KomorebiWhkd,
         L"The komorebi buttons also start and stop whkd, its shortcut helper",
         L"Os botões do komorebi também iniciam e param o whkd, o ajudante de "
         L"atalhos"},
        {SettingKind::Pref, (int)IslandPref::KomorebiMasir,
         L"The komorebi buttons also start and stop masir, so focus follows "
         L"the mouse",
         L"Os botões do komorebi também iniciam e param o masir, e o foco "
         L"segue o mouse"},
        {SettingKind::Pref, (int)IslandPref::KomorebiLayout,
         L"Shows komorebi's workspaces and layout on the pill, a menu changes "
         L"it",
         L"Mostra as áreas e o layout do komorebi na pílula, um menu o troca"},
        {SettingKind::Pref, (int)IslandPref::KomorebiHideEmpty,
         L"Leaves out komorebi workspaces that have no windows",
         L"Deixa de fora as áreas do komorebi sem janelas"},
        {SettingKind::Pref, (int)IslandPref::Tray,
         L"Adds a way to reach the tray icons of other apps from the pill",
         L"Adiciona um jeito de acessar os ícones da bandeja de outros apps "
         L"pela pílula"},
        {SettingKind::Choice, kChoiceTrayStyle,
         L"Opens the unpinned icons as a list in the pill, a grid or a named "
         L"list",
         L"Abre os ícones não fixados como lista na pílula, grade ou lista "
         L"com nomes"},
        {SettingKind::Pref, (int)IslandPref::TrayOpen,
         L"The list stays open after you click an icon (In the pill style)",
         L"A lista continua aberta depois de clicar em um ícone (estilo Na "
         L"pílula)"},
        {SettingKind::Size, 3,
         L"How many icons show before the list starts to scroll",
         L"Quantos ícones aparecem antes de a lista começar a rolar"},
        {SettingKind::Size, 20,
         L"How tall the bars can grow (as far as the pill allows)",
         L"Até que altura as barras podem crescer (até onde a pílula "
         L"deixa)"},
        {SettingKind::Size, 21,
         L"How wide each bar is; the item grows with them",
         L"A largura de cada barra; o item cresce com elas"},
        {SettingKind::Size, 22,
         L"The room between the bars; the item grows with it",
         L"O espaço entre as barras; o item cresce com ele"},
        {SettingKind::Size, kSliderPetBusy,
         L"How busy the processor, the memory or the graphics card must "
         L"be, for 5 seconds, before she shows it",
         L"O quanto o processador, a memória ou a placa de vídeo "
         L"precisam trabalhar, por 5 segundos, antes que ela mostre"},
        {SettingKind::Size, kSliderViceSpeed,
         L"How fast the colors flow along the animated neon; 50% is the "
         L"usual, 100% three times as fast",
         L"A velocidade com que as cores correm no neon animado; 50% é o "
         L"normal, 100% três vezes mais rápido"},
        {SettingKind::Size, kSliderViceStrength,
         L"How strong the neon glows; 50% is the usual, 100% twice as "
         L"strong",
         L"A força com que o neon brilha; 50% é o normal, 100% duas vezes "
         L"mais forte"},
        {SettingKind::Size, kSliderPetSize,
         L"How big she is on the pill and on the line; above 100% she "
         L"goes past the pill's edges",
         L"O tamanho dela na pílula e na linha; acima de 100% ela passa "
         L"das bordas da pílula"},
        {SettingKind::Size, kSliderPetRoom,
         L"How wide her small pill is beside her when the island is hidden",
         L"A largura da pílula pequena em volta dela com a ilha escondida"},
        {SettingKind::Size, kSliderPetLineShift,
         L"How far she sits from the screen's edge when the island is "
         L"hidden, so she and her glow fit on the screen",
         L"O quanto ela fica longe da borda da tela com a ilha escondida, "
         L"para ela e o brilho caberem na tela"},
        {SettingKind::PetSounds, 0,
         L"A card for each event: its switch, where its sound comes from "
         L"and a play button. The three icons: the island's own sound, the "
         L"Glass pack (25 small sound files, about 1.3 MB, downloaded once "
         L"from jsDelivr's CDN, cdn.jsdelivr.net, the first time you pick "
         L"it; only the files are asked for, nothing about you is sent) or "
         L"a file of yours (.wav, .mp3...)",
         L"Um cartão para cada evento: o interruptor, de onde vem o som e um "
         L"botão de tocar. Os três ícones: o som da própria ilha, o pacote "
         L"Glass (25 arquivos de som pequenos, cerca de 1,3 MB, baixados uma "
         L"vez da CDN do jsDelivr, cdn.jsdelivr.net, na primeira vez que "
         L"você o escolhe; só os arquivos são pedidos, nada sobre você é "
         L"enviado) ou um arquivo seu (.wav, .mp3...)"},
        {SettingKind::Size, kSliderPetSoundVolume,
         L"How loud all her sounds are",
         L"O quanto todos os sons dela tocam alto"},
        {SettingKind::PetName, 0,
         L"Shown under the mouse; up to 16 letters, empty is Faísca",
         L"Aparece sob o mouse; até 16 letras, vazio é Faísca"},
        {SettingKind::Size, kSliderMediaButtons,
         L"How big the previous, play and next buttons on the pill are, "
         L"as far as the pill is tall",
         L"O tamanho dos botões de anterior, tocar e próxima na pílula, "
         L"até onde a pílula é alta"},
        {SettingKind::Size, kSliderMediaPanel,
         L"Makes the What's playing panel bigger than the other panels; "
         L"on a short screen it still fits and scrolls",
         L"Deixa o painel do que está tocando maior que os outros "
         L"painéis; numa tela baixa ele continua cabendo e rola"},
        {SettingKind::Size, 18,
         L"How much the bars move with the sound (they follow the playing "
         L"app's own sound)",
         L"O quanto as barras se mexem com o som (elas seguem o som do app "
         L"que está tocando)"},
        {SettingKind::Size, 17,
         L"Number of columns in the icon grid (Grid style only)",
         L"Número de colunas da grade de ícones (só no estilo Grade)"},
        {SettingKind::Pref, (int)IslandPref::Media,
         L"Shows the playing song or video with its cover and controls",
         L"Mostra a música ou o vídeo tocando com capa e controles"},
        {SettingKind::Pref, (int)IslandPref::MediaButtons,
         L"Puts previous, play and next buttons right on the pill",
         L"Põe os botões de anterior, tocar e próxima direto na pílula"},
        {SettingKind::Pref, (int)IslandPref::MediaTitle,
         L"Shows the cover and the song title on the pill",
         L"Mostra a capa e o título da música na pílula"},
        {SettingKind::Size, 11,
         L"Longest width the song title, or the line sung in its place, may "
         L"take on the pill",
         L"Maior largura que o título da música, ou a linha cantada no lugar "
         L"dele, pode ocupar na pílula"},
        {SettingKind::Pref, (int)IslandPref::MediaMarquee,
         L"A title too long to fit scrolls across while it plays",
         L"Um título longo demais rola enquanto a música toca"},
        {SettingKind::Pref, (int)IslandPref::MediaWheel,
         L"Scrolling on the player skips songs instead of changing the volume",
         L"Rolar sobre o player troca de música em vez de mudar o volume"},
        {SettingKind::Pref, (int)IslandPref::Clock,
         L"Shows the time on the pill",
         L"Mostra a hora na pílula"},
        {SettingKind::Choice, kChoiceClockFormat,
         L"Follows Windows or forces a 24 hour or 12 hour clock",
         L"Segue o Windows ou força relógio de 24 ou de 12 horas"},
        {SettingKind::Pref, (int)IslandPref::ClockSeconds,
         L"Adds the seconds to the time",
         L"Acrescenta os segundos à hora"},
        {SettingKind::Pref, (int)IslandPref::ClockWeekday,
         L"Adds the weekday to the clock",
         L"Acrescenta o dia da semana ao relógio"},
        {SettingKind::Pref, (int)IslandPref::WeekdayFull,
         L"Writes the weekday's whole name, like Saturday, not Sat",
         L"Escreve o nome inteiro do dia, como sábado, e não sáb"},
        {SettingKind::Pref, (int)IslandPref::ClockDate,
         L"Adds the day and the month to the clock",
         L"Acrescenta o dia e o mês ao relógio"},
        {SettingKind::Pref, (int)IslandPref::ClockYear,
         L"Adds the year to the clock",
         L"Acrescenta o ano ao relógio"},
        {SettingKind::Choice, kChoiceDateOrder,
         L"Sets the order of day, month and year when the date shows",
         L"Define a ordem de dia, mês e ano quando a data aparece"},
        {SettingKind::Pref, (int)IslandPref::MonthNumber,
         L"Writes the month as a number, like 9/10, not as a name",
         L"Escreve o mês como número, como 9/10, e não como nome"},
        {SettingKind::Pref, (int)IslandPref::Holidays,
         L"Marks holidays in the calendar, it needs an internet connection",
         L"Marca os feriados no calendário, precisa de conexão com a internet"},
        {SettingKind::Pref, (int)IslandPref::WorldClocks,
         L"Shows the extra clocks you added in Windows",
         L"Mostra os relógios adicionais que você incluiu no Windows"},
        {SettingKind::Pref, (int)IslandPref::Countdown,
         L"Shows how long until the next event, alarm, timer or Pomodoro part",
         L"Mostra quanto falta para o próximo evento, alarme, timer ou parte "
         L"do Pomodoro"},
        {SettingKind::Pref, (int)IslandPref::AiUsage,
         L"How much of the AI agents' limits is used and when each starts "
         L"over, read on this PC (no login and nothing online)",
         L"Quanto dos limites dos agentes de IA já foi usado e quando cada "
         L"um recomeça, lido neste PC (sem login e nada online)"},
        {SettingKind::Pref, (int)IslandPref::AiClaude,
         L"What Claude Code in a terminal gives its status line (a line in "
         L"its script, see the item's panel). The Claude desktop app doesn't "
         L"leave its limits on this PC, so it can't show here",
         L"O que o Claude Code no terminal passa para a linha de status dele "
         L"(uma linha no script dela, veja o painel do item). O app de "
         L"desktop do Claude não deixa os limites neste PC, então ele não "
         L"aparece aqui"},
        {SettingKind::Pref, (int)IslandPref::AiCodex,
         L"What Codex writes in its logs on this PC",
         L"O que o Codex escreve nos logs dele neste PC"},
        {SettingKind::Pref, (int)IslandPref::AiCustom,
         L"Reads limits from a JSON file on this PC ({\"name\", \"windows\"})",
         L"Lê os limites de um arquivo JSON neste PC ({\"name\", \"windows\"})"},
        {SettingKind::Choice, kChoiceAiPillLimit,
         L"Which of Claude Code's and Codex's limits the pill shows: the one "
         L"closest to its limit (as before), the 5-hour session, the week, or "
         L"both side by side",
         L"Quais limites do Claude Code e do Codex a pílula mostra: o mais "
         L"perto do limite (como antes), a sessão de 5 horas, a semana, ou os "
         L"dois lado a lado"},
        {SettingKind::Choice, kChoiceAiPillShows,
         L"What each limit shows on the pill: how much is used and the time "
         L"until it starts over (as before), only the use, or only the time "
         L"left",
         L"O que cada limite mostra na pílula: quanto já foi usado e o tempo "
         L"até recomeçar (como antes), só o uso, ou só o tempo restante"},
        {SettingKind::Pref, (int)IslandPref::FocusedTitle,
         L"Also shows the title of the window in focus, like the page or the "
         L"file open in it",
         L"Mostra também o título da janela em foco, como a página ou o "
         L"arquivo aberto nela"},
        {SettingKind::Pref, (int)IslandPref::WeatherCards,
         L"The weather panel shows feels like, humidity, wind, UV, rain, "
         L"pressure and clouds as small cards, like a phone's",
         L"O painel do clima mostra sensação, umidade, vento, UV, chuva, "
         L"pressão e nuvens em cartões pequenos, como no celular"},
        {SettingKind::Pref, (int)IslandPref::CalendarBigDay,
         L"The calendar opens as a card: today big at its left, the month "
         L"beside it, buttons for the alarms, the timer and your agendas, and "
         L"the day's events",
         L"O calendário abre como um cartão: o dia de hoje grande à esquerda, "
         L"o mês ao lado, botões para os alarmes, o timer e suas agendas, e "
         L"os eventos do dia"},
        {SettingKind::Pref, (int)IslandPref::Commands,
         L"Shortcuts to programs and files (or command lines) you add, with "
         L"their own icons, a click away in their panel; any of them can be a "
         L"button on the pill or have a keyboard shortcut (set in its editor)",
         L"Atalhos para programas e arquivos (ou linhas de comando) que você "
         L"adiciona, com os ícones deles, a um clique no painel; qualquer um "
         L"pode virar um botão na pílula ou ter um atalho de teclado (no "
         L"editor dele)"},
        {SettingKind::Pref, (int)IslandPref::DndSilent,
         L"In the island's Do not disturb, calls, alarms and reminders don't "
         L"ring either (they still show on the pill)",
         L"No Não incomodar da ilha, chamadas, alarmes e lembretes também não "
         L"tocam (continuam aparecendo na pílula)"},
        {SettingKind::Pref, (int)IslandPref::DownloadStalled,
         L"Browsers never tell the taskbar a download is paused or failed: "
         L"one whose bar stands still for 30 s turns yellow",
         L"Os navegadores nunca avisam a barra de tarefas que um download "
         L"pausou ou falhou: um com a barra parada por 30 s fica amarelo"},
        {SettingKind::Pref, (int)IslandPref::FolderThumbnails,
         L"Pictures, videos and documents show a small preview, as in "
         L"Explorer, in the folders panel and on the shelf",
         L"Fotos, vídeos e documentos mostram uma prévia pequena, como no "
         L"Explorador, no painel de pastas e na prateleira"},
        {SettingKind::Pref, (int)IslandPref::Shelf,
         L"Drop files on the pill to keep them there, then drag them out into "
         L"another app later (their places are kept, not copies)",
         L"Solte arquivos na pílula para guardá-los ali e depois arraste para "
         L"outro app (guarda onde eles estão, não cópias)"},
        {SettingKind::Pref, (int)IslandPref::TimerLine,
         L"While a timer, Pomodoro or the stopwatch runs, the line becomes a "
         L"small pill with its ring and its time (with Only the clock, the "
         L"time goes beside the clock)",
         L"Enquanto um timer, o Pomodoro ou o cronômetro corre, a linha vira "
         L"uma pílula pequena com o anel e o tempo (com Só o relógio, o tempo "
         L"fica ao lado da hora)"},
        {SettingKind::Pref, (int)IslandPref::ExternalBrightness,
         L"Their sliders talk to the monitor over its cable. Turn off if a "
         L"monitor flickers or a dock or MST hub resets when the control "
         L"center opens",
         L"Os controles deles falam com o monitor pelo cabo. Desligue se um "
         L"monitor piscar ou se uma dock ou hub MST reiniciar ao abrir a "
         L"central de controle"},
        {SettingKind::Pref, (int)IslandPref::GlassLight,
         L"The glass gets a sheen, a beveled edge, light along its bottom and "
         L"a soft shadow around it, and the panels' cards look like glass too "
         L"(idea by Thiago Silva)",
         L"O vidro ganha brilho, borda chanfrada, luz na parte de baixo e uma "
         L"sombra suave em volta, e os cartões dos painéis também parecem "
         L"vidro (ideia de Thiago Silva)"},
        {SettingKind::Pref, (int)IslandPref::LyricsIcon,
         L"Only an icon on the pill while the song has lyrics, instead of the "
         L"line sung now; a click opens them",
         L"Só um ícone na pílula enquanto a música tem letra, no lugar da "
         L"linha cantada; um clique abre a letra"},
        {SettingKind::Pref, (int)IslandPref::ArrowPins,
         L"With the line on, a click on the arrow keeps this monitor's island "
         L"open until you click it again",
         L"Com a linha ligada, um clique na seta mantém aberta a ilha deste "
         L"monitor até outro clique"},
        {SettingKind::Pref, (int)IslandPref::ZoneAsPill,
         L"The mouse at the edge, anywhere along the pill's width, brings it "
         L"back, also with the line invisible",
         L"O mouse na borda, em qualquer ponto da largura da pílula, traz ela "
         L"de volta, também com a linha invisível"},
        {SettingKind::Pref, (int)IslandPref::MediaAlways,
         L"Keeps the note on the pill when no app has media; a click opens "
         L"the panel",
         L"Mantém a nota na pílula quando nenhum app tem mídia; um clique "
         L"abre o painel"},
        {SettingKind::Pref, (int)IslandPref::MediaPlayOnly,
         L"Leaves only the play and pause button on the pill, without "
         L"previous and next",
         L"Deixa só o botão de tocar e pausar na pílula, sem anterior e "
         L"próxima"},
        {SettingKind::Pref, (int)IslandPref::BarFixedSides,
         L"The items before the clock in the order stay at one corner and the "
         L"others at the other, without changing sides as items come and go",
         L"Os itens antes do relógio na ordem ficam num canto e os outros no "
         L"outro, sem trocar de lado quando itens entram e saem"},
        {SettingKind::Pref, (int)IslandPref::PowerSleep,
         L"Shows this action in the power button's menu; if only one is on, a "
         L"click on the button runs it",
         L"Mostra esta ação no menu do botão de energia; se só uma estiver "
         L"ligada, um clique no botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerHibernate,
         L"Shows this action in the power button's menu; if only one is on, a "
         L"click on the button runs it",
         L"Mostra esta ação no menu do botão de energia; se só uma estiver "
         L"ligada, um clique no botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerRestart,
         L"Shows this action in the power button's menu, and \"Update and restart\" with it while Windows has updates "
         L"waiting; if only one is on, a click on the button runs it",
         L"Mostra esta ação no menu do botão de energia, e \"Atualizar e reiniciar\" junto quando o Windows tem "
         L"atualizações esperando; se só uma estiver ligada, um clique no "
         L"botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerShutDown,
         L"Shows this action in the power button's menu, and \"Update and shut down\" with it while Windows has updates "
         L"waiting; if only one is on, a click on the button runs it",
         L"Mostra esta ação no menu do botão de energia, e \"Atualizar e desligar\" junto quando o Windows tem "
         L"atualizações esperando; se só uma estiver ligada, um clique no "
         L"botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerLock,
         L"Shows this action in the power button's menu; if only one is on, a "
         L"click on the button runs it",
         L"Mostra esta ação no menu do botão de energia; se só uma estiver "
         L"ligada, um clique no botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerSignOut,
         L"Shows this action in the power button's menu; if only one is on, a "
         L"click on the button runs it",
         L"Mostra esta ação no menu do botão de energia; se só uma estiver "
         L"ligada, um clique no botão a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerConfirm,
         L"Off, these actions run at the first click, with no question",
         L"Desligado, essas ações rodam no primeiro clique, sem perguntar"},
        {SettingKind::Pref, (int)IslandPref::ClickThroughKey,
         L"The keys below make the pill let clicks through to what's under "
         L"it, and again take them back; it stays shown",
         L"As teclas abaixo fazem os cliques passarem pela pílula para o que "
         L"está embaixo dela, e de novo voltam ao normal; ela continua visível"},
        {SettingKind::Pref, (int)IslandPref::LauncherKey,
         L"The keys below open the apps launcher, and again close it; with its icon off, it opens from the island's middle",
         L"As teclas abaixo abrem o lançador de apps, e de novo o fecham; com o ícone dele desligado, ele abre do meio da ilha"},
        {SettingKind::Shortcut, 2,
         L"Shows the keys that open the apps launcher, click them to record a combination",
         L"Mostra as teclas que abrem o lançador de apps, clique nelas para gravar uma combinação"},
        {SettingKind::Pref, (int)IslandPref::OverFullscreen,
         L"Games in exclusive full screen still draw over it. In some games "
         L"it can cost some performance, or bother anti-cheat systems",
         L"Jogos em tela cheia exclusiva continuam por cima dela. Em alguns "
         L"jogos pode custar desempenho ou incomodar sistemas anti-cheat"},
        {SettingKind::Pref, (int)IslandPref::CalendarEvents,
         L"The day's events and holidays under the month, the next ones and "
         L"the button to add one. Off, the calendar shows only the clock and "
         L"the month; reminders and the countdown keep working",
         L"Os eventos e feriados do dia sob o mês, os próximos e o botão para "
         L"adicionar um. Desligado, o calendário mostra só o relógio e o mês; "
         L"lembretes e a contagem continuam funcionando"},
        {SettingKind::Pref, (int)IslandPref::HoverOpen,
         L"Resting the mouse on an item opens its panel, and it closes a "
         L"moment after the mouse leaves. Buttons that do something still "
         L"need a click; a click keeps the panel open",
         L"Parar o mouse num item abre o painel dele, que fecha logo depois "
         L"que o mouse sai. Botões que fazem algo continuam pedindo um "
         L"clique; um clique deixa o painel aberto"},
        {SettingKind::Pref, (int)IslandPref::NotchHideEmpty,
         L"A notch with no items disappears, the one with the bell too. It "
         L"comes back when an item or a notification comes to it, and while "
         L"you drag items between the notches here. The strip kept on the "
         L"screen stays the same",
         L"Um entalhe sem itens desaparece, inclusive o do sino. Ele volta "
         L"quando chega um item ou uma notificação, e enquanto você arrasta "
         L"itens entre os entalhes aqui. A faixa reservada na tela continua "
         L"igual"},
        {SettingKind::Pref, (int)IslandPref::BannerMarquee,
         L"A notification's text stays on one line, and under the mouse it "
         L"scrolls to its end and back instead of opening on up to three "
         L"lines. With animations reduced or off, it opens on three lines as "
         L"usual",
         L"O texto do aviso fica em uma linha e, sob o mouse, rola até o fim "
         L"e volta, em vez de abrir em até três linhas. Com as animações "
         L"reduzidas ou desligadas, abre em três linhas como sempre"},
        {SettingKind::Pref, (int)IslandPref::BarClearDesktop,
         L"While an app's window is maximized on this monitor, the bar goes "
         L"back to its usual look (frosted, with the frosted glass on), so "
         L"the window doesn't show behind it",
         L"Enquanto a janela de um app estiver maximizada neste monitor, a "
         L"barra volta ao visual normal (fosca, com o vidro fosco ligado), "
         L"para a janela não aparecer atrás dela"},
        {SettingKind::Pref, (int)IslandPref::HideClockEdge,
         L"The small pill with the time touches the screen's edge, straight "
         L"on that side and as thin as its text, covering less of what's "
         L"under it. The mouse on it opens the island as usual",
         L"A pequena pílula com a hora encosta na borda da tela, reta desse "
         L"lado e fina como o texto, cobrindo menos do que está embaixo. O "
         L"mouse sobre ela abre a ilha como sempre"},
        {SettingKind::Pref, (int)IslandPref::OrderDrag,
         L"Hold Ctrl and drag an item on the island (in any style) to another "
         L"place, or to another notch. Its items jiggle while Ctrl is held "
         L"with the mouse on it",
         L"Segure Ctrl e arraste um item na ilha (em qualquer estilo) para "
         L"outro lugar, ou para outro entalhe. Os itens tremem enquanto o "
         L"Ctrl fica segurado com o mouse sobre ela"},
        {SettingKind::Pref, (int)IslandPref::Launcher,
         L"A grid on the pill that opens all your apps, Store apps too, like "
         L"macOS: search them by typing, your favorites first (the star), "
         L"then all of them in alphabetical order",
         L"Uma grade na pílula que abre todos os seus apps, os da Store "
         L"também, como no macOS: busque digitando, seus favoritos primeiro "
         L"(a estrela), depois todos em ordem alfabética"},
        {SettingKind::Pref, (int)IslandPref::MediaCoverOnly,
         L"The pill shows the song's cover without its title. Hover it to "
         L"read the title",
         L"A pílula mostra a capa da música sem o título. Passe o mouse para "
         L"ler o título"},
        {SettingKind::Pref, (int)IslandPref::MediaTimesAlways,
         L"With the Pixel style, the times under the song's line stay shown, "
         L"not only under the mouse",
         L"No estilo Pixel, os tempos embaixo da linha da música ficam sempre "
         L"visíveis, não só com o mouse em cima"},
        {SettingKind::Pref, (int)IslandPref::MediaTotalTime,
         L"The time at the right of the song's line shows the whole song's "
         L"length (3:26) instead of the time left (-2:22), in every panel "
         L"style",
         L"O tempo à direita da linha da música mostra a duração inteira "
         L"(3:26) em vez do tempo restante (-2:22), em todos os estilos do "
         L"painel"},
        {SettingKind::Pref, (int)IslandPref::NoticeCharger,
         L"Shows a notice when the charger is plugged in",
         L"Mostra um aviso quando o carregador é ligado"},
        {SettingKind::Pref, (int)IslandPref::NoticeLowBattery,
         L"Shows a notice when the battery goes under 20% and under 10%",
         L"Mostra um aviso quando a bateria cai abaixo de 20% e de 10%"},
        {SettingKind::Pref, (int)IslandPref::NoticeBluetooth,
         L"Shows a notice with the device's name when Bluetooth audio connects",
         L"Mostra um aviso com o nome do dispositivo quando um áudio "
         L"Bluetooth conecta"},
        {SettingKind::Pref, (int)IslandPref::NoticeBluetoothLow,
         L"Shows a notice when a Bluetooth headset's battery goes under 20% and under 10%",
         L"Mostra um aviso quando a bateria de um fone Bluetooth cai abaixo de 20% e de 10%"},
        {SettingKind::Pref, (int)IslandPref::NoticeDnd,
         L"Shows a notice when you turn Do not disturb on or off",
         L"Mostra um aviso quando você liga ou desliga o Não incomodar"},
        {SettingKind::Pref, (int)IslandPref::NoticeDesktop,
         L"Shows the number and name of the virtual desktop for a moment when "
         L"you switch to it, also when the island is minimized",
         L"Mostra o número e o nome da área de trabalho virtual por um "
         L"instante quando você troca para ela, também com a ilha minimizada"},
        {SettingKind::Pref, (int)IslandPref::BellWindows,
         L"A click on the bell opens Windows' own notification center instead "
         L"of the island's list",
         L"Um clique no sino abre a central de notificações do próprio "
         L"Windows em vez da lista da ilha"},
        {SettingKind::Pref, (int)IslandPref::WorldClocksInClock,
         L"Only the main clock shows on the pill; the other clocks list when "
         L"the mouse rests on it",
         L"Só o relógio principal aparece na pílula; os outros ficam numa "
         L"lista quando o mouse para sobre ele"},
        {SettingKind::Pref, (int)IslandPref::VlcTitle,
         L"VLC 3 doesn't tell Windows' media controls what it plays, so the "
         L"island can't see it. With this on, while VLC makes sound, the "
         L"island reads the song's name from VLC's window title, shows it "
         L"with VLC's icon, and its buttons press play/pause, previous and "
         L"next in VLC. No cover or time, and VLC must show the name in its "
         L"window title (its default)",
         L"O VLC 3 não conta aos controles de mídia do Windows o que está "
         L"tocando, então a ilha não o vê. Com isto ligado, enquanto o VLC "
         L"faz som, a ilha lê o nome da música no título da janela do VLC, "
         L"mostra com o ícone do VLC, e os botões dela apertam tocar/pausar, "
         L"anterior e próximo no VLC. Sem capa nem tempo, e o VLC precisa "
         L"mostrar o nome no título da janela (o padrão dele)"},
        {SettingKind::Pref, (int)IslandPref::MusicLine,
         L"While something plays, the line becomes a thin pill with the "
         L"song's cover and moving bars; the mouse on it opens the island, as "
         L"on the line (with Only the clock, they go beside the clock)",
         L"Enquanto algo toca, a linha vira uma pílula fina com a capa da "
         L"música e barras que se mexem; o mouse nela abre a ilha, como na "
         L"linha (com Só o relógio, elas ficam ao lado da hora)"},
        {SettingKind::Pref, (int)IslandPref::UsageGpu,
         L"Shows how busy the graphics card is; a click opens its panel",
         L"Mostra o quanto a placa de vídeo está ocupada; um clique abre o "
         L"painel dela"},
        {SettingKind::Pref, (int)IslandPref::UsageGpuTemp,
         L"Shows the graphics card's temperature when its driver gives it, in "
         L"°C or °F like the weather",
         L"Mostra a temperatura da placa de vídeo quando o driver informa, em "
         L"°C ou °F como o clima"},
        {SettingKind::Pref, (int)IslandPref::SongNotice,
         L"A short notice with the cover, title and artist when the song "
         L"changes (not for pauses or the first song); a click opens What's "
         L"playing",
         L"Um aviso curto com a capa, o título e o artista quando a música "
         L"muda (não em pausas nem na primeira música); um clique abre o que "
         L"está tocando"},
        {SettingKind::Pref, (int)IslandPref::MediaWheelReverse,
         L"Scrolling up skips to the next song and scrolling down to the one "
         L"before, instead of the other way round",
         L"Rolar para cima pula para a próxima música e rolar para baixo "
         L"volta à anterior, em vez do contrário"},
        {SettingKind::Pref, (int)IslandPref::BannerClickOutside,
         L"A banner closes when you click anywhere outside it and the island; "
         L"calls, alarms and reminders stay until you answer them",
         L"Um aviso fecha quando você clica em qualquer lugar fora dele e da "
         L"ilha; chamadas, alarmes e lembretes ficam até você responder"},
        {SettingKind::Pref, (int)IslandPref::BarAutoHide,
         L"The Bar also shrinks to a thin line on the screen's edge when the "
         L"mouse is away, and comes back as the mouse reaches the line. "
         L"Windows then use the strip it kept, and the Bar shows over them",
         L"A Barra também encolhe numa linha fina na borda da tela quando o "
         L"mouse está longe, e volta quando o mouse chega na linha. As "
         L"janelas passam a usar a faixa que ela reservava, e a Barra aparece "
         L"por cima delas"},
        {SettingKind::Pref, (int)IslandPref::GlazeHideEmpty,
         L"Leaves out GlazeWM workspaces that have no windows",
         L"Deixa de fora as áreas de trabalho do GlazeWM sem janelas"},
        {SettingKind::Pref, (int)IslandPref::Pet,
         L"A small light that lives on the pill as an item of its own: "
         L"move it in the order like the others, in every style. Her "
         L"eyes follow the mouse, she blinks, dances with the music of the "
         L"apps you check and shows what the PC is doing; she rests when "
         L"nothing moves. While she moves the island is drawn again up to "
         L"30 times a second: on a slow PC, her dance and Her eyes follow "
         L"the mouse off make it lighter",
         L"Uma luzinha que mora na pílula como um item próprio: mude-a "
         L"de lugar na ordem como os outros, em qualquer estilo. Os "
         L"olhos dela seguem o mouse, ela pisca, dança com a música dos "
         L"apps que você marcar e mostra o que o PC está fazendo; ela "
         L"descansa quando nada se mexe. Enquanto ela se mexe, a ilha é "
         L"redesenhada até 30 vezes por segundo: num PC lento, desligar a "
         L"dança e Os olhos seguem o mouse deixa mais leve"},
        {SettingKind::Pref, (int)IslandPref::PetLine,
         L"While the island is minimized to its line (or the Bar is "
         L"hidden), she stays there in a tiny pill; the mouse on it "
         L"opens the island, as on the line",
         L"Enquanto a ilha está minimizada na linha (ou a Barra está "
         L"escondida), ela fica lá numa pílula pequena; o mouse nela "
         L"abre a ilha, como na linha"},
        {SettingKind::Pref, (int)IslandPref::LiveActivities,
         L"System alerts (the charger, a low battery, Bluetooth, Do not "
         L"disturb and the desktop) show as a wide compact pill: the icon in "
         L"a circle of its color at the left, the title, and the value at the "
         L"right end (a battery as a small battery, a headset's as a ring). "
         L"They keep their time and their queue",
         L"Os avisos do sistema (o carregador, bateria fraca, Bluetooth, Não "
         L"incomodar e a área de trabalho) aparecem numa pílula larga e "
         L"compacta: o ícone num círculo da sua cor à esquerda, o título e o "
         L"valor na ponta direita (a bateria como uma bateria pequena, a de "
         L"um fone como um anel). Mantêm o tempo e a fila"},
        {SettingKind::Pref, (int)IslandPref::ActivityNotices,
         L"The apps' notifications come in a capsule like the pill: the "
         L"photo or icon at the left, the name and the message on one line, "
         L"the app's icon at the right. Under the mouse it opens to the "
         L"whole text and the reply. Calls, alarms and reminders keep their "
         L"buttons as they are",
         L"As notificações dos aplicativos chegam numa cápsula como a "
         L"pílula: a foto ou o ícone à esquerda, o nome e a mensagem numa "
         L"linha só, o ícone do app à direita. Com o mouse em cima, ela se "
         L"abre no texto inteiro e na resposta. Chamadas, alarmes e "
         L"lembretes mantêm seus botões como estão"},
        {SettingKind::Pref, (int)IslandPref::ActivityCards,
         L"While music plays, a timer or the stopwatch runs, or a download or "
         L"copy fills the pill, resting the mouse on that item (or on the "
         L"pill, when only one is live) grows the pill into its card: the "
         L"cover, title and buttons; the big time with pause and cancel; the "
         L"percent. It shrinks back when the mouse leaves. Not for an item "
         L"that Open panels with the mouse opens, nor with a banner place "
         L"chosen",
         L"Enquanto toca música, roda um timer ou o cronômetro, ou um "
         L"download ou cópia enche a pílula, parar o mouse nesse item (ou na "
         L"pílula, quando só um está ao vivo) faz a pílula crescer até o seu "
         L"cartão: a capa, o título e os botões; o tempo grande com pausar e "
         L"cancelar; a porcentagem. Ela volta quando o mouse sai. Não vale "
         L"para um item que Abrir painéis com o mouse já abre, nem com um "
         L"lugar escolhido para os avisos"},
        {SettingKind::Pref, (int)IslandPref::PetMoodColor,
         L"Bluish when lonely, warmer when the processor works hard or she is "
         L"hungry, paler when thirsty or tired",
         L"Azulada quando carente, mais quente quando o processador trabalha "
         L"pesado ou ela está com fome, mais pálida com sede ou cansada"},
        {SettingKind::Pref, (int)IslandPref::PetFollow,
         L"Her eyes and body turn toward the mouse, more the closer it is",
         L"Os olhos e o corpo dela se viram para o mouse, mais quanto mais "
         L"perto ele está"},
        {SettingKind::Pref, (int)IslandPref::PetDance,
         L"While music plays in the apps checked below she dances, a new "
         L"move each bar, following the beat",
         L"Enquanto toca música nos apps marcados abaixo ela dança, um passo "
         L"novo a cada compasso, seguindo a batida"},
        {SettingKind::Pref, (int)IslandPref::PetReacts,
         L"She pants when the processor, the memory or the graphics card "
         L"works hard, gets tired when the battery is low and keeps still "
         L"during Pomodoro's focus",
         L"Ela ofega quando o processador, a memória ou a placa de vídeo "
         L"trabalham pesado, fica cansada com a bateria fraca e quieta "
         L"durante o foco do Pomodoro"},
        {SettingKind::Pref, (int)IslandPref::PetLeak,
         L"Her glow, rings and hops may go past the island, also over a "
         L"maximized app; off, she stays inside it",
         L"O brilho, os anéis e os pulos dela podem sair da ilha, também "
         L"sobre um app maximizado; desligado, ela fica dentro dela"},
        {SettingKind::Pref, (int)IslandPref::PetCare,
         L"Energy, food, water and love go down slowly while you use the PC, "
         L"and you look after her in her panel. She never goes away, never "
         L"asks in full screen or Do not disturb, and makes no sound unless "
         L"her sounds are on",
         L"Energia, comida, água e carinho baixam devagar enquanto você usa o "
         L"PC, e você cuida dela no painel. Ela nunca vai embora, nunca pede "
         L"nada em tela cheia ou no Não perturbe e não faz barulho, a não ser "
         L"com os sons dela ligados"},
        {SettingKind::Pref, (int)IslandPref::PetGames,
         L"Five small games with your best results, kept only on this PC (no "
         L"internet)",
         L"Cinco joguinhos com os seus melhores resultados, guardados só "
         L"neste PC (sem internet)"},
        {SettingKind::Pref, (int)IslandPref::PetSounds,
         L"Off until you turn it on. Every event below has its own switch and "
         L"source; nothing plays over a full-screen app or with Do not "
         L"disturb on",
         L"Desligado até você ligar. Cada evento abaixo tem o seu interruptor "
         L"e a sua origem; nada toca sobre um app em tela cheia nem com Não "
         L"incomodar ligado"},
        {SettingKind::Pref, (int)IslandPref::PetGlow,
         L"Her light tints the island around her and flows through it in "
         L"waves when she blinks, hops, dances or reacts",
         L"A luz dela colore a ilha em volta e corre por ela em ondas quando "
         L"ela pisca, pula, dança ou reage"},
        {SettingKind::Pref, (int)IslandPref::PetReactAll,
         L"She reacts to everything below; off, choose each reaction",
         L"Ela reage a tudo isso; desligado, escolha cada reação"},
        {SettingKind::Pref, (int)IslandPref::PetReactNotify,
         L"She jumps, startled, then smiles and sparkles",
         L"Ela pula de susto, depois sorri e solta faíscas"},
        {SettingKind::Pref, (int)IslandPref::PetReactFiles,
         L"A little document copies itself beside her",
         L"Um documentinho se copia ao lado dela"},
        {SettingKind::Pref, (int)IslandPref::PetReactDownload,
         L"An arrow drops into her and she's proud; with her care on, it "
         L"feeds her",
         L"Uma seta cai nela e ela fica orgulhosa; com os cuidados ligados, "
         L"isso a alimenta"},
        {SettingKind::Pref, (int)IslandPref::PetReactScreenshot,
         L"A flash, and she's startled",
         L"Um flash, e ela se assusta"},
        {SettingKind::Pref, (int)IslandPref::PetReactVolume,
         L"Sound waves come out of her",
         L"Ondas de som saem dela"},
        {SettingKind::Pref, (int)IslandPref::PetReactUsb,
         L"A plug comes up beside her and she's curious",
         L"Um plugue aparece ao lado dela e ela fica curiosa"},
        {SettingKind::Pref, (int)IslandPref::PetReactCharger,
         L"A bolt over her and she's proud; with her care on, it gives her "
         L"energy",
         L"Um raio sobre ela e ela fica orgulhosa; com os cuidados ligados, "
         L"isso dá energia a ela"},
        {SettingKind::Pref, (int)IslandPref::PetReactWifiDown,
         L"She's sad, with a question mark",
         L"Ela fica triste, com um ponto de interrogação"},
        {SettingKind::Pref, (int)IslandPref::PetReactWifiUp,
         L"She smiles as the Wi-Fi arcs come back",
         L"Ela sorri com os arcos do Wi-Fi voltando"},
        {SettingKind::Pref, (int)IslandPref::PetReactSong,
         L"She giggles with a note",
         L"Ela ri com uma nota musical"},
        {SettingKind::Pref, (int)IslandPref::PetReactPomodoro,
         L"She's proud, and a check mark is drawn",
         L"Ela fica orgulhosa, e um sinal de certo é desenhado"},
        {SettingKind::Pref, (int)IslandPref::PetReactReminder,
         L"She's startled by a ringing alarm mark",
         L"Ela se assusta com um sinal de alarme tocando"},
        {SettingKind::Pref, (int)IslandPref::NumLock,
         L"A bubble on the island says when Num Lock is turned on or off",
         L"Um balão na ilha avisa quando o Num Lock é ligado ou desligado"},
        {SettingKind::Pref, (int)IslandPref::UsageCpuTemp,
         L"Shows the processor's temperature when Windows reports one, in °C "
         L"or °F like the weather",
         L"Mostra a temperatura do processador quando o Windows informa, em "
         L"°C ou °F como o clima"},
        {SettingKind::Pref, (int)IslandPref::MediaPanelVolume,
         L"Shows the volume sliders, the link to Windows' mixer and the Mixer "
         L"with each app's volume under the player in the song's panel. Turn "
         L"off for a panel with only the player",
         L"Mostra os controles de volume, o atalho para o mixer do Windows e "
         L"o Mixer com o volume de cada app embaixo do player, no painel da "
         L"música. Desligue para o painel ficar só com o player"},
        {SettingKind::Pref, (int)IslandPref::MediaPanelPillSwitches,
         L"Shows the two switches at the end of the song's panel, for the "
         L"buttons and for the cover and title on the pill. They stay in "
         L"these settings either way",
         L"Mostra no fim do painel da música as duas chaves dos botões e da "
         L"capa e título na pílula. Elas continuam nestas configurações de "
         L"qualquer jeito"},
        {SettingKind::Pref, (int)IslandPref::TimerFill,
         L"While a timer or Pomodoro counts down, the pill fills with color "
         L"until it ends (orange, green on a break, fainter when paused) and "
         L"pulses a moment at the end. The stopwatch doesn't fill",
         L"Enquanto um timer ou o Pomodoro conta, a pílula vai se enchendo de "
         L"cor até acabar (laranja, verde na pausa, mais fraca quando "
         L"pausado) e pulsa um instante no fim. O cronômetro não enche"},
        {SettingKind::Pref, (int)IslandPref::TimerFillOnly,
         L"With the fill on, the timer's item on the pill shows only its icon "
         L"and the minimized line only fills, with no time. The stopwatch "
         L"keeps its time",
         L"Com o preenchimento ligado, o item do timer na pílula mostra só o "
         L"ícone e a linha minimizada só enche, sem o tempo. O cronômetro "
         L"mantém o tempo"},
        {SettingKind::Pref, (int)IslandPref::TaskDates,
         L"A task can be given a day. It shows under the task (red when it "
         L"passed, not done), and the dated tasks come first, the soonest on "
         L"top. Tasks without a date stay as they are",
         L"Uma tarefa pode ganhar um dia. Ele aparece embaixo da tarefa (em "
         L"vermelho quando já passou e ela não foi feita), e as tarefas com "
         L"data vêm primeiro, a mais próxima no topo. As tarefas sem data "
         L"ficam como estão"},
        {SettingKind::Pref, (int)IslandPref::CalendarTasks,
         L"The calendar marks the days that have a task due with a small "
         L"dash, and lists those tasks with the day's events, where a tick "
         L"completes them. Needs the dates on tasks",
         L"O calendário marca com um traço os dias que têm tarefa para "
         L"entregar e lista essas tarefas com os eventos do dia, onde um "
         L"clique no círculo as conclui. Precisa das datas nas tarefas"},
        {SettingKind::Pref, (int)IslandPref::CopyCodes,
         L"A notification with a one-time code (4 to 8 digits, like a sign-in "
         L"or a bank code) gets a Copy code button on its banner and in the "
         L"list. The code goes to the clipboard and stays out of its history",
         L"Uma notificação com um código de uso único (4 a 8 dígitos, como os "
         L"de login ou do banco) ganha um botão Copiar código no banner e na "
         L"lista. O código vai para a área de transferência e fica fora do "
         L"histórico dela"},
        {SettingKind::Pref, (int)IslandPref::PetAskPlay,
         L"With her games on she has fun too, which goes down while nobody "
         L"plays with her. Bored, and later sad, she hops on the pill with a "
         L"pleading look, at most every 30 minutes. Never in full screen, in "
         L"Do not disturb or over a notification",
         L"Com os jogos ligados ela também tem diversão, que baixa enquanto "
         L"ninguém brinca com ela. Entediada, e depois triste, ela dá "
         L"pulinhos na pílula com um olhar pidão, no máximo a cada 30 "
         L"minutos. Nunca em tela cheia, no Não incomodar ou sobre uma "
         L"notificação"},
        {SettingKind::Pref, (int)IslandPref::CountdownEvents,
         L"Your events and your agendas' events",
         L"Seus eventos e os das suas agendas"},
        {SettingKind::Pref, (int)IslandPref::CountdownAlarms,
         L"The next alarm that's on",
         L"O próximo alarme ligado"},
        {SettingKind::Pref, (int)IslandPref::CountdownTimer,
         L"While the timer runs",
         L"Enquanto o timer está rodando"},
        {SettingKind::Pref, (int)IslandPref::CountdownPomodoro,
         L"Its focus or break ending, while it runs",
         L"O fim do foco ou da pausa, enquanto ele roda"},
        {SettingKind::Pref, (int)IslandPref::DownloadFill,
         L"The progress apps show on their taskbar button (downloads, copies, installs)",
         L"O progresso que os apps mostram no botão da barra de tarefas (downloads, cópias, instalações)"},
        {SettingKind::Pref, (int)IslandPref::ChargeFill,
         L"On a laptop, the battery's percentage as it charges",
         L"Num notebook, a porcentagem da bateria enquanto carrega"},
        {SettingKind::Choice, kChoiceFillColor,
         L"Downloads, installs and other apps' progress; red for an error, "
         L"yellow paused",
         L"Downloads, instalações e o progresso dos outros apps; vermelho "
         L"com erro, amarelo pausado"},
        {SettingKind::Choice, kChoiceFillCopyColor,
         L"Files copied or moved by Windows (its copy window)",
         L"Arquivos copiados ou movidos pelo Windows (a janela de cópia)"},
        {SettingKind::Choice, kChoiceFillChargeColor,
         L"The battery's charge while a laptop charges",
         L"A carga da bateria enquanto o notebook carrega"},
        {SettingKind::Pref, (int)IslandPref::Lyrics,
         L"The line sung now on the pill (place it in the order above), all "
         L"of them in its panel. Each song's title and artist are sent to "
         L"lrclib.net (songs only: not videos, voice messages or the apps "
         L"turned off below)",
         L"A linha cantada agora na pílula (posicione na ordem acima), todas "
         L"no painel dela. O título e o artista de cada música são enviados "
         L"ao lrclib.net (só músicas: não vídeos, áudios de voz nem os apps "
         L"desligados abaixo)"},
        {SettingKind::Choice, kChoiceLyricsSize,
         L"How big the line is on the pill",
         L"O tamanho da linha na pílula"},
        {SettingKind::Choice, kChoiceLyricsWidth,
         L"\"Follows the line\": as wide as each line; the others keep the "
         L"widest line's width. A longer line ends with \u2026 In the "
         L"title's place, “Title width” sets the limit",
         L"\"Segue a linha\": da largura de cada linha; as outras mantêm a "
         L"largura da linha mais larga. Uma linha maior termina em \u2026 No "
         L"lugar do título, o limite é a “Largura do título”"},
        {SettingKind::Choice, kChoiceLyricsColor,
         L"The line's color, on the pill and lit in the panel",
         L"A cor da linha, na pílula e destacada no painel"},
        {SettingKind::Pref, (int)IslandPref::LyricsInTitle,
         L"While a line is sung, it takes the title and artist's place; "
         L"between lines they come back. It gets the title's room: raise "
         L"“Title width” if long lines are cut",
         L"Enquanto uma linha é cantada, ela fica no lugar do nome e do "
         L"artista; entre as linhas eles voltam. Ela usa o espaço do título: "
         L"aumente a “Largura do título” se linhas longas forem cortadas"},
        {SettingKind::Choice, kChoiceFillStyle,
         L"How it moves; paused it breathes, an error shakes, done flashes "
         L"with a check, canceled drains back",
         L"Como ele se mexe; pausado respira, erro treme, concluído brilha "
         L"com um visto, cancelado escorre de volta"},
        {SettingKind::Pref, (int)IslandPref::OwnNotifications,
         L"The island shows the notifications and plays their sounds, Windows "
         L"stays quiet",
         L"A ilha mostra as notificações e toca os sons, o Windows fica "
         L"quieto"},
        {SettingKind::Pref, (int)IslandPref::ShortcutNotifications,
         L"Pressing Win+N opens the island's notifications instead of "
         L"Windows'",
         L"Apertar Win+N abre as notificações da ilha em vez das do Windows"},
        {SettingKind::Pref, (int)IslandPref::ShortcutControl,
         L"Pressing Win+A opens the island's control center instead of "
         L"Windows'",
         L"Apertar Win+A abre a central de controle da ilha em vez da do "
         L"Windows"},
        {SettingKind::Pref, (int)IslandPref::MinimizeKey,
         L"The keys below send the island to its line, and again bring it "
         L"back",
         L"As teclas abaixo levam a ilha para a linha, e de novo a trazem de "
         L"volta"},
        {SettingKind::Shortcut, 0,
         L"Shows the minimize keys, click them to record a new combination",
         L"Mostra as teclas de minimizar, clique nelas para gravar outra "
         L"combinação"},
        {SettingKind::Shortcut, 1,
         L"Shows the keys that let clicks through, click them to record a "
         L"combination",
         L"Mostra as teclas que deixam os cliques passarem, clique nelas para "
         L"gravar uma combinação"},
        {SettingKind::Pref, (int)IslandPref::CapsLock,
         L"A bubble on the island says when Caps Lock is turned on or off",
         L"Um balão na ilha avisa quando o Caps Lock é ligado ou desligado"},
        {SettingKind::Pref, (int)IslandPref::StatusNotices,
         L"Shows notices for the charger, low battery, Bluetooth audio and Do "
         L"not disturb",
         L"Mostra avisos do carregador, bateria fraca, áudio Bluetooth e Não "
         L"incomodar"},
        {SettingKind::Pref, (int)IslandPref::FoldApps,
         L"Folds the app icons into an arrow, they come out for new ones or "
         L"on hover",
         L"Recolhe os ícones dos apps numa seta, que saem com novidades ou ao "
         L"passar o mouse"},
        {SettingKind::Pref, (int)IslandPref::Banner,
         L"Shows a banner on the pill when a notification arrives",
         L"Mostra um aviso na pílula quando chega uma notificação"},
        {SettingKind::Pref, (int)IslandPref::BannerMinimized,
         L"Banners still appear while the pill is minimized to its line",
         L"Os avisos continuam aparecendo com a pílula minimizada na linha"},
        {SettingKind::Choice, kChoiceBannerSize,
         L"How big the banner is, its texts and buttons with it",
         L"O tamanho do aviso, com os textos e botões dele"},
        {SettingKind::Choice, kChoiceBannerTime,
         L"How long a banner stays before it goes back into the pill",
         L"Quanto tempo um aviso fica antes de voltar para a pílula"},
        {SettingKind::Pref, (int)IslandPref::BannerApart,
         L"The island's size no longer changes the banner, only Banner size does",
         L"O tamanho da ilha não muda mais o aviso, só o Tamanho do aviso"},
        {SettingKind::Choice, kChoiceShelfLimit,
         L"How many files it keeps: the oldest goes when a new one comes",
         L"Quantos arquivos ela guarda: o mais antigo sai quando chega um "
         L"novo"},
        {SettingKind::Choice, kChoiceBannerWidth,
         L"How wide the banner is (a longer text fits on its lines)",
         L"A largura do aviso (um texto maior cabe nas linhas dele)"},
        {SettingKind::Choice, kChoiceBannerCorners,
         L"How round the banner's corners are",
         L"O quanto os cantos do aviso são arredondados"},
        {SettingKind::Choice, kChoiceBannerPlace,
         L"\"Following the bell\": out of the pill, as now; or at a point of "
         L"the screen, sliding in from its nearest edge",
         L"\"Seguindo o sino\": saindo da pílula, como hoje; ou num ponto da "
         L"tela, entrando pela borda mais perto"},
        {SettingKind::Pref, (int)IslandPref::HideWindowsBanners,
         L"Stops Windows' own banners so you only see the island's",
         L"Impede os avisos do próprio Windows para você ver só os da ilha"},
        {SettingKind::Pref, (int)IslandPref::WebPictures,
         L"Fetches pictures for banners from the web, it needs an internet "
         L"connection",
         L"Busca imagens dos avisos na web, precisa de conexão com a internet"},
        {SettingKind::Pref, (int)IslandPref::NotificationApps,
         L"Shows an icon on the pill for each app with notifications",
         L"Mostra na pílula um ícone para cada app com notificações"},
        {SettingKind::Pref, (int)IslandPref::GroupApps,
         L"Merges an app's notifications into one icon, Phone Link's phone "
         L"apps included",
         L"Reúne as notificações de um app em um ícone, inclusive os apps do "
         L"celular do Vincular ao Celular"},
        {SettingKind::Pref, (int)IslandPref::Clipboard,
         L"Shows a bubble under the pill with what you just copied",
         L"Mostra um balão sob a pílula com o que você acabou de copiar"},
        {SettingKind::Pref, (int)IslandPref::ScreenshotFolder,
         L"Clicking a screenshot notice opens the picture in Explorer",
         L"Clicar no aviso de captura abre a imagem no Explorador"},
        {SettingKind::Dock, 0,
         L"Its style, size, hiding and animations are in Windhawk's settings "
         L"for this mod",
         L"Estilo, tamanho, esconder e animações ficam nas configurações do "
         L"mod no Windhawk"},
        {SettingKind::About, 0,
         L"Made in Brazil, new versions bring bug fixes",
         L"Feito no Brasil, as versões novas trazem correções de bugs"},
        {SettingKind::About, 4,
         L"Every option explained step by step, the roadmap and your votes",
         L"Cada opção explicada passo a passo, o roadmap e os seus votos"},
        {SettingKind::About, 1,
         L"My site, with my other projects and a Discord link",
         L"Meu site, com meus outros projetos e um link do Discord"},
        {SettingKind::About, 2,
         L"Open an issue on GitHub, it tells you when the fix comes out",
         L"Abra uma issue no GitHub, ele avisa quando a correção sair"},
        {SettingKind::About, 3, L"To talk to me and follow my projects",
         L"Para falar comigo e acompanhar meus projetos"},
        {SettingKind::Pref, (int)IslandPref::WhatsNewNotice,
         L"Once per version, a notice from the pill opens this page",
         L"Uma vez por versão, um aviso da pílula abre esta página"},
        {SettingKind::Choice, kChoiceNotesLanguage,
         L"Only for the notes below; the island keeps its language",
         L"Só para as notas abaixo; a ilha mantém o idioma dela"},
        {SettingKind::Logs, 0,
         L"A summary of the PC, the island's settings and its last 300 log "
         L"lines (the dock's are in Windhawk's log)",
         L"Um resumo do PC, as configurações da ilha e as últimas 300 linhas "
         L"de log dela (as da dock ficam no log do Windhawk)"},
        {SettingKind::Monitors, 0,
         L"Chooses which monitors show the island, with a map of your screens",
         L"Escolhe quais monitores mostram a ilha, com um mapa das suas telas"},
    };
    static const Description kShortDescriptions[] = {
        {SettingKind::Size, 11,
         L"Longest width the song title may take on the pill",
         L"Maior largura que o título da música pode ocupar na pílula"},
        {SettingKind::Pref, (int)IslandPref::ActionPages,
         L"Its page in Windows' Settings, not the bubble",
         L"A página dele nas Configurações do Windows, não o balão"},
        {SettingKind::Choice, kChoiceBackup,
         L"Export, import or reset everything",
         L"Exportar, importar ou voltar tudo ao padrão"},
        {SettingKind::Choice, kChoiceLanguage,
         L"For every monitor; the island restarts",
         L"Vale para todos os monitores; a ilha reinicia"},
        {SettingKind::Choice, kChoiceTranslate,
         L"Saves the texts in a file to translate or fix",
         L"Salva os textos num arquivo para traduzir ou corrigir"},
        {SettingKind::Choice, kChoiceNotches,
         L"Splits the island into parts around the camera",
         L"Divide a ilha em partes em volta da câmera"},
        {SettingKind::Choice, kChoiceNotchOpen,
         L"With the island hidden, only this line shows",
         L"Com a ilha escondida, só esta linha aparece"},
        {SettingKind::Pref, (int)IslandPref::NotchHideEmpty,
         L"A notch with no items hides until something comes",
         L"Um entalhe sem itens some até chegar algo nele"},
        {SettingKind::Pref, (int)IslandPref::OrderDrag,
         L"Hold Ctrl and drag an item on the island to move it",
         L"Segure Ctrl e arraste um item na ilha para movê-lo"},
        {SettingKind::Pref, (int)IslandPref::BarAutoHide,
         L"The Bar turns into a thin line with the mouse away",
         L"A Barra vira uma linha fina com o mouse longe"},
        {SettingKind::Choice, kChoiceHideWhen,
         L"Mouse away, window maximized or over it",
         L"Mouse longe, janela maximizada ou por cima"},
        {SettingKind::Pref, (int)IslandPref::HideClock,
         L"Hidden, it shows a small pill with the time",
         L"Escondida, mostra uma pílula pequena com a hora"},
        {SettingKind::Pref, (int)IslandPref::HideClockEdge,
         L"The time's pill touches the screen's edge",
         L"A pílula da hora encosta na borda da tela"},
        {SettingKind::Pref, (int)IslandPref::TimerLine,
         L"With a timer running, the line shows its ring and time",
         L"Com um timer correndo, a linha mostra o anel e o tempo"},
        {SettingKind::Pref, (int)IslandPref::MusicLine,
         L"With music playing, the line shows the cover and bars",
         L"Com música tocando, a linha mostra a capa e as barras"},
        {SettingKind::Choice, kChoiceLineFade,
         L"For OLED screens: the line fades after this long",
         L"Para telas OLED: a linha some depois desse tempo"},
        {SettingKind::Choice, kChoiceLineClick,
         L"On hover or with a click",
         L"Ao passar o mouse ou com um clique"},
        {SettingKind::Pref, (int)IslandPref::ZoneAsPill,
         L"The pill's whole width at the edge brings it back",
         L"Toda a largura da pílula na borda traz ela de volta"},
        {SettingKind::Pref, (int)IslandPref::OverFullscreen,
         L"May cost some performance or bother anti-cheat",
         L"Pode pesar em alguns jogos ou em anti-cheat"},
        {SettingKind::Pref, (int)IslandPref::ArrowPins,
         L"A click on the arrow keeps the island open until another",
         L"Um clique na seta deixa a ilha aberta até outro"},
        {SettingKind::Shortcut, 0,
         L"Click to record another combination",
         L"Clique para gravar outra combinação"},
        {SettingKind::Pref, (int)IslandPref::ClickThroughKey,
         L"Keys that let clicks pass through the pill",
         L"Teclas que deixam os cliques passarem pela pílula"},
        {SettingKind::Shortcut, 1,
         L"Click to record a combination",
         L"Clique para gravar uma combinação"},
        {SettingKind::Pref, (int)IslandPref::LauncherKey,
         L"Keys that open the apps launcher",
         L"Teclas que abrem o lançador de apps"},
        {SettingKind::Shortcut, 2,
         L"Click to record a combination",
         L"Clique para gravar uma combinação"},
        {SettingKind::Choice, kChoiceViceColors,
         L"Five neon palettes or one made from your color",
         L"Cinco paletas de neon ou uma feita da sua cor"},
        {SettingKind::Pref, (int)IslandPref::ViceFlow,
         L"The colors flow along the line; uses more of the PC",
         L"As cores correm pela linha; usa mais o PC"},
        {SettingKind::Size, kSliderViceSpeed,
         L"How fast the colors flow; 50% is the usual",
         L"Quão rápido as cores correm; 50% é o normal"},
        {SettingKind::Size, kSliderViceStrength,
         L"How strong the glow is; 50% is the usual",
         L"A força do brilho; 50% é o normal"},
        {SettingKind::Choice, kChoiceColors,
         L"Your own fill, text and icon colors",
         L"Fundo, texto e ícones com cores suas"},
        {SettingKind::Pref, (int)IslandPref::LiquidGlass,
         L"Needs Windows' transparency effects on",
         L"Precisa da transparência do Windows ligada"},
        {SettingKind::Pref, (int)IslandPref::GlassLight,
         L"A sheen, a beveled edge and a soft shadow on the glass",
         L"Brilho, borda chanfrada e sombra suave no vidro"},
        {SettingKind::Pref, (int)IslandPref::Frosted,
         L"Frosted bar and Fixed strip; needs transparency",
         L"Barra e faixa Fixa foscas; precisa da transparência"},
        {SettingKind::Pref, (int)IslandPref::BarClear,
         L"Only the bar's items over what's behind it",
         L"Só os itens da barra sobre o que está atrás"},
        {SettingKind::Pref, (int)IslandPref::BarClearDesktop,
         L"With an app maximized, the bar goes back to normal",
         L"Com um app maximizado, a barra volta ao normal"},
        {SettingKind::Choice, kChoiceTextFont,
         L"The pill's and the panels' texts",
         L"Textos da pílula e dos painéis"},
        {SettingKind::Choice, kChoiceClockFont,
         L"A font just for the clock",
         L"Uma fonte só para o relógio"},
        {SettingKind::Choice, kChoiceBarAlign,
         L"Where the items go along the bar",
         L"Onde os itens ficam ao longo da barra"},
        {SettingKind::Pref, (int)IslandPref::BarCorners,
         L"Sends the items to the screen's corners",
         L"Leva os itens para os cantos da tela"},
        {SettingKind::Pref, (int)IslandPref::BarFixedSides,
         L"Each item stays on the same side of the clock",
         L"Cada item fica sempre do mesmo lado do relógio"},
        {SettingKind::Pref, (int)IslandPref::HoverOpen,
         L"Resting the mouse on an item opens its panel",
         L"Parar o mouse num item abre o painel dele"},
        {SettingKind::Choice, kChoiceIconPack,
         L"Windows, Emoji, free online packs (downloaded once) or your folder",
         L"Windows, Emoji, pacotes online de uso livre (baixados uma vez) ou "
         L"a sua pasta"},
        {SettingKind::Choice, kChoiceIconColors,
         L"In the island's colors or their own",
         L"Nas cores da ilha ou nas próprias"},
        {SettingKind::Choice, kChoiceIconFolder,
         L"A picture per icon, named after it",
         L"Uma imagem por ícone, com o nome dele"},
        {SettingKind::Pref, (int)IslandPref::Network,
         L"Wi-Fi, Bluetooth, volume and more in a click",
         L"Wi-Fi, Bluetooth, volume e mais num clique"},
        {SettingKind::Choice, kChoiceBatteryChargeColor,
         L"The icon's color while it charges",
         L"A cor do ícone enquanto carrega"},
        {SettingKind::Pref, (int)IslandPref::Privacy,
         L"A mark and the app's name while they're in use",
         L"Uma marca e o nome do app enquanto estão em uso"},
        {SettingKind::Pref, (int)IslandPref::PowerSleep,
         L"In the power menu; alone, a click runs it",
         L"No menu de energia; sozinha, um clique a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerHibernate,
         L"In the power menu; alone, a click runs it",
         L"No menu de energia; sozinha, um clique a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerRestart,
         L"In the power menu, with Update and restart",
         L"No menu de energia, com Atualizar e reiniciar"},
        {SettingKind::Pref, (int)IslandPref::PowerShutDown,
         L"In the power menu, with Update and shut down",
         L"No menu de energia, com Atualizar e desligar"},
        {SettingKind::Pref, (int)IslandPref::PowerLock,
         L"In the power menu; alone, a click runs it",
         L"No menu de energia; sozinha, um clique a executa"},
        {SettingKind::Pref, (int)IslandPref::PowerSignOut,
         L"In the power menu; alone, a click runs it",
         L"No menu de energia; sozinha, um clique a executa"},
        {SettingKind::Pref, (int)IslandPref::BellWindows,
         L"Opens Windows' center instead of the island's list",
         L"Abre a central do Windows em vez da lista da ilha"},
        {SettingKind::Pref, (int)IslandPref::DownloadFill,
         L"The progress apps show on the taskbar",
         L"O progresso que os apps mostram na barra de tarefas"},
        {SettingKind::Pref, (int)IslandPref::DownloadStalled,
         L"Still for 30 s, the download turns yellow",
         L"Parado por 30 s, o download fica amarelo"},
        {SettingKind::Choice, kChoiceFillColor,
         L"Red with an error, yellow paused",
         L"Vermelho com erro, amarelo pausado"},
        {SettingKind::Choice, kChoiceFillCopyColor,
         L"Files copied or moved",
         L"Arquivos copiados ou movidos"},
        {SettingKind::Choice, kChoiceBatteryRing,
         L"Green above 40%, yellow down to 20%, red below",
         L"Verde acima de 40%, amarelo até 20%, vermelho abaixo"},
        {SettingKind::Choice, kChoiceFillChargeColor,
         L"While the laptop charges",
         L"Enquanto o notebook carrega"},
        {SettingKind::Choice, kChoiceFillStyle,
         L"How the fill moves in each state",
         L"Como o preenchimento se mexe em cada estado"},
        {SettingKind::Pref, (int)IslandPref::Desktops,
         L"Scroll the wheel on it to switch desktops",
         L"Role a roda sobre ele para trocar de área"},
        {SettingKind::Pref, (int)IslandPref::FocusedTitle,
         L"Also the title of the window in focus",
         L"Também o título da janela em foco"},
        {SettingKind::Pref, (int)IslandPref::FolderThumbnails,
         L"Previews of pictures, videos and documents",
         L"Prévia de fotos, vídeos e documentos"},
        {SettingKind::Pref, (int)IslandPref::Shelf,
         L"Drop files on the pill and drag them out later",
         L"Solte arquivos na pílula e arraste depois"},
        {SettingKind::Choice, kChoiceShelfLimit,
         L"The oldest goes when a new one comes",
         L"O mais antigo sai quando chega um novo"},
        {SettingKind::Choice, kChoiceBrightnessStep,
         L"Per wheel notch, on the pill and in the control center",
         L"Por clique da roda, na pílula e na central de controle"},
        {SettingKind::Choice, kChoiceFolderDrag,
         L"Copy, move or ask",
         L"Copiar, mover ou perguntar"},
        {SettingKind::Choice, kChoiceRecycleMinSize,
         L"Always, or only from this size",
         L"Sempre, ou só a partir desse tamanho"},
        {SettingKind::Pref, (int)IslandPref::TaskDates,
         L"A task can get a due day",
         L"Uma tarefa pode ganhar um dia de entrega"},
        {SettingKind::Pref, (int)IslandPref::WeatherCards,
         L"Feels like, humidity, wind and more as cards",
         L"Sensação, umidade, vento e mais em cartões"},
        {SettingKind::Choice, kChoiceWeatherUnit,
         L"Like Windows, Celsius or Fahrenheit",
         L"Como o Windows, Celsius ou Fahrenheit"},
        {SettingKind::Choice, kChoiceWeatherIcons,
         L"Emoji, your pack or weather pictures",
         L"Emoji, seu pacote ou imagens do clima"},
        {SettingKind::Pref, (int)IslandPref::Updates,
         L"Pending app and Windows updates",
         L"Atualizações pendentes de apps e do Windows"},
        {SettingKind::Pref, (int)IslandPref::UsageCpuTemp,
         L"When Windows reports it, in °C or °F",
         L"Quando o Windows informa, em °C ou °F"},
        {SettingKind::Pref, (int)IslandPref::UsageGpu,
         L"How busy the graphics card is",
         L"Quanto a placa de vídeo está ocupada"},
        {SettingKind::Pref, (int)IslandPref::UsageGpuTemp,
         L"When the driver reports it, in °C or °F",
         L"Quando o driver informa, em °C ou °F"},
        {SettingKind::Pref, (int)IslandPref::TimerFill,
         L"The pill fills with color as the timer counts",
         L"A pílula enche de cor enquanto o timer conta"},
        {SettingKind::Pref, (int)IslandPref::TimerFillOnly,
         L"The timer on the pill shows only its icon",
         L"O timer na pílula mostra só o ícone"},
        {SettingKind::Pref, (int)IslandPref::AiUsage,
         L"The AI agents' limits, read on this PC",
         L"Limites dos agentes de IA, lidos neste PC"},
        {SettingKind::Pref, (int)IslandPref::AiClaude,
         L"Read from Claude Code's status line",
         L"Lido da linha de status do Claude Code"},
        {SettingKind::Choice, kChoiceAiPillLimit,
         L"Which limit Claude Code and Codex show",
         L"Qual limite o Claude Code e o Codex mostram"},
        {SettingKind::Choice, kChoiceAiPillShows, L"Use, time left or both",
         L"Uso, tempo restante ou os dois"},
        {SettingKind::Pref, (int)IslandPref::Commands,
         L"Programs, files and commands a click away",
         L"Programas, arquivos e comandos a um clique"},
        {SettingKind::Pref, (int)IslandPref::Launcher,
         L"A grid with all your apps, like macOS",
         L"Uma grade com todos os seus apps, como no macOS"},
        {SettingKind::Pref, (int)IslandPref::ActionStartMenuKeys,
         L"A button that opens the Win+X menu",
         L"Um botão que abre o menu do Win+X"},
        {SettingKind::Pref, (int)IslandPref::KomorebiWhkd,
         L"Starts and stops whkd too",
         L"Inicia e para o whkd junto"},
        {SettingKind::Pref, (int)IslandPref::KomorebiMasir,
         L"Starts and stops masir too",
         L"Inicia e para o masir junto"},
        {SettingKind::Pref, (int)IslandPref::ExternalBrightness,
         L"Turn off if a monitor flickers or a dock resets",
         L"Desligue se um monitor piscar ou a dock reiniciar"},
        {SettingKind::Pref, (int)IslandPref::Tray,
         L"The apps' tray icons on the pill",
         L"Os ícones da bandeja dos apps na pílula"},
        {SettingKind::Choice, kChoiceTrayStyle,
         L"A list on the pill, a grid or a named list",
         L"Lista na pílula, grade ou lista com nomes"},
        {SettingKind::Pref, (int)IslandPref::MediaAlways,
         L"The note stays on the pill even with no media",
         L"A nota fica na pílula mesmo sem mídia"},
        {SettingKind::Pref, (int)IslandPref::MediaCoverOnly,
         L"No title; hover it to read",
         L"Sem o título; passe o mouse para ler"},
        {SettingKind::Pref, (int)IslandPref::MediaWheelReverse,
         L"Up skips to the next song",
         L"Para cima pula para a próxima música"},
        {SettingKind::Pref, (int)IslandPref::SongNotice,
         L"Cover, title and artist for a moment",
         L"Capa, título e artista por um instante"},
        {SettingKind::Pref, (int)IslandPref::VlcTitle,
         L"Reads the song from VLC's window title",
         L"Lê a música no título da janela do VLC"},
        {SettingKind::Choice, kChoiceMediaStyle,
         L"Pixel, One UI, Windows 11 and more",
         L"Pixel, One UI, Windows 11 e outros"},
        {SettingKind::Pref, (int)IslandPref::MediaTimesAlways,
         L"Pixel style: not only under the mouse",
         L"Estilo Pixel: não só com o mouse em cima"},
        {SettingKind::Pref, (int)IslandPref::MediaTotalTime,
         L"The whole length, not the time left",
         L"A duração inteira, não o que falta"},
        {SettingKind::Size, kSliderMediaPanel,
         L"Makes the music panel bigger than the others",
         L"Deixa o painel da música maior que os outros"},
        {SettingKind::Pref, (int)IslandPref::MediaPanelVolume,
         L"Volume and mixer under the player",
         L"Volume e mixer embaixo do player"},
        {SettingKind::Pref, (int)IslandPref::MediaPanelPillSwitches,
         L"The buttons and cover switches at the panel's end",
         L"As chaves de botões e capa no fim do painel"},
        {SettingKind::Size, 18,
         L"How much the bars move with the sound",
         L"O quanto as barras se mexem com o som"},
        {SettingKind::Choice, kChoiceVisualizerColor,
         L"The bars' color",
         L"A cor das barras"},
        {SettingKind::Pref, (int)IslandPref::VisualizerSmooth,
         L"Each bar sways softly with the volume",
         L"Cada barra balança suave com o volume"},
        {SettingKind::Pref, (int)IslandPref::Lyrics,
         L"Title and artist go to lrclib.net",
         L"Título e artista vão para o lrclib.net"},
        {SettingKind::Choice, kChoiceLyricsWidth,
         L"The lyrics' width on the pill",
         L"Largura da letra na pílula"},
        {SettingKind::Pref, (int)IslandPref::LyricsInTitle,
         L"The line sung takes the name's place",
         L"A linha cantada fica no lugar do nome"},
        {SettingKind::Pref, (int)IslandPref::LyricsIcon,
         L"Only an icon; a click opens the lyrics",
         L"Só um ícone; um clique abre a letra"},
        {SettingKind::Pref, (int)IslandPref::CalendarEvents,
         L"Events, holidays and the add button",
         L"Eventos, feriados e o botão de adicionar"},
        {SettingKind::Pref, (int)IslandPref::CalendarTasks,
         L"Marks the days with tasks due",
         L"Marca os dias com tarefas para entregar"},
        {SettingKind::Pref, (int)IslandPref::CalendarBigDay,
         L"Opens as a card, with today big",
         L"Abre como cartão, com o dia de hoje grande"},
        {SettingKind::Pref, (int)IslandPref::WorldClocksInClock,
         L"The other clocks in a list under the mouse",
         L"Os outros relógios numa lista sob o mouse"},
        {SettingKind::Pref, (int)IslandPref::Countdown,
         L"How long until the next event or alarm",
         L"Quanto falta para o próximo evento ou alarme"},
        {SettingKind::Pref, (int)IslandPref::OwnNotifications,
         L"Windows' stay quiet",
         L"As do Windows ficam quietas"},
        {SettingKind::Pref, (int)IslandPref::DndSilent,
         L"In Do not disturb, they don't ring either",
         L"No Não incomodar, também não tocam"},
        {SettingKind::Pref, (int)IslandPref::FoldApps,
         L"Out when one comes or under the mouse",
         L"Saem quando chega uma ou com o mouse em cima"},
        {SettingKind::Pref, (int)IslandPref::GroupApps,
         L"Phone Link's phone apps together",
         L"Junta os apps do celular do Vincular ao Celular"},
        {SettingKind::Pref, (int)IslandPref::CopyCodes,
         L"A Copy code button on notifications with a code",
         L"Botão Copiar código em notificações com código"},
        {SettingKind::Pref, (int)IslandPref::BannerMarquee,
         L"One line that scrolls under the mouse",
         L"Uma linha que rola sob o mouse"},
        {SettingKind::Pref, (int)IslandPref::BannerClickOutside,
         L"Calls and alarms stay until you answer",
         L"Chamadas e alarmes ficam até você responder"},
        {SettingKind::Pref, (int)IslandPref::StatusNotices,
         L"Charger, low battery, Bluetooth audio and Do not disturb",
         L"Carregador, bateria fraca, áudio Bluetooth e Não incomodar"},
        {SettingKind::Pref, (int)IslandPref::NoticeBluetooth,
         L"The device's name when it connects",
         L"O nome do dispositivo quando conecta"},
        {SettingKind::Pref, (int)IslandPref::NoticeBluetoothLow,
         L"Its battery under 20% and 10%",
         L"A bateria dele abaixo de 20% e de 10%"},
        {SettingKind::Pref, (int)IslandPref::NoticeDesktop,
         L"The desktop's number and name for a moment",
         L"Número e nome da área por um instante"},
        {SettingKind::Pref, (int)IslandPref::LiveActivities,
         L"System notices in a wide, compact pill",
         L"Avisos do sistema numa pílula larga e compacta"},
        {SettingKind::Pref, (int)IslandPref::ActivityNotices,
         L"Notifications in a capsule like the pill",
         L"As notificações numa cápsula como a pílula"},
        {SettingKind::Pref, (int)IslandPref::ActivityCards,
         L"The pill grows into the live item's card",
         L"A pílula cresce até o cartão do item ao vivo"},
        {SettingKind::Pref, (int)IslandPref::Pet,
         L"A little light that lives on the pill and reacts to the PC",
         L"Uma luzinha que vive na pílula e reage ao PC"},
        {SettingKind::Pref, (int)IslandPref::PetLine,
         L"She stays in a small pill on the line",
         L"Ela fica numa pílula pequena na linha"},
        {SettingKind::PetName, 0,
         L"Up to 16 letters; empty is Faísca",
         L"Até 16 letras; vazio é Faísca"},
        {SettingKind::Pref, (int)IslandPref::PetMoodColor,
         L"Her color changes with hunger, thirst or tiredness",
         L"A cor dela muda com fome, sede ou cansaço"},
        {SettingKind::Pref, (int)IslandPref::PetFollow,
         L"She turns toward the mouse",
         L"Ela se vira para o mouse"},
        {SettingKind::Pref, (int)IslandPref::PetDance,
         L"Dances to the beat of the checked apps",
         L"Dança na batida dos apps marcados"},
        {SettingKind::Choice, kChoicePetPersonality,
         L"How often she does something by herself",
         L"Com que frequência ela faz algo sozinha"},
        {SettingKind::Pref, (int)IslandPref::PetReacts,
         L"Pants with a busy PC, tires with a low battery",
         L"Ofega com o PC pesado, cansa com bateria fraca"},
        {SettingKind::Size, kSliderPetBusy,
         L"Usage for 5 s before she shows it",
         L"Uso por 5 s antes de ela mostrar"},
        {SettingKind::Pref, (int)IslandPref::PetLeak,
         L"Her glow and hops may go past the island",
         L"O brilho e os pulos podem passar da ilha"},
        {SettingKind::Pref, (int)IslandPref::PetGlow,
         L"Her light tints the island in waves",
         L"A luz dela colore a ilha em ondas"},
        {SettingKind::Pref, (int)IslandPref::PetCare,
         L"Energy, food, water and love in her panel",
         L"Energia, comida, água e carinho no painel dela"},
        {SettingKind::Choice, kChoicePetCarePace,
         L"Calm (1 day), normal (8 h) or attentive (3 h)",
         L"Calmo (1 dia), normal (8 h) ou atento (3 h)"},
        {SettingKind::Pref, (int)IslandPref::PetAskPlay,
         L"Bored, she asks at most every 30 min",
         L"Entediada, pede no máximo a cada 30 min"},
        {SettingKind::Pref, (int)IslandPref::PetGames,
         L"Five games with your best results",
         L"Cinco jogos com os seus recordes"},
        {SettingKind::Pref, (int)IslandPref::PetSounds,
         L"Off until you turn on each sound",
         L"Desligado até você ligar cada som"},
    };
    if (!whole) {
        for (const auto& description : kShortDescriptions) {
            if (description.kind == entry.kind &&
                description.value == entry.value) {
                return Tr(description.english, description.portuguese);
            }
        }
    }
    for (const auto& description : kDescriptions) {
        if (description.kind == entry.kind && description.value == entry.value) {
            return Tr(description.english, description.portuguese);
        }
    }
    return {};
}

float ControlPanel::DescriptionHeight(const SettingEntry& entry,
                                      float width) const {
    const std::wstring text = SettingDescription(entry);
    return text.empty() ? 0
                        : std::round(2 * m_scale) +
                              WrappedHeight(text, m_smallFormat.get(), width);
}

std::vector<ControlPanel::NoteLine> ControlPanel::NotesLines(int index) {
    std::vector<NoteLine> lines;
    // (The last card: the earlier versions, each a button to its notes on
    // the mod's site, see Part::NoteLink.)
    if (index == kReleaseNotesCount) {
        for (size_t i = 0; i < std::size(kEarlierVersions); i++) {
            lines.push_back({kEarlierVersions[i], false,
                             {SettingKind::WhatsNew, (int)i}});
        }
        return lines;
    }
    if (index < 0 || index >= kReleaseNotesCount) {
        return lines;
    }
    const int language =
        std::clamp(g_notesLanguage >= 0 ? g_notesLanguage
                                        : (int)IslandTextLanguage(),
                   0, kTextLanguages - 1);
    // (A version from before a language came has only the first ones: it
    // reads in English there.)
    const PCWSTR notes = kReleaseNotes[index].text[language];
    std::wstring_view text = notes ? notes : kReleaseNotes[index].text[0];
    while (!text.empty()) {
        const size_t end = std::min(text.find(L'\n'), text.size());
        std::wstring_view line = text.substr(0, end);
        const bool heading = !line.empty() && line[0] == L'#';
        if (heading) {
            line.remove_prefix(1);
        }
        SettingTarget link{SettingKind::Label, -1};
        if (const size_t close = line.find(L'}');
            !line.empty() && line[0] == L'{' && close != line.npos) {
            link = NoteTarget(line.substr(1, close - 1));
            line.remove_prefix(close + 1);
        }
        // (An item with its option is a button, see kNoteArrow.)
        if (!line.empty()) {
            lines.push_back({std::wstring(line), heading, link});
        }
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return lines;
}

// The option a "What's new" item tells about, by the key in braces at its
// start (the same in every language; only the keys kReleaseNotes uses, a
// new note's key goes here).
ControlPanel::SettingTarget ControlPanel::NoteTarget(std::wstring_view key) {
    auto pref = [](IslandPref option) {
        return SettingTarget{SettingKind::Pref, (int)option};
    };
    auto choice = [](int id) { return SettingTarget{SettingKind::Choice, id}; };
    static const std::pair<std::wstring_view, SettingTarget> kKeys[] = {
        {L"UsageCpuTemp", pref(IslandPref::UsageCpuTemp)},
        {L"Theme", {SettingKind::Theme, 0}},
        {L"ViceColors", choice(kChoiceViceColors)},
        {L"ViceFlow", pref(IslandPref::ViceFlow)},
        {L"BannerTime", choice(kChoiceBannerTime)},
        {L"NoticeBluetoothLow", pref(IslandPref::NoticeBluetoothLow)},
        {L"LauncherKey", pref(IslandPref::LauncherKey)},
        {L"BannerApart", pref(IslandPref::BannerApart)},
        {L"BannerMinimized", pref(IslandPref::BannerMinimized)},
        {L"BrightnessStep", choice(kChoiceBrightnessStep)},
        {L"AiPillLimit", choice(kChoiceAiPillLimit)},
        {L"ActionPages", pref(IslandPref::ActionPages)},
        {L"TrayListSize", {SettingKind::Size, 3}},
        {L"LyricsInTitle", pref(IslandPref::LyricsInTitle)},
        {L"MediaTimesAlways", pref(IslandPref::MediaTimesAlways)},
        {L"MediaTotalTime", pref(IslandPref::MediaTotalTime)},
        {L"WeekdayFull", pref(IslandPref::WeekdayFull)},
        {L"PetRoom", {SettingKind::Size, kSliderPetRoom}},
        {L"PetLineShift", {SettingKind::Size, kSliderPetLineShift}},
        {L"LineOpacity", {SettingKind::Size, 8}},
        {L"TaskColors", pref(IslandPref::Tasks)},
        {L"Language", choice(kChoiceLanguage)},
        {L"Glass", pref(IslandPref::LiquidGlass)},
        {L"OwnNotifications", pref(IslandPref::OwnNotifications)},
        {L"TimerFill", pref(IslandPref::TimerFill)},
        {L"Tray", pref(IslandPref::Tray)},
    };
    for (const auto& [name, target] : kKeys) {
        if (name == key) {
            return target;
        }
    }
    return {SettingKind::Label, -1};
}

// The app last in front, to add to profile `id` (none: empty), from the
// island whose settings are open.
std::wstring AutoProfileAppToAdd(int id) {
    const HWND app = g_island ? g_island->LastAppWindow() : nullptr;
    if (!app || !IsWindow(app)) {
        return {};
    }
    const std::wstring appId = WindowAppKey(app);
    return appId.empty() || AutoProfileHas(id, L'a', appId) ? std::wstring()
                                                            : appId;
}

int ControlPanel::ProfileAppRows() const {
    const size_t count = AutoProfileApps(m_profileEdit).size() +
                         (AutoProfileAppToAdd(m_profileEdit).empty() ? 0 : 1);
    return (int)((count + 2) / 3);
}

PCWSTR ControlPanel::ProfilesHint(int hint) {
    switch (hint) {
        case 0:
            return Tr(
                L"This monitor's profile: changes here apply to every "
                L"monitor using it",
                L"Perfil deste monitor: as mudanças aqui valem para todo "
                L"monitor que usa ele");
        case 1:
            return Tr(
                L"Same as main: changes here apply to it too · + creates "
                L"this monitor's profile",
                L"Igual à principal: as mudanças aqui valem para ela "
                L"também · + cria o perfil deste monitor");
        case 2:
            return Tr(
                L"+ saves the current settings as a profile, to switch "
                L"back to them later.",
                L"+ salva as configurações atuais como um perfil, para "
                L"voltar a elas depois.");
        case 3:
            return Tr(L"Saved \u2713", L"Salvo \u2713");
        case 4:
            return Tr(L"No profile in use: click one to apply it",
                      L"Nenhum perfil em uso: clique num para aplicar");
        default:
            return Tr(
                L"Changes are saved in the one in use · the pencil "
                L"renames, saves or deletes",
                L"As mudanças ficam salvas no perfil em uso · o lápis "
                L"renomeia, salva ou exclui");
    }
}

PCWSTR SettingSectionTitle(int section, bool english) {
    static const PCWSTR kTitles[kSectionCount][2] = {
        {L"Profiles", L"Perfis"},
        {L"Backup (notes, tasks, profiles and settings)",
         L"Backup (notas, tarefas, perfis e configurações)"},
        {L"Language", L"Idioma"},
        {L"Style (the options of the style chosen under it)",
         L"Estilo (as opções do estilo escolhido embaixo dele)"},
        {L"Place", L"Posição"},
        {L"Hiding: when and how it becomes the line",
         L"Esconder: quando e como ela vira a linha"},
        {L"Colors", L"Cores"},
        {L"Glass", L"Vidro"},
        {L"The pill's shape", L"Forma da pílula"},
        {L"Sizes", L"Tamanhos"},
        {L"The Bar style", L"O estilo Barra"},
        {L"Details", L"Detalhes"},
        {L"Icons", L"Ícones"},
        {L"Animations", L"Animações"},
        {L"System", L"Sistema"},
        {L"The pill as a loading bar", L"A pílula como barra de carregamento"},
        {L"Desktop", L"Área de trabalho"},
        {L"Apps and tools", L"Apps e ferramentas"},
        {L"Control center buttons on the pill", L"Botões da central na pílula"},
        {L"Other apps' tray icons", L"Ícones dos outros apps"},
        {L"What's playing", L"O que está tocando"},
        {L"Clock and calendar (agendas: the calendar's gear)",
         L"Relógio e calendário (agendas: engrenagem do calendário)"},
        {L"Notifications", L"Notificações"},
        {L"Banners (notifications on the pill)",
         L"Avisos (as notificações na pílula)"},
        {L"Faísca, the island's pet", L"Faísca, o bichinho da ilha"},
        {L"Toothless (his head, his eyes and his pet)",
         L"Banguela (a cabeça, os olhos e o bichinho)"},
        {L"Monitors", L"Monitores"},
        {L"Dock", L"Dock"},
        {L"About", L"Sobre"},
        {L"Setup assistant", L"Assistente de configuração"},
        {L"What's new", L"Novidades"},
        {L"Logs", L"Logs"},
    };
    return kTitles[std::clamp(section, 0, kSectionCount - 1)][english ? 0 : 1];
}

PCWSTR SettingTabTitle(int tab) {
    static const PCWSTR kTitles[kTabCount][2] = {
        {L"General", L"Geral"},
        {L"Style", L"Estilo"},
        {L"Place", L"Posição"},
        {L"Hiding", L"Esconder"},
        {L"Look", L"Aparência"},
        {L"Icons", L"Ícones"},
        {L"Animations", L"Animações"},
        {L"System", L"Sistema"},
        {L"Desktop", L"Área de trabalho"},
        {L"Apps and tools", L"Apps e ferramentas"},
        {L"Control center", L"Central de controle"},
        {L"Tray icons", L"Ícones da bandeja"},
        {L"What's playing", L"O que está tocando"},
        {L"Clock and calendar", L"Relógio e calendário"},
        {L"Notifications", L"Notificações"},
        {L"Banners", L"Avisos"},
        {L"Faísca", L"Faísca"},
        {L"Toothless", L"Banguela"},
        {L"Monitors", L"Monitores"},
        {L"Dock", L"Dock"},
        {L"About", L"Sobre"},
        {L"Setup assistant", L"Assistente de configuração"},
        {L"What's new", L"Novidades"},
        {L"Logs", L"Logs"},
    };
    const int i = std::clamp(tab, 0, kTabCount - 1);
    return Tr(kTitles[i][0], kTitles[i][1]);
}

// What finds the pill's separator lines (the order strip's "+ Line" chip), in
// every language of the island.
std::wstring SeparatorSearchWords() {
    return L" separator separators line lines divider Separador "
           L"separadores linha linhas divisor 分隔线 分割线 分隔 "
           L"Trennlinie Trenner Linie línea líneas Разделитель "
           L"разделительная линия 区切り線 区切り 線 đường kẻ phân cách "
           L"vạch ngăn";
}

// A search that is about them: long enough not to find them with any
// letter (two Chinese or Japanese characters are enough).
bool SeparatorSearch(const std::wstring& query) {
    size_t letters = 0;
    bool wide = false;
    for (const WCHAR c : query) {
        if (c != L' ') {
            letters++;
            wide = wide || c >= 0x2E80;
        }
    }
    return letters >= (wide ? 2u : 3u) &&
           MatchesSearch(SeparatorSearchWords(), query);
}

