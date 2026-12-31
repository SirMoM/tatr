// Copyright (C) 2026  Noah Ruben
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, see <https://www.gnu.org/licenses/>.
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

// TASK(20261231-122310): replace memory.h with nob temp storage (temp_alloc/temp_reset)
#include "memory.h"
#include "nob.h"
#include "serve.h"

#define KILO 1024 
#define MEMORY_CAPACITY KILO * KILO
#define REQUEST_BUFFER_CAPACITY (640 * KILO)

void handle_request(int fd, struct sockaddr_in *addr, Memory *memory);

bool serve(){
    const int port = 42069;

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        fprintf(stderr, "Could not create socket epicly: %s\n", strerror(errno));
        return false;
    }
    int option = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &option, sizeof(option));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    ssize_t err = bind(server_fd, (struct sockaddr*) &server_addr, sizeof(server_addr));
    if (err != 0) {
        fprintf(stderr, "Could not bind socket epicly: %s\n", strerror(errno));
        return false;
    }

    err = listen(server_fd, 69);
    if (err != 0) {
        fprintf(stderr, "Could not listen to socket, it's too quiet: %s\n", strerror(errno));
        return false;
    }

    printf("[INFO] Listening to http://0.0.0.0:%d/\n", port);

    Memory request_memory = {
        .capacity = MEMORY_CAPACITY,
        .buffer = malloc(MEMORY_CAPACITY)
    };

    assert(request_memory.buffer);
    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t client_addrlen = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_addrlen);
        if (client_fd < 0) {
            fprintf(stderr, "Could not accept connection. This is unacceptable! %s\n", strerror(errno));
            return false;
        }

        assert(client_addrlen == sizeof(client_addr));

        handle_request(client_fd, &client_addr, &request_memory);

        request_memory.size = 0;

        err = close(client_fd);
        if (err < 0) {
            fprintf(stderr, "Could not close client connection: %s\n", strerror(errno));

            return false;
        }
    }
    return true;
}

// TASK(20261231-121756): send an error response and keep serving instead of exit(1)
void http_error(int fd, int code, const char *format, ...)
{
    printf("fd: %d, code: %d, fmt: %s", fd, code, format);
    exit(1);
}
typedef enum {
    S_GET,
    S_POST,
    S_PUT,
    S_UNKNOWN,
    S_COUNT,
} http_method;

typedef struct {
    http_method method;
    String_View path;
    // String_View user_agent;
    // String_View accept;
} request;

static const char *http_method_names[] = {
    [S_GET]   = "GET",
    [S_POST]  = "POST",
    [S_PUT]   = "PUT",
    [S_UNKNOWN] = "UNKNOWN",
};

_Static_assert(ARRAY_LEN(http_method_names) == S_COUNT, "http_method_names out of sync with http_method");

const char *http_method_name(http_method method)
{
    if (method < 0 || method >= S_COUNT) return "UNKNOWN";
    return http_method_names[method];
}

const http_method http_method_from_string(String_View* str)
{
    for (int i=0; i<S_COUNT; i++) {
        sv_eq(sv_from_cstr(http_method_names[i]), *str);
        return i;
    }
    printf("[FATAL] Could not parse \""SV_Fmt"\" as http method!", SV_Arg(*str));
    exit(1);
}

// Returned string lives in temp storage; it is freed by temp_reset().
char *to_string(request *req)
{
    return temp_sprintf(
        "Request {\n"
        "    method: %s\n"
        "    path:   \""SV_Fmt"\"\n"
        "}",
        http_method_name(req->method),
        SV_Arg(req->path));
}

void parse_http_request(int request_buffer_size, char* request_buffer, request* req){
    printf("[TRACE] Request:\r\n%.*s\r\n\r\n", request_buffer_size, request_buffer);
    String_View request_sv = sv_from_parts(request_buffer, request_buffer_size);

    String_View f_row = sv_trim_right(sv_chop_by_delim(&request_sv, '\n'));
    String_View method_str = sv_chop_by_delim(&f_row, ' ');
    req->method = http_method_from_string(&method_str);
    req->path = sv_chop_by_delim(&f_row, ' ');
}

void handle_request(int fd, struct sockaddr_in *addr, Memory *memory)
{
    char request_buffer[REQUEST_BUFFER_CAPACITY];
    assert(addr);

    ssize_t request_buffer_size = read(fd, request_buffer, REQUEST_BUFFER_CAPACITY);

    if (request_buffer_size == 0) return http_error(fd, 400, "EOF");
    // Ignore all requests with a body
    // As soon as we want to do puts / createsA
    // TODO put/post
    if (request_buffer_size < 0)  return http_error(fd, 500, strerror(errno));
    request req;
    parse_http_request((int)request_buffer_size, request_buffer, &req);
    printf("[INFO] %s\r\n", to_string(&req));
    
    if (req.method != S_GET) { printf("[ERROR] HTTP METHOD NOT SUPPORTED\r\n"); exit(1); }

    if (sv_eq(req.path, SVLIT("/"))) {
        printf("TODO return tatr ls?");
    } else { 
        printf("TODO parse path and return contetn for task?");
        
    }

    char* response = "HTTP/1.1 200 OK\r\nContent-Length: %zu\r\nConnection: close\r\n\r\n%s";
    char* body = to_string(&req);

    const char* http =  temp_sprintf(response,strlen(body), body);
    dprintf(fd, "%s", http);
}

// UNUSED used if we parse the bodys of post and put requst
void parse_request_url(char* body)
{
    printf("[INFO] %s", body);
}

