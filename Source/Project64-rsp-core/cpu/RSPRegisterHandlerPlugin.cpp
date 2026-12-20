#include "RSPRegisterHandlerPlugin.h"
#include "RSPCpu.h"
#include "RSPRegisters.h"
#include <Common/Util.h>
#include <Project64-rsp-core/RSPInfo.h>
#include <Project64-rsp-core/Recompiler/RspRecompilerCPU-x86.h>
#include <Project64-rsp-core/cpu/RspMemory.h>
#include <Project64-rsp-core/cpu/RspSystem.h>

RSPRegisterHandlerPlugin::RSPRegisterHandlerPlugin(CRSPSystem & System) :
    RSPRegisterHandler(System),
    m_System(System)
{
}

uint32_t & RSPRegisterHandlerPlugin::PendingSPMemAddr()
{
    return m_PendingSPMemAddr;
}

uint32_t & RSPRegisterHandlerPlugin::PendingSPDramAddr()
{
    return m_PendingSPDramAddr;
}

uint32_t RSPRegisterHandlerPlugin::ReadCop0Reg(uint32_t Reg)
{
    uint32_t Value = g_RspCallbacks->ReadCop0Reg(Reg);
    CheckHalt();
    return Value;
}

static bool HoldsSemaphore = false;
static bool BreakPending = false;
static uint32_t BreakSignals = 0;

uint32_t RSPRegisterHandlerPlugin::ReadSemaphore(void)
{
    uint32_t Semaphore = *RSPInfo.SP_SEMAPHORE_REG;
    if (Semaphore == 0)
    {
        Semaphore = pjutil::AtomicExchange(RSPInfo.SP_SEMAPHORE_REG, 1);
        HoldsSemaphore = Semaphore == 0;
    }
    if (Semaphore != 0)
    {
        g_RspCallbacks->SemaphoreBusy();
    }
    CheckHalt();
    return Semaphore;
}

void RSPRegisterHandlerPlugin::AcquireSemaphore(void)
{
    while (ReadSemaphore() != 0)
    {
    }
}

void RSPRegisterHandlerPlugin::ReleaseSemaphore(void)
{
    HoldsSemaphore = false;
    *RSPInfo.SP_SEMAPHORE_REG = 0;
}

void RSPRegisterHandlerPlugin::WriteCop0Reg(uint32_t Reg, uint32_t Value)
{
    if (Reg == 7)
    {
        ReleaseSemaphore();
        CheckHalt();
        return;
    }
    if (HoldsSemaphore && Reg <= RSPRegister_WR_LEN)
    {
        WriteReg((RSPRegister)Reg, Value);
        CheckHalt();
        return;
    }
    if (Reg == RSPRegister_MEM_ADDR)
    {
        m_PendingSPMemAddr = Value;
    }
    g_RspCallbacks->WriteCop0Reg(Reg, Value);
    if (Reg == RSPRegister_RD_LEN)
    {
        uint32_t MemAddr = g_RspCallbacks->ReadCop0Reg(RSPRegister_MEM_ADDR);
        DmaReadDone((MemAddr & 0xFFF) != 0 ? (MemAddr & 0xFFF) : 0x1000);
    }
    CheckHalt();
}

void RSPRegisterHandlerPlugin::Break(uint32_t SetSignals)
{
    BreakPending = true;
    BreakSignals |= SetSignals;
    RSP_Running = false;
}

void RspTaskDone(void)
{
    HoldsSemaphore = false;
    if (!BreakPending)
    {
        return;
    }
    uint32_t SetStatus = 0;
    for (uint32_t Signal = 0; Signal < 8; Signal++)
    {
        if ((BreakSignals & (SP_STATUS_SIG0 << Signal)) != 0)
        {
            SetStatus |= SP_SET_SIG0 << (Signal * 2);
        }
    }
    if (SetStatus != 0)
    {
        g_RspCallbacks->WriteCop0Reg(RSPRegister_STATUS, SetStatus);
    }
    BreakPending = false;
    BreakSignals = 0;
    g_RspCallbacks->Break();
}

void RSPRegisterHandlerPlugin::CheckHalt(void)
{
    if ((*RSPInfo.SP_STATUS_REG & SP_STATUS_HALT) != 0)
    {
        RSP_Running = false;
    }
}

void RSPRegisterHandlerPlugin::ClearSPInterrupt(void)
{
    *RSPInfo.MI_INTR_REG &= ~MI_INTR_SP;
}

void RSPRegisterHandlerPlugin::SetSPInterrupt(void)
{
    *RSPInfo.MI_INTR_REG |= MI_INTR_SP;
    RSPInfo.CheckInterrupts();
    RSP_Running = false;
}

void RSPRegisterHandlerPlugin::SetHalt(void)
{
    RSP_Running = false;
}

void RSPRegisterHandlerPlugin::DmaReadDone(uint32_t End)
{
#if defined(__i386__) || defined(_M_IX86)
    if (CPUMethod() == RSPCpuMethod::Recompiler && (*RSPInfo.SP_MEM_ADDR_REG & 0x1000) != 0)
    {
        m_System.m_Recompiler.SetJumpTable(End);
    }
#else
    End = End;
#endif
}
