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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontEngineInterfaceDefault.cpp

#include "RmlUiFontEngineInterface.h"

#include "FgFontEngine/FontFaceHandleDefault.h"
#include "FgFontEngine/FontProvider.h"

#include "RmlUi/Core/StringUtilities.h"

namespace Fg
{

void
RmlUiFontEngineInterface::Initialize()
{
  FgRml::FontProvider::Initialise();
}

void
RmlUiFontEngineInterface::Shutdown()
{
  FgRml::FontProvider::Shutdown();
}

bool
RmlUiFontEngineInterface::LoadFontFace (
    const Rml::String &file_name,
    int face_index,
    bool fallback_face,
    Rml::Style::FontWeight weight)
{
  RMLUI_ASSERT (face_index >= 0);

  if (face_index < 0)
    return false;

  return FgRml::FontProvider::LoadFontFace (
      file_name, static_cast<size_t> (face_index), fallback_face, weight);
}

bool
RmlUiFontEngineInterface::LoadFontFace (
    const Rml::String &file_name,
    int face_index,
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    bool fallback_face)
{
  RMLUI_ASSERT (face_index >= 0);

  if (face_index < 0)
    return false;

  return FgRml::FontProvider::LoadFontFace (
      file_name,
      static_cast<size_t> (face_index),
      font_family,
      style,
      weight,
      fallback_face);
}

bool
RmlUiFontEngineInterface::LoadFontFace (
    Rml::Span<const Rml::byte> data,
    int face_index,
    const Rml::String &font_family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    bool fallback_face)
{
  RMLUI_ASSERT (face_index >= 0);

  if (face_index < 0)
    return false;

  return FgRml::FontProvider::LoadFontFace (
      data,
      static_cast<size_t> (face_index),
      font_family,
      style,
      weight,
      fallback_face);
}

Rml::FontFaceHandle
RmlUiFontEngineInterface::GetFontFaceHandle (
    const Rml::String &family,
    Rml::Style::FontStyle style,
    Rml::Style::FontWeight weight,
    int size)
{
  RMLUI_ASSERT (size >= 0);

  if (size < 0)
    return reinterpret_cast<Rml::FontFaceHandle> (nullptr);

  auto handle = FgRml::FontProvider::GetFontFaceHandle (
      family, style, weight, static_cast<size_t> (size));
  return reinterpret_cast<Rml::FontFaceHandle> (handle);
}

Rml::FontEffectsHandle
RmlUiFontEngineInterface::PrepareFontEffects (
    Rml::FontFaceHandle handle, const Rml::FontEffectList &font_effects)
{
  auto handle_default =
      reinterpret_cast<FgRml::FontFaceHandleDefault *> (handle);
  return handle_default->GenerateLayerConfiguration (font_effects);
}

const Rml::FontMetrics &
RmlUiFontEngineInterface::GetFontMetrics (Rml::FontFaceHandle handle)
{
  auto handle_default =
      reinterpret_cast<FgRml::FontFaceHandleDefault *> (handle);
  return handle_default->GetFontMetrics();
}

int
RmlUiFontEngineInterface::GetStringWidth (
    Rml::FontFaceHandle handle,
    Rml::StringView string,
    const Rml::TextShapingContext &text_shaping_context,
    Rml::Character prior_character)
{
  auto handle_default =
      reinterpret_cast<FgRml::FontFaceHandleDefault *> (handle);
  return handle_default->GetStringWidth (
      string, text_shaping_context, prior_character);
}

int
RmlUiFontEngineInterface::GenerateString (
    Rml::RenderManager &render_manager,
    Rml::FontFaceHandle handle,
    Rml::FontEffectsHandle font_effects_handle,
    Rml::StringView string,
    Rml::Vector2f position,
    Rml::ColourbPremultiplied colour,
    float opacity,
    const Rml::TextShapingContext &text_shaping_context,
    Rml::TexturedMeshList &mesh_list)
{
  auto handle_default =
      reinterpret_cast<FgRml::FontFaceHandleDefault *> (handle);
  return handle_default->GenerateString (
      render_manager,
      mesh_list,
      string,
      position,
      colour,
      opacity,
      text_shaping_context,
      font_effects_handle);
}

int
RmlUiFontEngineInterface::GetVersion (Rml::FontFaceHandle handle)
{
  auto handle_default =
      reinterpret_cast<FgRml::FontFaceHandleDefault *> (handle);
  return handle_default->GetVersion();
}

void
RmlUiFontEngineInterface::ReleaseFontResources()
{
  FgRml::FontProvider::ReleaseFontResources();
}

}  // namespace Fg
