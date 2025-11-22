#pragma once

#include <cstdint>

class stats {
public:
    stats() = default;

    void on_client_connected() {
        ++total_clients_;
        ++current_clients_;
    }

    void on_client_disconnected() {
        if (current_clients_ > 0) {
            --current_clients_;
        }
    }

    std::uint64_t total_clients() const noexcept {
        return total_clients_;
    }

    std::uint64_t current_clients() const noexcept {
        return current_clients_;
    }

private:
    std::uint64_t total_clients_{0};
    std::uint64_t current_clients_{0};
};
