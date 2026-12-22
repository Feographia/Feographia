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

#ifndef PLATFORMLAYER_LITEHTMLDOCUMENTCONTAINER_H
#define PLATFORMLAYER_LITEHTMLDOCUMENTCONTAINER_H

#include <litehtml.h>

#include <include/core/SkCanvas.h>
#include <include/core/SkData.h>
#include <include/core/SkFont.h>
#include <include/core/SkFontMgr.h>
#include <include/core/SkImage.h>
#include <include/core/SkTextBlob.h>

#include <modules/skshaper/include/SkShaper.h>
#include <modules/skunicode/include/SkUnicode.h>

#include <SDL3/SDL.h>

#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Fg
{

class LiteHtmlDocumentContainer : public litehtml::document_container
{
public:
  LiteHtmlDocumentContainer (SDL_Window *window, sk_sp<SkFontMgr> font_mgr);
  ~LiteHtmlDocumentContainer() override;

  LiteHtmlDocumentContainer (const LiteHtmlDocumentContainer &) = delete;
  LiteHtmlDocumentContainer &operator = (const LiteHtmlDocumentContainer &) =
      delete;

  LiteHtmlDocumentContainer (LiteHtmlDocumentContainer &&) noexcept = default;
  LiteHtmlDocumentContainer &operator = (
      LiteHtmlDocumentContainer &&) noexcept = default;

  void begin_draw (SkCanvas *canvas);
  void end_draw();

  void
  set_scroll (float x, float y)
  {
    m_scroll_x = x;
    m_scroll_y = y;
  }

  void
  set_viewport_size (float w, float h)
  {
    m_viewport_w = w;
    m_viewport_h = h;
  }

  // --- Fonts and text ---
  litehtml::uint_ptr create_font (
      const litehtml::font_description &descr,
      const litehtml::document *doc,
      litehtml::font_metrics *fm) override;
  void delete_font (litehtml::uint_ptr hFont) override;
  litehtml::pixel_t text_width (
      const char *text, litehtml::uint_ptr hFont) override;
  void draw_text (
      litehtml::uint_ptr hdc,
      const char *text,
      litehtml::uint_ptr hFont,
      litehtml::web_color color,
      const litehtml::position &pos) override;
  litehtml::pixel_t pt_to_px (float pt) const override;
  litehtml::pixel_t get_default_font_size() const override;
  const char *get_default_font_name() const override;
  void transform_text (std::string &text, litehtml::text_transform tt) override;

  // --- Graphics, backgrounds, borders, and clipping ---
  void draw_list_marker (
      litehtml::uint_ptr hdc, const litehtml::list_marker &marker) override;
  void load_image (
      const char *src, const char *baseurl, bool redraw_on_ready) override;
  void get_image_size (
      const char *src, const char *baseurl, litehtml::size &sz) override;
  void draw_image (
      litehtml::uint_ptr hdc,
      const litehtml::background_layer &layer,
      const std::string &url,
      const std::string &base_url) override;
  void draw_solid_fill (
      litehtml::uint_ptr hdc,
      const litehtml::background_layer &layer,
      const litehtml::web_color &color) override;
  void draw_linear_gradient (
      litehtml::uint_ptr hdc,
      const litehtml::background_layer &layer,
      const litehtml::background_layer::linear_gradient &gradient) override;
  void draw_radial_gradient (
      litehtml::uint_ptr hdc,
      const litehtml::background_layer &layer,
      const litehtml::background_layer::radial_gradient &gradient) override;
  void draw_conic_gradient (
      litehtml::uint_ptr hdc,
      const litehtml::background_layer &layer,
      const litehtml::background_layer::conic_gradient &gradient) override;
  void draw_borders (
      litehtml::uint_ptr hdc,
      const litehtml::borders &borders,
      const litehtml::position &draw_pos,
      bool root) override;
  void set_clip (
      const litehtml::position &pos,
      const litehtml::border_radiuses &bdr_radius) override;
  void del_clip() override;
  void get_viewport (litehtml::position &viewport) const override;
  void get_media_features (litehtml::media_features &media) const override;
  void get_language (
      std::string &language, std::string &culture) const override;

  // --- Interacting with the window, links, and resources ---
  void set_caption (const char *caption) override;
  void set_base_url (const char *base_url) override;
  void link (
      const std::shared_ptr<litehtml::document> &doc,
      const litehtml::element::ptr &el) override;
  void on_anchor_click (
      const char *url, const litehtml::element::ptr &el) override;
  void set_cursor (const char *cursor) override;
  void import_css (
      std::string &text, const std::string &url, std::string &baseurl) override;
  litehtml::element::ptr create_element (
      const char *tag_name,
      const litehtml::string_map &attributes,
      const std::shared_ptr<litehtml::document> &doc) override;
  void on_mouse_event (
      const litehtml::element::ptr &el, litehtml::mouse_event event) override;

  void add_fallback_font (const std::string &path);
  void clear_image_cache();
  void clear_shape_cache();

protected:
  virtual sk_sp<SkData> fetch_data (const std::string &resolved_url);
  std::string resolve_url (const char *url, const char *baseurl) const;

private:
  struct FontHolder
  {
    SkFont font {};
    int decoration = litehtml::text_decoration_line_none;
    float decoration_thickness = 1.0f;
    litehtml::web_color decoration_color {};
  };

  struct ShapedTextEntry
  {
    sk_sp<SkTextBlob> blob {};
    float advance = 0.0f;
  };

  struct ShapeCacheKey
  {
    SkTypefaceID typeface_id = 0;
    float font_size = 0.0f;
    uint8_t font_flags = 0;  // bitmask: edging + subpixel + hinting
    std::string text;

    bool
    operator == (const ShapeCacheKey &o) const
    {
      return typeface_id == o.typeface_id && font_size == o.font_size
          && font_flags == o.font_flags && text == o.text;
    }
  };

  struct ShapeCacheKeyHash
  {
    size_t
    operator () (const ShapeCacheKey &k) const noexcept
    {
      auto hash_combine = [] (size_t &seed, size_t v)
      {
        seed ^= v + 0x9E'37'79'B9 + (seed << 6) + (seed >> 2);
      };
      size_t seed = std::hash<uint32_t> {}(k.typeface_id);
      hash_combine (seed, std::hash<float> {}(k.font_size));
      hash_combine (seed, std::hash<uint8_t> {}(k.font_flags));
      hash_combine (seed, std::hash<std::string> {}(k.text));
      return seed;
    }
  };

  using ShapeLruList = std::list<std::pair<ShapeCacheKey, ShapedTextEntry>>;
  using ShapeLruMap = std::
      unordered_map<ShapeCacheKey, ShapeLruList::iterator, ShapeCacheKeyHash>;

  const ShapedTextEntry &get_or_shape_text (
      const FontHolder *holder, const char *text);

  static SkColor to_sk_color (const litehtml::web_color &c);
  static SkColor4f to_sk_color4f (const litehtml::web_color &c);
  static SkRRect make_rrect (
      const litehtml::position &box, const litehtml::border_radiuses &r);
  static SkRect to_sk_rect (const litehtml::position &box);
  void fill_layer (
      SkCanvas *canvas,
      const litehtml::background_layer &layer,
      const SkPaint &paint);

  SDL_Window *m_window = nullptr;
  sk_sp<SkFontMgr> m_font_mgr;
  SkCanvas *m_active_canvas = nullptr;
  std::string m_base_url {};

  // std::string m_current_cursor_name;

  float m_scroll_x = 0.0f;
  float m_scroll_y = 0.0f;

  sk_sp<SkTypeface> m_default_typeface {};
  sk_sp<SkUnicode> m_unicode {};
  std::unique_ptr<SkShaper> m_shaper {};
  std::vector<sk_sp<SkTypeface>> m_fallback_typefaces {};

  static constexpr size_t k_MaxShapeCacheSize = 4'096;
  ShapeLruList m_shape_lru_list {};
  ShapeLruMap m_shape_cache {};

  SkPaint m_text_paint {};
  SkPaint m_deco_paint {};

  struct CachedImage
  {
    sk_sp<SkImage> image {};
    int width = 0;
    int height = 0;
  };

  std::unordered_map<std::string, CachedImage> m_images {};

  enum class CursorType
  {
    Default,
    Pointer,
    Text,
    Wait,
    Progress,
    Crosshair,
    Move,
    NotAllowed,
    EwResize,
    NsResize,
    NwseResize,
    NeswResize,
    Count
  };

  SDL_Cursor *m_cursors[static_cast<size_t> (CursorType::Count)] = {};
  CursorType m_current_cursor = CursorType::Default;

  float m_viewport_w = 0.0f;
  float m_viewport_h = 0.0f;

public:
  void set_zoom (float zoom);

  float
  get_zoom() const
  {
    return m_zoom;
  }

private:
  float m_zoom = 1.0f;
};

}  // namespace Fg

#endif  // PLATFORMLAYER_LITEHTMLDOCUMENTCONTAINER_H
