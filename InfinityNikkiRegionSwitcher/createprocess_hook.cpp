#include "pch.h"
#include "region_switcher.h"

#include <cstdint>
#include <cstring>
#include <vector>

namespace region_switcher {
namespace {

using CreateProcessWFn = BOOL (WINAPI*)(
    LPCWSTR,
    LPWSTR,
    LPSECURITY_ATTRIBUTES,
    LPSECURITY_ATTRIBUTES,
    BOOL,
    DWORD,
    LPVOID,
    LPCWSTR,
    LPSTARTUPINFOW,
    LPPROCESS_INFORMATION);

CreateProcessWFn g_originalCreateProcessW = nullptr;
HINSTANCE g_instance = nullptr;

// ---------------------------------------------------------------------------
// 简化的 x86/x64 指令长度解码器, 仅用于安全复制函数开头被覆盖的完整指令
// ---------------------------------------------------------------------------
struct DecodedInstruction {
    size_t length = 0;
    int ripDispOffset = -1; // RIP 相对寻址 disp32 在指令内的偏移
    int relDispOffset = -1; // rel32 分支目标在指令内的偏移
    bool hasRel8 = false;   // 出现 rel8, 无法简单搬运
};

bool ParseModRm(
    const uint8_t* code,
    size_t maxLength,
    size_t& pos,
    bool addressSizeOverride,
    bool is64Bit,
    DecodedInstruction& out) {
    if (pos >= maxLength) {
        return false;
    }

    const uint8_t modrm = code[pos++];
    const uint8_t mod = modrm >> 6;
    const uint8_t rm = modrm & 7;

    if (mod == 3) {
        return true;
    }

    if (addressSizeOverride && !is64Bit) {
        // 16 位寻址
        if (mod == 0 && rm == 6) {
            if (pos + 2 > maxLength) return false;
            pos += 2;
        } else if (mod == 1) {
            if (pos + 1 > maxLength) return false;
            pos += 1;
        } else if (mod == 2) {
            if (pos + 2 > maxLength) return false;
            pos += 2;
        }
        return pos <= maxLength;
    }

    if (rm == 4) {
        if (pos >= maxLength) {
            return false;
        }
        const uint8_t sib = code[pos++];
        const uint8_t base = sib & 7;
        if (mod == 0 && base == 5) {
            if (pos + 4 > maxLength) return false;
            pos += 4;
        } else if (mod == 1) {
            if (pos + 1 > maxLength) return false;
            pos += 1;
        } else if (mod == 2) {
            if (pos + 4 > maxLength) return false;
            pos += 4;
        }
    } else if (mod == 0 && rm == 5) {
        if (pos + 4 > maxLength) {
            return false;
        }
        if (is64Bit) {
            out.ripDispOffset = static_cast<int>(pos);
        }
        pos += 4;
    } else if (mod == 1) {
        if (pos + 1 > maxLength) return false;
        pos += 1;
    } else if (mod == 2) {
        if (pos + 4 > maxLength) return false;
        pos += 4;
    }

    return pos <= maxLength;
}

bool DecodeInstruction(const uint8_t* code, size_t maxLength, DecodedInstruction& out) {
    out = DecodedInstruction{};
    size_t pos = 0;
    bool operandSizeOverride = false;
    bool addressSizeOverride = false;
    bool rexW = false;
#if defined(_WIN64)
    constexpr bool is64Bit = true;
#else
    constexpr bool is64Bit = false;
#endif

    // 前缀
    for (;;) {
        if (pos >= maxLength) {
            return false;
        }
        const uint8_t byte = code[pos];
        if (byte == 0x66) {
            operandSizeOverride = true;
            ++pos;
            continue;
        }
        if (byte == 0x67) {
            addressSizeOverride = true;
            ++pos;
            continue;
        }
        if (byte == 0xF0 || byte == 0xF2 || byte == 0xF3 ||
            byte == 0x2E || byte == 0x36 || byte == 0x3E ||
            byte == 0x26 || byte == 0x64 || byte == 0x65) {
            ++pos;
            continue;
        }
#if defined(_WIN64)
        if ((byte & 0xF0) == 0x40) {
            rexW = (byte & 0x08) != 0;
            ++pos;
            continue;
        }
#endif
        break;
    }

    if (pos >= maxLength) {
        return false;
    }
    const uint8_t opcode = code[pos++];

    auto hasBytes = [&](size_t count) -> bool {
        return pos + count <= maxLength;
    };
    auto skipImmediate = [&](size_t count) -> bool {
        if (!hasBytes(count)) return false;
        pos += count;
        return true;
    };
    auto parseModRm = [&]() -> bool {
        return ParseModRm(code, maxLength, pos, addressSizeOverride, is64Bit, out);
    };
    auto parseRel32 = [&]() -> bool {
        out.relDispOffset = static_cast<int>(pos);
        return skipImmediate(4);
    };
    auto parseRel8 = [&]() -> bool {
        out.hasRel8 = true;
        return skipImmediate(1);
    };

    if (opcode == 0x0F) {
        if (!hasBytes(1)) {
            return false;
        }
        const uint8_t opcode2 = code[pos++];

        if (opcode2 == 0x38) {
            if (!hasBytes(1)) return false;
            ++pos;
            if (!parseModRm()) return false;
        } else if (opcode2 == 0x3A) {
            if (!hasBytes(1)) return false;
            ++pos;
            if (!parseModRm()) return false;
            if (!skipImmediate(1)) return false;
        } else if (opcode2 >= 0x80 && opcode2 <= 0x8F) {
            if (!parseRel32()) return false;
        } else if (opcode2 == 0x05 || opcode2 == 0x06 || opcode2 == 0x07 ||
                   opcode2 == 0x08 || opcode2 == 0x09 || opcode2 == 0x0B ||
                   opcode2 == 0x30 || opcode2 == 0x31 || opcode2 == 0x32 ||
                   opcode2 == 0x33 || opcode2 == 0x34 || opcode2 == 0x35 ||
                   opcode2 == 0x37 || opcode2 == 0x77 ||
                   opcode2 == 0xA0 || opcode2 == 0xA1 || opcode2 == 0xA2 ||
                   opcode2 == 0xA8 || opcode2 == 0xA9 || opcode2 == 0xAA ||
                   (opcode2 >= 0xC8 && opcode2 <= 0xCF)) {
            // 无操作数
        } else {
            if (!parseModRm()) return false;
            if ((opcode2 >= 0x70 && opcode2 <= 0x73) ||
                (opcode2 >= 0x78 && opcode2 <= 0x79) ||
                opcode2 == 0xC2 || opcode2 == 0xC4 || opcode2 == 0xC5 ||
                opcode2 == 0xC6 || opcode2 == 0xBA ||
                opcode2 == 0xA4 || opcode2 == 0xAC) {
                if (!skipImmediate(1)) return false;
            }
        }

        out.length = pos;
        return true;
    }

    // 0x00 - 0x3F: 算术/逻辑指令
    if (opcode < 0x40) {
        const uint8_t low = opcode & 0x07;
        if (low <= 3) {
            if (!parseModRm()) return false;
        } else if (low == 4) {
            if (!skipImmediate(1)) return false;
        } else if (low == 5) {
            if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        }
        // low 6/7: 无操作数
        out.length = pos;
        return true;
    }

    // x86 下 0x40-0x4F 是 inc/dec
    if (!is64Bit && opcode >= 0x40 && opcode <= 0x4F) {
        out.length = pos;
        return true;
    }

    if (opcode >= 0x50 && opcode <= 0x5F) {
        out.length = pos;
        return true;
    }

    switch (opcode) {
    case 0x60:
    case 0x61:
        out.length = pos;
        return true;
    case 0x62:
    case 0x63:
        if (!parseModRm()) return false;
        break;
    case 0x68:
        if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        break;
    case 0x69:
        if (!parseModRm()) return false;
        if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        break;
    case 0x6A:
        if (!skipImmediate(1)) return false;
        break;
    case 0x6B:
        if (!parseModRm()) return false;
        if (!skipImmediate(1)) return false;
        break;
    case 0x6C:
    case 0x6D:
    case 0x6E:
    case 0x6F:
        out.length = pos;
        return true;
    case 0x80:
        if (!parseModRm()) return false;
        if (!skipImmediate(1)) return false;
        break;
    case 0x81:
        if (!parseModRm()) return false;
        if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        break;
    case 0x82:
    case 0x83:
        if (!parseModRm()) return false;
        if (!skipImmediate(1)) return false;
        break;
    case 0x84:
    case 0x85:
    case 0x86:
    case 0x87:
    case 0x88:
    case 0x89:
    case 0x8A:
    case 0x8B:
    case 0x8C:
    case 0x8D:
    case 0x8E:
    case 0x8F:
        if (!parseModRm()) return false;
        break;
    case 0x90:
    case 0x91:
    case 0x92:
    case 0x93:
    case 0x94:
    case 0x95:
    case 0x96:
    case 0x97:
    case 0x98:
    case 0x99:
    case 0x9A:
    case 0x9B:
    case 0x9C:
    case 0x9D:
    case 0x9E:
    case 0x9F:
        if (opcode == 0x9A) {
            if (!skipImmediate(operandSizeOverride ? 4 : 6)) return false;
        }
        out.length = pos;
        return true;
    case 0xA0:
    case 0xA1:
    case 0xA2:
    case 0xA3: {
        size_t addressBytes = 4;
        if (is64Bit) {
            addressBytes = addressSizeOverride ? 4 : 8;
        } else if (addressSizeOverride) {
            addressBytes = 2;
        }
        if (!skipImmediate(addressBytes)) return false;
        break;
    }
    case 0xA4:
    case 0xA5:
    case 0xA6:
    case 0xA7:
        out.length = pos;
        return true;
    case 0xA8:
        if (!skipImmediate(1)) return false;
        break;
    case 0xA9:
        if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        break;
    case 0xAA:
    case 0xAB:
    case 0xAC:
    case 0xAD:
    case 0xAE:
    case 0xAF:
        out.length = pos;
        return true;
    case 0xB0:
    case 0xB1:
    case 0xB2:
    case 0xB3:
    case 0xB4:
    case 0xB5:
    case 0xB6:
    case 0xB7:
        if (!skipImmediate(1)) return false;
        break;
    case 0xB8:
    case 0xB9:
    case 0xBA:
    case 0xBB:
    case 0xBC:
    case 0xBD:
    case 0xBE:
    case 0xBF: {
        size_t immediateBytes = operandSizeOverride ? 2 : 4;
        if (is64Bit && rexW) {
            immediateBytes = 8;
        }
        if (!skipImmediate(immediateBytes)) return false;
        break;
    }
    case 0xC0:
    case 0xC1:
        if (!parseModRm()) return false;
        if (!skipImmediate(1)) return false;
        break;
    case 0xC2:
        if (!skipImmediate(2)) return false;
        break;
    case 0xC3:
        out.length = pos;
        return true;
    case 0xC4:
    case 0xC5:
        if (is64Bit) {
            return false; // VEX 指令, 不太可能出现在 API 开头
        }
        if (!parseModRm()) return false;
        break;
    case 0xC6:
        if (!parseModRm()) return false;
        if (!skipImmediate(1)) return false;
        break;
    case 0xC7:
        if (!parseModRm()) return false;
        if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        break;
    case 0xC8:
        if (!skipImmediate(3)) return false;
        break;
    case 0xC9:
        out.length = pos;
        return true;
    case 0xCA:
        if (!skipImmediate(2)) return false;
        break;
    case 0xCB:
    case 0xCC:
    case 0xCE:
    case 0xCF:
        out.length = pos;
        return true;
    case 0xCD:
        if (!skipImmediate(1)) return false;
        break;
    case 0xD0:
    case 0xD1:
    case 0xD2:
    case 0xD3:
        if (!parseModRm()) return false;
        break;
    case 0xD4:
    case 0xD5:
        if (!skipImmediate(1)) return false;
        break;
    case 0xD6:
    case 0xD7:
        out.length = pos;
        return true;
    case 0xD8:
    case 0xD9:
    case 0xDA:
    case 0xDB:
    case 0xDC:
    case 0xDD:
    case 0xDE:
    case 0xDF:
        if (!parseModRm()) return false;
        break;
    case 0xE0:
    case 0xE1:
    case 0xE2:
    case 0xE3:
        if (!parseRel8()) return false;
        break;
    case 0xE4:
    case 0xE5:
    case 0xE6:
    case 0xE7:
        if (!skipImmediate(1)) return false;
        break;
    case 0xE8:
    case 0xE9:
        if (operandSizeOverride && !is64Bit) {
            out.relDispOffset = static_cast<int>(pos);
            if (!skipImmediate(2)) return false;
        } else {
            if (!parseRel32()) return false;
        }
        break;
    case 0xEA:
        if (!skipImmediate(operandSizeOverride ? 4 : 6)) return false;
        break;
    case 0xEB:
        if (!parseRel8()) return false;
        break;
    case 0xEC:
    case 0xED:
    case 0xEE:
    case 0xEF:
    case 0xF1:
    case 0xF4:
    case 0xF5:
    case 0xF8:
    case 0xF9:
    case 0xFA:
    case 0xFB:
    case 0xFC:
    case 0xFD:
        out.length = pos;
        return true;
    case 0xF6: {
        if (!hasBytes(1)) return false;
        const uint8_t reg = (code[pos] >> 3) & 7;
        if (!parseModRm()) return false;
        if (reg == 0 || reg == 1) {
            if (!skipImmediate(1)) return false;
        }
        break;
    }
    case 0xF7: {
        if (!hasBytes(1)) return false;
        const uint8_t reg = (code[pos] >> 3) & 7;
        if (!parseModRm()) return false;
        if (reg == 0 || reg == 1) {
            if (!skipImmediate(operandSizeOverride ? 2 : 4)) return false;
        }
        break;
    }
    case 0xFE:
    case 0xFF:
        if (!parseModRm()) return false;
        break;
    default:
        return false;
    }

    out.length = pos;
    return true;
}

// 在 target 附近 (±2GB) 分配可执行内存, 以便 RIP 相对/rel32 修正不溢出
void* AllocateNear(const void* target, size_t size) {
    SYSTEM_INFO systemInfo;
    GetSystemInfo(&systemInfo);
    const uintptr_t granularity = systemInfo.dwAllocationGranularity;
    const uintptr_t minAddress = reinterpret_cast<uintptr_t>(systemInfo.lpMinimumApplicationAddress);
    const uintptr_t maxAddress = reinterpret_cast<uintptr_t>(systemInfo.lpMaximumApplicationAddress);
    const uintptr_t base = reinterpret_cast<uintptr_t>(target) & ~(granularity - 1);

    constexpr uintptr_t kMaxDistance = 0x7FFF0000;
    uintptr_t low = base > kMaxDistance ? base - kMaxDistance : minAddress;
    if (low < minAddress) {
        low = minAddress;
    }
    uintptr_t high = base + kMaxDistance;
    if (high > maxAddress) {
        high = maxAddress;
    }

    uintptr_t probe = low;
    while (probe < high) {
        MEMORY_BASIC_INFORMATION mbi;
        if (VirtualQuery(reinterpret_cast<LPCVOID>(probe), &mbi, sizeof(mbi)) == 0) {
            break;
        }
        const uintptr_t regionStart = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        const uintptr_t regionEnd = regionStart + mbi.RegionSize;

        if (mbi.State == MEM_FREE) {
            uintptr_t candidate = regionStart < low ? low : regionStart;
            candidate = (candidate + granularity - 1) & ~(granularity - 1);
            if (candidate + size <= regionEnd && candidate + size <= high) {
                void* memory = VirtualAlloc(
                    reinterpret_cast<LPVOID>(candidate),
                    size,
                    MEM_COMMIT | MEM_RESERVE,
                    PAGE_EXECUTE_READWRITE);
                if (memory != nullptr) {
                    return memory;
                }
            }
        }

        if (regionEnd <= probe) {
            break;
        }
        probe = regionEnd;
    }

    return nullptr;
}

bool AdjustRelativeDisplacement(
    const uint8_t* oldInstruction,
    uint8_t* newInstruction,
    size_t instructionLength,
    int displacementOffset) {
    int32_t oldDisplacement = 0;
    memcpy(&oldDisplacement, oldInstruction + displacementOffset, sizeof(oldDisplacement));

    const int64_t oldNext = reinterpret_cast<int64_t>(oldInstruction) + static_cast<int64_t>(instructionLength);
    const int64_t newNext = reinterpret_cast<int64_t>(newInstruction) + static_cast<int64_t>(instructionLength);
    const int64_t newDisplacement = static_cast<int64_t>(oldDisplacement) + oldNext - newNext;
    if (newDisplacement < INT32_MIN || newDisplacement > INT32_MAX) {
        return false;
    }

    const int32_t value = static_cast<int32_t>(newDisplacement);
    memcpy(newInstruction + displacementOffset, &value, sizeof(value));
    return true;
}

bool CopyFunctionPrologue(
    const uint8_t* source,
    uint8_t* trampoline,
    size_t minimumBytes,
    size_t& copiedBytes) {
    copiedBytes = 0;
    while (copiedBytes < minimumBytes) {
        DecodedInstruction instruction;
        if (!DecodeInstruction(source + copiedBytes, 32, instruction)) {
            return false;
        }
        if (instruction.hasRel8 || instruction.length == 0) {
            return false;
        }

        memcpy(trampoline + copiedBytes, source + copiedBytes, instruction.length);

        if (instruction.ripDispOffset >= 0 &&
            !AdjustRelativeDisplacement(
                source + copiedBytes,
                trampoline + copiedBytes,
                instruction.length,
                instruction.ripDispOffset)) {
            return false;
        }
        if (instruction.relDispOffset >= 0 &&
            !AdjustRelativeDisplacement(
                source + copiedBytes,
                trampoline + copiedBytes,
                instruction.length,
                instruction.relDispOffset)) {
            return false;
        }

        copiedBytes += instruction.length;
    }
    return true;
}

void FlushWritableCode(void* address, size_t size) {
    DWORD oldProtection = 0;
    if (VirtualProtect(address, size, PAGE_EXECUTE_READ, &oldProtection)) {
        FlushInstructionCache(GetCurrentProcess(), address, size);
    }
}

#if defined(_WIN64)
bool InstallInlineHook(uint8_t* target, void* hook, void** originalTrampoline) {
    // 12 字节: mov rax, imm64; jmp rax
    constexpr size_t kPatchSize = 12;
    constexpr size_t kTrampolineSize = 256;

    uint8_t* trampoline = static_cast<uint8_t*>(AllocateNear(target, kTrampolineSize));
    if (trampoline == nullptr) {
        return false;
    }

    size_t copiedBytes = 0;
    if (!CopyFunctionPrologue(target, trampoline, kPatchSize, copiedBytes)) {
        VirtualFree(trampoline, 0, MEM_RELEASE);
        return false;
    }

    // trampoline 末尾: jmp qword ptr [rip+0]; dq target+copiedBytes
    uintptr_t returnAddress = reinterpret_cast<uintptr_t>(target + copiedBytes);
    uint8_t* jumpBack = trampoline + copiedBytes;
    jumpBack[0] = 0xFF;
    jumpBack[1] = 0x25;
    jumpBack[2] = 0x00;
    jumpBack[3] = 0x00;
    jumpBack[4] = 0x00;
    jumpBack[5] = 0x00;
    memcpy(jumpBack + 6, &returnAddress, sizeof(returnAddress));

    FlushWritableCode(trampoline, kTrampolineSize);

    // 写入目标函数跳转
    uint8_t patch[kPatchSize];
    patch[0] = 0x48;
    patch[1] = 0xB8;
    const uintptr_t hookAddress = reinterpret_cast<uintptr_t>(hook);
    memcpy(patch + 2, &hookAddress, sizeof(hookAddress));
    patch[10] = 0xFF;
    patch[11] = 0xE0;

    DWORD oldProtection = 0;
    if (!VirtualProtect(target, 16, PAGE_EXECUTE_READWRITE, &oldProtection)) {
        VirtualFree(trampoline, 0, MEM_RELEASE);
        return false;
    }
    memcpy(target, patch, kPatchSize);
    FlushInstructionCache(GetCurrentProcess(), target, kPatchSize);
    DWORD ignored = 0;
    VirtualProtect(target, 16, oldProtection, &ignored);

    *originalTrampoline = trampoline;
    return true;
}
#else
bool InstallInlineHook(uint8_t* target, void* hook, void** originalTrampoline) {
    // 5 字节: jmp rel32
    constexpr size_t kPatchSize = 5;
    constexpr size_t kTrampolineSize = 256;

    uint8_t* trampoline = static_cast<uint8_t*>(AllocateNear(target, kTrampolineSize));
    if (trampoline == nullptr) {
        return false;
    }

    size_t copiedBytes = 0;
    if (!CopyFunctionPrologue(target, trampoline, kPatchSize, copiedBytes)) {
        VirtualFree(trampoline, 0, MEM_RELEASE);
        return false;
    }

    // 末尾绝对跳转: push imm32; ret
    uintptr_t returnAddress = reinterpret_cast<uintptr_t>(target + copiedBytes);
    uint8_t* jumpBack = trampoline + copiedBytes;
    jumpBack[0] = 0x68;
    const uint32_t return32 = static_cast<uint32_t>(returnAddress);
    memcpy(jumpBack + 1, &return32, sizeof(return32));
    jumpBack[5] = 0xC3;

    FlushWritableCode(trampoline, kTrampolineSize);

    // 目标位置到 hook 的距离, 超出 rel32 范围时通过附近的 relay 跳转
    intptr_t hookDelta = reinterpret_cast<intptr_t>(hook) - reinterpret_cast<intptr_t>(target + 5);
    uint8_t* jumpTarget = static_cast<uint8_t*>(hook);
    void* relayMemory = nullptr;
    if (hookDelta < INT32_MIN || hookDelta > INT32_MAX) {
        relayMemory = AllocateNear(target, 64);
        if (relayMemory == nullptr) {
            VirtualFree(trampoline, 0, MEM_RELEASE);
            return false;
        }
        uint8_t* relay = static_cast<uint8_t*>(relayMemory);
        relay[0] = 0x68;
        const uint32_t hook32 = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(hook));
        memcpy(relay + 1, &hook32, sizeof(hook32));
        relay[5] = 0xC3;
        FlushWritableCode(relay, 64);
        jumpTarget = relay;
        hookDelta = reinterpret_cast<intptr_t>(jumpTarget) - reinterpret_cast<intptr_t>(target + 5);
    }

    uint8_t patch[kPatchSize];
    patch[0] = 0xE9;
    const int32_t relative = static_cast<int32_t>(hookDelta);
    memcpy(patch + 1, &relative, sizeof(relative));

    DWORD oldProtection = 0;
    if (!VirtualProtect(target, 8, PAGE_EXECUTE_READWRITE, &oldProtection)) {
        VirtualFree(trampoline, 0, MEM_RELEASE);
        if (relayMemory != nullptr) {
            VirtualFree(relayMemory, 0, MEM_RELEASE);
        }
        return false;
    }
    memcpy(target, patch, kPatchSize);
    FlushInstructionCache(GetCurrentProcess(), target, kPatchSize);
    DWORD ignored = 0;
    VirtualProtect(target, 8, oldProtection, &ignored);

    *originalTrampoline = trampoline;
    return true;
}
#endif

BOOL WINAPI HookCreateProcessW(
    LPCWSTR lpApplicationName,
    LPWSTR lpCommandLine,
    LPSECURITY_ATTRIBUTES lpProcessAttributes,
    LPSECURITY_ATTRIBUTES lpThreadAttributes,
    BOOL bInheritHandles,
    DWORD dwCreationFlags,
    LPVOID lpEnvironment,
    LPCWSTR lpCurrentDirectory,
    LPSTARTUPINFOW lpStartupInfo,
    LPPROCESS_INFORMATION lpProcessInformation) {
    if (g_originalCreateProcessW == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }

    bool hasCommandLine = false;
    std::wstring commandLine;
    if (lpCommandLine != nullptr) {
        commandLine = lpCommandLine;
        hasCommandLine = true;
    } else if (lpApplicationName != nullptr) {
        commandLine = lpApplicationName;
        hasCommandLine = true;
    }

    if (!hasCommandLine) {
        return g_originalCreateProcessW(
            lpApplicationName,
            lpCommandLine,
            lpProcessAttributes,
            lpThreadAttributes,
            bInheritHandles,
            dwCreationFlags,
            lpEnvironment,
            lpCurrentDirectory,
            lpStartupInfo,
            lpProcessInformation);
    }

    const CommandLineRegionInfo info = AnalyzeCommandLine(commandLine);
    if (!info.found) {
        // 没有区服参数时不询问, 直接传递原命令行
        return g_originalCreateProcessW(
            lpApplicationName,
            lpCommandLine,
            lpProcessAttributes,
            lpThreadAttributes,
            bInheritHandles,
            dwCreationFlags,
            lpEnvironment,
            lpCurrentDirectory,
            lpStartupInfo,
            lpProcessInformation);
    }

    const int selectedIndex = ShowRegionDialog(g_instance, info.defaultIndex);

    if (selectedIndex < 0) {
        // 取消: 不改变原始命令行
        return g_originalCreateProcessW(
            lpApplicationName,
            lpCommandLine,
            lpProcessAttributes,
            lpThreadAttributes,
            bInheritHandles,
            dwCreationFlags,
            lpEnvironment,
            lpCurrentDirectory,
            lpStartupInfo,
            lpProcessInformation);
    }

    const std::wstring modified = ReplaceRegionValue(commandLine, info, selectedIndex);
    std::vector<wchar_t> buffer(modified.begin(), modified.end());
    buffer.push_back(L'\0');

    return g_originalCreateProcessW(
        lpApplicationName,
        buffer.data(),
        lpProcessAttributes,
        lpThreadAttributes,
        bInheritHandles,
        dwCreationFlags,
        lpEnvironment,
        lpCurrentDirectory,
        lpStartupInfo,
        lpProcessInformation);
}

} // namespace

bool InstallCreateProcessHook(HINSTANCE instance) {
    g_instance = instance;
    if (g_originalCreateProcessW != nullptr) {
        return true;
    }

    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (kernel32 == nullptr) {
        return false;
    }
    FARPROC target = GetProcAddress(kernel32, "CreateProcessW");
    if (target == nullptr) {
        return false;
    }

    void* trampoline = nullptr;
    if (!InstallInlineHook(
            reinterpret_cast<uint8_t*>(target),
            reinterpret_cast<void*>(&HookCreateProcessW),
            &trampoline)) {
        return false;
    }

    g_originalCreateProcessW = reinterpret_cast<CreateProcessWFn>(trampoline);
    return true;
}

} // namespace region_switcher
