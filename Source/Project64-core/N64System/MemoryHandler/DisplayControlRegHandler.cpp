#include "stdafx.h"

#include "SPRegistersHandler.h"
#include <Project64-core\N64System\Mips\Register.h>
#include <Project64-core\N64System\N64System.h>
#include <Project64-core\N64System\SystemGlobals.h>
#include <Project64-core\Plugins\GFXPlugin.h>
#include <Project64-core\Plugins\Plugin.h>

DisplayControlRegHandler::DisplayControlRegHandler(CN64System & N64System, CPlugins * Plugins, CRegisters & Reg, CriticalSection & RegistersCS) :
    DisplayControlReg(Reg.m_Display_ControlReg),
    SPRegistersReg(Reg.m_SigProcessor_Interface),
    m_System(N64System),
    m_Plugins(Plugins),
    m_PC(Reg.m_PROGRAM_COUNTER),
    m_RegistersCS(RegistersCS),
    m_RspAccess(false)
{
}

bool DisplayControlRegHandler::Read32(uint32_t Address, uint32_t & Value)
{
    {
        CGuard Guard(m_RegistersCS);
        Value = ReadRegister(Address);
    }

    if (g_LogSettings.generateLog && g_LogSettings.logDpcRegisters)
    {
        switch (Address & 0x1FFFFFFF)
        {
        case 0x04100000: LogMessage("%016llX: read from DPC_START_REG (%08X)", m_PC, Value); break;
        case 0x04100004: LogMessage("%016llX: read from DPC_END_REG (%08X)", m_PC, Value); break;
        case 0x04100008: LogMessage("%016llX: read from DPC_CURRENT_REG (%08X)", m_PC, Value); break;
        case 0x0410000C: LogMessage("%016llX: read from DPC_STATUS_REG (%08X)", m_PC, Value); break;
        case 0x04100010: LogMessage("%016llX: read from DPC_CLOCK_REG (%08X)", m_PC, Value); break;
        case 0x04100014: LogMessage("%016llX: read from DPC_BUFBUSY_REG (%08X)", m_PC, Value); break;
        case 0x04100018: LogMessage("%016llX: read from DPC_PIPEBUSY_REG (%08X)", m_PC, Value); break;
        case 0x0410001C: LogMessage("%016llX: read from DPC_TMEM_REG (%08X)", m_PC, Value); break;
        default:
            if (g_DebugSettings.haveDebugger)
            {
                g_Notify->BreakPoint(__FILE__, __LINE__);
            }
        }
    }
    return true;
}

bool DisplayControlRegHandler::Write32(uint32_t Address, uint32_t Value, uint32_t Mask)
{
    if (g_LogSettings.generateLog && g_LogSettings.logDpcRegisters)
    {
        switch (Address & 0x1FFFFFFF)
        {
        case 0x04100000: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_START_REG", m_PC, Value, Mask); break;
        case 0x04100004: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_END_REG", m_PC, Value, Mask); break;
        case 0x04100008: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_CURRENT_REG", m_PC, Value, Mask); break;
        case 0x0410000C: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_STATUS_REG", m_PC, Value, Mask); break;
        case 0x04100010: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_CLOCK_REG", m_PC, Value, Mask); break;
        case 0x04100014: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_BUFBUSY_REG", m_PC, Value, Mask); break;
        case 0x04100018: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_PIPEBUSY_REG", m_PC, Value, Mask); break;
        case 0x0410001C: LogMessage("%016llX: Writing 0x%08X (Mask: 0x%08X) to DPC_TMEM_REG", m_PC, Value, Mask); break;
        default:
            if (g_DebugSettings.haveDebugger)
            {
                g_Notify->BreakPoint(__FILE__, __LINE__);
            }
        }
    }

    CGuard Guard(m_RegistersCS);
    WriteRegister(Address, Value, Mask);
    return true;
}

uint32_t DisplayControlRegHandler::RspReadReg(uint32_t Reg)
{
    CGuard Guard(m_RegistersCS);
    return ReadRegister(0x04100000 | (Reg << 2));
}

void DisplayControlRegHandler::RspWriteReg(uint32_t Reg, uint32_t Value)
{
    CGuard Guard(m_RegistersCS);
    m_RspAccess = true;
    WriteRegister(0x04100000 | (Reg << 2), Value, 0xFFFFFFFF);
    m_RspAccess = false;
}

void DisplayControlRegHandler::RspProcessRdpList(void)
{
    CGuard Guard(m_RegistersCS);
    ProcessRDPList();
}

uint32_t DisplayControlRegHandler::ReadRegister(uint32_t Address)
{
    switch (Address & 0x1FFFFFFF)
    {
    case 0x04100000: return DPC_START_REG;
    case 0x04100004: return DPC_END_REG;
    case 0x04100008: return DPC_CURRENT_REG;
    case 0x0410000C: return DPC_STATUS_REG;
    case 0x04100010: return DPC_CLOCK_REG;
    case 0x04100014: return DPC_BUFBUSY_REG;
    case 0x04100018: return DPC_PIPEBUSY_REG;
    case 0x0410001C: return DPC_TMEM_REG;
    }
    if (g_DebugSettings.haveDebugger)
    {
        g_Notify->BreakPoint(__FILE__, __LINE__);
    }
    return 0;
}

void DisplayControlRegHandler::WriteRegister(uint32_t Address, uint32_t Value, uint32_t Mask)
{
    uint32_t MaskedValue = Value & Mask;
    switch (Address & 0x1FFFFFFF)
    {
    case 0x04100000:
        if ((DPC_STATUS_REG & DPC_STATUS_START_VALID) == 0)
        {
            DPC_START_REG = MaskedValue & 0xFFFFF8;
            DPC_STATUS_REG |= DPC_STATUS_START_VALID;
        }
        break;
    case 0x04100004:
        DPC_END_REG = MaskedValue & 0xFFFFF8;
        if (DPC_STATUS_REG & DPC_STATUS_START_VALID)
        {
            DPC_CURRENT_REG = DPC_START_REG;
            DPC_STATUS_REG &= ~DPC_STATUS_START_VALID;
        }
        RequestRDPList();
        break;
        //case 0x04100008: g_Reg->DPC_CURRENT_REG = Value; break;
    case 0x0410000C:
        if ((MaskedValue & DPC_CLR_XBUS_DMEM_DMA) != 0 && (Value & DPC_SET_XBUS_DMEM_DMA) == 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_XBUS_DMEM_DMA;
        }
        if ((MaskedValue & DPC_SET_XBUS_DMEM_DMA) != 0 && (Value & DPC_CLR_XBUS_DMEM_DMA) == 0)
        {
            DPC_STATUS_REG |= DPC_STATUS_XBUS_DMEM_DMA;
        }
        if ((MaskedValue & DPC_CLR_FREEZE) != 0 && (Value & DPC_SET_FREEZE) == 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_FREEZE;
            RequestRDPList();
        }
        if ((MaskedValue & DPC_SET_FREEZE) != 0 && (Value & DPC_CLR_FREEZE) == 0)
        {
            DPC_STATUS_REG |= DPC_STATUS_FREEZE;
        }
        if ((MaskedValue & DPC_CLR_FLUSH) != 0 && (Value & DPC_SET_FLUSH) == 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_FLUSH;
        }
        if ((MaskedValue & DPC_SET_FLUSH) != 0 && (Value & DPC_CLR_FLUSH) == 0)
        {
            DPC_STATUS_REG |= DPC_STATUS_FLUSH;
        }
        if ((MaskedValue & DPC_CLR_TMEM_CTR) != 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_TMEM_BUSY;
        }
        if ((MaskedValue & DPC_CLR_PIPE_CTR) != 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_PIPE_BUSY;
        }
        if ((MaskedValue & DPC_CLR_CMD_CTR) != 0)
        {
            DPC_STATUS_REG &= ~DPC_STATUS_CMD_BUSY;
        }
        if ((MaskedValue & DPC_CLR_FREEZE) != 0 && !m_RspAccess)
        {
            if ((SP_STATUS_REG & SP_STATUS_HALT) == 0)
            {
                if ((SP_STATUS_REG & SP_STATUS_BROKE) == 0)
                {
                    m_Plugins->RSP()->RunRSP();
                }
            }
        }
        break;
    default:
        if (g_DebugSettings.haveDebugger)
        {
            g_Notify->BreakPoint(__FILE__, __LINE__);
        }
    }
}

void DisplayControlRegHandler::RequestRDPList(void)
{
    if (m_RspAccess)
    {
        m_System.ExternalEvent(SysEvent_RspProcessRdpList);
        return;
    }
    ProcessRDPList();
}

void DisplayControlRegHandler::ProcessRDPList(void)
{
    if ((DPC_STATUS_REG & DPC_STATUS_FREEZE) != 0)
    {
        return;
    }
    DPC_STATUS_REG |= DPC_STATUS_PIPE_BUSY | DPC_STATUS_START_GCLK;
    if (DPC_END_REG > DPC_CURRENT_REG && m_Plugins->Gfx()->ProcessRDPList != nullptr)
    {
        m_Plugins->Gfx()->ProcessRDPList();
    }
    DPC_STATUS_REG |= DPC_STATUS_CBUF_READY;
}
