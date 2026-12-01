/*
 * client.c - TCP Socket 用戶端（傳送 + 接收）
 *
 * 編譯: gcc -Wall -o client client.c
 * 執行: ./client [server_ip] [port]   (預設 127.0.0.1 8888)
 *
 * 功能: 連線到伺服器，從鍵盤輸入訊息後傳送，並接收伺服器的回應。
 *       輸入 "quit" 結束。
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define DEFAULT_IP   "127.0.0.1"
#define DEFAULT_PORT 8888
#define BUF_SIZE     1024

int main(int argc, char *argv[])
{
    const char *ip = (argc > 1) ? argv[1] : DEFAULT_IP;
    int port       = (argc > 2) ? atoi(argv[2]) : DEFAULT_PORT;

    /* 1. 建立 socket */
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    /* 2. 設定伺服器位址 */
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(port);
    if (inet_pton(AF_INET, ip, &server_addr.sin_addr) <= 0) {
        fprintf(stderr, "無效的 IP 位址: %s\n", ip);
        close(sock); return 1;
    }

    /* 3. 連線 */
    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); close(sock); return 1;
    }
    printf("[Client] 已連線到 %s:%d，輸入訊息 (quit 離開)\n", ip, port);

    /* 4. 傳送 / 接收資料 */
    char msg[BUF_SIZE], buf[BUF_SIZE + 16];
    while (1) {
        printf("> ");
        fflush(stdout);
        if (fgets(msg, sizeof(msg), stdin) == NULL) break;
        msg[strcspn(msg, "\r\n")] = '\0';     /* 去除換行 */
        if (msg[0] == '\0') continue;

        if (send(sock, msg, strlen(msg), 0) < 0) { perror("send"); break; }

        ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            if (n < 0) perror("recv");
            else printf("[Client] 伺服器已關閉連線\n");
            break;
        }
        buf[n] = '\0';
        printf("[Client] 收到: %s\n", buf);

        if (strcmp(msg, "quit") == 0) break;
    }

    /* 5. 關閉 */
    close(sock);
    printf("[Client] 已離線\n");
    return 0;
}
