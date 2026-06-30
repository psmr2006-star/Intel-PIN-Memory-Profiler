#include <stdlib.h>

void foo() {
    int *a = (int*)malloc(100);
}

int main() {
    foo();
    return 0;
}
