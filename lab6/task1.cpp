#include <coroutine>
#include <iostream>

struct CoroFrame;

struct CoroHandle : std::coroutine_handle<CoroFrame> {
    using promise_type = CoroFrame;
};

struct CoroFrame {
    CoroHandle get_return_object() {
        return CoroHandle{CoroHandle::from_promise(*this)};
    }

    std::suspend_always initial_suspend() noexcept {
        return {};
    }

    std::suspend_always final_suspend() noexcept {
        return {};
    }

    void return_void() {}

    void unhandled_exception() {}
};

int main() {
    constexpr int secret_num = 2026;

    CoroHandle handle = [](int value) -> CoroHandle {
        std::cout << "Значение из корутины: " << value << '\n';
        co_return;
    }(secret_num);

    handle.resume();
    handle.destroy();

    return 0;
}