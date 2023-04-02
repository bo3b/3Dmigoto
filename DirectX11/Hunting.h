// Hunting
//  This code is to implement the Hunting mechanism as a separate compilation from the main wrapper code.
//  It implements all the shader management based on user input via key presses from Input.

#include "HackerDevice.h"

// Custom #include handler used to track which shaders need to be reloaded after an included file is modified
class MigotoIncludeHandler : public ID3DInclude
{
protected:
	std::vector<std::string> dir_stack;

	void push_dir(const char *path);
public:
	MigotoIncludeHandler(const char *path);

	STDMETHOD(Open)(D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID *ppData, UINT *pBytes);
	STDMETHOD(Close)(LPCVOID pData);
};

class Geo11GameProfileIncludeHandler : public MigotoIncludeHandler
{
public:
	Geo11GameProfileIncludeHandler(const char* path);

	STDMETHOD(Open)(D3D_INCLUDE_TYPE IncludeType, LPCSTR pFileName, LPCVOID pParentData, LPCVOID* ppData, UINT* pBytes);
	STDMETHOD(Close)(LPCVOID pData);
};

void TimeoutHuntingBuffers();
void ParseHuntingSection();
void DumpUsage(wchar_t *dir);

bool WriteHLSL(string* asmText, string* hlslText, string* errText,
	void* byteCode, wchar_t* fullName, wstring *tagline, FILETIME *pFWrite);
bool WriteHLSL(string *asmText, string *hlslText, string *errText,
	ID3DBlob* byteCode, wchar_t *fullName, wstring* tagline, FILETIME* pFWrite);
bool WriteHLSL(string *asmText, string *hlslText, string *errText,
	UINT64 hash, HackerShader *shader, ID3DBlob* byteCode, HackerDevice *device, bool remove_failed, wstring* tagline, FILETIME* pFWrite, const wchar_t *suffix = nullptr);
//bool WriteHLSLFile(string *asmText, string *hlslText, string *errText,
//	ID3DBlob* byteCode, const wchar_t *fileName);
bool WriteASM(string *asmText, string *hlslText, string *errText, wchar_t *fullName, wstring *tagline = nullptr, FILETIME *pFWrite = nullptr);
bool WriteASM(string *asmText, string *hlslText, string *errText,
	UINT64 hash, HackerShader *shader, HackerDevice *device, wchar_t* shader_path, wstring *tagline = nullptr, FILETIME* pFWrite = nullptr, const wchar_t *suffix = nullptr);
string Decompile(void* pShaderByteCode, string* asmText, bool dm);
void ReloadShaderFixes(HackerDeviceDirectMode* device);
void ReloadShaderFixes(HackerDevice* device);