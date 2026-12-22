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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFaceHandleDefault.h

#ifndef FGFONTENGINE_FONTFACEHANDLEDEFAULT_H
#define FGFONTENGINE_FONTFACEHANDLEDEFAULT_H

#include "FontTypes.h"

#include "RmlUi/Core/FontEffect.h"
#include "RmlUi/Core/FontMetrics.h"
#include "RmlUi/Core/Geometry.h"
#include "RmlUi/Core/TextShapingContext.h"
#include "RmlUi/Core/Texture.h"
#include "RmlUi/Core/Traits.h"

#include <list>
#include <unordered_map>
#include <utility>

namespace FgRml
{

class FontFaceLayer;

class FontFaceHandleDefault final : public Rml::NonCopyMoveable
{
public:
  FontFaceHandleDefault();
  ~FontFaceHandleDefault();

  FontFaceHandleDefault (const FontFaceHandleDefault &) = delete;
  FontFaceHandleDefault &operator = (const FontFaceHandleDefault &) = delete;

  FontFaceHandleDefault (FontFaceHandleDefault &&) = default;
  FontFaceHandleDefault &operator = (FontFaceHandleDefault &&) = default;

  bool Initialize (
      FontTypes::SkiaTypeHandle face,
      size_t font_size,
      bool load_default_glyphs);

  const Rml::FontMetrics &GetFontMetrics() const;

  const FontTypes::ShapedGlyphMap &GetGlyphs() const;

  /// Returns the width a string will take up if rendered with this handle.
  /// @param[in] string The string to measure.
  /// @param[in] text_shaping_context Extra parameters that provide context
  /// for text shaping.
  /// @param[in] prior_character The optionally-specified character that
  /// immediately precedes the string. This may have an impact on the string
  /// width due to kerning.
  /// @return The width, in pixels, this string will occupy if rendered with
  /// this handle.
  int GetStringWidth (
      Rml::StringView string,
      const Rml::TextShapingContext &text_shaping_context,
      Rml::Character prior_character = Rml::Character::Null);

  /// Generates, if required, the layer configuration for a given list
  /// of font effects.
  /// @param[in] font_effects The list of font effects to generate
  /// the configuration for.
  /// @return The index to use when generating geometry using
  /// this configuration.
  size_t GenerateLayerConfiguration (const Rml::FontEffectList &font_effects);

  /// Generates the texture data for a layer (for the texture database).
  /// @param[out] texture_data The generated texture data.
  /// @param[out] texture_dimensions The dimensions of the texture.
  /// @param[in] font_effect The font effect used for the layer.
  /// @param[in] texture_id The index of the texture within the layer
  /// to generate.
  /// @param[in] handle_version The version of the handle data.
  /// Function returns false if out of date.
  bool GenerateLayerTexture (
      Rml::Vector<Rml::byte> &texture_data,
      Rml::Vector2i &texture_dimensions,
      const Rml::FontEffect *font_effect,
      size_t texture_id,
      int handle_version) const;

  /// Generates the geometry required to render a single line of text.
  /// @param[in] render_manager The render manager responsible for rendering
  /// the string.
  /// @param[out] mesh_list A list to place the new meshes into.
  /// @param[in] string The string to render.
  /// @param[in] position The position of the baseline of the first
  /// character to render.
  /// @param[in] colour The colour to render the text.
  /// @param[in] opacity The opacity of the text, should be applied
  /// to font effects.
  /// @param[in] text_shaping_context Extra parameters that provide context
  /// for text shaping.
  /// @param[in] layer_configuration Face configuration index to use
  /// for generating string.
  /// @return The width, in pixels, of the string geometry.
  int GenerateString (
      Rml::RenderManager &render_manager,
      Rml::TexturedMeshList &mesh_list,
      Rml::StringView string,
      Rml::Vector2f position,
      Rml::ColourbPremultiplied colour,
      float opacity,
      const Rml::TextShapingContext &text_shaping_context,
      size_t layer_configuration);

  /// Version is changed whenever the layers are dirtied, requiring
  /// regeneration of string geometry.
  int GetVersion() const;

private:
  // Regenerate layers if dirty, such as after adding new glyphs.
  bool UpdateLayersOnDirty();

  // Create a new layer from the given font effect if it does not already exist.
  FontFaceLayer *GetOrCreateLayer (
      const Rml::SharedPtr<const Rml::FontEffect> &font_effect);

  // (Re-)generate a layer in this font face handle.
  bool GenerateLayer (FontFaceLayer *layer);

  FontTypes::ShapedGlyphMap m_glyphs {};

  struct EffectLayerPair
  {
    const Rml::FontEffect *font_effect;
    Rml::UniquePtr<FontFaceLayer> layer;
  };

  using FontLayerMap = Rml::Vector<EffectLayerPair>;
  using FontLayerCache = Rml::SmallUnorderedMap<size_t, FontFaceLayer *>;
  using LayerConfiguration = Rml::Vector<FontFaceLayer *>;
  using LayerConfigurationList = Rml::Vector<LayerConfiguration>;

  // The list of all font layers, index by the effect that instanced them.
  FontFaceLayer *m_base_layer = nullptr;
  FontLayerMap m_layers {};
  // Each font layer that generated geometry or textures, indexed by
  // the font-effect's fingerprint key.
  FontLayerCache m_layer_cache {};

  bool m_is_layers_dirty = false;
  int m_version = 0;

  // All configurations currently in use on this handle. New configurations
  // will be generated as required.
  LayerConfigurationList m_layer_configurations {};
  Rml::FontMetrics m_metrics {};
  FontTypes::SkiaTypeHandle m_ft_face = 0;

  struct ShapeCacheKey
  {
    Rml::String text;
    float letter_spacing = 0.0f;

    bool
    operator == (const ShapeCacheKey &other) const
    {
      return letter_spacing == other.letter_spacing && text == other.text;
    }
  };

  struct ShapeCacheKeyHash
  {
    size_t
    operator () (const ShapeCacheKey &k) const noexcept
    {
      return std::hash<Rml::String> {}(k.text)
           ^ (std::hash<float> {}(k.letter_spacing) << 1);
    }
  };

  const FontTypes::ShapedRun &GetOrShapeText (
      Rml::StringView string, float letter_spacing);

  static constexpr size_t k_MaxShapeCacheSize = 4'096;

  using ShapeLruList =
      std::list<std::pair<ShapeCacheKey, FontTypes::ShapedRun>>;
  using ShapeLruMap = std::
      unordered_map<ShapeCacheKey, ShapeLruList::iterator, ShapeCacheKeyHash>;

  ShapeLruList m_shape_lru_list {};
  ShapeLruMap m_shape_cache {};
};

}  // namespace FgRml

#endif  // FGFONTENGINE_FONTFACEHANDLEDEFAULT_H
