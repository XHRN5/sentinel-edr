#include "process.hpp"
#include "handle.hpp"
#include <tlhelp32.h>
#include <psapi.h>

static ULONGLONG FileTimeToUInt64(const FILETIME& time)
{
    ULARGE_INTEGER value{};
    value.LowPart = time.dwLowDateTime;
    value.HighPart = time.dwHighDateTime;

    return value.QuadPart;
}

std::vector<ProcessInfo> ListProcesses()
{
    std::vector<ProcessInfo> result;

    UniqueHandle snap(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snap.IsValid())
    {
        return result;
    }

    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);

    if (Process32FirstW(snap.Get(), &entry))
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
        while (Process32NextW(snap.Get(), &entry));
    }

    return result;
}

std::wstring GetProcessPath(DWORD pid)
{
    UniqueHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process.IsValid())
    {
        return L"<unavailable>";
    }

    wchar_t path[MAX_PATH];
    DWORD size = MAX_PATH;

    if (QueryFullProcessImageNameW(process.Get(), 0, path, &size))
    {
        return path;
    }

    return L"<unknown>";
}

ULONGLONG GetProcessCreationTime(DWORD pid)
{
    UniqueHandle process(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
    if (!process.IsValid())
    {
        return 0;
    }

    FILETIME creation{};
    FILETIME exitTime{};
    FILETIME kernelTime{};
    FILETIME userTime{};

    if (!GetProcessTimes(process.Get(), &creation, &exitTime, &kernelTime, &userTime))
    {
        return 0;
    }

    return FileTimeToUInt64(creation);
}

ProcessStats GetProcessStats(DWORD pid)
{
    ProcessStats stats{};

    HANDLE raw = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    bool canReadMemory = (raw != NULL);

    if (!canReadMemory)
    {
        raw = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    }

    UniqueHandle process(raw);
    if (!process.IsValid())
    {
        return stats;
    }

    FILETIME creation{};
    FILETIME exitTime{};
    FILETIME kernelTime{};
    FILETIME userTime{};

    if (!GetProcessTimes(process.Get(), &creation, &exitTime, &kernelTime, &userTime))
    {
        return stats;
    }

    stats.creationTime = FileTimeToUInt64(creation);
    stats.cpuTime = FileTimeToUInt64(kernelTime) + FileTimeToUInt64(userTime);

    IO_COUNTERS io{};
    if (!GetProcessIoCounters(process.Get(), &io))
    {
        return stats;
    }

    stats.io.readBytes = io.ReadTransferCount;
    stats.io.writeBytes = io.WriteTransferCount;

    if (canReadMemory)
    {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        counters.cb = sizeof(counters);

        if (GetProcessMemoryInfo(process.Get(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)))
        {
            stats.hasMemory = true;
            stats.memory.workingSet = counters.WorkingSetSize;
            stats.memory.privateBytes = counters.PrivateUsage;
        }
    }

    stats.valid = true;
    return stats;
}