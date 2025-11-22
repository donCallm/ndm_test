#pragma once

#include <string>

#include "stats.h"

struct command_result {
    bool is_command{false};
    bool shutdown_requested{false};
    std::string response;
};

class command_handler {
public:
    explicit command_handler(stats& stats)
        : stats_(stats) {}

    command_result handle(const std::string& line);

private:
    stats& stats_;
};
