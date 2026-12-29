@ECHO OFF
SETLOCAL

set BuildMode=Release
if /I "%~1" == "debug" set BuildMode=Debug

set Platform=Win32
if /I "%~2" == "x64" set Platform=x64

for %%i in ("%~dp0..\..") do set base_dir=%%~fi

set VSWHERE="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist %VSWHERE% (
	echo can not find the Visual Studio installer
	goto :EndErr
)

set MSBUILD=
for /f "usebackq delims=" %%i in (`%VSWHERE% -version [17.0^,18.0^) -latest -products * -requires Microsoft.Component.MSBuild Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find MSBuild\**\Bin\MSBuild.exe`) do if not defined MSBUILD set MSBUILD="%%i"
if not defined MSBUILD (
	echo can not find Visual Studio 2022 with the C++ tools
	goto :EndErr
)

%MSBUILD% "%base_dir%\Project64.sln" -t:Rebuild -p:Configuration=%BuildMode% -p:Platform=%Platform% -m -v:minimal -nologo
set Result=%ERRORLEVEL%
echo Done - ERRORLEVEL: %Result%
IF %Result% NEQ 0 goto :EndErr

echo Build ok
ENDLOCAL
exit /B 0

:EndErr
echo Build failed
ENDLOCAL
exit /B 1
