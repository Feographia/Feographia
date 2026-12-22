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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFamily.cpp

#include "FontFamily.h"

#include "FontFace.h"

#include "RmlUi/Core/Math.h"

#include <limits.h>

namespace FgRml
{

FontFamily::FontFamily (const Rml::String &name)
    : m_name (name)
{
}

FontFamily::~FontFamily()
{
  // Multiple face entries may share memory within a single font family,
  // although only one of them owns it. Here we make sure that all the face
  // destructors are run before all the memory is released. This way we don't
  // leave any hanging references to invalidated memory.
  for (FontFaceEntry &entry : m_font_faces)
    entry.face.reset();
}

FontFaceHandleDefault *
FontFamily::GetFaceHandle (
    Rml::Style::FontStyle style, Rml::Style::FontWeight weight, size_t size)
{
  int best_dist = INT_MAX;
  FontFace *matching_face = nullptr;
  for (size_t i = 0; i < m_font_faces.size(); i++)
  {
    FontFace *face = m_font_faces[i].face.get();

    if (face->GetStyle() == style)
    {
      const int dist = Rml::Math::Absolute (
          static_cast<int> (face->GetWeight()) - static_cast<int> (weight));
      if (dist == 0)
      {
        // Direct match for weight, break the loop early.
        matching_face = face;
        break;
      }
      else if (dist < best_dist)
      {
        // Best match so far for weight, store the face and dist.
        matching_face = face;
        best_dist = dist;
      }
    }
  }

  if (! matching_face)
    return nullptr;

  return matching_face->GetHandle (size, true);
}

FontFamily::AddFaceResult
FontFamily::AddFace (
    FontTypes::SkiaTypeHandle ft_face,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    Rml::UniquePtr<Rml::byte[]> face_memory)
{
  for (auto &face : m_font_faces)
  {
    if (face.face->GetStyle() == style && face.face->GetWeight() == weight)
      return {FontProvider::FontFaceLoadResult::Duplicate, nullptr};
  }

  auto face = Rml::MakeUnique<FontFace> (ft_face, style, weight);

  AddFaceResult result {FontProvider::FontFaceLoadResult::Success, face.get()};

  m_font_faces.push_back (
      FontFaceEntry {std::move (face), std::move (face_memory)});

  return result;
}

void
FontFamily::ReleaseFontResources()
{
  for (auto &entry : m_font_faces)
    entry.face->ReleaseFontResources();
}

}  // namespace FgRml
