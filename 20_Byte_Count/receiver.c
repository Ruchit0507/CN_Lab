
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define PORT 8080
#define SIZE 4096

int main() {
  int server_fd, client_fd;
  struct sockaddr_in server;
  char received[SIZE];
  int i = 0, count, frame_no = 1;

  server_fd = socket(AF_INET, SOCK_STREAM, 0);

  server.sin_family = AF_INET;
  server.sin_port = htons(PORT);
  server.sin_addr.s_addr = INADDR_ANY;

  bind(server_fd, (struct sockaddr *)&server, sizeof(server));
  listen(server_fd, 1);

  printf("Receiver waiting for sender...\n");

  client_fd = accept(server_fd, NULL, NULL);

  while (i < SIZE - 1) {
    char ch;
    int n = recv(client_fd, &ch, 1, 0);

    if (n <= 0 || ch == '\0')
      break;

    received[i++] = ch;
  }
  received[i] = '\0';

  printf("Received framed data: %s\n", received);
  printf("Extracted frames:\n");

  i = 0;

  while (received[i] != '\0') {
    count = received[i] - '0';

    if (count < 1 || i + count >= strlen(received)) {
      printf("Invalid frame!\n");
      break;
    }

    printf("Frame %d data: ", frame_no++);

    for (int j = i + 1; j <= i + count; j++)
      printf("%c", received[j]);

    printf("\n");

    i += count + 1;
  }

  close(client_fd);
  close(server_fd);

  return 0;
}

