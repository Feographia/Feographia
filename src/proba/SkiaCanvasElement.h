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

#ifndef SKIACANVASELEMENT_H
#define SKIACANVASELEMENT_H

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementInstancer.h>

#include <include/core/SkCanvas.h>

#include <functional>

namespace Fg
{

class SkiaCanvasElement : public Rml::Element
{
public:
  // Pass the active SkCanvas (already shifted to the element's (0,0) position)
  // and the dimensions of the area in pixels.
  using DrawCallback =
      std::function<void (SkCanvas *canvas, float width, float height)>;

  explicit SkiaCanvasElement (const Rml::String &tag_);

  void SetDrawCallback (DrawCallback cb);
  void RequestRedraw();

  void SetZoom (float zoom);
  float GetZoom() const { return m_zoom; }
  float GetTotalScale() const;

protected:
  void OnRender() override;

private:
  DrawCallback m_on_draw {};
  float m_zoom = 1.0f;
};

}  // namespace Fg

#endif  // SKIACANVASELEMENT_H
