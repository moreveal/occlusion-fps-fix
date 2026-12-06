#include <windows.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace
{
// Prefix of GTA's packed, 18-byte COccluder record.
struct OccluderBounds
{
    std::int16_t center[3];
    std::int16_t width;
    std::int16_t length;
    std::int16_t height;
};

static_assert(offsetof(OccluderBounds, width) == 6 && sizeof(OccluderBounds) == 12);
static_assert(sizeof(void*) == 4);

using AffectsCamera = bool (__thiscall*)(const OccluderBounds*);
AffectsCamera originalAffectsCamera = nullptr;

// GTA passes the occluder in ECX. This wrapper has no stack arguments.
bool __fastcall AffectsCameraIgnoringEmpty(const OccluderBounds* occluder, void*) noexcept
{
    return (occluder->width != 0 || occluder->length != 0 || occluder->height != 0) &&
           originalAffectsCamera(occluder);
}

constexpr std::uintptr_t kAffectsCameraRva = 0x31F960;
constexpr std::array<std::uint8_t, 12> kAffectsCameraPrologue{
    0x83, 0xEC, 0x10, 0x0F, 0xBF, 0x41, 0x06, 0x0F, 0xBF, 0x51, 0x08, 0x89
};

struct CallSite
{
    std::uintptr_t rva;
    std::array<std::uint8_t, 9> signature;
};

// COcclusion::ProcessBeforeRendering checks both the far and nearby lists.
constexpr std::array<CallSite, 2> kCallSites{{
    {0x32022E, {0xE8, 0x2D, 0xF7, 0xFF, 0xFF, 0x84, 0xC0, 0x0F, 0x84}},
    {0x320347, {0xE8, 0x14, 0xF6, 0xFF, 0xFF, 0x84, 0xC0, 0x0F, 0x85}}
}};

constexpr std::size_t kCallLength = 5;

template<std::size_t Size>
bool MatchesCode(HMODULE image, std::uintptr_t rva,
                 const std::array<std::uint8_t, Size>& signature) noexcept
{
    const auto address = reinterpret_cast<std::uintptr_t>(image) + rva;
    const auto* code = reinterpret_cast<const void*>(address);
    MEMORY_BASIC_INFORMATION region{};
    if (VirtualQuery(code, &region, sizeof(region)) != sizeof(region) ||
        region.AllocationBase != image || region.State != MEM_COMMIT ||
        (region.Protect & PAGE_GUARD) != 0)
        return false;

    const DWORD protection = region.Protect & 0xFF;
    if (protection != PAGE_EXECUTE_READ && protection != PAGE_EXECUTE_READWRITE &&
        protection != PAGE_EXECUTE_WRITECOPY)
        return false;

    const auto regionOffset = address - reinterpret_cast<std::uintptr_t>(region.BaseAddress);
    return Size <= region.RegionSize - regionOffset &&
           std::memcmp(code, signature.data(), Size) == 0;
}

void Install(HMODULE plugin) noexcept
{
    const HMODULE game = GetModuleHandleW(nullptr);
    if (!game || !MatchesCode(game, kAffectsCameraRva, kAffectsCameraPrologue))
        return;

    for (const auto& site : kCallSites)
        if (!MatchesCode(game, site.rva, site.signature))
            return;

    const auto base = reinterpret_cast<std::uintptr_t>(game);
    void* const code = reinterpret_cast<void*>(base + kCallSites.front().rva);
    constexpr auto size = kCallSites.back().rva + kCallLength - kCallSites.front().rva;
    DWORD oldProtection = 0;
    if (!VirtualProtect(code, size, PAGE_EXECUTE_READWRITE, &oldProtection))
        return;

    // The game's call sites keep using this DLL until the process exits.
    HMODULE pinnedModule = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(plugin), &pinnedModule))
    {
        originalAffectsCamera = reinterpret_cast<AffectsCamera>(base + kAffectsCameraRva);
        const auto destination = reinterpret_cast<std::uintptr_t>(&AffectsCameraIgnoringEmpty);
        for (const auto& site : kCallSites)
        {
            const auto call = base + site.rva;
            const std::uint32_t displacement = destination - (call + kCallLength);
            std::memcpy(reinterpret_cast<void*>(call + 1), &displacement, sizeof(displacement));
        }
        FlushInstructionCache(GetCurrentProcess(), code, size);
    }

    DWORD unused = 0;
    VirtualProtect(code, size, oldProtection, &unused);
}
}

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH)
        Install(module);

    return TRUE;
}
