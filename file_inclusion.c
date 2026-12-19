#include "preprocessor.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static int make_output_name(const char *input, char *output, size_t size)
{
    const char *slash = strrchr(input, '/');
    const char *dot = strrchr(input, '.');
    size_t length;
    if (dot != NULL && (slash == NULL || dot > slash))
        length = (size_t)(dot - input);
    else
        length = strlen(input);
    if (length + 3 >= size)
        return 0;
    memcpy(output, input, length);
    memcpy(output + length, ".i", 3);
    return 1;
}

static int parse_include(const char *line, char *filename, size_t size,
                         int *system_header)
{
    const char *p = line;
    const char *end;
    size_t length;
    char closing;
    while (isspace((unsigned char)*p))
        p++;
    if (*p++ != '#')
        return 0;
    while (isspace((unsigned char)*p))
        p++;
    if (strncmp(p, "include", 7) != 0 ||
        (isalnum((unsigned char)p[7]) || p[7] == '_'))
        return 0;
    p += 7;
    while (isspace((unsigned char)*p))
        p++;
    if (*p == '<') {
        closing = '>';
        *system_header = 1;
    } else if (*p == '"') {
        closing = '"';
        *system_header = 0;
    } else {
        return 0;
    }
    end = strchr(p + 1, closing);
    if (end == NULL)
        return 0;
    length = (size_t)(end - (p + 1));
    if (length == 0 || length >= size)
        return 0;
    memcpy(filename, p + 1, length);
    filename[length] = '\0';
    return 1;
}

static int open_local_include(const char *parent, const char *name,
                              char *resolved, size_t resolved_size,
                              FILE **result)
{
    const char *slash = strrchr(parent, '/');
    size_t directory_length = slash ? (size_t)(slash - parent + 1) : 0;
    size_t name_length = strlen(name);
    if (directory_length + name_length + 1 <= resolved_size) {
        if (directory_length)
            memcpy(resolved, parent, directory_length);
        memcpy(resolved + directory_length, name, name_length + 1);
        *result = fopen(resolved, "r");
        if (*result != NULL)
            return 1;
    }
    if (strlen(name) + 1 > resolved_size)
        return 0;
    strcpy(resolved, name);
    *result = fopen(resolved, "r");
    return *result != NULL;
}

static int process_stream(FILE *input, const char *input_name, FILE *output,
                          MacroTable *macros, int depth)
{
    char line[MAX_LINE];
    char clean[MAX_LINE];
    char expanded[MAX_LINE * 2];
    char include_name[512];
    int ok = 1;
    if (depth > MAX_DEPTH) {
        fprintf(stderr, "Error: include nesting is too deep.\n");
        return 0;
    }
    reset_comment_state();
    while (fgets(line, sizeof line, input) != NULL) {
        remove_comments(line, clean, sizeof clean);
        {
            int system_header = 0;
            if (parse_include(clean, include_name, sizeof include_name,
                              &system_header)) {
                if (system_header) {
                    fprintf(output, "#include <%s>\n", include_name);
                } else {
                    FILE *included = NULL;
                    char resolved[1024];
                    if (!open_local_include(input_name, include_name,
                                            resolved, sizeof resolved,
                                            &included)) {
                        fprintf(stderr, "Warning: cannot open local header '%s'\n",
                                include_name);
                        ok = 0;
                    } else {
                        if (!process_stream(included, resolved, output,
                                            macros, depth + 1))
                            ok = 0;
                        fclose(included);
                    }
                }
                continue;
            }
        }
        if (define_macro(macros, clean))
            continue;
        expand_macros(clean, expanded, sizeof expanded, macros, 0);
        fputs(expanded, output);
    }
    return ok;
}

int process_file(const char *input_name, const char *output_name,
                 MacroTable *macros, int depth)
{
    FILE *input;
    FILE *output;
    int ok;
    if (depth != 0) {
        fprintf(stderr, "Internal error: process_file should start at depth 0.\n");
        return 0;
    }
    input = fopen(input_name, "r");
    if (input == NULL) {
        perror(input_name);
        return 0;
    }
    output = fopen(output_name, "w");
    if (output == NULL) {
        perror(output_name);
        fclose(input);
        return 0;
    }
    ok = process_stream(input, input_name, output, macros, 0);
    fclose(input);
    if (fclose(output) != 0)
        ok = 0;
    return ok;
}

int main(int argc, char *argv[])
{
    MacroTable macros = {0};
    char output_name[1024];
    if (argc != 2) {
        fprintf(stderr, "Usage: ./mypreprocessor inputfile.c\n");
        return 1;
    }
    if (!make_output_name(argv[1], output_name, sizeof output_name)) {
        fprintf(stderr, "Error: input filename is too long.\n");
        return 1;
    }
    if (!process_file(argv[1], output_name, &macros, 0)) {
        fprintf(stderr, "Preprocessing finished with errors.\n");
        return 1;
    }
    printf("Preprocessing completed successfully.\n");
    printf("Output file: %s\n", output_name);
    return 0;
}
