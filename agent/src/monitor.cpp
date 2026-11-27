#include "monitor.hpp"
#include "process.hpp"
#include <iostream>
#include <map>

static std::map<DWORD, std::wstring> TakeSnapshot()
{
    std::map<DWORD, std::wstring> snapshot;

    for (const ProcessInfo& p : ListProcesses())
    {
        snapshot[p.pid] = p.name;
    }

    return snapshot;
}

static void PrintTime()
{
    SYSTEMTIME t;
    GetLocalTime(&t);

    std::wcout << L"[" << t.wHour << L":" << t.wMinute << L":" << t.wSecond << L"] ";
}

void WatchProcesses()
{
    std::map<DWORD, std::wstring> previous = TakeSnapshot();
    std::wcout << L"Watching " << previous.size() << L" processes... (Ctrl+C to stop)\n";

    while (true)
    {
        Sleep(1000);
        std::map<DWORD, std::wstring> current = TakeSnapshot();

        for (const auto& entry : current)
        {
            if (previous.count(entry.first) == 0)
            {
                PrintTime();

                std::wcout << L"[+] NEW   " << entry.second
                    << L" (PID " << entry.first << L")\n";
            }
        }

        for (const auto& entry : previous)
        {
            if (current.count(entry.first) == 0)
            {
                PrintTime();

                std::wcout << L"[-] EXIT  " << entry.second
                    << L" (PID " << entry.first << L")\n";
            }
        }

        previous = current;
    }
}