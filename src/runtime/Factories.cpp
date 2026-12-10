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
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 **/

// LOVE
#include "Factories.h"
#include "common/Exception.h"
#include "common/Object.h"
#include "audio/null/Audio.h"
#include "audio/openal/Audio.h"
#include "data/DataStream.h"
#include "event/sdl/Event.h"
#include "filesystem/physfs/Filesystem.h"
#include "font/freetype/Font.h"
#include "joystick/sdl/JoystickModule.h"
#include "keyboard/sdl/Keyboard.h"
#include "mouse/sdl/Mouse.h"
#include "sensor/sdl/Sensor.h"
#include "sound/lullaby/Sound.h"
#include "system/sdl/System.h"
#include "touch/sdl/Touch.h"
#include "video/theora/Video.h"
#include "window/sdl/Window.h"

// SDL
#include <SDL3/SDL.h>

// C++
#include <cstdlib>
#include <cstring>
#include <vector>

namespace love
{
namespace runtime
{

namespace
{

template <typename Base, typename Impl>
Base *createOrRetainModule(love::Module::ModuleType type)
{
	Base *instance = love::Module::getInstance<Base>(type);
	if (instance != nullptr)
		instance->retain();
	else
		instance = new Impl();
	return instance;
}

template <typename T>
T *requireModule(love::Module::ModuleType type, const char *name)
{
	T *instance = love::Module::getInstance<T>(type);
	if (instance == nullptr)
		throw love::Exception("The %s module is not initialized.", name);
	return instance;
}

love::sound::Decoder *newDecoderFromFile(love::filesystem::File *file, love::sound::Decoder::StreamSource streamSource)
{
	auto soundmodule = requireModule<love::sound::Sound>(love::Module::M_SOUND, "love.sound");

	StrongRef<love::Stream> stream;
	if (streamSource == love::sound::Decoder::STREAM_FILE)
	{
		file->open(love::filesystem::File::MODE_READ);
		stream.set(file);
	}
	else
	{
		StrongRef<love::filesystem::FileData> data(file->read(), Acquire::NORETAIN);
		stream.set(new love::data::DataStream(data), Acquire::NORETAIN);
	}

	return soundmodule->newDecoder(stream, love::sound::Decoder::DEFAULT_BUFFER_SIZE);
}

void resolveShaderStage(love::filesystem::Filesystem *fs, const char *arg, std::vector<std::string> &stages)
{
	if (arg == nullptr)
		return;

	size_t slen = std::strlen(arg);
	love::filesystem::Filesystem::Info info = {};
	if (fs != nullptr && fs->getInfo(arg, info))
	{
		StrongRef<love::filesystem::FileData> fd(fs->read(arg), Acquire::NORETAIN);
		stages.emplace_back((const char *) fd->getData(), fd->getSize());
	}
	else
	{
		// Check if the argument looks like a filepath - we want a nicer
		// error for misspelled filepath arguments (wrap_Graphics.cpp:1543-1550).
		if (slen > 0 && slen < 64 && std::strchr(arg, '\n') == nullptr)
		{
			const char *ext = std::strchr(arg, '.');
			if (ext != nullptr && std::strchr(ext, ';') == nullptr && std::strchr(ext, ' ') == nullptr)
				throw love::Exception("Could not open file %s. Does not exist.", arg);
		}
		stages.emplace_back(arg, slen);
	}
}

} // anonymous namespace

love::system::System *createSystemModule()
{
	return createOrRetainModule<love::system::System, love::system::sdl::System>(love::Module::M_SYSTEM);
}

love::filesystem::Filesystem *createFilesystemModule()
{
	return createOrRetainModule<love::filesystem::Filesystem, love::filesystem::physfs::Filesystem>(love::Module::M_FILESYSTEM);
}

love::data::DataModule *createDataModule()
{
	return createOrRetainModule<love::data::DataModule, love::data::DataModule>(love::Module::M_DATA);
}

love::timer::Timer *createTimerModule()
{
	return createOrRetainModule<love::timer::Timer, love::timer::Timer>(love::Module::M_TIMER);
}

love::event::Event *createEventModule()
{
	return createOrRetainModule<love::event::Event, love::event::sdl::Event>(love::Module::M_EVENT);
}

love::keyboard::Keyboard *createKeyboardModule()
{
	return createOrRetainModule<love::keyboard::Keyboard, love::keyboard::sdl::Keyboard>(love::Module::M_KEYBOARD);
}

love::joystick::JoystickModule *createJoystickModule()
{
	return createOrRetainModule<love::joystick::JoystickModule, love::joystick::sdl::JoystickModule>(love::Module::M_JOYSTICK);
}

love::mouse::Mouse *createMouseModule()
{
	return createOrRetainModule<love::mouse::Mouse, love::mouse::sdl::Mouse>(love::Module::M_MOUSE);
}

love::touch::Touch *createTouchModule()
{
	return createOrRetainModule<love::touch::Touch, love::touch::sdl::Touch>(love::Module::M_TOUCH);
}

love::sound::Sound *createSoundModule()
{
	return createOrRetainModule<love::sound::Sound, love::sound::lullaby::Sound>(love::Module::M_SOUND);
}

love::sensor::Sensor *createSensorModule()
{
	return createOrRetainModule<love::sensor::Sensor, love::sensor::sdl::Sensor>(love::Module::M_SENSOR);
}

love::audio::Audio *createAudioModule(AudioWarningCallback warnCallback, void *userdata)
{
	love::audio::Audio *instance = love::Module::getInstance<love::audio::Audio>(love::Module::M_AUDIO);
	if (instance != nullptr)
	{
		instance->retain();
		return instance;
	}

	// Try OpenAL first (wrap_Audio.cpp:684-692).
	try
	{
		instance = new love::audio::openal::Audio();
	}
	catch (love::Exception &e)
	{
		SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "OpenAL audio init failed (%s), falling back to null audio", e.what());
		if (warnCallback != nullptr)
			warnCallback(e.what(), userdata);
	}

	if (instance == nullptr)
	{
		// Fall back to nullaudio (wrap_Audio.cpp:699-708).
		try
		{
			instance = new love::audio::null::Audio();
		}
		catch (love::Exception &e)
		{
			SDL_LogWarn(SDL_LOG_CATEGORY_AUDIO, "Null audio init failed (%s)", e.what());
			if (warnCallback != nullptr)
				warnCallback(e.what(), userdata);
		}
	}

	if (instance == nullptr)
		throw love::Exception("Could not open any audio module.");

	return instance;
}

love::image::Image *createImageModule()
{
	return createOrRetainModule<love::image::Image, love::image::Image>(love::Module::M_IMAGE);
}

love::video::Video *createVideoModule()
{
	return createOrRetainModule<love::video::Video, love::video::theora::Video>(love::Module::M_VIDEO);
}

love::font::Font *createFontModule()
{
	return createOrRetainModule<love::font::Font, love::font::freetype::Font>(love::Module::M_FONT);
}

love::window::Window *createWindowModule()
{
	return createOrRetainModule<love::window::Window, love::window::sdl::Window>(love::Module::M_WINDOW);
}

love::graphics::Graphics *createGraphicsModule()
{
	return love::graphics::Graphics::createInstance();
}

love::math::Math *createMathModule()
{
	return createOrRetainModule<love::math::Math, love::math::Math>(love::Module::M_MATH);
}

love::Module *createModule(love::Module::ModuleType type, AudioWarningCallback warnCallback, void *userdata)
{
	switch (type)
	{
	case love::Module::M_AUDIO:
		return createAudioModule(warnCallback, userdata);
	case love::Module::M_DATA:
		return createDataModule();
	case love::Module::M_EVENT:
		return createEventModule();
	case love::Module::M_FILESYSTEM:
		return createFilesystemModule();
	case love::Module::M_FONT:
		return createFontModule();
	case love::Module::M_GRAPHICS:
		return createGraphicsModule();
	case love::Module::M_IMAGE:
		return createImageModule();
	case love::Module::M_JOYSTICK:
		return createJoystickModule();
	case love::Module::M_KEYBOARD:
		return createKeyboardModule();
	case love::Module::M_MATH:
		return createMathModule();
	case love::Module::M_MOUSE:
		return createMouseModule();
	case love::Module::M_SENSOR:
		return createSensorModule();
	case love::Module::M_SOUND:
		return createSoundModule();
	case love::Module::M_SYSTEM:
		return createSystemModule();
	case love::Module::M_TIMER:
		return createTimerModule();
	case love::Module::M_TOUCH:
		return createTouchModule();
	case love::Module::M_VIDEO:
		return createVideoModule();
	case love::Module::M_WINDOW:
		return createWindowModule();
	default:
		throw love::Exception("Unsupported module type %d.", (int) type);
	}
}

love::filesystem::File *openFileFromPath(const char *filename)
{
	if (filename == nullptr)
		throw love::Exception("Filename cannot be null.");

	auto fs = requireModule<love::filesystem::Filesystem>(love::Module::M_FILESYSTEM, "love.filesystem");
	return fs->openFile(filename, love::filesystem::File::MODE_CLOSED);
}

love::filesystem::FileData *getFileData(const char *filename)
{
	StrongRef<love::filesystem::File> file(openFileFromPath(filename), Acquire::NORETAIN);
	return file->read();
}

void parseDPIScale(love::Data *d, float *dpiscale)
{
	auto fd = dynamic_cast<love::filesystem::FileData *>(d);
	if (fd == nullptr)
		return;

	// Parse a density scale of 2.0 from "image@2x.png".
	const std::string &fname = fd->getName();

	size_t namelen = fname.length();
	size_t atpos = fname.rfind('@');

	if (atpos != std::string::npos && atpos + 2 < namelen
		&& (fname[namelen - 1] == 'x' || fname[namelen - 1] == 'X'))
	{
		char *end = nullptr;
		long density = std::strtol(fname.c_str() + atpos + 1, &end, 10);
		if (end != nullptr && density > 0 && dpiscale != nullptr)
			*dpiscale = (float) density;
	}
}

love::graphics::Texture *newImage(const char *filename, const love::graphics::Texture::Settings &settings, bool dpiscaleSet, bool allowCompressed)
{
	StrongRef<love::filesystem::FileData> fdata(getFileData(filename), Acquire::NORETAIN);
	return newImage(fdata.get(), settings, dpiscaleSet, allowCompressed);
}

love::graphics::Texture *newImage(love::Data *data, const love::graphics::Texture::Settings &settings, bool dpiscaleSet, bool allowCompressed)
{
	if (data == nullptr)
		throw love::Exception("Image data cannot be null.");

	auto imagemodule = requireModule<love::image::Image>(love::Module::M_IMAGE, "love.image");

	love::graphics::Texture::Settings resolved = settings;
	resolved.type = love::graphics::TEXTURE_2D;

	if (!dpiscaleSet)
		parseDPIScale(data, &resolved.dpiScale);

	if (allowCompressed && imagemodule->isCompressed(data))
	{
		StrongRef<love::image::CompressedImageData> cdata(imagemodule->newCompressedData(data), Acquire::NORETAIN);
		return newImage(cdata.get(), resolved);
	}
	else
	{
		StrongRef<love::image::ImageData> idata(imagemodule->newImageData(data), Acquire::NORETAIN);
		return newImage(idata.get(), resolved);
	}
}

love::graphics::Texture *newImage(love::image::ImageData *idata, const love::graphics::Texture::Settings &settings)
{
	if (idata == nullptr)
		throw love::Exception("ImageData cannot be null.");

	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	love::graphics::Texture::Settings resolved = settings;
	resolved.type = love::graphics::TEXTURE_2D;

	love::graphics::Texture::Slices slices(love::graphics::TEXTURE_2D);
	slices.set(0, 0, idata);
	return gfx->newTexture(resolved, &slices);
}

love::graphics::Texture *newImage(love::image::CompressedImageData *cdata, const love::graphics::Texture::Settings &settings)
{
	if (cdata == nullptr)
		throw love::Exception("CompressedImageData cannot be null.");

	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	love::graphics::Texture::Settings resolved = settings;
	resolved.type = love::graphics::TEXTURE_2D;

	love::graphics::Texture::Slices slices(love::graphics::TEXTURE_2D);
	slices.add(cdata, 0, 0, false, resolved.mipmaps != love::graphics::Texture::MIPMAPS_NONE);
	return gfx->newTexture(resolved, &slices);
}

love::graphics::Font *newDefaultFont(int size, const love::font::TrueTypeRasterizer::Settings &settings)
{
	auto fontmodule = requireModule<love::font::Font>(love::Module::M_FONT, "love.font");
	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	StrongRef<love::font::Rasterizer> rasterizer(fontmodule->newTrueTypeRasterizer(size, settings), Acquire::NORETAIN);
	return gfx->newFont(rasterizer);
}

love::graphics::Font *newFont(const char *filename, int size, const love::font::TrueTypeRasterizer::Settings &settings)
{
	StrongRef<love::filesystem::FileData> data(getFileData(filename), Acquire::NORETAIN);
	return newFont(data.get(), size, settings);
}

love::graphics::Font *newFont(love::Data *data, int size, const love::font::TrueTypeRasterizer::Settings &settings)
{
	if (data == nullptr)
		throw love::Exception("Font data cannot be null.");

	auto fontmodule = requireModule<love::font::Font>(love::Module::M_FONT, "love.font");
	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	StrongRef<love::font::Rasterizer> rasterizer(fontmodule->newTrueTypeRasterizer(data, size, settings), Acquire::NORETAIN);
	return gfx->newFont(rasterizer);
}

love::graphics::Font *newFont(love::filesystem::FileData *data)
{
	if (data == nullptr)
		throw love::Exception("Font FileData cannot be null.");

	auto fontmodule = requireModule<love::font::Font>(love::Module::M_FONT, "love.font");
	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	StrongRef<love::font::Rasterizer> rasterizer(fontmodule->newRasterizer(data), Acquire::NORETAIN);
	return gfx->newFont(rasterizer);
}

love::graphics::Font *newImageFont(const char *filename, const std::string &glyphs, int extraspacing, float dpiscale)
{
	auto imagemodule = requireModule<love::image::Image>(love::Module::M_IMAGE, "love.image");
	auto fontmodule = requireModule<love::font::Font>(love::Module::M_FONT, "love.font");
	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");

	StrongRef<love::filesystem::FileData> fd(getFileData(filename), Acquire::NORETAIN);
	StrongRef<love::image::ImageData> idata(imagemodule->newImageData(fd), Acquire::NORETAIN);
	StrongRef<love::font::Rasterizer> rasterizer(fontmodule->newImageRasterizer(idata, glyphs, extraspacing, dpiscale), Acquire::NORETAIN);
	return gfx->newFont(rasterizer);
}

love::graphics::Shader *newShader(const char *stage1, const char *stage2, const love::graphics::Shader::CompileOptions &options)
{
	auto gfx = requireModule<love::graphics::Graphics>(love::Module::M_GRAPHICS, "love.graphics");
	auto fs = love::Module::getInstance<love::filesystem::Filesystem>(love::Module::M_FILESYSTEM);

	std::vector<std::string> stages;
	resolveShaderStage(fs, stage1, stages);
	resolveShaderStage(fs, stage2, stages);

	if (stages.empty())
		throw love::Exception("At least one shader stage source or filepath is required.");

	return gfx->newShader(stages, options);
}

love::audio::Source *newSource(const char *filename, love::audio::Source::Type type, love::sound::Decoder::StreamSource streamSource)
{
	StrongRef<love::filesystem::File> file(openFileFromPath(filename), Acquire::NORETAIN);
	return newSource(file.get(), type, streamSource);
}

love::audio::Source *newSource(love::filesystem::File *file, love::audio::Source::Type type, love::sound::Decoder::StreamSource streamSource)
{
	if (file == nullptr)
		throw love::Exception("File cannot be null.");

	if (type == love::audio::Source::TYPE_QUEUE)
		throw love::Exception("Cannot create queueable sources using newSource. Use newQueueableSource instead.");

	if (type == love::audio::Source::TYPE_STATIC)
		streamSource = love::sound::Decoder::STREAM_MEMORY;

	StrongRef<love::sound::Decoder> decoder(newDecoderFromFile(file, streamSource), Acquire::NORETAIN);
	return newSource(decoder.get(), type);
}

love::audio::Source *newSource(love::Data *data, love::audio::Source::Type type)
{
	if (data == nullptr)
		throw love::Exception("Data cannot be null.");

	if (type == love::audio::Source::TYPE_QUEUE)
		throw love::Exception("Cannot create queueable sources using newSource. Use newQueueableSource instead.");

	auto soundmodule = requireModule<love::sound::Sound>(love::Module::M_SOUND, "love.sound");

	StrongRef<love::data::DataStream> stream(new love::data::DataStream(data), Acquire::NORETAIN);
	StrongRef<love::sound::Decoder> decoder(soundmodule->newDecoder(stream, love::sound::Decoder::DEFAULT_BUFFER_SIZE), Acquire::NORETAIN);
	return newSource(decoder.get(), type);
}

love::audio::Source *newSource(love::sound::Decoder *decoder, love::audio::Source::Type type)
{
	if (decoder == nullptr)
		throw love::Exception("Decoder cannot be null.");

	if (type == love::audio::Source::TYPE_QUEUE)
		throw love::Exception("Cannot create queueable sources using newSource. Use newQueueableSource instead.");

	auto audiomodule = requireModule<love::audio::Audio>(love::Module::M_AUDIO, "love.audio");

	if (type == love::audio::Source::TYPE_STATIC)
	{
		auto soundmodule = requireModule<love::sound::Sound>(love::Module::M_SOUND, "love.sound");
		StrongRef<love::sound::SoundData> soundData(soundmodule->newSoundData(decoder), Acquire::NORETAIN);
		return audiomodule->newSource(soundData);
	}

	return audiomodule->newSource(decoder);
}

love::audio::Source *newSource(love::sound::SoundData *soundData)
{
	if (soundData == nullptr)
		throw love::Exception("SoundData cannot be null.");

	auto audiomodule = requireModule<love::audio::Audio>(love::Module::M_AUDIO, "love.audio");
	return audiomodule->newSource(soundData);
}

} // runtime
} // love
