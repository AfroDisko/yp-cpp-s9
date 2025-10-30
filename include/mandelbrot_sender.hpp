#pragma once

#include <exception>
#include <ranges>
#include <stdexec/execution.hpp>

#include "stdexec/__detail/__execution_fwd.hpp"
#include "types.hpp"
#include <iostream>
#include <utility>

template <typename Receiver>
struct MandelbrotOperationState {
    Receiver receiver_;
    mandelbrot::ViewPort viewport_;
    RenderSettings settings_;
    PixelRegion region_;

    void start() noexcept {
        try {
            exec();
        } catch (...) {
            stdexec::set_error(std::move(receiver_), std::exception_ptr());
        }
    }

    void exec() {
        using namespace mandelbrot;

        PixelMatrix pixels(region_.end_row - region_.start_row,
                           std::vector<uint32_t>(region_.end_col - region_.start_col));

        for (uint32_t y : std::views::iota(region_.start_row, region_.end_row)) {
            for (uint32_t x : std::views::iota(region_.start_col, region_.end_col)) {
                const Complex point = Pixel2DToComplex(x, y, viewport_, settings_.width, settings_.height);
                pixels[y - region_.start_row][x - region_.start_col] =
                    CalculateIterationsForPoint(point, settings_.max_iterations, settings_.escape_radius);
                ;
            }
        }

        stdexec::set_value(receiver_, std::move(pixels));
    }
};

template <typename Receiver>
struct MandelbrotSender {
    mandelbrot::ViewPort viewport_;
    RenderSettings settings_;
    PixelRegion region_;

    using sender_concept = stdexec::sender_t;

    MandelbrotSender(mandelbrot::ViewPort viewport, RenderSettings settings, PixelRegion region)
        : viewport_(viewport), settings_(settings), region_(region) {}

    template <typename R>
    auto connect(R &&receiver) const {
        return MandelbrotOperationState<R>{receiver, viewport_, settings_, region_};
    }

    template <typename Env>
    auto get_completion_signatures(Env &&) const {
        return stdexec::completion_signatures<stdexec::set_value_t(PixelMatrix),
                                              stdexec::set_error_t(std::exception_ptr),
                                              stdexec::set_error_t(std::error_code)>{};
    }
};

[[nodiscard]] inline auto MakeMandelbrotSender(mandelbrot::ViewPort viewport, RenderSettings settings,
                                               PixelRegion region) {
    return MandelbrotSender<void>{viewport, settings, region};
}
