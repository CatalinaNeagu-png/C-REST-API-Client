#ifndef _HELPERS_
#define _HELPERS_

#define BUFLEN 100000
#define LINELEN 1000

void store_jwt_token(char *token);

char *get_jwt_token();

void free_jwt_token();

char *extract_jwt_token(char *response);

void trim_newline(char *str);

char *extract_json_value(char *json, const char *key);

void error(const char *msg);

void compute_message(char *message, const char *line);

int open_connection(char *host_ip, int portno, int ip_type, int socket_type, int flag);

void close_connection(int sockfd);

void send_to_server(int sockfd, char *message);

char *receive_from_server(int sockfd);

char *basic_extract_json_response(char *str);

#endif
