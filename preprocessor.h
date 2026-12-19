#ifndef PREPROCESSOR_H
#define PREPROCESSOR_H
#include <stddef.h>
#include <stdio.h>
#define MAX_MACROS 256
#define MAX_NAME   128
#define MAX_VALUE  2048
#define MAX_LINE   8192
#define MAX_ARGS   32
#define MAX_DEPTH  20
typedef struct {
    char name[MAX_NAME];
    char params[MAX_ARGS][MAX_NAME];
    int param_count;              
    char value[MAX_VALUE];
} Macro;
typedef struct {
    Macro items[MAX_MACROS];
    size_t count;
} MacroTable;
void reset_comment_state(void);
void remove_comments(const char *input, char *output, size_t output_size);
int define_macro(MacroTable *table, const char *line);
void expand_macros(const char *line, char *output, size_t output_size,
                   const MacroTable *macros, int depth);
int process_file(const char *input_name, const char *output_name,
                 MacroTable *macros, int depth);
#endif
