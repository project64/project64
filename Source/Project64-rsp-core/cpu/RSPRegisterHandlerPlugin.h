#pragma once
#include "RSPRegisterHandler.h"
#include <Project64-rsp-core/Settings/RspSettings.h>

class CRSPSystem;

void RspTaskDone(void);

class RSPRegisterHandlerPlugin :
    public RSPRegisterHandler,
    private CRSPSettings
{
public:
    RSPRegisterHandlerPlugin(CRSPSystem & System);

    uint32_t & PendingSPMemAddr();
    uint32_t & PendingSPDramAddr();

    uint32_t ReadCop0Reg(uint32_t Reg);
    uint32_t ReadSemaphore(void);
    void AcquireSemaphore(void);
    void ReleaseSemaphore(void);
    void WriteCop0Reg(uint32_t Reg, uint32_t Value);
    void Break(uint32_t SetSignals);

private:
    void CheckHalt(void);
    void ClearSPInterrupt(void);
    void SetSPInterrupt(void);
    void SetHalt(void);
    void DmaReadDone(uint32_t End);

    CRSPSystem & m_System;
};
