#include <windows.h>
#include <iostream>
#include "process.hpp"

int main()
{
	std::vector<ProcessInfo> processes = ListProcesses();

	std::wcout << L"Running processes: " << processes.size() << L"\n\n";
	std::wcout << L"PID\tPPID\tThreads\tName\n";

	for (const ProcessInfo& p : processes)
	{
		std::wcout << p.pid << L"\t"
			<< p.parentPid << L"\t"
			<< p.threadCount << L"\t"
			<< p.name << L"\n";

		int chromeCount = 0;
		for (const ProcessInfo& p : processes)
		{
			if (_wcsicmp(p.name.c_str(), L"msedge.exe") == 0)
			{
				chromeCount++;
			}
		}

		std::wcout << L"Number of msedge.exe processes: " << chromeCount << L"\n";
	}
	return 0;
}