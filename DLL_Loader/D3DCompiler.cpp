// Loader code specifically for the D3DCompiler variants.


#include "DLL_Loader.h"
#include "log.h"

#include <cstdlib>
#include <d3d10effect.h>
#include <d3d10shader.h>
#include <d3d11shadertracing.h>
#include <d3dcommon.h>
#include <d3dcompiler.h>
#include <sal.h>
#include <ShlObj_core.h>
#include <wchar.h>
#include <Windows.h>

static void HookCompiler();    // Forward reference

struct SOutputContext
{
    // Unknown.
};

// -----------------------------------------------------------------------------
// Function pointer typedefs and statics, grouped to match DLL_Loader.h / .def
// -----------------------------------------------------------------------------

// D3DCompiler_33 - _37 (10 exports)
typedef HRESULT(WINAPI* tD3DCompileFromMemory)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D10_SHADER_MACRO* pDefines,
    _In_opt_ ID3D10Include* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3D10Blob** ppCode,
    _Out_opt_ ID3D10Blob** ppErrorMsgs);
static tD3DCompileFromMemory _D3DCompileFromMemory;

typedef HRESULT(WINAPI* tD3DDisassembleCode)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _Out_ SOutputContext* context,
    _Out_ ID3D10Blob** ppDisassembly);
static tD3DDisassembleCode _D3DDisassembleCode;

typedef HRESULT(WINAPI* tD3DDisassembleEffect)(_In_ interface ID3D10Effect* pEffect,
    _In_ UINT Flags,
    _Out_ ID3D10Blob** ppDisassembly);
static tD3DDisassembleEffect _D3DDisassembleEffect;

typedef HRESULT(WINAPI* tD3DGetCodeDebugInfo)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3D10Blob** ppDebugInfo);
static tD3DGetCodeDebugInfo _D3DGetCodeDebugInfo;

typedef HRESULT(WINAPI* tD3DPreprocessFromMemory)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_opt_ CONST D3D10_SHADER_MACRO* pDefines,
    _In_opt_ ID3D10Include* pInclude,
    _Out_ ID3D10Blob** ppCodeText,
    _Out_opt_ ID3D10Blob** ppErrorMsgs);
static tD3DPreprocessFromMemory _D3DPreprocessFromMemory;

typedef HRESULT(WINAPI* tD3DReflectCode)(GUID* interfaceId,
    _In_ INT unknown,
    _In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize);
static tD3DReflectCode _D3DReflectCode;

typedef HRESULT(WINAPI* tD3DGetInputAndOutputSignatureBlob)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob);
static tD3DGetInputAndOutputSignatureBlob _D3DGetInputAndOutputSignatureBlob;

typedef HRESULT(WINAPI* tD3DGetInputSignatureBlob)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob);
static tD3DGetInputSignatureBlob _D3DGetInputSignatureBlob;

typedef HRESULT(WINAPI* tD3DGetOutputSignatureBlob)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob);
static tD3DGetOutputSignatureBlob _D3DGetOutputSignatureBlob;

typedef void (WINAPI* tDebugSetMute)();
static tDebugSetMute _DebugSetMute;

// D3DCompiler_38 - _39 (+1 = 11 exports)
typedef HRESULT(WINAPI* tD3DReturnFailure1)(int a, int b, int c);
static tD3DReturnFailure1 _D3DReturnFailure1;

// D3DCompiler_40 (drops 6 legacy _39 exports, +7 = 12 exports)
typedef HRESULT(WINAPI* tD3DCompile)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs);
static tD3DCompile _D3DCompile;

typedef HRESULT(WINAPI* tD3DDisassemble)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_opt_ LPCSTR szComments,
    _Out_ ID3DBlob** ppDisassembly);
static tD3DDisassemble _D3DDisassemble;

typedef HRESULT(WINAPI* tD3DDisassemble10Effect)(_In_ interface ID3D10Effect* pEffect,
    _In_ UINT Flags,
    _Out_ ID3DBlob** ppDisassembly);
static tD3DDisassemble10Effect _D3DDisassemble10Effect;

typedef HRESULT(WINAPI* tD3DGetDebugInfo)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppDebugInfo);
static tD3DGetDebugInfo _D3DGetDebugInfo;

typedef HRESULT(WINAPI* tD3DPreprocess)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_opt_ CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _Out_ ID3DBlob** ppCodeText,
    _Out_opt_ ID3DBlob** ppErrorMsgs);
static tD3DPreprocess _D3DPreprocess;

typedef HRESULT(WINAPI* tD3DReflect)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ REFIID pInterface,
    _Out_ void** ppReflector);
static tD3DReflect _D3DReflect;

typedef HRESULT(WINAPI* tD3DStripShader)(_In_reads_bytes_(BytecodeLength) LPCVOID pShaderBytecode,
    _In_ SIZE_T BytecodeLength,
    _In_ UINT uStripFlags,
    _Out_ ID3DBlob** ppStrippedBlob);
static tD3DStripShader _D3DStripShader;

// D3DCompiler_41 - _42 (+1 = 13 exports)
typedef HRESULT(WINAPI* tD3DAssemble)(LPCVOID data, SIZE_T datasize, LPCSTR filename,
    const D3D_SHADER_MACRO* defines, ID3DInclude* include,
    UINT flags,
    ID3DBlob** shader, ID3DBlob** error_messages);
static tD3DAssemble _D3DAssemble;

// D3DCompiler_43 (+4 = 17 exports) - DirectX SDK (June 2010)
typedef HRESULT(WINAPI* tD3DCompressShaders)(_In_ UINT uNumShaders,
    _In_reads_(uNumShaders) D3D_SHADER_DATA* pShaderData,
    _In_ UINT uFlags,
    _Out_ ID3DBlob** ppCompressedData);
static tD3DCompressShaders _D3DCompressShaders;

typedef HRESULT(WINAPI* tD3DCreateBlob)(_In_ SIZE_T Size,
    _Out_ ID3DBlob** ppBlob);
static tD3DCreateBlob _D3DCreateBlob;

typedef HRESULT(WINAPI* tD3DDecompressShaders)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT uNumShaders,
    _In_ UINT uStartIndex,
    _In_reads_opt_(uNumShaders) UINT* pIndices,
    _In_ UINT uFlags,
    _Out_writes_(uNumShaders) ID3DBlob** ppShaders,
    _Out_opt_ UINT* pTotalShaders);
static tD3DDecompressShaders _D3DDecompressShaders;

typedef HRESULT(WINAPI* tD3DGetBlobPart)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ D3D_BLOB_PART Part,
    _In_ UINT Flags,
    _Out_ ID3DBlob** ppPart);
static tD3DGetBlobPart _D3DGetBlobPart;

// D3DCompiler_44 and _45 were internal versions, not shipped.

// D3DCompiler_46 (+8 = 25 exports) - Windows 8.0 SDK
typedef HRESULT(WINAPI* tD3DCompile2)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _In_ UINT SecondaryDataFlags,
    _In_reads_bytes_opt_(SecondaryDataSize) LPCVOID pSecondaryData,
    _In_ SIZE_T SecondaryDataSize,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs);
static tD3DCompile2 _D3DCompile2;

typedef HRESULT(WINAPI* tD3DCompileFromFile)(_In_ LPCWSTR pFileName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs);
static tD3DCompileFromFile _D3DCompileFromFile;

typedef HRESULT(WINAPI* tD3DDisassemble11Trace)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ ID3D11ShaderTrace* pTrace,
    _In_ UINT StartStep,
    _In_ UINT NumSteps,
    _In_ UINT Flags,
    _Out_ interface ID3D10Blob** ppDisassembly);
static tD3DDisassemble11Trace _D3DDisassemble11Trace;

typedef HRESULT(WINAPI* tD3DDisassembleRegion)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_opt_ LPCSTR szComments,
    _In_ SIZE_T StartByteOffset,
    _In_ SIZE_T NumInsts,
    _Out_opt_ SIZE_T* pFinishByteOffset,
    _Out_ ID3DBlob** ppDisassembly);
static tD3DDisassembleRegion _D3DDisassembleRegion;

typedef HRESULT(WINAPI* tD3DGetTraceInstructionOffsets)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_ SIZE_T StartInstIndex,
    _In_ SIZE_T NumInsts,
    _Out_writes_to_opt_(NumInsts, min(NumInsts, *pTotalInsts)) SIZE_T* pOffsets,
    _Out_opt_ SIZE_T* pTotalInsts);
static tD3DGetTraceInstructionOffsets _D3DGetTraceInstructionOffsets;

typedef HRESULT(WINAPI* tD3DReadFileToBlob)(_In_ LPCWSTR pFileName,
    _Out_ ID3DBlob** ppContents);
static tD3DReadFileToBlob _D3DReadFileToBlob;

typedef HRESULT(WINAPI* tD3DSetBlobPart)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ D3D_BLOB_PART Part,
    _In_ UINT Flags,
    _In_reads_bytes_(PartSize) LPCVOID pPart,
    _In_ SIZE_T PartSize,
    _Out_ ID3DBlob** ppNewShader);
static tD3DSetBlobPart _D3DSetBlobPart;

typedef HRESULT(WINAPI* tD3DWriteBlobToFile)(_In_ ID3DBlob* pBlob,
    _In_ LPCWSTR pFileName,
    _In_ BOOL bOverwrite);
static tD3DWriteBlobToFile _D3DWriteBlobToFile;

// D3DCompiler_47 (+4 = 29 exports) - Windows 8.1+ SDK
typedef HRESULT(WINAPI* tD3DCreateFunctionLinkingGraph)(_In_ UINT uFlags,
    _Out_ interface ID3D11FunctionLinkingGraph** ppFunctionLinkingGraph);
static tD3DCreateFunctionLinkingGraph _D3DCreateFunctionLinkingGraph;

typedef HRESULT(WINAPI* tD3DCreateLinker)(_Out_ interface ID3D11Linker** ppLinker);
static tD3DCreateLinker _D3DCreateLinker;

typedef HRESULT(WINAPI* tD3DLoadModule)(_In_ LPCVOID pSrcData,
    _In_ SIZE_T cbSrcDataSize,
    _Out_ interface ID3D11Module** ppModule);
static tD3DLoadModule _D3DLoadModule;

typedef HRESULT(WINAPI* tD3DReflectLibrary)(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ REFIID riid,
    _Out_ LPVOID* ppReflector);
static tD3DReflectLibrary _D3DReflectLibrary;


// -----------------------------------------------------------------------------
// D3DCompiler_33 - _37 (10 exports)
// -----------------------------------------------------------------------------

HRESULT WINAPI D3DCompileFromMemory(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D10_SHADER_MACRO* pDefines,
    _In_opt_ ID3D10Include* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3D10Blob** ppCode,
    _Out_opt_ ID3D10Blob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DCompileFromMemory called\n");

    return (*_D3DCompileFromMemory)(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude,
        pEntrypoint, pTarget, Flags1, Flags2, ppCode, ppErrorMsgs);
}

HRESULT WINAPI D3DDisassembleCode(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _Out_ SOutputContext* context,
    _Out_ ID3D10Blob** ppDisassembly)
{
    HookCompiler();
    LOG_INFO("D3DDisassembleCode called\n");

    return (*_D3DDisassembleCode)(pSrcData, SrcDataSize, Flags, context, ppDisassembly);
}

HRESULT WINAPI D3DDisassembleEffect(_In_ interface ID3D10Effect* pEffect,
    _In_ UINT Flags,
    _Out_ ID3D10Blob** ppDisassembly)
{
    HookCompiler();
    LOG_INFO("D3DDisassembleEffect called\n");

    return (*_D3DDisassembleEffect)(pEffect, Flags, ppDisassembly);
}

HRESULT WINAPI D3DGetCodeDebugInfo(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3D10Blob** ppDebugInfo)
{
    HookCompiler();
    LOG_INFO("D3DGetCodeDebugInfo called\n");

    return (*_D3DGetCodeDebugInfo)(pSrcData, SrcDataSize, ppDebugInfo);
}

HRESULT WINAPI D3DPreprocessFromMemory(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_opt_ CONST D3D10_SHADER_MACRO* pDefines,
    _In_opt_ ID3D10Include* pInclude,
    _Out_ ID3D10Blob** ppCodeText,
    _Out_opt_ ID3D10Blob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DPreprocessFromMemory called\n");

    return (*_D3DPreprocessFromMemory)(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude,
        ppCodeText, ppErrorMsgs);
}

HRESULT WINAPI D3DReflectCode(GUID* interfaceId,
    _In_ INT unknown,
    _In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize)
{
    HookCompiler();
    LOG_INFO("D3DReflectCode called\n");

    return (*_D3DReflectCode)(interfaceId, unknown, pSrcData, SrcDataSize);
}

HRESULT WINAPI D3DGetInputAndOutputSignatureBlob(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob)
{
    HookCompiler();
    LOG_INFO("D3DGetInputAndOutputSignatureBlob called\n");

    return (*_D3DGetInputAndOutputSignatureBlob)(pSrcData, SrcDataSize, ppSignatureBlob);
}

HRESULT WINAPI D3DGetInputSignatureBlob(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob)
{
    HookCompiler();
    //LOG_INFO("D3DGetInputSignatureBlob called\n"); 
    //
    return (*_D3DGetInputSignatureBlob)(pSrcData, SrcDataSize, ppSignatureBlob);
}

HRESULT WINAPI D3DGetOutputSignatureBlob(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppSignatureBlob)
{
    HookCompiler();
    LOG_INFO("D3DGetOutputSignatureBlob called\n");

    return (*_D3DGetOutputSignatureBlob)(pSrcData, SrcDataSize, ppSignatureBlob);
}

void WINAPI DebugSetMute()
{
    HookCompiler();
    return (*_DebugSetMute)();
}

// D3DCompiler_38 - _39 (+1 = 11 exports)
HRESULT WINAPI D3DReturnFailure1(int a, int b, int c)
{
    HookCompiler();
    return (*_D3DReturnFailure1)(a, b, c);
}

// D3DCompiler_40 (drops 6 legacy _39 exports, +7 = 12 exports)
HRESULT WINAPI D3DCompile(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DCompile called\n");

    return (*_D3DCompile)(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude, pEntrypoint,
        pTarget, Flags1, Flags2, ppCode, ppErrorMsgs);
}

HRESULT WINAPI D3DDisassemble(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_opt_ LPCSTR szComments,
    _Out_ ID3DBlob** ppDisassembly)
{
    HookCompiler();
    //LOG_INFO("D3DDisassemble called\n"); 
    //
    return (*_D3DDisassemble)(pSrcData, SrcDataSize, Flags, szComments, ppDisassembly);
}

HRESULT WINAPI D3DDisassemble10Effect(_In_ interface ID3D10Effect* pEffect,
    _In_ UINT Flags,
    _Out_ ID3DBlob** ppDisassembly)
{
    HookCompiler();
    LOG_INFO("D3DDisassemble10Effect called\n");

    return (*_D3DDisassemble10Effect)(pEffect, Flags, ppDisassembly);
}

HRESULT WINAPI D3DGetDebugInfo(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _Out_ ID3DBlob** ppDebugInfo)
{
    HookCompiler();
    return (*_D3DGetDebugInfo)(pSrcData, SrcDataSize, ppDebugInfo);
}

HRESULT WINAPI D3DPreprocess(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_opt_ CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _Out_ ID3DBlob** ppCodeText,
    _Out_opt_ ID3DBlob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DPreprocess called\n");

    return (*_D3DPreprocess)(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude, ppCodeText, ppErrorMsgs);
}

HRESULT WINAPI D3DReflect(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ REFIID pInterface,
    _Out_ void** ppReflector)
{
    HookCompiler();
    //LOG_INFO("D3DReflect called\n"); 
    //
    return (*_D3DReflect)(pSrcData, SrcDataSize, pInterface, ppReflector);
}

HRESULT WINAPI D3DStripShader(_In_reads_bytes_(BytecodeLength) LPCVOID pShaderBytecode,
    _In_ SIZE_T BytecodeLength,
    _In_ UINT uStripFlags,
    _Out_ ID3DBlob** ppStrippedBlob)
{
    HookCompiler();
    LOG_INFO("D3DStripShader called\n");

    return (*_D3DStripShader)(pShaderBytecode, BytecodeLength, uStripFlags, ppStrippedBlob);
}

// -----------------------------------------------------------------------------
// D3DCompiler_41 - _42 (+1 = 13 exports)
// -----------------------------------------------------------------------------

HRESULT WINAPI D3DAssemble(LPCVOID data, SIZE_T datasize, LPCSTR filename,
    const D3D_SHADER_MACRO* defines, ID3DInclude* include,
    UINT flags,
    ID3DBlob** shader, ID3DBlob** error_messages)
{
    HookCompiler();
    LOG_INFO("D3DAssemble called\n");

    return (*_D3DAssemble)(data, datasize, filename, defines, include, flags, shader, error_messages);
}

// -----------------------------------------------------------------------------
// D3DCompiler_43 (+4 = 17 exports) - DirectX SDK (June 2010)
// -----------------------------------------------------------------------------

HRESULT WINAPI D3DCompressShaders(_In_ UINT uNumShaders,
    _In_reads_(uNumShaders) D3D_SHADER_DATA* pShaderData,
    _In_ UINT uFlags,
    _Out_ ID3DBlob** ppCompressedData)
{
    HookCompiler();
    LOG_INFO("D3DCompressShaders called\n");

    return (*_D3DCompressShaders)(uNumShaders, pShaderData, uFlags, ppCompressedData);
}

HRESULT WINAPI D3DCreateBlob(_In_ SIZE_T Size,
    _Out_ ID3DBlob** ppBlob)
{
    HookCompiler();
    LOG_DEBUG("D3DCreateBlob called\n");	// Too chatty for LOG_INFO

    return (*_D3DCreateBlob)(Size, ppBlob);
}

HRESULT WINAPI D3DDecompressShaders(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT uNumShaders,
    _In_ UINT uStartIndex,
    _In_reads_opt_(uNumShaders) UINT* pIndices,
    _In_ UINT uFlags,
    _Out_writes_(uNumShaders) ID3DBlob** ppShaders,
    _Out_opt_ UINT* pTotalShaders)
{
    HookCompiler();
    LOG_INFO("D3DDecompressShaders called\n");

    return (*_D3DDecompressShaders)(pSrcData, SrcDataSize, uNumShaders, uStartIndex, pIndices,
        uFlags, ppShaders, pTotalShaders);
}

HRESULT WINAPI D3DGetBlobPart(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ D3D_BLOB_PART Part,
    _In_ UINT Flags,
    _Out_ ID3DBlob** ppPart)
{
    HookCompiler();
    LOG_INFO("D3DGetBlobPart called\n");

    return (*_D3DGetBlobPart)(pSrcData, SrcDataSize, Part, Flags, ppPart);
}

// D3DCompiler_44 and _45 were internal versions, not shipped.

// D3DCompiler_46 (+8 = 25 exports) - Windows 8.0 SDK
HRESULT WINAPI D3DCompile2(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_opt_ LPCSTR pSourceName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _In_ UINT SecondaryDataFlags,
    _In_reads_bytes_opt_(SecondaryDataSize) LPCVOID pSecondaryData,
    _In_ SIZE_T SecondaryDataSize,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DCompile2 called\n");

    return (*_D3DCompile2)(pSrcData, SrcDataSize, pSourceName, pDefines, pInclude, pEntrypoint,
        pTarget, Flags1, Flags2, SecondaryDataFlags, pSecondaryData, SecondaryDataSize, ppCode, ppErrorMsgs);
}

HRESULT WINAPI D3DCompileFromFile(_In_ LPCWSTR pFileName,
    _In_reads_opt_(_Inexpressible_(pDefines->Name != NULL)) CONST D3D_SHADER_MACRO* pDefines,
    _In_opt_ ID3DInclude* pInclude,
    _In_ LPCSTR pEntrypoint,
    _In_ LPCSTR pTarget,
    _In_ UINT Flags1,
    _In_ UINT Flags2,
    _Out_ ID3DBlob** ppCode,
    _Out_opt_ ID3DBlob** ppErrorMsgs)
{
    HookCompiler();
    LOG_INFO("D3DCompileFromFile called\n");

    return (*_D3DCompileFromFile)(pFileName, pDefines, pInclude, pEntrypoint, pTarget, Flags1, Flags2,
        ppCode, ppErrorMsgs);
}

HRESULT WINAPI D3DDisassemble11Trace(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ ID3D11ShaderTrace* pTrace,
    _In_ UINT StartStep,
    _In_ UINT NumSteps,
    _In_ UINT Flags,
    _Out_ interface ID3D10Blob** ppDisassembly)
{
    HookCompiler();
    LOG_INFO("D3DDisassemble11Trace called\n");

    return (*_D3DDisassemble11Trace)(pSrcData, SrcDataSize, pTrace, StartStep, NumSteps, Flags, ppDisassembly);
}

HRESULT WINAPI D3DDisassembleRegion(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_opt_ LPCSTR szComments,
    _In_ SIZE_T StartByteOffset,
    _In_ SIZE_T NumInsts,
    _Out_opt_ SIZE_T* pFinishByteOffset,
    _Out_ ID3DBlob** ppDisassembly)
{
    HookCompiler();
    LOG_INFO("D3DDisassembleRegion called\n");

    return (*_D3DDisassembleRegion)(pSrcData, SrcDataSize, Flags, szComments, StartByteOffset,
        NumInsts, pFinishByteOffset, ppDisassembly);
}

HRESULT WINAPI D3DGetTraceInstructionOffsets(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ UINT Flags,
    _In_ SIZE_T StartInstIndex,
    _In_ SIZE_T NumInsts,
    _Out_writes_to_opt_(NumInsts, min(NumInsts, *pTotalInsts)) SIZE_T* pOffsets,
    _Out_opt_ SIZE_T* pTotalInsts)
{
    HookCompiler();
    LOG_INFO("D3DGetTraceInstructionOffsets called\n");

    return (*_D3DGetTraceInstructionOffsets)(pSrcData, SrcDataSize, Flags, StartInstIndex, NumInsts,
        pOffsets, pTotalInsts);
}

HRESULT WINAPI D3DReadFileToBlob(_In_ LPCWSTR pFileName,
    _Out_ ID3DBlob** ppContents)
{
    HookCompiler();
    LOG_INFO("D3DReadFileToBlob called\n");

    return (*_D3DReadFileToBlob)(pFileName, ppContents);
}

HRESULT WINAPI D3DSetBlobPart(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ D3D_BLOB_PART Part,
    _In_ UINT Flags,
    _In_reads_bytes_(PartSize) LPCVOID pPart,
    _In_ SIZE_T PartSize,
    _Out_ ID3DBlob** ppNewShader)
{
    HookCompiler();
    LOG_INFO("D3DSetBlobPart called\n");

    return (*_D3DSetBlobPart)(pSrcData, SrcDataSize, Part, Flags, pPart, PartSize, ppNewShader);
}

HRESULT WINAPI D3DWriteBlobToFile(_In_ ID3DBlob* pBlob,
    _In_ LPCWSTR pFileName,
    _In_ BOOL bOverwrite)
{
    HookCompiler();
    LOG_INFO("D3DWriteBlobToFile called\n");

    return (*_D3DWriteBlobToFile)(pBlob, pFileName, bOverwrite);
}

// -----------------------------------------------------------------------------
// D3DCompiler_47 (+4 = 29 exports) - Windows 8.1+ SDK
// -----------------------------------------------------------------------------

HRESULT WINAPI D3DCreateFunctionLinkingGraph(_In_ UINT uFlags,
    _Out_ interface ID3D11FunctionLinkingGraph** ppFunctionLinkingGraph)
{
    HookCompiler();
    LOG_INFO("D3DCreateFunctionLinkingGraph called\n");
    if (!_D3DCreateFunctionLinkingGraph)
        return E_NOTIMPL;

    return (*_D3DCreateFunctionLinkingGraph)(uFlags, ppFunctionLinkingGraph);
}

HRESULT WINAPI D3DCreateLinker(_Out_ interface ID3D11Linker** ppLinker)
{
    HookCompiler();
    LOG_INFO("D3DCreateLinker called\n");
    if (!_D3DCreateLinker)
        return E_NOTIMPL;

    return (*_D3DCreateLinker)(ppLinker);
}

HRESULT WINAPI D3DLoadModule(_In_ LPCVOID pSrcData,
    _In_ SIZE_T cbSrcDataSize,
    _Out_ interface ID3D11Module** ppModule)
{
    HookCompiler();
    LOG_INFO("D3DLoadModule called\n");
    if (!_D3DLoadModule)
        return E_NOTIMPL;

    return (*_D3DLoadModule)(pSrcData, cbSrcDataSize, ppModule);
}

HRESULT WINAPI D3DReflectLibrary(_In_reads_bytes_(SrcDataSize) LPCVOID pSrcData,
    _In_ SIZE_T SrcDataSize,
    _In_ REFIID riid,
    _Out_ LPVOID* ppReflector)
{
    HookCompiler();
    LOG_INFO("D3DReflectLibrary called\n");
    if (!_D3DReflectLibrary)
        return E_NOTIMPL;

    return (*_D3DReflectLibrary)(pSrcData, SrcDataSize, riid, ppReflector);
}


// -----------------------------------------------------------------------------
// This one source builds the generic D3DCompiler_* loader. The DLL can be renamed
// to any D3DCompiler_NN.dll (33..43, 46, 47); we load the matching system DLL from
// System32 (or SysWOW64 on x86), and fall back to d3dcompiler_47.dll when the exact
// version isn't installed (e.g. d3dcompiler_46.dll on Win10/11). Legacy _33.._39
// exports were removed in _40 and require the matching System32\d3dcompiler_3x.dll.

static HMODULE hOrigCompiler = 0;

static void HookCompiler()
{
    if (hOrigCompiler)
        return;

    // Look up our own renamed base filename so we load the matching system DLL.
    wchar_t selfPath[MAX_PATH];
    const wchar_t* selfName = L"d3dcompiler_47";
    HMODULE self = NULL;
    if (GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)&HookCompiler, &self) &&
        GetModuleFileNameW(self, selfPath, MAX_PATH))
    {
        wchar_t* slash = wcsrchr(selfPath, L'\\');
        wchar_t* name = slash ? slash + 1 : selfPath;
        wchar_t* ext = wcsrchr(name, L'.');
        if (ext)
            *ext = 0;
        if (name[0])
            selfName = name;
    }

    wchar_t sysDir[MAX_PATH];
    SHGetFolderPathW(0, CSIDL_SYSTEM, 0, SHGFP_TYPE_CURRENT, sysDir);

    wchar_t origPath[MAX_PATH];
    swprintf_s(origPath, L"%s\\%s.dll", sysDir, selfName);
    hOrigCompiler = LoadLibraryW(origPath);

    if (!hOrigCompiler && _wcsicmp(selfName, L"d3dcompiler_47") != 0)
    {
        swprintf_s(origPath, L"%s\\d3dcompiler_47.dll", sysDir);
        hOrigCompiler = LoadLibraryW(origPath);
    }

    if (!hOrigCompiler)
    {
        if (_wcsicmp(selfName, L"d3dcompiler_47") != 0)
            LOG_INFO_W(L"LoadLibrary on System32\\%s.dll and System32\\d3dcompiler_47.dll failed\n", selfName);
        else
            LOG_INFO_W(L"LoadLibrary on System32\\d3dcompiler_47.dll failed\n");

        return;
    }

    LOG_INFO_W(L" *** %s loaded original from: %s\n", selfName, origPath);

    // D3DCompiler_33 - _37 (10 exports)
    _D3DCompileFromMemory = (tD3DCompileFromMemory)GetProcAddress(hOrigCompiler, "D3DCompileFromMemory");
    _D3DDisassembleCode = (tD3DDisassembleCode)GetProcAddress(hOrigCompiler, "D3DDisassembleCode");
    _D3DDisassembleEffect = (tD3DDisassembleEffect)GetProcAddress(hOrigCompiler, "D3DDisassembleEffect");
    _D3DGetCodeDebugInfo = (tD3DGetCodeDebugInfo)GetProcAddress(hOrigCompiler, "D3DGetCodeDebugInfo");
    _D3DPreprocessFromMemory = (tD3DPreprocessFromMemory)GetProcAddress(hOrigCompiler, "D3DPreprocessFromMemory");
    _D3DReflectCode = (tD3DReflectCode)GetProcAddress(hOrigCompiler, "D3DReflectCode");
    _D3DGetInputAndOutputSignatureBlob = (tD3DGetInputAndOutputSignatureBlob)GetProcAddress(hOrigCompiler, "D3DGetInputAndOutputSignatureBlob");
    _D3DGetInputSignatureBlob = (tD3DGetInputSignatureBlob)GetProcAddress(hOrigCompiler, "D3DGetInputSignatureBlob");
    _D3DGetOutputSignatureBlob = (tD3DGetOutputSignatureBlob)GetProcAddress(hOrigCompiler, "D3DGetOutputSignatureBlob");
    _DebugSetMute = (tDebugSetMute)GetProcAddress(hOrigCompiler, "DebugSetMute");

    // D3DCompiler_38 - _39 (+1 = 11 exports)
    _D3DReturnFailure1 = (tD3DReturnFailure1)GetProcAddress(hOrigCompiler, "D3DReturnFailure1");

    // D3DCompiler_40 (drops 6 legacy _39 exports, +7 = 12 exports)
    _D3DCompile = (tD3DCompile)GetProcAddress(hOrigCompiler, "D3DCompile");
    _D3DDisassemble = (tD3DDisassemble)GetProcAddress(hOrigCompiler, "D3DDisassemble");
    _D3DDisassemble10Effect = (tD3DDisassemble10Effect)GetProcAddress(hOrigCompiler, "D3DDisassemble10Effect");
    _D3DGetDebugInfo = (tD3DGetDebugInfo)GetProcAddress(hOrigCompiler, "D3DGetDebugInfo");
    _D3DPreprocess = (tD3DPreprocess)GetProcAddress(hOrigCompiler, "D3DPreprocess");
    _D3DReflect = (tD3DReflect)GetProcAddress(hOrigCompiler, "D3DReflect");
    _D3DStripShader = (tD3DStripShader)GetProcAddress(hOrigCompiler, "D3DStripShader");

    // D3DCompiler_41 - _42 (+1 = 13 exports)
    _D3DAssemble = (tD3DAssemble)GetProcAddress(hOrigCompiler, "D3DAssemble");

    // D3DCompiler_43 (+4 = 17 exports)
    _D3DCompressShaders = (tD3DCompressShaders)GetProcAddress(hOrigCompiler, "D3DCompressShaders");
    _D3DCreateBlob = (tD3DCreateBlob)GetProcAddress(hOrigCompiler, "D3DCreateBlob");
    _D3DDecompressShaders = (tD3DDecompressShaders)GetProcAddress(hOrigCompiler, "D3DDecompressShaders");
    _D3DGetBlobPart = (tD3DGetBlobPart)GetProcAddress(hOrigCompiler, "D3DGetBlobPart");

    // D3DCompiler_46 (+8 = 25 exports)
    _D3DCompile2 = (tD3DCompile2)GetProcAddress(hOrigCompiler, "D3DCompile2");
    _D3DCompileFromFile = (tD3DCompileFromFile)GetProcAddress(hOrigCompiler, "D3DCompileFromFile");
    _D3DDisassemble11Trace = (tD3DDisassemble11Trace)GetProcAddress(hOrigCompiler, "D3DDisassemble11Trace");
    _D3DDisassembleRegion = (tD3DDisassembleRegion)GetProcAddress(hOrigCompiler, "D3DDisassembleRegion");
    _D3DGetTraceInstructionOffsets = (tD3DGetTraceInstructionOffsets)GetProcAddress(hOrigCompiler, "D3DGetTraceInstructionOffsets");
    _D3DReadFileToBlob = (tD3DReadFileToBlob)GetProcAddress(hOrigCompiler, "D3DReadFileToBlob");
    _D3DSetBlobPart = (tD3DSetBlobPart)GetProcAddress(hOrigCompiler, "D3DSetBlobPart");
    _D3DWriteBlobToFile = (tD3DWriteBlobToFile)GetProcAddress(hOrigCompiler, "D3DWriteBlobToFile");

    // D3DCompiler_47 (+4 = 29 exports)
    _D3DCreateFunctionLinkingGraph = (tD3DCreateFunctionLinkingGraph)GetProcAddress(hOrigCompiler, "D3DCreateFunctionLinkingGraph");
    _D3DCreateLinker = (tD3DCreateLinker)GetProcAddress(hOrigCompiler, "D3DCreateLinker");
    _D3DLoadModule = (tD3DLoadModule)GetProcAddress(hOrigCompiler, "D3DLoadModule");
    _D3DReflectLibrary = (tD3DReflectLibrary)GetProcAddress(hOrigCompiler, "D3DReflectLibrary");
}
