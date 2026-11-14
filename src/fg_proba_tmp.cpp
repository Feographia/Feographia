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

#define SDL_MAIN_USE_CALLBACKS 1  // Включаем современную callback-систему SDL3
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "include/core/SkCanvas.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkPaint.h"
#include "include/core/SkSurface.h"

// #include <SkiaRmlBackend/SkiaBackend.h>
#include "SkiaRmlBackend/SkiaRenderInterface.h"





// Skia RmlUi Backend


#include "SkiaRmlBackend/RmlUiFontEngineDefault/FontEngineInterfaceDefault.h"
#include "SkiaRmlBackend/SkiaBackend.h"
#include "SkiaRmlBackend/SkiaRenderInterface.h"
#include "SkiaRmlBackend/SkiaSystemInterface.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Core.h>
#include <RmlUi/Core/Log.h>

#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"


#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/Input.h>
#include <RmlUi/Core/RenderInterface.h>
#include <RmlUi/Core/SystemInterface.h>
#include <RmlUi/Core/Types.h>

// using KeyDownCallback = bool (*)(
//     Rml::Context* context,
//     Rml::Input::KeyIdentifier key,
//     int key_modifier,
//     float native_dp_ratio,
//     bool priority);

/**
    This interface serves as a basic abstraction over the various backends
    included with RmlUi. It is mainly intended as an example to get something
    simple up and running, and provides just enough functionality for the
    included samples.

    This interface may be used directly for simple applications and testing.
    However, for anything more advanced we recommend to use the backend as a
    starting point and copy relevant parts into the main loop of your
    application. On the other hand, the underlying platform and renderer used by
    the backend are intended to be re-usable as is.
 */
namespace SkiaBackend
{

// Initializes the backend, including the custom system and render interfaces,
// and opens a window for rendering the RmlUi context.
bool Initialize(
    const char* window_name, int width, int height, bool allow_resize);

// Closes the window and release all resources owned by the backend, including
// the system and render interfaces.
void Shutdown();

// Returns a pointer to the custom system interface which should be provided to
// RmlUi.
Rml::SystemInterface* GetSystemInterface();

// Returns a pointer to the custom font engine interface which should be
// provided to RmlUi.
Rml::FontEngineInterface* GetFontEngineInterface();

// Returns a pointer to the custom render interface which should be provided to
// RmlUi.
Rml::RenderInterface* GetRenderInterface();

// Polls and processes events from the current platform, and applies any
// relevant events to the provided RmlUi context and the key down callback.
// @return False to indicate that the application should be closed.
// bool ProcessEvents(
//     Rml::Context* context,
//     KeyDownCallback key_down_callback = nullptr,
//     bool power_save = false);

// Request application closure during the next event processing call.
void RequestExit();

// Prepares the render state to accept rendering commands from RmlUi, call
// before rendering the RmlUi context.
void BeginFrame();

// Presents the rendered frame to the screen, call after rendering the RmlUi
// context.
void PresentFrame();

}  // namespace SkiaBackend




/**
    Global data used by this backend.

    Lifetime governed by the calls to Backend::Initialize() and
    Backend::Shutdown().
 */
struct SkiaBackendData
{
  SkiaBackendData(sk_sp<SkSurface> surface, SkCanvas* canvas)
      : surface_ {std::move(surface)}
      , canvas_ {canvas}
      , render_interface {canvas}
  {
  }

  sk_sp<SkSurface> surface_;
  SkCanvas* canvas_ = nullptr;
  bool running = true;

  SkiaSystemInterface system_interface;
  Rml::FontEngineInterfaceDefault font_engine_interface;
  SkiaRenderInterface render_interface;
};

static Rml::UniquePtr<SkiaBackendData> data;

bool SkiaBackend::Initialize(
    const char* /*window_name*/, int width, int height, bool /*allow_resize*/)
{
  RMLUI_ASSERT(!data);

  SkColorType colorType = SkColorType::kRGBA_8888_SkColorType;
  SkAlphaType alphaType = SkAlphaType::kOpaque_SkAlphaType;

  SkImageInfo imageInfo =
      SkImageInfo::Make(width, height, colorType, alphaType);

  sk_sp<SkSurface> surface = SkSurfaces::Raster(imageInfo);
  if(!surface) {
    return false;
  }

  SkCanvas* canvas = surface->getCanvas();
  if(!canvas) {
    return false;
  }

  data = Rml::MakeUnique<SkiaBackendData>(surface, canvas);
  return true;
}

void SkiaBackend::Shutdown()
{
  RMLUI_ASSERT(data);
  data.reset();
}

Rml::SystemInterface* SkiaBackend::GetSystemInterface()
{
  RMLUI_ASSERT(data);
  return &data->system_interface;
}

Rml::FontEngineInterface* SkiaBackend::GetFontEngineInterface()
{
  RMLUI_ASSERT(data);
  return &data->font_engine_interface;
}

Rml::RenderInterface* SkiaBackend::GetRenderInterface()
{
  RMLUI_ASSERT(data);
  return &data->render_interface;
}

/*
bool SkiaBackend::ProcessEvents(Rml::Context* context, KeyDownCallback key_down_callback, bool power_save)
{
  RMLUI_ASSERT(data && context);

#if SDL_MAJOR_VERSION >= 3
  auto GetKey = [](const SDL_Event& event) { return event.key.key; };
  auto GetDisplayScale = []() { return SDL_GetWindowDisplayScale(data->window); };
  constexpr auto event_quit = SDL_EVENT_QUIT;
  constexpr auto event_key_down = SDL_EVENT_KEY_DOWN;
  bool has_event = false;
#else
  auto GetKey = [](const SDL_Event& event) { return event.key.keysym.sym; };
  auto GetDisplayScale = []() { return 1.f; };
  constexpr auto event_quit = SDL_QUIT;
  constexpr auto event_key_down = SDL_KEYDOWN;
  int has_event = 0;
#endif

  bool result = data->running;
  data->running = true;

  SDL_Event ev;
  if (power_save)
    has_event = SDL_WaitEventTimeout(&ev, static_cast<int>(Rml::Math::Min(context->GetNextUpdateDelay(), 10.0) * 1000));
  else
    has_event = SDL_PollEvent(&ev);

  while (has_event)
  {
    bool propagate_event = true;
    switch (ev.type)
    {
    case event_quit:
    {
      propagate_event = false;
      result = false;
    }
    break;
    case event_key_down:
    {
      propagate_event = false;
      const Rml::Input::KeyIdentifier key = RmlSDL::ConvertKey(GetKey(ev));
      const int key_modifier = RmlSDL::GetKeyModifierState();
      const float native_dp_ratio = GetDisplayScale();

      // See if we have any global shortcuts that take priority over the context.
      if (key_down_callback && !key_down_callback(context, key, key_modifier, native_dp_ratio, true))
        break;
      // Otherwise, hand the event over to the context by calling the input handler as normal.
      if (!RmlSDL::InputEventHandler(context, data->window, ev))
        break;
      // The key was not consumed by the context either, try keyboard shortcuts of lower priority.
      if (key_down_callback && !key_down_callback(context, key, key_modifier, native_dp_ratio, false))
        break;
    }
    break;
    default: break;
    }

    if (propagate_event)
      RmlSDL::InputEventHandler(context, data->window, ev);

    has_event = SDL_PollEvent(&ev);
  }

  return result;
}
*/

void SkiaBackend::RequestExit()
{
  RMLUI_ASSERT(data);
  data->running = false;
}

void SkiaBackend::BeginFrame()
{
  RMLUI_ASSERT(data);
  data->render_interface.BeginFrame();
}

void SkiaBackend::PresentFrame()
{
  RMLUI_ASSERT(data);
  data->render_interface.EndFrame();
}













#if defined(_WIN32) || defined(WIN32)
const char PATH_SEPARATOR = '\\';
#else
const char PATH_SEPARATOR = '/';
#endif




#include <RmlUi/Core.h>

// #include <RmlUiSamples/PlatformExtensions.h>
// #include "RmlUiSamples/FileBrowser.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkImage.h"
#include "include/core/SkSurface.h"

#include "FileUtil.h"

#include <stdio.h>
#include <vector>


// == Start import of code from Samples/shell/src/Shell.cpp ==

static void LoadFonts(std::string resourceDir)
{
  const Rml::String directory = resourceDir + "assets" + PATH_SEPARATOR;

  struct FontFace
  {
    const char* filename;
    bool fallback_face;
  };

  FontFace font_faces[] = {
      {"LatoLatin-Regular.ttf", false}, {"LatoLatin-Italic.ttf", false},
      {"LatoLatin-Bold.ttf", false},    {"LatoLatin-BoldItalic.ttf", false},
      {"NotoEmoji-Regular.ttf", true},
  };

  for(const FontFace& face : font_faces) {
    Rml::LoadFontFace(directory + face.filename, face.fallback_face);
  }
}

// == End import of code from Samples/shell/src/Shell.cpp ==


// == Start import of code from Samples/basic/tree_view/src/FileBrowser.cpp ==

struct File
{
  File(bool directory, int depth, Rml::String name)
      : visible(depth == 0)
      , directory(directory)
      , collapsed(true)
      , depth(depth)
      , name(std::move(name))
  {
  }

  bool visible;
  bool directory;
  bool collapsed;
  int depth;
  Rml::String name;
};

static Rml::Vector<File> files;

static void ToggleExpand(
    Rml::DataModelHandle handle,
    Rml::Event& /*ev*/,
    const Rml::VariantList& parameters)
{
  if(parameters.empty())
    return;

  // The index of the file/directory being toggled is passed in as the first parameter.
  const size_t toggle_index = (size_t) parameters[0].Get<int>();
  if(toggle_index >= files.size())
    return;

  File& toggle_file = files[toggle_index];

  const bool collapsing = !toggle_file.collapsed;
  const int depth = toggle_file.depth;

  toggle_file.collapsed = collapsing;

  // Loop through all descendent entries.
  for(size_t i = toggle_index + 1; i < files.size() && files[i].depth > depth;
      i++) {
    // Hide all items if we are collapsing. If instead we are expanding, make all direct children visible.
    files[i].visible = !collapsing && (files[i].depth == depth + 1);
    files[i].collapsed = true;
  }

  handle.DirtyVariable("files");
}

// == End import of code from Samples/basic/tree_view/src/FileBrowser.cpp ==


bool DataSourceInitialise(Rml::Context* context)
{
  int current_depth = 0;

  files.push_back(File(true, current_depth, "Dir_1"));
  files.push_back(File(true, current_depth, "Dir_2"));
  files.push_back(File(true, current_depth, "Dir_3"));

  files.push_back(File(false, current_depth, "file_name_1"));
  files.push_back(File(false, current_depth, "file_name_2"));
  files.push_back(File(false, current_depth, "file_name_3"));
  files.push_back(File(false, current_depth, "file_name_4"));

  Rml::DataModelConstructor constructor =
      context->CreateDataModel("filebrowser");

  if(!constructor)
    return false;

  if(auto file_handle = constructor.RegisterStruct<File>()) {
    bool res = true;
    res = res && file_handle.RegisterMember("visible", &File::visible);
    res = res && file_handle.RegisterMember("directory", &File::directory);
    res = res && file_handle.RegisterMember("collapsed", &File::collapsed);
    res = res && file_handle.RegisterMember("depth", &File::depth);
    res = res && file_handle.RegisterMember("name", &File::name);
    if(!res) {
      return false;
    }
  }

  if(!constructor.RegisterArray<decltype(files)>()) {
    return false;
  }

  if(!constructor.Bind("files", &files)) {
    return false;
  }

  if(!constructor.BindEventCallback("toggle_expand", &ToggleExpand)) {
    return false;
  }

  return true;
}











struct AppState
{
  int width = 800;
  int height = 600;

  SDL_Window* sdlWindow = nullptr;
  SDL_Renderer* sdlRenderer = nullptr;

  SDL_Surface* sdlSurface = nullptr;
  sk_sp<SkSurface> skSurface = nullptr;

  SDL_Texture* sdlTexture = nullptr;

  SkiaSystemInterface system_interface;
  Rml::FontEngineInterfaceDefault font_engine_interface;
  SkiaRenderInterface render_interface;
};

SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[])
{
  if(!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL3 initialization error: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  AppState* appSt = new AppState();
  *appstate = appSt;

  if(!SDL_CreateWindowAndRenderer(
         "Feographia", appSt->width, appSt->height, SDL_WINDOW_RESIZABLE,
         &appSt->sdlWindow, &appSt->sdlRenderer)) {
    SDL_Log("Error creating window/renderer: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  appSt->sdlSurface =
      SDL_CreateSurface(appSt->width, appSt->height, SDL_PIXELFORMAT_RGBA32);
  if(!appSt->sdlSurface) {
    SDL_Log("Failed to allocate memory for the SDL_Surface canvas");
    return SDL_APP_FAILURE;
  }

  SkImageInfo skImageInfo = SkImageInfo::Make(
      appSt->width, appSt->height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
  appSt->skSurface = SkSurfaces::WrapPixels(
      skImageInfo, appSt->sdlSurface->pixels, appSt->sdlSurface->pitch);
  if(!appSt->skSurface) {
    SDL_Log("Failed to initialize Skia Surface");
    return SDL_APP_FAILURE;
  }

  appSt->sdlTexture = SDL_CreateTexture(
      appSt->sdlRenderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
      appSt->width, appSt->height);
  if(!appSt->sdlTexture) {
    SDL_Log("Error creating GPU texture: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }









  std::string resourceDir;
  std::string workDir;

  const int frameWidth = 490;
  const int frameHeight = 500;

  // Constructs the system and render interfaces, creates a window, and attaches the renderer.
  if(!SkiaBackend::Initialize(
         "Load Document Sample", frameWidth, frameHeight, true)) {
    ASSERT_TRUE(false);
  }

  // Install the custom interfaces constructed by the backend before initializing RmlUi.
  Rml::SetSystemInterface(SkiaBackend::GetSystemInterface());
  Rml::SetFontEngineInterface(SkiaBackend::GetFontEngineInterface());
  SkiaRenderInterface* skRmlRender =
      static_cast<SkiaRenderInterface*>(SkiaBackend::GetRenderInterface());
  Rml::SetRenderInterface(skRmlRender);

  // RmlUi initialisation.
  if(!Rml::Initialise()) {
    SkiaBackend::Shutdown();
    ASSERT_TRUE(false);
  }

  // Create the main RmlUi context.
  Rml::Context* rmlContext =
      Rml::CreateContext("main", Rml::Vector2i(frameWidth, frameHeight));
  if(!rmlContext) {
    Rml::Shutdown();
    SkiaBackend::Shutdown();
    ASSERT_TRUE(false);
  }

  // Fonts should be loaded before any documents are loaded.
  LoadFonts(resourceDir);

  // Create the file data source and formatter.
  // const Rml::String root = PlatformExtensions::FindSamplesRoot();
  // ASSERT_TRUE(FileBrowser::Initialise(rmlContext, root));
  ASSERT_TRUE(DataSourceInitialise(rmlContext));











  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void* appstate)
{
  if(!appstate) {
    return SDL_APP_FAILURE;
  }

  AppState* appSt = (AppState*) appstate;

  float time = SDL_GetTicks() / 1000.0f;
  float pulse = 120.0f + SDL_sinf(time * 4.0f) * 20.0f;

  SkPaint skPaint;
  skPaint.setAntiAlias(true);
  skPaint.setColor(SkColorSetRGB(0, 229, 255));

  SkCanvas* skCanvas = appSt->skSurface->getCanvas();
  skCanvas->clear(SkColors::kDkGray);
  skCanvas->drawCircle(
      appSt->width / 2.0f, appSt->height / 2.0f, pulse, skPaint);









  // Load and show the demo document.
  const Rml::String documentPath = "assets/tree_view.rml";

  if(Rml::ElementDocument* document = rmlContext->LoadDocument(documentPath)) {
    document->GetElementById("title")->SetInnerRML(document->GetTitle());
    document->Show();
  }

  // Always update the context before rendering.
  rmlContext->Update();

  // Prepare the backend for taking rendering commands from RmlUi and then render the context.
  SkiaBackend::BeginFrame();
  rmlContext->Render();
  SkiaBackend::PresentFrame();


  // Get picture from SkCanvas.
  SkCanvas* skCanvas = skRmlRender->getCanvas();
  SkImageInfo skImgInfo = skCanvas->imageInfo();
  std::vector<unsigned char> frameBuf(skImgInfo.computeMinByteSize());

  EXPECT_TRUE(skCanvas->readPixels(
      skImgInfo, frameBuf.data(), skImgInfo.minRowBytes(), 0, 0));












  SDL_UpdateTexture(
      appSt->sdlTexture, NULL, appSt->sdlSurface->pixels,
      appSt->sdlSurface->pitch);

  SDL_RenderClear(appSt->sdlRenderer);
  SDL_RenderTexture(appSt->sdlRenderer, appSt->sdlTexture, NULL, NULL);
  SDL_RenderPresent(appSt->sdlRenderer);

  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
  if(!appstate) {
    return SDL_APP_FAILURE;
  }

  if(event->type == SDL_EVENT_QUIT) {
    return SDL_APP_SUCCESS;
  }
  return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
  if(appstate) {
    AppState* appSt = (AppState*) appstate;
    appSt->skSurface.reset();



    // Shutdown RmlUi.
    Rml::Shutdown();
    SkiaBackend::Shutdown();



    if(appSt->sdlTexture)
      SDL_DestroyTexture(appSt->sdlTexture);
    if(appSt->sdlSurface)
      SDL_DestroySurface(appSt->sdlSurface);
    if(appSt->sdlRenderer)
      SDL_DestroyRenderer(appSt->sdlRenderer);
    if(appSt->sdlWindow)
      SDL_DestroyWindow(appSt->sdlWindow);

    delete appSt;
  }

  SDL_Quit();
}
