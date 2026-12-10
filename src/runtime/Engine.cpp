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
#include "Engine.h"
#include "ErrorState.h"
#include "Factories.h"
#include "common/Exception.h"
#include "audio/Audio.h"
#include "event/Event.h"
#include "filesystem/Filesystem.h"
#include "graphics/Graphics.h"
#include "image/Image.h"
#include "image/ImageData.h"
#include "timer/Timer.h"
#include "touch/Touch.h"
#include "window/Window.h"

// SDL
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_log.h>

namespace love
{
namespace runtime
{

bool Engine::initialized = false;
std::vector<love::Module *> Engine::instantiatedModules;
std::atomic<int64_t> Engine::liveObjectCount{0};

namespace
{

void audioWarningCallback(const char *message, void *)
{
	ErrorState::reportWarning(message);
}

void validateModuleDependencies(uint32_t mask)
{
	if ((mask & LOVE_MOD_GRAPHICS) != 0)
	{
		const uint32_t required = LOVE_MOD_WINDOW | LOVE_MOD_FONT | LOVE_MOD_IMAGE;
		if ((mask & required) != required)
			throw love::Exception("LOVE_MOD_GRAPHICS requires LOVE_MOD_WINDOW, LOVE_MOD_FONT, and LOVE_MOD_IMAGE.");
	}

	if ((mask & LOVE_MOD_WINDOW) != 0)
	{
		if ((mask & LOVE_MOD_EVENT) == 0)
			throw love::Exception("LOVE_MOD_WINDOW requires LOVE_MOD_EVENT.");
	}
}

struct ModuleEntry
{
	uint32_t bit;
	love::Module::ModuleType type;
};

constexpr ModuleEntry kModuleInitOrder[] = {
	{ LOVE_MOD_DATA,     love::Module::M_DATA     },
	{ LOVE_MOD_TIMER,    love::Module::M_TIMER    },
	{ LOVE_MOD_EVENT,    love::Module::M_EVENT    },
	{ LOVE_MOD_KEYBOARD, love::Module::M_KEYBOARD },
	{ LOVE_MOD_JOYSTICK, love::Module::M_JOYSTICK },
	{ LOVE_MOD_MOUSE,    love::Module::M_MOUSE    },
	{ LOVE_MOD_TOUCH,    love::Module::M_TOUCH    },
	{ LOVE_MOD_SOUND,    love::Module::M_SOUND    },
	{ LOVE_MOD_SENSOR,   love::Module::M_SENSOR   },
	{ LOVE_MOD_AUDIO,    love::Module::M_AUDIO    },
	{ LOVE_MOD_IMAGE,    love::Module::M_IMAGE    },
	{ LOVE_MOD_VIDEO,    love::Module::M_VIDEO    },
	{ LOVE_MOD_FONT,     love::Module::M_FONT     },
	{ LOVE_MOD_WINDOW,   love::Module::M_WINDOW   },
	{ LOVE_MOD_GRAPHICS, love::Module::M_GRAPHICS },
	{ LOVE_MOD_MATH,     love::Module::M_MATH     },
};

} // anonymous namespace

bool Engine::init(const love_Config *conf)
{
	if (initialized)
	{
		ErrorState::setError("Engine is already initialized.");
		return false;
	}

	if (!SDL_IsMainThread())
	{
#if defined(__APPLE__)
		ErrorState::setError("love_init() must be called on the main thread on macOS/iOS.");
		return false;
#else
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "love_init() called off the main thread; modal resize redraw will be disabled.");
#endif
	}

	try
	{
		Config cfg = Config::fromC(conf);
		validateModuleDependencies(cfg.modulesMask);

		// 1. PRE_INIT_STATICS (must run before module constructors)
		love::graphics::setGammaCorrect(cfg.gammaCorrect);
		love::graphics::setLowPowerPreferred(cfg.lowPowerGpu);
		if (!cfg.renderers.empty())
			love::graphics::setRenderers(cfg.renderers);
		love::touch::setTrackpadTouch(cfg.trackpadTouch);
		love::audio::Audio::setMixWithSystem(cfg.audioMixWithSystem);
		if (cfg.audioMic)
			love::audio::requestRecordingPermission();

		// 2. EARLY_SYSTEM_AND_FILESYSTEM
		instantiatedModules.push_back(createSystemModule());

		auto *fs = createFilesystemModule();
		instantiatedModules.push_back(fs);

		fs->init(cfg.argv0.c_str());
		fs->setFused(cfg.fused);

		if (cfg.hasSourcePath)
		{
			if (!fs->setSource(cfg.sourcePath.c_str()))
				throw love::Exception("Failed to set filesystem source: %s", cfg.sourcePath.c_str());
		}

		if (!fs->setIdentity(cfg.identity.c_str(), true))
			throw love::Exception("Failed to set filesystem identity: %s", cfg.identity.c_str());

		// 3. MODULE_INSTANTIATION
		for (const auto &entry : kModuleInitOrder)
		{
			if ((cfg.modulesMask & entry.bit) != 0)
				instantiatedModules.push_back(createModule(entry.type, audioWarningCallback, nullptr));
		}

		// 4. WINDOW_AND_GPU_CONTEXT
		auto *win = love::Module::getInstance<love::window::Window>(love::Module::M_WINDOW);
		if (win != nullptr)
		{
			if (cfg.hasIconPath)
			{
				auto *img = love::Module::getInstance<love::image::Image>(love::Module::M_IMAGE);
				if (img != nullptr)
				{
					StrongRef<love::filesystem::FileData> iconData(fs->read(cfg.iconPath.c_str()), Acquire::NORETAIN);
					StrongRef<love::image::ImageData> imgData(img->newImageData(iconData), Acquire::NORETAIN);
					win->setIcon(imgData);
				}
			}

			win->setWindowTitle(cfg.title);

			love::window::WindowSettings ws = cfg.windowSettings;
			if (!win->setWindow(cfg.windowWidth, cfg.windowHeight, &ws))
				throw love::Exception("Failed to create window.");
		}

		auto *ev = love::Module::getInstance<love::event::Event>(love::Module::M_EVENT);
		if (ev != nullptr)
		{
			ev->pump();
			ev->pump();
		}

		auto *tmr = love::Module::getInstance<love::timer::Timer>(love::Module::M_TIMER);
		if (tmr != nullptr)
			tmr->step();

		fs->setAndroidSaveExternal(cfg.externalStorage);
		fs->setIdentity(cfg.identity.c_str(), cfg.appendIdentity);

		initialized = true;
		return true;
	}
	catch (const std::exception &e)
	{
		ErrorState::setError(e.what());
		teardownModules();
		resetStatics();
		return false;
	}
	catch (...)
	{
		ErrorState::setError("Unknown error during love_init().");
		teardownModules();
		resetStatics();
		return false;
	}
}

void Engine::quit()
{
	if (!initialized && instantiatedModules.empty())
		return;

	auto *ev = love::Module::getInstance<love::event::Event>(love::Module::M_EVENT);
	if (ev != nullptr)
		ev->setModalDrawData({nullptr, nullptr, nullptr});

#ifndef NDEBUG
	int64_t leaks = liveObjectCount.load(std::memory_order_relaxed);
	if (leaks > 0)
		SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "love_quit(): %lld live object(s) were not released before quit.", static_cast<long long>(leaks));
#endif
	liveObjectCount.store(0, std::memory_order_relaxed);

	teardownModules();
	resetStatics();
	initialized = false;
}

bool Engine::isInitialized()
{
	return initialized;
}

void Engine::trackObjectCreated()
{
	liveObjectCount.fetch_add(1, std::memory_order_relaxed);
}

void Engine::trackObjectRetained()
{
	liveObjectCount.fetch_add(1, std::memory_order_relaxed);
}

void Engine::trackObjectReleased()
{
	liveObjectCount.fetch_sub(1, std::memory_order_relaxed);
}

int64_t Engine::getLiveObjectCount()
{
	return liveObjectCount.load(std::memory_order_relaxed);
}

void Engine::teardownModules()
{
	while (!instantiatedModules.empty())
	{
		love::Module *m = instantiatedModules.back();
		instantiatedModules.pop_back();
		if (m != nullptr)
			m->release();
	}
}

void Engine::resetStatics()
{
	love::graphics::setGammaCorrect(false);
	love::graphics::setLowPowerPreferred(false);
	love::graphics::setRenderers(love::graphics::getDefaultRenderers());
	love::touch::setTrackpadTouch(false);
	love::audio::Audio::setMixWithSystem(true);
}

} // runtime
} // love
