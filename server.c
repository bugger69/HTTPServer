#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

int main() {
    WSADATA wsaData;
    SOCKET listenSocket;
    struct sockaddr_in serverAddress;
    int result;

    result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(80);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (result != 0) {
        fprintf(stderr, "WSAStartup failed: %d\n", result);
        return 1;
    }

    if (listenSocket == INVALID_SOCKET) {
        fprintf(stderr, "socket failed: %d\n", WSAGetLastError());
        goto exit;
    }

    if (bind(listenSocket, (struct sockaddr *)&serverAddress,
         (int)sizeof(serverAddress)) == SOCKET_ERROR) {
        fprintf(stderr, "bind failed: %d\n", WSAGetLastError());
        goto exit;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        fprintf(stderr, "listen failed: %d\n", WSAGetLastError());
        goto exit;
    }

    while (1) {
        struct sockaddr_in clientAddress;
        int clientAddressLength = sizeof(clientAddress);
        SOCKET clientSocket = accept(
            listenSocket,
            (struct sockaddr *)&clientAddress,
            &clientAddressLength
        );
        if (clientSocket == INVALID_SOCKET) {
            fprintf(stderr, "accept failed: %d\n", WSAGetLastError());
        } else {
            
            closesocket(clientSocket);
        }
    }

exit:
    // closing socket before exit
    if (closesocket(listenSocket) == SOCKET_ERROR) {
        fprintf(stderr, "closesocket failed: %d\n", WSAGetLastError());
    }

    // calling cleanup before exit
    if (WSACleanup() == SOCKET_ERROR) {
        fprintf(stderr, "WSACleanup failed: %d\n", WSAGetLastError());
        return 1;
    }
    return 0;
}