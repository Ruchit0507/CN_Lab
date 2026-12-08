
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define MAXV 50
#define MAXE 500
#define INF LLONG_MAX

struct Edge {
    int u, v, w;
};

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(client);

    char message[4096];
    int V, E, source;

    struct Edge edges[MAXE];

    long long dist[MAXV], newDist[MAXV];
    int parent[MAXV], newParent[MAXV];

    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = INADDR_ANY;

    bind(server_fd, (struct sockaddr *)&server, sizeof(server));
    listen(server_fd, 1);

    printf("Waiting for sender...\n");

    client_fd = accept(server_fd, (struct sockaddr *)&client, &len);

    int n = recv(client_fd, message, sizeof(message) - 1, 0);

    if (n <= 0) {
        close(client_fd);
        close(server_fd);
        return 0;
    }

    message[n] = '\0';

    char *token = strtok(message, " ");
    if (token == NULL) return 0;
    sscanf(token, "%d", &V);

    token = strtok(NULL, " ");
    if (token == NULL) return 0;
    sscanf(token, "%d", &E);

    if (V < 1 || V > MAXV || E < 0 || E > MAXE) {
        printf("Invalid graph size.\n");
        close(client_fd);
        close(server_fd);
        return 0;
    }

    for (int i = 0; i < E; i++) {
        token = strtok(NULL, " ");
        if (token == NULL) return 0;
        sscanf(token, "%d", &edges[i].u);

        token = strtok(NULL, " ");
        if (token == NULL) return 0;
        sscanf(token, "%d", &edges[i].v);

        token = strtok(NULL, " ");
        if (token == NULL) return 0;
        sscanf(token, "%d", &edges[i].w);

        if (edges[i].u < 0 || edges[i].u >= V ||
            edges[i].v < 0 || edges[i].v >= V) {
            printf("Invalid edge.\n");
            close(client_fd);
            close(server_fd);
            return 0;
        }
    }

    token = strtok(NULL, " ");
    if (token == NULL) return 0;
    sscanf(token, "%d", &source);

    if (source < 0 || source >= V) {
        printf("Invalid source vertex.\n");
        close(client_fd);
        close(server_fd);
        return 0;
    }

    for (int i = 0; i < V; i++) {
        dist[i] = INF;
        parent[i] = -1;
    }

    dist[source] = 0;

    printf("\nSource Vertex: %d\n", source);

    for (int i = 1; i < V; i++) {

        for (int j = 0; j < V; j++) {
            newDist[j] = dist[j];
            newParent[j] = parent[j];
        }

        for (int j = 0; j < E; j++) {
            int u = edges[j].u;
            int v = edges[j].v;
            int w = edges[j].w;

            if (dist[u] != INF && dist[u] + w < newDist[v]) {
                newDist[v] = dist[u] + w;
                newParent[v] = u;
            }
        }

        printf("\n========== ITERATION %d ==========\n", i);

        printf("%-12s %-15s %-15s %-15s\n",
               "Destination", "Old Distance",
               "New Distance", "Predecessor");

        for (int j = 0; j < V; j++) {
            printf("%-12d ", j);

            if (dist[j] == INF)
                printf("%-15s ", "INF");
            else
                printf("%-15lld ", dist[j]);

            if (newDist[j] == INF)
                printf("%-15s ", "INF");
            else
                printf("%-15lld ", newDist[j]);

            if (newParent[j] == -1)
                printf("%-15s\n", "-");
            else
                printf("%-15d\n", newParent[j]);
        }

        for (int j = 0; j < V; j++) {
            dist[j] = newDist[j];
            parent[j] = newParent[j];
        }
    }

    int negativeCycle = 0;

    for (int j = 0; j < E; j++) {
        int u = edges[j].u;
        int v = edges[j].v;
        int w = edges[j].w;

        if (dist[u] != INF && dist[u] + w < dist[v]) {
            negativeCycle = 1;
            break;
        }
    }

    printf("\n========== FINAL ROUTING TABLE ==========\n");

    printf("%-12s %-15s %-15s\n",
           "Destination", "Distance", "Predecessor");

    if (negativeCycle) {
        printf("Negative-weight cycle detected!\n");
    } else {
        for (int i = 0; i < V; i++) {
            printf("%-12d ", i);

            if (dist[i] == INF)
                printf("%-15s ", "INF");
            else
                printf("%-15lld ", dist[i]);

            if (parent[i] == -1)
                printf("%-15s\n", "-");
            else
                printf("%-15d\n", parent[i]);
        }
    }

    close(client_fd);
    close(server_fd);

    return 0;
}
