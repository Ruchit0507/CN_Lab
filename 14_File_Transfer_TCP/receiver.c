
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define PORT 9000
#define CHUNK 1024
#define MAX_FILENAME 256

// Receive exact number of bytes
int recvAll(int sock, void *buffer, size_t size)
{
    size_t total = 0;
    while (total < size)
    {
        ssize_t n = recv(sock, (char *)buffer + total,
                         size - total, 0);
        if (n <= 0)
            return 0;
        total += n;
    }
    return 1;
}

// Convert file size from 8 bytes
uint64_t decodeSize(unsigned char b[8])
{
    uint64_t size = 0;
    for (int i = 0; i < 8; i++)
        size = (size << 8) | b[i];
    return size;
}

int main()
{
    int server, client;
    struct sockaddr_in addr;

    char filename[MAX_FILENAME];
    char buffer[CHUNK];
    unsigned char sizebuf[8];
    uint64_t fileSize, received = 0;

    mkdir("received_files", 0755);

    server = socket(AF_INET, SOCK_STREAM, 0);

    if (server < 0)
    {
        perror("Socket error");
        return 1;
    }

    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR,
               &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (struct sockaddr *)&addr,
             sizeof(addr)) < 0)
    {
        perror("Bind failed");
        close(server);
        return 1;
    }

    if (listen(server, 5) < 0)
    {
        perror("Listen failed");
        close(server);
        return 1;
    }

    printf("TCP Receiver waiting on port %d...\n", PORT);

    client = accept(server, NULL, NULL);

    if (client < 0)
    {
        perror("Accept failed");
        close(server);
        return 1;
    }

    printf("Sender connected!\n");

    // Receive filename
    if (!recvAll(client, filename, sizeof(filename)))
        goto error;

    filename[MAX_FILENAME - 1] = '\0';

    // Validate filename
    if (filename[0] == '\0' ||
        strchr(filename, '/') ||
        strchr(filename, '\\') ||
        strstr(filename, ".."))
        goto error;

    // Receive file size
    if (!recvAll(client, sizebuf, 8))
        goto error;

    fileSize = decodeSize(sizebuf);

    if (fileSize > 1000000000ULL)
        goto error;

    char output[300];
    snprintf(output, sizeof(output),
             "received_files/%s", filename);

    FILE *fp = fopen(output, "wb");

    if (fp == NULL)
    {
        perror("File creation failed");
        goto error;
    }

    printf("Receiving: %s\n", filename);
    printf("File size: %llu bytes\n",
           (unsigned long long)fileSize);

    // Receive file data
    while (received < fileSize)
    {
        size_t remaining = (size_t)(fileSize - received);
        size_t amount = remaining < CHUNK ? remaining : CHUNK;

        ssize_t n = recv(client, buffer, amount, 0);

        if (n <= 0)
        {
            printf("Transfer interrupted!\n");
            fclose(fp);
            remove(output);
            goto error;
        }

        if (fwrite(buffer, 1, n, fp) != (size_t)n)
        {
            perror("File write failed");
            fclose(fp);
            remove(output);
            goto error;
        }

        received += n;

        printf("Received: %llu bytes\n",
               (unsigned long long)received);
    }

    fclose(fp);

    printf("\nFile received successfully!\n");
    printf("Saved at: %s\n", output);

    close(client);
    close(server);
    return 0;

error:
    printf("File transfer failed!\n");
    close(client);
    close(server);
    return 1;
}
