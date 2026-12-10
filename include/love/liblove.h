#ifndef LOVE_LIBLOVE_H
#define LOVE_LIBLOVE_H

#include <stddef.h>
#include <stdint.h>
#include "liblove_config.h"
#include "liblove_enums.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct love_Texture     love_Texture;
typedef struct love_Quad        love_Quad;
typedef struct love_Font        love_Font;
typedef struct love_Shader      love_Shader;
typedef struct love_SpriteBatch love_SpriteBatch;
typedef struct love_ImageData   love_ImageData;
typedef struct love_Source      love_Source;
typedef struct love_File        love_File;
typedef struct love_FileData    love_FileData;

typedef struct love_Vector2 { float x, y; } love_Vector2;
typedef struct love_Color   { float r, g, b, a; } love_Color;
typedef struct love_Rect    { int32_t x, y, w, h; } love_Rect;

#if !defined(__cplusplus) && !defined(LOVE_NO_SHORT_TYPES)
typedef love_Texture     Texture;
typedef love_Texture     Image;
typedef love_Texture     Canvas;
typedef love_Quad        Quad;
typedef love_Font        Font;
typedef love_Shader      Shader;
typedef love_SpriteBatch SpriteBatch;
typedef love_ImageData   ImageData;
typedef love_Source      Source;
typedef love_File        File;
typedef love_FileData    FileData;
typedef love_Vector2     Vector2;
typedef love_Color       Color;
typedef love_Rect        Rect;
#endif

/* --- Module Mask, Lifecycle, Object & Errors --- */

enum love_ModuleBits
{
	LOVE_MOD_AUDIO    = 1u << 0,
	LOVE_MOD_DATA     = 1u << 1,
	LOVE_MOD_EVENT    = 1u << 2,
	LOVE_MOD_FONT     = 1u << 3,
	LOVE_MOD_GRAPHICS = 1u << 4,
	LOVE_MOD_IMAGE    = 1u << 5,
	LOVE_MOD_JOYSTICK = 1u << 6,
	LOVE_MOD_KEYBOARD = 1u << 7,
	LOVE_MOD_MATH     = 1u << 8,
	LOVE_MOD_MOUSE    = 1u << 9,
	LOVE_MOD_PHYSICS  = 1u << 10, /* Post-MVP */
	LOVE_MOD_SENSOR   = 1u << 11,
	LOVE_MOD_SOUND    = 1u << 12,
	LOVE_MOD_THREAD   = 1u << 13, /* Post-MVP */
	LOVE_MOD_TIMER    = 1u << 14,
	LOVE_MOD_TOUCH    = 1u << 15,
	LOVE_MOD_VIDEO    = 1u << 16,
	LOVE_MOD_WINDOW   = 1u << 17,
	LOVE_MOD_MVP      = (1u << 18) - 1u - (1u << 10) - (1u << 13)
};

typedef enum love_VsyncMode
{
	LOVE_VSYNC_DEFAULT  =  0, /* -> 1 */
	LOVE_VSYNC_OFF      =  1, /* -> 0 */
	LOVE_VSYNC_ON       =  2, /* -> 1 */
	LOVE_VSYNC_ADAPTIVE = -1  /* -> -1 */
} love_VsyncMode;

typedef enum love_AlignMode
{
	LOVE_ALIGN_LEFT = 0,
	LOVE_ALIGN_CENTER,
	LOVE_ALIGN_RIGHT,
	LOVE_ALIGN_JUSTIFY
} love_AlignMode;

typedef enum love_LineStyle
{
	LOVE_LINE_SMOOTH = 0,
	LOVE_LINE_ROUGH
} love_LineStyle;

typedef enum love_LineJoin
{
	LOVE_LINE_JOIN_MITER = 0,
	LOVE_LINE_JOIN_NONE,
	LOVE_LINE_JOIN_BEVEL
} love_LineJoin;

typedef enum love_StackType
{
	LOVE_STACK_TRANSFORM = 0,
	LOVE_STACK_ALL
} love_StackType;

typedef enum love_CompareMode
{
	LOVE_COMPARE_LESS = 0,
	LOVE_COMPARE_LEQUAL,
	LOVE_COMPARE_EQUAL,
	LOVE_COMPARE_GEQUAL,
	LOVE_COMPARE_GREATER,
	LOVE_COMPARE_NOTEQUAL,
	LOVE_COMPARE_ALWAYS,
	LOVE_COMPARE_NEVER
} love_CompareMode;

typedef enum love_StencilAction
{
	LOVE_STENCIL_KEEP = 0,
	LOVE_STENCIL_ZERO,
	LOVE_STENCIL_REPLACE,
	LOVE_STENCIL_INCREMENT,
	LOVE_STENCIL_DECREMENT,
	LOVE_STENCIL_INCREMENT_WRAP,
	LOVE_STENCIL_DECREMENT_WRAP,
	LOVE_STENCIL_INVERT
} love_StencilAction;

typedef enum love_SourceUnit
{
	LOVE_SOURCE_UNIT_SECONDS = 0,
	LOVE_SOURCE_UNIT_SAMPLES
} love_SourceUnit;

typedef enum love_FileType
{
	LOVE_FILETYPE_FILE = 0,
	LOVE_FILETYPE_DIRECTORY,
	LOVE_FILETYPE_SYMLINK,
	LOVE_FILETYPE_OTHER
} love_FileType;

typedef struct love_FileInfo
{
	int64_t size;
	int64_t modtime;
	int32_t type; /* love_FileType */
	uint8_t readonly;
} love_FileInfo;

typedef struct love_WindowSettings
{
	int32_t width;            /* 0 -> 800 */
	int32_t height;           /* 0 -> 600 */
	int32_t x;                /* used only when useposition != 0 */
	int32_t y;
	int32_t minwidth;         /* 0 -> 1 */
	int32_t minheight;        /* 0 -> 1 */
	int32_t displayindex;
	int32_t vsync_mode;       /* love_VsyncMode (0 -> 1) */
	int32_t msaa;
	double  refreshrate;
	int32_t fullscreentype;   /* love_FullscreenType */
	uint8_t fullscreen;
	uint8_t resizable;
	uint8_t borderless;
	uint8_t disable_centered; /* 0 -> centered = true */
	uint8_t disable_dpiscale; /* 0 -> usedpiscale = true */
	uint8_t disable_stencil;  /* 0 -> stencil = true */
	uint8_t depth;            /* 0 -> depth = false */
	uint8_t useposition;      /* 0 -> ignore x, y */
} love_WindowSettings;

typedef struct love_Config
{
	const char         *argv0;                         /* NULL -> "" */
	const char         *identity;                      /* NULL -> "lovegame" */
	const char         *source_path;                   /* NULL = no auto-mount */
	const char         *title;                         /* NULL -> "Untitled" */
	const char         *icon_path;
	uint32_t            modules_mask;                  /* 0 -> LOVE_MOD_MVP */
	int32_t             renderers[4];                  /* love_Renderer, 0-terminated; {0} = default order */
	uint8_t             append_identity;
	uint8_t             fused;
	uint8_t             external_storage;
	uint8_t             gamma_correct;
	uint8_t             low_power_gpu;
	uint8_t             trackpad_touch;
	uint8_t             disable_audio_mix_with_system; /* 0 -> mix = true */
	uint8_t             audio_mic;
	love_WindowSettings window;
} love_Config;

typedef void (*love_ErrorCallback)(const char *message, void *userdata);
typedef void (*love_ModalDrawCallback)(void *userdata);
/* Fires on owning thread inside love_graphics_present(); transfers ownership of imgdata (callee must love_release). */
typedef void (*love_ScreenshotCallback)(love_ImageData *imgdata, void *userdata);

LOVE_API void        love_get_version(int *major, int *minor, int *revision, const char **codename);
LOVE_API uint8_t     love_init(const love_Config *conf); /* NULL = defaults */
LOVE_API void        love_quit(void);

LOVE_API void        love_retain(void *obj);
LOVE_API void        love_release(void *obj);
LOVE_API const char *love_object_type(void *obj);
LOVE_API uint8_t     love_object_type_of(void *obj, const char *type_name);

LOVE_API const char *love_get_error(void); /* thread-local; NULL if none; cleared only by love_clear_error() */
LOVE_API void        love_clear_error(void);
LOVE_API void        love_set_error_callback(love_ErrorCallback cb, void *userdata);

/* --- Event & Timer --- */

/* Event Union Field Mapping:
 *   LOVE_EVENT_JOYSTICK_ADDED/REM -> data.joystick.joystick_id
 *   LOVE_EVENT_JOYSTICK_PRESSED/R -> data.joystick.{joystick_id, button_or_axis} (1-based button)
 *   LOVE_EVENT_JOYSTICK_AXIS      -> data.joystick.{joystick_id, button_or_axis, value}
 *   LOVE_EVENT_JOYSTICK_HAT       -> data.joystick.{joystick_id, hat (index), button_or_axis (love_JoystickHat)}
 *   LOVE_EVENT_GAMEPAD_PRESSED/R  -> data.joystick.{joystick_id, button_or_axis}
 *   LOVE_EVENT_GAMEPAD_AXIS       -> data.joystick.{joystick_id, button_or_axis, value}
 */
typedef struct love_Event
{
	int32_t type; /* love_EventType */
	union
	{
		struct { int32_t key; int32_t scancode; uint8_t is_repeat; } key; /* love_Key, love_Scancode */
		struct { double x, y, dx, dy; int32_t button; int32_t clicks; uint8_t is_touch; } mouse;
		struct { int64_t id; double x, y, dx, dy, pressure; int32_t type; } touch;
		struct { int32_t joystick_id; int32_t button_or_axis; float value; int32_t hat; } joystick;
		struct { int32_t width, height; int32_t display_index; int32_t orientation; } window;
		struct { uint8_t state; } flag;
		struct { int32_t start, length; } text;
		struct { int32_t sensor_type; float x, y, z; } sensor;
		struct { int32_t exit_code; uint8_t is_restart; } quit;
		struct { love_File *file; double x, y; } drop; /* caller MUST love_release(file) */
	} data;
} love_Event;

LOVE_API void        love_event_pump(void);
LOVE_API uint8_t     love_event_poll(love_Event *out_event);
LOVE_API const char *love_event_get_string(size_t *out_len);
LOVE_API void        love_event_clear(void);
LOVE_API void        love_event_quit(int32_t exit_code, uint8_t is_restart);
LOVE_API void        love_event_set_modal_draw(love_ModalDrawCallback cb, void *userdata);

LOVE_API double      love_timer_step(void);
LOVE_API double      love_timer_get_delta(void);
LOVE_API double      love_timer_get_average_delta(void);
LOVE_API int32_t     love_timer_get_fps(void);
LOVE_API double      love_timer_get_time(void);
LOVE_API void        love_timer_sleep(double seconds);

/* --- Window, Keyboard & Mouse --- */

#define LOVE_MOUSE_LEFT   1
#define LOVE_MOUSE_RIGHT  2
#define LOVE_MOUSE_MIDDLE 3

LOVE_API uint8_t       love_window_set_mode(int32_t width, int32_t height, const love_WindowSettings *settings);
LOVE_API void          love_window_get_mode(int32_t *w, int32_t *h, love_WindowSettings *out_settings);
LOVE_API void          love_window_set_title(const char *title);
LOVE_API void          love_window_get_size(int32_t *w, int32_t *h);
LOVE_API float         love_window_get_dpi_scale(void);
LOVE_API int32_t       love_window_get_display_count(void);
LOVE_API uint8_t       love_window_set_icon(love_ImageData *icon);

LOVE_API void          love_keyboard_set_key_repeat(uint8_t enable);
LOVE_API uint8_t       love_keyboard_has_key_repeat(void);
LOVE_API void          love_keyboard_set_text_input(uint8_t enable);
LOVE_API void          love_mouse_get_position(double *x, double *y);
LOVE_API void          love_mouse_set_position(double x, double y);
LOVE_API uint8_t       love_mouse_is_down(int32_t button);

/* --- 2D Graphics --- */

typedef struct love_ImageSettings  { float dpiscale; uint8_t mipmaps; uint8_t linear; } love_ImageSettings;
typedef struct love_CanvasSettings { int32_t format; int32_t msaa; float dpiscale; uint8_t readable; } love_CanvasSettings; /* love_PixelFormat */
typedef struct love_RenderTargetDesc
{
	love_Texture *canvas;
	int32_t mipmap, slice;
	uint8_t clear;
	love_Color clear_color;
} love_RenderTargetDesc;

LOVE_API uint8_t    love_graphics_is_active(void);
LOVE_API void       love_graphics_origin(void);
LOVE_API void       love_graphics_clear(void);
LOVE_API void       love_graphics_clear_rgba(float r, float g, float b, float a);
LOVE_API void       love_graphics_clear_ex(const love_Color *color, const int32_t *stencil, const double *depth);
LOVE_API void       love_graphics_present(void);
LOVE_API void       love_graphics_push(void);
LOVE_API void       love_graphics_push_ex(love_StackType stack);
LOVE_API void       love_graphics_pop(void);
LOVE_API void       love_graphics_translate(float dx, float dy);
LOVE_API void       love_graphics_rotate(float angle);
LOVE_API void       love_graphics_scale(float sx, float sy);
LOVE_API void       love_graphics_shear(float kx, float ky);
LOVE_API void       love_graphics_set_color(float r, float g, float b, float a);
LOVE_API love_Color love_graphics_get_color(void);
LOVE_API void       love_graphics_set_background_color(float r, float g, float b, float a);
LOVE_API love_Color love_graphics_get_background_color(void);
LOVE_API void       love_graphics_set_color_mask(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
LOVE_API void       love_graphics_get_color_mask(uint8_t *r, uint8_t *g, uint8_t *b, uint8_t *a);
LOVE_API void       love_graphics_set_stencil_state(love_CompareMode compare, love_StencilAction action, int32_t value, uint32_t read_mask, uint32_t write_mask);
LOVE_API void       love_graphics_clear_stencil_state(void);
LOVE_API void       love_graphics_set_depth_mode(love_CompareMode compare, uint8_t write);
LOVE_API void       love_graphics_clear_depth_mode(void);
LOVE_API void       love_graphics_set_scissor(int32_t x, int32_t y, int32_t w, int32_t h);
LOVE_API void       love_graphics_clear_scissor(void);
LOVE_API void       love_graphics_set_line_width(float width);
LOVE_API float      love_graphics_get_line_width(void);
LOVE_API void       love_graphics_set_line_style(love_LineStyle style);
LOVE_API love_LineStyle love_graphics_get_line_style(void);
LOVE_API void       love_graphics_set_line_join(love_LineJoin join);
LOVE_API love_LineJoin  love_graphics_get_line_join(void);
LOVE_API void       love_graphics_get_dimensions(int32_t *w, int32_t *h);
LOVE_API void       love_graphics_get_pixel_dimensions(int32_t *w, int32_t *h);
LOVE_API float      love_graphics_get_dpi_scale(void);

LOVE_API void       love_graphics_line(const love_Vector2 *points, size_t count);

LOVE_API love_Texture     *love_graphics_new_image(const char *path);
LOVE_API love_Texture     *love_graphics_new_image_ex(const char *path, const love_ImageSettings *settings);
LOVE_API love_Texture     *love_graphics_new_image_from_data(love_ImageData *data, const love_ImageSettings *settings);
LOVE_API love_Texture     *love_graphics_new_canvas(int32_t w, int32_t h);
LOVE_API love_Texture     *love_graphics_new_canvas_ex(int32_t w, int32_t h, const love_CanvasSettings *settings);
LOVE_API void              love_graphics_set_canvas(love_Texture *canvas);
LOVE_API void              love_graphics_set_render_targets(const love_RenderTargetDesc *targets, size_t count, uint8_t depth, uint8_t stencil);
LOVE_API love_Texture     *love_graphics_get_canvas(void); /* retained; caller must love_release */
LOVE_API void              love_texture_get_dimensions(love_Texture *tex, int32_t *w, int32_t *h);
LOVE_API void              love_texture_get_pixel_dimensions(love_Texture *tex, int32_t *w, int32_t *h);
LOVE_API float             love_texture_get_dpi_scale(love_Texture *tex);
LOVE_API uint8_t           love_texture_is_canvas(love_Texture *tex);
LOVE_API void              love_texture_replace_pixels(love_Texture *tex, love_ImageData *data, int32_t slice, int32_t mipmap, int32_t x, int32_t y, uint8_t reload_mipmaps);
LOVE_API love_ImageData   *love_graphics_readback_texture(love_Texture *tex, int32_t slice, int32_t mipmap, const love_Rect *rect);
LOVE_API void              love_graphics_capture_screenshot(love_ScreenshotCallback cb, void *userdata);

LOVE_API love_Quad        *love_graphics_new_quad(float x, float y, float w, float h, float sw, float sh);
LOVE_API void              love_quad_set_viewport(love_Quad *quad, float x, float y, float w, float h, float sw, float sh);
LOVE_API void              love_quad_get_viewport(love_Quad *quad, float *x, float *y, float *w, float *h, float *sw, float *sh);

LOVE_API void              love_graphics_draw(void *drawable, float x, float y);
LOVE_API void              love_graphics_draw_ex(void *drawable, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_graphics_draw_quad(love_Texture *tex, love_Quad *quad, float x, float y);
LOVE_API void              love_graphics_draw_quad_ex(love_Texture *tex, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);

LOVE_API love_Font        *love_graphics_new_font(const char *path, float size);
LOVE_API love_Font        *love_graphics_new_default_font(float size);
LOVE_API love_Font        *love_graphics_new_image_font(const char *path, const char *glyphs, int32_t extraspacing, float dpiscale);
LOVE_API void              love_graphics_set_font(love_Font *font);
LOVE_API love_Font        *love_graphics_get_font(void); /* retained; caller must love_release */
LOVE_API void              love_graphics_print(const char *text, float x, float y);
LOVE_API void              love_graphics_print_n(const char *text, size_t len, float x, float y);
LOVE_API void              love_graphics_printf(const char *text, float x, float y, float limit, love_AlignMode align);
LOVE_API void              love_graphics_printf_n(const char *text, size_t len, float x, float y, float limit, love_AlignMode align);
LOVE_API float             love_font_get_height(love_Font *font);
LOVE_API float             love_font_get_width(love_Font *font, const char *text);
LOVE_API float             love_font_get_width_n(love_Font *font, const char *text, size_t len);
LOVE_API int32_t           love_font_get_ascent(love_Font *font);
LOVE_API int32_t           love_font_get_descent(love_Font *font);
LOVE_API float             love_font_get_baseline(love_Font *font);
LOVE_API float             love_font_get_line_height(love_Font *font);
LOVE_API void              love_font_set_line_height(love_Font *font, float height);
LOVE_API float             love_font_get_dpi_scale(love_Font *font);
LOVE_API uint8_t           love_font_has_glyphs(love_Font *font, const char *text);
LOVE_API float             love_font_get_kerning(love_Font *font, const char *leftchar, const char *rightchar);
LOVE_API float             love_font_get_wrap(love_Font *font, const char *text, float wraplimit, char ***out_lines, size_t *out_line_count);
LOVE_API void              love_font_free_wrap(char **lines, size_t line_count);
LOVE_API void              love_font_set_filter_enum(love_Font *font, love_FilterMode min_f, love_FilterMode mag_f, float anisotropy);
LOVE_API void              love_font_get_filter_enum(love_Font *font, love_FilterMode *out_min, love_FilterMode *out_mag, float *out_anisotropy);
LOVE_API void              love_font_set_fallbacks(love_Font *font, love_Font *const *fallbacks, size_t count);

LOVE_API love_Shader      *love_graphics_new_shader(const char *vs, const char *fs);
LOVE_API void              love_graphics_set_shader(love_Shader *shader);
LOVE_API love_Shader      *love_graphics_get_shader(void); /* retained; caller must love_release */
LOVE_API void              love_shader_send_float(love_Shader *shader, const char *name, float value);
LOVE_API void              love_shader_send_floats(love_Shader *shader, const char *name, const float *values, size_t count);
LOVE_API void              love_shader_send_int(love_Shader *shader, const char *name, int32_t value);
LOVE_API void              love_shader_send_ints(love_Shader *shader, const char *name, const int32_t *values, size_t count);
LOVE_API void              love_shader_send_uint(love_Shader *shader, const char *name, uint32_t value);
LOVE_API void              love_shader_send_uints(love_Shader *shader, const char *name, const uint32_t *values, size_t count);
LOVE_API void              love_shader_send_texture(love_Shader *shader, const char *name, love_Texture *tex);
LOVE_API void              love_shader_send_textures(love_Shader *shader, const char *name, love_Texture *const *textures, size_t count);
LOVE_API uint8_t           love_shader_has_uniform(love_Shader *shader, const char *name);
LOVE_API const char       *love_shader_get_warnings(love_Shader *shader);

LOVE_API love_SpriteBatch *love_graphics_new_sprite_batch(love_Texture *tex, int32_t max_sprites);
LOVE_API uint32_t          love_sprite_batch_add(love_SpriteBatch *batch, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API uint32_t          love_sprite_batch_add_quad(love_SpriteBatch *batch, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_sprite_batch_set(love_SpriteBatch *batch, uint32_t index, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_sprite_batch_set_quad(love_SpriteBatch *batch, uint32_t index, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_sprite_batch_set_color(love_SpriteBatch *batch, float r, float g, float b, float a);
LOVE_API void              love_sprite_batch_flush(love_SpriteBatch *batch);
LOVE_API void              love_sprite_batch_clear(love_SpriteBatch *batch);
LOVE_API int32_t           love_sprite_batch_get_count(love_SpriteBatch *batch);
LOVE_API int32_t           love_sprite_batch_get_buffer_size(love_SpriteBatch *batch);
LOVE_API void              love_sprite_batch_set_texture(love_SpriteBatch *batch, love_Texture *tex);
LOVE_API love_Texture     *love_sprite_batch_get_texture(love_SpriteBatch *batch); /* retained; caller must love_release */

LOVE_API love_ImageData   *love_image_new_image_data(const char *path);
LOVE_API love_Color        love_image_data_get_pixel(love_ImageData *data, int32_t x, int32_t y);
LOVE_API void              love_image_data_set_pixel(love_ImageData *data, int32_t x, int32_t y, love_Color c);

/* --- Audio & Filesystem (incl. File & FileData) --- */

/* Audio: if OpenAL failed to open a device during love_init(), null::Audio is active and
 * love_audio_new_source_* returns a valid silent love_Source *. */
LOVE_API void           love_audio_stop(void);
LOVE_API void           love_audio_pause(void);
LOVE_API void           love_audio_set_volume(float vol);
LOVE_API float          love_audio_get_volume(void);
LOVE_API void           love_audio_set_position(float x, float y, float z);
LOVE_API void           love_audio_get_position(float *x, float *y, float *z);
LOVE_API void           love_audio_set_velocity(float x, float y, float z);
LOVE_API void           love_audio_get_velocity(float *x, float *y, float *z);
LOVE_API int32_t        love_audio_get_active_source_count(void);
LOVE_API uint8_t        love_source_play(love_Source *src);
LOVE_API void           love_source_stop(love_Source *src);
LOVE_API void           love_source_pause(love_Source *src);
LOVE_API void           love_source_set_volume(love_Source *src, float vol);
LOVE_API float          love_source_get_volume(love_Source *src);
LOVE_API void           love_source_set_pitch(love_Source *src, float pitch);
LOVE_API float          love_source_get_pitch(love_Source *src);
LOVE_API void           love_source_set_looping(love_Source *src, uint8_t loop);
LOVE_API uint8_t        love_source_is_looping(love_Source *src);
LOVE_API uint8_t        love_source_is_playing(love_Source *src);
LOVE_API double         love_source_tell(love_Source *src, love_SourceUnit unit);
LOVE_API void           love_source_seek(love_Source *src, double offset, love_SourceUnit unit);
LOVE_API double         love_source_get_duration(love_Source *src, love_SourceUnit unit);
LOVE_API love_Source   *love_source_clone(love_Source *src);
LOVE_API void           love_source_set_position(love_Source *src, float x, float y, float z);
LOVE_API void           love_source_get_position(love_Source *src, float *x, float *y, float *z);
LOVE_API void           love_source_set_velocity(love_Source *src, float x, float y, float z);
LOVE_API void           love_source_get_velocity(love_Source *src, float *x, float *y, float *z);
LOVE_API void           love_source_set_relative(love_Source *src, uint8_t relative);
LOVE_API uint8_t        love_source_is_relative(love_Source *src);

LOVE_API uint8_t        love_filesystem_mount_full_path(const char *archive, const char *mountpoint, love_MountPermissions permissions, uint8_t append);
LOVE_API uint8_t        love_filesystem_unmount(const char *archive);
LOVE_API uint8_t        love_filesystem_unmount_full_path(const char *fullpath);
LOVE_API love_FileData *love_filesystem_new_file_data(const void *data, size_t size, const char *filename);
LOVE_API void          *love_filesystem_read(const char *path, size_t *out_size);
LOVE_API uint8_t        love_filesystem_write(const char *path, const void *data, size_t size);
LOVE_API uint8_t        love_filesystem_append(const char *path, const void *data, size_t size);
LOVE_API uint8_t        love_filesystem_create_directory(const char *dir);
LOVE_API uint8_t        love_filesystem_remove(const char *path);
LOVE_API uint8_t        love_filesystem_get_info(const char *path, love_FileInfo *out_info);
LOVE_API uint8_t        love_filesystem_exists(const char *path);
LOVE_API uint8_t        love_filesystem_get_directory_items(const char *dir, char ***out_items, size_t *out_count);
LOVE_API void           love_filesystem_free_directory_items(char **items, size_t count);
LOVE_API const char    *love_filesystem_get_save_directory(void);
LOVE_API void           love_filesystem_free(void *buf); /* frees buffers from both filesystem_read and file_read */

LOVE_API void           love_file_close(love_File *file);
LOVE_API uint8_t        love_file_is_open(love_File *file);
LOVE_API uint8_t        love_file_is_eof(love_File *file);
LOVE_API void          *love_file_read(love_File *file, size_t *out_size); /* free with love_filesystem_free() */
LOVE_API uint8_t        love_file_write(love_File *file, const void *data, size_t size);
LOVE_API uint8_t        love_file_flush(love_File *file);
LOVE_API uint8_t        love_file_seek(love_File *file, int64_t pos);
LOVE_API int64_t        love_file_tell(love_File *file);
LOVE_API love_FileMode  love_file_get_mode(love_File *file);
LOVE_API int64_t        love_file_get_size(love_File *file);
LOVE_API const char    *love_file_get_filename(love_File *file);
LOVE_API const void    *love_file_data_get_data(love_FileData *fd); /* borrowed pointer; valid until love_release(fd) */
LOVE_API size_t         love_file_data_get_size(love_FileData *fd);
LOVE_API const char    *love_file_data_get_filename(love_FileData *fd);
LOVE_API const char    *love_file_data_get_extension(love_FileData *fd);
LOVE_API const char    *love_file_data_get_name(love_FileData *fd);
LOVE_API love_FileData *love_file_data_clone(love_FileData *fd);

LOVE_ASSERT_ENUM_SIZE(enum love_ModuleBits, love_ModuleBits);
LOVE_ASSERT_ENUM_SIZE(love_VsyncMode, love_VsyncMode);
LOVE_ASSERT_ENUM_SIZE(love_AlignMode, love_AlignMode);
LOVE_ASSERT_ENUM_SIZE(love_LineStyle, love_LineStyle);
LOVE_ASSERT_ENUM_SIZE(love_LineJoin, love_LineJoin);
LOVE_ASSERT_ENUM_SIZE(love_StackType, love_StackType);
LOVE_ASSERT_ENUM_SIZE(love_CompareMode, love_CompareMode);
LOVE_ASSERT_ENUM_SIZE(love_StencilAction, love_StencilAction);
LOVE_ASSERT_ENUM_SIZE(love_SourceUnit, love_SourceUnit);
LOVE_ASSERT_ENUM_SIZE(love_FileType, love_FileType);

#ifdef __cplusplus
}
#endif
#endif /* LOVE_LIBLOVE_H */
