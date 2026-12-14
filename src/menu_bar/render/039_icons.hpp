#pragma once
// The bitmaps' size step for an icon drawn `wanted` pixels big.
int IconPixels(float wanted) {
    for (int size : kIconPixelSizes) {
        if (size >= wanted) {
            return size;
        }
    }
    return kIconPixelSizes[std::size(kIconPixelSizes) - 1];
}

// The bitmaps made for `target` (see IconTargetBitmaps).
IconTargetBitmaps& IconTargetOf(ID2D1RenderTarget* target) {
    auto kept = std::find_if(g_iconTargets.begin(), g_iconTargets.end(),
                             [&](const IconTargetBitmaps& entry) {
                                 return entry.target.get() == target;
                             });
    if (kept == g_iconTargets.end()) {
        // The targets only kept here (their windows gone) go first, then the
        // least used one when there are too many.
        std::erase_if(g_iconTargets, [](const IconTargetBitmaps& entry) {
            entry.target->AddRef();
            return entry.target->Release() == 1;
        });
        if (g_iconTargets.size() >= kIconTargetsMost) {
            g_iconTargets.erase(std::min_element(
                g_iconTargets.begin(), g_iconTargets.end(),
                [](const IconTargetBitmaps& a, const IconTargetBitmaps& b) {
                    return a.used < b.used;
                }));
        }
        g_iconTargets.push_back({});
        kept = std::prev(g_iconTargets.end());
        kept->target.copy_from(target);
    }
    kept->used = ++g_iconUses;
    return *kept;
}

// A source's picture as a bitmap of `target`'s, at least `wanted` pixels
// big (or as big as it is); nullptr if it can't be.
ID2D1Bitmap* IconBitmap(ID2D1RenderTarget* target,
                        UINT serial,
                        const IconPicture& picture,
                        float wanted) {
    const int pixels = IconPixels(wanted);
    IconTargetBitmaps* kept = &IconTargetOf(target);
    int misses = 0;
    for (const auto& made : kept->bitmaps) {
        if (made.serial == serial && made.glyph == picture.glyph &&
            made.pixels == pixels) {
            if (made.bitmap || NowSeconds() < made.retryAt) {
                return made.bitmap.get();
            }
            misses = made.misses + 1;
        }
    }
    // (The ones of pictures read before go, and the one tried again.)
    std::erase_if(kept->bitmaps, [&](const IconTargetBitmap& made) {
        return made.glyph == picture.glyph &&
               (made.serial != serial || made.pixels == pixels);
    });
    if (kept->bitmaps.size() >= kIconBitmapsMost) {
        kept->bitmaps.clear();
    }
    winrt::com_ptr<ID2D1Bitmap> bitmap;
    if (!picture.pixels.empty()) {
        // Made smaller to fit, its proportions kept (one already smaller,
        // as it is).
        const float fit =
            std::min(1.0f, (float)pixels / (float)std::max(picture.width,
                                                           picture.height));
        winrt::com_ptr<IWICBitmap> memory;
        winrt::com_ptr<IWICBitmapScaler> scaler;
        if (fit >= 1) {
            target->CreateBitmap(
                D2D1::SizeU(picture.width, picture.height),
                picture.pixels.data(), picture.width * 4,
                D2D1::BitmapProperties(D2D1::PixelFormat(
                    DXGI_FORMAT_B8G8R8A8_UNORM,
                    D2D1_ALPHA_MODE_PREMULTIPLIED)),
                bitmap.put());
        } else if ((g_iconWic ||
                    SUCCEEDED(CoCreateInstance(
                        CLSID_WICImagingFactory, nullptr,
                        CLSCTX_INPROC_SERVER,
                        IID_PPV_ARGS(g_iconWic.put())))) &&
                   SUCCEEDED(g_iconWic->CreateBitmapFromMemory(
                       picture.width, picture.height,
                       GUID_WICPixelFormat32bppPBGRA, picture.width * 4,
                       (UINT)picture.pixels.size(),
                       const_cast<BYTE*>(picture.pixels.data()),
                       memory.put())) &&
                   SUCCEEDED(g_iconWic->CreateBitmapScaler(scaler.put())) &&
                   SUCCEEDED(scaler->Initialize(
                       memory.get(),
                       std::max(1u, (UINT)std::lround(picture.width * fit)),
                       std::max(1u, (UINT)std::lround(picture.height * fit)),
                       WICBitmapInterpolationModeFant))) {
            target->CreateBitmapFromWicBitmap(scaler.get(), nullptr,
                                              bitmap.put());
        }
    }
    kept->bitmaps.push_back(
        {serial, picture.glyph, pixels, bitmap,
         bitmap ? 0 : AppIconRetryAt(false, false, misses, NowSeconds()),
         misses});
    return kept->bitmaps.back().bitmap.get();
}

// Where the font would draw an icon of `size` in `rect` (by `format`'s
// alignments): its square's top left corner.
D2D1_POINT_2F IconCorner(IDWriteTextFormat* format,
                         const D2D1_RECT_F& rect,
                         float size) {
    const DWRITE_TEXT_ALIGNMENT across = format->GetTextAlignment();
    const DWRITE_PARAGRAPH_ALIGNMENT down = format->GetParagraphAlignment();
    return {across == DWRITE_TEXT_ALIGNMENT_LEADING ? rect.left
            : across == DWRITE_TEXT_ALIGNMENT_TRAILING
                ? rect.right - size
                : (rect.left + rect.right - size) / 2,
            down == DWRITE_PARAGRAPH_ALIGNMENT_NEAR ? rect.top
            : down == DWRITE_PARAGRAPH_ALIGNMENT_FAR
                ? rect.bottom - size
                : (rect.top + rect.bottom - size) / 2};
}

// How much `target` draws bigger (an icon's pixels as big as it's drawn).
float TargetZoom(ID2D1RenderTarget* target) {
    D2D1_MATRIX_3X2_F transform;
    target->GetTransform(&transform);
    return std::sqrt(std::fabs(transform._11 * transform._22 -
                               transform._12 * transform._21));
}

// A picture in its own colors drawn as see-through as `brush` would draw.
void DrawIconOwnColors(ID2D1RenderTarget* target,
                       ID2D1Bitmap* bitmap,
                       const D2D1_RECT_F& box,
                       ID2D1Brush* brush) {
    float opacity = brush->GetOpacity();
    winrt::com_ptr<ID2D1SolidColorBrush> solid;
    if (SUCCEEDED(brush->QueryInterface(IID_PPV_ARGS(solid.put())))) {
        opacity *= solid->GetColor().a;
    }
    DrawBitmapSmooth(target, bitmap, box, opacity);
}

// A source's picture for `glyph` drawn where the font would draw it: only
// its shape, in the brush's color like the font's (`tint`), or with its own
// colors. False without one (the source asked for if it isn't yet).
bool DrawIconPicture(ID2D1RenderTarget* target,
                     IconSourceKind kind,
                     std::wstring_view what,
                     WCHAR glyph,
                     IDWriteTextFormat* format,
                     const D2D1_RECT_F& rect,
                     ID2D1Brush* brush,
                     bool tint) {
    AcquireSRWLockShared(&g_iconLock);
    const auto source = std::find_if(
        g_iconSources.begin(), g_iconSources.end(),
        [&](const IconSource& own) {
            return own.kind == kind && own.what == what;
        });
    if (source == g_iconSources.end()) {
        ReleaseSRWLockShared(&g_iconLock);
        RequestIconSource(kind, what);
        return false;
    }
    const auto picture = std::find_if(
        source->pictures.begin(), source->pictures.end(),
        [&](const IconPicture& own) { return own.glyph == glyph; });
    bool drawn = false;
    if (picture != source->pictures.end()) {
        const float size = format->GetFontSize();
        if (ID2D1Bitmap* bitmap = IconBitmap(target, source->serial, *picture,
                                             size * TargetZoom(target))) {
            const D2D1_POINT_2F corner = IconCorner(format, rect, size);
            const D2D1_SIZE_U pixels = bitmap->GetPixelSize();
            const float fit =
                size / (float)std::max(pixels.width, pixels.height);
            const float width = pixels.width * fit;
            const float height = pixels.height * fit;
            const D2D1_RECT_F box{corner.x + (size - width) / 2,
                                  corner.y + (size - height) / 2,
                                  corner.x + (size + width) / 2,
                                  corner.y + (size + height) / 2};
            if (tint) {
                // (Its opacity as the mask, which Direct2D only draws
                // aliased.)
                const D2D1_ANTIALIAS_MODE mode = target->GetAntialiasMode();
                target->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
                target->FillOpacityMask(bitmap, brush,
                                        D2D1_OPACITY_MASK_CONTENT_GRAPHICS,
                                        &box);
                target->SetAntialiasMode(mode);
            } else {
                DrawIconOwnColors(target, bitmap, box, brush);
            }
            drawn = true;
        }
    }
    ReleaseSRWLockShared(&g_iconLock);
    return drawn;
}

// Another font's format (kept, see g_iconFormats); nullptr if it can't be.
IDWriteTextFormat* IconFontFormatFor(PCWSTR family,
                                     float size,
                                     DWRITE_TEXT_ALIGNMENT across,
                                     DWRITE_PARAGRAPH_ALIGNMENT down) {
    if (!g_iconDwrite &&
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                   __uuidof(IDWriteFactory),
                                   (IUnknown**)g_iconDwrite.put()))) {
        return nullptr;
    }
    auto made = std::find_if(
        g_iconFormats.begin(), g_iconFormats.end(),
        [&](const IconFontFormat& kept) {
            return kept.family == family && kept.size == size &&
                   kept.across == across && kept.down == down;
        });
    if (made == g_iconFormats.end()) {
        if (g_iconFormats.size() >= kIconFormatsMost) {
            g_iconFormats.clear();
        }
        winrt::com_ptr<IDWriteTextFormat> own;
        if (FAILED(g_iconDwrite->CreateTextFormat(
                family, nullptr, DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size,
                L"", own.put()))) {
            return nullptr;
        }
        own->SetTextAlignment(across);
        own->SetParagraphAlignment(down);
        own->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        g_iconFormats.push_back({family, size, across, down, own});
        made = std::prev(g_iconFormats.end());
    }
    return made->format.get();
}

// `text` drawn with another font, in `format`'s place and size (times
// `scale`): Windows 10's icons, an emoji in the brush's color.
void DrawIconWithFont(ID2D1RenderTarget* target,
                      PCWSTR family,
                      PCWSTR text,
                      IDWriteTextFormat* format,
                      float scale,
                      const D2D1_RECT_F& rect,
                      ID2D1Brush* brush) {
    if (IDWriteTextFormat* own = IconFontFormatFor(
            family, format->GetFontSize() * scale, format->GetTextAlignment(),
            format->GetParagraphAlignment())) {
        target->DrawText(text, (UINT32)wcslen(text), own, rect, brush);
    }
}

// An emoji in its own colors drawn where the font would draw `glyph`'s
// icon. Drawn once in a bitmap (each size step, see IconBitmap): a color
// emoji is many layers, too slow to draw with every frame.
void DrawColorEmoji(ID2D1RenderTarget* target,
                    WCHAR glyph,
                    PCWSTR emoji,
                    IDWriteTextFormat* format,
                    const D2D1_RECT_F& rect,
                    ID2D1Brush* brush) {
    // (Kept as the pictures of source 0, which no source is.)
    constexpr UINT kEmojiSerial = 0;
    const float size = format->GetFontSize();
    const int pixels = IconPixels(size * TargetZoom(target));
    IconTargetBitmaps& kept = IconTargetOf(target);
    auto made = std::find_if(kept.bitmaps.begin(), kept.bitmaps.end(),
                             [&](const IconTargetBitmap& own) {
                                 return own.serial == kEmojiSerial &&
                                        own.glyph == glyph &&
                                        own.pixels == pixels;
                             });
    // (None made before: tried again now and then.)
    int misses = 0;
    if (made != kept.bitmaps.end() && !made->bitmap &&
        NowSeconds() >= made->retryAt) {
        misses = made->misses + 1;
        kept.bitmaps.erase(made);
        made = kept.bitmaps.end();
    }
    if (made == kept.bitmaps.end()) {
        if (kept.bitmaps.size() >= kIconBitmapsMost) {
            kept.bitmaps.clear();
        }
        winrt::com_ptr<ID2D1Bitmap> bitmap;
        IDWriteTextFormat* own = IconFontFormatFor(
            kEmojiFont, pixels * kEmojiScale, DWRITE_TEXT_ALIGNMENT_CENTER,
            DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        winrt::com_ptr<ID2D1BitmapRenderTarget> canvas;
        winrt::com_ptr<ID2D1SolidColorBrush> ink;
        if (own) {
            canvas = IconCanvas(target, pixels);
        }
        if (canvas && SUCCEEDED(canvas->CreateSolidColorBrush(
                          D2D1::ColorF(D2D1::ColorF::White), ink.put()))) {
            // (Gray edges: ClearType's colored ones need a background.)
            canvas->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
            canvas->BeginDraw();
            canvas->Clear(D2D1::ColorF(0, 0, 0, 0));
            canvas->DrawText(emoji, (UINT32)wcslen(emoji), own,
                             {0, 0, (float)pixels, (float)pixels}, ink.get(),
                             D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            if (SUCCEEDED(canvas->EndDraw())) {
                canvas->GetBitmap(bitmap.put());
            }
        }
        kept.bitmaps.push_back(
            {kEmojiSerial, glyph, pixels, bitmap,
             bitmap ? 0 : AppIconRetryAt(false, false, misses, NowSeconds()),
             misses});
        made = std::prev(kept.bitmaps.end());
    }
    if (made->bitmap) {
        const D2D1_POINT_2F corner = IconCorner(format, rect, size);
        DrawIconOwnColors(target, made->bitmap.get(),
                          {corner.x, corner.y, corner.x + size,
                           corner.y + size},
                          brush);
    } else {
        // (No bitmap: in the brush's color.)
        DrawIconWithFont(target, kEmojiFont, emoji, format, kEmojiScale, rect,
                         brush);
    }
}

// Whether Windows 10's icon font has `glyph` (its newer icons are only in
// Windows 11's), asked once each.
bool Windows10FontHas(WCHAR glyph) {
    for (const auto& [kept, has] : g_windows10Glyphs) {
        if (kept == glyph) {
            return has;
        }
    }
    bool has = false;
    winrt::com_ptr<IDWriteFontCollection> fonts;
    UINT32 index = 0;
    BOOL exists = FALSE;
    winrt::com_ptr<IDWriteFontFamily> family;
    winrt::com_ptr<IDWriteFont> font;
    if ((g_iconDwrite ||
         SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                       __uuidof(IDWriteFactory),
                                       (IUnknown**)g_iconDwrite.put()))) &&
        SUCCEEDED(g_iconDwrite->GetSystemFontCollection(fonts.put())) &&
        SUCCEEDED(fonts->FindFamilyName(kWindows10IconFont, &index,
                                        &exists)) &&
        exists && SUCCEEDED(fonts->GetFontFamily(index, family.put())) &&
        SUCCEEDED(family->GetFirstMatchingFont(
            DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, font.put()))) {
        font->HasCharacter(glyph, &exists);
        has = exists;
    }
    g_windows10Glyphs.push_back({glyph, has});
    return has;
}

// The icon drawn by the user's choice (see IconPackId): a picture chosen
// for it, the pack's picture or emoji, or Windows 10's; false for the
// font's (Windows 11's), as before. On the islands' thread only (the dock's
// icons in explorer stay the font's).
bool DrawChosenIcon(ID2D1RenderTarget* target,
                    WCHAR glyph,
                    IDWriteTextFormat* format,
                    const D2D1_RECT_F& rect,
                    ID2D1Brush* brush) {
    const int pack = g_settings.islandIconPack;
    if ((pack == kIconPackWindows && g_iconFiles.files.empty()) ||
        GetCurrentThreadId() != g_islandThreadId) {
        return false;
    }
    // (Only the mod's icons: not a letter or a figure drawn alone.)
    const IconInfo* icon = FindIcon(glyph);
    if (!icon) {
        return false;
    }
    const bool ownColors = g_settings.islandIconColors == 1;
    if (std::any_of(g_iconFiles.files.begin(), g_iconFiles.files.end(),
                    [&](const auto& file) { return file.first == glyph; }) &&
        DrawIconPicture(target, IconSourceKind::Files, g_iconFiles.text,
                        glyph, format, rect, brush, !ownColors)) {
        return true;
    }
    switch (pack) {
        case kIconPackWindows10: {
            if (wcscmp(IconFont(), kWindows10IconFont) == 0 ||
                !Windows10FontHas(glyph)) {
                return false;
            }
            const WCHAR text[] = {glyph, 0};
            DrawIconWithFont(target, kWindows10IconFont, text, format, 1,
                             rect, brush);
            return true;
        }
        case kIconPackEmoji:
            if (!icon->emoji) {
                return false;
            }
            if (ownColors) {
                DrawColorEmoji(target, glyph, icon->emoji, format, rect,
                               brush);
            } else {
                DrawIconWithFont(target, kEmojiFont, icon->emoji, format,
                                 kEmojiScale, rect, brush);
            }
            return true;
        case kIconPackFolder:
            return !g_iconFolder.empty() &&
                   DrawIconPicture(target, IconSourceKind::Folder,
                                   g_iconFolder, glyph, format, rect, brush,
                                   !ownColors);
        default:
            if (const OnlineIconPack* online = FindOnlineIconPack(pack)) {
                return DrawIconPicture(target, IconSourceKind::Online,
                                       online->folder, glyph, format, rect,
                                       brush, true);
            }
            return false;
    }
}

// Text drawn with `format` aligned as `alignment` (the drawing of
// DrawText), the format aligned LEADING again, as they are all made.
void DrawAlignedText(ID2D1RenderTarget* target,
                     ID2D1Brush* brush,
                     IDWriteTextFormat* format,
                     DWRITE_TEXT_ALIGNMENT alignment,
                     std::wstring_view text,
                     const D2D1_RECT_F& rect,
                     D2D1_DRAW_TEXT_OPTIONS options =
                         D2D1_DRAW_TEXT_OPTIONS_NONE) {
    format->SetTextAlignment(alignment);
    target->DrawText(text.data(), (UINT32)text.size(), format, rect, brush,
                     options);
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
}

// An icon of the font drawn (like DrawText), as the user chose (see
// DrawChosenIcon).
void DrawGlyph(ID2D1RenderTarget* target,
               const WCHAR* text,
               UINT32 length,
               IDWriteTextFormat* format,
               const D2D1_RECT_F& rect,
               ID2D1Brush* brush,
               D2D1_DRAW_TEXT_OPTIONS options = D2D1_DRAW_TEXT_OPTIONS_NONE) {
    // (In its own color, if one was chosen for it, as see-through as the
    // brush would draw it.)
    winrt::com_ptr<ID2D1SolidColorBrush> solid;
    D2D1_COLOR_F before{};
    if (const int color = length == 1 ? IconColorOf(text[0]) : -1;
        color >= 0 &&
        SUCCEEDED(brush->QueryInterface(IID_PPV_ARGS(solid.put())))) {
        before = solid->GetColor();
        solid->SetColor(D2D1::ColorF(((color >> 16) & 0xFF) / 255.0f,
                                     ((color >> 8) & 0xFF) / 255.0f,
                                     (color & 0xFF) / 255.0f, before.a));
    }
    if (length != 1 || !DrawChosenIcon(target, text[0], format, rect, brush)) {
        // (A weather icon the pack hasn't has no glyph in the font: its
        // emoji, in its colors.)
        const IconInfo* weather =
            length == 1 && IsWeatherIconGlyph(text[0]) ? FindIcon(text[0])
                                                       : nullptr;
        if (!weather) {
            target->DrawText(text, length, format, rect, brush, options);
        } else if (weather->emoji &&
                   GetCurrentThreadId() == g_islandThreadId) {
            DrawColorEmoji(target, text[0], weather->emoji, format, rect,
                           brush);
        }
    }
    if (solid) {
        solid->SetColor(before);
    }
}

// The picture a weather sky asks for (see WeatherSky), by the icons chosen
// (islandWeatherIcons): the icon pack's, or one of the sets' (in color for
// Meteocons, in the brush's color for Weather Icons), as big as `format`'s
// font and by its alignments. False without one (not a mark, no picture in
// that pack or set, or it isn't read yet: the emoji is drawn instead).
bool DrawWeatherPicture(ID2D1RenderTarget* target,
                        ID2D1Brush* brush,
                        const std::wstring& sky,
                        IDWriteTextFormat* format,
                        const D2D1_RECT_F& rect) {
    if (!IsWeatherSky(sky) || !format) {
        return false;
    }
    const WCHAR glyph = sky[1];
    const int choice = g_settings.islandWeatherIcons;
    if (choice == 1) {
        // (The first time: the pack's pictures asked for again, with the
        // weather's.)
        if (!g_weatherFromPacks.exchange(true)) {
            IconSourceKind kind;
            std::wstring what;
            if (CurrentIconSource(&kind, &what)) {
                RequestIconSource(kind, what, true);
            }
        }
        return DrawChosenIcon(target, glyph, format, rect, brush);
    }
    if (const OnlineIconPack* set = FindOnlineIconPack(WeatherSetOf(choice))) {
        return DrawIconPicture(target, IconSourceKind::Online, set->folder,
                               glyph, format, rect, brush, choice != 2);
    }
    return false;
}

// The weather's pictures asked for now, after the choice: the icon pack's
// (read again, for the weather's), or the set's (downloaded once; again if
// it failed).
void RequestWeatherPictures() {
    const int choice = g_settings.islandWeatherIcons;
    if (choice == 1) {
        g_weatherFromPacks = true;
        IconSourceKind kind;
        std::wstring what;
        if (CurrentIconSource(&kind, &what)) {
            RequestIconSource(kind, what, true);
        }
    } else if (const OnlineIconPack* set =
                   FindOnlineIconPack(WeatherSetOf(choice))) {
        RequestIconSource(IconSourceKind::Online, set->folder, true);
    }
}

// Instagram's logo in lines (a rounded square, a lens, a dot), the size of an
// icon of the font, around its middle.
void DrawInstagramLogo(ID2D1RenderTarget* target,
                       ID2D1Brush* brush,
                       D2D1_POINT_2F middle,
                       float size) {
    const float half = size / 2;
    const float stroke = std::max(1.0f, size / 12);
    const float inset = stroke / 2;
    target->DrawRoundedRectangle(
        {{middle.x - half + inset, middle.y - half + inset,
          middle.x + half - inset, middle.y + half - inset},
         size * 0.28f,
         size * 0.28f},
        brush, stroke);
    target->DrawEllipse({middle, size * 0.22f, size * 0.22f}, brush, stroke);
    const float dot = stroke * 0.8f;
    target->FillEllipse(
        {{middle.x + size * 0.25f, middle.y - size * 0.25f}, dot, dot}, brush);
}

////////////////////////////////////////////////////////////////////////////////
// Her sound packs (kPetSoundPacks), downloaded when an event's source is set
// to one: a thread of its own gets each <key>.wav it hasn't yet, one after the
// other, into the mod's storage ("sound-packs", like the icon packs'), the
// progress told for the settings. A file the server doesn't have or that
// isn't a sound is a failure (tried again on the next click). The events
// whose file isn't there play the island's.

enum class PetPackState { Idle, Downloading, Failed };
struct PetPackStatus {
    PetPackState state = PetPackState::Idle;
    int done = 0;
    int total = 0;
};
SRWLOCK g_petPackLock = SRWLOCK_INIT;
PetPackStatus g_petPacks[kPetSoundPackCount];
std::vector<int> g_petPackJobs;
HANDLE g_petPackThread = nullptr;
bool g_petPackAlive = false;
std::atomic<bool> g_petPackStop{false};
HttpsCancel g_petPackCancel;
// A pack's file is a short sound.
constexpr size_t kPetPackFileMost = 4 * 1024 * 1024;

// A pack's folder, made if it isn't there (empty if it can't be).
std::wstring PetSoundPackFolderMade(int pack) {
    return MadePackFolder(PetSoundPackFolder(pack));
}

void PetPackTell(int pack, PetPackState state, int done, int total) {
    AcquireSRWLockExclusive(&g_petPackLock);
    g_petPacks[pack] = {state, done, total};
    ReleaseSRWLockExclusive(&g_petPackLock);
    TellIconsRead();
}

// Whether a downloaded file of a pack is the one reviewed: its SHA-256 is
// the pack's for that event.
bool PetPackFileChecked(int pack, int sound, const std::vector<BYTE>& data) {
    UCHAR hash[32];
    if (!BCRYPT_SUCCESS(BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                                   (PUCHAR)data.data(), (ULONG)data.size(),
                                   hash, sizeof(hash)))) {
        return false;
    }
    char hex[65];
    for (int i = 0; i < 32; i++) {
        sprintf_s(hex + i * 2, 3, "%02x", hash[i]);
    }
    return memcmp(hex, kPetSoundPacks[pack].hashes + sound * 64, 64) == 0;
}

// The pack's files not on this computer yet, put in its folder one by one,
// the count told as it goes; false if one couldn't be, a file the server
// doesn't have or that isn't the one reviewed too (a pack has all of them:
// the whole pack missing, a wrong version, is a failure tried again later,
// never remembered as "none"). The ones before are kept: the next time, only
// the rest.
bool DownloadPetSoundPack(int pack) {
    const std::wstring folder = PetSoundPackFolderMade(pack);
    std::vector<int> missing;
    for (int i = 0; i < kPetSounds && !folder.empty(); i++) {
        const std::wstring path =
            folder + L"\\" + kPetSoundInfo[i].key + L".wav";
        if (GetFileAttributes(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
            missing.push_back(i);
        }
    }
    if (folder.empty()) {
        PetPackTell(pack, PetPackState::Failed, 0, 0);
        return false;
    }
    if (missing.empty()) {
        PetPackTell(pack, PetPackState::Idle, 0, 0);
        return true;
    }
    const int total = (int)missing.size();
    PetPackTell(pack, PetPackState::Downloading, 0, total);
    for (int n = 0; n < total; n++) {
        const PCWSTR key = kPetSoundInfo[missing[n]].key;
        const std::wstring path = folder + L"\\" + key;
        std::vector<BYTE> data;
        DWORD answer = 0;
        bool ok = HttpsGet(std::wstring(kPetSoundPacks[pack].url) + key +
                               L".wav",
                           &data, kPetPackFileMost, 5000, &g_petPackStop,
                           &g_petPackCancel, &answer);
        if (!ok && !g_petPackStop) {
            IslandLog(L"Sound pack %s: %s not downloaded (%u)",
                      kPetSoundPacks[pack].folder, key, answer);
        }
        PetPcm check;
        if (ok && !PetPackFileChecked(pack, missing[n], data)) {
            IslandLog(L"Sound pack %s: %s isn't the file reviewed",
                      kPetSoundPacks[pack].folder, key);
            ok = false;
        }
        if (!ok || !PetDecodeWav(data.data(), data.size(), &check)) {
            PetPackTell(pack, PetPackState::Failed, n, total);
            return false;
        }
        // (Whole, or not there.)
        if (!SaveWhole(path + L".wav", data.data(), data.size())) {
            PetPackTell(pack, PetPackState::Failed, n, total);
            return false;
        }
        PetPackTell(pack, PetPackState::Downloading, n + 1, total);
    }
    PetPackTell(pack, PetPackState::Idle, total, total);
    return true;
}

DWORD WINAPI PetPackThreadProc(LPVOID) {
    for (;;) {
        int pack = -1;
        AcquireSRWLockExclusive(&g_petPackLock);
        if (!g_petPackJobs.empty() && !g_petPackStop) {
            pack = g_petPackJobs.front();
            g_petPackJobs.erase(g_petPackJobs.begin());
        } else {
            g_petPackAlive = false;
        }
        ReleaseSRWLockExclusive(&g_petPackLock);
        if (pack < 0) {
            break;
        }
        const bool downloaded = DownloadPetSoundPack(pack);
        // (What was cached while its files were missing is made again, also
        // the files a download that stopped partway got.)
        PetCacheForget(kPetSourcePack + pack);
        if (!downloaded && !g_petPackStop) {
            IslandLog(L"Sound pack %s couldn't be downloaded",
                      kPetSoundPacks[pack].folder);
        }
    }
    return 0;
}

// A pack asked for (the island's thread): its missing files downloaded on the
// pack thread, started if it isn't running. Asked again, it tries again.
void RequestPetSoundPack(int pack) {
    if (pack < 0 || pack >= kPetSoundPackCount || g_petPackStop) {
        return;
    }
    AcquireSRWLockExclusive(&g_petPackLock);
    if (g_petPacks[pack].state == PetPackState::Downloading ||
        std::find(g_petPackJobs.begin(), g_petPackJobs.end(), pack) !=
            g_petPackJobs.end()) {
        ReleaseSRWLockExclusive(&g_petPackLock);
        return;
    }
    g_petPackJobs.push_back(pack);
    g_petPacks[pack].state = PetPackState::Downloading;
    if (!g_petPackAlive) {
        // (Made with the lock held, so StopPetSounds waits for this one.)
        if (g_petPackThread) {
            CloseHandle(g_petPackThread);
        }
        g_petPackThread =
            CreateThread(nullptr, 0, PetPackThreadProc, nullptr, 0, nullptr);
        g_petPackAlive = g_petPackThread != nullptr;
        if (!g_petPackAlive) {
            g_petPackJobs.clear();
            g_petPacks[pack].state = PetPackState::Failed;
        }
    }
    ReleaseSRWLockExclusive(&g_petPackLock);
}

PetPackStatus PetSoundPackStatus(int pack) {
    PetPackStatus status;
    if (pack >= 0 && pack < kPetSoundPackCount) {
        AcquireSRWLockShared(&g_petPackLock);
        status = g_petPacks[pack];
        ReleaseSRWLockShared(&g_petPackLock);
    }
    return status;
}

// Whether a pack is downloading (the settings keep drawing the count).
bool PetSoundPackDownloading() {
    for (int pack = 0; pack < kPetSoundPackCount; pack++) {
        if (PetSoundPackStatus(pack).state == PetPackState::Downloading) {
            return true;
        }
    }
    return false;
}

// The island ending: her sounds stopped (the audio and loader threads) and
// a download under way closed at once, all waited for.
void StopPetSounds() {
    g_petPackStop = true;
    CancelHttps(&g_petPackCancel);
    AcquireSRWLockExclusive(&g_petPackLock);
    const HANDLE thread = g_petPackThread;
    ReleaseSRWLockExclusive(&g_petPackLock);
    if (thread) {
        WaitForSingleObject(thread, INFINITE);
    }
    AcquireSRWLockExclusive(&g_petPackLock);
    if (g_petPackThread) {
        CloseHandle(g_petPackThread);
        g_petPackThread = nullptr;
    }
    g_petPackAlive = false;
    g_petPackJobs.clear();
    for (PetPackStatus& status : g_petPacks) {
        status = {};
    }
    ReleaseSRWLockExclusive(&g_petPackLock);
    // (Ready for the next island: a new version's, or the same one again.)
    ResetHttpsCancel(&g_petPackCancel);
    g_petPackStop = false;
    StopPetAudio();
}

// The list kept in the profile (each pet's own), every island drawn again
// with the same sounds.
void SetPetSoundList(PetId pet, const std::wstring& text) {
    std::wstring& list = g_settings.*kPetKeys[pet].soundList;
    if (text == list) {
        return;
    }
    list = text;
    StoreProfileString(pet == kPetToothless ? L"islandToothlessPetSoundList"
                                            : L"islandPetSoundList",
                       text.c_str());
    PetSoundRefresh();
}

// The list as the current profile has it, read again when its text changes
// and after a backup is restored (g_petSoundsRead).
PetSoundList g_petSounds[kPetIds];
std::wstring g_petSoundsText[kPetIds];
bool g_petSoundsRead[kPetIds] = {};

const PetSoundList& CurrentPetSounds(PetId pet) {
    const std::wstring& list = g_settings.*kPetKeys[pet].soundList;
    if (!g_petSoundsRead[pet] || g_petSoundsText[pet] != list) {
        g_petSoundsRead[pet] = true;
        g_petSoundsText[pet] = list;
        g_petSounds[pet] = DecodePetSoundList(list);
    }
    return g_petSounds[pet];
}

// What an event's source says in its card: the island's own, a pack (and how
// its download goes), or the file's name.
std::wstring PetSoundSourceText(const PetSoundSlot& slot) {
    if (slot.source == kPetSourceFile) {
        const size_t slash = slot.path.rfind(L'\\');
        return slash == std::wstring::npos ? slot.path
                                           : slot.path.substr(slash + 1);
    }
    if (slot.source >= kPetSourcePack) {
        const int pack = slot.source - kPetSourcePack;
        const PetPackStatus status = PetSoundPackStatus(pack);
        std::wstring text = kPetSoundPacks[pack].name;
        if (status.state == PetPackState::Downloading) {
            text += L" · " + std::wstring(Tr(L"Downloading", L"Baixando")) +
                    L" " + std::to_wstring(status.done) + L"/" +
                    std::to_wstring(status.total);
        } else if (status.state == PetPackState::Failed) {
            text += L" · " +
                    std::wstring(Tr(L"Couldn't download it: click to try again",
                                    L"Não deu para baixar: clique para tentar "
                                    L"de novo"));
        }
        return text;
    }
    return std::wstring();
}

// The settings' cards for the events: how tall (DIPs), and how many side by
// side (up to four, each at least about 200 DIPs wide).
constexpr float kPetSoundCard = 50;
size_t PetSoundsColumns(float width, float scale) {
    return width >= std::round(860 * scale)   ? 4
           : width >= std::round(640 * scale) ? 3
           : width >= std::round(420 * scale) ? 2
                                              : 1;
}
// The three sources a card offers, as icons: the island's own sound, the
// pack, a file of yours.
constexpr int kPetSoundChoices = 3;
constexpr WCHAR kPetSoundChoiceGlyphs[kPetSoundChoices] = {0xE767, 0xE753,
                                                           0xE8B7};

// The islands' thread ending: the icons' thread stopped (a download under
// way closed at once) and waited for, then the pictures and what was made
// of them let go.
void ReleaseIconPictures() {
    if (g_iconThread) {
        g_iconStop = true;
        SetEvent(g_iconStopEvent);
        CancelHttps(&g_iconCancel);
        JoinThread(g_iconThread);
    }
    CloseHandles({&g_iconStopEvent, &g_iconKick});
    AcquireSRWLockExclusive(&g_iconLock);
    g_iconSources.clear();
    ReleaseSRWLockExclusive(&g_iconLock);
    g_iconTargets.clear();
    g_iconFormats.clear();
    g_windows10Glyphs.clear();
    g_iconWic = nullptr;
    g_iconDwrite = nullptr;
}

// The font's icons saved in `folder` as PNG pictures named after them
// (kIcons), black on transparent: a start for a pack of one's own (the
// files already there are left as they are). How many were saved, or -1
// when the folder couldn't be written.
int SaveWindowsIcons(const std::wstring& folder) {
    constexpr UINT kPixels = 64;
    winrt::com_ptr<IWICImagingFactory> wic;
    winrt::com_ptr<ID2D1Factory> d2d;
    winrt::com_ptr<IDWriteFactory> dwrite;
    winrt::com_ptr<IWICBitmap> bitmap;
    winrt::com_ptr<ID2D1RenderTarget> target;
    winrt::com_ptr<ID2D1SolidColorBrush> brush;
    winrt::com_ptr<IDWriteTextFormat> format;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(wic.put()))) ||
        FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                 d2d.put())) ||
        FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,
                                   __uuidof(IDWriteFactory),
                                   (IUnknown**)dwrite.put())) ||
        FAILED(wic->CreateBitmap(kPixels, kPixels,
                                 GUID_WICPixelFormat32bppPBGRA,
                                 WICBitmapCacheOnLoad, bitmap.put())) ||
        FAILED(d2d->CreateWicBitmapRenderTarget(
            bitmap.get(),
            D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_DEFAULT,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                  D2D1_ALPHA_MODE_PREMULTIPLIED),
                96, 96),
            target.put())) ||
        FAILED(target->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0),
                                             brush.put())) ||
        FAILED(dwrite->CreateTextFormat(
            IconFont(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
            (float)kPixels, L"", format.put()))) {
        return -1;
    }
    format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
    format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    int saved = 0;
    bool failed = false;
    for (const auto& icon : kIcons) {
        // (The weather's have no glyph in the font to save.)
        if (IsWeatherIconGlyph(icon.glyph)) {
            continue;
        }
        const std::wstring path = folder + L"\\" + icon.name + L".png";
        if (GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES) {
            continue;
        }
        target->BeginDraw();
        target->Clear(D2D1::ColorF(0, 0, 0, 0));
        target->DrawText(&icon.glyph, 1, format.get(),
                         D2D1::RectF(0, 0, kPixels, kPixels), brush.get());
        winrt::com_ptr<IWICFormatConverter> converter;
        winrt::com_ptr<IWICStream> stream;
        winrt::com_ptr<IWICBitmapEncoder> encoder;
        winrt::com_ptr<IWICBitmapFrameEncode> frame;
        WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat32bppBGRA;
        if (FAILED(target->EndDraw()) ||
            FAILED(wic->CreateFormatConverter(converter.put())) ||
            FAILED(converter->Initialize(
                bitmap.get(), GUID_WICPixelFormat32bppBGRA,
                WICBitmapDitherTypeNone, nullptr, 0,
                WICBitmapPaletteTypeMedianCut)) ||
            FAILED(wic->CreateStream(stream.put())) ||
            FAILED(stream->InitializeFromFilename(path.c_str(),
                                                  GENERIC_WRITE)) ||
            FAILED(wic->CreateEncoder(GUID_ContainerFormatPng, nullptr,
                                      encoder.put())) ||
            FAILED(encoder->Initialize(stream.get(),
                                       WICBitmapEncoderNoCache)) ||
            FAILED(encoder->CreateNewFrame(frame.put(), nullptr)) ||
            FAILED(frame->Initialize(nullptr)) ||
            FAILED(frame->SetSize(kPixels, kPixels)) ||
            FAILED(frame->SetPixelFormat(&pixelFormat)) ||
            FAILED(frame->WriteSource(converter.get(), nullptr)) ||
            FAILED(frame->Commit()) || FAILED(encoder->Commit())) {
            failed = true;
            continue;
        }
        saved++;
    }
    return failed && !saved ? -1 : saved;
}

struct HolidayRequest {
    HWND notify;
    int year;
    std::wstring country;
    // (Canceled as the calendar goes, see CalendarPanel::OnDestroy.)
    std::shared_ptr<HttpsCancel> cancel;
};

DWORD WINAPI HolidayThreadProc(LPVOID parameter) {
    std::unique_ptr<HolidayRequest> request((HolidayRequest*)parameter);
    std::vector<BYTE> data;
    const std::wstring url = L"https://date.nager.at/api/v3/PublicHolidays/" +
                             std::to_wstring(request->year) + L"/" +
                             request->country;
    if (!HttpsGet(url, &data, 256 * 1024, 3000, nullptr,
                  request->cancel.get())) {
        PostMessage(request->notify, WM_APP_HOLIDAYS, request->year, 1);
        return 0;
    }
    const std::wstring json =
        DecodeUtf8((const char*)data.data(), data.size());
    std::vector<Holiday> holidays = ParseHolidays(json);
    AcquireSRWLockExclusive(&g_holidaysLock);
    if (g_holidaysCountry == request->country &&
        std::find(g_holidayYears.begin(), g_holidayYears.end(),
                  request->year) == g_holidayYears.end()) {
        g_holidayYears.push_back(request->year);
        for (auto& holiday : holidays) {
            if (holiday.year == request->year) {
                g_holidays.push_back(std::move(holiday));
            }
        }
    }
    ReleaseSRWLockExclusive(&g_holidaysLock);
    PostMessage(request->notify, WM_APP_HOLIDAYS, request->year, 0);
    return 0;
}

// Agendas: .ics calendars (iCalendar, like Google Calendar's "Secret address
// in iCal format"), added in the calendar (value "agendas") or in the mod's
// settings (calendarIcs). Their events show on their days in each agenda's
// color, read only (no reminders: their own apps remind). They're read on a
// thread of their own as the calendar opens (again after 15 minutes, or 10
// after failing) and kept in memory only; repeating events are expanded
// from the start of last year to the end of the next one. Times in UTC or in
// a time zone of their own (TZID, see FindIcsZone) turn into local ones.
struct AgendaEvent {
    int year = 0;
    int month = 0;
    int day = 0;
    // Minutes into the day, or -1 for the whole day.
    int minute = -1;
    std::wstring title;
};

struct Agenda {
    // An https link (webcal:// read as https://) or a file's path on a drive.
    std::wstring source;
    // 0xRRGGBB.
    int color = 0;
    // In the mod's settings: removed there, not in the calendar.
    bool fromSettings = false;
    // Its own name (X-WR-CALNAME), once read.
    std::wstring name;
    std::vector<AgendaEvent> events;
    bool read = false;
    bool failed = false;
    // Read, but not an .ics (a web page's link).
    bool notIcs = false;
    bool reading = false;
    ULONGLONG readAt = 0;
};

// An agenda's event, with the agenda's color.
struct AgendaItem {
    AgendaEvent event;
    int color = 0;
};

// Touched under the lock (read on a thread of their own).
SRWLOCK g_agendasLock = SRWLOCK_INIT;
std::vector<Agenda> g_agendas;
// The days with events (year * 10000 + month * 100 + day) and their color:
// the first agenda's with an event that day.
std::unordered_map<int, int> g_agendaDays;
// The links and paths in the mod's settings (read with them).
std::vector<std::wstring> g_calendarIcs;
// Reading them (one thread at a time), and told to stop (the calendar
// going away).
HANDLE g_agendaThread;
std::atomic<bool> g_agendaBusy{false};
std::atomic<bool> g_agendaStop{false};
HttpsCancel g_agendaCancel;
constexpr size_t kMaxAgendas = 12;
constexpr size_t kMaxAgendaSource = 1024;
constexpr size_t kMaxAgendaEvents = 20000;
constexpr size_t kMaxAgendaBytes = 16 * 1024 * 1024;
// New agendas' colors, in turn (macOS's calendar colors, without the
// holidays' green).
constexpr int kAgendaColors[] = {0x0A84FF, 0xFF9F0A, 0xBF5AF2, 0xFF375F,
                                 0x64D2FF, 0xFFD60A, 0xAC8E68};
// Today's circle (value calendarToday): red like on macOS (0), Windows'
// accent color (1), or one chosen (2, calendarTodayColor).
constexpr int kTodayRed = 0xFF453A;
// An agenda was read (wParam 1: the last one asked for).
constexpr UINT WM_APP_AGENDAS = WM_APP + 87;
// The color dialog closed (see ColorThreadProc).
constexpr UINT WM_APP_COLOR_DONE = WM_APP + 72;
// The font dialog closed (see FontThreadProc).
constexpr UINT WM_APP_FONT_DONE = WM_APP + 109;

D2D1_COLOR_F RgbColor(int rgb, float alpha) {
    float parts[3];
    CustomColorParts(rgb, parts);
    return {parts[0], parts[1], parts[2], alpha};
}

// Windows' accent color (Settings, Personalization, Colors), 0xRRGGBB.
int ReadWindowsAccentColor() {
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (RegGetValue(HKEY_CURRENT_USER,
                    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\"
                    L"Accent",
                    L"AccentColorMenu", RRF_RT_REG_DWORD, nullptr, &value,
                    &size) == ERROR_SUCCESS) {
        // 0xAABBGGRR.
        return (int)(((value & 0xFF) << 16) | (value & 0xFF00) |
                     ((value >> 16) & 0xFF));
    }
    DWORD color = 0;
    BOOL opaque = FALSE;
    return SUCCEEDED(DwmGetColorizationColor(&color, &opaque))
               ? (int)(color & 0xFFFFFF)
               : 0x0078D4;
}

// Filled before any island is created, refreshed on Windows' color events.
int g_windowsAccentColor = 0x0078D4;
int WindowsAccentColor() { return g_windowsAccentColor; }

// What the pill fills with (see Island::UpdateFill), each with its colors:
// downloads and other apps, file copies, the battery charging.
constexpr int kFillDownloads = 0;
constexpr int kFillCopies = 1;
constexpr int kFillCharge = 2;

// A kind's colors (islandFillColor and the others): green, blue, Windows'
// accent or its own, 0xRRGGBB; and the one chosen.
int FillChoiceRgb(int kind, int choice) {
    switch (choice) {
        case 1:
            return 0x0A84FF;
        case 2:
            return WindowsAccentColor();
        case 3:
            return kind == kFillCopies   ? g_settings.islandFillCopyOwnColor
                   : kind == kFillCharge ? g_settings.islandFillChargeOwnColor
                                         : g_settings.islandFillOwnColor;
        default:
            return 0x30D158;
    }
}

int FillColorRgb(int kind) {
    return FillChoiceRgb(kind, kind == kFillCopies ? g_settings.islandFillCopyColor
                               : kind == kFillCharge
                                   ? g_settings.islandFillChargeColor
                                   : g_settings.islandFillColor);
}

// The audio visualizer's colors (islandVisualizerColor): the icons',
// Windows' accent, a rainbow (each bar its own hue, going around slowly),
// its own, or the playing song's cover's (like the iPhone's).
constexpr int kVisualizerRainbow = 2;
constexpr int kVisualizerCover = 4;
// (How fast the rainbow goes around: turns a second.)
constexpr double kRainbowTurns = 0.12;

// The longest a song's line gets on the pill (DIPs, islandLyricsWidth):
// longer, it ends with "…" (all of it in the panel), so the pill doesn't
// overflow. The first follows each line (as wide as its words, up to the
// longest); the others keep the widest line's width while lines go on.
constexpr int kLyricsMaxWidths[] = {360, 180, 260, 360};
constexpr int kLyricsWidthFollows = 0;

// From how much in it (MB) the Recycle Bin's item shows
// (islandRecycleMinSize): always, or only once it weighs that much (it comes
// and goes by itself, see RecycleBinShown).
constexpr int kRecycleMinMegabytes[] = {0, 100, 500, 1024, 5120};

// A hue (0 to 1 around the color wheel, any number: it wraps) at full
// color, 0xRRGGBB.
int RainbowRgb(double hue) {
    const double h = (hue - std::floor(hue)) * 6;
    const int sector = std::min((int)h, 5);
    const double f = h - sector;
    const double rise = f;
    const double fall = 1 - f;
    double r = 1, g = 0, b = 0;
    switch (sector) {
        case 0:
            r = 1, g = rise, b = 0;
            break;
        case 1:
            r = fall, g = 1, b = 0;
            break;
        case 2:
            r = 0, g = 1, b = rise;
            break;
        case 3:
            r = 0, g = fall, b = 1;
            break;
        case 4:
            r = rise, g = 0, b = 1;
            break;
        default:
            r = 1, g = 0, b = fall;
            break;
    }
    auto byte = [](double v) { return (int)std::lround(v * 255); };
    return byte(r) << 16 | byte(g) << 8 | byte(b);
}

// Where a language button's flag goes: at `left` (its text's start), in the
// button's middle, on whole pixels so its edges stay sharp (at 150% a
// button starts half a pixel in).
D2D1_RECT_F ChoiceFlagRect(float left, const D2D1_RECT_F& button,
                           float scale) {
    const float width = std::round(18 * scale);
    const float height = std::round(12 * scale);
    const float x = std::round(left);
    const float y = std::round((button.top + button.bottom - height) / 2);
    return {x, y, x + width, y + height};
}

// A language's flag in `rect` (about 3:2), drawn in shapes (Windows has no
// emoji flags): simplified, like an icon, its corners rounded and a thin
// edge so a white one shows on a light background. English: the United
// States'; both Chinese ones the same (their names tell them apart).
void DrawFlag(ID2D1RenderTarget* target,
              ID2D1SolidColorBrush* brush,
              const D2D1_RECT_F& rect,
              TextLanguage language,
              float opacity) {
    winrt::com_ptr<ID2D1Factory> factory;
    target->GetFactory(factory.put());
    const float w = rect.right - rect.left;
    const float h = rect.bottom - rect.top;
    const float radius = std::max(1.0f, std::round(h / 6));
    winrt::com_ptr<ID2D1RoundedRectangleGeometry> shape;
    if (!factory || w < 2 || h < 2 ||
        FAILED(factory->CreateRoundedRectangleGeometry({rect, radius, radius},
                                                       shape.put()))) {
        return;
    }
    auto color = [&](int rgb) {
        brush->SetColor(RgbColor(rgb, opacity));
        return brush;
    };
    auto band = [&](float from, float to, int rgb, bool across = true) {
        const D2D1_RECT_F part =
            across ? D2D1_RECT_F{rect.left, rect.top + h * from, rect.right,
                                 rect.top + h * to}
                   : D2D1_RECT_F{rect.left + w * from, rect.top,
                                 rect.left + w * to, rect.bottom};
        target->FillRectangle(part, color(rgb));
    };
    // A five-pointed star around (x, y), r its points' reach.
    auto star = [&](float x, float y, float r, int rgb) {
        winrt::com_ptr<ID2D1PathGeometry> path;
        winrt::com_ptr<ID2D1GeometrySink> sink;
        if (FAILED(factory->CreatePathGeometry(path.put())) ||
            FAILED(path->Open(sink.put()))) {
            return;
        }
        for (int k = 0; k < 10; k++) {
            const float reach = k % 2 ? r * 0.4f : r;
            const float angle = -kPi / 2 + k * kPi / 5;
            const D2D1_POINT_2F point{x + reach * std::cos(angle),
                                      y + reach * std::sin(angle)};
            if (k == 0) {
                sink->BeginFigure(point, D2D1_FIGURE_BEGIN_FILLED);
            } else {
                sink->AddLine(point);
            }
        }
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        if (SUCCEEDED(sink->Close())) {
            target->FillGeometry(path.get(), color(rgb));
        }
    };
    target->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), shape.get()),
                      nullptr);
    const float cx = (rect.left + rect.right) / 2;
    const float cy = (rect.top + rect.bottom) / 2;
    switch (language) {
        case TextLanguage::English:
            band(0, 1, 0xFFFFFF);
            for (int k = 0; k < 13; k += 2) {
                band(k / 13.0f, (k + 1) / 13.0f, 0xB22234);
            }
            target->FillRectangle(
                {rect.left, rect.top, rect.left + w * 0.42f,
                 rect.top + h * 7 / 13},
                color(0x3C3B6E));
            break;
        case TextLanguage::Portuguese: {
            band(0, 1, 0x009C3B);
            winrt::com_ptr<ID2D1PathGeometry> path;
            winrt::com_ptr<ID2D1GeometrySink> sink;
            if (SUCCEEDED(factory->CreatePathGeometry(path.put())) &&
                SUCCEEDED(path->Open(sink.put()))) {
                sink->BeginFigure({rect.left + w * 0.1f, cy},
                                  D2D1_FIGURE_BEGIN_FILLED);
                sink->AddLine({cx, rect.top + h * 0.14f});
                sink->AddLine({rect.right - w * 0.1f, cy});
                sink->AddLine({cx, rect.bottom - h * 0.14f});
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                if (SUCCEEDED(sink->Close())) {
                    target->FillGeometry(path.get(), color(0xFFDF00));
                }
            }
            target->FillEllipse({{cx, cy}, h * 0.23f, h * 0.23f},
                                color(0x002776));
            break;
        }
        case TextLanguage::Chinese:
        case TextLanguage::TraditionalChinese:
            band(0, 1, 0xEE1C25);
            star(rect.left + w * 0.18f, rect.top + h * 0.28f, h * 0.17f,
                 0xFFDE00);
            for (const auto& [x, y] : {std::pair{0.34f, 0.12f},
                                       std::pair{0.41f, 0.24f},
                                       std::pair{0.41f, 0.4f},
                                       std::pair{0.34f, 0.52f}}) {
                star(rect.left + w * x, rect.top + h * y, h * 0.06f, 0xFFDE00);
            }
            break;
        case TextLanguage::German:
            band(0, 1 / 3.0f, 0x000000);
            band(1 / 3.0f, 2 / 3.0f, 0xDD0000);
            band(2 / 3.0f, 1, 0xFFCE00);
            break;
        case TextLanguage::Spanish:
            band(0, 0.25f, 0xAA151B);
            band(0.25f, 0.75f, 0xF1BF00);
            band(0.75f, 1, 0xAA151B);
            break;
        case TextLanguage::Russian:
            band(0, 1 / 3.0f, 0xFFFFFF);
            band(1 / 3.0f, 2 / 3.0f, 0x0039A6);
            band(2 / 3.0f, 1, 0xD52B1E);
            break;
        case TextLanguage::Japanese:
            band(0, 1, 0xFFFFFF);
            target->FillEllipse({{cx, cy}, h * 0.3f, h * 0.3f},
                                color(0xBC002D));
            break;
        case TextLanguage::Vietnamese:
            band(0, 1, 0xDA251D);
            star(cx, cy, h * 0.3f, 0xFFFF00);
            break;
        case TextLanguage::French:
            band(0, 1 / 3.0f, 0x0055A4, false);
            band(1 / 3.0f, 2 / 3.0f, 0xFFFFFF, false);
            band(2 / 3.0f, 1, 0xEF4135, false);
            break;
        case TextLanguage::Turkish: {
            // The crescent: a white circle, a red one over most of it.
            band(0, 1, 0xE30A17);
            const float x = rect.left + w * 0.38f;
            target->FillEllipse({{x, cy}, h * 0.25f, h * 0.25f},
                                color(0xFFFFFF));
            target->FillEllipse({{x + h * 0.06f, cy}, h * 0.2f, h * 0.2f},
                                color(0xE30A17));
            star(x + h * 0.33f, cy, h * 0.12f, 0xFFFFFF);
            break;
        }
        case TextLanguage::Korean: {
            // The circle, red over blue, and the four trigrams as bars.
            band(0, 1, 0xFFFFFF);
            const float r = h * 0.22f;
            target->FillEllipse({{cx, cy}, r, r}, color(0x0047A0));
            winrt::com_ptr<ID2D1PathGeometry> path;
            winrt::com_ptr<ID2D1GeometrySink> sink;
            if (SUCCEEDED(factory->CreatePathGeometry(path.put())) &&
                SUCCEEDED(path->Open(sink.put()))) {
                sink->BeginFigure({cx - r, cy}, D2D1_FIGURE_BEGIN_FILLED);
                sink->AddArc({{cx + r, cy},
                              {r, r},
                              0,
                              D2D1_SWEEP_DIRECTION_CLOCKWISE,
                              D2D1_ARC_SIZE_SMALL});
                sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                if (SUCCEEDED(sink->Close())) {
                    target->FillGeometry(path.get(), color(0xCD2E3A));
                }
            }
            for (int corner = 0; corner < 4; corner++) {
                const float x = corner % 2 ? rect.right - w * 0.2f
                                           : rect.left + w * 0.12f;
                const float y = corner < 2 ? rect.top + h * 0.18f
                                           : rect.bottom - h * 0.32f;
                target->FillRectangle({x, y, x + w * 0.08f, y + h * 0.14f},
                                      color(0x000000));
            }
            break;
        }
        case TextLanguage::Indonesian:
            band(0, 0.5f, 0xCE1126);
            band(0.5f, 1, 0xFFFFFF);
            break;
        case TextLanguage::Polish:
            band(0, 0.5f, 0xFFFFFF);
            band(0.5f, 1, 0xDC143C);
            break;
        case TextLanguage::Thai:
            band(0, 1 / 6.0f, 0xA51931);
            band(1 / 6.0f, 2 / 6.0f, 0xF4F5F8);
            band(2 / 6.0f, 4 / 6.0f, 0x2D2A4A);
            band(4 / 6.0f, 5 / 6.0f, 0xF4F5F8);
            band(5 / 6.0f, 1, 0xA51931);
            break;
    }
    target->PopLayer();
    brush->SetColor(D2D1::ColorF(0, 0, 0, 0.18f * opacity));
    DrawInsetEdge(target, rect, radius, brush);
}

int MediaCoverRgb();

// The icons' color as 0xRRGGBB.
int IconsRgb() {
    const D2D1_COLOR_F icon = FgIcon(1);
    return (int)std::lround(icon.r * 255) << 16 |
           (int)std::lround(icon.g * 255) << 8 |
           (int)std::lround(icon.b * 255);
}

// A visualizer color's 0xRRGGBB (the rainbow: its first bar's; the cover's:
// the icons' without one).
int VisualizerChoiceRgb(int choice) {
    if (choice == kVisualizerCover) {
        if (const int cover = MediaCoverRgb(); cover >= 0) {
            return cover;
        }
        choice = 0;
    }
    switch (choice) {
        case 1:
            return WindowsAccentColor();
        case kVisualizerRainbow:
            return RainbowRgb(0);
        case 3:
            return g_settings.islandVisualizerOwnColor;
        default:
            return IconsRgb();
    }
}

// A charging battery color's 0xRRGGBB (islandBatteryChargeColor): green,
// the icons' (without one of its own), Windows' accent or its own.
int BatteryChargeChoiceRgb(int choice) {
    switch (choice) {
        case 1:
            return IconsRgb();
        case 2:
            return WindowsAccentColor();
        case 3:
            return g_settings.islandBatteryChargeOwnColor;
        default:
            return 0x30D158;
    }
}

// How the fill moves (islandFillStyle).
constexpr int kFillStyleSimple = 0;
constexpr int kFillStyleLiquid = 1;
constexpr int kFillStyleGlow = 2;
// How a download's fill ended: not (going on, or none), done (it got to its
// end), canceled; and how long each shows.
constexpr int kFillEndNone = 0;
constexpr int kFillEndDone = 1;
constexpr int kFillEndCanceled = 2;
constexpr double kFillDoneSeconds = 1.3;
constexpr double kFillCanceledSeconds = 0.9;

// A base64 text's bytes (the URL-safe kind too; it ends at its padding).
std::string DecodeBase64(const std::wstring& text) {
    std::string bytes;
    int value = 0;
    int bits = 0;
    for (const WCHAR c : text) {
        int digit;
        if (c >= L'A' && c <= L'Z') {
            digit = c - L'A';
        } else if (c >= L'a' && c <= L'z') {
            digit = c - L'a' + 26;
        } else if (c >= L'0' && c <= L'9') {
            digit = c - L'0' + 52;
        } else if (c == L'+' || c == L'-') {
            digit = 62;
        } else if (c == L'/' || c == L'_') {
            digit = 63;
        } else {
            break;
        }
        value = ((value << 6) | digit) & 0xFFFFFF;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            bytes += (char)((value >> bits) & 0xFF);
        }
    }
    return bytes;
}

// A Google Calendar page's link (sharing a calendar, "?cid=" its ID in
// base64, or showing it, "embed?src=" its ID) as the calendar's public iCal
// address (which works only while it's public; any calendar has a secret
// one, in its settings); nothing for other links.
std::wstring GooglePublicIcs(const std::wstring& link) {
    if (!link.starts_with(L"https://calendar.google.com/") ||
        link.find(L"/ical/") != std::wstring::npos) {
        return {};
    }
    auto parameter = [&](PCWSTR name) {
        for (const WCHAR before : {L'?', L'&'}) {
            const std::wstring key = std::wstring(1, before) + name + L"=";
            const size_t at = link.find(key);
            if (at != std::wstring::npos) {
                const size_t start = at + key.size();
                return link.substr(start,
                                   link.find_first_of(L"&#", start) - start);
            }
        }
        return std::wstring();
    };
    std::wstring id;
    if (const std::wstring cid = parameter(L"cid"); !cid.empty()) {
        const std::string bytes = DecodeBase64(cid);
        id.assign(bytes.begin(), bytes.end());
    } else {
        id = parameter(L"src");
    }
    std::wstring escaped;
    for (const WCHAR c : id) {
        if (c == L'@') {
            escaped += L"%40";
        } else if (iswalnum(c) || c == L'.' || c == L'-' || c == L'_' ||
                   c == L'%') {
            escaped += c;
        } else {
            return {};
        }
    }
    return escaped.empty() ? std::wstring()
                           : L"https://calendar.google.com/calendar/ical/" +
                                 escaped + L"/public/basic.ics";
}

