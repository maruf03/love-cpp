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

#include "common/Color.h"
#include "common/Exception.h"
#include "common/Matrix.h"
#include "common/Module.h"
#include "common/Vector.h"
#include "common/pixelformat.h"

#include "font/TextShaper.h"
#include "graphics/Drawable.h"
#include "graphics/Font.h"
#include "graphics/Graphics.h"
#include "graphics/Quad.h"
#include "graphics/Shader.h"
#include "graphics/SpriteBatch.h"
#include "graphics/Texture.h"
#include "graphics/renderstate.h"
#include "image/Image.h"
#include "image/ImageData.h"

// C++
#include <cassert>
#include <string>
#include <vector>

namespace
{

love::graphics::Graphics *requireGraphics()
{
	auto *gfx = love::Module::getInstance<love::graphics::Graphics>(love::Module::M_GRAPHICS);
	if (gfx == nullptr)
		throw love::Exception("Graphics module is not initialized.");
	return gfx;
}

love::image::Image *requireImage()
{
	auto *img = love::Module::getInstance<love::image::Image>(love::Module::M_IMAGE);
	if (img == nullptr)
		throw love::Exception("Image module is not initialized.");
	return img;
}

love::graphics::Graphics::DrawMode toCppDrawMode(love_DrawMode mode)
{
	switch (mode)
	{
	case LOVE_DRAW_FILL:
		return love::graphics::Graphics::DRAW_FILL;
	case LOVE_DRAW_LINE:
		return love::graphics::Graphics::DRAW_LINE;
	default:
		throw love::Exception("Invalid enum value: love_DrawMode");
	}
}

love::graphics::Graphics::DrawMode toCppDrawModeStr(const char *mode)
{
	if (mode == nullptr)
		throw love::Exception("Invalid draw mode: NULL");
	love::graphics::Graphics::DrawMode out = love::graphics::Graphics::DRAW_FILL;
	if (!love::graphics::Graphics::getConstant(mode, out))
		throw love::Exception("Invalid draw mode: %s", mode);
	return out;
}

love::graphics::Graphics::ArcMode toCppArcMode(love_ArcType arctype)
{
	switch (arctype)
	{
	case LOVE_ARC_DEFAULT:
	case LOVE_ARC_PIE:
		return love::graphics::Graphics::ARC_PIE;
	case LOVE_ARC_OPEN:
		return love::graphics::Graphics::ARC_OPEN;
	case LOVE_ARC_CLOSED:
		return love::graphics::Graphics::ARC_CLOSED;
	default:
		throw love::Exception("Invalid enum value: love_ArcType");
	}
}

love::graphics::Graphics::ArcMode toCppArcModeStr(const char *arctype)
{
	if (arctype == nullptr)
		return love::graphics::Graphics::ARC_PIE;
	love::graphics::Graphics::ArcMode out = love::graphics::Graphics::ARC_PIE;
	if (!love::graphics::Graphics::getConstant(arctype, out))
		throw love::Exception("Invalid arc type: %s", arctype);
	return out;
}

love::graphics::SamplerState::FilterMode toCppFilterMode(love_FilterMode f)
{
	switch (f)
	{
	case LOVE_FILTER_DEFAULT:
	case LOVE_FILTER_LINEAR:
		return love::graphics::SamplerState::FILTER_LINEAR;
	case LOVE_FILTER_NEAREST:
		return love::graphics::SamplerState::FILTER_NEAREST;
	default:
		throw love::Exception("Invalid enum value: love_FilterMode");
	}
}

love::graphics::SamplerState::FilterMode toCppFilterModeStr(const char *f)
{
	if (f == nullptr)
		return love::graphics::SamplerState::FILTER_LINEAR;
	love::graphics::SamplerState::FilterMode out = love::graphics::SamplerState::FILTER_LINEAR;
	if (!love::graphics::SamplerState::getConstant(f, out))
		throw love::Exception("Invalid filter mode: %s", f);
	return out;
}

love::graphics::BlendMode toCppBlendMode(love_BlendMode mode)
{
	if (mode == LOVE_BLEND_DEFAULT)
		return love::graphics::BLEND_ALPHA;
	const char *str = love_blend_mode_to_string(mode);
	if (str == nullptr)
		throw love::Exception("Invalid enum value: love_BlendMode");
	love::graphics::BlendMode out = love::graphics::BLEND_ALPHA;
	if (!love::graphics::getConstant(str, out))
		throw love::Exception("Invalid blend mode: %s", str);
	return out;
}

love::graphics::BlendAlpha toCppBlendAlphaMode(love_BlendAlphaMode alpha)
{
	switch (alpha)
	{
	case LOVE_BLEND_ALPHA_DEFAULT:
	case LOVE_BLEND_ALPHA_MULTIPLY:
		return love::graphics::BLENDALPHA_MULTIPLY;
	case LOVE_BLEND_ALPHA_PREMULTIPLIED:
		return love::graphics::BLENDALPHA_PREMULTIPLIED;
	default:
		throw love::Exception("Invalid enum value: love_BlendAlphaMode");
	}
}

love::PixelFormat toCppPixelFormat(int32_t fmt)
{
	if (fmt == LOVE_PIXELFORMAT_DEFAULT)
		return love::PIXELFORMAT_NORMAL;
	const char *str = love_pixel_format_to_string(static_cast<love_PixelFormat>(fmt));
	if (str == nullptr)
		throw love::Exception("Invalid enum value: love_PixelFormat");
	love::PixelFormat out = love::PIXELFORMAT_NORMAL;
	if (!love::getConstant(str, out))
		throw love::Exception("Invalid pixel format: %s", str);
	return out;
}

love::graphics::Texture::Settings toCppImageSettings(const love_ImageSettings *settings)
{
	love::graphics::Texture::Settings s;
	if (settings != nullptr)
	{
		if (settings->dpiscale > 0.0f)
			s.dpiScale = settings->dpiscale;
		if (settings->mipmaps != 0)
			s.mipmaps = love::graphics::Texture::MIPMAPS_MANUAL;
		s.linear = settings->linear != 0;
	}
	return s;
}

struct ScreenshotTrampolineData
{
	love_ScreenshotCallback cb;
	void *userdata;
};

void screenshotCallbackTrampoline(const love::graphics::Graphics::ScreenshotInfo *info, love::image::ImageData *img, void *)
{
	auto *td = static_cast<ScreenshotTrampolineData *>(info->data);
	if (td == nullptr)
		return;

	love_ScreenshotCallback cb = td->cb;
	void *ud = td->userdata;
	delete td;

	if (cb == nullptr)
		return;

	love_ImageData *cImg = nullptr;
	if (img != nullptr)
	{
		img->retain();
		love::runtime::Engine::trackObjectCreated();
		cImg = reinterpret_cast<love_ImageData *>(static_cast<love::Object *>(img));
	}
	cb(cImg, ud);
}

template <typename T>
T *trackNewObject(T *obj)
{
	if (obj != nullptr)
		love::runtime::Engine::trackObjectCreated();
	return obj;
}

} // anonymous namespace

extern "C"
{

LOVE_API uint8_t love_graphics_is_active(void)
{
	return love::runtime::ErrorState::guardReturn<uint8_t>(
		[]() -> uint8_t {
			auto *gfx = love::Module::getInstance<love::graphics::Graphics>(love::Module::M_GRAPHICS);
			return (gfx != nullptr && gfx->isActive()) ? 1 : 0;
		},
		0);
}

LOVE_API void love_graphics_origin(void)
{
	love::runtime::ErrorState::guard([]() {
		requireGraphics()->origin();
	});
}

LOVE_API void love_graphics_clear(void)
{
	love::runtime::ErrorState::guard([]() {
		auto *gfx = requireGraphics();
		love::Colorf bg = gfx->getBackgroundColor();
		gfx->clear(love::graphics::OptionalColorD(love::ColorD(bg.r, bg.g, bg.b, bg.a)), love::OptionalInt(0), love::OptionalDouble(1.0));
	});
}

LOVE_API void love_graphics_clear_rgba(float r, float g, float b, float a)
{
	love::runtime::ErrorState::guard([r, g, b, a]() {
		requireGraphics()->clear(
			love::graphics::OptionalColorD(love::ColorD(r, g, b, a)),
			love::OptionalInt(0),
			love::OptionalDouble(1.0));
	});
}

LOVE_API void love_graphics_clear_ex(const love_Color *color, const int32_t *stencil, const double *depth)
{
	love::runtime::ErrorState::guard([color, stencil, depth]() {
		love::graphics::OptionalColorD optColor;
		if (color != nullptr)
			optColor.set(love::ColorD(color->r, color->g, color->b, color->a));

		love::OptionalInt optStencil;
		if (stencil != nullptr)
			optStencil.set(static_cast<int>(*stencil));

		love::OptionalDouble optDepth;
		if (depth != nullptr)
			optDepth.set(*depth);

		requireGraphics()->clear(optColor, optStencil, optDepth);
	});
}

LOVE_API void love_graphics_present(void)
{
	love::runtime::ErrorState::guard([]() {
		love::runtime::ErrorState::notifyIfLatched();
		requireGraphics()->present(nullptr);
	});
}

LOVE_API void love_graphics_push(void)
{
	love::runtime::ErrorState::guard([]() {
		requireGraphics()->push(love::graphics::Graphics::STACK_TRANSFORM);
	});
}

LOVE_API void love_graphics_pop(void)
{
	love::runtime::ErrorState::guard([]() {
		requireGraphics()->pop();
	});
}

LOVE_API void love_graphics_translate(float dx, float dy)
{
	love::runtime::ErrorState::guard([dx, dy]() {
		requireGraphics()->translate(dx, dy);
	});
}

LOVE_API void love_graphics_rotate(float angle)
{
	love::runtime::ErrorState::guard([angle]() {
		requireGraphics()->rotate(angle);
	});
}

LOVE_API void love_graphics_scale(float sx, float sy)
{
	love::runtime::ErrorState::guard([sx, sy]() {
		requireGraphics()->scale(sx, sy);
	});
}

LOVE_API void love_graphics_set_color(float r, float g, float b, float a)
{
	love::runtime::ErrorState::guard([r, g, b, a]() {
		requireGraphics()->setColor(love::Colorf(r, g, b, a));
	});
}

LOVE_API love_Color love_graphics_get_color(void)
{
	return love::runtime::ErrorState::guardReturn<love_Color>(
		[]() -> love_Color {
			love::Colorf c = requireGraphics()->getColor();
			return { c.r, c.g, c.b, c.a };
		},
		love_Color{ 1.0f, 1.0f, 1.0f, 1.0f });
}

LOVE_API void love_graphics_set_background_color(float r, float g, float b, float a)
{
	love::runtime::ErrorState::guard([r, g, b, a]() {
		requireGraphics()->setBackgroundColor(love::Colorf(r, g, b, a));
	});
}

LOVE_API love_Color love_graphics_get_background_color(void)
{
	return love::runtime::ErrorState::guardReturn<love_Color>(
		[]() -> love_Color {
			love::Colorf c = requireGraphics()->getBackgroundColor();
			return { c.r, c.g, c.b, c.a };
		},
		love_Color{ 0.0f, 0.0f, 0.0f, 1.0f });
}

LOVE_API void love_graphics_set_scissor(int32_t x, int32_t y, int32_t w, int32_t h)
{
	love::runtime::ErrorState::guard([x, y, w, h]() {
		love::FRect rect{ static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h) };
		requireGraphics()->setScissor(rect);
	});
}

LOVE_API void love_graphics_clear_scissor(void)
{
	love::runtime::ErrorState::guard([]() {
		requireGraphics()->setScissor();
	});
}

LOVE_API void love_graphics_set_line_width(float width)
{
	love::runtime::ErrorState::guard([width]() {
		requireGraphics()->setLineWidth(width);
	});
}

LOVE_API void love_graphics_get_dimensions(int32_t *w, int32_t *h)
{
	love::runtime::ErrorState::guard([w, h]() {
		auto *gfx = requireGraphics();
		if (w != nullptr) *w = static_cast<int32_t>(gfx->getWidth());
		if (h != nullptr) *h = static_cast<int32_t>(gfx->getHeight());
	});
}

LOVE_API void love_graphics_get_pixel_dimensions(int32_t *w, int32_t *h)
{
	love::runtime::ErrorState::guard([w, h]() {
		auto *gfx = requireGraphics();
		if (w != nullptr) *w = static_cast<int32_t>(gfx->getPixelWidth());
		if (h != nullptr) *h = static_cast<int32_t>(gfx->getPixelHeight());
	});
}

LOVE_API void love_graphics_set_default_filter_enum(love_FilterMode min_filter, love_FilterMode mag_filter, float anisotropy)
{
	love::runtime::ErrorState::guard([min_filter, mag_filter, anisotropy]() {
		auto *gfx = requireGraphics();
		love::graphics::SamplerState s = gfx->getDefaultSamplerState();
		s.minFilter = toCppFilterMode(min_filter);
		s.magFilter = toCppFilterMode(mag_filter);
		s.maxAnisotropy = anisotropy > 0.0f ? anisotropy : 1.0f;
		gfx->setDefaultSamplerState(s);
	});
}

LOVE_API void love_graphics_set_default_filter_str(const char *min_filter, const char *mag_filter, float anisotropy)
{
	love::runtime::ErrorState::guard([min_filter, mag_filter, anisotropy]() {
		auto *gfx = requireGraphics();
		love::graphics::SamplerState s = gfx->getDefaultSamplerState();
		s.minFilter = toCppFilterModeStr(min_filter);
		s.magFilter = mag_filter != nullptr ? toCppFilterModeStr(mag_filter) : s.minFilter;
		s.maxAnisotropy = anisotropy > 0.0f ? anisotropy : 1.0f;
		gfx->setDefaultSamplerState(s);
	});
}

LOVE_API void love_graphics_set_blend_mode_enum(love_BlendMode mode, love_BlendAlphaMode alpha_mode)
{
	love::runtime::ErrorState::guard([mode, alpha_mode]() {
		requireGraphics()->setBlendMode(toCppBlendMode(mode), toCppBlendAlphaMode(alpha_mode));
	});
}

LOVE_API void love_graphics_set_blend_mode_str(const char *mode, const char *alpha_mode)
{
	love::runtime::ErrorState::guard([mode, alpha_mode]() {
		love::graphics::BlendMode m = love::graphics::BLEND_ALPHA;
		if (mode != nullptr && !love::graphics::getConstant(mode, m))
			throw love::Exception("Invalid blend mode: %s", mode);

		love::graphics::BlendAlpha am = love::graphics::BLENDALPHA_MULTIPLY;
		if (alpha_mode != nullptr && !love::graphics::getConstant(alpha_mode, am))
			throw love::Exception("Invalid blend alpha mode: %s", alpha_mode);

		requireGraphics()->setBlendMode(m, am);
	});
}

LOVE_API void love_graphics_line(const love_Vector2 *points, size_t count)
{
	if (points == nullptr || count < 2)
		return;
	love::runtime::ErrorState::guard([points, count]() {
		static_assert(sizeof(love_Vector2) == sizeof(love::Vector2), "Vector2 layout mismatch");
		requireGraphics()->polyline(reinterpret_cast<const love::Vector2 *>(points), count);
	});
}

LOVE_API void love_graphics_rectangle_enum(love_DrawMode mode, float x, float y, float w, float h)
{
	love::runtime::ErrorState::guard([mode, x, y, w, h]() {
		requireGraphics()->rectangle(toCppDrawMode(mode), x, y, w, h);
	});
}

LOVE_API void love_graphics_rectangle_str(const char *mode, float x, float y, float w, float h)
{
	love::runtime::ErrorState::guard([mode, x, y, w, h]() {
		requireGraphics()->rectangle(toCppDrawModeStr(mode), x, y, w, h);
	});
}

LOVE_API void love_graphics_rectangle_ex_enum(love_DrawMode mode, float x, float y, float w, float h, float rx, float ry, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, w, h, rx, ry, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->rectangle(toCppDrawMode(mode), x, y, w, h, rx, ry, static_cast<int>(segments));
		else
			gfx->rectangle(toCppDrawMode(mode), x, y, w, h, rx, ry);
	});
}

LOVE_API void love_graphics_rectangle_ex_str(const char *mode, float x, float y, float w, float h, float rx, float ry, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, w, h, rx, ry, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->rectangle(toCppDrawModeStr(mode), x, y, w, h, rx, ry, static_cast<int>(segments));
		else
			gfx->rectangle(toCppDrawModeStr(mode), x, y, w, h, rx, ry);
	});
}

LOVE_API void love_graphics_circle_enum(love_DrawMode mode, float x, float y, float radius, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, radius, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->circle(toCppDrawMode(mode), x, y, radius, static_cast<int>(segments));
		else
			gfx->circle(toCppDrawMode(mode), x, y, radius);
	});
}

LOVE_API void love_graphics_circle_str(const char *mode, float x, float y, float radius, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, radius, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->circle(toCppDrawModeStr(mode), x, y, radius, static_cast<int>(segments));
		else
			gfx->circle(toCppDrawModeStr(mode), x, y, radius);
	});
}

LOVE_API void love_graphics_ellipse_enum(love_DrawMode mode, float x, float y, float rx, float ry, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, rx, ry, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->ellipse(toCppDrawMode(mode), x, y, rx, ry, static_cast<int>(segments));
		else
			gfx->ellipse(toCppDrawMode(mode), x, y, rx, ry);
	});
}

LOVE_API void love_graphics_ellipse_str(const char *mode, float x, float y, float rx, float ry, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, x, y, rx, ry, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->ellipse(toCppDrawModeStr(mode), x, y, rx, ry, static_cast<int>(segments));
		else
			gfx->ellipse(toCppDrawModeStr(mode), x, y, rx, ry);
	});
}

LOVE_API void love_graphics_arc_enum(love_DrawMode mode, love_ArcType arctype, float x, float y, float r, float a1, float a2, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, arctype, x, y, r, a1, a2, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->arc(toCppDrawMode(mode), toCppArcMode(arctype), x, y, r, a1, a2, static_cast<int>(segments));
		else
			gfx->arc(toCppDrawMode(mode), toCppArcMode(arctype), x, y, r, a1, a2);
	});
}

LOVE_API void love_graphics_arc_str(const char *mode, const char *arctype, float x, float y, float r, float a1, float a2, int32_t segments)
{
	love::runtime::ErrorState::guard([mode, arctype, x, y, r, a1, a2, segments]() {
		auto *gfx = requireGraphics();
		if (segments > 0)
			gfx->arc(toCppDrawModeStr(mode), toCppArcModeStr(arctype), x, y, r, a1, a2, static_cast<int>(segments));
		else
			gfx->arc(toCppDrawModeStr(mode), toCppArcModeStr(arctype), x, y, r, a1, a2);
	});
}

LOVE_API void love_graphics_polygon_enum(love_DrawMode mode, const love_Vector2 *points, size_t count)
{
	if (points == nullptr || count < 3)
		return;
	love::runtime::ErrorState::guard([mode, points, count]() {
		static_assert(sizeof(love_Vector2) == sizeof(love::Vector2), "Vector2 layout mismatch");
		requireGraphics()->polygon(toCppDrawMode(mode), reinterpret_cast<const love::Vector2 *>(points), count);
	});
}

LOVE_API void love_graphics_polygon_str(const char *mode, const love_Vector2 *points, size_t count)
{
	if (points == nullptr || count < 3)
		return;
	love::runtime::ErrorState::guard([mode, points, count]() {
		static_assert(sizeof(love_Vector2) == sizeof(love::Vector2), "Vector2 layout mismatch");
		requireGraphics()->polygon(toCppDrawModeStr(mode), reinterpret_cast<const love::Vector2 *>(points), count);
	});
}

LOVE_API love_Texture *love_graphics_new_image(const char *path)
{
	return love::runtime::ErrorState::guardReturn<love_Texture *>(
		[path]() -> love_Texture * {
			if (path == nullptr)
				throw love::Exception("Image path cannot be NULL.");
			love::graphics::Texture::Settings settings;
			auto *tex = trackNewObject(love::runtime::newImage(path, settings));
			return reinterpret_cast<love_Texture *>(static_cast<love::Object *>(tex));
		},
		nullptr);
}

LOVE_API love_Texture *love_graphics_new_image_ex(const char *path, const love_ImageSettings *settings)
{
	return love::runtime::ErrorState::guardReturn<love_Texture *>(
		[path, settings]() -> love_Texture * {
			if (path == nullptr)
				throw love::Exception("Image path cannot be NULL.");
			love::graphics::Texture::Settings s = toCppImageSettings(settings);
			bool dpiscaleSet = (settings != nullptr && settings->dpiscale > 0.0f);
			auto *tex = trackNewObject(love::runtime::newImage(path, s, dpiscaleSet));
			return reinterpret_cast<love_Texture *>(static_cast<love::Object *>(tex));
		},
		nullptr);
}

LOVE_API love_Texture *love_graphics_new_image_from_data(love_ImageData *data, const love_ImageSettings *settings)
{
	return love::runtime::ErrorState::guardReturn<love_Texture *>(
		[data, settings]() -> love_Texture * {
			if (data == nullptr)
				throw love::Exception("ImageData cannot be NULL.");
			auto *idata = static_cast<love::image::ImageData *>(reinterpret_cast<love::Object *>(data));
			love::graphics::Texture::Settings s = toCppImageSettings(settings);
			auto *tex = trackNewObject(love::runtime::newImage(idata, s));
			return reinterpret_cast<love_Texture *>(static_cast<love::Object *>(tex));
		},
		nullptr);
}

LOVE_API love_Texture *love_graphics_new_canvas(int32_t w, int32_t h)
{
	return love::runtime::ErrorState::guardReturn<love_Texture *>(
		[w, h]() -> love_Texture * {
			love::graphics::Texture::Settings settings;
			settings.width = w;
			settings.height = h;
			settings.renderTarget = true;
			auto *tex = trackNewObject(requireGraphics()->newTexture(settings));
			return reinterpret_cast<love_Texture *>(static_cast<love::Object *>(tex));
		},
		nullptr);
}

LOVE_API love_Texture *love_graphics_new_canvas_ex(int32_t w, int32_t h, const love_CanvasSettings *settings)
{
	return love::runtime::ErrorState::guardReturn<love_Texture *>(
		[w, h, settings]() -> love_Texture * {
			love::graphics::Texture::Settings s;
			s.width = w;
			s.height = h;
			s.renderTarget = true;
			if (settings != nullptr)
			{
				s.format = toCppPixelFormat(settings->format);
				s.msaa = settings->msaa;
				if (settings->dpiscale > 0.0f)
					s.dpiScale = settings->dpiscale;
				s.readable = settings->readable != 0;
			}
			auto *tex = trackNewObject(requireGraphics()->newTexture(s));
			return reinterpret_cast<love_Texture *>(static_cast<love::Object *>(tex));
		},
		nullptr);
}

LOVE_API void love_graphics_set_canvas(love_Texture *canvas)
{
	love::runtime::ErrorState::guard([canvas]() {
		auto *gfx = requireGraphics();
		if (canvas == nullptr)
		{
			gfx->setRenderTarget();
			return;
		}
		auto *tex = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(canvas));
		gfx->setRenderTarget(love::graphics::Graphics::RenderTarget(tex), 0);
	});
}

LOVE_API void love_graphics_set_render_targets(const love_RenderTargetDesc *targets, size_t count, uint8_t depth, uint8_t stencil)
{
	love::runtime::ErrorState::guard([targets, count, depth, stencil]() {
		auto *gfx = requireGraphics();
		if (targets == nullptr || count == 0)
		{
			gfx->setRenderTarget();
			return;
		}

		love::graphics::Graphics::RenderTargets rts;
		rts.temporaryRTFlags = 0;
		if (depth != 0)
			rts.temporaryRTFlags |= love::graphics::Graphics::TEMPORARY_RT_DEPTH;
		if (stencil != 0)
			rts.temporaryRTFlags |= love::graphics::Graphics::TEMPORARY_RT_STENCIL;

		std::vector<love::graphics::OptionalColorD> clearColors;
		bool anyClear = false;
		clearColors.reserve(count);

		for (size_t i = 0; i < count; ++i)
		{
			auto *tex = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(targets[i].canvas));
			rts.colors.emplace_back(tex, targets[i].slice, targets[i].mipmap);
			if (targets[i].clear != 0)
			{
				anyClear = true;
				clearColors.emplace_back(love::ColorD(
					targets[i].clear_color.r,
					targets[i].clear_color.g,
					targets[i].clear_color.b,
					targets[i].clear_color.a));
			}
			else
			{
				clearColors.emplace_back();
			}
		}

		gfx->setRenderTargets(rts);
		if (anyClear)
			gfx->clear(clearColors, love::OptionalInt(), love::OptionalDouble());
	});
}

LOVE_API void love_texture_get_dimensions(love_Texture *tex, int32_t *w, int32_t *h)
{
	love::runtime::ErrorState::guard([tex, w, h]() {
		if (tex == nullptr)
			throw love::Exception("Texture cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		if (w != nullptr) *w = static_cast<int32_t>(t->getWidth());
		if (h != nullptr) *h = static_cast<int32_t>(t->getHeight());
	});
}

LOVE_API void love_texture_set_filter_enum(love_Texture *tex, love_FilterMode min_f, love_FilterMode mag_f, float anisotropy)
{
	love::runtime::ErrorState::guard([tex, min_f, mag_f, anisotropy]() {
		if (tex == nullptr)
			throw love::Exception("Texture cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		love::graphics::SamplerState s = t->getSamplerState();
		s.minFilter = toCppFilterMode(min_f);
		s.magFilter = toCppFilterMode(mag_f);
		s.maxAnisotropy = anisotropy > 0.0f ? anisotropy : 1.0f;
		t->setSamplerState(s);
	});
}

LOVE_API void love_texture_set_filter_str(love_Texture *tex, const char *min_f, const char *mag_f, float anisotropy)
{
	love::runtime::ErrorState::guard([tex, min_f, mag_f, anisotropy]() {
		if (tex == nullptr)
			throw love::Exception("Texture cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		love::graphics::SamplerState s = t->getSamplerState();
		s.minFilter = toCppFilterModeStr(min_f);
		s.magFilter = mag_f != nullptr ? toCppFilterModeStr(mag_f) : s.minFilter;
		s.maxAnisotropy = anisotropy > 0.0f ? anisotropy : 1.0f;
		t->setSamplerState(s);
	});
}

LOVE_API void love_texture_set_mipmap_filter_enum(love_Texture *tex, love_FilterMode filter, float sharpness)
{
	love::runtime::ErrorState::guard([tex, filter, sharpness]() {
		if (tex == nullptr)
			throw love::Exception("Texture cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		love::graphics::SamplerState s = t->getSamplerState();
		if (filter == LOVE_FILTER_DEFAULT)
			s.mipmapFilter = love::graphics::SamplerState::MIPMAP_FILTER_NONE;
		else if (filter == LOVE_FILTER_NEAREST)
			s.mipmapFilter = love::graphics::SamplerState::MIPMAP_FILTER_NEAREST;
		else if (filter == LOVE_FILTER_LINEAR)
			s.mipmapFilter = love::graphics::SamplerState::MIPMAP_FILTER_LINEAR;
		else
			throw love::Exception("Invalid enum value: love_FilterMode");
		s.lodBias = -sharpness;
		t->setSamplerState(s);
	});
}

LOVE_API void love_texture_set_mipmap_filter_str(love_Texture *tex, const char *filter, float sharpness)
{
	love::runtime::ErrorState::guard([tex, filter, sharpness]() {
		if (tex == nullptr)
			throw love::Exception("Texture cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		love::graphics::SamplerState s = t->getSamplerState();
		if (filter == nullptr)
		{
			s.mipmapFilter = love::graphics::SamplerState::MIPMAP_FILTER_NONE;
		}
		else
		{
			love::graphics::SamplerState::FilterMode f = toCppFilterModeStr(filter);
			s.mipmapFilter = (f == love::graphics::SamplerState::FILTER_NEAREST)
				? love::graphics::SamplerState::MIPMAP_FILTER_NEAREST
				: love::graphics::SamplerState::MIPMAP_FILTER_LINEAR;
		}
		s.lodBias = -sharpness;
		t->setSamplerState(s);
	});
}

LOVE_API void love_texture_replace_pixels(love_Texture *tex, love_ImageData *data, int32_t slice, int32_t mipmap, int32_t x, int32_t y, uint8_t reload_mipmaps)
{
	love::runtime::ErrorState::guard([tex, data, slice, mipmap, x, y, reload_mipmaps]() {
		if (tex == nullptr || data == nullptr)
			throw love::Exception("Texture and ImageData cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		auto *idata = static_cast<love::image::ImageData *>(reinterpret_cast<love::Object *>(data));
		t->replacePixels(idata, slice, mipmap, x, y, reload_mipmaps != 0);
	});
}

LOVE_API love_ImageData *love_graphics_readback_texture(love_Texture *tex, int32_t slice, int32_t mipmap, const love_Rect *rect)
{
	return love::runtime::ErrorState::guardReturn<love_ImageData *>(
		[tex, slice, mipmap, rect]() -> love_ImageData * {
			if (tex == nullptr)
				throw love::Exception("Texture cannot be NULL.");
			auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
			love::Rect r{ 0, 0, t->getWidth(mipmap), t->getHeight(mipmap) };
			if (rect != nullptr)
				r = love::Rect{ rect->x, rect->y, rect->w, rect->h };
			auto *idata = trackNewObject(requireGraphics()->readbackTexture(t, slice, mipmap, r, nullptr, 0, 0));
			return reinterpret_cast<love_ImageData *>(static_cast<love::Object *>(idata));
		},
		nullptr);
}

LOVE_API void love_graphics_capture_screenshot(love_ScreenshotCallback cb, void *userdata)
{
	love::runtime::ErrorState::guard([cb, userdata]() {
		auto *gfx = requireGraphics();
		love::graphics::Graphics::ScreenshotInfo info;
		info.callback = screenshotCallbackTrampoline;
		info.data = new ScreenshotTrampolineData{ cb, userdata };
		gfx->captureScreenshot(info);
	});
}

LOVE_API love_Quad *love_graphics_new_quad(float x, float y, float w, float h, float sw, float sh)
{
	return love::runtime::ErrorState::guardReturn<love_Quad *>(
		[x, y, w, h, sw, sh]() -> love_Quad * {
			love::graphics::Quad::Viewport vp{ x, y, w, h };
			auto *quad = trackNewObject(requireGraphics()->newQuad(vp, sw, sh));
			return reinterpret_cast<love_Quad *>(static_cast<love::Object *>(quad));
		},
		nullptr);
}

LOVE_API void love_quad_set_viewport(love_Quad *quad, float x, float y, float w, float h, float sw, float sh)
{
	love::runtime::ErrorState::guard([quad, x, y, w, h, sw, sh]() {
		if (quad == nullptr)
			throw love::Exception("Quad cannot be NULL.");
		auto *q = static_cast<love::graphics::Quad *>(reinterpret_cast<love::Object *>(quad));
		love::graphics::Quad::Viewport vp{ x, y, w, h };
		q->refresh(vp, sw, sh);
	});
}

LOVE_API void love_quad_get_viewport(love_Quad *quad, float *x, float *y, float *w, float *h, float *sw, float *sh)
{
	love::runtime::ErrorState::guard([quad, x, y, w, h, sw, sh]() {
		if (quad == nullptr)
			throw love::Exception("Quad cannot be NULL.");
		auto *q = static_cast<love::graphics::Quad *>(reinterpret_cast<love::Object *>(quad));
		love::graphics::Quad::Viewport vp = q->getViewport();
		if (x != nullptr) *x = static_cast<float>(vp.x);
		if (y != nullptr) *y = static_cast<float>(vp.y);
		if (w != nullptr) *w = static_cast<float>(vp.w);
		if (h != nullptr) *h = static_cast<float>(vp.h);
		if (sw != nullptr) *sw = static_cast<float>(q->getTextureWidth());
		if (sh != nullptr) *sh = static_cast<float>(q->getTextureHeight());
	});
}

LOVE_API void love_graphics_draw(void *drawable, float x, float y)
{
	love::runtime::ErrorState::guard([drawable, x, y]() {
		if (drawable == nullptr)
			throw love::Exception("Drawable cannot be NULL.");
		auto *d = dynamic_cast<love::graphics::Drawable *>(static_cast<love::Object *>(drawable));
		assert(d != nullptr && "Object passed to love_graphics_draw is not a Drawable");
		if (d == nullptr)
			throw love::Exception("Object is not a Drawable.");
		love::Matrix4 m;
		m.setTransformation(x, y, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		requireGraphics()->draw(d, m);
	});
}

LOVE_API void love_graphics_draw_ex(void *drawable, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky)
{
	love::runtime::ErrorState::guard([drawable, x, y, r, sx, sy, ox, oy, kx, ky]() {
		if (drawable == nullptr)
			throw love::Exception("Drawable cannot be NULL.");
		auto *d = dynamic_cast<love::graphics::Drawable *>(static_cast<love::Object *>(drawable));
		assert(d != nullptr && "Object passed to love_graphics_draw_ex is not a Drawable");
		if (d == nullptr)
			throw love::Exception("Object is not a Drawable.");
		love::Matrix4 m;
		m.setTransformation(x, y, r, sx, sy, ox, oy, kx, ky);
		requireGraphics()->draw(d, m);
	});
}

LOVE_API void love_graphics_draw_quad(love_Texture *tex, love_Quad *quad, float x, float y)
{
	love::runtime::ErrorState::guard([tex, quad, x, y]() {
		if (tex == nullptr || quad == nullptr)
			throw love::Exception("Texture and Quad cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		auto *q = static_cast<love::graphics::Quad *>(reinterpret_cast<love::Object *>(quad));
		love::Matrix4 m;
		m.setTransformation(x, y, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		requireGraphics()->draw(t, q, m);
	});
}

LOVE_API void love_graphics_draw_quad_ex(love_Texture *tex, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky)
{
	love::runtime::ErrorState::guard([tex, quad, x, y, r, sx, sy, ox, oy, kx, ky]() {
		if (tex == nullptr || quad == nullptr)
			throw love::Exception("Texture and Quad cannot be NULL.");
		auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
		auto *q = static_cast<love::graphics::Quad *>(reinterpret_cast<love::Object *>(quad));
		love::Matrix4 m;
		m.setTransformation(x, y, r, sx, sy, ox, oy, kx, ky);
		requireGraphics()->draw(t, q, m);
	});
}

LOVE_API love_Font *love_graphics_new_font(const char *path, float size)
{
	return love::runtime::ErrorState::guardReturn<love_Font *>(
		[path, size]() -> love_Font * {
			int sz = size > 0.0f ? static_cast<int>(size) : 12;
			love::graphics::Font *font = nullptr;
			if (path == nullptr || path[0] == '\0')
				font = love::runtime::newDefaultFont(size > 0.0f ? sz : 13);
			else
				font = love::runtime::newFont(path, sz);
			trackNewObject(font);
			return reinterpret_cast<love_Font *>(static_cast<love::Object *>(font));
		},
		nullptr);
}

LOVE_API void love_graphics_set_font(love_Font *font)
{
	love::runtime::ErrorState::guard([font]() {
		auto *f = static_cast<love::graphics::Font *>(reinterpret_cast<love::Object *>(font));
		requireGraphics()->setFont(f);
	});
}

LOVE_API void love_graphics_print(const char *text, float x, float y)
{
	if (text == nullptr)
		return;
	love::runtime::ErrorState::guard([text, x, y]() {
		std::vector<love::font::ColoredString> cstr = { { text, love::Colorf(1.0f, 1.0f, 1.0f, 1.0f) } };
		love::Matrix4 m;
		m.setTransformation(x, y, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		requireGraphics()->print(cstr, m);
	});
}

LOVE_API void love_graphics_print_n(const char *text, size_t len, float x, float y)
{
	if (text == nullptr)
		return;
	love::runtime::ErrorState::guard([text, len, x, y]() {
		std::vector<love::font::ColoredString> cstr = { { std::string(text, len), love::Colorf(1.0f, 1.0f, 1.0f, 1.0f) } };
		love::Matrix4 m;
		m.setTransformation(x, y, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		requireGraphics()->print(cstr, m);
	});
}

LOVE_API float love_font_get_height(love_Font *font)
{
	return love::runtime::ErrorState::guardReturn<float>(
		[font]() -> float {
			if (font == nullptr)
				throw love::Exception("Font cannot be NULL.");
			auto *f = static_cast<love::graphics::Font *>(reinterpret_cast<love::Object *>(font));
			return f->getHeight();
		},
		0.0f);
}

LOVE_API float love_font_get_width(love_Font *font, const char *text)
{
	return love::runtime::ErrorState::guardReturn<float>(
		[font, text]() -> float {
			if (font == nullptr)
				throw love::Exception("Font cannot be NULL.");
			auto *f = static_cast<love::graphics::Font *>(reinterpret_cast<love::Object *>(font));
			return f->getWidth(text != nullptr ? std::string(text) : std::string());
		},
		0.0f);
}

LOVE_API float love_font_get_width_n(love_Font *font, const char *text, size_t len)
{
	return love::runtime::ErrorState::guardReturn<float>(
		[font, text, len]() -> float {
			if (font == nullptr)
				throw love::Exception("Font cannot be NULL.");
			auto *f = static_cast<love::graphics::Font *>(reinterpret_cast<love::Object *>(font));
			return f->getWidth(text != nullptr ? std::string(text, len) : std::string());
		},
		0.0f);
}

LOVE_API love_Shader *love_graphics_new_shader(const char *vs, const char *fs)
{
	return love::runtime::ErrorState::guardReturn<love_Shader *>(
		[vs, fs]() -> love_Shader * {
			auto *shader = trackNewObject(love::runtime::newShader(vs, fs));
			return reinterpret_cast<love_Shader *>(static_cast<love::Object *>(shader));
		},
		nullptr);
}

LOVE_API void love_graphics_set_shader(love_Shader *shader)
{
	love::runtime::ErrorState::guard([shader]() {
		auto *gfx = requireGraphics();
		if (shader == nullptr)
		{
			gfx->setShader();
			return;
		}
		auto *s = static_cast<love::graphics::Shader *>(reinterpret_cast<love::Object *>(shader));
		gfx->setShader(s);
	});
}

LOVE_API love_SpriteBatch *love_graphics_new_sprite_batch(love_Texture *tex, int32_t max_sprites)
{
	return love::runtime::ErrorState::guardReturn<love_SpriteBatch *>(
		[tex, max_sprites]() -> love_SpriteBatch * {
			if (tex == nullptr)
				throw love::Exception("Texture cannot be NULL.");
			auto *t = static_cast<love::graphics::Texture *>(reinterpret_cast<love::Object *>(tex));
			auto *sb = trackNewObject(requireGraphics()->newSpriteBatch(t, max_sprites, love::graphics::BUFFERDATAUSAGE_DYNAMIC));
			return reinterpret_cast<love_SpriteBatch *>(static_cast<love::Object *>(sb));
		},
		nullptr);
}

LOVE_API uint32_t love_sprite_batch_add(love_SpriteBatch *batch, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky)
{
	return love::runtime::ErrorState::guardReturn<uint32_t>(
		[batch, x, y, r, sx, sy, ox, oy, kx, ky]() -> uint32_t {
			if (batch == nullptr)
				throw love::Exception("SpriteBatch cannot be NULL.");
			auto *sb = static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch));
			love::Matrix4 m;
			m.setTransformation(x, y, r, sx, sy, ox, oy, kx, ky);
			return static_cast<uint32_t>(sb->add(m));
		},
		0);
}

LOVE_API uint32_t love_sprite_batch_add_quad(love_SpriteBatch *batch, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky)
{
	return love::runtime::ErrorState::guardReturn<uint32_t>(
		[batch, quad, x, y, r, sx, sy, ox, oy, kx, ky]() -> uint32_t {
			if (batch == nullptr || quad == nullptr)
				throw love::Exception("SpriteBatch and Quad cannot be NULL.");
			auto *sb = static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch));
			auto *q = static_cast<love::graphics::Quad *>(reinterpret_cast<love::Object *>(quad));
			love::Matrix4 m;
			m.setTransformation(x, y, r, sx, sy, ox, oy, kx, ky);
			return static_cast<uint32_t>(sb->add(q, m));
		},
		0);
}

LOVE_API void love_sprite_batch_set(love_SpriteBatch *batch, uint32_t index, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky)
{
	love::runtime::ErrorState::guard([batch, index, x, y, r, sx, sy, ox, oy, kx, ky]() {
		if (batch == nullptr)
			throw love::Exception("SpriteBatch cannot be NULL.");
		auto *sb = static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch));
		love::Matrix4 m;
		m.setTransformation(x, y, r, sx, sy, ox, oy, kx, ky);
		sb->add(m, static_cast<int>(index));
	});
}

LOVE_API void love_sprite_batch_set_color(love_SpriteBatch *batch, float r, float g, float b, float a)
{
	love::runtime::ErrorState::guard([batch, r, g, b, a]() {
		if (batch == nullptr)
			throw love::Exception("SpriteBatch cannot be NULL.");
		auto *sb = static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch));
		sb->setColor(love::Colorf(r, g, b, a));
	});
}

LOVE_API void love_sprite_batch_flush(love_SpriteBatch *batch)
{
	love::runtime::ErrorState::guard([batch]() {
		if (batch == nullptr)
			throw love::Exception("SpriteBatch cannot be NULL.");
		static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch))->flush();
	});
}

LOVE_API void love_sprite_batch_clear(love_SpriteBatch *batch)
{
	love::runtime::ErrorState::guard([batch]() {
		if (batch == nullptr)
			throw love::Exception("SpriteBatch cannot be NULL.");
		static_cast<love::graphics::SpriteBatch *>(reinterpret_cast<love::Object *>(batch))->clear();
	});
}

LOVE_API love_ImageData *love_image_new_image_data(const char *path)
{
	return love::runtime::ErrorState::guardReturn<love_ImageData *>(
		[path]() -> love_ImageData * {
			if (path == nullptr)
				throw love::Exception("ImageData path cannot be NULL.");
			love::StrongRef<love::filesystem::FileData> fd(love::runtime::getFileData(path), love::Acquire::NORETAIN);
			auto *idata = trackNewObject(requireImage()->newImageData(fd));
			return reinterpret_cast<love_ImageData *>(static_cast<love::Object *>(idata));
		},
		nullptr);
}

LOVE_API love_Color love_image_data_get_pixel(love_ImageData *data, int32_t x, int32_t y)
{
	return love::runtime::ErrorState::guardReturn<love_Color>(
		[data, x, y]() -> love_Color {
			if (data == nullptr)
				throw love::Exception("ImageData cannot be NULL.");
			auto *idata = static_cast<love::image::ImageData *>(reinterpret_cast<love::Object *>(data));
			love::Colorf c = idata->getPixel(x, y);
			return { c.r, c.g, c.b, c.a };
		},
		love_Color{ 0.0f, 0.0f, 0.0f, 0.0f });
}

LOVE_API void love_image_data_set_pixel(love_ImageData *data, int32_t x, int32_t y, love_Color c)
{
	love::runtime::ErrorState::guard([data, x, y, c]() {
		if (data == nullptr)
			throw love::Exception("ImageData cannot be NULL.");
		auto *idata = static_cast<love::image::ImageData *>(reinterpret_cast<love::Object *>(data));
		idata->setPixel(x, y, love::Colorf(c.r, c.g, c.b, c.a));
	});
}

} // extern "C"
