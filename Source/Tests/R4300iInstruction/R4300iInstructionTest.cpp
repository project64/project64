#include <Project64-core/N64System/Mips/R4300iInstruction.h>
#include <Project64-core/N64System/Mips/R4300iRegisterName.h>
#include <stdint.h>
#include <stdio.h>
#include <string>

enum TestGpr : uint32_t
{
    R0 = 0,
    V0 = 2,
    A0 = 4,
    T0 = 8,
    SP = 29,
    RA = 31,
};

enum TestFlags : uint32_t
{
    NoFlags = 0,
    DelaySlot = 1 << 0,
    ReadsHi = 1 << 1,
    ReadsLo = 1 << 2,
    WritesHi = 1 << 3,
    WritesLo = 1 << 4,
};

enum TestUnusedCopLoadStore : uint32_t
{
    LWC2 = 50,
    LWC3 = 51,
    LDC2 = 54,
    SWC2 = 58,
    SWC3 = 59,
};

const uint32_t NoGprs = 0;
const uint64_t TestAddress = 0xFFFFFFFF80001000ULL;
const uint32_t BranchForward = 4;
const uint32_t BranchBack = 0xFFFF;
const uint32_t TestStatusReg = 12;
const uint32_t TestFcsrReg = 31;

constexpr uint32_t Gpr(uint32_t Reg)
{
    return 1u << Reg;
}

constexpr uint32_t IType(uint32_t Op, uint32_t Rs, uint32_t Rt, uint32_t Immediate)
{
    return Op << 26 | Rs << 21 | Rt << 16 | (Immediate & 0xFFFF);
}

constexpr uint32_t JType(uint32_t Op, uint32_t Target)
{
    return Op << 26 | (Target & 0x3FFFFFF);
}

constexpr uint32_t Special(uint32_t Rs, uint32_t Rt, uint32_t Rd, uint32_t Sa, uint32_t Funct)
{
    return Rs << 21 | Rt << 16 | Rd << 11 | Sa << 6 | Funct;
}

constexpr uint32_t RegImm(uint32_t Rs, uint32_t Op, uint32_t Offset)
{
    return IType(R4300i_REGIMM, Rs, Op, Offset);
}

constexpr uint32_t Cop(uint32_t Op, uint32_t Fmt, uint32_t Ft, uint32_t Fs, uint32_t Fd, uint32_t Funct)
{
    return Op << 26 | Fmt << 21 | Ft << 16 | Fs << 11 | Fd << 6 | Funct;
}

constexpr uint32_t Cop0Function(uint32_t Funct)
{
    return Cop(R4300i_CP0, 0x10, 0, 0, 0, Funct);
}

constexpr uint32_t Fpu(uint32_t Fmt, uint32_t Funct)
{
    return Cop(R4300i_CP1, Fmt, 6, 4, 2, Funct);
}

struct InstructionCase
{
    uint32_t Word;
    const char * Name;
    const char * Param;
    uint32_t Reads;
    uint32_t Writes;
    uint32_t Flags;
};

const InstructionCase InstructionCases[] = {
    {JType(R4300i_J, 0x400), "J", "0x80001000", NoGprs, NoGprs, DelaySlot},
    {JType(R4300i_JAL, 0x400), "JAL", "0x80001000", NoGprs, Gpr(RA), DelaySlot},
    {IType(R4300i_BEQ, A0, V0, BranchForward), "BEQ", "A0, V0, 0x80001014", Gpr(A0) | Gpr(V0), NoGprs, DelaySlot},
    {IType(R4300i_BEQ, A0, V0, BranchBack), "BEQ", "A0, V0, 0x80001000", Gpr(A0) | Gpr(V0), NoGprs, DelaySlot},
    {IType(R4300i_BEQ, A0, R0, BranchForward), "BEQZ", "A0, 0x80001014", Gpr(A0) | Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BEQ, R0, R0, BranchForward), "B", "0x80001014", Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BNE, A0, V0, BranchForward), "BNE", "A0, V0, 0x80001014", Gpr(A0) | Gpr(V0), NoGprs, DelaySlot},
    {IType(R4300i_BNE, A0, R0, BranchForward), "BNEZ", "A0, 0x80001014", Gpr(A0) | Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BLEZ, A0, R0, BranchForward), "BLEZ", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {IType(R4300i_BGTZ, A0, R0, BranchForward), "BGTZ", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {IType(R4300i_ADDI, A0, V0, 0x10), "ADDI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_ADDIU, A0, V0, 0x10), "ADDIU", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_ADDIU, SP, SP, 0xFFE8), "ADDIU", "SP, SP, -0x18", Gpr(SP), Gpr(SP), NoFlags},
    {IType(R4300i_SLTI, A0, V0, 0x10), "SLTI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_SLTIU, A0, V0, 0x10), "SLTIU", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_ANDI, A0, V0, 0x10), "ANDI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_ORI, A0, V0, 0x10), "ORI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_XORI, A0, V0, 0x10), "XORI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LUI, R0, V0, 0x1234), "LUI", "V0, 0x1234", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP0, R4300i_COP0_MF, V0, TestStatusReg, 0, 0), "MFC0", "V0, Status", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP0, R4300i_COP0_DMF, V0, TestStatusReg, 0, 0), "DMFC0", "V0, Status", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP0, R4300i_COP0_MT, V0, TestStatusReg, 0, 0), "MTC0", "V0, Status", Gpr(V0), NoGprs, NoFlags},
    {Cop(R4300i_CP0, R4300i_COP0_DMT, V0, TestStatusReg, 0, 0), "DMTC0", "V0, Status", Gpr(V0), NoGprs, NoFlags},
    {Cop0Function(R4300i_COP0_CO_TLBR), "TLBR", "", NoGprs, NoGprs, NoFlags},
    {Cop0Function(R4300i_COP0_CO_TLBWI), "TLBWI", "", NoGprs, NoGprs, NoFlags},
    {Cop0Function(R4300i_COP0_CO_TLBWR), "TLBWR", "", NoGprs, NoGprs, NoFlags},
    {Cop0Function(R4300i_COP0_CO_TLBP), "TLBP", "", NoGprs, NoGprs, NoFlags},
    {Cop0Function(R4300i_COP0_CO_ERET), "ERET", "", NoGprs, NoGprs, NoFlags},
    {Cop0Function(0x3F), "UNKNOWN", "0x4200003F", NoGprs, NoGprs, NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_MF, V0, 4, 0, 0), "MFC1", "V0, F4", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_DMF, V0, 4, 0, 0), "DMFC1", "V0, F4", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_CF, V0, TestFcsrReg, 0, 0), "CFC1", "V0, FCSR", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_MT, V0, 4, 0, 0), "MTC1", "V0, F4", Gpr(V0), NoGprs, NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_DMT, V0, 4, 0, 0), "DMTC1", "V0, F4", Gpr(V0), NoGprs, NoFlags},
    {Cop(R4300i_CP1, R4300i_COP1_CT, V0, TestFcsrReg, 0, 0), "CTC1", "V0, FCSR", Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCF, BranchForward), "BC1F", "0x80001014", NoGprs, NoGprs, DelaySlot},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCT, BranchForward), "BC1T", "0x80001014", NoGprs, NoGprs, DelaySlot},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCFL, BranchForward), "BC1FL", "0x80001014", NoGprs, NoGprs, DelaySlot},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCTL, BranchForward), "BC1TL", "0x80001014", NoGprs, NoGprs, DelaySlot},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_ADD), "ADD.S", "F2, F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_ADD), "ADD.D", "F2, F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_SUB), "SUB.S", "F2, F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_MUL), "MUL.S", "F2, F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_DIV), "DIV.D", "F2, F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_SQRT), "SQRT.S", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_ABS), "ABS.D", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_MOV), "MOV.S", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_NEG), "NEG.D", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_ROUND_L), "ROUND.L.D", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_TRUNC_W), "TRUNC.W.S", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_CEIL_W), "CEIL.W.D", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_FLOOR_L), "FLOOR.L.S", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_CVT_S), "CVT.S.W", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_L, R4300i_COP1_FUNCT_CVT_D), "CVT.D.L", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_CVT_W), "CVT.W.D", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_CVT_L), "CVT.L.S", "F2, F4", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_C_EQ), "C.EQ.S", "F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_C_LT), "C.LT.D", "F4, F6", NoGprs, NoGprs, NoFlags},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_C_NGT), "C.NGT.S", "F4, F6", NoGprs, NoGprs, NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_MF, V0, 3, 0, 0), "MFC2", "V0, R3", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_DMF, V0, 3, 0, 0), "DMFC2", "V0, R3", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_CF, V0, 3, 0, 0), "CFC2", "V0, R3", NoGprs, Gpr(V0), NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_MT, V0, 3, 0, 0), "MTC2", "V0, R3", Gpr(V0), NoGprs, NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_DMT, V0, 3, 0, 0), "DMTC2", "V0, R3", Gpr(V0), NoGprs, NoFlags},
    {Cop(R4300i_CP2, R4300i_COP2_CT, V0, 3, 0, 0), "CTC2", "V0, R3", Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_CP3, R0, R0, 0), "Reserved(CP3)", "", NoGprs, NoGprs, NoFlags},
    {IType(R4300i_BEQL, A0, V0, BranchForward), "BEQL", "A0, V0, 0x80001014", Gpr(A0) | Gpr(V0), NoGprs, DelaySlot},
    {IType(R4300i_BEQL, A0, R0, BranchForward), "BEQZL", "A0, 0x80001014", Gpr(A0) | Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BEQL, R0, R0, BranchForward), "B", "0x80001014", Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BNEL, A0, V0, BranchForward), "BNEL", "A0, V0, 0x80001014", Gpr(A0) | Gpr(V0), NoGprs, DelaySlot},
    {IType(R4300i_BNEL, A0, R0, BranchForward), "BNEZL", "A0, 0x80001014", Gpr(A0) | Gpr(R0), NoGprs, DelaySlot},
    {IType(R4300i_BLEZL, A0, R0, BranchForward), "BLEZL", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {IType(R4300i_BGTZL, A0, R0, BranchForward), "BGTZL", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {IType(R4300i_DADDI, A0, V0, 0x10), "DADDI", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_DADDIU, A0, V0, 0x10), "DADDIU", "V0, A0, 0x0010", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LDL, A0, V0, 0x10), "LDL", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(R4300i_LDR, A0, V0, 0x10), "LDR", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(28, R0, R0, 0), "UNKNOWN", "0x70000000", NoGprs, NoGprs, NoFlags},
    {IType(R4300i_RESERVED31, R0, R0, 0), "Reserved(31)", "", NoGprs, NoGprs, NoFlags},
    {IType(R4300i_LB, A0, V0, 0x10), "LB", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LH, A0, V0, 0x10), "LH", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LWL, A0, V0, 0x10), "LWL", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(R4300i_LW, A0, V0, 0x10), "LW", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LBU, A0, V0, 0x10), "LBU", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LHU, A0, V0, 0x10), "LHU", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LWR, A0, V0, 0x10), "LWR", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(R4300i_LWU, A0, V0, 0x10), "LWU", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_SB, A0, V0, 0x10), "SB", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SH, A0, V0, 0x10), "SH", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SWL, A0, V0, 0x10), "SWL", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SW, A0, V0, 0x10), "SW", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SDL, A0, V0, 0x10), "SDL", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SDR, A0, V0, 0x10), "SDR", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_SWR, A0, V0, 0x10), "SWR", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(R4300i_CACHE, A0, 25, 0x10), "CACHE", "25, 0x0010 (A0)", Gpr(A0), NoGprs, NoFlags},
    {IType(R4300i_LL, A0, V0, 0x10), "LL", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LWC1, A0, 4, 0x10), "LWC1", "F4, 0x0010 (A0)", Gpr(A0), NoGprs, NoFlags},
    {IType(R4300i_LLD, A0, V0, 0x10), "LLD", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_LDC1, A0, 4, 0x10), "LDC1", "F4, 0x0010 (A0)", Gpr(A0), NoGprs, NoFlags},
    {IType(R4300i_LD, A0, V0, 0x10), "LD", "V0, 0x0010 (A0)", Gpr(A0), Gpr(V0), NoFlags},
    {IType(R4300i_SC, A0, V0, 0x10), "SC", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(R4300i_SWC1, A0, 4, 0x10), "SWC1", "F4, 0x0010 (A0)", Gpr(A0), NoGprs, NoFlags},
    {IType(R4300i_SCD, A0, V0, 0x10), "SCD", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), Gpr(V0), NoFlags},
    {IType(R4300i_SDC1, A0, 4, 0x10), "SDC1", "F4, 0x0010 (A0)", Gpr(A0), NoGprs, NoFlags},
    {IType(R4300i_SD, A0, V0, 0x10), "SD", "V0, 0x0010 (A0)", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {IType(LWC2, A0, V0, 0x10), "UNKNOWN", "0xC8820010", NoGprs, NoGprs, NoFlags},
    {IType(LWC3, A0, V0, 0x10), "UNKNOWN", "0xCC820010", NoGprs, NoGprs, NoFlags},
    {IType(LDC2, A0, V0, 0x10), "UNKNOWN", "0xD8820010", NoGprs, NoGprs, NoFlags},
    {IType(SWC2, A0, V0, 0x10), "UNKNOWN", "0xE8820010", NoGprs, NoGprs, NoFlags},
    {IType(SWC3, A0, V0, 0x10), "UNKNOWN", "0xEC820010", NoGprs, NoGprs, NoFlags},
    {IType(R4300i_SDC2, A0, V0, 0x10), "UNKNOWN", "0xF8820010", NoGprs, NoGprs, NoFlags},

    {Special(R0, R0, R0, 0, R4300i_SPECIAL_SLL), "NOP", "", Gpr(R0), Gpr(R0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_SLL), "SLL", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_SRL), "SRL", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_SRA), "SRA", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SLLV), "SLLV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SRLV), "SRLV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SRAV), "SRAV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, R0, R0, 0, R4300i_SPECIAL_JR), "JR", "A0", Gpr(A0), NoGprs, DelaySlot},
    {Special(A0, R0, T0, 0, R4300i_SPECIAL_JALR), "JALR", "T0, A0", Gpr(A0), Gpr(T0), DelaySlot},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_SYSCALL), "SYSCALL", "0x00000", NoGprs, NoGprs, NoFlags},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_BREAK), "BREAK", "0x00000", NoGprs, NoGprs, NoFlags},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_SYNC), "SYNC", "", NoGprs, NoGprs, NoFlags},
    {Special(R0, R0, T0, 0, R4300i_SPECIAL_MFHI), "MFHI", "T0", NoGprs, Gpr(T0), ReadsHi},
    {Special(A0, R0, R0, 0, R4300i_SPECIAL_MTHI), "MTHI", "A0", Gpr(A0), NoGprs, WritesHi},
    {Special(R0, R0, T0, 0, R4300i_SPECIAL_MFLO), "MFLO", "T0", NoGprs, Gpr(T0), ReadsLo},
    {Special(A0, R0, R0, 0, R4300i_SPECIAL_MTLO), "MTLO", "A0", Gpr(A0), NoGprs, WritesLo},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DSLLV), "DSLLV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DSRLV), "DSRLV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DSRAV), "DSRAV", "T0, V0, A0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_MULT), "MULT", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_MULTU), "MULTU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DIV), "DIV", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DIVU), "DIVU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DMULT), "DMULT", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DMULTU), "DMULTU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DDIV), "DDIV", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_DDIVU), "DDIVU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, WritesHi | WritesLo},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_ADD), "ADD", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_ADDU), "ADDU", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SUB), "SUB", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SUBU), "SUBU", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_AND), "AND", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_OR), "OR", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_XOR), "XOR", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_NOR), "NOR", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SLT), "SLT", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_SLTU), "SLTU", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DADD), "DADD", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DADDU), "DADDU", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DSUB), "DSUB", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_DSUBU), "DSUBU", "T0, A0, V0", Gpr(A0) | Gpr(V0), Gpr(T0), NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TGE), "TGE", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TGEU), "TGEU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TLT), "TLT", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TLTU), "TLTU", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TEQ), "TEQ", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TNE), "TNE", "A0, V0", Gpr(A0) | Gpr(V0), NoGprs, NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSLL), "DSLL", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSRL), "DSRL", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSRA), "DSRA", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSLL32), "DSLL32", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSRL32), "DSRL32", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, V0, T0, 4, R4300i_SPECIAL_DSRA32), "DSRA32", "T0, V0, 4", Gpr(V0), Gpr(T0), NoFlags},
    {Special(R0, R0, R0, 0, 1), "UNKNOWN", "0x00000001", NoGprs, NoGprs, NoFlags},
    {Special(A0, V0, T0, 0, 10), "UNKNOWN", "0x0082400A", NoGprs, NoGprs, NoFlags},
    {Special(A0, V0, T0, 0, 11), "UNKNOWN", "0x0082400B", NoGprs, NoGprs, NoFlags},
    {Special(A0, V0, T0, 0, 40), "UNKNOWN", "0x00824028", NoGprs, NoGprs, NoFlags},
    {Special(A0, V0, T0, 0, 41), "UNKNOWN", "0x00824029", NoGprs, NoGprs, NoFlags},
    {Special(A0, V0, T0, 0, 53), "UNKNOWN", "0x00824035", NoGprs, NoGprs, NoFlags},

    {RegImm(A0, R4300i_REGIMM_BLTZ, BranchForward), "BLTZ", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BGEZ, BranchForward), "BGEZ", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {RegImm(R0, R4300i_REGIMM_BGEZ, BranchForward), "B", "0x80001014", Gpr(R0), NoGprs, DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BLTZL, BranchForward), "BLTZL", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BGEZL, BranchForward), "BGEZL", "A0, 0x80001014", Gpr(A0), NoGprs, DelaySlot},
    {RegImm(A0, R4300i_REGIMM_TGEI, 0x10), "TGEI", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_TGEIU, 0x10), "TGEIU", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_TLTI, 0x10), "TLTI", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_TLTIU, 0x10), "TLTIU", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_TEQI, 0x10), "TEQI", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_TNEI, 0x10), "TNEI", "A0, 0x0010", Gpr(A0), NoGprs, NoFlags},
    {RegImm(A0, R4300i_REGIMM_BLTZAL, BranchForward), "BLTZAL", "A0, 0x80001014", Gpr(A0), Gpr(RA), DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BGEZAL, BranchForward), "BGEZAL", "A0, 0x80001014", Gpr(A0), Gpr(RA), DelaySlot},
    {RegImm(R0, R4300i_REGIMM_BGEZAL, BranchForward), "BAL", "0x80001014", Gpr(R0), Gpr(RA), DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BLTZALL, BranchForward), "BLTZALL", "A0, 0x80001014", Gpr(A0), Gpr(RA), DelaySlot},
    {RegImm(A0, R4300i_REGIMM_BGEZALL, BranchForward), "BGEZALL", "A0, 0x80001014", Gpr(A0), Gpr(RA), DelaySlot},
    {RegImm(A0, 4, BranchForward), "UNKNOWN", "0x04840004", NoGprs, NoGprs, NoFlags},
    {RegImm(A0, 13, 0x10), "UNKNOWN", "0x048D0010", NoGprs, NoGprs, NoFlags},
};

struct DelaySlotCase
{
    uint32_t Branch;
    uint32_t DelaySlot;
    bool EffectsCompare;
};

const DelaySlotCase DelaySlotCases[] = {
    {IType(R4300i_BEQ, A0, V0, BranchForward), IType(R4300i_ADDIU, V0, V0, 1), true},
    {IType(R4300i_BEQ, A0, V0, BranchForward), IType(R4300i_ADDIU, T0, T0, 1), false},
    {IType(R4300i_BNE, A0, R0, BranchForward), IType(R4300i_LW, SP, A0, 0x10), true},
    {IType(R4300i_BEQ, A0, V0, BranchForward), IType(R4300i_SW, SP, A0, 0x10), false},
    {IType(R4300i_BEQ, A0, V0, BranchForward), IType(R4300i_SC, SP, V0, 0x10), true},
    {RegImm(A0, R4300i_REGIMM_BLTZ, BranchForward), Cop(R4300i_CP1, R4300i_COP1_DMF, A0, 4, 0, 0), true},
    {RegImm(RA, R4300i_REGIMM_BLTZ, BranchForward), JType(R4300i_JAL, 0x400), true},
    {IType(R4300i_BEQ, A0, V0, BranchForward), IType(R4300i_ADDIU, R0, R0, 1), false},
    {JType(R4300i_J, 0x400), IType(R4300i_ADDIU, A0, A0, 1), false},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCT, BranchForward), Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_C_EQ), true},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCT, BranchForward), Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_ADD), false},
};

enum TestKinds : uint32_t
{
    NoKinds = 0,
    StaticJump = 1 << 0,
    Jump = 1 << 1,
    JAL = 1 << 2,
    Branch = 1 << 3,
    NOP = 1 << 4,
    LoadStore = 1 << 5,
    Load = 1 << 6,
    Store = 1 << 7,
    StackAlloc = 1 << 8,
    StackFree = 1 << 9,
};

struct KindCase
{
    uint32_t Word;
    uint32_t Kinds;
    int AccessBytes;
};

const int NoAccess = 0;

const KindCase KindCases[] = {
    {JType(R4300i_J, 0x400), StaticJump | Jump, NoAccess},
    {JType(R4300i_JAL, 0x400), StaticJump | Jump | JAL, NoAccess},
    {Special(RA, R0, R0, 0, R4300i_SPECIAL_JR), Jump, NoAccess},
    {Special(A0, R0, RA, 0, R4300i_SPECIAL_JALR), Jump | JAL, NoAccess},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_SYSCALL), Jump, NoAccess},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_BREAK), Jump, NoAccess},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TEQ), Jump, NoAccess},
    {Special(A0, V0, R0, 0, R4300i_SPECIAL_TNE), Jump, NoAccess},
    {RegImm(A0, R4300i_REGIMM_TEQI, 0), Jump, NoAccess},
    {Special(RA, R0, R0, 0, 10), NoKinds, NoAccess},
    {Special(RA, R0, R0, 0, 11), NoKinds, NoAccess},
    {RegImm(A0, 4, BranchForward), NoKinds, NoAccess},
    {RegImm(A0, 13, 0), NoKinds, NoAccess},
    {Cop0Function(R4300i_COP0_CO_ERET), Jump, NoAccess},
    {IType(R4300i_BEQ, A0, V0, BranchForward), Branch, NoAccess},
    {IType(R4300i_BGTZL, A0, R0, BranchForward), Branch, NoAccess},
    {RegImm(A0, R4300i_REGIMM_BLTZ, BranchForward), Branch, NoAccess},
    {RegImm(A0, R4300i_REGIMM_BGEZAL, BranchForward), Branch, NoAccess},
    {IType(R4300i_CP1, R4300i_COP1_BC, R4300i_COP1_BC_BCT, BranchForward), Branch, NoAccess},
    {Special(R0, R0, R0, 0, R4300i_SPECIAL_SLL), NOP, NoAccess},
    {Special(R0, A0, V0, 2, R4300i_SPECIAL_SLL), NoKinds, NoAccess},
    {IType(R4300i_LUI, R0, V0, 0x8000), NoKinds, NoAccess},
    {IType(R4300i_LB, SP, V0, 0x10), LoadStore | Load, 1},
    {IType(R4300i_LHU, SP, V0, 0x10), LoadStore | Load, 2},
    {IType(R4300i_LW, SP, V0, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LD, SP, V0, 0x10), LoadStore | Load, 8},
    {IType(R4300i_LDL, SP, V0, 0x10), LoadStore | Load, 8},
    {IType(R4300i_LWC1, SP, 2, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LDC1, SP, 2, 0x10), LoadStore | Load, 8},
    {IType(R4300i_LWL, SP, V0, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LWR, SP, V0, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LWU, SP, V0, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LDR, SP, V0, 0x10), LoadStore | Load, 8},
    {IType(R4300i_LL, SP, V0, 0x10), LoadStore | Load, 4},
    {IType(R4300i_LLD, SP, V0, 0x10), LoadStore | Load, 8},
    {IType(R4300i_SB, SP, V0, 0x10), LoadStore | Store, 1},
    {IType(R4300i_SH, SP, V0, 0x10), LoadStore | Store, 2},
    {IType(R4300i_SW, SP, V0, 0x10), LoadStore | Store, 4},
    {IType(R4300i_SD, SP, V0, 0x10), LoadStore | Store, 8},
    {IType(R4300i_SWC1, SP, 2, 0x10), LoadStore | Store, 4},
    {IType(R4300i_SDC1, SP, 2, 0x10), LoadStore | Store, 8},
    {IType(R4300i_SWL, SP, V0, 0x10), LoadStore | Store, 4},
    {IType(R4300i_SWR, SP, V0, 0x10), LoadStore | Store, 4},
    {IType(R4300i_SDL, SP, V0, 0x10), LoadStore | Store, 8},
    {IType(R4300i_SDR, SP, V0, 0x10), LoadStore | Store, 8},
    {IType(R4300i_SC, SP, V0, 0x10), LoadStore | Store, 4},
    {IType(R4300i_SCD, SP, V0, 0x10), LoadStore | Store, 8},
    {IType(28, SP, V0, 0x10), NoKinds, NoAccess},
    {IType(R4300i_RESERVED31, SP, V0, 0x10), NoKinds, NoAccess},
    {IType(LWC2, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(LWC3, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(LDC2, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(SWC2, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(SWC3, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(R4300i_SDC2, SP, 2, 0x10), NoKinds, NoAccess},
    {IType(R4300i_CACHE, SP, 0, 0x10), NoKinds, NoAccess},
    {IType(R4300i_ADDIU, SP, SP, 0xFFE8), StackAlloc, NoAccess},
    {IType(R4300i_ADDIU, SP, SP, 0x0018), StackFree, NoAccess},
    {IType(R4300i_ADDIU, SP, SP, 0), NoKinds, NoAccess},
    {IType(R4300i_ADDIU, SP, V0, 0xFFF8), NoKinds, NoAccess},
};

static uint32_t ReadMask(const R4300iInstruction & Instruction)
{
    uint32_t Mask = NoGprs;
    for (uint32_t Reg = 0; Reg < 32; Reg++)
    {
        if (Instruction.ReadsGPR(Reg))
        {
            Mask |= Gpr(Reg);
        }
    }
    return Mask;
}

static uint32_t ReadRegistersMask(const R4300iInstruction & Instruction)
{
    uint32_t Reg1 = 0, Reg2 = 0;
    switch (Instruction.GPRReadRegisters(Reg1, Reg2))
    {
    case R4300iInstruction::GPRReadCount::NoRegisters: return NoGprs;
    case R4300iInstruction::GPRReadCount::OneRegister: return Gpr(Reg1);
    case R4300iInstruction::GPRReadCount::TwoRegisters: return Gpr(Reg1) | Gpr(Reg2);
    }
    return NoGprs;
}

static uint32_t WriteMask(const R4300iInstruction & Instruction)
{
    uint32_t Mask = NoGprs;
    for (uint32_t Reg = 0; Reg < 32; Reg++)
    {
        if (Instruction.WritesGPR(Reg))
        {
            Mask |= Gpr(Reg);
        }
    }
    return Mask;
}

static uint32_t FlagsOf(const R4300iInstruction & Instruction)
{
    uint32_t Flags = NoFlags;
    Flags |= Instruction.HasDelaySlot() ? DelaySlot : NoFlags;
    Flags |= Instruction.ReadsHI() ? ReadsHi : NoFlags;
    Flags |= Instruction.ReadsLO() ? ReadsLo : NoFlags;
    Flags |= Instruction.WritesHI() ? WritesHi : NoFlags;
    Flags |= Instruction.WritesLO() ? WritesLo : NoFlags;
    return Flags;
}

static std::string GprList(uint32_t Mask)
{
    std::string List;
    for (uint32_t Reg = 0; Reg < 32; Reg++)
    {
        if ((Mask & Gpr(Reg)) != 0)
        {
            List += List.empty() ? "" : ",";
            List += R4300iGPRName[Reg];
        }
    }
    return List.empty() ? "none" : List;
}

static std::string FlagList(uint32_t Flags)
{
    const struct
    {
        uint32_t Flag;
        const char * Name;
    } FlagNames[] = {
        {DelaySlot, "DelaySlot"},
        {ReadsHi, "ReadsHi"},
        {ReadsLo, "ReadsLo"},
        {WritesHi, "WritesHi"},
        {WritesLo, "WritesLo"},
    };
    std::string List;
    for (const auto & FlagName : FlagNames)
    {
        if ((Flags & FlagName.Flag) != 0)
        {
            List += List.empty() ? "" : ",";
            List += FlagName.Name;
        }
    }
    return List.empty() ? "none" : List;
}

static uint32_t CheckInstruction(const InstructionCase & Case)
{
    R4300iInstruction Instruction(TestAddress, Case.Word);
    std::string Name = Instruction.Name();
    std::string Param = Instruction.Param();
    uint32_t Reads = ReadMask(Instruction);
    uint32_t Writes = WriteMask(Instruction);
    uint32_t Flags = FlagsOf(Instruction);

    uint32_t Failures = 0;
    if (Name != Case.Name || Param != Case.Param)
    {
        printf("%08X %s: text \"%s %s\", expected \"%s %s\"\n", Case.Word, Case.Name, Name.c_str(), Param.c_str(), Case.Name, Case.Param);
        Failures++;
    }
    if (Reads != Case.Reads)
    {
        printf("%08X %s: reads %s, expected %s\n", Case.Word, Case.Name, GprList(Reads).c_str(), GprList(Case.Reads).c_str());
        Failures++;
    }
    uint32_t ReadRegisters = ReadRegistersMask(Instruction);
    if (ReadRegisters != Case.Reads)
    {
        printf("%08X %s: GPRReadRegisters %s, expected %s\n", Case.Word, Case.Name, GprList(ReadRegisters).c_str(), GprList(Case.Reads).c_str());
        Failures++;
    }
    if (Writes != Case.Writes)
    {
        printf("%08X %s: writes %s, expected %s\n", Case.Word, Case.Name, GprList(Writes).c_str(), GprList(Case.Writes).c_str());
        Failures++;
    }
    if (Flags != Case.Flags)
    {
        printf("%08X %s: flags %s, expected %s\n", Case.Word, Case.Name, FlagList(Flags).c_str(), FlagList(Case.Flags).c_str());
        Failures++;
    }
    return Failures;
}

static uint32_t CheckDelaySlot(const DelaySlotCase & Case)
{
    R4300iInstruction Branch(TestAddress, Case.Branch);
    bool EffectsCompare = Branch.DelaySlotEffectsCompare(Case.DelaySlot);
    if (EffectsCompare == Case.EffectsCompare)
    {
        return 0;
    }
    R4300iInstruction DelaySlot(TestAddress + 4, Case.DelaySlot);
    printf("%s %s / %s %s: DelaySlotEffectsCompare %s, expected %s\n", Branch.Name().c_str(), Branch.Param().c_str(), DelaySlot.Name().c_str(), DelaySlot.Param().c_str(),
           EffectsCompare ? "true" : "false", Case.EffectsCompare ? "true" : "false");
    return 1;
}

static uint32_t KindsOf(const R4300iInstruction & Instruction)
{
    uint32_t Kinds = NoKinds;
    Kinds |= Instruction.IsStaticJump() ? StaticJump : NoKinds;
    Kinds |= Instruction.IsJump() ? Jump : NoKinds;
    Kinds |= Instruction.IsJAL() ? JAL : NoKinds;
    Kinds |= Instruction.IsBranch() ? Branch : NoKinds;
    Kinds |= Instruction.IsNOP() ? NOP : NoKinds;
    Kinds |= Instruction.IsLoadStore() ? LoadStore : NoKinds;
    Kinds |= Instruction.IsLoad() ? Load : NoKinds;
    Kinds |= Instruction.IsStore() ? Store : NoKinds;
    Kinds |= Instruction.IsStackAlloc() ? StackAlloc : NoKinds;
    Kinds |= Instruction.IsStackFree() ? StackFree : NoKinds;
    return Kinds;
}

static std::string KindList(uint32_t Kinds)
{
    const struct
    {
        uint32_t Kind;
        const char * Name;
    } KindNames[] = {
        {StaticJump, "StaticJump"},
        {Jump, "Jump"},
        {JAL, "JAL"},
        {Branch, "Branch"},
        {NOP, "NOP"},
        {LoadStore, "LoadStore"},
        {Load, "Load"},
        {Store, "Store"},
        {StackAlloc, "StackAlloc"},
        {StackFree, "StackFree"},
    };
    std::string List;
    for (const auto & KindName : KindNames)
    {
        if ((Kinds & KindName.Kind) != 0)
        {
            List += List.empty() ? "" : ",";
            List += KindName.Name;
        }
    }
    return List.empty() ? "none" : List;
}

static uint32_t CheckKind(const KindCase & Case)
{
    R4300iInstruction Instruction(TestAddress, Case.Word);
    std::string Text = Instruction.NameAndParam();
    uint32_t Kinds = KindsOf(Instruction);

    uint32_t Failures = 0;
    if (Kinds != Case.Kinds)
    {
        printf("%08X %s: kinds %s, expected %s\n", Case.Word, Text.c_str(), KindList(Kinds).c_str(), KindList(Case.Kinds).c_str());
        Failures++;
    }
    int AccessBytes = Instruction.IsStore() ? Instruction.NumBytesToStore() : Instruction.NumBytesToLoad();
    if (AccessBytes != Case.AccessBytes)
    {
        printf("%08X %s: accesses %d bytes, expected %d\n", Case.Word, Text.c_str(), AccessBytes, Case.AccessBytes);
        Failures++;
    }
    return Failures;
}

static uint32_t CheckLoadStoreAddress()
{
    MIPS_DWORD GPR[32] = {};
    GPR[A0].UDW = 0xFFFFFFFF80001000ULL;
    R4300iInstruction Instruction(TestAddress, IType(R4300i_LW, A0, V0, 0xFFFC));
    uint32_t Address = Instruction.LoadStoreAddress(GPR);
    if (Address == 0x80000FFC)
    {
        return 0;
    }
    printf("%s: LoadStoreAddress %08X, expected 80000FFC\n", Instruction.NameAndParam().c_str(), Address);
    return 1;
}

struct CycleCountCase
{
    uint32_t Word;
    uint32_t Cycles;
};

const CycleCountCase CycleCountCases[] = {
    {0, 1},
    {Special(A0, V0, T0, 0, R4300i_SPECIAL_ADDU), 1},
    {Special(0, 0, 0, 0, R4300i_SPECIAL_SYNC), 1},
    {Special(0, 0, V0, 0, R4300i_SPECIAL_MFLO), 1},
    {Special(A0, 0, 0, 0, R4300i_SPECIAL_MTHI), 1},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_MULT), 5},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_MULTU), 5},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DMULT), 8},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DMULTU), 8},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DIV), 37},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DIVU), 37},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DDIV), 69},
    {Special(A0, V0, 0, 0, R4300i_SPECIAL_DDIVU), 69},
    {IType(R4300i_LW, A0, V0, 0), 1},
    {IType(R4300i_SD, A0, V0, 0), 1},
    {IType(R4300i_BEQL, A0, V0, BranchForward), 1},
    {JType(R4300i_JAL, 0x400), 1},
    {Cop(R4300i_CP0, R4300i_COP0_MF, V0, TestStatusReg, 0, 0), 1},
    {Cop(R4300i_CP0, R4300i_COP0_DMF, V0, TestStatusReg, 0, 0), 1},
    {Cop(R4300i_CP0, R4300i_COP0_MT, V0, TestStatusReg, 0, 0), 2},
    {Cop(R4300i_CP0, R4300i_COP0_DMT, V0, TestStatusReg, 0, 0), 2},
    {Cop0Function(R4300i_COP0_CO_TLBP), 1},
    {Cop0Function(R4300i_COP0_CO_TLBWR), 1},
    {Cop0Function(R4300i_COP0_CO_ERET), 2},
    {Cop(R4300i_CP1, R4300i_COP1_MT, V0, 4, 0, 0), 1},
    {Cop(R4300i_CP1, R4300i_COP1_DMT, V0, 4, 0, 0), 1},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_ADD), 3},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_ADD), 3},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_SUB), 3},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_SUB), 3},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_MUL), 5},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_MUL), 8},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_DIV), 29},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_DIV), 58},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_SQRT), 29},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_SQRT), 58},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_ABS), 1},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_NEG), 1},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_MOV), 1},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_C_EQ), 1},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_C_NGT), 1},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_ROUND_W), 5},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_TRUNC_L), 5},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_CEIL_W), 5},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_FLOOR_L), 5},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_CVT_W), 5},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_CVT_L), 5},
    {Fpu(R4300i_COP1_S, R4300i_COP1_FUNCT_CVT_D), 1},
    {Fpu(R4300i_COP1_D, R4300i_COP1_FUNCT_CVT_S), 2},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_CVT_S), 5},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_CVT_D), 5},
    {Fpu(R4300i_COP1_L, R4300i_COP1_FUNCT_CVT_S), 5},
    {Fpu(R4300i_COP1_L, R4300i_COP1_FUNCT_CVT_D), 5},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_ADD), 2},
    {Fpu(R4300i_COP1_L, R4300i_COP1_FUNCT_MUL), 2},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_ROUND_W), 2},
    {Fpu(R4300i_COP1_W, R4300i_COP1_FUNCT_CVT_W), 2},
    {Fpu(R4300i_COP1_L, R4300i_COP1_FUNCT_CVT_W), 2},
    {Fpu(R4300i_COP1_W, 16), 1},
};

static uint32_t CheckCycleCount(const CycleCountCase & Case)
{
    R4300iInstruction Instruction(TestAddress, Case.Word);
    uint32_t Cycles = Instruction.CycleCount();
    if (Cycles == Case.Cycles)
    {
        return 0;
    }
    printf("%08X %s: %u cycles, expected %u\n", Case.Word, Instruction.NameAndParam().c_str(), Cycles, Case.Cycles);
    return 1;
}

int main()
{
    uint32_t Failures = 0;
    for (const InstructionCase & Case : InstructionCases)
    {
        Failures += CheckInstruction(Case);
    }
    for (const DelaySlotCase & Case : DelaySlotCases)
    {
        Failures += CheckDelaySlot(Case);
    }
    for (const KindCase & Case : KindCases)
    {
        Failures += CheckKind(Case);
    }
    for (const CycleCountCase & Case : CycleCountCases)
    {
        Failures += CheckCycleCount(Case);
    }
    Failures += CheckLoadStoreAddress();
    printf("%u failures in %u instruction cases, %u delay slot cases, %u kind cases and %u cycle count cases\n", Failures, (uint32_t)(sizeof(InstructionCases) / sizeof(InstructionCases[0])),
           (uint32_t)(sizeof(DelaySlotCases) / sizeof(DelaySlotCases[0])), (uint32_t)(sizeof(KindCases) / sizeof(KindCases[0])), (uint32_t)(sizeof(CycleCountCases) / sizeof(CycleCountCases[0])));
    return Failures == 0 ? 0 : 1;
}
