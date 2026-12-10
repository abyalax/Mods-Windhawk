#pragma once
std::vector<UsagePanel::Tile> UsagePanel::Tiles() const {
    const UsageDetails& u = m_usage;
    auto percent = [](int value) {
        return value < 0 ? std::wstring(L"–")
                         : std::to_wstring(value) + L"%";
    };
    auto mhz = [](int value) {
        return value < 0 ? std::wstring(L"–")
                         : std::to_wstring(value) + L" MHz";
    };
    switch (m_kind) {
        case Kind::Cpu: {
            std::vector<Tile> tiles{
                {Tr(L"Usage", L"Uso"), percent(u.cpu)},
                {Tr(L"Frequency", L"Frequência"), mhz(u.cpuMhz)},
                {Tr(L"Cores / threads", L"Núcleos / threads"),
                 std::to_wstring(u.cores) + L" / " + std::to_wstring(u.threads)},
                {Tr(L"Base frequency", L"Frequência base"), mhz(u.cpuBaseMhz)},
            };
            // (Only when Windows reports one and its item is on.)
            if (u.cpuTemperature >= 0) {
                tiles.push_back({Tr(L"Temperature", L"Temperatura"),
                                 TemperatureText(u.cpuTemperature)});
            }
            return tiles;
        }
        case Kind::Ram:
            return {
                {Tr(L"In use", L"Em uso"), BytesText((long long)u.ramUsed)},
                {Tr(L"Total", L"Total"), BytesText((long long)u.ramTotal)},
                {Tr(L"Cached", L"Em cache"), BytesText((long long)u.ramCached)},
                {Tr(L"Available", L"Disponível"),
                 BytesText((long long)u.ramAvailable)},
                {Tr(L"Committed", L"Confirmada"),
                 BytesText((long long)u.commitUsed) + L" / " +
                     BytesText((long long)u.commitLimit)},
                {Tr(L"Utilization", L"Utilização"), percent(u.ram)},
            };
        case Kind::Gpu: {
            std::vector<Tile> tiles{
                {Tr(L"Usage", L"Uso"), percent(u.gpu)},
                {Tr(L"Memory", L"Memória"),
                 BytesText(u.vramUsed) +
                     (u.vramTotal > 0 ? L" / " + BytesText(u.vramTotal)
                                      : std::wstring())},
            };
            if (u.gpuTemperature >= 0) {
                tiles.push_back({Tr(L"Temperature", L"Temperatura"),
                                 TemperatureText(u.gpuTemperature)});
            }
            if (u.gpuPower > 0) {
                WCHAR text[16];
                swprintf_s(text, L"%.0f%%", u.gpuPower / 10.0);
                tiles.push_back({Tr(L"Power draw", L"Energia"), text});
            }
            if (u.gpuFan >= 0 && u.gpuTemperature >= 0) {
                tiles.push_back({Tr(L"Fan", L"Ventoinha"),
                                 std::to_wstring(u.gpuFan) + L" RPM"});
            }
            tiles.push_back(
                {Tr(L"Shared memory", L"Memória compartilhada"),
                 BytesText(u.sharedUsed) +
                     (u.sharedTotal > 0 ? L" / " + BytesText(u.sharedTotal)
                                        : std::wstring())});
            return tiles;
        }
        case Kind::Net:
            return {
                {Tr(L"Download", L"Recebendo"),
                 NetRateText(g_netDownHistory, false)},
                {Tr(L"Upload", L"Enviando"), NetRateText(g_netUpHistory, false)},
                {Tr(L"Download peak (1 min)", L"Pico recebendo (1 min)"),
                 NetRateText(g_netDownHistory, true)},
                {Tr(L"Upload peak (1 min)", L"Pico enviando (1 min)"),
                 NetRateText(g_netUpHistory, true)},
            };
    }
    return {};
}

void UsagePanel::DrawTabs(ID2D1RenderTarget* target,
                          ID2D1SolidColorBrush* brush) {
    const D2D1_RECT_F& track = m_tabsRect;
    const float radius = (track.bottom - track.top) / 2;
    brush->SetColor(Fg(0.08f));
    GlassFill(target, {track, radius, radius}, brush);
    const float segment = (track.right - track.left) / kTabs;
    const float inset = std::round(2 * m_scale);
    const D2D1_RECT_F lit{track.left + segment * (int)m_kind + inset,
                          track.top + inset,
                          track.left + segment * ((int)m_kind + 1) - inset,
                          track.bottom - inset};
    const float litRadius = (lit.bottom - lit.top) / 2;
    brush->SetColor(Fg(0.2f));
    GlassFill(target, {lit, litRadius, litRadius}, brush);
    const PCWSTR names[kTabs] = {L"CPU", L"RAM", L"VRAM",
                                 Tr(L"Network", L"Rede")};
    for (int i = 0; i < kTabs; i++) {
        const float hover = Hover(HoverKey(6650, i), m_hover == i);
        brush->SetColor(Fg(i == (int)m_kind ? 0.95f : 0.6f + 0.2f * hover));
        target->DrawText(names[i], (UINT32)wcslen(names[i]),
                         m_tabFormat.get(),
                         {track.left + segment * i, track.top,
                          track.left + segment * (i + 1), track.bottom},
                         brush);
    }
}

void UsagePanel::DrawGraph(ID2D1RenderTarget* target,
                           ID2D1SolidColorBrush* brush,
                           const D2D1_RECT_F& rect,
                           const std::vector<float>& values,
                           float top,
                           D2D1_COLOR_F color,
                           PCWSTR label) {
    const float s = m_scale;
    brush->SetColor(Fg(0.5f));
    target->DrawText(label, (UINT32)wcslen(label), m_labelFormat.get(),
                     {rect.left, rect.top - std::round(17 * s), rect.right,
                      rect.top},
                     brush);
    // A faint grid.
    brush->SetColor(Fg(0.05f));
    target->FillRectangle(rect, brush);
    brush->SetColor(Fg(0.06f));
    for (int i = 1; i < 4; i++) {
        const float y = std::round(rect.top + (rect.bottom - rect.top) * i / 4);
        target->FillRectangle({rect.left, y, rect.right, y + 1}, brush);
    }
    if (values.size() < 2) {
        return;
    }
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    winrt::com_ptr<ID2D1PathGeometry> line;
    winrt::com_ptr<ID2D1PathGeometry> area;
    winrt::com_ptr<ID2D1GeometrySink> lineSink;
    winrt::com_ptr<ID2D1GeometrySink> areaSink;
    if (FAILED(factory->CreatePathGeometry(line.put())) ||
        FAILED(factory->CreatePathGeometry(area.put())) ||
        FAILED(line->Open(lineSink.put())) ||
        FAILED(area->Open(areaSink.put()))) {
        return;
    }
    // The newest at the right edge, the others a step apart each, sliding
    // left as a new one comes.
    const float step = (rect.right - rect.left) / (kUsageHistory - 1);
    const float shift = (float)EaseInOutCubic(1 - m_shift) - 1;
    auto point = [&](size_t i) {
        const float x = rect.right -
                        (values.size() - 1 - i + shift) * step;
        const float y =
            rect.bottom - (rect.bottom - rect.top) *
                              std::clamp(values[i] / top, 0.0f, 1.0f);
        return D2D1::Point2F(x, y);
    };
    lineSink->BeginFigure(point(0), D2D1_FIGURE_BEGIN_HOLLOW);
    areaSink->BeginFigure({point(0).x, rect.bottom}, D2D1_FIGURE_BEGIN_FILLED);
    areaSink->AddLine(point(0));
    for (size_t i = 1; i < values.size(); i++) {
        lineSink->AddLine(point(i));
        areaSink->AddLine(point(i));
    }
    areaSink->AddLine({point(values.size() - 1).x, rect.bottom});
    lineSink->EndFigure(D2D1_FIGURE_END_OPEN);
    areaSink->EndFigure(D2D1_FIGURE_END_CLOSED);
    lineSink->Close();
    areaSink->Close();
    target->PushAxisAlignedClip(rect, D2D1_ANTIALIAS_MODE_ALIASED);
    brush->SetColor(D2D1::ColorF(color.r, color.g, color.b, 0.18f));
    target->FillGeometry(area.get(), brush);
    brush->SetColor(color);
    target->DrawGeometry(line.get(), brush, std::max(1.0f, 1.5f * s));
    target->PopAxisAlignedClip();
}

void UsagePanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!m_titleFormat || !m_labelFormat || !m_valueFormat || !m_tabFormat) {
        return;
    }
    const float s = m_scale;
    DrawTabs(target, brush);
    std::wstring title = m_kind == Kind::Cpu ? Tr(L"Processor", L"Processador")
                         : m_kind == Kind::Ram ? Tr(L"Memory", L"Memória")
                         : m_kind == Kind::Net
                             ? Tr(L"Network", L"Rede")
                             : (m_usage.gpuName.empty() ? std::wstring(L"GPU")
                                                        : m_usage.gpuName);
    brush->SetColor(Fg(0.95f));
    target->DrawText(title.c_str(), (UINT32)title.size(), m_titleFormat.get(),
                     m_title, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    const D2D1_COLOR_F blue = D2D1::ColorF(0.35f, 0.62f, 1.0f, 1);
    if (m_kind == Kind::Net) {
        // Each one up to its own peak (not less than 64 KB/s: a line of a few
        // bytes shouldn't look like a full graph).
        auto top = [](const std::vector<float>& history) {
            float peak = 64 * 1024;
            for (float rate : history) {
                peak = std::max(peak, rate * 1.15f);
            }
            return peak;
        };
        if (m_graphs.size() > 1) {
            DrawGraph(target, brush, m_graphs[0], g_netDownHistory,
                      top(g_netDownHistory), blue,
                      Tr(L"Download", L"Recebendo"));
            DrawGraph(target, brush, m_graphs[1], g_netUpHistory,
                      top(g_netUpHistory), D2D1::ColorF(1.0f, 0.45f, 0.2f, 1),
                      Tr(L"Upload", L"Enviando"));
        }
        const float hover =
            Hover(HoverKey(6650, kTaskManagerHit), m_hover == kTaskManagerHit);
        const float radius = (m_taskManager.bottom - m_taskManager.top) / 2;
        brush->SetColor(Fg(0.07f + 0.08f * hover));
        GlassFill(target, {m_taskManager, radius, radius}, brush);
        const PCWSTR label = Tr(L"Task Manager", L"Gerenciador de Tarefas");
        brush->SetColor(Fg(0.95f));
        target->DrawText(label, (UINT32)wcslen(label), m_tabFormat.get(),
                         m_taskManager, brush);
    } else if (!m_graphs.empty()) {
        DrawGraph(target, brush, m_graphs[0],
                  m_usage.history[m_kind == Kind::Cpu   ? 0
                                  : m_kind == Kind::Ram ? 1
                                                        : 2],
                  100, blue, Tr(L"Utilization", L"Utilização"));
    }
    if (m_kind == Kind::Gpu && m_graphs.size() > 1) {
        DrawGraph(target, brush, m_graphs[1], m_usage.history[3], 100,
                  D2D1::ColorF(1.0f, 0.45f, 0.2f, 1),
                  Tr(L"Temperature", L"Temperatura"));
    }
    const auto tiles = Tiles();
    for (size_t i = 0; i < tiles.size() && i < m_tiles.size(); i++) {
        const D2D1_RECT_F& rect = m_tiles[i];
        const float radius = std::round(10 * s);
        brush->SetColor(Fg(0.07f));
        GlassFill(target, {rect, radius, radius}, brush);
        const float inner = std::round(12 * s);
        const TileText& text =
            TileTextOf(i, tiles[i], rect.right - rect.left - inner * 2);
        if (text.labelLayout) {
            brush->SetColor(Fg(0.55f));
            target->DrawTextLayout({rect.left + inner,
                                    rect.top + std::round(8 * s)},
                                   text.labelLayout.get(), brush);
        }
        if (text.valueLayout) {
            brush->SetColor(Fg(0.95f));
            target->DrawTextLayout({rect.left + inner,
                                    rect.top + std::round(25 * s)},
                                   text.valueLayout.get(), brush);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// Notes, tasks and keyboard shortcuts: the user's own, kept by the mod (a
// value each, a line per entry, its fields tab-separated with tabs, new
// lines and backslashes escaped), in panels out of their items on the pill
// or their buttons in the control center.

std::wstring EscapeField(const std::wstring& text) {
    std::wstring escaped;
    for (WCHAR c : text) {
        if (c == L'\\') {
            escaped += L"\\\\";
        } else if (c == L'\n') {
            escaped += L"\\n";
        } else if (c == L'\t') {
            escaped += L"\\t";
        } else if (c != L'\r') {
            escaped += c;
        }
    }
    return escaped;
}

std::wstring UnescapeField(const std::wstring& text) {
    std::wstring plain;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == L'\\' && i + 1 < text.size()) {
            const WCHAR next = text[++i];
            plain += next == L'n' ? L'\n' : next == L't' ? L'\t' : next;
        } else {
            plain += text[i];
        }
    }
    return plain;
}

// The entries of a text, each with `fields` fields (the last `optional`
// of them missing in the entries older versions kept).
std::vector<std::vector<std::wstring>> ParseRecords(const std::wstring& value,
                                                    size_t fields,
                                                    size_t optional = 0) {
    std::vector<std::vector<std::wstring>> records;
    for (PCWSTR line = value.data(); *line;) {
        PCWSTR end = wcschr(line, L'\n');
        const std::wstring text =
            end ? std::wstring(line, end) : std::wstring(line);
        line = end ? end + 1 : line + wcslen(line);
        std::vector<std::wstring> record;
        size_t at = 0;
        while (record.size() + 1 < fields + optional) {
            const size_t tab = text.find(L'\t', at);
            if (tab == std::wstring::npos) {
                break;
            }
            record.push_back(UnescapeField(text.substr(at, tab - at)));
            at = tab + 1;
        }
        if (record.size() + 1 >= fields) {
            record.push_back(UnescapeField(text.substr(at)));
            records.push_back(std::move(record));
        }
    }
    return records;
}

// The entries of a value (see ParseRecords).
std::vector<std::vector<std::wstring>> LoadRecords(
    PCWSTR name,
    size_t fields,
    size_t room = 256 * 1024,
    size_t optional = 0) {
    return ParseRecords(GetWholeStringValue(name, room), fields, optional);
}

std::wstring RecordsText(
    const std::vector<std::vector<std::wstring>>& records) {
    std::wstring value;
    for (const auto& record : records) {
        for (size_t i = 0; i < record.size(); i++) {
            value += (i ? L"\t" : L"") + EscapeField(record[i]);
        }
        value += L"\n";
    }
    return value;
}

void SaveRecords(PCWSTR name,
                 const std::vector<std::vector<std::wstring>>& records) {
    SetStoredString(name, RecordsText(records).c_str());
}

// Now, as a number that also serves as an ID.
long long NowStamp() {
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    return ((long long)now.dwHighDateTime << 32) | now.dwLowDateTime;
}

// "06/10/2026 17:38", in the user's format.
std::wstring StampText(long long stamp) {
    FILETIME utc{(DWORD)stamp, (DWORD)(stamp >> 32)};
    FILETIME local;
    SYSTEMTIME time;
    if (!FileTimeToLocalFileTime(&utc, &local) ||
        !FileTimeToSystemTime(&local, &time)) {
        return {};
    }
    return DateText(time, nullptr, DATE_SHORTDATE) + L"  " +
           FormatClockTime(time, false);
}

constexpr WCHAR kGlyphNote = 0xE70B;
constexpr WCHAR kGlyphTasks = 0xE9D5;
constexpr WCHAR kGlyphKeyboardShortcuts = 0xE765;
constexpr WCHAR kGlyphCopy = 0xE8C8;
constexpr WCHAR kGlyphPencil = 0xE70F;
constexpr WCHAR kGlyphAdd = 0xE710;

// A panel with text boxes: their look, their caret (blinking a few seconds
// after typing, then steady, so nothing is drawn while nothing happens), and
// scrolling lists.
class EditingPanel : public Panel {
   protected:
    // Makes the formats again when the scale or the fonts changed (and says
    // so).
    bool PrepareFormats(float scale) {
        if (!FormatsStale(scale)) {
            return false;
        }
        m_titleFormat = MakeFormat(L"Segoe UI Variable Text",
                                   DWRITE_FONT_WEIGHT_SEMI_BOLD, 14 * scale,
                                   DWRITE_TEXT_ALIGNMENT_LEADING);
        m_textFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       13 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_boldFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_SEMI_BOLD,
                       13 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_smallFormat =
            MakeFormat(L"Segoe UI Variable Text", DWRITE_FONT_WEIGHT_NORMAL,
                       11 * scale, DWRITE_TEXT_ALIGNMENT_LEADING);
        m_buttonFormat = MakeFormat(L"Segoe UI Variable Text",
                                    DWRITE_FONT_WEIGHT_SEMI_BOLD, 12 * scale);
        m_iconFormat = MakeFormat(IconFont(),
                                  DWRITE_FONT_WEIGHT_NORMAL, 13 * scale);
        m_bigIconFormat = MakeFormat(IconFont(),
                                     DWRITE_FONT_WEIGHT_NORMAL, 15 * scale);
        return true;
    }
    bool Ready() const {
        return m_titleFormat && m_textFormat && m_boldFormat && m_smallFormat &&
               m_buttonFormat && m_iconFormat && m_bigIconFormat;
    }

    // The caret blinks a moment after typing (`moving`: something else
    // moves too, drawn at full rate then).
    bool AnimateTyping(bool typing, bool moving) {
        const bool blinking = typing && CaretBlinking();
        m_idleMotion = blinking && !moving;
        return blinking || moving;
    }

    // The button at the top of a list ("+ New task"): lit under the mouse, a
    // plus (a pencil while one is changed) and its text.
    void DrawNewButton(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& rect,
                       bool hover,
                       bool editing,
                       PCWSTR text,
                       IDWriteTextFormat* format) {
        const float s = m_scale;
        const float lit = Hover(rect, hover);
        const float radius = std::round(9 * s);
        if (lit > 0.01f) {
            brush->SetColor(Fg(0.08f * lit));
            GlassFill(target, {rect, radius, radius}, brush);
        }
        brush->SetColor(Fg(0.95f));
        DrawGlyph(target, editing ? &kGlyphPencil : &kGlyphAdd, 1,
                  m_bigIconFormat.get(),
                  {rect.left, rect.top, rect.left + std::round(28 * s),
                   rect.bottom},
                  brush);
        target->DrawText(text, (UINT32)wcslen(text), format,
                         {rect.left + std::round(28 * s), rect.top,
                          rect.right, rect.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    // A box: its frame (blue while typing in it), what's typed (wrapped,
    // following the caret) or its hint, and the caret.
    void DrawTextBox(ID2D1RenderTarget* target,
                     ID2D1SolidColorBrush* brush,
                     const D2D1_RECT_F& box,
                     const std::wstring& text,
                     TextEdit& edit,
                     PCWSTR hint,
                     bool focused) {
        DrawEditBox(target, brush, box, text, edit, hint, focused,
                    m_textFormat.get(), false);
    }

    // A rounded button: blue when it's the main one, lighter under the
    // mouse.
    void DrawButton(ID2D1RenderTarget* target,
                    ID2D1SolidColorBrush* brush,
                    const D2D1_RECT_F& rect,
                    PCWSTR text,
                    bool main,
                    bool hover,
                    float opacity = 1) {
        const float radius = std::round(9 * m_scale);
        const float lit = Hover(rect, hover);
        if (main) {
            brush->SetColor(
                Accent((1.0f - 0.15f * lit) * opacity));
        } else {
            brush->SetColor(Fg((0.1f + 0.07f * lit) * opacity));
        }
        GlassFill(target, {rect, radius, radius}, brush);
        brush->SetColor(main ? AccentInk(opacity)
                             : Fg(0.9f * opacity));
        target->DrawText(text, (UINT32)wcslen(text), m_buttonFormat.get(), rect,
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    // A small icon button (copy, edit, delete), lit under the mouse.
    void DrawIconButton(ID2D1RenderTarget* target,
                        ID2D1SolidColorBrush* brush,
                        const D2D1_RECT_F& rect,
                        WCHAR glyph,
                        bool hover,
                        float rest = 0.45f) {
        const float lit = Hover(rect, hover);
        if (lit > 0.01f) {
            const float radius = (rect.bottom - rect.top) / 2;
            brush->SetColor(Fg(0.1f * lit));
            GlassFill(target, {rect, radius, radius}, brush);
        }
        brush->SetColor(Fg(rest + (0.95f - rest) * lit));
        DrawGlyph(target, &glyph, 1, m_iconFormat.get(), rect, brush);
    }

    // Rows growing in (added) and shrinking away (removed), fading.
    struct RowMotion {
        long long id;
        double room;
        double velocity;
        bool leaving;
    };
    float RowRoom(long long id) const {
        for (const auto& motion : m_rowMotions) {
            if (motion.id == id) {
                return (float)std::clamp(motion.room, 0.0, 1.0);
            }
        }
        return 1;
    }
    bool RowLeaving(long long id) const {
        return std::any_of(
            m_rowMotions.begin(), m_rowMotions.end(),
            [id](const RowMotion& motion) { return motion.id == id && motion.leaving; });
    }
    void RowArrives(long long id) {
        m_rowMotions.push_back({id, 0, 0, false});
        StartIslandAnimation();
    }
    void RowLeaves(long long id) {
        for (auto& motion : m_rowMotions) {
            if (motion.id == id) {
                motion.leaving = true;
                StartIslandAnimation();
                return;
            }
        }
        m_rowMotions.push_back({id, 1, 0, true});
        StartIslandAnimation();
    }
    // Moves them; the ones gone out are given back (to remove for good).
    bool AnimateRows(double dt, std::vector<long long>* gone) {
        bool moving = false;
        for (size_t i = 0; i < m_rowMotions.size();) {
            RowMotion& motion = m_rowMotions[i];
            const bool moves = SpringTowards(
                motion.room, motion.velocity, motion.leaving ? 0 : 1,
                motion.leaving ? 0.3 : 0.42, dt,
                motion.leaving ? 1.0 : kBounceDamping);
            if (moves) {
                moving = true;
                i++;
                continue;
            }
            if (motion.leaving) {
                gone->push_back(motion.id);
            }
            m_rowMotions.erase(m_rowMotions.begin() + i);
        }
        return moving;
    }
    std::vector<RowMotion> m_rowMotions;

    // The most a list panel takes: the room there, up to about two thirds
    // of the screen (longer lists scroll).
    float ListMaxHeight() const {
        const float screen = (float)(m_monitorRect.bottom - m_monitorRect.top);
        return std::min(MaxHeight(),
                        std::max(std::round(320 * m_scale), screen * 0.62f));
    }
    // A point on the panel, in the list (when it's over it).
    bool ListPoint(POINT pt, POINT* inList) const {
        if (!PointInRect(pt, m_listViewport)) {
            return false;
        }
        *inList = {pt.x, (LONG)(pt.y - m_listViewport.top + m_scroll.Offset())};
        return true;
    }

    winrt::com_ptr<IDWriteTextFormat> m_titleFormat;
    winrt::com_ptr<IDWriteTextFormat> m_textFormat;
    winrt::com_ptr<IDWriteTextFormat> m_boldFormat;
    winrt::com_ptr<IDWriteTextFormat> m_smallFormat;
    winrt::com_ptr<IDWriteTextFormat> m_buttonFormat;
    winrt::com_ptr<IDWriteTextFormat> m_iconFormat;
    winrt::com_ptr<IDWriteTextFormat> m_bigIconFormat;
    D2D1_RECT_F m_listViewport{};
    SmoothScroll m_scroll;
};

////////////////////////////////////////////////////////////////////////////////
// Notes: a box to write one (Enter makes a new line, Ctrl+Enter adds it),
// and the notes under it, newest first: the pencil (or a click) edits one,
// the copy button copies it, the "x" deletes it.

struct Note {
    long long id = 0;
    long long stamp = 0;
    std::wstring text;
};
constexpr size_t kMaxNotes = 100;
constexpr size_t kMaxNoteLength = 2000;
// A topic's mark, at the start of a line.
constexpr WCHAR kTopicMark[] = L"\u2022 ";
constexpr float kNotesWidth = 440;
// The lines of a note shown in the list.
constexpr int kNoteLinesShown = 3;

