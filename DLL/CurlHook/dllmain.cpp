#define _CRT_SECURE_NO_WARNINGS
#include "pch.h"
#include <detours/detours.h>
#include "curl.h"
#include <cstdarg>
#include <stdio.h>

typedef CURLcode(*CurlEasySetOpt_t)(CURL*, CURLoption, ...);
CurlEasySetOpt_t OriginalCurlEasySetOpt = nullptr;

void* GetFunctionByOffset(HMODULE hModule, uintptr_t offset)
{
    return reinterpret_cast<void*>(reinterpret_cast<uintptr_t>(hModule) + offset);
}

CURLcode CurlEasySetOptHook(CURL* curl, CURLoption option, ...)
{
    va_list args;
    va_start(args, option);

    if (option == CURLOPT_URL)
    {
        const char* url = va_arg(args, const char*);
        if (url)
        {
            printf("[CurlHook] URL: %s\n", url);
        }
    }

    va_end(args);
    va_start(args, option);

    CURLcode result;
    if (option == CURLOPT_URL || option == CURLOPT_USERAGENT || option == CURLOPT_REFERER || option == CURLOPT_COOKIE || option == CURLOPT_POSTFIELDS)
    {
        const char* strval = va_arg(args, const char*);
        va_end(args);
        result = OriginalCurlEasySetOpt(curl, option, strval);
    }
    else if (option == CURLOPT_HTTPHEADER || option == CURLOPT_WRITEDATA || option == CURLOPT_WRITEFUNCTION || option == CURLOPT_READFUNCTION || option == CURLOPT_HEADERFUNCTION)
    {
        void* ptrval = va_arg(args, void*);
        va_end(args);
        result = OriginalCurlEasySetOpt(curl, option, ptrval);
    }
    else
    {
        long longval = va_arg(args, long);
        va_end(args);
        result = OriginalCurlEasySetOpt(curl, option, longval);
    }

    return result;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        AllocConsole();
        freopen("CONOUT$", "w", stdout);
        printf("[CurlHook] I FUCKING HOOKED CURL\n");

        HMODULE Base = GetModuleHandleA(NULL);
        if (Base)
        {
            uintptr_t offset = 0x48D0;
            void* funcAddr = GetFunctionByOffset(Base, offset);
            OriginalCurlEasySetOpt = (CurlEasySetOpt_t)funcAddr;

            DetourTransactionBegin();
            DetourUpdateThread(GetCurrentThread());
            DetourAttach(&(PVOID&)OriginalCurlEasySetOpt, CurlEasySetOptHook);
            DetourTransactionCommit();
        }
    }
    else if (ul_reason_for_call == DLL_PROCESS_DETACH)
    {
        if (OriginalCurlEasySetOpt)
        {
            DetourTransactionBegin();
            DetourUpdateThread(GetCurrentThread());
            DetourDetach(&(PVOID&)OriginalCurlEasySetOpt, CurlEasySetOptHook);
            DetourTransactionCommit();
        }
        FreeConsole();
    }
    return TRUE;
}