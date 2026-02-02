#define SB_IMPLEMENTATION
#include "sb.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    String_Builder sb = {0};

    sb_append_cstr(&sb, "Hello");
    sb_append(&sb, ' ');
    sb_append_cstr(&sb, "World");
    sb_append_null(&sb);

    printf("sb: %p\n", (void*)&sb);
    printf("result: %s\n", sb.items);
    printf("length: %zu\n", sb.count - 1); // null
    const char* path = "shakespeare.txt";

    sb_read_entire_file(path, &sb);

    sb_free(&sb);
    return 0;
}
