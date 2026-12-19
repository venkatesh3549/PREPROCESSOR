#include "preprocessor.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int is_name_start(char c)
{
    return isalpha((unsigned char)c) || c == '_';
}

static int is_name_char(char c)
{
    return isalnum((unsigned char)c) || c == '_';
}

static void trim(char *s)
{
    size_t start = 0;
    size_t len;
    while (isspace((unsigned char)s[start]))
        start++;
    if (start != 0)
        memmove(s, s + start, strlen(s + start) + 1);
    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
}

static Macro *find_macro(const MacroTable *table, const char *name)
{
    size_t i;
    for (i = 0; i < table->count; i++) {
        if (strcmp(table->items[i].name, name) == 0)
            return (Macro *)&table->items[i];
    }
    return NULL;
}

static void append_text(char *out, size_t cap, size_t *used,
                        const char *text)
{
    while (*text != '\0' && *used + 1 < cap)
        out[(*used)++] = *text++;
    if (cap > 0)
        out[*used] = '\0';
}

static int read_arguments(const char **position,
                          char args[MAX_ARGS][MAX_VALUE])
{
    const char *p = *position;
    int count = 0;
    int level = 0;
    size_t used = 0;
    if (*p != '(')
        return -1;
    p++;
    while (isspace((unsigned char)*p))
        p++;
    if (*p == ')') {
        *position = p + 1;
        return 0;
    }
    while (*p != '\0') {
        char c = *p++;
        if (c == '(') {
            level++;
        } else if (c == ')') {
            if (level == 0) {
                args[count][used] = '\0';
                trim(args[count]);
                *position = p;
                return count + 1;
            }
            level--;
        } else if (c == ',' && level == 0) {
            args[count][used] = '\0';
            trim(args[count]);
            count++;
            if (count >= MAX_ARGS)
                return -1;
            used = 0;
            continue;
        }
        if (used + 1 < MAX_VALUE)
            args[count][used++] = c;
    }
    return -1;
}

static void expand_inner(const char *line, char *out, size_t cap,
                         const MacroTable *table, int depth)
{
    const char *p = line;
    size_t used = 0;
    int quote = 0;
    if (cap == 0)
        return;
    out[0] = '\0';
    if (depth > MAX_DEPTH) {
        append_text(out, cap, &used, line);
        return;
    }
    while (*p != '\0' && used + 1 < cap) {
        if (quote) {
            char one[2] = {*p, '\0'};
            append_text(out, cap, &used, one);
            if (*p == '\\' && p[1] != '\0') {
                p++;
                one[0] = *p;
                append_text(out, cap, &used, one);
            } else if (*p == quote) {
                quote = 0;
            }
            p++;
        } else if (*p == '"' || *p == '\'') {
            quote = *p;
            {
                char one[2] = {*p++, '\0'};
                append_text(out, cap, &used, one);
            }
        } else if (is_name_start(*p)) {
            char name[MAX_NAME];
            size_t n = 0;
            Macro *m;
            while (is_name_char(*p)) {
                if (n + 1 < sizeof name)
                    name[n++] = *p;
                p++;
            }
            name[n] = '\0';
            m = find_macro(table, name);
            if (m == NULL) {
                append_text(out, cap, &used, name);
            } else if (m->param_count == -1) {
                char expanded[MAX_VALUE * 2];
                expand_inner(m->value, expanded, sizeof expanded,
                             table, depth + 1);
                append_text(out, cap, &used, expanded);
            } else {
                const char *after_name = p;
                const char *arg_pos = p;
                char args[MAX_ARGS][MAX_VALUE] = {{0}};
                int argc;
                while (isspace((unsigned char)*arg_pos))
                    arg_pos++;
                argc = read_arguments(&arg_pos, args);
                if (argc != m->param_count) {
                    append_text(out, cap, &used, name);
                    p = after_name;
                } else {
                    char replaced[MAX_VALUE * 2] = "";
                    size_t rused = 0;
                    const char *v = m->value;
                    while (*v != '\0' && rused + 1 < sizeof replaced) {
                        if (is_name_start(*v)) {
                            char token[MAX_NAME];
                            size_t t = 0;
                            int param;
                            while (is_name_char(*v)) {
                                if (t + 1 < sizeof token)
                                    token[t++] = *v;
                                v++;
                            }
                            token[t] = '\0';
                            for (param = 0; param < m->param_count; param++) {
                                if (strcmp(token, m->params[param]) == 0)
                                    break;
                            }
                            if (param < m->param_count)
                                append_text(replaced, sizeof replaced,
                                            &rused, args[param]);
                            else
                                append_text(replaced, sizeof replaced,
                                            &rused, token);
                        } else {
                            char one[2] = {*v++, '\0'};
                            append_text(replaced, sizeof replaced,
                                        &rused, one);
                        }
                    }
                    {
                        char expanded[MAX_VALUE * 2];
                        expand_inner(replaced, expanded, sizeof expanded,
                                     table, depth + 1);
                        append_text(out, cap, &used, expanded);
                    }
                    p = arg_pos;
                }
            }
        } else {
            char one[2] = {*p++, '\0'};
            append_text(out, cap, &used, one);
        }
    }
}

void expand_macros(const char *line, char *output, size_t output_size,
                   const MacroTable *macros, int depth)
{
    expand_inner(line, output, output_size, macros, depth);
}

int define_macro(MacroTable *table, const char *line)
{
    char work[MAX_LINE];
    char *p;
    char *start;
    Macro macro;
    size_t name_len;
    size_t i;
    if (table == NULL || table->count > MAX_MACROS)
        return 0;
    snprintf(work, sizeof work, "%s", line);
    p = work;
    while (isspace((unsigned char)*p))
        p++;
    if (*p != '#')
        return 0;
    p++;
    while (isspace((unsigned char)*p))
        p++;
    if (strncmp(p, "define", 6) != 0 || is_name_char(p[6]))
        return 0;
    p += 6;
    while (isspace((unsigned char)*p))
        p++;
    start = p;
    if (!is_name_start(*p))
        return 0;
    while (is_name_char(*p))
        p++;
    name_len = (size_t)(p - start);
    if (name_len >= MAX_NAME)
        return 0;
    memset(&macro, 0, sizeof macro);
    memcpy(macro.name, start, name_len);
    macro.name[name_len] = '\0';
    if (*p == '(') {
        int count = 0;
        p++;
        while (1) {
            char *param_start;
            size_t param_len;
            while (isspace((unsigned char)*p))
                p++;
            if (*p == ')') {
                p++;
                break;
            }
            if (count >= MAX_ARGS || !is_name_start(*p))
                return 0;
            param_start = p;
            while (is_name_char(*p))
                p++;
            param_len = (size_t)(p - param_start);
            if (param_len >= MAX_NAME)
                return 0;
            memcpy(macro.params[count], param_start, param_len);
            macro.params[count][param_len] = '\0';
            count++;
            while (isspace((unsigned char)*p))
                p++;
            if (*p == ',') {
                p++;
                continue;
            }
            if (*p == ')') {
                p++;
                break;
            }
            return 0;
        }
        macro.param_count = count;
    } else {
        macro.param_count = -1;
    }
    while (*p == ' ' || *p == '\t')
        p++;
    snprintf(macro.value, sizeof macro.value, "%s", p);
    trim(macro.value);
    for (i = 0; i < table->count; i++) {
        if (strcmp(table->items[i].name, macro.name) == 0) {
            table->items[i] = macro;
            return 1;
        }
    }
    if (table->count >= MAX_MACROS)
        return 0;
    table->items[table->count++] = macro;
    return 1;
}
