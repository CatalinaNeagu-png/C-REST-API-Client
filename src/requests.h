#ifndef REQUESTS_H
#define REQUESTS_H

char *compute_get_request(char *host, char *url, char *query_params,
                          char **headers, int headers_count,
                          char **cookies, int cookies_count);

char *compute_post_request(char *host, char *url, char* content_type, char **body_data,
    int body_data_fields_count, char **cookies, int cookies_count);

char *compute_delete_request(char *host, char *url, char **cookies, int cookies_count);

char* extract_cookie(const char *response);

char* compute_put_request(const char *host, const char *endpoint, const char *content_type,
                          char **body_data, int body_data_count,
                          char **headers, int headers_count,
                          char **cookies, int cookies_count);

#endif
