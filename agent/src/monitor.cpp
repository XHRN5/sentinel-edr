#include "monitor.hpp"
#include "process.hpp"
#include <iostream>
#include <map>

static std::map<DWORD, ProcessInfo> TakeSnapshot()
{
    std::map<DWORD, ProcessInfo> snapshot;

    for (const ProcessInfo& p : ListProcesses())
    {
        snapshot[p.pid] = p;
    }

    return snapshot;
}

static void PrintTime()
{
    SYSTEMTIME t;
    GetLocalTime(&t);

    std::wcout << L"[" << t.wHour << L":" << t.wMinute << L":" << t.wSecond << L"] ";
}

static std::wstring GetParentName(const std::map<DWORD, ProcessInfo>& snapshot, DWORD parentPid)
{
    if (snapshot.count(parentPid) == 0)
    {
        return L"<exited>";
    }

    return snapshot.at(parentPid).name;
}

void WatchProcesses()
{
    std::map<DWORD, ProcessInfo> previous = TakeSnapshot();
    std::wcout << L"Watching " << previous.size() << L" processes... (Ctrl+C to stop)\n";

    while (true)
    {
        Sleep(1000);
        std::map<DWORD, ProcessInfo> current = TakeSnapshot();

        for (const auto& entry : current)
        {
            if (previous.count(entry.first) == 0)
            {
                PrintTime();

                std::wcout << L"[+] NEW   " << entry.second.name
                    << L" (PID " << entry.first << L")"
                    << L"  <- parent: " << GetParentName(current, entry.second.parentPid)
                    << L" (PID " << entry.second.parentPid << L")\n";

                std::wcout << L"           path: " << GetProcessPath(entry.first) << L"\n";

                // A real parent must be created before its child; if not, the PPID was reused
                ULONGLONG childTime = GetProcessCreationTime(entry.first);
                ULONGLONG parentTime = GetProcessCreationTime(entry.second.parentPid);

                if (childTime != 0 && parentTime != 0 && parentTime > childTime)
                {
                    std::wcout << L"           warning: parent PID was reused (real parent exited)\n";
                }
            }
        }

        for (const auto& entry : previous)
        {
            if (current.count(entry.first) == 0)
            {
                PrintTime();

                std::wcout << L"[-] EXIT  " << entry.second.name
                    << L" (PID " << entry.first << L")"
                    << L"  <- parent: " << GetParentName(previous, entry.second.parentPid)
                    << L" (PID " << entry.second.parentPid << L")\n";
            }
        }

        previous = current;
    }
}