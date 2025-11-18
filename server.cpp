
#include <iostream>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cmath>
#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/poll.h>
#include <unordered_set>

#include "helpers.h"
#include "common.h"

using namespace std;

int main(int argc, char *argv[]) {

    setvbuf(stdout, NULL, _IONBF, BUFSIZ);
    std::ios::sync_with_stdio(false);

    DIE(argc != 2, "Usage: ./server <PORT>");

    unordered_map<string, int> clients;                
    unordered_map<int, string> socket_to_id;            
    unordered_map<string, unordered_set<int>> topic_subs;     
    unordered_map<string, unordered_set<string>> from_client_to_topics; 
    unordered_map<string, unordered_set<int>> wildcard_subs; 

    char buffer[MSG_MAXSIZE];
    uint16_t port;
    int rc = sscanf(argv[1], "%hu", &port);
    DIE(rc != 1, "Invalid port");

    struct sockaddr_in serv_addr_tcp;
    struct sockaddr_in serv_addr_udp;
    
    socklen_t socket_len = sizeof(struct sockaddr_in);

    int tcpfd = socket(AF_INET, SOCK_STREAM, 0);
    DIE(tcpfd < 0, "socket TCP");

    int udpfd = socket(AF_INET, SOCK_DGRAM, 0);
    DIE(udpfd < 0, "socket UDP");

    int enable = 1;
    setsockopt(tcpfd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));
    setsockopt(udpfd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(int));

    setsockopt(tcpfd, IPPROTO_TCP, TCP_NODELAY, &enable, sizeof(int));

    serv_addr_tcp.sin_family = AF_INET;
    serv_addr_tcp.sin_port = htons(port);
    serv_addr_tcp.sin_addr.s_addr = INADDR_ANY;

    serv_addr_udp.sin_family = AF_INET;
    serv_addr_udp.sin_port = htons(port);
    serv_addr_udp.sin_addr.s_addr = INADDR_ANY;

    DIE(bind(tcpfd, (struct sockaddr *)&serv_addr_tcp, socket_len) < 0, "bind TCP");
    DIE(bind(udpfd, (struct sockaddr *)&serv_addr_udp, socket_len) < 0, "bind UDP");
    DIE(listen(tcpfd, MAX_CONNECTIONS_SERVER) < 0, "listen");

    struct pollfd poll_fds[MAX_CONNECTIONS_SERVER];
    int num_fds = 3;

    poll_fds[0].fd = STDIN_FILENO;
    poll_fds[0].events = POLLIN;
    poll_fds[0].revents = 0;

    poll_fds[1].fd = udpfd;
    poll_fds[1].events = POLLIN;
    poll_fds[1].revents = 0;

    poll_fds[2].fd = tcpfd;
    poll_fds[2].events = POLLIN;
    poll_fds[2].revents = 0;

    while (true) {
        rc = poll(poll_fds, num_fds, -1);
        DIE(rc < 0, "poll");

        for (int i = 0; i < num_fds; i++) {
            if (!(poll_fds[i].revents & POLLIN)) continue;

            if (poll_fds[i].fd == STDIN_FILENO) {
                char cmd[MSG_MAXSIZE];
                memset(cmd, 0, MSG_MAXSIZE);
                fgets(cmd, MSG_MAXSIZE, stdin);
                cmd[strcspn(cmd, "\n")] = '\0'; 
                if (!strcmp(cmd, "exit")) {
                    for (int j = 0; j < num_fds; j++) {
                        if (poll_fds[j].fd != STDIN_FILENO) {
                            close(poll_fds[j].fd);
                        }
                    }
                    exit(0);
                } else {
                    cerr << "Unknown command: " << cmd << endl;
                }

            } else if (poll_fds[i].fd == udpfd) {
                
                struct sockaddr_in cli_addr;
                socklen_t clen = sizeof(cli_addr);
                memset(buffer, 0, MSG_MAXSIZE);
                rc = recvfrom(udpfd, buffer, MSG_MAXSIZE, 0, (struct sockaddr *)&cli_addr, &clen);
                DIE(rc < 0, "recvfrom");

                udp_message *p = (udp_message *)buffer;

                char *new_topic = (char *)calloc(TOPIC_MAXSIZE + 1, sizeof(char));
                DIE(new_topic == nullptr, "calloc");
                

                memcpy(new_topic, p->topic, TOPIC_MAXSIZE);

                string topic(new_topic);

                to_subscriber msg;
                memset(&msg, 0, sizeof(msg));
                msg.port_client_udp = cli_addr.sin_port;
                strcpy(msg.ip_client_udp, inet_ntoa(cli_addr.sin_addr));
                memcpy(msg.topic, new_topic, TOPIC_MAXSIZE + 1);

                switch (p->datatype) {
                    case 0: {
                        strcpy(msg.datatype, "INT");
                        int val = ntohl(*(uint32_t *)(p->message + 1));
                        if (p->message[0]) {
                            val = -val;
                        }
                        sprintf(msg.message, "%d", val);
                        break;
                    }
                    case 1: {
                        strcpy(msg.datatype, "SHORT_REAL");
                        float val = ntohs(*(uint16_t *)p->message);
                        val /= 100;
                        sprintf(msg.message, "%.2f", val);
                        break;
                    }
                    case 2: {
                        strcpy(msg.datatype, "FLOAT");
                        float val = ntohl(*(uint32_t *)(p->message + 1));
                        uint8_t power = p->message[5];
                        float result = val / pow(10, power);
                        if (p->message[0]) {
                            result = -result;
                        }
                        sprintf(msg.message, "%.4f", result);
                        break;
                    }
                    case 3:
                    default:
                        strcpy(msg.datatype, "STRING");
                        strcpy(msg.message, p->message);
                        break;
                }

                unordered_set<int> already_sent;

                auto it = topic_subs.find(topic);
                if (it != topic_subs.end()) {
                    for (int sock : it->second) {
                        rc = send(sock, (char *)&msg, sizeof(to_subscriber), 0);
                        DIE(rc < 0, "send");
                        already_sent.insert(sock);
                    }
                }

                for (const auto& [wildcard_topic, subscribers] : wildcard_subs) {
                    if (topic_matches(wildcard_topic, topic)) {
                        for (int sock : subscribers) {
                            if (already_sent.find(sock) == already_sent.end()) {
                                rc = send(sock, &msg, sizeof(msg), 0);
                                DIE(rc < 0, "send");
                                already_sent.insert(sock);
                            }
                        }

                    }
                }

                free(new_topic);

            } else if (poll_fds[i].fd == tcpfd) {
            
                struct sockaddr_in cli_addr;
                socklen_t clen = sizeof(cli_addr);
                int client_sock = accept(tcpfd, (struct sockaddr *)&cli_addr, &clen);
                DIE(client_sock < 0, "accept");
                
                memset(buffer, 0, MSG_MAXSIZE);
                rc = recv(client_sock, buffer, MSG_MAXSIZE, 0);
                DIE(rc <= 0, "recv");

                string id(buffer);
                if (clients.count(id)) {
                    cout << "Client " << id << " already connected." << endl;
                    close(client_sock);
                    continue;
                }

                clients[id] = client_sock;
                socket_to_id[client_sock] = id;
                if (from_client_to_topics.find(id) != from_client_to_topics.end()) {
                    for (const auto& topic : from_client_to_topics[id]) {
                        bool contains_wildcard = topic.find("+") != string::npos || topic.find("*") != string::npos;
                        if (contains_wildcard) {
                            wildcard_subs[topic].insert(client_sock);
                        } else {
                            topic_subs[topic].insert(client_sock);
                        }
                        
                    }
                }

                poll_fds[num_fds].fd = client_sock;
                poll_fds[num_fds].events = POLLIN;
                poll_fds[num_fds].revents = 0;

                num_fds++;

                cout << "New client " << id << " connected from "
                     << inet_ntoa(cli_addr.sin_addr) << ":" << ntohs(cli_addr.sin_port) << endl;

            } else {
            
                memset(buffer, 0, MSG_MAXSIZE);
                rc = recv(poll_fds[i].fd, buffer, MSG_MAXSIZE, 0);
                DIE(rc < 0, "recv");

                if (rc == 0) {

                    string id = socket_to_id[poll_fds[i].fd];
                    cout << "Client " << id << " disconnected." << endl;

                    clients.erase(id);
                    socket_to_id.erase(poll_fds[i].fd);
                    for (auto &entry : topic_subs) {
                        entry.second.erase(poll_fds[i].fd);
                    }
                    for (auto &entry : wildcard_subs) {
                        entry.second.erase(poll_fds[i].fd);
                    }

                    close(poll_fds[i].fd);
                    for (int j = i; j < num_fds - 1; j++) {
                        poll_fds[j] = poll_fds[j + 1];
                    }
                    num_fds--;
                    i--;
                    continue;
                }

                char *tokens[10];
                char *p = strtok(buffer, " ");
                int j = 0;
                while (p != nullptr) {
                    tokens[j++] = p;
                    p = strtok(nullptr, " ");
                }

                if (j != 2) {
                    cerr << "Invalid command. Use 'subscribe <topic>' or 'unsubscribe <topic>'" << endl;
                    continue;
                }

                string topic(tokens[1]);

                if (!strcmp(tokens[0], "subscribe")) {

                    bool contains_wildcard = topic.find("+") != string::npos || topic.find("*") != string::npos;

                    if (contains_wildcard) {
                        wildcard_subs[topic].insert(poll_fds[i].fd);
                    } else {
                        if (topic_subs.find(topic) == topic_subs.end()) {
                            topic_subs[topic] = unordered_set<int>();
                        }
                        topic_subs[topic].insert(poll_fds[i].fd);
                    }

                    string id = socket_to_id[poll_fds[i].fd];
                    from_client_to_topics[id].insert(topic);
                   
                } else if (!strcmp(tokens[0], "unsubscribe")) {
                    
                    bool contains_wildcard = topic.find("+") != string::npos || topic.find("*") != string::npos;

                    if (contains_wildcard) {
                        auto it = wildcard_subs.find(topic);
                        if (it != wildcard_subs.end()) {
                            it->second.erase(poll_fds[i].fd);
                            if (it->second.empty()) {
                                wildcard_subs.erase(it);
                            }
                        }
                    } else {
                        auto it = topic_subs.find(topic);
                        if (it != topic_subs.end()) {
                            it->second.erase(poll_fds[i].fd);
                            if (it->second.empty()) {
                                topic_subs.erase(it);
                            }
                        }

                        
                    }

                    string id = socket_to_id[poll_fds[i].fd];
                    from_client_to_topics[id].erase(topic);
                    if (from_client_to_topics[id].empty()) {
                        from_client_to_topics.erase(id);
                    }
                }
            }
        }
    }

    for (int i = 0; i < num_fds; i++) {
        if (poll_fds[i].fd != STDIN_FILENO) {
            close(poll_fds[i].fd);
        }
    }

    return 0;
}
