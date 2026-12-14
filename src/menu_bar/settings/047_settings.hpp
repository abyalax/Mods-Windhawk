#pragma once
std::wstring ChoiceOption(int id, int index) {
    switch (id) {
        case kChoiceAnimationLevel:
            return index == 0   ? Tr(L"All", L"Todas")
                   : index == 1 ? Tr(L"Partial", L"Parciais")
                                : Tr(L"None", L"Nenhuma");
        case kChoiceFrameRate:
            return index == 0 ? std::wstring(Tr(L"Screen", L"Tela"))
                              : std::to_wstring(kFrameRates[index]);
        case kChoiceTranslate:
            return Tr(L"Save texts", L"Salvar textos");
        case kChoiceBackup:
            return index == 0   ? Tr(L"Export", L"Exportar")
                   : index == 1 ? Tr(L"Import", L"Importar")
                   : NowSeconds() - g_resetAskedAt < kResetAskSeconds
                       ? Tr(L"Sure?", L"Certeza?")
                       : Tr(L"Reset", L"Redefinir");
        case kChoiceColors:
            return index == kColorBackground ? Tr(L"Fill", L"Fundo")
                   : index == kColorText     ? Tr(L"Text", L"Texto")
                                             : Tr(L"Icons", L"Ícones");
        case kChoiceDateOrder:
            return index == 0   ? Tr(L"Auto", L"Auto")
                   : index == 1 ? Tr(L"D M Y", L"D M A")
                   : index == 2 ? Tr(L"M D Y", L"M D A")
                                : Tr(L"Y M D", L"A M D");
        case kChoiceClockFormat:
            return index == 0   ? Tr(L"Windows", L"Windows")
                   : index == 1 ? Tr(L"24 h", L"24 h")
                                : Tr(L"12 h AM/PM", L"12 h AM/PM");
        case kChoiceWeatherIcons:
            return index == 0   ? Tr(L"Emoji", L"Emoji")
                   : index == 1 ? Tr(L"Icon pack", L"Pacote de ícones")
                   : index == 2 ? Tr(L"Meteocons (colored)",
                                     L"Meteocons (coloridos)")
                                : Tr(L"Weather Icons", L"Weather Icons");
        case kChoiceWeatherUnit:
            return index == 0   ? Tr(L"Windows", L"Windows")
                   : index == 1 ? Tr(L"°C", L"°C")
                                : Tr(L"°F", L"°F");
        case kChoiceIconPack:
            // (The folder chosen by its name.)
            return index == kIconPackWindows     ? Tr(L"Windows", L"Windows")
                   : index == kIconPackWindows10 ? Tr(L"Windows 10",
                                                      L"Windows 10")
                   : index == kIconPackEmoji     ? Tr(L"Emoji", L"Emoji")
                   : index == kIconPackFluent    ? Tr(L"Fluent (online)",
                                                      L"Fluent (online)")
                   : index == kIconPackIonicons  ? Tr(L"Ionicons (online)",
                                                      L"Ionicons (online)")
                   : index == kIconPackLucide    ? Tr(L"Lucide (online)",
                                                      L"Lucide (online)")
                   : index == kIconPackTabler    ? Tr(L"Tabler (online)",
                                                      L"Tabler (online)")
                   : index == kIconPackPhosphor  ? Tr(L"Phosphor (online)",
                                                      L"Phosphor (online)")
                   : index == kIconPackMaterial  ? Tr(L"Material (online)",
                                                      L"Material (online)")
                   : index == kIconPackBootstrap ? Tr(L"Bootstrap (online)",
                                                      L"Bootstrap (online)")
                   : index == kIconPackIconoir   ? Tr(L"Iconoir (online)",
                                                      L"Iconoir (online)")
                   : index == kIconPackHeroicons ? Tr(L"Heroicons (online)",
                                                      L"Heroicons (online)")
                   : g_iconFolder.empty()
                       ? Tr(L"Your folder…", L"Sua pasta…")
                       : std::wstring(PathFindFileName(g_iconFolder.c_str()));
        case kChoiceIconFolder:
            return index == 0   ? Tr(L"Choose it…", L"Escolher…")
                   : index == 1 ? Tr(L"Open it", L"Abrir")
                                : Tr(L"Save Windows' icons",
                                     L"Salvar ícones do Windows");
        case kChoiceIconColors:
            return index == 0 ? Tr(L"Like the island", L"Como a ilha")
                              : Tr(L"Their own", L"As próprias");
        case kChoiceTrayStyle:
            return index == 0   ? Tr(L"In the pill", L"Na pílula")
                   : index == 1 ? Tr(L"Grid", L"Grade")
                                : Tr(L"With names", L"Com nomes");
        case kChoiceWallpaper:
            return index == 0   ? Tr(L"Fade", L"Esmaecer")
                   : index == 1 ? Tr(L"Circle", L"Círculo")
                   : index == 2 ? Tr(L"Slide", L"Deslizar")
                                : Tr(L"Zoom", L"Zoom");
        case kChoiceBarSide:
            return index == 0   ? Tr(L"Top", L"Topo")
                   : index == 1 ? Tr(L"Left", L"Esquerda")
                                : Tr(L"Right", L"Direita");
        case kChoiceBannerSize:
            return kBannerSizeNames[std::clamp(
                index, 0, (int)std::size(kBannerSizeNames) - 1)];
        case kChoiceBannerTime: {
            // (Seconds: the same in every language.)
            static const PCWSTR kNames[] = {L"3 s", L"5 s", L"8 s", L"12 s",
                                            L"20 s"};
            static_assert(std::size(kNames) == std::size(kBannerTimes));
            return kNames[std::clamp(index, 0, (int)std::size(kNames) - 1)];
        }
        case kChoiceBrightnessStep: {
            // (Numbers only: the same in every language.)
            static const PCWSTR kNames[] = {L"1%", L"2%", L"5%", L"10%"};
            static_assert(std::size(kNames) == std::size(kBrightnessSteps));
            return kNames[std::clamp(index, 0, (int)std::size(kNames) - 1)];
        }
        case kChoiceShelfLimit: {
            // (Numbers only: the same in every language.)
            static const PCWSTR kNames[] = {L"5", L"10", L"20", L"30"};
            static_assert(std::size(kNames) == std::size(kShelfLimits));
            return kNames[std::clamp(index, 0, (int)std::size(kNames) - 1)];
        }
        case kChoiceEyeTheme:
        case kChoiceToothlessEyeTheme:
            return index == 0   ? Tr(L"Emerald (Toothless)", L"Esmeralda (Banguela)")
                   : index == 1 ? Tr(L"Ocean blue", L"Azul oceano")
                   : index == 2 ? Tr(L"Sunset amber", L"Âmbar do pôr do sol")
                   : index == 3 ? Tr(L"Mystic violet", L"Violeta místico")
                   : index == 4 ? Tr(L"Crimson", L"Carmesim")
                                : Tr(L"Arctic ice", L"Gelo do Ártico");
        case kChoiceToothlessBody:
            return index == kToothlessBlack   ? Tr(L"Black (Night Fury)", L"Preto (Fúria da Noite)")
                   : index == kToothlessWhite ? Tr(L"White (Light Fury)", L"Branco (Fúria da Luz)")
                                              : Tr(L"Only the lines", L"Só as linhas");
        case kChoiceEyeShape:
            return index == 0   ? Tr(L"Toothless", L"Banguela")
                   : index == 1 ? Tr(L"Round", L"Redondo")
                   : index == 2 ? Tr(L"Wide oval", L"Oval largo")
                   : index == 3 ? Tr(L"Almond", L"Amêndoa")
                                : Tr(L"Soft triangle", L"Triângulo suave");
        case kChoiceBannerWidth:
            return index == 0   ? Tr(L"Narrow", L"Estreito")
                   : index == 1 ? Tr(L"Normal", L"Normal")
                   : index == 2 ? Tr(L"Wide", L"Largo")
                                : Tr(L"Extra wide", L"Bem largo");
        case kChoiceBannerCorners:
            return index == 0   ? Tr(L"Like the panels", L"Como os painéis")
                   : index == 1 ? Tr(L"Less round", L"Menos redondos")
                                : Tr(L"Square", L"Quadrados");
        case kChoiceBannerPlace:
            return index == 0   ? Tr(L"Following the bell", L"Seguindo o sino")
                   : index == 1 ? Tr(L"Top left", L"Em cima à esquerda")
                   : index == 2 ? Tr(L"Top", L"Em cima")
                   : index == 3 ? Tr(L"Top right", L"Em cima à direita")
                   : index == 4 ? Tr(L"Left", L"Esquerda")
                   : index == 5 ? Tr(L"Middle", L"Meio")
                   : index == 6 ? Tr(L"Right", L"Direita")
                   : index == 7 ? Tr(L"Bottom left", L"Embaixo à esquerda")
                   : index == 8 ? Tr(L"Bottom", L"Embaixo")
                                : Tr(L"Bottom right", L"Embaixo à direita");
        case kChoiceBarInnerCorners:
            return index == 0   ? Tr(L"None", L"Nenhum")
                   : index == 1 ? Tr(L"Small", L"Pequenos")
                   : index == 2 ? Tr(L"Medium", L"Médios")
                                : Tr(L"Large", L"Grandes");
        case kChoiceTextFont:
        case kChoiceClockFont: {
            // (The one picked shows its name.)
            const std::wstring& font =
                id == kChoiceTextFont ? g_textFont : g_clockFont;
            return index == 0 ? (id == kChoiceTextFont
                                     ? Tr(L"Windows'", L"A do Windows")
                                     : Tr(L"The island's", L"A da ilha"))
                   : font.empty() ? Tr(L"Choose…", L"Escolher…")
                                  : font;
        }
        case kChoiceBatteryRing:
            return index == 0   ? Tr(L"Off", L"Desligado")
                   : index == 1 ? Tr(L"Battery's notch or pill",
                                     L"Entalhe da bateria ou pílula")
                                : Tr(L"Every notch", L"Todos os entalhes");
        case kChoiceMediaStyle:
            return index == kMediaStyleCurrent
                       ? Tr(L"Current", L"Atual")
                   : index == kMediaStylePixel
                       ? Tr(L"Pixel (Android)", L"Pixel (Android)")
                   : index == kMediaStyleOneUi
                       ? Tr(L"One UI (Samsung)", L"One UI (Samsung)")
                   : index == kMediaStyleWindows
                       ? Tr(L"Windows 11", L"Windows 11")
                       : Tr(L"Compact (cover only)",
                            L"Compacto (só a capa)");
        case kChoiceBarAlign:
            return index == 0   ? Tr(L"Automatic", L"Automático")
                   : index == 1 ? Tr(L"Left", L"Esquerda")
                   : index == 2 ? Tr(L"Center", L"Centro")
                                : Tr(L"Right", L"Direita");
        case kChoicePetColor:
            return index == 0   ? Tr(L"Cyan", L"Ciano")
                   : index == 1 ? Tr(L"Blue", L"Azul")
                   : index == 2 ? Tr(L"Violet", L"Violeta")
                   : index == 3 ? Tr(L"Pink", L"Rosa")
                   : index == 4 ? Tr(L"Coral", L"Coral")
                   : index == 5 ? Tr(L"Amber", L"Âmbar")
                   : index == 6 ? Tr(L"Green", L"Verde")
                   : index == 7 ? Tr(L"White", L"Branca")
                   : index == kPetColorAccent
                       ? Tr(L"Windows accent", L"Destaque do Windows")
                       : Tr(L"Customize…", L"Personalizar…");
        case kChoiceTheme:
            return ThemeName(index);
        case kChoiceViceColors:
            return index == 0   ? Tr(L"Sunset", L"Pôr do sol")
                   : index == 1 ? Tr(L"Miami", L"Miami")
                   : index == 2 ? Tr(L"Synthwave", L"Synthwave")
                   : index == 3 ? Tr(L"Toxic", L"Tóxico")
                   : index == 4 ? Tr(L"Inferno", L"Inferno")
                                : Tr(L"Customize…", L"Personalizar…");
        case kChoicePetPersonality:
            return index == 0   ? Tr(L"Calm", L"Calma")
                   : index == 1 ? Tr(L"Normal", L"Normal")
                                : Tr(L"Lively", L"Animada");
        case kChoicePetCarePace:
            return index == 0   ? Tr(L"Calm", L"Calmo")
                   : index == 1 ? Tr(L"Normal", L"Normal")
                                : Tr(L"Attentive", L"Atento");
        case kChoiceToothlessPetColor:
            return index == 0   ? Tr(L"Cyan", L"Ciano")
                   : index == 1 ? Tr(L"Blue", L"Azul")
                   : index == 2 ? Tr(L"Violet", L"Violeta")
                   : index == 3 ? Tr(L"Pink", L"Rosa")
                   : index == 4 ? Tr(L"Coral", L"Coral")
                   : index == 5 ? Tr(L"Amber", L"Âmbar")
                   : index == 6 ? Tr(L"Green", L"Verde")
                   : index == 7 ? Tr(L"White", L"Branca")
                   : index == kPetColorAccent
                       ? Tr(L"Windows accent", L"Destaque do Windows")
                       : Tr(L"Customize…", L"Personalizar…");
        case kChoiceToothlessPetPersonality:
            return index == 0   ? Tr(L"Calm", L"Calma")
                   : index == 1 ? Tr(L"Normal", L"Normal")
                                : Tr(L"Lively", L"Animada");
        case kChoiceToothlessPetCarePace:
            return index == 0   ? Tr(L"Calm", L"Calmo")
                   : index == 1 ? Tr(L"Normal", L"Normal")
                                : Tr(L"Attentive", L"Atento");
        case kChoiceLineClick:
            return index == 0 ? Tr(L"With the mouse", L"Com o mouse")
                              : Tr(L"With a click", L"Com um clique");
        case kChoiceLineFade:
            return index == 0   ? Tr(L"Never", L"Nunca")
                   : index == 1 ? Tr(L"30 s", L"30 s")
                   : index == 2 ? Tr(L"2 min", L"2 min")
                                : Tr(L"10 min", L"10 min");
        case kChoiceHideWhen:
            return index == 0   ? Tr(L"Mouse away", L"Mouse longe")
                   : index == 1 ? Tr(L"Window maximized", L"Janela maximizada")
                                : Tr(L"Window over it", L"Janela por cima");
        case kChoiceNotchOpen:
            return index == 0   ? Tr(L"All", L"Todas")
                   : index == 1 ? Tr(L"Left", L"Esquerda")
                   : index == 2 ? Tr(L"Middle", L"Meio")
                                : Tr(L"Right", L"Direita");
        case kChoiceNotches:
            return index == 0   ? Tr(L"None", L"Nenhum")
                   : index == 1 ? Tr(L"Middle", L"Meio")
                   : index == 2 ? Tr(L"Corners", L"Cantos")
                                : Tr(L"Three", L"Três");
        case kChoiceFolderDrag:
            return index == 0   ? Tr(L"Ask the first time",
                                     L"Perguntar na primeira vez")
                   : index == 1 ? Tr(L"Ask every time", L"Perguntar sempre")
                   : index == 2 ? Tr(L"Copy", L"Copiar")
                                : Tr(L"Move", L"Mover");
        case kChoiceAiPillLimit:
            return index == kAiPillTighter
                       ? Tr(L"Closest to its limit", L"O mais perto do limite")
                   : index == kAiPillSession
                       ? Tr(L"5-hour session", L"Sessão de 5 horas")
                   : index == kAiPillWeek ? Tr(L"Week", L"Semana")
                                          : Tr(L"Both", L"Os dois");
        case kChoiceAiPillShows:
            return index == kAiPillUseOnly ? Tr(L"Use only", L"Só o uso")
                   : index == kAiPillTimeOnly
                       ? Tr(L"Time left only", L"Só o tempo restante")
                       : Tr(L"Use and time left", L"Uso e tempo restante");
        case kChoiceLanguage:
        case kChoiceNotesLanguage: {
            // (Each language by its own name.)
            const int language = id == kChoiceLanguage ? index : index + 1;
            return language == 0   ? Tr(L"Automatic", L"Automático")
                   : language == 1 ? L"English"
                   : language == 2 ? L"Português"
                   : language == 3 ? L"简体中文"
                   : language == 4 ? L"Deutsch"
                   : language == 5 ? L"Español"
                   : language == 6 ? L"Русский"
                   : language == 7 ? L"日本語"
                   : language == 8 ? L"Tiếng Việt"
                   : language == 9 ? L"Français"
                   : language == 10 ? L"Türkçe"
                   : language == 11 ? L"한국어"
                   : language == 12 ? L"Bahasa Indonesia"
                   : language == 13 ? L"Polski"
                   : language == 14 ? L"ไทย"
                                    : L"繁體中文";
        }
        case kChoiceFillColor:
        case kChoiceFillCopyColor:
        case kChoiceFillChargeColor:
        case kChoiceBatteryChargeColor:
            return index == 0 ? Tr(L"Green", L"Verde")
                   : index == 1
                       ? (id == kChoiceBatteryChargeColor
                              ? Tr(L"Like the other icons",
                                   L"Como os outros ícones")
                              : Tr(L"Blue", L"Azul"))
                   : index == 2 ? Tr(L"Windows accent",
                                     L"Destaque do Windows")
                                : Tr(L"Customize…", L"Personalizar…");
        case kChoiceLyricsSize:
            return index == 0   ? Tr(L"Small", L"Pequena")
                   : index == 1 ? Tr(L"Medium", L"Média")
                                : Tr(L"Large", L"Grande");
        case kChoiceLyricsWidth:
            return index == kLyricsWidthFollows
                       ? Tr(L"Follows the line", L"Segue a linha")
                   : index == 1 ? Tr(L"Short", L"Curta")
                   : index == 2 ? Tr(L"Medium", L"Média")
                                : Tr(L"Long", L"Longa");
        case kChoiceLyricsColor:
            return index == 0   ? Tr(L"The text's", L"A do texto")
                   : index == 1 ? Tr(L"Windows accent", L"Destaque do Windows")
                                : Tr(L"Customize…", L"Personalizar…");
        case kChoiceVisualizerColor:
            return index == 0   ? Tr(L"The icons'", L"A dos ícones")
                   : index == 1 ? Tr(L"Windows accent", L"Destaque do Windows")
                   : index == kVisualizerRainbow ? Tr(L"Rainbow", L"Arco-íris")
                   : index == kVisualizerCover ? Tr(L"The cover's", L"A da capa")
                                : Tr(L"Customize…", L"Personalizar…");
        case kChoiceRecycleMinSize: {
            // (Always, or the size: in GB from 1 GB.)
            if (index <= 0 ||
                index >= (int)std::size(kRecycleMinMegabytes)) {
                return Tr(L"Always", L"Sempre");
            }
            const int megabytes = kRecycleMinMegabytes[index];
            return megabytes >= 1024
                       ? std::to_wstring(megabytes / 1024) + L" GB"
                       : std::to_wstring(megabytes) + L" MB";
        }
        case kChoiceFillStyle:
            return index == 0   ? Tr(L"Simple", L"Simples")
                   : index == 1 ? Tr(L"Liquid wave", L"Onda líquida")
                                : Tr(L"Glow and particles",
                                     L"Brilho e partículas");
        case kChoiceSetupStyle:
            return index == 0   ? Tr(L"Island", L"Ilha")
                   : index == 1 ? Tr(L"Fixed", L"Fixa")
                                : Tr(L"Bar", L"Barra");
        case kChoiceSetupItems:
            return index == 0   ? Tr(L"Essential", L"Essencial")
                   : index == 1 ? Tr(L"Everyday", L"Dia a dia")
                   : index == 2 ? Tr(L"Everything", L"Tudo")
                                : Tr(L"Keep as it is", L"Manter como está");
        case kChoiceSetupHide:
            return index == 0 ? Tr(L"Always shown", L"Sempre visível")
                   : index == 1
                       ? Tr(L"A line with the mouse away",
                            L"Uma linha com o mouse longe")
                       : Tr(L"A line while a window is maximized",
                            L"Uma linha com uma janela maximizada");
        case kChoiceSetupTheme:
            return index == 0   ? Tr(L"Like Windows", L"Como o Windows")
                   : index == 1 ? Tr(L"Light", L"Claro")
                                : Tr(L"Dark", L"Escuro");
        default:
            return {};
    }
}

int ChoiceValue(int id) {
    switch (id) {
        case kChoiceAnimationLevel:
            return g_animationChoice.level;
        case kChoiceFrameRate:
            return g_animationChoice.rate;
        case kChoiceBackup:
        case kChoiceColors:
        case kChoiceTranslate:
            return -1;
        case kChoiceDateOrder:
            return g_settings.clockDateOrder;
        case kChoiceClockFormat:
            return g_settings.clockFormat;
        case kChoiceWeatherIcons:
            return g_settings.islandWeatherIcons;
        case kChoiceWeatherUnit:
            return g_settings.weatherUnit;
        case kChoiceIconPack:
            return g_settings.islandIconPack;
        case kChoiceIconFolder:
            return -1;
        case kChoiceIconColors:
            return g_settings.islandIconColors;
        case kChoiceNotchOpen:
            return g_settings.islandNotchOpen;
        case kChoiceHideWhen:
            return g_settings.islandHideWhen;
        case kChoiceTextFont:
            return g_textFont.empty() ? 0 : 1;
        case kChoiceClockFont:
            return g_clockFont.empty() ? 0 : 1;
        case kChoiceBatteryRing:
            return g_settings.islandBatteryRing;
        case kChoiceMediaStyle:
            return g_settings.islandMediaStyle;
        case kChoiceBarAlign:
            return g_settings.islandBarAlign;
        case kChoicePetColor:
            return g_settings.islandPetColor;
        case kChoiceViceColors:
            return g_settings.islandViceColors;
        case kChoiceTheme:
            return g_themeIndex;
        case kChoicePetPersonality:
            return g_settings.islandPetPersonality;
        case kChoicePetCarePace:
            return g_settings.islandPetCarePace;
        case kChoiceToothlessPetColor:
            return g_settings.islandToothlessPetColor;
        case kChoiceToothlessPetPersonality:
            return g_settings.islandToothlessPetPersonality;
        case kChoiceToothlessPetCarePace:
            return g_settings.islandToothlessPetCarePace;
        case kChoiceLineClick:
            return g_settings.islandLineClick;
        case kChoiceLineFade:
            return g_settings.islandLineFade;
        case kChoiceBarSide:
            return g_settings.islandBarSide;
        case kChoiceBarInnerCorners:
            return g_settings.islandBarInnerCorners;
        case kChoiceBannerSize:
            return g_settings.islandBannerSize;
        case kChoiceBannerTime:
            return g_settings.islandBannerTime;
        case kChoiceShelfLimit:
            return g_settings.islandShelfLimit;
        case kChoiceEyeTheme:
            return g_settings.islandEyeTheme;
        case kChoiceEyeShape:
            return g_settings.islandEyeShape;
        case kChoiceToothlessEyeTheme:
            return g_settings.islandToothlessEyeTheme;
        case kChoiceToothlessBody:
            return g_settings.islandToothlessBody;
        case kChoiceAiPillLimit:
            return g_settings.islandAiPillLimit;
        case kChoiceAiPillShows:
            return g_settings.islandAiPillShows;
        case kChoiceBrightnessStep:
            return g_settings.islandBrightnessStep;
        case kChoiceBannerWidth:
            return g_settings.islandBannerWidth;
        case kChoiceBannerCorners:
            return g_settings.islandBannerCorners;
        case kChoiceBannerPlace:
            return g_settings.islandBannerPlace;
        case kChoiceTrayStyle:
            return g_settings.islandTrayStyle;
        case kChoiceWallpaper:
            return g_settings.wallpaperTransition;
        case kChoiceNotches:
            return g_settings.islandReserve ? g_settings.islandNotches
                                            : g_settings.islandPillNotches;
        case kChoiceFolderDrag:
            return (int)(std::find(std::begin(kFolderDragShown),
                                   std::end(kFolderDragShown),
                                   g_settings.islandFolderDrag) -
                         std::begin(kFolderDragShown));
        case kChoiceLanguage:
            return g_textLanguage;
        case kChoiceNotesLanguage:
            return g_notesLanguage >= 0 ? g_notesLanguage
                                        : (int)IslandTextLanguage();
        case kChoiceFillColor:
            return g_settings.islandFillColor;
        case kChoiceFillCopyColor:
            return g_settings.islandFillCopyColor;
        case kChoiceFillChargeColor:
            return g_settings.islandFillChargeColor;
        case kChoiceBatteryChargeColor:
            return g_settings.islandBatteryChargeColor;
        case kChoiceFillStyle:
            return g_settings.islandFillStyle;
        case kChoiceLyricsSize:
            return g_settings.islandLyricsSize;
        case kChoiceLyricsWidth:
            return g_settings.islandLyricsWidth;
        case kChoiceLyricsColor:
            return g_settings.islandLyricsColor;
        case kChoiceVisualizerColor:
            return g_settings.islandVisualizerColor;
        case kChoiceRecycleMinSize:
            return g_settings.islandRecycleMinSize;
        case kChoiceSetupStyle:
            return StyleSegmentStyle(GetIslandPref(IslandPref::Bar));
        case kChoiceSetupItems:
            return SetupItemSet();
        case kChoiceSetupHide:
            // (Hiding while a window is over it: none of these.)
            return !g_settings.islandAutoHide ? 0
                   : g_settings.islandHideWhen == 0 ||
                           ChoiceCount(kChoiceSetupHide) < 3
                       ? 1
                   : g_settings.islandHideWhen == 1 ? 2
                                                    : -1;
        case kChoiceSetupTheme:
            return g_themeIndex == (int)ThemeId::Auto    ? 0
                   : g_themeIndex == (int)ThemeId::Light ? 1
                   : g_themeIndex == (int)ThemeId::Black ? 2
                                                         : -1;
        default:
            return -1;
    }
}

// Whether something opens the media panel (What's playing or the cover
// and title on the pill): its style and size wait for one of them.
bool MediaPanelCanOpen();

// Dimmed (and not pressable): the level without animations, the date's
// order without the date or the year, the icons that aren't pinned without
// the tray, the wallpaper's transition without it, the notches without the
// Fixed style, and the fill's color without a fill.
bool ChoiceDisabled(int id) {
    switch (id) {
        case kChoiceAnimationLevel:
            return !g_animationChoice.on;
        case kChoiceFrameRate:
        case kChoiceBackup:
        case kChoiceColors:
        case kChoiceTranslate:
        case kChoiceLineClick:
        case kChoiceClockFormat:
        case kChoiceLanguage:
        case kChoiceNotesLanguage:
        case kChoiceBrightnessStep:
        case kChoiceIconPack:
        case kChoiceTextFont:
        case kChoiceClockFont:
        case kChoiceSetupStyle:
        case kChoiceSetupItems:
        case kChoiceSetupTheme:
        case kChoiceTheme:
            return false;
        case kChoiceIconFolder:
            return g_settings.islandIconPack != kIconPackFolder;
        case kChoiceDateOrder:
            return !g_settings.clockDate && !g_settings.clockYear;
        case kChoiceWeatherUnit:
        case kChoiceWeatherIcons:
            return !g_settings.islandWeather;
        case kChoiceIconColors:
            return !IconColorsMatter();
        case kChoiceTrayStyle:
            return !g_settings.islandTray;
        case kChoiceWallpaper:
            return !g_settings.islandWallpaper;
        case kChoiceNotchOpen:
            return NotchCountWanted() == 0;
        case kChoiceHideWhen:
            return !g_settings.islandAutoHide ||
                   (g_settings.islandBar
                        ? !g_settings.islandBarAutoHide
                        : g_settings.islandReserve || NotchCountWanted() > 0);
        case kChoiceNotches:
        case kChoiceLineFade:
        case kChoiceSetupHide:
            return g_settings.islandBar;
        case kChoiceBatteryRing:
            return g_settings.islandBar || BatteryPercentNow() < 0;
        case kChoiceBarAlign:
            return !g_settings.islandBar ||
                   (g_settings.islandClockCenter &&
                    (g_settings.islandBarCorners ||
                     g_settings.islandBarFixedSides)) ||
                   (!g_settings.islandClockCenter &&
                    g_settings.islandBarCorners &&
                    OrderHasSeparator(g_pillOrder)) ||
                   BarHasThreeParts(g_pillOrder, g_settings.islandBarCorners);
        case kChoicePetColor:
        case kChoicePetPersonality:
            return !g_settings.islandPet;
        case kChoiceToothlessPetColor:
        case kChoiceToothlessPetPersonality:
            return !g_settings.islandToothlessPet;
        case kChoiceViceColors:
            return !ViceThemeOn();
        case kChoicePetCarePace:
            return !g_settings.islandPet || !g_settings.islandPetCare;
        case kChoiceToothlessPetCarePace:
            return !g_settings.islandToothlessPet || !g_settings.islandToothlessPetCare;
        case kChoiceBarSide:
            return !g_settings.islandBar;
        // (Not drawn over the Liquid Glass, nor on a bar always see-through:
        // see the inner corners in RenderBar.)
        case kChoiceBarInnerCorners:
            return !g_settings.islandBar || LiquidGlassOn() ||
                   (g_settings.islandBarClear &&
                    !g_settings.islandLiquidGlass &&
                    !g_settings.islandBarClearDesktop);
        case kChoiceBannerSize:
        case kChoiceBannerWidth:
        case kChoiceBannerCorners:
        case kChoiceBannerPlace:
        case kChoiceBannerTime:
            return !g_bannerEnabled;
        case kChoiceShelfLimit:
            return !g_settings.islandShelf;
        case kChoiceEyeTheme:
        case kChoiceEyeShape:
            return !g_settings.islandEyes;
        case kChoiceToothlessEyeTheme:
        case kChoiceToothlessBody:
            return !g_settings.islandToothlessEyes &&
                   !g_settings.islandToothlessPet;
        case kChoiceAiPillLimit:
        case kChoiceAiPillShows:
            return !g_settings.islandAiUsage;
        case kChoiceFolderDrag:
            return !g_settings.islandFolders;
        case kChoiceFillColor:
        case kChoiceFillCopyColor:
            return !g_settings.islandDownloadFill;
        case kChoiceFillChargeColor:
            return !g_settings.islandChargeFill;
        case kChoiceBatteryChargeColor:
            return !g_settings.islandBattery;
        case kChoiceFillStyle:
            return !g_settings.islandDownloadFill &&
                   !g_settings.islandChargeFill;
        case kChoiceLyricsSize:
        case kChoiceLyricsColor:
        case kChoiceLyricsWidth:
            return !g_settings.islandLyrics;
        case kChoiceVisualizerColor:
            return !g_settings.islandVisualizer;
        case kChoiceMediaStyle:
            return !MediaPanelCanOpen();
        case kChoiceRecycleMinSize:
            return !g_settings.islandRecycleBin;
        default:
            return true;
    }
}

// Whether `text` has every word of `query` in it, ignoring case and accents
// (so "notificacoes" finds "Notificações").
bool MatchesSearch(const std::wstring& text, const std::wstring& query) {
    size_t at = 0;
    while (at < query.size()) {
        if (query[at] == L' ') {
            at++;
            continue;
        }
        size_t end = query.find(L' ', at);
        if (end == std::wstring::npos) {
            end = query.size();
        }
        if (FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
                            FIND_FROMSTART | LINGUISTIC_IGNORECASE |
                                LINGUISTIC_IGNOREDIACRITIC,
                            text.c_str(), (int)text.size(), query.c_str() + at,
                            (int)(end - at), nullptr, nullptr, nullptr,
                            0) < 0) {
            return false;
        }
        at = end;
    }
    return true;
}

int GetIslandPref(IslandPref pref);
void SetIslandPref(IslandPref pref, int value);
void SetIslandPrefValue(IslandPref pref, int value);

// The question about files dragged out (see FolderDragAsks) of the shelf and
// of the folders' panel: its parts, a button's choice kept, and the box.
constexpr int kAskCopy = 1;
constexpr int kAskMove = 2;
constexpr int kAskRemember = 3;

// The part of the question at `pt` (0: none).
int CopyMoveAskHit(POINT pt,
                   const D2D1_RECT_F& copy,
                   const D2D1_RECT_F& move,
                   const D2D1_RECT_F& remember) {
    return PointInRect(pt, copy)       ? kAskCopy
           : PointInRect(pt, move)     ? kAskMove
           : PointInRect(pt, remember) ? kAskRemember
                                       : 0;
}

// A button of the question clicked (kAskCopy or kAskMove): its choice kept in
// the island's settings if "Remember my choice" is ticked, otherwise for the
// next drag only (`dragOnce`).
void ApplyCopyMoveChoice(int ask, bool remember, int* dragOnce) {
    const int choice = ask == kAskCopy ? 1 : 2;
    if (remember) {
        SetIslandPref(IslandPref::FolderDrag, choice);
    } else {
        *dragOnce = choice;
    }
}

// "Remember my choice": a box, ticked or not, and its words (`lit`: under the
// mouse), in `rect`.
void DrawRememberChoice(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        const D2D1_RECT_F& rect,
                        bool ticked,
                        bool lit,
                        float s,
                        IDWriteTextFormat* glyphFormat,
                        IDWriteTextFormat* textFormat) {
    const float box = std::round(14 * s);
    const float middle = (rect.top + rect.bottom) / 2;
    const D2D1_RECT_F tick{rect.left + std::round(10 * s), middle - box / 2,
                           rect.left + std::round(10 * s) + box,
                           middle + box / 2};
    brush->SetColor(ticked ? Accent(1) : Fg(0.5f));
    if (ticked) {
        target->FillRoundedRectangle({tick, 3 * s, 3 * s}, brush);
        const WCHAR check = 0xE73E;
        brush->SetColor(AccentInk(1));
        DrawGlyph(target, &check, 1, glyphFormat, tick, brush);
    } else {
        target->DrawRoundedRectangle({tick, 3 * s, 3 * s}, brush,
                                     std::max(1.0f, s));
    }
    PCWSTR remember =
        Tr(L"Remember my choice (it's in the island's settings)",
           L"Lembrar minha escolha (fica nas configurações da ilha)");
    brush->SetColor(Fg(lit ? 0.95f : 0.75f));
    target->DrawText(remember, (UINT32)wcslen(remember), textFormat,
                     {tick.right + std::round(8 * s), rect.top, rect.right,
                      rect.bottom},
                     brush);
}
// An option's value put in its field only (see kPrefFields).
bool PutPrefField(IslandPref pref, int value);
// The island starts again a moment later (its windows made anew).
void RestartIslandSoon();
void SetTextLanguage(int choice);
void SetIconFolder(std::wstring folder);
void SetUiFont(int which, std::wstring family);
void SetPetName(std::wstring name);
void SetToothlessPetName(std::wstring name);
void SetIconFile(WCHAR glyph, const std::wstring& path);
void SetIconColor(WCHAR glyph, int color);
// A custom color chosen (see CustomColor): kept, and the custom colors
// shown.
void SetCustomColor(int color, int value);
// The island's sliders' values (0 size, 1 room from the edges, 2 animation
// speed, 3 tray icons, 4 the backgrounds' opacity, 5 the auto-hide's delay,
// 6 the notches' curves, 7 the icons' size, 8 the minimized line's
// opacity, 9 the strip that brings it back, 10 the panels' size, 11 the
// playing title's width, 12 the pill's height, 13 its corners, 14 the room at
// its ends, 15 the edge around, 16 the glass's blur, 17 the tray grid's
// columns, 18 the visualizer's sensitivity, 19 the texts' size).
constexpr int kIslandSliderCount = 64;
// (An improvement's slider, see m35lib.add_slider.)
constexpr int kSliderPetRoom = 30;
// Faísca's place on the hidden island (islandPetLineShift, px).
constexpr int kSliderPetLineShift = 31;
// The media sliders: the pill's media buttons' size and the media
// panel's (%, see kMediaBigMin).
constexpr int kSliderMediaButtons = 23;
constexpr int kSliderMediaPanel = 24;
// Faísca's busy limit (islandPetBusyLimit, %).
constexpr int kSliderPetBusy = 25;
// Faísca's size (islandPetSize, %).
constexpr int kSliderPetSize = 27;
// Vice's neon: its speed and strength (islandViceSpeed, islandViceStrength,
// %).
constexpr int kSliderViceSpeed = 28;
constexpr int kSliderViceStrength = 29;
// Faísca's volume (islandPetSoundVolume, %).
constexpr int kSliderPetSoundVolume = 26;
// Toothless' pet's sliders (duplicates of Faísca's sliders).
constexpr int kSliderToothlessPetRoom = 32;
// Toothless' pet's place on the hidden island (islandToothlessPetLineShift, px).
constexpr int kSliderToothlessPetLineShift = 33;
// Toothless' pet's busy limit (islandToothlessPetBusyLimit, %).
constexpr int kSliderToothlessPetBusy = 34;
// Toothless' pet's size (islandToothlessPetSize, %).
constexpr int kSliderToothlessPetSize = 35;
// Toothless' pet's volume (islandToothlessPetSoundVolume, %).
constexpr int kSliderToothlessPetSoundVolume = 36;
int IslandSliderValue(int slider);

// How many tray icons the open list shows before it scrolls (see
// Island::m_trayScroll), chosen in the island's settings.
constexpr int kTrayListMin = 4;
constexpr int kTrayListMax = 40;
constexpr int kTrayListDefault = 12;
constexpr int kTrayListStep = 1;
int g_trayListIcons = kTrayListDefault;

void LoadTrayListSetting() {
    int value = Wh_GetIntValue(L"trayListIsland", 0);
    if (value <= 0) {
        // Up to 1.0 it was a Windhawk setting: its value, if Windhawk still
        // has it, is kept as the island's once.
        value = Wh_GetIntSetting(L"trayListIcons");
        value = value > 0 ? value : kTrayListDefault;
        Wh_SetIntValue(L"trayListIsland", value);
    }
    g_trayListIcons = std::clamp(value, kTrayListMin, kTrayListMax);
}

// The look's numbers chosen with the island's sliders: where each is kept
// and lives, its slider (its range and default: kIslandSliders) and what
// follows a change. In the order a profile keeps them (see CaptureProfile).
// (Faísca's and Vice's sliders are options, see SetIslandSlider; the
// animations' speed is SetAnimationChoice's.)
enum class LookEffect {
    // Every island laid out again (once at the end, putting a profile back).
    Redraw,
    // Nothing: read where it's used.
    None,
    // The open panels at their new size once the slider is let go (not
    // under the mouse while it moves), even if it's back where it was.
    Panels,
};
struct LookNumber {
    PCWSTR key;
    int* value;
    int slider;
    LookEffect effect = LookEffect::Redraw;
};
constexpr LookNumber kLookNumbers[] = {
    {L"islandSize", &g_settings.islandSize, 0},
    {L"islandGap", &g_settings.islandGap, 1},
    {L"islandOpacity", &g_islandOpacity, 4},
    {L"islandAutoHideDelay", &g_settings.islandAutoHideDelay,
     5, LookEffect::None},
    {L"islandNotchCurve", &g_settings.islandNotchCurve, 6},
    {L"islandIconSize", &g_settings.islandIconSize, 7},
    {L"islandLineOpacity", &g_settings.islandLineOpacity, 8},
    {L"islandActivationWidth", &g_settings.islandActivationWidth, 9},
    {L"islandPanelSize", &g_settings.islandPanelSize, 10, LookEffect::Panels},
    {L"islandMediaTitleLimit", &g_settings.islandMediaTitleLimit, 11},
    {L"islandMediaButtonsSize", &g_settings.islandMediaButtonsSize,
     kSliderMediaButtons},
    {L"islandMediaPanelSize", &g_settings.islandMediaPanelSize,
     kSliderMediaPanel, LookEffect::Panels},
    {L"islandPillHeight", &g_settings.islandPillHeight, 12},
    {L"islandPillCorners", &g_settings.islandPillCorners, 13},
    {L"islandPillEnds", &g_settings.islandPillEnds, 14},
    {L"islandEdge", &g_settings.islandEdge, 15},
    {L"islandGlassBlur", &g_settings.islandGlassBlur, 16},
    {L"islandTrayColumns", &g_settings.islandTrayColumns, 17},
    {L"islandVizSensitivity", &g_settings.islandVizSensitivity, 18},
    {L"islandVizHeight", &g_settings.islandVizHeight, 20},
    {L"islandVizWidth", &g_settings.islandVizWidth, 21},
    {L"islandVizSpacing", &g_settings.islandVizSpacing, 22},
    {L"islandTextSize", &g_settings.islandTextSize, 19},
    // (A profile keeps it after the custom colors.)
    {L"trayListIsland", &g_trayListIcons, 3},
};

// The media buttons on the pill (the setting, switched in the media panel).
std::atomic<bool> g_mediaButtonsInPill{false};
// What's playing on the pill: its cover and its title, instead of the note.
std::atomic<bool> g_mediaTitleInPill{false};

bool MediaPanelCanOpen() {
    return g_settings.islandMedia || g_mediaTitleInPill;
}

// The clock's parts shown for all apps (bits as IslandPlace::clock).
int GlobalClockParts();
// The per-app settings' chips (each app's taking kAppChipStride): its
// groups of icons, what's playing's buttons and its cover and title, the
// clock's parts, and its room from the edges and size (each its row, its
// slider, and a button back to the one for all apps).
constexpr int kMediaChipFirst = 66;
constexpr int kClockChipFirst = 68;
constexpr int kClockParts = 4;
// After the clock's parts: the clock kept in the middle.
constexpr int kClockCenterChip = kClockChipFirst + kClockParts;
constexpr int kStepChipFirst = 74;
constexpr int kAppChipStride = 82;
