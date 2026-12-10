#include <love/liblove.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_max_frames(int argc, char **argv)
{
	for (int i = 1; i < argc; ++i)
	{
		if (strcmp(argv[i], "--smoke") == 0)
			return 2;
	}

	const char *env = getenv("LOVE_TEST_FRAMES");
	if (env != NULL && env[0] != '\0')
	{
		long val = strtol(env, NULL, 10);
		if (val > 0)
			return (int)val;
	}

	return 0;
}

static love_Texture *create_checker_texture(void)
{
	love_Texture *canvas = love_graphics_new_canvas(64, 64);
	if (canvas == NULL)
		return NULL;

	love_graphics_set_canvas(canvas);
	love_graphics_clear_rgba(0.15f, 0.25f, 0.45f, 1.0f);
	love_graphics_set_color(0.95f, 0.35f, 0.55f, 1.0f);
	love_graphics_rectangle_enum(LOVE_DRAW_FILL, 0.0f, 0.0f, 32.0f, 32.0f);
	love_graphics_set_color(0.35f, 0.75f, 0.90f, 1.0f);
	love_graphics_rectangle_enum(LOVE_DRAW_FILL, 32.0f, 32.0f, 32.0f, 32.0f);
	love_graphics_set_color(1.0f, 1.0f, 1.0f, 1.0f);
	love_graphics_set_canvas(NULL);

	return canvas;
}

int main(int argc, char **argv)
{
	int max_frames = parse_max_frames(argc, argv);

	love_Config conf;
	memset(&conf, 0, sizeof(conf));
	conf.argv0 = (argc > 0 && argv != NULL) ? argv[0] : "";
	conf.identity = "c99_quad";
	conf.title = "love-cpp C99 Quad Example";
	conf.modules_mask = LOVE_MOD_MVP;
	conf.window.width = 640;
	conf.window.height = 480;
	conf.window.vsync_mode = LOVE_VSYNC_ON;

	if (!love_init(&conf))
	{
		const char *err = love_get_error();
		fprintf(stderr, "love_init failed: %s\n", err != NULL ? err : "unknown error");
		return 1;
	}

	love_Texture *tex = create_checker_texture();
	love_Quad *quad = love_graphics_new_quad(0.0f, 0.0f, 32.0f, 32.0f, 64.0f, 64.0f);
	if (tex == NULL || quad == NULL)
	{
		const char *err = love_get_error();
		fprintf(stderr, "Failed to create graphics resources: %s\n", err != NULL ? err : "unknown error");
		love_release(quad);
		love_release(tex);
		love_quit();
		return 1;
	}

	love_timer_step();

	float angle = 0.0f;
	int frames = 0;
	int running = 1;

	while (running)
	{
		love_event_pump();

		love_Event ev;
		while (love_event_poll(&ev))
		{
			if (ev.type == LOVE_EVENT_QUIT)
			{
				running = 0;
			}
			else if (ev.type == LOVE_EVENT_KEY_PRESSED && ev.data.key.key == LOVE_KEY_ESCAPE)
			{
				love_event_quit(0, 0);
			}
		}

		double dt = love_timer_step();
		angle += (float)dt;

		if (love_graphics_is_active())
		{
			love_graphics_origin();
			love_graphics_clear_rgba(0.08f, 0.09f, 0.12f, 1.0f);

			love_quad_set_viewport(quad, 0.0f, 0.0f, 32.0f, 32.0f, 64.0f, 64.0f);
			love_graphics_draw_quad_ex(tex, quad, 240.0f, 240.0f, angle, 3.0f, 3.0f, 16.0f, 16.0f, 0.0f, 0.0f);

			love_quad_set_viewport(quad, 32.0f, 32.0f, 32.0f, 32.0f, 64.0f, 64.0f);
			love_graphics_draw_quad_ex(tex, quad, 400.0f, 240.0f, -angle, 3.0f, 3.0f, 16.0f, 16.0f, 0.0f, 0.0f);

			love_graphics_present();
		}

		frames++;
		if (max_frames > 0 && frames >= max_frames)
			running = 0;

		love_timer_sleep(0.001);
	}

	love_release(quad);
	love_release(tex);
	love_quit();
	return 0;
}
