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

#ifndef FGFONTENGINE_FALLBACKFONTRUNITERATOR_H
#define FGFONTENGINE_FALLBACKFONTRUNITERATOR_H

#include <include/core/SkFont.h>
#include <include/core/SkTypeface.h>

#include <modules/skshaper/include/SkShaper.h>

#include <span>
#include <type_traits>
#include <vector>

namespace Fg
{

/// Font iterator for SkShaper: automatically switches to a fallback font
/// when a glyph is missing
class FallbackFontRunIterator final : public SkShaper::FontRunIterator
{
public:
  template <typename TypefaceRange>
  FallbackFontRunIterator (
      const char *utf8,
      size_t utf8_bytes,
      const SkFont &primary,
      const TypefaceRange &fallbacks);

  FallbackFontRunIterator (const FallbackFontRunIterator &) = delete;
  FallbackFontRunIterator &operator = (const FallbackFontRunIterator &) =
      delete;

  FallbackFontRunIterator (FallbackFontRunIterator &&) noexcept = default;
  FallbackFontRunIterator &operator = (FallbackFontRunIterator &&) noexcept =
      default;

  ~FallbackFontRunIterator() override = default;

  void consume() override;

  size_t endOfCurrentRun() const override;

  bool atEnd() const override;

  const SkFont &currentFont() const override;

private:
  static constexpr size_t kMaxClusterMarks = 16;

  template <typename T>
  static sk_sp<SkTypeface> ExtractTypeface (const T &item);

  static bool IsCombiningOrExtend (SkUnichar cp);

  static const char *CollectClusterMarks (
      const char *ptr,
      const char *end,
      SkUnichar (&out_marks)[kMaxClusterMarks],
      size_t &out_count);

  static bool FontSupportsCluster (
      const SkFont &font, SkUnichar base_cp, std::span<const SkUnichar> marks);

  const SkFont *SelectFontForCodepoint (SkUnichar cp) const;

  const SkFont *SelectFontForCluster (
      SkUnichar base_cp, std::span<const SkUnichar> marks) const;

  static SkUnichar NextUtf8 (const char *&ptr, const char *end);

  const char *m_current;
  const char *m_end;
  const char *m_utf8_start;
  SkFont m_primary_font;
  std::vector<SkFont> m_fallback_fonts {};
  const SkFont *m_current_font = nullptr;
};

template <typename TypefaceRange>
FallbackFontRunIterator::FallbackFontRunIterator (
    const char *utf8,
    size_t utf8_bytes,
    const SkFont &primary,
    const TypefaceRange &fallbacks)
    : m_current (utf8)
    , m_end (utf8 + utf8_bytes)
    , m_utf8_start (utf8)
    , m_primary_font (primary)
{
  m_fallback_fonts.reserve (fallbacks.size());
  SkTypeface *primary_tf = primary.getTypeface();

  for (const auto &item : fallbacks)
  {
    sk_sp<SkTypeface> tf = ExtractTypeface (item);

    if (tf && tf.get() != primary_tf)
    {
      SkFont f = primary;
      f.setTypeface (std::move (tf));
      m_fallback_fonts.push_back (std::move (f));
    }
  }

  m_current_font = &m_primary_font;
}

template <typename T>
sk_sp<SkTypeface>
FallbackFontRunIterator::ExtractTypeface (const T &item)
{
  if constexpr (std::is_same_v<std::decay_t<T>, sk_sp<SkTypeface>>)
    return item;
  else if constexpr (std::is_pointer_v<std::decay_t<T>>)
    return sk_ref_sp (static_cast<SkTypeface *> (item));
  else
    // For integer-based handles such as Rml::SkiaTypeHandle (uintptr_t).
    return sk_ref_sp (reinterpret_cast<SkTypeface *> (item));
}

}  // namespace Fg

#endif  // FGFONTENGINE_FALLBACKFONTRUNITERATOR_H
