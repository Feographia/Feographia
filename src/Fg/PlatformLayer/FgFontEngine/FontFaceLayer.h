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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFaceLayer.h

#ifndef FGFONTENGINE_FONTFACELAYER_H
#define FGFONTENGINE_FONTFACELAYER_H

#include "FontTypes.h"

#include "RmlUi/Core/CallbackTexture.h"
#include "RmlUi/Core/Geometry.h"
#include "RmlUi/Core/MeshUtilities.h"

namespace Rml
{

class FontEffect;

}  // namespace Rml

namespace FgRml
{

class FontFaceHandleDefault;

class FontFaceLayer
{
public:
  FontFaceLayer (const Rml::SharedPtr<const Rml::FontEffect> &_effect);
  ~FontFaceLayer();

  FontFaceLayer (const FontFaceLayer &) = delete;
  FontFaceLayer &operator = (const FontFaceLayer &) = delete;

  FontFaceLayer (FontFaceLayer &&) = default;
  FontFaceLayer &operator = (FontFaceLayer &&) = default;

  /// Generates or re-generates the character and texture data for the layer.
  /// @param[in] handle The handle generating this layer.
  /// @param[in] clone The layer to optionally clone geometry and texture
  /// data from.
  /// @param[in] clone_glyph_origins True to keep the character origins
  /// from the cloned layer, false to generate new ones.
  /// @return True if the layer was generated successfully, false if not.
  bool Generate (
      const FontFaceHandleDefault *handle,
      const FontFaceLayer *clone = nullptr,
      bool clone_glyph_origins = false);

  /// Generates the texture data for a layer (for the texture database).
  /// @param[out] texture_data The generated texture data.
  /// @param[out] texture_dimensions The dimensions of the texture.
  /// @param[in] texture_id The index of the texture within the layer to generate.
  /// @param[in] glyphs The glyphs required by the font face handle.
  bool GenerateTexture (
      Rml::Vector<Rml::byte> &texture_data,
      Rml::Vector2i &texture_dimensions,
      size_t texture_id,
      const FontTypes::ShapedGlyphMap &glyphs);

  /// Generates the geometry required to render a single character.
  /// @param[out] mesh_list An array of meshes this layer will write to.
  /// It must be at least as big as the number of textures in this layer.
  /// @param[in] key The glyph to generate geometry for.
  /// @param[in] position The position of the baseline.
  /// @param[in] colour The colour of the string.
  inline void GenerateGeometry (
      Rml::TexturedMesh *mesh_list,
      const FontTypes::GlyphKey key,
      const Rml::Vector2f position,
      const Rml::ColourbPremultiplied colour) const;

  /// Returns the effect used to generate the layer.
  const Rml::FontEffect *GetFontEffect() const;

  /// Returns one of the layer's textures.
  Rml::Texture GetTexture (Rml::RenderManager &render_manager, size_t index);

  /// Returns the number of textures employed by this layer.
  size_t GetNumTextures() const;

  /// Returns the layer's colour after applying the given opacity.
  Rml::ColourbPremultiplied GetColour (float opacity) const;

  // Incrementally adding a single new glyph without rebuilding the entire atlas
  bool AppendGlyph (
      const FontFaceHandleDefault *handle,
      FontTypes::GlyphKey key,
      const Rml::FontGlyph &glyph);

  // Copies UV coordinates from base_layer and calculates the origin,
  // accounting for the effect (for layers that lack their own texture)
  bool AppendGlyphMetricsFromBase (
      const FontFaceLayer *base_layer,
      FontTypes::GlyphKey key,
      const Rml::FontGlyph &glyph);

private:
  bool PlaceAndRasterizeGlyph (
      const FontFaceHandleDefault *handle,
      FontTypes::GlyphKey key,
      const Rml::FontGlyph &glyph);

  static constexpr int k_AtlasSize = 2'048;
  // A 1px gap between glyphs to prevent filtering artifacts
  static constexpr int k_Padding = 1;

  struct TextureBox
  {
    // The offset, in pixels, of the baseline from the start of this
    // character's geometry.
    Rml::Vector2f origin {};
    // The width and height, in pixels, of this character's geometry.
    Rml::Vector2f dimensions {};
    // The texture coordinates for the character's geometry.
    Rml::Vector2f texcoords[2];

    // The texture this character renders from.
    int texture_index = -1;
  };

  using TextureList = Rml::Vector<Rml::CallbackTextureSource>;
  using GlyphBoxMap = std::
      unordered_map<FontTypes::GlyphKey, TextureBox, FontTypes::GlyphKeyHash>;

  struct AtlasPage
  {
    Rml::Vector<Rml::byte> pixels {};  // kAtlasSize * kAtlasSize * 4 (RGBA)
    int cursor_x = k_Padding;
    int cursor_y = k_Padding;
    int row_height = 0;
    // Increases when a glyph is added to this page
    int dirty_version = 1;
  };

  Rml::SharedPtr<const Rml::FontEffect> m_effect;

  TextureList m_textures_owned {};
  TextureList *m_textures_ptr = &m_textures_owned;

  GlyphBoxMap m_glyph_boxes {};
  Rml::Colourb m_colour;

  Rml::Vector<AtlasPage> m_pages {};
};

inline void
FontFaceLayer::GenerateGeometry (
    Rml::TexturedMesh *mesh_list,
    const FontTypes::GlyphKey key,
    const Rml::Vector2f position,
    const Rml::ColourbPremultiplied colour) const
{
  auto it = m_glyph_boxes.find (key);
  if (it == m_glyph_boxes.end())
    return;

  const TextureBox &box = it->second;
  if (box.texture_index < 0)
    return;

  Rml::Mesh &mesh = mesh_list[box.texture_index].mesh;
  Rml::Vector2f snapped_pos = (position + box.origin).Round();

  Rml::MeshUtilities::GenerateQuad (
      mesh,
      snapped_pos,
      box.dimensions,
      colour,
      box.texcoords[0],
      box.texcoords[1]);
}

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTFACELAYER_H
