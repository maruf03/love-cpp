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
#include "Config.h"
#include "common/Exception.h"

namespace love
{
namespace runtime
{

namespace
{

int translateVsyncMode(int32_t mode)
{
	switch (mode)
	{
	case LOVE_VSYNC_DEFAULT:
	case LOVE_VSYNC_ON:
		return 1;
	case LOVE_VSYNC_OFF:
		return 0;
	case LOVE_VSYNC_ADAPTIVE:
		return -1;
	default:
		throw love::Exception("Invalid vsync mode: %d", mode);
	}
}

int32_t untranslateVsyncMode(int vsync)
{
	if (vsync < 0)
		return LOVE_VSYNC_ADAPTIVE;
	if (vsync == 0)
		return LOVE_VSYNC_OFF;
	return LOVE_VSYNC_ON;
}

love::window::Window::FullscreenType translateFullscreenType(int32_t fstype)
{
	switch (fstype)
	{
	case LOVE_FULLSCREEN_DEFAULT:
	case LOVE_FULLSCREEN_DESKTOP:
		return love::window::Window::FULLSCREEN_DESKTOP;
	case LOVE_FULLSCREEN_EXCLUSIVE:
		return love::window::Window::FULLSCREEN_EXCLUSIVE;
	default:
		throw love::Exception("Invalid fullscreen type: %d", fstype);
	}
}

int32_t untranslateFullscreenType(love::window::Window::FullscreenType fstype)
{
	switch (fstype)
	{
	case love::window::Window::FULLSCREEN_EXCLUSIVE:
		return LOVE_FULLSCREEN_EXCLUSIVE;
	case love::window::Window::FULLSCREEN_DESKTOP:
	default:
		return LOVE_FULLSCREEN_DESKTOP;
	}
}

love::graphics::Renderer translateRenderer(int32_t r)
{
	switch (r)
	{
	case LOVE_RENDERER_OPENGL:
		return love::graphics::RENDERER_OPENGL;
	case LOVE_RENDERER_VULKAN:
		return love::graphics::RENDERER_VULKAN;
	case LOVE_RENDERER_METAL:
		return love::graphics::RENDERER_METAL;
	default:
		throw love::Exception("Invalid renderer: %d", r);
	}
}

} // anonymous namespace

void Config::toWindowSettings(const love_WindowSettings *src, int &outWidth, int &outHeight, love::window::WindowSettings &outSettings)
{
	outWidth = 800;
	outHeight = 600;
	outSettings = love::window::WindowSettings();

	if (src == nullptr)
		return;

	if (src->width > 0)
		outWidth = src->width;
	if (src->height > 0)
		outHeight = src->height;

	outSettings.fullscreen = src->fullscreen != 0;
	outSettings.fstype = translateFullscreenType(src->fullscreentype);
	outSettings.vsync = translateVsyncMode(src->vsync_mode);
	outSettings.msaa = src->msaa;
	outSettings.stencil = src->disable_stencil == 0;
	outSettings.depth = src->depth != 0;
	outSettings.resizable = src->resizable != 0;
	outSettings.minwidth = src->minwidth > 0 ? src->minwidth : 1;
	outSettings.minheight = src->minheight > 0 ? src->minheight : 1;
	outSettings.borderless = src->borderless != 0;
	outSettings.centered = src->disable_centered == 0;
	outSettings.displayindex = src->displayindex;
	outSettings.usedpiscale = src->disable_dpiscale == 0;
	outSettings.refreshrate = src->refreshrate;
	outSettings.useposition = src->useposition != 0;
	outSettings.x = src->x;
	outSettings.y = src->y;
}

void Config::fromWindowSettings(int width, int height, const love::window::WindowSettings &src, love_WindowSettings &out)
{
	out = {};
	out.width = width;
	out.height = height;
	out.x = src.x;
	out.y = src.y;
	out.minwidth = src.minwidth;
	out.minheight = src.minheight;
	out.displayindex = src.displayindex;
	out.vsync_mode = untranslateVsyncMode(src.vsync);
	out.msaa = src.msaa;
	out.refreshrate = src.refreshrate;
	out.fullscreentype = untranslateFullscreenType(src.fstype);
	out.fullscreen = src.fullscreen ? 1 : 0;
	out.resizable = src.resizable ? 1 : 0;
	out.borderless = src.borderless ? 1 : 0;
	out.disable_centered = src.centered ? 0 : 1;
	out.disable_dpiscale = src.usedpiscale ? 0 : 1;
	out.disable_stencil = src.stencil ? 0 : 1;
	out.depth = src.depth ? 1 : 0;
	out.useposition = src.useposition ? 1 : 0;
}

Config Config::fromC(const love_Config *conf)
{
	Config cfg;

	if (conf == nullptr)
		return cfg;

	if (conf->argv0 != nullptr)
		cfg.argv0 = conf->argv0;

	if (conf->identity != nullptr && conf->identity[0] != '\0')
		cfg.identity = conf->identity;

	if (conf->source_path != nullptr)
	{
		cfg.hasSourcePath = true;
		cfg.sourcePath = conf->source_path;
	}

	if (conf->title != nullptr)
		cfg.title = conf->title;

	if (conf->icon_path != nullptr)
	{
		cfg.hasIconPath = true;
		cfg.iconPath = conf->icon_path;
	}

	cfg.modulesMask = conf->modules_mask != 0 ? conf->modules_mask : LOVE_MOD_MVP;

	for (int i = 0; i < 4; ++i)
	{
		if (conf->renderers[i] == LOVE_RENDERER_DEFAULT)
			break;
		cfg.renderers.push_back(translateRenderer(conf->renderers[i]));
	}

	cfg.appendIdentity = conf->append_identity != 0;
	cfg.fused = conf->fused != 0;
	cfg.externalStorage = conf->external_storage != 0;
	cfg.gammaCorrect = conf->gamma_correct != 0;
	cfg.lowPowerGpu = conf->low_power_gpu != 0;
	cfg.trackpadTouch = conf->trackpad_touch != 0;
	cfg.audioMixWithSystem = conf->disable_audio_mix_with_system == 0;
	cfg.audioMic = conf->audio_mic != 0;

	toWindowSettings(&conf->window, cfg.windowWidth, cfg.windowHeight, cfg.windowSettings);

	return cfg;
}

} // runtime
} // love
