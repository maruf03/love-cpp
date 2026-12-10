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

#ifndef LOVE_RUNTIME_FACTORIES_H
#define LOVE_RUNTIME_FACTORIES_H

// LOVE
#include "common/Module.h"
#include "audio/Audio.h"
#include "audio/Source.h"
#include "data/DataModule.h"
#include "event/Event.h"
#include "filesystem/File.h"
#include "filesystem/FileData.h"
#include "filesystem/Filesystem.h"
#include "font/Font.h"
#include "font/TrueTypeRasterizer.h"
#include "graphics/Font.h"
#include "graphics/Graphics.h"
#include "graphics/Shader.h"
#include "graphics/Texture.h"
#include "image/CompressedImageData.h"
#include "image/Image.h"
#include "image/ImageData.h"
#include "joystick/JoystickModule.h"
#include "keyboard/Keyboard.h"
#include "math/MathModule.h"
#include "mouse/Mouse.h"
#include "sensor/Sensor.h"
#include "sound/Decoder.h"
#include "sound/Sound.h"
#include "sound/SoundData.h"
#include "system/System.h"
#include "timer/Timer.h"
#include "touch/Touch.h"
#include "video/Video.h"
#include "window/Window.h"

// C++
#include <string>

namespace love
{
namespace runtime
{

using AudioWarningCallback = void (*)(const char *message, void *userdata);

// Module factories (porting upstream wrap_*.cpp luaopen_love_* instantiation).
// If an instance of the module already exists, it is retained and returned.
love::system::System *createSystemModule();
love::filesystem::Filesystem *createFilesystemModule();
love::data::DataModule *createDataModule();
love::timer::Timer *createTimerModule();
love::event::Event *createEventModule();
love::keyboard::Keyboard *createKeyboardModule();
love::joystick::JoystickModule *createJoystickModule();
love::mouse::Mouse *createMouseModule();
love::touch::Touch *createTouchModule();
love::sound::Sound *createSoundModule();
love::sensor::Sensor *createSensorModule();
love::audio::Audio *createAudioModule(AudioWarningCallback warnCallback = nullptr, void *userdata = nullptr);
love::image::Image *createImageModule();
love::video::Video *createVideoModule();
love::font::Font *createFontModule();
love::window::Window *createWindowModule();
love::graphics::Graphics *createGraphicsModule();
love::math::Math *createMathModule();

love::Module *createModule(love::Module::ModuleType type, AudioWarningCallback warnCallback = nullptr, void *userdata = nullptr);

// Wrap-layer filesystem/path glue.
love::filesystem::File *openFileFromPath(const char *filename);
love::filesystem::FileData *getFileData(const char *filename);

// Wrap-layer graphics glue (porting wrap_Graphics.cpp w_newImage / w_newFont / w_newShader).
void parseDPIScale(love::Data *d, float *dpiscale);

love::graphics::Texture *newImage(const char *filename, const love::graphics::Texture::Settings &settings, bool dpiscaleSet = false, bool allowCompressed = true);
love::graphics::Texture *newImage(love::Data *data, const love::graphics::Texture::Settings &settings, bool dpiscaleSet = false, bool allowCompressed = true);
love::graphics::Texture *newImage(love::image::ImageData *idata, const love::graphics::Texture::Settings &settings);
love::graphics::Texture *newImage(love::image::CompressedImageData *cdata, const love::graphics::Texture::Settings &settings);

love::graphics::Font *newDefaultFont(int size = 13, const love::font::TrueTypeRasterizer::Settings &settings = {});
love::graphics::Font *newFont(const char *filename, int size = 12, const love::font::TrueTypeRasterizer::Settings &settings = {});
love::graphics::Font *newFont(love::Data *data, int size = 12, const love::font::TrueTypeRasterizer::Settings &settings = {});
love::graphics::Font *newFont(love::filesystem::FileData *data);
love::graphics::Font *newImageFont(const char *filename, const std::string &glyphs, int extraspacing = 0, float dpiscale = 1.0f);

love::graphics::Shader *newShader(const char *stage1, const char *stage2 = nullptr, const love::graphics::Shader::CompileOptions &options = {});

// Wrap-layer audio glue (porting wrap_Audio.cpp w_newSource & wrap_Sound.cpp w_newDecoder).
love::audio::Source *newSource(const char *filename, love::audio::Source::Type type, love::sound::Decoder::StreamSource streamSource = love::sound::Decoder::STREAM_FILE);
love::audio::Source *newSource(love::filesystem::File *file, love::audio::Source::Type type, love::sound::Decoder::StreamSource streamSource = love::sound::Decoder::STREAM_FILE);
love::audio::Source *newSource(love::Data *data, love::audio::Source::Type type);
love::audio::Source *newSource(love::sound::Decoder *decoder, love::audio::Source::Type type);
love::audio::Source *newSource(love::sound::SoundData *soundData);

} // runtime
} // love

#endif // LOVE_RUNTIME_FACTORIES_H
