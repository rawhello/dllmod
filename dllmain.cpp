#include <Windows.h>
#include <Psapi.h>
#include <cstdint> // Fix: Added for uint8_t

#pragma comment(lib, "Psapi.lib")

uintptr_t FindPattern(const char* pattern, const char* mask)
{
    MODULEINFO info{};
    GetModuleInformation(
        GetCurrentProcess(),
        GetModuleHandle(nullptr),
        &info,
        sizeof(info)
    );

    auto base = (uint8_t*)info.lpBaseOfDll;
    auto size = info.SizeOfImage;
    size_t len = strlen(mask);

    for (size_t i = 0; i < size - len; i++)
    {
        bool found = true;
        for (size_t j = 0; j < len; j++)
        {
            if (mask[j] != '?' && pattern[j] != *(char*)(base + i + j))
            {
                found = false;
                break;
            }
        }
        if (found)
            return (uintptr_t)(base + i);
    }
    return 0;
}

DWORD WINAPI Init(LPVOID)
{
    // 1.16 grease eligibility check
    // test al, al
    // je short fail
    // Fix: Changed \x?? to \x00. \x?? is not valid C++ syntax. 
    // The mask handles the wildcard logic, so the specific byte value here doesn't matter.
    const char pattern[] =
        "\x84\xC0\x0F\x84\x00\x00\x00\x00";
    const char mask[] =
        "xxxx????";

    uintptr_t addr = FindPattern(pattern, mask);
    if (!addr) return 0;

    DWORD old;
    VirtualProtect((LPVOID)(addr + 2), 6, PAGE_EXECUTE_READWRITE, &old);

    // NOP the JE
    *(uint8_t*)(addr + 2) = 0x90;
    *(uint8_t*)(addr + 3) = 0x90;

    VirtualProtect((LPVOID)(addr + 2), 6, old, &old);

    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        CreateThread(nullptr, 0, Init, nullptr, 0, nullptr);
    }
    return TRUE;
}
