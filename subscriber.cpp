#include <iostream>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/poll.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

#include "helpers.h"
#include "common.h"

using namespace std;

int main(int argc, char *argv[]) {
    std::ios::sync_with_stdio(false);
    setvbuf(stdout, NULL, _IONBF, BUFSIZ);

    char buf[MSG_MAXSIZE];
    char line[MSG_MAXSIZE];

    DIE(argc != 4, "Usage: ./subscriber <ID> <IP> <PORT>");
    DIE(strlen(argv[1]) > ID_SIZE, "Client ID too long!");

    uint16_t port;
    int rc = sscanf(argv[3], "%hu", &port);
    DIE(rc != 1, "Invalid port format");

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    DIE(sockfd < 0, "socket");

    int flag = 1;
    setsockopt(sockfd, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(int));

    struct sockaddr_in serv_addr;
    socklen_t socket_len = sizeof(struct sockaddr_in);
    memset(&serv_addr, 0, socket_len);

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    rc = inet_pton(AF_INET, argv[2], &serv_addr.sin_addr.s_addr);
    DIE(rc <= 0, "inet_pton");

    rc = connect(sockfd, (const struct sockaddr *)&serv_addr, sizeof(serv_addr));
    DIE(rc < 0, "connect");

    rc = send(sockfd, argv[1], strlen(argv[1]) + 1, 0);
    DIE(rc < 0, "send");

    struct pollfd poll_fds[MAX_CONNECTIONS_SUBSCRIBER];

    poll_fds[0].fd = STDIN_FILENO;
    poll_fds[0].events = POLLIN;
    poll_fds[0].revents = 0;

    poll_fds[1].fd = sockfd;
    poll_fds[1].events = POLLIN;
    poll_fds[1].revents = 0;
   

    while (true) {
        rc = poll(poll_fds, MAX_CONNECTIONS_SUBSCRIBER, -1);
        DIE(rc < 0, "poll");

        if (poll_fds[0].revents & POLLIN) {
            
            fgets(line, MSG_MAXSIZE, stdin);
            line[strcspn(line, "\n")] = '\0';
            if (!strcmp(line, "exit")) {
                close(sockfd);
                break;
            }
            char to_send[MSG_MAXSIZE];
            strcpy(to_send, line); 
            char line_copy[MSG_MAXSIZE];
            strcpy(line_copy, line);

            char *tokens[MSG_MAXSIZE];
            char *p = strtok(line_copy, " ");
            int i = 0;
            while (p != nullptr) {
                tokens[i++] = p;
                p = strtok(nullptr, " ");
            }

            if (i != 2) {
                cerr << "Invalid number of words!" << endl;
                continue;
            }
            
            char *command = tokens[0];
            char *topic = tokens[1];
            if (strcmp(command, "subscribe") && strcmp(command, "unsubscribe")) {
                cerr << "Invalid command. Use 'subscribe' or 'unsubscribe'" << endl;
                continue;
            } else {
                rc = send(sockfd, to_send, strlen(to_send) + 1, 0);
                DIE(rc < 0, "send");

                if (!strcmp(command, "subscribe")) {
                    cout << "Subscribed to topic " << topic << endl;
                } else {
                    cout << "Unsubscribed from topic " << topic << endl;
                }
            }
        }

        if (poll_fds[1].revents & POLLIN) {

            memset(buf, 0, MSG_MAXSIZE);
            rc = recv(sockfd, buf, sizeof(to_subscriber), 0);

            if (rc == 0) {
                
                close(sockfd);
                break;
            }

            DIE(rc < 0, "recv");

            to_subscriber* msg = (to_subscriber*)buf;
            cout << msg->ip_client_udp << ":" << ntohs(msg->port_client_udp)
                 << " - " << msg->topic << " - " << msg->datatype
                 << " - " << msg->message << endl;
        }
    }

    close(sockfd);
    return 0;
}
