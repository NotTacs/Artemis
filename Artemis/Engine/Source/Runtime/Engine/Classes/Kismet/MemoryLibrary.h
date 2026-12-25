#pragma once
#include "CoreMinimal.h"

struct FMidHookContext
{
    uint64_t Rax, Rcx, Rdx, Rbx, Rbp, Rsi, Rdi;
    uint64_t R8, R9, R10, R11, R12, R13, R14, R15;
    uint64_t Rflags;
    uint64_t Rip;

    void JumpTo(uintptr_t Address)
    {
        Rip = Address + InSDKUtils::GetImageBase();
    }
};

class FMemoryLibrary
{
private:
    static inline void* nullptrForHook = nullptr;
    static uint8_t* AllocateNearbyPage(void* TargetAddr);
    static bool ReturnTrue()
    {
        return true;
    }
    static void Return()
    {
        return;
    }
    static int ReturnOne()
    {
        return 1;
    }
public:
    template<typename T = void*>
    static void VFTHook(void** VTable, int Index, void* Detour, T& og = nullptrForHook)
    {
        if (!std::is_same_v<T, void*>)
            og = (T)VTable[Index];
        DWORD temp;
        VirtualProtect(VTable + Index, 8, PAGE_EXECUTE_READWRITE, &temp);
        VTable[Index] = Detour;
        VirtualProtect(VTable + Index, 8, temp, &temp);
    }
    template <typename T = void*>
    static void ExecHook(UFunction* Func, void* Detour, T& og = nullptrForHook)
    {
        if (!Func)
            return;
        if (!std::is_same_v<T, void*>)
            og = (T)Func->ExecFunction;

        Func->ExecFunction = reinterpret_cast<UFunction::FNativeFuncPtr>(Detour);
    }
    template<typename T = void*>
    static void DetourHook(uintptr_t Address, void* Detour, T& OriginalPtr = nullptrForHook)
    {
        Address += InSDKUtils::GetImageBase();
        MH_CreateHook(LPVOID(Address), Detour, std::is_same_v<T, void*> ? nullptr : (void**)&OriginalPtr);
        MH_EnableHook(LPVOID(Address));
    }

    static bool MidHook(uintptr_t Address, void (*Detour)(FMidHookContext& Context));
    static void Rel32Swap(uintptr_t Target, void* Detour);
    static void Rel32Swap_Jnz(uintptr_t Target, void* Detour);
    static void Rel32Swap_Jmp(uintptr_t Target, void* Detour);
    static void Rel32Swap_Lea(uintptr_t Target, void* Detour);
    static bool PatchBytesWithCall(uintptr_t Address, const std::vector<uint8_t>& Expected, const std::vector<uint8_t>& Prefix, void* Detour);

    template<typename T>
    static void Set(uintptr_t Address, T Value)
    {
        Address += InSDKUtils::GetImageBase();
        *reinterpret_cast<T*>(Address) = Value;
    }
    template<typename T>
    static void Set(void* Ptr, int Offset, T Value)
    {
        *reinterpret_cast<T*>(__int64(Ptr) + Offset) = Value;
    }

    static void SetTrue(uintptr_t Address)
    {
        DetourHook(Address, ReturnTrue);
    }

    static void SetNull(uintptr_t Address)
    {
        DetourHook(Address, Return);
    }

    static void SetOne(uintptr_t Address)
    {
        DetourHook(Address, ReturnOne);
    }

    template<typename T = uint8>
    static void SetByte(uintptr_t Ptr, T Value)
    {
        Ptr += InSDKUtils::GetImageBase();
        DWORD oldProtect;
        VirtualProtect(LPVOID(Ptr), sizeof(Value), PAGE_EXECUTE_READWRITE, &oldProtect);
        *reinterpret_cast<T*>(Ptr) = Value;
        VirtualProtect(LPVOID(Ptr), sizeof(Value), oldProtect, &oldProtect);
    }
};

inline uint8_t* FMemoryLibrary::AllocateNearbyPage(void* TargetAddr)
{
    SYSTEM_INFO SysInfo;
    GetSystemInfo(&SysInfo);

    const uint64_t PageSize = SysInfo.dwPageSize;
    const uint64_t StartAddr = (uint64_t(TargetAddr) & ~(PageSize - 1));
    const uint64_t MinAddr = min(StartAddr - 0x7FFFFF00, (uint64_t)SysInfo.lpMinimumApplicationAddress);
    const uint64_t MaxAddr = max(StartAddr + 0x7FFFFF00, (uint64_t)SysInfo.lpMaximumApplicationAddress);
    const uint64_t StartPage = (StartAddr - (StartAddr % PageSize));

    for (uint64_t PageOffset = 1; PageOffset; PageOffset++)
    {
        uint64_t ByteOffset = PageOffset * PageSize;
        uint64_t HighAddr = StartPage + ByteOffset;
        uint64_t LowAddr = (StartPage > ByteOffset) ? StartPage - ByteOffset : 0;

        bool NeedsExit = HighAddr > MaxAddr && LowAddr < MinAddr;

        if (HighAddr < MaxAddr)
        {
            if (void* OutAddr = VirtualAlloc((void*)HighAddr, PageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
            {
                return (uint8_t*)OutAddr;
            }
        }

        if (LowAddr > MinAddr)
        {
            if (void* OutAddr = VirtualAlloc((void*)LowAddr, PageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE))
            {
                return (uint8_t*)OutAddr;
            }
        }

        if (NeedsExit)
        {
            break;
        }
    }

    return nullptr;
}

inline bool FMemoryLibrary::MidHook(uintptr_t Address, void (*Detour)(FMidHookContext& Context))
{
    uint8_t Shellcode[] =
    {
        0xFF, 0x35, 0x88, 0x00, 0x00, 0x00,
        0x9C,
        0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x41, 0x53, 0x41, 0x52, 0x41, 0x51, 0x41, 0x50,
        0x57, 0x56, 0x55, 0x53, 0x52, 0x51, 0x50,
        0x48, 0x89, 0xE3,
        0x48, 0x83, 0xE4, 0xF0,
        0x48, 0x81, 0xEC, 0x80, 0x00, 0x00, 0x00,
        0x0F, 0x11, 0x44, 0x24, 0x20,
        0x0F, 0x11, 0x4C, 0x24, 0x30,
        0x0F, 0x11, 0x54, 0x24, 0x40,
        0x0F, 0x11, 0x5C, 0x24, 0x50,
        0x0F, 0x11, 0x64, 0x24, 0x60,
        0x0F, 0x11, 0x6C, 0x24, 0x70,
        0x48, 0x89, 0xD9,
        0xFC,
        0xFF, 0x15, 0x42, 0x00, 0x00, 0x00,
        0x0F, 0x10, 0x44, 0x24, 0x20,
        0x0F, 0x10, 0x4C, 0x24, 0x30,
        0x0F, 0x10, 0x54, 0x24, 0x40,
        0x0F, 0x10, 0x5C, 0x24, 0x50,
        0x0F, 0x10, 0x64, 0x24, 0x60,
        0x0F, 0x10, 0x6C, 0x24, 0x70,
        0x48, 0x89, 0xDC,
        0x58, 0x59, 0x5A, 0x5B, 0x5D, 0x5E, 0x5F,
        0x41, 0x58, 0x41, 0x59, 0x41, 0x5A, 0x41, 0x5B, 0x41, 0x5C, 0x41, 0x5D, 0x41, 0x5E, 0x41, 0x5F,
        0x9D,
        0xC3
    };

    auto Stub = (uint8_t*)VirtualAlloc(nullptr, sizeof(Shellcode) + sizeof(void*) * 2, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!Stub)
    {
        return false;
    }

    LPVOID Target = LPVOID(Address + InSDKUtils::GetImageBase());
    void* Original = nullptr;
    if (MH_CreateHook(Target, Stub, &Original) != MH_OK)
    {
        VirtualFree(Stub, 0, MEM_RELEASE);
        return false;
    }

    memcpy(Stub, Shellcode, sizeof(Shellcode));
    memcpy(Stub + sizeof(Shellcode), &Original, sizeof(void*));
    memcpy(Stub + sizeof(Shellcode) + sizeof(void*), &Detour, sizeof(void*));
    return MH_EnableHook(Target) == MH_OK;
}

inline void FMemoryLibrary::Rel32Swap(uintptr_t Target, void* Detour)
{
    Target = Target + InSDKUtils::GetImageBase();
    void** T = reinterpret_cast<void**>(&Target);
    auto Impl = (uint8*)(*T);
    auto NearPage = AllocateNearbyPage(Impl);

    if (!NearPage)
    {
        return;
    }

    uint8_t Shellcode[] =
    {
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    memcpy(Shellcode + 6, &Detour, 8);
    memcpy(NearPage, Shellcode, sizeof(Shellcode));

    auto Offset = static_cast<int>(NearPage - (Impl + 5));

    memcpy(Impl + 1, &Offset, sizeof(int));
}

inline void FMemoryLibrary::Rel32Swap_Jnz(uintptr_t Target, void* Detour)
{
    Target = Target + InSDKUtils::GetImageBase();
    void** T = reinterpret_cast<void**>(&Target);
    auto Impl = (uint8_t*)(*T);
    auto NearPage = AllocateNearbyPage(Impl);

    if (!NearPage)
    {
        return;
    }

    uint8_t Shellcode[] =
    {
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    memcpy(Shellcode + 6, &Detour, 8);
    memcpy(NearPage, Shellcode, sizeof(Shellcode));
    auto Offset = static_cast<int>(NearPage - (Impl + 6));
    DWORD OldProtect;
    VirtualProtect(Impl + 2, sizeof(int), PAGE_EXECUTE_READWRITE, &OldProtect);
    memcpy(Impl + 2, &Offset, sizeof(int));
    VirtualProtect(Impl + 2, sizeof(int), OldProtect, &OldProtect);
}

inline void FMemoryLibrary::Rel32Swap_Jmp(uintptr_t Target, void* Detour)
{
    Target = Target + InSDKUtils::GetImageBase();
    void** T = reinterpret_cast<void**>(&Target);
    auto Impl = (uint8_t*)(*T);
    auto NearPage = AllocateNearbyPage(Impl);

    if (!NearPage)
    {
        return;
    }

    uint8_t Shellcode[] =
    {
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    memcpy(Shellcode + 6, &Detour, 8);
    memcpy(NearPage, Shellcode, sizeof(Shellcode));

    auto Offset = static_cast<int>(NearPage - (Impl + 5));

    DWORD OldProtect;
    VirtualProtect(Impl + 1, sizeof(int), PAGE_EXECUTE_READWRITE, &OldProtect);
    memcpy(Impl + 1, &Offset, sizeof(int));
    VirtualProtect(Impl + 1, sizeof(int), OldProtect, &OldProtect);
}

inline bool FMemoryLibrary::PatchBytesWithCall(uintptr_t Address, const std::vector<uint8_t>& Expected, const std::vector<uint8_t>& Prefix, void* Detour)
{
    auto Impl = reinterpret_cast<uint8_t*>(Address + InSDKUtils::GetImageBase());
    const size_t Size = Expected.size();

    if (Prefix.size() + 6 > Size || memcmp(Impl, Expected.data(), Size) != 0)
    {
        return false;
    }

    auto NearPage = AllocateNearbyPage(Impl);

    if (!NearPage)
    {
        return false;
    }

    memcpy(NearPage, &Detour, sizeof(Detour));

    std::vector<uint8_t> Patch(Prefix);
    uint8_t* CallEnd = Impl + Prefix.size() + 6;
    const int32_t Disp = static_cast<int32_t>(NearPage - CallEnd);
    Patch.push_back(0xFF);
    Patch.push_back(0x15);
    Patch.insert(Patch.end(), reinterpret_cast<const uint8_t*>(&Disp), reinterpret_cast<const uint8_t*>(&Disp) + 4);
    Patch.resize(Size, 0x90);

    DWORD OldProtect;
    VirtualProtect(Impl, Size, PAGE_EXECUTE_READWRITE, &OldProtect);
    memcpy(Impl, Patch.data(), Size);
    VirtualProtect(Impl, Size, OldProtect, &OldProtect);
    FlushInstructionCache(GetCurrentProcess(), Impl, Size);

    return true;
}

inline void FMemoryLibrary::Rel32Swap_Lea(uintptr_t Target, void* Detour)
{
    Target = Target + InSDKUtils::GetImageBase();
    void** T = reinterpret_cast<void**>(&Target);
    auto Impl = (uint8_t*)(*T);
    auto NearPage = AllocateNearbyPage(Impl);

    if (!NearPage)
    {
        return;
    }

    uint8_t Shellcode[] =
    {
        0xFF, 0x25, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    memcpy(Shellcode + 6, &Detour, 8);
    memcpy(NearPage, Shellcode, sizeof(Shellcode));

    auto Offset = static_cast<int>(NearPage - (Impl + 7));

    DWORD OldProtect;
    VirtualProtect(Impl + 3, sizeof(int), PAGE_EXECUTE_READWRITE, &OldProtect);
    memcpy(Impl + 3, &Offset, sizeof(int));
    VirtualProtect(Impl + 3, sizeof(int), OldProtect, &OldProtect);
}