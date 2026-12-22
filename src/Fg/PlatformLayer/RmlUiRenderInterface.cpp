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

#include "RmlUiRenderInterface.h"

#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/FileInterface.h>
#include <RmlUi/Core/Types.h>

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkData.h"
#include "include/core/SkImage.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkShader.h"
#include "include/core/SkSurface.h"
#include "include/core/SkVertices.h"

#include "modules/svg/include/SkSVGDOM.h"

#include <cmath>
#include <vector>

namespace Fg
{

static constexpr SkColorType COLOR_TYPE = SkColorType::kRGBA_8888_SkColorType;
static constexpr SkAlphaType ALPHA_TYPE = SkAlphaType::kPremul_SkAlphaType;
static constexpr SkColor BACKGROUND_COLOR = SK_ColorBLACK;

RmlUiRenderInterface::RmlUiRenderInterface()
    : RmlUiRenderInterface (nullptr)
{
}

RmlUiRenderInterface::RmlUiRenderInterface (SkCanvas *canvas)
    : m_canvas {canvas}
{
  m_batch_positions.reserve (4'096);
  m_batch_tex_coords.reserve (4'096);
  m_batch_colors.reserve (4'096);
  m_batch_indices.reserve (6'144);
}

SkCanvas *
RmlUiRenderInterface::getCanvas()
{
  return m_canvas;
}

void
RmlUiRenderInterface::setCanvas (SkCanvas *canvas)
{
  m_canvas = canvas;
}

void
RmlUiRenderInterface::BeginFrame()
{
  m_batch_indices.clear();
  m_batch_positions.clear();
  m_batch_tex_coords.clear();
  m_batch_colors.clear();
  m_batch_texture = 0;

  m_scissor_region_enabled = false;
  m_scissor_save_count = 0;
  m_has_transform = false;
  m_transform.setIdentity();

  if (! m_canvas)
    return;

  if (m_has_dirty_rect)
  {
    // Restrict all frame rendering to the dirty rectangle only!
    // Important: save() must be called BEFORE EnableScissorRegion,
    // so that the scissor operation applies on top of dirty_rect_
    m_dirty_save_count = m_canvas->save();
    m_canvas->clipRect (m_dirty_rect);

    // It will clear ONLY the inside of dirty_rect_!
    m_canvas->clear (BACKGROUND_COLOR);
  }
  else
    m_canvas->clear (BACKGROUND_COLOR);
}

void
RmlUiRenderInterface::EndFrame()
{
  FlushBatch();

  if (m_canvas)
  {
    if (m_scissor_save_count > 0)
    {
      m_canvas->restoreToCount (m_scissor_save_count);
      m_scissor_save_count = 0;
    }
    if (m_dirty_save_count > 0)
    {
      m_canvas->restoreToCount (m_dirty_save_count);
      m_dirty_save_count = 0;
    }
  }
}

Rml::CompiledGeometryHandle
RmlUiRenderInterface::CompileGeometry (
    Rml::Span<const Rml::Vertex> vertices, Rml::Span<const int> indices)
{
  const size_t vertex_count = vertices.size();
  const size_t index_count = indices.size();
  if (vertex_count == 0 || index_count == 0 || vertex_count > 65'535)
    return 0;

  auto *geom = new CompiledGeometryData();
  geom->positions.resize (vertex_count);
  geom->tex_coords.resize (vertex_count);
  geom->colors.resize (vertex_count);
  geom->indices.resize (index_count);

  for (size_t i = 0; i < vertex_count; ++i)
  {
    const Rml::Vertex &v = vertices[i];
    geom->positions[i] = SkPoint::Make (v.position.x, v.position.y);
    geom->tex_coords[i] = SkPoint::Make (v.tex_coord.x, v.tex_coord.y);
    const Rml::ColourbPremultiplied &c = v.colour;
    geom->colors[i] = SkColorSetARGB (c.alpha, c.red, c.green, c.blue);
  }

  for (size_t i = 0; i < index_count; ++i)
  {
    if (indices[i] < 0 || indices[i] >= static_cast<int> (vertex_count))
    {
      delete geom;
      return 0;
    }

    geom->indices[i] = static_cast<uint16_t> (indices[i]);
  }

  return reinterpret_cast<Rml::CompiledGeometryHandle> (geom);
}

void
RmlUiRenderInterface::RenderGeometry (
    Rml::CompiledGeometryHandle handle,
    Rml::Vector2f translation,
    Rml::TextureHandle texture)
{
  if (! handle || ! m_canvas)
    return;

  const auto *geom = reinterpret_cast<const CompiledGeometryData *> (handle);
  const size_t new_v_count = geom->positions.size();

  // If the texture has changed or the batch has reached the `uint16_t` limit,
  // we flush the current batch.
  if (! m_batch_indices.empty()
      && (m_batch_texture != texture
          || m_batch_positions.size() + new_v_count > 65'535))
    FlushBatch();

  m_batch_texture = texture;
  const uint16_t base_vertex = static_cast<uint16_t> (m_batch_positions.size());

  const SkScalar tx = std::round (translation.x);
  const SkScalar ty = std::round (translation.y);

  // Adding vertices with an offset
  const size_t old_v_size = m_batch_positions.size();
  m_batch_positions.resize (old_v_size + new_v_count);

  if (m_has_transform)
  {
    // We transform vertices on the CPU to avoid breaking the batch when
    // `m_transform` changes.
    SkMatrix mat2d = m_transform.asM33();
    mat2d.preTranslate (tx, ty);
    mat2d.mapPoints (
        {m_batch_positions.data() + old_v_size, new_v_count},
        {geom->positions.data(), new_v_count});
  }
  else
  {
    for (size_t i = 0; i < new_v_count; ++i)
    {
      m_batch_positions[old_v_size + i] = {
        geom->positions[i].fX + tx, geom->positions[i].fY + ty};
    }
  }

  m_batch_tex_coords.insert (
      m_batch_tex_coords.end(),
      geom->tex_coords.begin(),
      geom->tex_coords.end());
  m_batch_colors.insert (
      m_batch_colors.end(), geom->colors.begin(), geom->colors.end());

  const size_t old_i_size = m_batch_indices.size();
  m_batch_indices.resize (old_i_size + geom->indices.size());

  for (size_t i = 0; i < geom->indices.size(); ++i)
  {
    m_batch_indices[old_i_size + i] = base_vertex + geom->indices[i];
  }
}

void
RmlUiRenderInterface::ReleaseGeometry (Rml::CompiledGeometryHandle geometry)
{
  // Safely decrements the reference counter SkRefCnt; deletes the object
  // when the counter reaches 0.
  // SkSafeUnref(reinterpret_cast<SkVertices*>(geometry));
  delete reinterpret_cast<CompiledGeometryData *> (geometry);
}

// Set to byte packing, or the compiler will expand our struct, which means it
// won't read correctly from file.
#pragma pack(push, 1)

struct TGAHeader
{
  char idLength;
  char colourMapType;
  char dataType;
  short int colourMapOrigin;
  short int colourMapLength;
  char colourMapDepth;
  short int xOrigin;
  short int yOrigin;
  short int width;
  short int height;
  char bitsPerPixel;
  char imageDescriptor;
};

// Restore packing.
#pragma pack(pop)

static_assert (sizeof (TGAHeader) == 18);

// A helper function for wrapping any SkImage into an SkPaint with UV scaling
static Rml::TextureHandle
CreateTextureFromSkImage (sk_sp<SkImage> img, Rml::Vector2i *texture_dimensions)
{
  if (! img)
    return 0;

  const int width = img->width();
  const int height = img->height();

  if (texture_dimensions)
  {
    texture_dimensions->x = width;
    texture_dimensions->y = height;
  }

  SkMatrix uv_scale = SkMatrix::Scale (
      1.0f / static_cast<SkScalar> (width),
      1.0f / static_cast<SkScalar> (height));

  sk_sp<SkShader> shader = img->makeShader (
      SkTileMode::kRepeat,
      SkTileMode::kRepeat,
      SkSamplingOptions (SkFilterMode::kNearest),
      &uv_scale);

  auto *paint = new SkPaint {};
  paint->setShader (shader);
  return reinterpret_cast<Rml::TextureHandle> (paint);
}

Rml::TextureHandle
RmlUiRenderInterface::LoadTexture (
    Rml::Vector2i &texture_dimensions, const Rml::String &source)
{
  Rml::FileInterface *file_interface = Rml::GetFileInterface();
  Rml::FileHandle file_handle = file_interface->Open (source);
  if (! file_handle)
    return 0;

  file_interface->Seek (file_handle, 0, SEEK_END);
  const size_t buffer_size = file_interface->Tell (file_handle);
  file_interface->Seek (file_handle, 0, SEEK_SET);

  if (buffer_size == 0)
  {
    Rml::Log::Message (Rml::Log::LT_ERROR, "Texture file size is 0.");
    file_interface->Close (file_handle);
    return 0;
  }

  // Read the file directly into SkData, without any unnecessary intermediate buffers.
  sk_sp<SkData> encoded_data = SkData::MakeUninitialized (buffer_size);
  const size_t read_cnt = file_interface->Read (
      encoded_data->writable_data(), buffer_size, file_handle);
  file_interface->Close (file_handle);

  if (read_cnt < buffer_size)
    return 0;

  // Let's try decoding PNG, WebP, JPEG, GIF, and other formats using Skia.
  if (sk_sp<SkImage> lazy_img =
          SkImages::DeferredFromEncodedData (encoded_data))
  {
    // Forcefully decompress the compressed PNG into a pixel buffer
    // in RAM—just once, at load time!
    if (sk_sp<SkImage> raster_img = lazy_img->makeRasterImage (nullptr))
      return CreateTextureFromSkImage (
          std::move (raster_img), &texture_dimensions);

    return CreateTextureFromSkImage (std::move (lazy_img), &texture_dimensions);
  }

  if (encoded_data->size() < sizeof (TGAHeader))
  {
    Rml::Log::Message (Rml::Log::LT_ERROR, "TGA file is too small for header.");
    return 0;
  }

  const auto *header =
      reinterpret_cast<const TGAHeader *> (encoded_data->data());

  if (header->dataType != 2)
  {
    Rml::Log::Message (
        Rml::Log::LT_ERROR, "Only 24/32bit uncompressed TGAs are supported.");
    return 0;
  }

  const int color_mode = header->bitsPerPixel / 8;
  if (color_mode != 3 && color_mode != 4)
  {
    Rml::Log::Message (
        Rml::Log::LT_ERROR, "Only 24 and 32bit textures are supported.");
    return 0;
  }

  const int width = header->width;
  const int height = header->height;
  if (width <= 0 || height <= 0)
  {
    Rml::Log::Message (Rml::Log::LT_ERROR, "Invalid TGA dimensions.");
    return 0;
  }

  // We verify that the file contains a sufficient number of bytes,
  // accounting for idLength and the pixel data.
  const size_t data_offset =
      sizeof (TGAHeader) + static_cast<uint8_t> (header->idLength);
  const size_t pixel_bytes = static_cast<size_t> (width)
                           * static_cast<size_t> (height)
                           * static_cast<size_t> (color_mode);
  if (encoded_data->size() < data_offset + pixel_bytes)
  {
    Rml::Log::Message (Rml::Log::LT_ERROR, "TGA file is truncated.");
    return 0;
  }

  SkImageInfo skImgInfo =
      SkImageInfo::Make (width, height, COLOR_TYPE, ALPHA_TYPE);

  SkBitmap skBitmap;
  if (! skBitmap.tryAllocPixels (skImgInfo))
    return 0;

  using Rml::byte;
  byte *image_dest = reinterpret_cast<byte *> (skBitmap.getPixels());
  const byte *image_src =
      reinterpret_cast<const byte *> (encoded_data->data()) + data_offset;

  // Targa is BGR, swap to RGB, flip Y axis, and convert to premultiplied alpha.
  for (long y = 0; y < height; ++y)
  {
    long read_index = y * width * color_mode;
    size_t write_index = static_cast<size_t> (
        ((header->imageDescriptor & 32) != 0) ? read_index
                                              : (height - y - 1) * width * 4);

    for (long x = 0; x < width; ++x)
    {
      image_dest[write_index] = image_src[read_index + 2];
      image_dest[write_index + 1] = image_src[read_index + 1];
      image_dest[write_index + 2] = image_src[read_index];

      if (color_mode == 4)
      {
        const byte alpha = image_src[read_index + 3];

        for (size_t j = 0; j < 3; j++)
        {
          image_dest[write_index + j] =
              byte ((image_dest[write_index + j] * alpha) / 255);
        }

        image_dest[write_index + 3] = alpha;
      }
      else
        image_dest[write_index + 3] = 255;

      write_index += 4;
      read_index += color_mode;
    }
  }

  texture_dimensions.x = width;
  texture_dimensions.y = height;

  skBitmap.setImmutable();

  return CreateTextureFromSkImage (skBitmap.asImage(), &texture_dimensions);
}

Rml::TextureHandle
RmlUiRenderInterface::GenerateTexture (
    Rml::Span<const Rml::byte> source, Rml::Vector2i source_dimensions)
{
  Rml::Vector2i &sd = source_dimensions;
  RMLUI_ASSERT (source.data() && source.size() == size_t (sd.x * sd.y * 4));

  if (sk_sp<SkData> data = SkData::MakeWithCopy (source.data(), source.size()))
  {
    SkImageInfo info = SkImageInfo::Make (sd.x, sd.y, COLOR_TYPE, ALPHA_TYPE);

    if (sk_sp<SkImage> img = SkImages::RasterFromData (
            info, std::move (data), info.minRowBytes()))
      return CreateTextureFromSkImage (std::move (img), nullptr);
  }

  return 0;
}

void
RmlUiRenderInterface::ReleaseTexture (Rml::TextureHandle texture_handle)
{
  delete reinterpret_cast<SkPaint *> (texture_handle);
}

void
RmlUiRenderInterface::EnableScissorRegion (bool enable)
{
  if (enable == m_scissor_region_enabled)
    return;

  FlushBatch();

  m_scissor_region_enabled = enable;

  if (enable)
  {
    // Save the state before applying clipping, then enable clipRect.
    m_scissor_save_count = m_canvas->save();
    m_canvas->clipRect (m_rect_scissor);
  }
  else if (m_scissor_save_count > 0)
  {
    // Remove the clipRect entirely, restoring the canvas stack to its original state.
    m_canvas->restoreToCount (m_scissor_save_count);
    m_scissor_save_count = 0;
  }
}

void
RmlUiRenderInterface::SetScissorRegion (Rml::Rectanglei region)
{
  if (m_scissor_region_enabled)
  {
    FlushBatch();
  }

  m_rect_scissor = SkRect::MakeLTRB (
      static_cast<SkScalar> (region.Left()),
      static_cast<SkScalar> (region.Top()),
      static_cast<SkScalar> (region.Right()),
      static_cast<SkScalar> (region.Bottom()));

  if (m_scissor_region_enabled)
  {
    // Discard the old clipRect and apply a new one to avoid them overlapping.
    if (m_scissor_save_count > 0)
      m_canvas->restoreToCount (m_scissor_save_count);

    m_scissor_save_count = m_canvas->save();
    m_canvas->clipRect (m_rect_scissor);
  }
}

void
RmlUiRenderInterface::SetTransform (const Rml::Matrix4f *transform)
{
  if (! transform && ! m_has_transform)
    // There was no transformation, and there is none now — there is no need
    // to interrupt the batch.
    return;

  FlushBatch();

  if (transform)
  {
    // Rml::Matrix4f is stored in column-major order by default,
    // just like SkM44::ColMajor.
    m_transform = SkM44::ColMajor (transform->data());
    m_has_transform = true;
  }
  else
  {
    m_transform.setIdentity();
    m_has_transform = false;
  }
}

void
RmlUiRenderInterface::SetDirtyRect (const SkRect &rect)
{
  m_dirty_rect = rect;
  m_has_dirty_rect = true;
}

void
RmlUiRenderInterface::ClearDirtyRect()
{
  m_dirty_rect = SkRect::MakeEmpty();
  m_has_dirty_rect = false;
}

void
RmlUiRenderInterface::FlushBatch()
{
  if (m_batch_indices.empty() || ! m_canvas)
  {
    m_batch_positions.clear();
    m_batch_tex_coords.clear();
    m_batch_colors.clear();
    m_batch_indices.clear();
    m_batch_texture = 0;
    return;
  }

  const int v_count = static_cast<int> (m_batch_positions.size());
  const int i_count = static_cast<int> (m_batch_indices.size());

  // Assemble a single SkVertices for the entire accumulated batch.
  sk_sp<SkVertices> vertices = SkVertices::MakeCopy (
      SkVertices::kTriangles_VertexMode,
      v_count,
      m_batch_positions.data(),
      m_batch_tex_coords.data(),
      m_batch_colors.data(),
      i_count,
      m_batch_indices.data());

  if (vertices)
  {
    if (auto *skPaint = reinterpret_cast<SkPaint *> (m_batch_texture))
      m_canvas->drawVertices (vertices, SkBlendMode::kModulate, *skPaint);
    else
      m_canvas->drawVertices (vertices, SkBlendMode::kDst, SkPaint {});
  }

  m_batch_positions.clear();
  m_batch_tex_coords.clear();
  m_batch_colors.clear();
  m_batch_indices.clear();
  m_batch_texture = 0;
}

}  // namespace Fg
