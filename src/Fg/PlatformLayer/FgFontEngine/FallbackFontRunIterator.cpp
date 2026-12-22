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

#include "FallbackFontRunIterator.h"

#include <unicode/uchar.h>

#include <cstdint>

namespace Fg
{

void
FallbackFontRunIterator::consume()
{
  if (m_current >= m_end)
    return;

  const char *first_next = m_current;
  SkUnichar first_cp = NextUtf8 (first_next, m_end);

  if (first_cp <= 0x20)
  {
    m_current_font = &m_primary_font;
    m_current = first_next;

    while (m_current < m_end)
    {
      const char *next_ptr = m_current;
      SkUnichar cp = NextUtf8 (next_ptr, m_end);

      if (cp <= 0x20)
        m_current = next_ptr;
      else
        break;
    }

    return;
  }

  SkUnichar marks_buf[kMaxClusterMarks];
  size_t marks_count = 0;
  const char *cluster_end =
      CollectClusterMarks (first_next, m_end, marks_buf, marks_count);

  const SkFont *chosen =
      SelectFontForCluster (first_cp, {marks_buf, marks_count});
  m_current_font = chosen;
  m_current = cluster_end;

  while (m_current < m_end)
  {
    const char *next_ptr = m_current;
    SkUnichar cp = NextUtf8 (next_ptr, m_end);

    if (cp <= 0x20)
    {
      if (chosen == &m_primary_font)
        m_current = next_ptr;
      else
        break;
    }
    else
    {
      size_t next_marks_count = 0;
      const char *next_cluster_end =
          CollectClusterMarks (next_ptr, m_end, marks_buf, next_marks_count);

      if (SelectFontForCluster (cp, {marks_buf, next_marks_count}) == chosen)
        m_current = next_cluster_end;
      else
        break;
    }
  }
}

size_t
FallbackFontRunIterator::endOfCurrentRun() const
{
  return static_cast<size_t> (m_current - m_utf8_start);
}

bool
FallbackFontRunIterator::atEnd() const
{
  return m_current >= m_end;
}

const SkFont &
FallbackFontRunIterator::currentFont() const
{
  return *m_current_font;
}

bool
FallbackFontRunIterator::IsCombiningOrExtend (SkUnichar cp)
{
  if (u_hasBinaryProperty (cp, UCHAR_GRAPHEME_EXTEND))
    return true;

  int8_t cat = u_charType (cp);
  return (cat == U_COMBINING_SPACING_MARK);
}

const char *
FallbackFontRunIterator::CollectClusterMarks (
    const char *ptr,
    const char *end,
    SkUnichar (&out_marks)[kMaxClusterMarks],
    size_t &out_count)
{
  out_count = 0;
  while (ptr < end)
  {
    const char *probe = ptr;
    SkUnichar cp = NextUtf8 (probe, end);

    if (! IsCombiningOrExtend (cp))
      break;

    if (out_count < kMaxClusterMarks)
      out_marks[out_count++] = cp;

    ptr = probe;
  }

  return ptr;
}

bool
FallbackFontRunIterator::FontSupportsCluster (
    const SkFont &font, SkUnichar base_cp, std::span<const SkUnichar> marks)
{
  if (font.unicharToGlyph (base_cp) == 0)
    return false;

  for (SkUnichar mark : marks)
  {
    if (font.unicharToGlyph (mark) == 0)
      return false;
  }

  return true;
}

const SkFont *
FallbackFontRunIterator::SelectFontForCodepoint (SkUnichar cp) const
{
  if (m_primary_font.unicharToGlyph (cp) != 0)
    return &m_primary_font;

  for (const SkFont &fb : m_fallback_fonts)
  {
    if (fb.unicharToGlyph (cp) != 0)
      return &fb;
  }

  return &m_primary_font;
}

const SkFont *
FallbackFontRunIterator::SelectFontForCluster (
    SkUnichar base_cp, std::span<const SkUnichar> marks) const
{
  if (marks.empty())
    return SelectFontForCodepoint (base_cp);

  if (FontSupportsCluster (m_primary_font, base_cp, marks))
    return &m_primary_font;

  for (const SkFont &fb : m_fallback_fonts)
  {
    if (FontSupportsCluster (fb, base_cp, marks))
      return &fb;
  }

  return SelectFontForCodepoint (base_cp);
}

SkUnichar
FallbackFontRunIterator::NextUtf8 (const char *&ptr, const char *end)
{
  const uint8_t c0 = static_cast<uint8_t> (*ptr++);
  if (c0 < 0x80)
    return c0;

  if ((c0 & 0xE0) == 0xC0 && ptr < end)
    return ((c0 & 0x1F) << 6) | (static_cast<uint8_t> (*ptr++) & 0x3F);

  if ((c0 & 0xF0) == 0xE0 && ptr + 1 < end)
  {
    uint8_t c1 = static_cast<uint8_t> (*ptr++);
    uint8_t c2 = static_cast<uint8_t> (*ptr++);

    return ((c0 & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
  }

  if ((c0 & 0xF8) == 0xF0 && ptr + 2 < end)
  {
    uint8_t c1 = static_cast<uint8_t> (*ptr++);
    uint8_t c2 = static_cast<uint8_t> (*ptr++);
    uint8_t c3 = static_cast<uint8_t> (*ptr++);

    return ((c0 & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6)
         | (c3 & 0x3F);
  }

  return 0xFF'FD;
}

}  // namespace Fg
