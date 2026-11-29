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

std::vector<ProcessInfo> ListProcesses();

std::wstring GetProcessPath(DWORD pid);

ULONGLONG GetProcessCreationTime(DWORD pid);

ULONGLONG GetProcessCpuTime(DWORD pid);

MemoryInfo GetProcessMemory(DWORD pid);

IoInfo GetProcessIo(DWORD pid);