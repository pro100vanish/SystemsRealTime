#include <arpa/inet.h>
#include <iostream>
#include <netinet/in.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

int main() {
    constexpr const char* kServerIp = "127.0.0.1";
    constexpr int kServerPort = 54000;

    int send_fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (send_fd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_in dest_addr{};
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(kServerPort);
    if (::inet_pton(AF_INET, kServerIp, &dest_addr.sin_addr) <= 0) {
        std::cerr << "Некорректный IP-адрес сервера\n";
        ::close(send_fd);
        return 1;
    }

    std::cout << "UDP-клиент готов\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line) || line.empty()) {
            break;
        }

        ssize_t sent = ::sendto(
            send_fd,
            line.data(),
            line.size(),
            0,
            reinterpret_cast<const sockaddr*>(&dest_addr),
            sizeof(dest_addr));

        if (sent < 0) {
            std::perror("sendto");
        }
    }

    ::close(send_fd);
    return 0;
}