#include "monitor.hpp"
#include "process.hpp"
#include <iostream>
#include <map>
#include <iomanip>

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

static void PrintHighCpu(const std::map<DWORD, ProcessInfo>& current,
    std::map<DWORD, ULONGLONG>& previousCpu,
    ULONGLONG elapsedMs,
    DWORD cpuCount)
{
    std::map<DWORD, ULONGLONG> currentCpu;

    for (const auto& entry : current)
    {
        ULONGLONG cpuTime = GetProcessCpuTime(entry.first);
        if (cpuTime == 0)
        {
            continue;
        }

        currentCpu[entry.first] = cpuTime;

        if (previousCpu.count(entry.first) == 0)
        {
            continue;
        }

        // CPU time never decreases; if it did, the PID was reused (avoid underflow)
        ULONGLONG before = previousCpu.at(entry.first);
        if (cpuTime < before)
        {
            continue;
        }

        double cpuMs = (cpuTime - before) / 10000.0;
        double percent = cpuMs / elapsedMs / cpuCount * 100.0;

        if (percent >= 3.0)
        {
            PrintTime();

            std::wcout << L"[CPU] " << entry.second.name
                << L" (PID " << entry.first << L")  "
                << percent << L"%\n";
        }
    }

    previousCpu = currentCpu;
}

static void PrintHighIo(const std::map<DWORD, ProcessInfo>& current,
    std::map<DWORD, IoInfo>& previousIo,
    ULONGLONG elapsedMs)
{
    std::map<DWORD, IoInfo> currentIo;

    for (const auto& entry : current)
    {
        IoInfo io = GetProcessIo(entry.first);
        if (io.readBytes == 0 && io.writeBytes == 0)
        {
            continue;
        }

        currentIo[entry.first] = io;

        if (previousIo.count(entry.first) == 0)
        {
            continue;
        }

        // I/O counters never decrease; if they did, the PID was reused (avoid underflow)
        IoInfo before = previousIo.at(entry.first);
        if (io.readBytes < before.readBytes || io.writeBytes < before.writeBytes)
        {
            continue;
        }

        double seconds = elapsedMs / 1000.0;
        double readKbPerSec = (io.readBytes - before.readBytes) / 1024.0 / seconds;
        double writeKbPerSec = (io.writeBytes - before.writeBytes) / 1024.0 / seconds;

        if (readKbPerSec >= 1024.0 || writeKbPerSec >= 1024.0)
        {
            PrintTime();

            std::wcout << L"[I/O] " << entry.second.name
                << L" (PID " << entry.first << L")  read "
                << readKbPerSec << L" KB/s, write "
                << writeKbPerSec << L" KB/s\n";
        }
    }

    previousIo = currentIo;
}

void WatchProcesses()
{
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    DWORD cpuCount = info.dwNumberOfProcessors;

    std::map<DWORD, ULONGLONG> previousCpu;
    ULONGLONG lastTick = GetTickCount64();

    std::map<DWORD, IoInfo> previousIo;

    std::map<DWORD, ProcessInfo> previous = TakeSnapshot();
    std::wcout << std::fixed << std::setprecision(1);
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

                MemoryInfo memory = GetProcessMemory(entry.first);
                if (memory.workingSet == 0 && memory.privateBytes == 0)
                {
                    std::wcout << L"           memory: <unavailable>\n";
                }

                else
                {
                    std::wcout << L"           memory: "
                        << memory.workingSet / (1024 * 1024) << L" MB working set, "
                        << memory.privateBytes / (1024 * 1024) << L" MB private\n";
                }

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

        ULONGLONG now = GetTickCount64();
        PrintHighCpu(current, previousCpu, now - lastTick, cpuCount);

        PrintHighIo(current, previousIo, now - lastTick);

        lastTick = now;

        previous = current;
    }
}