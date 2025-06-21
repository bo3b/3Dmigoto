@echo off

SET script_path=%~dp0
if exist %script_path%\CopyToGamesLocal.bat (
	CALL %script_path%\CopyToGamesLocal.bat %1 %2
	exit
)

if "%username%" NEQ "bo3b" exit
REM The below is Bo3b's setup, but can serve as a template for CopyToGamesLocal.bat

if %2=="amd64" GOTO Copyx64

:Copyx86
@echo on

REM Build timing note: debug, 2nd build: 36 seconds, i7-9600K, WD S770, 32G RAM.
REM Build timing note: debug, 2nd build: 20 seconds, 9800X3D, WD X850, 64G RAM.
REM Build timing note: release, 2nd build: 58 seconds, i7-9600K, WD S770, 32G RAM.
REM Build timing note: release, 2nd build: 37 seconds, 9800X3D, WD X850, 64G RAM.

REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\Assassin's Creed 3\"  /F /Y /S
xcopy /C "%1*.*" "C:\games\Assassin's Creed IV Black Flag\"  /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\Saints Row IV\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\Saints Row the Third\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\F.E.A.R. 3\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\DefenseGrid2\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\DiRT Rally\" /F /Y /S
REM xcopy /C "%1*.*" "W:\Games\DARQ\" /F /Y /S

REM Works with hooking
xcopy /C "%1*.*" "C:\Program Files\Epic Games\AlienIsolation\" /F /Y /S
xcopy /C "%1*.*" "C:\Program Files (x86)\Steam\steamapps\common\Alien Isolation\" /F /Y /S


exit


:Copyx64
@echo on

REM Build timing note: debug, 2nd build: 38 seconds, i7-9600K, WD S770, 32G RAM.
REM Build timing note: debug, 2nd build: 20 seconds, 9800X3D, WD X850, 64G RAM.
REM Build timing note: release, 2nd build: 65 seconds, i7-9600K, WD S770, 32G RAM.
REM Build timing note: release, 2nd build: 36 seconds, 9800X3D, WD X850, 64G RAM.

echo 
REM xcopy /C "%1*.*" "W:\Games\Far Cry 4\bin\" /F /Y /S
REM xcopy /C "%1*.*" "W:\Games\The Crew (Worldwide)\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\Call of Duty Ghosts\"  /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\Project CARS\" /F /Y /S
REM xcopy /C "%1*.*" "W:\Games\Watch_Dogs\bin"  /F /Y /S

REM Works with hooking
xcopy /C "%1*.*" "C:\Program Files (x86)\GOG Galaxy\Games\INSIDE\" /F /Y /S
REM xcopy /C "%1*.*" "W:\Games\Obduction\"  /F /Y /S

REM xcopy /C "%1*.*" "G:\uPlay\Tom Clancy's The Division\" /F /Y /S

REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\ShadowOfMordor\x64\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\SteamApps\common\NieRAutomata\" /F /Y /S

REM CreateDeviceAndSwapChain
xcopy /C "%1*.*" "C:\Program Files (x86)\Steam\steamapps\common\Headlander\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\steamapps\common\Control\" /F /Y /S

REM CreateSwapChainForHwnd
REM xcopy /C "%1*.*" "W:\Games\Batman - The Telltale Series\" /F /Y /S
xcopy /C "%1*.*" "C:\Program Files (x86)\Steam\steamapps\common\BlackTheFall\" /F /Y /S

REM dxgi->CreateSwapChain - UE4
REM xcopy /C "%1*.*" "W:\SteamLibrary\steamapps\common\Little Nightmares\Atlas\Binaries\Win64\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\steamapps\common\FlameInTheFlood\RiverGame\Binaries\Win64\" /F /Y /S
REM dxgi->CreateSwapChain
REM xcopy /C "%1*.*" "W:\Games\The Witcher 3 Wild Hunt\bin\x64\" /F /Y /S
REM xcopy /C "%1*.*" "W:\SteamLibrary\steamapps\common\Prey\Binaries\Danielle\x64\Release\" /F /Y /S
xcopy /C "%1*.*" "C:\Program Files (x86)\Ubisoft\Ubisoft Game Launcher\games\Assassin's Creed Syndicate\" /F /Y /S

xcopy /C "%1*.*" "C:\Program Files (x86)\GOG Galaxy\Games\The Planet Crafter\" /F /Y /S
