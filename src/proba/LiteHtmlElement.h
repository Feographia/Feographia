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

#ifndef LITEHTMLELEMENT_H
#define LITEHTMLELEMENT_H

#include "Fg/PlatformLayer/LiteHtmlDocumentContainer.h"

#include <litehtml.h>

#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementInstancer.h>
#include <RmlUi/Core/EventListener.h>

#include <include/core/SkFontMgr.h>

#include <SDL3/SDL.h>

#include <memory>

namespace Fg
{

class LiteHtmlElement
    : public Rml::Element
    , public Rml::EventListener
{
public:
  LiteHtmlElement (
      const Rml::String &tag_,
      SDL_Window *window,
      sk_sp<SkFontMgr> font_mgr = nullptr);
  ~LiteHtmlElement() override;

  void ProcessEvent (Rml::Event &event) override;

  void SetHtml (
      const Rml::String &html_source, const Rml::String &base_url = "");
  void ScrollTo (float x, float y);

  void SetZoom (float zoom);
  float GetZoom() const;

  float
  GetScrollX() const
  {
    return m_scroll_x;
  }

  float
  GetScrollY() const
  {
    return m_scroll_y;
  }

  float
  GetContentWidth() const
  {
    return m_doc ? float (m_doc->width()) : 0.0f;
  }

  float
  GetContentHeight() const
  {
    return m_doc ? float (m_doc->height()) : 0.0f;
  }

protected:
  void OnResize() override;
  void OnRender() override;
  void ProcessDefaultAction (Rml::Event &event) override;
  bool GetIntrinsicDimensions (
      Rml::Vector2f &dimensions, float &ratio) override;

private:
  void ClampScroll();
  void RequestRedraw();

  std::unique_ptr<LiteHtmlDocumentContainer> m_container {};
  litehtml::document::ptr m_doc {};

  float m_scroll_x = 0.0f;
  float m_scroll_y = 0.0f;
  int m_last_render_width = -1;

  float m_last_dp_ratio = 0.0f;
  Rml::String m_html_source {};
  Rml::String m_base_url {};
};

// Custom ElementInstancer to pass SDL_Window* to element's constructor
class LiteHtmlElementInstancer : public Rml::ElementInstancer
{
public:
  explicit LiteHtmlElementInstancer (
      SDL_Window *window, sk_sp<SkFontMgr> font_mgr = nullptr)
      : m_window (window)
      , m_font_mgr (std::move (font_mgr))
  {
  }

  LiteHtmlElementInstancer (const LiteHtmlElementInstancer &) = delete;
  LiteHtmlElementInstancer &operator = (const LiteHtmlElementInstancer &) =
      delete;

  LiteHtmlElementInstancer (LiteHtmlElementInstancer &&) noexcept = default;
  LiteHtmlElementInstancer &operator = (LiteHtmlElementInstancer &&) noexcept =
      default;

  ~LiteHtmlElementInstancer() override = default;

  Rml::ElementPtr
  InstanceElement (
      Rml::Element * /*parent*/,
      const Rml::String &tag,
      const Rml::XMLAttributes & /*attributes*/) override
  {
    return Rml::ElementPtr (new LiteHtmlElement (tag, m_window, m_font_mgr));
  }

  void
  ReleaseElement (Rml::Element *element) override
  {
    delete element;
  }

private:
  SDL_Window *m_window = nullptr;
  sk_sp<SkFontMgr> m_font_mgr;
};

}  // namespace Fg

#endif  // LITEHTMLELEMENT_H
