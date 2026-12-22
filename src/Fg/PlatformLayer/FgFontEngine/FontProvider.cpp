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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontProvider.cpp

#include "FontProvider.h"

#include "FontFace.h"
#include "FontFamily.h"

#include "RmlUi/Core/Core.h"
#include "RmlUi/Core/FileInterface.h"
#include "RmlUi/Core/Log.h"
#include "RmlUi/Core/Math.h"
#include "RmlUi/Core/StringUtilities.h"

#include <algorithm>

namespace FgRml
{

static Rml::String GetFontFaceDescription (
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight);

static FontProvider *g_font_provider = nullptr;

FontProvider::FontProvider() { RMLUI_ASSERT (! g_font_provider); }

FontProvider::~FontProvider() { RMLUI_ASSERT (g_font_provider == this); }

bool
FontProvider::Initialise()
{
  RMLUI_ASSERT (! g_font_provider);

  if (! FontTypes::Initialise())
    return false;

  g_font_provider = new FontProvider;
  return true;
}

void
FontProvider::Shutdown()
{
  RMLUI_ASSERT (g_font_provider);

  delete g_font_provider;
  g_font_provider = nullptr;

  FontTypes::Shutdown();
}

FontProvider &
FontProvider::Get()
{
  RMLUI_ASSERT (g_font_provider);
  return *g_font_provider;
}

FontFaceHandleDefault *
FontProvider::GetFontFaceHandle (
    const Rml::String &family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    size_t size)
{
  RMLUI_ASSERTMSG (
      family == Rml::StringUtilities::ToLower (family),
      "Font family name must be converted to lowercase before entering here.");

  FontFamilyMap &families = Get().m_font_families;

  auto it = families.find (family);
  if (it == families.end())
    return nullptr;

  return it->second->GetFaceHandle (style, weight, size);
}

size_t
FontProvider::CountFallbackFontFaces()
{
  return Get().m_fallback_font_faces.size();
}

FontFaceHandleDefault *
FontProvider::GetFallbackFontFace (size_t index, size_t font_size)
{
  auto &faces = FontProvider::Get().m_fallback_font_faces;

  if (index < faces.size())
    return faces[index]->GetHandle (font_size, false);

  return nullptr;
}

void
FontProvider::ReleaseFontResources()
{
  RMLUI_ASSERT (g_font_provider);

  for (auto &name_family : g_font_provider->m_font_families)
    name_family.second->ReleaseFontResources();
}

bool
FontProvider::LoadFontFace (
    const Rml::String &file_name,
    size_t face_index,
    bool fallback_face,
    Rml::Style::FontWeight weight)
{
  return LoadFontFace (
      file_name,
      face_index,
      {},
      Rml::Style::FontStyle::Normal,
      weight,
      fallback_face);
}

bool
FontProvider::LoadFontFace (
    const Rml::String &file_name,
    size_t face_index,
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    bool fallback_face)
{
  Rml::FileInterface *file_interface = Rml::GetFileInterface();
  Rml::FileHandle handle = file_interface->Open (file_name);

  if (! handle)
  {
    Rml::Log::Message (
        Rml::Log::LT_ERROR,
        "Failed to load font face from %s, could not open file.",
        file_name.c_str());
    return false;
  }

  size_t length = file_interface->Length (handle);

  auto buffer_ptr = Rml::UniquePtr<Rml::byte[]> (new Rml::byte[length]);
  Rml::byte *buffer = buffer_ptr.get();
  file_interface->Read (buffer, length, handle);
  file_interface->Close (handle);

  bool result = Get().LoadFontFace (
      {buffer, length},
      face_index,
      fallback_face,
      std::move (buffer_ptr),
      file_name,
      font_family,
      style,
      weight);

  return result;
}

bool
FontProvider::LoadFontFace (
    Rml::Span<const Rml::byte> data,
    size_t face_index,
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    bool fallback_face)
{
  const Rml::String source = "memory";

  bool result = Get().LoadFontFace (
      data,
      face_index,
      fallback_face,
      nullptr,
      source,
      font_family,
      style,
      weight);

  return result;
}

bool
FontProvider::LoadFontFace (
    Rml::Span<const Rml::byte> data,
    size_t face_index,
    bool fallback_face,
    Rml::UniquePtr<Rml::byte[]> face_memory,
    const Rml::String &source,
    Rml::String font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight)
{
  using Rml::Style::FontWeight;

  Rml::Vector<FontTypes::FaceVariation> face_variations;
  if (! FontTypes::GetFaceVariations (data, face_variations, face_index))
  {
    Rml::Log::Message (
        Rml::Log::LT_ERROR,
        "Failed to load font face from '%s': Invalid or unsupported font face file format.",
        source.c_str());
    return false;
  }

  Rml::Vector<FontTypes::FaceVariation> load_variations;
  if (face_variations.empty())
  {
    load_variations.push_back (
        FontTypes::FaceVariation {Rml::Style::FontWeight::Auto, 0, 0});
  }
  else
  {
    // Iterate through all the face variations and pick the ones to load.
    // The list is already sorted by (weight, width). When weight is set to
    // 'auto' we load all the weights of the face. However, we only want
    // to load one width for each weight.
    for (auto it = face_variations.begin(); it != face_variations.end();)
    {
      if (weight != FontWeight::Auto && it->weight != weight)
      {
        ++it;
        continue;
      }

      // We don't currently have any way for users to select widths,
      // so we search for a regular (medium) value here.
      constexpr int search_width = 100;
      const FontWeight current_weight = it->weight;

      int best_width_distance =
          Rml::Math::Absolute (static_cast<int> (it->width) - search_width);
      auto it_best_width = it;

      // Search forward to find the best 'width' with the same weight.
      for (++it; it != face_variations.end(); ++it)
      {
        if (it->weight != current_weight)
          break;

        const int width_distance =
            Rml::Math::Absolute (static_cast<int> (it->width) - search_width);
        if (width_distance < best_width_distance)
        {
          best_width_distance = width_distance;
          it_best_width = it;
        }
      }

      load_variations.push_back (*it_best_width);
    }
  }

  if (load_variations.empty())
  {
    Rml::Log::Message (
        Rml::Log::LT_ERROR,
        "Failed to load font face from '%s': Could not locate face with weight %uh.",
        source.c_str(),
        static_cast<uint16_t> (weight));

    return false;
  }

  // Wrap the buffer with a custom deleter; the memory will be freed once
  // the last SkTypeface releases it.
  sk_sp<SkData> shared_data;
  if (face_memory)
  {
    Rml::byte *raw_ptr = face_memory.release();
    shared_data = SkData::MakeWithProc (
        raw_ptr,
        data.size(),
        [] (const void *ptr, void *)
        {
          delete[] static_cast<const Rml::byte *> (ptr);
        },
        nullptr);
  }
  else
    shared_data = SkData::MakeWithoutCopy (data.data(), data.size());

  for (const FontTypes::FaceVariation &variation : load_variations)
  {
    FontTypes::SkiaTypeHandle ft_face = FontTypes::LoadFace (
        shared_data, source, face_index, variation.named_instance_index);
    if (! ft_face)
      return false;

    if (font_family.empty())
      FontTypes::GetFaceStyle (ft_face, &font_family, &style, nullptr);

    if (weight == FontWeight::Auto)
      FontTypes::GetFaceStyle (ft_face, nullptr, nullptr, &weight);

    const FontWeight variation_weight =
        (variation.weight == FontWeight::Auto ? weight : variation.weight);
    const Rml::String font_face_description =
        GetFontFaceDescription (font_family, style, variation_weight);

    const FontFaceLoadResult result = AddFace (
        ft_face,
        font_family,
        style,
        variation_weight,
        fallback_face,
        std::move (face_memory));

    switch (result)
    {
      case FontFaceLoadResult::Success :
        Rml::Log::Message (
            Rml::Log::LT_INFO,
            "Loaded font face %s from '%s'.",
            font_face_description.c_str(),
            source.c_str());
        break;

      case FontFaceLoadResult::Duplicate :
        Rml::Log::Message (
            Rml::Log::LT_INFO,
            "Font face %s from '%s' already loaded, proceeding.",
            font_face_description.c_str(),
            source.c_str());
        break;

      case FontFaceLoadResult::Error :
        Rml::Log::Message (
            Rml::Log::LT_ERROR,
            "Failed to load font face %s from '%s'.",
            font_face_description.c_str(),
            source.c_str());
        return false;
    }
  }

  return true;
}

auto
FontProvider::AddFace (
    FontTypes::SkiaTypeHandle face,
    const Rml::String &family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    bool fallback_face,
    Rml::UniquePtr<Rml::byte[]> face_memory) -> FontFaceLoadResult
{
  if (family.empty() || weight == Rml::Style::FontWeight::Auto)
    return FontFaceLoadResult::Error;

  Rml::String family_lower = Rml::StringUtilities::ToLower (family);
  FontFamily *font_family = nullptr;
  auto it = m_font_families.find (family_lower);

  if (it != m_font_families.end())
    font_family = it->second.get();
  else
  {
    auto font_family_ptr = Rml::MakeUnique<FontFamily> (family_lower);
    font_family = font_family_ptr.get();
    m_font_families[family_lower] = std::move (font_family_ptr);
  }

  const auto [result, face_ptr] =
      font_family->AddFace (face, style, weight, std::move (face_memory));
  if (result != FontFaceLoadResult::Success)
    return result;

  if (face_ptr && fallback_face)
  {
    auto it_fallback_face = std::find (
        m_fallback_font_faces.begin(), m_fallback_font_faces.end(), face_ptr);

    if (it_fallback_face == m_fallback_font_faces.end())
      m_fallback_font_faces.push_back (face_ptr);
  }

  return result;
}

static Rml::String
GetFontFaceDescription (
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight)
{
  Rml::String font_attributes;

  if (style == Rml::Style::FontStyle::Italic)
    font_attributes += "italic, ";

  if (weight == Rml::Style::FontWeight::Bold)
    font_attributes += "bold, ";
  else if (
      weight != Rml::Style::FontWeight::Auto
      && weight != Rml::Style::FontWeight::Normal)
    font_attributes +=
        "weight=" + Rml::ToString (static_cast<unsigned> (weight)) + ", ";

  if (font_attributes.empty())
    font_attributes = "regular";
  else
    font_attributes.resize (font_attributes.size() - 2);

  return Rml::CreateString (
      "'%s' [%s]", font_family.c_str(), font_attributes.c_str());
}

std::vector<FontTypes::SkiaTypeHandle>
FontProvider::GetFallbackTypefaces()
{
  std::vector<FontTypes::SkiaTypeHandle> result;
  const auto &faces = Get().m_fallback_font_faces;
  result.reserve (faces.size());

  for (const FontFace *f : faces)
  {
    if (f && f->GetFaceHandle())
      result.push_back (f->GetFaceHandle());
  }

  return result;
}

}  // namespace FgRml
