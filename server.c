#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include <stdint.h>
#include <winsock2.h>
#include <ws2tcpip.h>

char* getFileContents(char* filename, long *outsize) {
    FILE *file = fopen(filename, "rb");

    if (file == NULL) {
        perror("fopen");
        *outsize = -1;
        return NULL;
        /* Handle the error */
    }

    if (fseek(file, 0, SEEK_END) != 0) {
        perror("fseek");
        fclose(file);
        *outsize = -1;
        return NULL;
        /* Handle the error */
    }

    long fileSize = ftell(file);
    if (fileSize == -1L) {
        perror("ftell");
        fclose(file);
        *outsize = -1;
        return NULL;
        /* Handle the error */
    }

    if (fseek(file, 0, SEEK_SET) != 0) {
        perror("fseek");
        fclose(file);
        *outsize = -1;
        return NULL;
        /* Handle the error */
    }

    char* html = malloc(fileSize + 1);

    if (html == NULL) {
        perror("malloc");
        *outsize = -1;
        return NULL;
        /* Handle the error */
    }

    long bytesRead = fread(html, 1, fileSize, file);

    if (bytesRead != fileSize) {
        fprintf(stderr, "Could not read the entire file\n");
        free(html);
        *outsize = -1;
        return NULL;
        /* Handle the error */
    } else {
        *outsize = (long)bytesRead;
    }

    fclose(file);
    return html;
}

int serveClient(SOCKET clientSocket) {
    char buffer[4096];
    char headers[256];
    char errHd[256];
    const char *body = "File not found";
    long outsize;
    const char* response;
    int headerLength;
    int errHeadSize;
    
    if (clientSocket == INVALID_SOCKET) {
        fprintf(stderr, "accept failed: %d\n", WSAGetLastError());
    } else {
        int received = recv(clientSocket, buffer, (int)sizeof(buffer), 0);
        if (received == SOCKET_ERROR) {
            fprintf(stderr, "recv failed: %d\n", WSAGetLastError());
        } else if (received == 0) {
            // The client closed the connection.
            fprintf(stderr, "recv failed: The client closed the connection.\n");
        } else {
            // buffer contains received bytes, but is not automatically null-terminated.
            int sent;
            char method[16];
            char target[2048];
            char version[16];
            char* filename;
            buffer[received] = '\0';
            if (sscanf(buffer, "%15s %2047s %15s", method, target, version) == 3) {
                target[strcspn(target, "?#")] = '\0';  // Remove query or fragment

                filename = strrchr(target, '/');
                filename = filename ? filename + 1 : target;
                filename = filename == NULL || filename[0] == '\0' ? "index.html" : filename;

                 printf("Filename: %s\n", filename);
            }
            response = getFileContents(filename, &outsize);
            headerLength = snprintf(
                headers, sizeof(headers),
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/html; charset=utf-8\r\n"
                "Content-Length: %ld\r\n"
                "Connection: close\r\n"
                "\r\n",
                outsize
            );
            errHeadSize = snprintf(
                errHd, sizeof(errHd),
                "HTTP/1.1 404 Not Found\r\n"
                "Content-Type: text/plain\r\n"
                "Content-Length: %zu\r\n"
                "Connection: close\r\n"
                "\r\n",
                strlen(body)
            );

            if(response != NULL && outsize > 0) {
                sent = send(clientSocket, headers, headerLength, 0);
                sent = send(
                    clientSocket,
                    response,
                    (int)outsize,
                    0
                );
            } else {
                sent = send(clientSocket, errHd, errHeadSize, 0);
                sent = send(clientSocket, body, (int)strlen(body), 0);
            }

            if (sent == SOCKET_ERROR) {
                fprintf(stderr, "send failed: %d\n", WSAGetLastError());
            }
        }
        closesocket(clientSocket);
    }
}

static unsigned __stdcall serveClientThread(void *arg) {
    SOCKET clientSocket = (SOCKET)(uintptr_t)arg;
    serveClient(clientSocket);
    return 0;
}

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
        
        fprintf(stdout, "Server running on port 80\n");
        SOCKET clientSocket = accept(
            listenSocket,
            (struct sockaddr *)&clientAddress,
            &clientAddressLength
        );
        if (clientSocket == INVALID_SOCKET) {
            fprintf(stderr, "accept failed: %d\n", WSAGetLastError());
            continue;
        }
        uintptr_t thread = _beginthreadex(
            NULL, 0, serveClientThread,
            (void *)(uintptr_t)clientSocket, 0, NULL
        );
        if (thread == 0) {
            fprintf(stderr, "Could not create client thread\n");
            closesocket(clientSocket);
        } else {
            CloseHandle((HANDLE)thread);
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