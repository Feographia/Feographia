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

#include "LiteHtmlElement.h"

#include "Fg/PlatformLayer/RmlUiRenderInterface.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Event.h>

#include <algorithm>
#include <cmath>

namespace Fg
{

LiteHtmlElement::LiteHtmlElement (
    const Rml::String &tag_, SDL_Window *window, sk_sp<SkFontMgr> font_mgr)
    : Rml::Element (tag_)
{
  m_container = std::make_unique<LiteHtmlDocumentContainer> (
      window, std::move (font_mgr));

  // Explicitly subscribe to mousescroll in the Target and Bubble phases
  AddEventListener (Rml::EventId::Mousescroll, this, false);
}

LiteHtmlElement::~LiteHtmlElement()
{
  RemoveEventListener (Rml::EventId::Mousescroll, this, false);
}

void
LiteHtmlElement::ProcessEvent (Rml::Event &event)
{
  if (event == Rml::EventId::Mousescroll)
  {
    const bool ctrl_pressed = (event.GetParameter<int> ("ctrl_key", 0) != 0)
                           || ((SDL_GetModState() & SDL_KMOD_CTRL) != 0);
    const float wheel_y = event.GetParameter<float> ("wheel_delta_y", 0.0f);

    if (ctrl_pressed && wheel_y != 0.0f)
    {
      const float step = (wheel_y < 0.0f) ? 0.1f : -0.1f;
      SetZoom (GetZoom() + step);
      event.StopPropagation();
      return;
    }
  }
}

void
LiteHtmlElement::SetHtml (
    const Rml::String &html_source, const Rml::String &base_url)
{
  if (! base_url.empty())
    m_container->set_base_url (base_url.c_str());

  m_scroll_x = 0.0f;
  m_scroll_y = 0.0f;
  m_last_render_width = -1;

  m_html_source = html_source;
  m_base_url = base_url;

  m_doc = litehtml::document::createFromString (
      html_source.c_str(), m_container.get());

  // If an element has already been laid out in RmlUi and has a width,
  // render the document immediately.
  Rml::Vector2f size = GetBox().GetSize (Rml::BoxArea::Content);
  if (m_doc && size.x > 0.0f)
  {
    m_container->set_viewport_size (size.x, size.y);
    m_last_render_width = static_cast<int> (std::floor (size.x));
    m_doc->render (static_cast<litehtml::pixel_t> (m_last_render_width));
  }

  DirtyLayout();
  RequestRedraw();
}

void
LiteHtmlElement::ScrollTo (float x, float y)
{
  m_scroll_x = x;
  m_scroll_y = y;
  ClampScroll();
  m_container->set_scroll (m_scroll_x, m_scroll_y);
  RequestRedraw();
}

void
LiteHtmlElement::SetZoom (float zoom)
{
  const float clamped = std::clamp (zoom, 0.25f, 5.0f);
  if (std::abs (clamped - m_container->get_zoom()) < 0.001f)
    return;

  m_container->set_zoom (clamped);

  if (! m_html_source.empty())
  {
    m_doc = litehtml::document::createFromString (
        m_html_source.c_str(), m_container.get());

    Rml::Vector2f size = GetBox().GetSize (Rml::BoxArea::Content);
    if (m_doc && size.x > 0.0f)
    {
      m_container->set_viewport_size (size.x, size.y);
      m_last_render_width = static_cast<int> (std::floor (size.x));
      m_doc->render (static_cast<litehtml::pixel_t> (m_last_render_width));
    }
  }

  ClampScroll();
  m_container->set_scroll (m_scroll_x, m_scroll_y);
  DirtyLayout();
  RequestRedraw();
}

float
LiteHtmlElement::GetZoom() const
{
  return m_container->get_zoom();
}

void
LiteHtmlElement::ClampScroll()
{
  if (! m_doc)
  {
    m_scroll_x = 0.0f;
    m_scroll_y = 0.0f;
    return;
  }

  Rml::Vector2f view_size = GetBox().GetSize (Rml::BoxArea::Content);
  float max_x = std::max (0.0f, float (m_doc->width()) - view_size.x);
  float max_y = std::max (0.0f, float (m_doc->height()) - view_size.y);

  m_scroll_x = std::clamp (m_scroll_x, 0.0f, max_x);
  m_scroll_y = std::clamp (m_scroll_y, 0.0f, max_y);
}

void
LiteHtmlElement::RequestRedraw()
{
  // Inform the RmlUi context that a redraw is required.
  if (Rml::Context *ctx = GetContext())
    ctx->RequestNextUpdate (0.0);
}

bool
LiteHtmlElement::GetIntrinsicDimensions (
    Rml::Vector2f &dimensions, float & /*ratio*/)
{
  if (! m_doc)
    return false;

  dimensions.x = float (m_doc->width());
  dimensions.y = float (m_doc->height());
  return true;
}

void
LiteHtmlElement::OnResize()
{
  Rml::Element::OnResize();
  if (! m_doc)
    return;

  float current_dp =
      GetContext() ? GetContext()->GetDensityIndependentPixelRatio() : 1.0f;

  if (current_dp != m_last_dp_ratio && ! m_html_source.empty())
  {
    m_last_dp_ratio = current_dp;
    m_container->clear_shape_cache();
    m_doc = litehtml::document::createFromString (
        m_html_source.c_str(), m_container.get());
    // Force a call to m_doc->render() below.
    m_last_render_width = -1;
  }

  Rml::Vector2f size = GetBox().GetSize (Rml::BoxArea::Content);
  m_container->set_viewport_size (size.x, size.y);

  int width = static_cast<int> (std::floor (size.x));
  if (width > 0 && width != m_last_render_width)
  {
    m_last_render_width = width;
    m_doc->render (static_cast<litehtml::pixel_t> (width));
  }

  ClampScroll();
  m_container->set_scroll (m_scroll_x, m_scroll_y);
}

void
LiteHtmlElement::OnRender()
{
  Rml::Element::OnRender();
  if (! m_doc)
    return;

  auto *render_iface =
      dynamic_cast<RmlUiRenderInterface *> (Rml::GetRenderInterface());
  if (! render_iface)
    return;

  SkCanvas *canvas = render_iface->getCanvas();
  if (! canvas)
    return;

  Rml::Vector2f offset = GetAbsoluteOffset (Rml::BoxArea::Content);
  Rml::Vector2f size = GetBox().GetSize (Rml::BoxArea::Content);
  if (size.x <= 0.0f || size.y <= 0.0f)
    return;

  // Flush the RmlUi batch before direct rendering to SkCanvas
  render_iface->FlushBatch();

  int save_count = canvas->save();

  // Apply the active matrix from RmlUiRenderInterface (if any) + element shift
  if (render_iface->hasTransform())
    canvas->concat (render_iface->getTransform());

  canvas->translate (offset.x, offset.y);

  // Clip the output to the content area of ​​the <litehtml> element
  canvas->clipRect (SkRect::MakeWH (size.x, size.y), true);

  // Render the litehtml document with
  // a scroll offset of (-m_scroll_x, -m_scroll_y)
  litehtml::position clip (0.0f, 0.0f, size.x, size.y);

  m_container->begin_draw (canvas);
  m_doc->draw (
      reinterpret_cast<litehtml::uint_ptr> (canvas),
      -m_scroll_x,
      -m_scroll_y,
      &clip);
  m_container->end_draw();

  canvas->restoreToCount (save_count);
}

void
LiteHtmlElement::ProcessDefaultAction (Rml::Event &event)
{
  Rml::Element::ProcessDefaultAction (event);
  if (! m_doc)
    return;

  Rml::Vector2f offset = GetAbsoluteOffset (Rml::BoxArea::Content);
  bool needs_redraw = false;

  auto on_redraw = [&needs_redraw] (const litehtml::position & /*pos*/)
  {
    needs_redraw = true;
  };

  // Convert mouse coordinates to document coordinates
  // (accounting for scrolling)
  float mx = event.GetParameter<float> ("mouse_x", 0.0f) - offset.x;
  float my = event.GetParameter<float> ("mouse_y", 0.0f) - offset.y;
  litehtml::pixel_t doc_x = mx + m_scroll_x;
  litehtml::pixel_t doc_y = my + m_scroll_y;

  if (event == Rml::EventId::Mousemove)
    m_doc->on_mouse_over (doc_x, doc_y, mx, my, on_redraw);
  else if (
      event == Rml::EventId::Mousedown
      && event.GetParameter<int> ("button", 0) == 0)
    m_doc->on_lbutton_down (doc_x, doc_y, mx, my, on_redraw);
  else if (
      event == Rml::EventId::Mouseup
      && event.GetParameter<int> ("button", 0) == 0)
    m_doc->on_lbutton_up (doc_x, doc_y, mx, my, on_redraw);
  else if (event == Rml::EventId::Mouseout)
    m_doc->on_mouse_leave (on_redraw);
  else if (event == Rml::EventId::Mousescroll)
  {
    const bool ctrl_pressed = (event.GetParameter<int> ("ctrl_key", 0) != 0)
                           || ((SDL_GetModState() & SDL_KMOD_CTRL) != 0);
    const float wheel_y = event.GetParameter<float> ("wheel_delta_y", 0.0f);

    if (ctrl_pressed && wheel_y != 0.0f)
    {
      // -event.wheel.y is passed to RmlUiSystemInterface, so scrolling up
      // results in wheel_y < 0 (zoom in).
      const float step = (wheel_y < 0.0f) ? 0.1f : -0.1f;
      SetZoom (GetZoom() + step);
    }
    else
    {
      // RmlUi passes wheel_delta_y (typically -1 or +1 per wheel step)
      float delta_x = event.GetParameter<float> ("wheel_delta_x", 0.0f) * 40.0f;
      float delta_y = wheel_y * 40.0f;
      ScrollTo (m_scroll_x + delta_x, m_scroll_y + delta_y);
    }

    event.StopPropagation();
  }

  if (needs_redraw)
    RequestRedraw();
}

}  // namespace Fg
