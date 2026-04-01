#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <iostream>
#include <fstream>
#include <vector>

#pragma comment(lib, "ws2_32.lib")  // Підключаємо бібліотеку WinSock

#define PORT 54000  // Порт для підключення до сервера

int main() {
    // Ініціалізація WinSock
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Створення TCP сокета
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    // Налаштування адреси сервера
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1"); // localhost

    // Підключення до сервера
    connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr));

    // Відкриваємо файл для відправки
    std::ifstream file("test.txt", std::ios::binary);
    if (!file) {
        std::cout << "File not found!\n";
        return 1;
    }

    // Читаємо файл у вектор
    std::vector<char> buffer((std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>());

    // Вибір режиму передачі
    int mode;
    std::cout << "1 - send whole file\n2 - send in parts\nChoose: ";
    std::cin >> mode;

    if (mode == 1) {
        // Відправляємо весь файл одним фрагментом
        send(sock, buffer.data(), buffer.size(), 0);
    }
    else {
        // Відправляємо файл частинами
        int parts;
        std::cout << "Enter number of parts: ";
        std::cin >> parts;

        int partSize = buffer.size() / parts;  // розмір кожної частини

        for (int i = 0; i < parts; i++) {
            int start = i * partSize;
            int size = (i == parts - 1) ? buffer.size() - start : partSize;

            // Відправка частини
            send(sock, buffer.data() + start, size, 0);
        }
    }

    std::cout << "File sent!\n";

    // Закриваємо сокет і очищуємо WinSock
    closesocket(sock);
    WSACleanup();
}