#pragma once
void ControlPanel::DrawSlider(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              const D2D1_RECT_F& rect,
                              float level,
                              WCHAR glyph,
                              bool hoverIcon) {
    if (GlassLightOn()) {
        DrawThinSlider(target, brush, rect, level, glyph, hoverIcon);
        return;
    }
    const float radius = (rect.bottom - rect.top) / 2;
    brush->SetColor(Fg(0.16f));
    target->FillRoundedRectangle({rect, radius, radius}, brush);
    const float knob = radius * 2;
    const float fillRight =
        rect.left + knob + (rect.right - rect.left - knob) *
                               std::clamp(level, 0.0f, 1.0f);
    brush->SetColor(Fg(0.92f));
    target->FillRoundedRectangle(
        {{rect.left, rect.top, fillRight, rect.bottom}, radius, radius}, brush);
    brush->SetColor(D2D1::ColorF(1, 1, 1, 1));
    target->FillEllipse(
        {{fillRight - radius, rect.top + radius}, radius - 1, radius - 1},
        brush);
    if (glyph) {
        brush->SetColor(Bg(hoverIcon ? 0.95f : 0.7f));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {rect.left, rect.top, rect.left + knob * 1.2f,
                   rect.bottom},
                  brush);
    }
}

void ControlPanel::DrawThinSlider(ID2D1RenderTarget* target,
                                  ID2D1SolidColorBrush* brush,
                                  const D2D1_RECT_F& rect,
                                  float level,
                                  WCHAR glyph,
                                  bool hoverIcon) {
    const float h = rect.bottom - rect.top;
    const bool icons = glyph != 0;
    level = std::clamp(level, 0.0f, 1.0f);
    const SliderSpan span = SliderTrack(rect, icons);
    const float middle = (rect.top + rect.bottom) / 2;
    const float thick = std::max(4.0f, std::round(h * 0.22f));
    const float r = thick / 2;
    // The line, and how far it's filled (white; dark on light glass).
    brush->SetColor(Fg(0.2f));
    target->FillRoundedRectangle(
        {{span.from, middle - r, span.to, middle + r}, r, r}, brush);
    const float fillRight = span.from + (span.to - span.from) * level;
    if (level > 0.001f) {
        const D2D1_COLOR_F fg = Fg(1);
        brush->SetColor(fg.r + fg.g + fg.b < 1.5f
                            ? Fg(0.85f)
                            : D2D1::ColorF(1, 1, 1, 0.96f));
        target->FillRoundedRectangle(
            {{span.from, middle - r, std::max(fillRight, span.from + thick),
              middle + r},
             r,
             r},
            brush);
    }
    if (!icons) {
        return;
    }
    // When its level last changed (each slider known by its panel and its
    // place).
    struct Seen {
        const void* panel;
        long top;
        float level;
        double changedAt;
    };
    static std::vector<Seen> seen;
    const long top = std::lround(rect.top);
    const double now = NowSeconds();
    Seen* mine = nullptr;
    for (auto& entry : seen) {
        if (entry.panel == this && entry.top == top) {
            mine = &entry;
        }
    }
    if (!mine) {
        if (seen.size() > 32) {
            seen.clear();
        }
        seen.push_back({this, top, level, -10});
        mine = &seen.back();
    } else if (std::fabs(mine->level - level) > 0.001f) {
        mine->level = level;
        mine->changedAt = now;
        g_sliderPulseUntil = now + 0.6;
        StartIslandAnimation();
    }
    const float pulse = (float)std::exp(-(now - mine->changedAt) * 7);
    const bool sun = glyph == kGlyphBrightness;
    D2D1_MATRIX_3X2_F base;
    target->GetTransform(&base);
    const D2D1::Matrix3x2F& baseMatrix =
        *D2D1::Matrix3x2F::ReinterpretBaseType(&base);
    auto drawIcon = [&](WCHAR icon, const D2D1_RECT_F& place, float scale,
                        float turn, D2D1_COLOR_F color) {
        const D2D1_POINT_2F center{(place.left + place.right) / 2, middle};
        target->SetTransform(D2D1::Matrix3x2F::Rotation(turn, center) *
                             D2D1::Matrix3x2F::Scale(scale, scale, center) *
                             baseMatrix);
        brush->SetColor(color);
        DrawGlyph(target, &icon, 1, m_iconFormat.get(), place, brush);
        target->SetTransform(base);
    };
    // In front: smaller when low, growing with the level.
    drawIcon(glyph, {rect.left, rect.top, rect.left + h * 1.25f, rect.bottom},
             (0.8f + 0.22f * level) * (1 + 0.16f * pulse), sun ? level * 90 : 0,
             Fg(hoverIcon ? 0.98f : 0.85f));
    // At the end: the most it goes (lit as the level nears it).
    drawIcon(sun ? kGlyphBrightness : VolumeGlyphFor(1, false),
             {rect.right - h * 1.25f, rect.top, rect.right, rect.bottom},
             1.12f * (1 + 0.08f * pulse * level), 0, Fg(0.4f + 0.5f * level));
}

winrt::com_ptr<IDWriteTextLayout> ControlPanel::StatusLayout(
    const std::wstring& status,
    float width) const {
    winrt::com_ptr<IDWriteTextLayout> layout;
    if (!m_linkFormat ||
        FAILED(m_dwrite->CreateTextLayout(status.c_str(), (UINT32)status.size(),
                                          m_linkFormat.get(), width, 10000,
                                          layout.put()))) {
        return nullptr;
    }
    layout->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
    layout->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    return layout;
}

void ControlPanel::DrawStatus(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush) {
    const std::wstring status = StatusText();
    if (status.empty()) {
        return;
    }
    auto layout = StatusLayout(status, m_status.right - m_status.left);
    DWRITE_TEXT_METRICS metrics{};
    if (!layout || FAILED(layout->GetMetrics(&metrics))) {
        return;
    }
    // (The line that opens the location's page: a link.)
    if (m_hover.part == Part::WifiLocation) {
        layout->SetUnderline(true, {0, (UINT32)status.size()});
    }
    brush->SetColor(m_view == View::Wifi && m_wifiRefused &&
                            m_wifiStatus.empty()
                        ? AccentInk(1)
                        : Fg(0.55f));
    target->DrawTextLayout(
        {m_status.left,
         (m_status.top + m_status.bottom - metrics.height) / 2},
        layout.get(), brush);
}

void ControlPanel::DrawHeader(ID2D1RenderTarget* target,
                              ID2D1SolidColorBrush* brush,
                              PCWSTR title,
                              int toggle) {
    const bool back = ShowsBack();
    if (const float lit =
            back ? Hover(m_back, m_hover.part == Part::Back) : 0.0f;
        lit > 0.01f) {
        const float inset = std::round(6 * m_scale);
        const D2D1_RECT_F back{m_back.left + inset, m_back.top + inset,
                               m_back.right - inset, m_back.bottom - inset};
        const float radius = (back.bottom - back.top) / 2;
        brush->SetColor(Fg(0.14f * lit));
        GlassFill(target, {back, radius, radius}, brush);
    }
    brush->SetColor(Fg(0.95f));
    if (back) {
        DrawGlyph(target, &kGlyphBack, 1, m_iconFormat.get(), m_back, brush);
    }
    const float titleRight = toggle >= 0
                                 ? m_toggle.left - std::round(8 * m_scale)
                                 : (float)m_size.cx - m_back.left;
    target->DrawText(title, (UINT32)wcslen(title), m_sectionFormat.get(),
                     {back ? m_back.right + std::round(4 * m_scale)
                           : m_back.left + std::round(6 * m_scale),
                      m_back.top, titleRight, m_back.bottom},
                     brush);
    if (toggle >= 0) {
        DrawToggle(target, brush, m_toggle,
                   KnobFor(1000 + (int)m_view, toggle == 1));
    }
}

void ControlPanel::DrawWifi(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawHeader(target, brush, L"Wi-Fi", m_wifiRadio);
    const float icon = std::round(36 * s);
    // The network cable: connected (and its speed) or not.
    if (m_wiredRow.bottom > m_wiredRow.top) {
        const D2D1_RECT_F& row = m_wiredRow;
        DrawRowBack(target, brush, row, 0, m_wired.connected);
        const WCHAR glyph = 0xE839;
        brush->SetColor(m_wired.connected ? Accent(1) : Fg(0.6f));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        std::wstring text = Tr(L"Network cable", L"Cabo de rede");
        if (!m_wired.connected) {
            text += L" \u00B7 ";
            text += Tr(L"not connected", L"desconectado");
        } else if (m_wired.speed) {
            const double megabits = m_wired.speed / 1e6;
            WCHAR speed[32];
            if (megabits >= 1000) {
                swprintf_s(speed, L" \u00B7 %g Gbps", megabits / 1000);
            } else {
                swprintf_s(speed, L" \u00B7 %g Mbps", megabits);
            }
            text += std::wstring(L" \u00B7 ") +
                    Tr(L"Connected", L"Conectado") + speed;
        }
        brush->SetColor(Fg(m_wired.connected ? 0.95f : 0.6f));
        target->DrawText(text.c_str(), (UINT32)text.size(),
                         m_subtitleFormat.get(),
                         {row.left + icon, row.top, row.right, row.bottom},
                         brush);
    }
    for (size_t i = 0; i < m_networks.size() && i < m_rows.size(); i++) {
        const WifiNetwork& network = m_networks[i];
        const D2D1_RECT_F& row = m_rows[i];
        const bool hover =
            (m_hover.part == Part::WifiRow ||
             m_hover.part == Part::Disconnect || m_hover.part == Part::Forget ||
             m_hover.part == Part::WifiConnect) &&
            m_hover.index == (int)i;
        const float lit = Hover(row, hover);
        DrawRowBack(target, brush, row, lit, network.connected);
        // The signal, blue when connected.
        const WCHAR glyph = kGlyphWifi[std::clamp(network.signal / 25, 0, 3)];
        brush->SetColor(network.connected ? Accent(1) : Fg(0.95f));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        // Its buttons: the connected one's always, the others' under the
        // mouse (and "Forget it?" while it waits for its second click).
        float right = row.right - icon;
        for (const auto& button : m_rowButtons) {
            if (button.row != i || !RowButtonShown(button, hover)) {
                continue;
            }
            right = std::min(right, button.rect.left - std::round(6 * s));
            const bool armed = button.part == Part::Forget &&
                               network.profile == m_forgetProfile;
            const float buttonLit =
                Hover(HoverKey(4006, (long long)i * 8 + (int)button.part),
                      m_hover.part == button.part && m_hover.index == (int)i);
            const float radius = (button.rect.bottom - button.rect.top) / 2;
            brush->SetColor(armed ? D2D1::ColorF(0.86f, 0.2f, 0.18f,
                                                 0.85f + 0.15f * buttonLit)
                            : button.part == Part::WifiConnect
                                ? AccentLit(0.9f, buttonLit)
                                : Fg(0.1f + 0.08f * buttonLit));
            target->FillRoundedRectangle({button.rect, radius, radius}, brush);
            PCWSTR label =
                button.part == Part::Forget
                    ? (armed ? Tr(L"Forget it?", L"Esquecer mesmo?")
                             : Tr(L"Forget", L"Esquecer"))
                : button.part == Part::Disconnect
                    ? Tr(L"Disconnect", L"Desconectar")
                    : Tr(L"Connect", L"Conectar");
            brush->SetColor(armed ? D2D1::ColorF(1, 1, 1, 1)
                            : button.part == Part::WifiConnect ? AccentInk(1)
                                                               : Fg(0.9f));
            // (m_smallFormat is centered.)
            target->DrawText(label, (UINT32)wcslen(label), m_smallFormat.get(),
                             button.rect, brush);
        }
        brush->SetColor(Fg(0.95f));
        target->DrawText(network.name.c_str(), (UINT32)network.name.size(),
                         m_subtitleFormat.get(),
                         {row.left + icon, row.top, right, row.bottom}, brush);
        if (right >= row.right - icon && network.secure &&
            network.profile.empty()) {
            brush->SetColor(Fg(0.5f));
            DrawGlyph(target, &kGlyphLock, 1, m_iconFormat.get(),
                      {row.right - icon, row.top, row.right,
                       row.bottom},
                      brush);
        }
    }
    DrawStatus(target, brush);
    if (m_hotspot >= 0 && m_hotspotRow.bottom > m_hotspotRow.top) {
        DrawRowToggle(target, brush, m_hotspotRow, kGlyphHotspot,
                      Tr(L"Mobile hotspot", L"Hotspot móvel"), m_hotspot == 1,
                      m_hover.part == Part::HotspotToggle);
    }
    if (m_airplane >= 0 && m_airplaneRow.bottom > m_airplaneRow.top) {
        DrawRowToggle(target, brush, m_airplaneRow, kGlyphAirplane,
                      Tr(L"Airplane mode", L"Modo avião"), m_airplane == 1,
                      m_hover.part == Part::AirplaneToggle);
    }
}

// A network's button: Disconnect always (on the connected one), the others
// with the mouse on their row, and "Forget it?" while it waits.
bool ControlPanel::RowButtonShown(const RowButton& button,
                                  bool overRow) const {
    if (overRow) {
        return true;
    }
    const WifiNetwork& network = m_networks[button.row];
    return (button.part == Part::Disconnect && network.connected) ||
           (button.part == Part::Forget && !network.profile.empty() &&
            network.profile == m_forgetProfile);
}

// A row with an icon, a name and a switch on the right.
void ControlPanel::DrawRowToggle(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush,
                                 const D2D1_RECT_F& row,
                                 WCHAR glyph,
                                 PCWSTR name,
                                 bool on,
                                 bool hover,
                                 bool toggle) {
    const float s = m_scale;
    DrawLitBack(target, brush, row, std::round(10 * s), Hover(row, hover));
    const float icon = std::round(36 * s);
    brush->SetColor(Fg(0.95f));
    DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
              {row.left, row.top, row.left + icon, row.bottom}, brush);
    // The switch (or the button's arrow) at the end.
    const float toggleWidth = std::round(36 * s);
    const float toggleHeight = std::round(20 * s);
    const D2D1_RECT_F area{
        row.right - std::round(8 * s) - toggleWidth,
        std::round((row.top + row.bottom - toggleHeight) / 2),
        row.right - std::round(8 * s),
        std::round((row.top + row.bottom - toggleHeight) / 2) + toggleHeight};
    brush->SetColor(Fg(0.95f));
    target->DrawText(name, (UINT32)wcslen(name), m_subtitleFormat.get(),
                     {row.left + icon, row.top, area.left - std::round(8 * s),
                      row.bottom},
                     brush);
    if (toggle) {
        DrawToggle(target, brush, area, KnobFor(2000 + glyph, on));
    } else {
        // A button: an arrow saying it opens.
        const WCHAR open = 0xE8A7;
        brush->SetColor(Fg(0.5f));
        DrawGlyph(target, &open, 1, m_smallIconFormat.get(), area, brush);
    }
}

void ControlPanel::DrawProject(ID2D1RenderTarget* target,
                               ID2D1SolidColorBrush* brush) {
    const float s = m_scale;
    DrawHeader(target, brush, Tr(L"Project", L"Projetar"));
    static const int kModes[] = {
        DISPLAYCONFIG_TOPOLOGY_INTERNAL, DISPLAYCONFIG_TOPOLOGY_CLONE,
        DISPLAYCONFIG_TOPOLOGY_EXTEND, DISPLAYCONFIG_TOPOLOGY_EXTERNAL};
    const PCWSTR names[] = {
        Tr(L"PC screen only", L"Somente tela do PC"),
        Tr(L"Duplicate", L"Duplicar"), Tr(L"Extend", L"Estender"),
        Tr(L"Second screen only", L"Somente segunda tela")};
    const float icon = std::round(36 * s);
    for (size_t i = 0; i < 4 && i < m_rows.size(); i++) {
        const D2D1_RECT_F& row = m_rows[i];
        const bool hover =
            m_hover.part == Part::ProjectRow && m_hover.index == (int)i;
        const bool current = m_displayMode == kModes[i];
        const float lit = Hover(row, hover);
        DrawRowBack(target, brush, row, lit, current);
        brush->SetColor(Fg(0.95f));
        DrawGlyph(target, &kGlyphProject, 1, m_iconFormat.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        target->DrawText(names[i], (UINT32)wcslen(names[i]),
                         m_subtitleFormat.get(),
                         {row.left + icon, row.top, row.right - icon,
                          row.bottom},
                         brush);
        if (current) {
            DrawRowCheck(target, brush, row);
        }
    }
}

// A theme's color, for its swatch.
D2D1_COLOR_F ThemeSwatchColor(int index) {
    switch ((ThemeId)index) {
        case ThemeId::Graphite:
            return D2D1::ColorF(0.17f, 0.17f, 0.19f, 1);
        case ThemeId::Light:
            return D2D1::ColorF(0.96f, 0.96f, 0.97f, 1);
        case ThemeId::Accent: {
            DWORD color = 0;
            BOOL opaque = FALSE;
            if (SUCCEEDED(DwmGetColorizationColor(&color, &opaque))) {
                return D2D1::ColorF(((color >> 16) & 0xFF) / 255.0f * 0.55f,
                                    ((color >> 8) & 0xFF) / 255.0f * 0.55f,
                                    (color & 0xFF) / 255.0f * 0.55f, 1);
            }
            return D2D1::ColorF(0.1f, 0.25f, 0.45f, 1);
        }
        case ThemeId::Glass:
            return D2D1::ColorF(0.19f, 0.19f, 0.21f, 0.6f);
        case ThemeId::Vice:
            return D2D1::ColorF(0.09f, 0.08f, 0.13f, 1);
        case ThemeId::AutoInverted:
            return ThemeSwatchColor((int)ThemeId::Light);
        case ThemeId::Custom: {
            float parts[3];
            CustomColorParts(g_customColors[kColorBackground], parts);
            return D2D1::ColorF(parts[0], parts[1], parts[2], 1);
        }
        default:
            return D2D1::ColorF(0, 0, 0, 1);
    }
}

PCWSTR ThemeName(int index) {
    switch ((ThemeId)index) {
        case ThemeId::Graphite:
            return Tr(L"Graphite", L"Grafite");
        case ThemeId::Light:
            return Tr(L"Light", L"Claro");
        case ThemeId::Accent:
            return Tr(L"Accent color", L"Cor de destaque");
        case ThemeId::Glass:
            return Tr(L"Glass", L"Vidro");
        case ThemeId::Auto:
            return Tr(L"Auto (light or dark)",
                      L"Automático (claro ou escuro)");
        case ThemeId::AutoInverted:
            return Tr(L"Auto, inverted (the other way from Windows)",
                      L"Automático invertido (o contrário do Windows)");
        case ThemeId::Custom:
            return Tr(L"Your own colors", L"Cores próprias");
        case ThemeId::Vice:
            return Tr(L"Neon (sunset)", L"Neon (pôr do sol)");
        default:
            return Tr(L"Black", L"Preto");
    }
}

// A little screen with the 9 ready places as dots: the chosen one blue, or,
// for a place of its own (dragged there), a blue dot where it is.
void ControlPanel::DrawPlaceGrid(ID2D1RenderTarget* target,
                                 ID2D1SolidColorBrush* brush,
                                 const D2D1_RECT_F& grid,
                                 double x,
                                 double y,
                                 int hover,
                                 float opacity) {
    const float s = m_scale;
    const float radius = std::round(5 * s);
    brush->SetColor(Fg(0.1f * opacity));
    GlassFill(target, {grid, radius, radius}, brush);
    brush->SetColor(Fg(0.25f * opacity));
    DrawInsetEdge(target, grid, radius, brush);
    const float inset = std::round(6 * s);
    auto at = [&](double fx, double fy) {
        return D2D1_POINT_2F{
            grid.left + inset + (float)fx * (grid.right - grid.left - inset * 2),
            grid.top + inset + (float)fy * (grid.bottom - grid.top - inset * 2)};
    };
    bool ready = false;
    for (int i = 0; i < 9; i++) {
        const double fx = (i % 3) / 2.0;
        const double fy = (i / 3) / 2.0;
        const bool chosen = std::fabs(fx - x) < 0.01 && std::fabs(fy - y) < 0.01;
        ready = ready || chosen;
        const float dot = (chosen ? 3.2f : 2.2f) * s *
                          (hover == i ? 1.35f : 1.0f);
        brush->SetColor(chosen ? Accent(opacity)
                               : Fg((hover == i ? 0.8f : 0.4f) * opacity));
        target->FillEllipse({at(fx, fy), dot, dot}, brush);
    }
    // Somewhere of its own.
    if (!ready) {
        brush->SetColor(Accent(opacity));
        target->FillEllipse({at(x, y), 3.2f * s, 3.2f * s}, brush);
    }
}

int ControlPanel::PlaceDotAt(const D2D1_RECT_F& grid, POINT pt) {
    if (!PointInRect(pt, grid)) {
        return -1;
    }
    const int column = std::clamp(
        (int)((pt.x - grid.left) * 3 / (grid.right - grid.left)), 0, 2);
    const int row = std::clamp(
        (int)((pt.y - grid.top) * 3 / (grid.bottom - grid.top)), 0, 2);
    return row * 3 + column;
}

BOOL CALLBACK ListOpenAppsProc(HWND hWnd, LPARAM lParam) {
    auto* apps = reinterpret_cast<std::vector<std::wstring>*>(lParam);
    if (apps->size() >= 20 || !IsWindowVisible(hWnd) ||
        GetWindow(hWnd, GW_OWNER) ||
        (GetWindowLongPtr(hWnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) ||
        !GetWindowTextLength(hWnd)) {
        return TRUE;
    }
    if (IsCloakedWindow(hWnd)) {
        return TRUE;
    }
    // Not the island's own windows.
    DWORD processId = 0;
    GetWindowThreadProcessId(hWnd, &processId);
    WCHAR className[64] = L"";
    GetClassName(hWnd, className, ARRAYSIZE(className));
    if (processId == GetCurrentProcessId() &&
        (_wcsicmp(className, kIslandClassName) == 0 ||
         _wcsicmp(className, kPanelClassName) == 0)) {
        return TRUE;
    }
    std::wstring appId = WindowAppKey(hWnd);
    if (appId.empty() || FindAppPlace(appId) ||
        std::find(apps->begin(), apps->end(), appId) != apps->end()) {
        return TRUE;
    }
    apps->push_back(std::move(appId));
    return TRUE;
}

// The apps open now that have no place of their own yet.
void ControlPanel::ListOpenApps() {
    m_openApps.clear();
    EnumWindows(
        ListOpenAppsProc,
        (LPARAM)&m_openApps);
}

// The island's sliders: what each one changes, its range and steps.
struct IslandSlider {
    int min;
    int max;
    int usual;
    int step;
};
constexpr IslandSlider kIslandSliders[kIslandSliderCount] = {
    {kIslandSizeMin, kIslandSizeMax, kIslandSizeDefault, kIslandSizeStep},
    {kIslandGapMin, kIslandGapMax, kIslandGapDefault, kIslandGapStep},
    {kAnimationSpeedMin, kAnimationSpeedMax, kAnimationSpeedDefault,
     kAnimationSpeedStep},
    {kTrayListMin, kTrayListMax, kTrayListDefault, kTrayListStep},
    {kIslandOpacityMin, kIslandOpacityMax, kIslandOpacityDefault,
     kIslandOpacityStep},
    {kAutoHideDelayMin, kAutoHideDelayMax, kAutoHideDelayDefault,
     kAutoHideDelayStep},
    {kNotchCurveMin, kNotchCurveMax, kNotchCurveDefault, kNotchCurveStep},
    {kIconSizeMin, kIconSizeMax, kIconSizeDefault, kIconSizeStep},
    {kLineOpacityMin, kLineOpacityMax, kLineOpacityDefault, kLineOpacityStep},
    {kActivationWidthMin, kActivationWidthMax, kActivationWidthDefault,
     kActivationWidthStep},
    {kPanelSizeMin, kPanelSizeMax, kPanelSizeDefault, kPanelSizeStep},
    {kMediaTitleLimitMin, kMediaTitleLimitMax, kMediaTitleLimitDefault,
     kMediaTitleLimitStep},
    {kPillHeightPctMin, kPillHeightPctMax, kPillHeightPctDefault,
     kPillHeightPctStep},
    {kPillCornersMin, kPillCornersMax, kPillCornersDefault, kPillCornersStep},
    {kPillEndsMin, kPillEndsMax, kPillEndsDefault, kPillEndsStep},
    {kEdgeMin, kEdgeMax, kEdgeDefault, kEdgeStep},
    {kGlassBlurMin, kGlassBlurMax, kGlassBlurDefault, kGlassBlurStep},
    {kTrayColumnsMin, kTrayColumnsMax, kTrayColumnsDefault, kTrayColumnsStep},
    {kVizSensitivityMin, kVizSensitivityMax, kVizSensitivityDefault,
     kVizSensitivityStep},
    {kTextSizeMin, kTextSizeMax, kTextSizeDefault, kTextSizeStep},
    {kVizLookMin, kVizLookMax, kVizLookDefault, kVizLookStep},
    {kVizLookMin, kVizLookMax, kVizLookDefault, kVizLookStep},
    {kVizLookMin, kVizLookMax, kVizLookDefault, kVizLookStep},
    {kMediaBigMin, kMediaBigMax, kMediaBigDefault, kMediaBigStep},
    {kMediaBigMin, kMediaBigMax, kMediaBigDefault, kMediaBigStep},
    {kPetBusyMin, kPetBusyMax, kPetBusyDefault, kPetBusyStep},
    {kPetSoundVolumeMin, kPetSoundVolumeMax, kPetSoundVolumeDefault,
     kPetSoundVolumeStep},
    {kPetSizeMin, kPetSizeMax, kPetSizeDefault, kPetSizeStep},
    {kViceSliderMin, kViceSliderMax, kViceSliderDefault, kViceSliderStep},
    {kViceSliderMin, kViceSliderMax, kViceSliderDefault, kViceSliderStep},
    {kPetRoomMin, kPetRoomMax, kPetRoomDefault, kPetRoomStep},
    {kPetLineShiftMin, kPetLineShiftMax, kPetLineShiftDefault,
     kPetLineShiftStep},
    // Placeholder entries for future use (indices 28-31)
    {0, 100, 50, 1},
    {0, 100, 50, 1},
    {0, 100, 50, 1},
    {0, 100, 50, 1},
    // Toothless' pet sliders (indices 32-36)
    {kPetRoomMin, kPetRoomMax, kPetRoomDefault, kPetRoomStep},
    {kPetLineShiftMin, kPetLineShiftMax, kPetLineShiftDefault,
     kPetLineShiftStep},
    {kPetBusyMin, kPetBusyMax, kPetBusyDefault, kPetBusyStep},
    {kPetSizeMin, kPetSizeMax, kPetSizeDefault, kPetSizeStep},
    {kPetSoundVolumeMin, kPetSoundVolumeMax, kPetSoundVolumeDefault,
     kPetSoundVolumeStep},
};

