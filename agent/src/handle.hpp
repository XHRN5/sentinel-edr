#pragma once
#include <windows.h>

class UniqueHandle
{

public:

    UniqueHandle(HANDLE handle) : m_handle(handle) {}

    ~UniqueHandle()
    {
        if (IsValid())
        {
            CloseHandle(m_handle);
        }
    }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    HANDLE Get() const
    {
        return m_handle;
    }

    bool IsValid() const
    {
        return m_handle != NULL && m_handle != INVALID_HANDLE_VALUE;
    }

private:

    HANDLE m_handle;
};