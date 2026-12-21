#include "R4300iInstruction.h"
#include "R4300iRegisterName.h"
#include <Common/StdString.h>

R4300iInstruction::R4300iInstruction(uint64_t Address, uint32_t Instruction) :
    m_Address(Address)
{
    m_Instruction.Value = Instruction;
}

const uint64_t & R4300iInstruction::Address() const
{
    return m_Address;
}

const uint32_t & R4300iInstruction::Address32() const
{
    return m_Address32[0];
}

const R4300iOpcode & R4300iInstruction::Opcode() const
{
    return m_Instruction;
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
    if (m_Instruction.op == R4300i_J ||
        m_Instruction.op == R4300i_JAL ||
        m_Instruction.op == R4300i_BEQ ||
        m_Instruction.op == R4300i_BNE ||
        m_Instruction.op == R4300i_BLEZ ||
        m_Instruction.op == R4300i_BGTZ ||
        m_Instruction.op == R4300i_BEQL ||
        m_Instruction.op == R4300i_BNEL ||
        m_Instruction.op == R4300i_BLEZL ||
        m_Instruction.op == R4300i_BGTZL)
    {
        return true;
    }
    else if (m_Instruction.op == R4300i_SPECIAL)
    {
        if (m_Instruction.funct == R4300i_SPECIAL_JR ||
            m_Instruction.funct == R4300i_SPECIAL_JALR)
        {
            return true;
        }
    }
    else if (m_Instruction.op == R4300i_REGIMM)
    {
        if (m_Instruction.rt == R4300i_REGIMM_BLTZ ||
            m_Instruction.rt == R4300i_REGIMM_BGEZ ||
            m_Instruction.rt == R4300i_REGIMM_BLTZL ||
            m_Instruction.rt == R4300i_REGIMM_BGEZL ||
            m_Instruction.rt == R4300i_REGIMM_BLTZAL ||
            m_Instruction.rt == R4300i_REGIMM_BGEZAL ||
            m_Instruction.rt == R4300i_REGIMM_BLTZALL ||
            m_Instruction.rt == R4300i_REGIMM_BGEZALL)
        {
            return true;
        }
    }
    else if (m_Instruction.op == R4300i_CP1 && m_Instruction.fmt == R4300i_COP1_BC)
    {
        return true;
    }
    return false;
}

bool R4300iInstruction::DelaySlotEffectsCompare(uint32_t DelayInstruction) const
{
    R4300iInstruction DelaySlot(m_Address + 4, DelayInstruction);

    if (m_Instruction.op == R4300i_CP1)
    {
        if (m_Instruction.fmt == R4300i_COP1_BC)
        {
            if (DelaySlot.m_Instruction.op == R4300i_CP1)
            {
                if ((DelaySlot.m_Instruction.fmt == R4300i_COP1_S && (DelaySlot.m_Instruction.funct & 0x30) == 0x30) ||
                    (DelaySlot.m_Instruction.fmt == R4300i_COP1_D && (DelaySlot.m_Instruction.funct & 0x30) == 0x30))
                {
                    return true;
                }
            }
        }
        return false;
    }
    uint32_t WriteReg = DelaySlot.WritesGPR(), ReadReg1 = 0, ReadReg2 = 0;
    ReadsGPR(ReadReg1, ReadReg2);
    if (WriteReg != 0 && (WriteReg == ReadReg1 || WriteReg == ReadReg2))
    {
        return true;
    }
    return false;
}

void R4300iInstruction::ReadsGPR(uint32_t & Reg1, uint32_t & Reg2) const
{
    uint32_t op = m_Instruction.op;

    if (op == R4300i_SPECIAL)
    {
        uint32_t fn = m_Instruction.funct;

        if (fn >= R4300i_SPECIAL_SLLV && fn <= R4300i_SPECIAL_SRAV || fn >= R4300i_SPECIAL_DSLLV && fn <= R4300i_SPECIAL_DSRAV || fn >= R4300i_SPECIAL_MULT && fn <= R4300i_SPECIAL_TNE)
        {
            Reg1 = m_Instruction.rs;
            Reg2 = m_Instruction.rt;
            return;
        }

        if (fn == R4300i_SPECIAL_MTLO || fn == R4300i_SPECIAL_MTHI || fn == R4300i_SPECIAL_JR || fn == R4300i_SPECIAL_JALR)
        {
            Reg1 = m_Instruction.rs;
            Reg2 = 0;
            return;
        }

        if (fn >= R4300i_SPECIAL_SLL && fn <= R4300i_SPECIAL_SRA || fn >= R4300i_SPECIAL_DSLL && fn <= R4300i_SPECIAL_DSRA32)
        {
            Reg1 = m_Instruction.rt;
            Reg2 = 0;
            return;
        }

        Reg1 = 0;
        Reg2 = 0;
        return;
    }

    if (op >= R4300i_SB && op <= R4300i_SWR || op == R4300i_SC || op == R4300i_SCD || op == R4300i_SD || op == R4300i_BEQ || op == R4300i_BEQL || op == R4300i_BNE || op == R4300i_BNEL ||
        op == R4300i_LWL || op == R4300i_LWR || op == R4300i_LDL || op == R4300i_LDR)
    {
        Reg1 = m_Instruction.rs;
        Reg2 = m_Instruction.rt;
        return;
    }

    if (op >= R4300i_BLEZL && op <= R4300i_LWU || op >= R4300i_BLEZ && op <= R4300i_XORI || op >= R4300i_CACHE && op <= R4300i_LD || op >= R4300i_SWC1 && op <= R4300i_SDC2 || op == R4300i_REGIMM)
    {
        Reg1 = m_Instruction.rs;
        Reg2 = 0;
        return;
    }

    if (op == R4300i_CP0 && (m_Instruction.fmt == R4300i_COP0_MT || m_Instruction.fmt == R4300i_COP0_DMT))
    {
        Reg1 = m_Instruction.rt;
        Reg2 = 0;
        return;
    }

    if (op == R4300i_CP1)
    {
        if (m_Instruction.fmt == R4300i_COP1_MT || m_Instruction.fmt == R4300i_COP1_DMT || m_Instruction.fmt == R4300i_COP1_CT)
        {
            Reg1 = m_Instruction.rt;
            Reg2 = 0;
            return;
        }
    }

    if (op == R4300i_CP2)
    {
        if (m_Instruction.fmt == R4300i_COP2_MT || m_Instruction.fmt == R4300i_COP2_DMT || m_Instruction.fmt == R4300i_COP2_CT)
        {
            Reg1 = m_Instruction.rt;
            Reg2 = 0;
            return;
        }
    }

    Reg1 = 0;
    Reg2 = 0;
}

int32_t R4300iInstruction::WritesGPR(void) const
{
    uint32_t op = m_Instruction.op;
    if (op == R4300i_SPECIAL)
    {
        uint32_t fn = m_Instruction.funct;
        if (fn >= R4300i_SPECIAL_SLL && fn <= R4300i_SPECIAL_SRAV || fn >= R4300i_SPECIAL_DSLLV && fn <= R4300i_SPECIAL_DSRAV || fn >= R4300i_SPECIAL_DIVU && fn <= R4300i_SPECIAL_DSUBU || fn >= R4300i_SPECIAL_DSLL && fn <= R4300i_SPECIAL_DSRA32 || fn == R4300i_SPECIAL_JALR || fn == R4300i_SPECIAL_MFLO || fn == R4300i_SPECIAL_MFHI)
        {
            return m_Instruction.rd;
        }
    }
    else if (op == R4300i_REGIMM)
    {
        if (m_Instruction.rt >= R4300i_REGIMM_BLTZAL && m_Instruction.rt <= R4300i_REGIMM_BGEZALL)
        {
            return 31; // RA
        }
    }
    else if (op >= R4300i_DADDI && op <= R4300i_LWU || op >= R4300i_ADDI && op <= R4300i_LUI || op == R4300i_LL || op == R4300i_LLD || op == R4300i_LD || op == R4300i_SC || op == R4300i_SCD)
    {
        return m_Instruction.rt;
    }
    else if (op == R4300i_CP0 && (m_Instruction.fmt == R4300i_COP0_MF || m_Instruction.fmt == R4300i_COP0_DMF))
    {
        return m_Instruction.rt;
    }
    else if (op == R4300i_CP1 && (m_Instruction.fmt == R4300i_COP1_MF || m_Instruction.fmt == R4300i_COP1_DMF || m_Instruction.fmt == R4300i_COP1_CF))
    {
        return m_Instruction.rt;
    }
    else if (op == R4300i_CP2 && (m_Instruction.fmt == R4300i_COP2_MF || m_Instruction.fmt == R4300i_COP2_DMF || m_Instruction.fmt == R4300i_COP2_CF))
    {
        return m_Instruction.rt;
    }

    if (op == R4300i_JAL)
    {
        return 31; // RA
    }
    return -1;
}

bool R4300iInstruction::ReadsHI() const
{
    return (m_Instruction.op == R4300i_SPECIAL && m_Instruction.funct == R4300i_SPECIAL_MFHI);
}

bool R4300iInstruction::ReadsLO() const
{
    return (m_Instruction.op == R4300i_SPECIAL && m_Instruction.funct == R4300i_SPECIAL_MFLO);
}

bool R4300iInstruction::WritesHI() const
{
    if (m_Instruction.op == R4300i_SPECIAL)
    {
        if (m_Instruction.funct == R4300i_SPECIAL_MTHI || m_Instruction.funct >= R4300i_SPECIAL_MULT && m_Instruction.funct <= R4300i_SPECIAL_DDIVU)
        {
            return true;
        }
    }
    return false;
}

bool R4300iInstruction::WritesLO() const
{
    if (m_Instruction.op == R4300i_SPECIAL)
    {
        if (m_Instruction.funct == R4300i_SPECIAL_MTLO || m_Instruction.funct >= R4300i_SPECIAL_MULT && m_Instruction.funct <= R4300i_SPECIAL_DDIVU)
        {
            return true;
        }
    }
    return false;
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
    switch (m_Instruction.op)
    {
    case R4300i_SPECIAL:
        DecodeSpecialName(Name, Param);
        break;
    case R4300i_REGIMM:
        DecodeRegImmName(Name, Param);
        break;
    case R4300i_J:
        Name = "J";
        Param = stdstr_f("0x%08X", (uint32_t)(m_Address & 0xF0000000) + (m_Instruction.target << 2));
        break;
    case R4300i_JAL:
        Name = "JAL";
        Param = stdstr_f("0x%08X", (uint32_t)(m_Address & 0xF0000000) + (m_Instruction.target << 2));
        break;
    case R4300i_BEQ:
        if (m_Instruction.rs == 0 && m_Instruction.rt == 0)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else if (m_Instruction.rs == 0 || m_Instruction.rt == 0)
        {
            Name = "BEQZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs == 0 ? m_Instruction.rt : m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BEQ";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_BNE:
        if ((m_Instruction.rs == 0) ^ (m_Instruction.rt == 0))
        {
            Name = "BNEZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs == 0 ? m_Instruction.rt : m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BNE";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_BLEZ:
        Name = "BLEZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_BGTZ:
        Name = "BGTZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_ADDI:
        Name = "ADDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_ADDIU:
        // Special case for stack
        Name = "ADDIU";
        if (m_Instruction.rt == 29)
        {
            short imm = (short)m_Instruction.immediate;
            Param = stdstr_f("%s, %s, %s0x%02X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], imm < 0 ? "-" : "", abs(imm));
        }
        else
        {
            Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        }
        break;
    case R4300i_SLTI:
        Name = "SLTI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_SLTIU:
        Name = "SLTIU";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_ANDI:
        Name = "ANDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_ORI:
        Name = "ORI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_XORI:
        Name = "XORI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_LUI:
        Name = "LUI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rt], m_Instruction.immediate);
        break;
    case R4300i_CP0:
        switch (m_Instruction.rs)
        {
        case R4300i_COP0_MF:
            Name = "MFC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iCop0Name[m_Instruction.rd]);
            break;
        case R4300i_COP1_DMF:
            Name = "DMFC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iCop0Name[m_Instruction.rd]);
            break;
        case R4300i_COP0_MT:
            Name = "MTC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iCop0Name[m_Instruction.rd]);
            break;
        case R4300i_COP0_DMT:
            Name = "DMTC0";
            Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iCop0Name[m_Instruction.rd]);
            break;
        default:
            if ((m_Instruction.rs & 0x10) != 0)
            {
                switch (m_Instruction.funct)
                {
                case R4300i_COP0_CO_TLBR: Name = "TLBR"; break;
                case R4300i_COP0_CO_TLBWI: Name = "TLBWI"; break;
                case R4300i_COP0_CO_TLBWR: Name = "TLBWR"; break;
                case R4300i_COP0_CO_TLBP: Name = "TLBP"; break;
                case R4300i_COP0_CO_ERET: Name = "ERET"; break;
                default:
                    Name = "UNKNOWN";
                    Param = stdstr_f("0x%08X", m_Instruction.Value);
                }
            }
            else
            {
                Name = "UNKNOWN";
                Param = stdstr_f("0x%08X", m_Instruction.Value);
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
        if (m_Instruction.rs == m_Instruction.rt)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else if ((m_Instruction.rs == 0) ^ (m_Instruction.rt == 0))
        {
            Name = "BEQZL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs == 0 ? m_Instruction.rt : m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BEQL";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_BNEL:
        if ((m_Instruction.rs == 0) ^ (m_Instruction.rt == 0))
        {
            Name = "BNEZL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs == 0 ? m_Instruction.rt : m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BNEL";
            Param = stdstr_f("%s, %s, 0x%08X", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_BLEZL:
        Name = "BLEZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_BGTZL:
        Name = "BGTZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_DADDI:
        Name = "DADDI";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_DADDIU:
        Name = "DADDIU";
        Param = stdstr_f("%s, %s, 0x%04X", R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_LDL:
        Name = "LDL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LDR:
        Name = "LDR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_RESERVED31:
        Name = "Reserved(31)";
        break;
    case R4300i_LB:
        Name = "LB";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LH:
        Name = "LH";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LWL:
        Name = "LWL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LW:
        Name = "LW";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LBU:
        Name = "LBU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LHU:
        Name = "LHU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LWR:
        Name = "LWR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LWU:
        Name = "LWU";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SB:
        Name = "SB";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SH:
        Name = "SH";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SWL:
        Name = "SWL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SW:
        Name = "SW";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SDL:
        Name = "SDL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SDR:
        Name = "SDR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SWR:
        Name = "SWR";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_CACHE:
        Name = "CACHE";
        Param = stdstr_f("%d, 0x%04X (%s)", m_Instruction.rt, m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LL:
        Name = "LL";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LWC1:
        Name = "LWC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LLD:
        Name = "LLD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LDC1:
        Name = "LDC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_LD:
        Name = "LD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SC:
        Name = "SC";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SWC1:
        Name = "SWC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SCD:
        Name = "SCD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SDC1:
        Name = "SDC1";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iFPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    case R4300i_SD:
        Name = "SD";
        Param = stdstr_f("%s, 0x%04X (%s)", R4300iGPRName[m_Instruction.rt], m_Instruction.offset, R4300iGPRName[m_Instruction.base]);
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", m_Instruction.Value);
    }
}

void R4300iInstruction::DecodeSpecialName(std::string & Name, std::string & Param) const
{
    switch (m_Instruction.funct)
    {
    case R4300i_SPECIAL_SLL:
        if (m_Instruction.Value != 0)
        {
            Name = "SLL";
            Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        }
        else
        {
            Name = "NOP";
        }
        break;
    case R4300i_SPECIAL_SRL:
        Name = "SRL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_SRA:
        Name = "SRA";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_SLLV:
        Name = "SLLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_SRLV:
        Name = "SRLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_SRAV:
        Name = "SRAV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_JR:
        Name = "JR";
        Param = R4300iGPRName[m_Instruction.rs];
        break;
    case R4300i_SPECIAL_JALR:
        Name = "JALR";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_SYSCALL:
        Name = "SYSCALL";
        Param = stdstr_f("0x%05X", m_Instruction.code);
        break;
    case R4300i_SPECIAL_BREAK:
        Name = "BREAK";
        Param = stdstr_f("0x%05X", m_Instruction.code);
        break;
    case R4300i_SPECIAL_SYNC:
        Name = "SYNC";
        break;
    case R4300i_SPECIAL_MFHI:
        Name = "MFHI";
        Param = R4300iGPRName[m_Instruction.rd];
        break;
    case R4300i_SPECIAL_MTHI:
        Name = "MTHI";
        Param = R4300iGPRName[m_Instruction.rs];
        break;
    case R4300i_SPECIAL_MFLO:
        Name = "MFLO";
        Param = R4300iGPRName[m_Instruction.rd];
        break;
    case R4300i_SPECIAL_MTLO:
        Name = "MTLO";
        Param = R4300iGPRName[m_Instruction.rs];
        break;
    case R4300i_SPECIAL_DSLLV:
        Name = "DSLLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_DSRLV:
        Name = "DSRLV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_DSRAV:
        Name = "DSRAV";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], R4300iGPRName[m_Instruction.rs]);
        break;
    case R4300i_SPECIAL_MULT:
        Name = "MULT";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_MULTU:
        Name = "MULTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DIV:
        Name = "DIV";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DIVU:
        Name = "DIVU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DMULT:
        Name = "DMULT";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DMULTU:
        Name = "DMULTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DDIV:
        Name = "DDIV";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DDIVU:
        Name = "DDIVU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_ADD:
        Name = "ADD";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_ADDU:
        Name = "ADDU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_SUB:
        Name = "SUB";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_SUBU:
        Name = "SUBU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_AND:
        Name = "AND";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_OR:
        Name = "OR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_XOR:
        Name = "XOR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_NOR:
        Name = "NOR";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_SLT:
        Name = "SLT";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_SLTU:
        Name = "SLTU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DADD:
        Name = "DADD";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DADDU:
        Name = "DADDU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DSUB:
        Name = "DSUB";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DSUBU:
        Name = "DSUBU";
        Param = stdstr_f("%s, %s, %s", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TGE:
        Name = "TGE";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TGEU:
        Name = "TGEU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TLT:
        Name = "TLT";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TLTU:
        Name = "TLTU";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TEQ:
        Name = "TEQ";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_TNE:
        Name = "TNE";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rs], R4300iGPRName[m_Instruction.rt]);
        break;
    case R4300i_SPECIAL_DSLL:
        Name = "DSLL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_DSRL:
        Name = "DSRL";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_DSRA:
        Name = "DSRA";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_DSLL32:
        Name = "DSLL32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_DSRL32:
        Name = "DSRL32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    case R4300i_SPECIAL_DSRA32:
        Name = "DSRA32";
        Param = stdstr_f("%s, %s, %d", R4300iGPRName[m_Instruction.rd], R4300iGPRName[m_Instruction.rt], m_Instruction.sa);
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", m_Instruction.Value);
    }
}

void R4300iInstruction::DecodeRegImmName(std::string & Name, std::string & Param) const
{
    switch (m_Instruction.rt)
    {
    case R4300i_REGIMM_BLTZ:
        Name = "BLTZ";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZ:
        if (m_Instruction.rs == 0)
        {
            Name = "B";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BGEZ";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_REGIMM_BLTZL:
        Name = "BLTZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZL:
        Name = "BGEZL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_REGIMM_TGEI:
        Name = "TGEI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_TGEIU:
        Name = "TGEIU";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_TLTI:
        Name = "TLTI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_TLTIU:
        Name = "TLTIU";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_TEQI:
        Name = "TEQI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_TNEI:
        Name = "TNEI";
        Param = stdstr_f("%s, 0x%04X", R4300iGPRName[m_Instruction.rs], m_Instruction.immediate);
        break;
    case R4300i_REGIMM_BLTZAL:
        Name = "BLTZAL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZAL:
        if (m_Instruction.rs == 0)
        {
            Name = "BAL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        else
        {
            Name = "BGEZAL";
            Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        }
        break;
    case R4300i_REGIMM_BLTZALL:
        Name = "BLTZALL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    case R4300i_REGIMM_BGEZALL:
        Name = "BGEZALL";
        Param = stdstr_f("%s, 0x%08X", R4300iGPRName[m_Instruction.rs], (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
        break;
    default:
        Name = "UNKNOWN";
        Param = stdstr_f("0x%08X", m_Instruction.Value);
    }
}

void R4300iInstruction::DecodeCop1Name(std::string & Name, std::string & Param) const
{
    switch (m_Instruction.fmt)
    {
    case R4300i_COP1_MF:
        Name = "MFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRName[m_Instruction.fs]);
        break;
    case R4300i_COP1_DMF:
        Name = "DMFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRName[m_Instruction.fs]);
        break;
    case R4300i_COP1_CF:
        Name = "CFC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRCtrlName[m_Instruction.fs]);
        break;
    case R4300i_COP1_MT:
        Name = "MTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRName[m_Instruction.fs]);
        break;
    case R4300i_COP1_DMT:
        Name = "DMTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRName[m_Instruction.fs]);
        break;
    case R4300i_COP1_CT:
        Name = "CTC1";
        Param = stdstr_f("%s, %s", R4300iGPRName[m_Instruction.rt], R4300iFPRCtrlName[m_Instruction.fs]);
        break;
    case R4300i_COP1_BC:
        switch (m_Instruction.ft)
        {
        case R4300i_COP1_BC_BCF:
            Name = "BC1F";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCT:
            Name = "BC1T";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCFL:
            Name = "BC1FL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
            break;
        case R4300i_COP1_BC_BCTL:
            Name = "BC1TL";
            Param = stdstr_f("0x%08X", (uint32_t)(m_Address + ((int16_t)m_Instruction.offset << 2) + 4));
            break;
        default:
            Name = "UNKNOWN COP1";
            Param = stdstr_f("0x%08X", m_Instruction.Value);
        }
        break;
    case R4300i_COP1_S:
    case R4300i_COP1_D:
    case R4300i_COP1_W:
    case R4300i_COP1_L:
        switch (m_Instruction.funct)
        {
        case R4300i_COP1_FUNCT_ADD:
            Name = stdstr_f("ADD.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_SUB:
            Name = stdstr_f("SUB.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_MUL:
            Name = stdstr_f("MUL.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_DIV:
            Name = stdstr_f("DIV.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_SQRT:
            Name = stdstr_f("SQRT.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_ABS:
            Name = stdstr_f("ABS.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_MOV:
            Name = stdstr_f("MOV.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_NEG:
            Name = stdstr_f("NEG.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_ROUND_L:
            Name = stdstr_f("ROUND.L.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_TRUNC_L:
            Name = stdstr_f("TRUNC.L.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CEIL_L:
            Name = stdstr_f("CEIL.L.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_FLOOR_L:
            Name = stdstr_f("FLOOR.L.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_ROUND_W:
            Name = stdstr_f("ROUND.W.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_TRUNC_W:
            Name = stdstr_f("TRUNC.W.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CEIL_W:
            Name = stdstr_f("CEIL.W.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_FLOOR_W:
            Name = stdstr_f("FLOOR.W.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_S:
            Name = stdstr_f("CVT.S.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_D:
            Name = stdstr_f("CVT.D.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_W:
            Name = stdstr_f("CVT.W.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_CVT_L:
            Name = stdstr_f("CVT.L.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fd], R4300iFPRName[m_Instruction.fs]);
            break;
        case R4300i_COP1_FUNCT_C_F:
            Name = stdstr_f("C.F.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_UN:
            Name = stdstr_f("C.UN.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_EQ:
            Name = stdstr_f("C.EQ.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_UEQ:
            Name = stdstr_f("C.UEQ.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_OLT:
            Name = stdstr_f("C.OLT.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_ULT:
            Name = stdstr_f("C.ULT.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_OLE:
            Name = stdstr_f("C.OLE.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_ULE:
            Name = stdstr_f("C.ULE.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_SF:
            Name = stdstr_f("C.SF.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGLE:
            Name = stdstr_f("C.NGLE.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_SEQ:
            Name = stdstr_f("C.SEQ.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGL:
            Name = stdstr_f("C.NGL.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_LT:
            Name = stdstr_f("C.LT.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGE:
            Name = stdstr_f("C.NGE.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_LE:
            Name = stdstr_f("C.LE.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        case R4300i_COP1_FUNCT_C_NGT:
            Name = stdstr_f("C.NGT.%s", FPR_Type(m_Instruction.fmt));
            Param = stdstr_f("%s, %s", R4300iFPRName[m_Instruction.fs], R4300iFPRName[m_Instruction.ft]);
            break;
        default:
            Name = "UNKNOWN COP1";
            Param = stdstr_f("0x%08X", m_Instruction.Value);
        }
        break;
    default:
        Name = "UNKNOWN COP1";
        Param = stdstr_f("0x%08X", m_Instruction.Value);
    }
}

void R4300iInstruction::DecodeCop2Name(std::string & Name, std::string & Param) const
{
    switch (m_Instruction.fmt)
    {
    case R4300i_COP2_MF:
        Name = "MFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    case R4300i_COP2_DMF:
        Name = "DMFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    case R4300i_COP2_CF:
        Name = "CFC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    case R4300i_COP2_MT:
        Name = "MTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    case R4300i_COP2_DMT:
        Name = "DMTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    case R4300i_COP2_CT:
        Name = "CTC2";
        Param = stdstr_f("%s, R%d", R4300iGPRName[m_Instruction.rt], m_Instruction.fs);
        break;
    default:
        Name = "Reserved(CP2)";
    }
}
