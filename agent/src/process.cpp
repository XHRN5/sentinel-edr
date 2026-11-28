#include "process.hpp"
#include "handle.hpp"
#include <tlhelp32.h>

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

    ULARGE_INTEGER value{};
    value.LowPart = creation.dwLowDateTime;
    value.HighPart = creation.dwHighDateTime;

    return value.QuadPart;
}