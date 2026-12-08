
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define MAXV 20
#define INF 999999

int main() {
    int serverSocket, clientSocket;
    struct sockaddr_in server, client;

    char message[4096];
    char *token;

    int V, E, source;
    int graph[MAXV][MAXV];
    int visited[MAXV];
    int dist[MAXV];
    int parent[MAXV];

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (struct sockaddr *)&server, sizeof(server));
    listen(serverSocket, 5);

    printf("Waiting for sender...\n");

    socklen_t len = sizeof(client);
    clientSocket = accept(serverSocket, (struct sockaddr *)&client, &len);

    recv(clientSocket, message, sizeof(message), 0);

    token = strtok(message, " ");
    V = atoi(token);

    token = strtok(NULL, " ");
    E = atoi(token);

    if (V <= 0 || V > MAXV || E < 0) {
        printf("Invalid graph input.\n");
        close(clientSocket);
        close(serverSocket);
        return 0;
    }

    for (int i = 0; i < V; i++) {
        for (int j = 0; j < V; j++) {
            if (i == j)
                graph[i][j] = 0;
            else
                graph[i][j] = INF;
        }
    }

    for (int i = 0; i < E; i++) {
        token = strtok(NULL, " ");
        int u = atoi(token);

        token = strtok(NULL, " ");
        int v = atoi(token);

        token = strtok(NULL, " ");
        int w = atoi(token);

        if (u < 0 || u >= V || v < 0 || v >= V || w < 0) {
            printf("Invalid link input.\n");
            close(clientSocket);
            close(serverSocket);
            return 0;
        }

        graph[u][v] = w;
        graph[v][u] = w;
    }

    token = strtok(NULL, " ");
    source = atoi(token);

    if (source < 0 || source >= V) {
        printf("Invalid source router.\n");
        close(clientSocket);
        close(serverSocket);
        return 0;
    }

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        visited[i] = 0;
        parent[i] = -1;
    }

    dist[source] = 0;

    
printf("\nLINK STATE ROUTING - DIJKSTRA ALGORITHM\n");

for (int count = 1; count <= V; count++) {

    int min = INF;
    int u = -1;

    for (int i = 0; i < V; i++) {
        if (visited[i] == 0 && dist[i] < min) {
            min = dist[i];
            u = i;
        }
    }

    if (u == -1)
        break;

    visited[u] = 1;

    for (int v = 0; v < V; v++) {
        if (visited[v] == 0 && graph[u][v] != INF &&
            dist[u] + graph[u][v] < dist[v]) {

            dist[v] = dist[u] + graph[u][v];
            parent[v] = u;
        }
    }

    printf("\nITERATION %d\n", count);
    printf("Selected Router: %d\n", u);

    printf("--------------------------------------\n");
    printf("Router\tDistance\tPredecessor\n");

    for (int i = 0; i < V; i++) {

        printf("%d\t", i);

        if (dist[i] == INF)
            printf("INF\t\t");
        else
            printf("%d\t\t", dist[i]);

        if (parent[i] == -1)
            printf("-\n");
        else
            printf("%d\n", parent[i]);
    }

    printf("--------------------------------------\n");
}

printf("\nFINAL ROUTING TABLE\n");
printf("Router\tDistance\tPredecessor\n");

for (int i = 0; i < V; i++) {
    printf("%d\t", i);

    if (dist[i] == INF)
        printf("INF\t\t");
    else
        printf("%d\t\t", dist[i]);

    if (parent[i] == -1)
        printf("-\n");
    else
        printf("%d\n", parent[i]);
}

    close(clientSocket);
    close(serverSocket);

    return 0;
}
