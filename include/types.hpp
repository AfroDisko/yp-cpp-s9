#pragma once

#include <chrono>
#include <vector>

#include "mandelbrot_fractal_utils.hpp"

constexpr uint32_t THREAD_POOL_SIZE = 8;

using PixelMatrix = std::vector<std::vector<uint32_t>>;
using ColorMatrix = std::vector<std::vector<mandelbrot::RgbColor>>;

struct RenderSettings {
    uint32_t width = 800;
    uint32_t height = 600;
    uint32_t max_iterations = 100;
    double escape_radius = 2.;
};

struct PixelRegion {
    uint32_t start_row = 0;
    uint32_t end_row = 0;
    uint32_t start_col = 0;
    uint32_t end_col = 0;
};

struct RenderResult {
    PixelMatrix pixel_data;
    ColorMatrix color_data;
    mandelbrot::ViewPort viewport;
    RenderSettings settings;
    std::chrono::milliseconds render_time = {};
};

struct AppState {
    mandelbrot::ViewPort viewport;
    bool need_rerender = true;
    bool left_mouse_pressed = false;
    bool right_mouse_pressed = false;
    bool should_exit = false;
};
