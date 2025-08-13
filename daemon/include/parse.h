#ifndef PARSE_H
#define PARSE_H 1

struct method_call {
    char *method_name;
    char **args;
    int arg_count;
};

struct child_request {
    char *child_name;
};

struct nbus_request {
    char *obj_path;
    struct method_call *method;
    struct child_request *child;
};

struct nbus_request *nbus_request_parse(unsigned char *buffer, int buffer_len);

#endif // PARSE_H