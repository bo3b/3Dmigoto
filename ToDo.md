# Rename_Reformat StyleGuide Audit ToDo

Audit baseline: `Rename_Reformat` at `d50b6c821` against `StyleGuide.md` across active projects (`DirectX11`, `Assembler`, `HLSLDecompiler`, `DirectXGI`, `Injector`, `NVAPI`, and root shared files). `BinaryDecompiler` and `ThirdPartyLibs` are intentionally excluded.

## Already Clean
- [x] `using namespace std` removed across all headers and `.cpp` files (0 remaining).
- [x] `= {0}` initializers eliminated (0 remaining).
- [x] Macro renames (`LOG_INFO`, `INI_WARNING`, `HOOK_DEBUG`, `ENTER_CRITICAL_SECTION`, etc.) complete across active projects (1 stray `#ifdef` in `util.h:44`, listed below).
- [x] `Assembler` project passes `clang-format` with 0 hunks.

---

## 1. Formatting (`clang-format` & Whitespace)

### Unformatted files in `DirectX11/`
- [ ] `DirectX11/CommandList.cpp` (747 hunks, 84 tab lines)
- [ ] `DirectX11/FrameAnalysis.cpp` (458 hunks)
- [ ] `DirectX11/ResourceHash.cpp` (149 hunks, 315 tab lines)
- [ ] `DirectX11/FrameAnalysis.hpp` (146 hunks)
- [ ] `DirectX11/NVProfile.cpp` (144 hunks)
- [ ] `DirectX11/CommandList.hpp` (117 hunks, 65 tab lines)
- [ ] `DirectX11/ShaderRegex.cpp` (79 hunks)
- [ ] `DirectX11/Input.cpp` (61 hunks)
- [ ] `DirectX11/Profiling.cpp` (49 hunks)
- [ ] `DirectX11/Globals.h` (47 hunks, 21 tab lines)
- [ ] `DirectX11/ResourceHash.hpp` (40 hunks)
- [ ] `DirectX11/Input.hpp` (40 hunks)
- [ ] `DirectX11/DLLMainHook.cpp` (23 hunks)
- [ ] `DirectX11/Profiling.hpp` (17 hunks)
- [ ] `DirectX11/ShaderRegex.hpp` (9 hunks)
- [ ] `DirectX11/DrawCallInfo.h` (4 hunks)
- [ ] `DirectX11/IniHandler.h` (3 hunks)
- [ ] `DirectX11/NVProfile.h` (2 hunks)
- [ ] `DirectX11/DLLMainHook.h` (1 hunk)

### Unformatted files in other active projects
- [ ] `HLSLDecompiler/DecompileHLSL.cpp` (524 hunks, 557 tab lines)
- [ ] `HLSLDecompiler/cmd_Decompiler/cmd_Decompiler.cpp` (83 hunks)
- [ ] `HLSLDecompiler/DecompileHLSL.h` (6 hunks)
- [ ] `NVAPI/DllMain.cpp` (201 hunks)
- [ ] `DirectXGI/DXGIWrapper.cpp` (59 hunks)
- [ ] `DirectXGI/DXGIWrapper.h` (1 hunk)
- [ ] `Injector/Injector.cpp` (45 hunks)
- [ ] `version.h` (9 hunks)

### Minor `clang-format` drift on previously formatted files
- [ ] `util.cpp` (18 hunks, 79 tab lines)
- [ ] `DirectX11/D3D11Wrapper.cpp` (14 hunks, 4 tab lines)
- [ ] `DirectX11/HookedDXGI.cpp` (6 hunks, 18 tab lines)
- [ ] `iid.cpp` (5 hunks)
- [ ] `DirectX11/Override.cpp` (5 hunks)
- [ ] `DirectX11/IniHandler.cpp` (4 hunks, 16 tab lines)
- [ ] `DirectX11/HackerDXGI.cpp` (2 hunks, 6 tab lines)
- [ ] 1-hunk drift: `DirectX11/Cursor.cpp`, `DirectX11/HackerDevice.cpp`, `DirectX11/Hunting.cpp`, `DirectX11/Overlay.cpp`, `nvstereo.h`, `shader.h`, `util.h`, `Injector/stdafx.h`, `HLSLDecompiler/cmd_Decompiler/stdafx.h`

### Remaining tabs (10 files, 1,165 lines total — cleared by `clang-format`)
- [ ] Verify 0 remaining tabs after formatting pass (`DecompileHLSL.cpp`, `ResourceHash.cpp`, `CommandList.cpp`, `util.cpp`, `CommandList.hpp`, `Globals.h`, `HookedDXGI.cpp`, `IniHandler.cpp`, `HackerDXGI.cpp`, `D3D11Wrapper.cpp`).

---

## 2. Naming & Refactoring

- [ ] **Restore and unify `m*` member variable convention** (decided `12-13-26`: forward AI-assisted commits at tip — no rebase/revert of `#30–#36`):
  - Restore `mCamelCase` on all class members (objects and primitives like `float`/`bool`/`UINT`) where stripped in `HackerDevice`, `HackerContext`, `HackerDXGI`, `CommandList`, `Overlay`, and `Override`.
  - Keep existing `m*` in `DirectX11/Globals.h` (93 defs, ~570+ refs across `DirectX11/`), `HLSLDecompiler/DecompileHLSL.cpp` (729 refs), and `nvstereo.h` (73 refs); flag and fix any remaining non-`m*` class members via `.clang-tidy`.
  - `.clang-tidy` now enforces `MemberCase` & `ClassMemberCase: CamelCase` + `Prefix: m` (VS2026 / LLVM 22.1.3).
- [ ] **Clean up stray rebase/macro bugs from `merge_2`**:
  - `util.h:44`: `#ifdef EnterCriticalSectionPretty` -> `#ifdef ENTER_CRITICAL_SECTION` (already fixed on geo-11 `master-merge`, still needs fixing on `Rename_Reformat`).
  - `DirectX11/IniHandler.cpp` (`ParseIniPreamble`, inside `if (!_wcsicmp(key.c_str(), L"condition"))`): remove duplicate stray `LOG_INFO("        condition = false, skipping \"%S\"\n", ini_namespace->c_str());` accidentally pasted during the `a943c4031` rebase (always logs before `check_include_condition` runs, and duplicates the real `if (!ret)` log inside `check_include_condition`). Fix on `Rename_Reformat` so geo-11 picks it up on later merge.
- [ ] **Rename remaining CamelCase free functions to `lower_snake_case`**:
  - `DirectX11/ResourceHash.cpp` (38 — e.g. `TexBindFlags`, `TexCPUFlags`, `TexMiscFlags`, `StrResourceDesc`, `LogResourceDesc*`)
  - `NVAPI/DllMain.cpp` (9 helpers like `EnableOverride`, `EnableStereoActiveTracking`, `EnableConvergenceTracking`, `EnableSeparationTracking`, `EnableEyeSeparationTracking`, `ResetStereoActiveTracking`; keep the 4 COM exports `DllCanUnloadNow`/`DllGetClassObject`/`DllRegisterServer`/`DllUnregisterServer`)
  - `HLSLDecompiler/cmd_Decompiler/cmd_Decompiler.cpp` (7 — `PrintHelp`, `PrintVersion`, `DisassembleMS`, `DisassembleFlugan`, `Decompile`, `ReadInput`, `WriteOutput`)
  - `DirectX11/Input.cpp` (6 — `SwitchToXinpuGetStateEx`, `RegisterKeyBinding`, `RegisterIniKeyBinding`, `ClearKeyBindings`, `CheckForegroundWindow`, `DispatchInputEvents`)
  - `DirectXGI/DXGIWrapper.cpp` (2 internal — `InitializeDLL`, `InitDXGI`; keep `OpenAdapter10`/`OpenAdapter10_2`)
  - `DirectX11/NVProfile.cpp` (`Install3DMigotoDriverProfileW`)
  - `HLSLDecompiler/DecompileHLSL.cpp` (`DecompileBinaryHLSL`)
- [ ] **Rename remaining CamelCase `struct`s to `lower_snake_case`** (excluding `Enum_Name_t` and `IID_name` which are in `StructIgnoredRegexp`):
  - `DirectX11/DrawCallInfo.h`: `DrawCallInfo`
  - `DirectX11/Input.cpp`: `XInputState_t`
  - `DirectX11/NVProfile.cpp`: `NVStereoSetting`
  - `DirectX11/Profiling.hpp`: `State`
  - `DirectX11/ResourceHash.hpp`: `ResourceHandleInfo`, `CopySubresourceRegionContamination`, `FuzzyMatchResourceDescLess`
  - `DirectX11/ShaderRegex.cpp`: `ShaderRegexCacheHeader`
  - `HLSLDecompiler/DecompileHLSL.h`: `DecompilerSettings`, `ParseParameters`
  - `HLSLDecompiler/DecompileHLSL.cpp`: `BufferEntry`, `ConstantValue`
  - `Injector/Injector.cpp`: `LANGANDCODEPAGE`
  - `nvstereo.h`: `D3D9Type`, `D3D10Type`
- [ ] **Standardize enums to `enum class` in `lower_snake_case`** (25 remaining across active projects; `overlay::log` and `profiling::mode` already match):
  - Convert plain `enum DataType` (`HLSLDecompiler/DecompileHLSL.cpp:58`) to `enum class data_type`.
  - Rename 24 `enum class` types to `lower_snake_case`: `CommandList.hpp` (9), `ResourceHash.hpp` (4), `Hunting.hpp` (3), `IniHandler.h` (2), `Override.hpp` (2 — also drop stray `const` on lines 20 & 36), `DrawCallInfo.h`, `FrameAnalysis.hpp`, `Globals.h`, `HackerDXGI.hpp`, `HackerDevice.hpp`, `ShaderRegex.hpp`.
- [ ] **Remove SAL annotations and `STDMETHODIMP` from `.cpp` files** (keep in `.hpp` with `// clang-format off` where needed):
  - `DirectX11/FrameAnalysis.cpp` (30)
  - `DirectX11/ResourceHash.cpp` (14)
  - `DirectXGI/DXGIWrapper.cpp` (5)
  - `DirectX11/DLLMainHook.cpp` (3)
  - `DirectX11/HookedDXGI.cpp` (3)

---

## 3. Headers & `using` Directives

- [ ] **Add missing `#pragma once`**:
  - `Injector/Injector.h`
- [ ] **Replace remaining `using namespace` in `.cpp` files**:
  - `DirectX11/Input.cpp`: `using namespace overlay`
  - `DirectX11/Overlay.cpp`: `using namespace DirectX`
- [ ] **Replace remaining inline common `std::` in `.cpp` files with `using std::...;`** (14 hits):
  - `DirectX11/IniHandler.cpp` (3), `HLSLDecompiler/DecompileHLSL.cpp` (3), `DirectX11/Lock.cpp` (2), `DirectX11/NVProfile.cpp` (2), `Injector/Injector.cpp` (2), `NVAPI/DllMain.cpp` (2).
- [ ] **Replace deprecated C headers (`<stdio.h>` -> `<cstdio>`)**:
  - `Assembler/Assembler.cpp`, `HLSLDecompiler/DecompileHLSL.cpp`, `HLSLDecompiler/cmd_Decompiler/cmd_Decompiler.cpp`.
- [ ] **Switch system / SDK / vendor includes from `"..."` to `<...>`** (36 hits across 20 files):
  - `"D3D11.h"` / `"DXGI.h"` / `"nvapi.h"` / DirectXTK headers (`"WICTextureLoader.h"`, `"DirectXMath.h"`, `"CommonStates.h"`, `"SimpleMath.h"`, `"SpriteBatch.h"`, `"SpriteFont.h"`) in: `CommandList.cpp`, `CommandList.hpp`, `D3D11Wrapper.cpp`, `DLLMainHook.cpp`, `FrameAnalysis.cpp`, `HackerContext.cpp`, `HackerDevice.cpp`, `HookedDXGI.cpp`, `Hunting.cpp`, `IniHandler.h`, `NVProfile.cpp`, `NVProfile.h`, `Overlay.cpp`, `Overlay.hpp`, `Override.cpp`, `Profiling.cpp`, `Profiling.hpp`, `DirectXGI/DXGIWrapper.cpp`, `NVAPI/DllMain.cpp`, `nvstereo.h`.
- [x] **Decide on remaining 28 `.h` files**: Keep `.h` for C-style / non-class headers; `.hpp` is only for headers defining C++ classes (26 of 28 have no class definitions; only `Assembler/Assembler.h` has `AssemblerParseError` and NVIDIA-derived `nvstereo.h` has `ParamTextureManager`). Clarify this `.h` vs `.hpp` rule in `StyleGuide.md`.

---

## 4. Modern C++ & Comments

- [ ] **Replace pointer `NULL` with `nullptr`** (623 total `NULL` occurrences across active projects; keep `NULL` only where DX11 API usage intends it):
  - Heaviest files: `DirectX11/CommandList.cpp` (290), `DirectX11/FrameAnalysis.cpp` (122), `DirectX11/CommandList.hpp` (28), `HLSLDecompiler/DecompileHLSL.cpp` (20), `DirectX11/ShaderRegex.cpp` (19), `DirectXGI/DXGIWrapper.cpp` (18), `Injector/Injector.cpp` (17), `util.cpp` (12), `DirectX11/HackerDevice.cpp` (11), `DirectX11/NVProfile.cpp` (11), `cmd_Decompiler.cpp` (11), `DirectX11/ResourceHash.cpp` (10), plus smaller counts in 19 other files.
- [ ] **Replace `auto` outside `for` loops with explicit types** (40 occurrences):
  - `Assembler/Assembler.cpp` (15), `DirectX11/CommandList.cpp` (12), `Assembler/Shaders.cpp` (3), `DirectX11/CommandList.hpp` (2), `DirectX11/Lock.cpp` (2), and 1 each in `HookedContext.cpp`, `IniHandler.cpp`, `Profiling.cpp`, `Profiling.hpp`, `ShaderRegex.cpp`, `util.cpp`.
- [ ] **Convert `FIXME` comments to `TODO`** (70 occurrences across 17 files):
  - `Assembler/Assembler.cpp` (15), `DirectX11/CommandList.cpp` (13), `HLSLDecompiler/DecompileHLSL.cpp` (12), `DirectX11/IniHandler.cpp` (6), `iid.cpp` (4), `DirectX11/FrameAnalysis.cpp` (3), `DirectX11/HookedDXGI.cpp` (3), `DirectX11/ShaderRegex.cpp` (3), `DirectX11/HackerDevice.cpp` (2), `util.cpp` (2), and 1 each in `DLLMainHook.cpp`, `HackerDXGI.cpp`, `NVProfile.cpp`, `Overlay.cpp`, `Override.cpp`, `cmd_Decompiler.cpp`, `NVAPI/DllMain.cpp`.

---

## 5. Tooling, Project Config & Housekeeping

- [x] **Fix `.clang-tidy` line 40 regex typo**: `StereoEye}creationMode` in `ParameterIgnoredRegexp` removed (already listed earlier in the regex).
- [x] **Require `m*` prefix and `lower_case` enums in `.clang-tidy`**: Set `MemberCase`/`ClassMemberCase: CamelCase` + `MemberPrefix`/`ClassMemberPrefix: m`, and `EnumCase: lower_case`; verified with VS2026 `clang-tidy` (LLVM 22.1.3).
- [x] **Decide on `.clang-format` `SortIncludes`**: Kept `false` (using Google style + VS2026 optimize include graph).
- [ ] **Revisit `struct` member squiggles in `.clang-tidy`**: LLVM 22.1.3 has no `StructMember*` option (open upstream `llvm/llvm-project#156285`), so `MemberPrefix: m` also flags plain `struct` fields; decide later on `NOLINT`/`NOLINTBEGIN` vs splitting `PrivateMember`/`ProtectedMember`/`PublicMember`.
- [ ] **Update `DirectXGI/DirectXGI.vcxproj`**: Missing `<LanguageStandard>stdcpp17</LanguageStandard>` and uses `WindowsTargetPlatformVersion=10.0` (all other 5 active projects use `stdcpp17` + `10.0.19041.0`).
- [ ] **Enable `<EnableClangTidyCodeAnalysis>true</EnableClangTidyCodeAnalysis>`** on `Assembler`, `cmd_Decompiler`, `DirectXGI`, `Injector`, and `NVAPI` if desired (currently only set on `DirectX11.vcxproj`).
- [ ] **Update `.git-blame-ignore-revs`** with hashes of all remaining pure formatting/whitespace commits plus the old `#30–#36` `m*` removal commits and the forward `m*` restore commit(s) before finalizing `1.5`.
- [ ] **Decide on Github Action unified between 3Dmigot and geo-11**. :
- [ ] **Decide fate of legacy subprojects**:
  - `DirectX9` (87 files): Has unchecked broken ReSharper renames from `018c55e81` and 2 old log macros.
  - `DirectX10` (15 files): Untouched by reformatting/renaming.
- [ ] **Docs & repo cleanup**:
  - Remove or consolidate `refactoring_list.txt` (duplicates the checklist in `StyleGuide.md`).
  - Reconcile remaining `StyleGuide.md` notes (`2.0` vs `1.5.x` in `README.md`, and archival 2022 log checklist lines 199/222 that still mention `Rename all m* vars to lowerCamelCase`).
  - Note for future `geo-11` merge: `ThirdPartyLibs\crc32c-hw-1.0.5` (hyphen) vs `geo-11`'s `ThirdPartyLibs\crc32c-hw_1.0.5` (underscore).
