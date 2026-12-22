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

// The code is based on the file:
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontTypes.cpp

#include "FontTypes.h"

#include "FallbackFontRunIterator.h"

#include "RmlUi/Core/FontMetrics.h"
#include "RmlUi/Core/Log.h"
#include "RmlUi/Core/StringUtilities.h"

#include <include/core/SkCanvas.h>
#include <include/core/SkFont.h>
#include <include/core/SkFontMetrics.h>
#include <include/core/SkFontMgr.h>
#include <include/core/SkSpan.h>
#include <include/core/SkSurface.h>
#include <include/core/SkTypeface.h>
#include <include/ports/SkFontMgr_empty.h>

#include "modules/skshaper/include/SkShaper.h"
#include "modules/skshaper/include/SkShaper_harfbuzz.h"
#include "modules/skunicode/include/SkUnicode.h"
#include "modules/skunicode/include/SkUnicode_icu.h"

#include <unicode/uchar.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

namespace FgRml
{

namespace FontTypes
{

  static constexpr SkColorType COLOR_TYPE = SkColorType::kGray_8_SkColorType;
  static constexpr SkAlphaType ALPHA_TYPE = SkAlphaType::kOpaque_SkAlphaType;
  static constexpr SkColor BACKGROUND_COLOR = SK_ColorBLACK;
  static constexpr SkColor FONT_COLOR = SK_ColorWHITE;
  static constexpr Rml::ColorFormat GLYPH_COLOR_FORMAT =
      (COLOR_TYPE == SkColorType::kGray_8_SkColorType)
          ? Rml::ColorFormat::A8
          : Rml::ColorFormat::RGBA8;

  static sk_sp<SkFontMgr> g_font_mgr;
  static sk_sp<SkUnicode> g_unicode;
  static std::unique_ptr<SkShaper> g_shaper;

  bool
  Initialise()
  {
    g_font_mgr = SkFontMgr_New_Custom_Empty();
    g_unicode = SkUnicodes::ICU::Make();

    if (! g_font_mgr || ! g_unicode)
      return false;

    g_shaper = SkShapers::HB::ShaperDrivenWrapper (g_unicode, g_font_mgr);
    return static_cast<bool> (g_shaper);
  }

  void
  Shutdown()
  {
    g_shaper.reset();
    g_unicode.reset();
    g_font_mgr.reset();
  }

  class RmlShaperRunHandler final : public SkShaper::RunHandler
  {
  public:
    RmlShaperRunHandler (ShapedRun &out_run, float letter_spacing)
        : run_ (out_run)
        , letter_spacing_ (letter_spacing)
    {
    }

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
      current_glyphs_.resize (info.glyphCount);
      current_positions_.resize (info.glyphCount);

      return Buffer {
        current_glyphs_.data(),
        current_positions_.data(),
        nullptr,
        nullptr,
        {cursor_x_, 0.0f}
      };
    }

    void
    commitRunBuffer (const RunInfo &info) override
    {
      const SkiaTypeHandle run_face =
          reinterpret_cast<SkiaTypeHandle> (info.fFont.getTypeface());

      for (size_t i = 0; i < info.glyphCount; ++i)
      {
        SkPoint pos = current_positions_[i];
        pos.fX += static_cast<float> (i) * letter_spacing_;
        run_.glyphs.push_back ({
          GlyphKey {run_face, current_glyphs_[i]},
           pos
        });
      }

      cursor_x_ += info.fAdvance.fX
                 + static_cast<float> (info.glyphCount) * letter_spacing_;
      run_.total_advance = cursor_x_;
    }

    void
    commitLine() override
    {
    }

  private:
    ShapedRun &run_;
    float letter_spacing_ = 0.0f;
    float cursor_x_ = 0.0f;
    std::vector<SkGlyphID> current_glyphs_ {};
    std::vector<SkPoint> current_positions_ {};
  };

  static SkFont
  MakeConfiguredFont (SkTypeface *face, size_t font_size)
  {
    SkFont font (sk_ref_sp (face), static_cast<SkScalar> (font_size));
    font.setEdging (SkFont::Edging::kAntiAlias);
    font.setSubpixel (true);
    font.setLinearMetrics (true);

    // For small font sizes (<= 16px), light hinting makes horizontal
    // strokes crisp, while for larger sizes, we disable it to preserve
    // the proportions of the glyphs.
    font.setHinting (
        font_size <= 16 ? SkFontHinting::kSlight : SkFontHinting::kNone);
    return font;
  }

  bool
  ShapeText (
      SkiaTypeHandle primary_face,
      const std::vector<SkiaTypeHandle> &fallback_faces,
      size_t font_size,
      Rml::StringView text,
      float letter_spacing,
      ShapedRun &out_run)
  {
    out_run.glyphs.clear();
    out_run.total_advance = 0.0f;

    if (text.empty() || ! g_shaper || ! g_unicode)
      return true;

    auto *skFace = reinterpret_cast<SkTypeface *> (primary_face);

    SkFont primary_font = MakeConfiguredFont (skFace, font_size);
    Fg::FallbackFontRunIterator font_iter (
        text.begin(), text.size(), primary_font, fallback_faces);

    auto bidi_iter =
        SkShaper::MakeBiDiRunIterator (text.begin(), text.size(), 0);
    auto script_iter =
        SkShapers::HB::ScriptRunIterator (text.begin(), text.size());
    auto lang_iter =
        SkShaper::MakeStdLanguageRunIterator (text.begin(), text.size());

    if (! bidi_iter || ! script_iter || ! lang_iter)
      return false;

    RmlShaperRunHandler handler (out_run, letter_spacing);

    g_shaper->shape (
        text.begin(),
        text.size(),
        font_iter,
        *bidi_iter,
        *script_iter,
        *lang_iter,
        nullptr,
        0,
        1e6f,
        &handler);

    return true;
  }

  bool
  AppendGlyphByKey (GlyphKey key, size_t font_size, ShapedGlyphMap &glyphs)
  {
    if (glyphs.find (key) != glyphs.end())
      return true;

    auto *skFace = reinterpret_cast<SkTypeface *> (key.face);
    if (! skFace)
      return false;

    // SkFont skFont(sk_ref_sp(skFace), static_cast<SkScalar>(font_size));
    SkFont skFont = MakeConfiguredFont (skFace, font_size);
    SkPaint skPaint;
    skPaint.setColor (FONT_COLOR);

    const SkGlyphID gid = key.glyph_id;
    SkScalar width = 0;
    SkRect bounds = SkRect::MakeEmpty();
    skFont.getWidthsBounds ({&gid, 1}, {&width, 1}, {&bounds, 1}, &skPaint);

    Rml::FontGlyph &glyph = glyphs[key];
    glyph.bearing.x = static_cast<int> (std::floor (bounds.left()));
    glyph.bearing.y = static_cast<int> (std::ceil (-bounds.top()));
    glyph.advance = static_cast<int> (std::round (width));
    glyph.bitmap_dimensions.x = static_cast<int> (std::ceil (bounds.width()));
    glyph.bitmap_dimensions.y = static_cast<int> (std::ceil (bounds.height()));

    if (glyph.bitmap_dimensions.x > 0 && glyph.bitmap_dimensions.y > 0)
    {
      SkImageInfo imageInfo = SkImageInfo::Make (
          glyph.bitmap_dimensions.x,
          glyph.bitmap_dimensions.y,
          COLOR_TYPE,
          ALPHA_TYPE);

      glyph.color_format = GLYPH_COLOR_FORMAT;
      glyph.bitmap_owned_data.reset (
          new Rml::byte
              [glyph.bitmap_dimensions.x * glyph.bitmap_dimensions.y
               * imageInfo.bytesPerPixel()]);
      glyph.bitmap_data = glyph.bitmap_owned_data.get();

      sk_sp<SkSurface> skSurface = SkSurfaces::WrapPixels (
          imageInfo, glyph.bitmap_owned_data.get(), imageInfo.minRowBytes());
      if (! skSurface)
        return false;

      SkCanvas *skCanvas = skSurface->getCanvas();
      skCanvas->clear (BACKGROUND_COLOR);

      SkPoint pos = {
        static_cast<SkScalar> (-glyph.bearing.x),
        static_cast<SkScalar> (glyph.bearing.y)};
      skCanvas->drawGlyphs ({&gid, 1}, {&pos, 1}, {0, 0}, skFont, skPaint);
    }

    return true;
  }

  static void
  PreloadUnicodeRange (
      SkTypeface *face,
      size_t font_size,
      SkUnichar start_cp,
      SkUnichar end_cp,
      ShapedGlyphMap &glyphs)
  {
    if (! face)
      return;

    const SkiaTypeHandle handle = reinterpret_cast<SkiaTypeHandle> (face);

    for (SkUnichar cp = start_cp; cp <= end_cp; ++cp)
    {
      SkGlyphID gid = face->unicharToGlyph (cp);

      if (gid != 0)
        AppendGlyphByKey (GlyphKey {handle, gid}, font_size, glyphs);
    }
  }

  bool
  InitialiseFaceHandle (
      SkiaTypeHandle face,
      size_t font_size,
      ShapedGlyphMap &glyphs,
      Rml::FontMetrics &metrics,
      bool load_default_glyphs)
  {
    auto *skFace = reinterpret_cast<SkTypeface *> (face);
    RMLUI_ASSERT (skFace);

    metrics.size = static_cast<int> (font_size);
    // SkFont skFont(sk_ref_sp(skFace), static_cast<SkScalar>(font_size));
    SkFont skFont = MakeConfiguredFont (skFace, font_size);

    SkFontMetrics skFontMetrics;
    SkScalar skLineSpacing = skFont.getMetrics (&skFontMetrics);

    metrics.ascent = -skFontMetrics.fAscent;
    metrics.descent = skFontMetrics.fDescent;
    metrics.line_spacing = skLineSpacing;

    SkScalar skUnderlinePosition;
    if (skFontMetrics.hasUnderlinePosition (&skUnderlinePosition))
      metrics.underline_position = skUnderlinePosition;

    SkScalar skUnderlineThickness;
    if (skFontMetrics.hasUnderlineThickness (&skUnderlineThickness))
      metrics.underline_thickness = Rml::Math::Max (skUnderlineThickness, 1.0f);

    metrics.x_height = (skFontMetrics.fXHeight != 0)
                         ? skFontMetrics.fXHeight
                         : (0.5f * metrics.line_spacing);
    AppendGlyphByKey (GlyphKey {face, 0}, font_size, glyphs);

    if (load_default_glyphs)
    {
      // ASCII + punctuation
      PreloadUnicodeRange (skFace, font_size, 0x00'20, 0x00'7E, glyphs);
      // Cyrillic (basic)
      PreloadUnicodeRange (skFace, font_size, 0x04'00, 0x04'5F, glyphs);
      // Greek + Coptic + Greek Extended (for the Septuagint / New Testament)
      PreloadUnicodeRange (skFace, font_size, 0x03'70, 0x03'FF, glyphs);
      PreloadUnicodeRange (skFace, font_size, 0x1F'00, 0x1F'FF, glyphs);
      // Hebrew + vowel points and cantillation marks (for the Tanakh)
      PreloadUnicodeRange (skFace, font_size, 0x05'91, 0x05'F4, glyphs);
    }

    return true;
  }

  bool
  GetFaceVariations (
      Rml::Span<const Rml::byte> data,
      Rml::Vector<FaceVariation> &out_face_variations,
      size_t /*face_index*/)
  {
    sk_sp<SkTypeface> typeface;

    if (sk_sp<SkData> skData =
            SkData::MakeWithoutCopy (data.data(), data.size()))
      typeface = g_font_mgr->makeFromData (std::move (skData));

    if (! typeface)
      return false;

    int coordinateCount = typeface->getVariationDesignPosition ({});
    if (coordinateCount <= 0)
      // 0 — standard (non-variable) font; this is not an error
      return coordinateCount == 0;

    std::vector<SkFontArguments::VariationPosition::Coordinate> coordinates (
        static_cast<size_t> (coordinateCount));

    coordinateCount = typeface->getVariationDesignPosition (
        {coordinates.data(), coordinateCount});
    if (coordinateCount < 0)
      return false;

    int axis_index_weight = 0;
    int axis_index_width = 1;

    const int num_axis = coordinateCount;
    for (int i = 0; i < num_axis; i++)
    {
      switch (coordinates[static_cast<size_t> (i)].axis)
      {
        case 0x77'67'68'74 :  // 'wght'
          axis_index_weight = i;
          break;
        case 0x77'64'74'68 :  // 'wdth'
          axis_index_width = i;
          break;
      }
    }

    if (num_axis > 0)
    {
      for (int i = 0; i < coordinateCount; i++)
      {
        uint16_t weight =
            (axis_index_weight < num_axis
                 ? static_cast<uint16_t> (
                       coordinates[static_cast<size_t> (axis_index_weight)]
                           .value)
                 : 0);

        uint16_t width =
            (axis_index_width < num_axis
                 ? static_cast<uint16_t> (
                       coordinates[static_cast<size_t> (axis_index_width)]
                           .value)
                 : 0);

        int named_instance_index = (i + 1);

        out_face_variations.push_back (
            FaceVariation {
              weight == 0 ? Rml::Style::FontWeight::Normal
                          : static_cast<Rml::Style::FontWeight> (weight),
              width == 0 ? static_cast<uint16_t> (100) : width,
              named_instance_index});
      }
    }

    std::sort (out_face_variations.begin(), out_face_variations.end());

    return true;
  }

  SkiaTypeHandle
  LoadFace (
      sk_sp<SkData> skData,
      const Rml::String &source,
      size_t face_index,
      int /*named_style_index*/)
  {
    if (skData)
    {
      if (sk_sp<SkTypeface> typeface = g_font_mgr->makeFromData (
              std::move (skData), static_cast<int> (face_index)))
        return reinterpret_cast<SkiaTypeHandle> (typeface.release());
    }

    Rml::Log::Message (
        Rml::Log::LT_ERROR,
        "Skia can not load typeface from %s.",
        source.c_str());
    return 0;
  }

  bool
  ReleaseFace (SkiaTypeHandle face)
  {
    if (SkTypeface *skFace = reinterpret_cast<SkTypeface *> (face))
      skFace->unref();

    return true;
  }

  void
  GetFaceStyle (
      SkiaTypeHandle face,
      Rml::String *font_family,
      Rml::Style::FontStyle *style,
      Rml::Style::FontWeight *weight)
  {
    SkTypeface *skFace = reinterpret_cast<SkTypeface *> (face);

    if (font_family)
    {
      SkString name;
      skFace->getFamilyName (&name);
      *font_family = name.c_str();
    }

    if (style)
      *style = skFace->isItalic() ? Rml::Style::FontStyle::Italic
                                  : Rml::Style::FontStyle::Normal;

    if (weight)
    {
      // *weight = skFace->isBold() ? Rml::Style::FontWeight::Bold
      //                            : Rml::Style::FontWeight::Normal;

      SkFontStyle skFontStyle = skFace->fontStyle();
      *weight = static_cast<Rml::Style::FontWeight> (skFontStyle.weight());
    }
  }

}  // namespace FontTypes

}  // namespace FgRml
