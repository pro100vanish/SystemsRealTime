#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    constexpr const char* kServerIp = "127.0.0.1";
    constexpr int kServerPort = 54001;
    constexpr std::size_t kBufSize = 4096;
    const std::string kStopToken = "#";

    int sock_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_in srv_addr{};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_port = htons(kServerPort);
    if (::inet_pton(AF_INET, kServerIp, &srv_addr.sin_addr) <= 0) {
        std::cerr << "Неверный IP-адрес\n";
        ::close(sock_fd);
        return 1;
    }

    if (::connect(sock_fd, reinterpret_cast<const sockaddr*>(&srv_addr), sizeof(srv_addr)) < 0) {
        std::perror("connect");
        ::close(sock_fd);
        return 1;
    }

    std::cout << "Подключено к TCP-серверу.'" << kStopToken << "'.\n";

    char rx_buf[kBufSize];
    std::string input;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, input)) {
            break;
        }
        if (input.empty()) {
            continue;
        }

        ssize_t sent = ::send(sock_fd, input.data(), input.size(), 0);
        if (sent < 0) {
            std::perror("send");
            break;
        }

        std::memset(rx_buf, 0, sizeof(rx_buf));
        ssize_t recvd = ::recv(sock_fd, rx_buf, sizeof(rx_buf) - 1, 0);
        if (recvd > 0) {
            std::cout << "SERVER> " << std::string(rx_buf, static_cast<std::size_t>(recvd)) << '\n';
        }

        if (input == kStopToken) {
            break;
        }
    }

    ::close(sock_fd);
    return 0;
}