#include <winsock2.h>
#include <iostream>
#include <fstream>

#pragma comment(lib, "ws2_32.lib")  // Підключаємо WinSock бібліотеку

#define PORT 54000  // Порт для серверу

// Функція обробки клієнта
void handleClient(SOCKET clientSocket) {
    char buffer[1024];
    std::ofstream out("received.txt", std::ios::binary);  // Файл для запису прийнятих даних

    int bytes;
    // Прийом даних у циклі, поки клієнт не закриє з'єднання
    while ((bytes = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        out.write(buffer, bytes);  // Записуємо отримані байти у файл
    }

    out.close();               // Закриваємо файл
    closesocket(clientSocket); // Закриваємо сокет клієнта

    std::cout << "File received!\n";

    // Відкриваємо отриманий файл у Notepad
    system("notepad received.txt");
}

int main() {
    // Ініціалізація WinSock
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Створення серверного TCP сокета
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    // Налаштування адреси сервера
    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    // Прив'язка сокета до порта
    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 5);  // Початок прослуховування порта

    std::cout << "Server started...\n";

    // Циклічний accept() — сервер чекає підключень нескінченно
    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);

        if (clientSocket != INVALID_SOCKET) {
            std::cout << "Client connected!\n";
            handleClient(clientSocket); // Обробка клієнта
        }
    }

    // Закриття серверного сокета (насправді тут ніколи не дійде)
    closesocket(serverSocket);
    WSACleanup();
}