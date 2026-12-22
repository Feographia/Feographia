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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontTypes.h

#ifndef FGFONTENGINE_FONTTYPES_H
#define FGFONTENGINE_FONTTYPES_H

#include "RmlUi/Core/FontGlyph.h"
#include "RmlUi/Core/FontMetrics.h"
#include "RmlUi/Core/StyleTypes.h"
#include "RmlUi/Core/Types.h"

#include <include/core/SkData.h>
#include <include/core/SkPoint.h>

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace FgRml
{

namespace FontTypes
{

  using SkiaTypeHandle = uintptr_t;

  struct FaceVariation
  {
    Rml::Style::FontWeight weight;
    uint16_t width;
    int named_instance_index;
  };

  inline bool
  operator < (const FaceVariation &a, const FaceVariation &b)
  {
    if (a.weight == b.weight)
      return a.width < b.width;

    return a.weight < b.weight;
  }

  struct GlyphKey
  {
    SkiaTypeHandle face = 0;
    uint16_t glyph_id = 0;

    bool
    operator == (const GlyphKey &other) const
    {
      return face == other.face && glyph_id == other.glyph_id;
    }
  };

  struct GlyphKeyHash
  {
    size_t
    operator () (const GlyphKey &k) const noexcept
    {
      return std::hash<uintptr_t> {}(k.face)
           ^ (static_cast<size_t> (k.glyph_id) << 1);
    }
  };

  using ShapedGlyphMap =
      std::unordered_map<GlyphKey, Rml::FontGlyph, GlyphKeyHash>;

  struct ShapedGlyph
  {
    GlyphKey key;
    SkPoint position;
  };

  struct ShapedRun
  {
    std::vector<ShapedGlyph> glyphs {};
    float total_advance = 0.0f;
  };

  bool Initialise();
  void Shutdown();

  bool GetFaceVariations (
      Rml::Span<const Rml::byte> data,
      Rml::Vector<FaceVariation> &out_face_variations,
      size_t face_index);

  SkiaTypeHandle LoadFace (
      sk_sp<SkData> skData,
      const Rml::String &source,
      size_t face_index,
      int named_style_index = 0);

  bool ReleaseFace (SkiaTypeHandle face);

  void GetFaceStyle (
      SkiaTypeHandle face,
      Rml::String *font_family,
      Rml::Style::FontStyle *style,
      Rml::Style::FontWeight *weight);

  // Initializes metrics and the fallback glyph `replacement_key`
  bool InitialiseFaceHandle (
      SkiaTypeHandle face,
      size_t font_size,
      ShapedGlyphMap &glyphs,
      Rml::FontMetrics &metrics,
      bool load_default_glyphs);

  // Text shaping with a fallback to `fallback_faces` when a character is
  // missing from the primary font
  bool ShapeText (
      SkiaTypeHandle primary_face,
      const std::vector<SkiaTypeHandle> &fallback_faces,
      size_t font_size,
      Rml::StringView text,
      float letter_spacing,
      ShapedRun &out_run);

  // Rasterization of a glyph based on (face, glyph_id)
  bool AppendGlyphByKey (
      GlyphKey key, size_t font_size, ShapedGlyphMap &glyphs);

}  // namespace FontTypes

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTTYPES_H
