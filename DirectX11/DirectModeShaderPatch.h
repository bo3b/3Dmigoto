#pragma once
//#include <basetsd.h>
#include <vector>
//#include <unordered_set>
#include <map>
#include <unordered_map>
#include <comdef.h>
#include <d3d11.h>
#include <unordered_set>
#include <set>
#include <map>
#include "util_min.h"
//#include "DirectModeShaderPatch.h"
//#include <windows.h>
enum class UAVAccess
{
	Read = 1 << 0, // binary 0001
	Write = 1 << 1 // binary 0010
};
SENSIBLE_ENUM(UAVAccess);
template <class T>
inline void hash_combine(std::size_t& s, const T& v)
{
	std::hash<T> h;
	s ^= h(v) + 0x9e3779b9 + (s << 6) + (s >> 2);
}
struct MatrixBinding
{
	UINT mMatrixOffset;
	//bool mMatrixRowMajor;
	//bool mMatrixPreMultiplied;
	UINT mBufferBindPoint;
	//UINT mMaxRegComponentsWritten;
	//UINT mMaxInstructionsUsed;
	MatrixBinding(UINT matrix_offset, UINT buffer_bind_point) : mMatrixOffset(matrix_offset)//, mMatrixRowMajor(row_major), mMatrixPreMultiplied(true)
		, mBufferBindPoint(buffer_bind_point) {};// , mDP4(dp4) {};//, mMaxRegComponentsWritten(maxRegComponentsWritten), mMaxInstructionsUsed(maxInstructionsUsed) {};
	MatrixBinding() {};

	bool operator==(const MatrixBinding& p) const
	{
		return (mMatrixOffset == p.mMatrixOffset && mBufferBindPoint == p.mBufferBindPoint);//&& p.mMaxRegComponentsWritten == mMaxRegComponentsWritten && p.mMaxInstructionsUsed == mMaxInstructionsUsed);
	}
	bool operator<(const MatrixBinding& p) const
	{
		if (mBufferBindPoint < p.mBufferBindPoint) return true;
		if (p.mBufferBindPoint < mBufferBindPoint) return false;

		if (mMatrixOffset < p.mMatrixOffset) return true;
		if (p.mMatrixOffset < mMatrixOffset) return false;

		return false;
	}
	//std::size_t operator()(const Matrix& param) const
	//{
	//	std::size_t res = 0;
	//	hash_combine(res, param.mBufferBindPoint);
	//	hash_combine(res, param.mDP4);
	//	hash_combine(res, param.mMatrixOffset);
	//	return res;
	//}
};

struct output_param
{
	std::string SemanticName;
	UINT SemanticIndex;
	UINT RegIndex;
	D3D_REGISTER_COMPONENT_TYPE ComponentType;
	UINT NumComponents;
	bool VPos;
	D3D_NAME SystemValueType;
	BYTE Mask;
	BYTE ReadWriteMask;
	// constructor
	output_param(std::string SemanticName, UINT SemanticIndex, UINT RegIndex, D3D_REGISTER_COMPONENT_TYPE ComponentType, UINT NumComponents, D3D_NAME SystemValueType, BYTE Mask, BYTE ReadWriteMask)
	{
		this->SemanticName = SemanticName;
		this->SemanticIndex = SemanticIndex;
		this->RegIndex = RegIndex;
		this->ComponentType = ComponentType;
		this->NumComponents = NumComponents;

		this->SystemValueType = SystemValueType;
		this->Mask = Mask;
		this->ReadWriteMask = ReadWriteMask;
	}
	//std::size_t hash()
	//{
	//	//std::size_t hash = 4;
	//	//hash ^= std::hash<std::string>()(SemanticName) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
	//	//hash ^= std::hash<UINT>()(SemanticIndex) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
	//	//hash ^= std::hash<D3D_REGISTER_COMPONENT_TYPE>()(ComponentType) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
	//	//hash ^= std::hash<UINT>()(NumComponents) + 0x9e3779b9 + (hash << 6) + (hash >> 2);

	//	//((std::hash<std::string>()(SemanticName)
	//	//	^ (std::hash<UINT>()(SemanticIndex) << 1)) >> 1)
	//	//	^ (std::hash<D3D_REGISTER_COMPONENT_TYPE>()(ComponentType) << 1);
	//	//std::size_t h1 = std::hash<std::string>()(SemanticName);
	//	//std::size_t h2 = std::hash<UINT>()(SemanticIndex);
	//	//std::size_t h3 = std::hash<D3D_REGISTER_COMPONENT_TYPE>()(ComponentType);
	//	//std::size_t h4 = std::hash<UINT>()(NumComponents);
	//	//return h1 ^ h2 ^ h3 ^ h4;
	//	std::size_t res = 0;
	//	hash_combine(res, RegIndex);
	//	hash_combine(res, SemanticName);
	//	hash_combine(res, SemanticIndex);
	//	hash_combine(res, ComponentType);
	//	hash_combine(res, Mask);
	//	hash_combine(res, ReadWriteMask);
	//	return res;
	//}
	// operator== is required to compare keys in case of hash collision
	bool operator==(const output_param &p) const
	{
		return (SemanticName == p.SemanticName && SemanticIndex == p.SemanticIndex && RegIndex == p.RegIndex && ComponentType == p.ComponentType && SystemValueType == p.SystemValueType && Mask == p.Mask);
	}
	//std::size_t operator()(const output_param& param) const
	//{
	//	std::size_t res = 0;
	//	hash_combine(res, param.SemanticName);
	//	hash_combine(res, param.SemanticIndex);
	//	hash_combine(res, param.ComponentType);
	//	hash_combine(res, param.NumComponents);
	//	return res;
	//}
};

//template <class T>
//class MyHash;
//template<>
//struct MyHash<output_param>
//{
//	std::size_t operator()(output_param const& param) const
//	{
//		std::size_t res = 0;
//		hash_combine(res, param.SemanticName);
//		hash_combine(res, param.SemanticIndex);
//		hash_combine(res, param.ComponentType);
//		hash_combine(res, param.NumComponents);
//		return res;
//	}
//};
//struct MatrixAnalysis
//{
//	uint32_t numberOfComponentsWritten;
//	std::set<uint32_t> CBOffsets;
//	bool DP4;
//	bool standardVPos;
//	MatrixAnalysis() : numberOfComponentsWritten(0), CBOffsets(std::set<uint32_t>()), DP4(false), standardVPos(false) {};
//	MatrixAnalysis(uint32_t numberOfComponentsWritten, std::set<uint32_t> CBOffsets, bool DP4, bool standardVPos) : numberOfComponentsWritten(numberOfComponentsWritten), CBOffsets(CBOffsets), DP4(DP4), standardVPos(standardVPos) {};
//	bool operator==(const MatrixAnalysis& p) const
//	{
//		return (numberOfComponentsWritten == p.numberOfComponentsWritten && CBOffsets == p.CBOffsets && DP4 == p.DP4 && standardVPos == p.standardVPos);
//	}
//};
namespace std {

	template <>
	struct hash<MatrixBinding>
	{
		std::size_t operator()(const MatrixBinding& param) const
		{
			std::size_t res = 0;
			hash_combine(res, param.mBufferBindPoint);
			//hash_combine(res, param.mDP4);
			hash_combine(res, param.mMatrixOffset);
			return res;
		}
	};
	template <>
	struct hash<output_param>
	{
		std::size_t operator()(const output_param& param) const
		{
			std::size_t res = 0;
			hash_combine(res, param.SemanticName);
			hash_combine(res, param.SemanticIndex);
			hash_combine(res, param.ComponentType);
			hash_combine(res, param.NumComponents);
			return res;
		}
	};
	/*template <>
	struct hash<MatrixAnalysis>
	{
		std::size_t operator()(const MatrixAnalysis& param) const
		{
			std::size_t res = 0;
			hash_combine(res, param.numberOfComponentsWritten);
			for (auto& it : param.CBOffsets)
				hash_combine(res, it);
			hash_combine(res, param.DP4);
			hash_combine(res, param.standardVPos);
			return res;
		}
	};*/
};
//namespace std {
//
//	template <>
//	struct hash<output_param>
//	{
//		std::size_t operator()(const output_param& param) const
//		{
//			std::size_t res = 0;
//			hash_combine(res, param.SemanticName);
//			hash_combine(res, param.SemanticIndex);
//			hash_combine(res, param.ComponentType);
//			hash_combine(res, param.NumComponents);
//			return res;
//		}
//	};
//};
struct MatrixDef
{
	std::string name;
	uint32_t rows;
	uint32_t columns;
	uint32_t arrCount;
	MatrixDef() : name(""), rows(0), columns(0), arrCount(0) {};
	MatrixDef(std::string name, uint32_t rows, uint32_t columns, uint32_t arrCount) : name(name), rows(rows), columns(columns), arrCount(arrCount) {};

};
struct MatrixInfo
{
	MatrixDef def;
	//MatrixAnalysis analysis;
	std::set<uint32_t> offsets;
	//bool DP4;
	//MatrixAnalysis analysis;

	MatrixInfo() : def(MatrixDef()), offsets(std::set<uint32_t>()) {};
	MatrixInfo(MatrixDef* pDef, std::set<uint32_t> *pOffsets) : def(*pDef), offsets(*pOffsets){};
	MatrixInfo(std::set<uint32_t>* pOffsets) : offsets(*pOffsets) {};
	//MatrixInfo(MatrixDef* pDef, uint32_t maxNumberOfComponentsWritten, std::set<uint32_t> cbOffsets, bool DP4, bool standardVPos) : def(*pDef), analysis(MatrixAnalysis(maxNumberOfComponentsWritten, cbOffsets, DP4, standardVPos)) {};
	//MatrixInfo(uint32_t maxNumberOfComponentsWritten, std::set<uint32_t> cbOffsets, bool DP4, bool standardVPos) : analysis(MatrixAnalysis(maxNumberOfComponentsWritten, cbOffsets, DP4, standardVPos)) {};
};
typedef std::vector<uint32_t> ShaderByteCode;
//bool PatchD3D11ShaderDirectMode(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, const wchar_t *shaderType, bool RTArrayIndex, std::unordered_map<std::string, Matrix> *pMatrices, int patchingMode);
bool PatchD3D11ShaderDirectModeRasterizer(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, ShaderByteCode *pShaderBytecodeOutHud, SIZE_T *BytecodeLengthOutHud, ShaderByteCode *pShaderBytecodeOutAutoScissor, SIZE_T *BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg);// , std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
bool PatchD3D11ShaderDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, ShaderByteCode* pShaderBytecodeOutAutoScissor, SIZE_T* BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg);																																																																																																									   //bool PatchD3D11ShaderDirectMode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut,  ShaderByteCode* pShaderBytecodeOutAutoScissor, SIZE_T* BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_eye_reg);
//bool AutoScissorPassthroughD3D11PS(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut);
bool AutoScissorPassthroughD3D11PS(const void * pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, UINT vPosReg, UINT vsVPosIndex, std::vector<output_param> *pVSOutputSignature, bool psVPos);// , std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
//bool AutoScissorPassthroughD3D11(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, UINT vPosReg, UINT vsVPosIndex, std::vector<output_param> *pVSOutputSignature, int inputVPosReg);// , std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
bool PatchD3D11ShaderReplacementDirectMode(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, const wchar_t *shaderType, int RTArrayIndex, int per_context_reg);//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
bool PatchD3D11ShaderReplacementDirectModeRasterizer(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, int RTArrayIndex, int stereoReg, int per_context_reg);//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
bool PatchD3D11ShaderReplacementDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int per_context_reg);//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);

//bool PatchD3D11ShaderStereoRegDirectMode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int patch_stereo_reg, int per_context_reg);																																																												  //bool ParseD3D11ShaderReplacementVS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn);// , std::unordered_map<std::string, Matrix>* pMatrices);// , std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
//bool PatchD3D11ShaderStereoRegDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg);
//bool PatchD3D11ShaderStereoRegDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg);
																																																																																																													  //bool ParseD3D11Shader(const void * pShaderBytecodeIn, SIZE_T BytecodeLengthIn, const wchar_t * shaderType, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite);
//bool PatchD3D11ShaderReplacementDirectMode(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, const wchar_t *shaderType);
//bool PatchD3D11ShaderReplacementDirectMode(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, wchar_t *shaderType);
void DMShaderAnalyzer(const void* pShaderBytecode, SIZE_T BytecodeLength, std::unordered_map<MatrixBinding, MatrixInfo> *pMatrices, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::vector<UINT>* pBoundTextures = nullptr, std::vector<std::pair<UINT, UAVAccess>> *pUAVs = nullptr, std::vector<output_param>* pOutput_signature = nullptr, int* pOutputVPosReg = nullptr, int* pOutputVPosIndex = nullptr, int* pOutputMaxReg = nullptr, bool* pContainsRTArrayIndex = nullptr);
void DMShaderReflection(const void* pShaderBytecode, SIZE_T BytecodeLength, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, int* pInputVPosReg = nullptr, std::vector<output_param>* pOutput_signature = nullptr, int* pOutputVPosReg = nullptr, int* pOutputVPosIndex = nullptr, int* pOutputMaxReg = nullptr, bool* pContainsRTArrayIndex = nullptr);