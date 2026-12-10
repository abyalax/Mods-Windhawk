#pragma once
class PowerPanel : public Panel {
   protected:
    void Prepare(float scale) override {
        if (FormatsStale(scale) || m_vice != VicePauseMenu()) {
            m_vice = VicePauseMenu();
            m_iconFormat = MakeFormat(IconFont(),
                                      DWRITE_FONT_WEIGHT_NORMAL, 15 * scale);
            m_textFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           13 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_questionFormat = MakeFormat(
                L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_SEMI_BOLD,
                12.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_smallFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_buttonFormat =
                MakeFormat(L"Segoe UI Variable Text",
                           DWRITE_FONT_WEIGHT_SEMI_BOLD, 12 * scale);
            if (m_smallFormat) {
                m_smallFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
                m_smallFormat->SetParagraphAlignment(
                    DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            }
            // Vice: the big title, the small pink words under it and the
            // rows' names in the middle.
            m_titleFormat = nullptr;
            m_tagFormat = nullptr;
            m_rowFormat = nullptr;
            if (m_vice) {
                m_titleFormat =
                    MakeFormat(L"Segoe UI Variable Display",
                               DWRITE_FONT_WEIGHT_BOLD, 30 * scale);
                m_tagFormat =
                    MakeFormat(L"Segoe UI Variable Text",
                               DWRITE_FONT_WEIGHT_SEMI_BOLD, 10.5f * scale);
                m_rowFormat =
                    MakeFormat(L"Segoe UI Variable Text",
                               DWRITE_FONT_WEIGHT_SEMI_BOLD, 14 * scale);
            }
        }
        Layout();
    }

    void OnOpen() override {
        m_hibernate = IsHibernateAllowed();
        m_updates = UpdatesWaiting();
        m_hover = -1;
        m_confirm = -1;
        m_confirmShown = -1;
        m_confirmRoom = 0;
        m_confirmVelocity = 0;
        Layout();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }

    bool OnMouseLeave() override {
        return SetHover(m_hover, -1);
    }

    bool OnMouseUp(POINT pt) override {
        const int hit = HitTest(pt);
        if (hit == kHitCancel) {
            Ask(-1);
            return true;
        }
        if (hit == kHitConfirm && m_confirm >= 0) {
            Run(m_confirm);
            return false;
        }
        if (hit < 0) {
            return false;
        }
        if (Asks(hit)) {
            Ask(m_confirm == hit ? -1 : hit);
            return true;
        }
        Run(hit);
        return false;
    }

    // Escape closes the confirmation first; Enter confirms it.
    bool OnKey(WPARAM key) override {
        if (m_confirm < 0) {
            return false;
        }
        if (key == VK_ESCAPE) {
            Ask(-1);
            return true;
        }
        if (key == VK_RETURN) {
            Run(m_confirm);
        }
        return false;
    }

    bool OnTimer(UINT_PTR id) override {
        if (id >= kPowerTimerId &&
            id < kPowerTimerId + (UINT_PTR)PowerAction::Count) {
            RunPowerAction((PowerAction)(id - kPowerTimerId), m_hwnd);
        }
        return false;
    }

    // (The island going away: the Wasted screen with it.)
    void OnDestroy() override { m_wasted.Destroy(); }

    // The confirmation opens and closes (its room, and the rows under it
    // making way); once closed, it's gone. Another theme chosen while it's
    // open (Vice has rows of its own, unless its pause menu is off): laid
    // out again for it.
    bool AnimateContents(double dt) override {
        if (m_vice != VicePauseMenu()) {
            m_confirm = m_confirmShown = -1;
            m_confirmRoom = m_confirmVelocity = 0;
            Prepare(m_scale);
        }
        const bool moving =
            SpringTowards(m_confirmRoom, m_confirmVelocity,
                          m_confirm >= 0 ? 1 : 0, 0.36, dt, kBounceDamping);
        if (!moving && m_confirm < 0 && m_confirmShown >= 0) {
            m_confirmShown = -1;
            Layout();
        } else if (moving) {
            Layout();
        }
        return moving;
    }

   private:
    static constexpr int kHitCancel = 100;
    static constexpr int kHitConfirm = 101;
    static constexpr int kRows = (int)PowerAction::Count;
    // Vice's own rows after the actions': Resume (closes the menu, like a
    // game's) and Wasted (its screen, then the shutdown).
    static constexpr int kRowResume = kRows;
    static constexpr int kRowWasted = kRows + 1;
    static constexpr int kAllRows = kRows + 2;
    // The rows' order: each update row above the action it goes with.
    static constexpr int kOrder[kAllRows] = {
        (int)PowerAction::Sleep,
        (int)PowerAction::Hibernate,
        (int)PowerAction::UpdateRestart,
        (int)PowerAction::Restart,
        (int)PowerAction::UpdateShutDown,
        (int)PowerAction::ShutDown,
        (int)PowerAction::Lock,
        (int)PowerAction::SignOut,
        kRowResume,
        kRowWasted};
    // Their order in Vice, like a game's pause menu: the shutdowns last.
    static constexpr int kViceOrder[kAllRows] = {
        kRowResume,
        (int)PowerAction::Lock,
        (int)PowerAction::SignOut,
        (int)PowerAction::Sleep,
        (int)PowerAction::Hibernate,
        (int)PowerAction::UpdateRestart,
        (int)PowerAction::Restart,
        (int)PowerAction::UpdateShutDown,
        (int)PowerAction::ShutDown,
        kRowWasted};

    // Lock and Sign out: the part apart from the others.
    static bool SessionRow(int row) {
        return row == (int)PowerAction::Lock ||
               row == (int)PowerAction::SignOut;
    }

    // Its option on (Hibernate's row only when Windows allows it too);
    // Vice's rows with its look, Wasted with Shut down on (it ends so).
    bool Shown(int row) const {
        if (row == kRowResume) {
            return m_vice;
        }
        if (row == kRowWasted) {
            return m_vice && PowerActionOn(PowerAction::ShutDown);
        }
        return PowerActionOn((PowerAction)row) &&
               ((PowerAction)row != PowerAction::Hibernate || m_hibernate) &&
               (!InstallsUpdates((PowerAction)row) || m_updates);
    }

    // Whether a row asks first (Wasted as Shut down does, see PowerAsks).
    static bool Asks(int row) {
        return row == kRowWasted ? PowerAsks(PowerAction::ShutDown)
                                 : row < kRows && PowerAsks((PowerAction)row);
    }

    static WCHAR Glyph(PowerAction action) {
        switch (action) {
            case PowerAction::Sleep:
                return 0xE708;
            case PowerAction::Hibernate:
                return 0xE74E;
            case PowerAction::Restart:
                return 0xE777;
            case PowerAction::ShutDown:
                return kGlyphPower;
            case PowerAction::Lock:
                return 0xE72E;
            case PowerAction::UpdateRestart:
            case PowerAction::UpdateShutDown:
                return 0xE895;
            default:
                return 0xF3B1;
        }
    }

    static PCWSTR Name(int row) {
        if (row == kRowResume) {
            return Tr(L"Resume", L"Continuar");
        }
        if (row == kRowWasted) {
            return WastedText();
        }
        switch ((PowerAction)row) {
            case PowerAction::Sleep:
                return Tr(L"Sleep", L"Suspender");
            case PowerAction::Hibernate:
                return Tr(L"Hibernate", L"Hibernar");
            case PowerAction::Restart:
                return Tr(L"Restart", L"Reiniciar");
            case PowerAction::ShutDown:
                return Tr(L"Shut down", L"Desligar");
            case PowerAction::Lock:
                return Tr(L"Lock", L"Bloquear");
            case PowerAction::UpdateRestart:
                return Tr(L"Update and restart", L"Atualizar e reiniciar");
            case PowerAction::UpdateShutDown:
                return Tr(L"Update and shut down", L"Atualizar e desligar");
            default:
                return Tr(L"Sign out", L"Sair");
        }
    }

    static PCWSTR Question(int row) {
        if (row == kRowWasted) {
            return Tr(L"Wasted now?", L"Wasted agora?");
        }
        switch ((PowerAction)row) {
            case PowerAction::Restart:
                return Tr(L"Restart now?", L"Reiniciar agora?");
            case PowerAction::ShutDown:
                return Tr(L"Shut down now?", L"Desligar agora?");
            case PowerAction::UpdateRestart:
                return Tr(L"Update and restart now?",
                          L"Atualizar e reiniciar agora?");
            case PowerAction::UpdateShutDown:
                return Tr(L"Update and shut down now?",
                          L"Atualizar e desligar agora?");
            default:
                return Tr(L"Sign out now?", L"Sair agora?");
        }
    }

    static PCWSTR ConfirmName(int row) {
        if (row == kRowWasted) {
            return WastedText();
        }
        switch ((PowerAction)row) {
            case PowerAction::Restart:
                return Tr(L"Restart", L"Reiniciar");
            case PowerAction::ShutDown:
                return Tr(L"Shut down", L"Desligar");
            case PowerAction::UpdateRestart:
            case PowerAction::UpdateShutDown:
                return Tr(L"Update", L"Atualizar");
            default:
                return Tr(L"Sign out", L"Sair");
        }
    }

    // Opens the confirmation under a row (-1 closes it, animated). Another
    // row's opens from nothing.
    void Ask(int row) {
        if (row >= 0 && row != m_confirmShown) {
            m_confirmShown = row;
            m_confirmRoom = 0;
            m_confirmVelocity = 0;
        }
        m_confirm = row;
        Layout();
        StartIslandAnimation();
    }

    // Closes, then (once closed) runs its action; Resume only closes, and
    // Wasted shows its screen, which ends with the shutdown.
    void Run(int row) {
        Close();
        if (row == kRowWasted) {
            winrt::com_ptr<ID2D1Factory> factory;
            if (m_canvas.target) {
                m_canvas.target->GetFactory(factory.put());
            }
            m_wasted.Show(factory.get(), m_dwrite, m_hwnd);
        } else if (row < kRows) {
            SetTimer(m_hwnd, kPowerTimerId + (UINT_PTR)row, 380, nullptr);
        }
    }

    // Under the question (Wasted's says how it ends).
    PCWSTR Hint() const {
        if (m_confirmShown == kRowWasted) {
            return Tr(L"The PC shuts down after it. Esc or a click stops it.",
                      L"O PC desliga logo depois. Esc ou um clique cancela.");
        }
        if (m_confirmShown >= 0 && m_confirmShown < kRows &&
            InstallsUpdates((PowerAction)m_confirmShown)) {
            return Tr(L"Windows installs the updates first, which can take a "
                      L"few minutes. Apps with unsaved work can stop it.",
                      L"O Windows instala as atualizações antes, o que pode "
                      L"levar alguns minutos. Apps com trabalho não salvo "
                      L"podem impedir.");
        }
        return Tr(L"Apps with unsaved work can stop it.",
                  L"Apps com trabalho não salvo podem impedir.");
    }

    // The question, the hint under it (on as many lines as it takes: never
    // cut), then the buttons.
    float HintHeight(float width) const {
        winrt::com_ptr<IDWriteTextLayout> layout;
        DWRITE_TEXT_METRICS metrics{};
        PCWSTR hint = Hint();
        if (!m_smallFormat || !m_dwrite ||
            FAILED(m_dwrite->CreateTextLayout(hint, (UINT32)wcslen(hint),
                                              m_smallFormat.get(), width,
                                              10000, layout.put())) ||
            FAILED(layout->GetMetrics(&metrics))) {
            return std::round(16 * m_scale);
        }
        return std::ceil(metrics.height);
    }

    float ConfirmHeight(float width) const {
        const float s = m_scale;
        const float inner = std::round(10 * s);
        return std::round(4 * s) + std::round(19 * s) +
               HintHeight(width - inner * 2) + std::round(8 * s) +
               std::round(28 * s) + inner;
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kPowerWidth * s);
        const float padding = std::round(6 * s);
        const float row = std::round((m_vice ? 34 : 36) * s);
        const float separator = std::round(9 * s);
        const float room = (float)std::clamp(m_confirmRoom, 0.0, 1.1);
        float y = padding;
        m_confirmRect = {};
        // Vice: "PAUSED" over the rows, small pink words under it, a divider.
        m_dividerY = -1;
        if (m_vice) {
            m_titleRect = {0, y + std::round(6 * s), width,
                           y + std::round(40 * s)};
            m_tagRect = {0, m_titleRect.bottom, width,
                         m_titleRect.bottom + std::round(16 * s)};
            m_dividerY = m_tagRect.bottom + std::round(8 * s);
            y = m_dividerY + std::round(6 * s);
        }
        // Lock and sign out apart from the others, when both parts show
        // (Vice: its own order, each row across the whole menu).
        bool above = false;
        m_separatorY = -1;
        for (int k = 0; k < kAllRows; k++) {
            const int i = m_vice ? kViceOrder[k] : kOrder[k];
            if (!Shown(i)) {
                m_rows[i] = {};
                continue;
            }
            if (!m_vice && SessionRow(i) && above && m_separatorY < 0) {
                m_separatorY = y + separator / 2;
                y += separator;
            }
            above = above || !SessionRow(i);
            const float inset = m_vice ? 0 : padding;
            m_rows[i] = {inset, y, width - inset, y + row};
            y += row;
            if (i == m_confirmShown) {
                const float height = ConfirmHeight(width - padding * 2);
                m_confirmRect = {padding, y, width - padding,
                                 y + height * room};
                const float button = std::round(28 * s);
                const float gap = std::round(8 * s);
                const float inner = std::round(10 * s);
                const float buttonWidth =
                    (width - padding * 2 - inner * 2 - gap) / 2;
                const float top = y + height - inner - button;
                m_cancelRect = {padding + inner, top,
                                padding + inner + buttonWidth, top + button};
                m_confirmButton = {m_cancelRect.right + gap, top,
                                   width - padding - inner, top + button};
                y += height * std::max(room, 0.0f);
            }
        }
        y += padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    int HitTest(POINT pt) const {
        if (m_confirm >= 0 && m_confirmRoom > 0.85) {
            if (PointInRect(pt, m_cancelRect)) {
                return kHitCancel;
            }
            if (PointInRect(pt, m_confirmButton)) {
                return kHitConfirm;
            }
            if (PointInRect(pt, m_confirmRect)) {
                return -1;
            }
        }
        for (int i = 0; i < kAllRows; i++) {
            if (Shown(i) && PointInRect(pt, m_rows[i])) {
                return i;
            }
        }
        return -1;
    }

    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_textFormat;
    winrt::com_ptr<IDWriteTextFormat> m_questionFormat;
    winrt::com_ptr<IDWriteTextFormat> m_smallFormat;
    winrt::com_ptr<IDWriteTextFormat> m_buttonFormat;
    // Vice's own (see Prepare).
    winrt::com_ptr<IDWriteTextFormat> m_titleFormat;
    winrt::com_ptr<IDWriteTextFormat> m_tagFormat;
    winrt::com_ptr<IDWriteTextFormat> m_rowFormat;
    // Laid out with the Vice theme's look (its header and rows), as its
    // texts were made: it changes with them.
    bool m_vice = false;
    D2D1_RECT_F m_rows[kAllRows]{};
    float m_separatorY = 0;
    // Vice's header: its title, the small pink words under it, the divider.
    D2D1_RECT_F m_titleRect{}, m_tagRect{};
    float m_dividerY = -1;
    bool m_hibernate = false;
    // Windows has updates waiting (see UpdatesWaiting), read as it opens.
    bool m_updates = false;
    int m_hover = -1;
    // The row asking for confirmation (-1: none), the one whose confirmation
    // is shown (still while it closes), and how far it has opened (0 to 1, a
    // bit more while bouncing).
    int m_confirm = -1;
    int m_confirmShown = -1;
    double m_confirmRoom = 0;
    double m_confirmVelocity = 0;
    D2D1_RECT_F m_confirmRect{}, m_cancelRect{}, m_confirmButton{};
    WastedScreen m_wasted;
};

void PowerPanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!m_iconFormat || !m_textFormat || !m_questionFormat || !m_smallFormat ||
        !m_buttonFormat ||
        (m_vice && (!m_titleFormat || !m_tagFormat || !m_rowFormat))) {
        return;
    }
    const float s = m_scale;
    const float radius = std::round(9 * s);
    const float icon = std::round(36 * s);
    const float width = std::round(kPowerWidth * s);
    // Vice: how much of its neon shows (it blends as the theme changes), a
    // color that far toward its neon's middle color, and its texts in
    // capitals.
    const float vice = m_vice ? ViceAmount() : 0;
    auto pinkish = [&](float alpha) {
        return PetMix(Fg(alpha), ViceColor(g_theme.neon[1], alpha), vice);
    };
    auto cased = [&](PCWSTR text) {
        return m_vice ? CapitalsOf(text) : std::wstring(text);
    };
    if (m_vice) {
        // A thin line along its top edge in a light tint of the neon's start
        // (the panel's shape cuts it at the corners), "PAUSED", "VICE /
        // SYSTEM" in the neon's middle color and a divider.
        brush->SetColor(PetMix(ViceColor(g_theme.neon[0], 0.9f * vice),
                               D2D1::ColorF(1, 1, 1), 0.35f));
        target->FillRectangle(
            {-width, 0, width * 2, std::max(1.0f, 1.5f * s)}, brush);
        const std::wstring title = cased(Tr(L"Paused", L"Pausado"));
        brush->SetColor(Fg(0.97f * vice));
        target->DrawText(title.c_str(), (UINT32)title.size(),
                         m_titleFormat.get(), m_titleRect, brush);
        const std::wstring tag =
            L"VICE / " + cased(Tr(L"System", L"Sistema"));
        brush->SetColor(ViceColor(g_theme.neon[1], 0.9f * vice));
        target->DrawText(tag.c_str(), (UINT32)tag.size(), m_tagFormat.get(),
                         m_tagRect, brush);
        const float edge = std::round(6 * s) + std::round(8 * s);
        brush->SetColor(Fg(0.12f * vice));
        target->FillRectangle({edge, m_dividerY, width - edge,
                               m_dividerY + std::max(1.0f, std::round(s))},
                              brush);
    }
    for (int i = 0; i < kAllRows; i++) {
        if (!Shown(i)) {
            continue;
        }
        const D2D1_RECT_F& row = m_rows[i];
        const bool asking = i == m_confirm;
        const float lit = Hover(HoverKey(6000, i), m_hover == i);
        if (m_vice) {
            // A flat band across the menu tinted pink, the name in the
            // middle: Shut down and Wasted in pink, the others pale.
            if (lit > 0.01f || asking) {
                brush->SetColor(pinkish(asking ? 0.16f : 0.12f * lit));
                target->FillRectangle(row, brush);
            }
            const bool ending =
                i == (int)PowerAction::ShutDown || i == kRowWasted;
            brush->SetColor(ending ? pinkish(0.85f + 0.15f * lit)
                                   : Fg(0.88f + 0.12f * lit));
            const std::wstring name = cased(Name(i));
            target->DrawText(name.c_str(), (UINT32)name.size(),
                             m_rowFormat.get(), row, brush);
            continue;
        }
        if (lit > 0.01f || asking) {
            brush->SetColor(Fg(asking ? 0.12f : 0.09f * lit));
            GlassFill(target, {row, radius, radius}, brush);
        }
        const WCHAR glyph = Glyph((PowerAction)i);
        brush->SetColor(Fg(0.95f));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                  {row.left, row.top, row.left + icon, row.bottom},
                  brush);
        PCWSTR name = Name(i);
        target->DrawText(name, (UINT32)wcslen(name), m_textFormat.get(),
                         {row.left + icon, row.top,
                          row.right - std::round(8 * s), row.bottom},
                         brush);
    }
    if (m_separatorY >= 0) {
        const float edge = std::round(6 * s) + std::round(8 * s);
        brush->SetColor(Fg(0.10f));
        target->FillRectangle({edge, m_separatorY,
                               std::round(kPowerWidth * s) - edge,
                               m_separatorY + std::max(1.0f, std::round(s))},
                              brush);
    }

    // The confirmation, opening under its row: it's revealed as its room
    // grows, fading in.
    if (m_confirmShown < 0 || m_confirmRect.bottom - m_confirmRect.top < 0.5f) {
        return;
    }
    const int asked = m_confirmShown;
    const float fade =
        (float)std::clamp((m_confirmRoom - 0.25) / 0.6, 0.0, 1.0);
    target->PushAxisAlignedClip(m_confirmRect, D2D1_ANTIALIAS_MODE_ALIASED);
    target->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), nullptr,
                                            D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                            D2D1::IdentityMatrix(), fade),
                      nullptr);
    const float inner = std::round(10 * s);
    const float top = m_confirmRect.top + std::round(4 * s);
    PCWSTR question = Question(asked);
    brush->SetColor(Fg(0.95f));
    target->DrawText(question, (UINT32)wcslen(question), m_questionFormat.get(),
                     {m_confirmRect.left + inner, top,
                      m_confirmRect.right - inner, top + std::round(18 * s)},
                     brush);
    PCWSTR hint = Hint();
    brush->SetColor(Fg(0.55f));
    target->DrawText(hint, (UINT32)wcslen(hint), m_smallFormat.get(),
                     {m_confirmRect.left + inner, top + std::round(19 * s),
                      m_confirmRect.right - inner, m_cancelRect.top},
                     brush);
    const float buttonRadius = (m_cancelRect.bottom - m_cancelRect.top) / 2;
    brush->SetColor(
        Fg(0.13f + 0.07f * Hover(HoverKey(6001, 0), m_hover == kHitCancel)));
    GlassFill(target, {m_cancelRect, buttonRadius, buttonRadius}, brush);
    const std::wstring cancel = cased(Tr(L"Cancel", L"Cancelar"));
    brush->SetColor(Fg(0.95f));
    target->DrawText(cancel.c_str(), (UINT32)cancel.size(),
                     m_buttonFormat.get(), m_cancelRect, brush);
    brush->SetColor(Accent(1.0f - 0.15f * Hover(HoverKey(6002, 0),
                                                      m_hover == kHitConfirm)));
    target->FillRoundedRectangle({m_confirmButton, buttonRadius, buttonRadius},
                                 brush);
    const std::wstring confirm = cased(ConfirmName(asked));
    brush->SetColor(AccentInk(1));
    target->DrawText(confirm.c_str(), (UINT32)confirm.size(),
                     m_buttonFormat.get(), m_confirmButton, brush);
    target->PopLayer();
    target->PopAxisAlignedClip();
}

////////////////////////////////////////////////////////////////////////////////
// The profiles' button on the pill: the profiles to switch to with a click
// (the one applied last checked), the current settings saved as a new one,
// and the settings where they're renamed and deleted.

constexpr float kProfilesWidth = 236;

class ProfilesPanel : public Panel {
   protected:
    void Prepare(float scale) override {
        if (FormatsStale(scale)) {
            m_iconFormat = MakeFormat(IconFont(),
                                      DWRITE_FONT_WEIGHT_NORMAL, 15 * scale);
            m_textFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           13 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_smallFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            if (m_textFormat) {
                DWRITE_TRIMMING trimming{DWRITE_TRIMMING_GRANULARITY_CHARACTER,
                                         0, 0};
                m_textFormat->SetTrimming(&trimming, nullptr);
            }
        }
        Layout();
    }

    void OnOpen() override {
        m_hover = -1;
        Layout();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }

    bool OnMouseLeave() override {
        return SetHover(m_hover, -1);
    }

    bool OnMouseUp(POINT pt) override {
        const int hit = HitTest(pt);
        if (hit == kHitSave) {
            AddProfile(NewProfileName());
            Layout();
            return true;
        }
        if (hit == kHitManage) {
            OpenIslandSettingsFromPanel();
            return false;
        }
        if (hit >= 0 && hit < (int)g_profiles.size()) {
            const int id = g_profiles[hit].id;
            Close();
            ApplyProfile(id);
        }
        return false;
    }

   private:
    static constexpr int kHitSave = 100;
    static constexpr int kHitManage = 101;

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kProfilesWidth * s);
        const float padding = std::round(6 * s);
        const float row = std::round(36 * s);
        const float separator = std::round(9 * s);
        float y = padding;
        m_rows.clear();
        for (size_t i = 0; i < g_profiles.size(); i++) {
            m_rows.push_back({padding, y, width - padding, y + row});
            y += row;
        }
        if (g_profiles.empty()) {
            m_empty = {padding, y, width - padding, y + row};
            y += row;
        } else {
            m_empty = {};
        }
        m_separatorY = y + separator / 2;
        y += separator;
        m_save = {};
        if (g_profiles.size() < kMaxProfiles) {
            m_save = {padding, y, width - padding, y + row};
            y += row;
        }
        m_manage = {padding, y, width - padding, y + row};
        y += row + padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    int HitTest(POINT pt) const {
        if (int row = RectIndexAt(m_rows, pt); row >= 0) {
            return row;
        }
        if (PointInRect(pt, m_save)) {
            return kHitSave;
        }
        if (PointInRect(pt, m_manage)) {
            return kHitManage;
        }
        return -1;
    }

    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_textFormat;
    winrt::com_ptr<IDWriteTextFormat> m_smallFormat;
    std::vector<D2D1_RECT_F> m_rows;
    D2D1_RECT_F m_empty{}, m_save{}, m_manage{};
    float m_separatorY = 0;
    int m_hover = -1;
};

void ProfilesPanel::Draw(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush) {
    if (!m_iconFormat || !m_textFormat || !m_smallFormat) {
        return;
    }
    const float s = m_scale;
    const float radius = std::round(9 * s);
    const float icon = std::round(36 * s);
    auto drawRow = [&](const D2D1_RECT_F& row, int hit, WCHAR glyph,
                       const std::wstring& name, bool checked) {
        const float lit = Hover(HoverKey(6100, hit), m_hover == hit);
        if (lit > 0.01f) {
            brush->SetColor(Fg(0.09f * lit));
            GlassFill(target, {row, radius, radius}, brush);
        }
        if (glyph) {
            brush->SetColor(checked ? Accent(1)
                                    : Fg(0.95f));
            DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                      {row.left, row.top, row.left + icon, row.bottom},
                      brush);
        }
        brush->SetColor(Fg(0.95f));
        target->DrawText(name.c_str(), (UINT32)name.size(), m_textFormat.get(),
                         {row.left + icon, row.top,
                          row.right - std::round(8 * s), row.bottom},
                         brush);
    };
    const int chosen = ChosenProfile();
    for (size_t i = 0; i < g_profiles.size() && i < m_rows.size(); i++) {
        const bool active = g_profiles[i].id == chosen;
        drawRow(m_rows[i], (int)i, active ? (WCHAR)0xE73E : kGlyphProfiles,
                g_profiles[i].name, active);
    }
    if (g_profiles.empty()) {
        PCWSTR none = Tr(L"No profiles yet", L"Nenhum perfil ainda");
        brush->SetColor(Fg(0.5f));
        target->DrawText(none, (UINT32)wcslen(none), m_smallFormat.get(),
                         {m_empty.left + std::round(12 * s), m_empty.top,
                          m_empty.right, m_empty.bottom},
                         brush);
    }
    brush->SetColor(Fg(0.10f));
    target->FillRectangle({std::round(14 * s), m_separatorY,
                           (float)m_size.cx - std::round(14 * s),
                           m_separatorY + std::max(1.0f, std::round(s))},
                          brush);
    if (m_save.bottom > m_save.top) {
        drawRow(m_save, kHitSave, (WCHAR)0xE710,
                Tr(L"Save current settings", L"Salvar as configurações atuais"),
                false);
    }
    drawRow(m_manage, kHitManage, (WCHAR)0xE713,
            Tr(L"Manage profiles", L"Gerenciar perfis"), false);
}

////////////////////////////////////////////////////////////////////////////////
// Windows' own banners, read and pressed through UI Automation (Windows'
// accessibility tree), only with the island's own notifications: Windows
// shows calls, alarms and reminders itself then (its "Do not disturb" lets
// them through), and the island takes over the one on its pill, hiding
// Windows' banner and pressing its buttons (its "Snooze" too) when the
// island's are pressed. On a thread of its own (it's another process).

// A notification in Windows' stack of banners.
struct WindowsBannerView {
    std::wstring title;
    // A call's, an alarm's or a reminder's.
    bool priority = false;
    std::vector<std::wstring> buttons;
    // It has the "x" that moves it to the notification center.
    bool dismiss = false;
};

// What a read found (and whether a button was pressed first).
struct WindowsBannerRead {
    std::vector<WindowsBannerView> views;
    bool pressRequested = false;
    bool pressed = false;
    // If pressing failed, the island's own button to press instead (the
    // app's, with the same name).
    std::wstring fallbackAppId;
    std::wstring fallbackArguments;
    std::wstring fallbackActivationType;
};

SRWLOCK g_windowsBannerReadsLock = SRWLOCK_INIT;
std::vector<WindowsBannerRead> g_windowsBannerReads;
// Tells the island a read is done.
constexpr UINT WM_APP_BANNER_READ = WM_APP + 57;

// How much the processor, the memory and the GPU are used, for the pill and
// its panel: measured on a thread of its own, only while one of them is
// shown, every 2 seconds (every second with the panel open). The processor
// from the system's idle and busy times and its frequency counters; the
// memory from the memory and performance status; the GPU (the one with the
// most video memory in use) from the "GPU Adapter Memory" and "GPU Engine"
// performance counters (pdh.dll, loaded for it), and its total memory,
// temperature, fan and power from the display driver's own figures
// (D3DKMTQueryAdapterInfo, documented in the WDK, looked up in gdi32.dll;
// left out when the driver doesn't give them). -1 when unknown.
constexpr UINT WM_APP_USAGE = WM_APP + 65;
// Posted to an island by its usage panel when it closes or shows another
// one: what's measured follows (see Island::OnUsagePanelChanged).
constexpr UINT WM_APP_USAGE_PANEL = WM_APP + 107;
// How long a value takes to count to a new one on the pill, in seconds.
constexpr double kUsageChangeSeconds = 0.8;
// How many measures the panel's graphs keep.
constexpr size_t kUsageHistory = 60;

