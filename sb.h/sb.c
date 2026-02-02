#define SB_IMPLEMENTATION
#include "sb.h"

int main(void) {
    String_Builder sb = {0};

    sb_appendf(&sb, "Hello");
    sb_appendf(&sb, " ");
    sb_appendf(&sb, "From");
    sb_appendf(&sb, " ");
    sb_appendf(&sb, "C");


    printf("result: %s\n", sb.items);
    
    sb_free(&sb);
    return 0;
}
