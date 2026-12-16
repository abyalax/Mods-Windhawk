#pragma once
DWORD WINAPI PickCommandThreadProc(LPVOID parameter) {
    const HWND panel = (HWND)parameter;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    std::wstring* picked = nullptr;
    winrt::com_ptr<IFileOpenDialog> dialog;
    if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr,
                                   CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(dialog.put())))) {
        FILEOPENDIALOGOPTIONS options = 0;
        if (SUCCEEDED(dialog->GetOptions(&options))) {
            dialog->SetOptions(options | FOS_NODEREFERENCELINKS |
                               FOS_FILEMUSTEXIST);
        }
        dialog->SetTitle(Tr(L"Choose a program or a file",
                            L"Escolha um programa ou um arquivo"));
        const std::wstring path = ShowFileDialog(dialog.get(), panel);
        if (!path.empty()) {
            picked = new std::wstring(path);
        }
    }
    dialog = nullptr;
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    if (!PostMessage(panel, WM_APP_COMMAND_PICKED, 0, (LPARAM)picked)) {
        delete picked;
    }
    return 0;
}

// An app's icon (or a file's) for a panel (see LoadAppIcon, defined with
// the notifications' panel), and one from the shell only (LoadShellIcon).
winrt::com_ptr<ID2D1Bitmap> LoadShellIcon(ID2D1RenderTarget* target,
                                          IWICImagingFactory* wic,
                                          const std::wstring& appId,
                                          int size);
winrt::com_ptr<ID2D1Bitmap> LoadAppIcon(ID2D1RenderTarget* target,
                                        IWICImagingFactory* wic,
                                        HWND from,
                                        const std::wstring& appId,
                                        int size,
                                        bool* fromExplorer);

// An app's icon kept in `icons` (see KeptAppIcon): the one kept, or made now
// (LoadAppIcon at `pixels`) when it isn't there or is due another try (see
// AppIconRetryAt, `now`, each miss in a row waiting longer); null when none
// could be made. `most` (0: any) caps the list: past it the oldest half goes
// before one is added.
ID2D1Bitmap* KeptAppIconFor(std::vector<KeptAppIcon>& icons,
                            ID2D1RenderTarget* target,
                            IWICImagingFactory* wic,
                            HWND from,
                            const std::wstring& appId,
                            int pixels,
                            double now,
                            size_t most = 0) {
    int misses = 0;
    const auto kept = std::find_if(
        icons.begin(), icons.end(),
        [&](const KeptAppIcon& icon) { return icon.appId == appId; });
    if (kept != icons.end()) {
        if (!kept->retryAt || now < kept->retryAt) {
            return kept->bitmap.get();
        }
        misses = kept->bitmap ? 0 : kept->misses + 1;
        icons.erase(kept);
    }
    bool fromExplorer = false;
    winrt::com_ptr<ID2D1Bitmap> bitmap =
        LoadAppIcon(target, wic, from, appId, pixels, &fromExplorer);
    if (most && icons.size() >= most) {
        icons.erase(icons.begin(), icons.begin() + most / 2);
    }
    icons.push_back({appId, bitmap,
                     AppIconRetryAt(fromExplorer, !!bitmap, misses, now),
                     bitmap ? 0 : misses});
    return bitmap.get();
}

// An app's icon as kept (see KeptAppIconFor), null if none.
ID2D1Bitmap* KeptIconOf(const std::vector<KeptAppIcon>& icons,
                        const std::wstring& appId) {
    for (const auto& icon : icons) {
        if (icon.appId == appId) {
            return icon.bitmap.get();
        }
    }
    return nullptr;
}

// Their panel: "+ New command" (its name, what kind, what it opens (typed
// or chosen) or the command line, an opening one's arguments, its keys, a
// time and days to run by itself, and whether it's a button on the pill),
// then each one with the icon of what it opens and its buttons: run, on the
// pill or not, edit, delete.
class CommandsPanel : public EditingPanel {
   protected:
    void Prepare(float scale) override {
        Wic();
        if (scale != m_iconScale) {
            m_iconScale = scale;
            m_icons.clear();
        }
        PrepareFormats(scale);
        Layout();
    }

    void OnOpen() override {
        m_hover = {};
        m_scroll.Reset();
        m_commands = Commands();
        m_status.clear();
        PrepareIcons();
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
        if (!m_typing) {
            return false;
        }
        for (int field = 0; field < 4; field++) {
            if (PointInRect(pt, BoxOf(field))) {
                m_field = field;
                EditTextClick(TextOf(field), EditOf(field), pt);
                return true;
            }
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
            case Part::KindOpen:
            case Part::KindTerminal:
                m_terminal = hit.part == Part::KindTerminal;
                if (m_terminal && m_field == 2) {
                    m_field = 1;
                }
                Layout();
                return true;
            case Part::Choose:
                if (!m_pickThread) {
                    m_pickThread =
                        StartDialogThread(PickCommandThreadProc, m_hwnd);
                }
                return true;
            case Part::PinSwitch:
                m_pinned = !m_pinned;
                return true;
            case Part::ShortcutRecord:
                SetRecording(!m_recording);
                m_status.clear();
                Layout();
                return true;
            case Part::ShortcutClear:
                SetRecording(false);
                m_shortcut = 0;
                m_status.clear();
                Layout();
                return true;
            case Part::RunSwitch:
                m_scheduled = !m_scheduled;
                m_status.clear();
                // (The caret goes to the time as it comes, and leaves it as
                // it goes.)
                if (m_scheduled) {
                    m_field = 3;
                } else if (m_field == 3) {
                    m_field = 1;
                }
                Layout();
                return true;
            case Part::AmPm:
                m_pm = !m_pm;
                return true;
            case Part::Day:
                m_scheduleDays = ScheduleDaysToggled(
                    m_scheduleDays, (FirstWeekday() + (int)hit.id) % 7);
                return true;
            case Part::Run:
                if (const UserCommand* command = Find(hit.id)) {
                    if (RunUserCommand(*command)) {
                        m_ranId = hit.id;
                        m_ranAt = NowSeconds();
                        m_status.clear();
                    } else {
                        m_status = Tr(L"It couldn't start.",
                                      L"Não deu para começar.");
                    }
                    Layout();
                }
                return true;
            case Part::Pin:
                for (auto& command : m_commands) {
                    if (command.id == hit.id) {
                        command.pinned = !command.pinned;
                    }
                }
                Save();
                return true;
            case Part::Edit:
                StartTyping(hit.id);
                return true;
            case Part::Delete:
                std::erase_if(m_commands, [&](const UserCommand& command) {
                    return command.id == hit.id;
                });
                Save();
                Layout();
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
            StopTyping();
            return true;
        }
        if (key == VK_TAB) {
            // (The fields shown, in order: the arguments are for an opening
            // command, the time for one that runs by itself.)
            int order[4];
            int fields = 0;
            for (int field = 0; field < 4; field++) {
                if ((field != 2 || !m_terminal) &&
                    (field != 3 || m_scheduled)) {
                    order[fields++] = field;
                }
            }
            int at = 0;
            while (at < fields - 1 && order[at] != m_field) {
                at++;
            }
            const int step = GetKeyState(VK_SHIFT) < 0 ? fields - 1 : 1;
            m_field = order[(at + step) % fields];
            return true;
        }
        return EditTextKey(TextOf(m_field), EditOf(m_field), key);
    }
    bool OnChar(WCHAR c) override {
        if (!m_typing) {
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
        if (c == 0x1B || c == L'\t') {
            return false;
        }
        // (The time takes its digits and a separator only, a few.)
        if (m_field == 3 && c >= 0x20 && c != 0x7F && !iswdigit(c) &&
            c != L':' && c != L'.') {
            return true;
        }
        std::wstring& text = TextOf(m_field);
        const bool taken =
            c != L'\n' &&
            EditTextChar(text, EditOf(m_field), c,
                         m_field == 3 ? kMaxScheduleTime : kMaxCommandText,
                         m_hwnd);
        std::replace(text.begin(), text.end(), L'\n', L' ');
        return taken;
    }
    bool AnimateContents(double dt) override {
        const bool scrolling = m_scroll.Animate(dt);
        // (A run's check for a moment.)
        const bool ran = m_ranId && NowSeconds() - m_ranAt < 1.5;
        if (!ran) {
            m_ranId = 0;
        }
        return AnimateTyping(m_typing, scrolling || ran);
    }
    // The file chosen (only from its thread): what the form opens, and its
    // name if it has none yet.
    bool OnAppMessage(UINT msg, WPARAM, LPARAM lParam) override {
        // The keys recorded (from the keyboard hook, see SetRecording).
        if (msg == WM_APP_SHORTCUT_RECORDED) {
            if (!m_recording) {
                return false;
            }
            OnShortcutRecorded((int)lParam);
            return true;
        }
        if (msg != WM_APP_COMMAND_PICKED || !DialogDone(m_pickThread)) {
            return false;
        }
        std::unique_ptr<std::wstring> picked((std::wstring*)lParam);
        if (picked && m_typing && !m_terminal) {
            m_target = *picked;
            m_targetEdit.Reset();
            m_targetEdit.caret = m_target.size();
            if (m_name.empty()) {
                m_name = PathFindFileName(picked->c_str());
                if (const size_t dot = m_name.find_last_of(L'.');
                    dot != std::wstring::npos && dot > 0) {
                    m_name.erase(dot);
                }
                m_nameEdit.Reset();
                m_nameEdit.caret = m_name.size();
            }
            m_field = 2;
        }
        // Back in front (the dialog had it).
        SetForegroundWindow(m_hwnd);
        Layout();
        return true;
    }
    // Closing or going away: no keys wanted anymore.
    void OnClose() override { SetRecording(false); }
    // The island going away with the dialog still open: it's closed, and
    // what it chose (posted to this window, about to go) freed here.
    void OnDestroy() override {
        SetRecording(false);
        delete (std::wstring*)EndDialogJob(m_hwnd, &m_pickThread,
                                           WM_APP_COMMAND_PICKED);
    }

   public:
    // Commands added elsewhere (dropped on the pill, see
    // AddDroppedCommands): listed, open (a command being typed stays).
    void Reload() {
        if (IsOpen()) {
            m_commands = Commands();
            PrepareIcons();
            Layout();
            Render();
        }
    }

   private:
    enum class Part {
        None,
        New,
        Add,
        Cancel,
        KindOpen,
        KindTerminal,
        // "Choose..." beside what it opens, and the switch for the pill.
        Choose,
        PinSwitch,
        Row,
        Run,
        Pin,
        Edit,
        Delete,
        // The form's keys: record them, or take them away.
        ShortcutRecord,
        ShortcutClear,
        // The switch to run by itself, the time's AM or PM, and a day (the
        // hit's id: 0 to 6, the week's order).
        RunSwitch,
        AmPm,
        Day,
    };
    struct Hit {
        Part part = Part::None;
        long long id = 0;
        bool operator==(const Hit&) const = default;
    };
    struct Row {
        long long id;
        D2D1_RECT_F rect;
        D2D1_RECT_F run;
        D2D1_RECT_F pin;
        D2D1_RECT_F edit;
        D2D1_RECT_F remove;
        // Its keys' chip, over the row's right end (empty for none).
        D2D1_RECT_F keys;
        // When it runs by itself (empty for none).
        std::wstring schedule;
    };

    const UserCommand* Find(long long id) const {
        for (const auto& command : m_commands) {
            if (command.id == id) {
                return &command;
            }
        }
        return nullptr;
    }
    // The next keys pressed go to this panel (see ShortcutKeyProc), or (`on`
    // false) no more; the settings' recording, if any, is told it's over.
    void SetRecording(bool on) {
        if (on == m_recording) {
            return;
        }
        m_recording = on;
        if (on && g_shortcutRecording && g_shortcutRecorder != m_hwnd) {
            if (const HWND other = g_shortcutRecorder) {
                PostMessage(other, WM_APP_SHORTCUT_RECORDED, 0, -1);
            }
        }
        if (on || g_shortcutRecorder == m_hwnd) {
            g_shortcutRecorder = on ? m_hwnd : nullptr;
            g_shortcutRecording = on;
        }
        UpdateShortcutHook();
    }
    // Keys came (-1: Escape cancelled it): kept for the form unless they
    // clash with another shortcut; without Win, Ctrl or Alt, it waits for
    // others (they'd take that key from every app).
    void OnShortcutRecorded(int combo) {
        if (combo >= 0 &&
            !((combo >> 8) & (kShortcutWin | kShortcutCtrl | kShortcutAlt))) {
            m_status = Tr(L"use Win, Ctrl or Alt with a key",
                          L"use Win, Ctrl ou Alt com uma tecla");
            Layout();
            return;
        }
        SetRecording(false);
        m_status.clear();
        if (combo >= 0) {
            const int clash = CommandShortcutClashOf(
                combo, m_editingId, m_commands, g_shortcutKeys.load(),
                g_minimizeShortcut.load(), g_clickThroughShortcut.load());
            if (clash != kClashNone) {
                m_status = CommandShortcutClashText(clash, combo);
            } else {
                m_shortcut = combo;
                if (ShortcutTaken(combo)) {
                    m_status = Tr(L"Windows or another app uses them too, the "
                                  L"island takes them first",
                                  L"o Windows ou outro app também usa, a ilha "
                                  L"pega antes");
                }
            }
        }
        Layout();
    }
    // Kept, the pills laid out again, and the list read back (with each
    // one's icon file).
    void Save() {
        SaveCommands(m_commands);
        m_commands = Commands();
        CommandsChanged();
        PrepareIcons();
    }
    // The form's fields: 0 the name, 1 what it opens or the command line,
    // 2 an opening one's arguments, 3 the time it runs by itself.
    std::wstring& TextOf(int field) {
        return field == 0   ? m_name
               : field == 1 ? m_target
               : field == 2 ? m_arguments
                            : m_time;
    }
    TextEdit& EditOf(int field) {
        return field == 0   ? m_nameEdit
               : field == 1 ? m_targetEdit
               : field == 2 ? m_argumentsEdit
                            : m_timeEdit;
    }
    D2D1_RECT_F BoxOf(int field) const {
        return field == 0   ? m_nameBox
               : field == 1 ? m_targetBox
               : field == 2 ? m_argsBox
                            : m_timeBox;
    }

    void StartTyping(long long id) {
        m_typing = true;
        m_editingId = id;
        m_name.clear();
        m_target.clear();
        m_arguments.clear();
        m_terminal = false;
        m_pinned = false;
        m_shortcut = 0;
        m_scheduled = false;
        m_scheduleDays = kCommandEveryDay;
        int minute = 8 * 60;
        if (const UserCommand* command = Find(id)) {
            m_name = command->name;
            m_target = command->target;
            m_arguments = command->arguments;
            m_terminal = command->terminal;
            m_pinned = command->pinned;
            m_shortcut = command->shortcut;
            if (command->scheduleDays) {
                m_scheduled = true;
                m_scheduleDays = command->scheduleDays;
                minute = command->scheduleMinute;
            }
        }
        // (The time to be typed: with 12 hours, its 1 to 12 and its AM or PM.)
        m_pm = minute >= 12 * 60;
        m_time = ScheduleTimeText(minute, ClockShows12Hours());
        for (int field = 0; field < 4; field++) {
            EditOf(field).Reset();
            EditOf(field).caret = TextOf(field).size();
        }
        m_field = 0;
        m_status.clear();
        g_lastTyped = NowSeconds();
        Layout();
        StartIslandAnimation();
    }
    void StopTyping() {
        SetRecording(false);
        m_typing = false;
        m_editingId = 0;
        m_shortcut = 0;
        m_scheduled = false;
        m_name.clear();
        m_target.clear();
        m_arguments.clear();
        m_time.clear();
        for (int field = 0; field < 4; field++) {
            EditOf(field).Reset();
        }
        Layout();
    }
    // Kept (without what it'd open, nothing; without a name, what it opens
    // names it).
    void Commit() {
        auto trimmed = [](const std::wstring& text) {
            const size_t first = text.find_first_not_of(L' ');
            const size_t last = text.find_last_not_of(L' ');
            return first == std::wstring::npos
                       ? std::wstring()
                       : text.substr(first, last - first + 1);
        };
        const std::wstring target = trimmed(m_target);
        if (target.empty()) {
            m_field = 1;
            m_status = m_terminal ? Tr(L"Type the command line.",
                                       L"Digite a linha de comando.")
                                  : Tr(L"Type what it opens.",
                                       L"Digite o que ele abre.");
            Layout();
            return;
        }
        // (Its time typed, if it runs by itself.)
        int scheduleMinute = 0;
        if (m_scheduled) {
            scheduleMinute =
                ParseScheduleTime(m_time, ClockShows12Hours(), m_pm);
            if (scheduleMinute < 0) {
                m_field = 3;
                m_status = Tr(L"Type the time as hours and minutes, like "
                              L"08:30.",
                              L"Digite o horário em horas e minutos, como "
                              L"08:30.");
                Layout();
                return;
            }
        }
        // (The island's shortcuts may have changed since they were recorded.)
        if (m_shortcut) {
            const int clash = CommandShortcutClashOf(
                m_shortcut, m_editingId, m_commands, g_shortcutKeys.load(),
                g_minimizeShortcut.load(), g_clickThroughShortcut.load());
            if (clash != kClashNone) {
                m_status = CommandShortcutClashText(clash, m_shortcut);
                m_shortcut = 0;
                Layout();
                return;
            }
        }
        UserCommand command;
        command.name = trimmed(m_name).empty() ? target : trimmed(m_name);
        command.target = target;
        command.arguments = m_terminal ? std::wstring() : trimmed(m_arguments);
        command.terminal = m_terminal;
        command.pinned = m_pinned;
        command.shortcut = m_shortcut;
        if (m_scheduled) {
            command.scheduleMinute = scheduleMinute;
            command.scheduleDays = m_scheduleDays;
        }
        const auto old = std::find_if(
            m_commands.begin(), m_commands.end(),
            [&](const UserCommand& each) { return each.id == m_editingId; });
        if (m_editingId && old != m_commands.end()) {
            command.id = old->id;
            *old = command;
        } else {
            command.id = NowStamp();
            m_commands.push_back(command);
        }
        Save();
        StopTyping();
    }

    // The commands' icons (see CommandIconPath), made as the panel opens or
    // its list changes, never inside a frame (each may ask Explorer); kept
    // between openings, the ones no longer listed let go, one not found
    // asked again later (see AppIconRetryAt).
    void PrepareIcons() {
        ID2D1RenderTarget* target = DrawingTarget();
        if (!target || !Wic()) {
            return;
        }
        std::erase_if(m_icons, [&](const KeptAppIcon& icon) {
            return std::none_of(m_commands.begin(), m_commands.end(),
                                [&](const UserCommand& command) {
                                    return command.iconPath == icon.appId;
                                });
        });
        const double now = NowSeconds();
        for (const auto& command : m_commands) {
            const std::wstring& path = command.iconPath;
            if (path.empty()) {
                continue;
            }
            KeptAppIconFor(m_icons, target, Wic(), m_hwnd, path,
                           (int)std::round(32 * m_scale), now);
        }
    }
    // A command's icon, as made (see PrepareIcons; none is kept for an empty
    // path).
    ID2D1Bitmap* IconOf(const std::wstring& path) const {
        return KeptIconOf(m_icons, path);
    }

    void Layout() {
        const float s = m_scale;
        const float width = std::round(kCommandsWidth * s);
        const float padding = std::round(14 * s);
        const float gap = std::round(8 * s);
        float y = padding;
        const float header = std::round(32 * s);
        m_new = {padding, y, padding + std::round(240 * s), y + header};
        m_count = {m_new.right, y, width - padding - std::round(4 * s),
                   y + header};
        y += header + gap;
        const float box = std::round(38 * s);
        const float button = std::round(34 * s);
        // (A field's name over it.)
        const float label = std::round(18 * s);
        auto labelOver = [&](D2D1_RECT_F* rect) {
            *rect = {padding + std::round(2 * s), y, width - padding,
                     y + label};
            y += label + std::round(4 * s);
        };
        if (m_typing) {
            labelOver(&m_nameLabel);
            m_nameBox = {padding, y, width - padding, y + box};
            y += box + gap * 1.5f;
            const float half = std::floor((width - padding * 2 - gap) / 2);
            m_kindOpen = {padding, y, padding + half, y + button};
            m_kindTerminal = {width - padding - half, y, width - padding,
                              y + button};
            y += button + std::round(4 * s);
            // (What the kind chosen does, in a line or two.)
            m_kindHint = {padding + std::round(2 * s), y, width - padding,
                          y + std::round(30 * s)};
            y += std::round(30 * s) + gap / 2;
            // (Two lines: a path is often longer than the box. An opening
            // one's with "Choose..." beside it.)
            labelOver(&m_targetLabel);
            const float tall = std::round(56 * s);
            const float choose = m_terminal ? 0 : std::round(120 * s);
            m_targetBox = {padding, y,
                           width - padding - (choose > 0 ? choose + gap : 0),
                           y + tall};
            m_choose = {};
            if (choose > 0) {
                m_choose = {width - padding - choose, y, width - padding,
                            y + box};
            }
            y += tall + gap * 1.5f;
            m_argsLabel = m_argsBox = {};
            if (!m_terminal) {
                labelOver(&m_argsLabel);
                m_argsBox = {padding, y, width - padding, y + box};
                y += box + gap * 1.5f;
            }
            // The keys that run it (optional): a button to record them, and
            // an x beside it (only with some) to take them away.
            labelOver(&m_shortcutLabel);
            const bool keys = m_shortcut || m_recording;
            m_shortcutChip = {padding, y,
                              width - padding - (keys ? button + gap : 0),
                              y + button};
            m_shortcutClear = {};
            if (keys) {
                m_shortcutClear = {width - padding - button, y,
                                   width - padding, y + button};
            }
            y += button + gap * 1.5f;
            // Run by itself: its switch, then (only when on) its time (with
            // its AM or PM when the clock shows 12 hours), its days and what
            // they mean.
            m_runRow = {padding, y, width - padding, y + button};
            y += button + gap;
            m_timeLabel = m_timeBox = m_amPm = m_daysLabel = m_scheduleHint =
                {};
            m_dayRects.fill({});
            if (m_scheduled) {
                labelOver(&m_timeLabel);
                m_timeBox = {padding, y, padding + std::round(96 * s),
                             y + box};
                if (ClockShows12Hours()) {
                    m_amPm = {m_timeBox.right + gap, y,
                              m_timeBox.right + gap + std::round(64 * s),
                              y + box};
                }
                y += box + gap * 1.5f;
                const float circle = std::round(30 * s);
                const float spread = (width - padding * 2 - circle * 7) / 6;
                for (int i = 0; i < 7; i++) {
                    const float left =
                        std::round(padding + i * (circle + spread));
                    m_dayRects[i] = {left, y, left + circle, y + circle};
                }
                y += circle + std::round(6 * s);
                m_daysLabel = {padding + std::round(2 * s), y, width - padding,
                               y + std::round(18 * s)};
                y += std::round(18 * s);
                // (Three lines: the longer translations.)
                m_scheduleHint = {padding + std::round(2 * s), y,
                                  width - padding, y + std::round(44 * s)};
                y += std::round(44 * s) + gap / 2;
            }
            m_pinRow = {padding, y, width - padding, y + button};
            y += button + gap;
            m_cancel = {padding, y, padding + half, y + button};
            m_add = {width - padding - half, y, width - padding, y + button};
            y += button + gap;
        } else {
            m_nameBox = m_kindOpen = m_kindTerminal = m_targetBox = m_choose =
                m_argsBox = m_pinRow = m_cancel = m_add = m_nameLabel =
                    m_targetLabel = m_argsLabel = m_kindHint =
                        m_shortcutLabel = m_shortcutChip = m_shortcutClear =
                            m_runRow = m_timeLabel = m_timeBox = m_amPm =
                                m_daysLabel = m_scheduleHint = {};
            m_dayRects.fill({});
        }
        m_statusRect = {};
        if (!m_status.empty()) {
            m_statusRect = {padding, y, width - padding,
                            y + std::round(18 * s)};
            y += std::round(18 * s) + gap / 2;
        }
        m_rows.clear();
        const float row = std::round(56 * s);
        const float square = std::round(32 * s);
        float listY = 0;
        for (const auto& command : m_commands) {
            const D2D1_RECT_F rect{padding, listY, width - padding,
                                   listY + row};
            const float middle = rect.top + row / 2;
            auto at = [&](int fromRight) {
                const float right =
                    rect.right - std::round(10 * s) -
                    fromRight * (square + std::round(4 * s));
                return D2D1_RECT_F{right - square, middle - square / 2, right,
                                   middle + square / 2};
            };
            D2D1_RECT_F keys{};
            if (command.shortcut) {
                keys = KeysChip(command.shortcut,
                                at(3).left - std::round(6 * s), rect.top);
            }
            m_rows.push_back({command.id, rect, at(3), at(2), at(1), at(0),
                              keys, CommandScheduleText(command)});
            listY += row + std::round(6 * s);
        }
        m_none = {};
        if (m_commands.empty()) {
            m_none = {padding, listY, width - padding,
                      listY + std::round(56 * s)};
            listY += std::round(56 * s);
        }
        const float content = std::max(std::round(56 * s), listY);
        const float room =
            std::max(std::round(120 * s), ListMaxHeight() - y - padding);
        const float viewport = std::min(content, room);
        m_listViewport = {0, y, width, y + viewport};
        m_scroll.SetSizes(viewport, content);
        y += viewport + padding;
        m_size = {(LONG)width, (LONG)std::ceil(y)};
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
        if (PointInRect(pt, m_kindOpen)) {
            return {Part::KindOpen};
        }
        if (PointInRect(pt, m_kindTerminal)) {
            return {Part::KindTerminal};
        }
        if (PointInRect(pt, m_choose)) {
            return {Part::Choose};
        }
        if (PointInRect(pt, m_shortcutChip)) {
            return {Part::ShortcutRecord};
        }
        if (PointInRect(pt, m_shortcutClear)) {
            return {Part::ShortcutClear};
        }
        if (PointInRect(pt, m_runRow)) {
            return {Part::RunSwitch};
        }
        if (PointInRect(pt, m_amPm)) {
            return {Part::AmPm};
        }
        for (int i = 0; i < 7; i++) {
            if (PointInRect(pt, m_dayRects[i])) {
                return {Part::Day, i};
            }
        }
        if (PointInRect(pt, m_pinRow)) {
            return {Part::PinSwitch};
        }
        POINT inList;
        if (!ListPoint(pt, &inList)) {
            return {};
        }
        for (const auto& row : m_rows) {
            if (!PointInRect(inList, row.rect)) {
                continue;
            }
            if (PointInRect(inList, row.run)) {
                return {Part::Run, row.id};
            }
            if (PointInRect(inList, row.pin)) {
                return {Part::Pin, row.id};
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

    // The chip with a command's keys, as wide as they are, ending at `right`
    // and `top` over its row (made when the list is laid out, never in a
    // frame).
    D2D1_RECT_F KeysChip(int combo, float right, float top) const {
        const float s = m_scale;
        const std::wstring text = ShortcutText(combo, false);
        winrt::com_ptr<IDWriteTextLayout> layout;
        if (!m_smallFormat ||
            FAILED(m_dwrite->CreateTextLayout(
                text.c_str(), (UINT32)text.size(), m_smallFormat.get(),
                std::round(300 * s), std::round(20 * s), layout.put()))) {
            return {};
        }
        layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        DWRITE_TEXT_METRICS metrics{};
        layout->GetMetrics(&metrics);
        const float width =
            std::ceil(metrics.widthIncludingTrailingWhitespace) +
            std::round(14 * s);
        const float least = std::round(40 * s);
        return {right - std::max(width, least), top + std::round(8 * s), right,
                top + std::round(28 * s)};
    }

    // A row with a switch at its end (green when on), lit under the mouse.
    void DrawSwitchRow(ID2D1RenderTarget* target,
                       ID2D1SolidColorBrush* brush,
                       const D2D1_RECT_F& row,
                       bool hover,
                       PCWSTR text,
                       bool on) {
        const float s = m_scale;
        const float lit = Hover(row, hover);
        const float radius = std::round(9 * s);
        brush->SetColor(Fg(0.05f + 0.05f * lit));
        GlassFill(target, {row, radius, radius}, brush);
        const float middle = (row.top + row.bottom) / 2;
        const float knobRoom = std::round(11 * s);
        const D2D1_RECT_F knob{row.right - std::round(10 * s) -
                                   std::round(40 * s),
                               middle - knobRoom,
                               row.right - std::round(10 * s),
                               middle + knobRoom};
        brush->SetColor(Fg(0.9f));
        target->DrawText(text, (UINT32)wcslen(text), m_textFormat.get(),
                         {row.left + std::round(12 * s),
                          middle - std::round(9 * s),
                          knob.left - std::round(8 * s),
                          middle + std::round(10 * s)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        brush->SetColor(on ? D2D1::ColorF(0.19f, 0.82f, 0.35f, 1)
                           : Fg(0.22f));
        target->FillRoundedRectangle({knob, knobRoom, knobRoom}, brush);
        const float dot = knobRoom - std::round(2 * s);
        brush->SetColor(KnobColor(on ? 1.0f : 0.0f));
        target->FillEllipse(
            {{on ? knob.right - knobRoom : knob.left + knobRoom, middle},
             dot,
             dot},
            brush);
    }

    std::vector<UserCommand> m_commands;
    bool m_typing = false;
    long long m_editingId = 0;
    std::wstring m_name;
    std::wstring m_target;
    std::wstring m_arguments;
    TextEdit m_nameEdit;
    TextEdit m_targetEdit;
    TextEdit m_argumentsEdit;
    int m_field = 0;
    bool m_terminal = false;
    bool m_pinned = false;
    // The form's keys (0: none), and whether the hook is waiting for them.
    int m_shortcut = 0;
    bool m_recording = false;
    // Run by itself: whether, its time as typed (with 12 hours its AM or PM
    // is chosen apart) and its days (bit 0 Sunday).
    bool m_scheduled = false;
    std::wstring m_time;
    TextEdit m_timeEdit;
    bool m_pm = false;
    int m_scheduleDays = kCommandEveryDay;
    // Choosing a file: its dialog's thread.
    HANDLE m_pickThread = nullptr;
    // The icons of what they open, by file (for this scale).
    std::vector<KeptAppIcon> m_icons;
    float m_iconScale = 0;
    // What went wrong last (a run that couldn't start, the form), and the
    // one just run (a check for a moment).
    std::wstring m_status;
    long long m_ranId = 0;
    double m_ranAt = 0;
    Hit m_hover;
    D2D1_RECT_F m_new{}, m_count{}, m_nameBox{}, m_kindOpen{},
        m_kindTerminal{}, m_targetBox{}, m_choose{}, m_argsBox{}, m_pinRow{},
        m_add{}, m_cancel{}, m_none{}, m_statusRect{}, m_nameLabel{},
        m_targetLabel{}, m_argsLabel{}, m_kindHint{}, m_shortcutLabel{},
        m_shortcutChip{}, m_shortcutClear{}, m_runRow{}, m_timeLabel{},
        m_timeBox{}, m_amPm{}, m_daysLabel{}, m_scheduleHint{};
    std::array<D2D1_RECT_F, 7> m_dayRects{};
    std::vector<Row> m_rows;
};

void CommandsPanel::Draw(ID2D1RenderTarget* target,
                         ID2D1SolidColorBrush* brush) {
    if (!Ready()) {
        return;
    }
    const float s = m_scale;
    // "+ New command" ("Edit command" while one is changed).
    {
        const bool editing = m_typing && m_editingId;
        DrawNewButton(target, brush, m_new, m_hover.part == Part::New, editing,
                      editing ? Tr(L"Edit command", L"Editar comando")
                              : Tr(L"New command", L"Novo comando"),
                      m_titleFormat.get());
        // (How many, over the list: not while one is changed.)
        if (!m_typing) {
            const std::wstring count = std::to_wstring(m_commands.size());
            brush->SetColor(Fg(0.45f));
            DrawAlignedText(target, brush, m_smallFormat.get(),
                            DWRITE_TEXT_ALIGNMENT_TRAILING, count, m_count,
                            D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
    }
    if (m_typing) {
        auto label = [&](const D2D1_RECT_F& rect, PCWSTR text) {
            brush->SetColor(Fg(0.6f));
            target->DrawText(text, (UINT32)wcslen(text), m_smallFormat.get(),
                             rect, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        };
        label(m_nameLabel, Tr(L"Name", L"Nome"));
        DrawTextBox(target, brush, m_nameBox, m_name, m_nameEdit,
                    Tr(L"Name (like Downloads)", L"Nome (como Downloads)"),
                    m_field == 0);
        DrawButton(target, brush, m_kindOpen,
                   Tr(L"Open something", L"Abrir algo"), !m_terminal,
                   m_hover.part == Part::KindOpen);
        DrawButton(target, brush, m_kindTerminal,
                   Tr(L"Run a command line", L"Rodar uma linha de comando"),
                   m_terminal, m_hover.part == Part::KindTerminal);
        {
            PCWSTR hint =
                m_terminal
                    ? Tr(L"Runs in cmd.exe without a window; a terminal shows "
                         L"only if it fails.",
                         L"Roda no cmd.exe sem janela; um terminal só aparece "
                         L"se ele falhar.")
                    : Tr(L"Opens a program, a file, a folder, a link or a "
                         L"settings page, like the Run box (Win+R).",
                         L"Abre um programa, arquivo, pasta, link ou página "
                         L"de configurações, como a caixa Executar (Win+R).");
            brush->SetColor(Fg(0.5f));
            target->DrawText(hint, (UINT32)wcslen(hint), m_smallFormat.get(),
                             m_kindHint, brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        label(m_targetLabel, m_terminal
                                 ? Tr(L"Command line", L"Linha de comando")
                                 : Tr(L"What it opens", L"O que ele abre"));
        DrawTextBox(target, brush, m_targetBox, m_target, m_targetEdit,
                    m_terminal
                        ? Tr(L"Command (cmd, without a window)",
                             L"Comando (cmd, sem janela)")
                        : Tr(L"Program, file, folder, link or ms-settings:",
                             L"Programa, arquivo, pasta, link ou "
                             L"ms-settings:"),
                    m_field == 1);
        if (m_choose.right > m_choose.left) {
            DrawButton(target, brush, m_choose,
                       Tr(L"Choose...", L"Escolher..."), false,
                       m_hover.part == Part::Choose,
                       m_pickThread ? 0.5f : 1.0f);
        }
        if (!m_terminal) {
            label(m_argsLabel,
                  Tr(L"Arguments (optional)", L"Argumentos (opcional)"));
            DrawTextBox(target, brush, m_argsBox, m_arguments,
                        m_argumentsEdit,
                        Tr(L"Arguments (if any)", L"Argumentos (se tiver)"),
                        m_field == 2);
        }
        // The keys: a button (blue while it waits for them) with the ones
        // recorded, and an x to take them away.
        label(m_shortcutLabel, Tr(L"Keyboard shortcut (optional)",
                                  L"Atalho de teclado (opcional)"));
        {
            const std::wstring keys =
                m_recording ? std::wstring(Tr(L"Press the keys",
                                              L"Pressione as teclas"))
                : m_shortcut ? ShortcutText(m_shortcut)
                             : std::wstring(Tr(L"Record shortcut",
                                               L"Gravar atalho"));
            DrawButton(target, brush, m_shortcutChip, keys.c_str(),
                       m_recording, m_hover.part == Part::ShortcutRecord);
            if (m_shortcutClear.right > m_shortcutClear.left) {
                DrawIconButton(target, brush, m_shortcutClear, 0xE711,
                               m_hover.part == Part::ShortcutClear, 0.6f);
            }
        }
        // Run by itself: a switch, then (only when on) the time to type
        // (with an AM or PM button when the clock shows 12 hours), the days
        // as circles, what they mean and when it doesn't run.
        DrawSwitchRow(target, brush, m_runRow, m_hover.part == Part::RunSwitch,
                      Tr(L"Run by itself, at a time",
                         L"Rodar sozinho, em um horário"),
                      m_scheduled);
        if (m_scheduled) {
            label(m_timeLabel,
                  Tr(L"Time (hour:minute)", L"Horário (hora:minuto)"));
            DrawTextBox(target, brush, m_timeBox, m_time, m_timeEdit,
                        ClockShows12Hours() ? L"8:30" : L"08:30", m_field == 3);
            if (m_amPm.right > m_amPm.left) {
                std::wstring marker;
                AlarmTimeText(m_pm ? 13 * 60 : 60, &marker);
                if (marker.empty()) {
                    marker = m_pm ? L"PM" : L"AM";
                }
                DrawButton(target, brush, m_amPm, marker.c_str(), false,
                           m_hover.part == Part::AmPm);
            }
            DrawWeekdays(target, brush, m_buttonFormat.get(),
                         m_smallFormat.get(), m_scheduleDays, m_dayRects.data(),
                         m_hover.part == Part::Day ? (int)m_hover.id : -1,
                         6850, AlarmDaysText(m_scheduleDays), m_daysLabel);
            PCWSTR hint =
                Tr(L"It runs only while the island is on. A time missed while "
                   L"the PC slept or the island was off isn't made up.",
                   L"Só roda com a ilha ligada. Um horário perdido com o PC "
                   L"dormindo ou a ilha desligada não é recuperado depois.");
            brush->SetColor(Fg(0.5f));
            target->DrawText(hint, (UINT32)wcslen(hint), m_smallFormat.get(),
                             m_scheduleHint, brush,
                             D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        // A button on the pill: its name, and a switch (green when on).
        DrawSwitchRow(target, brush, m_pinRow, m_hover.part == Part::PinSwitch,
                      Tr(L"Button on the island (its icon on the pill)",
                         L"Botão na ilha (o ícone dele na pílula)"),
                      m_pinned);
        DrawButton(target, brush, m_cancel, Tr(L"Cancel", L"Cancelar"), false,
                   m_hover.part == Part::Cancel);
        DrawButton(target, brush, m_add,
                   m_editingId ? Tr(L"Save  (Enter)", L"Salvar  (Enter)")
                               : Tr(L"Add  (Enter)", L"Adicionar  (Enter)"),
                   true, m_hover.part == Part::Add);
    }
    if (!m_status.empty()) {
        brush->SetColor(D2D1::ColorF(1.0f, 0.55f, 0.5f, 1));
        target->DrawText(m_status.c_str(), (UINT32)m_status.size(),
                         m_smallFormat.get(), m_statusRect, brush,
                         D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }
    BeginScrollArea(target, m_listViewport, m_scroll);
    if (m_none.bottom > m_none.top) {
        PCWSTR none = Tr(L"None yet: a program, a folder, a link or a command "
                         L"line, a click away",
                         L"Nenhum ainda: um programa, uma pasta, um link ou "
                         L"uma linha de comando, a um clique");
        brush->SetColor(Fg(0.4f));
        DrawAlignedText(target, brush, m_smallFormat.get(),
                        DWRITE_TEXT_ALIGNMENT_CENTER, none, m_none);
    }
    for (const auto& row : m_rows) {
        const UserCommand* command = Find(row.id);
        if (!command) {
            continue;
        }
        const bool hover = m_hover.id == row.id;
        const float radius = std::round(12 * s);
        brush->SetColor(Fg(hover ? 0.08f : 0.05f));
        GlassFill(target, {row.rect, radius, radius}, brush);
        // Its icon: what it opens' own, or its kind's.
        const float middle = (row.rect.top + row.rect.bottom) / 2;
        const float iconSize = std::round(32 * s);
        const D2D1_RECT_F icon{row.rect.left + std::round(12 * s),
                               middle - iconSize / 2,
                               row.rect.left + std::round(12 * s) + iconSize,
                               middle + iconSize / 2};
        if (ID2D1Bitmap* bitmap = IconOf(command->iconPath)) {
            DrawBitmapSmooth(target, bitmap, icon);
        } else {
            const WCHAR glyph = CommandGlyph(*command);
            brush->SetColor(Fg(0.85f));
            DrawGlyph(target, &glyph, 1, m_bigIconFormat.get(), icon, brush);
        }
        const float textLeft = icon.right + std::round(12 * s);
        const float textRight = row.run.left - std::round(6 * s);
        brush->SetColor(Fg(0.95f));
        target->DrawText(command->name.c_str(), (UINT32)command->name.size(),
                         m_boldFormat.get(),
                         {textLeft, row.rect.top + std::round(9 * s),
                          row.keys.right > row.keys.left
                              ? row.keys.left - std::round(6 * s)
                              : textRight,
                          row.rect.top + std::round(29 * s)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        // Its keys, in a small chip where its name ends.
        if (row.keys.right > row.keys.left) {
            const float chipRadius = (row.keys.bottom - row.keys.top) / 2;
            brush->SetColor(Fg(0.1f));
            GlassFill(target, {row.keys, chipRadius, chipRadius}, brush);
            const std::wstring keys = ShortcutText(command->shortcut, false);
            brush->SetColor(Fg(0.75f));
            DrawAlignedText(target, brush, m_smallFormat.get(),
                            DWRITE_TEXT_ALIGNMENT_CENTER, keys, row.keys,
                            D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }
        std::wstring what =
            command->arguments.empty()
                ? command->target
                : command->target + L" " + command->arguments;
        // (When it runs by itself, first.)
        if (!row.schedule.empty()) {
            what = row.schedule + L" · " + what;
        }
        brush->SetColor(Fg(0.45f));
        target->DrawText(what.c_str(), (UINT32)what.size(),
                         m_smallFormat.get(),
                         {textLeft, row.rect.top + std::round(29 * s),
                          textRight, row.rect.bottom - std::round(6 * s)},
                         brush, D2D1_DRAW_TEXT_OPTIONS_CLIP);
        DrawIconButton(target, brush, row.run,
                       m_ranId == row.id ? kGlyphCheck : kGlyphPlay,
                       hover && m_hover.part == Part::Run,
                       m_ranId == row.id ? 0.95f : 0.6f);
        DrawIconButton(target, brush, row.pin, kGlyphPin,
                       hover && m_hover.part == Part::Pin,
                       command->pinned ? 0.95f : 0.35f);
        DrawIconButton(target, brush, row.edit, kGlyphPencil,
                       hover && m_hover.part == Part::Edit, 0.45f);
        DrawIconButton(target, brush, row.remove, kGlyphDelete,
                       hover && m_hover.part == Part::Delete, 0.35f);
    }
    EndScrollArea(target);
    DrawScrollBar(target, brush, m_listViewport, m_scroll);
}

////////////////////////////////////////////////////////////////////////////////
// Keyboard shortcuts to remember: the keys (recorded by pressing them) and
// what they do, written by the user; a box filters them.

struct ShortcutNote {
    long long id = 0;
    std::wstring keys;
    std::wstring description;
};
constexpr size_t kMaxShortcuts = 300;
// The file picked comes back to the panel (lParam: the shortcuts read, an
// std::vector<ShortcutNote>* it takes; null when none).
constexpr UINT WM_APP_SHORTCUTS_IMPORTED = WM_APP + 69;
// A backup's file dialog closed (see BackupThreadProc).
constexpr UINT WM_APP_BACKUP_DONE = WM_APP + 71;

// "alt + shift + h" as "Alt+Shift+H".
std::wstring TidyKeys(const std::wstring& keys) {
    std::wstring tidy;
    size_t at = 0;
    while (at <= keys.size()) {
        size_t plus = keys.find(L'+', at);
        std::wstring key = keys.substr(
            at, plus == std::wstring::npos ? std::wstring::npos : plus - at);
        const size_t first = key.find_first_not_of(L" \t");
        const size_t last = key.find_last_not_of(L" \t");
        key = first == std::wstring::npos ? L""
                                          : key.substr(first, last - first + 1);
        std::wstring lower = key;
        for (auto& c : lower) {
            c = towlower(c);
        }
        static const struct {
            PCWSTR from;
            PCWSTR to;
        } kNames[] = {{L"alt", L"Alt"},      {L"ctrl", L"Ctrl"},
                      {L"control", L"Ctrl"}, {L"shift", L"Shift"},
                      {L"win", L"Win"},      {L"lwin", L"Win"},
                      {L"rwin", L"Win"},     {L"super", L"Win"},
                      {L"return", L"Enter"}, {L"enter", L"Enter"},
                      {L"left", L"\u2190"},  {L"right", L"\u2192"},
                      {L"up", L"\u2191"},    {L"down", L"\u2193"},
                      {L"space", L"Space"},  {L"tab", L"Tab"},
                      {L"escape", L"Esc"},   {L"esc", L"Esc"},
                      {L"oem_1", L";"},      {L"oem_2", L"/"},
                      {L"oem_3", L"`"},      {L"oem_4", L"["},
                      {L"oem_5", L"\\"},     {L"oem_6", L"]"},
                      {L"oem_7", L"'"},      {L"oem_plus", L"Plus"},
                      {L"oem_minus", L"-"},  {L"oem_comma", L"Comma"},
                      {L"oem_period", L"."}};
        bool named = false;
        for (const auto& name : kNames) {
            if (lower == name.from) {
                key = name.to;
                named = true;
            }
        }
        if (!named && !key.empty()) {
            key[0] = towupper(key[0]);
        }
        if (!key.empty()) {
            tidy += (tidy.empty() ? L"" : L"+") + key;
        }
        if (plus == std::wstring::npos) {
            break;
        }
        at = plus + 1;
    }
    return tidy;
}

// The shortcuts in a file: lines "keys : what they do" (whkd's format;
// "#" starts a comment, "." an option).
std::vector<ShortcutNote> ParseShortcutsFile(const std::wstring& text) {
    std::vector<ShortcutNote> found;
    long long id = NowStamp();
    for (std::wstring& line : SplitTextLines(text)) {
        while (!line.empty() && (line.back() == L'\r' || line.back() == L' ')) {
            line.pop_back();
        }
        const size_t start = line.find_first_not_of(L" \t");
        if (start == std::wstring::npos || line[start] == L'#' ||
            line[start] == L'.' || line[start] == L'[') {
            continue;
        }
        const size_t colon = line.find(L':', start);
        if (colon == std::wstring::npos || colon == start) {
            continue;
        }
        const std::wstring keys = TidyKeys(line.substr(start, colon - start));
        std::wstring what = line.substr(colon + 1);
        // Without a comment at its end.
        const size_t comment = what.find(L" #");
        if (comment != std::wstring::npos) {
            what.erase(comment);
        }
        const size_t whatStart = what.find_first_not_of(L" \t");
        what = whatStart == std::wstring::npos ? L"" : what.substr(whatStart);
        // Keys are short words joined by "+".
        if (keys.empty() || keys.size() > 60 || what.empty() ||
            keys.find(L' ') != std::wstring::npos) {
            continue;
        }
        found.push_back({id++, keys, what.substr(0, 200)});
    }
    return found;
}

// A file dialog's owner: a hidden window of the dialog's thread, not the
// panel, since the panel's thread mustn't be sent messages by the dialog (it
// may be waiting for this thread). Topmost, so the dialog shows over the
// island's panels; placed in the middle of the panel's screen.
HWND CreateFileDialogOwner(HWND panel) {
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfo(MonitorFromWindow(panel, MONITOR_DEFAULTTOPRIMARY),
                   &monitor);
    return CreateWindowEx(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"STATIC", nullptr,
                          WS_POPUP,
                          (monitor.rcWork.left + monitor.rcWork.right) / 2,
                          (monitor.rcWork.top + monitor.rcWork.bottom) / 2, 0,
                          0, nullptr, nullptr, nullptr, nullptr);
}

// A text file's text, up to `limit` bytes: UTF-8 (with or without its mark),
// or UTF-16. False if it can't be read. (`icsLines`: an .ics file's folded
// lines joined while still UTF-8, see UnfoldIcsBytes.)
bool ReadTextFile(PCWSTR path,
                  size_t limit,
                  std::wstring* text,
                  bool icsLines) {
    HANDLE file = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                             OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    std::string bytes(limit, '\0');
    DWORD read = 0;
    const bool ok =
        ReadFile(file, bytes.data(), (DWORD)bytes.size(), &read, nullptr);
    CloseHandle(file);
    if (!ok) {
        return false;
    }
    bytes.resize(read);
    text->clear();
    if (read >= 2 && (BYTE)bytes[0] == 0xFF && (BYTE)bytes[1] == 0xFE) {
        text->assign((const WCHAR*)(bytes.data() + 2), (read - 2) / 2);
        return true;
    }
    if (read >= 3 && (BYTE)bytes[0] == 0xEF) {
        bytes.erase(0, 3);
    }
    if (icsLines) {
        bytes.resize(UnfoldIcsBytes(bytes.data(), bytes.size()));
    }
    *text = DecodeUtf8(bytes);
    return true;
}

// Closes a file dialog left open (its thread's), as if cancelled.
BOOL CALLBACK CloseFileDialog(HWND hwnd, LPARAM) {
    WCHAR className[16];
    if (GetClassName(hwnd, className, ARRAYSIZE(className)) &&
        wcscmp(className, L"#32770") == 0) {
        PostMessage(hwnd, WM_CLOSE, 0, 0);
    }
    return TRUE;
}

// Waits for a file dialog's thread to end, closing its dialog (again until
// it ends, in case it was only about to show). One still busy after a few
// seconds (a folder read on a sleeping network drive) is let go: each of
// these threads owns its job, and frees it when the window it posts to is
// gone.
void EndFileDialogThread(HANDLE* thread) {
    if (!*thread) {
        return;
    }
    for (int tries = 0;
         tries < 50 && WaitForSingleObject(*thread, 100) == WAIT_TIMEOUT;
         tries++) {
        EnumThreadWindows(GetThreadId(*thread), CloseFileDialog, 0);
    }
    CloseHandle(*thread);
    *thread = nullptr;
}

