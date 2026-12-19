#ifndef IEM_JSON_MINI_H
#define IEM_JSON_MINI_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    JSON_NULL = 0,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

typedef struct JsonMember {
    char *key;
    JsonValue *value;
} JsonMember;

struct JsonValue {
    JsonType type;
    union {
        int bool_val;
        double num_val;
        char *str_val;
        struct {
            JsonValue **items;
            size_t count;
            size_t cap;
        } arr;
        struct {
            JsonMember *members;
            size_t count;
            size_t cap;
        } obj;
    } u;
};

JsonValue *json_parse(const char *text, size_t len);
void json_free(JsonValue *v);

const JsonValue *json_obj_get(const JsonValue *obj, const char *key);
const char *json_get_str(const JsonValue *obj, const char *key, const char *fallback);
double json_get_num(const JsonValue *obj, const char *key, double fallback);
int json_get_int(const JsonValue *obj, const char *key, int fallback);
int json_get_bool(const JsonValue *obj, const char *key, int fallback);
const JsonValue *json_arr_get(const JsonValue *arr, size_t idx);

/* Escapes UTF-8 string into JSON string body (without surrounding quotes). */
void json_append_escaped(char *dst, size_t dst_cap, size_t *pos, const char *src);

#ifdef __cplusplus
}
#endif

#endif
