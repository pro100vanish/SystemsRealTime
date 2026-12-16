#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

struct Scenario {
    const char* title;
    int gluttony;
    int efficiency_factor;
};

class SpinMutex {
private:
    std::atomic<bool> is_locked{false};

public:
    void lock() {
        bool expected = false;
        while (!is_locked.compare_exchange_weak(
            expected,
            true,
            std::memory_order_acquire,
            std::memory_order_relaxed)) {
            expected = false;
            std::this_thread::yield();
        }
    }

    void unlock() {
        is_locked.store(false, std::memory_order_release);
    }
};

class MutexGuard {
private:
    SpinMutex& mutex_ref;

public:
    explicit MutexGuard(SpinMutex& m) : mutex_ref(m) {
        mutex_ref.lock();
    }

    ~MutexGuard() {
        mutex_ref.unlock();
    }

    MutexGuard(const MutexGuard&) = delete;
    MutexGuard& operator=(const MutexGuard&) = delete;
};

int plates[3] = {3000, 3000, 3000};
int eaten_total[3] = {0, 0, 0};
bool took_turn[3] = {false, false, false};

bool round_ready = false;
bool game_over = false;
int outcome = 0; // 1 - уволили, 2 - без зарплаты, 3 - уволился сам

SpinMutex mtx;

void FatManWorker(int id, int gluttony) {
    while (true) {
        MutexGuard guard(mtx);

        if (game_over) {
            return;
        }

        if (!round_ready || took_turn[id]) {
            std::this_thread::yield();
            continue;
        }

        if (eaten_total[id] > 10000) {
            took_turn[id] = true;
            std::this_thread::yield();
            continue;
        }

        if (plates[id] < gluttony) {
            outcome = 1;
            game_over = true;
            return;
        }

        plates[id] -= gluttony;
        eaten_total[id] += gluttony;
        took_turn[id] = true;
    }
}

void CookWorker(int efficiency_factor) {
    auto started_at = std::chrono::steady_clock::now();

    while (true) {
        {
            MutexGuard guard(mtx);

            if (game_over) {
                return;
            }

            if (std::chrono::steady_clock::now() - started_at >= std::chrono::seconds(5)) {
                outcome = 3;
                game_over = true;
                return;
            }

            for (int i = 0; i < 3; ++i) {
                if (eaten_total[i] <= 10000) {
                    plates[i] += efficiency_factor;
                }
            }

            round_ready = true;
        }

        while (true) {
            {
                MutexGuard guard(mtx);

                if (game_over) {
                    return;
                }

                if (took_turn[0] && took_turn[1] && took_turn[2]) {
                    if (eaten_total[0] > 10000 &&
                        eaten_total[1] > 10000 &&
                        eaten_total[2] > 10000) {
                        outcome = 2;
                        game_over = true;
                        return;
                    }

                    round_ready = false;
                    for (int i = 0; i < 3; ++i) {
                        took_turn[i] = false;
                    }
                    break;
                }
            }

            std::this_thread::yield();
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void RunOneCase(const Scenario& sc) {
    for (int i = 0; i < 3; ++i) {
        plates[i] = 3000;
        eaten_total[i] = 0;
        took_turn[i] = false;
    }
    round_ready = false;
    game_over = false;
    outcome = 0;

    std::cout << "\n--- gluttony = " << sc.gluttony
              << ", efficiency_factor = " << sc.efficiency_factor
              << " (" << sc.title << ") ---\n";

    std::thread t0(FatManWorker, 0, sc.gluttony);
    std::thread t1(FatManWorker, 1, sc.gluttony);
    std::thread t2(FatManWorker, 2, sc.gluttony);
    std::thread t_cook(CookWorker, sc.efficiency_factor);

    t_cook.join();
    t0.join();
    t1.join();
    t2.join();

    if (outcome == 1) {
        std::cout << "Итог: Кука уволили\n";
    } else if (outcome == 2) {
        std::cout << "Итог: Кук не получил зарплату\n";
    } else if (outcome == 3) {
        std::cout << "Итог: Кук уволился сам!\n";
    }

    for (int i = 0; i < 3; ++i) {
        std::cout << "Толстяк " << (i + 1)
                  << ": съедено " << eaten_total[i]
                  << ", на тарелке " << plates[i] << "\n";
    }
}

int main() {
    Scenario cases[] = {
        {"увольнение из-за нехватки", 100, 1},
        {"все лопнули, без зарплаты", 10, 15},
        {"5 секунд прошло, ушёл сам", 1, 1}
    };

    for (const auto& sc : cases) {
        RunOneCase(sc);
    }

    return 0;
}