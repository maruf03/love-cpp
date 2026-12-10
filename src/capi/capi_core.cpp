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

#include "common/Data.h"
#include "common/Exception.h"
#include "common/Module.h"
#include "common/Object.h"
#include "common/types.h"
#include "common/version.h"

#include "audio/Source.h"
#include "filesystem/File.h"
#include "filesystem/FileData.h"
#include "graphics/Drawable.h"
#include "graphics/Font.h"
#include "graphics/Quad.h"
#include "graphics/Shader.h"
#include "graphics/SpriteBatch.h"
#include "graphics/Texture.h"
#include "image/ImageData.h"
#include "timer/Timer.h"

namespace
{

love::Type *detectObjectType(love::Object *obj)
{
	if (dynamic_cast<love::graphics::Texture *>(obj))
		return &love::graphics::Texture::type;
	if (dynamic_cast<love::graphics::SpriteBatch *>(obj))
		return &love::graphics::SpriteBatch::type;
	if (dynamic_cast<love::graphics::Quad *>(obj))
		return &love::graphics::Quad::type;
	if (dynamic_cast<love::graphics::Font *>(obj))
		return &love::graphics::Font::type;
	if (dynamic_cast<love::graphics::Shader *>(obj))
		return &love::graphics::Shader::type;
	if (dynamic_cast<love::image::ImageData *>(obj))
		return &love::image::ImageData::type;
	if (dynamic_cast<love::audio::Source *>(obj))
		return &love::audio::Source::type;
	if (dynamic_cast<love::filesystem::File *>(obj))
		return &love::filesystem::File::type;
	if (dynamic_cast<love::filesystem::FileData *>(obj))
		return &love::filesystem::FileData::type;
	if (dynamic_cast<love::graphics::Drawable *>(obj))
		return &love::graphics::Drawable::type;
	if (dynamic_cast<love::Data *>(obj))
		return &love::Data::type;
	return &love::Object::type;
}

love::timer::Timer *requireTimer()
{
	auto *tmr = love::Module::getInstance<love::timer::Timer>(love::Module::M_TIMER);
	if (tmr == nullptr)
		throw love::Exception("Timer module is not initialized.");
	return tmr;
}

} // anonymous namespace

extern "C"
{

LOVE_API void love_get_version(int *major, int *minor, int *revision, const char **codename)
{
	if (major != nullptr)
		*major = love::VERSION_MAJOR;
	if (minor != nullptr)
		*minor = love::VERSION_MINOR;
	if (revision != nullptr)
		*revision = love::VERSION_REV;
	if (codename != nullptr)
		*codename = love::VERSION_CODENAME;
}

LOVE_API uint8_t love_init(const love_Config *conf)
{
	return love::runtime::Engine::init(conf) ? 1 : 0;
}

LOVE_API void love_quit(void)
{
	love::runtime::ErrorState::guard([]() {
		love::runtime::Engine::quit();
	});
}

LOVE_API void love_retain(void *obj)
{
	if (obj == nullptr)
		return;
	love::runtime::ErrorState::guard([obj]() {
		static_cast<love::Object *>(obj)->retain();
		love::runtime::Engine::trackObjectRetained();
	});
}

LOVE_API void love_release(void *obj)
{
	if (obj == nullptr)
		return;
	love::runtime::ErrorState::guard([obj]() {
		static_cast<love::Object *>(obj)->release();
		love::runtime::Engine::trackObjectReleased();
	});
}

LOVE_API const char *love_object_type(void *obj)
{
	if (obj == nullptr)
		return nullptr;
	return love::runtime::ErrorState::guardReturn<const char *>(
		[obj]() -> const char * {
			return detectObjectType(static_cast<love::Object *>(obj))->getName();
		},
		nullptr);
}

LOVE_API uint8_t love_object_type_of(void *obj, const char *type_name)
{
	if (obj == nullptr || type_name == nullptr)
		return 0;
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[obj, type_name]() -> uint8_t {
			love::Type *target = love::Type::byName(type_name);
			if (target == nullptr)
				return 0;
			love::Type *actual = detectObjectType(static_cast<love::Object *>(obj));
			return actual->isa(*target) ? 1 : 0;
		},
		0);
}

LOVE_API const char *love_get_error(void)
{
	return love::runtime::ErrorState::getError();
}

LOVE_API void love_clear_error(void)
{
	love::runtime::ErrorState::clearError();
}

LOVE_API void love_set_error_callback(love_ErrorCallback cb, void *userdata)
{
	love::runtime::ErrorState::setErrorCallback(cb, userdata);
}

LOVE_API double love_timer_step(void)
{
	return love::runtime::ErrorState::guardReturn<double>(
		[]() -> double {
			return requireTimer()->step();
		},
		0.0);
}

LOVE_API double love_timer_get_delta(void)
{
	return love::runtime::ErrorState::guardReturn<double>(
		[]() -> double {
			return requireTimer()->getDelta();
		},
		0.0);
}

LOVE_API double love_timer_get_average_delta(void)
{
	return love::runtime::ErrorState::guardReturn<double>(
		[]() -> double {
			return requireTimer()->getAverageDelta();
		},
		0.0);
}

LOVE_API int32_t love_timer_get_fps(void)
{
	return love::runtime::ErrorState::guardReturn<int32_t>(
		[]() -> int32_t {
			return static_cast<int32_t>(requireTimer()->getFPS());
		},
		0);
}

LOVE_API double love_timer_get_time(void)
{
	return love::runtime::ErrorState::guardReturn<double>(
		[]() -> double {
			return love::timer::Timer::getTime();
		},
		0.0);
}

LOVE_API void love_timer_sleep(double seconds)
{
	love::runtime::ErrorState::guard([seconds]() {
		requireTimer()->sleep(seconds);
	});
}

} // extern "C"
