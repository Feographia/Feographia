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
// <RmlUi-6.3 sources>/Source/Core/FontEngineDefault/FontFaceLayer.cpp

#include "FontFaceLayer.h"

#include "FontFaceHandleDefault.h"

#include "RmlUi/Core/RenderManager.h"

#include <cstring>

namespace FgRml
{

FontFaceLayer::FontFaceLayer (
    const Rml::SharedPtr<const Rml::FontEffect> &_effect)
    : m_effect {_effect}
    , m_colour {255, 255, 255}
{
  if (m_effect)
    m_colour = m_effect->GetColour();
}

FontFaceLayer::~FontFaceLayer() {}

bool
FontFaceLayer::Generate (
    const FontFaceHandleDefault *handle,
    const FontFaceLayer *clone,
    bool clone_glyph_origins)
{
  // Clear the old layout if it exists.
  {
    m_pages.clear();
    m_glyph_boxes.clear();
    m_textures_owned.clear();
  }

  const FontTypes::ShapedGlyphMap &glyphs = handle->GetGlyphs();

  // Generate the new layout.
  if (clone && ! clone_glyph_origins)
  {
    // Point our textures to the cloned layer's textures.
    m_textures_ptr = clone->m_textures_ptr;

    for (const auto &[key, glyph] : glyphs)
    {
      AppendGlyphMetricsFromBase (clone, key, glyph);
    }

    return true;
  }

  m_textures_ptr = &m_textures_owned;

  for (const auto &[key, glyph] : glyphs)
  {
    if (! PlaceAndRasterizeGlyph (handle, key, glyph))
      return false;
  }

  return true;
}

bool
FontFaceLayer::GenerateTexture (
    Rml::Vector<Rml::byte> &texture_data,
    Rml::Vector2i &texture_dimensions,
    size_t texture_id,
    const FontTypes::ShapedGlyphMap & /*glyphs*/)
{
  if (texture_id >= m_pages.size())
    return false;

  texture_dimensions = {k_AtlasSize, k_AtlasSize};
  texture_data = m_pages[texture_id].pixels;
  return true;
}

const Rml::FontEffect *
FontFaceLayer::GetFontEffect() const
{
  return m_effect.get();
}

Rml::Texture
FontFaceLayer::GetTexture (Rml::RenderManager &render_manager, size_t index)
{
  RMLUI_ASSERT (index < GetNumTextures());

  return (*m_textures_ptr)[index].GetTexture (render_manager);
}

size_t
FontFaceLayer::GetNumTextures() const
{
  return m_textures_ptr->size();
}

Rml::ColourbPremultiplied
FontFaceLayer::GetColour (float opacity) const
{
  return m_colour.ToPremultiplied (opacity);
}

bool
FontFaceLayer::AppendGlyph (
    const FontFaceHandleDefault *handle,
    FontTypes::GlyphKey key,
    const Rml::FontGlyph &glyph)
{
  if (m_glyph_boxes.find (key) != m_glyph_boxes.end())
    return true;

  const size_t prev_pages_count = m_pages.size();
  if (! PlaceAndRasterizeGlyph (handle, key, glyph))
    return false;

  // Update the CallbackTextureSource ONLY for the page
  // to which the glyph was added!
  if (! m_pages.empty() && prev_pages_count == m_pages.size())
  {
    const size_t modified_page_idx = m_pages.size() - 1;
    const Rml::FontEffect *effect_ptr = m_effect.get();
    m_textures_owned[modified_page_idx] = Rml::CallbackTextureSource (
        [handle, effect_ptr, modified_page_idx] (
            const Rml::CallbackTextureInterface &tex_iface) -> bool
        {
          Rml::Vector2i dims;
          Rml::Vector<Rml::byte> data;

          if (! handle->GenerateLayerTexture (
                  data,
                  dims,
                  effect_ptr,
                  modified_page_idx,
                  handle->GetVersion())
              || data.empty())
            return false;

          return tex_iface.GenerateTexture (data, dims);
        });
  }

  return true;
}

bool
FontFaceLayer::AppendGlyphMetricsFromBase (
    const FontFaceLayer *base_layer,
    FontTypes::GlyphKey key,
    const Rml::FontGlyph &glyph)
{
  if (! base_layer || m_glyph_boxes.find (key) != m_glyph_boxes.end())
    return true;

  auto base_it = base_layer->m_glyph_boxes.find (key);
  if (base_it == base_layer->m_glyph_boxes.end())
    return false;

  Rml::Vector2i glyph_origin (0, 0);
  Rml::Vector2i glyph_dimensions = glyph.bitmap_dimensions;

  if (m_effect
      && ! m_effect->GetGlyphMetrics (glyph_origin, glyph_dimensions, glyph))
    return false;

  TextureBox box = base_it->second;
  box.origin = Rml::Vector2f (
      float (glyph_origin.x + glyph.bearing.x),
      float (glyph_origin.y - glyph.bearing.y));
  box.dimensions = Rml::Vector2f (glyph_dimensions);

  m_glyph_boxes[key] = box;
  return true;
}

bool
FontFaceLayer::PlaceAndRasterizeGlyph (
    const FontFaceHandleDefault *handle,
    FontTypes::GlyphKey key,
    const Rml::FontGlyph &glyph)
{
  Rml::Vector2i glyph_origin (0, 0);
  Rml::Vector2i glyph_dimensions = glyph.bitmap_dimensions;

  if (m_effect
      && ! m_effect->GetGlyphMetrics (glyph_origin, glyph_dimensions, glyph))
    return false;

  TextureBox box;
  box.origin = Rml::Vector2f (
      float (glyph_origin.x + glyph.bearing.x),
      float (glyph_origin.y - glyph.bearing.y));
  box.dimensions = Rml::Vector2f (glyph_dimensions);

  // An empty glyph (for example, a space) does not require space in the texture.
  if (glyph_dimensions.x <= 0 || glyph_dimensions.y <= 0)
  {
    box.texture_index = -1;
    m_glyph_boxes[key] = box;
    return true;
  }

  if (glyph_dimensions.x + k_Padding * 2 > k_AtlasSize
      || glyph_dimensions.y + k_Padding * 2 > k_AtlasSize)
    return false;

  // Look for space on the last page or create a new one
  if (m_pages.empty())
  {
    m_pages.emplace_back();
    m_pages.back().pixels.resize (k_AtlasSize * k_AtlasSize * 4, 0);
  }

  AtlasPage *page = &m_pages.back();
  if (page->cursor_x + glyph_dimensions.x + k_Padding > k_AtlasSize)
  {
    page->cursor_x = k_Padding;
    page->cursor_y += page->row_height + k_Padding;
    page->row_height = 0;
  }

  if (page->cursor_y + glyph_dimensions.y + k_Padding > k_AtlasSize)
  {
    m_pages.emplace_back();
    page = &m_pages.back();
    page->pixels.resize (k_AtlasSize * k_AtlasSize * 4, 0);
  }

  const size_t page_idx = m_pages.size() - 1;
  const int pos_x = page->cursor_x;
  const int pos_y = page->cursor_y;

  page->cursor_x += glyph_dimensions.x + k_Padding;
  page->row_height = std::max (page->row_height, glyph_dimensions.y);
  page->dirty_version++;

  box.texture_index = static_cast<int> (page_idx);
  const float inv_size = 1.0f / float (k_AtlasSize);
  box.texcoords[0] = {float (pos_x) * inv_size, float (pos_y) * inv_size};
  box.texcoords[1] = {
    float (pos_x + glyph_dimensions.x) * inv_size,
    float (pos_y + glyph_dimensions.y) * inv_size};
  m_glyph_boxes[key] = box;

  // Immediately write the glyph's pixels into the page's CPU buffer.
  const int stride = k_AtlasSize * 4;
  Rml::byte *dst = page->pixels.data() + pos_y * stride + pos_x * 4;

  if (! m_effect)
  {
    if (glyph.bitmap_data)
    {
      const Rml::byte *src = glyph.bitmap_data;
      const size_t src_row_bytes =
          static_cast<size_t> (glyph.bitmap_dimensions.x)
          * (glyph.color_format == Rml::ColorFormat::RGBA8 ? 4 : 1);

      for (int y = 0; y < glyph.bitmap_dimensions.y; ++y)
      {
        if (glyph.color_format == Rml::ColorFormat::A8)
        {
          for (int x = 0; x < glyph.bitmap_dimensions.x; ++x)
          {
            const Rml::byte a = src[x];
            dst[x * 4 + 0] = a;
            dst[x * 4 + 1] = a;
            dst[x * 4 + 2] = a;
            dst[x * 4 + 3] = a;
          }
        }
        else
          std::memcpy (dst, src, src_row_bytes);

        dst += stride;
        src += src_row_bytes;
      }
    }
  }
  else
  {
    m_effect->GenerateGlyphTexture (dst, glyph_dimensions, stride, glyph);
  }

  // If a CallbackTextureSource does not yet exist for this page, register it.
  if (m_textures_owned.size() <= page_idx)
  {
    const Rml::FontEffect *effect_ptr = m_effect.get();
    m_textures_owned.emplace_back (
        [handle, effect_ptr, page_idx] (
            const Rml::CallbackTextureInterface &tex_iface) -> bool
        {
          Rml::Vector2i dims;
          Rml::Vector<Rml::byte> data;

          if (! handle->GenerateLayerTexture (
                  data, dims, effect_ptr, page_idx, handle->GetVersion())
              || data.empty())
            return false;

          return tex_iface.GenerateTexture (data, dims);
        });
  }

  return true;
}

}  // namespace FgRml
