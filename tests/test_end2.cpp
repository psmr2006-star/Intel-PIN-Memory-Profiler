#include <iostream>
#include <cstdlib>
using namespace std;

void normalMemoryOps() {
    int* p = (int*)malloc(100);
    free(p);
}

void leakyFunction() {
    int* p = (int*)malloc(200); // leak
}

void recursiveFunction(int n) {
    if (n == 0) return;
    int x = n;
    recursiveFunction(n - 1);
}

void heavyComputation() {
    for (int i = 0; i < 100000; i++);
}

int main() {
    normalMemoryOps();
    leakyFunction();
    recursiveFunction(50);
    heavyComputation();
    return 0;
}
