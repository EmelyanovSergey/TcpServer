#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <atomic>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #define SOCKET int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define closesocket close
#endif

const int PORT = 9876;
const int BUFFER_SIZE = 1024;
const int BACKLOG = 10;

std::mutex consoleMutex;
std::atomic<bool> serverRunning(true);

bool initNetworking() {
#ifdef _WIN32
    WSADATA wsaData;
    return WSAStartup(MAKEWORD(2, 2), &wsaData) == 0;
#else
    return true;
#endif
}

void cleanupNetworking() {
#ifdef _WIN32
    WSACleanup();
#endif
}

void handleClient(SOCKET clientSocket, std::string clientInfo) {
    {
        std::lock_guard<std::mutex> lock(consoleMutex);
        std::cout << "[" << clientInfo << "] Connected" << std::endl;
    }

    char buffer[BUFFER_SIZE];
    int bytesReceived;

    while (serverRunning && (bytesReceived = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0)) > 0) {
        buffer[bytesReceived] = '\0';
        std::lock_guard<std::mutex> lock(consoleMutex);
        std::cout << "[" << clientInfo << "] " << buffer;
    }

    {
        std::lock_guard<std::mutex> lock(consoleMutex);
        std::cout << "[" << clientInfo << "] Disconnected" << std::endl;
    }

    closesocket(clientSocket);
}

int main() {
    if (!initNetworking()) {
        std::cerr << "Failed to initialize networking" << std::endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Failed to create socket" << std::endl;
        cleanupNetworking();
        return 1;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Failed to bind socket to port " << PORT << std::endl;
        closesocket(serverSocket);
        cleanupNetworking();
        return 1;
    }

    if (listen(serverSocket, BACKLOG) == SOCKET_ERROR) {
        std::cerr << "Failed to listen on socket" << std::endl;
        closesocket(serverSocket);
        cleanupNetworking();
        return 1;
    }

    std::cout << "Server listening on port " << PORT << std::endl;
    std::cout << "Press Enter to stop the server..." << std::endl;

    std::vector<std::thread> clientThreads;

    std::thread acceptThread([&]() {
        while (serverRunning) {
            fd_set readSet;
            FD_ZERO(&readSet);
            FD_SET(serverSocket, &readSet);

            timeval timeout;
            timeout.tv_sec = 1;
            timeout.tv_usec = 0;

            int selectResult = select((int)serverSocket + 1, &readSet, nullptr, nullptr, &timeout);

            if (selectResult > 0 && FD_ISSET(serverSocket, &readSet)) {
                sockaddr_in clientAddr{};
                int clientAddrSize = sizeof(clientAddr);
                SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrSize);

                if (clientSocket == INVALID_SOCKET) {
                    continue;
                }

                char clientIP[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
                std::string clientInfo = std::string(clientIP) + ":" + std::to_string(ntohs(clientAddr.sin_port));

                clientThreads.emplace_back(handleClient, clientSocket, clientInfo);
                clientThreads.back().detach();
            }
        }
    });

    std::cin.get();

    serverRunning = false;
    acceptThread.join();

    closesocket(serverSocket);
    cleanupNetworking();

    std::cout << "Server stopped" << std::endl;
    return 0;
}
