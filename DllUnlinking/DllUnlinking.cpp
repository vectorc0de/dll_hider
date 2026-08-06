// DllUnlinking.cpp : Enumerate loaded modules by walking the PEB (current process).
// This file provides a PEB based enumerator for both x86 and x64 builds.
// Note: Hiding/unlinking DLLs from the PEB is not implemented for safety reasons.

#include <windows.h>
#include <iostream>
#include <intrin.h>

// Local copies of minimal list and Unicode string structures.
// Use uniquely named types to avoid conflicts with platform headers while
// preserving the r_MY_LIST_ENTRYequired memory layout.
typedef struct _MY_LIST_ENTRY {
    struct _MY_LIST_ENTRY* Flink;
    struct _MY_LIST_ENTRY* Blink;
} MY_LIST_ENTRY;

typedef struct _MY_UNICODE_STRING {
    USHORT Length;
    USHORT MaximumLength;
    const wchar_t* Buffer;
} MY_UNICODE_STRING;

typedef struct _PEB_LDR_DATA {
    ULONG Length;
    BOOLEAN Initialized;
    PVOID SsHandle;
    MY_LIST_ENTRY InLoadOrderModuleList;
    MY_LIST_ENTRY InMemoryOrderModuleList;
    MY_LIST_ENTRY InInitializationOrderModuleList;
} PEB_LDR_DATA, *PPEB_LDR_DATA;

typedef struct _LDR_DATA_TABLE_ENTRY {
    MY_LIST_ENTRY InLoadOrderLinks;
    MY_LIST_ENTRY InMemoryOrderLinks;
    MY_LIST_ENTRY InInitializationOrderLinks;
    PVOID DllBase;
    PVOID EntryPoint;
    ULONG SizeOfImage;
    MY_UNICODE_STRING FullDllName;
    MY_UNICODE_STRING BaseDllName;
    // ... other fields not required
} LDR_DATA_TABLE_ENTRY, *PLDR_DATA_TABLE_ENTRY;

typedef struct _PEB {
    BYTE Reserved1[2];
    BYTE BeingDebugged;
    BYTE Reserved2[1];
    PVOID Reserved3[2];
    PPEB_LDR_DATA Ldr;
    // ... other fields not required
} PEB, *PPEB;

// Retrieve PEB for the current process depending on architecture
static PPEB GetPeb()
{
#if defined(_M_X64)
    return (PPEB)__readgsqword(0x60);
#elif defined(_M_IX86)
    return (PPEB)__readfsdword(0x30);
#else
    // Unsupported architecture for this simple example
    return nullptr;
#endif
}

static void PrintUnicodeString(const MY_UNICODE_STRING& us)
{
    if (us.Buffer && us.Length > 0)
    {
        std::wstring s(us.Buffer, us.Length / sizeof(wchar_t));
        std::wcout << s;
    }
    else
        std::wcout << L"<empty>";
}

// Enumerate loaded modules by walking PEB->Ldr->InLoadOrderModuleList for the current process
void EnumerateModulesFromPEB()
{

	std::cout << std::endl << std::endl << std::endl << "[+] Enumerating loaded modules from PEB..." << std::endl;

    PPEB peb = GetPeb();
    if (!peb)
    {
        std::cerr << "[!] Failed to obtain PEB for this architecture" << std::endl;
        return;
    }

    PPEB_LDR_DATA ldr = peb->Ldr;
    if (!ldr)
    {
        std::cerr << "[!] PEB->Ldr is null." << std::endl;
        return;
    }

    MY_LIST_ENTRY* head = &ldr->InLoadOrderModuleList;
    MY_LIST_ENTRY* cur = head->Flink;

    std::wcout << L"Modules from PEB (InLoadOrderModuleList):" << std::endl;
    int index = 0;
    while (cur != head && cur != nullptr)
    {
        // Calculate the containing LDR_DATA_TABLE_ENTRY address
        PLDR_DATA_TABLE_ENTRY entry = (PLDR_DATA_TABLE_ENTRY)((BYTE*)cur - offsetof(LDR_DATA_TABLE_ENTRY, InLoadOrderLinks));

        std::wcout << L"[" << index++ << L"] base=0x" << std::hex 
            << (uintptr_t)entry->DllBase << std::dec
            << L" size=" << entry->SizeOfImage << L" name=";       
        PrintUnicodeString(entry->FullDllName);

        std::wcout << std::endl;

        cur = cur->Flink;
    }
}

void HideModuleFromPEB(const std::wstring dllTarget)
{

    std::wcout << std::endl << std::endl << std::endl << L"[+] HideModuleFromPEB()" << std::endl;

    PPEB peb = GetPeb();
    if (!peb)
    {
        std::cerr << "[!] Failed to obtain PEB for this architecture" << std::endl;
        return;
    }

    PPEB_LDR_DATA ldr = peb->Ldr;
    if (!ldr)
    {
        std::cerr << "[!] PEB->Ldr is null." << std::endl;
        return;
    }

    MY_LIST_ENTRY* head = &ldr->InLoadOrderModuleList;
    MY_LIST_ENTRY* cur = head->Flink;

    std::wcout << L"[+] Modules from PEB (InLoadOrderModuleList)" << std::endl;
    int index = 0;
    while (cur != head && cur != nullptr)
    {
        // Calculate the containing LDR_DATA_TABLE_ENTRY address
        PLDR_DATA_TABLE_ENTRY entry = (PLDR_DATA_TABLE_ENTRY)((BYTE*)cur - offsetof(LDR_DATA_TABLE_ENTRY, InLoadOrderLinks));

		auto us = entry->BaseDllName;

        if (us.Buffer && us.Length > 0)
        {
            std::wstring currentMod(us.Buffer, us.Length / sizeof(wchar_t));
            
            if(currentMod == dllTarget)
			{
				std::wcout << L"[+] Found target module: " << currentMod << std::endl;
			    
                // Unlink from InLoadOrderModuleList
			    entry->InLoadOrderLinks.Blink->Flink = entry->InLoadOrderLinks.Flink;
			    entry->InLoadOrderLinks.Flink->Blink = entry->InLoadOrderLinks.Blink;
			    
                // Unlink from InMemoryOrderModuleList
			    entry->InMemoryOrderLinks.Blink->Flink = entry->InMemoryOrderLinks.Flink;
			    entry->InMemoryOrderLinks.Flink->Blink = entry->InMemoryOrderLinks.Blink;
			    
                // Unlink from InInitializationOrderModuleList
			    entry->InInitializationOrderLinks.Blink->Flink = entry->InInitializationOrderLinks.Flink;
			    entry->InInitializationOrderLinks.Flink->Blink = entry->InInitializationOrderLinks.Blink;
			    std::wcout << L"[+] Module unlinked from PEB." << std::endl;
			}

        }

        cur = cur->Flink;
    }

}

int wmain(int argc, wchar_t* argv[])
{
    EnumerateModulesFromPEB();

	const std::wstring ucrDll = L"ucrtbased.dll";

    HideModuleFromPEB(ucrDll);

    EnumerateModulesFromPEB();

    return 0;
}
