#include "../../include/parse.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *strndup(const char *src, size_t n) {
    if (src == NULL) {
        return NULL;
    }

    // Find the actual length to copy (up to n characters or until null
    // terminator)
    size_t len = 0;
    while (len < n && src[len] != '\0') {
        len++;
    }

    // Allocate memory for the new string (+1 for null terminator)
    char *dst = malloc(len + 1);
    if (dst == NULL) {
        return NULL; // Memory allocation failed
    }

    // Copy the characters
    memcpy(dst, src, len);

    // Null terminate
    dst[len] = '\0';

    return dst;
}

struct nbus_request *nbus_request_parse(unsigned char *buffer, int buffer_len) {
    if (!buffer || buffer_len <= 0) {
        fprintf(stderr, "Invalid request format: empty buffer\n");
        return NULL;
    }

    unsigned char *cur = buffer;
    size_t remaining   = buffer_len;

    struct nbus_request *request = calloc(1, sizeof(struct nbus_request));
    if (!request) {
        fprintf(stderr, "Out of memory allocating request\n");
        return NULL;
    }

    // Must start with "NBUS"
    if (remaining < 4 || cur[0] != 'N' || cur[1] != 'B' || cur[2] != 'U' ||
        cur[3] != 'S') {
        fprintf(stderr, "Invalid request format: expected 'NBUS' prefix\n");
        free(request);
        return NULL;
    }

    cur       += 4;
    remaining -= 4;

    // Find object path terminator (0xFF)
    unsigned char *obj_path_end = memchr(cur, 0xFF, remaining);
    if (!obj_path_end) {
        fprintf(stderr,
                "Invalid request format: no object path terminator found\n");
        free(request);
        return NULL;
    }

    request->obj_path = strndup((const char *)cur, obj_path_end - cur);
    if (!request->obj_path) {
        fprintf(stderr, "Out of memory for object path\n");
        free(request);
        return NULL;
    }

    // Move past the terminator
    remaining -= (obj_path_end + 1 - cur);
    cur        = obj_path_end + 1;

    if (remaining == 0) {
        fprintf(stderr, "Invalid request format: missing type indicator\n");
        free(request->obj_path);
        free(request);
        return NULL;
    }

    if (cur[0] == 'C') {
        // It's a child request
        cur++;
        remaining--;

        struct child_request *child = calloc(1, sizeof(struct child_request));
        if (!child) {
            fprintf(stderr, "Out of memory for child request\n");
            free(request->obj_path);
            free(request);
            return NULL;
        }

        unsigned char *child_name_end = memchr(cur, 0xFF, remaining);
        if (!child_name_end) {
            fprintf(stderr,
                    "Invalid request format: no child name terminator found\n");
            free(child);
            free(request->obj_path);
            free(request);
            return NULL;
        }

        child->child_name = strndup((const char *)cur, child_name_end - cur);
        if (!child->child_name) {
            fprintf(stderr, "Out of memory for child name\n");
            free(child);
            free(request->obj_path);
            free(request);
            return NULL;
        }

        request->child = child;
        printf("Child request: %s.%s\n", request->obj_path, child->child_name);

    } else {
        // It's a method call
        cur++;
        remaining--;

        struct method_call *method = calloc(1, sizeof(struct method_call));
        if (!method) {
            fprintf(stderr, "Out of memory for method call\n");
            free(request->obj_path);
            free(request);
            return NULL;
        }

        method->args = calloc(32, sizeof(char *)); // Cap at 32 args for safety
        if (!method->args) {
            fprintf(stderr, "Out of memory for argument array\n");
            free(method);
            free(request->obj_path);
            free(request);
            return NULL;
        }

        unsigned char *method_name_end = memchr(cur, 0xFF, remaining);
        if (!method_name_end) {
            fprintf(
                stderr,
                "Invalid request format: no method name terminator found\n");
            free(method->args);
            free(method);
            free(request->obj_path);
            free(request);
            return NULL;
        }

        method->method_name = strndup((const char *)cur, method_name_end - cur);
        if (!method->method_name) {
            fprintf(stderr, "Out of memory for method name\n");
            free(method->args);
            free(method);
            free(request->obj_path);
            free(request);
            return NULL;
        }

        remaining -= (method_name_end + 1 - cur);
        cur        = method_name_end + 1;

        while (remaining > 0 && method->arg_count < 32) {
            // End of argument list?
            if (*cur == 0xFF) {
                cur++;
                remaining--;
                break;
            }

            // Find the next comma and the next terminator
            unsigned char *comma = memchr(cur, ',', remaining);
            unsigned char *term  = memchr(cur, 0xFF, remaining);

            // Pick whichever comes first
            unsigned char *arg_end = NULL;
            if (comma && term) {
                arg_end = (comma < term) ? comma : term;
            } else if (comma) {
                arg_end = comma;
            } else if (term) {
                arg_end = term;
            } else {
                arg_end = cur + remaining; // no delimiter, take rest of buffer
            }

            // Copy arg
            size_t arg_len = arg_end - cur;
            method->args[method->arg_count] =
                strndup((const char *)cur, arg_len);
            if (!method->args[method->arg_count]) {
                fprintf(stderr, "Out of memory for argument\n");
                for (int i = 0; i < method->arg_count; i++)
                    free(method->args[i]);
                free(method->args);
                free(method->method_name);
                free(method);
                free(request->obj_path);
                free(request);
                return NULL;
            }
            method->arg_count++;

            // Advance past delimiter
            remaining -= (arg_end + 1 - cur);
            cur        = arg_end + 1;

            // Stop if we hit the terminator
            if (*arg_end == 0xFF) {
                break;
            }
        }

        request->method = method;

        printf("Method call: %s:%s(\n", request->obj_path, method->method_name);
        for (int i = 0; i < method->arg_count; i++) {
            printf("    arg[%d]: %s\n", i, method->args[i]);
        }
        printf(")\n");
    }

    return request;
}