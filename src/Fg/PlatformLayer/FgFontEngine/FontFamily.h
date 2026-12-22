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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFamily.h

#ifndef FGFONTENGINE_FONTFAMILY_H
#define FGFONTENGINE_FONTFAMILY_H

#include "FontProvider.h"
#include "FontTypes.h"

namespace FgRml
{

class FontFace;
class FontFaceHandleDefault;

class FontFamily
{
public:
  struct AddFaceResult
  {
    FontProvider::FontFaceLoadResult result =
        FontProvider::FontFaceLoadResult::Success;
    FontFace *face = nullptr;
  };

  FontFamily (const Rml::String &name);
  ~FontFamily();

  /// Returns a handle to the most appropriate font in the family,
  /// at the correct size.
  /// @param[in] style The style of the desired handle.
  /// @param[in] weight The weight of the desired handle.
  /// @param[in] size The size of the desired handle, in points.
  /// @return A valid handle if a matching (or closely matching) font face
  /// was found, nullptr otherwise.
  FontFaceHandleDefault *GetFaceHandle (
      Rml::Style::FontStyle style, Rml::Style::FontWeight weight, size_t size);

  /// Adds a new face to the family.
  /// @param[in] ft_face The previously loaded FreeType face.
  /// @param[in] style The style of the new face.
  /// @param[in] weight The weight of the new face.
  /// @param[in] face_memory Optionally pass ownership of the face's memory
  /// to the face itself, automatically releasing it on destruction.
  /// @return A result flag and a pointer to the new font face on success.
  AddFaceResult AddFace (
      FontTypes::SkiaTypeHandle ft_face,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      Rml::UniquePtr<Rml::byte[]> face_memory);

  /// Releases resources owned by sized font faces, including their
  /// textures and rendered glyphs.
  void ReleaseFontResources();

protected:
  Rml::String m_name;

  struct FontFaceEntry
  {
    Rml::UniquePtr<FontFace> face;
    // Only filled if we own the memory used by the face's FreeType handle.
    // May be shared with other faces in this family.
    Rml::UniquePtr<Rml::byte[]> face_memory;
  };

  using FontFaceList = Rml::Vector<FontFaceEntry>;
  FontFaceList m_font_faces {};
};

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTFAMILY_H
