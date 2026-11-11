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

struct AppState
{
  SDL_Window* sdlWindow = nullptr;
  SDL_Renderer* sdlRenderer = nullptr;

  SDL_Surface* sdlSurface = nullptr;
  sk_sp<SkSurface> skSurface = nullptr;

  SDL_Texture* sdlTexture = nullptr;

  int width = 800;
  int height = 600;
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
