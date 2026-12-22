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

#ifndef PLATFORMLAYER_RMLUISYSTEMINTERFACE_H
#define PLATFORMLAYER_RMLUISYSTEMINTERFACE_H

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Input.h>
#include <RmlUi/Core/SystemInterface.h>
#include <RmlUi/Core/Types.h>

#include <SDL3/SDL.h>

namespace Fg
{

class RmlUiSystemInterface : public Rml::SystemInterface
{
public:
  explicit RmlUiSystemInterface (SDL_Window *window = nullptr);
  ~RmlUiSystemInterface() override;

  RmlUiSystemInterface (const RmlUiSystemInterface &) = delete;
  RmlUiSystemInterface &operator = (const RmlUiSystemInterface &) = delete;

  RmlUiSystemInterface (RmlUiSystemInterface &&) = default;
  RmlUiSystemInterface &operator = (RmlUiSystemInterface &&) = default;

  void SetWindow (SDL_Window *window);

  // -- Inherited from Rml::SystemInterface --

  double GetElapsedTime() override;

  bool LogMessage (Rml::Log::Type type, const Rml::String &message) override;

  void SetMouseCursor (const Rml::String &cursor_name) override;

  void SetClipboardText (const Rml::String &text) override;
  void GetClipboardText (Rml::String &text) override;

  void ActivateKeyboard (
      Rml::Vector2f caret_position, float line_height) override;
  void DeactivateKeyboard() override;

  // Returns false if the event is consumed by the UI;
  // true if it can be passed on to the scene.
  static bool ProcessEvent (
      SDL_Window *window, Rml::Context *context, const SDL_Event &event);

private:
  SDL_Window *m_window = nullptr;
  Uint64 m_start_ticks = 0;
  double m_ticks_per_second = 0.0;

  SDL_Cursor *m_cursor_default = nullptr;
  SDL_Cursor *m_cursor_move = nullptr;
  SDL_Cursor *m_cursor_pointer = nullptr;
  SDL_Cursor *m_cursor_resize = nullptr;
  SDL_Cursor *m_cursor_cross = nullptr;
  SDL_Cursor *m_cursor_text = nullptr;
  SDL_Cursor *m_cursor_unavailable = nullptr;
  SDL_Cursor *m_current_cursor = nullptr;
};

}  // namespace Fg

#endif  // PLATFORMLAYER_RMLUISYSTEMINTERFACE_H
