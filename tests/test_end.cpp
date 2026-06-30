#include <iostream>
#include <cstdlib>
#include <vector>

using namespace std;

// ============================================================================
// EXAMPLE 1: Standard Allocation and Deallocation (No Leaks)
// Tests: Call counting, total allocated, total freed
// ============================================================================
void normalMemoryOps() {
    cout << "[Example 1] Running standard memory operations..." << endl;
    
    // Allocate 1000 bytes
    char* buffer = (char*)malloc(1000); 
    
    // Simulate some work
    for (int i = 0; i < 1000; ++i) {
        buffer[i] = 'A';
    }
    
    // Free the memory (No leak)
    free(buffer);
}

// ============================================================================
// EXAMPLE 2: Memory Leak Demonstration
// Tests: "Potential Memory Leaks" tracking in your dashboard
// ============================================================================
void leakyFunction() {
    cout << "[Example 2] Running leaky function..." << endl;
    
    // Allocate 512 bytes, but intentionally forget to free it
    int* leakedArray1 = (int*)malloc(128 * sizeof(int)); // 512 bytes
    
    // Allocate another 2048 bytes and leak it too
    double* leakedArray2 = (double*)malloc(256 * sizeof(double)); // 2048 bytes
    
    leakedArray1[0] = 42;
    leakedArray2[0] = 3.14;
    
    // Missing: free(leakedArray1);
    // Missing: free(leakedArray2);
}

// ============================================================================
// EXAMPLE 3: Deep Stack Usage (Recursion)
// Tests: maxStackFrame calculation
// ============================================================================
void recursiveFunction(int depth) {
    // Allocate a local array to artificially inflate the stack frame size
    volatile char localBuffer[256]; 
    localBuffer[0] = 'R';
    
    if (depth > 0) {
        recursiveFunction(depth - 1);
    }
}

void testDeepStack() {
    cout << "[Example 3] Running deep recursion for stack testing..." << endl;
    // Call 100 times to create a large maximum stack frame
    recursiveFunction(100); 
}

// ============================================================================
// EXAMPLE 4: Heavy Computation (Bottleneck)
// Tests: The instruction counting to find the "Slowest Function"
// ============================================================================
void heavyComputation() {
    cout << "[Example 4] Running heavy computation (Bottleneck test)..." << endl;
    
    volatile double result = 0.0;
    // A nested loop to generate a massive amount of dynamic instructions
    for (int i = 0; i < 5000; ++i) {
        for (int j = 0; j < 5000; ++j) {
            result += (i * j) / 3.14;
        }
    }
}

// ============================================================================
// MAIN FUNCTION
// ============================================================================
int main() {
    cout << "--- Starting Memory Profiler Target Test ---" << endl;
    
    normalMemoryOps();
    leakyFunction();
    testDeepStack();
    heavyComputation();
    
    cout << "--- Target Test Completed ---" << endl;
    return 0;
}
