#include <love/liblove.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GOLDEN_W 64
#define GOLDEN_H 64
#define GOLDEN_PIXELS (GOLDEN_W * GOLDEN_H * 4)

static int file_exists(const char *path)
{
	FILE *f = fopen(path, "rb");
	if (f != NULL)
	{
		fclose(f);
		return 1;
	}
	return 0;
}

static const char *resolve_testing_source_path(void)
{
	static const char *candidates[] = {
		"build-lua/testing-copy",
		"testing",
		"../testing",
		"../../testing",
		"../../../testing"
	};
	char probe[512];
	for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i)
	{
		snprintf(probe, sizeof(probe), "%s/conf.lua", candidates[i]);
		if (file_exists(probe))
			return candidates[i];
	}
	return "testing";
}

static const char *resolve_golden_source_path(void)
{
	static const char *candidates[] = {
		"tests/golden",
		"../tests/golden",
		"../../tests/golden",
		"../../../tests/golden"
	};
	char probe[512];
	for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i)
	{
		snprintf(probe, sizeof(probe), "%s/expected/love.test.graphics.Quad-1.png", candidates[i]);
		if (file_exists(probe))
			return candidates[i];
	}
	return "tests/golden";
}

static love_Config make_test_config(const char *argv0, const char *source_path)
{
	love_Config conf;
	memset(&conf, 0, sizeof(conf));
	conf.argv0 = argv0 ? argv0 : "";
	conf.identity = "love.test";
	conf.source_path = source_path;
	conf.title = "love.test";
	conf.modules_mask = LOVE_MOD_MVP;
	conf.window.width = 360;
	conf.window.height = 240;
	conf.window.resizable = 1;
	conf.window.depth = 1;
	conf.window.disable_dpiscale = 1;
	return conf;
}

static uint8_t float_to_u8(float v)
{
	if (v <= 0.0f)
		return 0;
	if (v >= 1.0f)
		return 255;
	return (uint8_t)(v * 255.0f + 0.5f);
}

static void extract_rgba8(love_ImageData *img, uint8_t *out_rgba)
{
	for (int32_t y = 0; y < GOLDEN_H; ++y)
	{
		for (int32_t x = 0; x < GOLDEN_W; ++x)
		{
			love_Color c = love_image_data_get_pixel(img, x, y);
			size_t idx = (size_t)(y * GOLDEN_W + x) * 4;
			out_rgba[idx + 0] = float_to_u8(c.r);
			out_rgba[idx + 1] = float_to_u8(c.g);
			out_rgba[idx + 2] = float_to_u8(c.b);
			out_rgba[idx + 3] = float_to_u8(c.a);
		}
	}
}

static int compare_with_expected_png(const char *name, const uint8_t *actual_rgba, const char *png_vfs_path)
{
	love_ImageData *expected = love_image_new_image_data(png_vfs_path);
	if (expected == NULL)
	{
		const char *err = love_get_error();
		fprintf(stderr, "FAIL [%s]: unable to load expected PNG '%s': %s\n",
			name, png_vfs_path, err ? err : "unknown error");
		return 1;
	}

	int max_diff = 0;
	int mismatch_count = 0;
	int first_x = -1;
	int first_y = -1;
	uint8_t first_exp[4] = {0};
	uint8_t first_act[4] = {0};

	for (int32_t y = 0; y < GOLDEN_H; ++y)
	{
		for (int32_t x = 0; x < GOLDEN_W; ++x)
		{
			love_Color ec = love_image_data_get_pixel(expected, x, y);
			uint8_t exp_rgba[4] = {
				float_to_u8(ec.r),
				float_to_u8(ec.g),
				float_to_u8(ec.b),
				float_to_u8(ec.a)
			};
			size_t idx = (size_t)(y * GOLDEN_W + x) * 4;
			for (int ch = 0; ch < 4; ++ch)
			{
				int diff = abs((int)actual_rgba[idx + ch] - (int)exp_rgba[ch]);
				if (diff > max_diff)
					max_diff = diff;
				if (diff > 1)
				{
					if (mismatch_count == 0)
					{
						first_x = x;
						first_y = y;
						memcpy(first_exp, exp_rgba, 4);
						memcpy(first_act, &actual_rgba[idx], 4);
					}
					mismatch_count++;
					break;
				}
			}
		}
	}

	love_release(expected);

	if (mismatch_count > 0)
	{
		fprintf(stderr,
			"FAIL [%s]: %d pixels exceeded <=1 LSB tolerance (max_diff=%d). "
			"First at (%d,%d): expected=(%u,%u,%u,%u) actual=(%u,%u,%u,%u)\n",
			name, mismatch_count, max_diff, first_x, first_y,
			first_exp[0], first_exp[1], first_exp[2], first_exp[3],
			first_act[0], first_act[1], first_act[2], first_act[3]);
		return 1;
	}

	printf("PASS [%s]: matched %s (max channel diff = %d <= 1 LSB)\n",
		name, png_vfs_path, max_diff);
	return 0;
}

static int run_quad_1(uint8_t *out_rgba)
{
	love_Texture *texture = love_graphics_new_image("resources/love.png");
	love_Quad *quad = love_graphics_new_quad(0.0f, 0.0f, 32.0f, 32.0f, 64.0f, 64.0f);
	love_Texture *canvas = love_graphics_new_canvas(GOLDEN_W, GOLDEN_H);
	if (texture == NULL || quad == NULL || canvas == NULL)
	{
		fprintf(stderr, "FAIL [Quad-1]: failed to create resources: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(quad);
		love_release(texture);
		return 1;
	}

	love_graphics_set_canvas(canvas);
	love_graphics_draw_quad(texture, quad, 0.0f, 0.0f);
	love_quad_set_viewport(quad, 32.0f, 32.0f, 32.0f, 32.0f, 64.0f, 64.0f);
	love_graphics_draw_quad(texture, quad, 32.0f, 32.0f);
	love_graphics_set_canvas(NULL);

	love_ImageData *imgdata = love_graphics_readback_texture(canvas, 0, 0, NULL);
	if (imgdata == NULL)
	{
		fprintf(stderr, "FAIL [Quad-1]: readback failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(quad);
		love_release(texture);
		return 1;
	}

	extract_rgba8(imgdata, out_rgba);

	love_release(imgdata);
	love_release(canvas);
	love_release(quad);
	love_release(texture);
	return 0;
}

static int run_image_1(uint8_t *out_rgba)
{
	love_ImageSettings img_settings = { 1.0f, 1, 0 };
	love_Texture *image = love_graphics_new_image_ex("resources/love.png", &img_settings);
	love_ImageData *rimage = love_image_new_image_data("resources/loveinv.png");
	love_Texture *canvas = love_graphics_new_canvas(GOLDEN_W, GOLDEN_H);
	if (image == NULL || rimage == NULL || canvas == NULL)
	{
		fprintf(stderr, "FAIL [Image-1]: failed to create resources: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(rimage);
		love_release(image);
		return 1;
	}

	love_texture_replace_pixels(image, rimage, 0, 0, 0, 0, 0);

	love_graphics_set_canvas(canvas);
	love_graphics_draw(image, 0.0f, 0.0f);
	love_graphics_set_canvas(NULL);

	love_ImageData *imgdata = love_graphics_readback_texture(canvas, 0, 0, NULL);
	if (imgdata == NULL)
	{
		fprintf(stderr, "FAIL [Image-1]: readback failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(rimage);
		love_release(image);
		return 1;
	}

	love_Color px = love_image_data_get_pixel(imgdata, 25, 25);
	float sum_diff = (px.r + px.g + px.b) - 3.0f;
	if (sum_diff < -0.02f || sum_diff > 0.02f)
	{
		fprintf(stderr, "FAIL [Image-1]: pixel(25,25) expected white, got (%f, %f, %f)\n",
			px.r, px.g, px.b);
		love_release(imgdata);
		love_release(canvas);
		love_release(rimage);
		love_release(image);
		return 1;
	}

	extract_rgba8(imgdata, out_rgba);

	love_release(imgdata);
	love_release(canvas);
	love_release(rimage);
	love_release(image);
	return 0;
}

int main(int argc, char **argv)
{
	const char *argv0 = (argc > 0 && argv != NULL) ? argv[0] : "";
	uint8_t *quad_rgba = (uint8_t *)malloc(GOLDEN_PIXELS);
	uint8_t *image_rgba = (uint8_t *)malloc(GOLDEN_PIXELS);
	if (quad_rgba == NULL || image_rgba == NULL)
	{
		free(quad_rgba);
		free(image_rgba);
		fprintf(stderr, "FAIL: out of memory\n");
		return 1;
	}

	int status = 0;

	/* Phase 1: Initialize with testing source_path, replicate Quad-1 & Image-1 */
	love_Config conf1 = make_test_config(argv0, resolve_testing_source_path());
	if (!love_init(&conf1))
	{
		fprintf(stderr, "FAIL [Phase 1]: love_init failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		free(quad_rgba);
		free(image_rgba);
		return 1;
	}

	love_graphics_set_default_filter_enum(LOVE_FILTER_NEAREST, LOVE_FILTER_NEAREST, 1.0f);

	if (run_quad_1(quad_rgba) != 0)
		status = 1;
	if (run_image_1(image_rgba) != 0)
		status = 1;

	love_event_clear();
	love_quit();

	/* Phase 2: Exercise love_quit() -> love_init() restart cycle and verify against tests/golden/expected/ */
	love_Config conf2 = make_test_config(argv0, resolve_golden_source_path());
	if (!love_init(&conf2))
	{
		fprintf(stderr, "FAIL [Phase 2]: love_init after love_quit failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		free(quad_rgba);
		free(image_rgba);
		return 1;
	}

	if (status == 0)
	{
		if (compare_with_expected_png("Quad-1", quad_rgba, "expected/love.test.graphics.Quad-1.png") != 0)
			status = 1;
		if (compare_with_expected_png("Image-1", image_rgba, "expected/love.test.graphics.Image-1.png") != 0)
			status = 1;
	}

	if (love_graphics_is_active())
	{
		love_graphics_origin();
		love_graphics_clear();
		love_graphics_present();
	}

	love_event_clear();
	love_quit();

	free(quad_rgba);
	free(image_rgba);

	if (status == 0)
		printf("PASS: golden_quad (Quad-1, Image-1, restart cycle)\n");

	return status;
}
