#include <love/love.hpp>

#include <cstdlib>
#include <string>
#include <vector>

class ExampleGame final : public love::Game
{
public:
	void load(const std::vector<std::string> &args, bool restarted) override
	{
		(void)restarted;

		for (const auto &arg : args)
		{
			if (arg == "--smoke")
				max_frames_ = 2;
		}

		if (const char *env = std::getenv("LOVE_TEST_FRAMES"))
		{
			if (env[0] != '\0')
			{
				long val = std::strtol(env, nullptr, 10);
				if (val > 0)
					max_frames_ = static_cast<int>(val);
			}
		}

		love::window::setTitle("love-cpp C++20 Game Example");

		canvas_ = love::graphics::newCanvas(64, 64);
		quad_ = love::graphics::newQuad(0.0f, 0.0f, 32.0f, 32.0f, 64.0f, 64.0f);

		love::graphics::setCanvas(canvas_);
		love::graphics::clear({0.15f, 0.20f, 0.30f, 1.0f});
		love::graphics::setColor(0.84f, 0.34f, 0.59f, 1.0f);
		love::graphics::rectangle(love::DrawMode::Fill, 0.0f, 0.0f, 32.0f, 32.0f);
		love::graphics::setColor(0.33f, 0.66f, 0.86f, 1.0f);
		love::graphics::rectangle(love::DrawMode::Fill, 32.0f, 32.0f, 32.0f, 32.0f);
		love::graphics::setColor(1.0f, 1.0f, 1.0f, 1.0f);
		love::graphics::setCanvas();
	}

	void update(double dt) override
	{
		angle_ += static_cast<float>(dt);
		frames_++;
		if (!quit_sent_ && max_frames_ > 0 && frames_ >= max_frames_)
		{
			quit_sent_ = true;
			love::event::quit(0, false);
		}
	}

	void draw() override
	{
		love::graphics::clear({0.08f, 0.09f, 0.12f, 1.0f});
		love::graphics::setColor(1.0f, 1.0f, 1.0f, 1.0f);
		love::graphics::draw(canvas_, quad_, 400.0f, 300.0f, angle_, 3.0f, 3.0f, 16.0f, 16.0f);
		love::graphics::setColor(0.33f, 0.66f, 0.86f, 1.0f);
		love::graphics::rectangle(love::DrawMode::Line, 120.0f, 120.0f, 560.0f, 360.0f);
	}

	void keypressed(love::Key key, love::Scancode sc, bool isRepeat) override
	{
		(void)sc;
		(void)isRepeat;
		if (key == love::Key::Escape)
			love::event::quit(0, false);
	}

private:
	love::Canvas canvas_;
	love::Quad quad_;
	float angle_ = 0.0f;
	int frames_ = 0;
	int max_frames_ = 0;
	bool quit_sent_ = false;
};

int main(int argc, char **argv)
{
	love::Config cfg;
	cfg.identity = "cpp_game";
	cfg.title = "love-cpp C++20 Game Example";
	cfg.window.width = 800;
	cfg.window.height = 600;
	cfg.window.vsync = love::VSync::On;
	return love::run<ExampleGame>(argc, argv, cfg);
}
