#pragma once

#include "MainWindow.h"
#include <Project64-core/N64System/SystemGlobals.h>
#include <Project64-core/Settings.h>
#include <windows.h>

class RomInformation
{
    bool const m_DeleteRomInfo;
    bool const m_DeleteDiskInfo;
    stdstr const m_FileName;
    CN64Rom * m_pRomInfo;
    CN64Disk * m_pDiskInfo;

    static DWORD CALLBACK RomInfoProc(HWND, DWORD, WPARAM, LPARAM);

public:
    RomInformation(const char * RomFile);
    RomInformation(CN64Rom * RomInfo);
    RomInformation(CN64Disk * DiskInfo);
    ~RomInformation();

    void DisplayInformation(HWND hParent) const;
};
