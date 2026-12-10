#if defined(__linux__) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include <love/liblove.h>

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
		snprintf(probe, sizeof(probe), "%s/expected/love.test.graphics.Canvas-1.png", candidates[i]);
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

static int compare_canvas_with_expected_png(const char *name, love_Texture *canvas, int32_t w, int32_t h, const char *png_vfs_path)
{
	love_ImageData *actual = love_graphics_readback_texture(canvas, 0, 0, NULL);
	if (actual == NULL)
	{
		fprintf(stderr, "FAIL [%s]: readback failed: %s\n",
			name, love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	love_ImageData *expected = love_image_new_image_data(png_vfs_path);
	if (expected == NULL)
	{
		fprintf(stderr, "FAIL [%s]: unable to load expected PNG '%s': %s\n",
			name, png_vfs_path, love_get_error() ? love_get_error() : "unknown");
		love_release(actual);
		return 1;
	}

	int max_diff = 0;
	int mismatch_count = 0;
	int first_x = -1;
	int first_y = -1;
	uint8_t first_exp[4] = {0};
	uint8_t first_act[4] = {0};

	for (int32_t y = 0; y < h; ++y)
	{
		for (int32_t x = 0; x < w; ++x)
		{
			love_Color ac = love_image_data_get_pixel(actual, x, y);
			love_Color ec = love_image_data_get_pixel(expected, x, y);
			uint8_t act_rgba[4] = {
				float_to_u8(ac.r),
				float_to_u8(ac.g),
				float_to_u8(ac.b),
				float_to_u8(ac.a)
			};
			uint8_t exp_rgba[4] = {
				float_to_u8(ec.r),
				float_to_u8(ec.g),
				float_to_u8(ec.b),
				float_to_u8(ec.a)
			};

			for (int ch = 0; ch < 4; ++ch)
			{
				int diff = abs((int)act_rgba[ch] - (int)exp_rgba[ch]);
				if (diff > max_diff)
					max_diff = diff;
				if (diff > 1)
				{
					if (mismatch_count == 0)
					{
						first_x = x;
						first_y = y;
						memcpy(first_exp, exp_rgba, 4);
						memcpy(first_act, act_rgba, 4);
					}
					mismatch_count++;
					break;
				}
			}
		}
	}

	love_release(expected);
	love_release(actual);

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

static int run_canvas_1(void)
{
	love_CanvasSettings cs = { LOVE_PIXELFORMAT_NORMAL, 0, 1.0f, 1 };
	love_Texture *canvas = love_graphics_new_canvas_ex(100, 100, &cs);
	if (canvas == NULL)
	{
		fprintf(stderr, "FAIL [Canvas-1]: new_canvas_ex failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	int32_t cw = 0, ch = 0;
	love_texture_get_dimensions(canvas, &cw, &ch);
	if (!love_texture_is_canvas(canvas) || cw != 100 || ch != 100)
	{
		fprintf(stderr, "FAIL [Canvas-1]: unexpected canvas metadata (is_canvas=%u, %dx%d)\n",
			(unsigned)love_texture_is_canvas(canvas), cw, ch);
		love_release(canvas);
		return 1;
	}

	love_RenderTargetDesc rt;
	memset(&rt, 0, sizeof(rt));
	rt.canvas = canvas;
	rt.clear = 1;

	love_graphics_set_render_targets(&rt, 1, 0, 0);
	love_graphics_set_color(1.0f, 0.0f, 0.0f, 1.0f);
	love_graphics_rectangle_enum(LOVE_DRAW_FILL, 0.0f, 0.0f, 200.0f, 200.0f);
	love_graphics_set_color(1.0f, 1.0f, 1.0f, 1.0f);
	love_graphics_set_render_targets(NULL, 0, 0, 0);

	int rc = compare_canvas_with_expected_png(
		"Canvas-1", canvas, 100, 100,
		"golden_expected/expected/love.test.graphics.Canvas-1.png");

	love_release(canvas);
	return rc;
}

static int run_font_1(void)
{
	love_Font *font = love_graphics_new_font("resources/font.ttf", 8.0f);
	love_Texture *canvas = love_graphics_new_canvas(16, 16);
	if (font == NULL || canvas == NULL)
	{
		fprintf(stderr, "FAIL [Font-1]: failed to create resources: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(font);
		return 1;
	}

	if (love_font_get_ascent(font) != 6 ||
		love_font_get_descent(font) != -2 ||
		fabsf(love_font_get_baseline(font) - 6.0f) > 0.01f ||
		fabsf(love_font_get_height(font) - 8.0f) > 0.01f ||
		fabsf(love_font_get_width(font, "test") - 24.0f) > 0.01f ||
		!love_font_has_glyphs(font, "test") ||
		fabsf(love_font_get_line_height(font) - 1.0f) > 0.01f ||
		fabsf(love_font_get_dpi_scale(font) - 1.0f) > 0.01f)
	{
		fprintf(stderr, "FAIL [Font-1]: font metrics mismatch\n");
		love_release(canvas);
		love_release(font);
		return 1;
	}

	love_graphics_set_canvas(canvas);
	love_graphics_set_font(font);
	love_graphics_print("Aa", 0.0f, 5.0f);
	love_graphics_set_font(NULL);
	love_graphics_set_canvas(NULL);

	int rc = compare_canvas_with_expected_png(
		"Font-1", canvas, 16, 16,
		"golden_expected/expected/love.test.graphics.Font-1.png");

	love_release(canvas);
	love_release(font);
	return rc;
}

static int run_shader_1(void)
{
	static const char *vertexcode1 =
		"vec4 position(mat4 transform_projection, vec4 vertex_position) {\n"
		"  return transform_projection * vertex_position;\n"
		"}\n";

	static const char *pixelcode3 =
		"uniform vec4 col;\n"
		"uniform float overwrite;\n"
		"vec4 effect(vec4 color, Image tex, vec2 texture_coords, vec2 screen_coords) {\n"
		"  vec4 texcol = Texel(tex, texture_coords);\n"
		"  if (overwrite == 1.0) {\n"
		"    return col;\n"
		"  } else {\n"
		"    return texcol * color;\n"
		"  }\n"
		"}\n";

	love_Shader *shader = love_graphics_new_shader(vertexcode1, pixelcode3);
	love_Texture *canvas = love_graphics_new_canvas(16, 16);
	if (shader == NULL || canvas == NULL)
	{
		fprintf(stderr, "FAIL [Shader-1]: failed to create resources: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(shader);
		return 1;
	}

	const char *warnings = love_shader_get_warnings(shader);
	if ((warnings != NULL && warnings[0] != '\0') ||
		!love_shader_has_uniform(shader, "col") ||
		!love_shader_has_uniform(shader, "overwrite") ||
		love_shader_has_uniform(shader, "nonexistent"))
	{
		fprintf(stderr, "FAIL [Shader-1]: unexpected shader warnings or uniform check\n");
		love_release(canvas);
		love_release(shader);
		return 1;
	}

	love_graphics_push_ex(LOVE_STACK_ALL);
	love_graphics_set_canvas(canvas);
	love_graphics_set_color(1.0f, 1.0f, 0.0f, 1.0f);

	love_shader_send_float(shader, "overwrite", 1.0f);
	float red[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
	love_shader_send_floats(shader, "col", red, 4);
	love_graphics_set_shader(shader);
	love_graphics_rectangle_enum(LOVE_DRAW_FILL, 0.0f, 0.0f, 8.0f, 8.0f);
	love_graphics_set_shader(NULL);

	love_shader_send_float(shader, "overwrite", 0.0f);
	love_graphics_set_shader(shader);
	love_graphics_rectangle_enum(LOVE_DRAW_FILL, 8.0f, 8.0f, 8.0f, 8.0f);
	love_graphics_pop();

	int rc = compare_canvas_with_expected_png(
		"Shader-1", canvas, 16, 16,
		"golden_expected/expected/love.test.graphics.Shader-1.png");

	love_release(canvas);
	love_release(shader);
	return rc;
}

static int run_sprite_batch_test(void)
{
	love_Texture *tex = love_graphics_new_image("resources/love.png");
	love_Quad *quad = love_graphics_new_quad(0.0f, 0.0f, 32.0f, 32.0f, 64.0f, 64.0f);
	love_SpriteBatch *batch = (tex != NULL) ? love_graphics_new_sprite_batch(tex, 4) : NULL;
	love_Texture *canvas = love_graphics_new_canvas(64, 64);
	if (tex == NULL || quad == NULL || batch == NULL || canvas == NULL)
	{
		fprintf(stderr, "FAIL [SpriteBatch]: failed to create resources: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(canvas);
		love_release(batch);
		love_release(quad);
		love_release(tex);
		return 1;
	}

	love_sprite_batch_set_color(batch, 1.0f, 0.5f, 0.25f, 1.0f);
	uint32_t idx = love_sprite_batch_add_quad(
		batch, quad, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	love_sprite_batch_set(
		batch, idx, 16.0f, 16.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f);
	love_sprite_batch_flush(batch);

	if (love_sprite_batch_get_count(batch) != 1)
	{
		fprintf(stderr, "FAIL [SpriteBatch]: expected count 1, got %d\n",
			love_sprite_batch_get_count(batch));
		love_release(canvas);
		love_release(batch);
		love_release(quad);
		love_release(tex);
		return 1;
	}

	love_graphics_set_canvas(canvas);
	love_graphics_clear_rgba(0.0f, 0.0f, 0.0f, 0.0f);
	love_graphics_draw(batch, 0.0f, 0.0f);
	love_graphics_set_canvas(NULL);

	love_ImageData *img = love_graphics_readback_texture(canvas, 0, 0, NULL);
	int ok = 0;
	if (img != NULL)
	{
		for (int32_t y = 16; y < 48 && !ok; ++y)
		{
			for (int32_t x = 16; x < 48; ++x)
			{
				love_Color c = love_image_data_get_pixel(img, x, y);
				if (c.a > 0.1f)
				{
					ok = 1;
					break;
				}
			}
		}
		love_release(img);
	}

	love_release(canvas);
	love_release(batch);
	love_release(quad);
	love_release(tex);

	if (!ok)
	{
		fprintf(stderr, "FAIL [SpriteBatch]: no drawn pixels found in target region\n");
		return 1;
	}

	printf("PASS [SpriteBatch]: add_quad, set, set_color, flush\n");
	return 0;
}

static int run_audio_test(void)
{
	love_Source *src = love_audio_new_source_enum("resources/click.ogg", LOVE_SOURCE_STATIC);
	if (src == NULL)
	{
		fprintf(stderr, "FAIL [Audio]: new_source failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	love_source_set_volume(src, 0.5f);
	love_source_set_pitch(src, 1.25f);
	love_source_set_looping(src, 0);

	double dur = love_source_get_duration(src, LOVE_SOURCE_UNIT_SECONDS);
	if (dur <= 0.0 ||
		fabsf(love_source_get_volume(src) - 0.5f) > 0.01f ||
		fabsf(love_source_get_pitch(src) - 1.25f) > 0.01f)
	{
		fprintf(stderr, "FAIL [Audio]: unexpected source properties (dur=%f)\n", dur);
		love_release(src);
		return 1;
	}

	if (!love_source_play(src))
	{
		fprintf(stderr, "FAIL [Audio]: source_play failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_release(src);
		return 1;
	}

	love_source_stop(src);
	love_audio_stop();
	love_release(src);

	printf("PASS [Audio]: OpenAL/null Source lifecycle\n");
	return 0;
}

static int run_filesystem_test(const char *golden_path)
{
	love_FileInfo info;
	memset(&info, 0, sizeof(info));
	if (!love_filesystem_get_info("golden_expected/expected/love.test.graphics.Canvas-1.png", &info) ||
		info.type != LOVE_FILETYPE_FILE || info.size <= 0)
	{
		fprintf(stderr, "FAIL [Filesystem]: get_info on mounted expected PNG failed\n");
		return 1;
	}

	static const char payload[] = "love-cpp-m2-filesystem-check";
	const size_t payload_len = sizeof(payload) - 1;

	love_FileData *fd = love_filesystem_new_file_data(payload, payload_len, "mem.txt");
	if (fd == NULL)
	{
		fprintf(stderr, "FAIL [Filesystem]: new_file_data failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}
	if (love_file_data_get_size(fd) != payload_len ||
		memcmp(love_file_data_get_data(fd), payload, payload_len) != 0)
	{
		fprintf(stderr, "FAIL [Filesystem]: FileData contents mismatch\n");
		love_release(fd);
		return 1;
	}
	love_release(fd);

	const char *vfs_write_path = "golden_mvp_write_test.txt";
	if (!love_filesystem_write(vfs_write_path, payload, payload_len))
	{
		fprintf(stderr, "FAIL [Filesystem]: write failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	size_t read_len = 0;
	void *read_buf = love_filesystem_read(vfs_write_path, &read_len);
	if (read_buf == NULL || read_len != payload_len || memcmp(read_buf, payload, payload_len) != 0)
	{
		fprintf(stderr, "FAIL [Filesystem]: read mismatch\n");
		love_filesystem_free(read_buf);
		love_filesystem_remove(vfs_write_path);
		return 1;
	}
	love_filesystem_free(read_buf);
	love_filesystem_remove(vfs_write_path);

	const char *vfs_file_path = "golden_mvp_file_test.txt";
	love_File *wf = love_filesystem_new_file_enum(vfs_file_path, LOVE_FILE_WRITE);
	if (wf == NULL)
	{
		fprintf(stderr, "FAIL [Filesystem]: new_file(WRITE) failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}
	uint8_t wrote = love_file_write(wf, payload, payload_len);
	love_file_flush(wf);
	love_file_close(wf);
	love_release(wf);
	if (!wrote)
	{
		fprintf(stderr, "FAIL [Filesystem]: file_write failed\n");
		love_filesystem_remove(vfs_file_path);
		return 1;
	}

	love_File *rf = love_filesystem_new_file_enum(vfs_file_path, LOVE_FILE_READ);
	if (rf == NULL)
	{
		fprintf(stderr, "FAIL [Filesystem]: new_file(READ) failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		love_filesystem_remove(vfs_file_path);
		return 1;
	}
	size_t f_len = 0;
	void *f_buf = love_file_read(rf, &f_len);
	love_file_close(rf);
	love_release(rf);
	int file_ok = (f_buf != NULL && f_len == payload_len && memcmp(f_buf, payload, payload_len) == 0);
	love_filesystem_free(f_buf);
	love_filesystem_remove(vfs_file_path);
	if (!file_ok)
	{
		fprintf(stderr, "FAIL [Filesystem]: file_read mismatch\n");
		return 1;
	}

	if (!love_filesystem_unmount_full_path(golden_path))
	{
		fprintf(stderr, "FAIL [Filesystem]: unmount_full_path failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	printf("PASS [Filesystem]: mount_full_path, new_file, new_file_data, read, write, get_info, unmount_full_path\n");
	return 0;
}

int main(int argc, char **argv)
{
#if defined(__linux__)
	if (getenv("XDG_DATA_HOME") == NULL)
		setenv("XDG_DATA_HOME", "/tmp/love-golden-mvp-xdg", 0);
#endif
	const char *argv0 = (argc > 0 && argv != NULL) ? argv[0] : "";
	const char *testing_path = resolve_testing_source_path();
	const char *golden_path = resolve_golden_source_path();

	love_Config conf = make_test_config(argv0, testing_path);
	if (!love_init(&conf))
	{
		fprintf(stderr, "FAIL: love_init failed: %s\n",
			love_get_error() ? love_get_error() : "unknown");
		return 1;
	}

	if (!love_filesystem_mount_full_path(golden_path, "golden_expected", LOVE_MOUNT_READ, 1))
	{
		fprintf(stderr, "FAIL: mount_full_path('%s') failed: %s\n",
			golden_path, love_get_error() ? love_get_error() : "unknown");
		love_quit();
		return 1;
	}

	love_graphics_set_default_filter_enum(LOVE_FILTER_NEAREST, LOVE_FILTER_NEAREST, 1.0f);

	int status = 0;
	if (run_canvas_1() != 0)
		status = 1;
	if (run_font_1() != 0)
		status = 1;
	if (run_shader_1() != 0)
		status = 1;
	if (run_sprite_batch_test() != 0)
		status = 1;
	if (run_audio_test() != 0)
		status = 1;
	if (run_filesystem_test(golden_path) != 0)
		status = 1;

	if (love_graphics_is_active())
	{
		love_graphics_origin();
		love_graphics_clear();
		love_graphics_present();
	}

	love_event_clear();
	love_quit();

	if (status == 0)
		printf("PASS: golden_mvp (Canvas-1, Font-1, Shader-1, SpriteBatch, Audio, Filesystem)\n");

	return status;
}
