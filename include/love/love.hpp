#ifndef LOVE_HPP
#define LOVE_HPP

#include <love/liblove.h>

#include <cstdio>
#include <exception>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace love
{

using Vector2 = love_Vector2;

struct Color : love_Color
{
	constexpr Color() noexcept : love_Color{1.0f, 1.0f, 1.0f, 1.0f} {}
	constexpr Color(float r, float g, float b, float a = 1.0f) noexcept : love_Color{r, g, b, a} {}

	static constexpr Color fromBytes(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) noexcept
	{
		return { r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f };
	}
};

static_assert(sizeof(love_Key) == 4 && sizeof(love_DrawMode) == 4, "short enums unsupported");

class Exception : public std::runtime_error
{
public:
	explicit Exception(const char *msg)
		: std::runtime_error(msg ? msg : "love error")
	{}
};

namespace detail
{

[[noreturn]] inline void throw_last_error()
{
	Exception ex(love_get_error());
	love_clear_error();
	throw ex;
}

template <typename T>
inline T *check_ptr(T *p)
{
	if (!p)
		throw_last_error();
	return p;
}

} // namespace detail

enum class VSync : int32_t
{
	Default  = LOVE_VSYNC_DEFAULT,
	Off      = LOVE_VSYNC_OFF,
	On       = LOVE_VSYNC_ON,
	Adaptive = LOVE_VSYNC_ADAPTIVE
};

enum class Key : int32_t
{
	Unknown   = LOVE_KEY_UNKNOWN,
	Return    = LOVE_KEY_RETURN,
	Escape    = LOVE_KEY_ESCAPE,
	Backspace = LOVE_KEY_BACKSPACE,
	Tab       = LOVE_KEY_TAB,
	Space     = LOVE_KEY_SPACE,
	Num0      = LOVE_KEY_0,
	Num1      = LOVE_KEY_1,
	Num2      = LOVE_KEY_2,
	Num3      = LOVE_KEY_3,
	Num4      = LOVE_KEY_4,
	Num5      = LOVE_KEY_5,
	Num6      = LOVE_KEY_6,
	Num7      = LOVE_KEY_7,
	Num8      = LOVE_KEY_8,
	Num9      = LOVE_KEY_9,
	A         = LOVE_KEY_A,
	B         = LOVE_KEY_B,
	C         = LOVE_KEY_C,
	D         = LOVE_KEY_D,
	E         = LOVE_KEY_E,
	F         = LOVE_KEY_F,
	G         = LOVE_KEY_G,
	H         = LOVE_KEY_H,
	I         = LOVE_KEY_I,
	J         = LOVE_KEY_J,
	K         = LOVE_KEY_K,
	L         = LOVE_KEY_L,
	M         = LOVE_KEY_M,
	N         = LOVE_KEY_N,
	O         = LOVE_KEY_O,
	P         = LOVE_KEY_P,
	Q         = LOVE_KEY_Q,
	R         = LOVE_KEY_R,
	S         = LOVE_KEY_S,
	T         = LOVE_KEY_T,
	U         = LOVE_KEY_U,
	V         = LOVE_KEY_V,
	W         = LOVE_KEY_W,
	X         = LOVE_KEY_X,
	Y         = LOVE_KEY_Y,
	Z         = LOVE_KEY_Z,
	F1        = LOVE_KEY_F1,
	F2        = LOVE_KEY_F2,
	F3        = LOVE_KEY_F3,
	F4        = LOVE_KEY_F4,
	F5        = LOVE_KEY_F5,
	F6        = LOVE_KEY_F6,
	F7        = LOVE_KEY_F7,
	F8        = LOVE_KEY_F8,
	F9        = LOVE_KEY_F9,
	F10       = LOVE_KEY_F10,
	F11       = LOVE_KEY_F11,
	F12       = LOVE_KEY_F12,
	Up        = LOVE_KEY_UP,
	Down      = LOVE_KEY_DOWN,
	Left      = LOVE_KEY_LEFT,
	Right     = LOVE_KEY_RIGHT,
	LShift    = LOVE_KEY_LSHIFT,
	RShift    = LOVE_KEY_RSHIFT,
	LCtrl     = LOVE_KEY_LCTRL,
	RCtrl     = LOVE_KEY_RCTRL,
	LAlt      = LOVE_KEY_LALT,
	RAlt      = LOVE_KEY_RALT
};

enum class Scancode : int32_t
{
	Unknown   = LOVE_SCANCODE_UNKNOWN,
	Return    = LOVE_SCANCODE_RETURN,
	Escape    = LOVE_SCANCODE_ESCAPE,
	Backspace = LOVE_SCANCODE_BACKSPACE,
	Tab       = LOVE_SCANCODE_TAB,
	Space     = LOVE_SCANCODE_SPACE,
	A         = LOVE_SCANCODE_A,
	B         = LOVE_SCANCODE_B,
	C         = LOVE_SCANCODE_C,
	D         = LOVE_SCANCODE_D,
	E         = LOVE_SCANCODE_E,
	F         = LOVE_SCANCODE_F,
	G         = LOVE_SCANCODE_G,
	H         = LOVE_SCANCODE_H,
	I         = LOVE_SCANCODE_I,
	J         = LOVE_SCANCODE_J,
	K         = LOVE_SCANCODE_K,
	L         = LOVE_SCANCODE_L,
	M         = LOVE_SCANCODE_M,
	N         = LOVE_SCANCODE_N,
	O         = LOVE_SCANCODE_O,
	P         = LOVE_SCANCODE_P,
	Q         = LOVE_SCANCODE_Q,
	R         = LOVE_SCANCODE_R,
	S         = LOVE_SCANCODE_S,
	T         = LOVE_SCANCODE_T,
	U         = LOVE_SCANCODE_U,
	V         = LOVE_SCANCODE_V,
	W         = LOVE_SCANCODE_W,
	X         = LOVE_SCANCODE_X,
	Y         = LOVE_SCANCODE_Y,
	Z         = LOVE_SCANCODE_Z,
	Up        = LOVE_SCANCODE_UP,
	Down      = LOVE_SCANCODE_DOWN,
	Left      = LOVE_SCANCODE_LEFT,
	Right     = LOVE_SCANCODE_RIGHT
};

enum class DrawMode : int32_t
{
	Unknown = LOVE_DRAW_UNKNOWN,
	Line    = LOVE_DRAW_LINE,
	Fill    = LOVE_DRAW_FILL
};

enum class ArcType : int32_t
{
	Default = LOVE_ARC_DEFAULT,
	Open    = LOVE_ARC_OPEN,
	Closed  = LOVE_ARC_CLOSED,
	Pie     = LOVE_ARC_PIE
};

enum class BlendMode : int32_t
{
	Default  = LOVE_BLEND_DEFAULT,
	Alpha    = LOVE_BLEND_ALPHA,
	Add      = LOVE_BLEND_ADD,
	Subtract = LOVE_BLEND_SUBTRACT,
	Multiply = LOVE_BLEND_MULTIPLY,
	Lighten  = LOVE_BLEND_LIGHTEN,
	Darken   = LOVE_BLEND_DARKEN,
	Screen   = LOVE_BLEND_SCREEN,
	Replace  = LOVE_BLEND_REPLACE,
	None     = LOVE_BLEND_NONE,
	Custom   = LOVE_BLEND_CUSTOM
};

enum class BlendAlphaMode : int32_t
{
	Default       = LOVE_BLEND_ALPHA_DEFAULT,
	Multiply      = LOVE_BLEND_ALPHA_MULTIPLY,
	Premultiplied = LOVE_BLEND_ALPHA_PREMULTIPLIED
};

enum class FilterMode : int32_t
{
	Default = LOVE_FILTER_DEFAULT,
	Linear  = LOVE_FILTER_LINEAR,
	Nearest = LOVE_FILTER_NEAREST
};

enum class SourceType : int32_t
{
	Default = LOVE_SOURCE_DEFAULT,
	Static  = LOVE_SOURCE_STATIC,
	Stream  = LOVE_SOURCE_STREAM,
	Queue   = LOVE_SOURCE_QUEUE
};

enum class FileMode : int32_t
{
	Closed = LOVE_FILE_CLOSED,
	Read   = LOVE_FILE_READ,
	Write  = LOVE_FILE_WRITE,
	Append = LOVE_FILE_APPEND
};

enum class MountPerms : int32_t
{
	Read      = LOVE_MOUNT_READ,
	ReadWrite = LOVE_MOUNT_READWRITE
};

enum class MessageBoxType : int32_t
{
	Error   = LOVE_MESSAGEBOX_ERROR,
	Warning = LOVE_MESSAGEBOX_WARNING,
	Info    = LOVE_MESSAGEBOX_INFO
};

enum class FullscreenType : int32_t
{
	Default   = LOVE_FULLSCREEN_DEFAULT,
	Exclusive = LOVE_FULLSCREEN_EXCLUSIVE,
	Desktop   = LOVE_FULLSCREEN_DESKTOP
};

enum class PixelFormat : int32_t
{
	Default = LOVE_PIXELFORMAT_DEFAULT,
	Unknown = LOVE_PIXELFORMAT_UNKNOWN,
	Normal  = LOVE_PIXELFORMAT_NORMAL,
	HDR     = LOVE_PIXELFORMAT_HDR,
	RGBA8   = LOVE_PIXELFORMAT_RGBA8,
	RGBA16F = LOVE_PIXELFORMAT_RGBA16F,
	RGBA32F = LOVE_PIXELFORMAT_RGBA32F
};

enum class Renderer : int32_t
{
	Default = LOVE_RENDERER_DEFAULT,
	OpenGL  = LOVE_RENDERER_OPENGL,
	Vulkan  = LOVE_RENDERER_VULKAN,
	Metal   = LOVE_RENDERER_METAL
};

enum class JoystickHat : int32_t
{
	Centered  = LOVE_HAT_CENTERED,
	Up        = LOVE_HAT_UP,
	Right     = LOVE_HAT_RIGHT,
	Down      = LOVE_HAT_DOWN,
	Left      = LOVE_HAT_LEFT,
	RightUp   = LOVE_HAT_RIGHTUP,
	RightDown = LOVE_HAT_RIGHTDOWN,
	LeftUp    = LOVE_HAT_LEFTUP,
	LeftDown  = LOVE_HAT_LEFTDOWN
};

enum class AlignMode : int32_t
{
	Left    = LOVE_ALIGN_LEFT,
	Center  = LOVE_ALIGN_CENTER,
	Right   = LOVE_ALIGN_RIGHT,
	Justify = LOVE_ALIGN_JUSTIFY
};

enum class LineStyle : int32_t
{
	Smooth = LOVE_LINE_SMOOTH,
	Rough  = LOVE_LINE_ROUGH
};

enum class LineJoin : int32_t
{
	Miter = LOVE_LINE_JOIN_MITER,
	None  = LOVE_LINE_JOIN_NONE,
	Bevel = LOVE_LINE_JOIN_BEVEL
};

enum class StackType : int32_t
{
	Transform = LOVE_STACK_TRANSFORM,
	All       = LOVE_STACK_ALL
};

enum class CompareMode : int32_t
{
	Less    = LOVE_COMPARE_LESS,
	LEqual  = LOVE_COMPARE_LEQUAL,
	Equal   = LOVE_COMPARE_EQUAL,
	GEqual  = LOVE_COMPARE_GEQUAL,
	Greater = LOVE_COMPARE_GREATER,
	NotEqual = LOVE_COMPARE_NOTEQUAL,
	Always  = LOVE_COMPARE_ALWAYS,
	Never   = LOVE_COMPARE_NEVER
};

enum class StencilAction : int32_t
{
	Keep          = LOVE_STENCIL_KEEP,
	Zero          = LOVE_STENCIL_ZERO,
	Replace       = LOVE_STENCIL_REPLACE,
	Increment     = LOVE_STENCIL_INCREMENT,
	Decrement     = LOVE_STENCIL_DECREMENT,
	IncrementWrap = LOVE_STENCIL_INCREMENT_WRAP,
	DecrementWrap = LOVE_STENCIL_DECREMENT_WRAP,
	Invert        = LOVE_STENCIL_INVERT
};

enum class SourceUnit : int32_t
{
	Seconds = LOVE_SOURCE_UNIT_SECONDS,
	Samples = LOVE_SOURCE_UNIT_SAMPLES
};

enum class FileType : int32_t
{
	File      = LOVE_FILETYPE_FILE,
	Directory = LOVE_FILETYPE_DIRECTORY,
	Symlink   = LOVE_FILETYPE_SYMLINK,
	Other     = LOVE_FILETYPE_OTHER
};

struct FileInfo
{
	int64_t size = -1;
	int64_t modtime = -1;
	FileType type = FileType::Other;
	bool readonly = false;
};

template <typename T>
class Ref
{
public:
	Ref() noexcept = default;
	explicit Ref(T *p) noexcept : p_(p) {}
	~Ref()
	{
		if (p_)
			love_release(p_);
	}

	Ref(const Ref &o) noexcept : p_(o.p_)
	{
		if (p_)
			love_retain(p_);
	}

	Ref &operator=(const Ref &o) noexcept
	{
		if (this != &o)
		{
			if (p_)
				love_release(p_);
			p_ = o.p_;
			if (p_)
				love_retain(p_);
		}
		return *this;
	}

	Ref(Ref &&o) noexcept : p_(o.p_)
	{
		o.p_ = nullptr;
	}

	Ref &operator=(Ref &&o) noexcept
	{
		if (this != &o)
		{
			if (p_)
				love_release(p_);
			p_ = o.p_;
			o.p_ = nullptr;
		}
		return *this;
	}

	T *raw() const noexcept { return p_; }
	explicit operator bool() const noexcept { return p_ != nullptr; }

protected:
	T *p_ = nullptr;
};

struct Quad : Ref<love_Quad>
{
	using Ref::Ref;

	void setViewport(float x, float y, float w, float h, float sw, float sh)
	{
		love_quad_set_viewport(p_, x, y, w, h, sw, sh);
	}
};

struct ImageData : Ref<love_ImageData>
{
	using Ref::Ref;

	Color getPixel(int32_t x, int32_t y) const
	{
		love_Color c = love_image_data_get_pixel(p_, x, y);
		return {c.r, c.g, c.b, c.a};
	}

	void setPixel(int32_t x, int32_t y, Color c)
	{
		love_image_data_set_pixel(p_, x, y, c);
	}
};

struct Texture : Ref<love_Texture>
{
	using Ref::Ref;

	int32_t getWidth() const
	{
		int32_t w = 0, h = 0;
		love_texture_get_dimensions(p_, &w, &h);
		return w;
	}

	int32_t getHeight() const
	{
		int32_t w = 0, h = 0;
		love_texture_get_dimensions(p_, &w, &h);
		return h;
	}

	Vector2 getPixelDimensions() const
	{
		int32_t w = 0, h = 0;
		love_texture_get_pixel_dimensions(p_, &w, &h);
		return {static_cast<float>(w), static_cast<float>(h)};
	}

	float getDPIScale() const { return love_texture_get_dpi_scale(p_); }
	bool isCanvas() const { return love_texture_is_canvas(p_) != 0; }

	void setFilter(FilterMode minF, FilterMode magF, float aniso = 1.0f)
	{
		love_texture_set_filter_enum(p_, static_cast<love_FilterMode>(minF), static_cast<love_FilterMode>(magF), aniso);
	}

	void setMipmapFilter(FilterMode filter, float sharpness = 0.0f)
	{
		love_texture_set_mipmap_filter_enum(p_, static_cast<love_FilterMode>(filter), sharpness);
	}

	void replacePixels(const ImageData &data, int32_t slice = 0, int32_t mipmap = 0, int32_t x = 0, int32_t y = 0, bool reloadMipmaps = true)
	{
		love_texture_replace_pixels(p_, data.raw(), slice, mipmap, x, y, reloadMipmaps ? 1 : 0);
	}
};

using Image  = Texture;
using Canvas = Texture;

struct Font : Ref<love_Font>
{
	using Ref::Ref;

	float getHeight() const { return love_font_get_height(p_); }
	float getWidth(std::string_view s) const { return love_font_get_width_n(p_, s.data(), s.size()); }
	int32_t getAscent() const { return love_font_get_ascent(p_); }
	int32_t getDescent() const { return love_font_get_descent(p_); }
	float getBaseline() const { return love_font_get_baseline(p_); }
	float getLineHeight() const { return love_font_get_line_height(p_); }
	void setLineHeight(float height) { love_font_set_line_height(p_, height); }
	float getDPIScale() const { return love_font_get_dpi_scale(p_); }
	bool hasGlyphs(std::string_view s) const { return love_font_has_glyphs(p_, std::string(s).c_str()) != 0; }
	float getKerning(std::string_view left, std::string_view right) const
	{
		return love_font_get_kerning(p_, std::string(left).c_str(), std::string(right).c_str());
	}
	float getWrap(std::string_view text, float wraplimit, std::vector<std::string> *outLines = nullptr) const
	{
		char **lines = nullptr;
		size_t count = 0;
		float w = love_font_get_wrap(p_, std::string(text).c_str(), wraplimit, outLines ? &lines : nullptr, outLines ? &count : nullptr);
		if (outLines && lines)
		{
			outLines->clear();
			outLines->reserve(count);
			for (size_t i = 0; i < count; ++i)
				outLines->emplace_back(lines[i] ? lines[i] : "");
			love_font_free_wrap(lines, count);
		}
		return w;
	}
	void setFilter(FilterMode minF, FilterMode magF, float aniso = 1.0f)
	{
		love_font_set_filter_enum(p_, static_cast<love_FilterMode>(minF), static_cast<love_FilterMode>(magF), aniso);
	}
	void getFilter(FilterMode &minF, FilterMode &magF, float &aniso) const
	{
		love_FilterMode cmin = LOVE_FILTER_DEFAULT, cmag = LOVE_FILTER_DEFAULT;
		love_font_get_filter_enum(p_, &cmin, &cmag, &aniso);
		minF = static_cast<FilterMode>(cmin);
		magF = static_cast<FilterMode>(cmag);
	}
	void setFallbacks(const std::vector<Font> &fallbacks)
	{
		std::vector<love_Font *> raw;
		raw.reserve(fallbacks.size());
		for (const auto &f : fallbacks)
			raw.push_back(f.raw());
		love_font_set_fallbacks(p_, raw.data(), raw.size());
	}
};

struct Shader : Ref<love_Shader>
{
	using Ref::Ref;

	void send(const char *name, float v) { love_shader_send_float(p_, name, v); }
	void send(const char *name, const float *v, size_t count) { love_shader_send_floats(p_, name, v, count); }
	void send(const char *name, int32_t v) { love_shader_send_int(p_, name, v); }
	void send(const char *name, const int32_t *v, size_t count) { love_shader_send_ints(p_, name, v, count); }
	void send(const char *name, uint32_t v) { love_shader_send_uint(p_, name, v); }
	void send(const char *name, const uint32_t *v, size_t count) { love_shader_send_uints(p_, name, v, count); }
	void send(const char *name, const Texture &t) { love_shader_send_texture(p_, name, t.raw()); }
	bool hasUniform(const char *name) const { return love_shader_has_uniform(p_, name) != 0; }
	std::string getWarnings() const
	{
		const char *w = love_shader_get_warnings(p_);
		return w ? std::string(w) : std::string();
	}
};

struct SpriteBatch : Ref<love_SpriteBatch>
{
	using Ref::Ref;

	uint32_t add(float x, float y, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		return love_sprite_batch_add(p_, x, y, r, sx, sy, ox, oy, kx, ky);
	}

	uint32_t add(const Quad &q, float x, float y, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		return love_sprite_batch_add_quad(p_, q.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
	}

	void set(uint32_t index, float x, float y, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		love_sprite_batch_set(p_, index, x, y, r, sx, sy, ox, oy, kx, ky);
	}

	void set(uint32_t index, const Quad &q, float x, float y, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		love_sprite_batch_set_quad(p_, index, q.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
	}

	void setColor(Color c) { love_sprite_batch_set_color(p_, c.r, c.g, c.b, c.a); }
	void flush() { love_sprite_batch_flush(p_); }
	void clear() { love_sprite_batch_clear(p_); }
	int32_t getCount() const { return love_sprite_batch_get_count(p_); }
	int32_t getBufferSize() const { return love_sprite_batch_get_buffer_size(p_); }
	void setTexture(const Texture &t) { love_sprite_batch_set_texture(p_, t.raw()); }
	Texture getTexture() const { return Texture(love_sprite_batch_get_texture(p_)); }
};

struct Source : Ref<love_Source>
{
	using Ref::Ref;

	bool play() { return love_source_play(p_) != 0; }
	void stop() { love_source_stop(p_); }
	void pause() { love_source_pause(p_); }
	void setVolume(float v) { love_source_set_volume(p_, v); }
	float getVolume() const { return love_source_get_volume(p_); }
	void setPitch(float pitch) { love_source_set_pitch(p_, pitch); }
	float getPitch() const { return love_source_get_pitch(p_); }
	void setLooping(bool l) { love_source_set_looping(p_, l ? 1 : 0); }
	bool isLooping() const { return love_source_is_looping(p_) != 0; }
	bool isPlaying() const { return love_source_is_playing(p_) != 0; }
	double tell(SourceUnit unit = SourceUnit::Seconds) const { return love_source_tell(p_, static_cast<love_SourceUnit>(unit)); }
	void seek(double offset, SourceUnit unit = SourceUnit::Seconds) { love_source_seek(p_, offset, static_cast<love_SourceUnit>(unit)); }
	double getDuration(SourceUnit unit = SourceUnit::Seconds) const { return love_source_get_duration(p_, static_cast<love_SourceUnit>(unit)); }
	Source clone() const { return Source(detail::check_ptr(love_source_clone(p_))); }
	void setPosition(float x, float y, float z) { love_source_set_position(p_, x, y, z); }
	void getPosition(float &x, float &y, float &z) const { love_source_get_position(p_, &x, &y, &z); }
	void setVelocity(float x, float y, float z) { love_source_set_velocity(p_, x, y, z); }
	void getVelocity(float &x, float &y, float &z) const { love_source_get_velocity(p_, &x, &y, &z); }
	void setRelative(bool rel) { love_source_set_relative(p_, rel ? 1 : 0); }
	bool isRelative() const { return love_source_is_relative(p_) != 0; }
};

struct File : Ref<love_File>
{
	using Ref::Ref;

	bool open(FileMode mode) { return love_file_open_enum(p_, static_cast<love_FileMode>(mode)) != 0; }
	void close() { love_file_close(p_); }
	bool isOpen() const { return love_file_is_open(p_) != 0; }
	bool isEOF() const { return love_file_is_eof(p_) != 0; }
	bool write(const void *data, size_t size) { return love_file_write(p_, data, size) != 0; }
	bool flush() { return love_file_flush(p_) != 0; }
	bool seek(int64_t pos) { return love_file_seek(p_, pos) != 0; }
	int64_t tell() const { return love_file_tell(p_); }
	FileMode getMode() const { return static_cast<FileMode>(love_file_get_mode(p_)); }
	int64_t getSize() const { return love_file_get_size(p_); }
	const char *getFilename() const { return love_file_get_filename(p_); }
};

struct FileData : Ref<love_FileData>
{
	using Ref::Ref;

	const void *getData() const { return love_file_data_get_data(p_); }
	size_t getSize() const { return love_file_data_get_size(p_); }
	const char *getFilename() const { return love_file_data_get_filename(p_); }
	const char *getExtension() const { return love_file_data_get_extension(p_); }
	const char *getName() const { return love_file_data_get_name(p_); }
	FileData clone() const { return FileData(detail::check_ptr(love_file_data_clone(p_))); }
};

struct WindowSettings
{
	int32_t width = 800;
	int32_t height = 600;
	int32_t x = 0;
	int32_t y = 0;
	int32_t minwidth = 1;
	int32_t minheight = 1;
	int32_t displayindex = 0;
	int32_t msaa = 0;
	double refreshrate = 0.0;
	VSync vsync = VSync::Default;
	FullscreenType fullscreentype = FullscreenType::Default;
	bool resizable = false;
	bool borderless = false;
	bool fullscreen = false;
	bool centered = true;
	bool usedpiscale = true;
	bool depth = false;
	bool stencil = true;
	bool useposition = false;

	love_WindowSettings to_c_settings() const noexcept
	{
		love_WindowSettings w{};
		w.width = width;
		w.height = height;
		w.x = x;
		w.y = y;
		w.minwidth = minwidth;
		w.minheight = minheight;
		w.displayindex = displayindex;
		w.msaa = msaa;
		w.refreshrate = refreshrate;
		w.vsync_mode = static_cast<int32_t>(vsync);
		w.fullscreentype = static_cast<int32_t>(fullscreentype);
		w.resizable = resizable ? 1 : 0;
		w.borderless = borderless ? 1 : 0;
		w.fullscreen = fullscreen ? 1 : 0;
		w.disable_centered = centered ? 0 : 1;
		w.disable_dpiscale = usedpiscale ? 0 : 1;
		w.depth = depth ? 1 : 0;
		w.disable_stencil = stencil ? 0 : 1;
		w.useposition = useposition ? 1 : 0;
		return w;
	}
};

struct Config
{
	const char *argv0 = nullptr;
	const char *title = "Untitled";
	const char *sourcePath = ".";
	const char *identity = nullptr;
	const char *iconPath = nullptr;
	uint32_t modulesMask = LOVE_MOD_MVP;
	Renderer renderers[4] = {};
	bool appendIdentity = false;
	bool fused = false;
	bool externalStorage = false;
	bool gammaCorrect = false;
	bool lowPowerGpu = false;
	bool trackpadTouch = false;
	bool disableAudioMixWithSystem = false;
	bool audioMic = false;
	WindowSettings window{};

	Config &setTitle(const char *t) { title = t; return *this; }
	Config &setSourcePath(const char *p) { sourcePath = p; return *this; }
	Config &setSize(int32_t w, int32_t h) { window.width = w; window.height = h; return *this; }

	love_Config to_c_config() const noexcept
	{
		love_Config c{};
		c.argv0 = argv0;
		c.title = title;
		c.source_path = sourcePath;
		c.identity = identity;
		c.icon_path = iconPath;
		c.modules_mask = modulesMask;
		for (int i = 0; i < 4; ++i)
			c.renderers[i] = static_cast<int32_t>(renderers[i]);
		c.append_identity = appendIdentity ? 1 : 0;
		c.fused = fused ? 1 : 0;
		c.external_storage = externalStorage ? 1 : 0;
		c.gamma_correct = gammaCorrect ? 1 : 0;
		c.low_power_gpu = lowPowerGpu ? 1 : 0;
		c.trackpad_touch = trackpadTouch ? 1 : 0;
		c.disable_audio_mix_with_system = disableAudioMixWithSystem ? 1 : 0;
		c.audio_mic = audioMic ? 1 : 0;
		c.window = window.to_c_settings();
		return c;
	}
};

namespace graphics
{
	inline Image newImage(std::string_view p)
	{
		return Image(detail::check_ptr(love_graphics_new_image(std::string(p).c_str())));
	}
	inline Image newImage(const ImageData &data, const love_ImageSettings *settings = nullptr)
	{
		return Image(detail::check_ptr(love_graphics_new_image_from_data(data.raw(), settings)));
	}
	inline Canvas newCanvas(int32_t w, int32_t h)
	{
		return Canvas(detail::check_ptr(love_graphics_new_canvas(w, h)));
	}
	inline Canvas newCanvas(int32_t w, int32_t h, const love_CanvasSettings &settings)
	{
		return Canvas(detail::check_ptr(love_graphics_new_canvas_ex(w, h, &settings)));
	}
	inline Quad newQuad(float x, float y, float w, float h, float sw, float sh)
	{
		return Quad(detail::check_ptr(love_graphics_new_quad(x, y, w, h, sw, sh)));
	}
	inline Font newFont(std::string_view p, float sz = 12.0f)
	{
		return Font(detail::check_ptr(love_graphics_new_font(std::string(p).c_str(), sz)));
	}
	inline Font newFont(float sz = 13.0f)
	{
		return Font(detail::check_ptr(love_graphics_new_default_font(sz)));
	}
	inline Font newImageFont(std::string_view p, std::string_view glyphs, int32_t extraspacing = 0, float dpiscale = 1.0f)
	{
		return Font(detail::check_ptr(love_graphics_new_image_font(std::string(p).c_str(), std::string(glyphs).c_str(), extraspacing, dpiscale)));
	}
	inline Shader newShader(const char *vs, const char *fs = nullptr)
	{
		return Shader(detail::check_ptr(love_graphics_new_shader(vs, fs)));
	}
	inline SpriteBatch newSpriteBatch(const Texture &t, int32_t max = 1000)
	{
		return SpriteBatch(detail::check_ptr(love_graphics_new_sprite_batch(t.raw(), max)));
	}
	inline ImageData readbackTexture(const Texture &t, int32_t slice = 0, int32_t mipmap = 0, const love_Rect *rect = nullptr)
	{
		return ImageData(detail::check_ptr(love_graphics_readback_texture(t.raw(), slice, mipmap, rect)));
	}

	inline void clear(Color c = {0.0f, 0.0f, 0.0f, 1.0f}) { love_graphics_clear_rgba(c.r, c.g, c.b, c.a); }
	inline void origin() { love_graphics_origin(); }
	inline void push() { love_graphics_push(); }
	inline void push(StackType stack) { love_graphics_push_ex(static_cast<love_StackType>(stack)); }
	inline void pop() { love_graphics_pop(); }
	inline void translate(float dx, float dy) { love_graphics_translate(dx, dy); }
	inline void rotate(float angle) { love_graphics_rotate(angle); }
	inline void scale(float sx, float sy) { love_graphics_scale(sx, sy); }
	inline void shear(float kx, float ky) { love_graphics_shear(kx, ky); }
	inline void setColor(float r, float g, float b, float a = 1.0f) { love_graphics_set_color(r, g, b, a); }
	inline void setColor(Color c) { love_graphics_set_color(c.r, c.g, c.b, c.a); }
	inline Color getColor() { love_Color c = love_graphics_get_color(); return {c.r, c.g, c.b, c.a}; }
	inline void setBackgroundColor(Color c) { love_graphics_set_background_color(c.r, c.g, c.b, c.a); }
	inline Color getBackgroundColor() { love_Color c = love_graphics_get_background_color(); return {c.r, c.g, c.b, c.a}; }
	inline void setColorMask(bool r, bool g, bool b, bool a)
	{
		love_graphics_set_color_mask(r ? 1 : 0, g ? 1 : 0, b ? 1 : 0, a ? 1 : 0);
	}
	inline void setStencilState(CompareMode compare, StencilAction action, int32_t value, uint32_t readMask = 0xFFFFFFFFu, uint32_t writeMask = 0xFFFFFFFFu)
	{
		love_graphics_set_stencil_state(static_cast<love_CompareMode>(compare), static_cast<love_StencilAction>(action), value, readMask, writeMask);
	}
	inline void setStencilState() { love_graphics_clear_stencil_state(); }
	inline void setDepthMode(CompareMode compare, bool write)
	{
		love_graphics_set_depth_mode(static_cast<love_CompareMode>(compare), write ? 1 : 0);
	}
	inline void setDepthMode() { love_graphics_clear_depth_mode(); }
	inline void setBlendMode(BlendMode m, BlendAlphaMode a = BlendAlphaMode::Multiply)
	{
		love_graphics_set_blend_mode_enum(static_cast<love_BlendMode>(m), static_cast<love_BlendAlphaMode>(a));
	}
	inline void setFont(const Font &f) { love_graphics_set_font(f.raw()); }
	inline Font getFont() { return Font(love_graphics_get_font()); }
	inline void setCanvas(const Canvas &c = {}) { love_graphics_set_canvas(c.raw()); }
	inline Canvas getCanvas() { return Canvas(love_graphics_get_canvas()); }
	inline void setShader(const Shader &s = {}) { love_graphics_set_shader(s.raw()); }
	inline Shader getShader() { return Shader(love_graphics_get_shader()); }
	inline void setScissor(int32_t x, int32_t y, int32_t w, int32_t h) { love_graphics_set_scissor(x, y, w, h); }
	inline void setScissor() { love_graphics_clear_scissor(); }
	inline void setLineWidth(float w) { love_graphics_set_line_width(w); }
	inline float getLineWidth() { return love_graphics_get_line_width(); }
	inline void setLineStyle(LineStyle s) { love_graphics_set_line_style(static_cast<love_LineStyle>(s)); }
	inline LineStyle getLineStyle() { return static_cast<LineStyle>(love_graphics_get_line_style()); }
	inline void setLineJoin(LineJoin j) { love_graphics_set_line_join(static_cast<love_LineJoin>(j)); }
	inline LineJoin getLineJoin() { return static_cast<LineJoin>(love_graphics_get_line_join()); }
	inline float getDPIScale() { return love_graphics_get_dpi_scale(); }
	inline void setDefaultFilter(FilterMode minF, FilterMode magF, float aniso = 1.0f)
	{
		love_graphics_set_default_filter_enum(static_cast<love_FilterMode>(minF), static_cast<love_FilterMode>(magF), aniso);
	}
	inline void rectangle(DrawMode m, float x, float y, float w, float h)
	{
		love_graphics_rectangle_enum(static_cast<love_DrawMode>(m), x, y, w, h);
	}
	inline void circle(DrawMode m, float x, float y, float r, int32_t seg = 0)
	{
		love_graphics_circle_enum(static_cast<love_DrawMode>(m), x, y, r, seg);
	}
	inline void ellipse(DrawMode m, float x, float y, float rx, float ry, int32_t seg = 0)
	{
		love_graphics_ellipse_enum(static_cast<love_DrawMode>(m), x, y, rx, ry, seg);
	}
	inline void arc(DrawMode m, ArcType at, float x, float y, float r, float a1, float a2, int32_t seg = 0)
	{
		love_graphics_arc_enum(static_cast<love_DrawMode>(m), static_cast<love_ArcType>(at), x, y, r, a1, a2, seg);
	}
	inline void line(const Vector2 *pts, size_t n) { love_graphics_line(pts, n); }
	inline void polygon(DrawMode m, const Vector2 *pts, size_t n)
	{
		love_graphics_polygon_enum(static_cast<love_DrawMode>(m), pts, n);
	}
	inline void draw(const Texture &t, float x = 0.0f, float y = 0.0f, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		love_graphics_draw_ex(t.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
	}
	inline void draw(const Texture &t, const Quad &q, float x = 0.0f, float y = 0.0f, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		love_graphics_draw_quad_ex(t.raw(), q.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
	}
	inline void draw(const SpriteBatch &b, float x = 0.0f, float y = 0.0f, float r = 0.0f, float sx = 1.0f, float sy = 1.0f, float ox = 0.0f, float oy = 0.0f, float kx = 0.0f, float ky = 0.0f)
	{
		love_graphics_draw_ex(b.raw(), x, y, r, sx, sy, ox, oy, kx, ky);
	}
	inline void print(std::string_view s, float x = 0.0f, float y = 0.0f)
	{
		love_graphics_print_n(s.data(), s.size(), x, y);
	}
	inline void printf(std::string_view s, float x, float y, float limit, AlignMode align = AlignMode::Left)
	{
		love_graphics_printf_n(s.data(), s.size(), x, y, limit, static_cast<love_AlignMode>(align));
	}
} // namespace graphics

namespace image
{
	inline ImageData newImageData(std::string_view p)
	{
		return ImageData(detail::check_ptr(love_image_new_image_data(std::string(p).c_str())));
	}
} // namespace image

namespace audio
{
	inline Source newSource(std::string_view p, SourceType t = SourceType::Stream)
	{
		return Source(detail::check_ptr(love_audio_new_source_enum(std::string(p).c_str(), static_cast<love_SourceType>(t))));
	}
	inline void stop() { love_audio_stop(); }
	inline void pause() { love_audio_pause(); }
	inline void setVolume(float vol) { love_audio_set_volume(vol); }
	inline float getVolume() { return love_audio_get_volume(); }
	inline void setPosition(float x, float y, float z) { love_audio_set_position(x, y, z); }
	inline void getPosition(float &x, float &y, float &z) { love_audio_get_position(&x, &y, &z); }
	inline void setVelocity(float x, float y, float z) { love_audio_set_velocity(x, y, z); }
	inline void getVelocity(float &x, float &y, float &z) { love_audio_get_velocity(&x, &y, &z); }
	inline int32_t getActiveSourceCount() { return love_audio_get_active_source_count(); }
} // namespace audio

namespace filesystem
{
	inline bool mount(std::string_view a, std::string_view mp, MountPerms p = MountPerms::Read, bool append = false)
	{
		return love_filesystem_mount_enum(std::string(a).c_str(), std::string(mp).c_str(), static_cast<love_MountPermissions>(p), append ? 1 : 0) != 0;
	}
	inline bool unmount(std::string_view a)
	{
		return love_filesystem_unmount(std::string(a).c_str()) != 0;
	}
	inline File newFile(std::string_view p, FileMode m = FileMode::Closed)
	{
		return File(detail::check_ptr(love_filesystem_new_file_enum(std::string(p).c_str(), static_cast<love_FileMode>(m))));
	}
	inline FileData newFileData(const void *data, size_t size, std::string_view filename)
	{
		return FileData(detail::check_ptr(love_filesystem_new_file_data(data, size, std::string(filename).c_str())));
	}
	inline bool write(std::string_view p, const void *data, size_t size)
	{
		return love_filesystem_write(std::string(p).c_str(), data, size) != 0;
	}
	inline bool append(std::string_view p, const void *data, size_t size)
	{
		return love_filesystem_append(std::string(p).c_str(), data, size) != 0;
	}
	inline bool createDirectory(std::string_view dir)
	{
		return love_filesystem_create_directory(std::string(dir).c_str()) != 0;
	}
	inline bool remove(std::string_view p)
	{
		return love_filesystem_remove(std::string(p).c_str()) != 0;
	}
	inline bool getInfo(std::string_view p, FileInfo &outInfo)
	{
		love_FileInfo ci{};
		if (!love_filesystem_get_info(std::string(p).c_str(), &ci))
			return false;
		outInfo.size = ci.size;
		outInfo.modtime = ci.modtime;
		outInfo.type = static_cast<FileType>(ci.type);
		outInfo.readonly = ci.readonly != 0;
		return true;
	}
	inline bool exists(std::string_view p)
	{
		return love_filesystem_exists(std::string(p).c_str()) != 0;
	}
	inline std::vector<std::string> getDirectoryItems(std::string_view dir)
	{
		char **items = nullptr;
		size_t count = 0;
		std::vector<std::string> result;
		if (love_filesystem_get_directory_items(std::string(dir).c_str(), &items, &count) && items)
		{
			result.reserve(count);
			for (size_t i = 0; i < count; ++i)
				result.emplace_back(items[i] ? items[i] : "");
			love_filesystem_free_directory_items(items, count);
		}
		return result;
	}
} // namespace filesystem

namespace event
{
	inline void quit(int32_t code = 0, bool restart = false) { love_event_quit(code, restart ? 1 : 0); }
} // namespace event

namespace window
{
	inline bool setMode(int32_t w, int32_t h, const WindowSettings *s = nullptr)
	{
		if (!s)
			return love_window_set_mode(w, h, nullptr) != 0;
		love_WindowSettings ws = s->to_c_settings();
		return love_window_set_mode(w, h, &ws) != 0;
	}
	inline void setTitle(std::string_view t) { love_window_set_title(std::string(t).c_str()); }
	inline Vector2 getSize() { int32_t w = 0, h = 0; love_window_get_size(&w, &h); return {static_cast<float>(w), static_cast<float>(h)}; }
	inline float getDPIScale() { return love_window_get_dpi_scale(); }
	inline int32_t getDisplayCount() { return love_window_get_display_count(); }
	inline bool setIcon(const ImageData &ic) { return love_window_set_icon(ic.raw()) != 0; }
} // namespace window

namespace keyboard
{
	inline bool isDown(Key k) { return love_keyboard_is_down_enum(static_cast<love_Key>(k)) != 0; }
	inline bool isDown(std::string_view k) { return love_keyboard_is_down_str(std::string(k).c_str()) != 0; }
} // namespace keyboard

namespace mouse
{
	inline Vector2 getPosition() { double x = 0.0, y = 0.0; love_mouse_get_position(&x, &y); return {static_cast<float>(x), static_cast<float>(y)}; }
	inline bool isDown(int button) { return love_mouse_is_down(button) != 0; }
} // namespace mouse

namespace timer
{
	inline double step() { return love_timer_step(); }
	inline double getDelta() { return love_timer_get_delta(); }
	inline double getAverageDelta() { return love_timer_get_average_delta(); }
	inline int32_t getFPS() { return love_timer_get_fps(); }
	inline double getTime() { return love_timer_get_time(); }
	inline void sleep(double s) { love_timer_sleep(s); }
} // namespace timer

namespace math   {}
namespace font   {}
namespace sound  {}
namespace system {}

class Game
{
public:
	virtual ~Game() = default;
	virtual void load(const std::vector<std::string> &args, bool restarted = false) { (void)args; (void)restarted; }
	virtual void update(double dt) { (void)dt; }
	virtual void draw() {}
	virtual bool quit() { return false; }
	virtual void keypressed(Key k, Scancode sc, bool isRepeat) { (void)k; (void)sc; (void)isRepeat; }
	virtual void keyreleased(Key k, Scancode sc) { (void)k; (void)sc; }
	virtual void textinput(std::string_view text) { (void)text; }
	virtual void textedited(std::string_view text, int32_t start, int32_t length) { (void)text; (void)start; (void)length; }
	virtual void mousepressed(double x, double y, int button, bool istouch, int presses) { (void)x; (void)y; (void)button; (void)istouch; (void)presses; }
	virtual void mousereleased(double x, double y, int button, bool istouch, int presses) { (void)x; (void)y; (void)button; (void)istouch; (void)presses; }
	virtual void mousemoved(double x, double y, double dx, double dy, bool istouch) { (void)x; (void)y; (void)dx; (void)dy; (void)istouch; }
	virtual void wheelmoved(double x, double y) { (void)x; (void)y; }
	virtual void mousefocus(bool focus) { (void)focus; }
	virtual void focus(bool focus) { (void)focus; }
	virtual void visible(bool visible) { (void)visible; }
	virtual void exposed() {}
	virtual void occluded() {}
	virtual void resize(int w, int h) { (void)w; (void)h; }
	virtual void filedropped(File file, double x, double y) { (void)file; (void)x; (void)y; }
	virtual void directorydropped(std::string_view dir, double x, double y) { (void)dir; (void)x; (void)y; }
	virtual void dropbegan() {}
	virtual void dropmoved(double x, double y) { (void)x; (void)y; }
	virtual void dropcompleted(double x, double y) { (void)x; (void)y; }
	virtual void lowmemory() {}
	virtual void localechanged() {}
	virtual void themechanged() {}
	virtual void audiodisconnected() {}
	virtual void displayrotated(int display, int orientation) { (void)display; (void)orientation; }
	virtual void touchpressed(int64_t id, double x, double y, double dx, double dy, double p) { (void)id; (void)x; (void)y; (void)dx; (void)dy; (void)p; }
	virtual void touchreleased(int64_t id, double x, double y, double dx, double dy, double p) { (void)id; (void)x; (void)y; (void)dx; (void)dy; (void)p; }
	virtual void touchmoved(int64_t id, double x, double y, double dx, double dy, double p) { (void)id; (void)x; (void)y; (void)dx; (void)dy; (void)p; }
	/* joystick/gamepad id values are opaque integers until device-query APIs ship in M5B. */
	virtual void joystickadded(int id) { (void)id; }
	virtual void joystickremoved(int id) { (void)id; }
	virtual void joystickpressed(int id, int button) { (void)id; (void)button; }
	virtual void joystickreleased(int id, int button) { (void)id; (void)button; }
	virtual void joystickaxis(int id, int axis, float value) { (void)id; (void)axis; (void)value; }
	virtual void joystickhat(int id, int hat, JoystickHat dir) { (void)id; (void)hat; (void)dir; }
	virtual void gamepadpressed(int id, int button) { (void)id; (void)button; }
	virtual void gamepadreleased(int id, int button) { (void)id; (void)button; }
	virtual void gamepadaxis(int id, int axis, float value) { (void)id; (void)axis; (void)value; }
	virtual void sensorupdated(int sensorType, float x, float y, float z) { (void)sensorType; (void)x; (void)y; (void)z; }
	virtual void threaderror(const char *err) { (void)err; }
	virtual void errorhandler(const char *msg) { std::fprintf(stderr, "Error: %s\n", msg ? msg : ""); }
};

template <typename GameT>
int run(int argc, char **argv, const Config &cfg = {})
{
	std::vector<std::string> args;
	for (int i = 1; i < argc; ++i)
		args.emplace_back(argv[i]);

	int exit_code = 0;
	bool restart = false;
	bool was_restarted = false;

	do
	{
		restart = false;
		love_Config c = cfg.to_c_config();
		if (!c.argv0 && argc > 0 && argv)
			c.argv0 = argv[0];

		if (!love_init(&c))
		{
			const char *err = love_get_error();
			std::fprintf(stderr, "Init error: %s\n", err ? err : "unknown error");
			return 1;
		}

		try
		{
			GameT game;
			struct ModalState
			{
				GameT *game;
				std::exception_ptr err;
			} modal{ &game, nullptr };

			try
			{
				game.load(args, was_restarted);
				was_restarted = false;
				love_timer_step();

				love_event_set_modal_draw([](void *ud)
				{
					auto *ms = static_cast<ModalState *>(ud);
					try
					{
						ms->game->update(love_timer_step());
						if (love_graphics_is_active())
						{
							love_graphics_origin();
							love_graphics_clear();
							ms->game->draw();
							love_graphics_present();
						}
					}
					catch (...)
					{
						ms->err = std::current_exception();
						love_event_quit(1, 0);
					}
				}, &modal);

				bool running = true;
				while (running)
				{
					love_event_pump();
					if (modal.err)
						std::rethrow_exception(modal.err);

					for (love_Event e; love_event_poll(&e); )
					{
						switch (e.type)
						{
						case LOVE_EVENT_QUIT:
							if (!game.quit())
							{
								exit_code = e.data.quit.exit_code;
								restart = e.data.quit.is_restart != 0;
								running = false;
							}
							break;
						case LOVE_EVENT_KEY_PRESSED:
							game.keypressed(static_cast<Key>(e.data.key.key), static_cast<Scancode>(e.data.key.scancode), e.data.key.is_repeat != 0);
							break;
						case LOVE_EVENT_KEY_RELEASED:
							game.keyreleased(static_cast<Key>(e.data.key.key), static_cast<Scancode>(e.data.key.scancode));
							break;
						case LOVE_EVENT_TEXT_INPUT:
							{
								size_t n = 0;
								const char *s = love_event_get_string(&n);
								game.textinput({s, n});
							}
							break;
						case LOVE_EVENT_TEXT_EDITED:
							{
								size_t n = 0;
								const char *s = love_event_get_string(&n);
								game.textedited({s, n}, e.data.text.start, e.data.text.length);
							}
							break;
						case LOVE_EVENT_MOUSE_PRESSED:
							game.mousepressed(e.data.mouse.x, e.data.mouse.y, e.data.mouse.button, e.data.mouse.is_touch != 0, e.data.mouse.clicks);
							break;
						case LOVE_EVENT_MOUSE_RELEASED:
							game.mousereleased(e.data.mouse.x, e.data.mouse.y, e.data.mouse.button, e.data.mouse.is_touch != 0, e.data.mouse.clicks);
							break;
						case LOVE_EVENT_MOUSE_MOVED:
							game.mousemoved(e.data.mouse.x, e.data.mouse.y, e.data.mouse.dx, e.data.mouse.dy, e.data.mouse.is_touch != 0);
							break;
						case LOVE_EVENT_WHEEL_MOVED:
							game.wheelmoved(e.data.mouse.dx, e.data.mouse.dy);
							break;
						case LOVE_EVENT_MOUSE_FOCUS:
							game.mousefocus(e.data.flag.state != 0);
							break;
						case LOVE_EVENT_WINDOW_FOCUS:
							game.focus(e.data.flag.state != 0);
							break;
						case LOVE_EVENT_WINDOW_VISIBLE:
							game.visible(e.data.flag.state != 0);
							break;
						case LOVE_EVENT_WINDOW_EXPOSED:
							game.exposed();
							break;
						case LOVE_EVENT_WINDOW_OCCLUDED:
							game.occluded();
							break;
						case LOVE_EVENT_WINDOW_RESIZED:
							game.resize(e.data.window.width, e.data.window.height);
							break;
						case LOVE_EVENT_DISPLAY_ROTATED:
							game.displayrotated(e.data.window.display_index, e.data.window.orientation);
							break;
						case LOVE_EVENT_FILE_DROPPED:
							game.filedropped(File(e.data.drop.file), e.data.drop.x, e.data.drop.y);
							break;
						case LOVE_EVENT_DIRECTORY_DROPPED:
							{
								size_t n = 0;
								const char *s = love_event_get_string(&n);
								game.directorydropped({s, n}, e.data.drop.x, e.data.drop.y);
							}
							break;
						case LOVE_EVENT_DROP_BEGAN:
							game.dropbegan();
							break;
						case LOVE_EVENT_DROP_MOVED:
							game.dropmoved(e.data.drop.x, e.data.drop.y);
							break;
						case LOVE_EVENT_DROP_COMPLETED:
							game.dropcompleted(e.data.drop.x, e.data.drop.y);
							break;
						case LOVE_EVENT_LOW_MEMORY:
							game.lowmemory();
							break;
						case LOVE_EVENT_LOCALE_CHANGED:
							game.localechanged();
							break;
						case LOVE_EVENT_THEME_CHANGED:
							game.themechanged();
							break;
						case LOVE_EVENT_AUDIO_DISCONNECTED:
							game.audiodisconnected();
							break;
						case LOVE_EVENT_TOUCH_PRESSED:
							game.touchpressed(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure);
							break;
						case LOVE_EVENT_TOUCH_RELEASED:
							game.touchreleased(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure);
							break;
						case LOVE_EVENT_TOUCH_MOVED:
							game.touchmoved(e.data.touch.id, e.data.touch.x, e.data.touch.y, e.data.touch.dx, e.data.touch.dy, e.data.touch.pressure);
							break;
						case LOVE_EVENT_JOYSTICK_ADDED:
							game.joystickadded(e.data.joystick.joystick_id);
							break;
						case LOVE_EVENT_JOYSTICK_REMOVED:
							game.joystickremoved(e.data.joystick.joystick_id);
							break;
						case LOVE_EVENT_JOYSTICK_PRESSED:
							game.joystickpressed(e.data.joystick.joystick_id, e.data.joystick.button_or_axis);
							break;
						case LOVE_EVENT_JOYSTICK_RELEASED:
							game.joystickreleased(e.data.joystick.joystick_id, e.data.joystick.button_or_axis);
							break;
						case LOVE_EVENT_JOYSTICK_AXIS:
							game.joystickaxis(e.data.joystick.joystick_id, e.data.joystick.button_or_axis, e.data.joystick.value);
							break;
						case LOVE_EVENT_JOYSTICK_HAT:
							game.joystickhat(e.data.joystick.joystick_id, e.data.joystick.hat, static_cast<JoystickHat>(e.data.joystick.button_or_axis));
							break;
						case LOVE_EVENT_GAMEPAD_PRESSED:
							game.gamepadpressed(e.data.joystick.joystick_id, e.data.joystick.button_or_axis);
							break;
						case LOVE_EVENT_GAMEPAD_RELEASED:
							game.gamepadreleased(e.data.joystick.joystick_id, e.data.joystick.button_or_axis);
							break;
						case LOVE_EVENT_GAMEPAD_AXIS:
							game.gamepadaxis(e.data.joystick.joystick_id, e.data.joystick.button_or_axis, e.data.joystick.value);
							break;
						case LOVE_EVENT_SENSOR_UPDATED:
							game.sensorupdated(e.data.sensor.sensor_type, e.data.sensor.x, e.data.sensor.y, e.data.sensor.z);
							break;
						default:
							break;
						}
					}

					game.update(love_timer_step());
					if (love_graphics_is_active())
					{
						love_graphics_origin();
						love_graphics_clear();
						game.draw();
						love_graphics_present();
					}
					love_timer_sleep(0.001);
				}
			}
			catch (const std::exception &e)
			{
				game.errorhandler(e.what());
				exit_code = 1;
			}
			catch (...)
			{
				game.errorhandler("Unknown non-std exception");
				exit_code = 1;
			}

			love_event_set_modal_draw(nullptr, nullptr);
			/* game destroyed here, BEFORE love_quit() */
		}
		catch (const std::exception &e)
		{
			std::fprintf(stderr, "Fatal error: %s\n", e.what());
			exit_code = 1;
		}
		catch (...)
		{
			std::fprintf(stderr, "Unknown fatal exception\n");
			exit_code = 1;
		}

		love_quit();
		was_restarted = restart;
	}
	while (restart);

	return exit_code;
}

template <typename GameT>
int run(const Config &cfg = {})
{
	return run<GameT>(0, nullptr, cfg);
}

} // namespace love

#endif /* LOVE_HPP */
