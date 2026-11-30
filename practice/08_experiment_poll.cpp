/*
I/Oモデルとは？
プログラムが入出力を行う際に、OS(カーネル）ちどのようにやり取りし、処理の待機や官僚をどのように扱うかを定めた方式のこと

1. ブロッキングI/O
2. 非ブロッキングI/O
3. I/Oの多重化(selectとpoll)
4. シグナル駆動I/O(SIGIO)
5. 非同期I/O(Posix.1のaio_関数群)

システムレベルI/O
->何を要求するか

I/Oモデル
-> その要求に伴う待機と完了をどう扱うか



*/

/*
struct pollfd
{
	int fd;
	short events;
	short revents;
}

fd ->監視したいファイルディスクリプタ
events -> ユーザが監視したいイベントを指定する　　ユーザからカーネルへの要求
revents -> カーネルが実際に発生したイベントを返す　カーネルからユーザへの回答
*/


#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

int main(void)
{
    int server_fd;
    int yes = 1;

    struct sockaddr_in server_addr;

    // STEP1: socket()
    server_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_fd == -1)
    {
        perror("socket");
        return 1;
    }

    // STEP2: setsockopt()
    if (setsockopt(server_fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &yes, sizeof(yes)) == -1)
    {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    // STEP3: bind()
    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    server_addr.sin_port = htons(6667);

    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) == -1)
    {
        perror("bind");
        close(server_fd);
        return 1;
    }

    // STEP4: listen()
    if (listen(server_fd, 5) == -1)
    {
        perror("listen");
        close(server_fd);
        return 1;
    }

    printf("===== SERVER READY =====\n");
    printf("Server fd   : %d\n", server_fd);
    printf("Server IP   : 127.0.0.1\n");
    printf("Server port : 6667\n");

    // STEP5: Initialize pollfd
    struct pollfd fds[1];

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    fds[0].revents = 0;

    printf("\n===== BEFORE POLL =====\n");
    printf("fd      : %d\n", fds[0].fd);
    printf("events  : 0x%04x\n", (unsigned int)fds[0].events);
    printf("revents : 0x%04x\n", (unsigned int)fds[0].revents);

    printf("\nWaiting for an event...\n");

    // STEP6: poll()
    int nready = poll(fds, 1, -1);

    if (nready == -1)
    {
        perror("poll");
        close(server_fd);
        return 1;
    }

    printf("\n===== AFTER POLL =====\n");
    printf("nready  : %d\n", nready);
    printf("fd      : %d\n", fds[0].fd);
    printf("events  : 0x%04x\n", (unsigned int)fds[0].events);
    printf("revents : 0x%04x\n", (unsigned int)fds[0].revents);

    // STEP7: Check returned events
    if (fds[0].revents & POLLIN)
    {
        printf("POLLIN detected on server socket!\n");
    }

    // STEP8: Close socket
    printf("\nPress ENTER to close the socket.\n");

    getchar();

    close(server_fd);

    return 0;
}





