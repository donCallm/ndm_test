# Async Echo Server (TCP + UDP, epoll, C++17)

Asynchronous echo server for GNU/Linux written in C++17.  
Supports both TCP and UDP using `epoll` without any external libraries.  
Any line not starting with `/` is echoed back.  
Lines starting with `/` are treated as commands.

---

## Dependencies

Build dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake
```

Recommended tools for testing:

```bash
sudo apt install socat netcat-openbsd telnet
```

---

## Building

```bash
mkdir build && cd build
cmake ..
make -j1
```

Binary location:

```
build/async_echo_server
```

---

## Running the Server

Start with default port (5555):

```bash
./async_echo_server
```

Specify custom port:

```bash
./async_echo_server --port 12345
# or
./async_echo_server -p 12345
```

Show help:

```bash
./async_echo_server --help
```

---

## Supported Commands

```
/time      — returns current date and time
/stats     — returns TCP connection statistics
/shutdown  — gracefully stops the server
```

Any other input → echoed back.

---

## Testing

### TCP Testing

Using `telnet`:

```bash
telnet 127.0.0.1 5555
```

Using `netcat`:

```bash
nc 127.0.0.1 5555
```

### UDP Testing

Interactive UDP client with `socat`:

```bash
socat - UDP:127.0.0.1:5555
```

Send single UDP request:

```bash
echo -e "/time" | nc -u 127.0.0.1 5555
```

---

## Systemd Unit (Optional)

Example unit file: `systemd/async-echo-server.service`

```ini
[Unit]
Description=Async TCP/UDP echo server (epoll-based)
After=network.target

[Service]
Type=simple
ExecStart=/usr/local/bin/async_echo_server --port 5555
Restart=on-failure
User=nobody
Group=nogroup

[Install]
WantedBy=multi-user.target
```

### Install the unit

```bash
sudo cp build/async_echo_server /usr/local/bin/
sudo cp systemd/async-echo-server.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable async-echo-server
sudo systemctl start async-echo-server
```

Check status:

```bash
systemctl status async-echo-server
```

---
