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

#include "SkiaCanvasElement.h"

#include "Fg/PlatformLayer/RmlUiRenderInterface.h"

namespace Fg
{

SkiaCanvasElement::SkiaCanvasElement (const Rml::String &tag_)
    : Rml::Element (tag_)
{
}

void
SkiaCanvasElement::SetDrawCallback (DrawCallback cb)
{
  m_on_draw = std::move (cb);
  RequestRedraw();
}

void
SkiaCanvasElement::RequestRedraw()
{
  if (Rml::Context *ctx = GetContext())
    ctx->RequestNextUpdate (0.0);
}

void
SkiaCanvasElement::SetZoom (float zoom)
{
  const float clamped = std::max (0.05f, zoom);
  if (clamped != m_zoom)
  {
    m_zoom = clamped;
    RequestRedraw();
  }
}

float
SkiaCanvasElement::GetTotalScale() const
{
  float dp_ratio = 1.0f;
  if (Rml::Context *ctx = GetContext())
    dp_ratio = ctx->GetDensityIndependentPixelRatio();

  if (dp_ratio <= 0.0f)
    dp_ratio = 1.0f;

  return dp_ratio * m_zoom;
}

void
SkiaCanvasElement::OnRender()
{
  Rml::Element::OnRender();

  if (! m_on_draw)
    return;

  auto *render_iface =
      dynamic_cast<RmlUiRenderInterface *> (Rml::GetRenderInterface());
  if (! render_iface)
    return;

  SkCanvas *canvas = render_iface->getCanvas();
  if (! canvas)
    return;

  const Rml::Vector2f offset = GetAbsoluteOffset (Rml::BoxArea::Content);
  const Rml::Vector2f size = GetBox().GetSize (Rml::BoxArea::Content);
  if (size.x <= 0.0f || size.y <= 0.0f)
    return;

  // Make sure to clear the accumulated RmlUi triangles before rendering in Skia
  render_iface->FlushBatch();

  // Isolate the matrix, clipping, and layers
  const int save_count = canvas->save();

  if (render_iface->hasTransform())
    canvas->concat (render_iface->getTransform());

  canvas->translate (offset.x, offset.y);
  canvas->clipRect (SkRect::MakeWH (size.x, size.y), true);

  // Applying scaling (HiDPI * Zoom)
  const float total_scale = GetTotalScale();
  canvas->scale (total_scale, total_scale);

  // Provide dimensions in logical units (dp / scale-independent units)
  const float logical_w = size.x / total_scale;
  const float logical_h = size.y / total_scale;

  m_on_draw (canvas, logical_w, logical_h);

  // Restore the canvas to its original state for subsequent RmlUi elements
  canvas->restoreToCount (save_count);
}

}  // namespace Fg
