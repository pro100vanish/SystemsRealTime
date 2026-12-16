#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    constexpr int kPort = 54001;
    constexpr std::size_t kBufSize = 4096;
    const std::string kStopToken = "#";

    int srv_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (srv_fd < 0) {
        std::perror("socket");
        return 1;
    }

    int reuse = 1;
    ::setsockopt(srv_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in srv_addr{};
    srv_addr.sin_family = AF_INET;
    srv_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    srv_addr.sin_port = htons(kPort);

    if (::bind(srv_fd, reinterpret_cast<sockaddr*>(&srv_addr), sizeof(srv_addr)) < 0) {
        std::perror("bind");
        ::close(srv_fd);
        return 1;
    }

    if (::listen(srv_fd, SOMAXCONN) < 0) {
        std::perror("listen");
        ::close(srv_fd);
        return 1;
    }

    std::cout << "TCP-сервер запущен на порту " << kPort << ". Ожидание клиента...\n";

    sockaddr_in peer_addr{};
    socklen_t peer_len = sizeof(peer_addr);
    int client_fd = ::accept(srv_fd, reinterpret_cast<sockaddr*>(&peer_addr), &peer_len);
    if (client_fd < 0) {
        std::perror("accept");
        ::close(srv_fd);
        return 1;
    }

    char peer_ip[INET_ADDRSTRLEN]{};
    ::inet_ntop(AF_INET, &peer_addr.sin_addr, peer_ip, sizeof(peer_ip));
    std::cout << "Подключился клиент " << peer_ip << ":" << ntohs(peer_addr.sin_port) << '\n';

    ::close(srv_fd);

    char rx_buf[kBufSize];
    while (true) {
        std::memset(rx_buf, 0, sizeof(rx_buf));
        ssize_t n = ::recv(client_fd, rx_buf, sizeof(rx_buf) - 1, 0);

        if (n < 0) {
            std::perror("recv");
            break;
        }
        if (n == 0) {
            std::cout << "Клиент закрыл соединение\n";
            break;
        }

        std::string incoming(rx_buf, static_cast<std::size_t>(n));
        std::cout << "Клиент: " << incoming << '\n';

        if (incoming == kStopToken) {
            const std::string reply = "session closed";
            ::send(client_fd, reply.data(), reply.size(), 0);
            break;
        }

        ::send(client_fd, incoming.data(), incoming.size(), 0);
    }

    ::close(client_fd);
    return 0;
}