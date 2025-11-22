#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <netinet/in.h> 
#include <sys/socket.h>
#include <sys/epoll.h>

#include "stats.h"
#include "command_handler.h"

struct client_connection {
    int fd{-1};
    std::string read_buffer;
    std::string write_buffer;
};

class server {
public:
    server(std::uint16_t port);
    ~server();

    void run();

private:
    void init();
    void create_listening_tcp_socket();
    void create_udp_socket();
    void create_epoll();

    void main_loop();

    void handle_epoll_event(epoll_event& ev);
    void handle_accept();
    void handle_tcp_read(int fd);
    void handle_tcp_write(int fd);
    void handle_udp_read();

    void close_client(int fd);

    void process_complete_lines(client_connection& conn);
    void send_to_client(client_connection& conn, const std::string& data);

    void handle_message_from_udp(const std::string& msg, const sockaddr_in& addr, socklen_t addr_len);

    void request_shutdown() { shutdown_requested_ = true; }

private:
    std::uint16_t port_;
    int listen_fd_{-1};
    int udp_fd_{-1};
    int epolo_fd_{-1};
    bool shutdown_requested_{false};

    stats stats_;
    command_handler command_handler_;

    std::unordered_map<int, client_connection> clients_;
};