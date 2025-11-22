#include <cstdint>
#include <iostream>
#include <string>

#include "server.h"
#include "env.h"

int main(int argc, char* argv[]) {
    std::uint16_t port = 5555;

    auto env = env::load(".env");
    if (env.count("PORT")) {
        port = static_cast<std::uint16_t>(std::stoi(env["PORT"]));
    }

    // CLI override (optional)
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "--port" || arg == "-p") && i + 1 < argc) {
            port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
        }
    }

    std::cout << "Using port: " << port << std::endl;

    try {
        server server(port);
        server.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << '\n';
        return 1;
    }

    return 0;
}
