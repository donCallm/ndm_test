#include "utils.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>

namespace utils {

std::string get_current_date_time() {
    using clock = std::chrono::system_clock;
    auto now = clock::now();
    std::time_t t = clock::to_time_t(now);

    std::tm tm{};
    localtime_r(&t, &tm);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

bool set_non_blocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        log_error("set_non_blocking", "fcntl(F_GETFL) failed: " + std::string(std::strerror(errno)));
        return false;
    }

    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        log_error("set_non_blocking", "fcntl(F_SETFL) failed: " + std::string(std::strerror(errno)));
        return false;
    }
    return true;
}

void log_error(const std::string& where, const std::string& message) {
    std::cerr << "[" << where << "] ERROR: " << message << '\n';
}

} // namespace utils
