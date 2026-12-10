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

#ifndef LOVE_RUNTIME_CONFIG_H
#define LOVE_RUNTIME_CONFIG_H

// LOVE
#include "graphics/Graphics.h"
#include "window/Window.h"
#include <love/liblove.h>

// C++
#include <cstdint>
#include <string>
#include <vector>

namespace love
{
namespace runtime
{

struct Config
{
	std::string argv0;
	std::string identity = "lovegame";
	bool hasSourcePath = false;
	std::string sourcePath;
	std::string title = "Untitled";
	bool hasIconPath = false;
	std::string iconPath;

	uint32_t modulesMask = LOVE_MOD_MVP;
	std::vector<love::graphics::Renderer> renderers;

	bool appendIdentity = false;
	bool fused = false;
	bool externalStorage = false;
	bool gammaCorrect = false;
	bool lowPowerGpu = false;
	bool trackpadTouch = false;
	bool audioMixWithSystem = true;
	bool audioMic = false;

	int windowWidth = 800;
	int windowHeight = 600;
	love::window::WindowSettings windowSettings;

	static Config fromC(const love_Config *conf);
	static void toWindowSettings(const love_WindowSettings *src, int &outWidth, int &outHeight, love::window::WindowSettings &outSettings);
	static void fromWindowSettings(int width, int height, const love::window::WindowSettings &src, love_WindowSettings &out);
};

} // runtime
} // love

#endif // LOVE_RUNTIME_CONFIG_H
