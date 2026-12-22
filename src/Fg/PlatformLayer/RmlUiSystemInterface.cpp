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

#include "RmlUiSystemInterface.h"

#include <RmlUi/Core/Context.h>
#include <RmlUi/Core/Input.h>
#include <RmlUi/Core/StringUtilities.h>
#include <RmlUi/Core/SystemInterface.h>

namespace Fg
{

namespace
{

  int
  GetRmlKeyModifiers (SDL_Keymod sdl_mod)
  {
    int mods = 0;
    if (sdl_mod & SDL_KMOD_CTRL)
      mods |= Rml::Input::KM_CTRL;
    if (sdl_mod & SDL_KMOD_SHIFT)
      mods |= Rml::Input::KM_SHIFT;
    if (sdl_mod & SDL_KMOD_ALT)
      mods |= Rml::Input::KM_ALT;
    if (sdl_mod & SDL_KMOD_GUI)
      mods |= Rml::Input::KM_META;
    if (sdl_mod & SDL_KMOD_NUM)
      mods |= Rml::Input::KM_NUMLOCK;
    if (sdl_mod & SDL_KMOD_CAPS)
      mods |= Rml::Input::KM_CAPSLOCK;
    return mods;
  }

  int
  GetRmlMouseButton (Uint8 sdl_button)
  {
    switch (sdl_button)
    {
      case SDL_BUTTON_LEFT   : return 0;
      case SDL_BUTTON_RIGHT  : return 1;
      case SDL_BUTTON_MIDDLE : return 2;
      default                : return 3;
    }
  }

  Rml::Input::KeyIdentifier
  ConvertSDLKey (SDL_Keycode key)
  {
    using namespace Rml::Input;
    switch (key)
    {
      case SDLK_UNKNOWN      : return KI_UNKNOWN;
      case SDLK_SPACE        : return KI_SPACE;
      case SDLK_0            : return KI_0;
      case SDLK_1            : return KI_1;
      case SDLK_2            : return KI_2;
      case SDLK_3            : return KI_3;
      case SDLK_4            : return KI_4;
      case SDLK_5            : return KI_5;
      case SDLK_6            : return KI_6;
      case SDLK_7            : return KI_7;
      case SDLK_8            : return KI_8;
      case SDLK_9            : return KI_9;
      case SDLK_A            : return KI_A;
      case SDLK_B            : return KI_B;
      case SDLK_C            : return KI_C;
      case SDLK_D            : return KI_D;
      case SDLK_E            : return KI_E;
      case SDLK_F            : return KI_F;
      case SDLK_G            : return KI_G;
      case SDLK_H            : return KI_H;
      case SDLK_I            : return KI_I;
      case SDLK_J            : return KI_J;
      case SDLK_K            : return KI_K;
      case SDLK_L            : return KI_L;
      case SDLK_M            : return KI_M;
      case SDLK_N            : return KI_N;
      case SDLK_O            : return KI_O;
      case SDLK_P            : return KI_P;
      case SDLK_Q            : return KI_Q;
      case SDLK_R            : return KI_R;
      case SDLK_S            : return KI_S;
      case SDLK_T            : return KI_T;
      case SDLK_U            : return KI_U;
      case SDLK_V            : return KI_V;
      case SDLK_W            : return KI_W;
      case SDLK_X            : return KI_X;
      case SDLK_Y            : return KI_Y;
      case SDLK_Z            : return KI_Z;
      case SDLK_SEMICOLON    : return KI_OEM_1;
      case SDLK_PLUS         : return KI_OEM_PLUS;
      case SDLK_COMMA        : return KI_OEM_COMMA;
      case SDLK_MINUS        : return KI_OEM_MINUS;
      case SDLK_PERIOD       : return KI_OEM_PERIOD;
      case SDLK_SLASH        : return KI_OEM_2;
      case SDLK_GRAVE        : return KI_OEM_3;
      case SDLK_LEFTBRACKET  : return KI_OEM_4;
      case SDLK_BACKSLASH    : return KI_OEM_5;
      case SDLK_RIGHTBRACKET : return KI_OEM_6;
      case SDLK_APOSTROPHE   : return KI_OEM_7;
      case SDLK_KP_0         : return KI_NUMPAD0;
      case SDLK_KP_1         : return KI_NUMPAD1;
      case SDLK_KP_2         : return KI_NUMPAD2;
      case SDLK_KP_3         : return KI_NUMPAD3;
      case SDLK_KP_4         : return KI_NUMPAD4;
      case SDLK_KP_5         : return KI_NUMPAD5;
      case SDLK_KP_6         : return KI_NUMPAD6;
      case SDLK_KP_7         : return KI_NUMPAD7;
      case SDLK_KP_8         : return KI_NUMPAD8;
      case SDLK_KP_9         : return KI_NUMPAD9;
      case SDLK_KP_ENTER     : return KI_NUMPADENTER;
      case SDLK_KP_MULTIPLY  : return KI_MULTIPLY;
      case SDLK_KP_PLUS      : return KI_ADD;
      case SDLK_KP_MINUS     : return KI_SUBTRACT;
      case SDLK_KP_PERIOD    : return KI_DECIMAL;
      case SDLK_KP_DIVIDE    : return KI_DIVIDE;
      case SDLK_BACKSPACE    : return KI_BACK;
      case SDLK_TAB          : return KI_TAB;
      case SDLK_CLEAR        : return KI_CLEAR;
      case SDLK_RETURN       : return KI_RETURN;
      case SDLK_PAUSE        : return KI_PAUSE;
      case SDLK_CAPSLOCK     : return KI_CAPITAL;
      case SDLK_ESCAPE       : return KI_ESCAPE;
      case SDLK_PAGEUP       : return KI_PRIOR;
      case SDLK_PAGEDOWN     : return KI_NEXT;
      case SDLK_END          : return KI_END;
      case SDLK_HOME         : return KI_HOME;
      case SDLK_LEFT         : return KI_LEFT;
      case SDLK_UP           : return KI_UP;
      case SDLK_RIGHT        : return KI_RIGHT;
      case SDLK_DOWN         : return KI_DOWN;
      case SDLK_INSERT       : return KI_INSERT;
      case SDLK_DELETE       : return KI_DELETE;
      case SDLK_HELP         : return KI_HELP;
      case SDLK_LGUI         : return KI_LWIN;
      case SDLK_RGUI         : return KI_RWIN;
      case SDLK_F1           : return KI_F1;
      case SDLK_F2           : return KI_F2;
      case SDLK_F3           : return KI_F3;
      case SDLK_F4           : return KI_F4;
      case SDLK_F5           : return KI_F5;
      case SDLK_F6           : return KI_F6;
      case SDLK_F7           : return KI_F7;
      case SDLK_F8           : return KI_F8;
      case SDLK_F9           : return KI_F9;
      case SDLK_F10          : return KI_F10;
      case SDLK_F11          : return KI_F11;
      case SDLK_F12          : return KI_F12;
      case SDLK_NUMLOCKCLEAR : return KI_NUMLOCK;
      case SDLK_SCROLLLOCK   : return KI_SCROLL;
      case SDLK_LSHIFT       : return KI_LSHIFT;
      case SDLK_RSHIFT       : return KI_RSHIFT;
      case SDLK_LCTRL        : return KI_LCONTROL;
      case SDLK_RCTRL        : return KI_RCONTROL;
      case SDLK_LALT         : return KI_LMENU;
      case SDLK_RALT         : return KI_RMENU;
      default                : return KI_UNKNOWN;
    }
  }

}  // namespace

RmlUiSystemInterface::RmlUiSystemInterface (SDL_Window *window)
    : m_window (window)
{
  m_start_ticks = SDL_GetPerformanceCounter();
  m_ticks_per_second = static_cast<double> (SDL_GetPerformanceFrequency());

  m_cursor_default = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_DEFAULT);
  m_cursor_move = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_MOVE);
  m_cursor_pointer = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_POINTER);
  m_cursor_resize = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NWSE_RESIZE);
  m_cursor_cross = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_CROSSHAIR);
  m_cursor_text = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_TEXT);
  m_cursor_unavailable = SDL_CreateSystemCursor (SDL_SYSTEM_CURSOR_NOT_ALLOWED);
}

RmlUiSystemInterface::~RmlUiSystemInterface()
{
  m_current_cursor = nullptr;

  SDL_DestroyCursor (m_cursor_default);
  SDL_DestroyCursor (m_cursor_move);
  SDL_DestroyCursor (m_cursor_pointer);
  SDL_DestroyCursor (m_cursor_resize);
  SDL_DestroyCursor (m_cursor_cross);
  SDL_DestroyCursor (m_cursor_text);
  SDL_DestroyCursor (m_cursor_unavailable);
}

void
RmlUiSystemInterface::SetWindow (SDL_Window *window)
{
  m_window = window;
}

double
RmlUiSystemInterface::GetElapsedTime()
{
  const Uint64 now = SDL_GetPerformanceCounter();
  return static_cast<double> (now - m_start_ticks) / m_ticks_per_second;
}

bool
RmlUiSystemInterface::LogMessage (
    Rml::Log::Type type, const Rml::String &message)
{
  switch (type)
  {
    case Rml::Log::LT_ALWAYS :
    case Rml::Log::LT_ERROR  :
    case Rml::Log::LT_ASSERT :
      SDL_LogError (
          SDL_LOG_CATEGORY_APPLICATION, "[RmlUi] %s", message.c_str());
      break;
    case Rml::Log::LT_WARNING :
      SDL_LogWarn (SDL_LOG_CATEGORY_APPLICATION, "[RmlUi] %s", message.c_str());
      break;
    case Rml::Log::LT_INFO :
      SDL_LogInfo (SDL_LOG_CATEGORY_APPLICATION, "[RmlUi] %s", message.c_str());
      break;
    case Rml::Log::LT_DEBUG :
    case Rml::Log::LT_MAX :
      SDL_LogDebug (
          SDL_LOG_CATEGORY_APPLICATION, "[RmlUi] %s", message.c_str());
      break;
    default : SDL_Log ("[RmlUi] %s", message.c_str()); break;
  }
  return true;
}

void
RmlUiSystemInterface::SetMouseCursor (const Rml::String &cursor_name)
{
  SDL_Cursor *cursor = m_cursor_default;

  if (cursor_name.empty() || cursor_name == "arrow" || cursor_name == "default")
    cursor = m_cursor_default;
  else if (cursor_name == "move")
    cursor = m_cursor_move;
  else if (cursor_name == "pointer")
    cursor = m_cursor_pointer;
  else if (cursor_name == "resize")
    cursor = m_cursor_resize;
  else if (cursor_name == "cross")
    cursor = m_cursor_cross;
  else if (cursor_name == "text")
    cursor = m_cursor_text;
  else if (cursor_name == "unavailable")
    cursor = m_cursor_unavailable;
  else if (Rml::StringUtilities::StartsWith (cursor_name, "rmlui-scroll"))
    cursor = m_cursor_move;

  if (cursor && cursor != m_current_cursor)
  {
    m_current_cursor = cursor;
    SDL_SetCursor (cursor);
  }
}

void
RmlUiSystemInterface::SetClipboardText (const Rml::String &text)
{
  SDL_SetClipboardText (text.c_str());
}

void
RmlUiSystemInterface::GetClipboardText (Rml::String &text)
{
  if (char *clip = SDL_GetClipboardText())
  {
    text = clip;
    SDL_free (clip);
  }
  else
    text.clear();
}

void
RmlUiSystemInterface::ActivateKeyboard (
    Rml::Vector2f caret_position, float line_height)
{
  if (! m_window)
    return;

  // RmlUi provides caret coordinates in physical pixels,
  // while SDL3 expects logical window coordinates
  const float scale = SDL_GetWindowDisplayScale (m_window);
  const float inv_scale = (scale > 0.0f) ? (1.0f / scale) : 1.0f;

  SDL_Rect rect;
  rect.x = static_cast<int> (caret_position.x * inv_scale);
  rect.y = static_cast<int> (caret_position.y * inv_scale);
  rect.w = 1;
  rect.h = static_cast<int> (line_height * inv_scale);

  // Positions the system IME candidate window (used for inputting characters,
  // emojis, etc.)
  SDL_SetTextInputArea (m_window, &rect, 0);
  SDL_StartTextInput (m_window);
}

void
RmlUiSystemInterface::DeactivateKeyboard()
{
  if (m_window)
    SDL_StopTextInput (m_window);
}

bool
RmlUiSystemInterface::ProcessEvent (
    SDL_Window * /*window*/, Rml::Context *context, const SDL_Event &event)
{
  if (! context)
    return true;

  // float scale = window ? SDL_GetWindowDisplayScale(window) : 1.0f;
  // if (scale <= 0.0f) scale = 1.0f;
  const float scale = 1.0;

  const int mods = GetRmlKeyModifiers (SDL_GetModState());

  switch (event.type)
  {
    case SDL_EVENT_MOUSE_MOTION :
      {
        // If a more recent mouse movement event is already
        // in the SDL3 event queue, skip the current intermediate event
        // to avoid unnecessary UI load
        if (SDL_HasEvent (SDL_EVENT_MOUSE_MOTION))
          return true;

        return context->ProcessMouseMove (
            static_cast<int> (event.motion.x * scale),
            static_cast<int> (event.motion.y * scale),
            mods);
      }

    case SDL_EVENT_MOUSE_BUTTON_DOWN :
      context->ProcessMouseMove (
          static_cast<int> (event.button.x * scale),
          static_cast<int> (event.button.y * scale),
          mods);
      return context->ProcessMouseButtonDown (
          GetRmlMouseButton (event.button.button), mods);

    case SDL_EVENT_MOUSE_BUTTON_UP :
      context->ProcessMouseMove (
          static_cast<int> (event.button.x * scale),
          static_cast<int> (event.button.y * scale),
          mods);
      return context->ProcessMouseButtonUp (
          GetRmlMouseButton (event.button.button), mods);

    case SDL_EVENT_MOUSE_WHEEL :
      return context->ProcessMouseWheel (
          Rml::Vector2f (-event.wheel.x, -event.wheel.y), mods);

    case SDL_EVENT_WINDOW_MOUSE_LEAVE :
      context->ProcessMouseLeave();
      return true;

    case SDL_EVENT_KEY_DOWN :
      return context->ProcessKeyDown (ConvertSDLKey (event.key.key), mods);

    case SDL_EVENT_KEY_UP :
      return context->ProcessKeyUp (ConvertSDLKey (event.key.key), mods);

    case SDL_EVENT_TEXT_INPUT :
      return context->ProcessTextInput (Rml::String (event.text.text));

    default : break;
  }

  return true;
}

}  // namespace Fg
