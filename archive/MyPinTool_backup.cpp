#include "pin.H"
#include <iostream>
#include <fstream>
#include <map>
#include <stack>
#include <string>

#include <string>
using namespace std;

// Structure to hold per-function statistics
struct FunctionData {
    string name;
    UINT64 callCount;
    UINT64 totalAllocated;
    UINT64 totalFreed;
    ADDRINT maxStackFrame;

    FunctionData() : callCount(0), totalAllocated(0), totalFreed(0), maxStackFrame(0) {}
};

// Tracking structures
std::map<ADDRINT, FunctionData> funcProfile;
std::stack<ADDRINT> shadowStack; 
std::stack<ADDRINT> entrySP;
std::ofstream OutFile;

/* ===================================================================== */
// Analysis Routines
/* ===================================================================== */

// Called at the start of every function
VOID RoutineEntry(ADDRINT addr, string* name, ADDRINT sp) {
    shadowStack.push(addr);
    entrySP.push(sp);
    
    funcProfile[addr].name = *name;
    funcProfile[addr].callCount++;
}

// Called at the end of every function
VOID RoutineExit(ADDRINT sp) {
    if (shadowStack.empty()) return;

    ADDRINT addr = shadowStack.top();
    ADDRINT startSp = entrySP.top();
    
    // Calculate stack growth
    ADDRINT usage = (startSp > sp) ? (startSp - sp) : (sp - startSp);
    if (usage > funcProfile[addr].maxStackFrame) {
        funcProfile[addr].maxStackFrame = usage;
    }

    shadowStack.pop();
    entrySP.pop();
}

// Intercepting Malloc to see how much memory is requested
/*VOID BeforeMalloc(ADDRINT size) {
    if (shadowStack.empty()) return;
    ADDRINT currentFunc = shadowStack.size() > 1 ? *(++shadowStack.rbegin()) : shadowStack.top();
    funcProfile[currentFunc].totalAllocated += size;

}
*/
/*VOID BeforeMalloc(ADDRINT size) {
    if (shadowStack.empty()) return;

    ADDRINT currentFunc;

    if (shadowStack.size() > 1) {
        ADDRINT top = shadowStack.top();
        shadowStack.pop();                  // remove malloc
        currentFunc = shadowStack.top();   // get caller (foo)
        shadowStack.push(top);             // restore stack
    } else {
        currentFunc = shadowStack.top();
    }

    funcProfile[currentFunc].totalAllocated += size;
}
*/

VOID BeforeMalloc(ADDRINT size) {
    if (shadowStack.empty()) return;

    ADDRINT currentFunc = shadowStack.top();
    stack<ADDRINT> temp;

    // Traverse stack to find first "real" function
    while (!shadowStack.empty()) {
        ADDRINT addr = shadowStack.top();
        shadowStack.pop();
        temp.push(addr);

        string name = funcProfile[addr].name;

        if (name.find("malloc") == string::npos &&
            name.find("plt") == string::npos &&
            name.find("_libc") == string::npos) {
            currentFunc = addr;
            break;
        }
    }

    // Restore stack
    while (!temp.empty()) {
        shadowStack.push(temp.top());
        temp.pop();
    }

    funcProfile[currentFunc].totalAllocated += size;
}

/* ===================================================================== */
// Instrumentation Routines
/* ===================================================================== */

VOID Routine(RTN rtn, VOID *v) {
    string name = RTN_Name(rtn);
    ADDRINT addr = RTN_Address(rtn);

    RTN_Open(rtn);

    // 1. Trace Function Calls and Stack
    RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)RoutineEntry,
                   IARG_ADDRINT, addr,
                   IARG_PTR, new string(name),
                   IARG_REG_VALUE, REG_STACK_PTR,
                   IARG_END);

    RTN_InsertCall(rtn, IPOINT_AFTER, (AFUNPTR)RoutineExit,
                   IARG_REG_VALUE, REG_STACK_PTR,
                   IARG_END);

    // 2. Instrument Malloc (Dynamic Memory)
    if (name == "malloc" || name == "__libc_malloc") {
        RTN_InsertCall(rtn, IPOINT_BEFORE, (AFUNPTR)BeforeMalloc,
                       IARG_REG_VALUE, LEVEL_BASE::REG_RDI,
                       IARG_END);
    }

    RTN_Close(rtn);
}

/* ===================================================================== */
// Finalization
/* ===================================================================== */

VOID Fini(INT32 code, VOID *v) {
    OutFile << "MID-TERM MEMORY PROFILE REPORT" << std::endl;
    OutFile << "==============================" << std::endl;
    OutFile << "Function Name\tCalls\tAllocated(B)\tMax Stack(B)" << std::endl;

    for (auto const& [addr, data] : funcProfile) {
        if (data.callCount > 0) {
            OutFile << data.name << "\t" 
                    << data.callCount << "\t" 
                    << data.totalAllocated << "\t\t" 
                    << data.maxStackFrame << std::endl;
        }
    }
    OutFile.close();
}

int main(int argc, char *argv[]) {
    PIN_InitSymbols();
    if (PIN_Init(argc, argv)) return 1;

    OutFile.open("midterm_profile.txt");

    RTN_AddInstrumentFunction(Routine, 0);
    PIN_AddFiniFunction(Fini, 0);

    PIN_StartProgram();
    return 0;
}
