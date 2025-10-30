#pragma once

#include <SFML/Graphics.hpp>
#include <exception>
#include <print>
#include <ranges>
#include <stdexec/execution.hpp>
#include <utility>

#include "stdexec/__detail/__execution_fwd.hpp"
#include "types.hpp"

class SFMLRender {
public:
    using sender_concept = stdexec::sender_t;

    template <typename Receiver>
    struct OperationState {
        Receiver receiver_;
        RenderResult render_result_;
        sf::Image &image_;
        sf::Texture &texture_;
        sf::Sprite &sprite_;
        sf::RenderWindow &window_;
        RenderSettings render_settings_;

        OperationState(Receiver &&receiver, RenderResult render_result, sf::Image &image, sf::Texture &texture,
                       sf::Sprite &sprite, sf::RenderWindow &window, RenderSettings render_settings)
            : receiver_(std::move(receiver)), render_result_(std::move(render_result)), image_(image),
              texture_(texture), sprite_(sprite), window_(window), render_settings_(render_settings) {}

        void start() noexcept {
            try {
                exec();
            } catch (...) {
                stdexec::set_error(std::move(receiver_), std::exception_ptr());
            }
        }

        void exec() {
            if (render_result_.color_data.empty()) {
                stdexec::set_value(std::move(receiver_));
                return;
            }

            image_.create(render_settings_.width, render_settings_.height);
            texture_.create(render_settings_.width, render_settings_.height);

            for (size_t y : std::views::iota(0u, render_settings_.height)) {
                for (size_t x : std::views::iota(0u, render_settings_.width)) {
                    const auto &color = render_result_.color_data[y][x];
                    image_.setPixel(x, y, sf::Color(color.r, color.g, color.b, 255));
                }
            }

            window_.clear();
            texture_.loadFromImage(image_);
            sprite_.setTexture(texture_);
            window_.draw(sprite_);
            window_.display();

            stdexec::set_value(std::move(receiver_));
        }
    };

    SFMLRender(RenderResult render_result, sf::Image &image, sf::Texture &texture, sf::Sprite &sprite,
               sf::RenderWindow &window, RenderSettings render_settings)
        : render_result_(std::move(render_result)), image_(image), texture_(texture), sprite_(sprite), window_(window),
          render_settings_(render_settings) {}

    template <typename Receiver>
    auto connect(Receiver &&receiver) const {
        return OperationState<Receiver>{std::move(receiver), render_result_, image_, texture_, sprite_, window_,
                                        render_settings_};
    }

    template <typename Env>
    auto get_completion_signatures(Env &&) const {
        return stdexec::completion_signatures<stdexec::set_value_t(), stdexec::set_error_t(std::exception_ptr),
                                              stdexec::set_error_t(std::error_code)>{};
    }

    RenderResult render_result_;
    sf::Image &image_;
    sf::Texture &texture_;
    sf::Sprite &sprite_;
    sf::RenderWindow &window_;
    RenderSettings render_settings_;
};