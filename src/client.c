#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "requests.h"
#include "parson.h"

#define HOST "63.32.125.183"
#define PORT 8081
#define HOST_SIZE 25
#define COMMAND_SIZE 30
#define NUMBER_CREDENTIALS 2
#define STATUS_CODE_SIZE 3


int status_code(char *response) {
	
	char *start = response + strlen("HTTP/1.1 ");
	char status_code[STATUS_CODE_SIZE];
	strncpy(status_code, start, 3);
	status_code[STATUS_CODE_SIZE] = '\0';
	int code = atoi(status_code);
	return code;
}

char *get_cookie(char *response) {
	char *start = strstr(response, "Set-Cookie: ");
	if (start == NULL) {
		return NULL;
	}
	start += strlen("Set-Cookie: ");
	char *end = strchr(start, ';');
	size_t length = end - start;
	char *cookie = malloc(length + 1);
	strncpy(cookie, start, length);
	cookie[length] = '\0';
	return cookie;
}

void print_users(char *response) {

	char *json_string_object = basic_extract_json_response(response);
	JSON_Value *root_value = json_parse_string(json_string_object);
	JSON_Object *root_object = json_value_get_object(root_value);
	JSON_Array *array = json_object_get_array(root_object, "users");
	size_t array_size = json_array_get_count(array);
	printf("SUCCESS: Lista utilizatorilor\n");
	for (size_t i = 0; i < array_size; i++) {
		JSON_Object *user_object = json_array_get_object(array, i);
		const char *username = json_object_get_string(user_object, "username");
		const char *password = json_object_get_string(user_object, "password");
		double id = json_object_get_number(user_object, "id");
		int id_value = (int) id;
		printf("#%d %s:%s\n", id_value, username, password);
	}
	json_value_free(root_value);
}

char *get_token(char *response) {
	
	char *location = strstr(response, "token");
	char *start = strchr(location, ':');
	char *first_appendix = strchr(start, '"');
	char *last_appendix = strrchr(start, '"');
	size_t length = last_appendix - first_appendix - 1;
	char *token = malloc(length + 1);
	strncpy(token, first_appendix + 1, length);
	token[length] = '\0';
	return token;
}

void print_movies(char *response) {
	char *json_string_object = basic_extract_json_response(response);
	JSON_Value *root_value = json_parse_string(json_string_object);
	JSON_Object *root_object = json_value_get_object(root_value);
	JSON_Array *array = json_object_get_array(root_object, "movies");
	size_t array_size = json_array_get_count(array);
	printf("SUCCESS: Lista filmelor\n");
	for (size_t i = 0; i < array_size; i++) {
		JSON_Object *movie_object = json_array_get_object(array, i);
		const char *title = json_object_get_string(movie_object, "title");
		double id = json_object_get_number(movie_object, "id");
		int id_value = (int) id;
		printf("#%d %s\n", id_value, title);
	}
}

void print_collections(char *response) {
	char *json_string_object = basic_extract_json_response(response);
	JSON_Value *root_value = json_parse_string(json_string_object);
	JSON_Object *root_object = json_value_get_object(root_value);
	JSON_Array *array = json_object_get_array(root_object, "collections");
	size_t array_size = json_array_get_count(array);
	printf("SUCCESS: Lista colectiilor\n");
	for (size_t i = 0; i < array_size; i++) {
		JSON_Object *collection_object = json_array_get_object(array, i);
		const char *name = json_object_get_string(collection_object, "title");
		double id = json_object_get_number(collection_object, "id");
		int id_value = (int) id;
		printf("#%d %s\n", id_value, name);
	}
}

void print_detail_collection(char *response) {
	char *json_string_object = basic_extract_json_response(response);
	JSON_Value *root_value = json_parse_string(json_string_object);
	JSON_Object *root_object = json_value_get_object(root_value);
	const char *title = json_object_get_string(root_object, "title");
	const char *owner = json_object_get_string(root_object, "owner");
	printf("SUCCESS: Detalii colectie\n");
	printf("title: %s\n", title);
	printf("owner: %s\n", owner);

	JSON_Array *array = json_object_get_array(root_object, "movies");
	size_t array_size = json_array_get_count(array);
	printf("SUCCESS: Detalii colectie\n");
	for (size_t i = 0; i < array_size; i++) {
		JSON_Object *movie_object = json_array_get_object(array, i);
		const char *title = json_object_get_string(movie_object, "title");
		double id = json_object_get_number(movie_object, "id");
		int id_value = (int) id;
		printf("#%d %s\n", id_value, title);
	}
}

int get_collection_id(char *response) {

	char *json_string_object = basic_extract_json_response(response);
	char *start = json_string_object + strlen("{\"id\":");
	char *end = strchr(start, ',');
	char id[10];
	strncpy(id, start, end - start);
	id[end - start] = '\0';
	int id_value = atoi(id);
	return id_value;
}

int main(int argc, char *argv[]) {

	char *message;
    char *response;
    int sockfd;
    char host[HOST_SIZE];
	char command[COMMAND_SIZE];
	char *admin_cookie = NULL;
	char *user_cookie = NULL;
	char *auth_token = NULL;

	char *good_credentials[NUMBER_CREDENTIALS] = {"username=nicolas.costescu", "password=7ab7bcf2a443"};

	sprintf(host, "%s:%d", HOST, PORT);

	while (1) {

		fgets(command, sizeof(command), stdin);
		command[strcspn(command, "\n")] = 0; 
		if (!strcmp(command, "exit")) {
			break;
		} else if (!strcmp(command, "login_admin")) {

			if (admin_cookie != NULL) {
				fprintf(stderr, "ERROR: Admin deja logat\n");
				continue;
			}

			char username[LINELEN];
			char password[LINELEN];
			char init_username[LINELEN];
			char init_password[LINELEN];

			printf("username=");
			fgets(init_username, sizeof(init_username), stdin);
			init_username[strcspn(init_username, "\n")] = 0;
			
		
			printf("password=");
			fgets(init_password, sizeof(init_password), stdin);
			init_password[strcspn(init_password, "\n")] = 0;
			if (strchr(init_username, ' ') != NULL) {
				fprintf(stderr, "ERROR: Username nu trebuie sa contina spatiu\n");
				continue;
			}
			if (strchr(init_password, ' ') != NULL) {
				fprintf(stderr, "ERROR: Parola nu trebuie sa contina spatiu\n");
				continue;
			}
			sprintf(username, "username=%s", init_username);
			sprintf(password, "password=%s", init_password);
			if (strcmp(username, good_credentials[0]) || strcmp(password, good_credentials[1])) {
				fprintf(stderr, "ERROR: Credentiale gresite\n");
				continue;
			}
			char *body[2];
			body[0] = username;
			body[1] = password;
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			message = compute_post_request(host, "/api/v1/tema/admin/login", "application/json", body, 2, NULL, 0, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			
			admin_cookie = get_cookie(response);
			
			printf("SUCCESS: Logare admin reusita\n");
		
		} else if (!strcmp(command, "add_user")) {

			if (admin_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat ca admin\n");
				continue;
			}

			char username[LINELEN];
			char password[LINELEN];
			char init_username[LINELEN];
			char init_password[LINELEN];
			printf("username=");
			fgets(init_username, sizeof(init_username), stdin);
			init_username[strcspn(init_username, "\n")] = 0;
			
			printf("password=");
			fgets(init_password, sizeof(init_password), stdin);
			init_password[strcspn(init_password, "\n")] = 0;
			if (strchr(username, ' ') != NULL) {
				fprintf(stderr, "ERROR: Username nu trebuie sa contina spatiu\n");
				continue;
			}
			if (strchr(password, ' ') != NULL) {
				fprintf(stderr, "ERROR: Parola nu trebuie sa contina spatiu\n");
				continue;
			}
			sprintf(username, "username=%s", init_username);
			sprintf(password, "password=%s", init_password);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *body[2];
			body[0] = username;
			body[1] = password;
			char *cookie[1];
			cookie[0] = admin_cookie;
			message = compute_post_request(host, "/api/v1/tema/admin/users", "application/json", body, 2, cookie, 1, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);

			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: User adaugat\n");

		} else if (!strcmp(command, "get_users")) {

			if (admin_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat ca admin\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = admin_cookie;
			message = compute_get_request(host, "/api/v1/tema/admin/users", NULL, cookie, 1, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}

			print_users(response);

		} else if(!strcmp(command, "delete_user")) {

			if (admin_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat ca admin\n");
				continue;
			}
			char username[LINELEN];
			char init_username[LINELEN];
			printf("username=");
			fgets(init_username, sizeof(init_username), stdin);
			init_username[strcspn(init_username, "\n")] = 0;
			if (strchr(init_username, ' ') != NULL) {
				fprintf(stderr, "ERROR: Username nu trebuie sa contina spatiu\n");
				continue;
			}
			sprintf(username, "username=%s", init_username);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = admin_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/admin/users/%s", init_username);
			message = compute_delete_request(host, new_url, username, cookie, 1, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Utilizator sters\n");
		} else if(!strcmp(command, "logout_admin")) {

			if (admin_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat ca admin\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = admin_cookie;
			message = compute_get_request(host, "/api/v1/tema/admin/logout", NULL, cookie, 1, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Admin delogat\n");
			admin_cookie = NULL;
			auth_token = NULL;
		} else if(!strcmp(command, "login")) {

			if (user_cookie != NULL) {
				fprintf(stderr, "ERROR: User deja logat\n");
				continue;
			}

			char admin_username[LINELEN];
			char username[LINELEN];
			char password[LINELEN];
			char init_admin_username[LINELEN];
			char init_username[LINELEN];
			char init_password[LINELEN];

			printf("admin_username=");
			fgets(init_admin_username, sizeof(init_admin_username), stdin);
			init_admin_username[strcspn(init_admin_username, "\n")] = 0;
			printf("username=");
			fgets(init_username, sizeof(init_username), stdin);
			init_username[strcspn(init_username, "\n")] = 0;
			printf("password=");
			fgets(init_password, sizeof(init_password), stdin);
			init_password[strcspn(init_password, "\n")] = 0;
			if (strchr(init_admin_username, ' ') != NULL) {
				fprintf(stderr, "ERROR: Admin nu trebuie sa contina spatiu\n");
				continue;
			}
			if (strchr(init_username, ' ') != NULL) {
				fprintf(stderr, "ERROR: Username nu trebuie sa contina spatiu\n");
				continue;
			}
			if (strchr(init_password, ' ') != NULL) {
				fprintf(stderr, "ERROR: Parola nu trebuie sa contina spatiu\n");
				continue;
			}
			char *real_username = strchr(good_credentials[0], '=') + 1;
			if (strcmp(init_admin_username, real_username)) {
				fprintf(stderr, "ERROR: Admin incorect\n");
				continue;
			}
			sprintf(admin_username, "admin_username=%s", init_admin_username);
			sprintf(username, "username=%s", init_username);
			sprintf(password, "password=%s", init_password);

		
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *body[3];
			body[0] = admin_username;
			body[1] = username;
			body[2] = password;
			message = compute_post_request(host, "/api/v1/tema/user/login", "application/json", body, 3, NULL, 0, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);

			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}

			user_cookie = get_cookie(response);
			printf("SUCCESS: Utilizator conectat\n");
			
		} else if(!strcmp(command, "get_access")) {

			if (user_cookie == NULL && admin_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie != NULL ? user_cookie : admin_cookie;
			message = compute_get_request(host, "/api/v1/tema/library/access", NULL, cookie, 1, NULL);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			auth_token = get_token(response);

			printf("SUCCESS: Token JWT primit\n");

		} else if(!strcmp(command, "get_movies")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			message = compute_get_request(host, "/api/v1/tema/library/movies", NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}

			print_movies(response);
			

		} else if(!strcmp(command, "get_movie")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}

			printf("id=");
			char init_movie_id[LINELEN];
			fgets(init_movie_id, sizeof(init_movie_id), stdin);
			init_movie_id[strcspn(init_movie_id, "\n")] = 0;
			int id = atoi(init_movie_id);
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/movies/%d", id);
			message = compute_get_request(host, new_url, NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			char *json_string_object = basic_extract_json_response(response);
			JSON_Value *root_value = json_parse_string(json_string_object);
			JSON_Object *root_object = json_value_get_object(root_value);
			const char *title = json_object_get_string(root_object, "title");
			int year = json_object_get_number(root_object, "year");
			const char *description = json_object_get_string(root_object, "description");
			const char *rating = json_object_get_string(root_object, "rating");
			printf("SUCCESS: Detalii film\n");
			printf("title: %s\n", title);
			printf("year: %d\n", year);
			printf("description: %s\n", description);
			printf("rating: %s\n", rating);
			json_value_free(root_value);

		} else if(!strcmp(command, "add_movie")) {
			
			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			char title[LINELEN];
			char year[LINELEN];
			char description[LINELEN];
			char rating[LINELEN];
			char init_title[LINELEN];
			char init_year[LINELEN];
			char init_description[LINELEN];
			char init_rating[LINELEN];
			printf("title=");
			fgets(init_title, sizeof(init_title), stdin);
			init_title[strcspn(init_title, "\n")] = 0;
			printf("year=");
			fgets(init_year, sizeof(init_year), stdin);
			init_year[strcspn(init_year, "\n")] = 0;
			printf("description=");
			fgets(init_description, sizeof(init_description), stdin);
			init_description[strcspn(init_description, "\n")] = 0;
			printf("rating=");
			fgets(init_rating, sizeof(init_rating), stdin);
			init_rating[strcspn(init_rating, "\n")] = 0;
			int year_value = atoi(init_year);
			if (year_value < 0) {
				fprintf(stderr, "ERROR: An invalid\n");
				continue;
			}
			float rating_value = atof(init_rating);
			if (rating_value < 0) {
				fprintf(stderr, "ERROR: Rating invalid\n");
				continue;
			}
			if (rating_value < 0 || rating_value > 9.9) {
				fprintf(stderr, "ERROR: Rating invalid\n");
				continue;
			}
			sprintf(title, "title=%s", init_title);
			sprintf(year, "year=%d", year_value);
			sprintf(description, "description=%s", init_description);
			sprintf(rating, "rating=%f", rating_value);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *body[4];
			body[0] = title;
			body[1] = year;
			body[2] = description;
			body[3] = rating;
			char *cookie[1];
			cookie[0] = user_cookie;
			message = compute_post_request(host, "/api/v1/tema/library/movies", "application/json", body, 4, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Film adaugat\n");

		} else if(!strcmp(command, "delete_movie")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			printf("id=");
			char init_movie_id[LINELEN];
			fgets(init_movie_id, sizeof(init_movie_id), stdin);
			init_movie_id[strcspn(init_movie_id, "\n")] = 0;
			int id = atoi(init_movie_id);
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/movies/%d", id);
			message = compute_delete_request(host, new_url, NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Film sters\n");
		} else if(!strcmp(command, "update_movie")) {
			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			printf("id=");
			char init_movie_id[LINELEN];
			fgets(init_movie_id, sizeof(init_movie_id), stdin);
			init_movie_id[strcspn(init_movie_id, "\n")] = 0;
			char title[LINELEN];
			char year[LINELEN];
			char description[LINELEN];
			char rating[LINELEN];
			char init_title[LINELEN];
			char init_year[LINELEN];
			char init_description[LINELEN];
			char init_rating[LINELEN];
			printf("title=");
			fgets(init_title, sizeof(init_title), stdin);
			init_title[strcspn(init_title, "\n")] = 0;
			printf("year=");
			fgets(init_year, sizeof(init_year), stdin);
			init_year[strcspn(init_year, "\n")] = 0;
			printf("description=");
			fgets(init_description, sizeof(init_description), stdin);
			init_description[strcspn(init_description, "\n")] = 0;
			printf("rating=");
			fgets(init_rating, sizeof(init_rating), stdin);
			init_rating[strcspn(init_rating, "\n")] = 0;
			int id = atoi(init_movie_id);
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			int year_value = atoi(init_year);
			if (year_value < 0) {
				fprintf(stderr, "ERROR: An invalid\n");
				continue;
			}
			float rating_value = atof(init_rating);
			if (rating_value < 0) {
				fprintf(stderr, "ERROR: Rating invalid\n");
				continue;
			}
			if (rating_value < 0 || rating_value > 9.9) {
				fprintf(stderr, "ERROR: Rating invalid\n");
				continue;
			}
			sprintf(title, "title=%s", init_title);
			sprintf(year, "year=%d", year_value);
			sprintf(description, "description=%s", init_description);
			sprintf(rating, "rating=%f", rating_value);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *body[4];
			body[0] = title;
			body[1] = year;
			body[2] = description;
			body[3] = rating;
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/movies/%d", id);
			message = compute_put_request(host, new_url, "application/json", body, 4, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);

			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Film actualizat\n");
			
		} else if(!strcmp(command, "logout")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			message = compute_get_request(host, "/api/v1/tema/user/logout", NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Utilizator delogat\n");
			user_cookie = NULL;
			auth_token = NULL;
		} else if(!strcmp(command, "get_collections")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			message = compute_get_request(host, "/api/v1/tema/library/collections", NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			print_collections(response);

		} else if (!strcmp(command, "add_movie_to_collection")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			printf("collection_id=");
			char init_collection_id[LINELEN];
			fgets(init_collection_id, sizeof(init_collection_id), stdin);
			init_collection_id[strcspn(init_collection_id, "\n")] = 0;
			char init_movie_id[LINELEN];
			char movie_id[LINELEN];
			printf("movie_id=");
			
			fgets(init_movie_id, sizeof(init_movie_id), stdin);
			init_movie_id[strcspn(init_movie_id, "\n")] = 0;
			int collection_id = atoi(init_collection_id);
			int id = atoi(init_movie_id);
			if (collection_id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			sprintf(movie_id, "id=%d", id);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/collections/%d/movies", collection_id);
			char *body[1];
			body[0] = movie_id;
			message = compute_post_request(host, new_url, "application/json", body, 1, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Film adaugat in colectie\n");

		} else if (!strcmp(command, "add_collection")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			char title[LINELEN];
			char init_title[LINELEN];
			printf("title=");
			fgets(init_title, sizeof(init_title), stdin);
			init_title[strcspn(init_title, "\n")] = 0;
			sprintf(title, "title=%s", init_title);
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char *body[1];
			body[0] = title;
			message = compute_post_request(host, "/api/v1/tema/library/collections", "application/json", body, 1, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);

			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			int collection_id = get_collection_id(response);
			printf("collection_id=%d\n", collection_id);
			char init_num_movies[LINELEN];
			printf("num_movies=");
			fgets(init_num_movies, sizeof(init_num_movies), stdin);
			init_num_movies[strcspn(init_num_movies, "\n")] = 0;
			int num_movies = atoi(init_num_movies);
			if (num_movies < 0) {
				fprintf(stderr, "ERROR: Num movies invalid\n");
				continue;
			}

			int is_valid = 1;
			int error_status_code = 0;
			for (int i = 0; i < num_movies; i++) {

				printf("movie_id[%d]=", i);
				char movie_id[LINELEN];
				char init_movie_id[LINELEN];
				fgets(init_movie_id, sizeof(init_movie_id), stdin);
				init_movie_id[strcspn(init_movie_id, "\n")] = 0;
				int id = atoi(init_movie_id);
				if (id < 0) {
					is_valid = 0;
				}
				sprintf(movie_id, "id=%d", id);
				sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
				if (sockfd < 0) {
					fprintf(stderr, "ERROR: Conectare esuata\n");
					exit(1);
				}
				char *cookie[1];
				cookie[0] = user_cookie;
				char new_url[LINELEN];
				sprintf(new_url, "/api/v1/tema/library/collections/%d/movies", collection_id);
				char *body[1];
				body[0] = movie_id;
				message = compute_post_request(host, new_url, "application/json", body, 1, cookie, 1, auth_token);
				send_to_server(sockfd, message);
				response = receive_from_server(sockfd);
				if (status_code(response) < 200 || status_code(response) >= 300) {
					error_status_code = status_code(response);
				}
				
			}

			if (is_valid == 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			if (error_status_code != 0) {
				fprintf(stderr, "ERROR: Status code -- %d\n", error_status_code);
				continue;
			}
			printf("SUCCESS: Colectie adaugata\n");

		} else if (!strcmp(command, "get_collection")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			char init_id[LINELEN];
			printf("id=");
			fgets(init_id, sizeof(init_id), stdin);
			init_id[strcspn(init_id, "\n")] = 0;
			int id = atoi(init_id);
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}

			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/collections/%d", id);
			message = compute_get_request(host, new_url, NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			print_detail_collection(response);
		} else if (!strcmp(command, "delete_collection")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			char init_id[LINELEN];
			printf("id=");
			fgets(init_id, sizeof(init_id), stdin);
			init_id[strcspn(init_id, "\n")] = 0;
			int id = atoi(init_id);
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/collections/%d", id);
			message = compute_delete_request(host, new_url, NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Colectie stearsa\n");
		} else if (!strcmp(command, "delete_movie_from_collection")) {

			if (user_cookie == NULL) {
				fprintf(stderr, "ERROR: Nu sunteti logat\n");
				continue;
			}
			if (auth_token == NULL) {
				fprintf(stderr, "ERROR: Nu aveti acces\n");
				continue;
			}
			printf("collection_id=");
			char init_collection_id[LINELEN];
			fgets(init_collection_id, sizeof(init_collection_id), stdin);
			init_collection_id[strcspn(init_collection_id, "\n")] = 0;
			char init_movie_id[LINELEN];
			printf("movie_id=");
			fgets(init_movie_id, sizeof(init_movie_id), stdin);
			init_movie_id[strcspn(init_movie_id, "\n")] = 0;
			int collection_id = atoi(init_collection_id);
			int id = atoi(init_movie_id);
			if (collection_id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			if (id < 0) {
				fprintf(stderr, "ERROR: ID invalid\n");
				continue;
			}
			sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
			if (sockfd < 0) {
				fprintf(stderr, "ERROR: Conectare esuata\n");
				exit(1);
			}
			char *cookie[1];
			cookie[0] = user_cookie;
			char new_url[LINELEN];
			sprintf(new_url, "/api/v1/tema/library/collections/%d/movies/%d", collection_id, id);
			message = compute_delete_request(host, new_url, NULL, cookie, 1, auth_token);
			send_to_server(sockfd, message);
			response = receive_from_server(sockfd);
			if (status_code(response) < 200 || status_code(response) >= 300) {
				fprintf(stderr, "ERROR: Status code -- %d\n", status_code(response));
				continue;
			}
			printf("SUCCESS: Film sters din colectie\n");

		} else {
			fprintf(stderr, "ERROR: Comanda necunoscuta\n");
			continue;
		}

	}
	close_connection(sockfd);
	if (admin_cookie != NULL) {
		free(admin_cookie);
	}
	if (user_cookie != NULL) {
		free(user_cookie);
	}
	if (auth_token != NULL) {
		free(auth_token);
	}
	free(message);
	free(response);

	return 0;
}