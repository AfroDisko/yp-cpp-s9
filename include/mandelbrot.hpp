#pragma once

#include "mandelbrot_renderer.hpp"
#include "stdexec/__detail/__execution_fwd.hpp"

#include <exception>
#include <utility>

template <typename Receiver>
class CalculateMandelbrotOpState {
public:
    explicit CalculateMandelbrotOpState(Receiver &&receiver, AppState &state, RenderSettings render_settings,
                                        MandelbrotRenderer &renderer)
        : receiver_(std::move(receiver)), state_(state), render_settings_(render_settings), renderer_(renderer) {}

    void start() noexcept {
        try {
            exec();
        } catch (...) {
            stdexec::set_error(std::move(receiver_), std::exception_ptr());
        }
    }

private:
    void exec() {
        if (!state_.need_rerender) {
            stdexec::set_value(std::move(receiver_), RenderResult{});
        }

        auto render = renderer_.RenderAsync<THREAD_POOL_SIZE>(state_.viewport, render_settings_);
        auto result = render | stdexec::then([&](RenderResult &&rr) { render_result_ = std::move(rr); });
        stdexec::sync_wait(result);

        state_.need_rerender = false;
        stdexec::set_value(std::move(receiver_), std::move(render_result_));
    }

    Receiver receiver_;
    AppState &state_;
    RenderSettings render_settings_;
    MandelbrotRenderer &renderer_;
    RenderResult render_result_;
};

class CalculateMandelbrotAsyncSender {
public:
    using sender_concept = stdexec::sender_t;

    explicit CalculateMandelbrotAsyncSender(AppState &state, RenderSettings render_settings,
                                            MandelbrotRenderer &renderer)
        : state_(state), render_settings_(render_settings), renderer_(renderer) {}

    template <typename Receiver>
    auto connect(Receiver &&receiver) const {
        return CalculateMandelbrotOpState<Receiver>(std::move(receiver), state_, render_settings_, renderer_);
    }

    template <typename Env>
    auto get_completion_signatures(Env &&) const {
        return stdexec::completion_signatures<stdexec::set_value_t(RenderResult),
                                              stdexec::set_error_t(std::exception_ptr),
                                              stdexec::set_error_t(std::error_code)>{};
    }

private:
    AppState &state_;
    RenderSettings render_settings_;
    MandelbrotRenderer &renderer_;
};
