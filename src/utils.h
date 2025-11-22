#pragma once

#include <string>

namespace utils {

std::string get_current_date_time();
bool set_non_blocking(int fd);
void log_error(const std::string& where, const std::string& message);

} // namespace utils
