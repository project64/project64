#include "ExitInfo.h"
#include "CodeBlock.h"
#include <Project64-core/Notification.h>

CExitInfo::CExitInfo(CCodeBlock & CodeBlock) :
    ID(0),
    TargetPC(0),
    ExitRegSet(CodeBlock, CodeBlock.RecompilerOps()->Assembler())
{
#if defined(__i386__) || defined(_M_IX86)
    JumpLabel = CodeBlock.RecompilerOps()->Assembler().newLabel();
#else
    g_Notify->BreakPoint(__FILE__, __LINE__);
#endif
}
