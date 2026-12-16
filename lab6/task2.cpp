#include <chrono>
#include <coroutine>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>

struct StepPromise;

class StepTask {
public:
    using promise_type = StepPromise;

    explicit StepTask(std::coroutine_handle<StepPromise> h) : coro_handle_(h) {}

    StepTask(const StepTask&) = delete;
    StepTask& operator=(const StepTask&) = delete;

    StepTask(StepTask&& other) noexcept : coro_handle_(other.coro_handle_) {
        other.coro_handle_ = nullptr;
    }

    ~StepTask() {
        if (coro_handle_) {
            coro_handle_.destroy();
        }
    }

    void step_next() {
        coro_handle_.resume();
    }

    bool is_finished() const {
        return coro_handle_.done();
    }

    int progress_value() const;

private:
    std::coroutine_handle<StepPromise> coro_handle_;
};

struct StepPromise {
    int step_index = 0;

    StepTask get_return_object();

    std::suspend_always initial_suspend() noexcept {
        return {};
    }

    std::suspend_always final_suspend() noexcept {
        return {};
    }

    void return_void() {}

    void unhandled_exception() {}

    std::suspend_always yield_value(int current_step) noexcept {
        step_index = current_step;
        return {};
    }
};

inline StepTask StepPromise::get_return_object() {
    return StepTask{std::coroutine_handle<StepPromise>::from_promise(*this)};
}

inline int StepTask::progress_value() const {
    return coro_handle_.promise().step_index;
}

StepTask run_stages(int total_stages) {
    for (int stage = 1; stage <= total_stages; ++stage) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        co_yield stage;
    }
    co_return;
}

void draw_name_bar(int done_steps, int total_steps) {
    constexpr int kBarWidth = 50;
    const std::string kLabel = "IVAN";

    const float ratio = static_cast<float>(done_steps) / static_cast<float>(total_steps);
    const float pct = ratio * 100.0f;
    const std::size_t filled = static_cast<std::size_t>(ratio * kBarWidth);

    std::string gauge(kBarWidth, ' ');
    for (std::size_t idx = 0; idx < filled; ++idx) {
        gauge[idx] = kLabel[idx % kLabel.size()];
    }
    if (filled > 0 && filled < gauge.size()) {
        gauge[filled - 1] = '>';
    }

    std::cout << "\r[" << gauge << "] "
              << std::fixed << std::setprecision(1) << pct << "%";
    std::cout.flush();
}

int main() {
    constexpr int kTotalSteps = 100;
    StepTask job = run_stages(kTotalSteps);

    while (!job.is_finished()) {
        job.step_next();
        draw_name_bar(job.progress_value(), kTotalSteps);
        std::this_thread::yield();
    }

    std::cout << "\nDONE\n";
    return 0;
}