#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "requests.h"
#include "parson.h"

char *compute_get_request(char *host, char *url, char *query_params,
							char **cookies, int cookies_count, char *token)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    if (query_params != NULL) {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "GET %s HTTP/1.1", url);
    }   

    compute_message(message, line);

    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    compute_message(message, line);
	// Step 3: add the token if it is not NULL
	if (token != NULL) {
		sprintf(line, "Authorization: Bearer %s", token);
		compute_message(message, line);
	}
    // Step 3 (optional): add headers and/or cookies, according to the protocol format
    if (cookies != NULL) {
        sprintf(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1) {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }
    // Step 4: add final new line
    compute_message(message, "");
    return message;
}

char *compute_post_request(char *host, char *url, char* content_type, char **body_data,
							int body_data_fields_count, char** cookies, int cookies_count, char *token)
{
	char *message = calloc(BUFLEN, sizeof(char));
	char *line = calloc(LINELEN, sizeof(char));
	char *body_data_buffer = calloc(LINELEN, sizeof(char));

	// Step 1: write the method name, URL and protocol type
	sprintf(line, "POST %s HTTP/1.1", url);
	compute_message(message, line);
		
	// Step 2: add the host
	sprintf(line, "Host: %s", host);
	compute_message(message, line);
	/* Step 3: add necessary headers (Content-Type and Content-Length are mandatory)
			in order to write Content-Length you must first compute the message size
		
	*/
	if (token != NULL) {
		sprintf(line, "Authorization: Bearer %s", token);
		compute_message(message, line);
	}
	sprintf(line, "Content-Type: %s", content_type);
	compute_message(message, line);

	JSON_Value *json_value = json_value_init_object();
	JSON_Object *json_object = json_value_get_object(json_value);
	for (int i = 0; i < body_data_fields_count; i++) {
		char *key_value_pair = strdup(body_data[i]);
		char *key = strtok(key_value_pair, "=");
		char *value = strtok(NULL, "=");
		if (!strcmp(key, "rating")) {
			double rating_value = atof(value);
			json_object_set_number(json_object, key, rating_value);
		} else if(!strcmp(key, "year") || !strcmp(key, "id")) {
			int new_value = atoi(value);
			json_object_set_number(json_object, key, new_value);
		} else {
			json_object_set_string(json_object, key, value);
		}
		free(key_value_pair);
	}

	char *new_message = json_serialize_to_string_pretty(json_value);
	sprintf(line, "Content-Length: %ld", strlen(new_message));
	compute_message(message, line);
	// Step 4 (optional): add cookies
	if (cookies != NULL) {
		sprintf(line, "Cookie: ");
		for (int i = 0; i < cookies_count; i++) {
			strcat(line, cookies[i]);
			if (i < cookies_count - 1) {
				strcat(line, "; ");
			}
		}
		compute_message(message, line);
	}
		// Step 5: add new line at end of header
	compute_message(message, "");
		// Step 6: add the actual payload data
	strcpy(body_data_buffer, new_message);
	memset(line, 0, LINELEN);
	strcat(message, body_data_buffer);

	free(line);
	return message;
}

char *compute_delete_request(char *host, char *url, char *query_params, char **cookies, int cookies_count, char *token) 
{
	char *message = calloc(BUFLEN, sizeof(char));
	char *line = calloc(LINELEN, sizeof(char));

	// Step 1: write the method name, URL and protocol type
	if (query_params != NULL) {
		sprintf(line, "DELETE %s?%s HTTP/1.1", url, query_params);
	} else {
		sprintf(line, "DELETE %s HTTP/1.1", url);
	}   

	compute_message(message, line);

	// Step 2: add the host
	sprintf(line, "Host: %s", host);
	compute_message(message, line);
	// Step 3: add the token if it is not NULL
	if (token != NULL) {
		sprintf(line, "Authorization: Bearer %s", token);
		compute_message(message, line);
	}
	// Step 3 (optional): add headers and/or cookies, according to the protocol format
	if (cookies != NULL) {
		sprintf(line, "Cookie: ");
		for (int i = 0; i < cookies_count; i++) {
			strcat(line, cookies[i]);
			if (i < cookies_count - 1) {
				strcat(line, "; ");
			}
		}
		compute_message(message, line);
	}
	// Step 4: add final new line
	compute_message(message, "");
	return message;
}

char *compute_put_request(char *host, char *url, char* content_type, char **body_data,
                            int body_data_fields_count, char **cookies, int cookies_count, char *token) 
{
	char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "PUT %s HTTP/1.1", url);
    compute_message(message, line);
    
    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    compute_message(message, line);
    /* Step 3: add necessary headers (Content-Type and Content-Length are mandatory)
            in order to write Content-Length you must first compute the message size
    
    */
   	sprintf(line, "Content-Type: %s", content_type);
   	compute_message(message, line);

   	if (token != NULL) {
		sprintf(line, "Authorization: Bearer %s", token);
		compute_message(message, line);
   	}

   JSON_Value *json_value = json_value_init_object();
   JSON_Object *json_object = json_value_get_object(json_value);
   for (int i = 0; i < body_data_fields_count; i++) {
	   char *key_value_pair = strdup(body_data[i]);
	   char *key = strtok(key_value_pair, "=");
	   char *value = strtok(NULL, "=");
	   if (!strcmp(key, "rating")) {
			double rating_value = atof(value);
			json_object_set_number(json_object, key, rating_value);
		} else if(!strcmp(key, "year") || !strcmp(key, "id")) {
			int new_value = atoi(value);
			json_object_set_number(json_object, key, new_value);
		} else {
			json_object_set_string(json_object, key, value);
		}
	   free(key_value_pair);
   }

	char *new_message = json_serialize_to_string_pretty(json_value);
   	sprintf(line, "Content-Length: %ld", strlen(new_message));
   	compute_message(message, line);
    // Step 4 (optional): add cookies
    if (cookies != NULL) {
        sprintf(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1) {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }
    // Step 5: add new line at end of header
    compute_message(message, "");
    // Step 6: add the actual payload data
    strcpy(body_data_buffer, new_message);
    memset(line, 0, LINELEN);
    strcat(message, body_data_buffer);

    free(line);
    return message;
}