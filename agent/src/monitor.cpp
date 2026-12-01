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

static std::map<DWORD, ProcessStats> CollectStats(const std::map<DWORD, ProcessInfo>& snapshot)
{
    std::map<DWORD, ProcessStats> stats;

    for (const auto& entry : snapshot)
    {
        ProcessStats s = GetProcessStats(entry.first);
        if (s.valid)
        {
            stats[entry.first] = s;
        }
    }

    return stats;
}

static void PrintHighCpu(const std::map<DWORD, ProcessInfo>& current,
    const std::map<DWORD, ProcessStats>& currentStats,
    const std::map<DWORD, ProcessStats>& previousStats,
    ULONGLONG elapsedMs,
    DWORD cpuCount)
{
    for (const auto& entry : currentStats)
    {
        if (previousStats.count(entry.first) == 0)
        {
            continue;
        }

        const ProcessStats& after = entry.second;
        const ProcessStats& before = previousStats.at(entry.first);

        // Same PID but different creation time = a different process (PID reused)
        if (after.creationTime != before.creationTime)
        {
            continue;
        }

        double cpuMs = (after.cpuTime - before.cpuTime) / 10000.0;
        double percent = cpuMs / elapsedMs / cpuCount * 100.0;

        if (percent >= 3.0)
        {
            PrintTime();

            std::wcout << L"[CPU] " << current.at(entry.first).name
                << L" (PID " << entry.first << L")  "
                << percent << L"%\n";
        }
    }
}

static void PrintHighIo(const std::map<DWORD, ProcessInfo>& current,
    const std::map<DWORD, ProcessStats>& currentStats,
    const std::map<DWORD, ProcessStats>& previousStats,
    ULONGLONG elapsedMs)
{
    for (const auto& entry : currentStats)
    {
        if (previousStats.count(entry.first) == 0)
        {
            continue;
        }

        const ProcessStats& after = entry.second;
        const ProcessStats& before = previousStats.at(entry.first);

        // Same PID but different creation time = a different process (PID reused)
        if (after.creationTime != before.creationTime)
        {
            continue;
        }

        double seconds = elapsedMs / 1000.0;
        double readKbPerSec = (after.io.readBytes - before.io.readBytes) / 1024.0 / seconds;
        double writeKbPerSec = (after.io.writeBytes - before.io.writeBytes) / 1024.0 / seconds;

        if (readKbPerSec >= 1024.0 || writeKbPerSec >= 1024.0)
        {
            PrintTime();

            std::wcout << L"[I/O] " << current.at(entry.first).name
                << L" (PID " << entry.first << L")  read "
                << readKbPerSec << L" KB/s, write "
                << writeKbPerSec << L" KB/s\n";
        }
    }
}

void WatchProcesses()
{
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    DWORD cpuCount = info.dwNumberOfProcessors;

    std::map<DWORD, ProcessStats> previousStats;
    ULONGLONG lastTick = GetTickCount64();

    std::map<DWORD, ProcessInfo> previous = TakeSnapshot();
    std::wcout << std::fixed << std::setprecision(1);
    std::wcout << L"Watching " << previous.size() << L" processes... (Ctrl+C to stop)\n";

    while (true)
    {
        Sleep(1000);
        std::map<DWORD, ProcessInfo> current = TakeSnapshot();

        std::map<DWORD, ProcessStats> currentStats = CollectStats(current);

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

                auto stats = currentStats.find(entry.first);
                if (stats == currentStats.end() || !stats->second.hasMemory)
                {
                    std::wcout << L"           memory: <unavailable>\n";
                }

                else
                {
                    const MemoryInfo& memory = stats->second.memory;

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
        PrintHighCpu(current, currentStats, previousStats, now - lastTick, cpuCount);

        PrintHighIo(current, currentStats, previousStats, now - lastTick);

        lastTick = now;
        previousStats = currentStats;
        previous = current;
    }
}