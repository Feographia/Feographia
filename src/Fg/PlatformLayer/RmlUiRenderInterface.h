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

#ifndef PLATFORMLAYER_RMLUIRENDERINTERFACE_H
#define PLATFORMLAYER_RMLUIRENDERINTERFACE_H

#include <RmlUi/Core/RenderInterface.h>

#include "include/core/SkCanvas.h"
#include "include/core/SkM44.h"

namespace Fg
{

class RmlUiRenderInterface : public Rml::RenderInterface
{
public:
  RmlUiRenderInterface();
  RmlUiRenderInterface (SkCanvas *canvas);

  RmlUiRenderInterface (const RmlUiRenderInterface &) = delete;
  RmlUiRenderInterface &operator = (const RmlUiRenderInterface &) = delete;

  RmlUiRenderInterface (RmlUiRenderInterface &&) noexcept = default;
  RmlUiRenderInterface &operator = (RmlUiRenderInterface &&) noexcept = default;

  ~RmlUiRenderInterface() override = default;

  SkCanvas *getCanvas();
  void setCanvas (SkCanvas *canvas);

  // Sets up OpenGL states for taking rendering commands from RmlUi.
  void BeginFrame();
  void EndFrame();

  void FlushBatch();

  // -- Inherited from Rml::RenderInterface --

  Rml::CompiledGeometryHandle CompileGeometry (
      Rml::Span<const Rml::Vertex> vertices,
      Rml::Span<const int> indices) override;
  void RenderGeometry (
      Rml::CompiledGeometryHandle handle,
      Rml::Vector2f translation,
      Rml::TextureHandle texture) override;
  void ReleaseGeometry (Rml::CompiledGeometryHandle geometry) override;

  Rml::TextureHandle LoadTexture (
      Rml::Vector2i &texture_dimensions, const Rml::String &source) override;
  Rml::TextureHandle GenerateTexture (
      Rml::Span<const Rml::byte> source,
      Rml::Vector2i source_dimensions) override;
  void ReleaseTexture (Rml::TextureHandle texture_handle) override;

  void EnableScissorRegion (bool enable) override;
  void SetScissorRegion (Rml::Rectanglei region) override;

  void SetTransform (const Rml::Matrix4f *transform) override;

  // Call before BeginFrame() if you only need to redraw a portion of the screen.
  void SetDirtyRect (const SkRect &rect);
  void ClearDirtyRect();  // For a complete redraw of the frame

  bool
  hasTransform() const
  {
    return m_has_transform;
  }

  const SkM44 &
  getTransform() const
  {
    return m_transform;
  }

private:
  SkCanvas *m_canvas = nullptr;
  SkRect m_rect_scissor = SkRect::MakeEmpty();
  bool m_scissor_region_enabled = false;
  // Stores the stack save level to ensure the clipRect is reset correctly
  int m_scissor_save_count = 0;

  SkM44 m_transform {};
  bool m_has_transform = false;

  SkRect m_dirty_rect = SkRect::MakeEmpty();
  bool m_has_dirty_rect = false;
  int m_dirty_save_count = 0;

  struct CompiledGeometryData
  {
    std::vector<SkPoint> positions {};
    std::vector<SkPoint> tex_coords {};
    std::vector<SkColor> colors {};
    std::vector<uint16_t> indices {};
  };

  Rml::TextureHandle m_batch_texture = 0;
  std::vector<SkPoint> m_batch_positions {};
  std::vector<SkPoint> m_batch_tex_coords {};
  std::vector<SkColor> m_batch_colors {};
  std::vector<uint16_t> m_batch_indices {};
};

}  // namespace Fg

#endif  // PLATFORMLAYER_RMLUIRENDERINTERFACE_H
