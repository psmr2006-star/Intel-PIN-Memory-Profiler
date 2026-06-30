#include <iostream>
#include <cstdlib>
#include <cstring>

using namespace std;

// ============================================================
// EXAMPLE 1: NORMAL MEMORY OPERATIONS
// ============================================================

void normalMemoryOps() {

    cout << "[Example 1] Normal memory operations" << endl;

    char* buffer = (char*)malloc(1000);

    if (buffer) {

        memset(buffer, 'A', 1000);

        free(buffer);
    }
}

// ============================================================
// EXAMPLE 2: MEMORY LEAK TEST
// ============================================================

void leakyFunction() {

    cout << "[Example 2] Intentional memory leaks" << endl;

    // Leak 512 bytes
    int* arr1 = (int*)malloc(128 * sizeof(int));

    // Leak 2048 bytes
    double* arr2 = (double*)calloc(256, sizeof(double));

    // Realloc leak
    void* ptr = malloc(100);

    ptr = realloc(ptr, 500);

    // Prevent optimization
    if (arr1) arr1[0] = 10;

    if (arr2) arr2[0] = 3.14;

    if (ptr) ((char*)ptr)[0] = 'X';

    // INTENTIONALLY NOT FREED
}

// ============================================================
// EXAMPLE 3: LARGE STACK USAGE
// ============================================================

void bigStackFunction() {

    cout << "[Example 3] Large local stack allocation" << endl;

    volatile char hugeArray[16384];

    for (int i = 0; i < 16384; i++) {

        hugeArray[i] = (char)(i % 256);
    }

    cout << "Large stack array used" << endl;
}

// ============================================================
// EXAMPLE 4: DEEP RECURSION
// ============================================================

void recursiveFunction(int depth) {

    // 2048 bytes per recursive call
    volatile char localBuffer[2048];

    localBuffer[0] = 'A';

    localBuffer[2047] = 'Z';

    if (depth > 0) {

        recursiveFunction(depth - 1);
    }
}

void testDeepStack() {

    cout << "[Example 4] Deep recursion stack test" << endl;

    recursiveFunction(40);
}

// ============================================================
// EXAMPLE 5: HEAVY COMPUTATION
// ============================================================

void heavyComputation() {

    cout << "[Example 5] Heavy computation" << endl;

    volatile double result = 0.0;

    for (int i = 0; i < 5000; i++) {

        for (int j = 0; j < 5000; j++) {

            result += (i * j) / 3.14159;
        }
    }

    cout << "Computation result = " << result << endl;
}

// ============================================================
// EXAMPLE 6: NESTED STACK CALLS
// ============================================================

void level3() {

    volatile char arr3[4096];

    arr3[0] = 'X';
}

void level2() {

    volatile char arr2[2048];

    arr2[0] = 'Y';

    level3();
}

void level1() {

    volatile char arr1[1024];

    arr1[0] = 'Z';

    level2();
}

void nestedStackTest() {

    cout << "[Example 6] Nested stack frame test" << endl;

    level1();
}

// ============================================================
// EXAMPLE 7: DOUBLE FREE TEST
// ============================================================

void doubleFreeTest() {

    cout << "[Example 7] Double free test" << endl;

    int* ptr = (int*)malloc(100);

    if (ptr) {

        ptr[0] = 123;

        // FIRST FREE (VALID)
        free(ptr);

        // SECOND FREE (DOUBLE FREE)
        // MAY CRASH ON SOME SYSTEMS

        free(ptr);
    }
}

// ============================================================
// EXAMPLE 8: INVALID FREE TEST
// ============================================================

void invalidFreeTest() {

    cout << "[Example 8] Invalid free test" << endl;

    int* fakePtr = (int*)malloc(100);

    free(fakePtr);

    // SECOND FREE CAUSES INVALID/DOUBLE FREE
    free(fakePtr);
}
// ============================================================
// EXAMPLE 9: REALLOC TEST
// ============================================================

void reallocTest() {

    cout << "[Example 9] realloc tracking test" << endl;

    char* ptr = (char*)malloc(200);

    if (!ptr)
        return;

    strcpy(ptr, "Initial allocation");

    ptr = (char*)realloc(ptr, 1000);

    if (ptr) {

        strcat(ptr, " after realloc");

        cout << ptr << endl;

        free(ptr);
    }
}

// ============================================================
// EXAMPLE 10: MULTIPLE ALLOCATIONS
// ============================================================

void manyAllocations() {

    cout << "[Example 10] Multiple allocations test" << endl;

    const int COUNT = 50;

    int* arr[COUNT];

    for (int i = 0; i < COUNT; i++) {

        arr[i] = (int*)malloc(256);

        if (arr[i]) {

            memset(arr[i], 0, 256);
        }
    }

    // FREE HALF

    for (int i = 0; i < COUNT; i += 2) {

        free(arr[i]);
    }

    // REMAINING HALF LEAKED
}

// ============================================================
// MAIN
// ============================================================

int main() {

    cout << "==========================================" << endl;
    cout << " MEMORY PROFILER TEST APPLICATION STARTED " << endl;
    cout << "==========================================" << endl;

    normalMemoryOps();

    leakyFunction();

    bigStackFunction();

    testDeepStack();

    nestedStackTest();

    heavyComputation();

    reallocTest();

    manyAllocations();

    // ERROR TESTS

    doubleFreeTest();

    invalidFreeTest();

    cout << "==========================================" << endl;
    cout << " MEMORY PROFILER TEST APPLICATION FINISHED " << endl;
    cout << "==========================================" << endl;

    return 0;
}
