#pragma once
#include "Base.h"

typedef struct _RSP_INFO
{
    void * hInst;
    int MemoryBswaped;    // If this is set to TRUE, then the memory has been pre-bswap'd on a DWORD (32-bit) boundary
    uint8_t * HEADER;
    uint8_t * RDRAM;
    uint8_t * DMEM;
    uint8_t * IMEM;

    uint32_t * MI_INTR_REG;

    uint32_t * SP_MEM_ADDR_REG;
    uint32_t * SP_DRAM_ADDR_REG;
    uint32_t * SP_RD_LEN_REG;
    uint32_t * SP_WR_LEN_REG;
    uint32_t * SP_STATUS_REG;
    uint32_t * SP_DMA_FULL_REG;
    uint32_t * SP_DMA_BUSY_REG;
    uint32_t * SP_PC_REG;
    uint32_t * SP_SEMAPHORE_REG;

    uint32_t * DPC_START_REG;
    uint32_t * DPC_END_REG;
    uint32_t * DPC_CURRENT_REG;
    uint32_t * DPC_STATUS_REG;
    uint32_t * DPC_CLOCK_REG;
    uint32_t * DPC_BUFBUSY_REG;
    uint32_t * DPC_PIPEBUSY_REG;
    uint32_t * DPC_TMEM_REG;

    void(*CheckInterrupts)(void);
    void(*ProcessDList)(void);
    void(*ProcessAList)(void);
    void(*ProcessRdpList)(void);
    void(*ShowCFB)(void);
} RSP_INFO;

typedef struct {
    void(*UpdateBreakPoints)(void);
    void(*UpdateMemory)(void);
    void(*UpdateR4300iRegisters)(void);
    void(*Enter_BPoint_Window)(void);
    void(*Enter_R4300i_Commands_Window)(void);
    void(*Enter_R4300i_Register_Window)(void);
    void(*Enter_RSP_Commands_Window) (void);
    void(*Enter_Memory_Window)(void);
} DEBUG_INFO;

typedef struct {
    long left, top, right, bottom;
} rectangle; // <windows.h> equivalent: RECT

typedef struct 
{
    void * hdc;
    int32_t fErase;
    rectangle rcPaint;
    int32_t fRestore;
    int32_t fIncUpdate;
    uint8_t rgbReserved[32];
} window_paint; // <windows.h> equivalent: PAINTSTRUCT

typedef struct 
{
    // Menu
    // Items should have an ID between 5001 and 5100
    void * hRSPMenu;
    void(*ProcessMenuItem) (int32_t ID);

    // Breakpoints
    int UseBPoints;
    char BPPanelName[20];
    void(*Add_BPoint)(void);
    void(*CreateBPPanel)(void * hDlg, rectangle rcBox);
    void(*HideBPPanel)(void);
    void(*PaintBPPanel)(window_paint ps);
    void(*ShowBPPanel)(void);
    void(*RefreshBpoints)(void * hList);
    void(*RemoveBpoint)(void * hList, int index);
    void(*RemoveAllBpoint)(void);

    // RSP command window
    void(*Enter_RSP_Commands_Window) (void);
} RSPDEBUG_INFO;

// Optional: the emulator passes callbacks when it runs DoRspCycles on its own thread, and nullptr
// when it goes back to running it on the emulation thread. While set, the RSP must write the SP
// and DPC registers (COP0) and signal BREAK through the callbacks, so the emulator is the only
// thing changing them. Other registers can still be read through RSP_INFO.
// SP_SEMAPHORE is taken with an atomic exchange of 1 and released by writing 0, both directly
// through RSP_INFO. While the RSP holds it, the RSP owns the SP DMA registers and can write them
// and run the DMA itself.
// Each time the RSP reads SP_SEMAPHORE and finds it taken it must call SemaphoreBusy. The RSP is
// then waiting on the CPU, so the emulator can hold it back to keep its polling in step with
// emulated CPU time.
// Reg is the RSP COP0 register number (0-7 SP, 8-15 DPC)
typedef struct
{
    uint32_t Size; // sizeof(RSP_CALLBACKS)
    uint32_t(*ReadCop0Reg)(uint32_t Reg);
    void(*WriteCop0Reg)(uint32_t Reg, uint32_t Value);
    void(*Break)(void);
    void(*SemaphoreBusy)(void);
} RSP_CALLBACKS;

EXPORT uint32_t DoRspCycles(uint32_t Cycles);
EXPORT void GetRspDebugInfo(RSPDEBUG_INFO * DebugInfo);
EXPORT void InitiateRSP(RSP_INFO Rsp_Info, uint32_t * CycleCount);
EXPORT void InitiateRSPDebugger(DEBUG_INFO Debug_Info);
EXPORT void EnableDebugging(int Enabled);
EXPORT void SetRspCallbacks(RSP_CALLBACKS * Callbacks);
