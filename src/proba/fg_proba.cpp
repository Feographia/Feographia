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
#include "SkiaCanvasElement.h"

#include "Fg/PlatformLayer/RmlUiFontEngineInterface.h"
#include "Fg/PlatformLayer/RmlUiRenderInterface.h"
#include "Fg/PlatformLayer/RmlUiSystemInterface.h"

#include <RmlUi/Core.h>
#include <RmlUi/Core/Element.h>
#include <RmlUi/Core/ElementDocument.h>
#include <RmlUi/Core/ElementInstancer.h>
#include <RmlUi/Core/EventListener.h>
#include <RmlUi/Core/Factory.h>

#include <include/codec/SkCodec.h>
#include <include/codec/SkJpegDecoder.h>
#include <include/codec/SkPngDecoder.h>
#include <include/codec/SkWebpDecoder.h>

#include <include/core/SkBitmap.h>
#include <include/core/SkCanvas.h>
#include <include/core/SkColorSpace.h>
#include <include/core/SkData.h>
#include <include/core/SkFont.h>
#include <include/core/SkFontMgr.h>
#include <include/core/SkImage.h>
#include <include/core/SkPaint.h>
#include <include/core/SkPixmap.h>
#include <include/core/SkRRect.h>
#include <include/core/SkSpan.h>
#include <include/core/SkStream.h>
#include <include/core/SkSurface.h>
#include <include/core/SkTypeface.h>

#include <include/encode/SkPngEncoder.h>

#include <include/ports/SkFontMgr_data.h>
#include <include/ports/SkFontMgr_empty.h>

#include <modules/skshaper/include/SkShaper.h>
#include <modules/skunicode/include/SkUnicode_icu.h>

#define SDL_MAIN_USE_CALLBACKS 1
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <expected>
#include <memory>
#include <string>
#include <vector>


#if defined(_WIN32) || defined(WIN32)
const char PATH_SEPARATOR = '\\';
#else
const char PATH_SEPARATOR = '/';
#endif


static bool g_test = false;

struct ImageDiffResult
{
  bool passed = false;
  int diff_pixels = 0;
  int max_channel_diff = 0;
  double diff_ratio = 0.0;
};

static ImageDiffResult CompareImageWithReference (
    const sk_sp<SkImage> &actual_image,
    const std::string &reference_png_path,
    int max_channel_tolerance,
    double max_diff_ratio,
    const std::string &diff_output_path);


static bool DataSourceInitialise (Rml::Context *context);

static SkIRect GetDocumentBounds (
    Rml::ElementDocument *doc, int max_w, int max_h, float dp_ratio);

// == Start import of code from Samples/shell/src/Shell.cpp ==

static void
LoadFonts (std::string resourceDir)
{
  const Rml::String directory =
      resourceDir + "assets" + PATH_SEPARATOR + "fonts" + PATH_SEPARATOR;

  struct FontFace
  {
    const char *filename;
    bool fallback_face;
  };

  FontFace font_faces[] = {
    {"LatoLatin-Regular.ttf",    false},
    {"LatoLatin-Italic.ttf",     false},
    {"LatoLatin-Bold.ttf",       false},
    {"LatoLatin-BoldItalic.ttf", false},
    {"NotoEmoji-Regular.ttf",    true },
  };

  for (const FontFace &face : font_faces)
  {
    Rml::LoadFontFace (directory + face.filename, face.fallback_face);
  }
}

// == End import of code from Samples/shell/src/Shell.cpp ==


// == Start import of code from Samples/basic/tree_view/src/FileBrowser.cpp ==

struct File
{
  File (bool directory, int depth, Rml::String name)
      : m_visible (depth == 0)
      , m_directory (directory)
      , m_collapsed (true)
      , m_depth (depth)
      , m_name (std::move (name))
  {
  }

  bool m_visible;
  bool m_directory;
  bool m_collapsed;
  int m_depth;
  Rml::String m_name;
};

static Rml::Vector<File> files;

static void
ToggleExpand (
    Rml::DataModelHandle handle,
    Rml::Event & /*ev*/,
    const Rml::VariantList &parameters)
{
  if (parameters.empty())
    return;

  // The index of the file/directory being toggled is passed
  // in as the first parameter.
  const size_t toggle_index = parameters[0].Get<size_t>();
  if (toggle_index >= files.size())
    return;

  File &toggle_file = files[toggle_index];

  const bool collapsing = ! toggle_file.m_collapsed;
  const int depth = toggle_file.m_depth;

  toggle_file.m_collapsed = collapsing;

  // Loop through all descendent entries.
  for (
      size_t i = toggle_index + 1; i < files.size() && files[i].m_depth > depth;
      i++)
  {
    // Hide all items if we are collapsing. If instead we are expanding, make all direct children visible.
    files[i].m_visible = ! collapsing && (files[i].m_depth == depth + 1);
    files[i].m_collapsed = true;
  }

  handle.DirtyVariable ("files");
}

// == End import of code from Samples/basic/tree_view/src/FileBrowser.cpp ==


// Idea: pass a raw pointer to SDL_AppState_Handle in order
// to preserve unique_ptr and Deleter.
// struct SDL_AppState_Handle
// {
//   std::unique_ptr<Fg_AppState, Deleter> ptr;
// };
// typedef struct SDL_AppState_Handle SDL_AppState_Handle;

enum class Fg_AppError
{
  ERROR_SDL_CreateWindowAndRenderer,
  ERROR_SDL_CreateSurface,
  ERROR_SDL_CreateTexture,
  ERROR_SkSurfaces_WrapPixels,
  ERROR_Rml_Initialise,
  ERROR_Rml_CreateContext,
  ERROR_Rml_DataSourceInitialise,
  ERROR_Rml_LoadDocument,
};

class Fg_AppState
{
  struct Pk
  {
    explicit Pk() = default;
  };

public:
  Fg_AppState (Pk, const char *title, int width, int height);

  Fg_AppState (const Fg_AppState &) = delete;
  Fg_AppState (Fg_AppState &&) noexcept = delete;
  Fg_AppState &operator = (const Fg_AppState &) = delete;
  Fg_AppState &operator = (Fg_AppState &&) noexcept = delete;

  int width();
  int height();

  // SkCanvas* getCanvas();

  static std::expected<Fg_AppState *, Fg_AppError> create (
      const char *title, int width, int height);

private:
  // TODO: remove public
public:
  std::unique_ptr<SDL_Window, decltype (&SDL_DestroyWindow)> m_sdlWindow {
    nullptr, &SDL_DestroyWindow};
  std::unique_ptr<SDL_Renderer, decltype (&SDL_DestroyRenderer)> m_sdlRenderer {
    nullptr, &SDL_DestroyRenderer};
  std::unique_ptr<SDL_Surface, decltype (&SDL_DestroySurface)> m_sdlSurface {
    nullptr, &SDL_DestroySurface};
  std::unique_ptr<SDL_Texture, decltype (&SDL_DestroyTexture)> m_sdlTexture {
    nullptr, &SDL_DestroyTexture};

  sk_sp<SkSurface> m_skSurface {};

  Fg::RmlUiSystemInterface m_RmlSystemInterface {};
  Fg::RmlUiFontEngineInterface m_RmlFontEngineInterface {};
  Fg::RmlUiRenderInterface m_RmlRenderInterface {};

  Rml::ElementDocument *m_RmlDocument = nullptr;
  Rml::Context *m_RmlContext = nullptr;

  std::unique_ptr<Fg::LiteHtmlElementInstancer> m_liteHtmlInstancer {};
  Rml::ElementInstancerGeneric<Fg::SkiaCanvasElement> m_skiaCanvasInstancer {};

  bool m_fullRedrawNeeded = true;
  bool m_needsPresent = true;

  const char *m_title;
  int m_width = 800;
  int m_height = 600;
};

Fg_AppState::Fg_AppState (Pk, const char *title, int width, int height)
    : m_title {title}
    , m_width {width}
    , m_height {height}
{
}

int
Fg_AppState::width()
{
  return m_width;
}

int
Fg_AppState::height()
{
  return m_height;
}

// SkCanvas*
// Fg_AppState::getCanvas()
// {
//   // TODO: assert(m_skSurface);
//   return m_skSurface->getCanvas();
// }

std::expected<Fg_AppState *, Fg_AppError>
Fg_AppState::create (const char *title, int width = 800, int height = 800)
{
  using enum Fg_AppError;


  // -------- SDL3 --------

  float dp_ratio = 1.0f;
  if (SDL_DisplayID display_id = SDL_GetPrimaryDisplay())
  {
    float scale = SDL_GetDisplayContentScale (display_id);
    if (scale > 0.0f)
    {
      dp_ratio = scale;
      width = static_cast<int> (static_cast<float> (width) * dp_ratio);
      height = static_cast<int> (static_cast<float> (height) * dp_ratio);
    }
  }

  auto appSt = std::make_unique<Fg_AppState> (Pk {}, title, width, height);

  // Add the SDL_WINDOW_HIGH_PIXEL_DENSITY flag
  if (! SDL_CreateWindowAndRenderer (
          appSt->m_title,
          appSt->m_width,
          appSt->m_height,
          SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY,
          std::out_ptr (appSt->m_sdlWindow),
          std::out_ptr (appSt->m_sdlRenderer)))
    return std::unexpected (ERROR_SDL_CreateWindowAndRenderer);

  SDL_SetRenderVSync (appSt->m_sdlRenderer.get(), 1);

  // Get the actual physical pixels and the display scale
  SDL_GetWindowSizeInPixels (
      appSt->m_sdlWindow.get(), &appSt->m_width, &appSt->m_height);

  appSt->m_sdlSurface.reset (SDL_CreateSurface (
      appSt->m_width, appSt->m_height, SDL_PIXELFORMAT_RGBA32));
  if (! appSt->m_sdlSurface)
    return std::unexpected (ERROR_SDL_CreateSurface);

  appSt->m_sdlTexture.reset (SDL_CreateTexture (
      appSt->m_sdlRenderer.get(),
      SDL_PIXELFORMAT_RGBA32,
      SDL_TEXTUREACCESS_STREAMING,
      appSt->m_width,
      appSt->m_height));
  if (! appSt->m_sdlTexture)
    return std::unexpected (ERROR_SDL_CreateTexture);

  // Disable unnecessary blending when rendering in full-screen mode
  // if the background is opaque.
  SDL_SetTextureBlendMode (appSt->m_sdlTexture.get(), SDL_BLENDMODE_NONE);


  // -------- Skia --------

  // Call once at application startup, before RmlUi initialization.
  SkCodecs::Register (SkPngDecoder::Decoder());
  SkCodecs::Register (SkJpegDecoder::Decoder());
  SkCodecs::Register (SkWebpDecoder::Decoder());

  SkImageInfo skImageInfo = SkImageInfo::Make (
      appSt->m_width,
      appSt->m_height,
      kRGBA_8888_SkColorType,
      kPremul_SkAlphaType);
  appSt->m_skSurface = SkSurfaces::WrapPixels (
      skImageInfo,
      appSt->m_sdlSurface->pixels,
      static_cast<size_t> (appSt->m_sdlSurface->pitch));

  if (! appSt->m_skSurface)
    return std::unexpected (ERROR_SkSurfaces_WrapPixels);


  // -------- RmlUi --------

  // Install the custom interfaces constructed by the backend before
  // initializing RmlUi.
  Rml::SetSystemInterface (&appSt->m_RmlSystemInterface);
  Rml::SetFontEngineInterface (&appSt->m_RmlFontEngineInterface);
  Rml::SetRenderInterface (&appSt->m_RmlRenderInterface);

  appSt->m_RmlRenderInterface.setCanvas (appSt->m_skSurface->getCanvas());

  // RmlUi initialisation.
  if (! Rml::Initialise())
    return std::unexpected (ERROR_Rml_Initialise);

  // Ensures that Rml::Shutdown() is called if create() returns
  // std::unexpected (see below).
  struct RmlGuard
  {
    bool active = true;

    ~RmlGuard()
    {
      if (active)
        Rml::Shutdown();
    }
  } rml_guard;

  // Create the main RmlUi context.
  // appSt->m_RmlContext = Rml::CreateContext("main", Rml::Vector2i(appSt->m_width, appSt->m_height));
  // if(!appSt->m_RmlContext) {
  //   // TODO: Rml::Shutdown() to dtor.
  //   Rml::Shutdown();
  //   return std::unexpected(ERROR_Rml_CreateContext);
  // }

  appSt->m_RmlContext = Rml::CreateContext (
      "main", Rml::Vector2i (appSt->m_width, appSt->m_height));
  if (appSt->m_RmlContext)
  {
    appSt->m_RmlContext->SetDensityIndependentPixelRatio (
        dp_ratio > 0.0f ? dp_ratio : 1.0f);
    // appSt->m_RmlContext->SetDensityIndependentPixelRatio(1.0f);
  }

  appSt->m_RmlSystemInterface.SetWindow (appSt->m_sdlWindow.get());


  // TODO: for HiDPI get dp_ratio from SDL.
  // appState->m_RmlContext->SetDensityIndependentPixelRatio(dp_ratio);

  // // In SDL3: float scale = SDL_GetWindowDisplayScale(window);
  // float dp_ratio = SDL_GetWindowDisplayScale(window);

  // // 1. Recreate the SkSurface for physical pixels (pixel_w x pixel_h)
  // // ...

  // // 2. Updating RmlUi
  // rml_context->SetDimensions(Rml::Vector2i(pixel_w, pixel_h));
  // rml_context->SetDensityIndependentPixelRatio(dp_ratio);


  // -------- Test app --------

  // Fonts should be loaded before any documents are loaded.
  std::string resourceDir;
  LoadFonts (resourceDir);

  // Create the file data source and formatter.
  // const Rml::String root = PlatformExtensions::FindSamplesRoot();
  // ASSERT_TRUE(FileBrowser::Initialise(rmlContext, root));
  if (! DataSourceInitialise (appSt->m_RmlContext))
    return std::unexpected (ERROR_Rml_DataSourceInitialise);

  Rml::Factory::RegisterElementInstancer (
      "skia_canvas", &appSt->m_skiaCanvasInstancer);


  std::vector<sk_sp<SkData>> font_data;
  const char *paths[] = {
    "assets/fonts/LatoLatin-Regular.ttf",
    "assets/fonts/LatoLatin-Italic.ttf",
    "assets/fonts/LatoLatin-Bold.ttf",
    "assets/fonts/LatoLatin-BoldItalic.ttf",
    "assets/fonts/NotoEmoji-Regular.ttf"};

  for (const char *path : paths)
  {
    if (auto data = SkData::MakeFromFileName (path))
      font_data.push_back (std::move (data));
  }

  sk_sp<SkFontMgr> font_mgr_2 = SkFontMgr_New_Custom_Data (SkSpan (font_data));


  appSt->m_liteHtmlInstancer = std::make_unique<Fg::LiteHtmlElementInstancer> (
      appSt->m_sdlWindow.get(), font_mgr_2);
  Rml::Factory::RegisterElementInstancer (
      "litehtml", appSt->m_liteHtmlInstancer.get());

  // Load the demo document.
  const Rml::String documentPath = "assets/tree_view.rml";

  if ((appSt->m_RmlDocument = appSt->m_RmlContext->LoadDocument (documentPath)))
  {
    appSt->m_RmlDocument->GetElementById ("title")->SetInnerRML (
        appSt->m_RmlDocument->GetTitle());

    // Show the demo document.
    appSt->m_RmlDocument->Show();
  }
  else
    return std::unexpected (ERROR_Rml_LoadDocument);

  if (auto *skia_el = dynamic_cast<Fg::SkiaCanvasElement *> (
          appSt->m_RmlDocument->GetElementById ("my_canvas")))
  {
    skia_el->SetDrawCallback (
        [] (SkCanvas *canvas, float w, float h)
        {
          {
            canvas->drawColor (SkColorSetARGB (255, 245, 247, 250));

            SkPaint paint;
            paint.setAntiAlias (true);
            paint.setStyle (SkPaint::kStroke_Style);
            paint.setStrokeWidth (10.0f);
            paint.setColor (SkColorSetRGB (0, 255, 128));

            canvas->drawCircle (
                w * 0.25f, h * 0.5f, std::min (w, h) * 0.3f, paint);

            paint.setStyle (SkPaint::kStroke_Style);
            paint.setStrokeWidth (6.0f);
            paint.setColor (SkColorSetRGB (255, 196, 128));

            canvas->drawRoundRect (
                SkRect::MakeXYWH (w * 0.5f, h * 0.2f, w * 0.4f, h * 0.6f),
                12.0f,
                12.0f,
                paint);

            sk_sp<SkFontMgr> font_mgr = SkFontMgr_New_Custom_Empty();
            sk_sp<SkTypeface> typeface =
                font_mgr->makeFromFile ("assets/fonts/LatoLatin-Regular.ttf");

            SkFont font (typeface, 20.0f);
            font.setEdging (SkFont::Edging::kAntiAlias);
            font.setSubpixel (true);
            font.setLinearMetrics (true);
            font.setHinting (
                font.getSize() <= 16 ? SkFontHinting::kSlight
                                     : SkFontHinting::kNone);

            SkPaint text_paint;
            text_paint.setAntiAlias (true);
            text_paint.setColor (SkColorSetRGB (0, 128, 0));

            canvas->drawString (
                "Skia inside RmlUi", w - 170.0f, h - 16.0f, font, text_paint);
          }


          {
            std::string resDir;

            // canvas->drawColor(SK_ColorWHITE);

            SkPaint paint;
            paint.setStyle (SkPaint::kFill_Style);
            paint.setAntiAlias (true);
            paint.setStrokeWidth (4);
            paint.setColor (0xFF'42'85'F4);

            SkRect rect = SkRect::MakeXYWH (5, 5, 50, 80);
            canvas->drawRect (rect, paint);

            SkRRect oval;
            oval.setOval (rect);
            oval.offset (20, 40);
            paint.setColor (0xFF'DB'44'37);
            canvas->drawRRect (oval, paint);

            paint.setColor (0xFF'0F'9D'58);
            canvas->drawCircle (90, 25, 12, paint);

            rect.offset (40, 25);
            paint.setColor (0xFF'F4'B4'00);
            paint.setStyle (SkPaint::kStroke_Style);
            canvas->drawRoundRect (rect, 5, 5, paint);


            // Text samples

            struct SampleData
            {
              std::string lang;
              std::string font;
              std::string text;
            };

            std::vector<SampleData> samples = {
              // "Christmas is celebrated in a French garden" (french)
              // "Noël se fête dans un jardin à la française"
              {"french",  "Tinos-Regular.ttf", "Noël fête à française"  },
              // Ligatures (french)
              //{"french", "Tinos-Regular.ttf", "fffffi. VAV."},
              // "The storm covers the sky with mist" (russian)
              {"russian", "Tinos-Regular.ttf", "Бу́ря мгло́ю не́бо кро́ет"  },
              // "When I went to the library" (arabic)
              {"arabic",  "amiri-regular.ttf", "عندما ذهبت إلى المكتبة" },
              // "boys are reading this book" (hindi)
              {"hindi",   "Sanskrit2003.ttf",  "लड़के इस किताब को पड़ रहे हैं"},
              // "This is my home" (chinese)
              {"chinese", "fireflysung.ttf",   "這是我的家"             }
            };

            SkScalar fontSize = 26;
            SkScalar lineHight = fontSize + 12;
            SkScalar margin = 10;

            paint.setColor (0xFF'00'00'00);
            paint.setStyle (SkPaint::kFill_Style);

            sk_sp<SkUnicode> unicode = SkUnicodes::ICU::Make();
            // ASSERT_TRUE(unicode)
            //   << "Check if file 'icudtl.dat' exists in the folder with exe-file of test.";

            SkScalar yLine = 0;

            for (const auto &sample : samples)
            {
              std::string fontFile =
                  resDir + "assets/fonts" + PATH_SEPARATOR + sample.font;
              sk_sp<SkData> fontData =
                  SkData::MakeFromFileName (fontFile.c_str());
              sk_sp<SkData> fontDataSources[] = {fontData};

              sk_sp<SkFontMgr> fontMgr =
                  SkFontMgr_New_Custom_Data (SkSpan (fontDataSources, 1));

              // sk_sp<SkTypeface> typeface = fontMgr->matchFamilyStyle("Roboto", SkFontStyle::Normal());
              // sk_sp<SkTypeface> typeface = fontMgr->makeFromFile(fontFile.c_str());
              sk_sp<SkTypeface> typeface = fontMgr->makeFromData (fontData);

              std::unique_ptr<SkShaper> shaper = SkShaper::Make (fontMgr);
              //SkShaper::PurgeCaches();  // NOTE: usefull in loop?

              SkFont srcFont {typeface};
              srcFont.setSize (fontSize);
              srcFont.setEdging (SkFont::Edging::kAntiAlias);
              srcFont.setSubpixel (true);
              srcFont.setLinearMetrics (true);
              srcFont.setHinting (
                  fontSize <= 16 ? SkFontHinting::kSlight
                                 : SkFontHinting::kNone);

              size_t len = strlen (sample.text.c_str());

              std::unique_ptr<SkShaper::LanguageRunIterator> language (
                  SkShaper::MakeStdLanguageRunIterator (
                      sample.text.c_str(), len));
              // ASSERT_TRUE(language);

              std::unique_ptr<SkShaper::FontRunIterator> fontRunIt (
                  SkShaper::MakeFontMgrRunIterator (
                      sample.text.c_str(),
                      len,
                      srcFont,
                      fontMgr,
                      "FontFamilie",
                      SkFontStyle::Normal(),
                      &*language));
              // ASSERT_TRUE(fontRunIt);

              std::unique_ptr<SkShaper::BiDiRunIterator> bidi (
                  SkShaper::MakeBiDiRunIterator (
                      sample.text.c_str(), len, 0xFE));
              // ASSERT_TRUE(bidi);

              SkFourByteTag undeterminedScript =
                  SkSetFourByteTag ('Z', 'y', 'y', 'y');
              std::unique_ptr<SkShaper::ScriptRunIterator> script (
                  SkShaper::MakeScriptRunIterator (
                      sample.text.c_str(), len, undeterminedScript));
              // ASSERT_TRUE(script);

              SkTextBlobBuilderRunHandler builder (
                  sample.text.c_str(), {margin, margin});

              shaper->shape (
                  sample.text.c_str(),
                  len,
                  *fontRunIt,
                  *bidi,
                  *script,
                  *language,
                  2'000,
                  &builder);

              if (sample.lang == "chinese")
                yLine += 20;

              canvas->drawTextBlob (builder.makeBlob(), 120, yLine, paint);
              yLine += lineHight;
            }
          }
        });
  }

  if (auto *html_el = dynamic_cast<Fg::LiteHtmlElement *> (
          appSt->m_RmlDocument->GetElementById ("html_view")))
  {
    html_el->SetHtml (R"(
<html>

<head>
    <style>
        html {
            /* The base size is specified in pt — pt_to_px() will recalculate
               it, taking the dp_ratio into account. */
            font-size: 12pt;
        }
        body {
            font-family: LatoLatin, sans-serif;
            padding: 1.5rem;
            margin: 0;
            background: #f4f6f8;
            color: #222;
        }
        .intro {
            background: #fff;
            padding: 0.75rem;
            margin-bottom: 1rem;
        }
        .card {
            background: #fff;
            border-radius: 0.75rem;
            padding: 1.25rem;
            border: 0.25rem double #ccc;
        }
        a {
            color: #0066cc;
        }
    </style>
</head>

<body>
    <div class="intro">
        <h2 style="color: #8b0000; margin-top: 0;">litehtml + Skia</h2>
        <p>Test text, <i>text</i>, <b>text</b>, and <b><i>text</i></b>.</p>
    </div>

    <div class="card">
        <h1>litehtml + Skia + SDL3 Callbacks</h1>
        <p>Operation via SDL_MAIN_USE_CALLBACKS, with support for High-DPI,
           double RRect, and an LRU cache.</p>
        <a href="https://github.com">Repository litehtml</a>
    </div>
</body>

</html>
        )");
  }

  // Initialization was successful; now Shutdown will trigger SDL_AppQuit
  rml_guard.active = false;
  return appSt.release();
}

SDL_AppResult
SDL_AppInit (void **appstate, int argc, char *argv[])
{
  for (int i = 0; i < argc; ++i)
  {
    if (strcmp (argv[i], "my_tests") == 0)
    {
      g_test = true;
      break;
    }
  }

  if (g_test)
    SDL_SetHint (SDL_HINT_VIDEO_DRIVER, "dummy");

  if (! SDL_Init (SDL_INIT_VIDEO))
  {
    SDL_Log ("SDL3 initialization error: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  std::expected<Fg_AppState *, Fg_AppError> appSt =
      Fg_AppState::create ("TestApp");

  if (appSt)
    *appstate = *appSt;
  else
  {
    using enum Fg_AppError;

    *appstate = nullptr;

    if (appSt.error() == ERROR_SDL_CreateWindowAndRenderer)
      SDL_Log ("Error creating window/renderer: %s", SDL_GetError());
    else if (appSt.error() == ERROR_SDL_CreateSurface)
      SDL_Log ("Failed to allocate memory for the SDL_Surface canvas");
    else if (appSt.error() == ERROR_SDL_CreateTexture)
      SDL_Log ("Error creating GPU texture: %s", SDL_GetError());
    else if (appSt.error() == ERROR_SkSurfaces_WrapPixels)
      SDL_Log ("Failed to initialize Skia Surface");
    else if (appSt.error() == ERROR_Rml_Initialise)
      SDL_Log ("Failed to initialize RmlUi");
    else if (appSt.error() == ERROR_Rml_CreateContext)
      SDL_Log ("Failed to initialize RmlUi CreateContext");
    else if (appSt.error() == ERROR_Rml_DataSourceInitialise)
      SDL_Log ("Failed to initialize RmlUi DataSourceInitialise");
    else if (appSt.error() == ERROR_Rml_LoadDocument)
      SDL_Log ("Failed to initialize RmlUi LoadDocument");
    else
      SDL_Log ("Error is unknown");

    return SDL_APP_FAILURE;
  }

  return SDL_APP_CONTINUE;
}

SDL_AppResult
SDL_AppIterate (void *appstate)
{
  if (! appstate)
    return SDL_APP_FAILURE;

  Fg_AppState *appSt = reinterpret_cast<Fg_AppState *> (appstate);

  float dp_ratio = SDL_GetWindowDisplayScale (appSt->m_sdlWindow.get());

  // Remember the window position BEFORE the update
  SkIRect prev_rect = GetDocumentBounds (
      appSt->m_RmlDocument, appSt->m_width, appSt->m_height, dp_ratio);

  // Updating RmlUi state (handling clicks, dragging, and animations)
  // Always update the context before rendering.
  appSt->m_RmlContext->Update();

  // Obtain the new window position AFTER the update
  SkIRect curr_rect = GetDocumentBounds (
      appSt->m_RmlDocument, appSt->m_width, appSt->m_height, dp_ratio);

  // Combine the old and new rectangles into a single redraw area
  SkIRect dirty_irect = prev_rect;
  dirty_irect.join (curr_rect);

  // If the entire screen needs to be redrawn
  // (for example, upon resizing or opening a document).
  if (appSt->m_fullRedrawNeeded)
  {
    dirty_irect = SkIRect::MakeWH (appSt->m_width, appSt->m_height);
    appSt->m_fullRedrawNeeded = false;
  }

  bool rendered = false;

  // If there is a "dirty" area, we redraw ONLY that area
  // into the persistent `m_skSurface`.
  if (! dirty_irect.isEmpty() && appSt->m_skSurface)
  {
    // Constrain dirty_rect to the surface dimensions to prevent it
    // from going out of bounds
    if (dirty_irect.intersect (
            SkIRect::MakeWH (appSt->m_width, appSt->m_height)))
    {
      SkCanvas *canvas = appSt->m_skSurface->getCanvas();
      appSt->m_RmlRenderInterface.setCanvas (canvas);

      Uint64 time_1 = SDL_GetTicksNS();

      appSt->m_RmlRenderInterface.SetDirtyRect (SkRect::Make (dirty_irect));
      appSt->m_RmlRenderInterface.BeginFrame();
      appSt->m_RmlContext->Render();
      appSt->m_RmlRenderInterface.EndFrame();
      appSt->m_RmlRenderInterface.ClearDirtyRect();

      Uint64 time_2 = SDL_GetTicksNS();
      Uint64 diff = SDL_NS_TO_US (time_2 - time_1);
      SDL_Log ("============== time diff: %lu", diff);

      appSt->m_RmlRenderInterface.setCanvas (nullptr);

      // Load ONLY the modified rectangle, `dirty_rect`, into the `SDL_Texture`!
      SkPixmap pixmap;
      if (appSt->m_skSurface->peekPixels (&pixmap))
      {
        SDL_Rect update_rect {
          dirty_irect.left(),
          dirty_irect.top(),
          dirty_irect.width(),
          dirty_irect.height()};

        const void *dirty_pixels =
            pixmap.addr (dirty_irect.left(), dirty_irect.top());
        SDL_UpdateTexture (
            appSt->m_sdlTexture.get(),
            &update_rect,
            dirty_pixels,
            static_cast<int> (pixmap.rowBytes()));

        rendered = true;
      }
    }
  }

  if (rendered || appSt->m_needsPresent)
  {
    // Displaying the texture on the screen
    SDL_RenderTexture (
        appSt->m_sdlRenderer.get(),
        appSt->m_sdlTexture.get(),
        nullptr,
        nullptr);
    SDL_RenderPresent (appSt->m_sdlRenderer.get());
    appSt->m_needsPresent = false;
  }
  else
    SDL_Delay (5);

  if (g_test)
  {
    static int frame_num = 0;
    // On 2nd frame,
    if (++frame_num == 2)
    {
      sk_sp<SkImage> snapshot = appSt->m_skSurface->makeImageSnapshot();
      // TODO: if GPU context,
      // sk_sp<SkImage> raster = snapshot ? snapshot->makeRasterImage(appSt->grContext.get()) : nullptr;
      SkPixmap pixmap;
      if (snapshot && snapshot->peekPixels (&pixmap))
      {
        // if (raster && raster->peekPixels(&pixmap)) {
        SkFILEWStream out ("test_output.png");
        if (! out.isValid() || ! SkPngEncoder::Encode (&out, pixmap, {}))
          return SDL_APP_FAILURE;
      }

      ImageDiffResult diff = CompareImageWithReference (
          snapshot,
          "test_output_0.png",
          /*max_channel_tolerance=*/2,
          /*max_diff_ratio=*/0.0005,
          "test_failed_diff.png");

      if (! diff.passed)
      {
        SDL_Log (
            "Visual test failed: %d pixels differ (%.4f%%), max channel diff = %d",
            diff.diff_pixels,
            diff.diff_ratio * 100.0,
            diff.max_channel_diff);
        // Terminates the application with code 1 and calls SDL_AppQuit
        return SDL_APP_FAILURE;
      }

      // Terminates the application with code 0 and calls SDL_AppQuit
      return SDL_APP_SUCCESS;
    }
  }

  return SDL_APP_CONTINUE;
}

SDL_AppResult
SDL_AppEvent (void *appstate, SDL_Event *event)
{
  if (! appstate)
    return SDL_APP_FAILURE;

  if (event->type == SDL_EVENT_QUIT)
    return SDL_APP_SUCCESS;

  Fg_AppState *appSt = reinterpret_cast<Fg_AppState *> (appstate);

  // Convert mouse coordinates from the window's logical units
  // to the renderer's physical pixels
  SDL_ConvertEventToRenderCoordinates (appSt->m_sdlRenderer.get(), event);

  if (event->type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED
      || event->type == SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED)
  {
    int pixel_w = 0, pixel_h = 0;
    SDL_GetWindowSizeInPixels (appSt->m_sdlWindow.get(), &pixel_w, &pixel_h);
    float dp_ratio = SDL_GetWindowDisplayScale (appSt->m_sdlWindow.get());

    if (pixel_w > 0 && pixel_h > 0)
    {
      if (pixel_w != appSt->m_width || pixel_h != appSt->m_height)
      {
        appSt->m_width = pixel_w;
        appSt->m_height = pixel_h;

        appSt->m_sdlSurface.reset (SDL_CreateSurface (
            appSt->m_width, appSt->m_height, SDL_PIXELFORMAT_RGBA32));
        appSt->m_sdlTexture.reset (SDL_CreateTexture (
            appSt->m_sdlRenderer.get(),
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,
            appSt->m_width,
            appSt->m_height));
        SDL_SetTextureBlendMode (appSt->m_sdlTexture.get(), SDL_BLENDMODE_NONE);

        SkImageInfo skImageInfo = SkImageInfo::Make (
            appSt->m_width,
            appSt->m_height,
            kRGBA_8888_SkColorType,
            kPremul_SkAlphaType);
        appSt->m_skSurface = SkSurfaces::WrapPixels (
            skImageInfo,
            appSt->m_sdlSurface->pixels,
            static_cast<size_t> (appSt->m_sdlSurface->pitch));

        appSt->m_RmlRenderInterface.setCanvas (appSt->m_skSurface->getCanvas());
        appSt->m_RmlContext->SetDimensions (
            Rml::Vector2i (appSt->m_width, appSt->m_height));
      }

      appSt->m_RmlContext->SetDensityIndependentPixelRatio (
          dp_ratio > 0.0f ? dp_ratio : 1.0f);
      appSt->m_fullRedrawNeeded = true;
    }
    return SDL_APP_CONTINUE;
  }

  if (event->type == SDL_EVENT_WINDOW_EXPOSED)
  {
    appSt->m_needsPresent = true;
    return SDL_APP_CONTINUE;
  }

  // if (event->type == SDL_EVENT_KEY_DOWN && event->key.key == SDLK_F8) {
  //   Rml::Debugger::SetVisible(!Rml::Debugger::IsVisible());
  // }

  Fg::RmlUiSystemInterface::ProcessEvent (
      appSt->m_sdlWindow.get(), appSt->m_RmlContext, *event);

  return SDL_APP_CONTINUE;
}

void
SDL_AppQuit (void *appstate, SDL_AppResult /*result*/)
{
  if (appstate)
  {
    Fg_AppState *appSt = reinterpret_cast<Fg_AppState *> (appstate);
    Rml::Shutdown();
    delete appSt;
  }

  // SDL_Quit();
}

// Compares actual_image against a reference file at reference_png_path.
// max_channel_tolerance: the maximum allowable difference in a single channel
// (0–255); typically 2–4 for fonts.
// max_diff_ratio: the maximum allowable proportion of differing pixels
// (e.g., 0.001 = 0.1%).
// diff_output_path: if specified and the test fails, an image highlighting
// the discrepancies will be saved here.
static ImageDiffResult
CompareImageWithReference (
    const sk_sp<SkImage> &actual_image,
    const std::string &reference_png_path,
    int max_channel_tolerance = 2,
    double max_diff_ratio = 0.001,
    const std::string &diff_output_path = "test_diff.png")
{
  ImageDiffResult result;

  if (! actual_image)
    return result;

  // Loading the reference PNG
  sk_sp<SkData> ref_data =
      SkData::MakeFromFileName (reference_png_path.c_str());
  if (! ref_data)
    return result;

  sk_sp<SkImage> ref_image = SkImages::DeferredFromEncodedData (ref_data);
  if (! ref_image)
    return result;

  // Checking for size match
  if (actual_image->width() != ref_image->width()
      || actual_image->height() != ref_image->height())
    return result;

  const int width = actual_image->width();
  const int height = actual_image->height();

  // Convert both images to a uniform RGBA_8888 (Unpremul) format
  // to ensure independence from the platform (BGRA vs. RGBA) and alpha mode.
  SkImageInfo info = SkImageInfo::Make (
      width, height, kRGBA_8888_SkColorType, kUnpremul_SkAlphaType);

  SkBitmap actual_bmp;
  SkBitmap ref_bmp;
  actual_bmp.allocPixels (info);
  ref_bmp.allocPixels (info);

  if (! actual_image->readPixels (nullptr, actual_bmp.pixmap(), 0, 0)
      || ! ref_image->readPixels (nullptr, ref_bmp.pixmap(), 0, 0))
    return result;

  SkBitmap diff_bmp;
  if (! diff_output_path.empty())
    diff_bmp.allocPixels (info);

  // Pixel-by-pixel comparison
  for (int y = 0; y < height; ++y)
  {
    const uint8_t *row_act =
        static_cast<const uint8_t *> (actual_bmp.getAddr (0, y));
    const uint8_t *row_ref =
        static_cast<const uint8_t *> (ref_bmp.getAddr (0, y));
    uint8_t *row_diff = ! diff_output_path.empty()
                          ? static_cast<uint8_t *> (diff_bmp.getAddr (0, y))
                          : nullptr;

    for (int x = 0; x < width; ++x)
    {
      const int idx = x * 4;
      int pixel_max_diff = 0;

      for (int c = 0; c < 4; ++c)
      {
        int d = std::abs (
            static_cast<int> (row_act[idx + c])
            - static_cast<int> (row_ref[idx + c]));
        pixel_max_diff = std::max (pixel_max_diff, d);
      }

      result.max_channel_diff =
          std::max (result.max_channel_diff, pixel_max_diff);

      if (pixel_max_diff > max_channel_tolerance)
      {
        result.diff_pixels++;
        if (row_diff)
        {
          // A bright red pixel at the point of divergence
          row_diff[idx + 0] = 255;
          row_diff[idx + 1] = 0;
          row_diff[idx + 2] = 0;
          row_diff[idx + 3] = 255;
        }
      }
      else if (row_diff)
      {
        // Muted background for visual context
        row_diff[idx + 0] = row_act[idx + 0] / 4;
        row_diff[idx + 1] = row_act[idx + 1] / 4;
        row_diff[idx + 2] = row_act[idx + 2] / 4;
        row_diff[idx + 3] = 255;
      }
    }
  }

  const double total_pixels =
      static_cast<double> (width) * static_cast<double> (height);
  result.diff_ratio =
      (total_pixels > 0.0) ? (result.diff_pixels / total_pixels) : 0.0;
  result.passed = (result.diff_ratio <= max_diff_ratio);

  // If a test fails, we save a diff image.
  if (! result.passed && ! diff_output_path.empty())
  {
    SkFILEWStream out (diff_output_path.c_str());
    if (out.isValid())
      SkPngEncoder::Encode (&out, diff_bmp.pixmap(), {});
  }

  return result;
}

static bool
DataSourceInitialise (Rml::Context *context)
{
  int current_depth = 0;

  files.push_back (File (true, current_depth, "Dir_1"));
  files.push_back (File (true, current_depth, "Dir_2"));
  files.push_back (File (true, current_depth, "Dir_3"));

  files.push_back (File (false, current_depth, "file_name_1"));
  files.push_back (File (false, current_depth, "file_name_2"));
  files.push_back (File (false, current_depth, "file_name_3"));
  files.push_back (File (false, current_depth, "file_name_4"));

  Rml::DataModelConstructor constructor =
      context->CreateDataModel ("filebrowser");

  if (! constructor)
    return false;

  if (auto file_handle = constructor.RegisterStruct<File>())
  {
    bool res = true;
    res = res && file_handle.RegisterMember ("visible", &File::m_visible);
    res = res && file_handle.RegisterMember ("directory", &File::m_directory);
    res = res && file_handle.RegisterMember ("collapsed", &File::m_collapsed);
    res = res && file_handle.RegisterMember ("depth", &File::m_depth);
    res = res && file_handle.RegisterMember ("name", &File::m_name);

    if (! res)
      return false;
  }

  if (! constructor.RegisterArray<decltype (files)>())
    return false;

  if (! constructor.Bind ("files", &files))
    return false;

  if (! constructor.BindEventCallback ("toggle_expand", &ToggleExpand))
    return false;

  return true;
}

// Helper function to get document boundaries with a 2px margin
static SkIRect
GetDocumentBounds (
    Rml::ElementDocument *doc, int max_w, int max_h, float dp_ratio)
{
  if (! doc || ! doc->IsVisible())
    return SkIRect::MakeEmpty();

  const Rml::Vector2f pos = doc->GetAbsoluteOffset (Rml::BoxArea::Border);
  const Rml::Vector2f size = doc->GetBox().GetSize (Rml::BoxArea::Border);

  // Basic document boundaries
  SkIRect rect = SkIRect::MakeXYWH (
      static_cast<int32_t> (std::floor (pos.x) - 4 * dp_ratio),
      static_cast<int32_t> (std::floor (pos.y) - 4 * dp_ratio),
      static_cast<int32_t> (std::ceil (size.x) + 8 * dp_ratio),
      static_cast<int32_t> (std::ceil (size.y) + 8 * dp_ratio));

  // Account for the #title_bar element (the window header and icon)
  // that extends beyond the body.
  if (Rml::Element *title_bar = doc->GetElementById ("title_bar"))
  {
    const Rml::Vector2f tb_pos =
        title_bar->GetAbsoluteOffset (Rml::BoxArea::Border);
    const Rml::Vector2f tb_size =
        title_bar->GetBox().GetSize (Rml::BoxArea::Border);

    SkIRect tb_rect = SkIRect::MakeXYWH (
        static_cast<int32_t> (std::floor (tb_pos.x) - 4 * dp_ratio),
        static_cast<int32_t> (std::floor (tb_pos.y) - 4 * dp_ratio),
        static_cast<int32_t> (std::ceil (tb_size.x) + 8 * dp_ratio),
        static_cast<int32_t> (std::ceil (tb_size.y) + 8 * dp_ratio));

    rect.join (tb_rect);
  }

  // Crop to the screen boundaries
  if (! rect.intersect (SkIRect::MakeWH (max_w, max_h)))
    return SkIRect::MakeEmpty();

  return rect;
}
