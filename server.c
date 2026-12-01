/*
 * server.c - TCP Socket 伺服器（接收 + 回傳）
 *
 * 編譯: gcc -Wall -o server server.c
 * 執行: ./server [port]        (預設 port 8888)
 *
 * 功能: 等待用戶端連線，接收訊息並印出，再將訊息回傳 (echo) 給用戶端。
 *       用戶端送出 "quit" 時結束該連線，伺服器繼續等待下一個連線。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define DEFAULT_PORT 8888
#define BUF_SIZE     1024

int main(int argc, char *argv[])
{
    int port = (argc > 1) ? atoi(argv[1]) : DEFAULT_PORT;

    /* 1. 建立 socket */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); return 1; }

    /* 允許位址重複使用，避免重啟時出現 "Address already in use" */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    /* 2. 綁定 IP 與 port */
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);   /* 接受任何網卡的連線 */
    addr.sin_port        = htons(port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(server_fd); return 1;
    }

    /* 3. 開始監聽 */
    if (listen(server_fd, 5) < 0) {
        perror("listen"); close(server_fd); return 1;
    }
    printf("[Server] 監聽 port %d 中...\n", port);

    while (1) {
        /* 4. 接受連線 */
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0) { perror("accept"); continue; }

        printf("[Server] 用戶端已連線: %s:%d\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

        /* 5. 接收 / 傳送資料 */
        char buf[BUF_SIZE];
        ssize_t n;
        while ((n = recv(client_fd, buf, sizeof(buf) - 1, 0)) > 0) {
            buf[n] = '\0';
            printf("[Server] 收到: %s\n", buf);

            /* 回傳給用戶端 */
            char reply[BUF_SIZE + 16];
            int len = snprintf(reply, sizeof(reply), "Echo: %s", buf);
            if (send(client_fd, reply, len, 0) < 0) { perror("send"); break; }

            if (strcmp(buf, "quit") == 0) break;
        }
        if (n < 0) perror("recv");

        printf("[Server] 用戶端已離線\n");
        close(client_fd);
    }

    close(server_fd);
    return 0;
}
