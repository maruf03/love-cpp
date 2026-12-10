# `love-cpp` Public API Specification (`liblove.h` & `love.hpp`)

This document specifies the **1:1 LÖVE C99 API (`include/love/liblove_config.h`, `liblove_enums.h`, `liblove.h`)** and the **Modern C++17/20 RAII & Callback API (`include/love/love.hpp` in `namespace love`)**.

---

## 1. C99 ABI Conventions

- **Header Order:** `liblove_config.h` (defines `LOVE_API`, `LOVE_VERSION_*`, `LOVE_NO_SHORT_TYPES`) → `liblove_enums.h` → `liblove.h`.
- **Enum ABI Rule:** All ABI structs store **`int32_t`** for enum fields (`love_Event`, `love_Config`, `love_WindowSettings`, `love_CanvasSettings`) for guaranteed 4-byte layout; `_enum` function parameters use typed `love_*` enums. **Builds with `-fshort-enums` are unsupported** (enforced via `_Static_assert(sizeof(love_Key) == 4, ...)` in `capi_enums.cpp` and `love.hpp`, and checked in M4).
- **Shared Visibility:** Built with `-fvisibility=hidden` (`C_VISIBILITY_PRESET hidden`, `CXX_VISIBILITY_PRESET hidden`, `VISIBILITY_INLINES_HIDDEN ON`, `CMakeLists.txt:1920-1922`) so only `LOVE_API` symbols are exported.
- **Naming (`love_module_verb`):** 1:1 map of LÖVE 11.5/12.0 (`love.graphics.draw` → `love_graphics_draw`).
- **Raw Typed Pointers:** Creators return typed pointers (`love_Texture *`, `love_Font *`, etc.) and `NULL` on failure. In 12.0 (`main`), `Image` and `Canvas` are unified into `Texture` (`Texture.h:278-282`). Short typedefs (`Image`, `Canvas`, `Font`, `Color`, `Rect`, etc.) are emitted only when `#if !defined(__cplusplus) && !defined(LOVE_NO_SHORT_TYPES)`.
- **PhysFS Sandbox Rule:** `love_graphics_new_image("cat.png")` resolves **only** inside PhysFS-mounted roots (`physfs/Filesystem.cpp:378-418`). Callers must set `conf.source_path = "."` or call `love_filesystem_mount(...)` first.
- **Zero-Init Config:** `love_Config conf = {0};` is valid (`800x600`, `"Untitled"`, `vsync = 1`, `usedpiscale = true`, `stencil = true`, `centered = true`, `identity = "lovegame"`, `renderers[4] = {0}` = upstream default order).
- **Error Model (`errno`-like Latch):** Every `LOVE_API` function catches all C++ exceptions (`std::exception` + `catch (...)`). Creators return `NULL`; `void` calls latch into `thread_local` storage (`love_get_error()`, `NULL` if none) and invoke `love_ErrorCallback`. **Successful calls do NOT clear the latch**; call `love_clear_error()` explicitly.

---

## 2. String ↔ Enum Option C & Generator (`tools/gen_api.py`)

- **Dual-Form Scope:** Every string-typed LÖVE option function (`love_keyboard_is_down`, `love_keyboard_is_scancode_down`, `love_graphics_rectangle`, `love_graphics_rectangle_ex`, `love_graphics_circle`, `love_graphics_ellipse`, `love_graphics_arc`, `love_graphics_polygon`, `love_graphics_set_blend_mode`, `love_graphics_set_default_filter`, `love_texture_set_filter`, `love_texture_set_mipmap_filter`, `love_audio_new_source`, `love_filesystem_mount`, `love_filesystem_new_file`, `love_file_open`, `love_window_show_message_box`) has:
  1. A canonical `enum` (`love_Key`, `love_Scancode`, `love_DrawMode`, `love_BlendMode`, `love_BlendAlphaMode`, `love_FilterMode`, `love_SourceType`, `love_ArcType`, `love_FileMode`, `love_MountPermissions`, `love_MessageBoxType`, `love_FullscreenType`, `love_PixelFormat`, `love_Renderer`).
  2. `_enum` (typed enum params) and `_str` (`const char *` params) functions, plus `love_<type>_from_string` / `love_<type>_to_string`.
  3. C11 `_Generic` macros mapping the base name (`love_graphics_rectangle`, `love_keyboard_is_down`, etc.) to `_str` for `char *`/`const char *` and `_enum` otherwise.
- **`0` Value Rule:** For option enums with a natural default (`LOVE_FULLSCREEN_DEFAULT = 0`, `LOVE_VSYNC_DEFAULT = 0`, `LOVE_FILTER_DEFAULT = 0`, `LOVE_BLEND_DEFAULT = 0`), `0` selects the upstream default. For required mode enums with no default (`LOVE_DRAW_UNKNOWN = 0`, `LOVE_KEY_UNKNOWN = 0`), passing `0` latches `"Invalid enum value"` and no-ops/returns `0`.

### `include/love/liblove_config.h`
```c
#ifndef LOVE_LIBLOVE_CONFIG_H
#define LOVE_LIBLOVE_CONFIG_H

#if defined(LOVE_STATIC)
#  define LOVE_API
#elif defined(_WIN32)
#  ifdef LOVE_BUILDING_DLL
#    define LOVE_API __declspec(dllexport)
#  else
#    define LOVE_API __declspec(dllimport)
#  endif
#else
#  define LOVE_API __attribute__((visibility("default")))
#endif

#define LOVE_VERSION_MAJOR 12
#define LOVE_VERSION_MINOR 0
#define LOVE_VERSION_REV   0

#endif /* LOVE_LIBLOVE_CONFIG_H */
```

### Example Generated Header Text (`include/love/liblove_enums.h`)
```c
#ifndef LOVE_LIBLOVE_ENUMS_H
#define LOVE_LIBLOVE_ENUMS_H

#include <stdint.h>
#include "liblove_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* NOTE: Enum values below are abbreviated examples; tools/gen_api.py generates the FULL set
 * from upstream StringMaps (e.g. 12.0 lighten/darken blend modes, all PixelFormat entries, etc.).
 * Stability rule: new love_EventType values are appended before LOVE_EVENT_MAX_ENUM; existing values never change. */
typedef enum love_EventType {
    LOVE_EVENT_NONE = 0,
    LOVE_EVENT_QUIT,
    LOVE_EVENT_KEY_PRESSED,
    LOVE_EVENT_KEY_RELEASED,
    LOVE_EVENT_TEXT_INPUT,
    LOVE_EVENT_TEXT_EDITED,
    LOVE_EVENT_MOUSE_MOVED,
    LOVE_EVENT_MOUSE_PRESSED,
    LOVE_EVENT_MOUSE_RELEASED,
    LOVE_EVENT_MOUSE_FOCUS,
    LOVE_EVENT_WHEEL_MOVED,
    LOVE_EVENT_TOUCH_PRESSED,
    LOVE_EVENT_TOUCH_RELEASED,
    LOVE_EVENT_TOUCH_MOVED,
    LOVE_EVENT_JOYSTICK_ADDED,
    LOVE_EVENT_JOYSTICK_REMOVED,
    LOVE_EVENT_JOYSTICK_PRESSED,
    LOVE_EVENT_JOYSTICK_RELEASED,
    LOVE_EVENT_JOYSTICK_AXIS,
    LOVE_EVENT_JOYSTICK_HAT,
    LOVE_EVENT_GAMEPAD_PRESSED,
    LOVE_EVENT_GAMEPAD_RELEASED,
    LOVE_EVENT_GAMEPAD_AXIS,
    LOVE_EVENT_WINDOW_RESIZED,
    LOVE_EVENT_WINDOW_FOCUS,
    LOVE_EVENT_WINDOW_VISIBLE,
    LOVE_EVENT_WINDOW_EXPOSED,
    LOVE_EVENT_WINDOW_OCCLUDED,
    LOVE_EVENT_DISPLAY_ROTATED,
    LOVE_EVENT_FILE_DROPPED,
    LOVE_EVENT_DIRECTORY_DROPPED,
    LOVE_EVENT_DROP_BEGAN,
    LOVE_EVENT_DROP_MOVED,
    LOVE_EVENT_DROP_COMPLETED,
    LOVE_EVENT_LOW_MEMORY,
    LOVE_EVENT_LOCALE_CHANGED,
    LOVE_EVENT_THEME_CHANGED,
    LOVE_EVENT_AUDIO_DISCONNECTED,
    LOVE_EVENT_SENSOR_UPDATED,
    LOVE_EVENT_MAX_ENUM
} love_EventType;

typedef enum love_Key        { LOVE_KEY_UNKNOWN = 0, LOVE_KEY_RETURN, LOVE_KEY_ESCAPE, LOVE_KEY_SPACE /* ... */ } love_Key;
typedef enum love_Scancode   { LOVE_SCANCODE_UNKNOWN = 0 /* ... */ } love_Scancode;
typedef enum love_DrawMode   { LOVE_DRAW_UNKNOWN = 0, LOVE_DRAW_FILL, LOVE_DRAW_LINE } love_DrawMode;
typedef enum love_ArcType    { LOVE_ARC_DEFAULT = 0, LOVE_ARC_PIE, LOVE_ARC_OPEN, LOVE_ARC_CLOSED } love_ArcType;
typedef enum love_BlendMode  { LOVE_BLEND_DEFAULT = 0, LOVE_BLEND_ALPHA, LOVE_BLEND_ADD, LOVE_BLEND_SUBTRACT, LOVE_BLEND_MULTIPLY, LOVE_BLEND_REPLACE, LOVE_BLEND_SCREEN } love_BlendMode;
typedef enum love_BlendAlphaMode { LOVE_BLEND_ALPHA_DEFAULT = 0, LOVE_BLEND_ALPHA_MULTIPLY, LOVE_BLEND_ALPHA_PREMULTIPLIED } love_BlendAlphaMode;
typedef enum love_FilterMode { LOVE_FILTER_DEFAULT = 0, LOVE_FILTER_NEAREST, LOVE_FILTER_LINEAR } love_FilterMode;
typedef enum love_SourceType { LOVE_SOURCE_DEFAULT = 0, LOVE_SOURCE_STATIC, LOVE_SOURCE_STREAM } love_SourceType;
typedef enum love_FileMode   { LOVE_FILE_CLOSED = 0, LOVE_FILE_READ, LOVE_FILE_WRITE, LOVE_FILE_APPEND } love_FileMode;
typedef enum love_MountPermissions { LOVE_MOUNT_READ = 0, LOVE_MOUNT_READWRITE = 1 } love_MountPermissions;
typedef enum love_MessageBoxType   { LOVE_MESSAGEBOX_ERROR = 0, LOVE_MESSAGEBOX_WARNING, LOVE_MESSAGEBOX_INFO } love_MessageBoxType;
typedef enum love_FullscreenType   { LOVE_FULLSCREEN_DEFAULT = 0, LOVE_FULLSCREEN_DESKTOP, LOVE_FULLSCREEN_EXCLUSIVE } love_FullscreenType;
typedef enum love_PixelFormat      { LOVE_PIXELFORMAT_DEFAULT = 0, LOVE_PIXELFORMAT_RGBA8, LOVE_PIXELFORMAT_RGBA16F, LOVE_PIXELFORMAT_RGBA32F } love_PixelFormat;
typedef enum love_Renderer         { LOVE_RENDERER_DEFAULT = 0, LOVE_RENDERER_OPENGL, LOVE_RENDERER_VULKAN, LOVE_RENDERER_METAL } love_Renderer;
typedef enum love_JoystickHat      { LOVE_HAT_CENTERED = 0, LOVE_HAT_UP, LOVE_HAT_RIGHT, LOVE_HAT_DOWN, LOVE_HAT_LEFT, LOVE_HAT_RIGHTUP, LOVE_HAT_RIGHTDOWN, LOVE_HAT_LEFTUP, LOVE_HAT_LEFTDOWN } love_JoystickHat;

LOVE_API love_Key    love_key_from_string(const char *s);
LOVE_API const char *love_key_to_string(love_Key key);
LOVE_API love_DrawMode love_draw_mode_from_string(const char *s);
LOVE_API const char *love_draw_mode_to_string(love_DrawMode mode);
/* ... generated _from_string / _to_string for every enum above ... */

LOVE_API uint8_t love_keyboard_is_down_enum(love_Key key);
LOVE_API uint8_t love_keyboard_is_down_str(const char *key);

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__cplusplus)
#  define love_keyboard_is_down(x) _Generic((x), \
       char *:       love_keyboard_is_down_str,  \
       const char *: love_keyboard_is_down_str,  \
       default:      love_keyboard_is_down_enum  \
   )(x)
/* Same _Generic pattern generated for rectangle, circle, ellipse, arc, polygon, set_blend_mode,
 * set_default_filter, texture_set_filter, texture_set_mipmap_filter, audio_new_source, etc. */
#else
#  define love_keyboard_is_down(x) love_keyboard_is_down_enum(x)
#endif

#ifdef __cplusplus
}
#endif
#endif /* LOVE_LIBLOVE_ENUMS_H */
```
> **FFI & C99 ABI Note:** For dual-form functions, **`_enum`** (e.g. `love_keyboard_is_down_enum`, `love_graphics_rectangle_enum`) is the **canonical, stable C ABI symbol name**, while the unsuffixed name (`love_keyboard_is_down`, `love_graphics_rectangle`) is a C11 `_Generic` / C99 convenience macro. `dlsym`, Go `cgo`/`purego`, Rust `bindgen`, and Odin bindings must reference the `_enum` / `_str` symbols directly.

---

## 3. C99 Public Header (`include/love/liblove.h`)

```c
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

enum love_ModuleBits {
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

typedef enum love_VsyncMode {
    LOVE_VSYNC_DEFAULT  =  0, /* -> 1 */
    LOVE_VSYNC_OFF      =  1, /* -> 0 */
    LOVE_VSYNC_ON       =  2, /* -> 1 */
    LOVE_VSYNC_ADAPTIVE = -1, /* -> -1 */
} love_VsyncMode;

typedef struct love_WindowSettings {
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

typedef struct love_Config {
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
 *   (Intentional MVP omissions: audiodisconnected sources list, wheelmoved px/py/dir, touch* t/m, joysticksensorupdated) */
typedef struct love_Event {
    int32_t type; /* love_EventType */
    union {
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
LOVE_API int32_t       love_window_show_message_box_enum(const char *title, const char *message, love_MessageBoxType type, uint8_t attach);

LOVE_API uint8_t       love_keyboard_is_scancode_down_enum(love_Scancode scancode);
LOVE_API uint8_t       love_keyboard_is_scancode_down_str(const char *scancode);
LOVE_API void          love_keyboard_set_key_repeat(uint8_t enable);
LOVE_API uint8_t       love_keyboard_has_key_repeat(void);
LOVE_API void          love_keyboard_set_text_input(uint8_t enable);
LOVE_API love_Key      love_keyboard_get_key_from_scancode_enum(love_Scancode sc);
LOVE_API love_Key      love_keyboard_get_key_from_scancode_str(const char *sc);
LOVE_API love_Scancode love_keyboard_get_scancode_from_key_enum(love_Key k);
LOVE_API love_Scancode love_keyboard_get_scancode_from_key_str(const char *k);
LOVE_API void          love_mouse_get_position(double *x, double *y);
LOVE_API void          love_mouse_set_position(double x, double y);
LOVE_API uint8_t       love_mouse_is_down(int32_t button);

/* --- 2D Graphics --- */

typedef struct love_ImageSettings { float dpiscale; uint8_t mipmaps; uint8_t linear; } love_ImageSettings;
typedef struct love_CanvasSettings { int32_t format; int32_t msaa; float dpiscale; uint8_t readable; } love_CanvasSettings; /* love_PixelFormat */
typedef struct love_RenderTargetDesc {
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
LOVE_API void       love_graphics_pop(void);
LOVE_API void       love_graphics_translate(float dx, float dy);
LOVE_API void       love_graphics_rotate(float angle);
LOVE_API void       love_graphics_scale(float sx, float sy);
LOVE_API void       love_graphics_set_color(float r, float g, float b, float a);
LOVE_API love_Color love_graphics_get_color(void);
LOVE_API void       love_graphics_set_background_color(float r, float g, float b, float a);
LOVE_API love_Color love_graphics_get_background_color(void);
LOVE_API void       love_graphics_set_default_filter_enum(love_FilterMode min_filter, love_FilterMode mag_filter, float anisotropy);
LOVE_API void       love_graphics_set_blend_mode_enum(love_BlendMode mode, love_BlendAlphaMode alpha_mode);
LOVE_API void       love_graphics_set_scissor(int32_t x, int32_t y, int32_t w, int32_t h);
LOVE_API void       love_graphics_clear_scissor(void);
LOVE_API void       love_graphics_set_line_width(float width);
LOVE_API void       love_graphics_get_dimensions(int32_t *w, int32_t *h);
LOVE_API void       love_graphics_get_pixel_dimensions(int32_t *w, int32_t *h);

LOVE_API void       love_graphics_rectangle_enum(love_DrawMode mode, float x, float y, float w, float h);
LOVE_API void       love_graphics_rectangle_ex_enum(love_DrawMode mode, float x, float y, float w, float h, float rx, float ry, int32_t segments);
LOVE_API void       love_graphics_circle_enum(love_DrawMode mode, float x, float y, float radius, int32_t segments);
LOVE_API void       love_graphics_ellipse_enum(love_DrawMode mode, float x, float y, float rx, float ry, int32_t segments);
LOVE_API void       love_graphics_arc_enum(love_DrawMode mode, love_ArcType arctype, float x, float y, float r, float a1, float a2, int32_t segments);
LOVE_API void       love_graphics_line(const love_Vector2 *points, size_t count);
LOVE_API void       love_graphics_polygon_enum(love_DrawMode mode, const love_Vector2 *points, size_t count);

LOVE_API love_Texture     *love_graphics_new_image(const char *path);
LOVE_API love_Texture     *love_graphics_new_image_ex(const char *path, const love_ImageSettings *settings);
LOVE_API love_Texture     *love_graphics_new_image_from_data(love_ImageData *data, const love_ImageSettings *settings);
LOVE_API love_Texture     *love_graphics_new_canvas(int32_t w, int32_t h);
LOVE_API love_Texture     *love_graphics_new_canvas_ex(int32_t w, int32_t h, const love_CanvasSettings *settings);
LOVE_API void              love_graphics_set_canvas(love_Texture *canvas);
LOVE_API void              love_graphics_set_render_targets(const love_RenderTargetDesc *targets, size_t count, uint8_t depth, uint8_t stencil);
LOVE_API void              love_texture_get_dimensions(love_Texture *tex, int32_t *w, int32_t *h);
LOVE_API void              love_texture_set_filter_enum(love_Texture *tex, love_FilterMode min_f, love_FilterMode mag_f, float anisotropy);
LOVE_API void              love_texture_set_mipmap_filter_enum(love_Texture *tex, love_FilterMode filter, float sharpness);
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
LOVE_API void              love_graphics_set_font(love_Font *font);
LOVE_API void              love_graphics_print(const char *text, float x, float y);
LOVE_API void              love_graphics_print_n(const char *text, size_t len, float x, float y);
LOVE_API float             love_font_get_height(love_Font *font);
LOVE_API float             love_font_get_width(love_Font *font, const char *text);
LOVE_API float             love_font_get_width_n(love_Font *font, const char *text, size_t len);

LOVE_API love_Shader      *love_graphics_new_shader(const char *vs, const char *fs);
LOVE_API void              love_graphics_set_shader(love_Shader *shader);
LOVE_API love_SpriteBatch *love_graphics_new_sprite_batch(love_Texture *tex, int32_t max_sprites);
LOVE_API uint32_t          love_sprite_batch_add(love_SpriteBatch *batch, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API uint32_t          love_sprite_batch_add_quad(love_SpriteBatch *batch, love_Quad *quad, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_sprite_batch_set(love_SpriteBatch *batch, uint32_t index, float x, float y, float r, float sx, float sy, float ox, float oy, float kx, float ky);
LOVE_API void              love_sprite_batch_set_color(love_SpriteBatch *batch, float r, float g, float b, float a);
LOVE_API void              love_sprite_batch_flush(love_SpriteBatch *batch);
LOVE_API void              love_sprite_batch_clear(love_SpriteBatch *batch);

LOVE_API love_ImageData   *love_image_new_image_data(const char *path);
LOVE_API love_Color        love_image_data_get_pixel(love_ImageData *data, int32_t x, int32_t y);
LOVE_API void              love_image_data_set_pixel(love_ImageData *data, int32_t x, int32_t y, love_Color c);

/* --- Audio & Filesystem (incl. File & FileData) --- */

/* Audio: if OpenAL failed to open a device during love_init(), null::Audio is active and
 * love_audio_new_source_* returns a valid silent love_Source *. */
LOVE_API love_Source   *love_audio_new_source_enum(const char *path, love_SourceType source_type);
LOVE_API void           love_audio_set_position(float x, float y, float z);
LOVE_API uint8_t        love_source_play(love_Source *src);
LOVE_API void           love_source_stop(love_Source *src);
LOVE_API void           love_source_set_volume(love_Source *src, float vol);
LOVE_API void           love_source_set_pitch(love_Source *src, float pitch);
LOVE_API void           love_source_set_looping(love_Source *src, uint8_t loop);
LOVE_API uint8_t        love_source_is_playing(love_Source *src);

LOVE_API uint8_t        love_filesystem_mount_enum(const char *archive, const char *mountpoint, love_MountPermissions permissions, uint8_t append);
LOVE_API void          *love_filesystem_read(const char *path, size_t *out_size);
LOVE_API uint8_t        love_filesystem_write(const char *path, const void *data, size_t size);
LOVE_API uint8_t        love_filesystem_exists(const char *path);
LOVE_API void           love_filesystem_free(void *buf); /* frees buffers from both filesystem_read and file_read */

LOVE_API love_File     *love_filesystem_new_file_enum(const char *path, love_FileMode mode);
LOVE_API uint8_t        love_file_open_enum(love_File *file, love_FileMode mode);
LOVE_API void           love_file_close(love_File *file);
LOVE_API void          *love_file_read(love_File *file, size_t *out_size); /* free with love_filesystem_free() */
LOVE_API int64_t        love_file_get_size(love_File *file);
LOVE_API const char    *love_file_get_filename(love_File *file);
LOVE_API const void    *love_file_data_get_data(love_FileData *fd); /* borrowed pointer; valid until love_release(fd) */
LOVE_API size_t         love_file_data_get_size(love_FileData *fd);
LOVE_API const char    *love_file_data_get_filename(love_FileData *fd);

#ifdef __cplusplus
}
#endif
#endif /* LOVE_LIBLOVE_H */
```

### C99 Hello World (Complete Unrolled `love.run`)
```c
#include <love/liblove.h>

int main(void) {
    love_Config conf = {0};
    conf.title = "Hello";
    conf.source_path = ".";
    if (!love_init(&conf)) return 1;

    Image *cat = love_graphics_new_image("cat.png");
    love_timer_step();

    int quit = 0;
    while (!quit) {
        love_event_pump();
        for (love_Event e; love_event_poll(&e); ) {
            if (e.type == LOVE_EVENT_QUIT) quit = 1;
            else if (e.type == LOVE_EVENT_FILE_DROPPED && e.data.drop.file) love_release(e.data.drop.file);
        }
        double dt = love_timer_step();
        (void)dt;
        if (love_graphics_is_active()) {
            love_graphics_origin();
            love_graphics_clear_rgba(0.1f, 0.1f, 0.1f, 1.0f);
            love_graphics_draw(cat, 100, 100);
            love_graphics_present();
        }
        love_timer_sleep(0.001);
    }
    love_release(cat);
    love_quit();
    return 0;
}
```

---

## 4. Modern C++ API (`include/love/love.hpp`, `namespace love`)

- **Throwing Contract:** Copy the error string into `Exception ex(love_get_error())` **before** calling `love_clear_error()`, then `throw ex;`. `love::run<GameT>` constructs `GameT` inside an inner scope (so all RAII members are destroyed *before* `love_quit()`), clears `love_event_set_modal_draw(nullptr, nullptr)` before leaving scope, catches `std::exception` inside the modal-draw callback (rethrowing after `love_event_pump()`), catches both `std::exception` and `...` in `run()`, and loops on `is_restart` (matching `src/love.cpp:318-328`).
- **Complete Surface Generation:** `tools/gen_api.py` generates one inline C++ wrapper per `love_*` C function (applying default arguments, `std::string_view` → `const char *` / `_n`, and `detail::check_ptr` / error checks) so `love.hpp` has 1:1 parity with `liblove.h`.
- **Namespace Hygiene:** Do **not** write `using namespace love;` at global scope (`love::system` conflicts with `<cstdlib>`'s `::system()`, and `love::filesystem` conflicts with `std::filesystem` if `using namespace std;` is active).
- **C++17 vs. C++20:** Designated initializers require **C++20**; C++17 callers use the fluent `love::Config` builder.

```cpp
#pragma once
#include <love/liblove.h>
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace love {

using Vector2 = love_Vector2;
struct Color : love_Color {
    constexpr Color() noexcept : love_Color{1, 1, 1, 1} {}
    constexpr Color(float r, float g, float b, float a = 1.f) noexcept : love_Color{r, g, b, a} {}
    static constexpr Color fromBytes(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) noexcept {
        return { r / 255.f, g / 255.f, b / 255.f, a / 255.f };
    }
};
static_assert(sizeof(love_Key) == 4 && sizeof(love_DrawMode) == 4, "short enums unsupported");

class Exception : public std::runtime_error {
public:
    explicit Exception(const char *msg) : std::runtime_error(msg ? msg : "love error") {}
};

namespace detail {
    [[noreturn]] inline void throw_last_error() {
        Exception ex(love_get_error());
        love_clear_error();
        throw ex;
    }
    template <typename T>
    inline T *check_ptr(T *p) { if (!p) throw_last_error(); return p; }
}

template <typename T>
class Ref {
public:
    Ref() noexcept = default;
    explicit Ref(T *p) noexcept : p_(p) {}
    ~Ref() { if (p_) love_release(p_); }
    Ref(const Ref &o) noexcept : p_(o.p_) { if (p_) love_retain(p_); }
    Ref &operator=(const Ref &o) noexcept {
        if (this != &o) { if (p_) love_release(p_); p_ = o.p_; if (p_) love_retain(p_); }
        return *this;
    }
    Ref(Ref &&o) noexcept : p_(o.p_) { o.p_ = nullptr; }
    Ref &operator=(Ref &&o) noexcept {
        if (this != &o) { if (p_) love_release(p_); p_ = o.p_; o.p_ = nullptr; }
        return *this;
    }
    T *raw() const noexcept { return p_; }
    explicit operator bool() const noexcept { return p_ != nullptr; }
protected:
    T *p_ = nullptr;
};

struct Quad : Ref<love_Quad> {
    using Ref::Ref;
    void setViewport(float x, float y, float w, float h, float sw, float sh) {
        love_quad_set_viewport(p_, x, y, w, h, sw, sh);
    }
};

struct Texture : Ref<love_Texture> {
    using Ref::Ref;
    int32_t getWidth() const  { int32_t w = 0, h = 0; love_texture_get_dimensions(p_, &w, &h); return w; }
    int32_t getHeight() const { int32_t w = 0, h = 0; love_texture_get_dimensions(p_, &w, &h); return h; }
    void setFilter(FilterMode minF, FilterMode magF, float aniso = 1.f) {
        love_texture_set_filter_enum(p_, static_cast<love_FilterMode>(minF), static_cast<love_FilterMode>(magF), aniso);
    }
};
using Image  = Texture;
using Canvas = Texture;

struct Font : Ref<love_Font> {
    using Ref::Ref;
    float getHeight() const { return love_font_get_height(p_); }
    float getWidth(std::string_view s) const { return love_font_get_width_n(p_, s.data(), s.size()); }
};

struct Shader : Ref<love_Shader> { using Ref::Ref; };
struct SpriteBatch : Ref<love_SpriteBatch> {
    using Ref::Ref;
    uint32_t add(float x, float y, float r = 0, float sx = 1, float sy = 1, float ox = 0, float oy = 0) {
        return love_sprite_batch_add(p_, x, y, r, sx, sy, ox, oy, 0, 0);
    }
    uint32_t add(const Quad &q, float x, float y, float r = 0, float sx = 1, float sy = 1) {
        return love_sprite_batch_add_quad(p_, q.raw(), x, y, r, sx, sy, 0, 0, 0, 0);
    }
    void clear() { love_sprite_batch_clear(p_); }
};

struct ImageData : Ref<love_ImageData> {
    using Ref::Ref;
    Color getPixel(int32_t x, int32_t y) const { love_Color c = love_image_data_get_pixel(p_, x, y); return {c.r, c.g, c.b, c.a}; }
};

struct Source : Ref<love_Source> {
    using Ref::Ref;
    bool play() { return love_source_play(p_) != 0; }
    void stop() { love_source_stop(p_); }
    void setVolume(float v) { love_source_set_volume(p_, v); }
    void setLooping(bool l) { love_source_set_looping(p_, l ? 1 : 0); }
    bool isPlaying() const { return love_source_is_playing(p_) != 0; }
};

struct File : Ref<love_File> {
    using Ref::Ref;
    int64_t getSize() const { return love_file_get_size(p_); }
    const char *getFilename() const { return love_file_get_filename(p_); }
};

enum class VSync        : int32_t { Default = LOVE_VSYNC_DEFAULT, Off = LOVE_VSYNC_OFF, On = LOVE_VSYNC_ON, Adaptive = LOVE_VSYNC_ADAPTIVE };
/* All enum class types below are generated 1:1 from liblove_enums.h by tools/gen_api.py */
enum class Key          : int32_t { Unknown = LOVE_KEY_UNKNOWN, Return = LOVE_KEY_RETURN, Escape = LOVE_KEY_ESCAPE, Space = LOVE_KEY_SPACE };
enum class Scancode     : int32_t { Unknown = LOVE_SCANCODE_UNKNOWN };
enum class DrawMode       : int32_t { Unknown = LOVE_DRAW_UNKNOWN, Fill = LOVE_DRAW_FILL, Line = LOVE_DRAW_LINE };
enum class ArcType        : int32_t { Default = LOVE_ARC_DEFAULT, Pie = LOVE_ARC_PIE, Open = LOVE_ARC_OPEN, Closed = LOVE_ARC_CLOSED };
enum class BlendMode      : int32_t { Default = LOVE_BLEND_DEFAULT, Alpha = LOVE_BLEND_ALPHA, Add = LOVE_BLEND_ADD };
enum class BlendAlphaMode : int32_t { Default = LOVE_BLEND_ALPHA_DEFAULT, Multiply = LOVE_BLEND_ALPHA_MULTIPLY, Premultiplied = LOVE_BLEND_ALPHA_PREMULTIPLIED };
enum class FilterMode   : int32_t { Default = LOVE_FILTER_DEFAULT, Nearest = LOVE_FILTER_NEAREST, Linear = LOVE_FILTER_LINEAR };
enum class SourceType   : int32_t { Default = LOVE_SOURCE_DEFAULT, Static = LOVE_SOURCE_STATIC, Stream = LOVE_SOURCE_STREAM };
enum class FileMode     : int32_t { Closed = LOVE_FILE_CLOSED, Read = LOVE_FILE_READ, Write = LOVE_FILE_WRITE, Append = LOVE_FILE_APPEND };
enum class MountPerms   : int32_t { Read = LOVE_MOUNT_READ, ReadWrite = LOVE_MOUNT_READWRITE };
enum class Renderer     : int32_t { Default = LOVE_RENDERER_DEFAULT, OpenGL = LOVE_RENDERER_OPENGL, Vulkan = LOVE_RENDERER_VULKAN, Metal = LOVE_RENDERER_METAL };
enum class JoystickHat  : int32_t { Centered = LOVE_HAT_CENTERED, Up = LOVE_HAT_UP, Right = LOVE_HAT_RIGHT, Down = LOVE_HAT_DOWN, Left = LOVE_HAT_LEFT, RightUp = LOVE_HAT_RIGHTUP, RightDown = LOVE_HAT_RIGHTDOWN, LeftUp = LOVE_HAT_LEFTUP, LeftDown = LOVE_HAT_LEFTDOWN };

enum class FullscreenType : int32_t { Default = LOVE_FULLSCREEN_DEFAULT, Desktop = LOVE_FULLSCREEN_DESKTOP, Exclusive = LOVE_FULLSCREEN_EXCLUSIVE };

struct WindowSettings {
    int32_t width = 800, height = 600, x = 0, y = 0, minwidth = 1, minheight = 1, displayindex = 0, msaa = 0;
    double refreshrate = 0.0;
    VSync vsync = VSync::Default;
    FullscreenType fullscreentype = FullscreenType::Default;
    bool resizable = false, borderless = false, fullscreen = false, centered = true, usedpiscale = true, depth = false, stencil = true, useposition = false;
    love_WindowSettings to_c_settings() const noexcept {
        love_WindowSettings w{};
        w.width = width; w.height = height; w.x = x; w.y = y; w.minwidth = minwidth; w.minheight = minheight;
        w.displayindex = displayindex; w.msaa = msaa; w.refreshrate = refreshrate;
        w.vsync_mode = static_cast<int32_t>(vsync);
        w.fullscreentype = static_cast<int32_t>(fullscreentype);
        w.resizable = resizable ? 1 : 0; w.borderless = borderless ? 1 : 0; w.fullscreen = fullscreen ? 1 : 0;
        w.disable_centered = centered ? 0 : 1; w.disable_dpiscale = usedpiscale ? 0 : 1;
        w.depth = depth ? 1 : 0; w.disable_stencil = stencil ? 0 : 1; w.useposition = useposition ? 1 : 0;
        return w;
    }
};

struct Config {
    const char *argv0 = nullptr, *title = "Untitled", *sourcePath = ".", *identity = nullptr, *iconPath = nullptr;
    uint32_t modulesMask = LOVE_MOD_MVP;
    Renderer renderers[4] = {};
    bool appendIdentity = false, fused = false, externalStorage = false, gammaCorrect = false, lowPowerGpu = false, trackpadTouch = false, disableAudioMixWithSystem = false, audioMic = false;
    WindowSettings window{};
    Config &setTitle(const char *t) { title = t; return *this; }
    Config &setSourcePath(const char *p) { sourcePath = p; return *this; }
    Config &setSize(int32_t w, int32_t h) { window.width = w; window.height = h; return *this; }
    love_Config to_c_config() const noexcept {
        love_Config c{};
        c.argv0 = argv0; c.title = title; c.source_path = sourcePath; c.identity = identity; c.icon_path = iconPath;
        c.modules_mask = modulesMask;
        for (int i = 0; i < 4; ++i) c.renderers[i] = static_cast<int32_t>(renderers[i]);
        c.append_identity = appendIdentity ? 1 : 0; c.fused = fused ? 1 : 0; c.external_storage = externalStorage ? 1 : 0;
        c.gamma_correct = gammaCorrect ? 1 : 0; c.low_power_gpu = lowPowerGpu ? 1 : 0; c.trackpad_touch = trackpadTouch ? 1 : 0;
        c.disable_audio_mix_with_system = disableAudioMixWithSystem ? 1 : 0; c.audio_mic = audioMic ? 1 : 0;
        c.window = window.to_c_settings();
        return c;
    }
};

namespace graphics {
    inline Image       newImage(std::string_view p) { return Image(detail::check_ptr(love_graphics_new_image(std::string(p).c_str()))); }
    inline Canvas      newCanvas(int32_t w, int32_t h) { return Canvas(detail::check_ptr(love_graphics_new_canvas(w, h))); }
    inline Quad        newQuad(float x, float y, float w, float h, float sw, float sh) { return Quad(detail::check_ptr(love_graphics_new_quad(x, y, w, h, sw, sh))); }
    inline Font        newFont(std::string_view p, float sz) { return Font(detail::check_ptr(love_graphics_new_font(std::string(p).c_str(), sz))); }
    inline Shader      newShader(const char *vs, const char *fs) { return Shader(detail::check_ptr(love_graphics_new_shader(vs, fs))); }
    inline SpriteBatch newSpriteBatch(const Texture &t, int32_t max = 1000) { return SpriteBatch(detail::check_ptr(love_graphics_new_sprite_batch(t.raw(), max))); }
    inline void clear(Color c = {0, 0, 0, 1}) { love_graphics_clear_rgba(c.r, c.g, c.b, c.a); }
    inline void origin() { love_graphics_origin(); }
    inline void push() { love_graphics_push(); }
    inline void pop() { love_graphics_pop(); }
    inline void translate(float dx, float dy) { love_graphics_translate(dx, dy); }
    inline void rotate(float angle) { love_graphics_rotate(angle); }
    inline void scale(float sx, float sy) { love_graphics_scale(sx, sy); }
    inline void setColor(float r, float g, float b, float a = 1.f) { love_graphics_set_color(r, g, b, a); }
    inline void setColor(Color c) { love_graphics_set_color(c.r, c.g, c.b, c.a); }
    inline Color getColor() { love_Color c = love_graphics_get_color(); return {c.r, c.g, c.b, c.a}; }
    inline void setBackgroundColor(Color c) { love_graphics_set_background_color(c.r, c.g, c.b, c.a); }
    inline void setBlendMode(BlendMode m, BlendAlphaMode a = BlendAlphaMode::Multiply) { love_graphics_set_blend_mode_enum(static_cast<love_BlendMode>(m), static_cast<love_BlendAlphaMode>(a)); }
    inline void setFont(const Font &f) { love_graphics_set_font(f.raw()); }
    inline void setCanvas(const Canvas &c = {}) { love_graphics_set_canvas(c.raw()); }
    inline void setShader(const Shader &s = {}) { love_graphics_set_shader(s.raw()); }
    inline void setScissor(int32_t x, int32_t y, int32_t w, int32_t h) { love_graphics_set_scissor(x, y, w, h); }
    inline void setScissor() { love_graphics_clear_scissor(); }
    inline void setLineWidth(float w) { love_graphics_set_line_width(w); }
    inline void setDefaultFilter(FilterMode minF, FilterMode magF, float aniso = 1.f) { love_graphics_set_default_filter_enum(static_cast<love_FilterMode>(minF), static_cast<love_FilterMode>(magF), aniso); }
    inline void rectangle(DrawMode m, float x, float y, float w, float h) { love_graphics_rectangle_enum(static_cast<love_DrawMode>(m), x, y, w, h); }
    inline void circle(DrawMode m, float x, float y, float r, int32_t seg = 0) { love_graphics_circle_enum(static_cast<love_DrawMode>(m), x, y, r, seg); }
    inline void ellipse(DrawMode m, float x, float y, float rx, float ry, int32_t seg = 0) { love_graphics_ellipse_enum(static_cast<love_DrawMode>(m), x, y, rx, ry, seg); }
    inline void arc(DrawMode m, ArcType at, float x, float y, float r, float a1, float a2, int32_t seg = 0) { love_graphics_arc_enum(static_cast<love_DrawMode>(m), static_cast<love_ArcType>(at), x, y, r, a1, a2, seg); }
    inline void line(const Vector2 *pts, size_t n) { love_graphics_line(pts, n); }
    inline void polygon(DrawMode m, const Vector2 *pts, size_t n) { love_graphics_polygon_enum(static_cast<love_DrawMode>(m), pts, n); }
    inline void draw(const Texture &t, float x = 0, float y = 0, float r = 0, float sx = 1, float sy = 1, float ox = 0, float oy = 0, float kx = 0, float ky = 0) {
        love_graphics_draw_ex(t.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
    }
    inline void draw(const Texture &t, const Quad &q, float x = 0, float y = 0, float r = 0, float sx = 1, float sy = 1) {
        love_graphics_draw_quad_ex(t.raw(), q.raw(), x, y, r, sx, sy, 0, 0, 0, 0);
    }
    inline void draw(const SpriteBatch &b, float x = 0, float y = 0) { love_graphics_draw(b.raw(), x, y); }
    inline void print(std::string_view s, float x = 0, float y = 0) { love_graphics_print_n(s.data(), s.size(), x, y); }
}
namespace image      { inline ImageData newImageData(std::string_view p) { return ImageData(detail::check_ptr(love_image_new_image_data(std::string(p).c_str()))); } }
namespace audio      { inline Source newSource(std::string_view p, SourceType t = SourceType::Stream) { return Source(detail::check_ptr(love_audio_new_source_enum(std::string(p).c_str(), static_cast<love_SourceType>(t)))); } }
namespace filesystem {
    inline bool mount(std::string_view a, std::string_view mp, MountPerms p = MountPerms::Read, bool append = false) {
        return love_filesystem_mount_enum(std::string(a).c_str(), std::string(mp).c_str(), static_cast<love_MountPermissions>(p), append ? 1 : 0) != 0;
    }
    inline File newFile(std::string_view p, FileMode m = FileMode::Closed) { return File(detail::check_ptr(love_filesystem_new_file_enum(std::string(p).c_str(), static_cast<love_FileMode>(m)))); }
}
namespace event    { inline void quit(int32_t code = 0, bool restart = false) { love_event_quit(code, restart ? 1 : 0); } }
namespace window   {
    inline bool setMode(int32_t w, int32_t h, const WindowSettings *s = nullptr) {
        if (!s) return love_window_set_mode(w, h, nullptr) != 0;
        love_WindowSettings ws = s->to_c_settings();
        return love_window_set_mode(w, h, &ws) != 0;
    }
    inline void setTitle(std::string_view t) { love_window_set_title(std::string(t).c_str()); }
    inline Vector2 getSize() { int32_t w=0, h=0; love_window_get_size(&w, &h); return {(float)w, (float)h}; }
    inline float getDPIScale() { return love_window_get_dpi_scale(); }
    inline int32_t getDisplayCount() { return love_window_get_display_count(); }
    inline bool setIcon(const ImageData &ic) { return love_window_set_icon(ic.raw()) != 0; }
}
namespace keyboard {
    inline bool isDown(Key k) { return love_keyboard_is_down_enum(static_cast<love_Key>(k)) != 0; }
    inline bool isDown(std::string_view k) { return love_keyboard_is_down_str(std::string(k).c_str()) != 0; }
}
namespace mouse    {
    inline Vector2 getPosition() { double x=0,y=0; love_mouse_get_position(&x,&y); return {(float)x,(float)y}; }
    inline bool isDown(int button) { return love_mouse_is_down(button) != 0; }
}
namespace timer    {
    inline double step() { return love_timer_step(); }
    inline double getDelta() { return love_timer_get_delta(); }
    inline double getAverageDelta() { return love_timer_get_average_delta(); }
    inline int32_t getFPS() { return love_timer_get_fps(); }
    inline double getTime() { return love_timer_get_time(); }
    inline void sleep(double s) { love_timer_sleep(s); }
}
namespace math     {}
namespace font     {}
namespace sound    {}
namespace system   {}

class Game {
public:
    virtual ~Game() = default;
    virtual void load(const std::vector<std::string> &args, bool restarted = false) {}
    virtual void update(double dt) {}
    virtual void draw() {}
    virtual bool quit() { return false; }
    virtual void keypressed(Key, Scancode, bool isRepeat) {}
    virtual void keyreleased(Key, Scancode) {}
    virtual void textinput(std::string_view text) {}
    virtual void textedited(std::string_view text, int32_t start, int32_t length) {}
    virtual void mousepressed(double x, double y, int button, bool istouch, int presses) {}
    virtual void mousereleased(double x, double y, int button, bool istouch, int presses) {}
    virtual void mousemoved(double x, double y, double dx, double dy, bool istouch) {}
    virtual void wheelmoved(double x, double y) {}
    virtual void mousefocus(bool focus) {}
    virtual void focus(bool focus) {}
    virtual void visible(bool visible) {}
    virtual void exposed() {}
    virtual void occluded() {}
    virtual void resize(int w, int h) {}
    virtual void filedropped(File file, double x, double y) {}
    virtual void directorydropped(std::string_view dir, double x, double y) {}
    virtual void dropbegan() {}
    virtual void dropmoved(double x, double y) {}
    virtual void dropcompleted(double x, double y) {}
    virtual void lowmemory() {}
    virtual void localechanged() {}
    virtual void themechanged() {}
    virtual void audiodisconnected() {}
    virtual void displayrotated(int display, int orientation) {}
    virtual void touchpressed(int64_t id, double x, double y, double dx, double dy, double p) {}
    virtual void touchreleased(int64_t id, double x, double y, double dx, double dy, double p) {}
    virtual void touchmoved(int64_t id, double x, double y, double dx, double dy, double p) {}
    /* joystick/gamepad id values are opaque integers until device-query APIs ship in M5B. */
    virtual void joystickadded(int id) {}
    virtual void joystickremoved(int id) {}
    virtual void joystickpressed(int id, int button) {}
    virtual void joystickreleased(int id, int button) {}
    virtual void joystickaxis(int id, int axis, float value) {}
    virtual void joystickhat(int id, int hat, JoystickHat dir) {}
    virtual void gamepadpressed(int id, int button) {}
    virtual void gamepadreleased(int id, int button) {}
    virtual void gamepadaxis(int id, int axis, float value) {}
    virtual void sensorupdated(int sensorType, float x, float y, float z) {}
    virtual void threaderror(const char *err) {}
    virtual void errorhandler(const char *msg) { std::fprintf(stderr, "Error: %s\n", msg ? msg : ""); }
};

template <typename GameT>
int run(int argc, char **argv, const Config &cfg = {}) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.emplace_back(argv[i]);
    int exit_code = 0;
    bool restart = false, was_restarted = false;
    do {
        restart = false;
        love_Config c = cfg.to_c_config();
        if (!c.argv0 && argc > 0 && argv) c.argv0 = argv[0];
        if (!love_init(&c)) {
            const char *err = love_get_error();
            std::fprintf(stderr, "Init error: %s\n", err ? err : "unknown error");
            return 1;
        }
        try {
            GameT game;
            struct ModalState { GameT *game; std::exception_ptr err; } modal{ &game, nullptr };
            try {
                game.load(args, was_restarted);
                was_restarted = false;
                love_timer_step();
                love_event_set_modal_draw([](void *ud) {
                    auto *ms = static_cast<ModalState *>(ud);
                    try {
                        ms->game->update(love_timer_step());
                        if (love_graphics_is_active()) {
                            love_graphics_origin(); love_graphics_clear(); ms->game->draw(); love_graphics_present();
                        }
                    } catch (...) {
                        ms->err = std::current_exception();
                        love_event_quit(1, 0);
                    }
                }, &modal);

                bool running = true;
                while (running) {
                    love_event_pump();
                    if (modal.err) std::rethrow_exception(modal.err);
                    for (love_Event e; love_event_poll(&e); ) {
                        switch (e.type) {
                        case LOVE_EVENT_QUIT:
                            if (!game.quit()) { exit_code = e.data.quit.exit_code; restart = e.data.quit.is_restart != 0; running = false; }
                            break;
                        case LOVE_EVENT_KEY_PRESSED:  game.keypressed(static_cast<Key>(e.data.key.key), static_cast<Scancode>(e.data.key.scancode), e.data.key.is_repeat != 0); break;
                        case LOVE_EVENT_KEY_RELEASED: game.keyreleased(static_cast<Key>(e.data.key.key), static_cast<Scancode>(e.data.key.scancode)); break;
                        case LOVE_EVENT_TEXT_INPUT:   { size_t n = 0; const char *s = love_event_get_string(&n); game.textinput({s, n}); break; }
                        case LOVE_EVENT_TEXT_EDITED:  { size_t n = 0; const char *s = love_event_get_string(&n); game.textedited({s, n}, e.data.text.start, e.data.text.length); break; }
                        case LOVE_EVENT_MOUSE_PRESSED:  game.mousepressed(e.data.mouse.x, e.data.mouse.y, e.data.mouse.button, e.data.mouse.is_touch != 0, e.data.mouse.clicks); break;
                        case LOVE_EVENT_MOUSE_RELEASED: game.mousereleased(e.data.mouse.x, e.data.mouse.y, e.data.mouse.button, e.data.mouse.is_touch != 0, e.data.mouse.clicks); break;
                        case LOVE_EVENT_MOUSE_MOVED:    game.mousemoved(e.data.mouse.x, e.data.mouse.y, e.data.mouse.dx, e.data.mouse.dy, e.data.mouse.is_touch != 0); break;
                        case LOVE_EVENT_WHEEL_MOVED:    game.wheelmoved(e.data.mouse.dx, e.data.mouse.dy); break;
                        case LOVE_EVENT_MOUSE_FOCUS:    game.mousefocus(e.data.flag.state != 0); break;
                        case LOVE_EVENT_WINDOW_FOCUS:   game.focus(e.data.flag.state != 0); break;
                        case LOVE_EVENT_WINDOW_VISIBLE: game.visible(e.data.flag.state != 0); break;
                        case LOVE_EVENT_WINDOW_EXPOSED: game.exposed(); break;
                        case LOVE_EVENT_WINDOW_OCCLUDED:game.occluded(); break;
                        case LOVE_EVENT_WINDOW_RESIZED: game.resize(e.data.window.width, e.data.window.height); break;
                        case LOVE_EVENT_DISPLAY_ROTATED:game.displayrotated(e.data.window.display_index, e.data.window.orientation); break;
                        case LOVE_EVENT_FILE_DROPPED:   game.filedropped(File(e.data.drop.file), e.data.drop.x, e.data.drop.y); break;
                        case LOVE_EVENT_DIRECTORY_DROPPED: { size_t n = 0; const char *s = love_event_get_string(&n); game.directorydropped({s, n}, e.data.drop.x, e.data.drop.y); break; }
                        case LOVE_EVENT_DROP_BEGAN:     game.dropbegan(); break;
                        case LOVE_EVENT_DROP_MOVED:     game.dropmoved(e.data.drop.x, e.data.drop.y); break;
                        case LOVE_EVENT_DROP_COMPLETED: game.dropcompleted(e.data.drop.x, e.data.drop.y); break;
                        case LOVE_EVENT_LOW_MEMORY:     game.lowmemory(); break;
                        case LOVE_EVENT_LOCALE_CHANGED: game.localechanged(); break;
                        case LOVE_EVENT_THEME_CHANGED:  game.themechanged(); break;
                        case LOVE_EVENT_AUDIO_DISCONNECTED: game.audiodisconnected(); break;
                        case LOVE_EVENT_TOUCH_PRESSED:  game.touchpressed(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure); break;
                        case LOVE_EVENT_TOUCH_RELEASED: game.touchreleased(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure); break;
                        case LOVE_EVENT_TOUCH_MOVED:    game.touchmoved(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure); break;
                        case LOVE_EVENT_JOYSTICK_ADDED:    game.joystickadded(e.data.joystick.joystick_id); break;
                        case LOVE_EVENT_JOYSTICK_REMOVED:  game.joystickremoved(e.data.joystick.joystick_id); break;
                        case LOVE_EVENT_JOYSTICK_PRESSED:  game.joystickpressed(e.data.joystick.joystick_id, e.data.joystick.button_or_axis); break;
                        case LOVE_EVENT_JOYSTICK_RELEASED: game.joystickreleased(e.data.joystick.joystick_id, e.data.joystick.button_or_axis); break;
                        case LOVE_EVENT_JOYSTICK_AXIS:     game.joystickaxis(e.data.joystick.joystick_id, e.data.joystick.button_or_axis, e.data.joystick.value); break;
                        case LOVE_EVENT_JOYSTICK_HAT:      game.joystickhat(e.data.joystick.joystick_id, e.data.joystick.hat, static_cast<JoystickHat>(e.data.joystick.button_or_axis)); break;
                        case LOVE_EVENT_GAMEPAD_PRESSED:   game.gamepadpressed(e.data.joystick.joystick_id, e.data.joystick.button_or_axis); break;
                        case LOVE_EVENT_GAMEPAD_RELEASED:  game.gamepadreleased(e.data.joystick.joystick_id, e.data.joystick.button_or_axis); break;
                        case LOVE_EVENT_GAMEPAD_AXIS:      game.gamepadaxis(e.data.joystick.joystick_id, e.data.joystick.button_or_axis, e.data.joystick.value); break;
                        case LOVE_EVENT_SENSOR_UPDATED:    game.sensorupdated(e.data.sensor.sensor_type, e.data.sensor.x, e.data.sensor.y, e.data.sensor.z); break;
                        default: break;
                        }
                    }
                    game.update(love_timer_step());
                    if (love_graphics_is_active()) { love_graphics_origin(); love_graphics_clear(); game.draw(); love_graphics_present(); }
                    love_timer_sleep(0.001);
                }
            } catch (const std::exception &e) {
                game.errorhandler(e.what());
                exit_code = 1;
            } catch (...) {
                game.errorhandler("Unknown non-std exception");
                exit_code = 1;
            }
            love_event_set_modal_draw(nullptr, nullptr);
            /* game destroyed here, BEFORE love_quit() */
        } catch (const std::exception &e) {
            std::fprintf(stderr, "Fatal error: %s\n", e.what());
            exit_code = 1;
        } catch (...) {
            std::fprintf(stderr, "Unknown fatal exception\n");
            exit_code = 1;
        }
        love_quit();
        was_restarted = restart;
    } while (restart);
    return exit_code;
}

template <typename GameT>
int run(const Config &cfg = {}) { return run<GameT>(0, nullptr, cfg); }

} // namespace love
```

### C++20 Hello World (`love::Game` + `love::run<MyGame>`)
```cpp
#include <love/love.hpp>

struct MyGame : love::Game {
    love::Image cat;
    void load(const std::vector<std::string> &, bool) override {
        cat = love::graphics::newImage("cat.png");
    }
    void draw() override {
        love::graphics::draw(cat, 100, 100);
    }
    void keypressed(love::Key k, love::Scancode, bool) override {
        if (k == love::Key::Escape) love::event::quit();
    }
};

int main() {
    return love::run<MyGame>({ .title = "Hello", .sourcePath = ".", .window = { .width = 800, .height = 600 } });
}
```
