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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFace.h

#ifndef FGFONTENGINE_FONTFACE_H
#define FGFONTENGINE_FONTFACE_H

#include "FontTypes.h"

#include "RmlUi/Core/StyleTypes.h"

namespace FgRml
{

class FontFaceHandleDefault;

class FontFace
{
public:
  FontFace (
      FontTypes::SkiaTypeHandle face,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight);
  ~FontFace();

  Rml::Style::FontStyle GetStyle() const;
  Rml::Style::FontWeight GetWeight() const;

  /// Returns a handle for positioning and rendering this face at the given size.
  /// @param[in] size The size of the desired handle, in points.
  /// @param[in] load_default_glyphs True to load the default set
  /// of glyph (ASCII range).
  /// @return The font handle.
  FontFaceHandleDefault *GetHandle (size_t size, bool load_default_glyphs);

  /// Releases resources owned by sized font faces, including their textures
  /// and rendered glyphs.
  void ReleaseFontResources();

  FontTypes::SkiaTypeHandle
  GetFaceHandle() const
  {
    return m_face;
  }

private:
  Rml::Style::FontStyle m_style;
  Rml::Style::FontWeight m_weight;

  // Key is font size
  using HandleMap =
      Rml::UnorderedMap<int, Rml::UniquePtr<FontFaceHandleDefault>>;
  HandleMap m_handles {};

  FontTypes::SkiaTypeHandle m_face;
};

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTFACE_H
