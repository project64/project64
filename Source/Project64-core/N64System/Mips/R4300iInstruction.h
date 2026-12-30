#pragma once
#include "R4300iOpCodes.h"
#include <Project64-core/N64System/N64Types.h>
#include <string>

#pragma warning(push)
#pragma warning(disable : 4201) // warning C4201: nonstandard extension used : nameless struct/union

class R4300iInstruction
{
public:
    enum class GPRReadCount
    {
        NoRegisters,
        OneRegister,
        TwoRegisters,
    };

    R4300iInstruction();
    R4300iInstruction(uint64_t Address, uint32_t Instruction);

    void Reset(uint64_t Address, uint32_t Instruction);

    const uint64_t & Address() const;
    const uint32_t & Address32() const;
    std::string Name() const;
    std::string Param() const;
    std::string NameAndParam() const;

    bool HasDelaySlot(void) const;
    bool DelaySlotEffectsCompare(uint32_t DelayInstruction) const;
    GPRReadCount GPRReadRegisters(uint32_t & Reg1, uint32_t & Reg2) const;
    bool GPRWriteRegister(uint32_t & Reg) const;
    bool ReadsGPR(uint32_t Reg) const;
    bool WritesGPR(uint32_t Reg) const;
    bool ReadsHI() const;
    bool ReadsLO() const;
    bool WritesHI() const;
    bool WritesLO() const;
    bool IsStaticJump() const;
    bool IsJump() const;
    bool IsJAL() const;
    bool IsBranch() const;
    bool IsNOP() const;
    bool IsLoadStore() const;
    bool IsLoad() const;
    bool IsStore() const;
    bool IsStackAlloc() const;
    bool IsStackFree() const;
    uint32_t LoadStoreAddress(const MIPS_DWORD * GPR) const;
    int NumBytesToLoad() const;
    int NumBytesToStore() const;
    uint32_t CycleCount() const;

    union
    {
        uint32_t Value;

        struct
        {
            unsigned offset : 16;
            unsigned rt : 5;
            unsigned rs : 5;
            unsigned op : 6;
        };

        struct
        {
            unsigned immediate : 16;
            unsigned : 5;
            unsigned base : 5;
            unsigned : 6;
        };

        struct
        {
            signed signedOffset : 16;
        };

        struct
        {
            signed signedImmediate : 16;
        };

        struct
        {
            unsigned target : 26;
            unsigned : 6;
        };

        struct
        {
            unsigned funct : 6;
            unsigned sa : 5;
            unsigned rd : 5;
            unsigned : 5;
            unsigned : 5;
            unsigned : 6;
        };

        struct
        {
            unsigned : 6;
            unsigned fd : 5;
            unsigned fs : 5;
            unsigned ft : 5;
            unsigned fmt : 5;
            unsigned : 6;
        };

        struct
        {
            unsigned : 6;
            unsigned code : 20;
            unsigned : 6;
        };
    };

private:
    static const char * FPR_Type(uint32_t COP1OpCode);
    static bool IsShiftByImmediate(uint32_t Funct);
    static bool IsShiftByRegister(uint32_t Funct);
    static bool IsTrapByRegister(uint32_t Funct);
    static bool IsTrapByImmediate(uint32_t Rt);
    static bool IsRegImmBranch(uint32_t Rt);
    static uint32_t SpecialCycleCount(uint32_t Funct);
    static uint32_t FloatCycleCount(bool Double, uint32_t Funct);
    bool IsStackShift() const;

    void DecodeName(std::string & Name, std::string & Param) const;
    void DecodeSpecialName(std::string & Name, std::string & Param) const;
    void DecodeRegImmName(std::string & Name, std::string & Param) const;
    void DecodeCop1Name(std::string & Name, std::string & Param) const;
    void DecodeCop2Name(std::string & Name, std::string & Param) const;

    union
    {
        uint64_t m_Address;
        uint32_t m_Address32[2];
    };
};

#pragma warning(pop)
