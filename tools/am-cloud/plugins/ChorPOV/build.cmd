@echo off
setlocal
cd /d "%~dp0"
if not "%~1"=="" set "AMSdkRoot=%~f1"
if not defined AMSdkRoot set "AMSdkRoot=%~dp0..\SDK\V19_5"
if not exist "%AMSdkRoot%\Include\SDK\Entry.h" (
 echo Pass the path to the SDK V19_5 folder as the first argument.
 exit /b 1
)
where msbuild >nul 2>&1
if errorlevel 1 (
 echo Run from a Visual Studio 2022 Developer Command Prompt.
 exit /b 1
)
msbuild ChorPOV.vcxproj /t:Rebuild /p:Configuration=Release /p:Platform=x64 /p:OutDir=Release\ /p:AMSdkRoot="%AMSdkRoot%"
if errorlevel 1 exit /b 1
if not exist "Release\ChorPOV_64.hxt" exit /b 1
echo Built Release\ChorPOV_64.hxt
