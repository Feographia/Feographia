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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFaceHandleDefault.cpp

#include "FontFaceHandleDefault.h"

#include "FontFaceLayer.h"
#include "FontProvider.h"

#include "RmlUi/Core/Profiling.h"
#include "RmlUi/Core/StringUtilities.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace FgRml
{

static constexpr char32_t KerningCache_AsciiSubsetBegin = 32;
static constexpr char32_t KerningCache_AsciiSubsetLast = 126;

FontFaceHandleDefault::FontFaceHandleDefault() = default;

FontFaceHandleDefault::~FontFaceHandleDefault()
{
  m_glyphs.clear();
  m_layers.clear();
  m_shape_cache.clear();
  m_shape_lru_list.clear();
}

bool
FontFaceHandleDefault::Initialize (
    FontTypes::SkiaTypeHandle face, size_t font_size, bool load_default_glyphs)
{
  m_ft_face = face;

  RMLUI_ASSERTMSG (
      m_layer_configurations.empty(), "Initialize must only be called once.");

  if (! FontTypes::InitialiseFaceHandle (
          m_ft_face, font_size, m_glyphs, m_metrics, load_default_glyphs))
    return false;

  // Generate the default layer and layer configuration.
  m_base_layer = GetOrCreateLayer (nullptr);
  m_layer_configurations.push_back (LayerConfiguration {m_base_layer});

  return true;
}

const Rml::FontMetrics &
FontFaceHandleDefault::GetFontMetrics() const
{
  return m_metrics;
}

const FontTypes::ShapedGlyphMap &
FontFaceHandleDefault::GetGlyphs() const
{
  return m_glyphs;
}

int
FontFaceHandleDefault::GetStringWidth (
    Rml::StringView string,
    const Rml::TextShapingContext &text_shaping_context,
    Rml::Character /*prior_character*/)
{
  RMLUI_ZoneScoped;
  if (string.empty())
    return 0;

  const FontTypes::ShapedRun &run =
      GetOrShapeText (string, text_shaping_context.letter_spacing);
  return Rml::Math::Max (static_cast<int> (std::round (run.total_advance)), 0);
}

size_t
FontFaceHandleDefault::GenerateLayerConfiguration (
    const Rml::FontEffectList &font_effects)
{
  if (font_effects.empty())
    return 0;

  // Check each existing configuration for a match with this arrangement
  // of effects.
  for (
      size_t configuration_index = 1;
      configuration_index < m_layer_configurations.size();
      ++configuration_index)
  {
    const LayerConfiguration &configuration =
        m_layer_configurations[configuration_index];

    // Check the size is correct. For a match, there should be one layer in
    // the configuration plus an extra for the base layer.
    if (configuration.size() != font_effects.size() + 1)
      continue;

    // Check through each layer, checking it was created by the same effect
    // as the one we're checking.
    size_t effect_index = 0;
    for (size_t i = 0; i < configuration.size(); ++i)
    {
      // Skip the base layer ...
      if (configuration[i]->GetFontEffect() == nullptr)
        continue;

      // If the ith layer's effect doesn't match the equivalent effect,
      // then this configuration can't match.
      if (configuration[i]->GetFontEffect() != font_effects[effect_index].get())
        break;

      // Check the next one ...
      ++effect_index;
    }

    if (effect_index == font_effects.size())
      return configuration_index;
  }

  // No match, so we have to generate a new layer configuration.
  m_layer_configurations.push_back (LayerConfiguration());
  LayerConfiguration &layer_configuration = m_layer_configurations.back();

  bool added_base_layer = false;

  for (size_t i = 0; i < font_effects.size(); ++i)
  {
    if (! added_base_layer
        && font_effects[i]->GetLayer() == Rml::FontEffect::Layer::Front)
    {
      layer_configuration.push_back (m_base_layer);
      added_base_layer = true;
    }

    layer_configuration.push_back (GetOrCreateLayer (font_effects[i]));
  }

  // Add the base layer now if we still haven't added it.
  if (! added_base_layer)
    layer_configuration.push_back (m_base_layer);

  return m_layer_configurations.size() - 1;
}

bool
FontFaceHandleDefault::GenerateLayerTexture (
    Rml::Vector<Rml::byte> &texture_data,
    Rml::Vector2i &texture_dimensions,
    const Rml::FontEffect *font_effect,
    size_t texture_id,
    int handle_version) const
{
  if (handle_version != m_version)
  {
    RMLUI_ERRORMSG (
        "While generating font layer texture: Handle version mismatch in texture vs font-face.");
    return false;
  }

  auto it = std::find_if (
      m_layers.begin(),
      m_layers.end(),
      [font_effect] (const EffectLayerPair &pair)
      {
        return pair.font_effect == font_effect;
      });

  if (it == m_layers.end())
  {
    RMLUI_ERRORMSG ("While generating font layer texture: Layer id not found.");
    return false;
  }

  return it->layer->GenerateTexture (
      texture_data, texture_dimensions, texture_id, m_glyphs);
}

int
FontFaceHandleDefault::GenerateString (
    Rml::RenderManager &render_manager,
    Rml::TexturedMeshList &mesh_list,
    Rml::StringView string,
    const Rml::Vector2f position,
    const Rml::ColourbPremultiplied colour,
    const float opacity,
    const Rml::TextShapingContext &text_shaping_context,
    const size_t layer_configuration_index)
{
  RMLUI_ASSERT (layer_configuration_index < m_layer_configurations.size());

  if (string.empty())
  {
    mesh_list.clear();
    return 0;
  }

  const FontTypes::ShapedRun &run =
      GetOrShapeText (string, text_shaping_context.letter_spacing);
  UpdateLayersOnDirty();

  // Fetch the requested configuration and generate the geometry for each one.
  const LayerConfiguration &layer_configuration =
      m_layer_configurations[layer_configuration_index];

  // Each texture represents one geometry.
  const size_t num_geometries = std::accumulate (
      layer_configuration.begin(),
      layer_configuration.end(),
      0uz,
      [] (size_t sum, const FontFaceLayer *layer) -> size_t
      {
        return sum + layer->GetNumTextures();
      });

  mesh_list.resize (num_geometries);
  size_t geometry_index = 0;

  for (
      size_t layer_index = 0; layer_index < layer_configuration.size();
      ++layer_index)
  {
    FontFaceLayer *layer = layer_configuration[layer_index];
    const Rml::ColourbPremultiplied layer_colour =
        (layer == m_base_layer) ? colour : layer->GetColour (opacity);

    const size_t num_textures = layer->GetNumTextures();
    if (num_textures == 0)
      continue;

    RMLUI_ASSERT (geometry_index + num_textures <= mesh_list.size());

    // Set the mesh and textures to the geometries.
    for (size_t tex_index = 0; tex_index < num_textures; ++tex_index)
      mesh_list[geometry_index + tex_index].texture =
          layer->GetTexture (render_manager, tex_index);

    mesh_list[geometry_index].mesh.indices.reserve (run.glyphs.size() * 6);
    mesh_list[geometry_index].mesh.vertices.reserve (run.glyphs.size() * 4);

    for (const FontTypes::ShapedGlyph &sg : run.glyphs)
    {
      Rml::ColourbPremultiplied glyph_color = layer_colour;
      auto it_glyph = m_glyphs.find (sg.key);
      if (layer == m_base_layer && it_glyph != m_glyphs.end()
          && it_glyph->second.color_format == Rml::ColorFormat::RGBA8)
      {
        glyph_color =
            Rml::ColourbPremultiplied (layer_colour.alpha, layer_colour.alpha);
      }

      const Rml::Vector2f glyph_pos (
          position.x + sg.position.fX, position.y + sg.position.fY);
      layer->GenerateGeometry (
          &mesh_list[geometry_index], sg.key, glyph_pos, glyph_color);
    }

    geometry_index += num_textures;
  }

  return Rml::Math::Max (static_cast<int> (std::round (run.total_advance)), 0);
}

bool
FontFaceHandleDefault::UpdateLayersOnDirty()
{
  // If we are dirty, regenerate all the layers and increment the version
  if (m_is_layers_dirty && m_base_layer)
  {
    m_is_layers_dirty = false;
    ++m_version;

    // Regenerate all the layers.
    // Note: The layer regeneration needs to happen in the order in which
    // the layers were created, otherwise we may end up cloning a layer
    // which has not yet been regenerated. This means trouble!
    for (auto &pair : m_layers)
      GenerateLayer (pair.layer.get());

    return true;
  }

  return false;
}

int
FontFaceHandleDefault::GetVersion() const
{
  return m_version;
}

const FontTypes::ShapedRun &
FontFaceHandleDefault::GetOrShapeText (
    Rml::StringView string, float letter_spacing)
{
  ShapeCacheKey cache_key {Rml::String (string), letter_spacing};
  auto it = m_shape_cache.find (cache_key);
  if (it != m_shape_cache.end())
  {
    m_shape_lru_list.splice (
        m_shape_lru_list.begin(), m_shape_lru_list, it->second);
    return it->second->second;
  }

  if (m_shape_cache.size() >= k_MaxShapeCacheSize && ! m_shape_lru_list.empty())
  {
    auto last_it = std::prev (m_shape_lru_list.end());
    m_shape_cache.erase (last_it->first);
    m_shape_lru_list.pop_back();
  }

  FontTypes::ShapedRun run;
  const std::vector<FontTypes::SkiaTypeHandle> fallbacks =
      FontProvider::GetFallbackTypefaces();
  FontTypes::ShapeText (
      m_ft_face,
      fallbacks,
      static_cast<size_t> (m_metrics.size),
      string,
      letter_spacing,
      run);

  for (const FontTypes::ShapedGlyph &sg : run.glyphs)
  {
    if (m_glyphs.find (sg.key) == m_glyphs.end())
    {
      if (FontTypes::AppendGlyphByKey (
              sg.key, static_cast<size_t> (m_metrics.size), m_glyphs))
      {
        const Rml::FontGlyph &new_glyph = m_glyphs.at (sg.key);

        if (m_base_layer)
          m_base_layer->AppendGlyph (this, sg.key, new_glyph);

        for (auto &pair : m_layers)
        {
          if (pair.layer.get() == m_base_layer)
            continue;

          if (! pair.font_effect || pair.font_effect->HasUniqueTexture())
            pair.layer->AppendGlyph (this, sg.key, new_glyph);
          else
            pair.layer->AppendGlyphMetricsFromBase (
                m_base_layer, sg.key, new_glyph);
        }

        if (m_layers.size() == 1 && ! m_layers[0].font_effect)
        {
          Rml::FontGlyph &mutable_glyph = m_glyphs.at (sg.key);
          mutable_glyph.bitmap_owned_data.reset();
          mutable_glyph.bitmap_data = nullptr;
        }

        ++m_version;
      }
    }
  }

  m_shape_lru_list.emplace_front (cache_key, std::move (run));
  auto inserted =
      m_shape_cache.emplace (std::move (cache_key), m_shape_lru_list.begin());
  return inserted.first->second->second;
}

FontFaceLayer *
FontFaceHandleDefault::GetOrCreateLayer (
    const Rml::SharedPtr<const Rml::FontEffect> &font_effect)
{
  // Search for the font effect layer first, it may have been instanced
  // before as part of a different configuration.
  const Rml::FontEffect *font_effect_ptr = font_effect.get();
  auto it = std::find_if (
      m_layers.begin(),
      m_layers.end(),
      [font_effect_ptr] (const EffectLayerPair &pair)
      {
        return pair.font_effect == font_effect_ptr;
      });

  if (it != m_layers.end())
    return it->layer.get();

  // No existing effect matches, generate a new layer for the effect.
  m_layers.push_back (EffectLayerPair {font_effect_ptr, nullptr});
  auto &layer = m_layers.back().layer;

  layer = MakeUnique<FontFaceLayer> (font_effect);
  GenerateLayer (layer.get());

  return layer.get();
}

bool
FontFaceHandleDefault::GenerateLayer (FontFaceLayer *layer)
{
  RMLUI_ASSERT (layer);
  const Rml::FontEffect *font_effect = layer->GetFontEffect();
  if (! font_effect)
    return layer->Generate (this);

  // Determine which, if any, layer the new layer should copy
  // its geometry and textures from.
  FontFaceLayer *clone = nullptr;
  bool clone_glyph_origins = true;
  const size_t fingerprint = font_effect->GetFingerprint();

  if (! font_effect->HasUniqueTexture())
  {
    clone = m_base_layer;
    clone_glyph_origins = false;
  }
  else
  {
    auto cache_iterator = m_layer_cache.find (fingerprint);
    if (cache_iterator != m_layer_cache.end()
        && cache_iterator->second != layer)
      clone = cache_iterator->second;
  }

  // Create a new layer.
  const bool result = layer->Generate (this, clone, clone_glyph_origins);

  // Cache the layer in the layer cache if it generated its own textures
  // (ie, didn't clone).
  if (! clone)
    m_layer_cache[fingerprint] = layer;

  return result;
}

}  // namespace FgRml
