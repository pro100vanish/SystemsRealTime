#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    constexpr int kPort = 54000;
    constexpr std::size_t kBufSize = 2048;

    int udp_fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_fd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_in listen_addr{};
    listen_addr.sin_family = AF_INET;
    listen_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    listen_addr.sin_port = htons(kPort);

    if (::bind(udp_fd, reinterpret_cast<sockaddr*>(&listen_addr), sizeof(listen_addr)) < 0) {
        std::perror("bind");
        ::close(udp_fd);
        return 1;
    }

    std::cout << "UDP-сервер слушает порт " << kPort << "...\n";

    char packet_buf[kBufSize];
    while (true) {
        sockaddr_in sender_addr{};
        socklen_t sender_len = sizeof(sender_addr);
        std::memset(packet_buf, 0, sizeof(packet_buf));

        ssize_t received = ::recvfrom(
            udp_fd,
            packet_buf,
            sizeof(packet_buf) - 1,
            0,
            reinterpret_cast<sockaddr*>(&sender_addr),
            &sender_len);

        if (received < 0) {
            std::perror("recvfrom");
            continue;
        }

        char sender_ip[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &sender_addr.sin_addr, sender_ip, sizeof(sender_ip));

        std::string payload(packet_buf, static_cast<std::size_t>(received));
        std::cout << "Пакет от [" << sender_ip << ":" << ntohs(sender_addr.sin_port)
                  << "]: " << payload << '\n';
    }

    ::close(udp_fd);
    return 0;
}