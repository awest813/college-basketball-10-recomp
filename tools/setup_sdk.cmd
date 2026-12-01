@echo off
rem Gets and builds everything the game's build needs, beside this project's folder:
rem   ..\rexglue-sdk-src  the ReXGlue SDK v0.11.0 with its submodules, and patches\*.patch applied
rem   ..\vulkan-deps      Vulkan-Headers and Vulkan-Loader v1.4.363 and VMA v3.3.0, built into
rem                       ..\vulkan-deps\prefix (skipped when VULKAN_SDK names a LunarG SDK)
rem then builds and installs the SDK (tools\build_sdk.cmd). A step already done is skipped, so
rem after a failure fix the cause and run it again.
rem Usage: setup_sdk.cmd [jobs] [release|debug|relwithdebinfo|all]   (as tools\build_sdk.cmd)
setlocal
set "HERE=%~dp0"
for %%d in ("%~dp0..\..") do set "TOP=%%~fd"
set "SDK=%TOP%\rexglue-sdk-src"
set "DEPS=%TOP%\vulkan-deps"
where git >nul 2>nul || (
  echo git was not found. Install it: winget install Git.Git
  exit /b 1
)
rem The tools first, so a missing one stops this before the downloads.
call "%HERE%vcvars.cmd" || exit /b 1
call "%HERE%check_tools.cmd" || exit /b 1

if exist "%SDK%\CMakeLists.txt" goto have_sdk
echo Cloning the ReXGlue SDK v0.11.0 into %SDK%
git clone --branch v0.11.0 --recurse-submodules https://github.com/rexglue/rexglue-sdk.git "%SDK%" || exit /b 1
:have_sdk
git -C "%SDK%" submodule update --init --recursive || exit /b 1
call :patches || exit /b 1

if defined VULKAN_SDK goto build_sdk
if exist "%DEPS%\prefix\include\vulkan\vulkan.h" if exist "%DEPS%\prefix\include\vma\vk_mem_alloc.h" if exist "%DEPS%\prefix\lib\vulkan-1.lib" goto build_sdk
call :clone Vulkan-Headers https://github.com/KhronosGroup/Vulkan-Headers.git v1.4.363 || exit /b 1
call :clone Vulkan-Loader https://github.com/KhronosGroup/Vulkan-Loader.git v1.4.363 || exit /b 1
call :clone VulkanMemoryAllocator https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git v3.3.0 || exit /b 1
call "%HERE%build_vulkan_deps.cmd" || exit /b 1

:build_sdk
call "%HERE%build_sdk.cmd" %*
exit /b %ERRORLEVEL%

rem :patches  applies patches\*.patch to the SDK, or says they are in already. Their combined
rem result is built from v0.11.0 in a scratch index and compared with the SDK source as a whole:
rem patches that change the same lines cannot be checked one by one (a second run failed on a
rem patch whose lines a later one had changed again). The tree applied is kept in .git, so an
rem update that adds or changes patches can start again from v0.11.0 without losing anything.
:patches
set "GITDIR="
for /f "delims=" %%g in ('git -C "%SDK%" rev-parse --absolute-git-dir') do set "GITDIR=%%g"
if not defined GITDIR exit /b 1
set "GITDIR=%GITDIR:/=\%"
set "NCAABB10_INDEX=%GITDIR%\ncaabb10-index"
set "STAMP=%GITDIR%\ncaabb10-patched"
if exist "%NCAABB10_INDEX%" del "%NCAABB10_INDEX%"
set "GIT_INDEX_FILE=%NCAABB10_INDEX%"
git -C "%SDK%" read-tree v0.11.0 || goto patches_failed
for %%p in ("%HERE%..\patches\rexglue-sdk-0.11.0-*.patch") do (
  git -C "%SDK%" apply --cached "%%~fp" || (
    echo %%~nxp does not apply to v0.11.0.
    goto patches_failed
  )
)
set "WANT="
for /f %%t in ('git -C "%SDK%" write-tree') do set "WANT=%%t"
set "GIT_INDEX_FILE="
del "%NCAABB10_INDEX%"
if not defined WANT exit /b 1
git -C "%SDK%" diff --quiet %WANT% -- 2>nul && (
  echo The SDK patches are applied already.
  > "%STAMP%" echo %WANT%
  exit /b 0
)
git -C "%SDK%" diff --quiet v0.11.0 -- 2>nul && goto patches_apply
set "OLD="
if exist "%STAMP%" set /p OLD=<"%STAMP%"
if not defined OLD goto patches_foreign
git -C "%SDK%" diff --quiet %OLD% -- 2>nul || goto patches_foreign
echo Replacing the SDK patches an earlier run applied with the current ones.
git -C "%SDK%" checkout v0.11.0 -- . || exit /b 1
:patches_apply
for %%p in ("%HERE%..\patches\rexglue-sdk-0.11.0-*.patch") do (
  git -C "%SDK%" apply "%%~fp" || (
    echo %%~nxp does not apply.
    exit /b 1
  )
  echo Applied: %%~nxp
)
> "%STAMP%" echo %WANT%
exit /b 0
:patches_foreign
echo The SDK source in %SDK% is neither v0.11.0 nor v0.11.0 with the patches this script
echo applied ^(an older set of them, or changes of your own^). To start over from v0.11.0, which
echo drops those changes: git -C "%SDK%" checkout v0.11.0 -- .
echo Then run this again.
exit /b 1
:patches_failed
set "GIT_INDEX_FILE="
if exist "%NCAABB10_INDEX%" del "%NCAABB10_INDEX%"
exit /b 1

rem :clone <folder> <url> <tag>  shallow clone of one tag into ..\vulkan-deps, unless it is there.
:clone
if exist "%DEPS%\%~1\CMakeLists.txt" exit /b 0
if exist "%DEPS%\%~1\include" exit /b 0
echo Cloning %~1 %~3 into %DEPS%\%~1
git clone --depth 1 --branch %~3 %~2 "%DEPS%\%~1"
exit /b %ERRORLEVEL%
