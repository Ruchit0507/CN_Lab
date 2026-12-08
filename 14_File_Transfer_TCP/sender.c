
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 9000
#define CHUNK 1024
#define MAX_FILENAME 256

// Send exact number of bytes
int sendAll(int sock, const void *buffer, size_t size)
{
    size_t total = 0;

    while (total < size)
    {
        ssize_t n = send(sock, (const char *)buffer + total,
                         size - total, 0);
        if (n <= 0)
            return 0;

        total += n;
    }
    return 1;
}

// Convert file size into 8 bytes
void encodeSize(uint64_t size, unsigned char b[8])
{
    for (int i = 7; i >= 0; i--)
    {
        b[i] = size & 0xFF;
        size >>= 8;
    }
}

int main()
{
    int sock;
    struct sockaddr_in server;

    FILE *fp;
    char filepath[512];
    char filename[MAX_FILENAME] = {0};
    char buffer[CHUNK];
    unsigned char sizebuf[8];

    printf("TCP FILE TRANSFER - SENDER\n");
    printf("Enter file path: ");

    if (scanf("%511s", filepath) != 1)
        return 1;

    fp = fopen(filepath, "rb");

    if (fp == NULL)
    {
        perror("File not found");
        return 1;
    }

    // Extract filename
    const char *base = strrchr(filepath, '/');
    base = (base == NULL) ? filepath : base + 1;

    if (strlen(base) == 0 || strlen(base) >= MAX_FILENAME ||
        strchr(base, '\\') || strstr(base, ".."))
    {
        printf("Invalid filename!\n");
        fclose(fp);
        return 1;
    }

    strcpy(filename, base);

    // Calculate file size
    fseek(fp, 0, SEEK_END);
    long fileSize = ftell(fp);
    rewind(fp);

    if (fileSize < 0)
    {
        printf("Invalid file size!\n");
        fclose(fp);
        return 1;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("Socket failed");
        fclose(fp);
        return 1;
    }

    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);

    // Same computer: 127.0.0.1
    // Different computer: use receiver's IP
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    if (connect(sock, (struct sockaddr *)&server,
                sizeof(server)) < 0)
    {
        perror("Connection failed");
        fclose(fp);
        close(sock);
        return 1;
    }

    printf("Connected to receiver!\n");

    // Send filename
    if (!sendAll(sock, filename, sizeof(filename)))
        goto error;

    // Send file size
    encodeSize((uint64_t)fileSize, sizebuf);

    if (!sendAll(sock, sizebuf, 8))
        goto error;

    printf("Sending file: %s\n", filename);

    // Send file data
    size_t n;
    uint64_t sent = 0;

    while ((n = fread(buffer, 1, CHUNK, fp)) > 0)
    {
        if (!sendAll(sock, buffer, n))
            goto error;

        sent += n;

        printf("Sent: %llu bytes\n",
               (unsigned long long)sent);
    }

    if (ferror(fp))
        goto error;

    printf("\nFile transferred successfully!\n");

    fclose(fp);
    close(sock);
    return 0;

error:
    printf("Transfer failed!\n");
    fclose(fp);
    close(sock);
    return 1;
}
