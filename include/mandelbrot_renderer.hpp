#pragma once

#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include "mandelbrot_sender.hpp"
#include "types.hpp"

#include <any>
#include <array>
#include <tuple>
#include <utility>

class MandelbrotRenderer {
private:
    exec::static_thread_pool thread_pool_;

public:
    explicit MandelbrotRenderer(std::uint32_t num_threads = std::thread::hardware_concurrency())
        : thread_pool_{num_threads} {}

    template <size_t N>
    [[nodiscard]] auto RenderAsync(mandelbrot::ViewPort viewport, RenderSettings settings) {
        static_assert(N > 0);

        auto start = std::chrono::steady_clock::now();

        std::array<PixelRegion, N> regions;
        uint32_t rows_per_block = settings.height / N;
        uint32_t residual_rows = settings.height % N;

        uint32_t row = 0;
        for (size_t block : std::views::iota(0u, N)) {
            uint32_t block_rows = rows_per_block + (block < residual_rows ? 1 : 0);
            regions[block] = PixelRegion{row, row + block_rows, 0, settings.width};
            row += block_rows;
        }

        auto senders = [this, &viewport, settings, regions]<size_t... Is>(std::index_sequence<Is...>) {
            return std::make_tuple(stdexec::starts_on(thread_pool_.get_scheduler(),
                                                      MakeMandelbrotSender(viewport, settings, regions[Is]))...);
        }(std::make_index_sequence<N>());

        auto split = std::apply([](auto &&...senders) { return stdexec::when_all(senders...); }, std::move(senders));
        return split | stdexec::then([start, viewport, settings](auto &&...results) {
                   PixelMatrix pixels(settings.height);

                   size_t global_row = 0;
                   auto unpack = [&pixels, &settings, &global_row](PixelMatrix &&matrix) {
                       for (auto &row : matrix) {
                           pixels[global_row++] = std::move(row);
                       }
                   };
                   (unpack(std::move(results)), ...);

                   ColorMatrix colors(settings.height);
                   for (size_t row : std::views::iota(0u, pixels.size())) {
                       colors[row].resize(pixels[row].size());
                       for (size_t col : std::views::iota(0u, pixels[row].size())) {
                           colors[row][col] = mandelbrot::IterationsToColor(pixels[row][col], settings.max_iterations);
                       }
                   }

                   return RenderResult{
                       std::move(pixels), std::move(colors), viewport, settings,
                       std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start)};
               });
    }
};
