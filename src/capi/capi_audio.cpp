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
#include "runtime/Factories.h"

#include "audio/Audio.h"
#include "audio/Source.h"
#include "common/Exception.h"
#include "common/Module.h"

namespace
{

love::audio::Audio *requireAudio()
{
	auto *audio = love::Module::getInstance<love::audio::Audio>(love::Module::M_AUDIO);
	if (audio == nullptr)
		throw love::Exception("Audio module is not initialized.");
	return audio;
}

love::audio::Source::Type toCppSourceType(love_SourceType source_type)
{
	switch (source_type)
	{
	case LOVE_SOURCE_DEFAULT:
	case LOVE_SOURCE_STREAM:
		return love::audio::Source::TYPE_STREAM;
	case LOVE_SOURCE_STATIC:
		return love::audio::Source::TYPE_STATIC;
	default:
		throw love::Exception("Invalid enum value: love_SourceType");
	}
}

love::audio::Source::Type toCppSourceTypeStr(const char *source_type)
{
	if (source_type == nullptr)
		return love::audio::Source::TYPE_STREAM;
	love::audio::Source::Type out = love::audio::Source::TYPE_STREAM;
	if (!love::audio::Source::getConstant(source_type, out))
		throw love::Exception("Invalid source type: %s", source_type);
	return out;
}

} // anonymous namespace

extern "C"
{

LOVE_API love_Source *love_audio_new_source_enum(const char *path, love_SourceType source_type)
{
	return love::runtime::ErrorState::guardReturn<love_Source *>(
		[path, source_type]() -> love_Source * {
			if (path == nullptr)
				throw love::Exception("Source path cannot be NULL.");
			auto *src = love::runtime::newSource(path, toCppSourceType(source_type));
			if (src != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_Source *>(static_cast<love::Object *>(src));
		},
		nullptr);
}

LOVE_API love_Source *love_audio_new_source_str(const char *path, const char *source_type)
{
	return love::runtime::ErrorState::guardReturn<love_Source *>(
		[path, source_type]() -> love_Source * {
			if (path == nullptr)
				throw love::Exception("Source path cannot be NULL.");
			auto *src = love::runtime::newSource(path, toCppSourceTypeStr(source_type));
			if (src != nullptr)
				love::runtime::Engine::trackObjectCreated();
			return reinterpret_cast<love_Source *>(static_cast<love::Object *>(src));
		},
		nullptr);
}

LOVE_API void love_audio_set_position(float x, float y, float z)
{
	love::runtime::ErrorState::guard([x, y, z]() {
		float pos[3] = { x, y, z };
		requireAudio()->setPosition(pos);
	});
}

LOVE_API uint8_t love_source_play(love_Source *src)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[src]() -> uint8_t {
			if (src == nullptr)
				throw love::Exception("Source cannot be NULL.");
			return static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->play() ? 1 : 0;
		},
		0);
}

LOVE_API void love_source_stop(love_Source *src)
{
	love::runtime::ErrorState::guard([src]() {
		if (src == nullptr)
			throw love::Exception("Source cannot be NULL.");
		static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->stop();
	});
}

LOVE_API void love_source_set_volume(love_Source *src, float vol)
{
	love::runtime::ErrorState::guard([src, vol]() {
		if (src == nullptr)
			throw love::Exception("Source cannot be NULL.");
		static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->setVolume(vol);
	});
}

LOVE_API void love_source_set_pitch(love_Source *src, float pitch)
{
	love::runtime::ErrorState::guard([src, pitch]() {
		if (src == nullptr)
			throw love::Exception("Source cannot be NULL.");
		static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->setPitch(pitch);
	});
}

LOVE_API void love_source_set_looping(love_Source *src, uint8_t loop)
{
	love::runtime::ErrorState::guard([src, loop]() {
		if (src == nullptr)
			throw love::Exception("Source cannot be NULL.");
		static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->setLooping(loop != 0);
	});
}

LOVE_API uint8_t love_source_is_playing(love_Source *src)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[src]() -> uint8_t {
			if (src == nullptr)
				throw love::Exception("Source cannot be NULL.");
			return static_cast<love::audio::Source *>(reinterpret_cast<love::Object *>(src))->isPlaying() ? 1 : 0;
		},
		0);
}

} // extern "C"
