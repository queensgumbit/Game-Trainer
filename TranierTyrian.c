#define _CRT_SECURE_NO_WARNINGS
#include <windows.h> //windopws api 
#include <tlhelp32.h> //tool help api for enumarating processes
#include <stdio.h>
#include <stdint.h> //fixed size int
#include <string.h>    // for _wcsicmp
#include <wchar.h>    // for wcscmp


DWORD find_process_id(const wchar_t *exe_name) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); //takes a snapshot of sll running processes pn the system - return a handle.
    if (snap == INVALID_HANDLE_VALUE) { //snapshot failed - no process id
        return 0;
    }

    PROCESSENTRY32W pe; //struct with info about processes
    pe.dwSize = sizeof(pe);

BOOL hasMore = Process32FirstW(snap, &pe); // fills pe with info about the first process in snapshot
while (hasMore) { //strt the loop only if  hasmore is true meaning there is a process
    if (wcscmp(pe.szExeFile, exe_name) == 0) { //checks if the names are equal
        pid = pe.th32ProcessID; //if they are - we found the pid
        break;
    }
    hasMore = Process32NextW(snap, &pe);  //calling  again- moving the "curser" on snapshots to the next process
}
CloseHandle(snap);
return pid;
}

uintptr_t find_module_base(DWORD pid, const wchar_t *module_name) 
{
    uintptr_t     base = 0;
    HANDLE        snap;
    MODULEENTRY32W me;
    BOOL      hasMore;

    // Take a snapshot of all modules in the target process
    snap = CreateToolhelp32Snapshot(
        TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) {
        return 0;
    }

    me.dwSize = sizeof(me);

    // Get the FIRST module
    hasMore = Module32FirstW(snap, &me);

    // Loop over modules while we still have one
    while (hasMore) {
        // Compare current module name with the one we're looking for
        if (wcscmp(me.szModule, module_name) == 0) {
            // Found – save its base address and stop looping
            base = (uintptr_t)me.modBaseAddr;
            break;
        }

        // Move to the NEXT module; if none, hasMore becomes FALSE
        hasMore = Module32NextW(snap, &me);
    }

    CloseHandle(snap);
    return base;
}

int main(void) {
    const wchar_t *exeName    = L"opentyrian.exe";
    const wchar_t *moduleName = L"opentyrian.exe";
    
    // 2) your offset from WinDbg (addr - base)
    const uintptr_t CREDITS_OFFSET = 0x000DE180u; //00007ff7`b56fe180 is the address the money value is at

    DWORD pid = find_process_id(exeName);
    if (!pid) {
        printf("Process not found. Run the game first.\n");
        return 1;
    }
    printf("Found PID: %lu\n", (unsigned long)pid);

    uintptr_t base = find_module_base(pid, moduleName); //looks inside that process for the module named opentyrian.exe and returns its base address (where the EXE image starts in memory).
    if (!base) {
        printf("Module base not found.\n");
        return 1;
    }
    printf("Base address: 0x%p\n", (void*)base);

    HANDLE hProc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION,FALSE, pid);
    if (!hProc) {
        printf("OpenProcess failed, error %lu\n",
               (unsigned long)GetLastError());
        return 1;
    }

    uintptr_t creditsAddr = base + CREDITS_OFFSET;
    DWORD newCredits = 999999;  
    SIZE_T written = 0;  

    if (!WriteProcessMemory(
            hProc,
            (LPVOID)creditsAddr,
            &newCredits,
            sizeof(newCredits),
            &written)) {

        printf("WriteProcessMemory failed, error %lu\n",
               (unsigned long)GetLastError());
        CloseHandle(hProc);
        return 1;
    }

    printf("Credits set to %lu (wrote %zu bytes).\n",
           (unsigned long)newCredits,
           (size_t)written);

    CloseHandle(hProc);
    return 0;
}