/*****************************************************************************
 *  Project:  Feographia
 *  Purpose:  The application to work with the biblical text
 *  Author:   NikitaFeodonit, nfeodonit@yandex.com
 *****************************************************************************
 *    Copyright (c) 2017-2026 NikitaFeodonit
 *
 *    This file is part of the Feographia project.
 *
 *    This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published
 *    by the Free Software Foundation, either version 3 of the License,
 *    or (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *    See the GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program. If not, see <http://www.gnu.org/licenses/>.
 ****************************************************************************/


// To output a CPU raster surface from Skia to SDL3, the optimal approach is
// to create a streaming `SDL_Texture` with the `SDL_PIXELFORMAT_BGRA32`
// (or `SDL_PIXELFORMAT_RGBA32`) pixel format, wrap its locked buffer in
// an `SkCanvas` using `SkCanvas::MakeRasterDirect`, and update it during
// each redraw. This approach avoids unnecessary memory copying between
// the Skia buffer and the SDL texture.


// 1. Binding SkCanvas to an SDL3 texture (Zero-Copy)

// In SDL3, the SDL_LockTexture function returns a direct pointer to the pixels
// along with the row pitch; these are passed directly into SkCanvas::MakeRasterDirect:


// 2. Fix for set_clip / del_clip in container_skia_sdl3

// Since the set_clip and del_clip methods of the litehtml::document_container
// interface do not receive an hdc (SkCanvas*) argument, the currently active
// canvas must be stored as a class member, m_active_canvas,
// before calling doc->draw(...):


// 3. Complete application lifecycle with High-DPI and SDL3 events

// To ensure crisp text rendering on displays with scaling (High-DPI),
// texture dimensions are retrieved in physical pixels
// (using SDL_GetWindowSizeInPixels), and logical mouse coordinates are
// converted to physical coordinates via SDL_ConvertEventToRenderCoordinates:

#include "LiteHtmlDocumentContainer.h"

#include "FgFontEngine/FallbackFontRunIterator.h"

#include <include/codec/SkCodec.h>
#include <include/codec/SkJpegDecoder.h>
#include <include/codec/SkPngDecoder.h>
#include <include/codec/SkWebpDecoder.h>
#include <include/core/SkData.h>
#include <include/core/SkFontMetrics.h>
#include <include/core/SkMatrix.h>
#include <include/core/SkPaint.h>
#include <include/core/SkPath.h>
#include <include/core/SkRRect.h>
#include <include/core/SkShader.h>
#include <include/core/SkTileMode.h>
#include <include/core/SkTypeface.h>
#include <include/effects/SkDashPathEffect.h>
#include <include/effects/SkGradient.h>
#include <include/ports/SkFontMgr_empty.h>

#include <modules/skshaper/include/SkShaper_harfbuzz.h>
#include <modules/skunicode/include/SkUnicode_icu.h>

#include <unicode/brkiter.h>
#include <unicode/locid.h>
#include <unicode/uchar.h>
#include <unicode/unistr.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <sstream>

namespace Fg
{

namespace
{

  using Color4fList = std::vector<SkColor4f>;
  using ScalarList = std::vector<SkScalar>;
  using StringList = std::vector<std::string>;

  void
  ensure_skia_codecs_registered()
  {
    static std::once_flag flag;
    std::call_once (
        flag,
        []()
        {
          SkCodecs::Register (SkPngDecoder::Decoder());
          SkCodecs::Register (SkJpegDecoder::Decoder());
          SkCodecs::Register (SkWebpDecoder::Decoder());
        });
  }

  inline float
  px (litehtml::pixel_t v)
  {
    return float (v);
  }

  StringList
  split_font_families (const std::string &family_list)
  {
    StringList result;
    std::stringstream ss (family_list);
    std::string item;

    while (std::getline (ss, item, ','))
    {
      size_t start = item.find_first_not_of (" \t\r\n\"'");
      size_t end = item.find_last_not_of (" \t\r\n\"'");

      if (start != std::string::npos && end != std::string::npos
          && end >= start)
        result.push_back (item.substr (start, end - start + 1));
    }

    return result;
  }

  void
  draw_border_line (
      SkCanvas *canvas,
      float x1,
      float y1,
      float x2,
      float y2,
      const litehtml::border &b,
      SkColor color,
      bool horizontal)
  {
    float bw = px (b.width);

    if (bw <= 0.0f || b.style == litehtml::border_style_none
        || b.style == litehtml::border_style_hidden)
      return;

    SkPaint paint;
    paint.setAntiAlias (true);
    paint.setColor (color);
    paint.setStyle (SkPaint::kStroke_Style);

    if (b.style == litehtml::border_style_double && bw >= 3.0f)
    {
      float line_w = bw / 3.0f;
      paint.setStrokeWidth (line_w);
      float offset = bw / 3.0f;

      if (horizontal)
      {
        canvas->drawLine (x1, y1 - offset, x2, y2 - offset, paint);
        canvas->drawLine (x1, y1 + offset, x2, y2 + offset, paint);
      }
      else
      {
        canvas->drawLine (x1 - offset, y1, x2 - offset, y2, paint);
        canvas->drawLine (x1 + offset, y1, x2 + offset, y2, paint);
      }

      return;
    }

    paint.setStrokeWidth (bw);
    if (b.style == litehtml::border_style_dashed)
    {
      float intervals[2] = {bw * 3.0f, bw * 2.0f};
      paint.setPathEffect (SkDashPathEffect::Make (SkSpan (intervals), 0.0f));
    }
    else if (b.style == litehtml::border_style_dotted)
    {
      paint.setStrokeCap (SkPaint::kRound_Cap);
      float intervals[2] = {0.0f, bw * 2.0f};
      paint.setPathEffect (SkDashPathEffect::Make (SkSpan (intervals), 0.0f));
    }

    canvas->drawLine (x1, y1, x2, y2, paint);
  }

  class BlobShaperRunHandler final : public SkShaper::RunHandler
  {
  public:
    void
    beginLine() override
    {
    }

    void
    runInfo (const RunInfo &) override
    {
    }

    void
    commitRunInfo() override
    {
    }

    Buffer
    runBuffer (const RunInfo &info) override
    {
      glyphs_.resize (info.glyphCount);
      positions_.resize (info.glyphCount);

      return Buffer {
        glyphs_.data(), positions_.data(), nullptr, nullptr, {cursor_x_, 0.0f}
      };
    }

    void
    commitRunBuffer (const RunInfo &info) override
    {
      if (info.glyphCount > 0)
      {
        const auto &buf = builder_.allocRunPos (
            info.fFont, static_cast<int> (info.glyphCount));
        std::memcpy (
            buf.glyphs, glyphs_.data(), info.glyphCount * sizeof (SkGlyphID));
        std::memcpy (
            buf.points(),
            positions_.data(),
            info.glyphCount * sizeof (SkPoint));
      }

      cursor_x_ += info.fAdvance.fX;
    }

    void
    commitLine() override
    {
    }

    sk_sp<SkTextBlob>
    makeBlob()
    {
      return builder_.make();
    }

    float
    totalAdvance() const
    {
      return cursor_x_;
    }

  private:
    SkTextBlobBuilder builder_ {};
    std::vector<SkGlyphID> glyphs_ {};
    std::vector<SkPoint> positions_ {};
    float cursor_x_ = 0.0f;
  };

}  // namespace

LiteHtmlDocumentContainer::LiteHtmlDocumentContainer (
    SDL_Window *window, sk_sp<SkFontMgr> font_mgr)
    : m_window (window)
    , m_font_mgr (std::move (font_mgr))
{
  ensure_skia_codecs_registered();

  if (! m_font_mgr)
    m_font_mgr = SkFontMgr_New_Custom_Empty();

  m_unicode = SkUnicodes::ICU::Make();
  if (m_unicode)
    m_shaper = SkShapers::HB::ShaperDrivenWrapper (m_unicode, m_font_mgr);

  const char *fallback_paths[] = {
    "assets/fonts/Roboto-Regular.ttf",
    "assets/fonts/NotoSerifHebrew-Regular.ttf",
    "assets/fonts/NotoSerif-Regular.ttf",
    "assets/fonts/NotoEmoji-Regular.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/noto/NotoSans-Regular.ttf"};

  for (const char *path : fallback_paths)
  {
    if (auto tf = m_font_mgr->makeFromFile (path))
    {
      if (! m_default_typeface)
        m_default_typeface = tf;

      m_fallback_typefaces.push_back (std::move (tf));
    }
  }

  m_cursors[static_cast<size_t> (CursorType::Default)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_DEFAULT);
  m_cursors[static_cast<size_t> (CursorType::Pointer)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_POINTER);
  m_cursors[static_cast<size_t> (CursorType::Text)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_TEXT);
  m_cursors[static_cast<size_t> (CursorType::Wait)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_WAIT);
  m_cursors[static_cast<size_t> (CursorType::Progress)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_PROGRESS);
  m_cursors[static_cast<size_t> (CursorType::Crosshair)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_CROSSHAIR);
  m_cursors[static_cast<size_t> (CursorType::Move)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_MOVE);
  m_cursors[static_cast<size_t> (CursorType::NotAllowed)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NOT_ALLOWED);
  m_cursors[static_cast<size_t> (CursorType::EwResize)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_EW_RESIZE);
  m_cursors[static_cast<size_t> (CursorType::NsResize)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NS_RESIZE);
  m_cursors[static_cast<size_t> (CursorType::NwseResize)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NWSE_RESIZE);
  m_cursors[static_cast<size_t> (CursorType::NeswResize)] =
      SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NESW_RESIZE);

  m_text_paint.setAntiAlias (true);
  m_deco_paint.setAntiAlias (true);
}

LiteHtmlDocumentContainer::~LiteHtmlDocumentContainer()
{
  for (SDL_Cursor *cursor : m_cursors)
  {
    if (cursor)
      SDL_DestroyCursor (cursor);
  }
}

void
LiteHtmlDocumentContainer::begin_draw (SkCanvas *canvas)
{
  m_active_canvas = canvas;
}

void
LiteHtmlDocumentContainer::end_draw()
{
  m_active_canvas = nullptr;
}

SkColor
LiteHtmlDocumentContainer::to_sk_color (const litehtml::web_color &c)
{
  return SkColorSetARGB (c.alpha, c.red, c.green, c.blue);
}

SkColor4f
LiteHtmlDocumentContainer::to_sk_color4f (const litehtml::web_color &c)
{
  return SkColor4f::FromColor (to_sk_color (c));
}

SkRect
LiteHtmlDocumentContainer::to_sk_rect (const litehtml::position &box)
{
  return SkRect::MakeXYWH (
      px (box.x), px (box.y), px (box.width), px (box.height));
}

SkRRect
LiteHtmlDocumentContainer::make_rrect (
    const litehtml::position &box, const litehtml::border_radiuses &r)
{
  SkRect rect = to_sk_rect (box);

  SkVector radii[4] = {
    {px (r.top_left_x),     px (r.top_left_y)    },
    {px (r.top_right_x),    px (r.top_right_y)   },
    {px (r.bottom_right_x), px (r.bottom_right_y)},
    {px (r.bottom_left_x),  px (r.bottom_left_y) }
  };

  SkRRect rrect;
  rrect.setRectRadii (rect, radii);
  return rrect;
}

void
LiteHtmlDocumentContainer::fill_layer (
    SkCanvas *canvas,
    const litehtml::background_layer &layer,
    const SkPaint &paint)
{
  if (canvas->quickReject (to_sk_rect (layer.clip_box)))
    return;

  canvas->save();
  canvas->clipRRect (make_rrect (layer.clip_box, layer.border_radius), true);
  canvas->drawRRect (make_rrect (layer.border_box, layer.border_radius), paint);
  canvas->restore();
}

// --- Fonts and text ---

litehtml::uint_ptr
LiteHtmlDocumentContainer::create_font (
    const litehtml::font_description &descr,
    const litehtml::document *doc,
    litehtml::font_metrics *fm)
{
  (void) doc;
  float font_size = px (descr.size);
  SkFontStyle::Weight weight = static_cast<SkFontStyle::Weight> (descr.weight);
  SkFontStyle::Slant slant = (descr.style == litehtml::font_style_italic)
                               ? SkFontStyle::kItalic_Slant
                               : SkFontStyle::kUpright_Slant;
  SkFontStyle style (weight, SkFontStyle::kNormal_Width, slant);
  sk_sp<SkTypeface> typeface;

  for (const auto &family : split_font_families (descr.family))
  {
    typeface = m_font_mgr->matchFamilyStyle (family.c_str(), style);
    if (typeface)
      break;
  }

  if (! typeface)
    typeface = m_font_mgr->matchFamilyStyle (get_default_font_name(), style);

  if (! typeface)
    typeface = m_default_typeface;

  if (! typeface)
    typeface = m_font_mgr->legacyMakeTypeface (nullptr, style);

  auto *holder = new FontHolder();
  holder->font = SkFont (typeface, font_size);
  holder->font.setEdging (SkFont::Edging::kAntiAlias);
  holder->font.setSubpixel (true);
  holder->font.setLinearMetrics (true);
  holder->font.setHinting (
      font_size <= 16 ? SkFontHinting::kSlight : SkFontHinting::kNone);

  holder->decoration = int (descr.decoration_line);
  holder->decoration_color = descr.decoration_color;

  if (descr.decoration_thickness.units() == litehtml::css_units_percentage)
    holder->decoration_thickness = std::max (
        1.0f, font_size * (descr.decoration_thickness.val() / 100.0f));
  else if (descr.decoration_thickness.val() > 0.0f)
    holder->decoration_thickness = descr.decoration_thickness.val();
  else
    holder->decoration_thickness = std::max (1.0f, font_size / 14.0f);

  if (fm)
  {
    SkFontMetrics sk_fm {};
    holder->font.getMetrics (&sk_fm);
    fm->font_size = font_size;
    fm->ascent = -sk_fm.fAscent;
    fm->descent = sk_fm.fDescent;
    fm->height = std::ceil (-sk_fm.fAscent + sk_fm.fDescent + sk_fm.fLeading);
    fm->x_height =
        sk_fm.fXHeight > 0.0f ? sk_fm.fXHeight : (-sk_fm.fAscent * 0.5f);
    fm->ch_width = holder->font.measureText ("0", 1, SkTextEncoding::kUTF8);
    fm->draw_spaces =
        (holder->decoration != litehtml::text_decoration_line_none);
    fm->sub_shift = font_size / 5.0f;
    fm->super_shift = font_size / 3.0f;
  }

  return reinterpret_cast<litehtml::uint_ptr> (holder);
}

void
LiteHtmlDocumentContainer::delete_font (litehtml::uint_ptr hFont)
{
  delete reinterpret_cast<FontHolder *> (hFont);
}

static uint8_t
pack_font_flags (const SkFont &font)
{
  uint8_t flags = static_cast<uint8_t> (font.getEdging());  // 0..2 (2 bits)

  if (font.isSubpixel())
    flags |= (1u << 2);

  uint8_t hinting = static_cast<uint8_t> (font.getHinting());
  flags |= (hinting << 3);  // 0..3 (2 bits)
  return flags;
}

const LiteHtmlDocumentContainer::ShapedTextEntry &
LiteHtmlDocumentContainer::get_or_shape_text (
    const FontHolder *holder, const char *text)
{
  static const ShapedTextEntry kEmpty {};
  if (! holder || ! text || ! *text)
    return kEmpty;

  SkTypeface *tf = holder->font.getTypeface();
  ShapeCacheKey key {
    tf ? tf->uniqueID() : 0,
    holder->font.getSize(),
    pack_font_flags (holder->font),
    std::string (text)};

  auto it = m_shape_cache.find (key);
  if (it != m_shape_cache.end())
  {
    // Move the used element to the beginning of the LRU list
    m_shape_lru_list.splice (
        m_shape_lru_list.begin(), m_shape_lru_list, it->second);
    return it->second->second;
  }

  // If the cache is full, remove the least recently used element
  // from the tail of the list.
  if (m_shape_cache.size() >= k_MaxShapeCacheSize && ! m_shape_lru_list.empty())
  {
    auto last_it = std::prev (m_shape_lru_list.end());
    m_shape_cache.erase (last_it->first);
    m_shape_lru_list.pop_back();
  }

  ShapedTextEntry entry;
  const size_t len = key.text.size();

  if (m_shaper && m_unicode)
  {
    FallbackFontRunIterator font_iter (
        key.text.data(), len, holder->font, m_fallback_typefaces);

    auto bidi_iter = SkShaper::MakeBiDiRunIterator (key.text.data(), len, 0);
    auto script_iter = SkShapers::HB::ScriptRunIterator (key.text.data(), len);
    auto lang_iter =
        SkShaper::MakeStdLanguageRunIterator (key.text.data(), len);

    if (bidi_iter && script_iter && lang_iter)
    {
      BlobShaperRunHandler handler;
      m_shaper->shape (
          key.text.data(),
          len,
          font_iter,
          *bidi_iter,
          *script_iter,
          *lang_iter,
          nullptr,
          0,
          1e6f,
          &handler);
      entry.blob = handler.makeBlob();
      entry.advance = handler.totalAdvance();
    }
  }

  if (! entry.blob)
  {
    entry.blob = SkTextBlob::MakeFromText (
        key.text.data(), len, holder->font, SkTextEncoding::kUTF8);
    entry.advance =
        holder->font.measureText (key.text.data(), len, SkTextEncoding::kUTF8);
  }

  // Add a new entry to the head of the LRU list
  m_shape_lru_list.emplace_front (key, std::move (entry));
  auto inserted =
      m_shape_cache.emplace (std::move (key), m_shape_lru_list.begin());
  return inserted.first->second->second;
}

litehtml::pixel_t
LiteHtmlDocumentContainer::text_width (
    const char *text, litehtml::uint_ptr hFont)
{
  auto *holder = reinterpret_cast<FontHolder *> (hFont);
  if (! holder || ! text || ! *text)
    return 0.0f;

  return get_or_shape_text (holder, text).advance;
}

void
LiteHtmlDocumentContainer::draw_text (
    litehtml::uint_ptr hdc,
    const char *text,
    litehtml::uint_ptr hFont,
    litehtml::web_color color,
    const litehtml::position &pos)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  auto *holder = reinterpret_cast<FontHolder *> (hFont);
  if (! canvas || ! holder || ! text || ! *text)
    return;

  // Cut off lines outside the visible area
  // before calling expensive HarfBuzz shaping
  if (canvas->quickReject (to_sk_rect (pos)))
    return;

  const ShapedTextEntry &shaped = get_or_shape_text (holder, text);
  if (! shaped.blob)
    return;

  float pos_x = px (pos.x);
  float pos_y = px (pos.y);

  SkFontMetrics sk_fm {};
  holder->font.getMetrics (&sk_fm);
  float baseline_y = pos_y - sk_fm.fAscent;

  m_text_paint.setColor (to_sk_color (color));
  canvas->drawTextBlob (shaped.blob, pos_x, baseline_y, m_text_paint);

  if (holder->decoration != litehtml::text_decoration_line_none)
  {
    m_deco_paint.setStrokeWidth (holder->decoration_thickness);
    m_deco_paint.setColor (
        holder->decoration_color.alpha != 0
            ? to_sk_color (holder->decoration_color)
            : to_sk_color (color));

    float w = shaped.advance;
    if (holder->decoration & litehtml::text_decoration_line_underline)
    {
      float y = baseline_y + std::max (1.5f, sk_fm.fDescent * 0.4f);
      canvas->drawLine (pos_x, y, pos_x + w, y, m_deco_paint);
    }

    if (holder->decoration & litehtml::text_decoration_line_line_through)
    {
      float y = baseline_y + (sk_fm.fAscent * 0.35f);
      canvas->drawLine (pos_x, y, pos_x + w, y, m_deco_paint);
    }

    if (holder->decoration & litehtml::text_decoration_line_overline)
    {
      float y = pos_y + holder->decoration_thickness * 0.5f;
      canvas->drawLine (pos_x, y, pos_x + w, y, m_deco_paint);
    }
  }
}

void
LiteHtmlDocumentContainer::set_zoom (float zoom)
{
  m_zoom = std::clamp (zoom, 0.25f, 5.0f);
}

litehtml::pixel_t
LiteHtmlDocumentContainer::pt_to_px (float pt) const
{
  float scale = m_window ? SDL_GetWindowDisplayScale (m_window) : 1.0f;
  if (scale <= 0.0f)
    scale = 1.0f;

  return pt * (96.0f * scale * m_zoom) / 72.0f;
}

litehtml::pixel_t
LiteHtmlDocumentContainer::get_default_font_size() const
{
  return pt_to_px (12.0f);
}

const char *
LiteHtmlDocumentContainer::get_default_font_name() const
{
  return "sans-serif";
}

void
LiteHtmlDocumentContainer::transform_text (
    std::string &text, litehtml::text_transform tt)
{
  if (text.empty() || tt == litehtml::text_transform_none)
    return;

  icu::UnicodeString ustr = icu::UnicodeString::fromUTF8 (text);
  const icu::Locale &locale = icu::Locale::getDefault();

  switch (tt)
  {
    case litehtml::text_transform_uppercase : ustr.toUpper (locale); break;
    case litehtml::text_transform_lowercase : ustr.toLower (locale); break;
    case litehtml::text_transform_capitalize :
      ustr.toTitle (nullptr, locale);
      break;
    default : return;
  }

  text.clear();
  ustr.toUTF8String (text);
}

// --- List markers ---
void
LiteHtmlDocumentContainer::draw_list_marker (
    litehtml::uint_ptr hdc, const litehtml::list_marker &marker)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas)
    return;

  SkRect rect = to_sk_rect (marker.pos);
  if (canvas->quickReject (rect))
    return;

  if (! marker.image.empty())
  {
    std::string resolved = resolve_url (marker.image.c_str(), marker.baseurl);
    auto it = m_images.find (resolved);

    if (it != m_images.end() && it->second.image)
    {
      canvas->drawImageRect (
          it->second.image, rect, SkSamplingOptions (SkFilterMode::kLinear));
      return;
    }
  }

  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setColor (to_sk_color (marker.color));

  switch (marker.marker_type)
  {
    case litehtml::list_style_type_circle :
      paint.setStyle (SkPaint::kStroke_Style);
      paint.setStrokeWidth (1.25f);
      canvas->drawOval (rect, paint);
      break;

    case litehtml::list_style_type_disc :
      paint.setStyle (SkPaint::kFill_Style);
      canvas->drawOval (rect, paint);
      break;

    case litehtml::list_style_type_square :
      paint.setStyle (SkPaint::kFill_Style);
      canvas->drawRect (rect, paint);
      break;

    default : break;
  }
}

// --- Images ---

void
LiteHtmlDocumentContainer::clear_image_cache()
{
  m_images.clear();
}

void
LiteHtmlDocumentContainer::clear_shape_cache()
{
  m_shape_cache.clear();
  m_shape_lru_list.clear();
}

void
LiteHtmlDocumentContainer::load_image (
    const char *src, const char *baseurl, bool redraw_on_ready)
{
  (void) redraw_on_ready;
  std::string resolved = resolve_url (src, baseurl);
  if (resolved.empty() || m_images.find (resolved) != m_images.end())
    return;

  CachedImage &entry = m_images[resolved];

  sk_sp<SkData> data = fetch_data (resolved);
  if (! data)
    return;

  sk_sp<SkImage> lazy_img =
      SkImages::DeferredFromEncodedData (std::move (data));
  if (! lazy_img)
    return;

  sk_sp<SkImage> raster_img = lazy_img->makeRasterImage (nullptr);
  entry.image = raster_img ? std::move (raster_img) : std::move (lazy_img);

  if (entry.image)
  {
    entry.width = entry.image->width();
    entry.height = entry.image->height();
  }
}

void
LiteHtmlDocumentContainer::get_image_size (
    const char *src, const char *baseurl, litehtml::size &sz)
{
  std::string resolved = resolve_url (src, baseurl);
  auto it = m_images.find (resolved);

  if (it != m_images.end() && it->second.image)
  {
    sz.width = float (it->second.width);
    sz.height = float (it->second.height);
  }
  else
  {
    sz.width = 0.0f;
    sz.height = 0.0f;
  }
}

void
LiteHtmlDocumentContainer::draw_image (
    litehtml::uint_ptr hdc,
    const litehtml::background_layer &layer,
    const std::string &url,
    const std::string &base_url)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas)
    return;

  SkRect clip_rect = to_sk_rect (layer.clip_box);
  if (canvas->quickReject (clip_rect))
    return;

  std::string resolved = resolve_url (url.c_str(), base_url.c_str());
  auto it = m_images.find (resolved);
  if (it == m_images.end() || ! it->second.image)
    return;

  const sk_sp<SkImage> &img = it->second.image;
  float orig_w = px (layer.origin_box.width);
  float orig_h = px (layer.origin_box.height);
  if (orig_w <= 0.0f || orig_h <= 0.0f || img->width() <= 0
      || img->height() <= 0)
    return;

  canvas->save();
  canvas->clipRRect (make_rrect (layer.clip_box, layer.border_radius), true);
  float sx = orig_w / float (img->width());
  float sy = orig_h / float (img->height());
  SkTileMode tx = SkTileMode::kDecal;
  SkTileMode ty = SkTileMode::kDecal;

  if (layer.repeat == litehtml::background_repeat_repeat)
  {
    tx = SkTileMode::kRepeat;
    ty = SkTileMode::kRepeat;
  }
  else if (layer.repeat == litehtml::background_repeat_repeat_x)
    tx = SkTileMode::kRepeat;
  else if (layer.repeat == litehtml::background_repeat_repeat_y)
    ty = SkTileMode::kRepeat;

  SkMatrix local_matrix;
  local_matrix.setScale (sx, sy);
  local_matrix.postTranslate (px (layer.origin_box.x), px (layer.origin_box.y));
  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setShader (img->makeShader (
      tx, ty, SkSamplingOptions (SkFilterMode::kLinear), &local_matrix));
  canvas->drawRect (clip_rect, paint);
  canvas->restore();
}

// --- Backgrounds and gradients ---

void
LiteHtmlDocumentContainer::draw_solid_fill (
    litehtml::uint_ptr hdc,
    const litehtml::background_layer &layer,
    const litehtml::web_color &color)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas || color.alpha == 0)
    return;

  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setStyle (SkPaint::kFill_Style);
  paint.setColor (to_sk_color (color));
  fill_layer (canvas, layer, paint);
}

void
LiteHtmlDocumentContainer::draw_linear_gradient (
    litehtml::uint_ptr hdc,
    const litehtml::background_layer &layer,
    const litehtml::background_layer::linear_gradient &gradient)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas || gradient.color_points.empty())
    return;

  // Perform culling before generating color vectors and creating the shader.
  if (canvas->quickReject (to_sk_rect (layer.clip_box)))
    return;

  Color4fList colors;
  ScalarList positions;
  colors.reserve (gradient.color_points.size());
  positions.reserve (gradient.color_points.size());

  for (const auto &cp : gradient.color_points)
  {
    colors.push_back (to_sk_color4f (cp.color));
    positions.push_back (cp.offset);
  }

  SkPoint pts[2] = {
    {px (gradient.start.x), px (gradient.start.y)},
    {px (gradient.end.x),   px (gradient.end.y)  }
  };

  SkGradient grad (
      SkGradient::Colors (
          {colors.data(), colors.size()},
          {positions.data(), positions.size()},
          SkTileMode::kClamp),
      SkGradient::Interpolation {});

  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setShader (SkShaders::LinearGradient (pts, grad));
  fill_layer (canvas, layer, paint);
}

void
LiteHtmlDocumentContainer::draw_radial_gradient (
    litehtml::uint_ptr hdc,
    const litehtml::background_layer &layer,
    const litehtml::background_layer::radial_gradient &gradient)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas || gradient.color_points.empty())
    return;

  // Perform culling before generating color vectors and creating the shader.
  if (canvas->quickReject (to_sk_rect (layer.clip_box)))
    return;

  Color4fList colors;
  ScalarList positions;
  colors.reserve (gradient.color_points.size());
  positions.reserve (gradient.color_points.size());

  for (const auto &cp : gradient.color_points)
  {
    colors.push_back (to_sk_color4f (cp.color));
    positions.push_back (cp.offset);
  }

  float rx = std::max (0.001f, px (gradient.radius.x));
  float ry = std::max (0.001f, px (gradient.radius.y));
  SkMatrix matrix;
  matrix.setTranslate (px (gradient.position.x), px (gradient.position.y));
  matrix.preScale (rx, ry);

  SkGradient grad (
      SkGradient::Colors (
          {colors.data(), colors.size()},
          {positions.data(), positions.size()},
          SkTileMode::kClamp),
      SkGradient::Interpolation {});

  auto shader =
      SkShaders::RadialGradient (SkPoint::Make (0.0f, 0.0f), 1.0f, grad);

  if (shader)
    shader = shader->makeWithLocalMatrix (matrix);

  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setShader (shader);
  fill_layer (canvas, layer, paint);
}

void
LiteHtmlDocumentContainer::draw_conic_gradient (
    litehtml::uint_ptr hdc,
    const litehtml::background_layer &layer,
    const litehtml::background_layer::conic_gradient &gradient)
{
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas || gradient.color_points.empty())
    return;

  // Perform culling before generating color vectors and creating the shader.
  if (canvas->quickReject (to_sk_rect (layer.clip_box)))
    return;

  Color4fList colors;
  ScalarList positions;
  colors.reserve (gradient.color_points.size());
  positions.reserve (gradient.color_points.size());

  for (const auto &cp : gradient.color_points)
  {
    colors.push_back (to_sk_color4f (cp.color));
    positions.push_back (cp.offset);
  }

  float cx = px (gradient.position.x);
  float cy = px (gradient.position.y);
  SkMatrix matrix;
  matrix.setRotate (gradient.angle - 90.0f, cx, cy);

  SkGradient grad (
      SkGradient::Colors (
          {colors.data(), colors.size()},
          {positions.data(), positions.size()},
          SkTileMode::kClamp),
      SkGradient::Interpolation {});

  auto shader =
      SkShaders::SweepGradient (SkPoint::Make (cx, cy), 0.0f, 360.0f, grad);

  if (shader)
    shader = shader->makeWithLocalMatrix (matrix);

  SkPaint paint;
  paint.setAntiAlias (true);
  paint.setShader (shader);
  fill_layer (canvas, layer, paint);
}

// --- Borders and clipping ---

void
LiteHtmlDocumentContainer::draw_borders (
    litehtml::uint_ptr hdc,
    const litehtml::borders &borders,
    const litehtml::position &draw_pos,
    bool root)
{
  (void) root;
  auto *canvas = reinterpret_cast<SkCanvas *> (hdc);
  if (! canvas)
    return;

  float lw = px (borders.left.width);
  float rw = px (borders.right.width);
  float tw = px (borders.top.width);
  float bw = px (borders.bottom.width);

  float max_half_w = std::max ({lw, rw, tw, bw}) * 0.5f;
  SkRect cull_rect = to_sk_rect (draw_pos).makeOutset (max_half_w, max_half_w);

  if (canvas->quickReject (cull_rect))
    return;

  bool uniform_width = (lw == rw && lw == tw && lw == bw);
  bool uniform_color =
      (borders.left.color == borders.right.color
       && borders.left.color == borders.top.color
       && borders.left.color == borders.bottom.color);
  bool uniform_style =
      (borders.left.style == borders.right.style
       && borders.left.style == borders.top.style
       && borders.left.style == borders.bottom.style);

  if (uniform_width && uniform_color && uniform_style && lw > 0.0f)
  {
    if (borders.left.style == litehtml::border_style_none
        || borders.left.style == litehtml::border_style_hidden)
      return;

    auto make_inset_rrect = [&] (float inset) -> SkRRect
    {
      litehtml::position box (
          px (draw_pos.x) + inset,
          px (draw_pos.y) + inset,
          std::max (0.0f, px (draw_pos.width) - inset * 2.0f),
          std::max (0.0f, px (draw_pos.height) - inset * 2.0f));
      litehtml::border_radiuses r = borders.radius;
      r.top_left_x = std::max (0.0f, px (r.top_left_x) - inset);
      r.top_left_y = std::max (0.0f, px (r.top_left_y) - inset);
      r.top_right_x = std::max (0.0f, px (r.top_right_x) - inset);
      r.top_right_y = std::max (0.0f, px (r.top_right_y) - inset);
      r.bottom_right_x = std::max (0.0f, px (r.bottom_right_x) - inset);
      r.bottom_right_y = std::max (0.0f, px (r.bottom_right_y) - inset);
      r.bottom_left_x = std::max (0.0f, px (r.bottom_left_x) - inset);
      r.bottom_left_y = std::max (0.0f, px (r.bottom_left_y) - inset);
      return make_rrect (box, r);
    };

    SkPaint paint;
    paint.setAntiAlias (true);
    paint.setStyle (SkPaint::kStroke_Style);
    paint.setColor (to_sk_color (borders.left.color));

    // Support for double rounded borders (border-style: double)
    if (borders.left.style == litehtml::border_style_double && lw >= 3.0f)
    {
      float line_w = lw / 3.0f;
      paint.setStrokeWidth (line_w);
      canvas->drawRRect (make_inset_rrect (line_w * 0.5f), paint);
      canvas->drawRRect (make_inset_rrect (lw - line_w * 0.5f), paint);
      return;
    }

    paint.setStrokeWidth (lw);

    if (borders.left.style == litehtml::border_style_dashed)
    {
      float intervals[2] = {lw * 3.0f, lw * 2.0f};
      paint.setPathEffect (SkDashPathEffect::Make (SkSpan (intervals), 0.0f));
    }
    else if (borders.left.style == litehtml::border_style_dotted)
    {
      paint.setStrokeCap (SkPaint::kRound_Cap);
      float intervals[2] = {0.0f, lw * 2.0f};
      paint.setPathEffect (SkDashPathEffect::Make (SkSpan (intervals), 0.0f));
    }

    canvas->drawRRect (make_inset_rrect (lw * 0.5f), paint);
    return;
  }
  float left = px (draw_pos.left());
  float right = px (draw_pos.right());
  float top = px (draw_pos.top());
  float bottom = px (draw_pos.bottom());

  draw_border_line (
      canvas,
      left,
      top + tw * 0.5f,
      right,
      top + tw * 0.5f,
      borders.top,
      to_sk_color (borders.top.color),
      true);
  draw_border_line (
      canvas,
      left,
      bottom - bw * 0.5f,
      right,
      bottom - bw * 0.5f,
      borders.bottom,
      to_sk_color (borders.bottom.color),
      true);
  draw_border_line (
      canvas,
      left + lw * 0.5f,
      top,
      left + lw * 0.5f,
      bottom,
      borders.left,
      to_sk_color (borders.left.color),
      false);
  draw_border_line (
      canvas,
      right - rw * 0.5f,
      top,
      right - rw * 0.5f,
      bottom,
      borders.right,
      to_sk_color (borders.right.color),
      false);
}

void
LiteHtmlDocumentContainer::set_clip (
    const litehtml::position &pos, const litehtml::border_radiuses &bdr_radius)
{
  if (! m_active_canvas)
    return;

  m_active_canvas->save();

  if (px (bdr_radius.top_left_x) == 0.0f && px (bdr_radius.top_right_x) == 0.0f
      && px (bdr_radius.bottom_right_x) == 0.0f
      && px (bdr_radius.bottom_left_x) == 0.0f)
    m_active_canvas->clipRect (to_sk_rect (pos), true);
  else
    m_active_canvas->clipRRect (make_rrect (pos, bdr_radius), true);
}

void
LiteHtmlDocumentContainer::del_clip()
{
  if (! m_active_canvas)
    return;

  m_active_canvas->restore();
}

// --- Viewport and media queries ---

void
LiteHtmlDocumentContainer::get_viewport (litehtml::position &viewport) const
{
  // int px_w = 0, px_h = 0;
  // if (m_window)
  //   SDL_GetWindowSizeInPixels (m_window, &px_w, &px_h);

  // viewport.x = m_scroll_x;
  // viewport.y = m_scroll_y;
  // viewport.width = float (px_w);
  // viewport.height = float (px_h);

  viewport.x = m_scroll_x;
  viewport.y = m_scroll_y;
  viewport.width = m_viewport_w;
  viewport.height = m_viewport_h;
}

void
LiteHtmlDocumentContainer::get_media_features (
    litehtml::media_features &media) const
{
  litehtml::position vp;
  get_viewport (vp);

  float scale = m_window ? SDL_GetWindowDisplayScale (m_window) : 1.0f;
  if (scale <= 0.0f)
    scale = 1.0f;

  media.type = litehtml::media_type_screen;
  media.width = vp.width;
  media.height = vp.height;
  media.device_width = vp.width;
  media.device_height = vp.height;
  media.color = 8;
  media.monochrome = 0;
  media.color_index = 256;
  media.resolution = 96.0f * scale;
}

void
LiteHtmlDocumentContainer::get_language (
    std::string &language, std::string &culture) const
{
  language = "ru";
  culture = "RU";
}

// --- Interacting with SDL3 and resources ---
void
LiteHtmlDocumentContainer::set_caption (const char *caption)
{
  if (m_window && caption)
    SDL_SetWindowTitle (m_window, caption);
}

void
LiteHtmlDocumentContainer::set_base_url (const char *base_url)
{
  m_base_url = base_url ? base_url : "";
}

void
LiteHtmlDocumentContainer::link (
    const litehtml::document::ptr &doc, const litehtml::element::ptr &el)
{
  (void) doc;
  (void) el;
}

void
LiteHtmlDocumentContainer::on_anchor_click (
    const char *url, const litehtml::element::ptr &el)
{
  (void) el;
  if (! url || ! *url)
    return;

  std::string resolved = resolve_url (url, nullptr);
  SDL_OpenURL (resolved.c_str());
}

void
LiteHtmlDocumentContainer::set_cursor (const char *cursor)
{
  std::string_view name = (cursor && *cursor) ? cursor : "default";
  CursorType next = CursorType::Default;

  if (name == "pointer")
    next = CursorType::Pointer;
  else if (name == "text")
    next = CursorType::Text;
  else if (name == "wait")
    next = CursorType::Wait;
  else if (name == "progress")
    next = CursorType::Progress;
  else if (name == "crosshair")
    next = CursorType::Crosshair;
  else if (name == "move" || name == "all-scroll")
    next = CursorType::Move;
  else if (name == "not-allowed" || name == "no-drop")
    next = CursorType::NotAllowed;
  else if (name == "ew-resize" || name == "col-resize")
    next = CursorType::EwResize;
  else if (name == "ns-resize" || name == "row-resize")
    next = CursorType::NsResize;
  else if (name == "nwse-resize")
    next = CursorType::NwseResize;
  else if (name == "nesw-resize")
    next = CursorType::NeswResize;

  if (next == m_current_cursor)
    return;

  m_current_cursor = next;

  if (SDL_Cursor *c = m_cursors[static_cast<size_t> (next)])
    SDL_SetCursor (c);
}

void
LiteHtmlDocumentContainer::import_css (
    std::string &text, const std::string &url, std::string &baseurl)
{
  std::string resolved = resolve_url (url.c_str(), baseurl.c_str());
  sk_sp<SkData> data = fetch_data (resolved);

  if (data && ! data->isEmpty())
  {
    text.assign (static_cast<const char *> (data->data()), data->size());
    baseurl = resolved;
  }
}

litehtml::element::ptr
LiteHtmlDocumentContainer::create_element (
    const char *tag_name,
    const litehtml::string_map &attributes,
    const litehtml::document::ptr &doc)
{
  (void) tag_name;
  (void) attributes;
  (void) doc;
  return nullptr;
}

std::string
LiteHtmlDocumentContainer::resolve_url (
    const char *url, const char *baseurl) const
{
  if (! url || ! *url)
    return {};

  std::string u (url);

  // Absolute URLs (http://, file://, data:) are returned as is.
  if (u.find ("://") != std::string::npos || u.rfind ("data:", 0) == 0)
    return u;

  std::string base = (baseurl && *baseurl) ? std::string (baseurl) : m_base_url;
  if (base.empty())
    return u;

  // Remove the `file://` prefix if working with the local file system.
  std::string prefix;
  if (base.rfind ("file://", 0) == 0)
  {
    prefix = "file://";
    base = base.substr (7);
  }

  std::filesystem::path base_path (base);
  std::error_code ec;

  // If `base` ends with a slash OR is actually a directory on the disk,
  // append directly to it.
  if (base.back() == '/' || base.back() == '\\'
      || std::filesystem::is_directory (base_path, ec))
    return prefix + (base_path / u).lexically_normal().generic_string();

  // Alternatively, we treat `base` as the path to an HTML/CSS file and
  // take its parent directory.
  return prefix
       + (base_path.parent_path() / u).lexically_normal().generic_string();
}

sk_sp<SkData>
LiteHtmlDocumentContainer::fetch_data (const std::string &resolved_url)
{
  std::string path = resolved_url;
  if (path.rfind ("file://", 0) == 0)
    path = path.substr (7);

  // Reads the file directly into an SkData buffer,
  // without any intermediate copies into an std::vector.
  return SkData::MakeFromFileName (path.c_str());
}

void
LiteHtmlDocumentContainer::on_mouse_event (
    const litehtml::element::ptr &el, litehtml::mouse_event event)
{
  (void) el;
  (void) event;
}

void
LiteHtmlDocumentContainer::add_fallback_font (const std::string &path)
{
  if (auto tf = m_font_mgr->makeFromFile (path.c_str()))
  {
    m_fallback_typefaces.push_back (std::move (tf));
    clear_shape_cache();
  }
}

}  // namespace Fg
