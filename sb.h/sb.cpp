#define SB_IMPLEMENTATION
#include "sb.h"

#include <iostream>

int main() {
    StringBuilder sb;
    sb.append_cstr("Hello from C++!\n");
    std::cout << sb.c_str();
    return 0;
}
