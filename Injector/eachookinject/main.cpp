#include <iostream>
#include <windows.h>
#include <tlhelp32.h>
#include <string>
#include <thread>
#include <chrono>

DWORD getproc(const std::wstring& name) {
    DWORD pid = 0;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (snap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32 entry;
    entry.dwSize = sizeof(entry);

    if (Process32First(snap, &entry)) {
        do {
            if (name == entry.szExeFile) {
                pid = entry.th32ProcessID;
                break;
            }
        } while (Process32Next(snap, &entry));
    }

    CloseHandle(snap);
    return pid;
}

bool inject(DWORD pid, const std::string& dllPath) {
    HANDLE process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!process) return false;

    void* mem = VirtualAllocEx(process, NULL, dllPath.size() + 1, MEM_COMMIT, PAGE_READWRITE);
    if (!mem) {
        CloseHandle(process);
        return false;
    }

    WriteProcessMemory(process, mem, dllPath.c_str(), dllPath.size() + 1, NULL);

    auto loadLib = (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
    HANDLE thread = CreateRemoteThread(process, NULL, 0, loadLib, mem, 0, NULL);

    if (thread) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }

    VirtualFreeEx(process, mem, 0, MEM_RELEASE);
    CloseHandle(process);

    return thread != NULL;
}

int main() {
    std::cout << "waiting for fortnite to start..." << std::endl;

    const std::wstring targetExe = L"FortniteClient-Win64-Shipping_EAC_EOS.exe";
    const std::string dllFile = "CurlHook.dll"; // change this the dll path 

    bool done = false;
    while (!done) {
        DWORD pid = getproc(targetExe);
        if (pid != 0) {
            std::cout << "found fortnite! pid: " << pid << std::endl;
            std::cout << "injecting..." << std::endl;

            if (inject(pid, dllFile)) {
                std::cout << "injection worked!" << std::endl;
                done = true;
            }
            else {
                std::cout << "injection failed :/" << std::endl;
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    std::cout << "\npress enter to close..." << std::endl;
    std::cin.get();
    return 0;
}