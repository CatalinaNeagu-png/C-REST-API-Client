#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include "helpers.h"
#include "requests.h"
#include "buffer.h"

#define HOST "63.32.125.183"
#define PORT 8081
#define MAX_STRING_SIZE 512
#define JSON_SIZE 4096
#define MAX_MOVIES 1000
#define MAX_COLLECTIONS 100

#define ADMIN_LOGIN "/api/v1/tema/admin/login"
#define ADMIN_USERS "/api/v1/tema/admin/users"
#define ADMIN_LOGOUT "/api/v1/tema/admin/logout"
#define USER_LOGIN "/api/v1/tema/user/login"
#define USER_LOGOUT "/api/v1/tema/user/logout"
#define LIBRARY_ACCESS "/api/v1/tema/library/access"
#define MOVIES "/api/v1/tema/library/movies"
#define COLLECTIONS "/api/v1/tema/library/collections"
#define APP_JSON "application/json"

static int real_ids[MAX_MOVIES];
static int movie_cnt = 0;
static char movie_titles[MAX_MOVIES][MAX_STRING_SIZE];
char *cookie = NULL;

static int collection_ids[MAX_COLLECTIONS];
static int collection_count = 0;

struct Movie {
    int id;
    char title[MAX_STRING_SIZE];
};

struct Collection {
    int id;
    char title[MAX_STRING_SIZE];
};

char *user_json(const char *username, const char *password) {
    char *json = malloc(JSON_SIZE);
    snprintf(json, JSON_SIZE, "{\"username\":\"%s\", \"password\":\"%s\"}", username, password);
    return json;
}

char *user_login_json(const char *admin_username, const char *username, const char *password) {
    char *json = malloc(JSON_SIZE);
    snprintf(json, JSON_SIZE,
             "{\"admin_username\":\"%s\",\"username\":\"%s\",\"password\":\"%s\"}",
             admin_username, username, password);
    return json;
}

int *get_collection_ids(int *cnt) {
    *cnt = collection_count;
    return collection_ids;
}

int movie_cmp(const void *a, const void *b) {
    const struct Movie *ma = (const struct Movie *)a;
    const struct Movie *mb = (const struct Movie *)b;
    return ma->id - mb->id;
}

int collection_cmp(const void *a, const void *b) {
    const struct Collection *ca = (const struct Collection *)a;
    const struct Collection *cb = (const struct Collection *)b;
    return ca->id - cb->id;
}

void login_admin(int sockfd) {
    char username[MAX_STRING_SIZE];
    char password[MAX_STRING_SIZE];

    printf("username = ");
    fflush(stdout);
    fgets(username, MAX_STRING_SIZE, stdin);
    trim_newline(username);

    printf("password = ");
    fflush(stdout);
    fgets(password, MAX_STRING_SIZE, stdin);
    trim_newline(password);

    if (strncmp(username, "admin_", 6) == 0) {
        memmove(username, username + 6, strlen(username + 6) + 1);
    }

    char *body = user_login_json(username, username, password);
    char *body_data[] = { body };
    char *request = compute_post_request(HOST, ADMIN_LOGIN, APP_JSON,
                                         body_data, 1, NULL, 0);

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    char *tmp_cookie = extract_cookie(response);
    if (tmp_cookie) {
        if (cookie) free(cookie);
        cookie = tmp_cookie;
        printf("SUCCESS: Admin autentificat cu succes\n");
    } else {
        printf("ERROR: Autentificare esuata\n");
    }
}

void logout(int sockfd) {
    if (!cookie) {
        printf("ERROR: Admin neautentificat\n"); return;
    }
    char *cookies[] = { cookie };
    char *request = compute_get_request(HOST, USER_LOGOUT, NULL, NULL, 0, cookies, 1);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Utilizator delogat\n");
        free(cookie);
        cookie = NULL;
    } else {
        printf("ERROR: Logout esuat\n");
    }
}

void logout_admin(int sockfd) {
    if (!cookie) {
        printf("ERROR: Admin neautentificat\n"); return;
    }
    char *cookies[] = { cookie };
    char *request = compute_get_request(HOST, ADMIN_LOGOUT, NULL, NULL, 0, cookies, 1);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);
    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Admin delogat\n");
        free(cookie);
        cookie = NULL;
    } else {
        printf("ERROR: Logout esuat\n");
    }
}

void add_user(int sockfd) {
    if (!cookie) {
        printf("ERROR: Admin neautentificat\n"); return;
    }
    char username[MAX_STRING_SIZE], password[MAX_STRING_SIZE];

    printf("username = ");
    fflush(stdout);
    fgets(username, MAX_STRING_SIZE, stdin);
    trim_newline(username);

    printf("password = ");
    fflush(stdout);
    fgets(password, MAX_STRING_SIZE, stdin);
    trim_newline(password);

    char *body = user_json(username, password);
    char *body_data[] = { body };
    char *cookies[] = { cookie };

    char *request = compute_post_request(HOST, ADMIN_USERS, APP_JSON, body_data, 1, cookies, 1);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "201 CREATED")) {
        printf("SUCCESS: Utilizator adaugat cu succes\n");
    } else if (strstr(response, "409 Conflict")) {
        printf("ERROR: Utilizatorul exista deja\n");
    } else {
        printf("ERROR: add_user esuat\n");
    }
}

void get_users(int sockfd) {
    if (!cookie) {
        printf("ERROR: Admin neautentificat\n");
        return;
    }

    char *cookies[] = { cookie };
    char *request = compute_get_request(HOST, ADMIN_USERS, NULL, NULL, 0, cookies, 1);

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Lista utilizatorilor\n");

        char *json_start = strchr(response, '[');
        int idx = 1;
        char *i = json_start;
        char username[100], password[100];

        while ((i = strstr(i, "{\"id\":")) != NULL) {
            if (sscanf(i, "{\"id\":%*d,\"password\":\"%99[^\"]\",\"username\":\"%99[^\"]\"}",
                password, username) == 2) {
                printf("#%d %s:%s\n", idx++, username, password);
            }
            i++;
        }
    } else {
        printf("ERROR: get_users esuat\n");
    }
}

void delete_user(int sockfd) {
    if (!cookie) {
        printf("ERROR: Admin neautentificat\n");
        return;
    }

    char username[MAX_STRING_SIZE];
    char endpoint[JSON_SIZE];

    printf("username = ");
    fflush(stdout);
    fgets(username, MAX_STRING_SIZE, stdin);
    trim_newline(username);

    snprintf(endpoint, JSON_SIZE, "/api/v1/tema/admin/users/%s", username);

    char *cookies[] = { cookie };
    char *request = compute_delete_request(HOST, endpoint, cookies, 1);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Utilizator sters\n");
    } else {
        printf("ERROR: delete_user esuat\n");
    }
}

void login(int sockfd) {
    char admin_username[MAX_STRING_SIZE];
    char username[MAX_STRING_SIZE];
    char password[MAX_STRING_SIZE];

    printf("admin_username = ");
    fflush(stdout);
    fgets(admin_username, MAX_STRING_SIZE, stdin);
    trim_newline(admin_username);

    printf("username = ");
    fflush(stdout);
    fgets(username, MAX_STRING_SIZE, stdin);
    trim_newline(username);

    printf("password = ");
    fflush(stdout);
    fgets(password, MAX_STRING_SIZE, stdin);
    trim_newline(password);

    char *body = user_login_json(admin_username, username, password);
    char *body_data[] = { body };
    char *request = compute_post_request(HOST, USER_LOGIN, APP_JSON, body_data, 1, NULL, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        char *new_cookie = extract_cookie(response);
        if (new_cookie) {
            if (cookie) free(cookie);
            cookie = new_cookie;
            printf("SUCCESS: Autentificare reusita\n");
        } else {
            printf("ERROR: Cookie esuat\n");
        }
    } else {
        printf("ERROR: Autentificare esuata\n");
    }
}

void get_movies(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_get_request(HOST, MOVIES, NULL, headers, 1, NULL, 0);
    send_to_server(sockfd, request);
    free(request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Lista filmelor\n");

        char *json = strstr(response, "[");
        char *i = json;
        movie_cnt = 0;

        struct Movie temp_movies[MAX_MOVIES];
        int cnt = 0;

        while ((i = strstr(i, "{\"id\":"))) {
            int id;
            char title[MAX_STRING_SIZE];

            if (sscanf(i, "{\"id\":%d,\"title\":\"%[^\"]\"", &id, title) == 2) {
                temp_movies[cnt].id = id;
                strncpy(temp_movies[cnt].title, title, MAX_STRING_SIZE);
                cnt++;
            }
            i++;
        }

        qsort(temp_movies, cnt, sizeof(struct Movie), movie_cmp);

        movie_cnt = cnt;
        for (int i = 0; i < cnt; i++) {
            real_ids[i] = temp_movies[i].id;
            strcpy(movie_titles[i], temp_movies[i].title);
            printf("#%d %s\n", i + 1, movie_titles[i]);
        }
    } else {
        printf("ERROR: get_movies esuat\n");
    }
}

void get_movie(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("id = ");
    fflush(stdout);
    char input[16];
    fgets(input, sizeof(input), stdin);
    trim_newline(input);
    int idx = atoi(input);

    if (idx < 1 || idx > movie_cnt) {
        printf("ERROR: Index invalid\n");
        return;
    }

    int real_id = real_ids[idx - 1];

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char endpoint[JSON_SIZE];
    snprintf(endpoint, JSON_SIZE, "/api/v1/tema/library/movies/%d", real_id);

    char *request = compute_get_request(HOST, endpoint, NULL, headers, 1, NULL, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        char *body = strstr(response, "{");
        char *title = extract_json_value(body, "title");
        char *year = extract_json_value(body, "year");
        char *description = extract_json_value(body, "description");
        char *rating = extract_json_value(body, "rating");

        printf("SUCCESS: Detalii film\n");
        printf("title: %s\n", title);
        printf("year: %s\n", year);
        printf("description: %s\n", description);
        printf("rating: %s\n", rating);
    } else {
        printf("ERROR: get_movie esuat\n");
    }
}

void add_movie(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    char title[MAX_STRING_SIZE];
    char year[MAX_STRING_SIZE];
    char description[MAX_STRING_SIZE];
    char rating[MAX_STRING_SIZE];

    printf("title = "); fflush(stdout);
    fgets(title, MAX_STRING_SIZE, stdin);
    trim_newline(title);

    printf("year = ");
    fflush(stdout);
    fgets(year, MAX_STRING_SIZE, stdin);
    trim_newline(year);

    printf("description = ");
    fflush(stdout);
    fgets(description, MAX_STRING_SIZE, stdin);
    trim_newline(description);

    printf("rating = ");
    fflush(stdout);
    fgets(rating, MAX_STRING_SIZE, stdin);
    trim_newline(rating);

    char body[JSON_SIZE];
    snprintf(body, JSON_SIZE, "{\"title\":\"%s\", \"year\":%s, \"description\":\"%s\", \"rating\":%s}",
             title, year, description, rating);

    char *body_data[] = { body };
    char *cookies[] = { cookie };
    char *request = compute_post_request(HOST, MOVIES, APP_JSON, body_data, 1, cookies, 1);

    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "201 CREATED")) {
        printf("SUCCESS: Film adaugat\n");
    } else {
        printf("ERROR: add_movie esuat\n");
    }
}

void delete_movie(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("id = ");
    fflush(stdout);
    char input[16];
    fgets(input, sizeof(input), stdin);
    trim_newline(input);
    int idx = atoi(input);

    if (idx < 1 || idx > movie_cnt) {
        printf("ERROR: Index invalid\n");
        return;
    }

    int real_id = real_ids[idx - 1];

    char endpoint[JSON_SIZE];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/movies/%d", real_id);

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());

    char *request = compute_delete_request(HOST, endpoint, NULL, 0);
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Film sters cu succes\n");
    } else {
        printf("ERROR: delete_movie esuat\n");
    }
}

void update_movie(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    char input[16];
    printf("id = ");
    fflush(stdout);
    fgets(input, sizeof(input), stdin);
    trim_newline(input);
    int idx = atoi(input);

    if (idx < 1 || idx > movie_cnt) {
        printf("ERROR: Invalid movie index\n");
        return;
    }

    int real_id = real_ids[idx - 1];

    char title[MAX_STRING_SIZE];
    char year[MAX_STRING_SIZE];
    char description[MAX_STRING_SIZE];
    char rating[MAX_STRING_SIZE];

    printf("title = ");
    fflush(stdout);
    fgets(title, MAX_STRING_SIZE, stdin);
    trim_newline(title);

    printf("year = ");
    fflush(stdout);
    fgets(year, MAX_STRING_SIZE, stdin);
    trim_newline(year);

    printf("description = ");
    fflush(stdout);
    fgets(description, MAX_STRING_SIZE, stdin);
    trim_newline(description);

    printf("rating = ");
    fflush(stdout);
    fgets(rating, MAX_STRING_SIZE, stdin);
    trim_newline(rating);

    char body[JSON_SIZE];
    snprintf(body, JSON_SIZE, "{\"title\":\"%s\",\"year\":%s,\"description\":\"%s\",\"rating\":%s}",
             title, year, description, rating);

    char endpoint[256];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/movies/%d", real_id);

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };
    char *body_data[] = { body };

    char *request = compute_put_request(HOST, endpoint, APP_JSON, body_data, 1, headers, 1, NULL, 0);

    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Film actualizat\n");
    } else {
        printf("ERROR: update_movie esuat\n");
    }
}

void get_collections(int sockfd) {
    if (!cookie || !get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_get_request(HOST, COLLECTIONS, NULL, headers, 1, NULL, 0);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);
    collection_count = 0;

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Lista colectiilor\n");

        char *json = strchr(response, '[');
        if (!json) {
            free(response);
            return;
        }

        struct Collection temp_collections[MAX_COLLECTIONS];
        int cnt = 0;
        char *i = json;

        while ((i = strstr(i, "{\"id\":")) != NULL && cnt < MAX_COLLECTIONS) {
            int id = 0;
            char *title_ptr = strstr(i, "\"title\":\"");
            if (!title_ptr) break;

            title_ptr += strlen("\"title\":\"");
            char *title_end = strchr(title_ptr, '"');
            if (!title_end) break;

            int len = title_end - title_ptr;
            if (len >= MAX_STRING_SIZE) len = MAX_STRING_SIZE - 1;

            strncpy(temp_collections[cnt].title, title_ptr, len);
            temp_collections[cnt].title[len] = '\0';

            if (sscanf(i, "{\"id\":%d", &id) == 1) {
                temp_collections[cnt].id = id;
                cnt++;
            }

            i = title_end + 1;
        }

        qsort(temp_collections, cnt, sizeof(struct Collection), collection_cmp);

        collection_count = cnt;
        for (int i = 0; i < cnt; i++) {
            collection_ids[i] = temp_collections[i].id;
            printf("#%d %s\n", i + 1, temp_collections[i].title);
        }
    } else {
        printf("ERROR: get_collections esuat\n");
    }
}

void get_collection(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("id = ");
    char input[16];
    fgets(input, sizeof(input), stdin);
    trim_newline(input);
    int idx = atoi(input);

    if (idx < 1 || idx > collection_count) {
        printf("ERROR: Index invalid\n");
        return;
    }

    int real_id = collection_ids[idx - 1];

    char endpoint[LINELEN];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/collections/%d", real_id);

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_get_request(HOST, endpoint, NULL, headers, 1, NULL, 0);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (!strstr(response, "200 OK")) {
        printf("ERROR: get_collection esuat\n");
        free(response);
        return;
    }

    char *json = strstr(response, "{");
    char *collection_title = NULL;
    char *search = json;
    while ((search = strstr(search, "\"title\":\"")) != NULL) {
        char *val_start = search + strlen("\"title\":\"");
        char *val_end = strchr(val_start, '"');
        if (val_end) {
            free(collection_title);
            size_t len = val_end - val_start;
            collection_title = calloc(len + 1, sizeof(char));
            strncpy(collection_title, val_start, len);
        }
        search = search + 8;
    }

    char *owner = NULL;
    char *owner_pos = strstr(json, "\"owner\":\"");
    if (owner_pos) {
        owner_pos += strlen("\"owner\":\"");
        char *owner_end = strchr(owner_pos, '"');
        if (owner_end) {
            size_t len = owner_end - owner_pos;
            owner = calloc(len + 1, sizeof(char));
            strncpy(owner, owner_pos, len);
        }
    }

    char *movies_ptr = strstr(json, "\"movies\":[");
    char *movie_titles[MAX_MOVIES];
    int movie_cnt_aux = 0;

    if (movies_ptr) {
        movies_ptr += strlen("\"movies\":[");
        while ((movies_ptr = strstr(movies_ptr, "{\"id\":")) != NULL) {
            char *title_ptr = strstr(movies_ptr, "\"title\":\"");
            if (!title_ptr) break;

            title_ptr += strlen("\"title\":\"");
            char *title_end = strchr(title_ptr, '"');
            if (!title_end) break;

            int len = title_end - title_ptr;
            if (len >= MAX_STRING_SIZE) len = MAX_STRING_SIZE - 1;

            movie_titles[movie_cnt_aux] = calloc(len + 1, sizeof(char));
            strncpy(movie_titles[movie_cnt_aux], title_ptr, len);
            movie_titles[movie_cnt_aux][len] = '\0';

            movie_cnt_aux++;
            movies_ptr = title_end + 1;
        }
    }

    printf("SUCCESS: Detalii colectie\n");
    printf("title: %s\n", collection_title);
    printf("owner: %s\n", owner);

    for (int i = 0; i < movie_cnt_aux; i++) {
        printf("#%d: %s\n", i + 1, movie_titles[i]);
        free(movie_titles[i]);
    }
}

void add_collection(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("title = ");
    char title[MAX_STRING_SIZE];
    fgets(title, MAX_STRING_SIZE, stdin);
    trim_newline(title);

    printf("num_movies = ");
    char buf[8];
    fgets(buf, sizeof(buf), stdin);
    int n = atoi(buf);

    int movie_i[n];
    for (int i = 0; i < n; i++) {
        char line[MAX_STRING_SIZE];
        printf("movie_id[%d] = ", i);
        fgets(line, MAX_STRING_SIZE, stdin);
        trim_newline(line);
        movie_i[i] = atoi(line);
    }

    char body[JSON_SIZE];
    snprintf(body, sizeof(body), "{\"title\":\"%s\"}", title);
    char *body_data[] = { body };

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_post_request(HOST, COLLECTIONS, APP_JSON, body_data, 1, headers, 1);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "201 CREATED")) {
        printf("SUCCESS: Colectie adaugata\n");

        char *id_ptr = strstr(response, "\"id\":");
        if (id_ptr) {
            int new_collection_id = atoi(id_ptr + 5);

            for (int i = 0; i < n; i++) {
                int movie_idx = movie_i[i];
                if (movie_idx < 1 || movie_idx > movie_cnt) {
                    printf("ERROR: Index invalid\n");
                    continue;
                }

                int real_mid = real_ids[movie_idx - 1];
                char endpoint[JSON_SIZE];
                snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/collections/%d/movies", new_collection_id);

                char movie_body[64];
                snprintf(movie_body, sizeof(movie_body), "{\"id\":%d}", real_mid);
                char *movie_body_data[] = { movie_body };
                char *request_movie = compute_post_request(HOST, endpoint, APP_JSON, movie_body_data, 1, headers, 1);
                send_to_server(sockfd, request_movie);

                char *movie_response = receive_from_server(sockfd);

                if (strstr(movie_response, "201 CREATED")) {
                    printf("SUCCESS: Film adaugat in colectie\n");
                } else {
                    printf("ERROR: add_collection esuat\n");
                }
            }
        } else {
            printf("ERROR: ID invalid\n");
        }
    } else {
        printf("ERROR: add_collection esuat\n");
    }
}

void delete_collection(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("id = ");
    char input[16];
    fgets(input, sizeof(input), stdin);
    trim_newline(input);
    int idx = atoi(input);

    if (idx < 1 || idx > collection_count) {
        printf("ERROR: Index invalid\n");
        return;
    }

    int real_id = collection_ids[idx - 1];

    char endpoint[JSON_SIZE];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/collections/%d", real_id);

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_delete_request(HOST, endpoint, headers, 1);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Colectie stearsa\n");
    } else {
        printf("ERROR: delete_collection esuat\n");
    }
}

void add_movie_to_collection(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("collection_id = ");
    char buf[16];
    fgets(buf, sizeof(buf), stdin);
    int idx = atoi(buf);
    if (idx < 1 || idx > collection_count) {
        printf("ERROR: Index invalid\n");
        return;
    }
    int real_id = collection_ids[idx - 1];

    printf("movie_id = ");
    char mov_buf[16];
    fgets(mov_buf, sizeof(mov_buf), stdin);
    int midx = atoi(mov_buf);
    if (midx < 1 || midx > movie_cnt) {
        printf("ERROR: Index invalid\n");
        return;
    }
    int real_mid = real_ids[midx - 1];

    char endpoint[JSON_SIZE];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/collections/%d/movies", real_id);

    char movie_body[64];
    snprintf(movie_body, sizeof(movie_body), "{\"id\":%d}", real_mid);
    char *body_data[] = { movie_body };

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_post_request(HOST, endpoint, APP_JSON, body_data, 1, headers, 1);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);

    if (strstr(response, "201 CREATED")) {
        printf("SUCCESS: Film adaugat in colectie\n");
    } else {
        printf("ERROR: add_movie_to_collection esuat\n");
    }
}

void delete_movie_from_collection(int sockfd) {
    if (!get_jwt_token()) {
        printf("ERROR: Lipsa JWT token\n");
        return;
    }

    printf("collection_id = ");
    char buf[16];
    fgets(buf, sizeof(buf), stdin);
    int idx = atoi(buf);
    if (idx < 1 || idx > collection_count) {
        printf("ERROR: Index invalid\n");
        return;
    }
    int real_id = collection_ids[idx - 1];

    printf("movie_id = ");
    char mov_buf[16];
    fgets(mov_buf, sizeof(mov_buf), stdin);
    int midx = atoi(mov_buf);
    if (midx < 1 || midx > movie_cnt) {
        printf("ERROR: Index invalid\n");
        return;
    }
    int real_mid = real_ids[midx - 1];

    char endpoint[JSON_SIZE];
    snprintf(endpoint, sizeof(endpoint), "/api/v1/tema/library/collections/%d/movies/%d", real_id, real_mid);

    char auth_header[LINELEN];
    snprintf(auth_header, LINELEN, "Authorization: Bearer %s", get_jwt_token());
    char *headers[] = { auth_header };

    char *request = compute_delete_request(HOST, endpoint, headers, 1);
    send_to_server(sockfd, request);

    char *response = receive_from_server(sockfd);
    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Film sters din colectie\n");
    } else {
        printf("ERROR: delete_movie_from_collection esuat\n");
    }
}

void get_access(int sockfd) {
    if (!cookie) {
        printf("ERROR: Lipsa cookie\n");
        return;
    }
    
    char *cookies[] = { cookie };
    char *request = compute_get_request(HOST, LIBRARY_ACCESS, NULL, NULL, 0, cookies, 1);
    
    send_to_server(sockfd, request);
    char *response = receive_from_server(sockfd);

    if (strstr(response, "200 OK")) {
        printf("SUCCESS: Token JWT primit\n");
        char *token_start = strstr(response, "\"token\":\"");
        if (token_start) {
            token_start += 9;
            char *token_end = strchr(token_start, '\"');
            if (token_end) {
                int token_len = token_end - token_start;
                char *token = malloc(token_len + 1);
                strncpy(token, token_start, token_len);
                token[token_len] = '\0';

                store_jwt_token(token);
                printf("JWT token primit\n");
            }
        }
    } else {
        printf("ERROR: get_access esuat\n");
    }

    free(request);
    free(response);
}

int main() {
    int sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
    char command[BUFLEN];

    while (1) {
        if (fgets(command, BUFLEN, stdin) == NULL) {
            fflush(stdout);
            break;
        }

        trim_newline(command);

        if (strcmp(command, "exit") == 0) break;


        if (strcmp(command, "login_admin") == 0) login_admin(sockfd);
        else if (strcmp(command, "add_user") == 0) add_user(sockfd);
        else if (strcmp(command, "get_users") == 0) get_users(sockfd);
        else if (strcmp(command, "delete_user") == 0) delete_user(sockfd);

        else if (strcmp(command, "login") == 0) login(sockfd);
        else if (strcmp(command, "get_access") == 0) get_access(sockfd);
        else if (strcmp(command, "get_movies") == 0) get_movies(sockfd);
        else if (strcmp(command, "get_movie") == 0) get_movie(sockfd);
        else if (strcmp(command, "add_movie") == 0) add_movie(sockfd);
        else if (strcmp(command, "delete_movie") == 0) delete_movie(sockfd);
        else if (strcmp(command, "update_movie") == 0) update_movie(sockfd);

        else if (strcmp(command, "get_collections") == 0) get_collections(sockfd);
        else if (strcmp(command, "get_collection") == 0) get_collection(sockfd);
        else if (strcmp(command, "add_collection") == 0) add_collection(sockfd);
        else if (strcmp(command, "delete_collection") == 0) delete_collection(sockfd);
        else if (strcmp(command, "add_movie_to_collection") == 0) add_movie_to_collection(sockfd);
        else if (strcmp(command, "delete_movie_from_collection") == 0) delete_movie_from_collection(sockfd);
        else if (strcmp(command, "logout") == 0) {
            logout(sockfd);
            close_connection(sockfd);
            sockfd = open_connection(HOST, PORT, AF_INET, SOCK_STREAM, 0);
            continue;
        } else if (strcmp(command, "logout_admin") == 0) logout_admin(sockfd);
    }

    close_connection(sockfd);
    return 0;
}