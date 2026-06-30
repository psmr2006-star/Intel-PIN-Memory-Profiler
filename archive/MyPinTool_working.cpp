#include "pin.H"

#include <iostream>
#include <fstream>
#include <iomanip>
#include <map>
#include <stack>
#include <string>
#include <vector>

using namespace std;

// ============================================================
// DATA STRUCTURES
// ============================================================

struct FunctionData {

    string name;

    UINT64 callCount = 0;

    UINT64 totalAllocated = 0;

    UINT64 totalFreed = 0;

    UINT64 currentActiveMemory = 0;

    ADDRINT maxStackFrame = 0;

    UINT64 insCount = 0;
};

struct AllocRecord {

    UINT64 size;

    ADDRINT allocatorFunc;

    ADDRINT callInstruction;
};

struct FreeErrorRecord {

    ADDRINT ptr;

    string type;

    string functionName;
};

// ============================================================
// GLOBAL VARIABLES
// ============================================================

map<ADDRINT, FunctionData> funcProfile;

map<ADDRINT, AllocRecord> liveAllocations;

map<ADDRINT, string> funcNames;

map<ADDRINT, bool> freedPointers;

vector<FreeErrorRecord> freeErrors;

UINT64 doubleFreeCount = 0;

UINT64 invalidFreeCount = 0;

PIN_LOCK pinLock;

TLS_KEY tls_key;

ofstream DashboardFile;

ofstream HtmlFile;

// ============================================================
// THREAD LOCAL STORAGE
// ============================================================

struct ThreadData {

    stack<ADDRINT> shadowStack;

    stack<ADDRINT> entrySP;

    ADDRINT minSP = (ADDRINT)-1;

    UINT64 pendingAllocSize = 0;

    ADDRINT pendingReallocPtr = 0;

    ADDRINT pendingInstPtr = 0;
};

// ============================================================
// HELPERS
// ============================================================

string Demangle(string mangledName) {

    string demangled =
        PIN_UndecorateSymbolName(
            mangledName.c_str(),
            UNDECORATION_NAME_ONLY
        );

    return demangled.empty()
        ? mangledName
        : demangled;
}

bool IsFreeRoutine(const string& name) {

    return (

        name == "free" ||
        name == "cfree" ||

        name == "__libc_free" ||
        name == "__libc_cfree"
    );
}

bool IsMemoryRoutine(const string& name) {

    return (

        name == "malloc" ||
        name == "calloc" ||
        name == "realloc" ||

        IsFreeRoutine(name) ||

        name == "__libc_malloc" ||
        name == "__libc_calloc" ||
        name == "__libc_realloc"
    );
}

// ============================================================
// THREAD START
// ============================================================

VOID ThreadStart(
    THREADID tid,
    CONTEXT* ctxt,
    INT32 flags,
    VOID* v
) {

    ThreadData* tdata =
        new ThreadData();

    PIN_SetThreadData(
        tls_key,
        tdata,
        tid
    );
}

// ============================================================
// FUNCTION ENTRY
// ============================================================

VOID RoutineEntry(
    ADDRINT addr,
    const string* name_ptr,
    ADDRINT sp,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    tdata->shadowStack.push(addr);

    tdata->entrySP.push(sp);

    tdata->minSP = sp;

    PIN_GetLock(&pinLock, tid);

    if (funcProfile[addr].name.empty()) {

        funcProfile[addr].name =
            Demangle(*name_ptr);
    }

    funcProfile[addr].callCount++;

    PIN_ReleaseLock(&pinLock);
}

// ============================================================
// FUNCTION EXIT
// ============================================================

VOID RoutineExit(
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    if (tdata->shadowStack.empty())
        return;

    ADDRINT funcAddr =
        tdata->shadowStack.top();

    ADDRINT startSP =
        tdata->entrySP.top();

    tdata->shadowStack.pop();

    tdata->entrySP.pop();

    ADDRINT usage = 0;

    if (startSP > tdata->minSP) {

        usage =
            startSP - tdata->minSP;
    }

    PIN_GetLock(&pinLock, tid);

    if (
        usage >
        funcProfile[funcAddr].maxStackFrame
    ) {

        funcProfile[funcAddr].maxStackFrame =
            usage;
    }

    PIN_ReleaseLock(&pinLock);
}

// ============================================================
// STACK TRACKER
// ============================================================

VOID TrackStackPointer(
    ADDRINT sp,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    if (sp < tdata->minSP) {

        tdata->minSP = sp;
    }
}

// ============================================================
// BASIC BLOCK TRACE
// ============================================================

VOID BblTrace(
    UINT32 numIns,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    if (tdata->shadowStack.empty())
        return;

    ADDRINT func =
        tdata->shadowStack.top();

    PIN_GetLock(&pinLock, tid);

    funcProfile[func].insCount +=
        numIns;

    PIN_ReleaseLock(&pinLock);
}

// ============================================================
// MEMORY CALLBACKS
// ============================================================

VOID BeforeMalloc(
    ADDRINT size,
    ADDRINT ip,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    tdata->pendingAllocSize = size;

    tdata->pendingInstPtr = ip;

    tdata->pendingReallocPtr = 0;
}

VOID BeforeCalloc(
    ADDRINT nmemb,
    ADDRINT size,
    ADDRINT ip,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    tdata->pendingAllocSize =
        nmemb * size;

    tdata->pendingInstPtr = ip;

    tdata->pendingReallocPtr = 0;
}

VOID BeforeRealloc(
    ADDRINT oldPtr,
    ADDRINT newSize,
    ADDRINT ip,
    THREADID tid
) {

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    tdata->pendingReallocPtr =
        oldPtr;

    tdata->pendingAllocSize =
        newSize;

    tdata->pendingInstPtr = ip;
}

VOID AfterMemAlloc(
    ADDRINT retAddr,
    THREADID tid
) {

    if (retAddr == 0)
        return;

    ThreadData* tdata =
        static_cast<ThreadData*>(
            PIN_GetThreadData(
                tls_key,
                tid
            )
        );

    if (tdata->shadowStack.empty())
        return;

    PIN_GetLock(&pinLock, tid);

    if (
        tdata->pendingReallocPtr != 0
    ) {

        auto oldIt =
            liveAllocations.find(
                tdata->pendingReallocPtr
            );

        if (
            oldIt !=
            liveAllocations.end()
        ) {

            funcProfile[
                oldIt->second.allocatorFunc
            ].currentActiveMemory -=
                oldIt->second.size;

            funcProfile[
                oldIt->second.allocatorFunc
            ].totalFreed +=
                oldIt->second.size;

            liveAllocations.erase(oldIt);
        }

        tdata->pendingReallocPtr = 0;
    }

    ADDRINT caller =
        tdata->shadowStack.top();

    funcProfile[caller].totalAllocated +=
        tdata->pendingAllocSize;

    funcProfile[caller].currentActiveMemory +=
        tdata->pendingAllocSize;

    liveAllocations[retAddr] = {

        tdata->pendingAllocSize,

        caller,

        tdata->pendingInstPtr
    };

    tdata->pendingAllocSize = 0;

    PIN_ReleaseLock(&pinLock);
}

// ============================================================
// FREE CALLBACK
// ============================================================

VOID BeforeFree(
    ADDRINT addr,
    THREADID tid
) {

    if (addr == 0)
        return;

    PIN_GetLock(&pinLock, tid);

    auto it =
        liveAllocations.find(addr);

    // VALID FREE

    if (it != liveAllocations.end()) {

        funcProfile[
            it->second.allocatorFunc
        ].currentActiveMemory -=
            it->second.size;

        funcProfile[
            it->second.allocatorFunc
        ].totalFreed +=
            it->second.size;

        liveAllocations.erase(it);

        freedPointers[addr] = true;
    }

    // DOUBLE FREE

    else if (
        freedPointers.find(addr) !=
        freedPointers.end()
    ) {

        doubleFreeCount++;

        freeErrors.push_back({

            addr,

            "Double Free",

            "Unknown"
        });
    }

    // INVALID FREE

    else {

        invalidFreeCount++;

        freeErrors.push_back({

            addr,

            "Invalid Free",

            "Unknown"
        });
    }

    PIN_ReleaseLock(&pinLock);
}

// ============================================================
// IMAGE INSTRUMENTATION
// ============================================================

VOID Image(
    IMG img,
    VOID* v
) {

    bool isMain =
        IMG_IsMainExecutable(img);

    for (
        SEC sec = IMG_SecHead(img);
        SEC_Valid(sec);
        sec = SEC_Next(sec)
    ) {

        for (
            RTN rtn = SEC_RtnHead(sec);
            RTN_Valid(rtn);
            rtn = RTN_Next(rtn)
        ) {

            string name =
                RTN_Name(rtn);

            ADDRINT addr =
                RTN_Address(rtn);

            RTN_Open(rtn);

            if (

                isMain &&

                name.find(".plt")
                    == string::npos &&

                !IsMemoryRoutine(name)
            ) {

                funcNames[addr] =
                    Demangle(name);

                RTN_InsertCall(

                    rtn,

                    IPOINT_BEFORE,

                    (AFUNPTR)RoutineEntry,

                    IARG_ADDRINT,
                    addr,

                    IARG_PTR,
                    &funcNames[addr],

                    IARG_REG_VALUE,
                    REG_STACK_PTR,

                    IARG_THREAD_ID,

                    IARG_END
                );

                RTN_InsertCall(

                    rtn,

                    IPOINT_AFTER,

                    (AFUNPTR)RoutineExit,

                    IARG_THREAD_ID,

                    IARG_END
                );
            }

            if (
                name == "malloc" ||
                name == "__libc_malloc"
            ) {

                RTN_InsertCall(

                    rtn,

                    IPOINT_BEFORE,

                    (AFUNPTR)BeforeMalloc,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    0,

                    IARG_INST_PTR,

                    IARG_THREAD_ID,

                    IARG_END
                );

                RTN_InsertCall(

                    rtn,

                    IPOINT_AFTER,

                    (AFUNPTR)AfterMemAlloc,

                    IARG_FUNCRET_EXITPOINT_VALUE,

                    IARG_THREAD_ID,

                    IARG_END
                );
            }

            else if (
                name == "calloc" ||
                name == "__libc_calloc"
            ) {

                RTN_InsertCall(

                    rtn,

                    IPOINT_BEFORE,

                    (AFUNPTR)BeforeCalloc,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    0,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    1,

                    IARG_INST_PTR,

                    IARG_THREAD_ID,

                    IARG_END
                );

                RTN_InsertCall(

                    rtn,

                    IPOINT_AFTER,

                    (AFUNPTR)AfterMemAlloc,

                    IARG_FUNCRET_EXITPOINT_VALUE,

                    IARG_THREAD_ID,

                    IARG_END
                );
            }

            else if (
                name == "realloc" ||
                name == "__libc_realloc"
            ) {

                RTN_InsertCall(

                    rtn,

                    IPOINT_BEFORE,

                    (AFUNPTR)BeforeRealloc,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    0,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    1,

                    IARG_INST_PTR,

                    IARG_THREAD_ID,

                    IARG_END
                );

                RTN_InsertCall(

                    rtn,

                    IPOINT_AFTER,

                    (AFUNPTR)AfterMemAlloc,

                    IARG_FUNCRET_EXITPOINT_VALUE,

                    IARG_THREAD_ID,

                    IARG_END
                );
            }

            else if (
                IsFreeRoutine(name)
            ) {

                RTN_InsertCall(

                    rtn,

                    IPOINT_BEFORE,

                    (AFUNPTR)BeforeFree,

                    IARG_FUNCARG_ENTRYPOINT_VALUE,
                    0,

                    IARG_THREAD_ID,

                    IARG_END
                );
            }

            RTN_Close(rtn);
        }
    }
}

// ============================================================
// TRACE ANALYSIS
// ============================================================

VOID TraceAnalysis(
    TRACE trace,
    VOID* v
) {

    for (

        BBL bbl =
            TRACE_BblHead(trace);

        BBL_Valid(bbl);

        bbl = BBL_Next(bbl)
    ) {

        BBL_InsertCall(

            bbl,

            IPOINT_ANYWHERE,

            (AFUNPTR)BblTrace,

            IARG_UINT32,
            BBL_NumIns(bbl),

            IARG_THREAD_ID,

            IARG_END
        );

        BBL_InsertCall(

            bbl,

            IPOINT_ANYWHERE,

            (AFUNPTR)TrackStackPointer,

            IARG_REG_VALUE,
            REG_STACK_PTR,

            IARG_THREAD_ID,

            IARG_END
        );
    }
}

// ============================================================
// FINAL REPORT
// ============================================================

VOID Fini(
    INT32 code,
    VOID* v
) {

    UINT64 totalLeaks = 0;

    UINT64 maxStack = 0;

    UINT64 maxInstr = 0;

    UINT64 totalFunctions = 0;

    for (
        auto const& [addr, data]
        : funcProfile
    ) {

        if (data.callCount == 0)
            continue;

        totalFunctions++;

        totalLeaks +=
            data.currentActiveMemory;

        if (
            data.maxStackFrame >
            maxStack
        ) {

            maxStack =
                data.maxStackFrame;
        }

        if (
            data.insCount >
            maxInstr
        ) {

            maxInstr =
                data.insCount;
        }
    }

    DashboardFile
        << "==============================\n";

    DashboardFile
        << "   PINTool MEMORY PROFILER\n";

    DashboardFile
        << "==============================\n\n";

    DashboardFile
        << "Total Functions : "
        << totalFunctions
        << endl;

    DashboardFile
        << "Total Leaks     : "
        << totalLeaks
        << " Bytes"
        << endl;

    DashboardFile
        << "Max Stack Usage : "
        << maxStack
        << " Bytes"
        << endl;

    DashboardFile
        << "Peak Instrs     : "
        << maxInstr
        << endl;

    DashboardFile
        << "Double Frees    : "
        << doubleFreeCount
        << endl;

    DashboardFile
        << "Invalid Frees   : "
        << invalidFreeCount
        << endl;

    DashboardFile << endl;

    DashboardFile
        << left
        << setw(30) << "Function"
        << setw(12) << "Alloc"
        << setw(12) << "Freed"
        << setw(12) << "Active"
        << setw(12) << "Stack"
        << setw(15) << "Instrs"
        << "Leak"
        << endl;

    for (
        auto const& [addr, data]
        : funcProfile
    ) {

        if (data.callCount == 0)
            continue;

        string leakStatus =
            (data.currentActiveMemory > 0)
            ? "YES"
            : "NO";

        DashboardFile

            << left

            << setw(30)
            << data.name.substr(0, 28)

            << setw(12)
            << data.totalAllocated

            << setw(12)
            << data.totalFreed

            << setw(12)
            << data.currentActiveMemory

            << setw(12)
            << data.maxStackFrame

            << setw(15)
            << data.insCount

            << leakStatus

            << endl;
    }

    map<string, UINT64> leakSummary;

    map<string, UINT64> leakCount;

    for (
        auto const& [addr, alloc]
        : liveAllocations
    ) {

        string funcName =
            funcProfile[
                alloc.allocatorFunc
            ].name;

        leakSummary[funcName] +=
            alloc.size;

        leakCount[funcName]++;
    }

    HtmlFile << R"(

<!DOCTYPE html>

<html>

<head>

<title>Pintool Dashboard</title>

<style>

body {

    font-family: Arial;
    margin: 40px;
    background: #f5f5f5;
}

table {

    border-collapse: collapse;
    width: 100%;
    background: white;
}

th, td {

    border: 1px solid #ccc;
    padding: 10px;
}

th {

    background: #333;
    color: white;
}

.card {

    background: white;
    padding: 20px;
    margin-bottom: 20px;
    border-radius: 10px;
}

</style>

</head>

<body>

<h1>Pintool Runtime Dashboard</h1>

<div class='card'>

<h2>Summary</h2>

<p>Total Functions : )"

    << totalFunctions

    << R"(</p>

<p>Total Leaks : )"

    << totalLeaks

    << R"( Bytes</p>

<p>Max Stack Usage : )"

    << maxStack

    << R"( Bytes</p>

<p>Peak Instructions : )"

    << maxInstr

    << R"(</p>

<p>Double Free Errors : )"

    << doubleFreeCount

    << R"(</p>

<p>Invalid Free Errors : )"

    << invalidFreeCount

    << R"(</p>

</div>

<div class='card'>

<h2>Function Statistics</h2>

<table>

<tr>

<th>Function</th>
<th>Allocated</th>
<th>Freed</th>
<th>Active</th>
<th>Stack</th>
<th>Instructions</th>
<th>Leak Present</th>

</tr>
)";

    for (
        auto const& [addr, data]
        : funcProfile
    ) {

        if (data.callCount == 0)
            continue;

        string leakStatus;

        if (data.currentActiveMemory > 0) {

            leakStatus =
                "<span style='color:red;font-weight:bold;'>YES</span>";
        }
        else {

            leakStatus =
                "<span style='color:green;font-weight:bold;'>NO</span>";
        }

        HtmlFile

            << "<tr>"

            << "<td>"
            << data.name
            << "</td>"

            << "<td>"
            << data.totalAllocated
            << "</td>"

            << "<td>"
            << data.totalFreed
            << "</td>"

            << "<td>"
            << data.currentActiveMemory
            << "</td>"

            << "<td>"
            << data.maxStackFrame
            << "</td>"

            << "<td>"
            << data.insCount
            << "</td>"

            << "<td>"
            << leakStatus
            << "</td>"

            << "</tr>";
    }

    HtmlFile << R"(

</table>

</div>

<div class='card'>

<h2>Aggregated Memory Leak Analysis</h2>

<table>

<tr>

<th>Function</th>
<th>Total Leak Bytes</th>
<th>Leak Blocks</th>

</tr>
)";

    for (
        auto const& [func, bytes]
        : leakSummary
    ) {

        HtmlFile

            << "<tr>"

            << "<td>"
            << func
            << "</td>"

            << "<td>"
            << bytes
            << " Bytes</td>"

            << "<td>"
            << leakCount[func]
            << "</td>"

            << "</tr>";
    }

    HtmlFile << R"(

</table>

</div>

<div class='card'>

<h2>Free Errors</h2>

<table>

<tr>

<th>Pointer</th>
<th>Error</th>

</tr>
)";

    for (
        auto const& err
        : freeErrors
    ) {

        HtmlFile

            << "<tr>"

            << "<td>"

            << hex
            << showbase
            << err.ptr
            << dec

            << "</td>"

            << "<td>"

            << err.type

            << "</td>"

            << "</tr>";
    }

    HtmlFile << R"(

</table>

</div>

</body>

</html>
)";

    DashboardFile.close();

    HtmlFile.close();
}

// ============================================================
// MAIN
// ============================================================

int main(
    int argc,
    char* argv[]
) {

    PIN_InitSymbols();

    if (PIN_Init(argc, argv)) {

        return 1;
    }

    PIN_InitLock(&pinLock);

    tls_key =
        PIN_CreateThreadDataKey(NULL);

    DashboardFile.open(
        "dashboard_report.txt"
    );

    HtmlFile.open(
        "dashboard.html"
    );

    PIN_AddThreadStartFunction(
        ThreadStart,
        0
    );

    IMG_AddInstrumentFunction(
        Image,
        0
    );

    TRACE_AddInstrumentFunction(
        TraceAnalysis,
        0
    );

    PIN_AddFiniFunction(
        Fini,
        0
    );

    PIN_StartProgram();

    return 0;
}
