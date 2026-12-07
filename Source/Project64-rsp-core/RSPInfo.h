#include <Project64-plugin-spec/Rsp.h>

class CHle;

extern RSP_INFO RSPInfo;
extern RSP_CALLBACKS * g_RspCallbacks;

void InitilizeRSP(RSP_INFO & Rsp_Info);
void RspPluginLoaded(void);
void RspRomOpened(void);
void RspRomClosed(void);
void RspSetCallbacks(RSP_CALLBACKS * Callbacks);
void FreeRSP(void);