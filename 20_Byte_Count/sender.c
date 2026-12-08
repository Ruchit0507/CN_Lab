
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define PORT 8080
#define SIZE 4096

int main() {
  int sock, frames, i;
  struct sockaddr_in server;
  char data[256], final[SIZE] = "";
  char frame[300];

  printf("Enter number of frames: ");
  scanf("%d", &frames);

  for (i = 0; i < frames; i++) {
    printf("Enter data bits for frame %d: ", i + 1);
    scanf("%255s", data);

    // Count includes only data characters
    sprintf(frame, "%d%s", (int)strlen(data), data);
    strcat(final, frame);
  }

  printf("Final framed data: %s\n", final);

  sock = socket(AF_INET, SOCK_STREAM, 0);

  server.sin_family = AF_INET;
  server.sin_port = htons(PORT);
  server.sin_addr.s_addr = inet_addr("127.0.0.1");

  connect(sock, (struct sockaddr *)&server, sizeof(server));

  send(sock, final, strlen(final) + 1, 0);

  printf("Data sent to receiver.\n");

  close(sock);
  return 0;
}

