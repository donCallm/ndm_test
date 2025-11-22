#include "command_handler.h"

#include "utils.h"

command_result command_handler::handle(const std::string& line) {
    command_result result;

    if (line.empty()) {
        return result;
    }

    if (line[0] != '/') {
        result.is_command = false;
        result.response = line;
        return result;
    }

    result.is_command = true;

    if (line == "/time") {
        result.response = utils::get_current_date_time();
    } else if (line == "/stats") {
        result.response = "total_clients=" + std::to_string(stats_.total_clients()) +
                          " current_clients=" + std::to_string(stats_.current_clients());
    } else if (line == "/shutdown") {
        result.response = "server is shutting down...";
        result.shutdown_requested = true;
    } else {
        result.response = "Unknown command";
    }

    return result;
}
