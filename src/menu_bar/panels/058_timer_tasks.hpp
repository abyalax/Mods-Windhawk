#pragma once
class NotesPanel : public EditingPanel {
   protected:
    void Prepare(float scale) override {
        PrepareFormats(scale);
        Load();
        Layout();
    }

    void OnOpen() override {
        m_hover = {};
        m_scroll.Reset();
        m_edit.caret = m_text.size();
        g_lastTyped = NowSeconds();
        Layout();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }
    bool OnMouseLeave() override {
        return SetHover(m_hover, Hit{});
    }
    bool OnMouseDown(POINT pt) override {
        if (PointInRect(pt, m_box)) {
            EditTextClick(m_text, m_edit, pt);
            return true;
        }
        return false;
    }
    bool OnMouseUp(POINT pt) override {
        const Hit hit = HitTest(pt);
        switch (hit.part) {
            case Part::Add:
                Add();
                return true;
            case Part::Cancel:
                StopEditing();
                return true;
            case Part::Topic:
                ToggleTopic();
                return true;
            case Part::Copy:
                if (const Note* note = Find(hit.id)) {
                    CopyTextToClipboard(m_hwnd, note->text);
                    m_copiedId = hit.id;
                    m_copiedAt = NowSeconds();
                    StartIslandAnimation();
                }
                return true;
            case Part::Delete:
                // It shrinks away, then goes.
                if (m_editingId == hit.id) {
                    StopEditing();
                }
                RowLeaves(hit.id);
                return true;
            case Part::Row:
            case Part::Edit:
                if (const Note* note = Find(hit.id);
                    note && !RowLeaving(hit.id)) {
                    m_editingId = note->id;
                    m_text = note->text;
                    m_edit.Reset();
                    m_edit.caret = m_text.size();
                    g_lastTyped = NowSeconds();
                    Layout();
                }
                return true;
            default:
                return false;
        }
    }
    bool OnWheel(int delta) override {
        const POINT pt = CursorInContent();
        if (PointInRect(pt, m_box)) {
            EditTextWheel(m_edit, delta);
            return true;
        }
        return m_scroll.Wheel(delta, std::round(60 * m_scale));
    }
    bool OnKey(WPARAM key) override {
        if (key == VK_ESCAPE && m_editingId) {
            StopEditing();
            return true;
        }
        return EditTextKey(m_text, m_edit, key);
    }
    bool OnChar(WCHAR c) override {
        // Enter: a new line (going on with a topic, or ending the topics on
        // an empty one); Ctrl+Enter: added (or saved).
        if (c == 0x0A) {
            Add();
            return true;
        }
        if (c == 0x1B) {
            return false;
        }
        if (c == L'\r' && !m_edit.Selecting()) {
            const size_t start = LineStart();
            const std::wstring mark = kTopicMark;
            if (m_text.compare(start, mark.size(), mark) == 0) {
                if (m_edit.caret == start + mark.size() &&
                    (start + mark.size() == m_text.size() ||
                     m_text[start + mark.size()] == L'\n')) {
                    m_text.erase(start, mark.size());
                    m_edit.caret = start;
                } else {
                    EditTextChar(m_text, m_edit, L'\n', kMaxNoteLength,
                                 m_hwnd);
                    for (WCHAR part : mark) {
                        EditTextChar(m_text, m_edit, part, kMaxNoteLength,
                                     m_hwnd);
                    }
                }
                Layout();
                return true;
            }
        }
        const bool taken = EditTextChar(m_text, m_edit, c == L'\r' ? L'\n' : c,
                                        kMaxNoteLength, m_hwnd);
        if (taken) {
            Layout();
        }
        return taken;
    }
    bool AnimateContents(double dt) override {
        const bool scrolling = m_scroll.Animate(dt);
        const bool copied = m_copiedId && NowSeconds() - m_copiedAt < 1.4;
        if (!copied) {
            m_copiedId = 0;
        }
        std::vector<long long> gone;
        const bool rows = AnimateRows(dt, &gone);
        if (!gone.empty()) {
            std::erase_if(m_notes, [&](const Note& note) {
                return std::find(gone.begin(), gone.end(), note.id) !=
                       gone.end();
            });
            Save();
        }
        if (rows || !gone.empty()) {
            Layout();
        }
        return AnimateTyping(true, scrolling || copied || rows);
    }

   private:
    enum class Part { None, Add, Cancel, Topic, Row, Edit, Copy, Delete };

    // Where the caret's line starts.
    size_t LineStart() const {
        const size_t caret = std::min(m_edit.caret, m_text.size());
        const size_t newLine = caret ? m_text.rfind(L'\n', caret - 1)
                                     : std::wstring::npos;
        return newLine == std::wstring::npos ? 0 : newLine + 1;
    }
    // The caret's line becomes a topic (or stops being one).
    void ToggleTopic() {
        m_edit.anchor = std::wstring::npos;
        const size_t start = LineStart();
        const std::wstring mark = kTopicMark;
        if (m_text.compare(start, mark.size(), mark) == 0) {
            m_text.erase(start, mark.size());
            m_edit.caret = m_edit.caret >= start + mark.size()
                               ? m_edit.caret - mark.size()
                               : start;
        } else if (m_text.size() + mark.size() <= kMaxNoteLength) {
            m_text.insert(start, mark);
            m_edit.caret += mark.size();
        }
        m_edit.follow = true;
        g_lastTyped = NowSeconds();
        Layout();
    }
    struct Hit {
        Part part = Part::None;
        long long id = 0;
        bool operator==(const Hit&) const = default;
    };
    struct Row {
        long long id;
        D2D1_RECT_F rect;
        D2D1_RECT_F edit;
        D2D1_RECT_F copy;
        D2D1_RECT_F remove;
    };

    // Read again as it opens (another island may have changed them).
    void Load() {
        m_notes.clear();
        // (Counted again: one edited on another island, another font.)
        m_lineCounts.clear();
        // (Up to 100 notes of 2000 characters, line breaks written as two.)
        for (const auto& record : LoadRecords(L"notes", 3, 512 * 1024)) {
            m_notes.push_back({_wtoi64(record[0].c_str()),
                               _wtoi64(record[1].c_str()), record[2]});
        }
    }
    void Save() {
        std::vector<std::vector<std::wstring>> records;
        for (const auto& note : m_notes) {
            records.push_back({std::to_wstring(note.id),
                               std::to_wstring(note.stamp), note.text});
        }
        SaveRecords(L"notes", records);
    }
    const Note* Find(long long id) const {
        for (const auto& note : m_notes) {
            if (note.id == id) {
                return &note;
            }
        }
        return nullptr;
    }
    void Add() {
        // Nothing but spaces: nothing to keep.
        if (m_text.find_first_not_of(L" \n\t") == std::wstring::npos) {
            return;
        }
        if (m_editingId) {
            for (auto& note : m_notes) {
                if (note.id == m_editingId) {
                    note.text = m_text;
                    note.stamp = NowStamp();
                }
            }
            std::erase_if(m_lineCounts, [&](const auto& entry) {
                return entry.first == m_editingId;
            });
        } else {
            if (m_notes.size() >= kMaxNotes) {
                m_notes.pop_back();
            }
            const long long now = NowStamp();
            m_notes.insert(m_notes.begin(), {now, now, m_text});
            RowArrives(now);
        }
        Save();
        m_editingId = 0;
        m_text.clear();
        m_edit.Reset();
        m_scroll.Reset();
        Layout();
    }
    void StopEditing() {
        m_editingId = 0;
        m_text.clear();
        m_edit.Reset();
        Layout();
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kNotesWidth * s);
        const float padding = std::round(12 * s);
        const float gap = std::round(8 * s);
        float y = padding;
        m_header = {padding + std::round(4 * s), y, width - padding,
                    y + std::round(26 * s)};
        const float header = std::round(28 * s);
        // "Topics", as wide as its icon and name.
        float topicWidth = std::round(92 * s);
        {
            PCWSTR topics = Tr(L"Topics", L"Tópicos");
            winrt::com_ptr<IDWriteTextLayout> measure;
            if (m_smallFormat &&
                SUCCEEDED(m_dwrite->CreateTextLayout(
                    topics, (UINT32)wcslen(topics), m_smallFormat.get(), 1000,
                    header, measure.put()))) {
                DWRITE_TEXT_METRICS metrics{};
                measure->GetMetrics(&metrics);
                topicWidth = std::round(28 * s) + std::ceil(metrics.width) +
                             std::round(12 * s);
            }
        }
        m_topic = {width - padding - topicWidth, y, width - padding,
                   y + header};
        y += std::round(32 * s);
        const float line = std::round(18 * s);
        const float written =
            line * std::max(1, WrappedLineCount(
                                   m_dwrite, m_textFormat.get(),
                                   m_text.empty() ? std::wstring(L" ") : m_text,
                                   width - padding * 2 - std::round(20 * s),
                                   line)) +
            std::round(16 * s) + line;
        const float most = std::max(
            std::round(112 * s),
            std::min(ListMaxHeight() * 0.45f,
                     ListMaxHeight() - y - std::round(170 * s)));
        const float box = std::clamp(written, std::round(112 * s), most);
        m_box = {padding, y, width - padding, y + box};
        y += box;
        // How long it is, of the most it can be.
        m_counter = {padding, y + std::round(2 * s),
                     width - padding - std::round(4 * s),
                     y + std::round(18 * s)};
        y += std::round(18 * s) + std::round(4 * s);
        const float button = std::round(32 * s);
        if (m_editingId) {
            const float half = std::floor((width - padding * 2 - gap) / 2);
            m_cancel = {padding, y, padding + half, y + button};
            m_add = {width - padding - half, y, width - padding, y + button};
        } else {
            m_cancel = {};
            m_add = {padding, y, width - padding, y + button};
        }
        y += button + gap;
        // The notes, scrolling when there are many: each as tall as its
        // first lines (as they're shown), growing in and shrinking away.
        m_rows.clear();
        const float icon = std::round(28 * s);
        const float textWidth =
            width - padding * 2 - icon * 2 - std::round(18 * s);
        float listY = 0;
        for (const auto& note : m_notes) {
            int lines = 1;
            bool counted = false;
            for (const auto& [id, count] : m_lineCounts) {
                if (id == note.id) {
                    lines = count;
                    counted = true;
                }
            }
            if (!counted) {
                lines = std::min(
                    kNoteLinesShown,
                    WrappedLineCount(m_dwrite, m_textFormat.get(), note.text,
                                     textWidth, line));
                m_lineCounts.push_back({note.id, lines});
            }
            const float room = RowRoom(note.id);
            const float row =
                std::max(std::round(30 * s) + line * std::max(lines, 1),
                         icon * 2 + std::round(10 * s)) *
                room;
            const D2D1_RECT_F rect{padding, listY, width - padding,
                                   listY + row};
            const float middle = rect.top + std::round(19 * s);
            m_rows.push_back(
                {note.id, rect,
                 {rect.left + std::round(4 * s), middle - icon / 2,
                  rect.left + std::round(4 * s) + icon, middle + icon / 2},
                 {rect.right - icon - std::round(4 * s),
                  rect.top + std::round(3 * s), rect.right - std::round(4 * s),
                  rect.top + std::round(3 * s) + icon},
                 {rect.right - icon - std::round(4 * s),
                  rect.top + std::round(3 * s) + icon,
                  rect.right - std::round(4 * s),
                  rect.top + std::round(3 * s) + icon * 2}});
            listY += row + std::round(6 * s) * room;
        }
        const float content = m_rows.empty() ? std::round(40 * s)
                                              : listY - std::round(6 * s);
        const float room = std::max(std::round(80 * s),
                                    ListMaxHeight() - y - padding);
        const float viewport = std::min(content, room);
        m_listViewport = {0, y, width, y + viewport};
        m_scroll.SetSizes(viewport, content);
        y += viewport + padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    // A note's first lines laid out, and when it was written, made once a
    // version (scrolling only moves them).
    struct NoteView {
        long long id;
        long long stamp;
        float width;
        float scale;
        std::wstring when;
        winrt::com_ptr<IDWriteTextLayout> layout;
    };
    const NoteView& ViewOf(const Note& note, float width) {
        for (auto& view : m_noteViews) {
            if (view.id == note.id) {
                if (view.stamp == note.stamp && view.width == width &&
                    view.scale == m_scale) {
                    return view;
                }
                view = MakeView(note, width);
                return view;
            }
        }
        if (m_noteViews.size() > kMaxNotes * 2) {
            m_noteViews.clear();
        }
        return m_noteViews.emplace_back(MakeView(note, width));
    }
    NoteView MakeView(const Note& note, float width) {
        NoteView view{note.id, note.stamp, width, m_scale,
                      StampText(note.stamp), nullptr};
        const float line = std::round(18 * m_scale);
        view.layout = WrappedLayout(m_dwrite, m_textFormat.get(), note.text,
                                    width, line * kNoteLinesShown, line);
        if (view.layout) {
            const DWRITE_TRIMMING trimming{
                DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
            winrt::com_ptr<IDWriteInlineObject> ellipsis;
            m_dwrite->CreateEllipsisTrimmingSign(m_textFormat.get(),
                                                 ellipsis.put());
            view.layout->SetTrimming(&trimming, ellipsis.get());
        }
        return view;
    }
    std::vector<NoteView> m_noteViews;

    Hit HitTest(POINT pt) const {
        if (PointInRect(pt, m_add)) {
            return {Part::Add};
        }
        if (PointInRect(pt, m_cancel)) {
            return {Part::Cancel};
        }
        if (PointInRect(pt, m_topic)) {
            return {Part::Topic};
        }
        POINT inList;
        if (!ListPoint(pt, &inList)) {
            return {};
        }
        for (const auto& row : m_rows) {
            if (!PointInRect(inList, row.rect)) {
                continue;
            }
            if (PointInRect(inList, row.copy)) {
                return {Part::Copy, row.id};
            }
            if (PointInRect(inList, row.remove)) {
                return {Part::Delete, row.id};
            }
            if (PointInRect(inList, row.edit)) {
                return {Part::Edit, row.id};
            }
            return {Part::Row, row.id};
        }
        return {};
    }

    std::vector<Note> m_notes;
    // How many lines each note shows (measured once a version).
    std::vector<std::pair<long long, int>> m_lineCounts;
    std::wstring m_text;
    TextEdit m_edit;
    long long m_editingId = 0;
    long long m_copiedId = 0;
    double m_copiedAt = 0;
    Hit m_hover;
    D2D1_RECT_F m_header{}, m_box{}, m_add{}, m_cancel{}, m_topic{},
        m_counter{};
    std::vector<Row> m_rows;
};

void NotesPanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!Ready()) {
        return;
    }
    const float s = m_scale;
    // The note icon, the title and how many.
    brush->SetColor(D2D1::ColorF(1.0f, 0.8f, 0.25f, 1));
    DrawGlyph(target, &kGlyphNote, 1, m_bigIconFormat.get(),
              {m_header.left - std::round(4 * s), m_header.top,
               m_header.left + std::round(20 * s), m_header.bottom},
              brush);
    std::wstring title = Tr(L"Notes", L"Anotações");
    if (!m_notes.empty()) {
        title += L"  ·  " + std::to_wstring(m_notes.size());
    }
    brush->SetColor(Fg(0.95f));
    target->DrawText(title.c_str(), (UINT32)title.size(), m_titleFormat.get(),
                     {m_header.left + std::round(24 * s), m_header.top,
                      m_header.right, m_header.bottom},
                     brush);
    // Topics: the caret's line gets a "•" (Enter goes on with them).
    {
        const float lit = Hover(m_topic, m_hover.part == Part::Topic);
        const float radius = (m_topic.bottom - m_topic.top) / 2;
        brush->SetColor(Fg(0.08f + 0.08f * lit));
        GlassFill(target, {m_topic, radius, radius}, brush);
        const WCHAR list = 0xE8FD;
        brush->SetColor(Fg(0.9f));
        DrawGlyph(target, &list, 1, m_iconFormat.get(),
                  {m_topic.left + std::round(4 * s), m_topic.top,
                   m_topic.left + std::round(28 * s), m_topic.bottom},
                  brush);
        PCWSTR topics = Tr(L"Topics", L"Tópicos");
        target->DrawText(topics, (UINT32)wcslen(topics), m_smallFormat.get(),
                         {m_topic.left + std::round(28 * s), m_topic.top,
                          m_topic.right - std::round(6 * s), m_topic.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    DrawTextBox(target, brush, m_box, m_text, m_edit,
                Tr(L"Type your note here…", L"Escreva sua anotação aqui…"),
                true);
    // How long it is, of the most it can be (red at the limit).
    {
        const std::wstring length = std::to_wstring(m_text.size()) + L" / " +
                                    std::to_wstring(kMaxNoteLength);
        brush->SetColor(m_text.size() >= kMaxNoteLength
                            ? D2D1::ColorF(1.0f, 0.4f, 0.35f, 1)
                        : m_text.size() > kMaxNoteLength * 9 / 10
                            ? D2D1::ColorF(1.0f, 0.75f, 0.3f, 1)
                            : Fg(0.4f));
        DrawAlignedText(target, brush, m_smallFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_TRAILING, length, m_counter);
    }
    const bool empty =
        m_text.find_first_not_of(L" \n\t") == std::wstring::npos;
    if (m_editingId) {
        DrawButton(target, brush, m_cancel, Tr(L"Cancel", L"Cancelar"), false,
                   m_hover.part == Part::Cancel);
        DrawButton(target, brush, m_add, Tr(L"Save", L"Salvar"), true,
                   m_hover.part == Part::Add, empty ? 0.5f : 1.0f);
    } else {
        DrawButton(target, brush, m_add,
                   Tr(L"Add note  (Ctrl+Enter)",
                      L"Adicionar anotação  (Ctrl+Enter)"),
                   !empty, m_hover.part == Part::Add);
    }

    if (m_notes.empty()) {
        PCWSTR none = Tr(L"No notes yet", L"Nenhuma anotação ainda");
        brush->SetColor(Fg(0.4f));
        DrawAlignedText(target, brush, m_textFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_CENTER, none, m_listViewport);
        return;
    }
    BeginScrollArea(target, m_listViewport, m_scroll);
    const float top = m_scroll.Offset();
    const float bottom = top + m_listViewport.bottom - m_listViewport.top;
    for (size_t i = 0; i < m_rows.size() && i < m_notes.size(); i++) {
        const Row& row = m_rows[i];
        const Note& note = m_notes[i];
        if (row.rect.bottom < top || row.rect.top > bottom) {
            continue;
        }
        const bool editing = note.id == m_editingId;
        const bool hover = m_hover.id == note.id;
        const float room = RowRoom(note.id);
        if (room < 0.02f) {
            continue;
        }
        // On a layer only while growing in or shrinking away (a layer per
        // row makes scrolling heavy).
        const bool layered = room < 0.999f;
        if (layered) {
            target->PushLayer(
                D2D1::LayerParameters(row.rect, nullptr,
                                      D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                      D2D1::IdentityMatrix(), room),
                nullptr);
        }
        const float radius = std::round(10 * s);
        brush->SetColor(Fg((editing ? 0.12f : 0.06f) +
                           0.05f * Hover(HoverKey(7000, note.id), hover)));
        GlassFill(target, {row.rect, radius, radius}, brush);
        if (editing) {
            brush->SetColor(Accent(0.8f));
            DrawInsetEdge(target, row.rect, radius, brush, 1.5f, 0.75f);
        }
        DrawIconButton(target, brush, row.edit, kGlyphPencil,
                       hover && m_hover.part == Part::Edit, 0.7f);
        // When it was written, then its first lines as written (each line
        // break kept), ending with "…" when there's more.
        const float textLeft = row.edit.right + std::round(6 * s);
        const float textRight = row.copy.left - std::round(4 * s);
        const NoteView& view = ViewOf(note, textRight - textLeft);
        const std::wstring& stamp = view.when;
        brush->SetColor(Fg(0.45f));
        target->DrawText(stamp.c_str(), (UINT32)stamp.size(),
                         m_smallFormat.get(),
                         {textLeft, row.rect.top + std::round(8 * s),
                          textRight, row.rect.top + std::round(24 * s)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        const D2D1_RECT_F textRect{textLeft, row.rect.top + std::round(25 * s),
                                   textRight,
                                   row.rect.bottom - std::round(5 * s)};
        if (IDWriteTextLayout* layout = view.layout.get()) {
            target->PushAxisAlignedClip(textRect, D2D1_ANTIALIAS_MODE_ALIASED);
            brush->SetColor(Fg(0.92f));
            target->DrawTextLayout({textRect.left, textRect.top}, layout, brush,
                                   D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            target->PopAxisAlignedClip();
        }
        // Copied: a check for a moment.
        const bool copied = m_copiedId == note.id;
        DrawIconButton(target, brush, row.copy,
                       copied ? kGlyphCheck : kGlyphCopy,
                       hover && m_hover.part == Part::Copy,
                       copied ? 0.95f : 0.5f);
        DrawIconButton(target, brush, row.remove, kGlyphClose,
                       hover && m_hover.part == Part::Delete, 0.35f);
        if (layered) {
            target->PopLayer();
        }
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_listViewport, m_scroll);
}

////////////////////////////////////////////////////////////////////////////////
// Tasks: "+ New task" (a box: Enter adds it, Escape gives up), the ones in
// progress, then the last completed ones, dimmed; the circle completes one
// (its check fills, then it slides down to the completed ones) or brings it
// back; editing and deleting show under the mouse.

struct Task {
    long long id = 0;
    long long stamp = 0;
    bool done = false;
    std::wstring title;
    // The day it is due (yyyymmdd), or 0 for none (islandTaskDates).
    int due = 0;
    // Its color (#7776): its place in kTaskColors plus one, 0 for none.
    int color = 0;
};
constexpr size_t kMaxTasks = 200;
constexpr size_t kMaxTaskLength = 300;
// Completed ones kept (the oldest go).
constexpr size_t kMaxDoneTasks = 10;
constexpr float kTasksWidth = 440;
// A checked task: its check fills, then it goes down to the completed ones.
constexpr double kTaskCheckSeconds = 0.28;
constexpr double kTaskCompleteSeconds = 0.6;
constexpr WCHAR kGlyphDelete = 0xE74D;
constexpr WCHAR kGlyphTaskDate = 0xE787;
constexpr WCHAR kGlyphChevronUp = 0xE70E;
// The colors a task can be given (#7776), macOS's: red, orange, yellow,
// green, teal, blue, purple and pink.
constexpr int kTaskColors[] = {0xFF453A, 0xFF9F0A, 0xFFD60A, 0x30D158,
                               0x64D2FF, 0x0A84FF, 0xBF5AF2, 0xFF375F};

// A task's color (Task::color) as 0xRRGGBB, or -1 for none.
int TaskColorRgb(int color) {
    return color >= 1 && color <= (int)std::size(kTaskColors)
               ? kTaskColors[color - 1]
               : -1;
}

// Its color at the end of the stamp field, after "#" (see TaskStampField):
// older versions read only the stamp and the day, so they still load such a
// task, only without its color.
std::wstring TaskColorField(int color) {
    return TaskColorRgb(color) >= 0 ? L"#" + std::to_wstring(color)
                                    : std::wstring();
}

int ParseTaskColorField(const std::wstring& field) {
    const size_t hash = field.find(L'#');
    if (hash == std::wstring::npos) {
        return 0;
    }
    const int color = _wtoi(field.c_str() + hash + 1);
    return TaskColorRgb(color) >= 0 ? color : 0;
}

// Whether tasks can be given a day (islandTaskDates, #7195).
bool TaskDatesOn() {
    return g_settings.islandTaskDates;
}

// A day as yyyymmdd. They are counted from 1970 to add and to compare them
// (no time zones or daylight saving in the way).
long long DueDays(int due) {
    int year = due / 10000;
    const int month = due / 100 % 100;
    const int day = due % 100;
    year -= month <= 2 ? 1 : 0;
    const long long era = (year >= 0 ? year : year - 399) / 400;
    const long long yoe = year - era * 400;
    const long long doy =
        (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

int DueOfDays(long long days) {
    days += 719468;
    const long long era = (days >= 0 ? days : days - 146096) / 146097;
    const long long doe = days - era * 146097;
    const long long yoe =
        (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    const long long day = doy - (153 * mp + 2) / 5 + 1;
    const long long month = mp < 10 ? mp + 3 : mp - 9;
    const long long year = yoe + era * 400 + (month <= 2 ? 1 : 0);
    return (int)(year * 10000 + month * 100 + day);
}

int DueAddDays(int due, int days) {
    return DueOfDays(DueDays(due) + days);
}

bool DueValid(int due) {
    const int year = due / 10000;
    const int month = due / 100 % 100;
    return year >= 1970 && year <= 2999 && month >= 1 && month <= 12 &&
           due % 100 >= 1 && due % 100 <= DaysInMonth(year, month);
}

int TodayDue() {
    SYSTEMTIME now;
    GetLocalTime(&now);
    return now.wYear * 10000 + now.wMonth * 100 + now.wDay;
}

// How a day reads under a task: "Today", "Tomorrow", "Yesterday", the
// weekday within the next week, otherwise the date (with the year when it
// isn't this year's).
std::wstring TaskDueText(int due, int today) {
    const long long away = DueDays(due) - DueDays(today);
    if (away == 0) {
        return Tr(L"Today", L"Hoje");
    }
    if (away == 1) {
        return Tr(L"Tomorrow", L"Amanhã");
    }
    if (away == -1) {
        return Tr(L"Yesterday", L"Ontem");
    }
    const SYSTEMTIME day{(WORD)(due / 10000), (WORD)(due / 100 % 100), 0,
                         (WORD)(due % 100)};
    if (away > 1 && away < 7) {
        return DateText(day, L"dddd");
    }
    if (due / 10000 == today / 10000) {
        return DateText(day, MonthDayPicture(true).c_str());
    }
    return DateText(day, nullptr, DATE_SHORTDATE);
}

// A task's second field: its stamp, and after "@" the day it is due. Older
// versions read the stamp's digits (_wtoi64) and leave the rest, so they
// still load such a task, only without its day.
std::wstring TaskStampField(long long stamp, int due) {
    return std::to_wstring(stamp) +
           (due ? L"@" + std::to_wstring(due) : std::wstring());
}

void ParseTaskStampField(const std::wstring& field,
                         long long* stamp,
                         int* due) {
    *stamp = _wtoi64(field.c_str());
    *due = 0;
    const size_t at = field.find(L'@');
    if (at != std::wstring::npos) {
        const int day = _wtoi(field.c_str() + at + 1);
        *due = DueValid(day) ? day : 0;
    }
}

// The ones in progress as they are listed: with the dates on, the dated
// ones first by day (the soonest on top), the rest after, in their order.
std::vector<const Task*> TasksInProgress(const std::vector<Task>& tasks,
                                         bool dates) {
    std::vector<const Task*> list;
    for (const auto& task : tasks) {
        if (!task.done) {
            list.push_back(&task);
        }
    }
    if (dates) {
        std::stable_sort(list.begin(), list.end(),
                         [](const Task* a, const Task* b) {
                             constexpr int kNone =
                                 std::numeric_limits<int>::max();
                             return (a->due ? a->due : kNone) <
                                    (b->due ? b->due : kNone);
                         });
    }
    return list;
}

// As saved ("tasks"); also read by the calendar (see TasksWithDates).
std::vector<Task> LoadTaskList() {
    std::vector<Task> tasks;
    for (const auto& record : LoadRecords(L"tasks", 4)) {
        Task task;
        task.id = _wtoi64(record[0].c_str());
        ParseTaskStampField(record[1], &task.stamp, &task.due);
        task.done = record[2] == L"1";
        task.title = record[3];
        task.color = ParseTaskColorField(record[1]);
        tasks.push_back(std::move(task));
    }
    // The ones in progress first, then the completed ones (as kept),
    // only the latest of those.
    std::stable_partition(tasks.begin(), tasks.end(),
                          [](const Task& task) { return !task.done; });
    size_t doneCount = 0;
    std::erase_if(tasks, [&](const Task& t) {
        return t.done && ++doneCount > kMaxDoneTasks;
    });
    return tasks;
}

void SaveTaskList(const std::vector<Task>& tasks) {
    std::vector<std::vector<std::wstring>> records;
    for (const auto& task : tasks) {
        records.push_back({std::to_wstring(task.id),
                           TaskStampField(task.stamp, task.due) +
                               TaskColorField(task.color),
                           task.done ? L"1" : L"0", task.title});
    }
    SaveRecords(L"tasks", records);
}

// Completed (the first of the completed ones) or back in progress (the last
// of the ones in progress); only the latest completed ones kept.
void MoveTaskIn(std::vector<Task>& tasks, long long id, bool done) {
    const auto found =
        std::find_if(tasks.begin(), tasks.end(),
                     [&](const Task& task) { return task.id == id; });
    if (found == tasks.end()) {
        return;
    }
    Task task = std::move(*found);
    tasks.erase(found);
    task.done = done;
    tasks.insert(std::find_if(tasks.begin(), tasks.end(),
                              [](const Task& t) { return t.done; }),
                 std::move(task));
    size_t doneCount = 0;
    std::erase_if(tasks, [&](const Task& t) {
        return t.done && ++doneCount > kMaxDoneTasks;
    });
}

// The tasks with a day, for the calendar (islandCalendarTasks).
std::vector<TaskDay> TasksWithDates() {
    std::vector<TaskDay> days;
    for (const auto& task : LoadTaskList()) {
        if (task.due) {
            days.push_back({task.id, task.due, task.done, task.title,
                            TaskColorRgb(task.color)});
        }
    }
    return days;
}

// A task ticked in the calendar.
void SetTaskDone(long long id, bool done) {
    std::vector<Task> tasks = LoadTaskList();
    MoveTaskIn(tasks, id, done);
    SaveTaskList(tasks);
}

class TasksPanel : public EditingPanel {
   protected:
    void Prepare(float scale) override {
        if (PrepareFormats(scale)) {
            m_titleWidths.clear();
        }
        Load();
        Layout();
    }

    void OnOpen() override {
        m_hover = {};
        m_scroll.Reset();
        m_rowY.clear();
        m_recolored.clear();
        StopTyping();
    }

    void Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) override;

    bool OnMouseMove(POINT pt) override {
        return SetHover(m_hover, HitTest(pt));
    }
    bool OnMouseLeave() override {
        return SetHover(m_hover, Hit{});
    }
    bool OnMouseDown(POINT pt) override {
        if (m_typing && PointInRect(pt, m_box)) {
            EditTextClick(m_text, m_edit, pt);
            return true;
        }
        return false;
    }
    bool OnMouseUp(POINT pt) override {
        const Hit hit = HitTest(pt);
        switch (hit.part) {
            case Part::New:
                StartTyping(0);
                return true;
            case Part::Add:
                Commit();
                return true;
            case Part::Cancel:
                StopTyping();
                return true;
            case Part::Check:
                Toggle(hit.id);
                return true;
            case Part::Edit:
                StartTyping(hit.id);
                return true;
            case Part::ColorPick:
                m_color = (int)hit.id;
                return true;
            case Part::DateToggle:
                m_pickOpen = !m_pickOpen;
                if (m_pickOpen) {
                    const int shown = m_due ? m_due : TodayDue();
                    m_pickYear = shown / 10000;
                    m_pickMonth = shown / 100 % 100;
                }
                Layout();
                StartIslandAnimation();
                return true;
            case Part::DateToday:
            case Part::DateTomorrow:
            case Part::DateClear:
            case Part::PickDay:
                if (hit.part == Part::PickDay) {
                    m_due = (int)hit.id;
                } else if (hit.part == Part::DateClear) {
                    m_due = 0;
                } else {
                    m_due = DueAddDays(
                        TodayDue(), hit.part == Part::DateTomorrow ? 1 : 0);
                }
                m_pickOpen = false;
                Layout();
                StartIslandAnimation();
                return true;
            case Part::PickPrev:
            case Part::PickNext:
                m_pickMonth += hit.part == Part::PickNext ? 1 : -1;
                if (m_pickMonth < 1) {
                    m_pickMonth = 12;
                    m_pickYear--;
                } else if (m_pickMonth > 12) {
                    m_pickMonth = 1;
                    m_pickYear++;
                }
                m_pickYear = std::clamp(m_pickYear, 1970, 2999);
                Layout();
                return true;
            case Part::Delete:
                if (!RowLeaving(hit.id)) {
                    std::erase_if(m_completing, [&](const auto& entry) {
                        return entry.first == hit.id;
                    });
                    m_deleting.push_back(hit.id);
                    RowLeaves(hit.id);
                }
                return true;
            default:
                return false;
        }
    }
    bool OnWheel(int delta) override {
        return m_scroll.Wheel(delta, std::round(60 * m_scale));
    }
    bool OnKey(WPARAM key) override {
        if (!m_typing) {
            return false;
        }
        if (key == VK_ESCAPE) {
            // The month closes first, then the editor.
            if (m_pickOpen) {
                m_pickOpen = false;
                StartIslandAnimation();
            } else {
                StopTyping();
            }
            return true;
        }
        return EditTextKey(m_text, m_edit, key);
    }
    bool OnChar(WCHAR c) override {
        if (!m_typing) {
            // Typing starts a new one.
            if (c >= 0x20) {
                StartTyping(0);
            } else {
                return false;
            }
        }
        if (c == L'\r' || c == 0x0A) {
            Commit();
            return true;
        }
        if (c == 0x1B) {
            return false;
        }
        // One line.
        const bool taken = c != L'\n' && EditTextChar(m_text, m_edit, c,
                                                      kMaxTaskLength, m_hwnd);
        std::replace(m_text.begin(), m_text.end(), L'\n', L' ');
        return taken;
    }
    bool AnimateContents(double dt) override {
        const bool scrolling = m_scroll.Animate(dt);
        // Checked ones, once their check has filled: down to the completed
        // ones.
        const double now = NowSeconds();
        std::vector<long long> finished;
        for (const auto& [id, at] : m_completing) {
            if (now - at >= kTaskCompleteSeconds) {
                finished.push_back(id);
            }
        }
        for (long long id : finished) {
            std::erase_if(m_completing, [&](const auto& entry) {
                return entry.first == id;
            });
            MoveTask(id, true);
        }
        std::vector<long long> gone;
        const bool rows = AnimateRows(dt, &gone);
        for (long long id : gone) {
            if (std::find(m_deleting.begin(), m_deleting.end(), id) !=
                m_deleting.end()) {
                std::erase_if(m_tasks,
                              [&](const Task& task) { return task.id == id; });
            }
            std::erase(m_deleting, id);
        }
        if (!gone.empty() || !finished.empty()) {
            Save();
        }
        if (rows || !gone.empty() || !finished.empty()) {
            Layout();
        }
        // Each row slides to its place (a task moving between the lists,
        // the others making room).
        bool sliding = false;
        for (const auto& row : m_rows) {
            RowY& y = FindRowY(row.id, row.rect.top);
            if (SpringTowards(y.y, y.velocity, row.rect.top, 0.5, dt, 0.92)) {
                sliding = true;
            }
        }
        // The month under the date row opening and closing.
        const bool picking = SpringTowards(m_pickAmount, m_pickVelocity,
                                           m_pickOpen ? 1 : 0, 0.35, dt, 1.0);
        if (picking) {
            Layout();
        }
        return AnimateTyping(m_typing, scrolling || rows || sliding ||
                                           picking || !m_completing.empty());
    }

   private:
    enum class Part {
        None,
        New,
        Add,
        Cancel,
        Check,
        Row,
        Edit,
        Delete,
        // A color of the editor's row (its Task::color, 0 none).
        ColorPick,
        // The date row of the editor: the day (opens the month), "Today",
        // "Tomorrow", none; the month's arrows and a day in it (yyyymmdd).
        DateToggle,
        DateToday,
        DateTomorrow,
        DateClear,
        PickPrev,
        PickNext,
        PickDay
    };
    struct Hit {
        Part part = Part::None;
        long long id = 0;
        bool operator==(const Hit&) const = default;
    };
    struct Row {
        long long id;
        D2D1_RECT_F rect;
        D2D1_RECT_F check;
        D2D1_RECT_F edit;
        D2D1_RECT_F remove;
        bool done;
    };
    // Where each row is drawn (sliding to its place).
    struct RowY {
        long long id;
        double y;
        double velocity;
    };
    RowY& FindRowY(long long id, float target) {
        for (auto& entry : m_rowY) {
            if (entry.id == id) {
                return entry;
            }
        }
        return m_rowY.emplace_back(RowY{id, target, 0});
    }
    float ShownY(const Row& row) const {
        for (const auto& entry : m_rowY) {
            if (entry.id == row.id) {
                return (float)entry.y;
            }
        }
        return row.rect.top;
    }

    // Read again as it opens (another island may have changed them).
    void Load() {
        m_tasks = LoadTaskList();
    }
    void Save() {
        SaveTaskList(m_tasks);
    }
    void MoveTask(long long id, bool done) {
        MoveTaskIn(m_tasks, id, done);
    }
    void Toggle(long long id) {
        const auto found =
            std::find_if(m_tasks.begin(), m_tasks.end(),
                         [&](const Task& task) { return task.id == id; });
        if (found == m_tasks.end() || RowLeaving(id)) {
            return;
        }
        const bool completing =
            std::any_of(m_completing.begin(), m_completing.end(),
                        [&](const auto& entry) { return entry.first == id; });
        if (completing) {
            // Clicked again before it went: it stays.
            std::erase_if(m_completing, [&](const auto& entry) {
                return entry.first == id;
            });
        } else if (!found->done) {
            m_completing.push_back({id, NowSeconds()});
        } else {
            MoveTask(id, false);
            Save();
            Layout();
        }
        StartIslandAnimation();
    }
    void StartTyping(long long id) {
        m_typing = true;
        m_editingId = id;
        m_text.clear();
        m_due = 0;
        m_pickOpen = false;
        m_pickAmount = m_pickVelocity = 0;
        m_color = 0;
        for (const auto& task : m_tasks) {
            if (task.id == id) {
                m_text = task.title;
                m_due = task.due;
                m_color = task.color;
            }
        }
        m_edit.Reset();
        m_edit.caret = m_text.size();
        g_lastTyped = NowSeconds();
        Layout();
        StartIslandAnimation();
    }
    void StopTyping() {
        m_typing = false;
        m_editingId = 0;
        m_text.clear();
        m_edit.Reset();
        m_due = 0;
        m_pickOpen = false;
        m_pickAmount = m_pickVelocity = 0;
        m_color = 0;
        Layout();
    }
    void Commit() {
        const size_t first = m_text.find_first_not_of(L' ');
        if (first == std::wstring::npos) {
            StopTyping();
            return;
        }
        const std::wstring title = m_text.substr(first);
        if (m_editingId) {
            for (auto& task : m_tasks) {
                if (task.id == m_editingId) {
                    task.title = title;
                    if (task.color != m_color) {
                        std::erase_if(m_recolored, [&](const Recolor& r) {
                            return r.id == task.id;
                        });
                        m_recolored.push_back(
                            {task.id, task.color, ++m_recolorCount});
                        task.color = m_color;
                    }
                    if (TaskDatesOn()) {
                        task.due = m_due;
                    }
                }
            }
        } else {
            if (m_tasks.size() >= kMaxTasks) {
                // The oldest completed one goes (or the oldest).
                auto oldest = std::find_if(m_tasks.rbegin(), m_tasks.rend(),
                                           [](const Task& t) { return t.done; });
                m_tasks.erase(oldest != m_tasks.rend()
                                  ? std::next(oldest).base()
                                  : m_tasks.end() - 1);
            }
            const long long now = NowStamp();
            m_tasks.insert(m_tasks.begin(),
                           {now, now, false, title,
                            TaskDatesOn() ? m_due : 0});
            m_tasks.front().color = m_color;
            RowArrives(now);
        }
        Save();
        StopTyping();
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kTasksWidth * s);
        m_colorSwatches.clear();
        m_colorLabel = {};
        const float padding = std::round(12 * s);
        const float gap = std::round(8 * s);
        float y = padding;
        const float header = std::round(30 * s);
        m_new = {padding, y, padding + std::round(150 * s), y + header};
        m_count = {m_new.right, y, width - padding - std::round(4 * s),
                   y + header};
        y += header + gap;
        if (m_typing) {
            m_box = {padding, y, width - padding, y + std::round(36 * s)};
            y += m_box.bottom - m_box.top + gap;
            LayoutDates(y, width, padding, gap);
            LayoutColors(y, width, padding, gap);
            // "Cancel" and "Add" (or "Save").
            const float half = std::floor((width - padding * 2 - gap) / 2);
            m_cancel = {padding, y, padding + half, y + std::round(30 * s)};
            m_add = {width - padding - half, y, width - padding,
                     y + std::round(30 * s)};
            y += std::round(30 * s) + gap;
        } else {
            m_box = m_cancel = m_add = {};
        }
        m_rows.clear();
        const float row = std::round(46 * s);
        const float circle = std::round(28 * s);
        const float button = std::round(28 * s);
        float listY = 0;
        auto addRow = [&](const Task& task) {
            const float room = RowRoom(task.id);
            const D2D1_RECT_F rect{padding, listY, width - padding,
                                   listY + row * room};
            const float middle = rect.top + row * room / 2;
            const D2D1_RECT_F remove{rect.right - std::round(8 * s) - button,
                                     middle - button / 2,
                                     rect.right - std::round(8 * s),
                                     middle + button / 2};
            const D2D1_RECT_F edit{remove.left - std::round(4 * s) - button,
                                   middle - button / 2,
                                   remove.left - std::round(4 * s),
                                   middle + button / 2};
            m_rows.push_back(
                {task.id, rect,
                 {rect.left + std::round(8 * s), middle - circle / 2,
                  rect.left + std::round(8 * s) + circle, middle + circle / 2},
                 edit, remove, task.done});
            listY += (row + std::round(6 * s)) * room;
        };
        size_t inProgress = 0;
        size_t done = 0;
        for (const Task* task : TasksInProgress(m_tasks, TaskDatesOn())) {
            addRow(*task);
            inProgress++;
        }
        for (const auto& task : m_tasks) {
            done += task.done ? 1 : 0;
        }
        m_none = {};
        if (!inProgress) {
            m_none = {padding, listY, width - padding,
                      listY + std::round(44 * s)};
            listY += std::round(44 * s);
        }
        m_doneHeader = {};
        if (done) {
            listY += std::round(4 * s);
            m_doneHeader = {padding, listY, width - padding,
                            listY + std::round(26 * s)};
            listY += std::round(28 * s);
            for (const auto& task : m_tasks) {
                if (task.done) {
                    addRow(task);
                }
            }
        }
        std::erase_if(m_rowY, [&](const RowY& entry) {
            return std::none_of(m_rows.begin(), m_rows.end(),
                                [&](const Row& r) { return r.id == entry.id; });
        });
        const float content = std::max(std::round(44 * s), listY);
        const float room =
            std::max(std::round(80 * s), ListMaxHeight() - y - padding);
        const float viewport = std::min(content, room);
        m_listViewport = {0, y, width, y + viewport};
        m_scroll.SetSizes(viewport, content);
        y += viewport + padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
    }

    // The date row under the box (islandTaskDates): the day (opening the
    // month), none, "Today" and "Tomorrow"; under it the month to pick a day
    // from, opening out of the row (m_pickAmount, 0 to 1).
    void LayoutDates(float& y, float width, float padding, float gap) {
        m_dateButton = m_dateClear = m_dateToday = m_dateTomorrow =
            m_pickArea = m_pickPrev = m_pickNext = m_pickTitle =
                m_pickWeekdays = {};
        m_pickDays.clear();
        if (!TaskDatesOn()) {
            return;
        }
        const float s = m_scale;
        const float row = std::round(30 * s);
        const float space = std::round(6 * s);
        m_dateTomorrow = {width - padding - std::round(92 * s), y,
                          width - padding, y + row};
        m_dateToday = {m_dateTomorrow.left - space - std::round(78 * s), y,
                       m_dateTomorrow.left - space, y + row};
        m_dateClear = {m_dateToday.left - space - row, y,
                       m_dateToday.left - space, y + row};
        m_dateButton = {padding, y, m_dateClear.left - space, y + row};
        y += row + gap;
        const float amount = (float)std::clamp(m_pickAmount, 0.0, 1.0);
        if (amount <= 0.001f) {
            return;
        }
        const float head = std::round(28 * s);
        const float names = std::round(20 * s);
        const float cell = std::round(26 * s);
        const float full = head + names + cell * 6;
        const float top = y;
        m_pickArea = {padding, top, width - padding, top + full * amount};
        m_pickPrev = {padding, top, padding + head, top + head};
        m_pickNext = {width - padding - head, top, width - padding,
                      top + head};
        m_pickTitle = {m_pickPrev.right, top, m_pickNext.left, top + head};
        m_pickWeekdays = {padding, top + head, width - padding,
                          top + head + names};
        const int lead =
            (DayOfWeek(m_pickYear, m_pickMonth, 1) - FirstWeekday() + 7) % 7;
        const float column = (width - padding * 2) / 7;
        for (int day = 1; day <= DaysInMonth(m_pickYear, m_pickMonth);
             day++) {
            const int index = day - 1 + lead;
            const float cellTop = top + head + names + (index / 7) * cell;
            m_pickDays.push_back(
                {m_pickYear * 10000 + m_pickMonth * 100 + day,
                 {padding + (index % 7) * column, cellTop,
                  padding + (index % 7 + 1) * column, cellTop + cell}});
        }
        y += full * amount + gap;
    }

    Hit HitTest(POINT pt) const {
        if (PointInRect(pt, m_new)) {
            return {Part::New};
        }
        if (PointInRect(pt, m_add)) {
            return {Part::Add};
        }
        if (PointInRect(pt, m_cancel)) {
            return {Part::Cancel};
        }
        if (m_typing) {
            if (m_due && PointInRect(pt, m_dateClear)) {
                return {Part::DateClear};
            }
            for (size_t i = 0; i < m_colorSwatches.size(); i++) {
                if (PointInRect(pt, m_colorSwatches[i])) {
                    return {Part::ColorPick, (long long)i};
                }
            }
            if (PointInRect(pt, m_dateToday)) {
                return {Part::DateToday};
            }
            if (PointInRect(pt, m_dateTomorrow)) {
                return {Part::DateTomorrow};
            }
            if (PointInRect(pt, m_dateButton)) {
                return {Part::DateToggle};
            }
            if (m_pickOpen && m_pickAmount > 0.95) {
                if (PointInRect(pt, m_pickPrev)) {
                    return {Part::PickPrev};
                }
                if (PointInRect(pt, m_pickNext)) {
                    return {Part::PickNext};
                }
                for (const auto& [day, rect] : m_pickDays) {
                    if (PointInRect(pt, rect)) {
                        return {Part::PickDay, day};
                    }
                }
            }
        }
        POINT inList;
        if (!ListPoint(pt, &inList)) {
            return {};
        }
        for (const auto& row : m_rows) {
            if (!PointInRect(inList, row.rect)) {
                continue;
            }
            if (PointInRect(inList, row.check)) {
                return {Part::Check, row.id};
            }
            if (PointInRect(inList, row.edit)) {
                return {Part::Edit, row.id};
            }
            if (PointInRect(inList, row.remove)) {
                return {Part::Delete, row.id};
            }
            return {Part::Row, row.id};
        }
        return {};
    }

    // How far a checked task's check has filled (0 to 1), or -1.
    float CheckProgress(long long id) const {
        for (const auto& [taskId, at] : m_completing) {
            if (taskId == id) {
                return (float)std::clamp((NowSeconds() - at) / kTaskCheckSeconds,
                                         0.0, 1.0);
            }
        }
        return -1;
    }

    std::vector<Task> m_tasks;
    // Being checked (their check filling), and being deleted (once out of
    // view).
    std::vector<std::pair<long long, double>> m_completing;
    std::vector<long long> m_deleting;
    std::vector<RowY> m_rowY;
    bool m_typing = false;
    long long m_editingId = 0;
    std::wstring m_text;
    TextEdit m_edit;
    Hit m_hover;
    D2D1_RECT_F m_new{}, m_count{}, m_box{}, m_add{}, m_cancel{}, m_none{},
        m_doneHeader{};
    std::vector<Row> m_rows;
    // The day being given (yyyymmdd, 0 for none), and the month to pick it
    // from (islandTaskDates): open or not, how far open, and which month.
    int m_due = 0;
    bool m_pickOpen = false;
    double m_pickAmount = 0;
    double m_pickVelocity = 0;
    int m_pickYear = 0;
    int m_pickMonth = 0;
    D2D1_RECT_F m_dateButton{}, m_dateClear{}, m_dateToday{},
        m_dateTomorrow{}, m_pickArea{}, m_pickPrev{}, m_pickNext{},
        m_pickTitle{}, m_pickWeekdays{};
    std::vector<std::pair<int, D2D1_RECT_F>> m_pickDays;
    void DrawDates(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush);
    // The color being given (Task::color, #7776), and its row: the label,
    // then "none" and each of kTaskColors (m_colorSwatches[color]).
    int m_color = 0;
    D2D1_RECT_F m_colorLabel{};
    std::vector<D2D1_RECT_F> m_colorSwatches;
    // Tasks whose color was just changed, blending from the one before
    // (each change its own HoverFades key, see TaskTint).
    struct Recolor {
        long long id;
        int from;
        long long key;
    };
    std::vector<Recolor> m_recolored;
    long long m_recolorCount = 0;
    void LayoutColors(float& y, float width, float padding, float gap) {
        const float s = m_scale;
        const float row = std::round(30 * s);
        const float space = std::round(4 * s);
        const int count = (int)std::size(kTaskColors) + 1;
        float x = width - padding - count * row - (count - 1) * space;
        m_colorLabel = {padding, y, x - space, y + row};
        for (int i = 0; i < count; i++) {
            m_colorSwatches.push_back({x, y, x + row, y + row});
            x += row + space;
        }
        y += row + gap;
    }
    // A task's color (its own, or `usual` without one), blending from the
    // one it had for a moment after it was changed.
    D2D1_COLOR_F TaskTint(const Task& task, D2D1_COLOR_F usual) {
        auto of = [&](int color) {
            const int rgb = TaskColorRgb(color);
            return rgb >= 0 ? RgbColor(rgb, usual.a) : usual;
        };
        const D2D1_COLOR_F to = of(task.color);
        for (auto it = m_recolored.begin(); it != m_recolored.end(); ++it) {
            if (it->id != task.id) {
                continue;
            }
            const float t = Hover(HoverKey(7130, it->key), true);
            if (t >= 0.999f) {
                m_recolored.erase(it);
                break;
            }
            const D2D1_COLOR_F from = of(it->from);
            return {from.r + (to.r - from.r) * t, from.g + (to.g - from.g) * t,
                    from.b + (to.b - from.b) * t, usual.a};
        }
        return to;
    }
    void DrawColors(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush);
    // A title's width for the line through it, measured once while its
    // text, room and format stay (the rows draw every frame while they
    // scroll, slide or fill). Below 0: it couldn't be measured.
    struct TitleWidth {
        long long id = 0;
        std::wstring title;
        float room = 0;
        IDWriteTextFormat* format = nullptr;
        float width = -1;
    };
    std::vector<TitleWidth> m_titleWidths;
    float TitleWidthOf(const Task& task, float room) {
        IDWriteTextFormat* format = m_textFormat.get();
        TitleWidth* slot = nullptr;
        for (auto& entry : m_titleWidths) {
            if (entry.id == task.id) {
                slot = &entry;
                break;
            }
        }
        if (slot && slot->width >= 0 && slot->room == room &&
            slot->format == format && slot->title == task.title) {
            return slot->width;
        }
        if (!slot) {
            if (m_titleWidths.size() >= kMaxTasks) {
                m_titleWidths.clear();
            }
            slot = &m_titleWidths.emplace_back();
        }
        float width = -1;
        winrt::com_ptr<IDWriteTextLayout> layout;
        if (SUCCEEDED(m_dwrite->CreateTextLayout(
                task.title.c_str(), (UINT32)task.title.size(), format, room,
                100, layout.put()))) {
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            width = metrics.width;
        }
        *slot = {task.id, task.title, room, format, width};
        return width;
    }
};

void TasksPanel::Draw(ID2D1RenderTarget* target, ID2D1SolidColorBrush* brush) {
    if (!Ready()) {
        return;
    }
    const float s = m_scale;
    // "+ New task" ("Edit task" while one is changed).
    {
        const bool editing = m_typing && m_editingId;
        DrawNewButton(target, brush, m_new, m_hover.part == Part::New, editing,
                      editing ? Tr(L"Edit task", L"Editar tarefa")
                              : Tr(L"New task", L"Nova tarefa"),
                      m_boldFormat.get());
    }
    // How many are left.
    size_t inProgress = 0;
    size_t completed = 0;
    for (const auto& task : m_tasks) {
        (task.done ? completed : inProgress)++;
    }
    {
        const std::wstring count =
            std::to_wstring(inProgress) +
            Tr(L" in progress", L" em andamento");
        brush->SetColor(D2D1::ColorF(0.3f, 0.85f, 0.75f, 1));
        DrawAlignedText(target, brush, m_smallFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_TRAILING, count, m_count,
                        D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    if (m_typing) {
        DrawTextBox(target, brush, m_box, m_text, m_edit,
                    m_editingId ? Tr(L"Task", L"Tarefa")
                                : Tr(L"What needs doing?",
                                     L"O que precisa ser feito?"),
                    true);
        DrawDates(target, brush);
        DrawColors(target, brush);
        const bool empty = m_text.find_first_not_of(L' ') == std::wstring::npos;
        DrawButton(target, brush, m_cancel, Tr(L"Cancel", L"Cancelar"), false,
                   m_hover.part == Part::Cancel);
        DrawButton(target, brush, m_add,
                   m_editingId ? Tr(L"Save  (Enter)", L"Salvar  (Enter)")
                               : Tr(L"Add  (Enter)", L"Adicionar  (Enter)"),
                   true, m_hover.part == Part::Add, empty ? 0.5f : 1.0f);
    }
    BeginScrollArea(target, m_listViewport, m_scroll);
    const float top = m_scroll.Offset();
    const float bottom = top + m_listViewport.bottom - m_listViewport.top;
    // Nothing left to do.
    if (m_none.bottom > m_none.top) {
        PCWSTR none = completed ? Tr(L"All done", L"Tudo feito")
                                : Tr(L"Nothing to do", L"Nada pendente");
        brush->SetColor(Fg(0.4f));
        DrawAlignedText(target, brush, m_textFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_CENTER, none, m_none);
    }
    // "Completed", over the last ones done.
    if (m_doneHeader.bottom > m_doneHeader.top) {
        const std::wstring header =
            std::wstring(Tr(L"Completed", L"Concluídas")) + L"  ·  " +
            std::to_wstring(completed);
        brush->SetColor(Fg(0.45f));
        target->DrawText(header.c_str(), (UINT32)header.size(),
                         m_smallFormat.get(),
                         {m_doneHeader.left + std::round(4 * s),
                          m_doneHeader.top, m_doneHeader.right,
                          m_doneHeader.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        brush->SetColor(Fg(0.08f));
        target->FillRectangle(
            {m_doneHeader.left + std::round(4 * s), m_doneHeader.bottom - 1,
             m_doneHeader.right - std::round(4 * s), m_doneHeader.bottom},
            brush);
    }
    const int todayDue = TodayDue();
    for (const auto& row : m_rows) {
        // Where it is drawn now (sliding to its place).
        const float dy = ShownY(row) - row.rect.top;
        auto at = [dy](D2D1_RECT_F r) {
            r.top += dy;
            r.bottom += dy;
            return r;
        };
        const D2D1_RECT_F rect = at(row.rect);
        if (rect.bottom < top || rect.top > bottom) {
            continue;
        }
        const Task* task = nullptr;
        for (const auto& t : m_tasks) {
            if (t.id == row.id) {
                task = &t;
            }
        }
        if (!task) {
            continue;
        }
        const float room = RowRoom(row.id);
        if (room < 0.02f) {
            continue;
        }
        // The completed ones dimmed; growing in and shrinking away fade
        // (drawn on a layer only then: a layer per row makes scrolling heavy).
        const float alpha = room * (row.done ? 0.55f : 1.0f);
        const bool layered = alpha < 0.999f;
        if (layered) {
            target->PushLayer(
                D2D1::LayerParameters(rect, nullptr,
                                      D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                      D2D1::IdentityMatrix(), alpha),
                nullptr);
        }
        const bool hover = m_hover.id == row.id && !RowLeaving(row.id);
        const float lit = Hover(HoverKey(7100, row.id), hover);
        const float radius = std::round(10 * s);
        // (The one being edited lit too.)
        const bool editing = m_typing && m_editingId == row.id;
        brush->SetColor(Fg(editing ? 0.12f : 0.05f + 0.05f * lit));
        GlassFill(target, {rect, radius, radius}, brush);
        brush->SetColor(Fg(0.09f));
        DrawInsetEdge(target, rect, radius, brush);
        // The circle: filled with a check when done (filling as it's
        // checked).
        const D2D1_RECT_F check = at(row.check);
        const D2D1_POINT_2F center{(check.left + check.right) / 2,
                                   (check.top + check.bottom) / 2};
        const float circle = std::round(8.5f * s);
        const float checkLit = Hover(
            HoverKey(7101, row.id), hover && m_hover.part == Part::Check);
        const float progress = CheckProgress(row.id);
        const float filled =
            row.done ? 1.0f
            : progress >= 0
                ? (float)EaseInOutCubic(progress)
                : 0.0f;
        brush->SetColor(TaskTint(*task, Fg(0.6f + 0.35f * checkLit)));
        target->DrawEllipse({center, circle, circle}, brush,
                            std::max(1.0f, 1.5f * s));
        if (filled > 0.01f) {
            // A little bigger as it fills, then back.
            const float pop = 1 + 0.25f * std::sin(filled * kPi);
            const float r = circle * filled * pop;
            brush->SetColor(
                TaskTint(*task, D2D1::ColorF(0.2f, 0.78f, 0.35f, 1)));
            target->FillEllipse({center, r, r}, brush);
            brush->SetColor(TaskColorRgb(task->color) >= 0
                                ? TaskCheckInk(TaskColorRgb(task->color),
                                               filled)
                                : D2D1::ColorF(1, 1, 1, filled));
            // On top of the list's own placement (it scrolls).
            D2D1_MATRIX_3X2_F before;
            target->GetTransform(&before);
            target->SetTransform(
                D2D1::Matrix3x2F::Scale(pop, pop, center) *
                *D2D1::Matrix3x2F::ReinterpretBaseType(&before));
            DrawGlyph(target, &kGlyphCheck, 1, m_iconFormat.get(), check,
                      brush);
            target->SetTransform(before);
        }
        // The title, and under the mouse its date; its buttons on the right
        // (the title makes room for them).
        const D2D1_RECT_F edit = at(row.edit);
        const D2D1_RECT_F remove = at(row.remove);
        const float buttons = Hover(HoverKey(7102, row.id), hover);
        // With a day (islandTaskDates), the title stays up and the day shows
        // under it; otherwise the title moves up under the mouse, for the
        // date it was made.
        const bool dated = task->due != 0 && TaskDatesOn();
        const float lift = dated ? 1.0f : buttons;
        const float textLeft = check.right + std::round(8 * s);
        const float textRight =
            rect.right - std::round(10 * s) -
            (rect.right - edit.left - std::round(4 * s)) * buttons;
        const bool struck = row.done || filled > 0.01f;
        brush->SetColor(Fg(struck ? 0.95f - 0.4f * filled : 0.95f));
        const float titleBottom = lift > 0.01f
                                      ? rect.top + std::round(28 * s)
                                      : rect.bottom;
        target->DrawText(task->title.c_str(), (UINT32)task->title.size(),
                         m_textFormat.get(),
                         {textLeft, rect.top, textRight,
                          titleBottom + (rect.bottom - titleBottom) *
                                            (1 - lift)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        if (struck) {
            // Struck through (drawn across as it's checked).
            const float titleWidth =
                TitleWidthOf(*task, std::max(1.0f, textRight - textLeft));
            if (titleWidth >= 0) {
                const float middle =
                    lift > 0.01f
                        ? rect.top + std::round(14 * s)
                        : (rect.top + rect.bottom) / 2;
                const float lineY =
                    middle + (((rect.top + rect.bottom) / 2) - middle) *
                                 (1 - lift);
                const float length =
                    std::min(titleWidth, textRight - textLeft) * filled;
                brush->SetColor(Fg(0.5f));
                target->FillRectangle({textLeft, lineY, textLeft + length,
                                       lineY + std::max(1.0f, s)},
                                      brush);
            }
        }
        if (dated) {
            // The day, red when it passed and the task isn't done.
            const bool late =
                !task->done && task->due < todayDue && filled < 0.5f;
            const std::wstring day = TaskDueText(task->due, todayDue);
            brush->SetColor(late ? D2D1::ColorF(1.0f, 0.35f, 0.3f, 1)
                                 : Fg(0.5f));
            target->DrawText(day.c_str(), (UINT32)day.size(),
                             m_smallFormat.get(),
                             {textLeft, rect.top + std::round(25 * s),
                              textRight, rect.bottom - std::round(3 * s)},
                             brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        if (buttons > 0.01f) {
            const std::wstring stamp =
                dated ? std::wstring() : StampText(task->stamp);
            brush->SetColor(Fg(0.45f * buttons));
            target->DrawText(stamp.c_str(), (UINT32)stamp.size(),
                             m_smallFormat.get(),
                             {textLeft, rect.top + std::round(25 * s),
                              textRight, rect.bottom - std::round(3 * s)},
                             brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
            DrawIconButton(target, brush, edit, kGlyphPencil,
                           hover && m_hover.part == Part::Edit,
                           0.6f * buttons);
            DrawIconButton(target, brush, remove, kGlyphDelete,
                           hover && m_hover.part == Part::Delete,
                           0.6f * buttons);
        }
        if (layered) {
            target->PopLayer();
        }
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_listViewport, m_scroll);
}

// The date row of the editor: the day (or "No date") with a chevron, a
// clear button, "Today" and "Tomorrow" (lit when it is that day), and under
// it the month to pick a day from.
void TasksPanel::DrawDates(ID2D1RenderTarget* target,
                           ID2D1SolidColorBrush* brush) {
    if (m_dateButton.bottom <= m_dateButton.top) {
        return;
    }
    const float s = m_scale;
    const int today = TodayDue();
    {
        const D2D1_RECT_F& box = m_dateButton;
        const float radius = std::round(9 * s);
        const float lit = Hover(box, m_hover.part == Part::DateToggle);
        brush->SetColor(Fg(0.07f + 0.05f * lit));
        GlassFill(target, {box, radius, radius}, brush);
        brush->SetColor(m_pickOpen ? Accent(0.9f) : Fg(0.12f));
        DrawInsetEdge(target, box, radius, brush, m_pickOpen ? 1.5f : 1.0f);
        brush->SetColor(Fg(0.6f));
        DrawGlyph(target, &kGlyphTaskDate, 1, m_iconFormat.get(),
                  {box.left, box.top, box.left + std::round(30 * s),
                   box.bottom},
                  brush);
        const std::wstring text = m_due ? TaskDueText(m_due, today)
                                        : std::wstring(Tr(L"No date",
                                                          L"Sem data"));
        brush->SetColor(Fg(m_due ? 0.95f : 0.5f));
        target->DrawText(text.c_str(), (UINT32)text.size(), m_textFormat.get(),
                         {box.left + std::round(30 * s), box.top,
                          box.right - std::round(28 * s), box.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        const WCHAR chevron =
            m_pickOpen ? kGlyphChevronUp : kGlyphCollapseDown;
        brush->SetColor(Fg(0.5f));
        DrawGlyph(target, &chevron, 1, m_iconFormat.get(),
                  {box.right - std::round(28 * s), box.top, box.right,
                   box.bottom},
                  brush);
    }
    if (m_due) {
        DrawIconButton(target, brush, m_dateClear, kGlyphClose,
                       m_hover.part == Part::DateClear, 0.6f);
    }
    DrawButton(target, brush, m_dateToday, Tr(L"Today", L"Hoje"),
               m_due == today, m_hover.part == Part::DateToday);
    DrawButton(target, brush, m_dateTomorrow, Tr(L"Tomorrow", L"Amanhã"),
               m_due == DueAddDays(today, 1),
               m_hover.part == Part::DateTomorrow);
    if (m_pickArea.bottom - m_pickArea.top < 0.5f) {
        return;
    }
    // The month, fading in as it opens.
    target->PushLayer(
        D2D1::LayerParameters(m_pickArea, nullptr,
                              D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                              D2D1::IdentityMatrix(),
                              (float)std::clamp(m_pickAmount, 0.0, 1.0)),
        nullptr);
    const std::wstring title = YearMonthTitle(m_pickYear, m_pickMonth);
    brush->SetColor(Fg(0.95f));
    DrawAlignedText(target, brush, m_boldFormat.get(),
                    DWRITE_TEXT_ALIGNMENT_CENTER, title, m_pickTitle,
                    D2D1_DRAW_TEXT_OPTIONS_CLIP);
    DrawIconButton(target, brush, m_pickPrev, kGlyphPrevious,
                   m_hover.part == Part::PickPrev, 0.6f);
    DrawIconButton(target, brush, m_pickNext, kGlyphNext,
                   m_hover.part == Part::PickNext, 0.6f);
    m_smallFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    const float column = (m_pickWeekdays.right - m_pickWeekdays.left) / 7;
    brush->SetColor(Fg(0.4f));
    for (int c = 0; c < 7; c++) {
        const std::wstring name = WeekdayName((FirstWeekday() + c) % 7, false);
        target->DrawText(name.c_str(), (UINT32)name.size(),
                         m_smallFormat.get(),
                         {m_pickWeekdays.left + c * column,
                          m_pickWeekdays.top,
                          m_pickWeekdays.left + (c + 1) * column,
                          m_pickWeekdays.bottom},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    for (const auto& [key, rect] : m_pickDays) {
        const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                                   (rect.top + rect.bottom) / 2};
        const float radius = (rect.bottom - rect.top) * 0.45f;
        const bool chosen = key == m_due;
        const float lit = Hover(HoverKey(7110, key),
                                m_hover.part == Part::PickDay &&
                                    m_hover.id == key);
        if (chosen) {
            brush->SetColor(Accent(1));
            target->FillEllipse({center, radius, radius}, brush);
        } else if (lit > 0.01f) {
            brush->SetColor(Fg(0.1f * lit));
            GlassFillEllipse(target, {center, radius, radius}, brush);
        }
        brush->SetColor(chosen          ? AccentInk(1)
                        : key == today ? D2D1::ColorF(0.3f, 0.85f, 0.75f, 1)
                                       : Fg(0.9f));
        const std::wstring number = std::to_wstring(key % 100);
        target->DrawText(number.c_str(), (UINT32)number.size(),
                         m_textFormat.get(), rect, brush,
                         D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    m_smallFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    m_textFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    target->PopLayer();
}

// The editor's color row (#7776): "Color", then "none" (a ring crossed out)
// and the eight colors as dots, the chosen one ringed.
void TasksPanel::DrawColors(ID2D1RenderTarget* target,
                            ID2D1SolidColorBrush* brush) {
    if (m_colorSwatches.empty()) {
        return;
    }
    const float s = m_scale;
    const PCWSTR label = Tr(L"Color", L"Cor");
    brush->SetColor(Fg(0.5f));
    target->DrawText(label, (UINT32)wcslen(label), m_textFormat.get(),
                     {m_colorLabel.left + std::round(4 * s), m_colorLabel.top,
                      m_colorLabel.right, m_colorLabel.bottom},
                     brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    const float stroke = std::max(1.0f, 1.5f * s);
    for (size_t i = 0; i < m_colorSwatches.size(); i++) {
        const D2D1_RECT_F& rect = m_colorSwatches[i];
        const D2D1_POINT_2F center{(rect.left + rect.right) / 2,
                                   (rect.top + rect.bottom) / 2};
        const float lit = Hover(HoverKey(7120, (long long)i),
                                m_hover.part == Part::ColorPick &&
                                    m_hover.id == (long long)i);
        const float chosen =
            Hover(HoverKey(7121, (long long)i), m_color == (int)i);
        const float dot = std::round(9 * s) * (1 + 0.1f * lit);
        const int rgb = TaskColorRgb((int)i);
        if (rgb >= 0) {
            brush->SetColor(RgbColor(rgb, 1));
            target->FillEllipse({center, dot, dot}, brush);
        } else {
            brush->SetColor(Fg(0.45f + 0.3f * lit));
            target->DrawEllipse({center, dot - stroke / 2, dot - stroke / 2},
                                brush, stroke);
            const float d = dot * 0.6f;
            target->DrawLine({center.x - d, center.y + d},
                             {center.x + d, center.y - d}, brush, stroke);
        }
        if (chosen > 0.01f) {
            const float ring = dot + std::round(3.5f * s);
            brush->SetColor(Fg(0.9f * chosen));
            target->DrawEllipse({center, ring, ring}, brush, stroke);
        }
    }
}

////////////////////////////////////////////////////////////////////////////////
// Your commands (islandCommands, #6165 #6161): shortcuts the user adds to
// programs and files, each a name and what it does: open something (a
// program with its arguments, a file, a folder, a link or a settings page,
// as Windows' Run box does) or run a command line (in cmd, without a window;
// if it fails, what it printed shows in a terminal, as komorebi's buttons
// do: see StartKomorebiJob). Each is a row in their panel with the icon of
// what it opens, and a button of its own on the pill only if chosen. Nothing
// runs by itself unless a command is given a time and days (3.2, see
// Island::CheckScheduledCommands), and then only while the island is on.

struct UserCommand {
    long long id = 0;
    bool terminal = false;
    // A button of its own on the pill (only if chosen).
    bool pinned = false;
    std::wstring name;
    std::wstring target;
    std::wstring arguments;
    // The file its icon comes from (see CommandIconPath), found as it's
    // read; empty for its kind's glyph.
    std::wstring iconPath;
    // The keys that run it from anywhere (#6165), as the island's other
    // shortcuts keep theirs (see ShortcutText: the key, with its modifiers in
    // the next byte); 0 for none, until some are recorded.
    int shortcut = 0;
    // Runs by itself (3.2): the minute of the day, and the days (bit 0
    // Sunday to bit 6 Saturday, as the alarms'); no days: it doesn't.
    int scheduleMinute = 8 * 60;
    int scheduleDays = 0;
};
constexpr size_t kMaxCommandText = 1024;
// The most commands with keys: the hook (on its own thread) looks through
// them for each key typed, so they're a few, in a fixed list.
constexpr int kMaxCommandShortcuts = 16;
constexpr float kCommandsWidth = 560;
// A command line's, and an opening one's without an icon of its own.
constexpr WCHAR kGlyphCommand = 0xE756;
constexpr WCHAR kGlyphOpenCommand = 0xE8A7;

WCHAR CommandGlyph(const UserCommand& command) {
    return command.terminal ? kGlyphCommand : kGlyphOpenCommand;
}

// The file whose icon stands for an opening command (the shell gives it, see
// LoadAppIconBitmap): what it opens, if it's there on a drive (never a
// network path, which can hang); a program by its name as the Run box finds
// it (the PATH, then App Paths); a link's or a settings page's program (like
// the browser for https:). Empty for a command line, and when none is found.
std::wstring CommandIconPath(const UserCommand& command) {
    if (command.terminal || command.target.empty()) {
        return {};
    }
    auto unquoted = [](std::wstring text) {
        if (text.size() >= 2 && text.front() == L'"' && text.back() == L'"') {
            text = text.substr(1, text.size() - 2);
        }
        return text;
    };
    auto there = [](const std::wstring& file) {
        return IsLocalDrivePath(file) &&
                       GetFileAttributes(file.c_str()) !=
                           INVALID_FILE_ATTRIBUTES
                   ? file
                   : std::wstring();
    };
    const std::wstring path = ExpandedAsNative(unquoted(command.target));
    if (path.empty()) {
        return {};
    }
    if (IsLocalDrivePath(path)) {
        return there(path);
    }
    // A link or a settings page ("https:", "ms-settings:"): its protocol's
    // program.
    const size_t colon = path.find(L':');
    if (colon != std::wstring::npos && colon > 1 &&
        std::all_of(path.begin(), path.begin() + colon, [](WCHAR c) {
            return iswalnum(c) || c == L'+' || c == L'-' || c == L'.';
        })) {
        const std::wstring scheme = path.substr(0, colon);
        WCHAR program[MAX_PATH];
        DWORD size = ARRAYSIZE(program);
        if (SUCCEEDED(AssocQueryString(ASSOCF_IS_PROTOCOL, ASSOCSTR_EXECUTABLE,
                                       scheme.c_str(), nullptr, program,
                                       &size))) {
            return there(unquoted(program));
        }
        return {};
    }
    // A program by its name ("notepad", "chrome.exe"), as the 64-bit Run box
    // finds it.
    if (path.find_first_of(L"\\/:") == std::wstring::npos) {
        WCHAR found[MAX_PATH];
        if (SearchPath(nullptr, path.c_str(), L".exe", ARRAYSIZE(found), found,
                       nullptr)) {
            if (std::wstring file = there(ExpandedAsNative(found));
                !file.empty()) {
                return file;
            }
        }
        if (IsWow64()) {
            WCHAR windows[MAX_PATH];
            if (GetWindowsDirectory(windows, ARRAYSIZE(windows)) &&
                SearchPath((std::wstring(windows) + L"\\Sysnative").c_str(),
                           path.c_str(), L".exe", ARRAYSIZE(found), found,
                           nullptr)) {
                return there(found);
            }
        }
        std::wstring key =
            L"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\" +
            path;
        if (path.find(L'.') == std::wstring::npos) {
            key += L".exe";
        }
        for (HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE}) {
            WCHAR value[MAX_PATH];
            DWORD size = sizeof(value);
            if (RegGetValue(root, key.c_str(), nullptr,
                            RRF_RT_REG_SZ | RRF_RT_REG_EXPAND_SZ |
                                RRF_SUBKEY_WOW6464KEY,
                            nullptr, value, &size) == ERROR_SUCCESS) {
                return there(ExpandedAsNative(unquoted(value)));
            }
        }
    }
    return {};
}

bool IsModifierKey(UINT vk);
bool ShortcutTaken(int combo);
extern std::atomic<int> g_shortcutKeys;

// Keys fit to run a command: a key with Win, Ctrl or Alt held (Shift alone
// would take that key from every app), and nothing else; 0 for others.
int CleanCommandShortcut(int combo) {
    const UINT vk = combo & 0xFF;
    const int modifiers = combo >> 8;
    const bool key = combo > 0 && combo <= 0xFFFF && vk && vk != 0xFF &&
                     !IsModifierKey(vk);
    return key && modifiers <= 15 &&
                   (modifiers & (kShortcutWin | kShortcutCtrl | kShortcutAlt))
               ? combo
               : 0;
}

// Every day of the week, as the alarms' days (bit 0 Sunday).
constexpr int kCommandEveryDay = 0x7F;
// The most a schedule's time typed has ("08:30").
constexpr size_t kMaxScheduleTime = 5;

// (Defined with the alarms, whose days and time a schedule shows and picks the
// same way.)
std::wstring AlarmDaysText(int days);
std::wstring AlarmTimeText(int minute, std::wstring* marker);
bool ClockShows12Hours();

// A time typed for a schedule ("8:30", "08:30", "0830", "8.30", "8"): its
// minutes after midnight, or -1 if it isn't a time. With `twelve` (the clock
// shows 12 hours) an hour of 1 to 12 goes by `pm` (12 AM is midnight); 13 to
// 23 stand as typed.
int ParseScheduleTime(const std::wstring& text, bool twelve, bool pm) {
    std::wstring plain;
    for (WCHAR c : text) {
        if (c != L' ') {
            plain += c;
        }
    }
    const size_t separator = plain.find_first_of(L":.");
    std::wstring hours = plain.substr(0, separator);
    std::wstring minutes =
        separator == std::wstring::npos ? L"" : plain.substr(separator + 1);
    // ("830" and "0830": the last two digits are the minutes.)
    if (separator == std::wstring::npos && hours.size() > 2) {
        minutes = hours.substr(hours.size() - 2);
        hours.erase(hours.size() - 2);
    }
    auto number = [](const std::wstring& part, size_t most, int* value) {
        if (part.empty() || part.size() > most ||
            !std::all_of(part.begin(), part.end(),
                         [](WCHAR c) { return c >= L'0' && c <= L'9'; })) {
            return false;
        }
        *value = _wtoi(part.c_str());
        return true;
    };
    int hour = 0;
    int minute = 0;
    if (!number(hours, 2, &hour) ||
        (!minutes.empty() && (minutes.size() != 2 ||
                              !number(minutes, 2, &minute)))) {
        return -1;
    }
    if (hour > 23 || minute > 59) {
        return -1;
    }
    if (twelve && hour >= 1 && hour <= 12) {
        hour = hour % 12 + (pm ? 12 : 0);
    }
    return hour * 60 + minute;
}

// A schedule's time as the editor shows it to be typed: "08:30", or with 12
// hours "8:30" (its AM or PM apart).
std::wstring ScheduleTimeText(int minute, bool twelve) {
    int hour = minute / 60;
    if (twelve) {
        hour = (hour + 11) % 12 + 1;
    }
    WCHAR text[16];
    swprintf_s(text, twelve ? L"%d:%02d" : L"%02d:%02d", hour, minute % 60);
    return text;
}

// A schedule's days with one day switched (bit 0 Sunday): the last one on
// stays on, since a schedule needs a day.
int ScheduleDaysToggled(int days, int day) {
    const int toggled = days ^ (1 << day);
    return (toggled & kCommandEveryDay) ? toggled : days;
}

// When a command runs by itself, for its row: "Weekdays at 08:00"; empty
// for one that doesn't.
std::wstring CommandScheduleText(const UserCommand& command) {
    if (!command.scheduleDays) {
        return {};
    }
    return FilledText(Tr(L"%s at %s", L"%s às %s"),
                      {AlarmDaysText(command.scheduleDays),
                       AlarmTimeText(command.scheduleMinute, nullptr)});
}

// Whether a command's schedule falls on a minute of the day (0 to 1439) of a
// weekday (0 Sunday).
bool CommandDueAt(const UserCommand& command, int minute, int weekday) {
    return command.scheduleDays && command.scheduleMinute == minute &&
           ((command.scheduleDays >> weekday) & 1);
}

// A schedule as kept ("480,62": the minute of the day, then the days). False
// if it isn't one: the command then has none.
bool ParseCommandSchedule(const std::wstring& text, int* minute, int* days) {
    PWSTR next = nullptr;
    const long at = wcstol(text.c_str(), &next, 10);
    if (next == text.c_str() || *next != L',') {
        return false;
    }
    PWSTR end = nullptr;
    const long on = wcstol(next + 1, &end, 10);
    if (end == next + 1 || *end != L'\0' || at < 0 || at >= 24 * 60 ||
        on < 1 || on > kCommandEveryDay) {
        return false;
    }
    *minute = (int)at;
    *days = (int)on;
    return true;
}

// A command as one entry of the list kept: id, a command line, on the pill,
// name, target, arguments, and its keys and schedule only if it has some (so
// the ones without keep the entry older versions read; a schedule brings the
// keys' field, 0 for none).
std::vector<std::wstring> RecordOfCommand(const UserCommand& command) {
    std::vector<std::wstring> record{
        std::to_wstring(command.id), command.terminal ? L"1" : L"0",
        command.pinned ? L"1" : L"0", command.name, command.target,
        command.arguments};
    if (command.shortcut || command.scheduleDays) {
        record.push_back(std::to_wstring(command.shortcut));
    }
    if (command.scheduleDays) {
        record.push_back(std::to_wstring(command.scheduleMinute) + L"," +
                         std::to_wstring(command.scheduleDays));
    }
    return record;
}

UserCommand CommandOfRecord(const std::vector<std::wstring>& record) {
    UserCommand command{_wtoi64(record[0].c_str()), record[1] == L"1",
                        record[2] == L"1", record[3], record[4], record[5]};
    if (record.size() > 6) {
        command.shortcut = CleanCommandShortcut(_wtoi(record[6].c_str()));
    }
    if (record.size() > 7) {
        int minute = 0;
        int days = 0;
        if (ParseCommandSchedule(record[7], &minute, &days)) {
            command.scheduleMinute = minute;
            command.scheduleDays = days;
        }
    }
    return command;
}

// Why keys can't be the shortcut of command `id` (0: one not kept yet): the
// island's own shortcuts that are on (`islandKeys`: the bits of
// g_shortcutKeys), another command's, Windows' Win+L, or the list full.
enum CommandShortcutClash {
    kClashNone,
    kClashWindowsL,
    kClashWinNA,
    kClashIslandKey,
    kClashOtherCommand,
    kClashFull,
};

int CommandShortcutClashOf(int combo,
                           long long id,
                           const std::vector<UserCommand>& commands,
                           int islandKeys,
                           int minimize,
                           int clickThrough) {
    const bool win = (combo >> 8) == kShortcutWin;
    const UINT vk = combo & 0xFF;
    if (win && vk == 'L') {
        return kClashWindowsL;
    }
    if (win && ((vk == 'N' && (islandKeys & 1)) ||
                (vk == 'A' && (islandKeys & 2)))) {
        return kClashWinNA;
    }
    if (((islandKeys & 4) && combo == minimize) ||
        ((islandKeys & 16) && clickThrough && combo == clickThrough) ||
        ((islandKeys & 128) && g_launcherShortcut &&
         combo == g_launcherShortcut.load())) {
        return kClashIslandKey;
    }
    int others = 0;
    for (const auto& command : commands) {
        if (command.id == id || !command.shortcut) {
            continue;
        }
        if (command.shortcut == combo) {
            return kClashOtherCommand;
        }
        others++;
    }
    return others >= kMaxCommandShortcuts ? kClashFull : kClashNone;
}

// What to tell about it (empty for none): the keys, then why not.
std::wstring CommandShortcutClashText(int clash, int combo) {
    switch (clash) {
        case kClashWindowsL:
            return Tr(L"Win+L stays Windows' (it locks the PC)",
                      L"Win+L fica com o Windows (ele bloqueia o PC)");
        case kClashFull:
            return Tr(L"Only 16 commands can have a shortcut.",
                      L"Só 16 comandos podem ter atalho.");
        case kClashWinNA:
            return ShortcutText(combo) + L" " +
                   Tr(L"taken by the island's Win+N or Win+A",
                      L"já usado pelo Win+N ou Win+A da ilha");
        case kClashIslandKey:
            return ShortcutText(combo) + L" " +
                   Tr(L"taken by another of the island's shortcuts",
                      L"já usado por outro atalho da ilha");
        case kClashOtherCommand:
            return ShortcutText(combo) + L" " +
                   Tr(L"taken by another command",
                      L"já usado por outro comando");
        default:
            return {};
    }
}

// As saved ("commands", the account's own, see UserValueName: see
// RecordOfCommand), read once and again after a change (see
// CommandsChanged).
std::vector<UserCommand> g_commands;
bool g_commandsRead = false;

const std::vector<UserCommand>& Commands() {
    if (!g_commandsRead) {
        g_commandsRead = true;
        g_commands.clear();
        for (const auto& record : LoadRecords(
                 UserValueName(L"commands").c_str(), 6, 1024 * 1024, 2)) {
            UserCommand command = CommandOfRecord(record);
            command.iconPath = CommandIconPath(command);
            g_commands.push_back(std::move(command));
        }
    }
    return g_commands;
}

void SaveCommands(const std::vector<UserCommand>& commands) {
    std::vector<std::vector<std::wstring>> records;
    for (const auto& command : commands) {
        records.push_back(RecordOfCommand(command));
    }
    SaveRecords(UserValueName(L"commands").c_str(), records);
    g_commands = commands;
    for (auto& command : g_commands) {
        command.iconPath = CommandIconPath(command);
    }
    g_commandsRead = true;
}

// The islands' pills laid out again (a command pinned or not). Defined with
// the islands.
void CommandsChanged();

// An opening one, on a thread of its own that owns it (opening can wait: a
// network folder, a program asking for administrator rights).
struct CommandOpenJob {
    std::wstring target;
    std::wstring arguments;
    // Tells how it went, if wanted.
    CommandReport report;
};

DWORD WINAPI CommandOpenThreadProc(LPVOID parameter) {
    std::unique_ptr<CommandOpenJob> job((CommandOpenJob*)parameter);
    const HRESULT com = CoInitializeEx(
        nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    SHELLEXECUTEINFO info{sizeof(info)};
    // (%USERPROFILE% and the like as the 64-bit Run box takes them.)
    std::wstring target = ExpandedAsNative(job->target);
    if (target.empty()) {
        target = job->target;
    }
    info.fMask = SEE_MASK_NOASYNC;
    info.lpVerb = L"open";
    info.lpFile = target.c_str();
    info.lpParameters =
        job->arguments.empty() ? nullptr : job->arguments.c_str();
    info.nShow = SW_SHOWNORMAL;
    // (A Start app or a shortcut: through Explorer first, see
    // OpensThroughExplorer.)
    bool opened = OpensThroughExplorer(target) &&
                  ShellExecuteAsUser(target, job->arguments);
    if (!opened) {
        opened = ShellExecuteEx(&info);
        if (!opened) {
            IslandLog(L"A command didn't open: %u", GetLastError());
        }
    }
    if (job->report.wanted) {
        ReportCommandRun(job->report, opened);
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return 0;
}

// The commands under way (the islands' thread's): opening ones' threads,
// and command lines' (with each one's stop event).
std::vector<HANDLE> g_commandThreads;
std::vector<std::pair<HANDLE, HANDLE>> g_commandJobs;

// One run (false if it couldn't start). With `report`, a notice tells how it
// went (see CommandReport). Not a device's path (\\.\ or \\?\,
// which can hang a call).
bool RunUserCommand(const UserCommand& command, bool report = false) {
    DropFinishedThreads(g_commandThreads);
    std::erase_if(g_commandJobs, [](const auto& job) {
        if (WaitForSingleObject(job.first, 0) != WAIT_OBJECT_0) {
            return false;
        }
        CloseHandle(job.first);
        CloseHandle(job.second);
        return true;
    });
    if (command.target.empty() || command.target.starts_with(L"\\\\.\\") ||
        command.target.starts_with(L"\\\\?\\")) {
        return false;
    }
    const CommandReport told =
        report ? CommandReport{true, command.id, command.name}
               : CommandReport{};
    if (command.terminal) {
        HANDLE thread = nullptr;
        HANDLE stop = nullptr;
        if (!StartKomorebiJob(command.target, -1, nullptr, &thread, &stop,
                              report ? &told : nullptr)) {
            return false;
        }
        g_commandJobs.push_back({thread, stop});
        return true;
    }
    auto* job = new CommandOpenJob{command.target, command.arguments, told};
    HANDLE thread =
        CreateThread(nullptr, 0, CommandOpenThreadProc, job, 0, nullptr);
    if (!thread) {
        delete job;
        return false;
    }
    g_commandThreads.push_back(thread);
    return true;
}

// A run as a click would do it, then a notice tells how it went (at once if
// it couldn't start): a scheduled command's, or its notice's "Try again".
void RunReportedCommand(const UserCommand& command) {
    if (!RunUserCommand(command, true)) {
        ReportCommandRun({true, command.id, command.name}, false);
    }
}

// What a failed run printed (kept by its job, see KomorebiThreadProc), shown
// in a terminal that waits for a key (a notice's "Open in terminal"): the
// command isn't run again.
DWORD WINAPI CommandTerminalThreadProc(LPVOID parameter) {
    std::unique_ptr<std::wstring> file((std::wstring*)parameter);
    ShowKeptOutput(*file);
    return 0;
}

// On a thread of its own (the environment it starts with takes a moment),
// waited for as the island goes (see StopUserCommands).
bool OpenCommandOutput(long long id) {
    auto* file = new std::wstring(CommandOutputFile(id));
    HANDLE thread =
        file->empty() ? nullptr
                      : CreateThread(nullptr, 0, CommandTerminalThreadProc,
                                     file, 0, nullptr);
    if (!thread) {
        delete file;
        return false;
    }
    g_commandThreads.push_back(thread);
    return true;
}

// A run notice's button pressed (the island's thread): the command again
// (nothing if it's gone from the list), or what it printed in a terminal.
void RunCommandFromNotice(long long id, bool terminal) {
    if (terminal) {
        OpenCommandOutput(id);
        return;
    }
    for (const auto& command : Commands()) {
        if (command.id == id) {
            RunReportedCommand(command);
            return;
        }
    }
}

// As the islands go: the command lines told to stop waiting (their programs
// go on: the mod never ends them), and every thread waited for a moment.
void StopUserCommands() {
    std::vector<HANDLE> threads = std::move(g_commandThreads);
    g_commandThreads.clear();
    for (const auto& [thread, stop] : g_commandJobs) {
        SetEvent(stop);
        threads.push_back(thread);
    }
    JoinOwningThreads(threads, 3000);
    for (const auto& job : g_commandJobs) {
        CloseHandle(job.second);
    }
    g_commandJobs.clear();
    g_commandsRead = false;
    // (What failed runs printed goes with their notices.)
    const std::wstring kept = CommandOutputFile(0);
    const std::wstring base = kept.substr(0, kept.rfind(L'\\') + 1);
    WIN32_FIND_DATA data;
    const HANDLE find =
        base.empty() ? INVALID_HANDLE_VALUE
                     : FindFirstFile((base + L"kcmd*.txt").c_str(), &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            DeleteFile((base + data.cFileName).c_str());
        } while (FindNextFile(find, &data));
        FindClose(find);
    }
}

// A program or a file chosen for a command (on a thread of its own: the
// dialog waits there); its path comes back to the panel (lParam: an
// std::wstring* it takes; null when none). A shortcut chosen stays one (its
// arguments and icon with it).
constexpr UINT WM_APP_COMMAND_PICKED = WM_APP + 103;
// (Defined with the shortcuts' panel, which picks a file the same way.)
HWND CreateFileDialogOwner(HWND panel);
void EndFileDialogThread(HANDLE* thread);

// A dialog's thread ended (see EndFileDialogThread) and the job it posted to
// `hwnd` (`message`, about to go with the window) taken out of the queue:
// its lParam, 0 if there is none. The caller frees it, as its type.
LPARAM EndDialogJob(HWND hwnd, HANDLE* thread, UINT message) {
    const bool had = *thread != nullptr;
    EndFileDialogThread(thread);
    MSG msg;
    if (had && PeekMessage(&msg, hwnd, message, message, PM_REMOVE)) {
        return msg.lParam;
    }
    return 0;
}

// A file dialog shown with CreateFileDialogOwner's window over `panel`, on
// the dialog's thread: the path picked, empty if it was cancelled. (The
// owner is gone when it returns: what's done with the file comes after.)
std::wstring ShowFileDialog(IFileDialog* dialog, HWND panel) {
    const HWND owner = CreateFileDialogOwner(panel);
    std::wstring picked;
    winrt::com_ptr<IShellItem> item;
    PWSTR path = nullptr;
    if (SUCCEEDED(dialog->Show(owner)) &&
        SUCCEEDED(dialog->GetResult(item.put())) &&
        SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
        picked = path;
        CoTaskMemFree(path);
    }
    if (owner) {
        DestroyWindow(owner);
    }
    return picked;
}

