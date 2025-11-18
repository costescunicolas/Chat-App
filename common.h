#ifndef __COMMON_H__
#define __COMMON_H__

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <vector>
#include <cstring>
#include <sstream>
#include <sys/socket.h>


/* Dimensiunea maxima a mesajului */
#define MSG_MAXSIZE 1552
#define TOPIC_MAXSIZE 50
#define ID_SIZE 10
#define DATATYPE_SIZE 15
#define IP_SIZE 16
#define MAX_CONNECTIONS_SERVER 100
#define MAX_CONNECTIONS_SUBSCRIBER 2

struct udp_message {
	char topic[TOPIC_MAXSIZE];
	uint8_t datatype;
	char message[MSG_MAXSIZE + 1];
} __attribute__((packed));

struct to_subscriber {
	char ip_client_udp[IP_SIZE];
	uint16_t port_client_udp;
	char topic[TOPIC_MAXSIZE + 1];
	char datatype[DATATYPE_SIZE];
	char message[MSG_MAXSIZE + 1];
} __attribute__((packed));

std::vector<std::string> split(const std::string& s, char delim);
bool topic_matches(const std::string& pattern, const std::string& topic);

#endif
