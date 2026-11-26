#include "process.hpp"
#include <tlhelp32.h>

std::vector<ProcessInfo> ListProcesses()
{
    std::vector<ProcessInfo> result;

    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
    {
        return result;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snap, &entry))
    {
        do
        {
            ProcessInfo p{};
            p.pid = entry.th32ProcessID;
            p.parentPid = entry.th32ParentProcessID;
            p.threadCount = entry.cntThreads;
            p.name = entry.szExeFile;
            result.push_back(p);
        }
        while (Process32NextW(snap, &entry));
    }

    CloseHandle(snap);
    return result;
}