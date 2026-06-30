#include <iostream>
#include <vector>
#include <cstring>
#include <cstdlib>

using namespace std;

void loopIntensiveFunction() {

    cout << "[Example 7] Loop intensive function" << endl;

    volatile long long sum = 0;

    for (int i = 0; i < 20000; i++) {

        for (int j = 0; j < 20000; j++) {

            sum += i * j;
        }
    }

    cout << "Loop sum = " << sum << endl;
}

void fragmentationTest() {

    cout << "[Example 8] Heap fragmentation test" << endl;

    void* ptrs[1000];

    for (int i = 0; i < 1000; i++) {

        ptrs[i] = malloc((i % 64) + 1);
    }

    for (int i = 0; i < 1000; i += 2) {

        free(ptrs[i]);
    }

    for (int i = 1; i < 1000; i += 2) {

        free(ptrs[i]);
    }
}

void danglingPointerTest() {

    cout << "[Example 9] Dangling pointer test" << endl;

    int* ptr = (int*)malloc(sizeof(int) * 100);

    free(ptr);

    // dangling pointer
    ptr = nullptr;
}

void vectorGrowthTest() {

    cout << "[Example 10] STL vector growth test" << endl;

    vector<int> vec;

    for (int i = 0; i < 100000; i++) {

        vec.push_back(i);
    }
}

void allocationChurnTest() {

    cout << "[Example 11] Allocation churn test" << endl;

    for (int i = 0; i < 5000; i++) {

        char* ptr = (char*)malloc(256);

        memset(ptr, i % 255, 256);

        free(ptr);
    }
}

void recursiveHeapTest(int depth) {

    char* ptr = (char*)malloc(512);

    if (depth > 0) {

        recursiveHeapTest(depth - 1);
    }

    free(ptr);
}

void testRecursiveHeap() {

    cout << "[Example 12] Recursive heap allocations" << endl;

    recursiveHeapTest(20);
}

int main() {

    loopIntensiveFunction();
    fragmentationTest(); 
    danglingPointerTest(); 
    vectorGrowthTest(); 
    allocationChurnTest(); 
    void recursiveHeapTest(int depth) ;
return 0;
}
