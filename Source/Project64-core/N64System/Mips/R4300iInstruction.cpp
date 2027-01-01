#include "R4300iInstruction.h"
#include "R4300iRegisterName.h"
#include <Common/StdString.h>

R4300iInstruction::R4300iInstruction() :
    Value(0),
    m_Address(0)
{
}

R4300iInstruction::R4300iInstruction(uint64_t Address, uint32_t Instruction) :
    Value(Instruction),
    m_Address(Address)
{
}

void R4300iInstruction::Reset(uint64_t Address, uint32_t Instruction)
{
    m_Address = Address;
    Value = Instruction;
}

const uint64_t & R4300iInstruction::Address() const
{
    return m_Address;
}

const uint32_t & R4300iInstruction::Address32() const
{
    return m_Address32[0];
}

std::string R4300iInstruction::Name() const
{
    std::string Name, Param;
    DecodeName(Name, Param);
    return Name;
}

std::string R4300iInstruction::Param() const
{
    std::string Name, Param;
    DecodeName(Name, Param);
    return Param;
}

std::string R4300iInstruction::NameAndParam() const
{
    std::string Name, Param;
    DecodeName(Name, Param);
    return Name + " " + Param;
}

bool R4300iInstruction::HasDelaySlot(void) const
{
    if (op == R4300i_J ||
        op == R4300i_JAL ||
        op == R4300i_BEQ ||
        op == R4300i_BNE ||
        op == R4300i_BLEZ ||
        op == R4300i_BGTZ ||
        op == R4300i_BEQL ||
        op == R4300i_BNEL ||
        op == R4300i_BLEZL ||
        op == R4300i_BGTZL)
    {
        return true;
    }
    else if (op == R4300i_SPECIAL)
    {
        if (funct == R4300i_SPECIAL_JR ||
            funct == R4300i_SPECIAL_JALR)
        {
            return true;
        }
    }
    else if (op == R4300i_REGIMM)
    {
        if (rt == R4300i_REGIMM_BLTZ ||
            rt == R4300i_REGIMM_BGEZ ||
            rt == R4300i_REGIMM_BLTZL ||
            rt == R4300i_REGIMM_BGEZL ||
            rt == R4300i_REGIMM_BLTZAL ||
            rt == R4300i_REGIMM_BGEZAL ||
            rt == R4300i_REGIMM_BLTZALL ||
            rt == R4300i_REGIMM_BGEZALL)
        {
            return true;
        }
    }
    else if (op == R4300i_CP1 && fmt == R4300i_COP1_BC)
    {
        return true;
    }
    return false;
}

bool R4300iInstruction::DelaySlotEffectsCompare(uint32_t DelayInstruction) const
{
    R4300iInstruction DelaySlot(m_Address + 4, DelayInstruction);

    if (op == R4300i_CP1)
    {
        if (fmt == R4300i_COP1_BC)
        {
            if (DelaySlot.op == R4300i_CP1)
            {
                if ((DelaySlot.fmt == R4300i_COP1_S && (DelaySlot.funct & 0x30) == 0x30) ||
                    (DelaySlot.fmt == R4300i_COP1_D && (DelaySlot.funct & 0x30) == 0x30))
                {
                    return true;
                }
            }
        }
        return false;
    }
    uint32_t WriteReg;
    return DelaySlot.GPRWriteRegister(WriteReg) && WriteReg != 0 && ReadsGPR(WriteReg);
}

bool R4300iInstruction::ReadsGPR(uint32_t Reg) const
{
    uint32_t Reg1, Reg2;
    GPRReadCount Count = GPRReadRegisters(Reg1, Reg2);
    return (Count >= GPRReadCount::OneRegister && Reg == Reg1) || (Count == GPRReadCount::TwoRegisters && Reg == Reg2);
}

bool R4300iInstruction::WritesGPR(uint32_t Reg) const
{
    uint32_t WriteReg;
    return GPRWriteRegister(WriteReg) && Reg == WriteReg;
}

bool R4300iInstruction::IsShiftByImmediate(uint32_t Funct)
{
    return Funct == R4300i_SPECIAL_SLL || Funct == R4300i_SPECIAL_SRL || Funct == R4300i_SPECIAL_SRA ||
           Funct == R4300i_SPECIAL_DSLL || Funct == R4300i_SPECIAL_DSRL || Funct == R4300i_SPECIAL_DSRA ||
           Funct == R4300i_SPECIAL_DSLL32 || Funct == R4300i_SPECIAL_DSRL32 || Funct == R4300i_SPECIAL_DSRA32;
}

bool R4300iInstruction::IsShiftByRegister(uint32_t Funct)
{
    return Funct == R4300i_SPECIAL_SLLV || Funct == R4300i_SPECIAL_SRLV || Funct == R4300i_SPECIAL_SRAV ||
           Funct == R4300i_SPECIAL_DSLLV || Funct == R4300i_SPECIAL_DSRLV || Funct == R4300i_SPECIAL_DSRAV;
}

bool R4300iInstruction::IsTrapByRegister(uint32_t Funct)
{
    return Funct >= R4300i_SPECIAL_TGE && Funct <= R4300i_SPECIAL_TEQ || Funct == R4300i_SPECIAL_TNE;
}

bool R4300iInstruction::IsTrapByImmediate(uint32_t Rt)
{
    return Rt >= R4300i_REGIMM_TGEI && Rt <= R4300i_REGIMM_TEQI || Rt == R4300i_REGIMM_TNEI;
}

bool R4300iInstruction::IsRegImmBranch(uint32_t Rt)
{
    return Rt >= R4300i_REGIMM_BLTZ && Rt <= R4300i_REGIMM_BGEZL || Rt >= R4300i_REGIMM_BLTZAL && Rt <= R4300i_REGIMM_BGEZALL;
}

R4300iInstruction::GPRReadCount R4300iInstruction::GPRReadRegisters(uint32_t & Reg1, uint32_t & Reg2) const
{
    if (op == R4300i_SPECIAL)
    {
        if (IsShiftByRegister(funct) || funct >= R4300i_SPECIAL_MULT && funct <= R4300i_SPECIAL_NOR || funct >= R4300i_SPECIAL_SLT && funct <= R4300i_SPECIAL_DSUBU || IsTrapByRegister(funct))
        {
            Reg1 = rs;
            Reg2 = rt;
            return GPRReadCount::TwoRegisters;
        }

        if (funct == R4300i_SPECIAL_MTLO || funct == R4300i_SPECIAL_MTHI || funct == R4300i_SPECIAL_JR || funct == R4300i_SPECIAL_JALR)
        {
            Reg1 = rs;
            return GPRReadCount::OneRegister;
        }

        if (IsShiftByImmediate(funct))
        {
            Reg1 = rt;
            return GPRReadCount::OneRegister;
        }

        return GPRReadCount::NoRegisters;
    }

    if (op >= R4300i_SB && op <= R4300i_SWR || op == R4300i_SC || op == R4300i_SCD || op == R4300i_SD || op == R4300i_BEQ || op == R4300i_BEQL || op == R4300i_BNE || op == R4300i_BNEL ||
        op == R4300i_LWL || op == R4300i_LWR || op == R4300i_LDL || op == R4300i_LDR)
    {
        Reg1 = rs;
        Reg2 = rt;
        return GPRReadCount::TwoRegisters;
    }

    if (IsLoad() || IsStore() || op == R4300i_CACHE || op >= R4300i_BLEZ && op <= R4300i_XORI || op >= R4300i_BLEZL && op <= R4300i_DADDIU ||
        op == R4300i_REGIMM && (IsRegImmBranch(rt) || IsTrapByImmediate(rt)))
    {
        Reg1 = rs;
        return GPRReadCount::OneRegister;
    }

    if (op == R4300i_CP0 && (fmt == R4300i_COP0_MT || fmt == R4300i_COP0_DMT))
    {
        Reg1 = rt;
        return GPRReadCount::OneRegister;
    }

    if (op == R4300i_CP1)
    {
        if (fmt == R4300i_COP1_MT || fmt == R4300i_COP1_DMT || fmt == R4300i_COP1_CT)
        {
            Reg1 = rt;
            return GPRReadCount::OneRegister;
        }
    }

    if (op == R4300i_CP2)
    {
        if (fmt == R4300i_COP2_MT || fmt == R4300i_COP2_DMT || fmt == R4300i_COP2_CT)
        {
            Reg1 = rt;
            return GPRReadCount::OneRegister;
        }
    }

    return GPRReadCount::NoRegisters;
}

bool R4300iInstruction::GPRWriteRegister(uint32_t & Reg) const
{
    if (op == R4300i_SPECIAL)
    {
        if (IsShiftByImmediate(funct) || IsShiftByRegister(funct) || funct >= R4300i_SPECIAL_ADD && funct <= R4300i_SPECIAL_NOR || funct >= R4300i_SPECIAL_SLT && funct <= R4300i_SPECIAL_DSUBU || funct == R4300i_SPECIAL_JALR || funct == R4300i_SPECIAL_MFLO || funct == R4300i_SPECIAL_MFHI)
        {
            Reg = rd;
            return true;
        }
    }
    else if (op == R4300i_REGIMM)
    {
        if (rt >= R4300i_REGIMM_BLTZAL && rt <= R4300i_REGIMM_BGEZALL)
        {
            Reg = 31; // RA
            return true;
        }
    }
    else if (op >= R4300i_DADDI && op <= R4300i_LDR || op >= R4300i_LB && op <= R4300i_LWU || op >= R4300i_ADDI && op <= R4300i_LUI || op == R4300i_LL || op == R4300i_LLD || op == R4300i_LD || op == R4300i_SC || op == R4300i_SCD)
    {
        Reg = rt;
        return true;
    }
    else if (op == R4300i_CP0 && (fmt == R4300i_COP0_MF || fmt == R4300i_COP0_DMF))
    {
        Reg = rt;
        return true;
    }
    else if (op == R4300i_CP1 && (fmt == R4300i_COP1_MF || fmt == R4300i_COP1_DMF || fmt == R4300i_COP1_CF))
    {
        Reg = rt;
        return true;
    }
    else if (op == R4300i_CP2 && (fmt == R4300i_COP2_MF || fmt == R4300i_COP2_DMF || fmt == R4300i_COP2_CF))
    {
        Reg = rt;
        return true;
    }

    if (op == R4300i_JAL)
    {
        Reg = 31; // RA
        return true;
    }
    return false;
}

bool R4300iInstruction::ReadsHI() const
{
    return (op == R4300i_SPECIAL && funct == R4300i_SPECIAL_MFHI);
}

bool R4300iInstruction::ReadsLO() const
{
    return (op == R4300i_SPECIAL && funct == R4300i_SPECIAL_MFLO);
}

bool R4300iInstruction::WritesHI() const
{
    if (op == R4300i_SPECIAL)
    {
        if (funct == R4300i_SPECIAL_MTHI || funct >= R4300i_SPECIAL_MULT && funct <= R4300i_SPECIAL_DDIVU)
        {
            return true;
        }
    }
    return false;
}

bool R4300iInstruction::WritesLO() const
{
    if (op == R4300i_SPECIAL)
    {
        if (funct == R4300i_SPECIAL_MTLO || funct >= R4300i_SPECIAL_MULT && funct <= R4300i_SPECIAL_DDIVU)
        {
            return true;
        }
    }
    return false;
}

bool R4300iInstruction::IsStaticJump() const
{
    return op == R4300i_J || op == R4300i_JAL;
}

bool R4300iInstruction::IsJump() const
{
    if (op == R4300i_J || op == R4300i_JAL)
    {
        return true;
    }
    if (op == R4300i_SPECIAL && (funct == R4300i_SPECIAL_JR || funct == R4300i_SPECIAL_JALR || funct == R4300i_SPECIAL_SYSCALL || funct == R4300i_SPECIAL_BREAK || IsTrapByRegister(funct)))
    {
        return true;
    }
    if (op == R4300i_REGIMM && IsTrapByImmediate(rt))
    {
        return true;
    }
    if (op == R4300i_CP0 && (rs & 0x10) != 0 && funct == R4300i_COP0_CO_ERET)
    {
        return true;
    }
    return false;
}

bool R4300iInstruction::IsJAL() const
{
    return op == R4300i_JAL || (op == R4300i_SPECIAL && funct == R4300i_SPECIAL_JALR);
}

bool R4300iInstruction::IsBranch() const
{
    if (op >= R4300i_BEQ && op <= R4300i_BGTZ || op >= R4300i_BEQL && op <= R4300i_BGTZL)
    {
        return true;
    }
    if (op == R4300i_REGIMM && IsRegImmBranch(rt))
    {
        return true;
    }
    if (op == R4300i_CP1 && fmt == R4300i_COP1_BC)
    {
        return true;
    }
    return false;
}

bool R4300iInstruction::IsNOP() const
{
    return Value == 0;
}

bool R4300iInstruction::IsLoadStore() const
{
    return IsLoad() || IsStore();
}

bool R4300iInstruction::IsLoad() const
{
    return op == R4300i_LDL || op == R4300i_LDR || op >= R4300i_LB && op <= R4300i_LWU || op == R4300i_LL || op == R4300i_LWC1 ||
           op == R4300i_LLD || op == R4300i_LDC1 || op == R4300i_LD;
}

bool R4300iInstruction::IsStore() const
{
    return op >= R4300i_SB && op <= R4300i_SWR || op == R4300i_SC || op == R4300i_SWC1 || op == R4300i_SCD || op == R4300i_SDC1 || op == R4300i_SD;
}

bool R4300iInstruction::IsStackAlloc() const
{
    return IsStackShift() && signedImmediate < 0;
}

bool R4300iInstruction::IsStackFree() const
{
    return IsStackShift() && signedImmediate > 0;
}

bool R4300iInstruction::IsStackShift() const
{
    const uint32_t StackPointer = 29;
    return (op == R4300i_ADDIU || op == R4300i_ADDI) && rt == StackPointer;
}

uint32_t R4300iInstruction::LoadStoreAddress(const MIPS_DWORD * GPR) const
{
    return GPR[base].UW[0] + signedOffset;
}

int R4300iInstruction::NumBytesToLoad() const
{
    switch (op)
    {
    case R4300i_LB:
    case R4300i_LBU:
        return 1;
    case R4300i_LH:
    case R4300i_LHU:
        return 2;
    case R4300i_LW:
    case R4300i_LWL:
    case R4300i_LWR:
    case R4300i_LWU:
    case R4300i_LL:
    case R4300i_LWC1:
        return 4;
    case R4300i_LD:
    case R4300i_LDL:
    case R4300i_LDR:
    case R4300i_LLD:
    case R4300i_LDC1:
        return 8;
    default:
        return 0;
    }
}

int R4300iInstruction::NumBytesToStore() const
{
    switch (op)
    {
    case R4300i_SB:
        return 1;
    case R4300i_SH:
        return 2;
    case R4300i_SW:
    case R4300i_SWL:
    case R4300i_SWR:
    case R4300i_SC:
    case R4300i_SWC1:
        return 4;
    case R4300i_SD:
    case R4300i_SDL:
    case R4300i_SDR:
    case R4300i_SCD:
    case R4300i_SDC1:
        return 8;
    default:
        return 0;
    }
}

uint32_t R4300iInstruction::CycleCount() const
{
    if (op == R4300i_SPECIAL)
    {
        return SpecialCycleCount(funct);
    }
    if (op == R4300i_CP0 && (fmt == R4300i_COP0_MT || fmt == R4300i_COP0_DMT))
    {
        return 2;
    }
    if (op == R4300i_CP0 && (rs & 0x10) != 0 && funct == R4300i_COP0_CO_ERET)
    {
        return 2;
    }
    if (op == R4300i_CP1 && (fmt == R4300i_COP1_S || fmt == R4300i_COP1_D))
    {
        return FloatCycleCount(fmt == R4300i_COP1_D, funct);
    }
    if (op == R4300i_CP1 && (fmt == R4300i_COP1_W || fmt == R4300i_COP1_L))
    {
        if (funct == R4300i_COP1_FUNCT_CVT_S || funct == R4300i_COP1_FUNCT_CVT_D)
        {
            return 5;
        }
        // The rest are unimplemented, a multi-cycle operation takes a second cycle to find that out
        return FloatCycleCount(false, funct) > 1 ? 2 : 1;
    }
    return 1;
}

uint32_t R4300iInstruction::SpecialCycleCount(uint32_t Funct)
{
    switch (Funct)
    {
    case R4300i_SPECIAL_MULT:
    case R4300i_SPECIAL_MULTU:
        return 5;
    case R4300i_SPECIAL_DMULT:
    case R4300i_SPECIAL_DMULTU:
        return 8;
    case R4300i_SPECIAL_DIV:
    case R4300i_SPECIAL_DIVU:
        return 37;
    case R4300i_SPECIAL_DDIV:
    case R4300i_SPECIAL_DDIVU:
        return 69;
    default:
        return 1;
    }
}

uint32_t R4300iInstruction::FloatCycleCount(bool Double, uint32_t Funct)
{
    switch (Funct)
    {
    case R4300i_COP1_FUNCT_ADD:
    case R4300i_COP1_FUNCT_SUB:
        return 3;
    case R4300i_COP1_FUNCT_MUL:
        return Double ? 8 : 5;
    case R4300i_COP1_FUNCT_DIV:
    case R4300i_COP1_FUNCT_SQRT:
        return Double ? 58 : 29;
    case R4300i_COP1_FUNCT_ROUND_L:
    case R4300i_COP1_FUNCT_TRUNC_L:
    case R4300i_COP1_FUNCT_CEIL_L:
    case R4300i_COP1_FUNCT_FLOOR_L:
    case R4300i_COP1_FUNCT_ROUND_W:
    case R4300i_COP1_FUNCT_TRUNC_W:
    case R4300i_COP1_FUNCT_CEIL_W:
    case R4300i_COP1_FUNCT_FLOOR_W:
    case R4300i_COP1_FUNCT_CVT_W:
    case R4300i_COP1_FUNCT_CVT_L:
        return 5;
    case R4300i_COP1_FUNCT_CVT_S:
        return Double ? 2 : 1;
    default:
        return 1;
    }
}

const char * R4300iInstruction::FPR_Type(uint32_t COP1OpCode)
{
    if (COP1OpCode == R4300i_COP1_S)
    {
        return "S";
    };
    if (COP1OpCode == R4300i_COP1_D)
    {
        return "D";
    };
    if (COP1OpCode == R4300i_COP1_W)
    {
        return "W";
    };
    if (COP1OpCode == R4300i_COP1_L)
    {
        return "L";
    };
    return "?";
}

void R4300iInstruction::DecodeName(std::string & Name, std::string & Param) const
{
    switch (op)
    {
    case R4300i_SPECIAL:
        DecodeSpecialName(Name, Param);
        break;
    case R4300i_REGIMM:
        DecodeRegImmName(Name, Param);
        break;
    case R4300i_J:
        Name = "J";
        Param = stdstr_f("0x%08X", (uint32_t)(m_Address & 0xF0000000) + (target << 2));
        break;
    case R4300i_JAL:
        Name = "JAL";
        Param = stdstr_f("0x%08X", (uint32_t)(m_Address & 0xF0000000) + (target << 2));
        break;
    case R4300i_BEQ:
        if (rs == 0 && rt == 0)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else if (rs == 0 || rt == 0)
        {
            Name = "BEQZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs == 0 ? rt : rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BEQ";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[rs], R4300iGPRName[rt], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_BNE:
        if ((rs == 0) ^ (rt == 0))
        {
            Name = "BNEZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs == 0 ? rt : rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BNE";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[rs], R4300iGPRName[rt], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_BLEZ:
        Name = "BLEZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_BGTZ:
        Name = "BGTZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_ADDI:
        Name = "ADDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_ADDIU:
        // Special case for stack
        Name = "ADDIU";
        if (rt == 29)
        {
            short imm = signedImmediate;
            Param = stdstr_f("%s, %s, %s0x%02X", R4300iGPRName[rt], R4300iGPRName[rs], imm < 0 ? "-" : "", abs(imm));
        }
        else
        {
            Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        }
        break;
    case R4300i_SLTI:
        Name = "SLTI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_SLTIU:
        Name = "SLTIU";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_ANDI:
        Name = "ANDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_ORI:
        Name = "ORI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_XORI:
        Name = "XORI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_LUI:
        Name = "LUI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rt], immediate);
        break;
    case R4300i_CP0:
        switch (rs)
        {
        case R4300i_COP0_MF:
            Name = "MFC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iCop0Name[rd]);
            break;
        case R4300i_COP0_DMF:
            Name = "DMFC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iCop0Name[rd]);
            break;
        case R4300i_COP0_MT:
            Name = "MTC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iCop0Name[rd]);
            break;
        case R4300i_COP0_DMT:
            Name = "DMTC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iCop0Name[rd]);
            break;
        default:
            if ((rs & 0x10) != 0)
            {
                switch (funct)
                {
                case R4300i_COP0_CO_TLBR: Name = "TLBR"; break;
                case R4300i_COP0_CO_TLBWI: Name = "TLBWI"; break;
                case R4300i_COP0_CO_TLBWR: Name = "TLBWR"; break;
                case R4300i_COP0_CO_TLBP: Name = "TLBP"; break;
                case R4300i_COP0_CO_ERET: Name = "ERET"; break;
                default:
                    Name = "UNKNOWN";
                    Param = stdstr_f("0x%08X", Value);
                }
            }
            else
            {
                Name = "UNKNOWN";
                Param = stdstr_f("0x%08X", Value);
            }
            break;
        }
        break;
    case R4300i_CP1:
        DecodeCop1Name(Name, Param);
        break;
    case R4300i_CP2:
        DecodeCop2Name(Name, Param);
        break;
    case R4300i_CP3:
        Name = "Reserved(CP3)";
        break;
    case R4300i_BEQL:
        if (rs == rt)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else if ((rs == 0) ^ (rt == 0))
        {
            Name = "BEQZL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs == 0 ? rt : rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BEQL";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[rs], R4300iGPRName[rt], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_BNEL:
        if ((rs == 0) ^ (rt == 0))
        {
            Name = "BNEZL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs == 0 ? rt : rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BNEL";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[rs], R4300iGPRName[rt], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_BLEZL:
        Name = "BLEZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_BGTZL:
        Name = "BGTZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_DADDI:
        Name = "DADDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_DADDIU:
        Name = "DADDIU";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[rt], R4300iGPRName[rs], immediate);
        break;
    case R4300i_LDL:
        Name = "LDL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LDR:
        Name = "LDR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_RESERVED31:
        Name = "Reserved(31)";
        break;
    case R4300i_LB:
        Name = "LB";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LH:
        Name = "LH";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LWL:
        Name = "LWL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LW:
        Name = "LW";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LBU:
        Name = "LBU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LHU:
        Name = "LHU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LWR:
        Name = "LWR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LWU:
        Name = "LWU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SB:
        Name = "SB";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SH:
        Name = "SH";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SWL:
        Name = "SWL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SW:
        Name = "SW";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SDL:
        Name = "SDL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SDR:
        Name = "SDR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SWR:
        Name = "SWR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_CACHE:
        Name = "CACHE";
        Param = stdstr_f("%d, 0x%04X (%s)", rt, offset, R4300iGPRName[base]);
        break;
    case R4300i_LL:
        Name = "LL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LWC1:
        Name = "LWC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LLD:
        Name = "LLD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LDC1:
        Name = "LDC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_LD:
        Name = "LD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SC:
        Name = "SC";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SWC1:
        Name = "SWC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SCD:
        Name = "SCD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SDC1:
        Name = "SDC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[rt], offset, R4300iGPRName[base]);
        break;
    case R4300i_SD:
        Name = "SD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[rt], offset, R4300iGPRName[base]);
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", Value);
    }
}

void R4300iInstruction::DecodeSpecialName(std::string & Name, std::string & Param) const
{
    switch (funct)
    {
    case R4300i_SPECIAL_SLL:
        if (Value != 0)
        {
            Name = "SLL";
            Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        }
        else
        {
            Name = "NOP";
        }
        break;
    case R4300i_SPECIAL_SRL:
        Name = "SRL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_SRA:
        Name = "SRA";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_SLLV:
        Name = "SLLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_SRLV:
        Name = "SRLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_SRAV:
        Name = "SRAV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_JR:
        Name = "JR";
        Param = R4300iGPRName[rs];
        break;
    case R4300i_SPECIAL_JALR:
        Name = "JALR";
        Param = stdstr_f("%s, %s", R4300iGPRName[rd], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_SYSCALL:
        Name = "SYSCALL";
        Param = stdstr_f("0x%05X", code);
        break;
    case R4300i_SPECIAL_BREAK:
        Name = "BREAK";
        Param = stdstr_f("0x%05X", code);
        break;
    case R4300i_SPECIAL_SYNC:
        Name = "SYNC";
        break;
    case R4300i_SPECIAL_MFHI:
        Name = "MFHI";
        Param = R4300iGPRName[rd];
        break;
    case R4300i_SPECIAL_MTHI:
        Name = "MTHI";
        Param = R4300iGPRName[rs];
        break;
    case R4300i_SPECIAL_MFLO:
        Name = "MFLO";
        Param = R4300iGPRName[rd];
        break;
    case R4300i_SPECIAL_MTLO:
        Name = "MTLO";
        Param = R4300iGPRName[rs];
        break;
    case R4300i_SPECIAL_DSLLV:
        Name = "DSLLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_DSRLV:
        Name = "DSRLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_DSRAV:
        Name = "DSRAV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rt], R4300iGPRName[rs]);
        break;
    case R4300i_SPECIAL_MULT:
        Name = "MULT";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_MULTU:
        Name = "MULTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DIV:
        Name = "DIV";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DIVU:
        Name = "DIVU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DMULT:
        Name = "DMULT";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DMULTU:
        Name = "DMULTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DDIV:
        Name = "DDIV";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DDIVU:
        Name = "DDIVU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_ADD:
        Name = "ADD";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_ADDU:
        Name = "ADDU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_SUB:
        Name = "SUB";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_SUBU:
        Name = "SUBU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_AND:
        Name = "AND";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_OR:
        Name = "OR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_XOR:
        Name = "XOR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_NOR:
        Name = "NOR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_SLT:
        Name = "SLT";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_SLTU:
        Name = "SLTU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DADD:
        Name = "DADD";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DADDU:
        Name = "DADDU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DSUB:
        Name = "DSUB";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DSUBU:
        Name = "DSUBU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[rd], R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TGE:
        Name = "TGE";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TGEU:
        Name = "TGEU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TLT:
        Name = "TLT";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TLTU:
        Name = "TLTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TEQ:
        Name = "TEQ";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_TNE:
        Name = "TNE";
        Param = stdstr_f("%s, %s", R4300iGPRName[rs], R4300iGPRName[rt]);
        break;
    case R4300i_SPECIAL_DSLL:
        Name = "DSLL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_DSRL:
        Name = "DSRL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_DSRA:
        Name = "DSRA";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_DSLL32:
        Name = "DSLL32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_DSRL32:
        Name = "DSRL32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    case R4300i_SPECIAL_DSRA32:
        Name = "DSRA32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[rd], R4300iGPRName[rt], sa);
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", Value);
    }
}

void R4300iInstruction::DecodeRegImmName(std::string & Name, std::string & Param) const
{
    switch (rt)
    {
    case R4300i_REGIMM_BLTZ:
        Name = "BLTZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZ:
        if (rs == 0)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BGEZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_REGIMM_BLTZL:
        Name = "BLTZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZL:
        Name = "BGEZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_REGIMM_TGEI:
        Name = "TGEI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_TGEIU:
        Name = "TGEIU";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_TLTI:
        Name = "TLTI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_TLTIU:
        Name = "TLTIU";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_TEQI:
        Name = "TEQI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_TNEI:
        Name = "TNEI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[rs], immediate);
        break;
    case R4300i_REGIMM_BLTZAL:
        Name = "BLTZAL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZAL:
        if (rs == 0)
        {
            Name = "BAL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        else
        {
            Name = "BGEZAL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        }
        break;
    case R4300i_REGIMM_BLTZALL:
        Name = "BLTZALL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZALL:
        Name = "BGEZALL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[rs], (uint32_t)(m_Address + (signedOffset << 2) + 4));
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", Value);
    }
}

void R4300iInstruction::DecodeCop1Name(std::string & Name, std::string & Param) const
{
    switch (fmt)
    {
    case R4300i_COP1_MF:
        Name = "MFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRName[fs]);
        break;
    case R4300i_COP1_DMF:
        Name = "DMFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRName[fs]);
        break;
    case R4300i_COP1_CF:
        Name = "CFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRCtrlName[fs]);
        break;
    case R4300i_COP1_MT:
        Name = "MTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRName[fs]);
        break;
    case R4300i_COP1_DMT:
        Name = "DMTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRName[fs]);
        break;
    case R4300i_COP1_CT:
        Name = "CTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[rt], R4300iFPRCtrlName[fs]);
        break;
    case R4300i_COP1_BC:
        switch (ft)
        {
        case R4300i_COP1_BC_BCF:
            Name = "BC1F";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCT:
            Name = "BC1T";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCFL:
            Name = "BC1FL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCTL:
            Name = "BC1TL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + (signedOffset << 2) + 4));
            break;
        default:
            Name = "UNKNOWN COP1";
            Param = stdstr_f("0x%08X", Value);
        }
        break;
    case R4300i_COP1_S:
    case R4300i_COP1_D:
    case R4300i_COP1_W:
    case R4300i_COP1_L:
        switch (funct)
        {
        case R4300i_COP1_FUNCT_ADD:
            Name = stdstr_f("ADD.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[fd], R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_SUB:
            Name = stdstr_f("SUB.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[fd], R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_MUL:
            Name = stdstr_f("MUL.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[fd], R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_DIV:
            Name = stdstr_f("DIV.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[fd], R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_SQRT:
            Name = stdstr_f("SQRT.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_ABS:
            Name = stdstr_f("ABS.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_MOV:
            Name = stdstr_f("MOV.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_NEG:
            Name = stdstr_f("NEG.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_ROUND_L:
            Name = stdstr_f("ROUND.L.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_TRUNC_L:
            Name = stdstr_f("TRUNC.L.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CEIL_L:
            Name = stdstr_f("CEIL.L.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_FLOOR_L:
            Name = stdstr_f("FLOOR.L.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_ROUND_W:
            Name = stdstr_f("ROUND.W.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_TRUNC_W:
            Name = stdstr_f("TRUNC.W.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CEIL_W:
            Name = stdstr_f("CEIL.W.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_FLOOR_W:
            Name = stdstr_f("FLOOR.W.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_S:
            Name = stdstr_f("CVT.S.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_D:
            Name = stdstr_f("CVT.D.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_W:
            Name = stdstr_f("CVT.W.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_L:
            Name = stdstr_f("CVT.L.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fd], R4300iFPRName[fs]);
            break;
        case R4300i_COP1_FUNCT_C_F:
            Name = stdstr_f("C.F.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_UN:
            Name = stdstr_f("C.UN.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_EQ:
            Name = stdstr_f("C.EQ.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_UEQ:
            Name = stdstr_f("C.UEQ.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_OLT:
            Name = stdstr_f("C.OLT.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_ULT:
            Name = stdstr_f("C.ULT.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_OLE:
            Name = stdstr_f("C.OLE.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_ULE:
            Name = stdstr_f("C.ULE.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_SF:
            Name = stdstr_f("C.SF.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGLE:
            Name = stdstr_f("C.NGLE.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_SEQ:
            Name = stdstr_f("C.SEQ.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGL:
            Name = stdstr_f("C.NGL.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_LT:
            Name = stdstr_f("C.LT.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGE:
            Name = stdstr_f("C.NGE.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_LE:
            Name = stdstr_f("C.LE.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGT:
            Name = stdstr_f("C.NGT.%s", FPR_Type(fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[fs], R4300iFPRName[ft]);
            break;
        default:
            Name = "UNKNOWN COP1";
            Param = stdstr_f("0x%08X", Value);
        }
        break;
    default:
        Name = "UNKNOWN COP1";
        Param = stdstr_f("0x%08X", Value);
    }
}

void R4300iInstruction::DecodeCop2Name(std::string & Name, std::string & Param) const
{
    switch (fmt)
    {
    case R4300i_COP2_MF:
        Name = "MFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    case R4300i_COP2_DMF:
        Name = "DMFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    case R4300i_COP2_CF:
        Name = "CFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    case R4300i_COP2_MT:
        Name = "MTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    case R4300i_COP2_DMT:
        Name = "DMTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    case R4300i_COP2_CT:
        Name = "CTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[rt], fs);
        break;
    default:
        Name = "Reserved(CP2)";
    }
}
