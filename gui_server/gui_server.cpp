#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <windows.h>
#include <ws2tcpip.h>
#include <fstream>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")  // Підключення бібліотеки WinSock

#define PORT 54000
#define WM_SOCKET (WM_USER + 1)       // Власне повідомлення для подій сокета

SOCKET listenSocket;                 // Сокет сервера
SOCKET clientSocket;                 // Сокет клієнта
std::ofstream out("received.txt", std::ios::binary); // Файл для прийому даних

// Для збереження статусу у вікні
std::wstring windowStatus = L"Waiting for client...";

// Функція для оновлення тексту заголовку вікна
void UpdateWindowText(HWND hwnd) {
    SetWindowText(hwnd, windowStatus.c_str());
}

// Обробка повідомлень вікна
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {

    case WM_SOCKET:  // Події сокета
    {
        SOCKET s = (SOCKET)wParam;

        switch (WSAGETSELECTEVENT(lParam)) {

        case FD_ACCEPT:  // Новий клієнт підключився
        {
            clientSocket = accept(s, NULL, NULL);  // Приймаємо підключення
            std::cout << "Client connected\n";
            windowStatus = L"Client connected";     // Оновлюємо статус у вікні
            UpdateWindowText(hwnd);

            // Реєструємо клієнтський сокет на події READ та CLOSE
            WSAAsyncSelect(clientSocket, hwnd, WM_SOCKET, FD_READ | FD_CLOSE);
            break;
        }

        case FD_READ:  // Прихід даних від клієнта
        {
            char buffer[1024];
            int bytes = recv(s, buffer, sizeof(buffer), 0);

            if (bytes > 0) {
                out.write(buffer, bytes);  // Записуємо в файл
                std::cout << "Receiving data: " << bytes << " bytes\n";

                // Оновлюємо статус у вікні
                windowStatus = L"Receiving data: " + std::to_wstring(bytes) + L" bytes";
                UpdateWindowText(hwnd);
            }
            break;
        }

        case FD_CLOSE:  // Клієнт відключився
        {
            std::cout << "Client disconnected\n";
            windowStatus = L"Client disconnected. File saved!";
            UpdateWindowText(hwnd);

            out.close();            // Закриваємо файл
            closesocket(s);         // Закриваємо клієнтський сокет

            // Відкриваємо отриманий файл
            system("notepad received.txt");

            break;
        }
        }
        break;
    }

    case WM_DESTROY:  // Закриття вікна
        closesocket(listenSocket); // Закриваємо серверний сокет
        WSACleanup();              // Очищаємо WinSock
        PostQuitMessage(0);        // Завершуємо цикл повідомлень
        return 0;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }

    return 0;
}

// Точка входу GUI програми
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {

    // Ініціалізація WinSock
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        MessageBox(NULL, L"WSAStartup failed", L"Error", MB_OK);
        return 1;
    }

    // Створення серверного сокета
    listenSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)); // Прив'язка до порта
    listen(listenSocket, 5);  // Початок прослуховування

    // Створення вікна
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"SocketWindow";

    RegisterClass(&wc);

    HWND hwnd = CreateWindowEx(
        0,
        L"SocketWindow",
        L"Async Socket Server",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 150,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindowText(hwnd);  // Показуємо початковий статус

    // Один виклик WSAAsyncSelect для серверного сокета
    WSAAsyncSelect(listenSocket, hwnd, WM_SOCKET, FD_ACCEPT);

    std::cout << "Server started...\n";

    // Основний цикл повідомлень вікна
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}