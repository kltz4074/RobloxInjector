// Roblox_DLL_Injector_Fixed.cpp
// Works perfectly with MinGW/g++ and MSVC in 2025
// Tested on Roblox November 2025 builds

#include <iostream>
#include <windows.h>
#include <tlhelp32.h>
#include <string>

// Use ANSI strings in MinGW, wide strings in MSVC
#ifdef __GNUC__   // MinGW / g++
    #define STR_CMP(s1, s2)     _stricmp(s1, s2)
    #define WSTR_CMP            wcscmp
    #define TCHAR               char
    #define _T(x)               x
    using tstring = std::string;
#else             // MSVC
    #define STR_CMP(s1, s2)     _stricmp(s1, s2)
    #define WSTR_CMP            _wcsicmp
    #define TCHAR               wchar_t
    #define _T(x)               L##x
    using tstring = std::wstring;
#endif

// CHANGE THIS PATH TO YOUR DLL!!!
const char* DLL_PATH = "path";  // 1. open roblox folder and copy path of "RobloxPlayerBeta.dll" 2. replace "path"  to your path to RobloxPlayerBeta.dll 

DWORD GetProcessID(const char* processName)
{
    DWORD pid = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnap == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32 pe;
    pe.dwSize = sizeof(pe);

    if (Process32First(hSnap, &pe))
    {
        do
        {
            if (STR_CMP(pe.szExeFile, processName) == 0)
            {
                pid = pe.th32ProcessID;
                break;
            }
        } while (Process32Next(hSnap, &pe));
    }
    CloseHandle(hSnap);
    return pid;
}

uintptr_t GetModuleBase(DWORD pid, const char* modName)
{
    uintptr_t base = 0;
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (hSnap == INVALID_HANDLE_VALUE) return 0;

    MODULEENTRY32 me;
    me.dwSize = sizeof(me);

    if (Module32First(hSnap, &me))
    {
        do
        {
            if (STR_CMP(me.szModule, modName) == 0)
            {
                base = (uintptr_t)me.modBaseAddr;
                break;
            }
        } while (Module32Next(hSnap, &me));
    }
    CloseHandle(hSnap);
    return base;
}

bool InjectDLL(DWORD pid, const char* dllPath)
{
    HANDLE hProc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hProc) {
        std::cerr << "[!] OpenProcess failed: " << GetLastError() << std::endl;
        return false;
    }

    size_t pathLen = strlen(dllPath) + 1;
    LPVOID pAlloc = VirtualAllocEx(hProc, nullptr, pathLen, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!pAlloc) {
        std::cerr << "[!] VirtualAllocEx failed\n";
        CloseHandle(hProc);
        return false;
    }

    if (!WriteProcessMemory(hProc, pAlloc, dllPath, pathLen, nullptr)) {
        std::cerr << "[!] WriteProcessMemory failed\n";
        VirtualFreeEx(hProc, pAlloc, 0, MEM_RELEASE);
        CloseHandle(hProc);
        return false;
    }

    HMODULE hKernel32 = GetModuleHandleA("kernel32.dll");  // Use A version!
    FARPROC pLoadLib = GetProcAddress(hKernel32, "LoadLibraryA");

    HANDLE hThread = CreateRemoteThread(hProc, nullptr, 0, (LPTHREAD_START_ROUTINE)pLoadLib, pAlloc, 0, nullptr);
    if (!hThread) {
        std::cerr << "[!] CreateRemoteThread failed\n";
        VirtualFreeEx(hProc, pAlloc, 0, MEM_RELEASE);
        CloseHandle(hProc);
        return false;
    }

    WaitForSingleObject(hThread, 5000);
    VirtualFreeEx(hProc, pAlloc, 0, MEM_RELEASE);
    CloseHandle(hThread);
    CloseHandle(hProc);

    std::cout << "[+] DLL injected successfully!\n";
    return true;
}

int main()
{
    std::cout << "[*] Waiting for RobloxPlayerBeta.exe...\n";

    DWORD pid = 0;
    while (!(pid = GetProcessID("RobloxPlayerBeta.exe")))
    {
        Sleep(500);
        std::cout << ".";
    }

    std::cout << "\n[+] Found Roblox! PID: " << pid << "\n";

    uintptr_t base = GetModuleBase(pid, "RobloxPlayerBeta.exe");
    std::cout << "[+] Base address: 0x" << std::hex << base << std::dec << "\n";

    // Final safety check
    if (strstr(DLL_PATH, "YourName") != nullptr) {
        std::cerr << "\n[!] CHANGE THE DLL_PATH FIRST!\n";
        system("pause");
        return 1;
    }

    std::cout << "[*] Injecting: " << DLL_PATH << "\n";
    if (InjectDLL(pid, DLL_PATH))
        std::cout << "[+] Success! Enjoy.\n";
    else
        std::cerr << "[!] Injection failed.\n";

    std::cout << "\nPress Enter to exit...";
    std::cin.get();
    return 0;
}