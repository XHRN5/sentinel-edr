#pragma once
#include <windows.h>
#include <string>
#include <vector>

struct ProcessInfo
{
    DWORD pid;
    DWORD parentPid;
    DWORD threadCount;
    std::wstring name;
};

struct MemoryInfo
{
    SIZE_T workingSet;
    SIZE_T privateBytes;
};

struct IoInfo
{
    ULONGLONG readBytes;
    ULONGLONG writeBytes;
};

struct ProcessStats
{
    bool valid;
    bool hasMemory;
    ULONGLONG creationTime;
    ULONGLONG cpuTime;
    MemoryInfo memory;
    IoInfo io;
};

std::vector<ProcessInfo> ListProcesses();

std::wstring GetProcessPath(DWORD pid);

ULONGLONG GetProcessCreationTime(DWORD pid);

ProcessStats GetProcessStats(DWORD pid);