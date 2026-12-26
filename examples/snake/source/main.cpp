#include "main.hpp"


class timer_class
{
public:
	timer_class() noexcept : _current(engine::clock()), _delta(0), _elapsed(0)
	{
	}
public:
	timer_class& update() noexcept
	{
		const auto temp = this->_current;
		this->_current = engine::clock();
		this->_elapsed += this->_delta = this->_current - temp;
		return *this;
	}

	timer_class& reset() noexcept
	{
		this->_elapsed = 0;
		return *this;
	}
public:
	float current() const noexcept
	{
		return this->_current;
	}

	float delta() const noexcept
	{
		return this->_delta;
	}

	float elapsed() noexcept
	{
		return this->_elapsed;
	}
private:
	float _current, _delta, _elapsed;
};


class snake_class
{
public:
	enum direction
	{
		direction_up,
		direction_down,
		direction_left,
		direction_right,
	};

	using point = std::pair<int, int>;
	using point_list = std::list<point>;

	static constexpr auto GRID_SIZE_X = 24, GRID_SIZE_Y = 16, GRID_TOTAL_SIZE = GRID_SIZE_X * GRID_SIZE_Y;
	static constexpr auto START_SPEED = 2.0f;
	static constexpr auto START_LENGTH = 5;
	static constexpr auto START_DIRECTION = direction::direction_right;
	static constexpr auto START_POSITION = point(GRID_SIZE_X / 2, GRID_SIZE_Y / 2);
public:
	bool handle()
	{
		if (this->_snake.empty())
		{
			return this->_move();
		}
		else
		{
			if (this->_pause)
			{
				this->_timer.reset();
			}
			else
			{
				if (this->_timer.update().elapsed() >= (1.0f / START_SPEED))
				{
					this->_timer.reset();
					return this->_move();
				}
			}
		}
		return false;
	}

	size_t get_score() const noexcept
	{
		return std::clamp<size_t>(this->_snake.size(), START_LENGTH, GRID_TOTAL_SIZE) - START_LENGTH;
	}

	const point_list& get_snake() const noexcept
	{
		return this->_snake;
	}

	const point& get_food() const noexcept
	{
		return this->_food;
	}

	void set_direction(direction value) noexcept
	{
		if (this->_pause == false && this->_new_direction == this->_direction)
		{
			if ((value == direction::direction_up && this->_new_direction != direction::direction_down) ||
				(value == direction::direction_down && this->_new_direction != direction::direction_up) ||
				(value == direction::direction_left && this->_new_direction != direction::direction_right) ||
				(value == direction::direction_right && this->_new_direction != direction::direction_left))
			{
				this->_new_direction = value;
			}
		}
	}

	void set_pause(bool value) noexcept
	{
		this->_pause = value;
	}

	bool get_pause() const noexcept
	{
		return this->_pause;
	}
private:
	bool _set_food()
	{
		if (this->_snake.size() < GRID_TOTAL_SIZE)
		{
			std::random_device device;
			std::mt19937 gen(device());
			std::uniform_int_distribution eat_x(0, GRID_SIZE_X - 1), eat_y(0, GRID_SIZE_Y - 1);

			do
			{
				this->_food = point(eat_x(gen), eat_y(gen));
			} while (_contain_element(this->_food));

			return false;
		}
		this->_snake.clear();
		return true;
	}

	point _get_vector() noexcept
	{
		if (this->_direction != this->_new_direction)
		{
			this->_direction = this->_new_direction;
		}

		switch (this->_direction)
		{
			case direction::direction_up: return point(0, -1);
			case direction::direction_down: return point(0, +1);
			case direction::direction_left: return point(-1, 0);
			case direction::direction_right: return point(+1, 0);
		}
		return point(0, 0);
	}

	bool _contain_element(const point& element)
	{
		return std::find(this->_snake.begin(), this->_snake.end(), element) != this->_snake.end();
	}

	bool _move()
	{
		if (this->_snake.empty())
		{
			this->_pause = false;
			this->_direction = this->_new_direction = START_DIRECTION;
			this->_timer.reset();
			this->_snake.push_back(START_POSITION);
			while (this->_snake.size() != START_LENGTH)
			{
				if (this->_move())
				{
					return true;
				}
			}
			return this->_set_food();
		}
		else
		{
			const auto vector = this->_get_vector();
			const auto last = this->_snake.back();
			auto new_element = point(last.first + vector.first, last.second + vector.second);

			if (new_element.first < 0) new_element.first = GRID_SIZE_X - 1;
			if (new_element.second < 0) new_element.second = GRID_SIZE_Y - 1;
			if (new_element.first >= GRID_SIZE_X) new_element.first = 0;
			if (new_element.second >= GRID_SIZE_Y) new_element.second = 0;

			if (this->_snake.size() >= START_LENGTH && new_element != this->_food)
			{
				this->_snake.pop_front();
			}

			if (new_element.first < 0 || new_element.second < 0 || new_element.first >= GRID_SIZE_X || new_element.second >= GRID_SIZE_Y || this->_contain_element(new_element))
			{
				this->_snake.clear();
				return true;
			}

			this->_snake.push_back(new_element);
			if (new_element == this->_food)
			{
				return this->_set_food();
			}
		}
		return false;
	}
private:
	bool _pause;
	timer_class _timer;
	direction _direction, _new_direction;
	point_list _snake;
	point _food;
};


class main_application : public engine::application
{
private:
	static constexpr auto GRID_ELEMENT_SIZE = 20.0f, GRID_ELEMENT_SPACE = 1.0f, GRID_BORDER_SIZE = 1.0f;
private:
	Microsoft::WRL::ComPtr<ID2D1Factory> _factory;
	Microsoft::WRL::ComPtr<IDWriteFactory> _write_factory;
	Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> _render_target;

	Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> _text_brush;
	Microsoft::WRL::ComPtr<IDWriteTextFormat> _text_format;
private:
	//snake_class _snake;
private:
	static D2D1_RECT_F padding(const D2D1_RECT_F& rect, const D2D1_RECT_F& values) noexcept
	{
		return D2D1::RectF(
			rect.left + values.left,
			rect.top + values.top,
			rect.right - values.right,
			rect.bottom - values.bottom
		);
	}

	void draw_rect(const D2D1_RECT_F& rect, const Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& brush, float stroke = 0.0f) const noexcept
	{
		if (stroke > 0.0f)
		{
			const auto border = stroke / 2.0f;
			const auto new_rect = padding(rect, D2D1::RectF(border, border, border, border));
			this->_render_target->DrawRectangle(new_rect, brush.Get(), stroke);
		}
		else
		{
			this->_render_target->FillRectangle(rect, brush.Get());
		}
	}

	void draw_text(const std::wstring& string, const D2D1_RECT_F& rect, const Microsoft::WRL::ComPtr<IDWriteTextFormat>& format, const Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>& brush) const noexcept
	{
		const auto new_rect = D2D1::RectF(rect.left, rect.top, rect.left + rect.right, rect.top + rect.bottom);
		this->_render_target->DrawTextW(string.data(), (UINT32)string.size(), format.Get(), new_rect, brush.Get());
	}

	std::optional<LRESULT> handler(const engine::application::event& event) override
	{
		switch (event.type())
		{
			case WM_CREATE:
			{
				engine::error::throw_error(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, this->_factory.GetAddressOf()));
				engine::error::throw_error(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(this->_write_factory.GetAddressOf())));
				engine::error::throw_error(this->_factory->CreateHwndRenderTarget(D2D1::RenderTargetProperties(), D2D1::HwndRenderTargetProperties(event.window().hwnd()), this->_render_target.GetAddressOf()));

				engine::error::throw_error(this->_render_target->CreateSolidColorBrush(D2D1::ColorF(0x003000), this->_text_brush.GetAddressOf()));
				engine::error::throw_error(this->_write_factory->CreateTextFormat(L"Arial", nullptr, DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 24.0f, L"", this->_text_format.GetAddressOf()));
				engine::error::throw_error(this->_text_format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER));
				engine::error::throw_error(this->_text_format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER));
				return 0;
			}

			case WM_SIZE:
			{
				if (this->_render_target)
				{
					engine::error::throw_error(this->_render_target->Resize(D2D1::SizeU(GET_X_LPARAM(event.lparam()), GET_Y_LPARAM(event.lparam()))));
					SendMessage(event.window().hwnd(), WM_PAINT, 0, 0);
				}
				break;
			}

			case WM_ERASEBKGND:
			{
				return true;
			}

			case WM_PAINT:
			{
				this->_render_target->BeginDraw();
				this->_render_target->Clear(D2D1::ColorF(0x00AF00));

				// this->_snake.handle();

				const auto window_size = this->_render_target->GetSize();
				const auto window_rect = padding(D2D1::RectF(0, 0, window_size.width, window_size.height), { 5, 5, 5, 5 });
				const auto header_rect = D2D1::RectF(window_rect.left, window_rect.top, window_rect.right, window_rect.top + 48);
				const auto canvas_rect = D2D1::RectF(window_rect.left, window_rect.top + 48, window_rect.right, window_rect.bottom);
				const auto text_score_rect = D2D1::RectF(header_rect.left, header_rect.top, header_rect.left + ((header_rect.right - header_rect.left) / 2), header_rect.bottom);
				const auto text_pause_rect = D2D1::RectF(text_score_rect.right, header_rect.top, header_rect.right, header_rect.bottom);
				const auto grid_rect = padding(canvas_rect, { GRID_BORDER_SIZE, GRID_BORDER_SIZE, GRID_BORDER_SIZE, GRID_BORDER_SIZE });

				this->draw_rect(text_score_rect, this->_text_brush, GRID_ELEMENT_SPACE);
				this->draw_rect(text_pause_rect, this->_text_brush, GRID_ELEMENT_SPACE);
				this->draw_rect(canvas_rect, this->_text_brush, GRID_ELEMENT_SPACE);

				for (size_t x = 0; x != 20; ++x)
				{
					for (size_t y = 0; y != 15; ++y)
					{
						const auto rect = padding(D2D1::RectF(
							grid_rect.left + x * GRID_ELEMENT_SIZE,
							grid_rect.top + y * GRID_ELEMENT_SIZE,
							grid_rect.left + (1 + x) * GRID_ELEMENT_SIZE,
							grid_rect.top + (1 + y) * GRID_ELEMENT_SIZE
						), { GRID_ELEMENT_SPACE, GRID_ELEMENT_SPACE, GRID_ELEMENT_SPACE, GRID_ELEMENT_SPACE });
						this->draw_rect(rect, this->_text_brush);
					}
				}


				// this->draw_rect(D2D1::RectF(grid_render_area.left + (this->_snake.get_food().first * GRID_ELEMENT_TOTAL_SIZE), grid_render_area.top + (this->_snake.get_food().second * GRID_ELEMENT_TOTAL_SIZE), GRID_ELEMENT_SIZE, GRID_ELEMENT_SIZE), this->_text_brush, GRID_ELEMENT_SPACE);
				// for (const auto& element : this->_snake.get_snake())
				// {
				// 	this->draw_rect(D2D1::RectF(grid_render_area.left + (element.first * GRID_ELEMENT_TOTAL_SIZE), grid_render_area.top + (element.second * GRID_ELEMENT_TOTAL_SIZE), GRID_ELEMENT_SIZE, GRID_ELEMENT_SIZE), this->_text_brush);
				// }

				// this->draw_rect(grid_area, this->_text_brush, GRID_ELEMENT_SPACE);
				// this->draw_text(std::format(L"SCORE: {}", this->_snake.get_score()), text_score_area, this->_text_format, this->_text_brush);
				// if (this->_snake.get_pause())
				// {
				// 	this->draw_text(L"PAUSE", text_pause_area, this->_text_format, this->_text_brush);
				// }

				engine::error::throw_error(this->_render_target->EndDraw());
				return 0;
			}

			// case WM_KEYDOWN:
			// {
			// 	switch (event.wparam())
			// 	{
			// 		case 0x57:
			// 		case VK_UP:
			// 		{
			// 			this->_snake.set_direction(snake_class::direction::direction_up);
			// 			break;
			// 		}

			// 		case 0x53:
			// 		case VK_DOWN:
			// 		{
			// 			this->_snake.set_direction(snake_class::direction::direction_down);
			// 			break;
			// 		}

			// 		case 0x41:
			// 		case VK_LEFT:
			// 		{
			// 			this->_snake.set_direction(snake_class::direction::direction_left);
			// 			break;
			// 		}

			// 		case 0x44:
			// 		case VK_RIGHT:
			// 		{
			// 			this->_snake.set_direction(snake_class::direction::direction_right);
			// 			break;
			// 		}

			// 		case 0x50:
			// 		case VK_ESCAPE:
			// 		case VK_SPACE:
			// 		{
			// 			this->_snake.set_pause(!this->_snake.get_pause());
			// 			break;
			// 		}
			// 	}
			// 	return 0;
			// }

			// case WM_KILLFOCUS:
			// {
			// 	this->_snake.set_pause(true);
			// 	return 0;
			// }
		}
		return std::nullopt;
	}
};


int engine::main()
{
	return main_application().run({
		.title = "Snake",
		.size = { 640, 480 }
		});
}
