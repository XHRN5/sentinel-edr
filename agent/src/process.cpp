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

std::wstring GetProcessPath(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process == NULL)
    {
        return L"<unavailable>";
    }

    wchar_t path[MAX_PATH];
    DWORD size = MAX_PATH;
    std::wstring result = L"<unknown>";

    if (QueryFullProcessImageNameW(process, 0, path, &size))
    {
        result = path;
    }

    CloseHandle(process);
    return result;
}

ULONGLONG GetProcessCreationTime(DWORD pid)
{
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (process == NULL)
    {
        return 0;
    }

    FILETIME creation{};
    FILETIME exitTime{};
    FILETIME kernelTime{};
    FILETIME userTime{};
    ULONGLONG result = 0;

    if (GetProcessTimes(process, &creation, &exitTime, &kernelTime, &userTime))
    {
        ULARGE_INTEGER value{};
        value.LowPart = creation.dwLowDateTime;
        value.HighPart = creation.dwHighDateTime;
        result = value.QuadPart;
    }

    CloseHandle(process);
    return result;
}