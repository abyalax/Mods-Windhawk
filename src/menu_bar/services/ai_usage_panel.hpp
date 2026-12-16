#pragma once
// The AI usage item clicked (islandAiUsage): each agent turned on, its
// session's and week's use as bars, with when each starts over; without its
// limits, how to have them: for Claude Code, the line for the user's own
// status line script is copied (Git Bash's or PowerShell's).
class AiUsagePanel : public EditingPanel {
   public:
    // The limits read again: shown at once if it's open.
    void Refresh() {
        if (IsOpen()) {
            PrepareIcons();
            Layout();
            Render();
        }
    }

   protected:
    void Prepare(float scale) override {
        Wic();
        // (Its pictures made again for a bigger scale only, see
        // PrepareIcons.)
        if (scale > m_iconScale) {
            m_iconScale = scale;
            m_icons.clear();
        }
        if (PrepareFormats(scale)) {
            m_panelIconFormat = MakeFormat(
                IconFont(), DWRITE_FONT_WEIGHT_NORMAL, 20 * scale);
            m_nameFormat =
                MakeFormat(L"Segoe UI Variable Text",
                           DWRITE_FONT_WEIGHT_SEMI_BOLD, 12 * scale,
                           DWRITE_TEXT_ALIGNMENT_LEADING);
            m_rowFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_valueFormat =
                MakeFormat(L"Segoe UI Variable Text",
                           DWRITE_FONT_WEIGHT_SEMI_BOLD, 11.5f * scale,
                           DWRITE_TEXT_ALIGNMENT_TRAILING);
            m_metaFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           10.5f * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            m_updatedFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           10.5f * scale, DWRITE_TEXT_ALIGNMENT_TRAILING);
            m_helpFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
            if (m_helpFormat) {
                m_helpFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
                m_helpFormat->SetParagraphAlignment(
                    DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            }
            m_pillBtnFormat =
                MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                           11 * scale, DWRITE_TEXT_ALIGNMENT_CENTER);
        }
        PrepareIcons();
        Layout();
    }

    void OnOpen() override {
        m_hover = kNone;
        m_hoverId = -1;
        m_copiedAt = -10;
        m_editing = false;
        m_customNote.clear();
        m_bash = GitBashFound();
        PrepareIcons();
        Layout();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override {
        if (Ready() && m_panelIconFormat && m_nameFormat && m_rowFormat &&
            m_valueFormat && m_metaFormat && m_updatedFormat && m_helpFormat &&
            m_pillBtnFormat) {
            Walk(target, brush);
        }
    }

    bool StaysWhenDeactivated() const override {
        return m_dialogShown || m_editing;
    }

    // ("Copied" said for a moment; caret blinks while editing.)
    bool AnimateContents(double) override {
        return AnimateTyping(m_editing, NowSeconds() - m_copiedAt < 2.2);
    }

    bool OnMouseMove(POINT pt) override {
        int id = -1;
        const int hover = HitTest(pt, &id);
        if (hover == m_hover && id == m_hoverId) {
            return false;
        }
        m_hover = hover;
        m_hoverId = id;
        return true;
    }

    bool OnMouseLeave() override {
        if (m_hover == kNone && m_hoverId == -1) {
            return false;
        }
        m_hover = kNone;
        m_hoverId = -1;
        return true;
    }

    bool OnMouseDown(POINT pt) override {
        if (!m_editing) {
            return false;
        }
        for (int field = 0; field < 3; field++) {
            const D2D1_RECT_F& box = EditBoxOf(field);
            if (PointInRect(pt, box)) {
                m_field = field;
                EditTextClick(EditTextOf(field), EditStateOf(field), pt);
                g_lastTyped = NowSeconds();
                return true;
            }
        }
        return false;
    }

    bool OnMouseUp(POINT pt) override {
        int id = -1;
        const int hit = HitTest(pt, &id);
        if (hit == kCopy) {
            // (Its file made first, only this account's.)
            if (PrepareClaudeUsageFile() &&
                CopyTextToClipboard(m_hwnd, ClaudeUsageLine(m_bash))) {
                m_copiedAt = NowSeconds();
            }
            return true;
        }
        if (hit == kPickFile && !m_dialogShown) {
            m_fileThread = StartAiCustomFileThread(m_hwnd);
            m_dialogShown = m_fileThread != nullptr;
            return false;
        }
        if (hit == kAddProvider) {
            StartEditing(-1);
            return true;
        }
        if (hit == kEditProvider && id >= 0 && id < (int)g_aiCustom.size()) {
            const AiCustomUsage& custom = g_aiCustom[id];
            const int idx = FindAiCustomEntryIndex(custom.name);
            if (idx >= 0) {
                StartEditing(idx);
            } else {
                StartEditing(-1);
                m_editTitle = true;
                m_editName = custom.name;
                m_editPill = custom.pillName;
                m_editIcon = custom.icon;
                m_nameEdit.caret = m_editName.size();
                m_pillEdit.caret = m_editPill.size();
                PrepareIcons();
                Layout();
            }
            return true;
        }
        if (hit == kPickEntryFile && !m_dialogShown) {
            m_fileThread = StartAiCustomFileThread(
                m_hwnd, kAiCustomEntryFilePick, false);
            m_dialogShown = m_fileThread != nullptr;
            return false;
        }
        if (hit == kClearEntryFile) {
            m_editFile.clear();
            m_fileEdit = {};
            Layout();
            return true;
        }
        if (hit == kPickEntryIcon && !m_dialogShown) {
            m_fileThread = StartAiCustomFileThread(
                m_hwnd, kAiCustomEntryIconPick, true);
            m_dialogShown = m_fileThread != nullptr;
            return false;
        }
        if (hit == kClearEntryIcon) {
            m_editIcon.clear();
            Layout();
            return true;
        }
        if (hit == kCancelEdit) {
            StopEditing();
            return true;
        }
        if (hit == kSaveEdit) {
            CommitEdit();
            return true;
        }
        if (hit == kDeleteEdit && m_editIndex >= 0 &&
            m_editIndex < (int)g_aiCustomEntries.size()) {
            g_aiCustomEntries.erase(g_aiCustomEntries.begin() + m_editIndex);
            SaveAiCustomEntries();
            StopEditing();
            return true;
        }
        return false;
    }

    bool OnKey(WPARAM key) override {
        if (!m_editing) {
            return false;
        }
        if (key == VK_ESCAPE) {
            StopEditing();
            return true;
        }
        if (key == VK_TAB) {
            const int step = GetKeyState(VK_SHIFT) < 0 ? 2 : 1;
            m_field = (m_field + step) % 3;
            g_lastTyped = NowSeconds();
            return true;
        }
        return EditTextKey(EditTextOf(m_field), EditStateOf(m_field), key);
    }

    bool OnChar(WCHAR c) override {
        if (!m_editing) {
            return false;
        }
        if (c == L'\r' || c == 0x0A) {
            CommitEdit();
            return true;
        }
        if (c == 0x1B || c == L'\t') {
            return false;
        }
        std::wstring& text = EditTextOf(m_field);
        const bool taken =
            c != L'\n' && EditTextChar(text, EditStateOf(m_field), c,
                                       m_field == 2 ? (size_t)MAX_PATH
                                                    : kAiCustomTextMost,
                                       m_hwnd);
        std::replace(text.begin(), text.end(), L'\n', L' ');
        return taken;
    }

    bool OnAppMessage(UINT msg, WPARAM, LPARAM lParam) override;
    void OnDestroy() override;

   private:
    static constexpr int kNone = -1;
    static constexpr int kCopy = 0;
    static constexpr int kPickFile = 1;
    static constexpr int kAddProvider = 2;
    static constexpr int kPickEntryFile = 3;
    static constexpr int kClearEntryFile = 4;
    static constexpr int kPickEntryIcon = 5;
    static constexpr int kClearEntryIcon = 6;
    static constexpr int kCancelEdit = 7;
    static constexpr int kSaveEdit = 8;
    static constexpr int kDeleteEdit = 9;
    static constexpr int kParts = 10;
    static constexpr int kEditProvider = 100;
    static constexpr float kWidth = 320;

    std::wstring& EditTextOf(int field) {
        return field == 0 ? m_editName : field == 1 ? m_editPill : m_editFile;
    }
    TextEdit& EditStateOf(int field) {
        return field == 0 ? m_nameEdit : field == 1 ? m_pillEdit : m_fileEdit;
    }
    const D2D1_RECT_F& EditBoxOf(int field) const {
        return field == 0 ? m_nameBox : field == 1 ? m_pillBox : m_fileBox;
    }

    void PrepareIcons() {
        ID2D1RenderTarget* target = DrawingTarget();
        if (!target || !Wic()) {
            return;
        }
        std::vector<std::wstring> paths;
        for (const auto& c : g_aiCustom) {
            if (!c.icon.empty()) {
                paths.push_back(c.icon);
            }
        }
        if (!m_editIcon.empty()) {
            paths.push_back(m_editIcon);
        }
        std::erase_if(m_icons, [&](const KeptAppIcon& icon) {
            return std::find(paths.begin(), paths.end(), icon.appId) ==
                   paths.end();
        });
        const double now = NowSeconds();
        const int px =
            (int)std::round(24 * std::max(m_scale, m_iconScale));
        for (const std::wstring& path : paths) {
            KeptAppIconFor(m_icons, target, Wic(), m_hwnd, path, px,
                           now);
        }
    }

    ID2D1Bitmap* IconOf(const std::wstring& path) const {
        return path.empty() ? nullptr : KeptIconOf(m_icons, path);
    }

    // The form of "+ Add provider", empty or with an entry's fields.
    void StartEditing(int entryIndex) {
        m_editing = true;
        m_editIndex = entryIndex;
        m_editTitle = entryIndex >= 0;
        m_field = 0;
        m_customNote.clear();
        if (entryIndex >= 0 && entryIndex < (int)g_aiCustomEntries.size()) {
            const auto& e = g_aiCustomEntries[entryIndex];
            m_editName = e.name;
            m_editPill = e.pillName;
            m_editFile = e.file;
            m_editIcon = e.icon;
        } else {
            m_editName.clear();
            m_editPill.clear();
            m_editFile.clear();
            m_editIcon.clear();
        }
        m_nameEdit.Reset();
        m_pillEdit.Reset();
        m_fileEdit.Reset();
        m_nameEdit.caret = m_editName.size();
        m_pillEdit.caret = m_editPill.size();
        m_fileEdit.caret = m_editFile.size();
        g_lastTyped = NowSeconds();
        PrepareIcons();
        Layout();
        StartIslandAnimation();
    }

    // Back to the limits (the form closed).
    void StopEditing() {
        m_editing = false;
        m_customNote.clear();
        PrepareIcons();
        Layout();
        StartIslandAnimation();
    }

    // The form kept (a name or a file needed; a file on this PC only).
    void CommitEdit() {
        AiCustomEntry entry{TrimAiField(m_editName), TrimAiField(m_editPill),
                            TrimAiField(m_editFile), TrimAiField(m_editIcon)};
        if (entry.name.empty() && entry.file.empty()) {
            m_field = 0;
            g_lastTyped = NowSeconds();
            return;
        }
        if (!entry.file.empty() && !IsLocalDrivePath(entry.file)) {
            m_customNote = Tr(L"Only a file on this computer",
                              L"Só um arquivo deste computador");
            m_field = 2;
            Layout();
            return;
        }
        if (m_editIndex >= 0 && m_editIndex < (int)g_aiCustomEntries.size()) {
            g_aiCustomEntries[m_editIndex] = std::move(entry);
        } else if (const int existing = FindAiCustomEntryIndex(entry.name);
                   existing >= 0) {
            g_aiCustomEntries[existing] = std::move(entry);
        } else if ((int)g_aiCustomEntries.size() < kMaxCustomAi) {
            g_aiCustomEntries.push_back(std::move(entry));
        }
        SaveAiCustomEntries();
        StopEditing();
    }

    int HitTest(POINT pt, int* idOut) const {
        *idOut = -1;
        for (int part = 0; part < kParts; part++) {
            if (PointInRect(pt, m_parts[part])) {
                return part;
            }
        }
        for (size_t i = 0; i < m_providerEditRects.size(); i++) {
            if (PointInRect(pt, m_providerEditRects[i])) {
                *idOut = (int)i;
                return kEditProvider;
            }
        }
        return kNone;
    }

    void Layout() {
        if (!Ready() || !m_helpFormat) {
            return;
        }
        const float bottom = Walk(nullptr, nullptr);
        m_size = {(LONG)std::round(kWidth * m_scale), (LONG)std::ceil(bottom)};
    }

    // Its contents from the top, drawn (or, without a target, only
    // measured: where its buttons are); where they end.
    float Walk(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
        const float s = m_scale;
        const float width = std::round(kWidth * s);
        const float padding = std::round(14 * s);
        const float right = width - padding;
        const float gap = std::round(8 * s);
        const long long now = UnixNow();
        auto text = [&](const std::wstring& value, IDWriteTextFormat* format,
                        const D2D1_RECT_F& rect, const D2D1_COLOR_F& color) {
            if (target) {
                brush->SetColor(color);
                target->DrawText(value.c_str(), (UINT32)value.size(), format,
                                 rect, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
            }
        };
        // A wrapped text's height.
        auto wrapped = [&](const std::wstring& value,
                           IDWriteTextFormat* format) {
            winrt::com_ptr<IDWriteTextLayout> layout;
            DWRITE_TEXT_METRICS metrics{};
            if (SUCCEEDED(m_dwrite->CreateTextLayout(
                    value.c_str(), (UINT32)value.size(), format,
                    right - padding, 10000, layout.put()))) {
                layout->GetMetrics(&metrics);
            }
            return std::ceil(metrics.height);
        };
        // A wrapped text under the ones before.
        float top = padding;
        auto paragraph = [&](const std::wstring& value,
                             IDWriteTextFormat* format, D2D1_COLOR_F color) {
            top += std::round(6 * s);
            const float height = wrapped(value, format);
            text(value, format, {padding, top, right, top + height}, color);
            top += height;
        };
        // A button as wide as the panel's text.
        auto button = [&](int part, PCWSTR label) {
            top += std::round(8 * s);
            const float height = std::round(28 * s);
            m_parts[part] = {padding, top, right, top + height};
            if (target) {
                const float lit = Hover(HoverKey(7400, part), m_hover == part);
                const float radius = height / 2;
                brush->SetColor(Fg(0.1f + 0.08f * lit));
                GlassFill(target, {m_parts[part], radius, radius}, brush);
            }
            text(label, m_pillBtnFormat.get(), m_parts[part], Fg(0.9f));
            top += height;
        };
        for (D2D1_RECT_F& part : m_parts) {
            part = {};
        }
        m_providerEditRects.clear();
        m_nameBox = m_pillBox = m_fileBox = {};
        const float icon = std::round(28 * s);
        if (target) {
            const WCHAR glyph = kGlyphAiUsage;
            brush->SetColor(Fg(0.95f));
            DrawGlyph(target, &glyph, 1, m_panelIconFormat.get(),
                      {padding, top, padding + icon, top + icon}, brush);
        }
        if (m_editing) {
            text(m_editTitle ? Tr(L"Edit provider", L"Editar provedor")
                             : Tr(L"Add provider", L"Incluir provedor"),
                 m_titleFormat.get(),
                 {padding + icon + std::round(6 * s), top, right, top + icon},
                 Fg(0.95f));
            top += icon + std::round(10 * s);
            const float labelH = std::round(16 * s);
            const float boxH = std::round(34 * s);
            const float btnH = std::round(30 * s);
            auto fieldLabel = [&](PCWSTR label) {
                text(label, m_metaFormat.get(),
                     {padding + std::round(2 * s), top, right, top + labelH},
                     Fg(0.6f));
                top += labelH + std::round(3 * s);
            };
            fieldLabel(Tr(L"Name", L"Nome"));
            m_nameBox = {padding, top, right, top + boxH};
            if (target) {
                DrawTextBox(target, brush, m_nameBox, m_editName, m_nameEdit,
                            Tr(L"Name", L"Nome"), m_field == 0);
            }
            top += boxH + gap;
            fieldLabel(Tr(L"Short name", L"Nome curto"));
            m_pillBox = {padding, top, right, top + boxH};
            if (target) {
                DrawTextBox(target, brush, m_pillBox, m_editPill, m_pillEdit,
                            Tr(L"Short name", L"Nome curto"), m_field == 1);
            }
            top += boxH + gap;
            fieldLabel(Tr(L"JSON file", L"Arquivo JSON"));
            const float pickW = std::round(86 * s);
            const float clearW =
                !m_editFile.empty() ? btnH + std::round(4 * s) : 0;
            m_fileBox = {padding, top, right - pickW - clearW - gap,
                         top + boxH};
            m_parts[kPickEntryFile] = {right - pickW - clearW, top,
                                       right - clearW, top + boxH};
            if (!m_editFile.empty()) {
                m_parts[kClearEntryFile] = {right - btnH,
                                            top + (boxH - btnH) / 2, right,
                                            top + (boxH + btnH) / 2};
            }
            if (target) {
                DrawTextBox(target, brush, m_fileBox, m_editFile, m_fileEdit,
                            L"JSON", m_field == 2);
                DrawButton(target, brush, m_parts[kPickEntryFile],
                           Tr(L"Choose...", L"Escolher..."), false,
                           m_hover == kPickEntryFile,
                           m_dialogShown ? 0.5f : 1.0f);
                if (!m_editFile.empty()) {
                    DrawIconButton(target, brush, m_parts[kClearEntryFile],
                                   0xE711, m_hover == kClearEntryFile, 0.6f);
                }
            }
            top += boxH + gap;
            fieldLabel(Tr(L"Icon", L"Ícone"));
            const float clearIconW =
                !m_editIcon.empty() ? btnH + std::round(4 * s) : 0;
            const D2D1_RECT_F iconRow{padding, top,
                                      right - pickW - clearIconW - gap,
                                      top + boxH};
            m_parts[kPickEntryIcon] = {right - pickW - clearIconW, top,
                                       right - clearIconW, top + boxH};
            if (!m_editIcon.empty()) {
                m_parts[kClearEntryIcon] = {right - btnH,
                                            top + (boxH - btnH) / 2, right,
                                            top + (boxH + btnH) / 2};
            }
            if (target) {
                const float r = std::round(9 * s);
                brush->SetColor(Fg(0.06f));
                GlassFill(target, {iconRow, r, r}, brush);
                float tx = iconRow.left + std::round(10 * s);
                if (ID2D1Bitmap* bmp = IconOf(m_editIcon)) {
                    const float p = std::round(20 * s);
                    const float cy = (iconRow.top + iconRow.bottom) / 2;
                    DrawBitmapSmooth(target, bmp,
                                     {tx, cy - p / 2, tx + p, cy + p / 2});
                    tx += p + std::round(8 * s);
                }
                const std::wstring iconLabel =
                    m_editIcon.empty()
                        ? std::wstring(Tr(L"Pictures", L"Imagens"))
                        : std::wstring(PathFindFileName(m_editIcon.c_str()));
                text(iconLabel, m_rowFormat.get(),
                     {tx, iconRow.top, iconRow.right - std::round(8 * s),
                      iconRow.bottom},
                     m_editIcon.empty() ? Fg(0.45f) : Fg(0.9f));
                DrawButton(target, brush, m_parts[kPickEntryIcon],
                           Tr(L"Choose...", L"Escolher..."), false,
                           m_hover == kPickEntryIcon,
                           m_dialogShown ? 0.5f : 1.0f);
                if (!m_editIcon.empty()) {
                    DrawIconButton(target, brush, m_parts[kClearEntryIcon],
                                   0xE711, m_hover == kClearEntryIcon, 0.6f);
                }
            }
            top += boxH;
            if (!m_customNote.empty()) {
                paragraph(m_customNote, m_helpFormat.get(),
                          RgbColor(0xFF453A, 0.95f));
            }
            top += std::round(12 * s);
            const float delW = m_editIndex >= 0 ? btnH + gap : 0;
            const float half =
                std::floor((right - padding - delW - gap) / 2);
            m_parts[kCancelEdit] = {padding, top, padding + half, top + btnH};
            if (m_editIndex >= 0) {
                m_parts[kDeleteEdit] = {padding + half + gap, top,
                                        padding + half + gap + btnH,
                                        top + btnH};
            }
            m_parts[kSaveEdit] = {right - half, top, right, top + btnH};
            if (target) {
                DrawButton(target, brush, m_parts[kCancelEdit],
                           Tr(L"Cancel", L"Cancelar"), false,
                           m_hover == kCancelEdit);
                if (m_editIndex >= 0) {
                    DrawIconButton(target, brush, m_parts[kDeleteEdit], 0xE74D,
                                   m_hover == kDeleteEdit, 0.65f);
                }
                DrawButton(target, brush, m_parts[kSaveEdit],
                           Tr(L"Save", L"Salvar"), true,
                           m_hover == kSaveEdit);
            }
            top += btnH;
            return top + padding;
        }
        const float addBtnW = std::round(124 * s);
        const float addBtnH = std::round(24 * s);
        m_parts[kAddProvider] = {right - addBtnW, top + (icon - addBtnH) / 2,
                                 right, top + (icon + addBtnH) / 2};
        text(Tr(L"AI usage", L"Uso de IA"), m_titleFormat.get(),
             {padding + icon + std::round(6 * s), top,
              m_parts[kAddProvider].left - std::round(6 * s), top + icon},
             Fg(0.95f));
        if (target) {
            const float lit = Hover(HoverKey(7400, kAddProvider),
                                    m_hover == kAddProvider);
            const float r = addBtnH / 2;
            brush->SetColor(Fg(0.1f + 0.08f * lit));
            GlassFill(target, {m_parts[kAddProvider], r, r}, brush);
            text((std::wstring(L"+ ") +
                  Tr(L"Add provider", L"Incluir provedor"))
                     .c_str(),
                 m_pillBtnFormat.get(), m_parts[kAddProvider], Fg(0.9f));
        }
        top += icon;
        auto drawHeader = [&](const std::wstring& name,
                              const std::wstring& iconPath,
                              long long writtenAt, int customIndex) {
            top += std::round(12 * s);
            const float nameHeight = std::round(18 * s);
            float nameLeft = padding;
            if (ID2D1Bitmap* bmp = IconOf(iconPath)) {
                const float p = std::round(15 * s);
                const float cy = top + nameHeight / 2;
                if (target) {
                    DrawBitmapSmooth(target, bmp,
                                     {padding, cy - p / 2, padding + p,
                                      cy + p / 2});
                }
                nameLeft += p + std::round(6 * s);
            }
            float updRight = right;
            if (customIndex >= 0) {
                const float eb = std::round(18 * s);
                const D2D1_RECT_F editRect{right - eb, top, right,
                                           top + nameHeight};
                m_providerEditRects.push_back(editRect);
                if (target) {
                    const float lit = Hover(
                        HoverKey(7420, customIndex),
                        m_hover == kEditProvider && m_hoverId == customIndex);
                    if (lit > 0.01f) {
                        brush->SetColor(Fg(0.12f * lit));
                        GlassFill(target, {editRect, eb / 2, eb / 2}, brush);
                    }
                    brush->SetColor(Fg(0.45f + 0.5f * lit));
                    const WCHAR glyph = kGlyphPencil;
                    DrawGlyph(target, &glyph, 1, m_iconFormat.get(),
                              editRect, brush);
                }
                updRight = right - eb - std::round(4 * s);
            }
            const D2D1_RECT_F nameRow{nameLeft, top, updRight,
                                      top + nameHeight};
            text(name, m_nameFormat.get(), nameRow, Fg(0.95f));
            if (writtenAt > 0) {
                text(AiUpdatedText(writtenAt, now), m_updatedFormat.get(),
                     nameRow, Fg(0.5f));
            }
            top += nameHeight;
        };
        auto drawLimit = [&](const std::wstring& label, const AiLimit& limit) {
            const double used = AiUsedNow(limit, now);
            if (used < 0) {
                return;
            }
            top += std::round(6 * s);
            const float row = std::round(16 * s);
            const D2D1_RECT_F labelRow{padding, top, right, top + row};
            text(label, m_rowFormat.get(), labelRow, Fg(0.7f));
            WCHAR percent[16];
            swprintf_s(percent, L"%.0f%%", used);
            const int rgb = AiUsageRgb(used);
            text(percent, m_valueFormat.get(), labelRow,
                 rgb >= 0 ? RgbColor(rgb, 1) : Fg(0.95f));
            top += row + std::round(4 * s);
            const float thickness = std::round(6 * s);
            if (target) {
                const D2D1_RECT_F track{padding, top, right, top + thickness};
                brush->SetColor(Fg(0.12f));
                target->FillRoundedRectangle(
                    {track, thickness / 2, thickness / 2}, brush);
                const float fill =
                    (float)(used / 100) * (track.right - track.left);
                if (fill > 0.5f) {
                    brush->SetColor(rgb >= 0 ? RgbColor(rgb, 1) : Accent(1));
                    target->FillRoundedRectangle(
                        {{track.left, track.top,
                          track.left + std::max(fill, thickness),
                          track.bottom},
                         thickness / 2,
                         thickness / 2},
                        brush);
                }
            }
            top += thickness;
            const std::wstring left = AiTimeLeft(limit.resetsAt, now);
            if (!left.empty()) {
                const float line = std::round(16 * s);
                text(std::wstring(Tr(L"Starts over in", L"Recomeça em")) +
                         L" " + left + L" · " + AiResetTime(limit.resetsAt),
                     m_metaFormat.get(), {padding, top, right, top + line},
                     Fg(0.5f));
                top += line;
            }
        };
        bool any = false;
        for (int agent = 0; agent < kAiAgents; agent++) {
            if (!AiAgentOn(agent)) {
                continue;
            }
            any = true;
            const AiUsage& usage = g_aiUsage[agent];
            const bool claude = agent == (int)AiAgent::Claude;
            drawHeader(AiAgentName(agent), {}, usage.writtenAt, -1);
            drawLimit(Tr(L"5-hour session", L"Sessão de 5 horas"),
                      usage.session);
            drawLimit(Tr(L"Week", L"Semana"), usage.week);
            const bool known = AiUsageKnown(usage);
            if (!claude) {
                if (!known) {
                    paragraph(Tr(L"Codex keeps its limits in its logs on this "
                                 L"PC: they show after its next answer",
                                 L"O Codex guarda os limites nos logs dele "
                                 L"neste PC: eles aparecem depois da próxima "
                                 L"resposta dele"),
                              m_helpFormat.get(), Fg(0.6f));
                }
                continue;
            }
            if (known) {
                continue;
            }
            paragraph(Tr(L"Only Claude Code in a terminal: the Claude "
                         L"desktop app doesn't leave its limits on this PC",
                         L"Só o Claude Code no terminal: o app de desktop do "
                         L"Claude não deixa os limites neste PC"),
                      m_helpFormat.get(), Fg(0.6f));
            paragraph(
                usage.writtenAt > 0
                    ? Tr(L"Claude Code tells its limits with a Pro or Max "
                         L"plan, after its first answer in a session",
                         L"O Claude Code informa os limites com um plano Pro "
                         L"ou Max, depois da primeira resposta numa sessão")
                : !m_bash
                    ? Tr(L"Without Git Bash, Claude Code runs its status line "
                         L"in PowerShell: copy the line into its script, "
                         L"after it reads its input into $stdin (see the "
                         L"README)",
                         L"Sem o Git Bash, o Claude Code roda a linha de "
                         L"status no PowerShell: copie a linha para o script "
                         L"dela, depois que ele lê a entrada em $stdin (veja "
                         L"o README)")
                    : Tr(L"Claude Code gives its limits to its status line, "
                         L"run in Git Bash: copy the line into its script, "
                         L"after it reads its input with input=$(cat) (see "
                         L"the README)",
                         L"O Claude Code passa os limites para a linha de "
                         L"status dele, que roda no Git Bash: copie a linha "
                         L"para o script dela, depois que ele lê a entrada "
                         L"com input=$(cat) (veja o README)"),
                m_helpFormat.get(), Fg(0.6f));
            if (usage.writtenAt <= 0) {
                button(kCopy, NowSeconds() - m_copiedAt < 2
                                  ? Tr(L"✓ Copied", L"✓ Copiada")
                                  : Tr(L"Copy the line", L"Copiar a linha"));
            }
        }
        if (g_settings.islandAiCustom) {
            any = true;
            if (!g_aiCustom.empty()) {
                for (size_t i = 0; i < g_aiCustom.size(); i++) {
                    const auto& custom = g_aiCustom[i];
                    drawHeader(custom.name, custom.icon, custom.writtenAt,
                               (int)i);
                    for (const auto& w : custom.windows) {
                        drawLimit(w.label.empty() ? Tr(L"Usage", L"Uso")
                                                  : w.label,
                                  w.limit);
                    }
                }
            } else {
                drawHeader(Tr(L"Custom (JSON file)",
                              L"Personalizado (arquivo JSON)"),
                           {}, 0, -1);
                paragraph(
                    !m_customNote.empty() ? m_customNote
                    : g_aiCustomFile.empty()
                        ? Tr(L"Point to a JSON file with \"name\" and "
                             L"\"windows\" (or a list of them) to show other "
                             L"services here",
                             L"Aponte um arquivo JSON com \"name\" e "
                             L"\"windows\" (ou uma lista deles) para mostrar "
                             L"outros serviços aqui")
                        : Tr(L"Waiting for valid data in the chosen file",
                             L"Aguardando dados válidos no arquivo escolhido"),
                    m_helpFormat.get(), Fg(0.6f));
                button(kPickFile,
                       Tr(L"Choose a JSON file", L"Escolha um arquivo JSON"));
            }
        }
        if (!any) {
            paragraph(
                Tr(L"Turn on Claude Code, Codex or Custom in the settings",
                   L"Ligue o Claude Code, o Codex ou o Personalizado nas "
                   L"configurações"),
                m_helpFormat.get(), Fg(0.6f));
        }
        return top + padding;
    }

    std::vector<KeptAppIcon> m_icons;
    // The biggest scale they were made for (drawn smaller, they stay sharp).
    float m_iconScale = 0;
    winrt::com_ptr<IDWriteTextFormat> m_panelIconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_nameFormat;
    winrt::com_ptr<IDWriteTextFormat> m_rowFormat;
    winrt::com_ptr<IDWriteTextFormat> m_valueFormat;
    winrt::com_ptr<IDWriteTextFormat> m_metaFormat;
    winrt::com_ptr<IDWriteTextFormat> m_updatedFormat;
    winrt::com_ptr<IDWriteTextFormat> m_helpFormat;
    winrt::com_ptr<IDWriteTextFormat> m_pillBtnFormat;
    D2D1_RECT_F m_parts[kParts]{};
    std::vector<D2D1_RECT_F> m_providerEditRects;
    D2D1_RECT_F m_nameBox{}, m_pillBox{}, m_fileBox{};
    int m_hover = kNone;
    int m_hoverId = -1;
    double m_copiedAt = -10;
    // Whether Git Bash runs Claude Code's status line (which line is
    // copied), looked at as it opens.
    bool m_bash = false;
    // The file dialog's thread (a JSON file or a picture, see
    // StartAiCustomFileThread), and the form of "+ Add provider" (an entry
    // of g_aiCustomEntries, -1 a new one; its fields).
    HANDLE m_fileThread = nullptr;
    bool m_dialogShown = false;
    std::wstring m_customNote;
    bool m_editing = false;
    int m_editIndex = -1;
    // Opened from a service's pencil (its title says so), not "+ Add".
    bool m_editTitle = false;
    int m_field = 0;
    std::wstring m_editName;
    std::wstring m_editPill;
    std::wstring m_editFile;
    std::wstring m_editIcon;
    TextEdit m_nameEdit, m_pillEdit, m_fileEdit;
};

