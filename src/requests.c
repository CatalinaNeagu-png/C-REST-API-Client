#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helpers.h"
#include "requests.h"

char *compute_get_request(char *host, char *url, char *query_params,
                          char **headers, int headers_count,
                          char **cookies, int cookies_count) {
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    if (query_params != NULL) {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    } else {
        sprintf(line, "GET %s HTTP/1.1", url);
    }
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    if (headers != NULL) {
        for (int i = 0; i < headers_count; i++) {
            compute_message(message, headers[i]);
        }
    }

    if (cookies != NULL && cookies_count > 0) {
        sprintf(line, "Cookie: %s", cookies[0]);
        for (int i = 1; i < cookies_count; i++) {
            strcat(line, "; ");
            strcat(line, cookies[i]);
        }
        compute_message(message, line);
    }

    compute_message(message, "");

    free(line);
    return message;
}

char *compute_post_request(char *host, char *url, char* content_type, char **body_data,
    int body_data_fields_count, char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(LINELEN, sizeof(char));

    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    int len = 0;
    for (int i = 0; i < body_data_fields_count; i++) {
        strcat(body_data_buffer, body_data[i]);
        if (i < body_data_fields_count - 1) {
            strcat(body_data_buffer, "&");
        }
        len += strlen(body_data[i]);
    }
    len = strlen(body_data_buffer);

    sprintf(line, "Content-Type: %s", content_type);
    compute_message(message, line);
    sprintf(line, "Content-Length: %d", len);
    compute_message(message, line);

    char *jwt_token = get_jwt_token();
    if (jwt_token != NULL) {
        sprintf(line, "Authorization: Bearer %s", jwt_token);
        compute_message(message, line);
    }

    if (cookies != NULL) {
        sprintf(line, "Cookie: %s", cookies[0]);
        char *temp = calloc(LINELEN, sizeof(char));
        for (int i = 1; i < cookies_count; i++) {
            sprintf(temp, "; %s", cookies[i]);
            strcat(line, temp);
        }
        free(temp);
        compute_message(message, line);
    }

    compute_message(message, "");
    strcat(message, body_data_buffer);

    free(line);
    free(body_data_buffer);
    return message;
}

char *compute_delete_request(char *host, char *url, char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    sprintf(line, "DELETE %s HTTP/1.1", url);
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    char *jwt_token = get_jwt_token();
    if (jwt_token != NULL) {
        sprintf(line, "Authorization: Bearer %s", jwt_token);
        compute_message(message, line);
    }

    if (cookies != NULL) {
        sprintf(line, "Cookie: %s", cookies[0]);
        char *temp = calloc(LINELEN, sizeof(char));
            for (int i = 1; i < cookies_count; i++) {
                sprintf(temp, "; %s", cookies[i]);
                strcat(line, temp);
            }
        free(temp);
        compute_message(message, line);
    }

    compute_message(message, "");
    free(line);
    return message;
}

char *extract_cookie(const char *response) {
    const char *set_cookie_header = "Set-Cookie: ";
    const char *cookie_start = NULL;

    for (const char *p = response; *p; ++p) {
        if (strncasecmp(p, set_cookie_header, strlen(set_cookie_header)) == 0) {
            cookie_start = p + strlen(set_cookie_header);
            break;
        }
    }

    if (!cookie_start) {
        return NULL;
    }

    const char *cookie_end = strchr(cookie_start, ';');
    if (!cookie_end) {
        cookie_end = cookie_start + strlen(cookie_start);
    }

    size_t cookie_length = cookie_end - cookie_start;
    char *cookie = malloc(cookie_length + 1);
    if (!cookie) return NULL;

    strncpy(cookie, cookie_start, cookie_length);
    cookie[cookie_length] = '\0';

    return cookie;
}

char* compute_put_request(const char *host, const char *endpoint, const char *content_type,
                          char **body_data, int body_data_count,
                          char **headers, int headers_count,
                          char **cookies, int cookies_count) {
    char *message = calloc(BUFLEN, sizeof(char));
    if (!message) return NULL;

    char *line = calloc(LINELEN, sizeof(char));
    if (!line) return NULL;

    sprintf(line, "PUT %s HTTP/1.1", endpoint);
    compute_message(message, line);

    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    for (int i = 0; i < headers_count; i++) {
        compute_message(message, headers[i]);
    }

    sprintf(line, "Content-Type: %s", content_type);
    compute_message(message, line);

    if (cookies_count > 0) {
        strcpy(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++) {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
                strcat(line, "; ");
        }
        compute_message(message, line);
    }

    size_t total_body_len = 0;
    for (int i = 0; i < body_data_count; i++) {
        total_body_len += strlen(body_data[i]);
    }
    sprintf(line, "Content-Length: %zu", total_body_len);
    compute_message(message, line);

    compute_message(message, "");

    for (int i = 0; i < body_data_count; i++) {
        strcat(message, body_data[i]);
    }

    free(line);
    return message;
}