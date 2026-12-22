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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontProvider.h

#ifndef FGFONTENGINE_FONTPROVIDER_H
#define FGFONTENGINE_FONTPROVIDER_H

#include "FontTypes.h"

#include "RmlUi/Core/StyleTypes.h"
#include "RmlUi/Core/Types.h"

#include <vector>

namespace FgRml
{

class FontFace;
class FontFamily;
class FontFaceHandleDefault;

/**
    The font provider contains all font families currently in use by RmlUi.
 */

class FontProvider
{
public:
  enum class FontFaceLoadResult
  {
    Success,  /// A new font was added to the global font face list.
    Duplicate,  /// The font is valid but is already in the font face list.
    Error  /// An error occurred while trying to load this font face.
  };

  static bool Initialise();
  static void Shutdown();

  /// Returns a handle to a font face that can be used to position and
  /// render text. This will return the closest match it can find, but
  /// in the event a font family is requested that does not exist,
  /// nullptr will be returned instead of a valid handle.
  /// @param[in] family The family of the desired font handle.
  /// @param[in] style The style of the desired font handle.
  /// @param[in] weight The weight of the desired font handle.
  /// @param[in] size The size of desired handle, in points.
  /// @return A valid handle if a matching (or closely matching) font face
  /// was found, nullptr otherwise.
  static FontFaceHandleDefault *GetFontFaceHandle (
      const Rml::String &family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      size_t size);

  /// Adds a new font face to the database. The face's family, style and weight
  /// will be determined from the face itself.
  static bool LoadFontFace (
      const Rml::String &file_name,
      size_t face_index,
      bool fallback_face,
      Rml::Style::FontWeight weight = Rml::Style::FontWeight::Auto);

  /// Adds a new font face from a file.
  static bool LoadFontFace (
      const Rml::String &file_name,
      size_t face_index,
      const Rml::String &font_family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      bool fallback_face);

  /// Adds a new font face from memory.
  static bool LoadFontFace (
      Rml::Span<const Rml::byte> data,
      size_t face_index,
      const Rml::String &font_family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      bool fallback_face);

  /// Return the number of fallback font faces.
  static size_t CountFallbackFontFaces();

  /// Return a font face handle with the given index, at the given font size.
  static FontFaceHandleDefault *GetFallbackFontFace (
      size_t index, size_t font_size);

  /// Releases resources owned by sized font faces, including their
  /// textures and rendered glyphs.
  static void ReleaseFontResources();

  static std::vector<FontTypes::SkiaTypeHandle> GetFallbackTypefaces();

private:
  FontProvider();
  ~FontProvider();

  static FontProvider &Get();

  bool LoadFontFace (
      Rml::Span<const Rml::byte> data,
      size_t face_index,
      bool fallback_face,
      Rml::UniquePtr<Rml::byte[]> face_memory,
      const Rml::String &source,
      Rml::String font_family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight);

  FontFaceLoadResult AddFace (
      FontTypes::SkiaTypeHandle face,
      const Rml::String &family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      bool fallback_face,
      Rml::UniquePtr<Rml::byte[]> face_memory);

  using FontFaceList = Rml::Vector<FontFace *>;
  using FontFamilyMap =
      Rml::UnorderedMap<Rml::String, Rml::UniquePtr<FontFamily>>;

  FontFamilyMap m_font_families {};
  FontFaceList m_fallback_font_faces {};

  static const Rml::String m_debugger_font_family_name;
};

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTPROVIDER_H
