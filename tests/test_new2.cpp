#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <cstring>

using namespace std;

// ============================================================
// DATABASE CACHE SIMULATION
// ============================================================

void databaseCache() {

    cout << "[DB] Simulating cache allocations..." << endl;

    vector<char*> cache;

    for (int i = 0; i < 50; i++) {

        char* block = (char*)malloc(1024);

        memset(block, i, 1024);

        cache.push_back(block);
    }

    // Free half
    for (int i = 0; i < 25; i++) {

        free(cache[i]);
    }

    // Remaining 25 become leaks
}

// ============================================================
// IMAGE PROCESSING SIMULATION
// ============================================================

void imageProcessing() {

    cout << "[IMG] Processing image buffers..." << endl;

    int width = 1920;
    int height = 1080;

    int size = width * height * 3;

    unsigned char* image =
        (unsigned char*)malloc(size);

    memset(image, 255, size);

    free(image);
}

// ============================================================
// NETWORK PACKET HANDLER
// ============================================================

void packetHandler() {

    cout << "[NET] Handling packets..." << endl;

    for (int i = 0; i < 100; i++) {

        char* packet =
            (char*)calloc(256, 1);

        if (i % 10 == 0) {

            // intentional leak
            continue;
        }

        free(packet);
    }
}

// ============================================================
// RECURSIVE PARSER
// ============================================================

void recursiveParser(int depth) {

    volatile char parserStack[4096];

    parserStack[0] = 'A';

    if (depth > 0) {

        recursiveParser(depth - 1);
    }
}

// ============================================================
// MATRIX COMPUTATION
// ============================================================

void matrixMultiply() {

    cout << "[CPU] Matrix computation..." << endl;

    volatile double x = 0;

    for (int i = 0; i < 3000; i++) {

        for (int j = 0; j < 3000; j++) {

            x += (i * j) / 2.71828;
        }
    }

    cout << "Done: " << x << endl;
}

// ============================================================
// VECTOR EXPANSION TEST
// ============================================================

void vectorGrowth() {

    cout << "[STL] Growing vectors..." << endl;

    vector<int> numbers;

    for (int i = 0; i < 100000; i++) {

        numbers.push_back(i);
    }
}

// ============================================================
// REALLOC TEST
// ============================================================

void reallocTest() {

    cout << "[REALLOC] Reallocation stress..." << endl;

    char* ptr = (char*)malloc(100);

    for (int i = 0; i < 10; i++) {

        ptr = (char*)realloc(ptr, 100 * (i + 1));
    }

    free(ptr);
}

// ============================================================
// MAIN
// ============================================================

int main() {

    cout << "==================================" << endl;
    cout << " ADVANCED MEMORY PROFILER TEST" << endl;
    cout << "==================================" << endl;

    databaseCache();

    imageProcessing();

    packetHandler();

    recursiveParser(20);

    vectorGrowth();

    reallocTest();

    matrixMultiply();

    cout << "==================================" << endl;
    cout << " TEST COMPLETED" << endl;
    cout << "==================================" << endl;

    return 0;
}
