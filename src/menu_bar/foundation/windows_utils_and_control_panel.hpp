#pragma once
DWORD WINAPI BackupThreadProc(LPVOID parameter) {
    auto* job = (BackupJob*)parameter;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    winrt::com_ptr<IFileDialog> dialog;
    if (SUCCEEDED(CoCreateInstance(
            job->save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr,
            CLSCTX_INPROC_SERVER, IID_PPV_ARGS(dialog.put())))) {
        const COMDLG_FILTERSPEC filters[] = {
            job->translate
                ? COMDLG_FILTERSPEC{Tr(L"Texts to translate (*.json)",
                                       L"Textos para traduzir (*.json)"),
                                    L"*.json"}
                : COMDLG_FILTERSPEC{Tr(L"Island backup (*.txt)",
                                       L"Backup da ilha (*.txt)"),
                                    L"*.txt"},
            {Tr(L"All files", L"Todos os arquivos"), L"*.*"}};
        dialog->SetFileTypes(ARRAYSIZE(filters), filters);
        dialog->SetDefaultExtension(job->translate ? L"json" : L"txt");
        if (job->translate) {
            dialog->SetTitle(Tr(L"Save the island's texts to translate",
                                L"Salvar os textos da ilha para traduzir"));
            dialog->SetFileName(job->name.c_str());
        } else if (job->save) {
            dialog->SetTitle(job->logs
                                 ? Tr(L"Save the island's logs",
                                      L"Salvar os logs da ilha")
                                 : Tr(L"Export the island's backup",
                                      L"Exportar o backup da ilha"));
            SYSTEMTIME now;
            GetLocalTime(&now);
            WCHAR name[64];
            swprintf_s(name, L"Mac Island & Dock%s %04d-%02d-%02d.txt",
                       job->logs ? L" logs" : L"", now.wYear, now.wMonth,
                       now.wDay);
            dialog->SetFileName(name);
        } else {
            dialog->SetTitle(Tr(L"Import a backup of the island",
                                L"Importar um backup da ilha"));
        }
        const std::wstring path = ShowFileDialog(dialog.get(), job->panel);
        if (!path.empty()) {
            job->path = path;
            if (job->save) {
                // UTF-8 with its mark (not the texts to translate: JSON
                // readers don't take one).
                std::string bytes = job->translate ? "" : "\xEF\xBB\xBF";
                bytes += EncodeUtf8(job->text);
                // (Whole, or the one there before left as it was.)
                job->done = SaveWhole(path, bytes.data(), bytes.size());
            } else {
                job->done =
                    ReadTextFile(path.c_str(), 8 * 1024 * 1024, &job->text);
            }
        }
    }
    dialog = nullptr;
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    if (!PostMessage(job->panel, WM_APP_BACKUP_DONE, 0, (LPARAM)job)) {
        delete job;
    }
    return 0;
}

// Windows' color dialog for a custom color (on a thread of its own, like the
// backup's file dialog), starting from the one it has.
struct ColorJob {
    HWND panel;
    int color;
    // 0xRRGGBB.
    int value;
    bool done = false;
};

// A color typed or pasted as hex: "RRGGBB", "#RRGGBB", or the short "RGB"
// ("#F80" is #FF8800), as 0xRRGGBB. False for anything else.
bool ParseHexColor(std::wstring_view text, int* rgb) {
    while (!text.empty() && iswspace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && iswspace(text.back())) {
        text.remove_suffix(1);
    }
    if (!text.empty() && text.front() == L'#') {
        text.remove_prefix(1);
    }
    if (text.size() != 3 && text.size() != 6) {
        return false;
    }
    int value = 0;
    for (WCHAR c : text) {
        const int digit = c >= L'0' && c <= L'9'   ? c - L'0'
                          : c >= L'a' && c <= L'f' ? c - L'a' + 10
                          : c >= L'A' && c <= L'F' ? c - L'A' + 10
                                                   : -1;
        if (digit < 0) {
            return false;
        }
        // (The short form: each digit twice.)
        value = text.size() == 3 ? value * 256 + digit * 17
                                 : value * 16 + digit;
    }
    *rgb = value;
    return true;
}

std::wstring FormatHexColor(int rgb) {
    WCHAR text[8];
    swprintf_s(text, L"#%06X", rgb & 0xFFFFFF);
    return text;
}

// The "#RRGGBB" box added under Windows' color dialog (see ColorHookProc) and
// its label, and the dialog's own Red, Green and Blue boxes (COLOR_RED to
// COLOR_BLUE of dlgs.h), which follow the color as it's picked.
constexpr int kColorHexBox = 0x7E01;
constexpr int kColorHexLabel = 0x7E02;
constexpr int kColorRedBox = 706;
constexpr int kColorBlueBox = 708;
constexpr WCHAR kColorHexProp[] = L"MacIslandColorHex";

struct ColorHexState {
    // The dialog's color or the box's text being set here: not answered.
    bool busy = false;
    // The box's text isn't a color (shown in red).
    bool invalid = false;
    UINT setColor = 0;
    HBRUSH badBrush = nullptr;
};

// A box for the color as hex under the dialog's buttons, in every color the
// island's settings pick: a color typed or pasted sets the dialog's at once
// (Enter is its OK), and the dialog's color, picked or typed in its own
// boxes, shows in it. Not a color: shown in red, and the dialog's stays.
// (Its state is ColorThreadProc's, given in lCustData: the dialog may end
// without a WM_DESTROY to the hook.)
UINT_PTR CALLBACK ColorHookProc(HWND dialog,
                                UINT message,
                                WPARAM wParam,
                                LPARAM lParam) {
    auto* state = (ColorHexState*)GetProp(dialog, kColorHexProp);
    switch (message) {
        case WM_INITDIALOG: {
            const auto* choose = (const CHOOSECOLOR*)lParam;
            state = (ColorHexState*)choose->lCustData;
            if (!state) {
                return FALSE;
            }
            state->setColor = RegisterWindowMessage(L"commdlg_SetRGBColor");
            state->badBrush = CreateSolidBrush(RGB(255, 220, 220));
            SetProp(dialog, kColorHexProp, state);
            // Room for the box under everything, in the dialog's own units.
            RECT window{};
            RECT client{};
            GetWindowRect(dialog, &window);
            GetClientRect(dialog, &client);
            RECT label{6, 4, 30, 16};
            RECT box{32, 4, 96, 16};
            RECT strip{0, 0, 0, 20};
            MapDialogRect(dialog, &label);
            MapDialogRect(dialog, &box);
            MapDialogRect(dialog, &strip);
            SetWindowPos(dialog, nullptr, 0, 0, window.right - window.left,
                         window.bottom - window.top + strip.bottom,
                         SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            const HFONT font = (HFONT)SendMessage(dialog, WM_GETFONT, 0, 0);
            // (The box made with its text isn't a change to answer.)
            state->busy = true;
            const int rgb = (GetRValue(choose->rgbResult) << 16) |
                            (GetGValue(choose->rgbResult) << 8) |
                            GetBValue(choose->rgbResult);
            const HWND text = CreateWindowEx(
                0, L"STATIC", Tr(L"Hex", L"Hex"), WS_CHILD | WS_VISIBLE,
                label.left, client.bottom + label.top,
                label.right - label.left, label.bottom - label.top, dialog,
                (HMENU)(INT_PTR)kColorHexLabel, nullptr, nullptr);
            const HWND edit = CreateWindowEx(
                WS_EX_CLIENTEDGE, L"EDIT", FormatHexColor(rgb).c_str(),
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, box.left,
                client.bottom + box.top, box.right - box.left,
                box.bottom - box.top, dialog, (HMENU)(INT_PTR)kColorHexBox,
                nullptr, nullptr);
            for (HWND control : {text, edit}) {
                if (control && font) {
                    SendMessage(control, WM_SETFONT, (WPARAM)font, TRUE);
                }
            }
            if (edit) {
                SendMessage(edit, EM_LIMITTEXT, 12, 0);
            }
            state->busy = false;
            return FALSE;
        }
        case WM_COMMAND: {
            if (!state || state->busy || HIWORD(wParam) != EN_CHANGE) {
                break;
            }
            const int id = LOWORD(wParam);
            const HWND box = GetDlgItem(dialog, kColorHexBox);
            if (id == kColorHexBox) {
                WCHAR text[32] = L"";
                GetWindowText(box, text, ARRAYSIZE(text));
                int rgb = 0;
                const bool valid = ParseHexColor(text, &rgb);
                if (state->invalid == valid) {
                    state->invalid = !valid;
                    InvalidateRect(box, nullptr, TRUE);
                }
                if (valid) {
                    state->busy = true;
                    SendMessage(dialog, state->setColor, 0,
                                RGB((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF,
                                    rgb & 0xFF));
                    state->busy = false;
                }
            } else if (id >= kColorRedBox && id <= kColorBlueBox && box) {
                BOOL read = FALSE;
                int channels[3];
                for (int i = 0; i < 3; i++) {
                    channels[i] = (int)std::min(
                        GetDlgItemInt(dialog, kColorRedBox + i, &read, FALSE),
                        255u);
                }
                state->busy = true;
                state->invalid = false;
                SetWindowText(box, FormatHexColor((channels[0] << 16) |
                                                  (channels[1] << 8) |
                                                  channels[2])
                                       .c_str());
                InvalidateRect(box, nullptr, TRUE);
                state->busy = false;
            }
            break;
        }
        case WM_CTLCOLOREDIT:
            if (state && state->invalid &&
                (HWND)lParam == GetDlgItem(dialog, kColorHexBox)) {
                SetTextColor((HDC)wParam, RGB(170, 0, 0));
                SetBkColor((HDC)wParam, RGB(255, 220, 220));
                return (UINT_PTR)state->badBrush;
            }
            break;
        case WM_DESTROY:
            RemoveProp(dialog, kColorHexProp);
            break;
    }
    return FALSE;
}

DWORD WINAPI ColorThreadProc(LPVOID parameter) {
    auto* job = (ColorJob*)parameter;
    const HWND owner = CreateFileDialogOwner(job->panel);
    COLORREF custom[16] = {};
    CHOOSECOLOR choose{sizeof(choose)};
    choose.hwndOwner = owner;
    choose.rgbResult = RGB((job->value >> 16) & 0xFF, (job->value >> 8) & 0xFF,
                           job->value & 0xFF);
    choose.lpCustColors = custom;
    choose.lpfnHook = ColorHookProc;
    ColorHexState hex;
    choose.lCustData = (LPARAM)&hex;
    choose.Flags = CC_FULLOPEN | CC_RGBINIT | CC_ENABLEHOOK;
    if (ChooseColor(&choose)) {
        job->value = (GetRValue(choose.rgbResult) << 16) |
                     (GetGValue(choose.rgbResult) << 8) |
                     GetBValue(choose.rgbResult);
        job->done = true;
    }
    if (hex.badBrush) {
        DeleteObject(hex.badBrush);
    }
    if (owner) {
        DestroyWindow(owner);
    }
    if (!PostMessage(job->panel, WM_APP_COLOR_DONE, 0, (LPARAM)job)) {
        delete job;
    }
    return 0;
}

// Windows' font dialog for the island's font (`which` 0) or the clock's
// (1), on a thread of its own like the color dialog, starting from the
// one it has; only the fonts' names (no size or style: the island's).
struct FontJob {
    HWND panel;
    int which;
    LOGFONT font;
    bool done = false;
};

DWORD WINAPI FontThreadProc(LPVOID parameter) {
    auto* job = (FontJob*)parameter;
    const HWND owner = CreateFileDialogOwner(job->panel);
    CHOOSEFONT choose{sizeof(choose)};
    choose.hwndOwner = owner;
    choose.lpLogFont = &job->font;
    // (Scalable fonts only: DirectWrite draws no raster ones.)
    choose.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_NOSIZESEL |
                   CF_NOSTYLESEL | CF_NOSCRIPTSEL | CF_NOVERTFONTS |
                   CF_FORCEFONTEXIST | CF_SCALABLEONLY;
    if (ChooseFont(&choose)) {
        job->done = true;
    }
    if (owner) {
        DestroyWindow(owner);
    }
    if (!PostMessage(job->panel, WM_APP_FONT_DONE, 0, (LPARAM)job)) {
        delete job;
    }
    return 0;
}

// The font picked, by DirectWrite's family name (the dialog's may name a
// style too, like "Arial Black"); its own name when DirectWrite can't
// tell (not a TrueType or OpenType font).
std::wstring FontFamilyOf(IDWriteFactory* dwrite, const LOGFONT& font) {
    winrt::com_ptr<IDWriteGdiInterop> interop;
    winrt::com_ptr<IDWriteFont> picked;
    winrt::com_ptr<IDWriteFontFamily> family;
    winrt::com_ptr<IDWriteLocalizedStrings> names;
    if (!dwrite || FAILED(dwrite->GetGdiInterop(interop.put())) ||
        FAILED(interop->CreateFontFromLOGFONT(&font, picked.put())) ||
        FAILED(picked->GetFontFamily(family.put())) ||
        FAILED(family->GetFamilyNames(names.put()))) {
        return font.lfFaceName;
    }
    UINT32 index = 0;
    BOOL found = FALSE;
    if (FAILED(names->FindLocaleName(L"en-us", &index, &found)) || !found) {
        index = 0;
    }
    UINT32 length = 0;
    if (FAILED(names->GetStringLength(index, &length))) {
        return font.lfFaceName;
    }
    std::wstring name(length + 1, L'\0');
    if (FAILED(names->GetString(index, name.data(), length + 1))) {
        return font.lfFaceName;
    }
    name.resize(length);
    return name;
}

// The next keys pressed go to the panel (see ShortcutKeyProc), or (`start`
// false) no more.
void ControlPanel::StartShortcutRecording(bool start) {
    if (start == m_recordingShortcut) {
        return;
    }
    m_recordingShortcut = start;
    // (Another island's settings may be recording now: left as they are.)
    if (start || g_shortcutRecorder == m_hwnd) {
        g_shortcutRecorder = start ? m_hwnd : nullptr;
        g_shortcutRecording = start;
    }
    UpdateShortcutHook();
}

void ControlPanel::OnShortcutRecorded(int combo) {
    // (Without Win, Ctrl or Alt it'd take the key from every app: it waits
    // for another.)
    if (combo >= 0 &&
        !((combo >> 8) & (kShortcutWin | kShortcutCtrl | kShortcutAlt))) {
        m_shortcutNote = Tr(L"use Win, Ctrl or Alt with a key",
                            L"use Win, Ctrl ou Alt com uma tecla");
        Layout();
        return;
    }
    StartShortcutRecording(false);
    m_shortcutNote =
        combo < 0 ? std::wstring() : SetIslandShortcut(m_recordingSlot, combo);
    Layout();
}

// The island going away with a dialog still open: it's closed, and its job
// (posted to this window, about to go) freed here.
void ControlPanel::OnDestroy() {
    StartShortcutRecording(false);
    m_lyricsAppIcons.clear();
    StopWifi();
    // (One dialog at a time: only one of these threads is running.)
    delete (BackupJob*)EndDialogJob(m_hwnd, &m_backupThread,
                                    WM_APP_BACKUP_DONE);
    delete (ColorJob*)EndDialogJob(m_hwnd, &m_colorThread, WM_APP_COLOR_DONE);
    delete (FolderPickJob*)EndDialogJob(m_hwnd, &m_iconThread,
                                        WM_APP_FOLDER_PICKED);
    delete (FontJob*)EndDialogJob(m_hwnd, &m_fontThread, WM_APP_FONT_DONE);
    MSG msg;
    // (The workers' answers still on their way: lost with the window.)
    while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_BRIGHTNESS_LIST,
                                 WM_APP_BRIGHTNESS_LIST, PM_REMOVE)) {
        delete (std::vector<BrightnessMonitor>*)msg.lParam;
    }
    while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_HOTSPOT_CONFIG,
                                 WM_APP_HOTSPOT_CONFIG, PM_REMOVE)) {
        delete (HotspotAnswer*)msg.lParam;
    }
}

// One dialog at a time (the panel stays open while one shows).
void ControlPanel::StartColorDialog(int color) {
    if (m_dialogShown) {
        return;
    }
    // (An icon's: its own color, or the icons' one.)
    const int icon =
        color >= kIconColorDialog
            ? IconColorOf((WCHAR)(color - kIconColorDialog))
            : -1;
    auto* job = new ColorJob{
        m_hwnd, color,
        color >= kIconColorDialog
            ? (icon >= 0 ? icon : g_customColors[kColorIcons])
        : color == kLyricsColorDialog     ? g_settings.islandLyricsOwnColor
        : color == kVisualizerColorDialog ? g_settings.islandVisualizerOwnColor
        : color == kPetColorDialog ? g_settings.islandPetOwnColor
        : color == kToothlessPetColorDialog
            ? g_settings.islandToothlessPetOwnColor
        : color == kViceColorDialog ? g_settings.islandViceOwnColor
        : color == kBatteryColorDialog ? g_settings.islandBatteryChargeOwnColor
        : color >= kFillColorDialog ? FillChoiceRgb(color - kFillColorDialog, 3)
                                    : g_customColors[color]};
    m_colorThread = StartDialogThread(ColorThreadProc, job);
}

void ControlPanel::StartFontDialog(int which) {
    if (m_dialogShown) {
        return;
    }
    auto* job = new FontJob{m_hwnd, which, {}};
    // (The one it has: the clock's own, the island's, or Windows'.)
    std::wstring now = which == 1 && !g_clockFont.empty() ? g_clockFont
                                                           : g_textFont;
    if (now.empty()) {
        now = L"Segoe UI Variable Text";
    }
    wcsncpy_s(job->font.lfFaceName, now.c_str(), _TRUNCATE);
    job->font.lfHeight = -16;
    job->font.lfWeight = FW_NORMAL;
    job->font.lfCharSet = DEFAULT_CHARSET;
    m_fontThread = StartDialogThread(FontThreadProc, job);
}

// The calendar's color dialog, like the control center's.
void CalendarPanel::StartColorDialog(const std::wstring& source, int color) {
    if (m_dialogShown) {
        return;
    }
    auto* job = new ColorJob{m_hwnd, 0, color};
    m_colorSource = source;
    m_colorThread = StartDialogThread(ColorThreadProc, job);
}

// (Only from its thread: the job is its.)
bool CalendarPanel::OnColorDone(LPARAM lParam) {
    if (!DialogDone(m_colorThread)) {
        return false;
    }
    std::unique_ptr<ColorJob> job((ColorJob*)lParam);
    if (job->done && m_colorSource.empty()) {
        m_todayColor = job->value & 0xFFFFFF;
        Wh_SetIntValue(L"calendarTodayColor", m_todayColor);
    } else if (job->done) {
        AcquireSRWLockExclusive(&g_agendasLock);
        for (auto& agenda : g_agendas) {
            if (agenda.source == m_colorSource) {
                agenda.color = job->value & 0xFFFFFF;
            }
        }
        IndexAgendaDays();
        ReleaseSRWLockExclusive(&g_agendasLock);
        SaveAgendas();
    }
    SetForegroundWindow(m_hwnd);
    Layout();
    return true;
}

// The calendar going away with the dialog still open: it's closed, and its
// job (posted to this window, about to go) freed here.
void CalendarPanel::EndColorDialog() {
    delete (ColorJob*)EndDialogJob(m_hwnd, &m_colorThread, WM_APP_COLOR_DONE);
}

// A pin's color picked with Windows' color dialog, like the calendar's,
// starting from the one it has.
void FoldersPanel::StartLookColorDialog(const std::wstring& pin) {
    if (m_dialogShown) {
        return;
    }
    const FolderLook* look = LookOf(pin);
    auto* job = new ColorJob{m_hwnd, 0,
                             look && look->color >= 0 ? look->color : 0x0A84FF};
    m_colorPin = pin;
    m_colorThread = StartDialogThread(ColorThreadProc, job);
}

// (Only from its thread: the job is its.) The pin may be gone meanwhile.
bool FoldersPanel::OnLookColorDone(LPARAM lParam) {
    if (!DialogDone(m_colorThread)) {
        return false;
    }
    std::unique_ptr<ColorJob> job((ColorJob*)lParam);
    if (job->done) {
        const FolderLook* look = LookOf(m_colorPin);
        SetLook(m_colorPin, look ? look->glyph : 0, job->value & 0xFFFFFF);
    }
    SetForegroundWindow(m_hwnd);
    Layout();
    return true;
}

// The panel going away with the dialog still open: it's closed, and its job
// (posted to this window, about to go) freed here.
void FoldersPanel::EndLookColorDialog() {
    delete (ColorJob*)EndDialogJob(m_hwnd, &m_colorThread, WM_APP_COLOR_DONE);
}

// The icon pack's folder chosen (Windows' icons saved into it then, when
// `save`).
void ControlPanel::StartIconFolderDialog(bool save) {
    if (m_dialogShown) {
        return;
    }
    auto* job = new FolderPickJob{
        m_hwnd, Tr(L"The folder with your icons", L"A pasta com seus ícones"),
        save ? kIconFolderPickSave : kIconFolderPick, {}};
    m_iconThread = StartDialogThread(FolderPickThreadProc, job);
}

void ControlPanel::StartIconPictureDialog(WCHAR glyph) {
    if (m_dialogShown) {
        return;
    }
    auto* job = new FolderPickJob{
        m_hwnd, Tr(L"A picture for this icon", L"Uma imagem para este ícone"),
        glyph, {}, true};
    m_iconThread = StartDialogThread(FolderPickThreadProc, job);
}

// The "Choose..." button of the Custom (JSON file) AI usage row, left of
// its switch.
D2D1_RECT_F AiCustomButtonRect(const D2D1_RECT_F& row, float s) {
    const float toggleLeft =
        row.right - std::round(8 * s) - std::round(36 * s);
    const float h = std::round(26 * s);
    const float mid = (row.top + row.bottom) / 2;
    return {toggleLeft - std::round(8 * s) - std::round(96 * s), mid - h / 2,
            toggleLeft - std::round(8 * s), mid + h / 2};
}

// The custom AI usage's JSON file chosen with Windows' file dialog (the
// icons' dialog thread; the answer is handled with the icons', where
// WM_APP_FOLDER_PICKED is).
void ControlPanel::StartAiCustomFileDialog() {
    if (m_dialogShown) {
        return;
    }
    m_iconThread = StartAiCustomFileThread(m_hwnd);
    m_dialogShown = m_iconThread != nullptr;
}

// A sound file chosen for an event with Windows' file dialog (the icons'
// dialog thread, see FolderPickThreadProc; the answer is handled with the
// icons', where WM_APP_FOLDER_PICKED is).
void ControlPanel::StartPetSoundFileDialog(int sound) {
    if (m_dialogShown) {
        return;
    }
    auto* job = new FolderPickJob{
        m_hwnd, Tr(L"A sound for this event", L"Um som para este evento"),
        sound, {}, false, 0, true};
    m_iconThread = StartDialogThread(FolderPickThreadProc, job);
}

// A card's source icon clicked: the island's own sound (0), the pack (1:
// downloaded the first time, again after a failed download) or a file of
// yours (2: the file picker, also to pick another one).
void ControlPanel::SetPetSoundSource(int card, int choice) {
    const PetId pet = (PetId)(card / kPetSounds);
    const int sound = card % kPetSounds;
    PetSoundList sounds = CurrentPetSounds(pet);
    PetSoundSlot& slot = sounds[sound];
    m_petSoundNote.clear();
    if (choice == 2) {
        StartPetSoundFileDialog(card);
        return;
    }
    const int next = choice == 1 && kPetSoundPackCount ? kPetSourcePack
                                                       : kPetSourceNative;
    if (next >= kPetSourcePack) {
        const PetPackState state =
            PetSoundPackStatus(next - kPetSourcePack).state;
        if (slot.source == next && state != PetPackState::Failed) {
            PetPreviewSound(pet, (PetSound)sound);
            return;
        }
        RequestPetSoundPack(next - kPetSourcePack);
    }
    slot.source = next;
    slot.path.clear();
    SetPetSoundList(pet, EncodePetSoundList(sounds));
    PetPreviewSound(pet, (PetSound)sound);
    Layout();
}

// Windows' icons saved into the folder (on a thread, see
// IconSaveThreadProc), then said on the row and the folder opened to change
// them. Only a folder on this computer (one from a backup may not be).
void ControlPanel::SaveWindowsIconsInto(const std::wstring& folder) {
    if (m_dialogShown) {
        return;
    }
    if (!IsLocalDrivePath(folder)) {
        m_iconStatus = Tr(L"Only a folder on this computer",
                          L"Só uma pasta deste computador");
        Layout();
        return;
    }
    auto* job = new FolderPickJob{m_hwnd, nullptr, kIconFolderSaved, folder};
    m_iconStatus =
        Tr(L"Saving Windows' icons…", L"Salvando os ícones do Windows…");
    m_iconThread = StartDialogThread(IconSaveThreadProc, job);
    if (!m_iconThread) {
        m_iconStatus.clear();
    }
    Layout();
}

void ControlPanel::StartBackupDialog(bool save) {
    if (m_dialogShown) {
        return;
    }
    std::wstring text;
    if (save) {
        IslandScope scope(MainIsland());
        SaveActiveProfile();
        text = CaptureBackup();
    }
    auto* job = new BackupJob{m_hwnd, save, std::move(text)};
    m_backupThread = StartDialogThread(BackupThreadProc, job);
}

// The island's texts to translate saved to a file the user picks (the
// backup's dialog): empty ones to fill in, or the language's own to review.
void ControlPanel::StartTranslateDialog() {
    if (m_dialogShown) {
        return;
    }
    const TextLanguage language = IslandTextLanguage();
    auto* job = new BackupJob{m_hwnd, true, TranslationJson(language)};
    job->translate = true;
    job->name = std::wstring(L"mac-island-dock-") +
                (language == TextLanguage::English
                     ? L"new"
                     : kTextLanguageCodes[(int)language]) +
                L".json";
    m_translateStatus.clear();
    m_backupThread = StartDialogThread(BackupThreadProc, job);
}

// The logs saved to a file the user picks (the backup's dialog).
void ControlPanel::StartLogsDialog() {
    if (m_dialogShown) {
        return;
    }
    auto* job = new BackupJob{m_hwnd, true, LogsText()};
    job->logs = true;
    m_backupThread = StartDialogThread(BackupThreadProc, job);
}

void ControlPanel::StartWifi() {
    if (m_wlan || !m_hwnd) {
        return;
    }
    DWORD version;
    if (WlanOpenHandle(2, nullptr, &version, &m_wlan) != ERROR_SUCCESS) {
        m_wlan = nullptr;
        return;
    }
    PWLAN_INTERFACE_INFO_LIST interfaces = nullptr;
    if (WlanEnumInterfaces(m_wlan, nullptr, &interfaces) == ERROR_SUCCESS) {
        if (interfaces->dwNumberOfItems > 0) {
            m_wifiInterface = interfaces->InterfaceInfo[0].InterfaceGuid;
            m_hasWifi = true;
        }
        WlanFreeMemory(interfaces);
    }
    WlanRegisterNotification(m_wlan, WLAN_NOTIFICATION_SOURCE_ACM, TRUE,
                             WlanNotificationCallback, m_hwnd, nullptr,
                             nullptr);
}

void ControlPanel::StopWifi() {
    if (m_wifiListThread) {
        JoinThread(m_wifiListThread);
        MSG msg;
        while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_WIFI_LIST,
                                     WM_APP_WIFI_LIST, PM_REMOVE)) {
            if (msg.lParam != kWifiListRefused) {
                delete (std::vector<WifiNetwork>*)msg.lParam;
            }
        }
    }
    m_wifiListAgain = m_wifiScanAgain = false;
    if (!m_wlan) {
        return;
    }
    // Joins that ended meanwhile, then the ones still pending (the island
    // going away): a profile made for one stays only if it's the network
    // joined now.
    MSG ended;
    while (m_hwnd && PeekMessage(&ended, m_hwnd, WM_APP_WLAN_CONNECTION,
                                 WM_APP_WLAN_CONNECTION, PM_REMOVE)) {
        const std::unique_ptr<WlanConnectionEvent> event(
            (WlanConnectionEvent*)ended.lParam);
        OnWifiJoinEnded(*event);
    }
    if (!m_createdProfiles.empty()) {
        std::wstring joined;
        DWORD size = 0;
        WLAN_CONNECTION_ATTRIBUTES* connection = nullptr;
        if (WlanQueryInterface(m_wlan, &m_wifiInterface,
                               wlan_intf_opcode_current_connection, nullptr,
                               &size, (void**)&connection,
                               nullptr) == ERROR_SUCCESS &&
            connection) {
            if (connection->isState == wlan_interface_state_connected) {
                joined = connection->strProfileName;
            }
            WlanFreeMemory(connection);
        }
        for (const auto& profile : m_createdProfiles) {
            if (profile != joined) {
                WlanDeleteProfile(m_wlan, &m_wifiInterface, profile.c_str(),
                                  nullptr);
            }
        }
        m_createdProfiles.clear();
    }
    WlanRegisterNotification(m_wlan, WLAN_NOTIFICATION_SOURCE_NONE, TRUE,
                             nullptr, nullptr, nullptr, nullptr);
    WlanCloseHandle(m_wlan, nullptr);
    m_wlan = nullptr;
    m_hasWifi = false;
    // Joins' ends still queued (each one allocated by the callback).
    MSG msg;
    while (m_hwnd && PeekMessage(&msg, m_hwnd, WM_APP_WLAN_CONNECTION,
                                 WM_APP_WLAN_CONNECTION, PM_REMOVE)) {
        delete (WlanConnectionEvent*)msg.lParam;
    }
}

struct WifiListJob {
    HWND notify;
    HANDLE wlan;
    GUID wifiInterface;
    bool scan;
    UINT id;
};

