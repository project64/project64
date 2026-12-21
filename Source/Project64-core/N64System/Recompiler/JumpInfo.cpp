#include "JumpInfo.h"
#include "CodeBlock.h"

CJumpInfo::CJumpInfo(CCodeBlock & CodeBlock) :
    RegSet(CodeBlock, CodeBlock.RecompilerOps()->Assembler())
{
    TargetPC = (uint32_t)-1;
    JumpPC = (uint32_t)-1;
    LinkAddress = (uint32_t)-1;
    BranchLabel = "";
    FallThrough = false;
    PermLoop = false;
    DoneDelaySlot = false;
    Reason = ExitReason_Normal;
}
