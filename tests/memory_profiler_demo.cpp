// Names: Raveena Meena,Peruru Smitha Reddy
// Roll No.s: 2024csb1144, 2024csb1141

#include "pin.H"
#include <iostream>
#include <fstream>
#include <unordered_map>
#include <vector>
#include <algorithm>

using namespace std;

ofstream TraceFile;

/* ================= GLOBAL VARIABLES ================= */

// Global instruction counter (used for distance calculation)
UINT64 globalInsCount = 0;

// Sum of all valid distances (excluding first-time accesses)
UINT64 totalDistance = 0;

// Number of accesses where distance is valid
UINT64 validAccesses = 0;

// Stores last instruction index where each address was accessed
unordered_map<ADDRINT, UINT64> lastAccess;

// Stores how many times each address has been accessed
unordered_map<ADDRINT, UINT64> reuseCount;

/* ================= ANALYSIS ROUTINES ================= */

// Increment instruction count for every executed instruction
VOID InstructionCount() {
    globalInsCount++;
}

// Record memory access (Read/Write) and compute distance + reuse
VOID RecordMemAccess(ADDRINT pc, ADDRINT address, BOOL isWrite) {

    string type = isWrite ? "Write" : "Read";

    // Default distance for first-time access
    INT64 distance = -1;

    // If address seen before, compute distance
    if (lastAccess.find(address) != lastAccess.end()) {
        distance = globalInsCount - lastAccess[address];
        totalDistance += distance;
        validAccesses++;
    }

    // Reuse = number of previous accesses
    UINT64 reuse = reuseCount[address];

    // Write trace in required format
    TraceFile << "0x" << hex << pc
              << ", " << type
              << ", 0x" << address
              << ", " << dec << distance
              << ", " << reuse << endl;

    // Update tracking structures
    lastAccess[address] = globalInsCount;
    reuseCount[address]++;
}

/* ================= INSTRUMENTATION ================= */

// Instrument each instruction
VOID Instruction(INS ins, VOID *v) {

    // Count every instruction
    INS_InsertCall(ins, IPOINT_BEFORE,
                   (AFUNPTR)InstructionCount,
                   IARG_END);

    // Handle memory read
    if (INS_IsMemoryRead(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE,
                       (AFUNPTR)RecordMemAccess,
                       IARG_INST_PTR,
                       IARG_MEMORYREAD_EA,
                       IARG_BOOL, FALSE,
                       IARG_END);
    }

    // Handle second memory read (important for some instructions like MOVS)
    if (INS_HasMemoryRead2(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE,
                       (AFUNPTR)RecordMemAccess,
                       IARG_INST_PTR,
                       IARG_MEMORYREAD2_EA,
                       IARG_BOOL, FALSE,
                       IARG_END);
    }

    // Handle memory write
    if (INS_IsMemoryWrite(ins)) {
        INS_InsertCall(ins, IPOINT_BEFORE,
                       (AFUNPTR)RecordMemAccess,
                       IARG_INST_PTR,
                       IARG_MEMORYWRITE_EA,
                       IARG_BOOL, TRUE,
                       IARG_END);
    }
}

/* ================= FINALIZATION ================= */

VOID Fini(INT32 code, VOID *v) {

    cout << "==== Results ====" << endl;

    // Print average distance
    if (validAccesses > 0) {
        cout << "Average Distance: "
             << (double)totalDistance / validAccesses << endl;
    } else {
        cout << "Average Distance: 0" << endl;
    }

    // Sort addresses based on reuse count
    vector<pair<ADDRINT, UINT64>> vec(reuseCount.begin(), reuseCount.end());

    sort(vec.begin(), vec.end(),
         [](const pair<ADDRINT, UINT64>& a,
            const pair<ADDRINT, UINT64>& b) {
             return a.second > b.second;
         });

    // Print top 5 addresses with maximum reuse
    cout << "Top 5 addresses with maximum reuse:" << endl;

    for (size_t i = 0; i < 5 && i < vec.size(); i++) {
        cout << "0x" << hex << vec[i].first
             << " -> " << dec << vec[i].second << endl;
    }

    // Close trace file safely
    TraceFile.close();
}

/* ================= MAIN ================= */

int main(int argc, char *argv[]) {

    // Initialize PIN
    if (PIN_Init(argc, argv)) {
        cerr << "PIN Initialization Failed" << endl;
        return 1;
    }

    // Open trace file
    TraceFile.open("mem.trace");

    if (!TraceFile.is_open()) {
        cerr << "Error opening mem.trace file" << endl;
        return 1;
    }

    // Register instrumentation and finalization functions
    INS_AddInstrumentFunction(Instruction, 0);
    PIN_AddFiniFunction(Fini, 0);

    // Start the program (never returns)
    PIN_StartProgram();

    return 0;
}
