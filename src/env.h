#pragma once
#include <string>
#include <unordered_map>

class env {
public:
    static std::unordered_map<std::string, std::string> load(const std::string& path = ".env");
};
