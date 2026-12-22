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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFace.cpp

#include "FontFace.h"

#include "FontFaceHandleDefault.h"

#include "RmlUi/Core/Log.h"

namespace FgRml
{

FontFace::FontFace (
    FontTypes::SkiaTypeHandle _face,
    Rml::Style::FontStyle _style,
    Rml::Style::FontWeight _weight)
    : m_style {_style}
    , m_weight {_weight}
    , m_face {_face}
{
}

FontFace::~FontFace()
{
  if (m_face)
    FontTypes::ReleaseFace (m_face);
}

Rml::Style::FontStyle
FontFace::GetStyle() const
{
  return m_style;
}

Rml::Style::FontWeight
FontFace::GetWeight() const
{
  return m_weight;
}

FontFaceHandleDefault *
FontFace::GetHandle (size_t size, bool load_default_glyphs)
{
  auto it = m_handles.find (static_cast<int> (size));
  if (it != m_handles.end())
    return it->second.get();

  // See if this face has been released.
  if (! m_face)
  {
    Rml::Log::Message (
        Rml::Log::LT_WARNING,
        "Font face has been released, unable to generate new handle.");
    return nullptr;
  }

  // Construct and initialise the new handle.
  auto handle = Rml::MakeUnique<FontFaceHandleDefault>();
  if (! handle->Initialize (m_face, size, load_default_glyphs))
  {
    m_handles[static_cast<int> (size)] = nullptr;
    return nullptr;
  }

  FontFaceHandleDefault *result = handle.get();

  // Save the new handle to the font face
  m_handles[static_cast<int> (size)] = std::move (handle);

  return result;
}

void
FontFace::ReleaseFontResources()
{
  HandleMap().swap (m_handles);
}

}  // namespace FgRml
