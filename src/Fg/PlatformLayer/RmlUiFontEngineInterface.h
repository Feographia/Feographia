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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontEngineInterfaceDefault.h

#ifndef PLATFORMLAYER_RMLUIFONTENGINEINTERFACE_H
#define PLATFORMLAYER_RMLUIFONTENGINEINTERFACE_H

#include "RmlUi/Core/FontEngineInterface.h"

namespace Fg
{

class RMLUICORE_API RmlUiFontEngineInterface : public Rml::FontEngineInterface
{
public:
  /// Called when RmlUi is being initialized.
  void Initialize() override;

  /// Called when RmlUi is being shut down.
  void Shutdown() override;

  /// Adds a new font face to the database. The face's family,
  /// style and weight will be determined from the face itself.
  bool LoadFontFace (
      const Rml::String &file_name,
      int face_index,
      bool fallback_face,
      Rml::Style::FontWeight weight) override;

  /// Adds a new font face to the database using the provided family,
  /// style and weight.
  bool LoadFontFace (
      const Rml::String &file_name,
      int face_index,
      const Rml::String &font_family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      bool fallback_face) override;

  /// Adds a new font face to the database using the provided family,
  /// style and weight.
  bool LoadFontFace (
      Rml::Span<const Rml::byte> data,
      int face_index,
      const Rml::String &font_family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      bool fallback_face) override;

  /// Returns a handle to a font face that can be used to position and render
  /// text. This will return the closest match it can find, but in the event
  /// a font family is requested that does not exist, NULL will be returned
  /// instead of a valid handle.
  Rml::FontFaceHandle GetFontFaceHandle (
      const Rml::String &family,
      Rml::Style::FontStyle style,
      Rml::Style::FontWeight weight,
      int size) override;

  /// Prepares for font effects by configuring a new, or returning an existing,
  /// layer configuration.
  Rml::FontEffectsHandle PrepareFontEffects (
      Rml::FontFaceHandle handle,
      const Rml::FontEffectList &font_effects) override;

  /// Returns the font metrics of the given font face.
  const Rml::FontMetrics &GetFontMetrics (Rml::FontFaceHandle handle) override;

  /// Returns the width a string will take up if rendered with this handle.
  int GetStringWidth (
      Rml::FontFaceHandle handle,
      Rml::StringView string,
      const Rml::TextShapingContext &text_shaping_context,
      Rml::Character prior_character) override;

  /// Generates the geometry required to render a single line of text.
  int GenerateString (
      Rml::RenderManager &render_manager,
      Rml::FontFaceHandle face_handle,
      Rml::FontEffectsHandle effects_handle,
      Rml::StringView string,
      Rml::Vector2f position,
      Rml::ColourbPremultiplied colour,
      float opacity,
      const Rml::TextShapingContext &text_shaping_context,
      Rml::TexturedMeshList &mesh_list) override;

  /// Returns the current version of the font face.
  int GetVersion (Rml::FontFaceHandle handle) override;

  /// Releases resources owned by sized font faces, including their textures
  /// and rendered glyphs.
  void ReleaseFontResources() override;
};

}  // namespace Fg

#endif  // PLATFORMLAYER_RMLUIFONTENGINEINTERFACE_H
