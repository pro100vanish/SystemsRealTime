#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <random>
#include <thread>
#include <utility>
#include <vector>

struct Position {
    double x;
    double y;
};

namespace lf {

template <typename T>
struct StackNode {
    using Ptr = StackNode<T>*;

    T payload{};
    Ptr next{nullptr};
    std::uint64_t ver{0};
};

template <typename T>
class VersionedLfStack {
public:
    using NodeType = StackNode<T>;
    using NodePtr = NodeType*;
    using AtomicPtr = std::atomic<NodePtr>;
    using AtomicVer = std::atomic<std::uint64_t>;

    explicit VersionedLfStack(std::size_t reader_slots)
        : reader_versions_(new AtomicVer[reader_slots]),
          slot_count_(reader_slots) {
        top_.head.store(nullptr, std::memory_order_relaxed);
        top_.ver.store(0, std::memory_order_relaxed);
        halted_.store(false, std::memory_order_relaxed);

        for (std::size_t i = 0; i < slot_count_; ++i) {
            reader_versions_[i].store(0, std::memory_order_relaxed);
        }
    }

    VersionedLfStack(const VersionedLfStack&) = delete;
    VersionedLfStack& operator=(const VersionedLfStack&) = delete;

    ~VersionedLfStack() {
        NodePtr cur = top_.head.load(std::memory_order_relaxed);
        while (cur != nullptr) {
            NodePtr next = cur->next;
            delete cur;
            cur = next;
        }
        for (const RetiredEntry& dead : retired_) {
            delete dead.node;
        }
        delete[] reader_versions_;
    }

    bool acquire_snapshot(std::size_t slot_id, NodePtr& out_head) {
        AtomicVer& slot_ver = reader_versions_[slot_id];

        while (true) {
            if (halted_.load(std::memory_order_acquire)) {
                slot_ver.store(0, std::memory_order_release);
                return false;
            }

            const std::uint64_t v_before = top_.ver.load(std::memory_order_acquire);
            slot_ver.store(v_before, std::memory_order_seq_cst);

            NodePtr head_snap = top_.head.load(std::memory_order_seq_cst);
            const std::uint64_t v_after = top_.ver.load(std::memory_order_acquire);

            if (v_before == v_after) {
                out_head = head_snap;
                return true;
            }

            std::this_thread::yield();
        }
    }

    void release_snapshot(std::size_t slot_id) {
        reader_versions_[slot_id].store(0, std::memory_order_release);
    }

    void push_value(T val) {
        const std::uint64_t next_ver = top_.ver.load(std::memory_order_relaxed) + 1;

        NodePtr fresh = new NodeType;
        fresh->payload = std::move(val);
        fresh->next = top_.head.load(std::memory_order_relaxed);
        fresh->ver = next_ver;

        top_.head.store(fresh, std::memory_order_release);
        top_.ver.store(next_ver, std::memory_order_seq_cst);
    }

    bool pop_top() {
        NodePtr current = top_.head.load(std::memory_order_relaxed);
        if (current == nullptr) {
            return false;
        }

        const std::uint64_t next_ver = top_.ver.load(std::memory_order_relaxed) + 1;
        NodePtr next_node = current->next;

        top_.head.store(next_node, std::memory_order_release);
        top_.ver.store(next_ver, std::memory_order_seq_cst);

        reclaim_nodes(current, next_ver);
        return true;
    }

    void halt() {
        halted_.store(true, std::memory_order_release);
    }

    bool is_halted() const {
        return halted_.load(std::memory_order_acquire);
    }

    std::uint64_t current_version() const {
        return top_.ver.load(std::memory_order_acquire);
    }

private:
    struct RetiredEntry {
        NodePtr node;
        std::uint64_t retired_at_ver;
    };

    void reclaim_nodes(NodePtr removed, std::uint64_t retired_ver) {
        retired_.push_back(RetiredEntry{removed, retired_ver});

        std::uint64_t floor_ver = std::numeric_limits<std::uint64_t>::max();
        for (std::size_t i = 0; i < slot_count_; ++i) {
            const std::uint64_t v = reader_versions_[i].load(std::memory_order_seq_cst);
            if (v != 0) {
                floor_ver = std::min(floor_ver, v);
            }
        }

        std::size_t write_pos = 0;
        for (std::size_t i = 0; i < retired_.size(); ++i) {
            if (retired_[i].retired_at_ver < floor_ver) {
                delete retired_[i].node;
            } else {
                retired_[write_pos++] = retired_[i];
            }
        }
        retired_.resize(write_pos);
    }

    struct HeadState {
        AtomicVer ver;
        AtomicPtr head;
    };

    HeadState top_;
    AtomicVer* reader_versions_{nullptr};
    std::size_t slot_count_{0};
    std::vector<RetiredEntry> retired_;
    std::atomic<bool> halted_{false};
};

}  // namespace lf

double parabola_y(double x) {
    return -(x * x) + 4.0 * x;
}

bool snapshot_is_valid(const lf::StackNode<Position>* head, double step_h, double eps) {
    if (head == nullptr) {
        return true;
    }

    const lf::StackNode<Position>* cursor = head;
    const lf::StackNode<Position>* above = nullptr;

    while (cursor != nullptr) {
        const double px = cursor->payload.x;
        const double py = cursor->payload.y;

        if (!std::isfinite(px) || !std::isfinite(py)) {
            return false;
        }
        if (px < -eps || px > 4.0 + eps) {
            return false;
        }
        if (std::fabs(py - parabola_y(px)) > eps) {
            return false;
        }
        if (above != nullptr) {
            const double diff_x = above->payload.x - px;
            if (std::fabs(diff_x - step_h) > eps) {
                return false;
            }
        }

        above = cursor;
        cursor = cursor->next;
    }

    return true;
}

int main() {
    constexpr int kSubdivisions = 100;
    constexpr double kStepH = 4.0 / static_cast<double>(kSubdivisions);
    constexpr double kEps = 1e-9;
    constexpr std::size_t kReaders = 4;
    constexpr int kRunSeconds = 10;
    constexpr unsigned int kSeed = 42;

    lf::VersionedLfStack<Position> bell_stack(kReaders);

    std::atomic<std::uint64_t> published_versions{0};
    std::vector<std::uint64_t> checked_snapshots(kReaders, 0);
    std::vector<std::uint64_t> mismatch_count(kReaders, 0);

    std::thread writer([&]() {
        std::mt19937 rng(kSeed);
        std::uniform_int_distribution<int> batch_dist(1, 15);

        int idx = 0;
        while (!bell_stack.is_halted()) {
            const int to_add = batch_dist(rng);
            for (int step = 0; step < to_add && idx <= kSubdivisions && !bell_stack.is_halted(); ++step) {
                const double x = 4.0 * static_cast<double>(idx) / static_cast<double>(kSubdivisions);
                bell_stack.push_value(Position{x, parabola_y(x)});
                published_versions.fetch_add(1, std::memory_order_relaxed);
                ++idx;
            }

            const int to_pop = batch_dist(rng);
            for (int step = 0; step < to_pop && idx > 0 && !bell_stack.is_halted(); ++step) {
                if (bell_stack.pop_top()) {
                    published_versions.fetch_add(1, std::memory_order_relaxed);
                    --idx;
                }
            }
        }
    });

    std::vector<std::thread> readers;
    readers.reserve(kReaders);
    for (std::size_t r_id = 0; r_id < kReaders; ++r_id) {
        readers.emplace_back([&, r_id]() {
            while (!bell_stack.is_halted()) {
                lf::StackNode<Position>* snap_head = nullptr;
                if (bell_stack.acquire_snapshot(r_id, snap_head)) {
                    const bool ok = snapshot_is_valid(snap_head, kStepH, kEps);
                    checked_snapshots[r_id] += 1;
                    if (!ok) {
                        mismatch_count[r_id] += 1;
                    }
                    bell_stack.release_snapshot(r_id);
                }
            }
        });
    }

    std::this_thread::sleep_for(std::chrono::seconds(kRunSeconds));
    bell_stack.halt();

    writer.join();
    for (auto& r_thread : readers) {
        r_thread.join();
    }

    std::cout << "Duration: " << kRunSeconds << " sec\n";
    std::cout << "N = " << kSubdivisions << ", h = " << kStepH << ", seed = " << kSeed << "\n";
    std::cout << "Published versions: " << published_versions.load(std::memory_order_relaxed) << "\n";
    std::cout << "Final stack version: " << bell_stack.current_version() << "\n";

    for (std::size_t r_id = 0; r_id < kReaders; ++r_id) {
        std::cout << "Reader " << r_id << ": checked = " << checked_snapshots[r_id]
                  << ", errors = " << mismatch_count[r_id] << "\n";
    }

    return 0;
}
