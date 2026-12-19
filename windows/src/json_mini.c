#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "json_mini.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *s;
    size_t len;
    size_t pos;
    int depth;
} Parser;

static void skip_ws(Parser *p) {
    while (p->pos < p->len) {
        char c = p->s[p->pos];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            p->pos++;
        } else {
            break;
        }
    }
}

static JsonValue *alloc_val(JsonType t) {
    JsonValue *v = (JsonValue *)calloc(1, sizeof(JsonValue));
    if (v) v->type = t;
    return v;
}

static int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return -1;
}

static void append_utf8(char **buf, size_t *len, size_t *cap, unsigned int cp) {
    char tmp[4];
    size_t n = 0;
    if (cp <= 0x7Fu) {
        tmp[0] = (char)cp;
        n = 1;
    } else if (cp <= 0x7FFu) {
        tmp[0] = (char)(0xC0u | (cp >> 6));
        tmp[1] = (char)(0x80u | (cp & 0x3Fu));
        n = 2;
    } else if (cp <= 0xFFFFu) {
        tmp[0] = (char)(0xE0u | (cp >> 12));
        tmp[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[2] = (char)(0x80u | (cp & 0x3Fu));
        n = 3;
    } else if (cp <= 0x10FFFFu) {
        tmp[0] = (char)(0xF0u | (cp >> 18));
        tmp[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
        tmp[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[3] = (char)(0x80u | (cp & 0x3Fu));
        n = 4;
    }
    if (*len + n + 1 > *cap) {
        size_t ncap = (*cap == 0) ? 64 : (*cap * 2);
        while (ncap < *len + n + 1) ncap *= 2;
        char *nb = (char *)realloc(*buf, ncap);
        if (!nb) return;
        *buf = nb;
        *cap = ncap;
    }
    memcpy(*buf + *len, tmp, n);
    *len += n;
    (*buf)[*len] = '\0';
}

static void append_byte(char **buf, size_t *len, size_t *cap, char ch) {
    if (*len + 2 > *cap) {
        size_t ncap = (*cap == 0) ? 64 : (*cap * 2);
        char *nb = (char *)realloc(*buf, ncap);
        if (!nb) return;
        *buf = nb;
        *cap = ncap;
    }
    (*buf)[(*len)++] = ch;
    (*buf)[*len] = '\0';
}

static unsigned int read_hex4(Parser *p) {
    unsigned int val = 0;
    int i;
    if (p->pos + 4 > p->len) return 0;
    for (i = 0; i < 4; i++) {
        int d = hex_digit(p->s[p->pos + i]);
        if (d < 0) return 0;
        val = (val << 4) | (unsigned int)d;
    }
    p->pos += 4;
    return val;
}

static char *parse_string_raw(Parser *p) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    if (p->pos >= p->len || p->s[p->pos] != '"') return NULL;
    p->pos++;
    append_byte(&buf, &len, &cap, '\0');
    len = 0;
    if (buf) buf[0] = '\0';

    while (p->pos < p->len) {
        char c = p->s[p->pos++];
        if (c == '"') {
            return buf ? buf : (char *)calloc(1, 1);
        }
        if (c == '\\') {
            if (p->pos >= p->len) break;
            char esc = p->s[p->pos++];
            switch (esc) {
                case '"': append_byte(&buf, &len, &cap, '"'); break;
                case '\\': append_byte(&buf, &len, &cap, '\\'); break;
                case '/': append_byte(&buf, &len, &cap, '/'); break;
                case 'b': append_byte(&buf, &len, &cap, '\b'); break;
                case 'f': append_byte(&buf, &len, &cap, '\f'); break;
                case 'n': append_byte(&buf, &len, &cap, '\n'); break;
                case 'r': append_byte(&buf, &len, &cap, '\r'); break;
                case 't': append_byte(&buf, &len, &cap, '\t'); break;
                case 'u': {
                    unsigned int cp = read_hex4(p);
                    if (cp >= 0xD800u && cp <= 0xDBFFu && p->pos + 2 <= p->len &&
                        p->s[p->pos] == '\\' && p->s[p->pos + 1] == 'u') {
                        p->pos += 2;
                        unsigned int low = read_hex4(p);
                        if (low >= 0xDC00u && low <= 0xDFFFu) {
                            cp = 0x10000u + (((cp - 0xD800u) << 10) | (low - 0xDC00u));
                        }
                    }
                    append_utf8(&buf, &len, &cap, cp);
                    break;
                }
                default: append_byte(&buf, &len, &cap, esc); break;
            }
        } else {
            append_byte(&buf, &len, &cap, c);
        }
    }
    free(buf);
    return NULL;
}

static JsonValue *parse_value(Parser *p);

static JsonValue *parse_array(Parser *p) {
    JsonValue *arr = alloc_val(JSON_ARRAY);
    if (!arr) return NULL;
    p->pos++; /* '[' */
    skip_ws(p);
    if (p->pos < p->len && p->s[p->pos] == ']') {
        p->pos++;
        return arr;
    }
    while (p->pos < p->len) {
        JsonValue *item = parse_value(p);
        if (!item) {
            json_free(arr);
            return NULL;
        }
        if (arr->u.arr.count == arr->u.arr.cap) {
            size_t ncap = arr->u.arr.cap ? arr->u.arr.cap * 2 : 8;
            JsonValue **ni = (JsonValue **)realloc(arr->u.arr.items, ncap * sizeof(JsonValue *));
            if (!ni) {
                json_free(item);
                json_free(arr);
                return NULL;
            }
            arr->u.arr.items = ni;
            arr->u.arr.cap = ncap;
        }
        arr->u.arr.items[arr->u.arr.count++] = item;
        skip_ws(p);
        if (p->pos < p->len && p->s[p->pos] == ',') {
            p->pos++;
            continue;
        }
        if (p->pos < p->len && p->s[p->pos] == ']') {
            p->pos++;
            return arr;
        }
        json_free(arr);
        return NULL;
    }
    json_free(arr);
    return NULL;
}

static JsonValue *parse_object(Parser *p) {
    JsonValue *obj = alloc_val(JSON_OBJECT);
    if (!obj) return NULL;
    p->pos++; /* '{' */
    skip_ws(p);
    if (p->pos < p->len && p->s[p->pos] == '}') {
        p->pos++;
        return obj;
    }
    while (p->pos < p->len) {
        skip_ws(p);
        char *key = parse_string_raw(p);
        if (!key) {
            json_free(obj);
            return NULL;
        }
        skip_ws(p);
        if (p->pos >= p->len || p->s[p->pos] != ':') {
            free(key);
            json_free(obj);
            return NULL;
        }
        p->pos++;
        JsonValue *val = parse_value(p);
        if (!val) {
            free(key);
            json_free(obj);
            return NULL;
        }
        if (obj->u.obj.count == obj->u.obj.cap) {
            size_t ncap = obj->u.obj.cap ? obj->u.obj.cap * 2 : 8;
            JsonMember *nm = (JsonMember *)realloc(obj->u.obj.members, ncap * sizeof(JsonMember));
            if (!nm) {
                free(key);
                json_free(val);
                json_free(obj);
                return NULL;
            }
            obj->u.obj.members = nm;
            obj->u.obj.cap = ncap;
        }
        obj->u.obj.members[obj->u.obj.count].key = key;
        obj->u.obj.members[obj->u.obj.count].value = val;
        obj->u.obj.count++;
        skip_ws(p);
        if (p->pos < p->len && p->s[p->pos] == ',') {
            p->pos++;
            continue;
        }
        if (p->pos < p->len && p->s[p->pos] == '}') {
            p->pos++;
            return obj;
        }
        json_free(obj);
        return NULL;
    }
    json_free(obj);
    return NULL;
}

static JsonValue *parse_value(Parser *p) {
    skip_ws(p);
    if (p->pos >= p->len || p->depth > 64) return NULL;
    char c = p->s[p->pos];
    if (c == '"') {
        char *s = parse_string_raw(p);
        if (!s) return NULL;
        JsonValue *v = alloc_val(JSON_STRING);
        if (!v) { free(s); return NULL; }
        v->u.str_val = s;
        return v;
    }
    if (c == '{') {
        p->depth++;
        JsonValue *v = parse_object(p);
        p->depth--;
        return v;
    }
    if (c == '[') {
        p->depth++;
        JsonValue *v = parse_array(p);
        p->depth--;
        return v;
    }
    if (c == 't' && p->pos + 4 <= p->len && memcmp(p->s + p->pos, "true", 4) == 0) {
        p->pos += 4;
        JsonValue *v = alloc_val(JSON_BOOL);
        if (v) v->u.bool_val = 1;
        return v;
    }
    if (c == 'f' && p->pos + 5 <= p->len && memcmp(p->s + p->pos, "false", 5) == 0) {
        p->pos += 5;
        JsonValue *v = alloc_val(JSON_BOOL);
        if (v) v->u.bool_val = 0;
        return v;
    }
    if (c == 'n' && p->pos + 4 <= p->len && memcmp(p->s + p->pos, "null", 4) == 0) {
        p->pos += 4;
        return alloc_val(JSON_NULL);
    }
    if (c == '-' || isdigit((unsigned char)c)) {
        char *endp = NULL;
        double num = strtod(p->s + p->pos, &endp);
        if (endp == p->s + p->pos) return NULL;
        p->pos = (size_t)(endp - p->s);
        JsonValue *v = alloc_val(JSON_NUMBER);
        if (v) v->u.num_val = num;
        return v;
    }
    return NULL;
}

JsonValue *json_parse(const char *text, size_t len) {
    if (!text) return NULL;
    Parser p;
    p.s = text;
    p.len = len;
    p.pos = 0;
    p.depth = 0;
    return parse_value(&p);
}

void json_free(JsonValue *v) {
    size_t i;
    if (!v) return;
    switch (v->type) {
        case JSON_STRING:
            free(v->u.str_val);
            break;
        case JSON_ARRAY:
            for (i = 0; i < v->u.arr.count; i++) json_free(v->u.arr.items[i]);
            free(v->u.arr.items);
            break;
        case JSON_OBJECT:
            for (i = 0; i < v->u.obj.count; i++) {
                free(v->u.obj.members[i].key);
                json_free(v->u.obj.members[i].value);
            }
            free(v->u.obj.members);
            break;
        default:
            break;
    }
    free(v);
}

const JsonValue *json_obj_get(const JsonValue *obj, const char *key) {
    size_t i;
    if (!obj || obj->type != JSON_OBJECT || !key) return NULL;
    for (i = 0; i < obj->u.obj.count; i++) {
        if (strcmp(obj->u.obj.members[i].key, key) == 0) {
            return obj->u.obj.members[i].value;
        }
    }
    return NULL;
}

const char *json_get_str(const JsonValue *obj, const char *key, const char *fallback) {
    const JsonValue *v = json_obj_get(obj, key);
    return (v && v->type == JSON_STRING && v->u.str_val) ? v->u.str_val : fallback;
}

double json_get_num(const JsonValue *obj, const char *key, double fallback) {
    const JsonValue *v = json_obj_get(obj, key);
    return (v && v->type == JSON_NUMBER) ? v->u.num_val : fallback;
}

int json_get_int(const JsonValue *obj, const char *key, int fallback) {
    const JsonValue *v = json_obj_get(obj, key);
    return (v && v->type == JSON_NUMBER) ? (int)v->u.num_val : fallback;
}

int json_get_bool(const JsonValue *obj, const char *key, int fallback) {
    const JsonValue *v = json_obj_get(obj, key);
    if (!v) return fallback;
    if (v->type == JSON_BOOL) return v->u.bool_val;
    if (v->type == JSON_NUMBER) return v->u.num_val != 0.0;
    return fallback;
}

const JsonValue *json_arr_get(const JsonValue *arr, size_t idx) {
    if (!arr || arr->type != JSON_ARRAY || idx >= arr->u.arr.count) return NULL;
    return arr->u.arr.items[idx];
}

void json_append_escaped(char *dst, size_t dst_cap, size_t *pos, const char *src) {
    if (!dst || !pos || !src || dst_cap == 0) return;
    while (*src && *pos + 6 < dst_cap) {
        unsigned char c = (unsigned char)*src++;
        switch (c) {
            case '"': dst[(*pos)++] = '\\'; dst[(*pos)++] = '"'; break;
            case '\\': dst[(*pos)++] = '\\'; dst[(*pos)++] = '\\'; break;
            case '\n': dst[(*pos)++] = '\\'; dst[(*pos)++] = 'n'; break;
            case '\r': dst[(*pos)++] = '\\'; dst[(*pos)++] = 'r'; break;
            case '\t': dst[(*pos)++] = '\\'; dst[(*pos)++] = 't'; break;
            default:
                if (c < 0x20u) {
                    static const char hex[] = "0123456789abcdef";
                    dst[(*pos)++] = '\\';
                    dst[(*pos)++] = 'u';
                    dst[(*pos)++] = '0';
                    dst[(*pos)++] = '0';
                    dst[(*pos)++] = hex[(c >> 4) & 0xF];
                    dst[(*pos)++] = hex[c & 0xF];
                } else {
                    dst[(*pos)++] = (char)c;
                }
                break;
        }
    }
    if (*pos < dst_cap) dst[*pos] = '\0';
}
