/**
 * Copyright (c) 2006-2026 LOVE Development Team
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

// LOVE
#include <love/liblove.h>
#include "runtime/Config.h"
#include "runtime/ErrorState.h"

#include "common/Exception.h"
#include "common/Module.h"
#include "image/ImageData.h"
#include "keyboard/Keyboard.h"
#include "mouse/Mouse.h"
#include "window/Window.h"

// C++
#include <vector>

namespace
{

love::window::Window *requireWindow()
{
	auto *win = love::Module::getInstance<love::window::Window>(love::Module::M_WINDOW);
	if (win == nullptr)
		throw love::Exception("Window module is not initialized.");
	return win;
}

love::keyboard::Keyboard *requireKeyboard()
{
	auto *kb = love::Module::getInstance<love::keyboard::Keyboard>(love::Module::M_KEYBOARD);
	if (kb == nullptr)
		throw love::Exception("Keyboard module is not initialized.");
	return kb;
}

love::mouse::Mouse *requireMouse()
{
	auto *m = love::Module::getInstance<love::mouse::Mouse>(love::Module::M_MOUSE);
	if (m == nullptr)
		throw love::Exception("Mouse module is not initialized.");
	return m;
}

love::keyboard::Keyboard::Key toCppKey(love_Key key)
{
	if (key == LOVE_KEY_UNKNOWN)
		throw love::Exception("Invalid enum value: love_Key");
	const char *str = love_key_to_string(key);
	if (str == nullptr)
		throw love::Exception("Invalid enum value: love_Key");
	love::keyboard::Keyboard::Key cppKey = love::keyboard::Keyboard::KEY_UNKNOWN;
	if (!love::keyboard::Keyboard::getConstant(str, cppKey))
		throw love::Exception("Invalid key: %s", str);
	return cppKey;
}

love::keyboard::Keyboard::Scancode toCppScancode(love_Scancode sc)
{
	if (sc == LOVE_SCANCODE_UNKNOWN)
		throw love::Exception("Invalid enum value: love_Scancode");
	const char *str = love_scancode_to_string(sc);
	if (str == nullptr)
		throw love::Exception("Invalid enum value: love_Scancode");
	love::keyboard::Keyboard::Scancode cppSc = love::keyboard::Keyboard::SCANCODE_UNKNOWN;
	if (!love::keyboard::Keyboard::getConstant(str, cppSc))
		throw love::Exception("Invalid scancode: %s", str);
	return cppSc;
}

love::window::Window::MessageBoxType toCppMessageBoxType(love_MessageBoxType type)
{
	switch (type)
	{
	case LOVE_MESSAGEBOX_ERROR:
		return love::window::Window::MESSAGEBOX_ERROR;
	case LOVE_MESSAGEBOX_WARNING:
		return love::window::Window::MESSAGEBOX_WARNING;
	case LOVE_MESSAGEBOX_INFO:
		return love::window::Window::MESSAGEBOX_INFO;
	default:
		throw love::Exception("Invalid enum value: love_MessageBoxType");
	}
}

} // anonymous namespace

extern "C"
{

LOVE_API uint8_t love_window_set_mode(int32_t width, int32_t height, const love_WindowSettings *settings)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[width, height, settings]() -> uint8_t {
			auto *win = requireWindow();
			int w = width;
			int h = height;
			love::window::WindowSettings ws;
			if (settings != nullptr)
			{
				int sw = 0, sh = 0;
				love::runtime::Config::toWindowSettings(settings, sw, sh, ws);
				if (w <= 0) w = sw;
				if (h <= 0) h = sh;
			}
			else
			{
				if (w <= 0) w = 800;
				if (h <= 0) h = 600;
			}
			return win->setWindow(w, h, &ws) ? 1 : 0;
		},
		0);
}

LOVE_API void love_window_get_mode(int32_t *w, int32_t *h, love_WindowSettings *out_settings)
{
	love::runtime::ErrorState::guard([w, h, out_settings]() {
		int width = 0;
		int height = 0;
		love::window::WindowSettings ws;
		requireWindow()->getWindow(width, height, ws);
		if (w != nullptr)
			*w = static_cast<int32_t>(width);
		if (h != nullptr)
			*h = static_cast<int32_t>(height);
		if (out_settings != nullptr)
			love::runtime::Config::fromWindowSettings(width, height, ws, *out_settings);
	});
}

LOVE_API void love_window_set_title(const char *title)
{
	love::runtime::ErrorState::guard([title]() {
		requireWindow()->setWindowTitle(title != nullptr ? title : "");
	});
}

LOVE_API void love_window_get_size(int32_t *w, int32_t *h)
{
	love::runtime::ErrorState::guard([w, h]() {
		auto *win = requireWindow();
		if (w != nullptr)
			*w = static_cast<int32_t>(win->getWidth());
		if (h != nullptr)
			*h = static_cast<int32_t>(win->getHeight());
	});
}

LOVE_API float love_window_get_dpi_scale(void)
{
	return love::runtime::ErrorState::guardReturn<float>(
		[]() -> float {
			return static_cast<float>(requireWindow()->getDPIScale());
		},
		1.0f);
}

LOVE_API int32_t love_window_get_display_count(void)
{
	return love::runtime::ErrorState::guardReturn<int32_t>(
		[]() -> int32_t {
			return static_cast<int32_t>(requireWindow()->getDisplayCount());
		},
		0);
}

LOVE_API uint8_t love_window_set_icon(love_ImageData *icon)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[icon]() -> uint8_t {
			auto *imgd = reinterpret_cast<love::image::ImageData *>(icon);
			return requireWindow()->setIcon(imgd) ? 1 : 0;
		},
		0);
}

LOVE_API int32_t love_window_show_message_box_enum(const char *title, const char *message, love_MessageBoxType type, uint8_t attach)
{
	return love::runtime::ErrorState::guardReturn<int32_t>(
		[title, message, type, attach]() -> int32_t {
			auto cppType = toCppMessageBoxType(type);
			bool ok = requireWindow()->showMessageBox(
				title != nullptr ? title : "",
				message != nullptr ? message : "",
				cppType,
				attach != 0);
			return ok ? 1 : 0;
		},
		0);
}

LOVE_API int32_t love_window_show_message_box_str(const char *title, const char *message, const char *type, uint8_t attach)
{
	return love::runtime::ErrorState::guardReturn<int32_t>(
		[title, message, type, attach]() -> int32_t {
			love::window::Window::MessageBoxType cppType = love::window::Window::MESSAGEBOX_INFO;
			if (type != nullptr && !love::window::Window::getConstant(type, cppType))
				throw love::Exception("Invalid message box type: %s", type);
			bool ok = requireWindow()->showMessageBox(
				title != nullptr ? title : "",
				message != nullptr ? message : "",
				cppType,
				attach != 0);
			return ok ? 1 : 0;
		},
		0);
}

LOVE_API void love_keyboard_set_key_repeat(uint8_t enable)
{
	love::runtime::ErrorState::guard([enable]() {
		requireKeyboard()->setKeyRepeat(enable != 0);
	});
}

LOVE_API uint8_t love_keyboard_has_key_repeat(void)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[]() -> uint8_t {
			return requireKeyboard()->hasKeyRepeat() ? 1 : 0;
		},
		0);
}

LOVE_API void love_keyboard_set_text_input(uint8_t enable)
{
	love::runtime::ErrorState::guard([enable]() {
		requireKeyboard()->setTextInput(enable != 0);
	});
}

LOVE_API uint8_t love_keyboard_is_down_enum(love_Key key)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[key]() -> uint8_t {
			std::vector<love::keyboard::Keyboard::Key> list = { toCppKey(key) };
			return requireKeyboard()->isDown(list) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_keyboard_is_down_str(const char *key)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[key]() -> uint8_t {
			if (key == nullptr)
				throw love::Exception("Invalid key: NULL");
			love::keyboard::Keyboard::Key cppKey = love::keyboard::Keyboard::KEY_UNKNOWN;
			if (!love::keyboard::Keyboard::getConstant(key, cppKey))
				throw love::Exception("Invalid key: %s", key);
			std::vector<love::keyboard::Keyboard::Key> list = { cppKey };
			return requireKeyboard()->isDown(list) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_keyboard_is_scancode_down_enum(love_Scancode scancode)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[scancode]() -> uint8_t {
			std::vector<love::keyboard::Keyboard::Scancode> list = { toCppScancode(scancode) };
			return requireKeyboard()->isScancodeDown(list) ? 1 : 0;
		},
		0);
}

LOVE_API uint8_t love_keyboard_is_scancode_down_str(const char *scancode)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[scancode]() -> uint8_t {
			if (scancode == nullptr)
				throw love::Exception("Invalid scancode: NULL");
			love::keyboard::Keyboard::Scancode cppSc = love::keyboard::Keyboard::SCANCODE_UNKNOWN;
			if (!love::keyboard::Keyboard::getConstant(scancode, cppSc))
				throw love::Exception("Invalid scancode: %s", scancode);
			std::vector<love::keyboard::Keyboard::Scancode> list = { cppSc };
			return requireKeyboard()->isScancodeDown(list) ? 1 : 0;
		},
		0);
}

LOVE_API love_Key love_keyboard_get_key_from_scancode_enum(love_Scancode sc)
{
	return love::runtime::ErrorState::guardReturn<love_Key>(
		[sc]() -> love_Key {
			auto cppSc = toCppScancode(sc);
			auto cppKey = requireKeyboard()->getKeyFromScancode(cppSc);
			const char *str = nullptr;
			if (!love::keyboard::Keyboard::getConstant(cppKey, str))
				return LOVE_KEY_UNKNOWN;
			return love_key_from_string(str);
		},
		LOVE_KEY_UNKNOWN);
}

LOVE_API love_Key love_keyboard_get_key_from_scancode_str(const char *sc)
{
	return love::runtime::ErrorState::guardReturn<love_Key>(
		[sc]() -> love_Key {
			if (sc == nullptr)
				throw love::Exception("Invalid scancode: NULL");
			love::keyboard::Keyboard::Scancode cppSc = love::keyboard::Keyboard::SCANCODE_UNKNOWN;
			if (!love::keyboard::Keyboard::getConstant(sc, cppSc))
				throw love::Exception("Invalid scancode: %s", sc);
			auto cppKey = requireKeyboard()->getKeyFromScancode(cppSc);
			const char *str = nullptr;
			if (!love::keyboard::Keyboard::getConstant(cppKey, str))
				return LOVE_KEY_UNKNOWN;
			return love_key_from_string(str);
		},
		LOVE_KEY_UNKNOWN);
}

LOVE_API love_Scancode love_keyboard_get_scancode_from_key_enum(love_Key k)
{
	return love::runtime::ErrorState::guardReturn<love_Scancode>(
		[k]() -> love_Scancode {
			auto cppKey = toCppKey(k);
			auto cppSc = requireKeyboard()->getScancodeFromKey(cppKey);
			const char *str = nullptr;
			if (!love::keyboard::Keyboard::getConstant(cppSc, str))
				return LOVE_SCANCODE_UNKNOWN;
			return love_scancode_from_string(str);
		},
		LOVE_SCANCODE_UNKNOWN);
}

LOVE_API love_Scancode love_keyboard_get_scancode_from_key_str(const char *k)
{
	return love::runtime::ErrorState::guardReturn<love_Scancode>(
		[k]() -> love_Scancode {
			if (k == nullptr)
				throw love::Exception("Invalid key: NULL");
			love::keyboard::Keyboard::Key cppKey = love::keyboard::Keyboard::KEY_UNKNOWN;
			if (!love::keyboard::Keyboard::getConstant(k, cppKey))
				throw love::Exception("Invalid key: %s", k);
			auto cppSc = requireKeyboard()->getScancodeFromKey(cppKey);
			const char *str = nullptr;
			if (!love::keyboard::Keyboard::getConstant(cppSc, str))
				return LOVE_SCANCODE_UNKNOWN;
			return love_scancode_from_string(str);
		},
		LOVE_SCANCODE_UNKNOWN);
}

LOVE_API void love_mouse_get_position(double *x, double *y)
{
	love::runtime::ErrorState::guard([x, y]() {
		double mx = 0.0;
		double my = 0.0;
		requireMouse()->getPosition(mx, my);
		if (x != nullptr) *x = mx;
		if (y != nullptr) *y = my;
	});
}

LOVE_API void love_mouse_set_position(double x, double y)
{
	love::runtime::ErrorState::guard([x, y]() {
		requireMouse()->setPosition(x, y);
	});
}

LOVE_API uint8_t love_mouse_is_down(int32_t button)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[button]() -> uint8_t {
			std::vector<int> buttons = { static_cast<int>(button) };
			return requireMouse()->isDown(buttons) ? 1 : 0;
		},
		0);
}

} // extern "C"
