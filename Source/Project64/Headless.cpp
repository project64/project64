#include "Headless.h"
#include <Common/StdString.h>
#include <Common/path.h>
#include <Project64-core/AppInit.h>
#include <Project64-core/N64System/N64System.h>
#include <Project64-core/N64System/SystemGlobals.h>
#include <Project64-core/Plugins/Plugin.h>
#include <Project64-core/Settings.h>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <windows.h>

namespace
{
enum HeadlessExitCode
{
    HeadlessExit_Finished = 0,
    HeadlessExit_Failed = 1,
    HeadlessExit_TimedOut = 2,
};

const UINT WM_HEADLESS_RESET_PLUGINS = WM_APP + 1;
const DWORD MessagePumpIntervalMs = 10;

bool PumpMessages(void)
{
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            return true;
        }
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return false;
}

HANDLE OpenStdOut(void)
{
    HANDLE StdOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (StdOut != nullptr && StdOut != INVALID_HANDLE_VALUE)
    {
        return StdOut;
    }
    if (!AttachConsole(ATTACH_PARENT_PROCESS))
    {
        return INVALID_HANDLE_VALUE;
    }
    return CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
}

class HeadlessNotification :
    public CNotification
{
public:
    HeadlessNotification() :
        m_StdOut(OpenStdOut()),
        m_ExitTextSeen(false),
        m_ErrorSeen(false)
    {
    }

    void SetExitText(const std::string & ExitText)
    {
        m_ExitText = ExitText;
    }

    bool HasExitText(void) const
    {
        return !m_ExitText.empty();
    }

    bool ExitTextSeen(void) const
    {
        return m_ExitTextSeen;
    }

    bool ErrorSeen(void) const
    {
        return m_ErrorSeen;
    }

    void DisplayError(const char * Message) const override
    {
        WriteMessage("error", Message);
        m_ErrorSeen = true;
    }

    void DisplayError(LanguageStringID StringID) const override
    {
        DisplayError(g_Lang->GetString(StringID).c_str());
    }

    void FatalError(const char * Message) const override
    {
        WriteMessage("fatal error", Message);
        ExitProcess(HeadlessExit_Failed);
    }

    void FatalError(LanguageStringID StringID) const override
    {
        FatalError(g_Lang->GetString(StringID).c_str());
    }

    void DisplayWarning(const char * Message) const override
    {
        WriteMessage("warning", Message);
    }

    void DisplayWarning(LanguageStringID StringID) const override
    {
        DisplayWarning(g_Lang->GetString(StringID).c_str());
    }

    void DisplayMessage(int /*DisplayTime*/, const char * Message) const override
    {
        WriteMessage("message", Message);
    }

    void DisplayMessage(int DisplayTime, LanguageStringID StringID) const override
    {
        DisplayMessage(DisplayTime, g_Lang->GetString(StringID).c_str());
    }

    void DisplayMessage2(const char * /*Message*/) const override
    {
    }

    bool AskYesNoQuestion(const char * Question) const override
    {
        WriteMessage("answered no to", Question);
        return false;
    }

    void BreakPoint(const char * FileName, int32_t LineNumber) override
    {
        WriteMessage("break point", stdstr_f("%s:%d", FileName, LineNumber).c_str());
        ExitProcess(HeadlessExit_Failed);
    }

    void ISViewerOutput(const char * Text, size_t Length) const override
    {
        Write(Text, Length);
        if (HasExitText() && std::string(Text, Length).find(m_ExitText) != std::string::npos)
        {
            m_ExitTextSeen = true;
        }
    }

    void AppInitDone(void) override
    {
    }

    bool ProcessGuiMessages(void) const override
    {
        return PumpMessages();
    }

    void ChangeFullScreen(void) const override
    {
    }

private:
    void WriteMessage(const char * Kind, const char * Message) const
    {
        stdstr_f Line("Project64 %s: %s\n", Kind, Message);
        Write(Line.c_str(), Line.length());
    }

    void Write(const char * Text, size_t Length) const
    {
        std::lock_guard<std::mutex> Guard(m_WriteLock);
        DWORD Written = 0;
        WriteFile(m_StdOut, Text, (DWORD)Length, &Written, nullptr);
    }

    HANDLE m_StdOut;
    std::string m_ExitText;
    mutable std::atomic<bool> m_ExitTextSeen;
    mutable std::atomic<bool> m_ErrorSeen;
    mutable std::mutex m_WriteLock;
};

class HeadlessWindow :
    public RenderWindow
{
public:
    HeadlessWindow()
    {
        WNDCLASSW WindowClass = {};
        WindowClass.lpfnWndProc = WindowProc;
        WindowClass.hInstance = GetModuleHandle(nullptr);
        WindowClass.lpszClassName = L"Project64Headless";
        RegisterClassW(&WindowClass);
        m_hWnd = CreateWindowW(WindowClass.lpszClassName, L"Project64", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 640, 480, nullptr, nullptr, WindowClass.hInstance, nullptr);
    }

    ~HeadlessWindow()
    {
        DestroyWindow(m_hWnd);
    }

    bool ResetPluginsInUiThread(CPlugins * Plugins, CN64System * System) override
    {
        return SendMessage(m_hWnd, WM_HEADLESS_RESET_PLUGINS, (WPARAM)Plugins, (LPARAM)System) != 0;
    }

    void * GetWindowHandle(void) const override
    {
        return m_hWnd;
    }

    void * GetStatusBar(void) const override
    {
        return nullptr;
    }

    void * GetModuleInstance(void) const override
    {
        return GetModuleHandle(nullptr);
    }

private:
    static LRESULT CALLBACK WindowProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
    {
        if (Msg == WM_HEADLESS_RESET_PLUGINS)
        {
            CPlugins * Plugins = (CPlugins *)wParam;
            return Plugins->Reset((CN64System *)lParam) ? 1 : 0;
        }
        return DefWindowProc(hWnd, Msg, wParam, lParam);
    }

    HWND m_hWnd;
};

int WaitForRomToFinish(const HeadlessNotification & Notification)
{
    typedef std::chrono::steady_clock Clock;
    const Clock::time_point Deadline = Clock::now() + std::chrono::seconds(g_Settings->LoadDword(Cmd_TimeoutSeconds));
    bool CpuStarted = false;
    for (;;)
    {
        if (PumpMessages())
        {
            return HeadlessExit_Failed;
        }
        if (Notification.ExitTextSeen())
        {
            return HeadlessExit_Finished;
        }
        if (Notification.ErrorSeen())
        {
            return HeadlessExit_Failed;
        }
        bool CpuRunning = g_Settings->LoadBool(GameRunning_CPU_Running);
        if (CpuStarted && !CpuRunning)
        {
            return Notification.HasExitText() ? HeadlessExit_Failed : HeadlessExit_Finished;
        }
        CpuStarted = CpuStarted || CpuRunning;
        if (Clock::now() >= Deadline)
        {
            return HeadlessExit_TimedOut;
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, MessagePumpIntervalMs, QS_ALLINPUT);
    }
}

int RunRom(HeadlessNotification & Notification)
{
    stdstr RomFile = g_Settings->LoadStringVal(Cmd_RomFile);
    if (RomFile.empty())
    {
        Notification.DisplayError("no ROM file given");
        return HeadlessExit_Failed;
    }
    if (!CN64System::RunFileImage(RomFile.c_str()))
    {
        Notification.DisplayError(stdstr_f("failed to run %s", RomFile.c_str()).c_str());
        return HeadlessExit_Failed;
    }
    int ExitCode = WaitForRomToFinish(Notification);
    if (ExitCode == HeadlessExit_TimedOut)
    {
        Notification.DisplayError(stdstr_f("timed out after %d seconds", g_Settings->LoadDword(Cmd_TimeoutSeconds)).c_str());
    }
    return ExitCode;
}
} // namespace

bool IsHeadlessCommandLine(int argc, char ** argv)
{
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--headless") == 0)
        {
            return true;
        }
    }
    return false;
}

int RunHeadless(int argc, char ** argv)
{
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    HeadlessNotification Notification;
    HeadlessWindow Window;
    int ExitCode = HeadlessExit_Failed;
    CoInitialize(nullptr);
    if (AppInit(&Notification, CPath(CPath::MODULE_DIRECTORY), argc, argv))
    {
        Notification.SetExitText(g_Settings->LoadStringVal(Cmd_ExitOnText));
        g_Plugins->SetRenderWindows(&Window, &Window);
        ExitCode = RunRom(Notification);
        CN64System::CloseSystem();
    }
    else
    {
        Notification.DisplayError("invalid command line");
    }
    AppCleanup();
    CoUninitialize();
    return ExitCode;
}
