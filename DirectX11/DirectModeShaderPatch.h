#pragma once
#include <vector>
#include <map>
#include <unordered_map>
#include <comdef.h>
#include <d3d11.h>
#include <unordered_set>
#include <set>
#include <map>
#include "util_min.h"
#include <string>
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
	UINT mBufferBindPoint;
	MatrixBinding(UINT matrix_offset, UINT buffer_bind_point) : mMatrixOffset(matrix_offset)
		, mBufferBindPoint(buffer_bind_point) {};
	MatrixBinding() {};

	bool operator==(const MatrixBinding& p) const
	{
		return (mMatrixOffset == p.mMatrixOffset && mBufferBindPoint == p.mBufferBindPoint);
	}
	bool operator<(const MatrixBinding& p) const
	{
		if (mBufferBindPoint < p.mBufferBindPoint) return true;
		if (p.mBufferBindPoint < mBufferBindPoint) return false;

		if (mMatrixOffset < p.mMatrixOffset) return true;
		if (p.mMatrixOffset < mMatrixOffset) return false;

		return false;
	}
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
	bool operator==(const output_param& p) const
	{
		return (SemanticName == p.SemanticName && SemanticIndex == p.SemanticIndex && RegIndex == p.RegIndex && ComponentType == p.ComponentType && SystemValueType == p.SystemValueType && Mask == p.Mask);
	}
};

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
};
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
	std::set<uint32_t> offsets;
	MatrixInfo() : def(MatrixDef()), offsets(std::set<uint32_t>()) {};
	MatrixInfo(MatrixDef* pDef, std::set<uint32_t>* pOffsets) : def(*pDef), offsets(*pOffsets) {};
	MatrixInfo(std::set<uint32_t>* pOffsets) : offsets(*pOffsets) {};
};
struct pair_hash
{
	template <class T1, class T2>
	std::size_t operator() (const std::pair<T1, T2>& pair) const {
		//	return std::hash<T1>()(pair.first) ^ std::hash<T2>()(pair.second);
		std::size_t res = 0;
		hash_combine(res, pair.first);
		hash_combine(res, pair.second);
		return res;
	}
};
struct PosMatrixRelAddress
{
	uint32_t cbBuffer;
	uint32_t shaderPos;
	std::vector<std::vector<std::vector<uint32_t>>> offsets;
};
typedef std::vector<uint32_t> ShaderByteCode;
bool PatchD3D11ShaderDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, ShaderByteCode* pShaderBytecodeOutHud, SIZE_T* BytecodeLengthOutHud, ShaderByteCode* pShaderBytecodeOutAutoScissor, SIZE_T* BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAVs, int vPosReg, bool raster_transform_every_ret);
bool PatchD3D11ShaderDirectModeRasterizerHud(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, ShaderByteCode* pShaderBytecodeOutHud, SIZE_T* BytecodeLengthOutHud, ShaderByteCode* pShaderBytecodeOutAutoScissor, SIZE_T* BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAVs, int vPosReg, int VertexIDIndex, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret);
bool PatchD3D11ShaderDirectModeHud(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAVs, int vPosReg, int VertexIDIndex, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret);
bool PatchD3D11ShaderDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, ShaderByteCode* pShaderBytecodeOutAutoScissor, SIZE_T* BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAVs, int vPosReg);
bool PatchD3D11ShaderDirectModeUAV(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut);

bool AutoScissorPassthroughD3D11PS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, UINT vPosReg, UINT vsVPosIndex, std::vector<output_param>* pVSOutputSignature, bool psVPos);

bool PatchD3D11ShaderReplacementDirectMode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, const wchar_t* shaderType, int RTArrayIndex, int per_context_reg, bool stereoTransform, int CBNumber, int maxTransform, bool containsTexture2DUAVs, int vPosReg, bool raster_transform_every_ret);

void DMShaderAnalyzer(const void* pShaderBytecode, SIZE_T BytecodeLength, std::unordered_map<MatrixBinding, MatrixInfo>* pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>* pMatrixDefs, std::vector<uint32_t>* pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, bool all_matrices_from_bytecode, int stereo_reg, int ini_reg, std::vector<UINT>* pBoundTextures = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, bool* pContainsTexture2DUAVs = nullptr, std::vector<output_param>* pOutput_signature = nullptr, int* pOutputVPosReg = nullptr, int* pOutputVPosIndex = nullptr, int* pOutputMaxReg = nullptr, bool* pContainsRTArrayIndex = nullptr, int* pInputMaxReg = nullptr);
void DMShaderReflection(const void* pShaderBytecode, SIZE_T BytecodeLength, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool* pContainsTexture2DUAVs, int stereo_reg, int ini_reg, std::vector<UINT>* pOutputTargetRegs = nullptr, int *pOutputDepthReg = nullptr, bool* pUniformTarget = nullptr, bool* pUniformDepth = nullptr, int* pInputVPosReg = nullptr, std::vector<output_param>* pOutput_signature = nullptr, int* pOutputVPosReg = nullptr, int* pOutputVPosIndex = nullptr, int* pOutputMaxReg = nullptr, bool* pContainsRTArrayIndex = nullptr, int* pInputMaxReg = nullptr);