#include <gtest/gtest.h>
#include <utility>

#include "mandelbrot_renderer.hpp"
#include "types.hpp"

class Receiver {
public:
    using value_type = PixelMatrix;
    using receiver_concept = stdexec::receiver_t;

    void set_value(PixelMatrix &&value) noexcept {
        value_ = std::move(value);
        value_called_ = true;
    }

    template <class Error>
    void set_error(Error &&error) noexcept {
        error_ = std::move(error);
        error_called_ = true;
    }

    const PixelMatrix &get_value() const { return value_; }
    const std::exception_ptr &get_error() const { return error_; }

    bool value_called() const noexcept { return value_called_; }
    bool error_called() const noexcept { return error_called_; }

private:
    PixelMatrix value_;
    std::exception_ptr error_;

    bool value_called_ = false;
    bool error_called_ = false;
};

TEST(MandelbrotTests, TestRenderer) {
    auto settings = RenderSettings{.width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0};
    auto viewport = mandelbrot::ViewPort{.x_min = -2.5, .x_max = 1.5, .y_min = -2.0, .y_max = 2.0};
    auto renderer = std::make_shared<MandelbrotRenderer>(2);

    auto render = renderer->RenderAsync<2>(viewport, settings);

    RenderResult result;
    ASSERT_NO_FATAL_FAILURE(stdexec::sync_wait(render | stdexec::then([&](RenderResult r) { result = std::move(r); })));
}

TEST(MandelbrotTests, TestSender) {
    const RenderSettings settings = {.width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0};
    const PixelRegion region = {.start_row = 0, .end_row = 10, .start_col = 0, .end_col = 10};
    const mandelbrot::ViewPort viewport = {.x_min = -1.0, .x_max = 3.0, .y_min = -1.5, .y_max = 1.5};

    const auto sender = MakeMandelbrotSender(viewport, settings, region);

    Receiver receiver;
    auto state = sender.connect(receiver);
    state.start();

    ASSERT_TRUE(receiver.value_called());

    const auto &result = receiver.get_value();
    ASSERT_EQ(result.size(), region.end_row - region.start_row);
    for (const auto &row : result) {
        ASSERT_EQ(row.size(), region.end_col - region.start_col);
    }
}
