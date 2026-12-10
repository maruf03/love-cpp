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
#include "runtime/Engine.h"
#include "runtime/ErrorState.h"

#include "common/Exception.h"
#include "common/Module.h"
#include "common/Variant.h"
#include "event/Event.h"
#include "filesystem/File.h"
#include "joystick/Joystick.h"
#include "sensor/Sensor.h"

// SDL
#include <SDL3/SDL_init.h>

// C++
#include <cstring>
#include <string>
#include <vector>

namespace
{

thread_local std::string tlsEventString;

love::event::Event *requireEvent()
{
	auto *ev = love::Module::getInstance<love::event::Event>(love::Module::M_EVENT);
	if (ev == nullptr)
		throw love::Exception("Event module is not initialized.");
	return ev;
}

std::string variantToString(const love::Variant &v)
{
	switch (v.getType())
	{
	case love::Variant::STRING:
		return std::string(v.getData().string->str, v.getData().string->len);
	case love::Variant::SMALLSTRING:
		return std::string(v.getData().smallstring.str, v.getData().smallstring.len);
	default:
		return std::string();
	}
}

double variantToNumber(const love::Variant &v, double fallback = 0.0)
{
	if (v.getType() == love::Variant::NUMBER)
		return v.getData().number;
	return fallback;
}

bool variantToBool(const love::Variant &v, bool fallback = false)
{
	if (v.getType() == love::Variant::BOOLEAN)
		return v.getData().boolean;
	return fallback;
}

int32_t getJoystickId(const love::Variant &v)
{
	if (v.getType() == love::Variant::LOVEOBJECT)
	{
		auto *stick = static_cast<love::joystick::Joystick *>(v.getData().objectproxy.object);
		if (stick != nullptr)
			return static_cast<int32_t>(stick->getID());
	}
	return 0;
}

int32_t translateTouchType(const std::string &s)
{
	if (s == "touchscreen")
		return 1;
	if (s == "indirect")
		return 2;
	if (s == "indirectabsolute")
		return 3;
	return 0;
}

int32_t translateDisplayOrientation(const std::string &s)
{
	if (s == "landscape")
		return 1;
	if (s == "landscapeflipped")
		return 2;
	if (s == "portrait")
		return 3;
	if (s == "portraitflipped")
		return 4;
	return 0;
}

void modalDrawTrampoline(void *context, love::Variant *, love::Variant *)
{
	auto cb = reinterpret_cast<love_ModalDrawCallback>(context);
	// Context stores callback; userdata is stored in tls/static via ModalDrawWrapper.
	(void)cb;
}

struct ModalDrawState
{
	love_ModalDrawCallback cb = nullptr;
	void *userdata = nullptr;
};

ModalDrawState gModalDrawState;

void modalDrawCallbackWrapper(void *context, love::Variant *, love::Variant *)
{
	auto *state = static_cast<ModalDrawState *>(context);
	if (state != nullptr && state->cb != nullptr)
		state->cb(state->userdata);
}

bool convertMessage(const love::event::Message *msg, love_Event &out)
{
	std::memset(&out, 0, sizeof(out));
	tlsEventString.clear();

	const std::string &name = msg->name;
	const auto &args = msg->args;

	if (name == "quit")
	{
		out.type = LOVE_EVENT_QUIT;
		if (!args.empty())
		{
			if (args[0].getType() == love::Variant::NUMBER)
				out.data.quit.exit_code = static_cast<int32_t>(args[0].getData().number);
			else if (variantToString(args[0]) == "restart")
				out.data.quit.is_restart = 1;
		}
		if (args.size() >= 2)
		{
			if (args[1].getType() == love::Variant::BOOLEAN)
				out.data.quit.is_restart = args[1].getData().boolean ? 1 : 0;
			else if (variantToString(args[1]) == "restart")
				out.data.quit.is_restart = 1;
		}
		return true;
	}
	else if (name == "keypressed" || name == "keyreleased")
	{
		out.type = (name == "keypressed") ? LOVE_EVENT_KEY_PRESSED : LOVE_EVENT_KEY_RELEASED;
		if (args.size() >= 1)
			out.data.key.key = static_cast<int32_t>(love_key_from_string(variantToString(args[0]).c_str()));
		if (args.size() >= 2)
			out.data.key.scancode = static_cast<int32_t>(love_scancode_from_string(variantToString(args[1]).c_str()));
		if (args.size() >= 3)
			out.data.key.is_repeat = variantToBool(args[2]) ? 1 : 0;
		return true;
	}
	else if (name == "textinput")
	{
		out.type = LOVE_EVENT_TEXT_INPUT;
		if (!args.empty())
			tlsEventString = variantToString(args[0]);
		out.data.text.start = 0;
		out.data.text.length = static_cast<int32_t>(tlsEventString.size());
		return true;
	}
	else if (name == "textedited")
	{
		out.type = LOVE_EVENT_TEXT_EDITED;
		if (args.size() >= 1)
			tlsEventString = variantToString(args[0]);
		if (args.size() >= 2)
			out.data.text.start = static_cast<int32_t>(variantToNumber(args[1]));
		if (args.size() >= 3)
			out.data.text.length = static_cast<int32_t>(variantToNumber(args[2]));
		return true;
	}
	else if (name == "mousemoved")
	{
		out.type = LOVE_EVENT_MOUSE_MOVED;
		if (args.size() >= 1) out.data.mouse.x = variantToNumber(args[0]);
		if (args.size() >= 2) out.data.mouse.y = variantToNumber(args[1]);
		if (args.size() >= 3) out.data.mouse.dx = variantToNumber(args[2]);
		if (args.size() >= 4) out.data.mouse.dy = variantToNumber(args[3]);
		if (args.size() >= 5) out.data.mouse.is_touch = variantToBool(args[4]) ? 1 : 0;
		return true;
	}
	else if (name == "mousepressed" || name == "mousereleased")
	{
		out.type = (name == "mousepressed") ? LOVE_EVENT_MOUSE_PRESSED : LOVE_EVENT_MOUSE_RELEASED;
		if (args.size() >= 1) out.data.mouse.x = variantToNumber(args[0]);
		if (args.size() >= 2) out.data.mouse.y = variantToNumber(args[1]);
		if (args.size() >= 3) out.data.mouse.button = static_cast<int32_t>(variantToNumber(args[2]));
		if (args.size() >= 4) out.data.mouse.is_touch = variantToBool(args[3]) ? 1 : 0;
		if (args.size() >= 5) out.data.mouse.clicks = static_cast<int32_t>(variantToNumber(args[4]));
		return true;
	}
	else if (name == "mousefocus")
	{
		out.type = LOVE_EVENT_MOUSE_FOCUS;
		if (!args.empty())
			out.data.flag.state = variantToBool(args[0]) ? 1 : 0;
		return true;
	}
	else if (name == "wheelmoved")
	{
		out.type = LOVE_EVENT_WHEEL_MOVED;
		if (args.size() >= 1) out.data.mouse.dx = variantToNumber(args[0]);
		if (args.size() >= 2) out.data.mouse.dy = variantToNumber(args[1]);
		return true;
	}
	else if (name == "touchpressed" || name == "touchreleased" || name == "touchmoved")
	{
		if (name == "touchpressed")
			out.type = LOVE_EVENT_TOUCH_PRESSED;
		else if (name == "touchreleased")
			out.type = LOVE_EVENT_TOUCH_RELEASED;
		else
			out.type = LOVE_EVENT_TOUCH_MOVED;

		if (args.size() >= 1 && args[0].getType() == love::Variant::LUSERDATA)
			out.data.touch.id = static_cast<int64_t>(reinterpret_cast<intptr_t>(args[0].getData().userdata));
		if (args.size() >= 2) out.data.touch.x = variantToNumber(args[1]);
		if (args.size() >= 3) out.data.touch.y = variantToNumber(args[2]);
		if (args.size() >= 4) out.data.touch.dx = variantToNumber(args[3]);
		if (args.size() >= 5) out.data.touch.dy = variantToNumber(args[4]);
		if (args.size() >= 6) out.data.touch.pressure = variantToNumber(args[5]);
		if (args.size() >= 7) out.data.touch.type = translateTouchType(variantToString(args[6]));
		return true;
	}
	else if (name == "joystickadded" || name == "joystickremoved")
	{
		out.type = (name == "joystickadded") ? LOVE_EVENT_JOYSTICK_ADDED : LOVE_EVENT_JOYSTICK_REMOVED;
		if (!args.empty())
			out.data.joystick.joystick_id = getJoystickId(args[0]);
		return true;
	}
	else if (name == "joystickpressed" || name == "joystickreleased")
	{
		out.type = (name == "joystickpressed") ? LOVE_EVENT_JOYSTICK_PRESSED : LOVE_EVENT_JOYSTICK_RELEASED;
		if (args.size() >= 1) out.data.joystick.joystick_id = getJoystickId(args[0]);
		if (args.size() >= 2) out.data.joystick.button_or_axis = static_cast<int32_t>(variantToNumber(args[1]));
		return true;
	}
	else if (name == "joystickaxis")
	{
		out.type = LOVE_EVENT_JOYSTICK_AXIS;
		if (args.size() >= 1) out.data.joystick.joystick_id = getJoystickId(args[0]);
		if (args.size() >= 2) out.data.joystick.button_or_axis = static_cast<int32_t>(variantToNumber(args[1]));
		if (args.size() >= 3) out.data.joystick.value = static_cast<float>(variantToNumber(args[2]));
		return true;
	}
	else if (name == "joystickhat")
	{
		out.type = LOVE_EVENT_JOYSTICK_HAT;
		if (args.size() >= 1) out.data.joystick.joystick_id = getJoystickId(args[0]);
		if (args.size() >= 2) out.data.joystick.hat = static_cast<int32_t>(variantToNumber(args[1]));
		if (args.size() >= 3) out.data.joystick.button_or_axis = static_cast<int32_t>(love_joystick_hat_from_string(variantToString(args[2]).c_str()));
		return true;
	}
	else if (name == "gamepadpressed" || name == "gamepadreleased")
	{
		out.type = (name == "gamepadpressed") ? LOVE_EVENT_GAMEPAD_PRESSED : LOVE_EVENT_GAMEPAD_RELEASED;
		if (args.size() >= 1) out.data.joystick.joystick_id = getJoystickId(args[0]);
		if (args.size() >= 2)
		{
			love::joystick::Joystick::GamepadButton btn = love::joystick::Joystick::GAMEPAD_BUTTON_INVALID;
			if (love::joystick::Joystick::getConstant(variantToString(args[1]).c_str(), btn))
				out.data.joystick.button_or_axis = static_cast<int32_t>(btn);
		}
		return true;
	}
	else if (name == "gamepadaxis")
	{
		out.type = LOVE_EVENT_GAMEPAD_AXIS;
		if (args.size() >= 1) out.data.joystick.joystick_id = getJoystickId(args[0]);
		if (args.size() >= 2)
		{
			love::joystick::Joystick::GamepadAxis axis = love::joystick::Joystick::GAMEPAD_AXIS_INVALID;
			if (love::joystick::Joystick::getConstant(variantToString(args[1]).c_str(), axis))
				out.data.joystick.button_or_axis = static_cast<int32_t>(axis);
		}
		if (args.size() >= 3) out.data.joystick.value = static_cast<float>(variantToNumber(args[2]));
		return true;
	}
	else if (name == "resize")
	{
		out.type = LOVE_EVENT_WINDOW_RESIZED;
		if (args.size() >= 1) out.data.window.width = static_cast<int32_t>(variantToNumber(args[0]));
		if (args.size() >= 2) out.data.window.height = static_cast<int32_t>(variantToNumber(args[1]));
		return true;
	}
	else if (name == "focus")
	{
		out.type = LOVE_EVENT_WINDOW_FOCUS;
		if (!args.empty()) out.data.flag.state = variantToBool(args[0]) ? 1 : 0;
		return true;
	}
	else if (name == "visible")
	{
		out.type = LOVE_EVENT_WINDOW_VISIBLE;
		if (!args.empty()) out.data.flag.state = variantToBool(args[0]) ? 1 : 0;
		return true;
	}
	else if (name == "exposed")
	{
		out.type = LOVE_EVENT_WINDOW_EXPOSED;
		return true;
	}
	else if (name == "occluded")
	{
		out.type = LOVE_EVENT_WINDOW_OCCLUDED;
		return true;
	}
	else if (name == "displayrotated")
	{
		out.type = LOVE_EVENT_DISPLAY_ROTATED;
		if (args.size() >= 1) out.data.window.display_index = static_cast<int32_t>(variantToNumber(args[0]));
		if (args.size() >= 2) out.data.window.orientation = translateDisplayOrientation(variantToString(args[1]));
		return true;
	}
	else if (name == "filedropped")
	{
		out.type = LOVE_EVENT_FILE_DROPPED;
		if (args.size() >= 1 && args[0].getType() == love::Variant::LOVEOBJECT)
		{
			auto *f = static_cast<love::filesystem::File *>(args[0].getData().objectproxy.object);
			if (f != nullptr)
			{
				f->retain();
				love::runtime::Engine::trackObjectCreated();
				out.data.drop.file = reinterpret_cast<love_File *>(static_cast<love::Object *>(f));
			}
		}
		if (args.size() >= 2) out.data.drop.x = variantToNumber(args[1]);
		if (args.size() >= 3) out.data.drop.y = variantToNumber(args[2]);
		return true;
	}
	else if (name == "directorydropped")
	{
		out.type = LOVE_EVENT_DIRECTORY_DROPPED;
		if (args.size() >= 1) tlsEventString = variantToString(args[0]);
		if (args.size() >= 2) out.data.drop.x = variantToNumber(args[1]);
		if (args.size() >= 3) out.data.drop.y = variantToNumber(args[2]);
		return true;
	}
	else if (name == "dropbegan")
	{
		out.type = LOVE_EVENT_DROP_BEGAN;
		return true;
	}
	else if (name == "dropmoved")
	{
		out.type = LOVE_EVENT_DROP_MOVED;
		if (args.size() >= 1) out.data.drop.x = variantToNumber(args[0]);
		if (args.size() >= 2) out.data.drop.y = variantToNumber(args[1]);
		return true;
	}
	else if (name == "dropcompleted")
	{
		out.type = LOVE_EVENT_DROP_COMPLETED;
		if (args.size() >= 1) out.data.drop.x = variantToNumber(args[0]);
		if (args.size() >= 2) out.data.drop.y = variantToNumber(args[1]);
		return true;
	}
	else if (name == "lowmemory")
	{
		out.type = LOVE_EVENT_LOW_MEMORY;
		return true;
	}
	else if (name == "localechanged")
	{
		out.type = LOVE_EVENT_LOCALE_CHANGED;
		return true;
	}
	else if (name == "themechanged")
	{
		out.type = LOVE_EVENT_THEME_CHANGED;
		return true;
	}
	else if (name == "audiodisconnected")
	{
		out.type = LOVE_EVENT_AUDIO_DISCONNECTED;
		return true;
	}
	else if (name == "sensorupdated")
	{
		out.type = LOVE_EVENT_SENSOR_UPDATED;
		if (args.size() >= 1)
		{
			love::sensor::Sensor::SensorType st = love::sensor::Sensor::SENSOR_MAX_ENUM;
			if (love::sensor::Sensor::getConstant(variantToString(args[0]).c_str(), st))
				out.data.sensor.sensor_type = static_cast<int32_t>(st);
		}
		if (args.size() >= 2) out.data.sensor.x = static_cast<float>(variantToNumber(args[1]));
		if (args.size() >= 3) out.data.sensor.y = static_cast<float>(variantToNumber(args[2]));
		if (args.size() >= 4) out.data.sensor.z = static_cast<float>(variantToNumber(args[3]));
		return true;
	}

	return false;
}

} // anonymous namespace

extern "C"
{

LOVE_API void love_event_pump(void)
{
	love::runtime::ErrorState::guard([]() {
		requireEvent()->pump();
	});
}

LOVE_API uint8_t love_event_poll(love_Event *out_event)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[out_event]() -> uint8_t {
			auto *ev = requireEvent();
			love::event::Message *msg = nullptr;
			while (ev->poll(msg))
			{
				love::StrongRef<love::event::Message> ref(msg, love::Acquire::NORETAIN);
				love_Event converted;
				if (convertMessage(msg, converted))
				{
					if (out_event != nullptr)
						*out_event = converted;
					return 1;
				}
			}
			return 0;
		},
		0);
}

LOVE_API const char *love_event_get_string(size_t *out_len)
{
	if (out_len != nullptr)
		*out_len = tlsEventString.size();
	return tlsEventString.c_str();
}

LOVE_API void love_event_clear(void)
{
	love::runtime::ErrorState::guard([]() {
		requireEvent()->clear();
	});
}

LOVE_API void love_event_quit(int32_t exit_code, uint8_t is_restart)
{
	love::runtime::ErrorState::guard([exit_code, is_restart]() {
		auto *ev = love::Module::getInstance<love::event::Event>(love::Module::M_EVENT);
		if (ev == nullptr)
			throw love::Exception("Event module is not initialized.");
		std::vector<love::Variant> args;
		args.emplace_back(static_cast<double>(exit_code));
		args.emplace_back(is_restart != 0);
		love::StrongRef<love::event::Message> msg(new love::event::Message("quit", args), love::Acquire::NORETAIN);
		ev->push(msg);
	});
}

LOVE_API void love_event_set_modal_draw(love_ModalDrawCallback cb, void *userdata)
{
	love::runtime::ErrorState::guard([cb, userdata]() {
		if (!SDL_IsMainThread())
			throw love::Exception("love_event_set_modal_draw() must be called on the main thread.");

		auto *ev = requireEvent();
		gModalDrawState.cb = cb;
		gModalDrawState.userdata = userdata;
		if (cb != nullptr)
			ev->setModalDrawData({ modalDrawCallbackWrapper, nullptr, &gModalDrawState });
		else
			ev->setModalDrawData({ nullptr, nullptr, nullptr });
	});
}

} // extern "C"
