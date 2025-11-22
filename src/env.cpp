#include "env.h"
#include <fstream>
#include <sstream>

std::unordered_map<std::string, std::string> env::load(const std::string& path) {
    std::unordered_map<std::string, std::string> vars;

    std::ifstream file(path);
    if (!file.is_open()) {
        return vars; // silently return empty map
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        size_t pos = line.find('=');
        if (pos == std::string::npos) continue;

        std::string key = line.substr(0, pos);
        std::string val = line.substr(pos + 1);

        vars[key] = val;
    }

    return vars;
}
