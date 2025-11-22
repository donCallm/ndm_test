#include "server.h"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <iostream>

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "utils.h"

namespace {

constexpr int MAX_EVENTS = 64;
constexpr std::size_t MAX_BUFFER = 4096;

} // namespace

server::server(std::uint16_t port)
    : port_(port)
    , command_handler_(stats_) {
    init();
}

server::~server() {
    if (listen_fd_ != -1) {
        close(listen_fd_);
    }
    if (udp_fd_ != -1) {
        close(udp_fd_);
    }
    if (epolo_fd_ != -1) {
        close(epolo_fd_);
    }

    for (auto& kv : clients_) {
        if (kv.second.fd != -1) {
            close(kv.second.fd);
        }
    }
}

void server::init() {
    create_listening_tcp_socket();
    create_udp_socket();
    create_epoll();
}

void server::create_listening_tcp_socket() {
    listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ == -1) {
        utils::log_error("create_listening_tcp_socket", "socket() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        utils::log_error("create_listening_tcp_socket", "setsockopt(SO_REUSEADDR) failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port_);

    if (bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        utils::log_error("create_listening_tcp_socket", "bind() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    if (listen(listen_fd_, SOMAXCONN) == -1) {
        utils::log_error("create_listening_tcp_socket", "listen() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    if (!utils::set_non_blocking(listen_fd_)) {
        std::exit(EXIT_FAILURE);
    }
}

void server::create_udp_socket() {
    udp_fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_fd_ == -1) {
        utils::log_error("create_udp_socket", "socket() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(udp_fd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        utils::log_error("create_udp_socket", "setsockopt(SO_REUSEADDR) failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port_);

    if (bind(udp_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        utils::log_error("create_udp_socket", "bind() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    if (!utils::set_non_blocking(udp_fd_)) {
        std::exit(EXIT_FAILURE);
    }
}

void server::create_epoll() {
    epolo_fd_ = ::epoll_create1(0);
    if (epolo_fd_ == -1) {
        utils::log_error("create_epoll", "epoll_create1() failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = listen_fd_;
    if (epoll_ctl(epolo_fd_, EPOLL_CTL_ADD, listen_fd_, &ev) == -1) {
        utils::log_error("create_epoll", "epoll_ctl(ADD, listenFd) failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }

    ev.events = EPOLLIN;
    ev.data.fd = udp_fd_;
    if (epoll_ctl(epolo_fd_, EPOLL_CTL_ADD, udp_fd_, &ev) == -1) {
        utils::log_error("create_epoll", "epoll_ctl(ADD, udpFd) failed: " + std::string(std::strerror(errno)));
        std::exit(EXIT_FAILURE);
    }
}

void server::run() {
    std::cout << "server started on port " << port_ << " (TCP and UDP)" << std::endl;
    main_loop();
    std::cout << "server stopped" << std::endl;
}

void server::main_loop() {
    epoll_event events[MAX_EVENTS];

    while (!shutdown_requested_) {
        int n = epoll_wait(epolo_fd_, events, MAX_EVENTS, -1);
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            utils::log_error("main_loop", "epoll_wait() failed: " + std::string(std::strerror(errno)));
            break;
        }

        for (int i = 0; i < n; ++i) {
            handle_epoll_event(events[i]);
            if (shutdown_requested_) {
                break;
            }
        }
    }
}

void server::handle_epoll_event(epoll_event& ev) {
    int fd = ev.data.fd;

    if (fd == listen_fd_) {
        handle_accept();
        return;
    }

    if (fd == udp_fd_) {
        handle_udp_read();
        return;
    }

    if (ev.events & (EPOLLERR | EPOLLHUP)) {
        close_client(fd);
        return;
    }

    if (ev.events & EPOLLIN) {
        handle_tcp_read(fd);
    }

    if (ev.events & EPOLLOUT) {
        handle_tcp_write(fd);
    }
}

void server::handle_accept() {
    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int client_fd = ::accept(listen_fd_, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_fd == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            utils::log_error("handle_accept", "accept() failed: " + std::string(std::strerror(errno)));
            break;
        }

        if (!utils::set_non_blocking(client_fd)) {
            close(client_fd);
            continue;
        }

        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data.fd = client_fd;

        if (epoll_ctl(epolo_fd_, EPOLL_CTL_ADD, client_fd, &ev) == -1) {
            utils::log_error("handle_accept", "epoll_ctl(ADD, client_fd) failed: " + std::string(std::strerror(errno)));
            close(client_fd);
            continue;
        }

        client_connection conn;
        conn.fd = client_fd;
        clients_.emplace(client_fd, std::move(conn));

        stats_.on_client_connected();

        char addrStr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, addrStr, sizeof(addrStr));
        std::cout << "New TCP client: " << addrStr << ":" << ntohs(client_addr.sin_port)
                  << " fd=" << client_fd << std::endl;
    }
}

void server::handle_tcp_read(int fd) {
    auto it = clients_.find(fd);
    if (it == clients_.end()) {
        return;
    }

    client_connection& conn = it->second;
    char buffer[MAX_BUFFER];

    while (true) {
        ssize_t bytes_read = ::read(fd, buffer, sizeof(buffer));
        if (bytes_read > 0) {
            conn.read_buffer.append(buffer, static_cast<std::size_t>(bytes_read));
            process_complete_lines(conn);
        } else if (bytes_read == 0) {
            close_client(fd);
            return;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            utils::log_error("handle_tcp_read", "read() failed: " + std::string(std::strerror(errno)));
            close_client(fd);
            return;
        }
    }
}

void server::handle_tcp_write(int fd) {
    auto it = clients_.find(fd);
    if (it == clients_.end()) {
        return;
    }

    client_connection& conn = it->second;

    while (!conn.write_buffer.empty()) {
        ssize_t bytes_written = ::write(fd, conn.write_buffer.data(), conn.write_buffer.size());
        if (bytes_written > 0) {
            conn.write_buffer.erase(0, static_cast<std::size_t>(bytes_written));
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            utils::log_error("handle_tcp_write", "write() failed: " + std::string(std::strerror(errno)));
            close_client(fd);
            return;
        }
    }

    if (conn.write_buffer.empty()) {
        epoll_event ev{};
        ev.events = EPOLLIN;
        ev.data.fd = fd;
        if (epoll_ctl(epolo_fd_, EPOLL_CTL_MOD, fd, &ev) == -1) {
            utils::log_error("handle_tcp_write", "epoll_ctl(MOD, fd) failed: " + std::string(std::strerror(errno)));
            close_client(fd);
        }
    }
}

void server::handle_udp_read() {
    char buffer[MAX_BUFFER];
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);

    while (true) {
        ssize_t bytes_read = ::recvfrom(udp_fd_, buffer, sizeof(buffer), 0,
                                       reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (bytes_read > 0) {
            std::string msg(buffer, static_cast<std::size_t>(bytes_read));
            handle_message_from_udp(msg, client_addr, client_len);
        } else if (bytes_read == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            utils::log_error("handle_udp_read", "recvfrom() failed: " + std::string(std::strerror(errno)));
            break;
        } else {
            break;
        }
    }
}

void server::handle_message_from_udp(const std::string& msg,
                                  const sockaddr_in& addr,
                                  socklen_t addr_len) {
    std::string line = msg;
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
        line.pop_back();
    }

    command_result result = command_handler_.handle(line);

    std::string toSend;
    if (result.is_command) {
        toSend = result.response + "\n";
        if (result.shutdown_requested) {
            request_shutdown();
        }
    } else {
        toSend = line + "\n";
    }

    ssize_t sent = ::sendto(udp_fd_, toSend.data(), toSend.size(), 0,
                            reinterpret_cast<const sockaddr*>(&addr), addr_len);
    if (sent == -1) {
        utils::log_error("handle_message_from_udp", "sendto() failed: " + std::string(std::strerror(errno)));
    }
}

void server::process_complete_lines(client_connection& conn) {
    std::size_t pos;
    while ((pos = conn.read_buffer.find('\n')) != std::string::npos) {
        std::string line = conn.read_buffer.substr(0, pos);
        conn.read_buffer.erase(0, pos + 1);

        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }

        command_result result = command_handler_.handle(line);

        if (result.is_command) {
            send_to_client(conn, result.response + "\n");
            if (result.shutdown_requested) {
                request_shutdown();
            }
        } else {
            send_to_client(conn, line + "\n");
        }
    }
}

void server::send_to_client(client_connection& conn, const std::string& data) {
    conn.write_buffer.append(data);

    epoll_event ev{};
    ev.events = EPOLLIN | EPOLLOUT;
    ev.data.fd = conn.fd;
    if (epoll_ctl(epolo_fd_, EPOLL_CTL_MOD, conn.fd, &ev) == -1) {
        utils::log_error("send_to_client", "epoll_ctl(MOD, fd) failed: " + std::string(std::strerror(errno)));
        close_client(conn.fd);
    }
}

void server::close_client(int fd) {
    auto it = clients_.find(fd);
    if (it == clients_.end()) {
        return;
    }

    epoll_ctl(epolo_fd_, EPOLL_CTL_DEL, fd, nullptr);
    close(fd);
    clients_.erase(it);
    stats_.on_client_disconnected();

    std::cout << "Client fd=" << fd << " disconnected" << std::endl;
}
