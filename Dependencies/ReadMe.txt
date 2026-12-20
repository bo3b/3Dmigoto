===============================================================================
geo-11 / 3DMigoto Release Package
===============================================================================

PACKAGE LAYOUT
--------------
  x32\              Standard 32-bit files (copy contents into a 32-bit game folder)
  x64\              Standard 64-bit files (copy contents into a 64-bit game folder)
  loader\x32\       32-bit alternate loaders (dll_loader.dll, 3DMigoto Loader.exe)
  loader\x64\       64-bit alternate loaders (dll_loader.dll, 3DMigoto Loader.exe)
  cmd_Decompiler\   Command-line shader decompiler / disassembler / assembler


STANDARD INSTALL
----------------
Copy the contents of either x32\ or x64\ (matching the game's executable
architecture) into the same directory as the game's .exe file:
  d3d11.dll, nvapi.dll / nvapi64.dll, d3dx.ini, d3dxdm.ini, Uninstall.bat,
  and ShaderFixes\

To uninstall, run Uninstall.bat inside the game folder.


-------------------------------------------------------------------------------
HOW TO USE dll_loader.dll  (loader\x32\ or loader\x64\)
-------------------------------------------------------------------------------
Some games have unusual startup sequences that load dxgi.dll or a
d3dcompiler_*.dll before geo-11's d3d11.dll, which prevents geo-11 from hooking
properly. dll_loader.dll is a universal proxy loader that forces Windows to load
geo-11's d3d11.dll immediately, then forwards all calls to the real system DLL.

Steps:
  1. Install geo-11 normally (x32\ or x64\ contents in the game's .exe folder).
  2. Copy dll_loader.dll from loader\x32\ or loader\x64\ (matching the game)
     into that same game folder alongside d3d11.dll and d3dx.ini.
  3. Rename dll_loader.dll to whichever DLL the game loads early:
       - dxgi.dll                                (most common)
       - d3dcompiler_47.dll or d3dcompiler_46.dll
       - d3dcompiler_40.dll .. d3dcompiler_43.dll
       - d3dcompiler_33.dll .. d3dcompiler_39.dll

Notes:
  - Calls are forwarded to the matching DLL in System32 (or SysWOW64 for 32-bit
    games). If the exact d3dcompiler version is not installed (for example,
    d3dcompiler_46.dll on Windows 10/11), it falls back to d3dcompiler_47.dll.
  - You can rename separate copies to more than one name if a game needs it.
  - When [Logging] calls=1 is set in d3dx.ini, the loader writes a separate log
    named <renamed>_log.txt (for example, dxgi_log.txt). Check that file for
    the line "d3d11.dll loaded from: ..." to confirm geo-11's d3d11.dll won.
  - Removed as part of Uninstall.bat


-------------------------------------------------------------------------------
HOW TO USE 3DMigoto Loader.exe  (loader\x32\ or loader\x64\)
-------------------------------------------------------------------------------
Use 3DMigoto Loader.exe when dropping d3d11.dll into the game folder does not
work (for example, launchers, protected install directories, or games that
ignore local proxy DLLs). It injects geo-11 from a separate folder.

Steps:
  1. Choose loader\x32\ or loader\x64\ to match the game executable.
  2. Copy d3d11.dll and d3dx.ini (plus ShaderFixes\, d3dxdm.ini, and
     nvapi.dll / nvapi64.dll as needed) into the same folder as
     3DMigoto Loader.exe. This folder can live anywhere outside the game folder.
  3. Open d3dx.ini in that loader folder and configure the [Loader] section:
       target = \GameFolder\Game.exe
           (Required. Executable name, or partial path + exe name to avoid
            matching the wrong process.)
       module = d3d11.dll
           (Optional. DLL in the loader folder to inject. Try renaming the DLL
            to 3dmigoto.dll and setting module = 3dmigoto.dll if d3d11.dll
            causes conflicts.)
       launch = Game.exe
           (Optional. Automatically launch the game; also accepts steam://
            URLs such as steam://run/838380/.)
       require_admin = true
           (Optional. Elevate the loader for games that run as administrator.)
       delay = 20
           (Optional. Wait extra seconds after confirming injection, useful for
            games that respawn themselves. Set to -1 to disable auto-exit.)
  4. Run 3DMigoto Loader.exe, then launch the game (or let launch= start it).


-------------------------------------------------------------------------------
HOW TO USE cmd_Decompiler.exe  (cmd_Decompiler\)
-------------------------------------------------------------------------------
cmd_Decompiler.exe is a command-line tool for decompiling, disassembling,
validating, and reassembling compiled DX11 shader binaries. Run it from
Command Prompt or PowerShell (double-clicking it will immediately exit).

Usage:
  cmd_Decompiler.exe [OPTION] FILE...

Options:
  -D, --decompile              Decompile binary shaders to HLSL
  -d, --disassemble,
      --disassemble-flugan     Disassemble binary shaders (Flugan's format)
  -x, --disassemble-hexdump    Disassemble intermixed with raw hex codes
                               (implies --disassemble-flugan)
      --disassemble-ms         Disassemble with Microsoft's disassembler
  -6, --disassemble-46         Apply d3dcompiler_46-style formatting patch
  -16, --patch-cb-offsets      Replace constant buffer byte offsets with indices
  -a, --assemble               Assemble shaders with Flugan's assembler
      --copy-reflection FILE   Copy reflection and signature sections from FILE
                               when assembling
  -V, --validate               Run validation pass after decompile / disassemble
      --lenient                Ignore certain section mismatches in validation
  -S, --stop-on-failure        Stop processing remaining files on first error
  -v, --verbose                Verbose debugging output
      --help, --usage          Show help text
      --version                Show version number

Examples:
  cmd_Decompiler.exe -D shader.bin
  cmd_Decompiler.exe -d shader.bin
  cmd_Decompiler.exe -a shader.asm
  cmd_Decompiler.exe -a --copy-reflection original.bin edited.asm
