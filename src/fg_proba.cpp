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

#include <expected>
#include <memory>

enum class Fg_AppError
{
  ERROR_SDL_CreateWindowAndRenderer,
  ERROR_SDL_CreateSurface,
  ERROR_SDL_CreateTexture,
  ERROR_SkSurfaces_WrapPixels,
};

class Fg_AppState
{
  struct Pk
  {
    explicit Pk() = default;
  };

  const char* m_title;
  int m_width = 800;
  int m_height = 600;

  std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> m_sdlWindow {
      nullptr, &SDL_DestroyWindow};
  std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> m_sdlRenderer {
      nullptr, &SDL_DestroyRenderer};
  std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> m_sdlSurface {
      nullptr, &SDL_DestroySurface};
  std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> m_sdlTexture {
      nullptr, &SDL_DestroyTexture};

  sk_sp<SkSurface> m_skSurface;

  SkiaSystemInterface system_interface;
  Rml::FontEngineInterfaceDefault font_engine_interface;
  SkiaRenderInterface render_interface;

public:
  Fg_AppState(Pk, const char* title, int width, int height);

  static std::expected<Fg_AppState*, Fg_AppError> create(
      const char* title, int width, int height);

  int width();
  int height();

  SkCanvas* getCanvas();
  void drawSurface();
};

// Idea: передавать сырой указатель на SDL_AppState_Handle, чтобы сохранить uniq_ptr и Deleter.
// struct SDL_AppState_Handle
// {
//   std::unique_ptr<Fg_AppState, Deleter> ptr;
// };
// typedef struct SDL_AppState_Handle SDL_AppState_Handle;

Fg_AppState::Fg_AppState(Pk, const char* title, int width, int height)
    : m_title {title}
    , m_width {width}
    , m_height {height}
{
}

std::expected<Fg_AppState*, Fg_AppError>
Fg_AppState::create(const char* title, int width = 800, int height = 600)
{
  using enum Fg_AppError;

  auto appState = std::make_unique<Fg_AppState>(Pk {}, title, width, height);

  if(!SDL_CreateWindowAndRenderer(
         appState->m_title, appState->m_width, appState->m_height,
         SDL_WINDOW_RESIZABLE, std::out_ptr(appState->m_sdlWindow),
         std::out_ptr(appState->m_sdlRenderer)))
    return std::unexpected(ERROR_SDL_CreateWindowAndRenderer);

  appState->m_sdlSurface.reset(SDL_CreateSurface(
      appState->m_width, appState->m_height, SDL_PIXELFORMAT_RGBA32));
  if(!appState->m_sdlSurface)
    return std::unexpected(ERROR_SDL_CreateSurface);

  appState->m_sdlTexture.reset(SDL_CreateTexture(
      appState->m_sdlRenderer.get(), SDL_PIXELFORMAT_RGBA32,
      SDL_TEXTUREACCESS_STREAMING, appState->m_width, appState->m_height));
  if(!appState->m_sdlTexture)
    return std::unexpected(ERROR_SDL_CreateTexture);

  SkImageInfo skImageInfo = SkImageInfo::Make(
      appState->m_width, appState->m_height, kRGBA_8888_SkColorType,
      kPremul_SkAlphaType);
  appState->m_skSurface = SkSurfaces::WrapPixels(
      skImageInfo, appState->m_sdlSurface->pixels,
      appState->m_sdlSurface->pitch);
  if(!appState->m_skSurface)
    return std::unexpected(ERROR_SkSurfaces_WrapPixels);

  return appState.release();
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

SkCanvas*
Fg_AppState::getCanvas()
{
  // TODO: assert(m_skSurface);
  return m_skSurface->getCanvas();
}

void
Fg_AppState::drawSurface()
{
  SDL_UpdateTexture(
      m_sdlTexture.get(), nullptr, m_sdlSurface->pixels, m_sdlSurface->pitch);

  SDL_RenderClear(m_sdlRenderer.get());
  SDL_RenderTexture(m_sdlRenderer.get(), m_sdlTexture.get(), nullptr, nullptr);
  SDL_RenderPresent(m_sdlRenderer.get());
}

SDL_AppResult
SDL_AppInit(void** appstate, int argc, char* argv[])
{
  if(!SDL_Init(SDL_INIT_VIDEO)) {
    SDL_Log("SDL3 initialization error: %s", SDL_GetError());
    return SDL_APP_FAILURE;
  }

  std::expected<Fg_AppState*, Fg_AppError> appSt =
      Fg_AppState::create("Feographia");

  if(appSt)
    *appstate = *appSt;
  else {
    using enum Fg_AppError;

    *appstate = nullptr;

    if(appSt.error() == ERROR_SDL_CreateWindowAndRenderer)
      SDL_Log("Error creating window/renderer: %s", SDL_GetError());
    else if(appSt.error() == ERROR_SDL_CreateSurface)
      SDL_Log("Failed to allocate memory for the SDL_Surface canvas");
    else if(appSt.error() == ERROR_SDL_CreateTexture)
      SDL_Log("Error creating GPU texture: %s", SDL_GetError());
    else if(appSt.error() == ERROR_SkSurfaces_WrapPixels)
      SDL_Log("Failed to initialize Skia Surface");
    else
      SDL_Log("Error is unknown");

    return SDL_APP_FAILURE;
  }

  return SDL_APP_CONTINUE;
}

SDL_AppResult
SDL_AppIterate(void* appstate)
{
  if(!appstate)
    return SDL_APP_FAILURE;

  Fg_AppState* appSt = reinterpret_cast<Fg_AppState*>(appstate);

  float time = SDL_GetTicks() / 1000.0f;
  float pulse = 120.0f + SDL_sinf(time * 4.0f) * 20.0f;

  SkPaint skPaint;
  skPaint.setAntiAlias(true);
  skPaint.setColor(SkColorSetRGB(0, 229, 255));

  SkCanvas* skCanvas = appSt->getCanvas();
  skCanvas->clear(SkColors::kDkGray);
  skCanvas->drawCircle(
      appSt->width() / 2.0f, appSt->height() / 2.0f, pulse, skPaint);

  appSt->drawSurface();

  return SDL_APP_CONTINUE;
}

SDL_AppResult
SDL_AppEvent(void* appstate, SDL_Event* event)
{
  if(!appstate)
    return SDL_APP_FAILURE;

  if(event->type == SDL_EVENT_QUIT)
    return SDL_APP_SUCCESS;

  return SDL_APP_CONTINUE;
}

void
SDL_AppQuit(void* appstate, SDL_AppResult result)
{
  if(appstate) {
    Fg_AppState* appSt = reinterpret_cast<Fg_AppState*>(appstate);
    delete appSt;
  }

  SDL_Quit();
}
