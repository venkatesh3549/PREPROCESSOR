#include "preprocessor.h"
#include <stddef.h>

/* State is kept between lines so a block comment can span many lines. */
enum {
    NORMAL,
    STRING,
    CHARACTER,
    LINE_COMMENT,
    BLOCK_COMMENT
};

static int state = NORMAL;

void reset_comment_state(void)
{
    state = NORMAL;
}

void remove_comments(const char *input, char *output, size_t output_size)
{
    size_t i = 0;
    size_t j = 0;

    if (output_size == 0)
        return;

    while (input[i] != '\0' && j + 1 < output_size) {
        char c = input[i];
        char next = input[i + 1];

        if (state == NORMAL) {
            if (c == '"') {
                state = STRING;
                output[j++] = c;
                i++;
            } else if (c == '\'') {
                state = CHARACTER;
                output[j++] = c;
                i++;
            } else if (c == '/' && next == '/') {
                state = LINE_COMMENT;
                i += 2;
            } else if (c == '/' && next == '*') {
                state = BLOCK_COMMENT;
                i += 2;
            } else {
                output[j++] = c;
                i++;
            }
        } else if (state == STRING || state == CHARACTER) {
            output[j++] = c;
            i++;

            if (c == '\\' && input[i] != '\0' && j + 1 < output_size) {
                output[j++] = input[i++];
            } else if ((state == STRING && c == '"') ||
                       (state == CHARACTER && c == '\'')) {
                state = NORMAL;
            }
        } else if (state == LINE_COMMENT) {
            if (c == '\n') {
                output[j++] = '\n';
                state = NORMAL;
            }
            i++;
        } else { /* BLOCK_COMMENT */
            if (c == '*' && next == '/') {
                state = NORMAL;
                i += 2;
            } else {
                if (c == '\n')
                    output[j++] = '\n';
                i++;
            }
        }
    }

    output[j] = '\0';
}
