
#define WIN32_LEAN_AND_MEAN

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#define SIZE 5
#define PORT 8080
#define BUFFER_SIZE 16384

// Queue implementation
int queue[SIZE];

int front = -1;
int rear = -1;
int count = 0;

int nextToken = 101;
int totalServed = 0;
int lastServed = 0;

// Add token to queue
int addToken()
{
    if (count == SIZE)
        return 0;

    if (count == 0)
        front = 0;

    rear = (rear + 1) % SIZE;

    queue[rear] = nextToken;
    nextToken++;

    count++;

    return 1;
}

// Remove token from queue
int serveToken()
{
    if (count == 0)
        return -1;

    lastServed = queue[front];

    front = (front + 1) % SIZE;

    count--;

    totalServed++;

    if (count == 0)
    {
        front = -1;
        rear = -1;
    }

    return lastServed;
}

// Reset queue
void resetQueue()
{
    front = -1;
    rear = -1;
    count = 0;

    nextToken = 101;
    totalServed = 0;
    lastServed = 0;
}

// Generate JSON queue information
void createState(char *json, const char *message)
{
    int i;
    int position;

    sprintf(json,
        "{\"message\":\"%s\","
        "\"count\":%d,"
        "\"capacity\":%d,"
        "\"totalServed\":%d,"
        "\"lastServed\":%d,"
        "\"nextToken\":%d,"
        "\"queue\":[",
        message,
        count,
        SIZE,
        totalServed,
        lastServed,
        count > 0 ? queue[front] : 0
    );

    for (i = 0; i < count; i++)
    {
        position = (front + i) % SIZE;

        char temp[30];

        sprintf(temp, "%d", queue[position]);

        strcat(json, temp);

        if (i < count - 1)
            strcat(json, ",");
    }

    strcat(json, "]}");
}

// Send all data to browser
void sendAll(SOCKET client, const char *data, int length)
{
    int sent = 0;

    while (sent < length)
    {
        int result = send(
            client,
            data + sent,
            length - sent,
            0
        );

        if (result <= 0)
            return;

        sent += result;
    }
}

// Send HTTP response
void sendResponse(
    SOCKET client,
    const char *status,
    const char *type,
    const char *body
)
{
    char header[1024];

    int length = (int)strlen(body);

    sprintf(header,
        "HTTP/1.1 %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %d\r\n"
        "Connection: close\r\n"
        "Cache-Control: no-store\r\n"
        "\r\n",
        status,
        type,
        length
    );

    sendAll(client, header, (int)strlen(header));
    sendAll(client, body, length);
}

// Send HTML, CSS or JavaScript files
void sendFile(SOCKET client, const char *filename)
{
    FILE *file = fopen(filename, "rb");

    if (file == NULL)
    {
        sendResponse(
            client,
            "404 Not Found",
            "text/plain",
            "File not found"
        );

        return;
    }

    fseek(file, 0, SEEK_END);

    long fileSize = ftell(file);

    rewind(file);

    if (fileSize < 0 || fileSize > 1024 * 1024)
    {
        fclose(file);

        sendResponse(
            client,
            "500 Internal Server Error",
            "text/plain",
            "Invalid file size"
        );

        return;
    }

    char *content = malloc((size_t)fileSize + 1);

    if (content == NULL)
    {
        fclose(file);

        sendResponse(
            client,
            "500 Internal Server Error",
            "text/plain",
            "Memory allocation failed"
        );

        return;
    }

    size_t length = fread(content, 1, (size_t)fileSize, file);

    fclose(file);

    const char *type = "text/plain";

    if (strstr(filename, ".html"))
        type = "text/html; charset=utf-8";

    else if (strstr(filename, ".css"))
        type = "text/css; charset=utf-8";

    else if (strstr(filename, ".js"))
        type = "application/javascript; charset=utf-8";

    char header[1024];

    sprintf(header,
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        type,
        length
    );

    sendAll(client, header, (int)strlen(header));
    sendAll(client, content, (int)length);

    free(content);
}

// Process browser requests
void handleRequest(SOCKET client)
{
    char request[BUFFER_SIZE];

    memset(request, 0, sizeof(request));

    int received = 0;

    while (received < BUFFER_SIZE - 1)
    {
        int n = recv(
            client,
            request + received,
            BUFFER_SIZE - 1 - received,
            0
        );

        if (n <= 0)
            return;

        received += n;

        request[received] = '\0';

        if (strstr(request, "\r\n\r\n") != NULL)
            break;
    }

    if (strstr(request, "\r\n\r\n") == NULL)
        return;

    char method[10] = "";
    char path[256] = "";

    sscanf(request, "%9s %255s", method, path);

    // Remove query parameters
    char *query = strchr(path, '?');

    if (query != NULL)
        *query = '\0';

    // Get queue status
    if (strcmp(path, "/api/state") == 0 &&
        strcmp(method, "GET") == 0)
    {
        char json[4096];

        createState(json, "Queue status updated");

        sendResponse(
            client,
            "200 OK",
            "application/json",
            json
        );
    }

    // Add token
    else if (strcmp(path, "/api/add") == 0 &&
             strcmp(method, "POST") == 0)
    {
        char json[4096];

        if (addToken())
        {
            createState(
                json,
                "Token generated successfully!"
            );
        }
        else
        {
            createState(
                json,
                "Queue Overflow! Queue is full."
            );
        }

        sendResponse(
            client,
            "200 OK",
            "application/json",
            json
        );
    }

    // Serve token
    else if (strcmp(path, "/api/serve") == 0 &&
             strcmp(method, "POST") == 0)
    {
        char json[4096];

        if (serveToken() != -1)
        {
            createState(
                json,
                "Student served successfully!"
            );
        }
        else
        {
            createState(
                json,
                "Queue Underflow! Queue is empty."
            );
        }

        sendResponse(
            client,
            "200 OK",
            "application/json",
            json
        );
    }

    // Reset queue
    else if (strcmp(path, "/api/reset") == 0 &&
             strcmp(method, "POST") == 0)
    {
        char json[4096];

        resetQueue();

        createState(
            json,
            "Queue reset successfully!"
        );

        sendResponse(
            client,
            "200 OK",
            "application/json",
            json
        );
    }

    // Website files
    else if (strcmp(path, "/") == 0 &&
             strcmp(method, "GET") == 0)
    {
        sendFile(client, "index.html");
    }

    else if (strcmp(path, "/style.css") == 0 &&
             strcmp(method, "GET") == 0)
    {
        sendFile(client, "style.css");
    }

    else if (strcmp(path, "/script.js") == 0 &&
             strcmp(method, "GET") == 0)
    {
        sendFile(client, "script.js");
    }

    else
    {
        sendResponse(
            client,
            "404 Not Found",
            "text/plain",
            "Page not found"
        );
    }
}

// Main function
int main()
{
    WSADATA wsa;

    SOCKET serverSocket;
    SOCKET clientSocket;

    struct sockaddr_in serverAddress;

    printf("\n====================================\n");
    printf(" COLLEGE CANTEEN TOKEN QUEUE SYSTEM\n");
    printf("====================================\n");

    // Initialize Windows sockets
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        printf("Winsock initialization failed!\n");
        return 1;
    }

    // Create server socket
    serverSocket = socket(
        AF_INET,
        SOCK_STREAM,
        IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET)
    {
        printf("Socket creation failed!\n");

        WSACleanup();

        return 1;
    }

    memset(&serverAddress, 0, sizeof(serverAddress));

    serverAddress.sin_family = AF_INET;

    // Local computer only
    serverAddress.sin_addr.s_addr =
        htonl(INADDR_LOOPBACK);

    serverAddress.sin_port = htons(PORT);

    // Bind server
    if (bind(
        serverSocket,
        (struct sockaddr *)&serverAddress,
        sizeof(serverAddress)
    ) == SOCKET_ERROR)
    {
        printf("Port 8080 is unavailable!\n");

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    // Listen for browser requests
    if (listen(serverSocket, 10) == SOCKET_ERROR)
    {
        printf("Server listening failed!\n");

        closesocket(serverSocket);
        WSACleanup();

        return 1;
    }

    printf("\nServer started successfully.\n");

    printf("\nWebsite: http://127.0.0.1:8080\n");

    printf("\nKeep this terminal running.");
    printf("\nPress Ctrl+C to stop.\n\n");

    // Accept browser connections
    while (1)
    {
        clientSocket = accept(
            serverSocket,
            NULL,
            NULL
        );

        if (clientSocket == INVALID_SOCKET)
            continue;

        handleRequest(clientSocket);

        closesocket(clientSocket);
    }

    closesocket(serverSocket);

    WSACleanup();

    return 0;
}
