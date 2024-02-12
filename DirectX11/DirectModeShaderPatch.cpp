
#include "DirectModeShaderPatch.h"
#include "log.h"
#include "internal_includes/tokens.h"
#undef interface
#include "internal_includes/decode.h"
struct PossibleMatrixSrc
{
	uint32_t cbBindPoint;
	uint32_t cbOffset;
	std::vector<std::vector<uint32_t>> relOffset;
	bool DP4;
	bool standardPattern;

	bool operator==(const PossibleMatrixSrc& p) const
	{
		return (cbBindPoint == p.cbBindPoint && cbOffset == p.cbOffset && relOffset == p.relOffset && DP4 == p.DP4 && standardPattern == p.standardPattern);//&& swizzlePos == p.swizzlePos);
	}
};
struct PossibleMatrixDst
{
	OPERAND_TYPE dstType;
	uint32_t dstReg;
	std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>> components;
	//uint32_t componentIndex;
	PossibleMatrixDst(OPERAND_TYPE type, uint32_t reg) : dstType(type), dstReg(reg)//, componentIndex(componentIndex)//, compononentCount(1)
	{
	
	};
	bool operator==(const PossibleMatrixDst& p) const
	{
		return (dstType == p.dstType && dstReg == p.dstReg);//&& componentIndex == p.componentIndex);
	}
};
namespace std {

	//template <>
	//struct hash<PossibleMatrixDst>
	//{
	//	std::size_t operator()(const PossibleMatrixDst& param) const
	//	{
	//		std::size_t res = 0;
	//		hash_combine(res, param.dstReg);
	//		hash_combine(res, param.dstType);
	//		//for (auto it : param.componenets) {
	//		//	hash_combine(res, it.first);
	//		//}
	//		//hash_combine(res, param.componentIndex);
	//		return res;
	//	}
	//};
	template <>
	struct hash<PossibleMatrixSrc>
	{
		std::size_t operator()(const PossibleMatrixSrc& param) const
		{
			std::size_t res = 0;
			hash_combine(res, param.cbBindPoint);
			hash_combine(res, param.cbOffset);
			for (int x = 0; x < param.relOffset.size(); x++) 
			{
				for (int i = 0; i < param.relOffset[x].size(); i++)
					hash_combine(res, param.relOffset[x][i]);
			}
			hash_combine(res, param.DP4);
			hash_combine(res, param.standardPattern);
			return res;
		}
	};
};
uint32_t uint32_xor(uint32_t _a, uint32_t _b)
{
	return _a ^ _b;
}
uint32_t uint32_and(uint32_t _a, uint32_t _b)
{
	return _a & _b;
}
uint32_t uint32_orc(uint32_t _a, uint32_t _b)
{
	return _a | ~_b;
}
uint32_t uint32_rol(uint32_t _a, int32_t _sa)
{
	return (_a << _sa) | (_a >> (32 - _sa));
}
uint32_t uint32_ror(uint32_t _a, int32_t _sa)
{
	return (_a >> _sa) | (_a << (32 - _sa));
}
inline uint32_t dxbcMixF(uint32_t _b, uint32_t _c, uint32_t _d)
{
	const uint32_t tmp0 = uint32_xor(_c, _d);
	const uint32_t tmp1 = uint32_and(_b, tmp0);
	const uint32_t result = uint32_xor(_d, tmp1);

	return result;
}

inline uint32_t dxbcMixG(uint32_t _b, uint32_t _c, uint32_t _d)
{
	return dxbcMixF(_d, _b, _c);
}

inline uint32_t dxbcMixH(uint32_t _b, uint32_t _c, uint32_t _d)
{
	const uint32_t tmp0 = uint32_xor(_b, _c);
	const uint32_t result = uint32_xor(_d, tmp0);

	return result;
}

inline uint32_t dxbcMixI(uint32_t _b, uint32_t _c, uint32_t _d)
{
	const uint32_t tmp0 = uint32_orc(_b, _d);
	const uint32_t result = uint32_xor(_c, tmp0);

	return result;
}

void dxbcHashBlock(const uint32_t* data, uint32_t* hash)
{
	const uint32_t d0 = data[0];
	const uint32_t d1 = data[1];
	const uint32_t d2 = data[2];
	const uint32_t d3 = data[3];
	const uint32_t d4 = data[4];
	const uint32_t d5 = data[5];
	const uint32_t d6 = data[6];
	const uint32_t d7 = data[7];
	const uint32_t d8 = data[8];
	const uint32_t d9 = data[9];
	const uint32_t d10 = data[10];
	const uint32_t d11 = data[11];
	const uint32_t d12 = data[12];
	const uint32_t d13 = data[13];
	const uint32_t d14 = data[14];
	const uint32_t d15 = data[15];

	uint32_t aa = hash[0];
	uint32_t bb = hash[1];
	uint32_t cc = hash[2];
	uint32_t dd = hash[3];

	aa = bb + uint32_rol(aa + dxbcMixF(bb, cc, dd) + d0 + 0xd76aa478, 7);
	dd = aa + uint32_rol(dd + dxbcMixF(aa, bb, cc) + d1 + 0xe8c7b756, 12);
	cc = dd + uint32_ror(cc + dxbcMixF(dd, aa, bb) + d2 + 0x242070db, 15);
	bb = cc + uint32_ror(bb + dxbcMixF(cc, dd, aa) + d3 + 0xc1bdceee, 10);
	aa = bb + uint32_rol(aa + dxbcMixF(bb, cc, dd) + d4 + 0xf57c0faf, 7);
	dd = aa + uint32_rol(dd + dxbcMixF(aa, bb, cc) + d5 + 0x4787c62a, 12);
	cc = dd + uint32_ror(cc + dxbcMixF(dd, aa, bb) + d6 + 0xa8304613, 15);
	bb = cc + uint32_ror(bb + dxbcMixF(cc, dd, aa) + d7 + 0xfd469501, 10);
	aa = bb + uint32_rol(aa + dxbcMixF(bb, cc, dd) + d8 + 0x698098d8, 7);
	dd = aa + uint32_rol(dd + dxbcMixF(aa, bb, cc) + d9 + 0x8b44f7af, 12);
	cc = dd + uint32_ror(cc + dxbcMixF(dd, aa, bb) + d10 + 0xffff5bb1, 15);
	bb = cc + uint32_ror(bb + dxbcMixF(cc, dd, aa) + d11 + 0x895cd7be, 10);
	aa = bb + uint32_rol(aa + dxbcMixF(bb, cc, dd) + d12 + 0x6b901122, 7);
	dd = aa + uint32_rol(dd + dxbcMixF(aa, bb, cc) + d13 + 0xfd987193, 12);
	cc = dd + uint32_ror(cc + dxbcMixF(dd, aa, bb) + d14 + 0xa679438e, 15);
	bb = cc + uint32_ror(bb + dxbcMixF(cc, dd, aa) + d15 + 0x49b40821, 10);

	aa = bb + uint32_rol(aa + dxbcMixG(bb, cc, dd) + d1 + 0xf61e2562, 5);
	dd = aa + uint32_rol(dd + dxbcMixG(aa, bb, cc) + d6 + 0xc040b340, 9);
	cc = dd + uint32_rol(cc + dxbcMixG(dd, aa, bb) + d11 + 0x265e5a51, 14);
	bb = cc + uint32_ror(bb + dxbcMixG(cc, dd, aa) + d0 + 0xe9b6c7aa, 12);
	aa = bb + uint32_rol(aa + dxbcMixG(bb, cc, dd) + d5 + 0xd62f105d, 5);
	dd = aa + uint32_rol(dd + dxbcMixG(aa, bb, cc) + d10 + 0x02441453, 9);
	cc = dd + uint32_rol(cc + dxbcMixG(dd, aa, bb) + d15 + 0xd8a1e681, 14);
	bb = cc + uint32_ror(bb + dxbcMixG(cc, dd, aa) + d4 + 0xe7d3fbc8, 12);
	aa = bb + uint32_rol(aa + dxbcMixG(bb, cc, dd) + d9 + 0x21e1cde6, 5);
	dd = aa + uint32_rol(dd + dxbcMixG(aa, bb, cc) + d14 + 0xc33707d6, 9);
	cc = dd + uint32_rol(cc + dxbcMixG(dd, aa, bb) + d3 + 0xf4d50d87, 14);
	bb = cc + uint32_ror(bb + dxbcMixG(cc, dd, aa) + d8 + 0x455a14ed, 12);
	aa = bb + uint32_rol(aa + dxbcMixG(bb, cc, dd) + d13 + 0xa9e3e905, 5);
	dd = aa + uint32_rol(dd + dxbcMixG(aa, bb, cc) + d2 + 0xfcefa3f8, 9);
	cc = dd + uint32_rol(cc + dxbcMixG(dd, aa, bb) + d7 + 0x676f02d9, 14);
	bb = cc + uint32_ror(bb + dxbcMixG(cc, dd, aa) + d12 + 0x8d2a4c8a, 12);

	aa = bb + uint32_rol(aa + dxbcMixH(bb, cc, dd) + d5 + 0xfffa3942, 4);
	dd = aa + uint32_rol(dd + dxbcMixH(aa, bb, cc) + d8 + 0x8771f681, 11);
	cc = dd + uint32_rol(cc + dxbcMixH(dd, aa, bb) + d11 + 0x6d9d6122, 16);
	bb = cc + uint32_ror(bb + dxbcMixH(cc, dd, aa) + d14 + 0xfde5380c, 9);
	aa = bb + uint32_rol(aa + dxbcMixH(bb, cc, dd) + d1 + 0xa4beea44, 4);
	dd = aa + uint32_rol(dd + dxbcMixH(aa, bb, cc) + d4 + 0x4bdecfa9, 11);
	cc = dd + uint32_rol(cc + dxbcMixH(dd, aa, bb) + d7 + 0xf6bb4b60, 16);
	bb = cc + uint32_ror(bb + dxbcMixH(cc, dd, aa) + d10 + 0xbebfbc70, 9);
	aa = bb + uint32_rol(aa + dxbcMixH(bb, cc, dd) + d13 + 0x289b7ec6, 4);
	dd = aa + uint32_rol(dd + dxbcMixH(aa, bb, cc) + d0 + 0xeaa127fa, 11);
	cc = dd + uint32_rol(cc + dxbcMixH(dd, aa, bb) + d3 + 0xd4ef3085, 16);
	bb = cc + uint32_ror(bb + dxbcMixH(cc, dd, aa) + d6 + 0x04881d05, 9);
	aa = bb + uint32_rol(aa + dxbcMixH(bb, cc, dd) + d9 + 0xd9d4d039, 4);
	dd = aa + uint32_rol(dd + dxbcMixH(aa, bb, cc) + d12 + 0xe6db99e5, 11);
	cc = dd + uint32_rol(cc + dxbcMixH(dd, aa, bb) + d15 + 0x1fa27cf8, 16);
	bb = cc + uint32_ror(bb + dxbcMixH(cc, dd, aa) + d2 + 0xc4ac5665, 9);

	aa = bb + uint32_rol(aa + dxbcMixI(bb, cc, dd) + d0 + 0xf4292244, 6);
	dd = aa + uint32_rol(dd + dxbcMixI(aa, bb, cc) + d7 + 0x432aff97, 10);
	cc = dd + uint32_rol(cc + dxbcMixI(dd, aa, bb) + d14 + 0xab9423a7, 15);
	bb = cc + uint32_ror(bb + dxbcMixI(cc, dd, aa) + d5 + 0xfc93a039, 11);
	aa = bb + uint32_rol(aa + dxbcMixI(bb, cc, dd) + d12 + 0x655b59c3, 6);
	dd = aa + uint32_rol(dd + dxbcMixI(aa, bb, cc) + d3 + 0x8f0ccc92, 10);
	cc = dd + uint32_rol(cc + dxbcMixI(dd, aa, bb) + d10 + 0xffeff47d, 15);
	bb = cc + uint32_ror(bb + dxbcMixI(cc, dd, aa) + d1 + 0x85845dd1, 11);
	aa = bb + uint32_rol(aa + dxbcMixI(bb, cc, dd) + d8 + 0x6fa87e4f, 6);
	dd = aa + uint32_rol(dd + dxbcMixI(aa, bb, cc) + d15 + 0xfe2ce6e0, 10);
	cc = dd + uint32_rol(cc + dxbcMixI(dd, aa, bb) + d6 + 0xa3014314, 15);
	bb = cc + uint32_ror(bb + dxbcMixI(cc, dd, aa) + d13 + 0x4e0811a1, 11);
	aa = bb + uint32_rol(aa + dxbcMixI(bb, cc, dd) + d4 + 0xf7537e82, 6);
	dd = aa + uint32_rol(dd + dxbcMixI(aa, bb, cc) + d11 + 0xbd3af235, 10);
	cc = dd + uint32_rol(cc + dxbcMixI(dd, aa, bb) + d2 + 0x2ad7d2bb, 15);
	bb = cc + uint32_ror(bb + dxbcMixI(cc, dd, aa) + d9 + 0xeb86d391, 11);

	hash[0] += aa;
	hash[1] += bb;
	hash[2] += cc;
	hash[3] += dd;
}

// dxbc hash function is slightly modified version of MD5 hash.
// https://web.archive.org/web/20190207230524/https://tools.ietf.org/html/rfc1321
// https://web.archive.org/web/20190207230538/http://www.efgh.com/software/md5.txt
//
// Assumption is that data pointer, size are both 4-byte aligned,
// and little endian.
//
void dxbcHash(const void* _data, uint32_t _size, void* _digest)
{
	uint32_t hash[4] =
	{
		0x67452301,
		0xefcdab89,
		0x98badcfe,
		0x10325476,
	};

	const uint32_t* data = (const uint32_t*)_data;
	for (uint32_t ii = 0, num = _size / 64; ii < num; ++ii)
	{
		dxbcHashBlock(data, hash);
		data += 16;
	}

	uint32_t last[16];
	std::memset(last, 0, sizeof(last));

	const uint32_t remaining = _size & 0x3f;

	if (remaining >= 56)
	{
		std::memcpy(&last[0], data, remaining);
		last[remaining / 4] = 0x80;
		dxbcHashBlock(last, hash);

		std::memset(&last[1], 0, 56);
	}
	else
	{
		std::memcpy(&last[1], data, remaining);
		last[1 + remaining / 4] = 0x80;
	}

	last[0] = _size * 8;
	last[15] = _size * 2 + 1;
	dxbcHashBlock(last, hash);

	std::memcpy(_digest, hash, 16);
}

typedef struct DXBCContainerHeaderTAG
{
	unsigned fourcc;
	uint32_t unk[4];
	uint32_t one;
	uint32_t totalSize;
	uint32_t chunkCount;
} DXBCContainerHeader;

typedef struct DXBCChunkHeaderTAG
{
	unsigned fourcc;
	unsigned size;
} DXBCChunkHeader;
#define FOURCC(a, b, c, d) ((uint32_t)(uint8_t)(a) | ((uint32_t)(uint8_t)(b) << 8) | ((uint32_t)(uint8_t)(c) << 16) | ((uint32_t)(uint8_t)(d) << 24 ))
enum { FOURCC_DXBC = FOURCC('D', 'X', 'B', 'C') }; //DirectX byte code
enum { FOURCC_SHDR = FOURCC('S', 'H', 'D', 'R') }; //Shader model 4 code
enum { FOURCC_SHEX = FOURCC('S', 'H', 'E', 'X') }; //Shader model 5 code
enum { FOURCC_RDEF = FOURCC('R', 'D', 'E', 'F') }; //Resource definition (e.g. constant buffers)
enum { FOURCC_ISGN = FOURCC('I', 'S', 'G', 'N') }; //Input signature
enum { FOURCC_IFCE = FOURCC('I', 'F', 'C', 'E') }; //Interface (for dynamic linking)
enum { FOURCC_OSGN = FOURCC('O', 'S', 'G', 'N') }; //Output signature
enum { FOURCC_PSGN = FOURCC('P', 'C', 'S', 'G') }; //Patch-constant signature

enum { FOURCC_ISG1 = FOURCC('I', 'S', 'G', '1') }; //Input signature with Stream and MinPrecision
enum { FOURCC_OSG1 = FOURCC('O', 'S', 'G', '1') }; //Output signature with Stream and MinPrecision
enum { FOURCC_OSG5 = FOURCC('O', 'S', 'G', '5') }; //Output signature with Stream

enum { FOURCC_STAT = FOURCC('S', 'T', 'A', 'T') };
typedef union UnFloatingPointIEEE754
{
	struct
	{
		unsigned int mantissa : 23;
		unsigned int exponent : 8;
		unsigned int sign : 1;
	} raw;
	float f;
} UFloatingPointIEEE754;
#define NTH_BIT(b, n) ((b >> n) & 0x1)

#define BYTE_TO_BIN(b)   (( b & 0x80 ) ) |\
            (( b & 0x40 ) ) |\
            (( b & 0x20 ) ) |\
            (( b & 0x10 ) ) |\
            (( b & 0x08 ) ) |\
            (( b & 0x04 ) ) |\
            (( b & 0x02 ) ) |\
            ( b & 0x01 )

#define MANTISSA_TO_BIN(b)  (( b & 0x400000 ) ) |\
             (( b & 0x200000 ) ) |\
             (( b & 0x100000 ) ) |\
             (( b &  0x80000 ) ) |\
             (( b &  0x40000 ) ) |\
             (( b &  0x20000 ) ) |\
             (( b &  0x10000 ) ) |\
             (( b &  0x8000 ) ) |\
             (( b &  0x4000 ) ) |\
             (( b &  0x2000 ) ) |\
             (( b &  0x1000 ) ) |\
             (( b &  0x800 ) ) |\
             (( b &  0x400 ) ) |\
             (( b &  0x200 ) ) |\
             (( b &  0x100 ) ) |\
             (( b &  0x80 ) ) |\
             (( b &  0x40 ) ) |\
             (( b &  0x20 ) ) |\
             (( b &  0x10 ) ) |\
             (( b &  0x08 ) ) |\
             (( b &  0x04 ) ) |\
             (( b &  0x02 ) ) |\
              ( b & 0x01 )
uint32_t pack754_32(float f)
{
	UFloatingPointIEEE754 ieee754;
	uint32_t    floatingToIntValue = 0;
	ieee754.f = f;
	floatingToIntValue = (((NTH_BIT(ieee754.raw.sign, 0) << 8) |
		(BYTE_TO_BIN(ieee754.raw.exponent))) << 23) | MANTISSA_TO_BIN(ieee754.raw.mantissa);
	return floatingToIntValue;
}

RESOURCE_DIMENSION D3D_SRV_DIMENSION_TO_RESOURCE_DIMENSION(D3D_SRV_DIMENSION dim)
{
	switch (dim)
	{
	case D3D_SRV_DIMENSION_TEXTURE2D:
		return RESOURCE_DIMENSION_TEXTURE2D;
	case D3D_SRV_DIMENSION_TEXTURE2DARRAY:
		return RESOURCE_DIMENSION_TEXTURE2DARRAY;
	case D3D_SRV_DIMENSION_TEXTURE2DMS:
		return RESOURCE_DIMENSION_TEXTURE2DMS;
	case D3D_SRV_DIMENSION_TEXTURE2DMSARRAY:
		return RESOURCE_DIMENSION_TEXTURE2DMSARRAY;
	case D3D_SRV_DIMENSION_TEXTURECUBE:
		return RESOURCE_DIMENSION_TEXTURECUBE;
	case D3D_SRV_DIMENSION_TEXTURECUBEARRAY:
		return RESOURCE_DIMENSION_TEXTURECUBEARRAY;
	default:
		return RESOURCE_DIMENSION_UNKNOWN;
	}
}
bool is_declaration(OPCODE_TYPE eOpcode)
{
	switch (eOpcode)
	{
	case OPCODE_DCL_RESOURCE: // DCL* opcodes have
	case OPCODE_DCL_CONSTANT_BUFFER: // custom operand formats.
	case OPCODE_DCL_SAMPLER:
	case OPCODE_DCL_INDEX_RANGE:
	case OPCODE_DCL_GS_OUTPUT_PRIMITIVE_TOPOLOGY:
	case OPCODE_DCL_GS_INPUT_PRIMITIVE:
	case OPCODE_DCL_MAX_OUTPUT_VERTEX_COUNT:
	case OPCODE_DCL_TESS_PARTITIONING:
	case OPCODE_DCL_TESS_DOMAIN:
	case OPCODE_DCL_TESS_OUTPUT_PRIMITIVE:
	case OPCODE_DCL_THREAD_GROUP:
	case OPCODE_DCL_INPUT:
	case OPCODE_DCL_INPUT_SIV:
	case OPCODE_DCL_INPUT_PS:
	case OPCODE_DCL_INPUT_SGV:
	case OPCODE_DCL_INPUT_PS_SGV:
	case OPCODE_DCL_INPUT_PS_SIV:
	case OPCODE_DCL_OUTPUT:
	case OPCODE_DCL_OUTPUT_SGV:
	case OPCODE_DCL_OUTPUT_SIV:
	case OPCODE_DCL_TEMPS:
	case OPCODE_DCL_INDEXABLE_TEMP:
	case OPCODE_DCL_GLOBAL_FLAGS:
	case OPCODE_DCL_INTERFACE:
	case OPCODE_DCL_FUNCTION_BODY:
	case OPCODE_DCL_FUNCTION_TABLE:
	case OPCODE_DCL_INPUT_CONTROL_POINT_COUNT:
	case OPCODE_HS_DECLS:
	case OPCODE_DCL_OUTPUT_CONTROL_POINT_COUNT:
	case OPCODE_HS_JOIN_PHASE:
	case OPCODE_HS_FORK_PHASE:
	case OPCODE_HS_CONTROL_POINT_PHASE:
	case OPCODE_DCL_HS_FORK_PHASE_INSTANCE_COUNT:
	case OPCODE_CUSTOMDATA:
	case OPCODE_DCL_HS_MAX_TESSFACTOR:
	case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
	case OPCODE_DCL_UNORDERED_ACCESS_VIEW_RAW:
	case OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED:
	case OPCODE_DCL_RESOURCE_STRUCTURED:
	case OPCODE_DCL_RESOURCE_RAW:
	case OPCODE_DCL_THREAD_GROUP_SHARED_MEMORY_STRUCTURED:
	case OPCODE_DCL_THREAD_GROUP_SHARED_MEMORY_RAW:
	case OPCODE_DCL_STREAM:
	case OPCODE_DCL_GS_INSTANCE_COUNT:
		/*case OPCODE_DCL_STREAM:
		case OPCODE_DCL_FUNCTION_BODY:
		case OPCODE_DCL_FUNCTION_TABLE:
		case OPCODE_DCL_INTERFACE:

		case OPCODE_DCL_INPUT_CONTROL_POINT_COUNT:
		case OPCODE_DCL_OUTPUT_CONTROL_POINT_COUNT:
		case OPCODE_DCL_TESS_DOMAIN:
		case OPCODE_DCL_TESS_PARTITIONING:
		case OPCODE_DCL_TESS_OUTPUT_PRIMITIVE:
		case OPCODE_DCL_HS_MAX_TESSFACTOR :
		case OPCODE_DCL_HS_FORK_PHASE_INSTANCE_COUNT:*/
	case OPCODE_DCL_HS_JOIN_PHASE_INSTANCE_COUNT:

		//case OPCODE_DCL_THREAD_GROUP:
		//case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
		//case OPCODE_DCL_UNORDERED_ACCESS_VIEW_RAW:
		//case OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED:
		//case OPCODE_DCL_THREAD_GROUP_SHARED_MEMORY_RAW:
		//case OPCODE_DCL_THREAD_GROUP_SHARED_MEMORY_STRUCTURED:
		//case OPCODE_DCL_RESOURCE_RAW:
		//case OPCODE_DCL_RESOURCE_STRUCTURED:
		return true;
	default:
		return false;
	}
}
bool isInput(OPCODE_TYPE opcode)
{
	switch (opcode)
	{
	case OPCODE_DCL_INPUT:
	case OPCODE_DCL_INPUT_SGV:
	case OPCODE_DCL_INPUT_SIV:
	case OPCODE_DCL_INPUT_PS:
	case OPCODE_DCL_INPUT_PS_SGV:
	case OPCODE_DCL_INPUT_PS_SIV:
		return true;
	default:
		return false;
	}
}
bool isOutput(OPCODE_TYPE opcode)
{
	switch (opcode)
	{
	case OPCODE_DCL_OUTPUT:
	case OPCODE_DCL_OUTPUT_SGV:
	case OPCODE_DCL_OUTPUT_SIV:
		return true;
	default:
		return false;
	}
}
void OffsetOutputReg(uint32_t* ins_token, int& ins_offset, uint32_t ins_length)//std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pIns_operands)
{
	uint32_t* operand = (ins_token + ins_offset);
	uint32_t* operand_reg = nullptr;
	uint32_t num_tokens = 1;
	OPERAND_TYPE type = DecodeOperandType(*operand);
	OPERAND_NUM_COMPONENTS eNumComponents = DecodeOperandNumComponents(*operand);
	int iIndexDims = DecodeOperandIndexDimension(*operand);
	uint32_t extended = 0;
	while (DecodeIsOperandExtended(*(operand + extended)) && extended < ins_length)
	{
		num_tokens++;
		extended++;
		continue;
	}
	int iNumComponents;
	switch (eNumComponents)
	{
	case OPERAND_1_COMPONENT:
	{
		iNumComponents = 1;
		break;
	}
	case OPERAND_4_COMPONENT:
	{
		iNumComponents = 4;
		break;
	}
	default:
	{
		iNumComponents = 0;
		break;
	}
	}
	if (type == OPERAND_TYPE_IMMEDIATE32)
	{
		for (uint32_t i = 0; i < iNumComponents; ++i)
			num_tokens++;
	}
	else {
		if (type == OPERAND_TYPE_IMMEDIATE64)
		{
			for (uint32_t i = 0; i < iNumComponents; ++i)
				num_tokens += 2;
		}
	}

	for (uint32_t i = 0; i < iIndexDims; ++i)
	{
		OPERAND_INDEX_REPRESENTATION eRep = DecodeOperandIndexRepresentation(i, *operand);
		switch (eRep)
		{
		case OPERAND_INDEX_IMMEDIATE32:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			break;
		}
		case OPERAND_INDEX_RELATIVE:
		{
			OffsetOutputReg(operand + num_tokens, ins_offset, ins_length);
			num_tokens++;
			break;
		}
		case OPERAND_INDEX_IMMEDIATE32_PLUS_RELATIVE:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			num_tokens++;
			OffsetOutputReg(operand + num_tokens, ins_offset, ins_length);
			num_tokens++;
			break;
		}
		default:
		{
			break;
		}
		}
		num_tokens++;
	}
	//pIns_Reg->push_back(OperandReg{ operand, operand_reg, num_tokens, type, DecodeOperand4CompMask(*operand) });
	if (type == OPERAND_TYPE_OUTPUT)
		*operand_reg += 1;

	ins_offset += num_tokens;
	//operand_index++;
}
void OffsetInputOutputReg(uint32_t* ins_token, int& ins_offset, uint32_t ins_length)//std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pIns_operands)
{
	uint32_t* operand = (ins_token + ins_offset);
	uint32_t* operand_reg = nullptr;
	uint32_t num_tokens = 1;
	OPERAND_TYPE type = DecodeOperandType(*operand);
	OPERAND_NUM_COMPONENTS eNumComponents = DecodeOperandNumComponents(*operand);
	int iIndexDims = DecodeOperandIndexDimension(*operand);
	uint32_t extended = 0;
	while (DecodeIsOperandExtended(*(operand + extended)) && extended < ins_length)
	{
		num_tokens++;
		extended++;
		continue;
	}
	int iNumComponents;
	switch (eNumComponents)
	{
	case OPERAND_1_COMPONENT:
	{
		iNumComponents = 1;
		break;
	}
	case OPERAND_4_COMPONENT:
	{
		iNumComponents = 4;
		break;
	}
	default:
	{
		iNumComponents = 0;
		break;
	}
	}
	if (type == OPERAND_TYPE_IMMEDIATE32)
	{
		for (uint32_t i = 0; i < iNumComponents; ++i)
			num_tokens++;
	}
	else {
		if (type == OPERAND_TYPE_IMMEDIATE64)
		{
			for (uint32_t i = 0; i < iNumComponents; ++i)
				num_tokens += 2;
		}
	}

	for (uint32_t i = 0; i < iIndexDims; ++i)
	{
		OPERAND_INDEX_REPRESENTATION eRep = DecodeOperandIndexRepresentation(i, *operand);
		switch (eRep)
		{
		case OPERAND_INDEX_IMMEDIATE32:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			break;
		}
		case OPERAND_INDEX_RELATIVE:
		{
			OffsetOutputReg(operand + num_tokens, ins_offset, ins_length);
			num_tokens++;
			break;
		}
		case OPERAND_INDEX_IMMEDIATE32_PLUS_RELATIVE:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			num_tokens++;
			OffsetOutputReg(operand + num_tokens, ins_offset, ins_length);
			num_tokens++;
			break;
		}
		default:
		{
			break;
		}
		}
		num_tokens++;
	}
	//pIns_Reg->push_back(OperandReg{ operand, operand_reg, num_tokens, type, DecodeOperand4CompMask(*operand) });
	if (type == OPERAND_TYPE_OUTPUT || type == OPERAND_TYPE_INPUT)
		*operand_reg += 1;

	ins_offset += num_tokens;
	//operand_index++;
}
void OffsetInputReg(uint32_t* ins_token, int& ins_offset, uint32_t ins_length, bool vPosDef, UINT vPosReg)//std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pIns_operands)
{
	uint32_t* operand = (ins_token + ins_offset);
	uint32_t* operand_reg = nullptr;
	uint32_t num_tokens = 1;
	OPERAND_TYPE type = DecodeOperandType(*operand);
	OPERAND_NUM_COMPONENTS eNumComponents = DecodeOperandNumComponents(*operand);
	int iIndexDims = DecodeOperandIndexDimension(*operand);
	uint32_t extended = 0;
	while (DecodeIsOperandExtended(*(operand + extended)) && extended < ins_length)
	{
		num_tokens++;
		extended++;
		continue;
	}
	int iNumComponents;
	switch (eNumComponents)
	{
	case OPERAND_1_COMPONENT:
	{
		iNumComponents = 1;
		break;
	}
	case OPERAND_4_COMPONENT:
	{
		iNumComponents = 4;
		break;
	}
	default:
	{
		iNumComponents = 0;
		break;
	}
	}
	if (type == OPERAND_TYPE_IMMEDIATE32)
	{
		for (uint32_t i = 0; i < iNumComponents; ++i)
			num_tokens++;
	}
	else {
		if (type == OPERAND_TYPE_IMMEDIATE64)
		{
			for (uint32_t i = 0; i < iNumComponents; ++i)
				num_tokens += 2;
		}
	}

	for (uint32_t i = 0; i < iIndexDims; ++i)
	{
		OPERAND_INDEX_REPRESENTATION eRep = DecodeOperandIndexRepresentation(i, *operand);
		switch (eRep)
		{
		case OPERAND_INDEX_IMMEDIATE32:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			break;
		}
		case OPERAND_INDEX_RELATIVE:
		{
			OffsetInputReg(operand + num_tokens, ins_offset, ins_length, vPosDef, vPosReg);
			num_tokens++;
			break;
		}
		case OPERAND_INDEX_IMMEDIATE32_PLUS_RELATIVE:
		{
			if (i == 0)
				operand_reg = (operand + num_tokens);
			num_tokens++;
			OffsetInputReg(operand + num_tokens, ins_offset, ins_length, vPosDef, vPosReg);
			num_tokens++;
			break;
		}
		default:
		{
			break;
		}
		}
		num_tokens++;
	}
	//pIns_Reg->push_back(OperandReg{ operand, operand_reg, num_tokens, type, DecodeOperand4CompMask(*operand) });
	if (type == OPERAND_TYPE_INPUT && operand_reg)
	{
		if (!vPosDef && *operand_reg >= vPosReg)
			*operand_reg += 2;
		else
			*operand_reg += 1;
	}

	ins_offset += num_tokens;
	//operand_index++;
}
void OffsetInstructionOutputReg(uint32_t* ins_token, uint32_t ins_length)// std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pInsOperands)
{
	int x = 0;
	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
	{
		x++;
		continue;
	}
	x++;
	while (x < ins_length)
		OffsetOutputReg(ins_token, x, ins_length);
}
void OffsetInstructionInputOutputReg(uint32_t* ins_token, uint32_t ins_length)// std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pInsOperands)
{
	int x = 0;
	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
	{
		x++;
		continue;
	}
	x++;
	while (x < ins_length)
		OffsetInputOutputReg(ins_token, x, ins_length);
}
void OffsetInstructionInputReg(uint32_t* ins_token, uint32_t ins_length, bool vPosDef, UINT vPosReg)// std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pInsOperands)
{
	int x = 0;
	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
	{
		x++;
		continue;
	}
	x++;
	while (x < ins_length)
		OffsetInputReg(ins_token, x, ins_length, vPosDef, vPosReg);
}
bool PatchPixelShader(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, int32_t* p_insertPos, UINT vPosReg, bool vPosDef, uint32_t* svgInputs)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	uint32_t* pTempDecl = nullptr;
	//int position_index = -1;
	bool declarations = false;
	bool posInput = false;
	//pui32CurrentToken += 2;
	uint32_t slot;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;// = DecodeInstructionLength(*pui32CurrentToken);
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				if (eOpcode == OPCODE_DCL_TEMPS)
					pTempDecl = (pui32CurrentToken + 1);
				else if (isInput(eOpcode))
				{
					LogDebug("vPosDef - %i, vPosReg - %i\n", vPosDef, vPosReg);
					if (eOpcode == OPCODE_DCL_INPUT_PS_SIV && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
						posInput = true;
					else if (eOpcode == OPCODE_DCL_INPUT_PS_SGV && (!vPosDef && *(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) >= vPosReg)) {
						LogDebug("OPCODE_DCL_INPUT_PS_SGV \n");
						*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 1;
						(*svgInputs)++;
					}
					*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 1;
				}
			}
			else if (declarations)
			{
				if (*p_insertPos == -1)
					*p_insertPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
				switch (eOpcode)
				{
				case OPCODE_RET:
					break;
					/*case OPCODE_LD_STRUCTURED:
					case OPCODE_LD_RAW:
					case OPCODE_LD_UAV_TYPED:
						if (pUAVsRead)
						{
							slot = *(pui32CurrentToken + (ui32TokenLength - 1));
							if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) != pUAVsRead->end())
								pUAVsRead->emplace_back(slot);
						}
						OffsetInstructionInputReg(pui32CurrentToken, ui32TokenLength, vPosDef, vPosReg);
						break;
					case OPCODE_STORE_STRUCTURED:
					case OPCODE_STORE_RAW:
					case OPCODE_STORE_UAV_TYPED:
						if (pUAVsWrite)
						{
							slot = *(pui32CurrentToken + (ui32TokenLength - 1));
							if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) != pUAVsWrite->end())
								pUAVsWrite->emplace_back(slot);
						}
						OffsetInstructionInputReg(pui32CurrentToken, ui32TokenLength, vPosDef, vPosReg);
						break;*/
				default:
					OffsetInstructionInputReg(pui32CurrentToken, ui32TokenLength, vPosDef, vPosReg);
					/*for (uint32_t i = 1; i < ui32TokenLength; ++i)
					{
						OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
						if (type == OPERAND_TYPE_INPUT)
						{
							if (DecodeIsOperandExtended(*(pui32CurrentToken + i)))
							{
								if (!vPosDef && *(pui32CurrentToken + i + 2) >= vPosReg)
									*(pui32CurrentToken + i + 2) += 3;
								else
									*(pui32CurrentToken + i + 2) += 2;
							}
							else {
								if (!vPosDef && *(pui32CurrentToken + i + 1) >= vPosReg)
									*(pui32CurrentToken + i + 1) += 3;
								else
									*(pui32CurrentToken + i + 1) += 2;
							}

						}
					}*/
				}
			}
		}

		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}
	if (*p_insertPos < 0)
	{
		LogDebug("Direct Mode Patching - Could not find end of declarations \n");
		return false;
	}
	/*if (*p_position_index < 0)
	{
		LogDebug("Direct Mode Patching - Could not find position index \n");
		return false;
	}*/
	/*if (*p_position_index >= 0)
		*p_position_index += 2;
	else
		*p_position_index = 2;*/
	UINT newVPosReg = vPosReg + 1;

	//uint32_t insert_pos_index = ((uint32_t*)p_insertPos - pShaderBytecodeOut->data());
	//LogDebug("Direct Mode Patching - insert_pos_index - %zu \n", insert_pos_index);

	//*p_extra_tokens = 8;


	uint32_t tempIndex = 0;
	//*p_extra_tokens = 0;

	if (posInput)
	{
		if (pTempDecl) {
			tempIndex = *pTempDecl;
			*pTempDecl += 1;
			*p_extra_tokens = 3;
			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + *p_insertPos, *p_extra_tokens, 0);

			(*pShaderBytecodeOut)[*p_insertPos + 0] = (((INTERPOLATION_LINEAR_NOPERSPECTIVE << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (3 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 1] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 2] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 3] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 4] = (((INTERPOLATION_CONSTANT << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (4 << 24)));
			//(*pShaderBytecodeOut)[*p_insertPos + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOut)[*p_insertPos + 6] = 1;
			//(*pShaderBytecodeOut)[*p_insertPos + 7] = 0;
		}
		else {
			*p_extra_tokens = 5;
			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + *p_insertPos, *p_extra_tokens, 0);
			(*pShaderBytecodeOut)[*p_insertPos + 0] = (((INTERPOLATION_LINEAR_NOPERSPECTIVE << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (3 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 1] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 2] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 3] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 4] = (((INTERPOLATION_CONSTANT << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (4 << 24)));
			//(*pShaderBytecodeOut)[*p_insertPos + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOut)[*p_insertPos + 6] = 1;
			//(*pShaderBytecodeOut)[*p_insertPos + 7] = 0;
			(*pShaderBytecodeOut)[*p_insertPos + 3] = OPCODE_DCL_TEMPS + (2 << 24);
			(*pShaderBytecodeOut)[*p_insertPos + 4] = 1;
		}
	}
	else
	{
		if (pTempDecl) {
			tempIndex = *pTempDecl;
			*pTempDecl += 1;
			*p_extra_tokens = 7;
			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + *p_insertPos, *p_extra_tokens, 0);

			(*pShaderBytecodeOut)[*p_insertPos + 0] = (((INTERPOLATION_LINEAR_NOPERSPECTIVE << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (3 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 1] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 2] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 3] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 4] = (((INTERPOLATION_CONSTANT << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (4 << 24)));
			//(*pShaderBytecodeOut)[*p_insertPos + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOut)[*p_insertPos + 6] = 1;
			//(*pShaderBytecodeOut)[*p_insertPos + 7] = 0;
			(*pShaderBytecodeOut)[*p_insertPos + 3] = (((INTERPOLATION_LINEAR << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS_SIV + (4 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 4] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 5] = newVPosReg;
			(*pShaderBytecodeOut)[*p_insertPos + 6] = NAME_POSITION & 0x0000ffff;
		}
		else {
			*p_extra_tokens = 9;
			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + *p_insertPos, *p_extra_tokens, 0);
			(*pShaderBytecodeOut)[*p_insertPos + 0] = (((INTERPOLATION_LINEAR_NOPERSPECTIVE << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (3 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 1] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 2] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 3] = 0;
			//(*pShaderBytecodeOut)[*p_insertPos + 4] = (((INTERPOLATION_CONSTANT << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS + (4 << 24)));
			//(*pShaderBytecodeOut)[*p_insertPos + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOut)[*p_insertPos + 6] = 1;
			//(*pShaderBytecodeOut)[*p_insertPos + 7] = 0;
			(*pShaderBytecodeOut)[*p_insertPos + 3] = (((INTERPOLATION_LINEAR << 11) & 0x00007800) | (OPCODE_DCL_INPUT_PS_SIV + (4 << 24)));
			(*pShaderBytecodeOut)[*p_insertPos + 4] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[*p_insertPos + 5] = newVPosReg;
			(*pShaderBytecodeOut)[*p_insertPos + 6] = NAME_POSITION & 0x0000ffff;
			(*pShaderBytecodeOut)[*p_insertPos + 7] = OPCODE_DCL_TEMPS + (2 << 24);
			(*pShaderBytecodeOut)[*p_insertPos + 8] = 1;
		}
	}

	/*p_to_insert->push_back(OPCODE_ROUND_NI + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(0);*/

	/*p_to_insert->push_back(OPCODE_ADD + (8 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);

	p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	p_to_insert->push_back(0);*/

	//p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	//p_to_insert->push_back(tempIndex);


	/*p_to_insert->push_back(OPCODE_ADD + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(1);*/

	/*p_to_insert->push_back(OPCODE_ADD + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	p_to_insert->push_back(1);*/

	p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(0);

	/*p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);*/

	p_to_insert->push_back((OPCODE_DISCARD | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back((OPCODE_RETC | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);

	/*p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);*/

	p_to_insert->push_back((OPCODE_DISCARD | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back((OPCODE_RETC | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	/*p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);*/

	p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(0);

	p_to_insert->push_back((OPCODE_DISCARD | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back((OPCODE_RETC | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	/*p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);*/
	p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(newVPosReg);

	p_to_insert->push_back((OPCODE_DISCARD | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back((OPCODE_RETC | ((1 << 18) & 0x00040000)) + (3 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	return true;
}

bool PatchGeometryHullDomainShader(ShaderByteCode* pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>* pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, int64_t* p_insertPos, UINT vPosReg, int inputVPosReg, int* pOutputVPosReg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	//int64_t retPos = -1;
	bool declarations = false;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				//if (eOpcode == OPCODE_DCL_TEMPS)
					//pTempDecl = (pui32CurrentToken + 1);
				//else
				if (isInput(eOpcode))
				{
					if (eOpcode == OPCODE_DCL_INPUT_SGV && *(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) >= vPosReg)
						*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 3;
					else
						*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 2;
				}
				else if (isOutput(eOpcode))
				{
					if (eOpcode == OPCODE_DCL_OUTPUT_SIV && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
						*pOutputVPosReg = *(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken)));
					else if (eOpcode == OPCODE_DCL_OUTPUT_SGV && *(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) >= vPosReg)
						*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 1;
					*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))) += 2;
				}
				/*  if (isInput(eOpcode))
						*(pui32CurrentToken + 2) += 2;
				  else if (isOutput(eOpcode))
				  {
					  if (eOpcode == OPCODE_DCL_OUTPUT_SIV && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
						  *pOutputVPosReg = *(pui32CurrentToken + 2);
					  *(pui32CurrentToken + 2) += 2;
				  }*/
				  /*else if (eOpcode == OPCODE_DCL_INPUT_SIV && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
				  {
					  *p_position_index = *(pui32CurrentToken + 2);
					  LogDebug("Direct Mode Patching - reg %i \n", *p_position_index);
				  }*/
			}
			else if (declarations)
			{
				if (*p_insertPos == -1)
					*p_insertPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
				/*switch (eOpcode)
				{
				case OPCODE_RET:
					*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
					break;*/
					//default:
				for (uint32_t i = 1; i < ui32TokenLength; ++i)
				{
					OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));

					if (type == OPERAND_TYPE_INPUT)
					{
						if (DecodeIsOperandExtended(*(pui32CurrentToken + i)))
						{
							if (*(pui32CurrentToken + i + 2) >= vPosReg)
								*(pui32CurrentToken + i + 2) += 3;
							else
								*(pui32CurrentToken + i + 2) += 2;
						}
						else {
							if (*(pui32CurrentToken + i + 2) >= vPosReg)
								*(pui32CurrentToken + i + 1) += 3;
							else
								*(pui32CurrentToken + i + 1) += 2;
						}
					}
					else if (type == OPERAND_TYPE_OUTPUT)
					{
						if (DecodeIsOperandExtended(*(pui32CurrentToken + i)))
						{
							if (*(pui32CurrentToken + i + 2) >= vPosReg)
								*(pui32CurrentToken + i + 2) += 3;
							else
								*(pui32CurrentToken + i + 2) += 2;
						}
						else {
							if (*(pui32CurrentToken + i + 1) >= vPosReg)
								*(pui32CurrentToken + i + 1) += 3;
							else
								*(pui32CurrentToken + i + 1) += 2;
						}
					}
					/*if (type == OPERAND_TYPE_OUTPUT || type == OPERAND_TYPE_INPUT)
					{

						if (DecodeIsOperandExtended(*(pui32CurrentToken + i)))
							*(pui32CurrentToken + i + 2) += 2;
						else
							*(pui32CurrentToken + i + 1) += 2;
					}*/
				}
				//}
			}


			/*switch (eOpcode)
			{
			case OPCODE_RET:
				*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
				break;
			default:
				for (uint32_t i = 1; i < ui32TokenLength; ++i)
				{
					OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
					if (type == OPERAND_TYPE_OUTPUT || type == OPERAND_TYPE_INPUT)
						*(pui32CurrentToken + i + 1) += 2;
				}
			}	*/
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}
	if (*p_insertPos < 0)
	{
		LogDebug("Direct Mode Patching - Could not find input position \n");
		return false;
	}
	uint64_t decl_index = ((pui32FirstToken + 2) - (*pShaderBytecodeOut).data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);

	//*p_extra_tokens = 8;

	(*pShaderBytecodeOut).insert((*pShaderBytecodeOut).begin() + decl_index, *p_extra_tokens, 0);

	uint32_t newVPosReg = vPosReg + 2;

	//if (inputCount < 0)
	//{
	if (inputVPosReg < 0)
	{
		*p_extra_tokens = 18;
		(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 2] = 0;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5000;
		(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 6] = 1;
		(*pShaderBytecodeOut)[decl_index + 7] = 0x5555;
		(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_INPUT_SIV + (5 << 24);
		(*pShaderBytecodeOut)[decl_index + 9] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 10] = newVPosReg;
		(*pShaderBytecodeOut)[decl_index + 11] = NAME_POSITION;
		(*pShaderBytecodeOut)[decl_index + 12] = 0x5555;
		(*pShaderBytecodeOut)[decl_index + 13] = OPCODE_DCL_OUTPUT_SIV + (5 << 24);
		(*pShaderBytecodeOut)[decl_index + 14] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 15] = newVPosReg;
		(*pShaderBytecodeOut)[decl_index + 16] = NAME_POSITION;
		(*pShaderBytecodeOut)[decl_index + 17] = 0x5555;
		//}
		//else {
		//	*p_extra_tokens = 13;
		//	(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_INPUT + (4 << 24);
		//	(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		//	(*pShaderBytecodeOut)[decl_index + 2] = 0;
		//	(*pShaderBytecodeOut)[decl_index + 3] = 0x5000;
		//	(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT + (4 << 24);
		//	(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		//	(*pShaderBytecodeOut)[decl_index + 6] = 1;
		//	(*pShaderBytecodeOut)[decl_index + 7] = 0x5555;
		//	(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_INPUT_SIV + (5 << 24);
		//	(*pShaderBytecodeOut)[decl_index + 9] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		//	(*pShaderBytecodeOut)[decl_index + 10] = newVPosReg;
		//	(*pShaderBytecodeOut)[decl_index + 11] = NAME_POSITION;
		//	(*pShaderBytecodeOut)[decl_index + 12] = 0x5555;
		//}
		//
	}
	else if (*pOutputVPosReg < 0)
	{
		*p_extra_tokens = 13;
		(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 2] = 0;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5000;
		(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 6] = 1;
		(*pShaderBytecodeOut)[decl_index + 7] = 0x5555;
		(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_OUTPUT_SIV + (5 << 24);
		(*pShaderBytecodeOut)[decl_index + 9] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 10] = newVPosReg;
		(*pShaderBytecodeOut)[decl_index + 11] = NAME_POSITION;
		(*pShaderBytecodeOut)[decl_index + 12] = 0x5555;
	}
	else {
		*p_extra_tokens = 8;
		(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 2] = 0;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5000;
		(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		(*pShaderBytecodeOut)[decl_index + 6] = 1;
		(*pShaderBytecodeOut)[decl_index + 7] = 0x5555;
	}
	/*(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_INPUT + (4 << 24);
	(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
	(*pShaderBytecodeOut)[decl_index + 2] = 0;
	(*pShaderBytecodeOut)[decl_index + 3] = 0x5000;
	(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT + (4 << 24);
	(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
	(*pShaderBytecodeOut)[decl_index + 6] = 1;
	(*pShaderBytecodeOut)[decl_index + 7] = 0x5555;

	(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_OUTPUT + (4 << 24);
	(*pShaderBytecodeOut)[decl_index + 9] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
	(*pShaderBytecodeOut)[decl_index + 10] = 0;
	(*pShaderBytecodeOut)[decl_index + 11] = 0x5000;
	(*pShaderBytecodeOut)[decl_index + 12] = OPCODE_DCL_OUTPUT + (4 << 24);
	(*pShaderBytecodeOut)[decl_index + 13] = ((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
	(*pShaderBytecodeOut)[decl_index + 14] = 1;
	(*pShaderBytecodeOut)[decl_index + 15] = 0x5555;*/

	//vector<uint32_t> vs_to_insert;

	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(0);

	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(1);
	p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(1);

	if (*pOutputVPosReg < 0)
	{
		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert->push_back(newVPosReg);
		p_to_insert->push_back(((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert->push_back(newVPosReg);
	}

	return true;
}
enum PatchType
{
	//Convergence,
	//Separation,
	StereoParams,
	LD,
	//Eye, 
	RawSeparation,
	Ret,
	Retc,
	Emit,
	Position,
	UAV
};
struct Operand1
{
	uint32_t* operand;
	uint32_t operand_reg;
	uint32_t num_tokens;
	OPERAND_TYPE type;
	OPERAND_4_COMPONENT_SELECTION_MODE selection_mode;
	uint32_t write_mask;
	uint32_t componet_sel;
	std::vector<uint32_t> indexDimsImmediate;
	std::vector<Operand1*> indexDimsRelative;
	std::vector<std::vector<uint32_t>> relAddress;
	uint32_t extended;
};
struct patch
{
	PatchType type;
	uint32_t ins_index;
	uint32_t ins_length;
	uint32_t ins_extended;
	std::vector<Operand1> ins_operands;
	uint32_t op_index;
	Operand1 operand;
	std::unordered_map<uint32_t, uint32_t> components;
};
struct computePatch
{
	PatchType type;
	uint32_t ins_index;
	uint32_t ins_length;
	uint32_t ins_extended;
	std::vector<Operand1> ins_operands;
	uint32_t op_index;
	Operand1 operand;
	std::unordered_map<uint32_t, uint32_t> components;
	std::set<std::pair<uint32_t, uint32_t>> regComponents;
	std::vector<uint32_t> swizzle;
};
struct Operand2
{
	uint32_t* operand;
	int operand_reg;
	uint32_t num_tokens;
	OPERAND_TYPE type;
	uint32_t write_mask;
};

//void ParseOperand(OPCODE_TYPE ins_eOpcode, uint32_t *ins_token, int &ins_offset, uint32_t ins_length, std::vector<std::pair<uint32_t, uint32_t>> *pstereo_param_temp_regs_sep, std::vector<std::pair<uint32_t, uint32_t>> *pstereo_param_temp_regs_conv, std::vector<std::pair<uint32_t, uint32_t>>* pstereo_param_temp_regs_eye, std::vector<std::pair<uint32_t, uint32_t>>* pstereo_param_temp_regs_raw_sep, bool *pLd1, std::vector<patch> *pto_patch, ShaderByteCode *pShaderBytecodeOut, ShaderByteCode *pShaderBytecodeOutAutoScissor, vector<Operand> *pIns_operands, int positionIndex, int rewritePosTempIndex)//std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pIns_operands)
//{
//	uint32_t *operand = (ins_token + ins_offset);
//	int operand_reg = -1;
//	uint32_t num_tokens = 1;
//	OPERAND_TYPE type = DecodeOperandType(*operand);
//	OPERAND_NUM_COMPONENTS eNumComponents = DecodeOperandNumComponents(*operand);
//	int iIndexDims = DecodeOperandIndexDimension(*operand);
//	uint32_t extended = 0;
//	while (DecodeIsOperandExtended(*(operand + extended)) && extended < ins_length)
//	{
//		num_tokens++;
//		extended++;
//		continue;
//	}
//	int iNumComponents;
//	switch (eNumComponents)
//	{
//	case OPERAND_1_COMPONENT:
//	{
//		iNumComponents = 1;
//		break;
//	}
//	case OPERAND_4_COMPONENT:
//	{
//		iNumComponents = 4;
//		break;
//	}
//	default:
//	{
//		iNumComponents = 0;
//		break;
//	}
//	}
//	if (type == OPERAND_TYPE_IMMEDIATE32)
//	{
//		for (uint32_t i = 0; i < iNumComponents; ++i)
//			num_tokens++;
//	}
//	else {
//		if (type == OPERAND_TYPE_IMMEDIATE64)
//		{
//			for (uint32_t i = 0; i < iNumComponents; ++i)
//				num_tokens += 2;
//		}
//	}
//	//if (iIndexDims == 0)
//	//	operand_reg = *(operand + num_tokens);
//
//	for (uint32_t i = 0; i < iIndexDims; ++i)
//	{
//		OPERAND_INDEX_REPRESENTATION eRep = DecodeOperandIndexRepresentation(i, *operand);
//		switch (eRep)
//		{
//		case OPERAND_INDEX_IMMEDIATE32:
//		{
//			if (i == 0)
//				operand_reg = *(operand + num_tokens);
//			break;
//		}
//		case OPERAND_INDEX_RELATIVE:
//		{
//			ParseOperand(ins_eOpcode, operand + num_tokens, ins_offset, ins_length, pstereo_param_temp_regs_sep, pstereo_param_temp_regs_conv, pto_patch, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, pIns_operands, positionIndex, rewritePosTempIndex);
//			num_tokens++;
//			break;
//		}
//		case OPERAND_INDEX_IMMEDIATE32_PLUS_RELATIVE:
//		{
//			if (i == 0)
//				operand_reg = *(operand + num_tokens);
//			num_tokens++;
//			ParseOperand(ins_eOpcode, operand + num_tokens, ins_offset, ins_length, pstereo_param_temp_regs_sep, pstereo_param_temp_regs_conv, pto_patch, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, pIns_operands, positionIndex, rewritePosTempIndex);
//			num_tokens++;
//			break;
//		}
//		default:
//		{
//			break;
//		}
//		}
//		num_tokens++;
//	}
//	if (pto_patch && operand_reg >= 0 && type == OPERAND_TYPE_TEMP)
//	{
//		std::vector<std::pair<uint32_t, uint32_t>>::iterator it_sep = std::find(pstereo_param_temp_regs_sep->begin(), pstereo_param_temp_regs_sep->end(), operand_reg);
//		if (it_sep != pstereo_param_temp_regs_sep->end())
//		{
//			//uint32_t operand = (*(pui32CurrentToken + i));
//			if (DecodeOperand4CompSelMode(*operand) == 0 && DecodeOperand4CompMask(*operand) == OPERAND_4_COMPONENT_MASK_X)
//				//if (((*operand) & (((0 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0)))
//			{
//				//reg rewritten
//				pstereo_param_temp_regs_sep->erase(it_sep);
//			}
//			else  if (DecodeOperand4CompSelMode(*operand) == 2 && DecodeOperand4CompSel1(*operand) == OPERAND_4_COMPONENT_X)
//			{
//				//convergence
//				pto_patch->push_back(patch{ PatchType::Separation, (uint32_t)(ins_token - (*pShaderBytecodeOut).data()), ins_length, (uint32_t)(operand - (*pShaderBytecodeOut).data()), extended });
//			}
//		}
//
//		std::vector<uint32_t>::iterator it_conv = std::find(pstereo_param_temp_regs_conv->begin(), pstereo_param_temp_regs_conv->end(), operand_reg);
//		if (it_conv != pstereo_param_temp_regs_conv->end())
//		{
//			//uint32_t operand = (*(pui32CurrentToken + i));
//			//if (((*operand << 2) & 0x0000000c) == (((0 << 2) & 0x0000000c)) && ((*operand << 4) & 0x000000f0) == (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0))
//			//if (((*operand) & (((0 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0)))
//			if (DecodeOperand4CompSelMode(*operand) == 0 && DecodeOperand4CompMask(*operand) == OPERAND_4_COMPONENT_MASK_Y)
//			{
//				//reg rewritten
//				pstereo_param_temp_regs_conv->erase(it_conv);
//			}
//			else  if (DecodeOperand4CompSelMode(*operand) == 2 && DecodeOperand4CompSel1(*operand) == OPERAND_4_COMPONENT_Y)
//			{
//				//convergence
//				pto_patch->push_back(patch{ PatchType::Convergence, (uint32_t)(ins_token - (*pShaderBytecodeOut).data()), ins_length, (uint32_t)((operand - (*pShaderBytecodeOut).data())), extended });
//			}
//		} 
//	}
//
//
//	if (type == OPERAND_TYPE_OUTPUT)
//	{
//		if (operand_reg == positionIndex)
//		{
//			LogDebug("Direct Mode Patching - rewrite reg \n");
//			*operand &= ~0x000ff000; // clear register type
//			*operand |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//			*(operand + 1) = rewritePosTempIndex;
//			if (pShaderBytecodeOutAutoScissor)
//			{
//				uint32_t *autoScissorOperand = pShaderBytecodeOutAutoScissor->data() + (operand - pShaderBytecodeOut->data());
//				//uint32_t *autoScissorOperandReg = pShaderBytecodeOutAutoScissor->data() + (pOperand_reg - pShaderBytecodeOut->data());
//				*autoScissorOperand &= ~0x000ff000;
//				*autoScissorOperand |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//				*(autoScissorOperand + 1) = rewritePosTempIndex;
//			}
//		}
//		else if (pShaderBytecodeOutAutoScissor)
//			*(pShaderBytecodeOutAutoScissor->data() + ((operand + 1) - pShaderBytecodeOut->data())) += 1;
//	}
//	pIns_operands->push_back(Operand{ operand, operand_reg, num_tokens, type, DecodeOperand4CompMask(*operand) });
//	ins_offset += num_tokens;
//	//operand_index++;
//}
void ParseOperand1(OPCODE_TYPE ins_eOpcode, uint32_t* ins_token, int& ins_offset, uint32_t ins_length, vector<Operand1>* pIns_operands)
{
	uint32_t* operand = (ins_token + ins_offset);
	uint32_t operand_reg = 0;
	uint32_t num_tokens = 1;
	OPERAND_TYPE type = DecodeOperandType(*operand);
	OPERAND_NUM_COMPONENTS eNumComponents = DecodeOperandNumComponents(*operand);
	int iIndexDims = DecodeOperandIndexDimension(*operand);
	uint32_t extended = 0;
	while (DecodeIsOperandExtended(*(operand + extended)) && extended < ins_length)
	{
		num_tokens++;
		extended++;
		continue;
	}
	int iNumComponents;
	switch (eNumComponents)
	{
	case OPERAND_1_COMPONENT:
	{
		iNumComponents = 1;
		break;
	}
	case OPERAND_4_COMPONENT:
	{
		iNumComponents = 4;
		break;
	}
	default:
	{
		iNumComponents = 0;
		break;
	}
	}
	if (type == OPERAND_TYPE_IMMEDIATE32)
	{
		for (uint32_t i = 0; i < iNumComponents; ++i)
			num_tokens++;
	}
	else {
		if (type == OPERAND_TYPE_IMMEDIATE64)
		{
			for (uint32_t i = 0; i < iNumComponents; ++i)
				num_tokens += 2;
		}
	}
	//if (iIndexDims == 0)
	//	operand_reg = *(operand + num_tokens);
	std::vector<std::vector<uint32_t>> relAddress;
	std::vector<uint32_t> indexDimsImmediate;
	std::vector<Operand1*> indexDimsRelative;
	for (uint32_t i = 0; i < iIndexDims; ++i)
	{
		OPERAND_INDEX_REPRESENTATION eRep = DecodeOperandIndexRepresentation(i, *operand);
		switch (eRep)
		{
		case OPERAND_INDEX_IMMEDIATE32:
		{
			if (i == 0)
				operand_reg = *(operand + num_tokens);
			else
				indexDimsImmediate.push_back(*(operand + num_tokens));
			break;
		}
		case OPERAND_INDEX_RELATIVE:
		{
			int _ins_offset = ins_offset;
			_ins_offset += num_tokens;
			ParseOperand1(ins_eOpcode, ins_token, _ins_offset, ins_length, pIns_operands);
			relAddress.emplace_back(std::vector<uint32_t>());
			for (int x = 0; x < (*pIns_operands)[pIns_operands->size() - 1].num_tokens; x++)
				relAddress[relAddress.size() - 1].emplace_back(*((*pIns_operands)[pIns_operands->size() - 1].operand + x));
			indexDimsRelative.push_back(&((*pIns_operands)[pIns_operands->size() - 1]));
			num_tokens++;
			break;
		}
		case OPERAND_INDEX_IMMEDIATE32_PLUS_RELATIVE:
		{
			if (i == 0)
				operand_reg = *(operand + num_tokens);
			else
				indexDimsImmediate.push_back(*(operand + num_tokens));
			relAddress.emplace_back(std::vector<uint32_t>());
			//for (int x = 0; x < num_tokens; x++)
			relAddress[relAddress.size() - 1].emplace_back(*(operand + num_tokens));
			num_tokens++;
			int _ins_offset = ins_offset;
			_ins_offset += num_tokens;
			ParseOperand1(ins_eOpcode, ins_token, _ins_offset, ins_length, pIns_operands);
			relAddress.emplace_back(std::vector<uint32_t>());
			for (int x = 0; x < (*pIns_operands)[pIns_operands->size() - 1].num_tokens; x++)
				relAddress[relAddress.size() - 1].emplace_back(*((*pIns_operands)[pIns_operands->size() - 1].operand + x));
			indexDimsRelative.push_back(&((*pIns_operands)[pIns_operands->size() - 1]));
			num_tokens++;
			break;
		}
		default:
		{
			break;
		}
		}
		num_tokens++;
	}
	pIns_operands->push_back(Operand1{ operand, operand_reg, num_tokens, type, DecodeOperand4CompSelMode(*operand), DecodeOperand4CompMask(*operand), DecodeOperand4CompSel1(*operand), indexDimsImmediate, indexDimsRelative, relAddress, extended });
	ins_offset += num_tokens;
}
void ParseInstructionOperands1(OPCODE_TYPE ins_eOpcode, uint32_t* ins_token, uint32_t ins_length, vector<Operand1>* pInsOperands)
{
	int x = 0;
	//uint32_t operand_index = 0;
	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
	{
		x++;
		continue;
	}
	x++;
	while (x < ins_length)
		ParseOperand1(ins_eOpcode, ins_token, x, ins_length, pInsOperands);
}
void ParseInstructionOperands1(OPCODE_TYPE ins_eOpcode, uint32_t* ins_token, uint32_t ins_length, uint32_t* pInsExtended, vector<Operand1>* pInsOperands)
{
	int x = 0;
	//uint32_t operand_index = 0;
	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
	{
		x++;
		continue;
	}
	*pInsExtended = x;
	x++;
	while (x < ins_length)
		ParseOperand1(ins_eOpcode, ins_token, x, ins_length, pInsOperands);
}
//void ParseInstructionOperands(OPCODE_TYPE ins_eOpcode, uint32_t *ins_token, uint32_t ins_length, std::vector<std::pair<uint32_t, uint32_t>> *pstereo_param_temp_regs_sep, std::vector<std::pair<uint32_t, uint32_t>> *pstereo_param_temp_regs_conv, std::vector<std::pair<uint32_t, uint32_t>>* pstereo_param_temp_regs_eye, std::vector<std::pair<uint32_t, uint32_t>>* pstereo_param_temp_regs_raw_sep, bool *pLd1, std::vector<patch> *ppatch, ShaderByteCode *pShaderBytecodeOut, ShaderByteCode *pShaderBytecodeOutAutoScissor, vector<Operand> *pInsOperands, int positionIndex, int rewritePosTempIndex)// std::unordered_map<std::string, Matrix> *pMatrices, vector<Operand> *pInsOperands)
//{
//	int x = 0;
//	//uint32_t operand_index = 0;
//	while (DecodeIsOpcodeExtended(*(ins_token + x)) && x < ins_length)
//	{
//		x++;
//		continue;
//	}
//	x++;
//	while (x < ins_length)
//		ParseOperand(ins_eOpcode, ins_token, x, ins_length, pstereo_param_temp_regs_sep, pstereo_param_temp_regs_conv, ppatch, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, pInsOperands, positionIndex, rewritePosTempIndex);
//}
struct matrixIns
{
	uint32_t cbOperandIndex = 0;
	uint32_t swizzleCB = 0;
	uint32_t swizzlePos = 0;
	uint32_t operandSwizzle;
	uint32_t posOperandIndex;
};
bool addMatrixIns(vector<Operand1>* pInsOperands, std::vector<uint32_t>* pDstComponents, std::vector<matrixIns> *pMatrixIns)
{
	if (pInsOperands->size() == 3 && pDstComponents->size() >= 2)
	{
		if ((*pInsOperands)[1].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 1, (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), 0, 2 });
		if ((*pInsOperands)[2].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 2, (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), 0, 1 });
		if (pMatrixIns->size() == 1)
			return true;
	}
	return false;
}
bool mulMatrixIns(vector<Operand1>* pInsOperands, std::vector<uint32_t>* pDstComponents, std::vector<matrixIns> *pMatrixIns)
{
	if (pInsOperands->size() == 3 && pDstComponents->size() >= 2)
	{
		if ((*pInsOperands)[1].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 1, (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), 0, 0});
		if ((*pInsOperands)[2].type == OPERAND_TYPE_CONSTANT_BUFFER) 
			pMatrixIns->emplace_back(matrixIns{ 2, (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), 0, 0});
		if (pMatrixIns->size() > 0)
			return true;
	}
	return false;
}
bool dp4MatrixInsRelAddress(vector<Operand1>* pInsOperands, std::vector<matrixIns>* pMatrixIns)
{
	if (pInsOperands->size() == 4)
	{
		uint32_t posOperandIndex = 0;
		if ((*pInsOperands)[2].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 2, (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), 0, 0});
		if ((*pInsOperands)[3].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 3, (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), 0, 0});
		if (pMatrixIns->size() > 0)
			return true;
	}
	return false;
}
bool dp4MatrixIns(vector<Operand1>* pInsOperands, std::vector<matrixIns> *pMatrixIns)
{
	if (pInsOperands->size() == 3)
	{
		if ((*pInsOperands)[1].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 1, (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), 0, 0 });
		if ((*pInsOperands)[2].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 2, (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), 0, 0 });
		if (pMatrixIns->size() > 0)
			return true;
	}
	return false;
}
bool madMatrixIns(vector<Operand1>* pInsOperands, std::vector<matrixIns>* pMatrixIns)
{
	if (pInsOperands->size() == 4)
	{
		uint32_t posOperandIndex = 0;
		uint32_t swizzlePos = 0;
		if ((*pInsOperands)[1].type == OPERAND_TYPE_CONSTANT_BUFFER) {
			swizzlePos = (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand));
			pMatrixIns->emplace_back(matrixIns{ 1, (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand)), swizzlePos, (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), 0 });
		}
		if ((*pInsOperands)[2].type == OPERAND_TYPE_CONSTANT_BUFFER) {
			swizzlePos = (DecodeOperand4CompSwizzle(*(*pInsOperands)[1].operand));
			pMatrixIns->emplace_back(matrixIns{ 2, (DecodeOperand4CompSwizzle(*(*pInsOperands)[2].operand)), swizzlePos, (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), 0 });
		}
		if ((*pInsOperands)[3].type == OPERAND_TYPE_CONSTANT_BUFFER)
			pMatrixIns->emplace_back(matrixIns{ 3, (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), swizzlePos, (DecodeOperand4CompSwizzle(*(*pInsOperands)[3].operand)), 0 });
		if (pMatrixIns->size() > 0)
			return true;
	}
	return false;
}
int32_t GetIndex(set<uint32_t> S, uint32_t K)
{

	// To store the index of K
	int Index = 0;

	// Traverse the Set
	for (auto u : S) {

		if (u == K)
			return Index;

		Index++;
	}

	// If K is not present
	// in the set
	return -1;
}
struct MatrixAnalysis
{
	std::unordered_set<uint32_t> components;
	std::set<uint32_t> offsets;
	bool standardPattern;
	bool DP4;
	//bool standardVPos;
	MatrixAnalysis() : standardPattern(true) {};

	bool operator==(const MatrixAnalysis& p) const
	{
		return (components == p.components && offsets == p.offsets && standardPattern == p.standardPattern && DP4 == p.DP4);
	}
};
namespace std {

	template <>
	struct hash<MatrixAnalysis>
	{
		std::size_t operator()(const MatrixAnalysis& param) const
		{
			std::size_t res = 0;
			for (auto offset : param.offsets)
				hash_combine(res, offset);
			for (auto component : param.components)
				hash_combine(res, component);
			hash_combine(res, param.DP4);
			hash_combine(res, param.standardPattern);
			return res;
		}
	};
};
struct possibleMatricesHash {
	std::size_t operator()(const std::unordered_map<uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>& matrix) const
	{
		std::size_t res = 0;
		for (auto row : matrix)
		{
			hash_combine(res, row.first);
			for (auto info : row.second)
			{
				hash_combine(res, info.first);
				hash_combine(res, info.second);
			}
		}
		return res;
	}
};
struct parsedMatricesSort {
	bool operator() (const std::set<uint32_t>& lhs, const std::set<uint32_t>& rhs) const {
		if ((*(lhs.begin())) < (*(rhs.begin()))) return true;
		if ((*(rhs.begin())) < (*(lhs.begin()))) return false;

		if (lhs.size() > rhs.size()) return true;
		if (rhs.size() > lhs.size()) return false;

		if (lhs.size() > 1)
		{
			for (uint32_t i = 1; i < lhs.size(); i++)
			{
				if (*(std::next(lhs.begin(), i)) < (*std::next(rhs.begin(), i))) return true;
				if (*(std::next(rhs.begin(), i)) < (*std::next(lhs.begin(), i))) return false;
			}
		}
		return false;
	}
};
struct analysisSort {
	bool operator() (const MatrixAnalysis& lhs, const MatrixAnalysis& rhs) const {

		if (lhs.components.size() > rhs.components.size()) return true;
		if (rhs.components.size() > lhs.components.size()) return false;

		if (lhs.offsets.size() > rhs.offsets.size()) return true;
		if (rhs.offsets.size() > lhs.offsets.size()) return false;

		if (lhs.standardPattern == true && rhs.standardPattern == false) return true;
		if (rhs.standardPattern == true && lhs.standardPattern == false) return false;

		for (uint32_t i = 0; i < lhs.offsets.size(); i++)
		{
			if (*(std::next(lhs.offsets.begin(), i)) < (*std::next(rhs.offsets.begin(), i))) return true;
			if (*(std::next(rhs.offsets.begin(), i)) < (*std::next(lhs.offsets.begin(), i))) return false;
		}

		for (uint32_t i = 0; i < lhs.components.size(); i++)
		{
			if (*(std::next(lhs.components.begin(), i)) < (*std::next(rhs.components.begin(), i))) return true;
			if (*(std::next(rhs.components.begin(), i)) < (*std::next(lhs.components.begin(), i))) return false;
		}
		if (lhs.DP4 == true && rhs.DP4 == false) return true;
		if (rhs.DP4 == true && lhs.DP4 == false) return false;

		return false;
	}
};
void RegWrittenByPossibleMatrixDP4(uint32_t bindPoint,PossibleMatrixDst* pPossibleMatrixDst, std::unordered_set<MatrixAnalysis>* pAnalysis)//std::unordered_set<uint32_t> *pComponentsWritten, std::set<uint32_t> *pOffsets, bool* pStandardVPos)// MatrixBinding** ppMatrix, bool* pStandardVPos, std::set<uint32_t>* pCBOffsets)//, std::vector<uint32_t> *pDstComponents)
{
	std::map <uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>> orderedSources;
	for (auto it : pPossibleMatrixDst->components)
	{
		//std::vector<PossibleMatrixDst>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ type, reg, i });
		//if (it != pPossibleMatrices->end())
		//{
			for (auto source : it.second)
			{
				if (source.cbBindPoint == bindPoint && source.DP4 == true)
					orderedSources[source.cbOffset].emplace(std::make_pair(it.first, source.standardPattern));
			}
		//}
	}
	std::vector<std::unordered_map<uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>> possibleMatrices;
	uint32_t index = 0;
	for (auto source : orderedSources)
	{
		for (auto& map : possibleMatrices)
		{
			if (map.size() < 4 && ((*(map.begin())).first + 4 > source.first))
				map[source.first].insert(source.second.begin(), source.second.end());
		}
		if ((orderedSources.size() - index) >= 3)
		{
			std::unordered_map < uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>> toInsert;
			toInsert[source.first].insert(source.second.begin(), source.second.end());
			possibleMatrices.emplace_back(toInsert);
		}

		index++;
	}

	for (auto it : possibleMatrices)
	{
		MatrixAnalysis analysis;
		analysis.DP4 = true;
		for (auto _it : it)
		{
			analysis.offsets.emplace(_it.first);
			for (auto __it : _it.second)
			{
				analysis.components.emplace(__it.first);
				if (!__it.second || (__it.first != GetIndex(analysis.offsets, _it.first)))
					analysis.standardPattern = false;
			}
		}
		pAnalysis->emplace(analysis);
	}
}

void RegWrittenByPossibleMatrix(PossibleMatrixDst *pPossibleMatrixDst, std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>>* pAnalysis)//MatrixBinding **ppMatrix, bool *pStandardVPos, uint32_t *pInstructionCount, std::set<uint32_t> *pCBOffets)//, std::vector<uint32_t> *pDstComponents)
{
	std::unordered_map < std::pair<uint32_t, bool>, std::map <uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>, pair_hash> orderedSourcesBinding;
	//for (uint32_t i = 0; i < 4; i++)
	//{
	for (auto it : pPossibleMatrixDst->components)
	{
		//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ type, reg, i });
		//if (it != pPossibleMatrices->end())
		//{
			for (auto source : it.second)
			{
				std::map <uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>* pMap = &orderedSourcesBinding[std::make_pair(source.cbBindPoint, source.DP4)];
				(*pMap)[source.cbOffset].emplace(std::make_pair(it.first, source.standardPattern));
			}
		//}
	}

	for (auto binding : orderedSourcesBinding)
	{
		std::vector<std::unordered_map<uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>> possibleMatrices;
		uint32_t index = 0;
		for (auto source : binding.second)
		{
			for (auto& map : possibleMatrices)
			{
				if (map.size() < 4 && ((*(map.begin())).first + 4 > source.first))
					map[source.first].insert(source.second.begin(), source.second.end());
			}
			if ((binding.second.size() - index) >= 3)
			{
				std::unordered_map < uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>> toInsert;
				toInsert[source.first].insert(source.second.begin(), source.second.end());
				possibleMatrices.emplace_back(toInsert);
			}

			index++;
		}
		for (auto it : possibleMatrices)
		{
			MatrixAnalysis analysis;
			analysis.DP4 = binding.first.second;
			for (auto _it : it)
			{
				analysis.offsets.emplace(_it.first);
				for (auto __it : _it.second)
				{
					analysis.components.emplace(__it.first);
					if (!__it.second || (analysis.DP4 && __it.first != GetIndex(analysis.offsets, _it.first)))
						analysis.standardPattern = false;
				}
			}
			(*pAnalysis)[binding.first.first].emplace(analysis);
		}
	}
}
void RegWrittenByPossibleMatrixMad(uint32_t bindPoint, PossibleMatrixDst* pPossibleMatrixDst, std::set<MatrixAnalysis, analysisSort>* pAnalysis, std::unordered_set<PossibleMatrixSrc>* pSources, uint32_t offsetNumRequired)//std::unordered_set<uint32_t>* pComponentsWritten, std::set<uint32_t>* pOffsets, bool* pStandardVPos, std::unordered_set<PossibleMatrixSrc> *pSources)
{
	std::map<uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>> orderedSources;
	//for (uint32_t i = 0; i < 4; i++)
	//{
	for (auto it : pPossibleMatrixDst->components)
	{
		//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ type, reg, i });
		//if (it != pPossibleMatrices->end())
		//{
			for (auto source : it.second)
			{
				if (source.cbBindPoint == bindPoint && source.DP4 == false) {
					orderedSources[source.cbOffset].emplace(std::make_pair(it.first, source.standardPattern));
					pSources->emplace(source);
				}
			}
		//}
	}
	std::vector<std::unordered_map<uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>>> possibleMatrices;
	uint32_t index = 0;
	for (auto source : orderedSources)
	{
		for (auto& map : possibleMatrices)
		{
			if (map.size() < 4 && ((*(map.begin())).first + 4 > source.first))
				map[source.first].insert(source.second.begin(), source.second.end());
		}
		if ((orderedSources.size() - index) >= offsetNumRequired)
		{
			std::unordered_map < uint32_t, std::unordered_set<std::pair<uint32_t, bool>, pair_hash>> toInsert;
			toInsert[source.first].insert(source.second.begin(), source.second.end());
			possibleMatrices.emplace_back(toInsert);
		}

		index++;
	}
	for (auto it : possibleMatrices)
	{
		MatrixAnalysis analysis;
		analysis.DP4 = false;
		for (auto _it : it)
		{
			analysis.offsets.emplace(_it.first);
			for (auto __it : _it.second)
			{
				analysis.components.emplace(__it.first);
				if (!__it.second)
					analysis.standardPattern = false;
			}
		}
		pAnalysis->emplace(analysis);
	}
}
void _PossibleMatrix(uint32_t bindPoint, MatrixAnalysis* pAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices)
{
	LogDebug("bindPoint - %i \n", bindPoint);
	for (auto it : pAnalysis->offsets)
		LogDebug("offset - %i \n", it);
	std::set<std::set<uint32_t>, parsedMatricesSort>* pOffsets = &(*pMatrices)[bindPoint];
	pOffsets->emplace(pAnalysis->offsets);
}
void PossibleMatrix(uint32_t bindPoint, MatrixAnalysis* pAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices)
{
	//if (pAnalysis->components.size() >= 2 && pAnalysis->offsets.size() >= 3)
	if (pAnalysis->offsets.size() >= 3) {
		_PossibleMatrix(bindPoint, pAnalysis, pMatrices);
		//if (pAnalysis->offsets.size() == 3)
		//	(*pMatrixMulCount)++;
	}
}
void PossibleMatrix(uint32_t bindPoint, MatrixAnalysis* pAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices, MatrixBinding* pPosMatrixBinding, std::set<uint32_t>* pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound)
{
	//if (pAnalysis->components.size() >= 2 && pAnalysis->offsets.size() >= 3)
	if (pAnalysis->offsets.size() >= 3)
	{
		_PossibleMatrix(bindPoint, pAnalysis, pMatrices);
		//if (pAnalysis->offsets.size() == 3)
		//	(*pMatrixMulCount)++;
		LogDebug(" vpos matrix \n");
		*pPosMatrixBinding = MatrixBinding(*(pAnalysis->offsets.begin()) * 16, bindPoint);
		*pPosMatrixOffsets = pAnalysis->offsets;
		*pPosMatrixStandardPattern = (pAnalysis->standardPattern && pAnalysis->components.size() == 4 && pAnalysis->offsets.size() == 4);
		*pPosMatrixDP4 = pAnalysis->DP4;
		*pPosMatrixFound = true;
	}

}
static void _VPos(uint32_t* pMostComponents, uint32_t* pMostOffsets, uint32_t bindPoint, MatrixAnalysis* pAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices, MatrixBinding* pPosMatrixBinding, std::set<uint32_t>* pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound)
{
	if (*pMostComponents < pAnalysis->components.size())
	{
		PossibleMatrix(bindPoint, pAnalysis, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
		*pMostComponents = pAnalysis->components.size();
		if (*pMostOffsets < pAnalysis->offsets.size())
			*pMostOffsets = pAnalysis->offsets.size();
	}
	else if (*pMostOffsets < pAnalysis->offsets.size()) {
		PossibleMatrix(bindPoint, pAnalysis, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
		*pMostOffsets = pAnalysis->offsets.size();
		if (*pMostComponents < pAnalysis->components.size())
			*pMostComponents = pAnalysis->components.size();
	}
	else PossibleMatrix(bindPoint, pAnalysis, pMatrices);
}
static void VPos(uint32_t bindPoint, std::unordered_set<MatrixAnalysis>* pAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices, MatrixBinding* pPosMatrixBinding, std::set<uint32_t>* pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound)
{
	uint32_t mostComponents = 0;
	uint32_t mostOffsets = 0;
	for (auto analysis : (*pAnalysis))
	{
		//if (analysis.components.size() >= 2)
		_VPos(&mostComponents, &mostOffsets, bindPoint, &analysis, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
	}
}
static void VPos(std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>>* pMapAnalysis, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>* pMatrices, MatrixBinding* pPosMatrixBinding, std::set<uint32_t>* pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound)
{
	uint32_t mostComponents = 0;
	uint32_t mostOffsets = 0;
	for (auto analysis : (*pMapAnalysis)) {
		for (auto anal : analysis.second)
			_VPos(&mostComponents, &mostOffsets, analysis.first, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
	}
}
//static void defaultRelAddress(vector<Operand1>* pInsOperands, std::vector<uint32_t>* pDstMaskComponents, uint32_t positionReg, std::vector<PossibleMatrixDst>* pPossibleMatrices, std::unordered_set<uint32_t>* pParsedMatrices)
//{
//	/*bool updated = false;
//	for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//	{
//		std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  (*pDstMaskComponents)[x] });
//		if (it != pPossibleMatrices->end())
//			pPossibleMatrices->erase(it);
//	}
//	for (uint32_t i = 1; i < pInsOperands->size(); i++)
//	{
//		if ((*pInsOperands)[i].type == OPERAND_TYPE_TEMP)
//		{
//			OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*((*pInsOperands)[i].operand));
//			std::vector<uint32_t> srcMaskComponents;
//			switch (selMode)
//			{
//			case OPERAND_4_COMPONENT_MASK_MODE:
//				if ((*pInsOperands)[i].write_mask == 0)
//					srcMaskComponents = { 0, 1, 2, 3 };
//				else
//				{
//					if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_X)
//						srcMaskComponents.push_back(0);
//					if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//						srcMaskComponents.push_back(1);
//					if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//						srcMaskComponents.push_back(2);
//					if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_W)
//						srcMaskComponents.push_back(3);
//				}
//
//				break;
//			case OPERAND_4_COMPONENT_SWIZZLE_MODE:
//				for (uint32_t x = 0; x < 4; x++)
//					srcMaskComponents.push_back(DecodeOperand4CompSwizzleSource(*((*pInsOperands)[i].operand), x));
//				break;
//			case OPERAND_4_COMPONENT_SELECT_1_MODE:
//				srcMaskComponents.push_back(DecodeOperand4CompSel1(*((*pInsOperands)[i].operand)));
//				break;
//			}
//			for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//			{
//				for (uint32_t a = 0; a < srcMaskComponents.size(); a++)
//				{
//					std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[i].type, (*pInsOperands)[i].operand_reg, srcMaskComponents[a] });
//					if (it != pPossibleMatrices->end()) {
//						std::unordered_set<PossibleMatrixSrc>* pSources = &(*pPossibleMatrices)[PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, (*pDstMaskComponents)[x] }];
//						for (auto it : it->second)
//							pSources->emplace(PossibleMatrixSrc{ it.cbBindPoint, it.cbOffset, it.relOffset, it.DP4, false });
//						updated = true;
//					}
//				}
//			}
//		}
//	}
//	if (updated) {
//
//	}*/
//	bool updated = false;
//	std::unordered_set<PossibleMatrixSrc> to_insert;
//	for (uint32_t i = 1; i < pInsOperands->size(); i++)
//	{
//		if ((*pInsOperands)[i].type == OPERAND_TYPE_TEMP)
//		{
//			OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*((*pInsOperands)[i].operand));
//			std::vector<uint32_t> srcMaskComponents;
//			switch (selMode)
//			{
//			case OPERAND_4_COMPONENT_MASK_MODE:
//				if ((*pInsOperands)[i].write_mask == 0)
//				{
//					for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//					{
//						srcMaskComponents.emplace_back(x);
//					}
//				}
//				else
//				{
//					for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//					{
//						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_X)
//						{
//							srcMaskComponents.push_back(0);
//						}
//						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//						{
//							srcMaskComponents.push_back(1);
//						}
//						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//						{
//							srcMaskComponents.push_back(2);
//						}
//						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_W)
//						{
//							srcMaskComponents.push_back(3);
//						}
//					}
//				}
//
//				break;
//			case OPERAND_4_COMPONENT_SWIZZLE_MODE:
//				for (uint32_t x = 0; x < pDstMaskComponents->size(); x++) {
//					uint32_t s = DecodeOperand4CompSwizzleSource(*((*pInsOperands)[i].operand), x);
//					srcMaskComponents.push_back(s);
//				}
//				break;
//			case OPERAND_4_COMPONENT_SELECT_1_MODE:
//				uint32_t s = DecodeOperand4CompSel1(*((*pInsOperands)[i].operand));
//				srcMaskComponents.push_back(s);
//				break;
//			}
//			for (uint32_t a = 0; a < srcMaskComponents.size(); a++)
//			{
//				std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[i].type, (*pInsOperands)[i].operand_reg});
//				if (it != pPossibleMatrices->end())
//				{
//					std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(srcMaskComponents[a]);
//					if (_it != (*it).components.end())
//					{
//						for (auto __it : _it->second)
//							to_insert.emplace(__it);
//						updated = true;
//					}
//				}
//			}
//		}
//	}
//	for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//	{
//		std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
//		if (it != pPossibleMatrices->end()) 
//		{
//			std::vector<PossibleMatrixSrc> *pSources = &(*it).components[(*pDstMaskComponents)[x]];
//			pSources->clear();
//			pSources->insert(pSources->begin(), to_insert.begin(), to_insert.end());
//			if (pSources->size() == 0)
//				pPossibleMatrices->erase(it);
//		}
//		else if (to_insert.size() > 0) {
//			pPossibleMatrices->emplace_back(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
//			std::vector<PossibleMatrixSrc>* pSources = &((*pPossibleMatrices)[pPossibleMatrices->size() - 1]).components[(*pDstMaskComponents)[x]];
//			pSources->insert(pSources->begin(), to_insert.begin(), to_insert.end());
//		}
//	}
//	if (updated) {
//		/*std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>> mapAnalysis;
//		RegWrittenByPossibleMatrix((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, pPossibleMatrices, &mapAnalysis);
//		if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
//			VPos(&mapAnalysis, pParsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
//		else
//		{
//			for (auto analysis : mapAnalysis) {
//				for (auto anal : analysis.second) {
//					PossibleMatrix(analysis.first, &anal, pParsedMatrices);
//				}
//			}
//		}*/
//	}
//}
//static void eraseExisting(vector<Operand1>* pInsOperands, std::vector<uint32_t>* pDstMaskComponents, std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>* pPossibleMatrices)
//{
//	for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
//	{
//		bool erase = true;
//		if ((*pInsOperands)[0].type == OPERAND_TYPE_TEMP)
//		{
//			for (uint32_t i = 1; i < pInsOperands->size(); i++)
//			{
//				if ((*pInsOperands)[i].type == OPERAND_TYPE_TEMP && (*pInsOperands)[0].operand_reg == (*pInsOperands)[i].operand_reg)
//				{
//					OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*((*pInsOperands)[i].operand));
//					std::vector<uint32_t> srcMaskComponents;
//					switch (selMode)
//					{
//					case OPERAND_4_COMPONENT_MASK_MODE:
//						if ((*pInsOperands)[i].write_mask == 0)
//							srcMaskComponents = { 0, 1, 2, 3 };
//						else
//						{
//							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_X)
//								srcMaskComponents.push_back(0);
//							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//								srcMaskComponents.push_back(1);
//							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//								srcMaskComponents.push_back(2);
//							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_W)
//								srcMaskComponents.push_back(3);
//						}
//
//						break;
//					case OPERAND_4_COMPONENT_SWIZZLE_MODE:
//						for (uint32_t x = 0; x < 4; x++)
//							srcMaskComponents.push_back(DecodeOperand4CompSwizzleSource(*((*pInsOperands)[i].operand), x));
//						break;
//					case OPERAND_4_COMPONENT_SELECT_1_MODE:
//						srcMaskComponents.push_back(DecodeOperand4CompSel1(*((*pInsOperands)[i].operand)));
//						break;
//					}
//					for (uint32_t c = 0; c < srcMaskComponents.size(); c++)
//					{
//						if ((*pDstMaskComponents)[x] == srcMaskComponents[c]) {
//							erase = false;
//							break;
//						}
//					}
//				}
//				if (!erase)
//					break;
//			}
//		}
//		if (erase)
//		{
//			std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  (*pDstMaskComponents)[x] });
//			if (it != pPossibleMatrices->end())
//				pPossibleMatrices->erase(it);
//		}
//	}
//}
static void default(vector<Operand1> *pInsOperands, std::vector<uint32_t> *pDstMaskComponents, uint32_t positionReg, std::vector<PossibleMatrixDst> *pPossibleMatrices, std::map < uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>> *pParsedMatrices, MatrixBinding * pPosMatrix, std::set<uint32_t> *pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::unordered_set<uint32_t> *pSetPosComponents)
{
	//if (pInsOperands->size() > 0)
	//{
	//	std::vector<uint32_t> dstMaskComponents;
	//	if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
	//		dstMaskComponents.push_back(0);
	//	if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
	//		dstMaskComponents.push_back(1);
	//	if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
	//		dstMaskComponents.push_back(2);
	//	if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
	//		dstMaskComponents.push_back(3);
	bool updated = false;
	/*for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
	{
		bool erase = true;
		if ((*pInsOperands)[0].type == OPERAND_TYPE_TEMP)
		{
			for (uint32_t i = 1; i < pInsOperands->size(); i++)
			{
				if ((*pInsOperands)[i].type == OPERAND_TYPE_TEMP && (*pInsOperands)[0].operand_reg == (*pInsOperands)[i].operand_reg)
				{
					OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*((*pInsOperands)[i].operand));
					std::vector<uint32_t> srcMaskComponents;
					switch (selMode)
					{
					case OPERAND_4_COMPONENT_MASK_MODE:
						if ((*pInsOperands)[i].write_mask == 0)
							srcMaskComponents = { 0, 1, 2, 3 };
						else
						{
							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_X)
								srcMaskComponents.push_back(0);
							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								srcMaskComponents.push_back(1);
							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								srcMaskComponents.push_back(2);
							if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_W)
								srcMaskComponents.push_back(3);
						}

						break;
					case OPERAND_4_COMPONENT_SWIZZLE_MODE:
						for (uint32_t x = 0; x < 4; x++)
							srcMaskComponents.push_back(DecodeOperand4CompSwizzleSource(*((*pInsOperands)[i].operand), x));
						break;
					case OPERAND_4_COMPONENT_SELECT_1_MODE:
						srcMaskComponents.push_back(DecodeOperand4CompSel1(*((*pInsOperands)[i].operand)));
						break;
					}
					for (uint32_t c = 0; c < srcMaskComponents.size(); c++)
					{
						if ((*pDstMaskComponents)[x] == srcMaskComponents[c]) {
							erase = false;
							break;
						}
					}
				}
				if (!erase)
					break;
			}
		}
		if (erase)
		{
			std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  (*pDstMaskComponents)[x] });
			if (it != pPossibleMatrices->end())
				pPossibleMatrices->erase(it);
		}
	}*/
	//eraseExisting(pInsOperands, pDstMaskComponents, pPossibleMatrices);
	//std::unordered_map<uint32_t, std::vector<uint32_t>> processed;
	std::unordered_set<PossibleMatrixSrc> to_insert;
	if ((*pInsOperands)[0].type != OPERAND_TYPE_TEMP && (*pInsOperands)[0].type != OPERAND_TYPE_OUTPUT)
		return;
	//if ((*pInsOperands)[0].type == OPERAND_TYPE_TEMP)
	//{
	//	std::vector<uint32_t> *pDst = &processed[(*pInsOperands)[0].operand_reg];
	//	pDst->insert(pDst->begin(), pDstMaskComponents->begin(), pDstMaskComponents->end());
	//}

	for (uint32_t i = 1; i < pInsOperands->size(); i++)
	{
		if ((*pInsOperands)[i].type == OPERAND_TYPE_TEMP)
		{
			OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*((*pInsOperands)[i].operand));
			std::vector<uint32_t> srcMaskComponents;
			//std::vector<uint32_t>* pSrc = &processed[(*pInsOperands)[i].operand_reg];
			switch (selMode)
			{
			case OPERAND_4_COMPONENT_MASK_MODE:
				if ((*pInsOperands)[i].write_mask == 0)
				{
					for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
					{
						//if (std::find(pSrc->begin(), pSrc->end(), x) == pSrc->end()) {
							srcMaskComponents.emplace_back(x);
							//pSrc->emplace_back(x);
						//}
					}
				}
				else
				{
					for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
					{
						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_X)
						{
							//if (std::find(pSrc->begin(), pSrc->end(), 0) == pSrc->end()) {
								srcMaskComponents.emplace_back(0);
							//	pSrc->emplace_back(0);
							//}
						}
						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Y)
						{
							//if (std::find(pSrc->begin(), pSrc->end(), 1) == pSrc->end()) {
								srcMaskComponents.emplace_back(1);
							//	pSrc->emplace_back(1);
						//	}
						}
						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_Z)
						{
							//if (std::find(pSrc->begin(), pSrc->end(), 2) == pSrc->end()) {
								srcMaskComponents.emplace_back(2);
							//	pSrc->emplace_back(2);
							//}
						}
						if ((*pInsOperands)[i].write_mask & OPERAND_4_COMPONENT_MASK_W)
						{
							//if (std::find(pSrc->begin(), pSrc->end(), 3) == pSrc->end()) {
								srcMaskComponents.emplace_back(3);
							//	pSrc->emplace_back(3);
							//}
						}
					}
				}

				break;
			case OPERAND_4_COMPONENT_SWIZZLE_MODE:
				for (uint32_t x = 0; x < pDstMaskComponents->size(); x++) {
					uint32_t s = DecodeOperand4CompSwizzleSource(*((*pInsOperands)[i].operand), x);
					//if (std::find(pSrc->begin(), pSrc->end(), s) == pSrc->end()) {
						srcMaskComponents.emplace_back(s);
					//	pSrc->emplace_back(s);
					//}
				}
				break;
			case OPERAND_4_COMPONENT_SELECT_1_MODE:
				uint32_t s = DecodeOperand4CompSel1(*((*pInsOperands)[i].operand));
				//if (std::find(pSrc->begin(), pSrc->end(), s) == pSrc->end()) {
					srcMaskComponents.emplace_back(s);
				//	pSrc->emplace_back(s);
				//}
				break;
			}
			//for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
			//{
				//for (uint32_t a = 0; a < srcMaskComponents.size(); a++)
				//{
				//	std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[i].type, (*pInsOperands)[i].operand_reg, srcMaskComponents[a] });
				//	if (it != pPossibleMatrices->end()) {
				//		//to_insert.insert(to_insert.begin(), it->second.begin(), it->second.end());
				//		for (auto _it : it->second)
				//			to_insert.emplace(_it);
				//		//std::unordered_set<PossibleMatrixSrc>* pSources = &(*pPossibleMatrices)[PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, (*pDstMaskComponents)[x] }];
				//		//for (auto it : it->second)
				//			//pSources->emplace(PossibleMatrixSrc{ it.cbBindPoint, it.cbOffset, it.relOffset, it.DP4, false });
				//		updated = true;
				//	}
				//}
			//}
			for (auto src : srcMaskComponents)
			{
				std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[i].type, (*pInsOperands)[i].operand_reg });
				if (it != pPossibleMatrices->end())
				{
					std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(src);
					if (_it != (*it).components.end())
					{
						for (auto __it : _it->second)
							to_insert.emplace(__it);
						updated = true;
					}
				}
			}
		}
	}
	std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
	if (it == pPossibleMatrices->end() && to_insert.size() > 0) {
		pPossibleMatrices->emplace_back(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
		it = (pPossibleMatrices->end() - 1);
	}
	if (it != pPossibleMatrices->end())
	{
		for (uint32_t x = 0; x < pDstMaskComponents->size(); x++)
		{
			std::vector<PossibleMatrixSrc>* pSources = &(*it).components[(*pDstMaskComponents)[x]];
			pSources->clear();
			pSources->insert(pSources->end(), to_insert.begin(), to_insert.end());
			if (pSources->size() == 0) {
				//pPossibleMatrices->erase(it);
				(*it).components.erase((*pDstMaskComponents)[x]);
			}
		}
		if (it->components.size() == 0) {
			pPossibleMatrices->erase(it);
			updated = false;
		}
	}
	if (updated && it->components.size() >= 2) {
		std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>> mapAnalysis;
		RegWrittenByPossibleMatrix(&(*it), &mapAnalysis);
		if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
			VPos(&mapAnalysis, pParsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
		else
		{
			for (auto analysis : mapAnalysis) {
				for (auto anal : analysis.second) {
					//if (anal.components.size() >= 2)
					PossibleMatrix(analysis.first, &anal, pParsedMatrices);
				}
			}
		}
	}
	if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
	{
		pSetPosComponents->insert(pDstMaskComponents->begin(), pDstMaskComponents->end());
	}
	//	}
}
void ParseMatricesDP4(vector<Operand1>*pInsOperands, std::vector<PossibleMatrixDst>*pPossibleMatrices, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>*pMatrices, std::unordered_set<uint32_t>*pMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, int32_t positionReg, MatrixBinding * pPosMatrixBinding, std::set<uint32_t>*pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, ShaderByteCode *pByteCode, std::unordered_set<uint32_t>* pSetPosComponents)
{
	if (pInsOperands->size() > 0)
	{
		std::vector<uint32_t> dstMaskComponents;
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
			dstMaskComponents.push_back(0);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			dstMaskComponents.push_back(1);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			dstMaskComponents.push_back(2);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			dstMaskComponents.push_back(3);

		if (dstMaskComponents.size() != 1)
		{
			/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
			{
				std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
				if (it != pPossibleMatrices->end())
					pPossibleMatrices->erase(it);
			}*/
			default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
		}
		else {
			if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
			{
				pSetPosComponents->insert(dstMaskComponents.begin(), dstMaskComponents.end());
			}
			//uint32_t swizzlePos;
			//uint32_t swizzleCB;
			//uint32_t cbOperandIndex = 0;
			std::vector<matrixIns> matrixIns;
			if (!dp4MatrixIns(pInsOperands, &matrixIns))
			{
				if (dp4MatrixInsRelAddress(pInsOperands, &matrixIns))
				{
					std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
					PossibleMatrixDst* pDst = nullptr;
					if (it == pPossibleMatrices->end())
					{
						pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
						pDst = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1];
						//pSources = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1].components[dstMaskComponents[0]];
					}
					else {
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(dstMaskComponents[i]);
							if (_it != (*it).components.end())
							{
								(*it).components.erase(_it);
							}
						}
						pDst = &(*it);
						//pSources = &(*it).components[dstMaskComponents[0]];
					}
					/*if (it != pPossibleMatrices->end())
					{
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(dstMaskComponents[i]);
							if (_it != (*it).components.end())
							{
								(*it).components.erase(_it);
							}
						}
					}*/
					/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
					{
						std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  dstMaskComponents[i] });
						if (it != pPossibleMatrices->end())
							pPossibleMatrices->erase(it);
					}*/
					for (uint32_t m = 0; m < matrixIns.size(); m++)
					{
						std::vector<std::vector<uint32_t>> relOffset;
						for (int y = 0; y < (*pInsOperands)[matrixIns[m].cbOperandIndex].relAddress.size(); y++)
						{
							relOffset.emplace_back(std::vector<uint32_t>());
							for (int z = 0; z < (*pInsOperands)[matrixIns[m].cbOperandIndex].relAddress[y].size(); z++)
								relOffset[y].emplace_back((*pInsOperands)[matrixIns[m].cbOperandIndex].relAddress[y][z]);

						}
						std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[0]];
						
						pSources->emplace_back(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[m].cbOperandIndex].operand_reg, 0, relOffset,  true, false });
						std::vector<std::vector<std::vector<uint32_t>>> relOffsets;
						uint32_t component_count = 0;
						//for (uint32_t i = 0; i < 4; i++)
						//{
							//std::unordered_map<PossibleMatrixDst::iterator it = pPossibleMatricesRelAddress->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, i });
							//if (it != pPossibleMatricesRelAddress->end())
							//{
						for (auto c : pDst->components)
						{
							for (uint32_t s = 0; s < c.second.size(); s++)
							{
								if (c.second[s].cbBindPoint == (*pInsOperands)[matrixIns[m].cbOperandIndex].operand_reg && c.second[s].DP4 == true) {
									relOffsets.emplace_back(c.second[s].relOffset);
									component_count++;
								}
							}
						}
							//}
						//}
						if (component_count >= 3)
							pMatricesRelAddress->emplace((*pInsOperands)[matrixIns[m].cbOperandIndex].operand_reg);
						if (component_count == 4)
						{
							if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
							{
								uint32_t pos = ((*pInsOperands)[pInsOperands->size() - 1].operand - pByteCode->data()) + (*pInsOperands)[pInsOperands->size() - 1].num_tokens;
								(*pPosMatrixRelAddress) = PosMatrixRelAddress{ (*pInsOperands)[matrixIns[m].cbOperandIndex].operand_reg, pos, relOffsets };
							}
						}
					}
				}
				else
					//defaultRelAddress(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatricesRelAddress);
				default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);

				//std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[0]));
				//if (it != pPossibleMatrices->end())
					//pPossibleMatrices->erase(it);
			}
			else {
				/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
				{
					std::vecto<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  dstMaskComponents[i] });
					if (it != pPossibleMatrices->end())
						pPossibleMatrices->erase(it);
				}*/
				std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
				
				PossibleMatrixDst* pDst = nullptr;
				if (it == pPossibleMatrices->end())
				{
					pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
					pDst = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1];
					//pSources = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1].components[dstMaskComponents[0]];
				}
				else {
					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
					{
						std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(dstMaskComponents[i]);
						if (_it != (*it).components.end())
						{
							(*it).components.erase(_it);
						}
					}
					pDst = &(*it);
					//pSources = &(*it).components[dstMaskComponents[0]];
				}
			/*	if (it != pPossibleMatrices->end())
				{
					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
					{
						std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = (*it).components.find(dstMaskComponents[i]);
						if (_it != (*it).components.end())
						{
							(*it).components.erase(_it);
						}
					}
				}*/
				for (uint32_t y = 0; y < matrixIns.size(); y++)
				{
					//eraseExisting(pInsOperands, &dstMaskComponents, pPossibleMatrices);
					pDst->components[dstMaskComponents[0]].emplace_back(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), true, matrixIns.size() == 1 ? matrixIns[y].swizzlePos == NO_SWIZZLE && matrixIns[y].swizzleCB == NO_SWIZZLE : false });					
					if (pDst->components.size() >= 3)
					{
						std::unordered_set<MatrixAnalysis> analysis;
						RegWrittenByPossibleMatrixDP4((*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, pDst, &analysis);
						if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
							VPos((*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, &analysis, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
						else {
							for (auto anal : analysis)
								//{
									//if (anal.components.size() >= 2)
								PossibleMatrix((*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, &anal, pMatrices);
							//}
						}
					}
				}
			}
		}
	}
}
bool singleComponentSwizzle(uint32_t swizzle)
{
	if (swizzle ==  XXXX_SWIZZLE || swizzle == YYYY_SWIZZLE || swizzle == ZZZZ_SWIZZLE || swizzle == WWWW_SWIZZLE)
		return true;
	return false;
}
void ParseMatricesMul(vector<Operand1>*pInsOperands, std::vector<PossibleMatrixDst>*pPossibleMatrices, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>*pMatrices, int32_t positionReg, MatrixBinding * pPosMatrixBinding, std::set<uint32_t>*pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::unordered_set<uint32_t>* pSetPosComponents)
{
	if (pInsOperands->size() > 0)
	{
		std::vector<uint32_t> dstMaskComponents;
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
			dstMaskComponents.push_back(0);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			dstMaskComponents.push_back(1);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			dstMaskComponents.push_back(2);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			dstMaskComponents.push_back(3);

		std::vector<matrixIns> matrixIns;
		if (!mulMatrixIns(pInsOperands, &dstMaskComponents, &matrixIns))
		{
			default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
		}
		else {
			if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
			{
				pSetPosComponents->insert(dstMaskComponents.begin(), dstMaskComponents.end());
			}
			std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
			//eraseExisting(pInsOperands, &dstMaskComponents, pPossibleMatrices);
			PossibleMatrixDst* pDst = nullptr;
			if (it != pPossibleMatrices->end())
				pDst = &(*it);
			else
			{
				pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
				pDst = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1];
			}
			for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
			{
				//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  dstMaskComponents[i] });
				//if (it != pPossibleMatrices->end())
					//pPossibleMatrices->erase(it);
				std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[i]];
				pSources->clear();
				
				if (matrixIns.size() == 1)
					pSources->emplace_back( PossibleMatrixSrc{ (*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[0].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, singleComponentSwizzle(matrixIns[0].swizzlePos) && matrixIns[0].swizzleCB == NO_SWIZZLE && dstMaskComponents.size() == 4} );
				else
				{
					for (uint32_t y = 0; y < matrixIns.size(); y++)
						pSources->emplace_back( PossibleMatrixSrc{ (*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, false} );
				}
			}
		}
	}
}
bool shouldInsertOffset(uint32_t cbOffset, std::set<uint32_t> *pOffsets)
{
	if (pOffsets->size() == 0)
		return true;
	if (pOffsets->size() >= 4)
		return false;
	return (cbOffset < *(pOffsets->begin()) ? (int32_t)cbOffset >((int32_t) * (pOffsets->rbegin()) - 4) : *(pOffsets->begin()) + 4 > cbOffset);
}
void ParseMatricesAdd(vector<Operand1>*pInsOperands, std::vector<PossibleMatrixDst>* pPossibleMatrices, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>*pMatrices, int32_t positionReg, MatrixBinding * pPosMatrixBinding, std::set<uint32_t>*pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::unordered_set<uint32_t>* pSetPosComponents)
{
	if (pInsOperands->size() > 0)
	{
		std::vector<uint32_t> dstMaskComponents;
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
			dstMaskComponents.push_back(0);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			dstMaskComponents.push_back(1);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			dstMaskComponents.push_back(2);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			dstMaskComponents.push_back(3);

		//if (dstMaskComponents.size() < 2)
		//{
		//	/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
		//	{
		//		std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
		//		if (it != pPossibleMatrices->end())
		//			pPossibleMatrices->erase(it);
		//	}*/
		//	default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
		//}
		//else {
			//bool currentStandardVPos = false;
		//uint32_t swizzlePos;
		//uint32_t swizzleCB;
		//uint32_t cbOperandIndex = 0;
		//uint32_t posOperandIndex = 0;
		std::vector<matrixIns> matrixIns;
		if (!addMatrixIns(pInsOperands, &dstMaskComponents, &matrixIns))
		{
			/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
			{
				std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
				if (it != pPossibleMatrices->end())
					pPossibleMatrices->erase(it);
			}*/
			default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
		}
		else {
			if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
			{
				pSetPosComponents->insert(dstMaskComponents.begin(), dstMaskComponents.end());
			}
			std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
			PossibleMatrixDst* pDst = nullptr;
			if (it != pPossibleMatrices->end())
				pDst = &(*it);
			else
			{
				pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
				pDst = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1];
			}
			//for (uint32_t m = 0; m < matrixIns.size(); m++)
			//{
				it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[matrixIns[0].posOperandIndex].type,	(*pInsOperands)[matrixIns[0].posOperandIndex].operand_reg });
				PossibleMatrixDst* pSrc = nullptr;
				if (it != pPossibleMatrices->end())
					pSrc = &(*it);
				uint32_t mostComponents = 0;
				uint32_t mostOffsets = 0;
				bool inserted = false;
				if (pSrc && pSrc->components.size() >= 2)
				{
					//check state of operand 1, given this cb offset
					std::set<MatrixAnalysis, analysisSort> analysis;
					std::unordered_set<PossibleMatrixSrc> sources;
					RegWrittenByPossibleMatrixMad((*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, pSrc, &analysis, &sources, 2);
					for (auto anal : analysis)
					{
						//if (anal.components.size() >= 3 && anal.offsets.size() >= 3)
						//if (anal.components.size() >= 2)// && anal.offsets.size() >= 3)
						//{
						if (shouldInsertOffset((*pInsOperands)[matrixIns[0].cbOperandIndex].indexDimsImmediate[0], &anal.offsets))// && !inserted)
						{
							anal.offsets.emplace((*pInsOperands)[matrixIns[0].cbOperandIndex].indexDimsImmediate[0]);
							if (!inserted)
							{
								bool standardPattern = matrixIns.size() == 1 && matrixIns[0].swizzlePos == NO_SWIZZLE && matrixIns[0].swizzleCB == NO_SWIZZLE && dstMaskComponents.size() == 4;
								//eraseExisting(pInsOperands, &dstMaskComponents, pPossibleMatrices);
								for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
								{
									std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[i]];
									pSources->clear();
									/*}
									else
									{
										pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
										pSources = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1].components[dstMaskComponents[i]];
									}*/
									//(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].clear();
									for (auto source : sources)
										pSources->emplace_back(source);

									pSources->emplace_back(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[0].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, standardPattern });
									//anal.components.emplace(i);
								}
								anal.standardPattern = anal.standardPattern && standardPattern;
								inserted = true;
							}

						}//else if (shouldInsertOffset((*pInsOperands)[cbOperandIndex].indexDimsImmediate[0], &anal.offsets))
							//anal.offsets.emplace((*pInsOperands)[cbOperandIndex].indexDimsImmediate[0]);
						//if we now have enough cb offsets
						//if (anal.components.size() >= 2 && anal.offsets.size() >= 4) {
						if (anal.offsets.size() >= 3) {
							if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg) //{
								_VPos(&mostComponents, &mostOffsets, (*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
							/*if (mostComponents < anal.components.size())
							{
								PossibleMatrix((*pInsOperands)[2].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
								mostComponents = anal.components.size();
							}
							else if (mostOffsets < anal.offsets.size()) {
								PossibleMatrix((*pInsOperands)[2].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
								mostOffsets = anal.offsets.size();
							}
							else PossibleMatrix((*pInsOperands)[2].operand_reg, &anal, pMatrices);*/

							//}
							else
								PossibleMatrix((*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, &anal, pMatrices);
						}

						//}
						/*else {
							for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
							{
								std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
								if (it != pPossibleMatrices->end())
									pPossibleMatrices->erase(it);
							}
						}*/
					}
				//}
				if (!inserted)
				{
					default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
					/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
					{
						std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
						if (it != pPossibleMatrices->end())
							pPossibleMatrices->erase(it);
					}*/
				}
			}
		}
		//}
	}
}

void ParseMatricesMad(vector<Operand1>*pInsOperands, std::vector<PossibleMatrixDst>*pPossibleMatrices, std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>>*pMatrices, int32_t positionReg, MatrixBinding * pPosMatrixBinding, std::set<uint32_t>*pPosMatrixOffsets, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, std::unordered_set<uint32_t>* pSetPosComponents)
{
	if (pInsOperands->size() > 0)
	{
		std::vector<uint32_t> dstMaskComponents;
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
			dstMaskComponents.push_back(0);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			dstMaskComponents.push_back(1);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			dstMaskComponents.push_back(2);
		if ((*pInsOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			dstMaskComponents.push_back(3);

		//if (dstMaskComponents.size() < 2)
		//{/*
		//	for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
		//	{
		//		std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
		//		if (it != pPossibleMatrices->end())
		//			pPossibleMatrices->erase(it);
		//	}*/
		//	default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
		//}
		//else {
		//uint32_t posSwizzle;
		//uint32_t cbSwizzle;
	//	uint32_t operandSwizzle;
	//	uint32_t cbOperandIndex = 0;
		std::vector<matrixIns> matrixIns;
		if (!madMatrixIns(pInsOperands, &matrixIns) || dstMaskComponents.size() < 2)
		{
			/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
			{
				std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
				if (it != pPossibleMatrices->end())
					pPossibleMatrices->erase(it);
			}*/
			default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
		}
		else {
			if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)
			{
				pSetPosComponents->insert(dstMaskComponents.begin(), dstMaskComponents.end());
			}
			std::vector<PossibleMatrixDst>::iterator it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg });
			PossibleMatrixDst* pDst = nullptr;
			if (it != pPossibleMatrices->end())
				pDst = &(*it);
			else
			{
				pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
				pDst = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1];
			}
			bool inserted = false;
			if ((*pInsOperands)[3].type == OPERAND_TYPE_CONSTANT_BUFFER)
			{
				if ((matrixIns.size() == 2 && matrixIns[1].cbOperandIndex == 3 && matrixIns[0].cbOperandIndex != matrixIns[1].cbOperandIndex && abs((int)matrixIns[0].cbOperandIndex - (int)matrixIns[1].cbOperandIndex) <= 3))
				{
					inserted = true;
					//eraseExisting(pInsOperands, &dstMaskComponents, pPossibleMatrices);
					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
					{
						//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  dstMaskComponents[i] });
						//if (it != pPossibleMatrices->end())
							//pPossibleMatrices->erase(it);
						//if (matrixIns.size() == 1)
						//	(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].emplace(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[0].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[0].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, matrixIns[0].swizzlePos == YYYY_SWIZZLE && matrixIns[0].swizzleCB == NO_SWIZZLE && dstMaskComponents.size() == 4 });
						//else
						//{
						std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[i]];
						pSources->clear();
					/*	}
						else
						{
							pPossibleMatrices->emplace_back(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg));
							pSources = &(*pPossibleMatrices)[pPossibleMatrices->size() - 1].components[dstMaskComponents[i]];
						}*/
						for (uint32_t y = 0; y < matrixIns.size(); y++)
							pSources->emplace_back(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, singleComponentSwizzle(matrixIns[y].swizzlePos) && matrixIns[y].swizzleCB == NO_SWIZZLE && dstMaskComponents.size() == 4 });
						//}
					}
				}
				
			}
			else {
				it = std::find(pPossibleMatrices->begin(), pPossibleMatrices->end(), PossibleMatrixDst{ (*pInsOperands)[3].type, (*pInsOperands)[3].operand_reg });
				PossibleMatrixDst* pSrc = nullptr;
				if (it != pPossibleMatrices->end())
					pSrc = &(*it);
				for (uint32_t y = 0; y < matrixIns.size(); y++)
				{
					uint32_t mostComponents = 0;
					uint32_t mostOffsets = 0;
					if (pSrc && pSrc->components.size() >= 2)
					{
						//check state of operand 3, given the new cb offset
						std::set<MatrixAnalysis, analysisSort> analysis;
						//analysis.standardVPos = true;
						std::unordered_set<PossibleMatrixSrc> sources;
						RegWrittenByPossibleMatrixMad((*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, pSrc, &analysis, &sources, 1);
						for (auto anal : analysis)
						{
							//if (anal.components.size() >= 2)//< 2)// || anal.offsets.size() < 1)
							//{
								/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
								{
									std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
									if (it != pPossibleMatrices->end())
										pPossibleMatrices->erase(it);
								}
							}
							else {*/
							if ((shouldInsertOffset((*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0], &anal.offsets)))
							{
								anal.offsets.emplace((*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0]);
								if (!inserted)
								{

									//if (!inserted)
									//{
									//bool standardPattern = (matrixIns.size() == 1 || (matrixIns.size() == 2 && matrixIns[1].cbOperandIndex == 3 && ((anal.offsets.size() - y) == 1))) && dstMaskComponents.size() == 4 && matrixIns[y].swizzleCB == NO_SWIZZLE && matrixIns[y].operandSwizzle == NO_SWIZZLE;
									bool standardPattern = matrixIns.size() == 1 && dstMaskComponents.size() == 4 && singleComponentSwizzle(matrixIns[y].swizzlePos) && matrixIns[y].swizzleCB == NO_SWIZZLE && matrixIns[y].operandSwizzle == NO_SWIZZLE;

									/*switch (anal.offsets.size())
									{
									case 2:
										if (matrixIns[y].swizzlePos != XXXX_SWIZZLE)
											standardPattern = false;
										break;
									case 3:
										if (matrixIns[y].swizzlePos != ZZZZ_SWIZZLE)
											standardPattern = false;
										break;
									case 4:
										if (matrixIns[y].swizzlePos != WWWW_SWIZZLE)
											standardPattern = false;
										break;
									default:
										break;
									}*/
									//eraseExisting(pInsOperands, &dstMaskComponents, pPossibleMatrices);
									for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
									{
										//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst{ (*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg,  dstMaskComponents[i] });
										//if (it != pPossibleMatrices->end())
										//	pPossibleMatrices->erase(it);
										//(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].clear();
										std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[i]];
										pSources->clear();
										for (auto source : sources)
											pSources->emplace_back(source);

										pSources->emplace_back(PossibleMatrixSrc{ (*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, (*pInsOperands)[matrixIns[y].cbOperandIndex].indexDimsImmediate[0], std::vector<std::vector<uint32_t>>(), false, standardPattern });
										//anal.components.emplace(i);
									}
									anal.standardPattern = anal.standardPattern && standardPattern;
									inserted = true;
								}
							}
							//if (*(anal.offsets.begin()) + 4 > (*pInsOperands)[cbOperandIndex].indexDimsImmediate[0] && !inserted)
							//{
							//	anal.offsets.emplace((*pInsOperands)[cbOperandIndex].indexDimsImmediate[0]);
							//	//if (!inserted)
							//	//{
							//		bool standardPattern = dstMaskComponents.size() == 4 && cbSwizzle == NO_SWIZZLE && operandSwizzle == NO_SWIZZLE;
							//		switch (anal.offsets.size())
							//		{
							//		case 2:
							//			if (posSwizzle != XXXX_SWIZZLE)
							//				standardPattern = false;
							//			break;
							//		case 3:
							//			if (posSwizzle != ZZZZ_SWIZZLE)
							//				standardPattern = false;
							//			break;
							//		case 4:
							//			if (posSwizzle != WWWW_SWIZZLE)
							//				standardPattern = false;
							//			break;
							//		default:
							//			break;
							//		}
							//		for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
							//		{
							//			(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].clear();
							//			for (auto source : sources)
							//				(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].emplace(source);

							//			(*pPossibleMatrices)[PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i])].emplace(PossibleMatrixSrc{ (*pInsOperands)[cbOperandIndex].operand_reg, (*pInsOperands)[cbOperandIndex].indexDimsImmediate[0], false, standardPattern });
							//			//anal.components.emplace(i);
							//		}
							//		anal.standardPattern = anal.standardPattern && standardPattern;
							//		inserted = true;
							//	//}
							//}else if ((*(anal.offsets.begin()) + 4 > (*pInsOperands)[cbOperandIndex].indexDimsImmediate[0]))
							//	anal.offsets.emplace((*pInsOperands)[cbOperandIndex].indexDimsImmediate[0]);
							//else {
							//	for (uint32_t i = 0; i < dstMaskComponents.size(); i++) 
							//		anal.components.emplace(i);
							//}

							//if we now have enough offsets
							//if (anal.components.size() >= 3 && anal.offsets.size() >= 3)
							if (anal.offsets.size() >= 3)
							{
								//anal.standardPattern = anal.standardPattern && standardPattern;
								if ((*pInsOperands)[0].type == OPERAND_TYPE_OUTPUT && (*pInsOperands)[0].operand_reg == positionReg)// {
									/*if (mostComponents < anal.components.size())
									{
										PossibleMatrix((*pInsOperands)[1].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
										mostComponents = anal.components.size();
									}
									else if (mostOffsets < anal.offsets.size()) {
										PossibleMatrix((*pInsOperands)[1].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
										mostOffsets = anal.offsets.size();
									}
									else PossibleMatrix((*pInsOperands)[1].operand_reg, &anal, pMatrices);*/
									_VPos(&mostComponents, &mostOffsets, (*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, &anal, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
								//	}
								else
									PossibleMatrix((*pInsOperands)[matrixIns[y].cbOperandIndex].operand_reg, &anal, pMatrices);
							}
							//}
						}

					}
				}
			}
			if (!inserted)
			{
				/*for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
				{
					std::unordered_map<PossibleMatrixDst, std::unordered_set<PossibleMatrixSrc>>::iterator it = pPossibleMatrices->find(PossibleMatrixDst((*pInsOperands)[0].type, (*pInsOperands)[0].operand_reg, dstMaskComponents[i]));
					if (it != pPossibleMatrices->end())
						pPossibleMatrices->erase(it);
				}*/
				default(pInsOperands, &dstMaskComponents, positionReg, pPossibleMatrices, pMatrices, pPosMatrixBinding, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pSetPosComponents);
			}
		}
		//}
	}
}
//void _PatchVertexShaderDefault(uint32_t ui32TokenLength, uint32_t* pui32CurrentToken, int *p_positionIndex, uint32_t *pTempDecl, ShaderByteCode *pShaderBytecodeOut, ShaderByteCode *pShaderBytecodeOutAutoScissor, uint32_t **ppScissorOperand)
//{
//	for (uint32_t i = 1; i < ui32TokenLength; ++i)
//	{
//		OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//		if (type == OPERAND_TYPE_OUTPUT)
//		{
//			int regIndex = *(pui32CurrentToken + i + 1);
//			if (regIndex == *p_positionIndex)
//			{
//				LogDebug("Direct Mode Patching - rewrite reg \n");
//				(*(pui32CurrentToken + i)) &= ~0x000ff000; // clear register type
//				(*(pui32CurrentToken + i)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//				if (pTempDecl)
//					(*(pui32CurrentToken + i + 1)) = *pTempDecl;
//				else
//					(*(pui32CurrentToken + i + 1)) = 0;
//
//				if (pShaderBytecodeOutAutoScissor)
//				{
//					*ppScissorOperand = pShaderBytecodeOutAutoScissor->data() + ((pui32CurrentToken + i) - pShaderBytecodeOut->data());
//					**ppScissorOperand &= ~0x000ff000; // clear register type
//					**ppScissorOperand |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//					if (pTempDecl)
//						(*(*ppScissorOperand + 1)) = *pTempDecl;
//					else
//						(*(*ppScissorOperand + 1)) = 0;
//				}
//			}
//			else if (pShaderBytecodeOutAutoScissor)
//			{
//				OffsetInstructionOutputReg(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - pShaderBytecodeOut->data()), ui32TokenLength);
//				/*if (DecodeIsOperandExtended(*(pui32CurrentToken + i)))
//					*(pShaderBytecodeOutAutoScissor->data() + ((pui32CurrentToken + i + 2) - pShaderBytecodeOut->data())) += 1;
//				else
//					*(pShaderBytecodeOutAutoScissor->data() + ((pui32CurrentToken + i + 1) - pShaderBytecodeOut->data())) += 1;*/
//			}
//
//		}
//
//	}
//}
void ToInsertEye(vector<uint32_t>*p_to_insert, int tempIndex, int RTArrayReg)
{
	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(RTArrayReg);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
}
void ToInsertTransformRet(vector<uint32_t>*p_to_insert, vector<uint32_t>*p_to_insert_auto_scissor, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg)
{
	p_to_insert->push_back(OPCODE_ADD + (8 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((1 << 31) & 0x80000000) | (((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	//p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MUL + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);

	if (p_to_insert_auto_scissor)
	{
		*p_to_insert_auto_scissor = vector<uint32_t>(*p_to_insert);
		if (RTArrayReg >= 0)
			(*p_to_insert_auto_scissor)[2] += 1;
		//(*p_to_insert_auto_scissor)[p_to_insert_auto_scissor->size() - 3] += 2;
		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_NE + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F800000);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(positionIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_RCP + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F000000);

		/*p_to_insert_auto_scissor->push_back(OPCODE_ADD + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);*/

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);*/

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (6 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3e800000);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		//p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));

		p_to_insert_auto_scissor->push_back(OPCODE_LT + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

	}

	p_to_insert->push_back(OPCODE_MAD + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
	//p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	//p_to_insert->push_back(13);
	//p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_NE + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0x3F800000);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MOVC + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);


	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(positionIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(tempIndex);
}
void ToInsertStartHud(vector<uint32_t>*p_to_insert, int RTArrayReg, int tempIndex, int stereoReg)
{
	p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
	p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
	p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
	p_to_insert->push_back(1);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(stereoReg);

	if (RTArrayReg >= 0)
	{
		p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
		p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
		p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex + 1);
		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert->push_back(stereoReg);

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(RTArrayReg);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert->push_back(tempIndex + 1);
	}
}
void ToInsertStart(vector<uint32_t>*p_to_insert, int RTArrayReg, int tempIndex, int stereoReg)
{
	p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
	p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
	p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(stereoReg);

	if (RTArrayReg >= 0)
	{
		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(RTArrayReg);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert->push_back(tempIndex + 1);
	}
}
void ToInsertTransformRetcHud(vector<uint32_t>*p_to_insert, vector<uint32_t>*p_to_insert_auto_scissor, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg, int cReg, int cComp)
{
	p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((cComp << 4) & 0x00000030)));
	p_to_insert->push_back(cReg);

	p_to_insert->push_back(OPCODE_RCP + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MUL + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);

	p_to_insert->push_back(OPCODE_ADD + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);

	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(positionIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));
}
void ToInsertTransformRetc(vector<uint32_t>*p_to_insert, vector<uint32_t>*p_to_insert_auto_scissor, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg, int cReg, int cComp)
{
	p_to_insert->push_back(OPCODE_ADD + (8 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((1 << 31) & 0x80000000) | (((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	//p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MUL + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);

	if (p_to_insert_auto_scissor)
	{
		*p_to_insert_auto_scissor = vector<uint32_t>(*p_to_insert);
		if (RTArrayReg >= 0)
			(*p_to_insert_auto_scissor)[2] += 1;
		//(*p_to_insert_auto_scissor)[p_to_insert_auto_scissor->size() - 3] += 2;
		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_NE + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F800000);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(positionIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_RCP + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F000000);

		/*p_to_insert_auto_scissor->push_back(OPCODE_ADD + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);*/

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);*/

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (6 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3e800000);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		//p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));

		p_to_insert_auto_scissor->push_back(OPCODE_LT + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

	}

	p_to_insert->push_back(OPCODE_MAD + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
	//p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	//p_to_insert->push_back(13);
	//p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_NE + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0x3F800000);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_AND + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((cComp << 4) & 0x00000030)));
	p_to_insert->push_back(cReg);

	p_to_insert->push_back(OPCODE_MOVC + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(positionIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(tempIndex);
}
void InsertBytes(ShaderByteCode * pShaderBytecodeOut, int32_t * pExtra_tokens, int64_t origPos, vector<uint32_t>*p_to_insert)
{
	if (p_to_insert->size() == 0)
		return;
	uint64_t insertPos = origPos + *pExtra_tokens;
	LogDebug("Direct Mode Patching - insertPos - %zu \n", insertPos);
	pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + insertPos), p_to_insert->begin(), p_to_insert->end());
	LogDebug("Direct Mode Patching - to_insert.size() - %zu \n", p_to_insert->size());
	*pExtra_tokens += (uint32_t)p_to_insert->size();
}
static void defaultRasterizerOpCode(Operand1 * pDst, int32_t positionIndex, uint32_t * pTempDecl, ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutAutoScissor, uint32_t * *ppScissorOperand)
{
	if (pDst->type == OPERAND_TYPE_OUTPUT)
	{
		if (pDst->operand_reg == positionIndex)
		{
			LogDebug("Direct Mode Patching - rewrite reg \n");
			(*(pDst->operand)) &= ~0x000ff000; // clear register type
			(*(pDst->operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
			if (pTempDecl)
				(*(pDst->operand + pDst->extended + 1)) = *pTempDecl;
			else
				(*(pDst->operand + pDst->extended + 1)) = 0;

			if (pShaderBytecodeOutAutoScissor)
			{
				*ppScissorOperand = pShaderBytecodeOutAutoScissor->data() + ((pDst->operand) - pShaderBytecodeOut->data());
				**ppScissorOperand &= ~0x000ff000; // clear register type
				**ppScissorOperand |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
				if (pTempDecl)
					(*(*ppScissorOperand + 1)) = *pTempDecl;
				else
					(*(*ppScissorOperand + 1)) = 0;
			}
		}
		/*else if (pShaderBytecodeOutAutoScissor)
		{
			OffsetInstructionOutputReg(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - pShaderBytecodeOut->data()), ui32TokenLength);
		}*/
	}
}
template<void(ToInsertRetc)(vector<uint32_t>* p_to_insert, vector<uint32_t>* p_to_insert_auto_scissor, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg, int cReg, int cComp)>
void PatchRS(std::vector<patch> &to_patch, ShaderByteCode * pShaderBytecodeOut, int stereo_reg, int32_t * p_extra_tokens, int RTArrayReg, int per_context_reg, int vPosReg, int32_t tempIndex, std::vector<uint32_t> &transform, uint32_t ret, bool raster_transform_every_ret)
{
	int32_t diff = 0;
	std::vector<uint32_t> toInsert;
	uint32_t _ret = 0;
	for (uint32_t i = 0; i < to_patch.size(); i++)
	{
		patch* p = &to_patch[i];
		switch (p->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < p->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
						break;
					default:
						break;
					}
				}
			}

			toInsert.emplace_back(OPCODE_MOV + ((3 + p->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (p->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (p->op_index + p->operand.num_tokens + *p_extra_tokens));

			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + p->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();
			diff = 0;
			if (p->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)p->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (p->op_index + p->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (p->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (p->op_index + p->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (p->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (p->ins_index + *p_extra_tokens)) |= (((p->ins_length + diff) << 24) & 0x7f000000);

			}

			*((*pShaderBytecodeOut).data() + (p->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (p->op_index + 1 + *p_extra_tokens)) = tempIndex + 3;

			(*p_extra_tokens) += diff;
			break;
		case Ret:
			_ret++;
			if (vPosReg >= 0) {
				if (raster_transform_every_ret || _ret == ret)
					InsertBytes(pShaderBytecodeOut, p_extra_tokens, p->ins_index, &transform);
				else
				{
					toInsert.clear();
					toInsert.push_back(OPCODE_MOV + (5 << 24));
					toInsert.push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					toInsert.push_back(vPosReg);
					toInsert.push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
					toInsert.push_back(tempIndex);
					InsertBytes(pShaderBytecodeOut, p_extra_tokens, p->ins_index, &toInsert);
				}
			}
			break;
		case Retc:
			if (vPosReg >= 0) {
				toInsert.clear();
				if (raster_transform_every_ret)
					(*ToInsertRetc)(&toInsert, nullptr, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, p->operand.operand_reg, p->operand.componet_sel);
				else
				{
					toInsert.push_back(OPCODE_MOV + (5 << 24));
					toInsert.push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					toInsert.push_back(vPosReg);
					toInsert.push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
					toInsert.push_back(tempIndex);
				}
				InsertBytes(pShaderBytecodeOut, p_extra_tokens, p->ins_index, &toInsert);
			}
			break;
		}
	}
}
void ToInsertHudMatrix(vector<uint32_t>* p_to_insert, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg, PosMatrixRelAddress* pRelativeAddress)
{
	p_to_insert->push_back(OPCODE_LD_STRUCTURED + (10 << 24));
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_Y << 4) & 0x000000f0)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(1);
	p_to_insert->push_back(0);

	p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);

	/*p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);

		p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((0 << 18) & 0x00040000));
		p_to_insert->push_back((((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		p_to_insert->push_back(VertexIDReg);

			p_to_insert->push_back(OPCODE_IMM_ATOMIC_ALLOC + (6 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
			p_to_insert->push_back(0);
			p_to_insert->push_back(0);

			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0x3f800000);

			p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (9 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_X << 4) & 0x00000030));
			p_to_insert->push_back(1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);

			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0xc0000000);

			p_to_insert->push_back(OPCODE_MUL + (7 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0x42a00000);

			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0x40800000);

			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 2);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0x41800000);*/

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex + 1);
		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert->push_back(4);

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex + 1);
		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert->push_back(20);

		for (int x = 0; x < pRelativeAddress->offsets.size(); x++)
		{
			std::vector<std::vector<uint32_t>>* offset = &(pRelativeAddress->offsets[x]);
			for (int i = 0; i < offset->size(); i++)
			{
				std::vector<uint32_t>* operand = &(*offset)[i];
				if (i == 0)
				{
					p_to_insert->push_back(OPCODE_MOV + ((3 + (operand->size() == 1) + operand->size()) << 24));
					p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					p_to_insert->push_back(tempIndex + 1);
					if (operand->size() == 1)
						p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
					p_to_insert->insert(p_to_insert->end(), operand->begin(), operand->end());
				}
				else {
					p_to_insert->push_back(OPCODE_IADD + ((5 + (operand->size() == 1) + operand->size()) << 24));
					p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					p_to_insert->push_back(tempIndex + 1);
					p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
					p_to_insert->push_back(tempIndex + 1);
					if (operand->size() == 1)
						p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
					p_to_insert->insert(p_to_insert->end(), operand->begin(), operand->end());
				}
			}

			p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (9 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_X << 4) & 0x00000030));
			p_to_insert->push_back(1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0);
			p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
			p_to_insert->push_back(tempIndex + 1);

			p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (11 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			p_to_insert->push_back(1);
			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			p_to_insert->push_back(0);
			p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
			p_to_insert->push_back(tempIndex + 1);
			p_to_insert->push_back(((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)) | ((2 << (22 + 3 * ((1) & 3))) & (0x3 << (22 + 3 * ((1) & 3)))));
			p_to_insert->push_back(pRelativeAddress->cbBuffer);
			p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
			p_to_insert->push_back(tempIndex + 1);

			if (x < pRelativeAddress->offsets.size() - 1)
			{
				p_to_insert->push_back(OPCODE_IADD + (7 << 24));
				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				p_to_insert->push_back(tempIndex + 1);
				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				p_to_insert->push_back(tempIndex + 1);
				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				p_to_insert->push_back(4);

				p_to_insert->push_back(OPCODE_IADD + (7 << 24));
				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				p_to_insert->push_back(tempIndex + 1);
				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
				p_to_insert->push_back(tempIndex + 1);
				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				p_to_insert->push_back(16);
			}
			//p_to_insert->push_back(OPCODE_ADD + (7 << 24));
			//p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			//p_to_insert->push_back(tempIndex + 2);
			//p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
			//p_to_insert->push_back(tempIndex + 2);
			//p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			//p_to_insert->push_back(0x41800000);
		}

		//p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));

	p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));
}
void ToInsertHud(vector<uint32_t>*p_to_insert, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg, PosMatrixRelAddress* pRelativeAddress)
{
	//if (RTArrayReg >= 0)
	//{
	//	p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
	//	p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
	//	p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
	//	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	//	p_to_insert->push_back(tempIndex + 1);
	//	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
	//	p_to_insert->push_back(0);
	//	p_to_insert->push_back(0);
	//	p_to_insert->push_back(0);
	//	p_to_insert->push_back(0);
	//	p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	//	p_to_insert->push_back(stereo_reg);

	//	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	//	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	//	p_to_insert->push_back(RTArrayReg);
	//	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	//	p_to_insert->push_back(tempIndex + 1);
	//}

	//p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
	//p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
	//p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
	//p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	//p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
	//p_to_insert->push_back(1);
	//p_to_insert->push_back(0);
	//p_to_insert->push_back(0);
	//p_to_insert->push_back(0);
	//p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	//p_to_insert->push_back(stereo_reg);

	/*p_to_insert->push_back(OPCODE_LT + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0x47435000);*/

	/*p_to_insert->push_back(OPCODE_GE + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0xc7435000);

	p_to_insert->push_back(OPCODE_AND + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);*/

	//p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
	//p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	//p_to_insert->push_back(tempIndex + 1);
	if (pRelativeAddress->offsets.size() == 4)
	{
		p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert->push_back(tempIndex + 1);

		ToInsertTransformRet(p_to_insert, nullptr, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);

		p_to_insert->push_back(OPCODE_ELSE + (1 << 24));
	}


		p_to_insert->push_back(OPCODE_RCP + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex + 1);
		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert->push_back(tempIndex);

		p_to_insert->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert->push_back(tempIndex);
		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert->push_back(tempIndex + 1);

		p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex);
		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		p_to_insert->push_back(tempIndex);
		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		p_to_insert->push_back(tempIndex + 1);

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert->push_back(positionIndex);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert->push_back(tempIndex);

		if (pRelativeAddress->offsets.size() == 4)
			p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));
		//if (VertexIDReg >= 0 && CBReg >= 0 && pRelativeAddress)
		//{
		//	p_to_insert->push_back(OPCODE_LD_STRUCTURED + (10 << 24));
		//	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_W << 4) & 0x000000f0)));
		//	p_to_insert->push_back(tempIndex + 1);
		//	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//	p_to_insert->push_back(0);
		//	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//	p_to_insert->push_back(0);
		//	p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		//	p_to_insert->push_back(1);
		//	p_to_insert->push_back(0);

		//	p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((1 << 18) & 0x00040000));
		//	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		//	p_to_insert->push_back(tempIndex + 1);

		//		p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((0 << 18) & 0x00040000));
		//		p_to_insert->push_back((((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		//		p_to_insert->push_back(VertexIDReg);

		//			p_to_insert->push_back(OPCODE_IMM_ATOMIC_ALLOC + (6 << 24));
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		//			p_to_insert->push_back(0);
		//			p_to_insert->push_back(0);

		//			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//			p_to_insert->push_back(0xbf800000);

		//			p_to_insert->push_back(OPCODE_MUL + (7 << 24));
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//			p_to_insert->push_back(0x42a00000);

		//			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//			p_to_insert->push_back(0x40800000);

		//			p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		//			p_to_insert->push_back(tempIndex + 1);
		//			p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//			p_to_insert->push_back(0x41800000);

		//			for (int x = 0; x < 4; x++)
		//			{
		//				std::vector<std::vector<uint32_t>>* offset = (*pRelativeAddress)[x];
		//				for (int i = 0; i < offset->size(); i++)
		//				{
		//					std::vector<uint32_t>* operand = &(*offset)[i];
		//					if (i == 0)
		//					{
		//						p_to_insert->push_back(OPCODE_MOV + ((3 + operand->size()) << 24));
		//						p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		//						p_to_insert->push_back(tempIndex);
		//						p_to_insert->insert(p_to_insert->end(), operand->begin(), operand->end());
		//					}
		//					else {
		//						p_to_insert->push_back(OPCODE_ADD + ((5 + operand->size()) << 24));
		//						p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		//						p_to_insert->push_back(tempIndex);
		//						p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		//						p_to_insert->push_back(tempIndex);
		//						p_to_insert->insert(p_to_insert->end(), operand->begin(), operand->end());
		//					}
		//				}

		//				p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (9 << 24));
		//				p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_X << 4) & 0x00000030));
		//				p_to_insert->push_back(1);
		//				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//				p_to_insert->push_back(0);
		//				p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		//				p_to_insert->push_back(tempIndex);

		//				p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (11 << 24));
		//				p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		//				p_to_insert->push_back(1);
		//				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//				p_to_insert->push_back(0);
		//				p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back(((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)) | ((2 << (22 + 3 * ((1) & 3))) & (0x3 << (22 + 3 * ((1) & 3)))));
		//				p_to_insert->push_back(CBReg);
		//				p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
		//				p_to_insert->push_back(tempIndex);

		//				p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		//				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//				p_to_insert->push_back(0x40800000);

		//				p_to_insert->push_back(OPCODE_ADD + (7 << 24));
		//				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		//				p_to_insert->push_back(tempIndex + 1);
		//				p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		//				p_to_insert->push_back(0x41800000);
		//			}

		//		p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));

		//	p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));
		//}

		

	//p_to_insert->push_back(OPCODE_ELSE + (1 << 24));

	//	p_to_insert->push_back(OPCODE_IF + (3 << 24) | ((0 << 18) & 0x00040000));
	//	p_to_insert->push_back((((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030)));
	//	p_to_insert->push_back(VertexIDReg);

	//		p_to_insert->push_back(OPCODE_IMM_ATOMIC_ALLOC + (6 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(0);

	//		p_to_insert->push_back(OPCODE_LD_STRUCTURED + (10 << 24));
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_W << 4) & 0x000000f0)));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(0);

	//		p_to_insert->push_back(OPCODE_ADD + (7 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0x3f800000);

	//		p_to_insert->push_back(OPCODE_MUL + (7 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0x40800000);

	//		p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (9 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_X << 4) & 0x00000030));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
	//		p_to_insert->push_back(tempIndex + 1);

	//		p_to_insert->push_back(OPCODE_ADD + (7 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	//		p_to_insert->push_back(tempIndex + 1);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0x3f800000);

	//		p_to_insert->push_back(OPCODE_STORE_STRUCTURED + (9 << 24));
	//		p_to_insert->push_back(((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((OPERAND_4_COMPONENT_MASK_X << 4) & 0x00000030));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	//		p_to_insert->push_back(0);
	//		p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	//		p_to_insert->push_back(tempIndex + 1);

	//	p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));

	//	ToInsertTransformMov(p_to_insert, nullptr, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);

	//p_to_insert->push_back(OPCODE_ENDIF + (1 << 24));
}
bool _PatchRasterizerShader(ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutHud, ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, int32_t * p_extra_tokens_hud, int32_t * p_extra_tokens_auto_scissor, int RTArrayReg, int per_context_reg, bool contains2DUAV, int vPosReg, int VertexIDReg, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	vector<Operand1> operands;
	uint32_t* scissorOperand = nullptr;
	//CurrentTokeni += 2;
	uint32_t slot;
	int32_t startPos = -1;
	int32_t tempIndex = 0;
	//int32_t positionIndex = -1;
	bool declarations = false;

	//map<uint32_t, std::pair<uint32_t, uint32_t>> retPos;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	//uint32_t i = 0;

	std::vector<patch> to_patch;
	std::vector<uint32_t> uavRegs;
	uint32_t insExtended = 0;
	uint32_t ret = 0;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					break;
				case OPCODE_DCL_OUTPUT_SIV:
					//if (DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
					//{
					//	positionIndex = *(pui32CurrentToken + 2);
					//	LogDebug("Direct Mode Patching - reg %i \n", positionIndex);
					//}
					//if (pShaderBytecodeOutAutoScissor)
					//	*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 1;
					//break;
				case OPCODE_DCL_OUTPUT:
					//if (positionIndex < 0 && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
					//{
					//	positionIndex = *(pui32CurrentToken + 2);
					//	LogDebug("Direct Mode Patching - reg %i \n", positionIndex);
					//}
					//if (pShaderBytecodeOutAutoScissor)
					//	*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 1;
					//break;
				case OPCODE_DCL_OUTPUT_SGV:
					if (pShaderBytecodeOutAutoScissor)
						*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 1;
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_RETC:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					to_patch.push_back(patch{ PatchType::Retc, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0] });
					operands.clear();
					break;
				case OPCODE_RET:
					ret++;
					to_patch.push_back(patch{ PatchType::Ret, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, std::vector<Operand1>(), (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), Operand1() });
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand);
					operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand);
					operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand);
					operands.clear();
					break;
				default:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand);
					operands.clear();
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	uint32_t extra_temps = 0;
	//int _offset_temp = *p_tempIndex + extra_temps;
	if (vPosReg >= 0)
		extra_temps += 3;
	else if (RTArrayReg >= 0)
		extra_temps += 1;
	if (contains2DUAV)
		extra_temps += 1;

	if (((vPosReg >= 0 || contains2DUAV) && to_patch.size() == 0) || startPos == -1)
	{
		//if (vPosReg < 0)
			//LogDebug("Direct Mode Patching - Could not find SM5.0 vertex output register index \n");
		if (vPosReg >= 0 && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find vertex return position \n");
		if (contains2DUAV && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find 2D UAV instructions \n");
		if (RTArrayReg >= 0 && startPos == -1)
			LogDebug("Direct Mode Patching - Could not find shader start position \n");

		return false;
	}
	if (pTempDecl)
	{
		LogDebug("Direct Mode Patching, pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 8;
		else
			*p_extra_tokens = 4;
		*pTempDecl += extra_temps;

		if (pShaderBytecodeOutAutoScissor)
		{
			LogDebug("Direct Mode Patching, pShaderBytecodeOutAutoScissor \n");
			*p_extra_tokens_auto_scissor = *p_extra_tokens + 8;
			*(pShaderBytecodeOutAutoScissor->data() + (pTempDecl - pShaderBytecodeOut->data())) += (extra_temps + 2);
			pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens_auto_scissor, 0);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = per_context_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 4] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 5] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 6] = stereo_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 7] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 8] = OPCODE_DCL_OUTPUT + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 9] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOutAutoScissor)[decl_index + 10] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 11] = 0;
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 16] = OPCODE_DCL_OUTPUT + (4 << 24);
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 17] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 18] = 1;
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 19] = 0;

			if (RTArrayReg >= 0)
			{
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				(*pShaderBytecodeOutAutoScissor)[decl_index + 12] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOutAutoScissor)[decl_index + 13] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOutAutoScissor)[decl_index + 14] = RTArrayReg + 2;
				(*pShaderBytecodeOutAutoScissor)[decl_index + 15] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
		}
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 6] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 7] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}
		//(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((2 << 11) & 0x0000f800)) + (4 << 24);
		//(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		//(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		//(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;

	}
	else {
		LogDebug("Direct Mode Patching, !pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 10;
		else
			*p_extra_tokens = 6;

		if (pShaderBytecodeOutAutoScissor) {
			LogDebug("Direct Mode Patching, pShaderBytecodeOutAutoScissor \n");
			*p_extra_tokens_auto_scissor = *p_extra_tokens + 8;
			pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens_auto_scissor, 0);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = per_context_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 4] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 5] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 6] = stereo_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 7] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 8] = OPCODE_DCL_OUTPUT + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 9] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOutAutoScissor)[decl_index + 10] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 11] = 0;
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 16] = OPCODE_DCL_OUTPUT + (4 << 24);
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 17] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 18] = 1;
			//(*pShaderBytecodeOutAutoScissor)[decl_index + 19] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 12] = OPCODE_DCL_TEMPS + (2 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 13] = extra_temps + 2;

			if (RTArrayReg >= 0)
			{
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				(*pShaderBytecodeOutAutoScissor)[decl_index + 14] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOutAutoScissor)[decl_index + 15] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOutAutoScissor)[decl_index + 16] = RTArrayReg + 2;
				(*pShaderBytecodeOutAutoScissor)[decl_index + 17] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
		}
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
		//(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((2 << 11) & 0x0000f800)) + (4 << 24);
		//(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
		//(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		//(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
		(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = extra_temps;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 6] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 7] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 8] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 9] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}
	}

	LogDebug("Direct Mode Patching - temp index - %i \n", tempIndex);
	//if (positionIndex >= 0 || RTArrayReg >= 0)
	//{
	//	std::vector<uint32_t> toInsert;
	//	if (positionIndex >= 0)
	//	{
	//		ToInsertStart(&toInsert, RTArrayReg, tempIndex + 1, stereo_reg);
	//		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	//		std::vector<uint32_t> transform;
	//		ToInsertTransformMov(&transform, nullptr, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
	//		for (auto const& pos : retPos)
	//		{
	//			if (pos.second.first == -1)
	//				InsertBytes(pShaderBytecodeOut, p_extra_tokens, pos.first, &transform);
	//			else
	//			{
	//				toInsert.clear();
	//				ToInsertTransformMovc(&toInsert, nullptr, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg, pos.second.first, pos.second.second);
	//				InsertBytes(pShaderBytecodeOut, p_extra_tokens, pos.first, &toInsert);
	//			}
	//		}
	//	}
	//	else if (RTArrayReg >= 0)
	//	{
	//		ToInsertStart(&toInsert, RTArrayReg, tempIndex, stereo_reg);
	//		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	//	}
	//}
	std::vector<uint32_t> toInsert;
	std::vector<uint32_t> toInsertHud;
	std::vector<uint32_t> transform;
	std::vector<uint32_t> transformHud;
	if (vPosReg >= 0 || RTArrayReg >= 0)
	{
		if (vPosReg >= 0)
		{
			if (pShaderBytecodeOutHud && RTArrayReg >= 0)
			{
				*p_extra_tokens_hud = *p_extra_tokens;
				pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->end(), pShaderBytecodeOut->begin(), pShaderBytecodeOut->end());
				pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->begin() + decl_index + *p_extra_tokens_hud, 4, 0);
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud] = OPCODE_DCL_INPUT_SIV + (4 << 24);
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 1] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 2] = VertexIDReg;
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 3] = NAME_VERTEX_ID & 0x0000ffff;
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 4] = (OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED | ((12 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 5] = ((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 6] = 1;
				//(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 7] = 84;

				(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud] = (OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED | ((12 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 1] = ((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 2] = 1;
				(*pShaderBytecodeOutHud)[decl_index + *p_extra_tokens_hud + 3] = 84;

				(*p_extra_tokens_hud) += 4;

				ToInsertStartHud(&toInsertHud, RTArrayReg, tempIndex + 1, stereo_reg);
			}
			ToInsertStart(&toInsert, RTArrayReg, tempIndex + 1, stereo_reg);
			if (contains2DUAV)
			{
				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
				if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size())
				{
					toInsertHud.emplace_back(OPCODE_MOV + (5 << 24));
					toInsertHud.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
					toInsertHud.emplace_back(tempIndex + 3);
					toInsertHud.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
					toInsertHud.emplace_back(0);
				}
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
			if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size()) {
				InsertBytes(pShaderBytecodeOutHud, p_extra_tokens_hud, startPos, &toInsertHud);
				ToInsertHud(&transformHud, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, pPosMatrixRelAddress);
			}
			ToInsertTransformRet(&transform, nullptr, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg);
		}
		else if (RTArrayReg >= 0)
		{
			ToInsertStart(&toInsert, RTArrayReg, tempIndex, stereo_reg);
			if (contains2DUAV)
			{
				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
		}
		else if (contains2DUAV)
		{
			toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsert.emplace_back(0);
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
		}
	}
	else if (contains2DUAV)
	{
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex + 3);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}

	if (pShaderBytecodeOutHud && pPosMatrixRelAddress && pPosMatrixRelAddress->offsets.size() == 4)
	{
		std::vector<uint32_t> toInsertHudMatrix;
		ToInsertHudMatrix(&toInsertHudMatrix, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, pPosMatrixRelAddress);
		InsertBytes(pShaderBytecodeOutHud, p_extra_tokens_hud, pPosMatrixRelAddress->shaderPos, &toInsertHudMatrix);
	}
	//toInsert.clear();
	//int32_t diff = 0;
	//std::vector<uint32_t> toInsert;
	PatchRS<&ToInsertTransformRetc>(to_patch, pShaderBytecodeOut, stereo_reg, p_extra_tokens, RTArrayReg, per_context_reg, vPosReg, tempIndex, transform, ret, raster_transform_every_ret);
	if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size())
		PatchRS<&ToInsertTransformRetcHud>(to_patch, pShaderBytecodeOutHud, stereo_reg, p_extra_tokens_hud, RTArrayReg, per_context_reg, vPosReg, tempIndex, transformHud, ret, raster_transform_every_ret);

	return true;

}
bool _PatchRasterizerShaderHud(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, int RTArrayReg, int per_context_reg, bool contains2DUAV, int vPosReg, int VertexIDReg, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	vector<Operand1> operands;
	uint32_t* scissorOperand = nullptr;
	uint32_t slot;
	int32_t startPos = -1;
	int32_t tempIndex = 0;
	bool declarations = false;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;

	std::vector<patch> to_patch;
	std::vector<uint32_t> uavRegs;
	uint32_t insExtended = 0;
	uint32_t ret = 0;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_RETC:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					to_patch.push_back(patch{ PatchType::Retc, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0] });
					operands.clear();
					break;
				case OPCODE_RET:
					ret++;
					to_patch.push_back(patch{ PatchType::Ret, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, std::vector<Operand1>(), (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), Operand1() });
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, nullptr, &scissorOperand);
					operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, nullptr, &scissorOperand);
					operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] });
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, nullptr, &scissorOperand);
					operands.clear();
					break;
				default:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() > 0)
						defaultRasterizerOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, nullptr, &scissorOperand);
					operands.clear();
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	uint32_t extra_temps = 0;
	if (vPosReg >= 0)
		extra_temps += 3;
	else if (RTArrayReg >= 0)
		extra_temps += 1;
	if (contains2DUAV)
		extra_temps += 1;

	if (((vPosReg >= 0 || contains2DUAV) && to_patch.size() == 0) || startPos == -1)
	{
		if (vPosReg >= 0 && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find vertex return position \n");
		if (contains2DUAV && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find 2D UAV instructions \n");
		if (RTArrayReg >= 0 && startPos == -1)
			LogDebug("Direct Mode Patching - Could not find shader start position \n");

		return false;
	}
	if (pTempDecl)
	{
		LogDebug("Direct Mode Patching, pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 12;
		else
			*p_extra_tokens = 8;
		*pTempDecl += extra_temps;
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
		//(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT_SIV + (4 << 24);
		//(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		//(*pShaderBytecodeOut)[decl_index + 6] = VertexIDReg;
		//(*pShaderBytecodeOut)[decl_index + 7] = NAME_VERTEX_ID & 0x0000ffff;
		(*pShaderBytecodeOut)[decl_index + 4] = (OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED | ((12 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 6] = 1;
		(*pShaderBytecodeOut)[decl_index + 7] = 84;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 9] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 10] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 11] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}

	}
	else {
		LogDebug("Direct Mode Patching, !pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 14;
		else
			*p_extra_tokens = 10;
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
		//(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_INPUT_SIV + (4 << 24);
		//(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		//(*pShaderBytecodeOut)[decl_index + 6] = VertexIDReg;
		//(*pShaderBytecodeOut)[decl_index + 7] = NAME_VERTEX_ID & 0x0000ffff;
		(*pShaderBytecodeOut)[decl_index + 4] = (OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED | ((12 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = ((OPERAND_TYPE_UNORDERED_ACCESS_VIEW << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 6] = 1;
		(*pShaderBytecodeOut)[decl_index + 7] = 84;
		(*pShaderBytecodeOut)[decl_index + 8] = OPCODE_DCL_TEMPS + (2 << 24);
		(*pShaderBytecodeOut)[decl_index + 9] = extra_temps;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 10] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 11] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 12] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 13] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}
	}

	LogDebug("Direct Mode Patching - temp index - %i \n", tempIndex);
	std::vector<uint32_t> toInsertHud;
	std::vector<uint32_t> transformHud;
	if (vPosReg >= 0 && RTArrayReg >= 0)
	{
		ToInsertStartHud(&toInsertHud, RTArrayReg, tempIndex + 1, stereo_reg);
		if (contains2DUAV)
		{
			toInsertHud.emplace_back(OPCODE_MOV + (5 << 24));
			toInsertHud.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsertHud.emplace_back(tempIndex + 3);
			toInsertHud.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsertHud.emplace_back(0);
		}

		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsertHud);

		if (pPosMatrixRelAddress && pPosMatrixRelAddress->offsets.size() == 4)
		{
			std::vector<uint32_t> toInsertHudMatrix;
			ToInsertHudMatrix(&toInsertHudMatrix, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, pPosMatrixRelAddress);
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, pPosMatrixRelAddress->shaderPos, &toInsertHudMatrix);
		}

		ToInsertHud(&transformHud, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, pPosMatrixRelAddress);

		PatchRS<&ToInsertTransformRetcHud>(to_patch, pShaderBytecodeOut, stereo_reg, p_extra_tokens, RTArrayReg, per_context_reg, vPosReg, tempIndex, transformHud, ret, raster_transform_every_ret);
	}
	return true;

}
static void defaultGSShaderOpCode(Operand1 * pDst, int32_t positionIndex, uint32_t * pTempDecl, ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutAutoScissor, uint32_t * *ppScissorOperand, UINT * pInsSinceLastEmit)
{
	(*pInsSinceLastEmit)++;
	if (pDst->type == OPERAND_TYPE_OUTPUT)
	{
		if (pDst->operand_reg == positionIndex)
		{
			LogDebug("Direct Mode Patching - rewrite reg \n");
			(*(pDst->operand)) &= ~0x000ff000; // clear register type
			(*(pDst->operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
			if (pTempDecl)
				(*(pDst->operand + pDst->extended + 1)) = *pTempDecl;
			else
				(*(pDst->operand + pDst->extended + 1)) = 0;

			if (pShaderBytecodeOutAutoScissor)
			{
				*ppScissorOperand = pShaderBytecodeOutAutoScissor->data() + (pDst->operand - pShaderBytecodeOut->data());
				**ppScissorOperand &= ~0x000ff000; // clear register type
				**ppScissorOperand |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
				if (pTempDecl)
					(*(*ppScissorOperand + 1)) = *pTempDecl;
				else
					(*(*ppScissorOperand + 1)) = 0;
			}
		}
		/*else if (pShaderBytecodeOutAutoScissor)
			OffsetInstructionOutputReg(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - pShaderBytecodeOut->data()), ui32TokenLength);*/
	}
}
bool _PatchGSShader(ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, int32_t * p_extra_tokens_auto_scissor, int RTArrayReg, int per_context_reg, bool containsTexture2DUAV, int vPosReg)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	vector<Operand1> operands;
	uint32_t* scissorOperand = nullptr;
	//CurrentTokeni += 2;
	uint32_t slot;
	int32_t startPos = -1;
	int32_t tempIndex = 0;
	//int32_t positionIndex = -1;
	bool declarations = false;
	//	vector<uint32_t> emitPos;
	UINT insSinceLastEmit = 1;

	uint32_t mask = 0;
	UINT outputSize = 0;
	uint32_t curMax = 0;
	PRIMITIVE_TOPOLOGY topology = PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
	float verticesPerPrimitive = 3.0f;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;

	std::vector<patch> to_patch;
	std::vector<uint32_t> uavRegs;
	uint32_t insExtended = 0;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				Declaration decl;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					break;
				case OPCODE_DCL_OUTPUT_SIV:
				case OPCODE_DCL_OUTPUT:
				case OPCODE_DCL_OUTPUT_SGV:
					if (pShaderBytecodeOutAutoScissor)
						*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 1;
					mask = DecodeOperand4CompMask(*(pui32CurrentToken + 1));
					if (mask & OPERAND_4_COMPONENT_MASK_X)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_Y)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_Z)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_W)
						outputSize++;
					break;
				case OPCODE_DCL_GS_OUTPUT_PRIMITIVE_TOPOLOGY:
					topology = DecodeGSOutputPrimitiveTopology(*pui32CurrentToken);
					switch (topology)
					{
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_POINTLIST:
						verticesPerPrimitive = 1.0f;
						break;
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINELIST:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINELIST_ADJ:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINESTRIP:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINESTRIP_ADJ:
						verticesPerPrimitive = 2.0f;
						break;
					default:
						verticesPerPrimitive = 3.0f;
					}
					break;
				case OPCODE_DCL_MAX_OUTPUT_VERTEX_COUNT:
					curMax = *(pui32CurrentToken + 1);
					if ((1024.0f / ((float)outputSize + (RTArrayReg >= 0 ? 1.0f : 0.0f))) < (float)curMax)
						*(pui32CurrentToken + 1) = (uint32_t)(floor(((1024.0f / ((float)outputSize + 1.0f))) / verticesPerPrimitive) * verticesPerPrimitive);
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				default:
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_EMIT:
				case OPCODE_EMIT_STREAM:
				case OPCODE_EMITTHENCUT:
				case OPCODE_EMITTHENCUT_STREAM:
					if (insSinceLastEmit > 0) {
						to_patch.push_back(patch{ PatchType::Emit, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, vector<Operand1>(), (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), Operand1() });
						insSinceLastEmit = 0;
					}
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultGSShaderOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand, &insSinceLastEmit);
					operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					if (operands.size() > 0)
						defaultGSShaderOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand, &insSinceLastEmit);
					operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] });
					if (operands.size() > 0)
						defaultGSShaderOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand, &insSinceLastEmit);
					operands.clear();
					break;
				default:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() > 0)
						defaultGSShaderOpCode(&operands[0], vPosReg, pTempDecl, pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, &scissorOperand, &insSinceLastEmit);
					operands.clear();
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	uint32_t extra_temps = 0;
	//int _offset_temp = *p_tempIndex + extra_temps;

	if (vPosReg >= 0)
		extra_temps += 3;
	else if (RTArrayReg >= 0)
		extra_temps += 1;
	if (containsTexture2DUAV)
		extra_temps += 1;

	if (((vPosReg >= 0 || containsTexture2DUAV) && to_patch.size() == 0) || startPos == -1)
	{
		if (vPosReg >= 0 && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find geometry emit position \n");
		if (containsTexture2DUAV && to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find 2D UAV instructions \n");
		if (RTArrayReg >= 0 && startPos == -1)
			LogDebug("Direct Mode Patching - Could not find shader start position \n");

		return false;
	}

	/*if (positionIndex >= 0 && to_patch.size() > 0)
		extra_temps += 2;
	else
	{
		if (positionIndex < 0)
			LogDebug("Direct Mode Patching - Could not find SM5.0 geometry output register index \n");
		if (to_patch.size() == 0)
			LogDebug("Direct Mode Patching - Could not find geometry emit positions \n");

		return false;
	}*/

	if (pTempDecl)
	{
		LogDebug("Direct Mode Patching, pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 8;
		else
			*p_extra_tokens = 4;
		*pTempDecl += extra_temps;

		if (pShaderBytecodeOutAutoScissor)
		{
			LogDebug("Direct Mode Patching, pShaderBytecodeOutAutoScissor \n");
			*p_extra_tokens_auto_scissor = *p_extra_tokens + 8;
			*(pShaderBytecodeOutAutoScissor->data() + (pTempDecl - pShaderBytecodeOut->data())) += (extra_temps + 2);
			pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens_auto_scissor, 0);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = per_context_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 4] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 5] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 6] = stereo_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 7] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 8] = OPCODE_DCL_OUTPUT + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 9] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOutAutoScissor)[decl_index + 10] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 11] = 0;

			if (RTArrayReg >= 0)
			{
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				(*pShaderBytecodeOutAutoScissor)[decl_index + 12] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOutAutoScissor)[decl_index + 13] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOutAutoScissor)[decl_index + 14] = RTArrayReg + 2;
				(*pShaderBytecodeOutAutoScissor)[decl_index + 15] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
		}
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 6] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 7] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}
	}
	else {
		LogDebug("Direct Mode Patching, !pTempDecl \n");
		if (RTArrayReg >= 0)
			*p_extra_tokens = 10;
		else
			*p_extra_tokens = 6;

		if (pShaderBytecodeOutAutoScissor) {
			LogDebug("Direct Mode Patching, pShaderBytecodeOutAutoScissor \n");
			*p_extra_tokens_auto_scissor = *p_extra_tokens + 8;
			pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens_auto_scissor, 0);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = per_context_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 4] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 5] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 6] = stereo_reg;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 7] = 0x5555;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 8] = OPCODE_DCL_OUTPUT + (4 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 9] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
			(*pShaderBytecodeOutAutoScissor)[decl_index + 10] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 11] = 0;
			(*pShaderBytecodeOutAutoScissor)[decl_index + 12] = OPCODE_DCL_TEMPS + (2 << 24);
			(*pShaderBytecodeOutAutoScissor)[decl_index + 13] = extra_temps + 2;

			if (RTArrayReg >= 0)
			{
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				(*pShaderBytecodeOutAutoScissor)[decl_index + 14] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOutAutoScissor)[decl_index + 15] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOutAutoScissor)[decl_index + 16] = RTArrayReg + 2;
				(*pShaderBytecodeOutAutoScissor)[decl_index + 17] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
		}
		LogDebug("Direct Mode Patching, pShaderBytecodeOut->insert \n");
		pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
		(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);// | ((2 << 11) & 0x0000f800)) + (4 << 24);
		(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
		(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
		(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
		(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
		(*pShaderBytecodeOut)[decl_index + 5] = extra_temps;

		if (RTArrayReg >= 0)
		{
			LogDebug("Direct Mode Patching, RTArrayReg \n");
			(*pShaderBytecodeOut)[decl_index + 6] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
			(*pShaderBytecodeOut)[decl_index + 7] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
			(*pShaderBytecodeOut)[decl_index + 8] = RTArrayReg;
			(*pShaderBytecodeOut)[decl_index + 9] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
		}
	}

	LogDebug("Direct Mode Patching - temp index - %i \n", tempIndex);
	//std::vector<uint32_t> toInsert;
	//if (positionIndex >= 0 || RTArrayReg >= 0)
	//{	
	//	if (positionIndex >= 0)
	//	{
	//		ToInsertStart(&toInsert, -1, tempIndex + 1, stereo_reg);
	//		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	//		std::vector<uint32_t> transform;
	//		if (RTArrayReg >= 0)
	//			ToInsertEye(&transform, tempIndex + 1, RTArrayReg);
	//		ToInsertTransformMov(&transform, nullptr, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
	//		for (UINT i = 0; i < emitPos.size(); i++)
	//			InsertBytes(pShaderBytecodeOut, p_extra_tokens, emitPos[i], &transform);
	//	}
	//	else if (RTArrayReg >= 0)
	//	{
	//		ToInsertStart(&toInsert, -1, tempIndex, stereo_reg);
	//		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	//		std::vector<uint32_t> transform;
	//		ToInsertEye(&transform, tempIndex, RTArrayReg);
	//		for (UINT i = 0; i < emitPos.size(); i++)
	//			InsertBytes(pShaderBytecodeOut, p_extra_tokens, emitPos[i], &transform);
	//	}
	//}

	std::vector<uint32_t> toInsert;
	std::vector<uint32_t> transform;
	if (vPosReg >= 0 || RTArrayReg >= 0)
	{
		if (vPosReg >= 0)
		{
			ToInsertStart(&toInsert, -1, tempIndex + 1, stereo_reg);
			if (containsTexture2DUAV)
			{

				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
			if (RTArrayReg >= 0)
				ToInsertEye(&transform, tempIndex + 1, RTArrayReg);
			ToInsertTransformRet(&transform, nullptr, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg);
			//for (UINT i = 0; i < emitPos.size(); i++)
				//InsertBytes(pShaderBytecodeOut, p_extra_tokens, emitPos[i], &transform);
		}
		else if (RTArrayReg >= 0)
		{
			ToInsertStart(&toInsert, -1, tempIndex, stereo_reg);
			if (containsTexture2DUAV)
			{
				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
			ToInsertEye(&transform, tempIndex, RTArrayReg);
			//for (UINT i = 0; i < emitPos.size(); i++)
				//InsertBytes(pShaderBytecodeOut, p_extra_tokens, emitPos[i], &transform);
		}
		else if (containsTexture2DUAV)
		{
			toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsert.emplace_back(0);
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
		}
	}
	else if (containsTexture2DUAV)
	{
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex + 3);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	toInsert.clear();
	int32_t diff = 0;
	for (uint32_t i = 0; i < to_patch.size(); i++)
	{
		patch* p = &to_patch[i];
		switch (p->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < p->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (p->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = p->ins_extended;
						break;
					default:
						break;
					}
				}
			}
			toInsert.emplace_back(OPCODE_MOV + ((3 + p->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (p->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (p->op_index + p->operand.num_tokens + *p_extra_tokens));

			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + p->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();

			diff = 0;
			if (p->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)p->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (p->op_index + p->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (p->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (p->op_index + p->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (p->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (p->ins_index + *p_extra_tokens)) |= (((p->ins_length + diff) << 24) & 0x7f000000);

			}
			*((*pShaderBytecodeOut).data() + (p->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (p->op_index + 1 + *p_extra_tokens)) = tempIndex + 3;

			(*p_extra_tokens) += diff;
			break;
		case Emit:
			if (vPosReg >= 0)
				InsertBytes(pShaderBytecodeOut, p_extra_tokens, p->ins_index, &transform);
			break;
		}
	}
	return true;

}
struct regUpdatePositions
{
	int64_t x = 0;
	int64_t y = 0;
	int64_t z = 0;
	int64_t w = 0;
};

void PatchMode1(ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutHud, ShaderByteCode * pShaderBytecodeOutAutoScissor, uint32_t * pui32CurrentToken, uint32_t ui32TokenLength, int* p_positionIndex, uint32_t * pTempDecl, OPCODE_TYPE eOpcode, int64_t * p_InsertPos, int32_t * p_XRegIndex, int32_t * p_WRegIndex, uint32_t * p_XComponent, uint32_t * p_WComponent, uint32_t * p_PosMask, vector<Operand2> *pInsOperands, std::unordered_map<UINT, regUpdatePositions> *pUpdatePositions)
{
	if (pInsOperands->size() == 0)
		return;
	Operand2* pDst = &(*pInsOperands)[0];
	if (pDst->type == OPERAND_TYPE_TEMP)
	{
		regUpdatePositions* pPos = &(*pUpdatePositions)[pDst->operand_reg];
		if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_X)
			pPos->x = ((pui32CurrentToken + ui32TokenLength) - pShaderBytecodeOut->data());
		if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_Y)
			pPos->y = ((pui32CurrentToken + ui32TokenLength) - pShaderBytecodeOut->data());
		if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_Z)
			pPos->z = ((pui32CurrentToken + ui32TokenLength) - pShaderBytecodeOut->data());
		if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_W)
			pPos->w = ((pui32CurrentToken + ui32TokenLength) - pShaderBytecodeOut->data());
	}
	else if (pDst->type == OPERAND_TYPE_OUTPUT && pDst->operand_reg == *p_positionIndex)
	{
		if (pShaderBytecodeOutHud)
		{
			LogDebug("Direct Mode Patching - rewrite reg hud \n");
			uint32_t* pui32CurrentTokenHUD = (pShaderBytecodeOutHud->data() + (pDst->operand - pShaderBytecodeOut->data()));
			*pui32CurrentTokenHUD &= ~0x000ff000; // clear register type
			*pui32CurrentTokenHUD |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
			if (pTempDecl)
				(*(pui32CurrentTokenHUD + 1)) = *pTempDecl + 1;
			else
				(*(pui32CurrentTokenHUD + 1)) = 1;
		}
		if ((pDst->write_mask & OPERAND_4_COMPONENT_MASK_X) || (pDst->write_mask & OPERAND_4_COMPONENT_MASK_W))
		{
			if (eOpcode == OPCODE_MOV && (*pInsOperands)[1].type == OPERAND_TYPE_TEMP && (((pDst->write_mask & OPERAND_4_COMPONENT_MASK_X) && (pDst->write_mask & OPERAND_4_COMPONENT_MASK_W)) || ((pDst->write_mask & OPERAND_4_COMPONENT_MASK_X) && (*p_PosMask & OPERAND_4_COMPONENT_MASK_W)) || ((pDst->write_mask & OPERAND_4_COMPONENT_MASK_W) && (*p_PosMask & OPERAND_4_COMPONENT_MASK_X))))
			{
				Operand2* pSrc = &(*pInsOperands)[1];
				regUpdatePositions* pTempReg = &(*pUpdatePositions)[pSrc->operand_reg];
				OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*(pSrc->operand));

				if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_X)
				{
					*p_XRegIndex = pSrc->operand_reg;
					switch (selMode)
					{
					case OPERAND_4_COMPONENT_MASK_MODE:
						if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_X)
							*p_XComponent = OPERAND_4_COMPONENT_X;
						else if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_Y)
							*p_XComponent = OPERAND_4_COMPONENT_Y;
						else if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_Z)
							*p_XComponent = OPERAND_4_COMPONENT_Z;
						else
							*p_XComponent = OPERAND_4_COMPONENT_W;
						break;
					case OPERAND_4_COMPONENT_SWIZZLE_MODE:
						*p_XComponent = DecodeOperand4CompSwizzleSource(*(pSrc->operand), 0);
						break;
					case OPERAND_4_COMPONENT_SELECT_1_MODE:
						*p_XComponent = DecodeOperand4CompSel1(*(pSrc->operand));
					}
					switch (*p_XComponent)
					{
					case OPERAND_4_COMPONENT_X:
						*p_InsertPos = pTempReg->x;
						break;
					case OPERAND_4_COMPONENT_Y:
						*p_InsertPos = pTempReg->y;
						break;
					case OPERAND_4_COMPONENT_Z:
						*p_InsertPos = pTempReg->z;
						break;
					case OPERAND_4_COMPONENT_W:
						*p_InsertPos = pTempReg->w;
						break;
					}
				}

				if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_W)
				{
					*p_WRegIndex = pSrc->operand_reg;
					uint32_t swizzle_num = 0;
					switch (selMode)
					{
					case OPERAND_4_COMPONENT_MASK_MODE:
						if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_W)
							*p_WComponent = OPERAND_4_COMPONENT_W;
						else if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_Z)
							*p_WComponent = OPERAND_4_COMPONENT_Z;
						else if (*(pSrc->operand) & OPERAND_4_COMPONENT_MASK_Y)
							*p_WComponent = OPERAND_4_COMPONENT_Y;
						else
							*p_XComponent = OPERAND_4_COMPONENT_X;
						break;
					case OPERAND_4_COMPONENT_SWIZZLE_MODE:
						/*if (pDst->write_mask & (OPERAND_4_COMPONENT_MASK_X))
							swizzle_num += 1;
						if (pDst->write_mask & (OPERAND_4_COMPONENT_MASK_Y))
							swizzle_num += 1;
						if (pDst->write_mask & (OPERAND_4_COMPONENT_MASK_Z))
							swizzle_num += 1;*/
						*p_WComponent = DecodeOperand4CompSwizzleSource(*(pSrc->operand), 3);
						break;
					case OPERAND_4_COMPONENT_SELECT_1_MODE:
						*p_WComponent = DecodeOperand4CompSel1(*(pSrc->operand));
					}
					switch (*p_WComponent)
					{
					case OPERAND_4_COMPONENT_X:
						if (pTempReg->x > *p_InsertPos)
							*p_InsertPos = pTempReg->x;
						break;
					case OPERAND_4_COMPONENT_Y:
						if (pTempReg->y > *p_InsertPos)
							*p_InsertPos = pTempReg->y;
						break;
					case OPERAND_4_COMPONENT_Z:
						if (pTempReg->z > *p_InsertPos)
							*p_InsertPos = pTempReg->z;
						break;
					case OPERAND_4_COMPONENT_W:
						if (pTempReg->w > *p_InsertPos)
							*p_InsertPos = pTempReg->w;
						break;
					}
				}
			}
			else
			{
				LogDebug("Direct Mode Patching - rewrite reg \n");
				(*pDst->operand) &= ~0x000ff000; // clear register type
				(*pDst->operand) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
				if (pTempDecl)
					(*(pDst->operand + 1)) = *pTempDecl + 1;
				else
					(*(pDst->operand + 1)) = 1;

				if (pShaderBytecodeOutAutoScissor)
				{
					uint32_t* pui32CurrentTokenAutoScissor = (pShaderBytecodeOutHud->data() + (pDst->operand - pShaderBytecodeOut->data()));
					*pui32CurrentTokenAutoScissor &= ~0x000ff000; // clear register type
					*pui32CurrentTokenAutoScissor |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
					if (pTempDecl)
						(*(pui32CurrentTokenAutoScissor + 1)) = *pTempDecl + 1;
					else
						(*(pui32CurrentTokenAutoScissor + 1)) = 1;
				}

				if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_W) {
					*p_WRegIndex = (*(pDst->operand + 1));
					*p_WComponent = OPERAND_4_COMPONENT_W;
				}

				if (pDst->write_mask & OPERAND_4_COMPONENT_MASK_X) {
					*p_XRegIndex = (*(pDst->operand + 1));
					*p_XComponent = OPERAND_4_COMPONENT_X;
				}

				*p_PosMask |= pDst->write_mask;

				if (*p_XRegIndex >= 0 && *p_WRegIndex >= 0)
					*p_InsertPos = ((pui32CurrentToken + ui32TokenLength) - pShaderBytecodeOut->data());
			}
		}
	}
}
std::vector<uint32_t> componentsOfSource(Operand1 * pSrc)
{
	OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*(pSrc->operand));
	std::vector<uint32_t> srcMaskComponents;
	switch (selMode)
	{
	case OPERAND_4_COMPONENT_MASK_MODE:
		if (pSrc->write_mask == 0)
			srcMaskComponents = { 0, 1, 2, 3 };
		else
		{
			if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_X)
				srcMaskComponents.push_back(0);
			if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_Y)
				srcMaskComponents.push_back(1);
			if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_Z)
				srcMaskComponents.push_back(2);
			if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_W)
				srcMaskComponents.push_back(3);
		}

		break;
	case OPERAND_4_COMPONENT_SWIZZLE_MODE:
		for (uint32_t x = 0; x < 4; x++)
			srcMaskComponents.push_back(DecodeOperand4CompSwizzleSource(*(pSrc->operand), x));
		break;
	case OPERAND_4_COMPONENT_SELECT_1_MODE:
		srcMaskComponents.push_back(DecodeOperand4CompSel1(*(pSrc->operand)));
		break;
	}
	return srcMaskComponents;
}
void defaultPatching(ShaderByteCode * pShaderBytecodeOut, OPCODE_TYPE eOpcode, uint32_t * pui32CurrentToken, uint32_t ui32TokenLength, uint32_t insExtended, std::vector<patch>*pToPatch, std::vector<Operand1>*pOperands, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>*pEye, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>*pRawSep, std::vector<uint32_t>*pEyeLDOffsets, std::vector<uint32_t>*pRawSepLDOffsets, std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash>*pLdOffsets)
{
	if (pOperands->size() > 0)
	{
		for (uint32_t i = 1; i < pOperands->size(); i++)
		{
			if ((*pOperands)[i].type == OPERAND_TYPE_TEMP)
			{
			std:vector<uint32_t> src = componentsOfSource(&(*pOperands)[i]);
				for (uint32_t x = 0; x < src.size(); x++)
				{
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_eye = std::find(pEye->begin(), pEye->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_eye != pEye->end())
						pEyeLDOffsets->emplace_back((*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, src[x])]);
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_raw_sep = std::find(pRawSep->begin(), pRawSep->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_raw_sep != pRawSep->end())
						pRawSepLDOffsets->emplace_back((*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, src[x])]);
				}
			}
		}
		if ((*pOperands)[0].type == OPERAND_TYPE_TEMP)
		{
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X) {
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			{
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			{
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			{
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
			}
		}
		pOperands->clear();
	}
}
void defaultPatchingCS(ShaderByteCode * pShaderBytecodeOut, OPCODE_TYPE eOpcode, uint32_t * pui32CurrentToken, uint32_t ui32TokenLength, uint32_t insExtended, std::vector<computePatch> *pToPatch, std::vector<Operand1> *pOperands, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pSep, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pConv, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pEye, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pRawSep, std::vector<uint32_t> *pEyeLDOffsets, std::vector<uint32_t>*pRawSepLDOffsets, std::unordered_map<uint32_t, std::map<uint32_t, uint32_t>> *pMixed, std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> *pLdOffsets, std::unordered_map<std::pair<uint32_t, uint32_t>, std::vector<computePatch*>, pair_hash>*pComponentPatches)
{
	if (pOperands->size() > 0)
	{
		for (uint32_t i = 1; i < pOperands->size(); i++)
		{
			int32_t sep = -1;
			int32_t conv = -1;
			int32_t rawSep = -1;
			int32_t eye = -1;
			std::unordered_map<uint32_t, uint32_t> components;
			std::vector<uint32_t> swizzle;
			if ((*pOperands)[i].type == OPERAND_TYPE_TEMP)
			{
			std:vector<uint32_t> src = componentsOfSource(&(*pOperands)[i]);
				for (uint32_t x = 0; x < src.size(); x++)
				{
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_sep = std::find(pSep->begin(), pSep->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_sep != pSep->end()) {
						sep = src[x];
						switch (sep)
						{
						case 0:
							components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_X;
							break;
						case 1:
							components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_Y;
							break;
						case 2:
							components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_Z;
							break;
						case 3:
							components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_W;
							break;
						}
						swizzle.emplace_back(OPERAND_4_COMPONENT_X);
					}
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_conv = std::find(pConv->begin(), pConv->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_conv != pConv->end()) {
						conv = src[x];
						switch (conv)
						{
						case 0:
							components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_X;
							break;
						case 1:
							components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_Y;
							break;
						case 2:
							components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_Z;
							break;
						case 3:
							components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_W;
							break;
						}
						swizzle.emplace_back(OPERAND_4_COMPONENT_Y);
					}
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_eye = std::find(pEye->begin(), pEye->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_eye != pEye->end()) {
						eye = src[x];
						switch (eye)
						{
						case 0:
							components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_X;
							break;
						case 1:
							components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Y;
							break;
						case 2:
							components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Z;
							break;
						case 3:
							components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_W;
							break;
						}
						pEyeLDOffsets->emplace_back((*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, src[x])]);
					}
					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_raw_sep = std::find(pRawSep->begin(), pRawSep->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
					if (it_raw_sep != pRawSep->end()) {
						rawSep = src[x];
						switch (rawSep)
						{
						case 0:
							components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_X;
							break;
						case 1:
							components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Y;
							break;
						case 2:
							components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Z;
							break;
						case 3:
							components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_W;
							break;
						}
					}
				}
			}
			if ((conv >= 0 || sep >= 0) && (eye >= 0 || rawSep >= 0))
			{
				uint32_t mask = 0;
				if (sep >= 0) {
					switch (sep)
					{
					case 0:
						mask = OPERAND_4_COMPONENT_MASK_X;
						break;
					case 1:
						mask = OPERAND_4_COMPONENT_MASK_Y;
						break;
					case 2:
						mask = OPERAND_4_COMPONENT_MASK_Z;
						break;
					case 3:
						mask = OPERAND_4_COMPONENT_MASK_W;
						break;
					}
					std::map<uint32_t, uint32_t>* pMap = &(*pMixed)[(*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, sep)]];
					(*pMap)[mask] = OPERAND_4_COMPONENT_X;
					pSep->erase(std::make_pair((*pOperands)[i].operand_reg, sep));
					pLdOffsets->erase(std::make_pair((*pOperands)[i].operand_reg, sep));
					if (pComponentPatches->find(std::make_pair((*pOperands)[i].operand_reg, sep)) != pComponentPatches->end())
					{
						for (uint32_t x = 0; x < (*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, sep)].size(); x++)
						{
							computePatch* p = ((*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, sep)])[x];
							bool erase = false;
							if (p->regComponents.size() == 0)
								erase = true;
							else
							{
								p->regComponents.erase(std::make_pair((*pOperands)[i].operand_reg, sep));
								if (p->regComponents.size() == 0)
									erase = true;
							}
							if (erase)
							{
								for (auto it = pToPatch->begin(); it != pToPatch->end();) {
									if (it._Ptr == p)
									{
										it = pToPatch->erase(it);
										break;
									}
									else
										++it;
								}
							}
						}
						(*pComponentPatches).erase(std::make_pair((*pOperands)[i].operand_reg, sep));
					}
				}
				if (conv >= 0) {
					switch (conv)
					{
					case 0:
						mask = OPERAND_4_COMPONENT_MASK_X;
						break;
					case 1:
						mask = OPERAND_4_COMPONENT_MASK_Y;
						break;
					case 2:
						mask = OPERAND_4_COMPONENT_MASK_Z;
						break;
					case 3:
						mask = OPERAND_4_COMPONENT_MASK_W;
						break;

					}
					std::map<uint32_t, uint32_t>* pMap = &(*pMixed)[(*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, conv)]];
					(*pMap)[mask] = OPERAND_4_COMPONENT_Y;
					pConv->erase(std::make_pair((*pOperands)[i].operand_reg, conv));
					pLdOffsets->erase(std::make_pair((*pOperands)[i].operand_reg, conv));
					if (pComponentPatches->find(std::make_pair((*pOperands)[i].operand_reg, conv)) != pComponentPatches->end())
					{
						for (uint32_t x = 0; x < (*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, conv)].size(); x++)
						{
							computePatch* p = ((*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, conv)])[x];
							bool erase = false;
							if (p->regComponents.size() == 0)
								erase = true;
							else
							{
								p->regComponents.erase(std::make_pair((*pOperands)[i].operand_reg, conv));
								if (p->regComponents.size() == 0)
									erase = true;
							}
							if (erase)
							{
								for (auto it = pToPatch->begin(); it != pToPatch->end();) {
									if (it._Ptr == p)
									{
										it = pToPatch->erase(it);
										break;
									}
									else
										++it;
								}
							}
						}
						(*pComponentPatches).erase(std::make_pair((*pOperands)[i].operand_reg, conv));
					}
				}
				if (rawSep >= 0) {
					pRawSepLDOffsets->emplace_back((*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, rawSep)]);
					pRawSep->erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
					pLdOffsets->erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
					if (pComponentPatches->find(std::make_pair((*pOperands)[i].operand_reg, rawSep)) != pComponentPatches->end())
					{
						for (uint32_t x = 0; x < (*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, rawSep)].size(); x++)
						{
							computePatch* p = ((*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, rawSep)])[x];
							bool erase = false;
							if (p->regComponents.size() == 0)
								erase = true;
							else
							{
								p->regComponents.erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
								if (p->regComponents.size() == 0)
									erase = true;
							}
							if (erase)
							{
								for (auto it = pToPatch->begin(); it != pToPatch->end();) {
									if (it._Ptr == p)
									{
										it = pToPatch->erase(it);
										break;
									}
									else
										++it;
								}
							}
						}
						(*pComponentPatches).erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
					}
				}
			}
			else {
				if (rawSep >= 0)
				{
					if (eye >= 0) {
						pRawSepLDOffsets->emplace_back((*pLdOffsets)[std::make_pair((*pOperands)[i].operand_reg, rawSep)]);
						pRawSep->erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
						pLdOffsets->erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
						if (pComponentPatches->find(std::make_pair((*pOperands)[i].operand_reg, rawSep)) != pComponentPatches->end())
						{
							for (uint32_t x = 0; x < (*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, rawSep)].size(); x++)
							{
								computePatch* p = ((*pComponentPatches)[std::make_pair((*pOperands)[i].operand_reg, rawSep)])[x];
								bool erase = false;
								if (p->regComponents.size() == 0)
									erase = true;
								else
								{
									p->regComponents.erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
									if (p->regComponents.size() == 0)
										erase = true;
								}
								if (erase)
								{
									for (auto it = pToPatch->begin(); it != pToPatch->end();) {
										if (it._Ptr == p)
										{
											it = pToPatch->erase(it);
											break;
										}
										else
											++it;
									}
								}
							}
							(*pComponentPatches).erase(std::make_pair((*pOperands)[i].operand_reg, rawSep));
						}
					}
					else {
						std::set<std::pair<uint32_t, uint32_t>> regComponents;
						regComponents.emplace(std::make_pair((*pOperands)[i].operand_reg, rawSep));
						pToPatch->push_back(computePatch{ PatchType::RawSeparation, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, *pOperands, (uint32_t)(((*pOperands)[i].operand - (*pShaderBytecodeOut).data())), (*pOperands)[i], components, regComponents, std::vector<uint32_t>() });
						computePatch* p = &(*pToPatch)[pToPatch->size() - 1];
						for (auto rc : regComponents)
							(*pComponentPatches)[rc].emplace_back(p);
					}
				}
				if (conv >= 0 || sep >= 0)
				{
					for (uint32_t i = swizzle.size(); i < 4; i++)
						swizzle.emplace_back(swizzle[swizzle.size() - 1]);
					std::set<std::pair<uint32_t, uint32_t>> regComponents;
					if (conv >= 0)
						regComponents.emplace(std::make_pair((*pOperands)[i].operand_reg, conv));
					if (sep >= 0)
						regComponents.emplace(std::make_pair((*pOperands)[i].operand_reg, sep));
					pToPatch->emplace_back(computePatch{ PatchType::StereoParams, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, *pOperands, (uint32_t)((*pOperands)[i].operand - (*pShaderBytecodeOut).data()), (*pOperands)[i], components, regComponents, swizzle });
					computePatch* p = &(*pToPatch)[pToPatch->size() - 1];
					for (auto rc : regComponents)
						(*pComponentPatches)[rc].emplace_back(p);
				}
			}
		}
		if ((*pOperands)[0].type == OPERAND_TYPE_TEMP)
		{
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X) {
				pSep->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pConv->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
				pComponentPatches->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
			{
				pSep->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pConv->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
				pComponentPatches->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
			{
				pSep->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pConv->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
				pComponentPatches->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
			}
			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
			{
				pSep->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pConv->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pRawSep->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pLdOffsets->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
				pComponentPatches->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
			}
		}
		pOperands->clear();
	}
}
//void defaultPatchingStereoReg(ShaderByteCode* pShaderBytecodeOut, OPCODE_TYPE eOpcode, uint32_t* pui32CurrentToken, uint32_t ui32TokenLength, uint32_t insExtended, std::vector<patch>* pToPatch, std::vector<Operand1>* pOperands, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>* pEye, std::vector<uint32_t>* pEyeLDOffsets, uint32_t ldOffset)
//{
//	if (pOperands->size() > 0)
//	{
//		for (uint32_t i = 1; i < pOperands->size(); i++)
//		{
//			if ((*pOperands)[i].type == OPERAND_TYPE_TEMP)
//			{
//			std:vector<uint32_t> src = componentsOfSource(&(*pOperands)[i]);
//				for (uint32_t x = 0; x < src.size(); x++)
//				{
//					std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>::iterator it_eye = std::find(pEye->begin(), pEye->end(), std::make_pair((*pOperands)[i].operand_reg, src[x]));
//					if (it_eye != pEye->end()) {
//						pToPatch->emplace_back(patch{ PatchType::Eye, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, *pOperands, (uint32_t)(((*pOperands)[i].operand - (*pShaderBytecodeOut).data())), (*pOperands)[i] });
//						pEyeLDOffsets->emplace_back(ldOffset);
//					}
//				}
//			}
//		}
//		if ((*pOperands)[0].type == OPERAND_TYPE_TEMP)
//		{
//			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
//				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 0));
//			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 1));
//			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 2));
//			if ((*pOperands)[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
//				pEye->erase(std::make_pair((*pOperands)[0].operand_reg, 3));
//		}
//		pOperands->clear();
//	}
//}
uint32_t componentOfSource(Operand1 * pSrc, uint32_t writingToComponentIndex)
{
	OPERAND_4_COMPONENT_SELECTION_MODE selMode = DecodeOperand4CompSelMode(*(pSrc->operand));
	std::vector<uint32_t> srcMaskComponents;
	switch (selMode)
	{
	case OPERAND_4_COMPONENT_MASK_MODE:
		if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_X)
			srcMaskComponents.push_back(0);
		if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_Y)
			srcMaskComponents.push_back(1);
		if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_Z)
			srcMaskComponents.push_back(2);
		if (pSrc->write_mask & OPERAND_4_COMPONENT_MASK_W)
			srcMaskComponents.push_back(3);
		return srcMaskComponents[writingToComponentIndex];
	case OPERAND_4_COMPONENT_SWIZZLE_MODE:
		return DecodeOperand4CompSwizzleSource(*(pSrc->operand), writingToComponentIndex);
	case OPERAND_4_COMPONENT_SELECT_1_MODE:
		return DecodeOperand4CompSel1(*(pSrc->operand));
	}
}
bool _PatchShaderReplacementCS(ShaderByteCode * pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, vector<uint32_t>*p_to_insert, int per_context_reg, bool containsTexture2DUAV, int CBReg)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	bool stereo_param_decl = false;
	std::vector<Operand1> operands;

	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_sep;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_conv;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_raw_sep;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
	std::vector<uint32_t> eye;
	std::vector<uint32_t> rawSep;
	std::unordered_map<uint32_t, std::map<uint32_t, uint32_t>> mixed;
	std::vector<computePatch> to_patch;

	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> ldOffsets;
	std::unordered_map<std::pair<uint32_t, uint32_t>, std::vector<computePatch*>, pair_hash> componentPatches;

	uint32_t tempOffset = 0;
	uint32_t tempIndex = 0;

	uint32_t slot;
	uint32_t insExtended = 0;
	bool declarations = false;
	int32_t startPos = -1;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	std::vector<uint32_t> uavRegs;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					tempOffset = (pui32CurrentToken + 1) - pShaderBytecodeOut->data();
					break;
				case OPCODE_DCL_RESOURCE:
					if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == stereo_reg)
					{
						////replace stereo decl
						*pui32CurrentToken = (OPCODE_DCL_CONSTANT_BUFFER + (4 << 24));
						*(pui32CurrentToken + 1) = ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000);
						*(pui32CurrentToken + 2) = CBReg;
						*(pui32CurrentToken + 3) = 2;
						stereo_param_decl = true;
					}
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_LD:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands[operands.size() - 1].operand_reg == stereo_reg)
					{
						uint32_t ldOffset = (pui32CurrentToken - pShaderBytecodeOut->data());
						uint32_t reg = operands[0].operand_reg;
						std::vector<uint32_t> dstMaskComponents;
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
							dstMaskComponents.push_back(0);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
							dstMaskComponents.push_back(1);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
							dstMaskComponents.push_back(2);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
							dstMaskComponents.push_back(3);
						std::unordered_map<uint32_t, uint32_t> components;
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							ldOffsets[(std::make_pair(reg, dstMaskComponents[i]))] = ldOffset;
							uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
							switch (srcCmp)
							{
							case 0:
								stereo_param_temp_regs_sep.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_X] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 1:
								stereo_param_temp_regs_conv.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_Y] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 2:
								stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 3:
								stereo_param_temp_regs_raw_sep.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							}
						}
						to_patch.push_back(computePatch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0], components, std::set<std::pair<uint32_t, uint32_t>>(), std::vector<uint32_t>() });
						operands.clear();
					}
					else if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					else
						operands.clear();
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(computePatch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>(), std::set<std::pair<uint32_t, uint32_t>>(), std::vector<uint32_t>() });
					if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						//ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					else
						operands.clear();
					break;
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(computePatch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>(), std::set<std::pair<uint32_t, uint32_t>>(), std::vector<uint32_t>() });
					if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					else
						operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && operands[0].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(computePatch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] , std::unordered_map<uint32_t, uint32_t>(), std::set<std::pair<uint32_t, uint32_t>>(), std::vector<uint32_t>() });
					if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					else
						operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && operands[1].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(computePatch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] , std::unordered_map<uint32_t, uint32_t>(), std::set<std::pair<uint32_t, uint32_t>>(), std::vector<uint32_t>() });
					if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					else
						operands.clear();
					break;
				default:
					if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
						defaultPatchingCS(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &mixed, &ldOffsets, &componentPatches);
					}
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	if (to_patch.size() > 0)
	{
		if (pTempDecl)
		{
			if (!stereo_param_decl)
			{
				*p_extra_tokens = 4;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_CONSTANT_BUFFER + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000);
				(*pShaderBytecodeOut)[decl_index + 2] = CBReg;
				(*pShaderBytecodeOut)[decl_index + 3] = 2;
			}
		}
		else {
			if (!stereo_param_decl)
			{
				*p_extra_tokens = 6;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_CONSTANT_BUFFER + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000);
				(*pShaderBytecodeOut)[decl_index + 2] = CBReg;
				(*pShaderBytecodeOut)[decl_index + 3] = 2;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = 1;
				tempOffset = decl_index + 5;
			}
			else
			{
				*p_extra_tokens = 2;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = 1;
				tempOffset = decl_index + 1;
			}
		}

	}
	tempOffset += *p_extra_tokens;
	std::vector<uint32_t> toInsert;
	int32_t prevInsIndex = -1;
	int32_t prevInsOffset = -1;
	vector<uint32_t>::iterator _it;
	std::unordered_map<uint32_t, std::map<uint32_t, uint32_t>>::iterator __it;
	int32_t diff = 0;

	if (containsTexture2DUAV)
	{
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	toInsert.clear();
	uint32_t swizzle = 0;
	uint32_t swizzlei = 0;
	uint32_t mask = 0;
	uint32_t last = 0;
	for (std::vector<computePatch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
		switch (it->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < it->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					default:
						break;
					}
				}
			}
			toInsert.emplace_back(OPCODE_MOV + ((3 + it->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

			/*	toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);*/

			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + it->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();

			diff = 0;
			if (it->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)it->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (it->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) |= (((it->ins_length + diff) << 24) & 0x7f000000);
			}
			*((*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (it->op_index + 1 + *p_extra_tokens)) = tempIndex;

			(*p_extra_tokens) += diff;
			break;
		case PatchType::LD:
			pShaderBytecodeOut->erase((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))), (pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index)) + it->ins_length));
			*p_extra_tokens -= it->ins_length;
			__it = mixed.find(it->ins_index);
			if (__it != mixed.end())
			{
				mask = 0;
				swizzle = 0;
				swizzlei = 0;
				last = 0;
				for (auto x : __it->second) {
					mask |= x.first;
					swizzle |= (x.second << swizzlei);
					swizzlei += 2;
					last = x.second;
				}
				for (uint32_t a = __it->second.size(); a < 4; a++)
				{
					swizzle |= (last << swizzlei);
					swizzlei += 2;
				}

				toInsert.emplace_back(OPCODE_MOV + (6 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((mask) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((swizzle) << 4) & 0x00000ff0))));
				toInsert.emplace_back(CBReg);
				toInsert.emplace_back(0);
			}
			_it = std::find(rawSep.begin(), rawSep.end(), it->ins_index);
			if (_it != rawSep.end())
			{
				toInsert.emplace_back(OPCODE_MOV + (6 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_W]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				toInsert.emplace_back(CBReg);
				toInsert.emplace_back(1);
			}
			_it = std::find(eye.begin(), eye.end(), it->ins_index);
			if (_it != eye.end())
			{
				//eye = false;
				toInsert.emplace_back(OPCODE_MOVC + (10 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_Z]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000) | ((2 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				toInsert.emplace_back(CBReg);
				toInsert.emplace_back(0);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0xbf800000);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0x3f800000);

			}
			if (toInsert.size() > 0)
			{
				pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
				(*p_extra_tokens) += toInsert.size();
				toInsert.clear();
			}
			break;
		case PatchType::StereoParams:
			if (it->ins_index == prevInsIndex)
				*(pShaderBytecodeOut->begin() + prevInsOffset) += (1 << 24);
			else
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24);
			prevInsIndex = it->ins_index;
			prevInsOffset = (*p_extra_tokens + (it->ins_index));
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x000ff000; // clear type
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000);
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00300000;
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((2 << 20) & 0x00300000);
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000003;
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= (2 & 0x00000003);
			switch (it->operand.selection_mode)
			{
			case OPERAND_4_COMPONENT_SELECTION_MODE::OPERAND_4_COMPONENT_SELECT_1_MODE:
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((it->components.begin()->first << 4) & 0x00000030);
				break;
			case OPERAND_4_COMPONENT_SELECTION_MODE::OPERAND_4_COMPONENT_SWIZZLE_MODE:
				swizzle = 0;
				swizzlei = 0;
				for (auto x : it->swizzle) {
					swizzle |= (x << swizzlei);
					swizzlei += 2;
				}
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000ff0; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((swizzle << 4) & 0x00000ff0);

				break;
			}

			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->operand.extended)) = CBReg;
			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 2 + it->operand.extended)), 0);
			*p_extra_tokens += 1;
			break;
			//case PatchType::Convergence:
			//	if (it->ins_index == prevInsIndex)
			//		*(pShaderBytecodeOut->begin() + prevInsOffset) += (1 << 24);
			//	else
			//		*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24);
			//	prevInsIndex = it->ins_index;
			//	prevInsOffset = (*p_extra_tokens + (it->ins_index));
			//	//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24); 
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x000ff000; // clear type
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00300000;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((2 << 20) & 0x00300000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000003;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= (2 & 0x00000003);

			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030);

			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->operand.extended)) = CBReg;
			//	pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 2 + it->operand.extended)), 0);
			//	*p_extra_tokens += 1;
			//	break;
		case PatchType::RawSeparation:
			if (it->ins_index == prevInsIndex)
				*(pShaderBytecodeOut->begin() + prevInsOffset) += (1 << 24);
			else
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24);
			prevInsIndex = it->ins_index;
			prevInsOffset = (*p_extra_tokens + (it->ins_index));
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24); 
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x000ff000; // clear type
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_TYPE_CONSTANT_BUFFER << 12) & 0x000ff000);
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00300000;
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((2 << 20) & 0x00300000);
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000003;
			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= (2 & 0x00000003);

			switch (it->operand.selection_mode)
			{
			case OPERAND_4_COMPONENT_SELECTION_MODE::OPERAND_4_COMPONENT_SELECT_1_MODE:
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((it->components.begin()->first << 4) & 0x00000030);
				break;
			case OPERAND_4_COMPONENT_SELECTION_MODE::OPERAND_4_COMPONENT_SWIZZLE_MODE:
				swizzle = 0;
				swizzlei = 0;
				for (auto x : it->swizzle) {
					swizzle |= (x << swizzlei);
					swizzlei += 2;
				}
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000ff0; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((swizzle << 4) & 0x00000ff0);

				break;
			}

			*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->operand.extended)) = CBReg;
			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 2 + it->operand.extended)), 1);
			*p_extra_tokens += 1;
			break;
		}
	}
	return true;
}
int maskToComponent(int mask)
{
	return log2(mask);
}
bool _PatchShaderReplacement(ShaderByteCode * pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, vector<uint32_t> *p_to_insert, int per_context_reg, bool containsTexture2DUAV)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	bool stereo_param_decl = false;
	std::vector<Operand1> operands;

	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_raw_sep;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
	std::vector<uint32_t> eye;
	std::vector<uint32_t> rawSep;
	std::vector<patch> to_patch;

	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> ldOffsets;

	uint32_t tempOffset = 0;
	uint32_t tempIndex = 0;

	uint32_t slot;
	uint32_t insExtended = 0;
	bool declarations = false;
	int32_t startPos = -1;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	std::vector<uint32_t> uavRegs;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					tempOffset = (pui32CurrentToken + 1) - pShaderBytecodeOut->data();
					break;
				case OPCODE_DCL_RESOURCE:
					if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == stereo_reg)
					{
						////replace stereo decl
						*pui32CurrentToken = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
						//*(pui32CurrentToken + 1) = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
						//*(pui32CurrentToken + 2) = stereo_reg;
						//*(pui32CurrentToken + 3) = 0x5555;
						stereo_param_decl = true;
					}
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_LD:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands[operands.size() - 1].operand_reg == stereo_reg)
					{
						uint32_t ldOffset = (pui32CurrentToken - pShaderBytecodeOut->data());
						uint32_t reg = operands[0].operand_reg;
						std::vector<uint32_t> dstMaskComponents;
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
							dstMaskComponents.push_back(0);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
							dstMaskComponents.push_back(1);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
							dstMaskComponents.push_back(2);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
							dstMaskComponents.push_back(3);
						std::unordered_map<uint32_t, uint32_t> components;
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							ldOffsets[(std::make_pair(reg, dstMaskComponents[i]))] = ldOffset;
							uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
							switch (srcCmp)
							{
							case 2:
								stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 3:
								stereo_param_temp_regs_raw_sep.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							}
						}
						to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0], components });
						operands.clear();
					}
					else if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && operands[0].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && operands[1].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2], std::unordered_map<uint32_t, uint32_t>() });
					if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				default:
					if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	if (to_patch.size() > 0)
	{
		if (pTempDecl)
		{
			if (!stereo_param_decl)
			{
				*p_extra_tokens = 4;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
			}
		}
		else {
			if (!stereo_param_decl)
			{
				*p_extra_tokens = 6;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = 1;
				tempOffset = decl_index + 5;
			}
			else
			{
				*p_extra_tokens = 2;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = 1;
				tempOffset = decl_index + 1;
			}
		}

	}
	tempOffset += *p_extra_tokens;
	std::vector<uint32_t> toInsert;
	int32_t prevInsIndex = -1;
	int32_t prevInsOffset = -1;
	vector<uint32_t>::iterator _it;
	int32_t diff = 0;

	if (containsTexture2DUAV)
	{
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	toInsert.clear();
	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
		switch (it->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < it->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					default:
						break;
					}
				}
			}
			toInsert.emplace_back(OPCODE_MOV + ((3 + it->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

			/*	toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);*/

			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + it->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();

			diff = 0;
			if (it->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)it->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (it->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) |= (((it->ins_length + diff) << 24) & 0x7f000000);
			}
			*((*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (it->op_index + 1 + *p_extra_tokens)) = tempIndex;

			(*p_extra_tokens) += diff;
			break;
		case PatchType::LD:
			if (it->ins_extended > 0)
			{
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) &= ~0x000007C0; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) |= ((1 << 6) & 0x000007C0);
			}
			_it = std::find(rawSep.begin(), rawSep.end(), it->ins_index);
			if (_it != rawSep.end())
			{
				//rawSep = false;
				//*(pShaderBytecodeOut->data() + tempOffset) += 1;
				toInsert.emplace_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
				toInsert.emplace_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
				toInsert.emplace_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_W]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
				toInsert.emplace_back(1);
				toInsert.emplace_back(0);
				//toInsert.emplace_back(*(it->ins_operands[1].operand + 2 + *p_extra_tokens));
				toInsert.emplace_back(0);
				toInsert.emplace_back(0);
				toInsert.emplace_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				toInsert.emplace_back(stereo_reg);
			}
			_it = std::find(eye.begin(), eye.end(), it->ins_index);
			if (_it != eye.end())
			{
				//eye = false;
				toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_Z]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | (((maskToComponent(it->components[OPERAND_4_COMPONENT_Z])) << 4) & 0x00000030));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0xbf800000);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0x3f800000);
			}
			if (toInsert.size() > 0)
			{
				pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
				(*p_extra_tokens) += toInsert.size();
				toInsert.clear();
			}
			break;
			//case PatchType::Eye:
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->operand.extended)) = *(pShaderBytecodeOut->data() + tempOffset);
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030);
			//	break;
			//case PatchType::RawSeparation:
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->operand.extended)) = *(pShaderBytecodeOut->data() + tempOffset);
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
			//	//*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030);

			//	break;
			//case PatchType::Separation:
			//	if (it->ins_index == prevInsIndex)
			//		*(pShaderBytecodeOut->begin() + prevInsOffset) += (1 << 24);
			//	else
			//		*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24);
			//	prevInsIndex = it->ins_index;
			//	prevInsOffset = (*p_extra_tokens + (it->ins_index));
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x000ff000; // clear type
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00300000;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((2 << 20) & 0x00300000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000003;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= (2 & 0x00000003);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->op_extended)) = stereo_reg;
			//	pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 2 + it->op_extended)), 0);
			//	*p_extra_tokens += 1;
			//	break;11
			//case PatchType::Convergence:
			//	if (it->ins_index == prevInsIndex)
			//		*(pShaderBytecodeOut->begin() + prevInsOffset) += (1 << 24);
			//	else
			//		*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index))) += (1 << 24);
			//	prevInsIndex = it->ins_index;
			//	prevInsOffset = (*p_extra_tokens + (it->ins_index));
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x000ff000; // clear type
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00300000;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((2 << 20) & 0x00300000);
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000003;
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= (2 & 0x00000003);

			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) &= ~0x00000030; // clear selection
			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index))) |= ((OPERAND_4_COMPONENT_X << 4) & 0x00000030);

			//	*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 1 + it->op_extended)) = stereo_reg;
			//	pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index) + 2 + it->op_extended)), 0);
			//	*p_extra_tokens += 1;
			//	break;
		}
	}
	return true;
}
//bool _PatchShaderStereoReg(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, int patch_stereo_reg, int per_context_reg)
//{
//	std::vector<Operand1> operands;
//	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
//	std::vector<uint32_t> eye;
//	std::vector<patch> to_patch;
//
//	uint32_t ldOffset = 0;
//	uint32_t insExtended = 0;
//	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
//	{
//		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
//		uint32_t ui32TokenLength;
//		if (eOpcode == OPCODE_CUSTOMDATA)
//		{
//			//skip past custom data
//			ui32TokenLength = pui32CurrentToken[1];
//		}
//		else {
//			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
//			switch (eOpcode)
//			{
//			case OPCODE_DCL_RESOURCE:
//				if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == patch_stereo_reg)
//				{
//					////replace stereo decl
//					*pui32CurrentToken = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
//					//*(pui32CurrentToken + 1) = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
//					*(pui32CurrentToken + 2) = stereo_reg;
//
//				}
//				break;
//			case OPCODE_LD:
//				ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//				if (operands[operands.size() - 1].operand_reg == patch_stereo_reg)
//				{
//					to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0] });
//					//pLD = &to_patch[to_patch.size() - 1];
//					ldOffset = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//					uint32_t reg = operands[0].operand_reg;
//					std::vector<uint32_t> dstMaskComponents;
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
//						dstMaskComponents.push_back(0);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//						dstMaskComponents.push_back(1);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//						dstMaskComponents.push_back(2);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
//						dstMaskComponents.push_back(3);
//					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
//					{
//						uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
//						if (srcCmp == 2)
//							stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
//					}
//					*(operands[operands.size() - 1].operand + operands[operands.size() - 1].extended + 1) = stereo_reg;
//					operands.clear();
//				}
//				else if (stereo_param_temp_regs_eye.size() > 0) {
//					defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands,  &stereo_param_temp_regs_eye, &eye, ldOffset);
//				}
//				else
//					operands.clear();
//				break;
//			default:
//				ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//				for (uint32_t i = 0; i < operands.size(); i++)
//				{
//					if (operands[i].type == OPERAND_TYPE_RESOURCE && operands[i].operand_reg == patch_stereo_reg)
//						*(operands[i].operand + operands[i].extended + 1) = stereo_reg;
//					/*else if (operands[i].type == OPERAND_TYPE_CONSTANT_BUFFER && operands[i].operand_reg == 2 && operands[i].indexDimsImmediate[0] == 22)
//					{
//
//					}*/
//				}
//				if (stereo_param_temp_regs_eye.size() > 0) {
//					defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//				}
//				else
//					operands.clear();
//				break;
//			}
//		}
//		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
//	}
//
//	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
//	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
//	std::vector<uint32_t> toInsert;
//	vector<uint32_t>::iterator _it;
//	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
//		switch (it->type)
//		{
//		case PatchType::LD:
//			_it = std::find(eye.begin(), eye.end(), it->ins_index);
//			if (_it != eye.end())
//			{
//				//eye = false;
//				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);
//
//				/*toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
//				toInsert.emplace_back(it->operand.operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);*/
//				//toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				//toInsert.emplace_back(0xbf800000);
//			}
//			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
//			*p_extra_tokens += toInsert.size();
//			toInsert.clear();
//			break;
//		}
//	}
//	return true;
//}
//void PatchVertexShaderReplacementDefault(ShaderByteCode *pShaderBytecodeOut, OPCODE_TYPE eOpcode, uint32_t* pui32CurrentToken, uint32_t ui32TokenLength, int *p_positionIndex, uint32_t *pTempDecl, vector<Operand1>* pinsOperands, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pstereo_param_temp_regs_sep, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>*pstereo_param_temp_regs_conv, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>* pstereo_param_temp_regs_eye, std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>* pstereo_param_temp_regs_raw_sep, bool *pEye, bool *pRawSep, std::vector<patch> *pto_patch, bool *pNvidiaStereoTransformDisabled)
//{
//	//if (pstereo_param_temp_regs_sep->size() > 0 || pstereo_param_temp_regs_conv->size() > 0) {
//	//	ParseInstructionOperands(eOpcode, pui32CurrentToken, ui32TokenLength, pstereo_param_temp_regs_sep, pstereo_param_temp_regs_conv, pto_patch, pShaderBytecodeOut, nullptr, pinsOperands, !(*pNvidiaStereoTransformDisabled) ? *p_positionIndex : -1, pTempDecl ? *pTempDecl : 0);
//	//	pinsOperands->clear();
//	//}
//	if (pstereo_param_temp_regs_sep->size() > 0 || pstereo_param_temp_regs_conv->size() > 0 || pstereo_param_temp_regs_eye->size() > 0 || pstereo_param_temp_regs_raw_sep->size() > 0) {
//		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, pinsOperands);
//		defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, pto_patch, pinsOperands, pstereo_param_temp_regs_sep, pstereo_param_temp_regs_conv, pstereo_param_temp_regs_eye, pstereo_param_temp_regs_raw_sep, pEye, pRawSep);
//	}
//	else if (!(*pNvidiaStereoTransformDisabled))
//	{
//		for (uint32_t i = 1; i < ui32TokenLength; ++i)
//		{
//			OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//			if (type == OPERAND_TYPE_OUTPUT)
//			{
//				int regIndex = *(pui32CurrentToken + i + 1);
//				if (regIndex == *p_positionIndex)
//				{
//					LogDebug("Direct Mode Patching - rewrite reg \n");
//					(*(pui32CurrentToken + i)) &= ~0x000ff000; // clear register type
//					(*(pui32CurrentToken + i)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//					if (pTempDecl)
//						(*(pui32CurrentToken + i + 1)) = *pTempDecl;
//					else
//						(*(pui32CurrentToken + i + 1)) = 0;
//				}
//			}
//		}
//	}
//}
static void defaultRasterizerReplacementOpCode(bool _stereoTransform, const OPCODE_TYPE eOpcode, uint32_t * pui32CurrentToken, uint32_t ui32TokenLength, uint32_t * pInsExtended, std::vector<Operand1> *pOperands, int32_t positionIndex, uint32_t * pTempDecl, ShaderByteCode * pShaderBytecodeOut,
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pStereo_param_temp_regs_raw_sep,
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> *pStereo_param_temp_regs_eye,
	std::vector<uint32_t> *pEye,
	std::vector<uint32_t> *pRawSep,
	std::vector<patch> *pTo_patch,
	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash>*pLdOffset)
{
	if (_stereoTransform)
	{
		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, pInsExtended, pOperands);
		if (pOperands->size() > 0)
		{
			for (uint32_t i = 0; i < pOperands->size(); i++)
			{
				if ((*pOperands)[i].type == OPERAND_TYPE_OUTPUT)
				{
					int regIndex = (*pOperands)[i].operand_reg;
					if (regIndex == positionIndex)
					{
						LogDebug("Direct Mode Patching - rewrite reg \n");
						(*((*pOperands)[i].operand)) &= ~0x000ff000; // clear register type
						(*((*pOperands)[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
						if (pTempDecl)
							(*((*pOperands)[i].operand + (*pOperands)[i].extended + 1)) = *pTempDecl;
						else
							(*((*pOperands)[i].operand + (*pOperands)[i].extended + 1)) = 0;

					}
				}
			}
			if (pStereo_param_temp_regs_eye->size() > 0 || pStereo_param_temp_regs_raw_sep->size() > 0)
				defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, *pInsExtended, pTo_patch, pOperands, pStereo_param_temp_regs_eye, pStereo_param_temp_regs_raw_sep, pEye, pRawSep, pLdOffset);
			else
				pOperands->clear();
		}
	}
	else {
		if (pStereo_param_temp_regs_eye->size() > 0 || pStereo_param_temp_regs_raw_sep->size() > 0) {
			ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, pInsExtended, pOperands);
			defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, *pInsExtended, pTo_patch, pOperands, pStereo_param_temp_regs_eye, pStereo_param_temp_regs_raw_sep, pEye, pRawSep, pLdOffset);
		}
	}
}
bool _PatchRasterizerShaderReplacement(ShaderByteCode * pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int32_t * p_extra_tokens, int RTArrayReg, int per_context_reg, bool stereoTransform, int CBNumber, bool containsTexture2DUAV, int vPosReg, bool raster_transform_every_ret)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	bool stereo_param_decl = false;
	std::vector<Operand1> operands;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_raw_sep;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
	std::vector<uint32_t> eye;
	std::vector<uint32_t> rawSep;
	std::vector<patch> to_patch;

	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> ldOffsets;

	uint32_t slot;
	//uint32_t tempOffset = 0;
	uint32_t insExtended = 0;

	int32_t startPos = -1;
	int32_t tempIndex = 0;
	//int32_t positionIndex = -1;
	bool _stereoTransform = stereoTransform;
	bool declarations = false;

	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	std::vector<uint32_t> uavRegs;
	uint32_t ret = 0;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					//tempOffset = (pui32CurrentToken + 1) - pShaderBytecodeOut->data();
					break;
					//case OPCODE_DCL_OUTPUT_SIV:
					//	if (DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
					//	{
					//		positionIndex = *(pui32CurrentToken + 2);
					//		LogDebug("Direct Mode Patching - reg %i \n", positionIndex);
					//	}
					//	break;
					//case OPCODE_DCL_OUTPUT:
					//	if (positionIndex < 0 && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
					//	{
					//		positionIndex = *(pui32CurrentToken + 2);
					//		LogDebug("Direct Mode Patching - reg %i \n", positionIndex);
					//	}
					//	break;
				case OPCODE_DCL_RESOURCE:
					if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == stereo_reg)
					{
						////replace stereo decl
						*pui32CurrentToken = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
						//*(pui32CurrentToken + 1) = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);
						//*(pui32CurrentToken + 2) = stereo_reg;
						//*(pui32CurrentToken + 3) = 0x5555;
						stereo_param_decl = true;
					}
					break;
				case OPCODE_DCL_CONSTANT_BUFFER:
					if (*(pui32CurrentToken + 2) == CBNumber)
						_stereoTransform = false;
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_LD:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (_stereoTransform)
					{
						for (uint32_t i = 0; i < operands.size(); i++)
						{
							if (operands[i].type == OPERAND_TYPE_OUTPUT)
							{
								int regIndex = operands[i].operand_reg;
								if (regIndex == vPosReg)
								{
									LogDebug("Direct Mode Patching - rewrite reg \n");
									(*(operands[i].operand)) &= ~0x000ff000; // clear register type
									(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
									if (pTempDecl)
										(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
									else
										(*(operands[i].operand + operands[i].extended + 1)) = 0;

								}
							}
						}
					}
					if (operands[operands.size() - 1].operand_reg == stereo_reg)
					{
						uint32_t ldOffset = (pui32CurrentToken - pShaderBytecodeOut->data());
						uint32_t reg = operands[0].operand_reg;
						std::vector<uint32_t> dstMaskComponents;
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
							dstMaskComponents.push_back(0);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
							dstMaskComponents.push_back(1);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
							dstMaskComponents.push_back(2);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
							dstMaskComponents.push_back(3);
						std::unordered_map<uint32_t, uint32_t> components;
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							ldOffsets[(std::make_pair(reg, dstMaskComponents[i]))] = ldOffset;
							uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
							switch (srcCmp)
							{
							case 2:
								stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 3:
								stereo_param_temp_regs_raw_sep.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							}
						}
						to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0], components });
						operands.clear();
					}
					else if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();
					break;
				case OPCODE_RETC:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					to_patch.push_back(patch{ PatchType::Retc, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					break;
				case OPCODE_RET:
					ret++;
					to_patch.push_back(patch{ PatchType::Ret, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, std::vector<Operand1>(), (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), Operand1(), std::unordered_map<uint32_t, uint32_t>() });
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultRasterizerReplacementOpCode(_stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultRasterizerReplacementOpCode(_stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultRasterizerReplacementOpCode(_stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				default:
					defaultRasterizerReplacementOpCode(_stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					//if (_stereoTransform)
					//{
					//	ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					//	if (operands.size() > 0)
					//	{
					//		for (uint32_t i = 0; i < operands.size(); i++)
					//		{
					//			if (operands[i].type == OPERAND_TYPE_OUTPUT)
					//			{
					//				int regIndex = operands[i].operand_reg;
					//				if (regIndex == positionIndex)
					//				{
					//					LogDebug("Direct Mode Patching - rewrite reg \n");
					//					(*(operands[i].operand)) &= ~0x000ff000; // clear register type
					//					(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
					//					if (pTempDecl)
					//						(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
					//					else
					//						(*(operands[i].operand + operands[i].extended + 1)) = 0;

					//				}
					//			}
					//		}
					//		if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0)
					//			defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, ldOffset);
					//		else
					//			operands.clear();
					//	}
					//}
					//else {
					//	if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
					//		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					//		defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, ldOffset);
					//	}
					//}

					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
	int32_t extraTemps = 0;
	if (vPosReg >= 0 && _stereoTransform)
		extraTemps += 3;
	else if (RTArrayReg >= 0)
		extraTemps += 1;
	if (containsTexture2DUAV)
		extraTemps += 1;

	if (to_patch.size() > 0 || RTArrayReg >= 0)
	{
		if (!stereo_param_decl)
		{
			if (pTempDecl)
			{
				*pTempDecl += extraTemps;
				if (RTArrayReg >= 0)
					*p_extra_tokens = 8;
				else
					*p_extra_tokens = 4;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
				if (RTArrayReg >= 0)
				{
					LogDebug("Direct Mode Patching, RTArrayReg \n");
					(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
					(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
					(*pShaderBytecodeOut)[decl_index + 6] = RTArrayReg;
					(*pShaderBytecodeOut)[decl_index + 7] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				}
			}
			else {
				if (RTArrayReg >= 0)
					*p_extra_tokens = 10;
				else
					*p_extra_tokens = 6;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereo_reg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = extraTemps;
				//tempOffset = decl_index + 5;
				if (RTArrayReg >= 0)
				{
					LogDebug("Direct Mode Patching, RTArrayReg \n");
					(*pShaderBytecodeOut)[decl_index + 6] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
					(*pShaderBytecodeOut)[decl_index + 7] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
					(*pShaderBytecodeOut)[decl_index + 8] = RTArrayReg;
					(*pShaderBytecodeOut)[decl_index + 9] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				}
			}
		}
		else if (RTArrayReg >= 0)
		{
			if (pTempDecl)
			{
				*pTempDecl += extraTemps;
				*p_extra_tokens = 4;
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
				(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
			else {
				*p_extra_tokens = 6;
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
				(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = extraTemps;
				//tempOffset = decl_index + 5;
			}

		}
	}
	//tempOffset += *p_extra_tokens;

	std::vector<uint32_t> toInsert;
	if ((_stereoTransform && vPosReg >= 0))
	{
		ToInsertStart(&toInsert, RTArrayReg, tempIndex + 1, stereo_reg);
		if (containsTexture2DUAV)
		{

			toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsert.emplace_back(0);
		}
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	else if (RTArrayReg >= 0)
	{
		ToInsertStart(&toInsert, RTArrayReg, tempIndex, stereo_reg);
		if (containsTexture2DUAV)
		{

			toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsert.emplace_back(0);
		}
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	else if (containsTexture2DUAV)
	{

		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex + 3);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	toInsert.clear();
	int32_t prevInsIndex = -1;
	int32_t prevInsOffset = -1;
	vector<uint32_t>::iterator _it;
	std::vector<uint32_t> transform;
	ToInsertTransformRet(&transform, nullptr, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg);
	int32_t diff = 0;
	uint32_t _ret = 0;
	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
		switch (it->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < it->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					default:
						break;
					}
				}
			}
			toInsert.emplace_back(OPCODE_MOV + ((3 + it->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

			//toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			//toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			//toInsert.emplace_back(tempIndex + 3);
			//toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			//toInsert.emplace_back(0);

			*pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + it->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();

			diff = 0;
			if (it->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)it->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (it->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) |= (((it->ins_length + diff) << 24) & 0x7f000000);

			}
			*((*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (it->op_index + 1 + *p_extra_tokens)) = tempIndex + 3;

			(*p_extra_tokens) += diff;
			break;
		case PatchType::Ret:
			_ret++;
			if (_stereoTransform && vPosReg >= 0) {
				if (raster_transform_every_ret || _ret == ret)
					InsertBytes(pShaderBytecodeOut, p_extra_tokens, it->ins_index, &transform);
				else
				{
					toInsert.clear();
					toInsert.push_back(OPCODE_MOV + (5 << 24));
					toInsert.push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					toInsert.push_back(vPosReg);
					toInsert.push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
					toInsert.push_back(tempIndex);
					InsertBytes(pShaderBytecodeOut, p_extra_tokens, it->ins_index, &toInsert);
				}
			}
			break;
		case PatchType::Retc:
			if (_stereoTransform && vPosReg >= 0)
			{
				if (raster_transform_every_ret)
					ToInsertTransformRetc(&toInsert, nullptr, tempIndex, vPosReg, stereo_reg, RTArrayReg, per_context_reg, it->operand.operand_reg, it->operand.componet_sel);
				else {
					toInsert.push_back(OPCODE_MOV + (5 << 24));
					toInsert.push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
					toInsert.push_back(vPosReg);
					toInsert.push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
					toInsert.push_back(tempIndex);
				}
				InsertBytes(pShaderBytecodeOut, p_extra_tokens, it->ins_index, &toInsert);
				toInsert.clear();
			}
			break;
		case PatchType::LD:
			if (it->ins_extended > 0)
			{
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) &= ~0x000007C0; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) |= ((1 << 6) & 0x000007C0);
			}
			_it = std::find(rawSep.begin(), rawSep.end(), it->ins_index);
			if (_it != rawSep.end())
			{
				toInsert.emplace_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
				toInsert.emplace_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
				toInsert.emplace_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_W]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
				toInsert.emplace_back(1);
				toInsert.emplace_back(0);
				//toInsert.emplace_back(*(it->ins_operands[1].operand + 2 + *p_extra_tokens));
				toInsert.emplace_back(0);
				toInsert.emplace_back(0);
				toInsert.emplace_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				toInsert.emplace_back(stereo_reg);
			}
			_it = std::find(eye.begin(), eye.end(), it->ins_index);
			if (_it != eye.end())
			{
				toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_Z]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | (((maskToComponent(it->components[OPERAND_4_COMPONENT_Z])) << 4) & 0x00000030));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0xbf800000);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0x3f800000);
			}
			if (toInsert.size() > 0)
			{
				pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
				(*p_extra_tokens) += toInsert.size();
				toInsert.clear();
			}
			break;
		}
	}
	return true;
}
//bool _PatchRasterizerShaderStereoReg(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t* p_extra_tokens, int64_t* p_retPos, int* p_tempIndex, int* p_positionIndex, int RTArrayReg, bool* pNvidiaStereoTransformDisabled, int patch_stereo_reg, int per_context_reg){
//	uint32_t* pTempDecl = nullptr;
//	std::vector<Operand1> operands;
//
//	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
//	std::vector<uint32_t> eye;
//	std::vector<patch> to_patch;
//
//	uint32_t ldOffset = 0;
//	uint32_t insExtended = 0;
//	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
//	{
//		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
//		uint32_t ui32TokenLength;
//		if (eOpcode == OPCODE_CUSTOMDATA)
//		{
//			//skip past custom data
//			ui32TokenLength = pui32CurrentToken[1];
//		}
//		else {
//			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
//			switch (eOpcode)
//			{
//			case OPCODE_DCL_TEMPS:
//				pTempDecl = (pui32CurrentToken + 1);
//				*p_tempIndex = *pTempDecl;
//				break;
//			case OPCODE_DCL_OUTPUT_SIV:
//				if (DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
//				{
//					*p_positionIndex = *(pui32CurrentToken + 2);
//					LogDebug("Direct Mode Patching - reg %i \n", *p_positionIndex);
//				}
//				break;
//			case OPCODE_DCL_OUTPUT:
//				if (*p_positionIndex < 0 && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
//				{
//					*p_positionIndex = *(pui32CurrentToken + 2);
//					LogDebug("Direct Mode Patching - reg %i \n", *p_positionIndex);
//				}
//				break;
//			case OPCODE_DCL_RESOURCE:
//				if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == patch_stereo_reg)
//				{
//					////replace stereo decl
//					*(pui32CurrentToken + 2) = stereo_reg;
//				}
//				break;
//			case OPCODE_DCL_CONSTANT_BUFFER:
//				if (*(pui32CurrentToken + 2) == 12)
//				{
//					//if (eye_agnostic_reg == 12)
//					//	*(pui32CurrentToken + 3) = 1;
//					//else if (per_eye_reg == 12)
//					//{
//					//	*(pui32CurrentToken + 2) = eye_agnostic_reg;
//					//	*(pui32CurrentToken + 3) = 1;
//					//}
//					*pNvidiaStereoTransformDisabled = true;
//				}
//				break;
//			case OPCODE_LD:
//				ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//				if (!(*pNvidiaStereoTransformDisabled))
//				{
//					for (uint32_t i = 0; i < operands.size(); i++)
//					{
//						if (operands[i].type == OPERAND_TYPE_OUTPUT)
//						{
//							int regIndex = operands[i].operand_reg;// *(pui32CurrentToken + i + 1);
//							if (regIndex == *p_positionIndex)
//							{
//								LogDebug("Direct Mode Patching - rewrite reg \n");
//								(*(operands[i].operand)) &= ~0x000ff000; // clear register type
//								(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//								if (pTempDecl)
//									(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
//								else
//									(*(operands[i].operand + operands[i].extended + 1)) = 0;
//
//							}
//						}
//					}
//				}
//				if (operands[operands.size() - 1].operand_reg == patch_stereo_reg)
//				{
//					to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0] });
//					//pLD = &to_patch[to_patch.size() - 1];
//					ldOffset = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//					uint32_t reg = operands[0].operand_reg;
//					std::vector<uint32_t> dstMaskComponents;
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
//						dstMaskComponents.push_back(0);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//						dstMaskComponents.push_back(1);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//						dstMaskComponents.push_back(2);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
//						dstMaskComponents.push_back(3);
//					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
//					{
//						uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
//						if (srcCmp == 2)
//							stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
//					}
//					*(operands[operands.size() - 1].operand + operands[operands.size() - 1].extended + 1) = stereo_reg;
//					operands.clear();
//				}
//				else if (stereo_param_temp_regs_eye.size() > 0) {
//					defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//				}
//				else
//					operands.clear();
//
//				break;
//			case OPCODE_RET:
//				*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//				break;
//			default:
//				if (!(*pNvidiaStereoTransformDisabled))
//				{
//					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//					if (operands.size() > 0)
//					{
//						for (uint32_t i = 0; i < operands.size(); i++)
//						{
//							if (operands[i].type == OPERAND_TYPE_OUTPUT)
//							{
//								int regIndex = operands[i].operand_reg;// *(pui32CurrentToken + i + 1);
//								if (regIndex == *p_positionIndex)
//								{
//									LogDebug("Direct Mode Patching - rewrite reg \n");
//									(*(operands[i].operand)) &= ~0x000ff000; // clear register type
//									(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//									if (pTempDecl)
//										(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
//									else
//										(*(operands[i].operand + operands[i].extended + 1)) = 0;
//
//								}
//							}
//						}
//						for (uint32_t i = 0; i < operands.size(); i++)
//						{
//							if (operands[i].type == OPERAND_TYPE_RESOURCE && operands[i].operand_reg == patch_stereo_reg)
//								*(operands[i].operand + operands[i].extended + 1) = stereo_reg;
//						}
//						if (stereo_param_temp_regs_eye.size() > 0) {
//							defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//						}
//						else
//							operands.clear();
//					}
//				}
//				else {
//					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//					for (uint32_t i = 0; i < operands.size(); i++)
//					{
//						if (operands[i].type == OPERAND_TYPE_RESOURCE && operands[i].operand_reg == patch_stereo_reg)
//							*(operands[i].operand + operands[i].extended + 1) = stereo_reg;
//					}
//					if (stereo_param_temp_regs_eye.size() > 0) {
//						defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//					}
//					else
//						operands.clear();
//				}
//
//				break;
//			}
//		}
//		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
//	}
//
//	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
//	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
//
//	if (*p_retPos < 0)
//	{
//		LogDebug("Direct Mode Patching - Could not find vertex return position \n");
//		return false;
//	}
//	
//	if (pTempDecl)
//	{
//		(*pTempDecl) += (1 + (!(*pNvidiaStereoTransformDisabled) * 2));
//		if (RTArrayReg >= 0)
//		{
//			*p_extra_tokens = 4;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//		}
//	}
//	else {
//		if (RTArrayReg >= 0)
//		{
//			*p_extra_tokens = 6;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//			(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
//			(*pShaderBytecodeOut)[decl_index + 5] = (1 + !(*pNvidiaStereoTransformDisabled));
//		}
//		else
//		{
//			*p_extra_tokens = 2;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_TEMPS + (2 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (1 + !(*pNvidiaStereoTransformDisabled));
//		}
//	}
//
//	std::vector<uint32_t> toInsert;
//	vector<uint32_t>::iterator _it;
//	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
//		switch (it->type)
//		{
//		case PatchType::LD:
//			_it = std::find(eye.begin(), eye.end(), it->ins_index);
//			if (_it != eye.end())
//			{
//				//eye = false;
//				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);
//				/*toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
//				toInsert.emplace_back(it->operand.operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0xbf800000);*/
//			}
//			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
//			*p_extra_tokens += toInsert.size();
//			toInsert.clear();
//			break;
//		}
//	}
//	return true;
//}
//bool _PatchGSStereoReg(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t* p_extra_tokens, std::vector<uint32_t>* pEmitPos, int* p_tempIndex, int* p_positionIndex, int RTArrayReg, bool* pNvidiaStereoTransformDisabled, int patch_stereo_reg, int per_context_reg) {
//	uint32_t* pTempDecl = nullptr;
//	std::vector<Operand1> operands;
//
//	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
//	std::vector<uint32_t> eye;
//	std::vector<patch> to_patch;
//
//	uint32_t ldOffset = 0;
//	uint32_t insExtended = 0;
//	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
//	{
//		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
//		uint32_t ui32TokenLength;
//		if (eOpcode == OPCODE_CUSTOMDATA)
//		{
//			//skip past custom data
//			ui32TokenLength = pui32CurrentToken[1];
//		}
//		else {
//			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
//			switch (eOpcode)
//			{
//			case OPCODE_DCL_TEMPS:
//				pTempDecl = (pui32CurrentToken + 1);
//				*p_tempIndex = *pTempDecl;
//				break;
//			case OPCODE_DCL_OUTPUT_SIV:
//				if (DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
//				{
//					*p_positionIndex = *(pui32CurrentToken + 2);
//					LogDebug("Direct Mode Patching - reg %i \n", *p_positionIndex);
//				}
//				break;
//			case OPCODE_DCL_OUTPUT:
//				if (*p_positionIndex < 0 && DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
//				{
//					*p_positionIndex = *(pui32CurrentToken + 2);
//					LogDebug("Direct Mode Patching - reg %i \n", *p_positionIndex);
//				}
//				break;
//			case OPCODE_DCL_RESOURCE:
//				if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == patch_stereo_reg)
//				{
//					////replace stereo decl
//					*(pui32CurrentToken + 2) = stereo_reg;
//				}
//				break;
//			case OPCODE_DCL_CONSTANT_BUFFER:
//				if (*(pui32CurrentToken + 2) == 12)
//				{
//					//if (eye_agnostic_reg == 12)
//					//	*(pui32CurrentToken + 3) = 1;
//					//else if (per_eye_reg == 12)
//					//{
//					//	*(pui32CurrentToken + 2) = eye_agnostic_reg;
//					//	*(pui32CurrentToken + 3) = 1;
//					//}
//					*pNvidiaStereoTransformDisabled = true;
//				}
//				break;
//			case OPCODE_LD:
//				ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//				if (!(*pNvidiaStereoTransformDisabled))
//				{
//					for (uint32_t i = 0; i < operands.size(); i++)
//					{
//						if (operands[i].type == OPERAND_TYPE_OUTPUT)
//						{
//							int regIndex = operands[i].operand_reg;// *(pui32CurrentToken + i + 1);
//							if (regIndex == *p_positionIndex)
//							{
//								LogDebug("Direct Mode Patching - rewrite reg \n");
//								(*(operands[i].operand)) &= ~0x000ff000; // clear register type
//								(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//								if (pTempDecl)
//									(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
//								else
//									(*(operands[i].operand + operands[i].extended + 1)) = 0;
//
//							}
//						}
//					}
//				}
//				if (operands[operands.size() - 1].operand_reg == patch_stereo_reg)
//				{
//					to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0] });
//					//pLD = &to_patch[to_patch.size() - 1];
//					ldOffset = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//					uint32_t reg = operands[0].operand_reg;
//					std::vector<uint32_t> dstMaskComponents;
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
//						dstMaskComponents.push_back(0);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
//						dstMaskComponents.push_back(1);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
//						dstMaskComponents.push_back(2);
//					if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
//						dstMaskComponents.push_back(3);
//					for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
//					{
//						uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
//						if (srcCmp == 2)
//							stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
//					}
//					*(operands[operands.size() - 1].operand + operands[operands.size() - 1].extended + 1) = stereo_reg;
//					operands.clear();
//				}
//				else if (stereo_param_temp_regs_eye.size() > 0) {
//					defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//				}
//				else
//					operands.clear();
//
//				break;
//			/*case OPCODE_RET:
//				*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//				break;*/
//			case OPCODE_EMIT:
//			case OPCODE_EMIT_STREAM:
//			case OPCODE_EMITTHENCUT:
//			case OPCODE_EMITTHENCUT_STREAM:
//				pEmitPos->emplace_back(pui32CurrentToken - (*pShaderBytecodeOut).data());
//				break;
//			default:
//				if (!(*pNvidiaStereoTransformDisabled))
//				{
//					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
//					if (operands.size() > 0)
//					{
//						for (uint32_t i = 0; i < operands.size(); i++)
//						{
//							if (operands[i].type == OPERAND_TYPE_OUTPUT)
//							{
//								int regIndex = operands[i].operand_reg;// *(pui32CurrentToken + i + 1);
//								if (regIndex == *p_positionIndex)
//								{
//									LogDebug("Direct Mode Patching - rewrite reg \n");
//									(*(operands[i].operand)) &= ~0x000ff000; // clear register type
//									(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
//									if (pTempDecl)
//										(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
//									else
//										(*(operands[i].operand + operands[i].extended + 1)) = 0;
//
//								}
//							}
//						}
//						for (uint32_t i = 0; i < operands.size(); i++)
//						{
//							if (operands[i].type == OPERAND_TYPE_RESOURCE && operands[i].operand_reg == patch_stereo_reg)
//								*(operands[i].operand + operands[i].extended + 1) = stereo_reg;
//						}
//						if (stereo_param_temp_regs_eye.size() > 0) {
//							defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//						}else
//							operands.clear();
//					}
//				}
//				else {
//					for (uint32_t i = 0; i < operands.size(); i++)
//					{
//						if (operands[i].type == OPERAND_TYPE_RESOURCE && operands[i].operand_reg == patch_stereo_reg)
//							*(operands[i].operand + operands[i].extended + 1) = stereo_reg;
//					}
//					if (stereo_param_temp_regs_eye.size() > 0) {
//						defaultPatchingStereoReg(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &eye, ldOffset);
//					}
//					else
//						operands.clear();
//				}
//
//				break;
//			}
//		}
//		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
//	}
//
//	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
//	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
//
//	if (pEmitPos->size() == 0)
//	{
//		LogDebug("Direct Mode Patching - Could not find emit position \n");
//		return false;
//	}
//	/*if (RTArrayReg >= 0)
//	{
//		if (pTempDecl)
//		{
//			*p_extra_tokens = 4;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//		}
//		else {
//			*p_extra_tokens = 6;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//			(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
//			(*pShaderBytecodeOut)[decl_index + 5] = 1;
//		}
//	}*/
//	if (pTempDecl)
//	{
//		(*pTempDecl) += (1 + (!(*pNvidiaStereoTransformDisabled) * 2));
//		if (RTArrayReg >= 0)
//		{
//			*p_extra_tokens = 4;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//		}
//	}
//	else {
//		if (RTArrayReg >= 0)
//		{
//			*p_extra_tokens = 6;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
//			(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
//			(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
//			(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
//			(*pShaderBytecodeOut)[decl_index + 5] = (1 + !(*pNvidiaStereoTransformDisabled));
//		}
//		else
//		{
//			*p_extra_tokens = 2;
//			LogDebug("Direct Mode Patching, RTArrayReg \n");
//			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//			(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_TEMPS + (2 << 24);
//			(*pShaderBytecodeOut)[decl_index + 1] = (1 + !(*pNvidiaStereoTransformDisabled));
//		}
//	}
//	std::vector<uint32_t> toInsert;
//	std::vector<uint32_t>::iterator _it;
//	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
//		switch (it->type)
//		{
//		case PatchType::LD:
//			_it = std::find(eye.begin(), eye.end(), it->ins_index);
//			if (_it != eye.end())
//			{
//				//eye = false;
//				/*toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
//				toInsert.emplace_back(it->operand.operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0xbf800000);*/
//				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
//				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
//				toInsert.emplace_back(it->ins_operands[0].operand_reg);
//				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
//				toInsert.emplace_back(0x3f800000);
//			}
//			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
//			*p_extra_tokens += toInsert.size();
//			toInsert.clear();
//			break;
//		}
//	}
//	return true;
//}
//bool _PatchRasterizerShaderReplacement(ShaderByteCode *pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t *p_extra_tokens, int64_t *p_retPos, int RTArrayReg, int stereoReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	vector<Operand> insOperands;
//	uint32_t slot;
//	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
//	{
//		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
//		uint32_t ui32TokenLength;
//		if (eOpcode == OPCODE_CUSTOMDATA)
//		{
//			//skip past custom data
//			ui32TokenLength = pui32CurrentToken[1];
//		}
//		else {
//			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
//			switch (eOpcode)
//			{
//				/*case OPCODE_DCL_OUTPUT_SIV:
//				case OPCODE_DCL_OUTPUT:
//				case OPCODE_DCL_OUTPUT_SGV:
//					if (pShaderBytecodeOutAutoScissor)
//						*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					break;*/
//					//case OPCODE_DP4:
//					//	if (pMatrices && pMatrices->size() > 0) {
//					//		ParseInstructionOperands(eOpcode, pui32CurrentToken, ui32TokenLength, nullptr, nullptr, nullptr, pShaderBytecodeOut, nullptr, &insOperands, -1, 0);
//					//		ParseMatricesDP4(&insOperands, pMatrices);
//					//		insOperands.clear();
//					//	}
//					//	/*else if (pShaderBytecodeOutAutoScissor)
//					//	{
//					//		for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					//		{
//					//			OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//					//			if (type == OPERAND_TYPE_OUTPUT)
//					//				*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					//		}
//					//	}*/
//					//	break;
//					//case OPCODE_MAD:
//					//	//possible matrix
//					//	if (pMatrices && pMatrices->size() > 0) {
//					//		ParseInstructionOperands(eOpcode, pui32CurrentToken, ui32TokenLength, nullptr, nullptr, nullptr, pShaderBytecodeOut, nullptr, &insOperands, -1, 0);
//					//		ParseMatricesMAD(&insOperands, pMatrices);
//					//		insOperands.clear();
//					//	}
//					//	/*else if (pShaderBytecodeOutAutoScissor)
//					//	{
//					//		for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					//		{
//					//			OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//					//			if (type == OPERAND_TYPE_OUTPUT)
//					//				*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					//		}
//					//	}*/
//					//	break;
//			case OPCODE_RET:
//				*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//				break;
//				/*case OPCODE_LD_STRUCTURED:
//				case OPCODE_LD_RAW:
//				case OPCODE_LD_UAV_TYPED:
//					if (pUAVsRead)
//					{
//						slot = *(pui32CurrentToken + (ui32TokenLength - 1));
//						if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) != pUAVsRead->end())
//							pUAVsRead->emplace_back(slot);
//					}
//					break;
//				case OPCODE_STORE_STRUCTURED:
//				case OPCODE_STORE_RAW:
//				case OPCODE_STORE_UAV_TYPED:
//					if (pUAVsWrite)
//					{
//						slot = *(pui32CurrentToken + (ui32TokenLength - 1));
//						if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) != pUAVsWrite->end())
//							pUAVsWrite->emplace_back(slot);
//					}
//					break;*/
//			default:
//				/*if (pShaderBytecodeOutAutoScissor)
//				{
//					for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					{
//						OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//						if (type == OPERAND_TYPE_OUTPUT)
//							*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					}
//				}*/
//				break;
//			}
//			if (*p_retPos >= 0)
//				break;
//		}
//		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
//	}
//
//	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
//	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
//
//	if (*p_retPos < 0)
//	{
//		LogDebug("Direct Mode Patching - Could not find vertex return position \n");
//		return false;
//	}
//
//	*p_extra_tokens = 4;
//	pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//	(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
//	(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
//	(*pShaderBytecodeOut)[decl_index + 2] = stereoReg;
//	(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
//	//if (pShaderBytecodeOutAutoScissor)
//	//{
//	//	pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens, 0);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((11 << 11) & 0x0000f800)) + (4 << 24);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = 13;
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 1;
//	//}
//	return true;
//}
//bool _PatchRasterizerShaderReplacement(ShaderByteCode *pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t *p_extra_tokens, int64_t *p_retPos, int RTArrayReg, int stereoReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	vector<Operand> insOperands;
//	uint32_t slot;
//	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
//	{
//		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
//		uint32_t ui32TokenLength;
//		if (eOpcode == OPCODE_CUSTOMDATA)
//		{
//			//skip past custom data
//			ui32TokenLength = pui32CurrentToken[1];
//		}
//		else {
//			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
//			switch (eOpcode)
//			{
//				/*case OPCODE_DCL_OUTPUT_SIV:
//				case OPCODE_DCL_OUTPUT:
//				case OPCODE_DCL_OUTPUT_SGV:
//					if (pShaderBytecodeOutAutoScissor)
//						*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					break;*/
//					//case OPCODE_DP4:
//					//	if (pMatrices && pMatrices->size() > 0) {
//					//		ParseInstructionOperands(eOpcode, pui32CurrentToken, ui32TokenLength, nullptr, nullptr, nullptr, pShaderBytecodeOut, nullptr, &insOperands, -1, 0);
//					//		ParseMatricesDP4(&insOperands, pMatrices);
//					//		insOperands.clear();
//					//	}
//					//	/*else if (pShaderBytecodeOutAutoScissor)
//					//	{
//					//		for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					//		{
//					//			OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//					//			if (type == OPERAND_TYPE_OUTPUT)
//					//				*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					//		}
//					//	}*/
//					//	break;
//					//case OPCODE_MAD:
//					//	//possible matrix
//					//	if (pMatrices && pMatrices->size() > 0) {
//					//		ParseInstructionOperands(eOpcode, pui32CurrentToken, ui32TokenLength, nullptr, nullptr, nullptr, pShaderBytecodeOut, nullptr, &insOperands, -1, 0);
//					//		ParseMatricesMAD(&insOperands, pMatrices);
//					//		insOperands.clear();
//					//	}
//					//	/*else if (pShaderBytecodeOutAutoScissor)
//					//	{
//					//		for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					//		{
//					//			OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//					//			if (type == OPERAND_TYPE_OUTPUT)
//					//				*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					//		}
//					//	}*/
//					//	break;
//			case OPCODE_RET:
//				*p_retPos = (pui32CurrentToken - (*pShaderBytecodeOut).data());
//				break;
//				/*case OPCODE_LD_STRUCTURED:
//				case OPCODE_LD_RAW:
//				case OPCODE_LD_UAV_TYPED:
//					if (pUAVsRead)
//					{
//						slot = *(pui32CurrentToken + (ui32TokenLength - 1));
//						if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) != pUAVsRead->end())
//							pUAVsRead->emplace_back(slot);
//					}
//					break;
//				case OPCODE_STORE_STRUCTURED:
//				case OPCODE_STORE_RAW:
//				case OPCODE_STORE_UAV_TYPED:
//					if (pUAVsWrite)
//					{
//						slot = *(pui32CurrentToken + (ui32TokenLength - 1));
//						if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) != pUAVsWrite->end())
//							pUAVsWrite->emplace_back(slot);
//					}
//					break;*/
//			default:
//				/*if (pShaderBytecodeOutAutoScissor)
//				{
//					for (uint32_t i = 1; i < ui32TokenLength; ++i)
//					{
//						OPERAND_TYPE type = DecodeOperandType(*(pui32CurrentToken + i));
//						if (type == OPERAND_TYPE_OUTPUT)
//							*(pShaderBytecodeOutAutoScissor->data() + (pui32CurrentToken - (*pShaderBytecodeOut).data()) + 2) += 2;
//					}
//				}*/
//				break;
//			}
//			if (*p_retPos >= 0)
//				break;
//		}
//		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
//	}
//
//	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
//	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);
//
//	if (*p_retPos < 0)
//	{
//		LogDebug("Direct Mode Patching - Could not find vertex return position \n");
//		return false;
//	}
//
//	*p_extra_tokens = 4;
//	pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
//	(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
//	(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
//	(*pShaderBytecodeOut)[decl_index + 2] = stereoReg;
//	(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
//	//if (pShaderBytecodeOutAutoScissor)
//	//{
//	//	pShaderBytecodeOutAutoScissor->insert(pShaderBytecodeOutAutoScissor->begin() + decl_index, *p_extra_tokens, 0);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((11 << 11) & 0x0000f800)) + (4 << 24);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 2] = 13;
//	//	(*pShaderBytecodeOutAutoScissor)[decl_index + 3] = 1;
//	//}
//	return true;
//}
static void defaultGeometryReplacementOpCode(UINT * pInsSinceLastEmit, bool _stereoTransform, const OPCODE_TYPE eOpcode, uint32_t * pui32CurrentToken, uint32_t ui32TokenLength, uint32_t * pInsExtended, std::vector<Operand1>*pOperands, int32_t positionIndex, uint32_t * pTempDecl, ShaderByteCode * pShaderBytecodeOut,
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>*pStereo_param_temp_regs_raw_sep,
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash>*pStereo_param_temp_regs_eye,
	std::vector<uint32_t>*pEye,
	std::vector<uint32_t>*pRawSep,
	std::vector<patch>*pTo_patch,
	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> *pLdOffsets)
{
	(*pInsSinceLastEmit)++;
	if (_stereoTransform)
	{
		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, pInsExtended, pOperands);
		if (pOperands->size() > 0)
		{
			for (uint32_t i = 0; i < pOperands->size(); i++)
			{
				if ((*pOperands)[i].type == OPERAND_TYPE_OUTPUT)
				{
					int regIndex = (*pOperands)[i].operand_reg;// *(pui32CurrentToken + i + 1);
					if (regIndex == positionIndex)
					{
						pTo_patch->push_back(patch{ PatchType::Position, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, *pInsExtended, *pOperands, (uint32_t)((*pOperands)[i].operand - (*pShaderBytecodeOut).data()), (*pOperands)[i], std::unordered_map<uint32_t, uint32_t>() });

						//LogDebug("Direct Mode Patching - rewrite reg \n");
						//(*(operands[i].operand)) &= ~0x000ff000; // clear register type
						//(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
						//if (pTempDecl)
						//	(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
						//else
						//	(*(operands[i].operand + operands[i].extended + 1)) = 0;

					}
				}
			}
			if (pStereo_param_temp_regs_eye->size() > 0 || pStereo_param_temp_regs_raw_sep->size() > 0)
				defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, *pInsExtended, pTo_patch, pOperands, pStereo_param_temp_regs_eye, pStereo_param_temp_regs_raw_sep, pEye, pRawSep, pLdOffsets);
			else
				pOperands->clear();
		}
	}
	else {
		if (pStereo_param_temp_regs_eye->size() > 0 || pStereo_param_temp_regs_raw_sep->size() > 0) {
			ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, pInsExtended, pOperands);
			defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, *pInsExtended, pTo_patch, pOperands, pStereo_param_temp_regs_eye, pStereo_param_temp_regs_raw_sep, pEye, pRawSep, pLdOffsets);
		}
	}
}
bool _PatchGeometryShaderReplacement(ShaderByteCode * pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int32_t * p_extra_tokens, int RTArrayReg, int stereoReg, int per_context_reg, bool stereoTransform, int maxTransform, bool containsTexture2DUAV, int vPosReg)
{
	Shader _shader;
	uint32_t* pTempDecl = nullptr;
	vector<Operand> insOperands;
	bool stereo_param_decl = false;
	std::vector<Operand1> operands;

	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_raw_sep;
	std::unordered_set<std::pair<uint32_t, uint32_t>, pair_hash> stereo_param_temp_regs_eye;
	std::vector<uint32_t> eye;
	std::vector<uint32_t> rawSep;
	std::vector<patch> to_patch;

	std::unordered_map<std::pair<uint32_t, uint32_t>, uint32_t, pair_hash> ldOffsets;

	uint32_t slot;
	//uint32_t tempOffset = 0;
	uint32_t insExtended = 0;

	int32_t startPos = -1;
	int32_t tempIndex = 0;
	//int32_t positionIndex = -1;
	bool _stereoTransform = stereoTransform;
	bool declarations = false;
	UINT insSinceLastEmit = 1;
	UINT emitCount = 0;
	uint32_t mask = 0;
	UINT outputSize = 0;
	uint32_t curMax = 0;
	PRIMITIVE_TOPOLOGY topology = PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
	float verticesPerPrimitive = 3.0f;

	//CurrentTokeni += 2;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;// +2;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	std::vector<uint32_t> uavRegs;
	while (pui32CurrentToken < (pui32FirstToken + prevShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					pTempDecl = (pui32CurrentToken + 1);
					tempIndex = *pTempDecl;
					//tempOffset = (pui32CurrentToken + 1) - pShaderBytecodeOut->data();
					break;
				case OPCODE_DCL_OUTPUT_SIV:
				case OPCODE_DCL_OUTPUT:
				case OPCODE_DCL_OUTPUT_SGV:
					mask = DecodeOperand4CompMask(*(pui32CurrentToken + 1));
					if (mask & OPERAND_4_COMPONENT_MASK_X)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_Y)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_Z)
						outputSize++;
					if (mask & OPERAND_4_COMPONENT_MASK_W)
						outputSize++;
					break;
				case OPCODE_DCL_RESOURCE:
					if (ui32TokenLength == 4 && (*(pui32CurrentToken + 1) & ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000)) && *(pui32CurrentToken + 2) == stereoReg)
					{
						////replace stereo decl
						*pui32CurrentToken = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
						stereo_param_decl = true;
					}
					break;
				case OPCODE_DCL_GS_OUTPUT_PRIMITIVE_TOPOLOGY:
					topology = DecodeGSOutputPrimitiveTopology(*pui32CurrentToken);
					switch (topology)
					{
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_POINTLIST:
						verticesPerPrimitive = 1.0f;
						break;
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINELIST:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINELIST_ADJ:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINESTRIP:
					case PRIMITIVE_TOPOLOGY::PRIMITIVE_TOPOLOGY_LINESTRIP_ADJ:
						verticesPerPrimitive = 2.0f;
						break;
					default:
						verticesPerPrimitive = 3.0f;
					}
					break;
				case OPCODE_DCL_MAX_OUTPUT_VERTEX_COUNT:
					curMax = *(pui32CurrentToken + 1);
					if ((1024.0f / ((float)outputSize + (RTArrayReg >= 0 ? 1.0f : 0.0f))) < (float)curMax)
						*(pui32CurrentToken + 1) = (uint32_t)(floor(((1024.0f / ((float)outputSize + 1.0f))) / verticesPerPrimitive) * verticesPerPrimitive);
					break;
					//case OPCODE_DCL_CONSTANT_BUFFER:
					//	if (*(pui32CurrentToken + 2) == 12)
					//		_stereoTransform = false;
					//	break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					Declaration decl;
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_LD:
					insSinceLastEmit++;
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (_stereoTransform)
					{
						for (uint32_t i = 0; i < operands.size(); i++)
						{
							if (operands[i].type == OPERAND_TYPE_OUTPUT)
							{
								int regIndex = operands[i].operand_reg;
								if (regIndex == vPosReg)
								{
									to_patch.push_back(patch{ PatchType::Position, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[i].operand - (*pShaderBytecodeOut).data()), operands[i], std::unordered_map<uint32_t, uint32_t>() });

									//LogDebug("Direct Mode Patching - rewrite reg \n");
									//(*(operands[i].operand)) &= ~0x000ff000; // clear register type
									//(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
									//if (pTempDecl)
									//	(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
									//else
									//	(*(operands[i].operand + operands[i].extended + 1)) = 0;

								}
							}
						}
					}
					if (operands[operands.size() - 1].operand_reg == stereoReg)
					{
						uint32_t ldOffset = (pui32CurrentToken - pShaderBytecodeOut->data());
						uint32_t reg = operands[0].operand_reg;
						std::vector<uint32_t> dstMaskComponents;
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
							dstMaskComponents.push_back(0);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
							dstMaskComponents.push_back(1);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
							dstMaskComponents.push_back(2);
						if (operands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
							dstMaskComponents.push_back(3);
						std::unordered_map<uint32_t, uint32_t> components;
						for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
						{
							ldOffsets[(std::make_pair(reg, dstMaskComponents[i]))] = ldOffset;
							uint32_t srcCmp = componentOfSource(&operands[operands.size() - 1], dstMaskComponents[i]);
							switch (srcCmp)
							{
							case 2:
								stereo_param_temp_regs_eye.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_Z] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							case 3:
								stereo_param_temp_regs_raw_sep.emplace(std::make_pair(reg, dstMaskComponents[i]));
								switch (dstMaskComponents[i])
								{
								case 0:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_X;
									break;
								case 1:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Y;
									break;
								case 2:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_Z;
									break;
								case 3:
									components[OPERAND_4_COMPONENT_W] = OPERAND_4_COMPONENT_MASK_W;
									break;
								}
								break;
							}
						}
						to_patch.push_back(patch{ PatchType::LD, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[0].operand - (*pShaderBytecodeOut).data()), operands[0], components });
						operands.clear();
					}
					else if (stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
						defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, &ldOffsets);
					}
					else
						operands.clear();

					break;
				case OPCODE_EMIT:
				case OPCODE_EMIT_STREAM:
				case OPCODE_EMITTHENCUT:
				case OPCODE_EMITTHENCUT_STREAM:
					emitCount++;
					if (emitCount >= maxTransform)
						_stereoTransform = false;
					if (insSinceLastEmit > 0) {
						to_patch.push_back(patch{ PatchType::Emit, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, vector<Operand1>(), (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), Operand1(), std::unordered_map<uint32_t, uint32_t>() });
						insSinceLastEmit = 0;
					}
					break;
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultGeometryReplacementOpCode(&insSinceLastEmit, _stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1], std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultGeometryReplacementOpCode(&insSinceLastEmit, _stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] , std::unordered_map<uint32_t, uint32_t>() });
					operands.clear();
					defaultGeometryReplacementOpCode(&insSinceLastEmit, _stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					break;
				default:
					defaultGeometryReplacementOpCode(&insSinceLastEmit, _stereoTransform, eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands, vPosReg, pTempDecl, pShaderBytecodeOut, &stereo_param_temp_regs_raw_sep, &stereo_param_temp_regs_eye, &eye, &rawSep, &to_patch, &ldOffsets);
					//insSinceLastEmit++;
					//if (_stereoTransform)
					//{
					//	ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					//	if (operands.size() > 0)
					//	{
					//		for (uint32_t i = 0; i < operands.size(); i++)
					//		{
					//			if (operands[i].type == OPERAND_TYPE_OUTPUT)
					//			{
					//				int regIndex = operands[i].operand_reg;// *(pui32CurrentToken + i + 1);
					//				if (regIndex == positionIndex)
					//				{
					//					to_patch.push_back(patch{ PatchType::Position, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[i].operand - (*pShaderBytecodeOut).data()), operands[i] });

					//					//LogDebug("Direct Mode Patching - rewrite reg \n");
					//					//(*(operands[i].operand)) &= ~0x000ff000; // clear register type
					//					//(*(operands[i].operand)) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
					//					//if (pTempDecl)
					//					//	(*(operands[i].operand + operands[i].extended + 1)) = *pTempDecl;
					//					//else
					//					//	(*(operands[i].operand + operands[i].extended + 1)) = 0;

					//				}
					//			}
					//		}
					//		if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0)
					//			defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, ldOffset);
					//		else
					//			operands.clear();
					//	}
					//}
					//else {
					//	if (stereo_param_temp_regs_sep.size() > 0 || stereo_param_temp_regs_conv.size() > 0 || stereo_param_temp_regs_eye.size() > 0 || stereo_param_temp_regs_raw_sep.size() > 0) {
					//		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					//		defaultPatching(pShaderBytecodeOut, eOpcode, pui32CurrentToken, ui32TokenLength, insExtended, &to_patch, &operands, &stereo_param_temp_regs_sep, &stereo_param_temp_regs_conv, &stereo_param_temp_regs_eye, &stereo_param_temp_regs_raw_sep, &eye, &rawSep, ldOffset);
					//	}
					//}
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}

	uint64_t decl_index = ((pui32FirstToken + 2) - pShaderBytecodeOut->data());
	LogDebug("Direct Mode Patching - decl_index - %zu \n", decl_index);

	int32_t extraTemps = 0;
	if (vPosReg >= 0 && _stereoTransform)
		extraTemps += 3;
	else if (RTArrayReg >= 0)
		extraTemps += 1;
	if (containsTexture2DUAV)
		extraTemps += 1;

	if (to_patch.size() > 0 || RTArrayReg >= 0)
	{
		if (!stereo_param_decl)
		{
			if (pTempDecl)
			{
				*pTempDecl += extraTemps;
				if (RTArrayReg >= 0)
					*p_extra_tokens = 8;
				else
					*p_extra_tokens = 4;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereoReg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
				if (RTArrayReg >= 0)
				{
					LogDebug("Direct Mode Patching, RTArrayReg \n");
					(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
					(*pShaderBytecodeOut)[decl_index + 5] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
					(*pShaderBytecodeOut)[decl_index + 6] = RTArrayReg;
					(*pShaderBytecodeOut)[decl_index + 7] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				}
			}
			else {
				if (RTArrayReg >= 0)
					*p_extra_tokens = 10;
				else
					*p_extra_tokens = 6;
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = (OPCODE_DCL_RESOURCE | ((1 << 11) & 0x0000f800)) + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000);// | (1 & 0x00000003);
				(*pShaderBytecodeOut)[decl_index + 2] = stereoReg;
				(*pShaderBytecodeOut)[decl_index + 3] = 0x5555;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = extraTemps;
				//tempOffset = decl_index + 5;
				if (RTArrayReg >= 0)
				{
					LogDebug("Direct Mode Patching, RTArrayReg \n");
					(*pShaderBytecodeOut)[decl_index + 6] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
					(*pShaderBytecodeOut)[decl_index + 7] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
					(*pShaderBytecodeOut)[decl_index + 8] = RTArrayReg;
					(*pShaderBytecodeOut)[decl_index + 9] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				}
			}
		}
		else if (RTArrayReg >= 0)
		{
			if (pTempDecl)
			{
				*pTempDecl += extraTemps;
				*p_extra_tokens = 4;
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
				(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
			}
			else {
				*p_extra_tokens = 6;
				LogDebug("Direct Mode Patching, RTArrayReg \n");
				pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + decl_index, *p_extra_tokens, 0);
				(*pShaderBytecodeOut)[decl_index + 0] = OPCODE_DCL_OUTPUT_SIV + (4 << 24);
				(*pShaderBytecodeOut)[decl_index + 1] = (((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
				(*pShaderBytecodeOut)[decl_index + 2] = RTArrayReg;
				(*pShaderBytecodeOut)[decl_index + 3] = NAME_RENDER_TARGET_ARRAY_INDEX & 0x0000ffff;
				(*pShaderBytecodeOut)[decl_index + 4] = OPCODE_DCL_TEMPS + (2 << 24);
				(*pShaderBytecodeOut)[decl_index + 5] = extraTemps;
				//tempOffset = decl_index + 5;
			}

		}
	}
	//tempOffset += *p_extra_tokens;
	std::vector<uint32_t> toInsert;
	std::vector<uint32_t> transform;
	if (vPosReg >= 0)
	{
		if (_stereoTransform)
		{
			ToInsertStart(&toInsert, -1, tempIndex + 1, stereoReg);
			if (containsTexture2DUAV)
			{
				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
			if (RTArrayReg >= 0)
				ToInsertEye(&transform, tempIndex + 1, RTArrayReg);
			ToInsertTransformRet(&transform, nullptr, tempIndex, vPosReg, stereoReg, RTArrayReg, per_context_reg);
		}
		else if (RTArrayReg >= 0)
		{
			ToInsertStart(&toInsert, -1, tempIndex, stereoReg);
			if (containsTexture2DUAV)
			{
				toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex + 3);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0);
			}
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
			ToInsertEye(&transform, tempIndex, RTArrayReg);
		}
		else if (containsTexture2DUAV)
		{
			toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			toInsert.emplace_back(0);
			InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
		}
	}
	else if (containsTexture2DUAV)
	{
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex + 3);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		InsertBytes(pShaderBytecodeOut, p_extra_tokens, startPos, &toInsert);
	}
	toInsert.clear();
	int32_t prevInsIndex = -1;
	int32_t prevInsOffset = -1;
	vector<uint32_t>::iterator _it;
	int32_t diff = 0;
	for (std::vector<patch>::iterator it = to_patch.begin(); it != to_patch.end(); ++it) {
		switch (it->type)
		{
		case PatchType::UAV:
			for (uint32_t i = 0; i < it->ins_extended; i++)
			{
				if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens))) == EXTENDED_OPCODE_RESOURCE_DIM)
				{
					switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)))))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) &= ~0x000007C0;
						//upscale to array
						*(pShaderBytecodeOut->data() + (it->ins_index + i + 1 + *p_extra_tokens)) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
						i = it->ins_extended;
						break;
					default:
						break;
					}
				}
			}
			toInsert.emplace_back(OPCODE_MOV + ((3 + it->operand.num_tokens) << 24));
			toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
			toInsert.emplace_back(tempIndex + 3);
			toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens), (*pShaderBytecodeOut).data() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

			//toInsert.emplace_back(OPCODE_MOV + (5 << 24));
			//toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			//toInsert.emplace_back(tempIndex + 3);
			//toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
			//toInsert.emplace_back(0);

			pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + it->ins_index)), toInsert.begin(), toInsert.end());
			(*p_extra_tokens) += toInsert.size();
			toInsert.clear();

			diff = 0;
			if (it->operand.num_tokens != 2)
			{
				diff = 2 - ((int32_t)it->operand.num_tokens);
				if (diff > 0)
					pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens), diff, 0);
				else
					pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + (it->op_index + 2 + *p_extra_tokens), pShaderBytecodeOut->begin() + (it->op_index + it->operand.num_tokens + *p_extra_tokens));

				//clear ins length
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) &= ~0x7f000000;
				*((*pShaderBytecodeOut).data() + (it->ins_index + *p_extra_tokens)) |= (((it->ins_length + diff) << 24) & 0x7f000000);

			}
			*((*pShaderBytecodeOut).data() + (it->op_index + *p_extra_tokens)) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
			*((*pShaderBytecodeOut).data() + (it->op_index + 1 + *p_extra_tokens)) = tempIndex + 3;

			(*p_extra_tokens) += diff;
			break;
		case PatchType::Position:
			if (vPosReg >= 0 && _stereoTransform)
			{
				LogDebug("Direct Mode Patching - rewrite reg \n");
				(*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index)))) &= ~0x000ff000; // clear register type
				(*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index)))) |= ((OPERAND_TYPE_TEMP << 12) & 0x000ff000);
				if (pTempDecl)
					(*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index)) + it->operand.extended + 1)) = tempIndex;
				else
					(*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->op_index)) + it->operand.extended + 1)) = 0;
			}
			break;
		case PatchType::Emit:
			if (vPosReg >= 0 && (_stereoTransform || RTArrayReg >= 0))
				InsertBytes(pShaderBytecodeOut, p_extra_tokens, it->ins_index, &transform);
			break;
		case PatchType::LD:
			if (it->ins_extended > 0)
			{
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) &= ~0x000007C0; // clear selection
				*(pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index) + 1)) |= ((1 << 6) & 0x000007C0);
			}
			_it = std::find(rawSep.begin(), rawSep.end(), it->ins_index);
			if (_it != rawSep.end())
			{
				//rawSep = false;
				//*(pShaderBytecodeOut->data() + tempOffset) += 1;
				toInsert.emplace_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
				toInsert.emplace_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
				toInsert.emplace_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_W]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
				toInsert.emplace_back(1);
				toInsert.emplace_back(0);
				//toInsert.emplace_back(*(it->ins_operands[1].operand + 2 + *p_extra_tokens));
				toInsert.emplace_back(0);
				toInsert.emplace_back(0);
				toInsert.emplace_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
				toInsert.emplace_back(stereoReg);
			}
			_it = std::find(eye.begin(), eye.end(), it->ins_index);
			if (_it != eye.end())
			{
				//eye = false;
				toInsert.emplace_back(OPCODE_MOVC + (9 << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((it->components[OPERAND_4_COMPONENT_Z]) << 4) & 0x000000f0));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | (((maskToComponent(it->components[OPERAND_4_COMPONENT_Z])) << 4) & 0x00000030));
				toInsert.emplace_back(it->ins_operands[0].operand_reg);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0xbf800000);
				toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				toInsert.emplace_back(0x3f800000);
			}
			if (toInsert.size() > 0)
			{
				pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + (*p_extra_tokens + (it->ins_index + it->ins_length))), toInsert.begin(), toInsert.end());
				(*p_extra_tokens) += toInsert.size();
				toInsert.clear();
			}
			break;
		}
	}
	return true;
}
void ToInsert(vector<uint32_t> *p_to_insert, vector<uint32_t> *p_to_insert_auto_scissor, int tempIndex, int positionIndex, int stereo_reg, int RTArrayReg, int per_context_reg)
{
	p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
	p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
	p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(stereo_reg);

	if (RTArrayReg >= 0)
	{
		/*	p_to_insert->push_back(OPCODE_FTOI + (5 << 24));
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
			p_to_insert->push_back(tempIndex + 2);
			p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
			p_to_insert->push_back(tempIndex + 2);*/

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(RTArrayReg);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert->push_back(tempIndex + 2);
	}
	//p_to_insert->push_back(OPCODE_MOV + (6 << 24));
	//p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	//p_to_insert->push_back(31);
	//p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
	//p_to_insert->push_back(13);
	//p_to_insert->push_back(0);


	p_to_insert->push_back(OPCODE_ADD + (8 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((1 << 31) & 0x80000000) | (((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	//p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MUL + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 2);

	if (p_to_insert_auto_scissor)
	{
		*p_to_insert_auto_scissor = vector<uint32_t>(*p_to_insert);
		if (RTArrayReg >= 0)
			(*p_to_insert_auto_scissor)[2] += 1;
		//(*p_to_insert_auto_scissor)[p_to_insert_auto_scissor->size() - 3] += 2;
		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_NE + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F800000);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(positionIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_RCP + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3F000000);

		/*p_to_insert_auto_scissor->push_back(OPCODE_ADD + (8 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(11);
		p_to_insert_auto_scissor->push_back(1);*/

		/*p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);*/

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (6 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(0);

		/*p_to_insert_auto_scissor->push_back(OPCODE_MUL + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0x3e800000);*/

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		p_to_insert_auto_scissor->push_back(OPCODE_ADD + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));
		p_to_insert_auto_scissor->push_back(per_context_reg);
		p_to_insert_auto_scissor->push_back(1);

		//p_to_insert->push_back(((1 << 31) & 0x80000000) | ((OPERAND_TYPE_INPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		//p_to_insert->push_back((1 & 0x0000003f) | ((1 << 6) & 0x00003fc0));

		p_to_insert_auto_scissor->push_back(OPCODE_LT + (7 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		p_to_insert_auto_scissor->push_back(0);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);

		p_to_insert_auto_scissor->push_back(OPCODE_MOVC + (9 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert_auto_scissor->push_back(tempIndex + 1);

		p_to_insert_auto_scissor->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert_auto_scissor->push_back(0);
		p_to_insert_auto_scissor->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert_auto_scissor->push_back(tempIndex);

	}

	p_to_insert->push_back(OPCODE_MAD + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030)));
	//p_to_insert->push_back(tempIndex + 1);
	//p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	//p_to_insert->push_back(13);
	//p_to_insert->push_back(0);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_NE + (7 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
	p_to_insert->push_back(0x3F800000);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_W << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex);

	p_to_insert->push_back(OPCODE_MOVC + (9 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
	p_to_insert->push_back(tempIndex);
	p_to_insert->push_back((((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Y << 4) & 0x00000030)));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex + 1);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_X << 4) & 0x00000030));
	p_to_insert->push_back(tempIndex);


	p_to_insert->push_back(OPCODE_MOV + (5 << 24));
	p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
	p_to_insert->push_back(positionIndex);
	p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
	p_to_insert->push_back(tempIndex);
}
void ToInsertReplacement(vector<uint32_t> *p_to_insert, int RTArrayReg, bool stereoTransform, int tempIndex, int positionIndex, int stereoReg, int per_context_reg)
{
	if (stereoTransform && positionIndex >= 0)
		ToInsert(p_to_insert, nullptr, tempIndex, positionIndex, stereoReg, RTArrayReg, per_context_reg);
	else if (RTArrayReg >= 0)
	{
		p_to_insert->push_back(OPCODE_LD | ((1 << 31) & 0x80000000) + (12 << 24));
		p_to_insert->push_back((2 & 0x0000003f) | ((1 << 6) & 0x000007C0) | ((1 << 31) & 0x80000000));
		p_to_insert->push_back((3 & 0x0000003f) | ((5 << (0 * 4 + 6))) | ((5 << (1 * 4 + 6))) | ((5 << (2 * 4 + 6))) | ((5 << (3 * 4 + 6))));
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y | OPERAND_4_COMPONENT_MASK_Z | OPERAND_4_COMPONENT_MASK_W) << 4) & 0x000000f0));
		p_to_insert->push_back(tempIndex + 1);
		p_to_insert->push_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (2 & 0x00000003));
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(0);
		p_to_insert->push_back(((OPERAND_TYPE_RESOURCE << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_W << 6)) << 4) & 0x00000ff0)));
		p_to_insert->push_back(stereoReg);

		p_to_insert->push_back(OPCODE_MOV + (5 << 24));
		p_to_insert->push_back(((OPERAND_TYPE_OUTPUT << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X) << 4) & 0x000000f0));
		p_to_insert->push_back(RTArrayReg);
		p_to_insert->push_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((2 << 2) & 0x0000000c) | ((OPERAND_4_COMPONENT_Z << 4) & 0x00000030));
		p_to_insert->push_back(tempIndex + 1);
	}
}
//bool PatchRasterizerShader(ShaderByteCode *pShaderBytecodeOut, ShaderByteCode *pShaderBytecodeOutHud, ShaderByteCode *pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t *p_extra_tokens, int32_t *p_extra_tokens_auto_scissor, vector<uint32_t> *p_to_insert, int64_t *p_insertPos, vector<uint32_t> *p_to_insert_hud, vector<uint32_t> *p_to_insert_auto_scissor, int RTArrayReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	int tempIndex = 0;
//	int positionIndex = -1;
//
//	if (pShaderBytecodeOutAutoScissor)
//		(*pShaderBytecodeOutAutoScissor) = ShaderByteCode(*pShaderBytecodeOut);
//	if (!_PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, p_extra_tokens, p_extra_tokens_auto_scissor, p_to_insert, p_insertPos, &tempIndex, &positionIndex, RTArrayReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
//		return false;
//	if (pShaderBytecodeOutHud)
//		(*pShaderBytecodeOutHud) = ShaderByteCode(*pShaderBytecodeOut);
//	ToInsert(p_to_insert, p_to_insert_auto_scissor, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
//	if (pShaderBytecodeOutHud)
//		ToInsertHud(p_to_insert_hud, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
//	return true;
//}
//bool PatchGSShader(ShaderByteCode* pShaderBytecodeOut, ShaderByteCode* pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t>* pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t* p_extra_tokens, int32_t* p_extra_tokens_auto_scissor, vector<uint32_t>* p_to_insert, std::vector<int64_t>* p_insertPos, vector<uint32_t>* p_to_insert_auto_scissor, int RTArrayReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	int tempIndex = 0;
//	int positionIndex = -1;
//	
//	if (pShaderBytecodeOutAutoScissor)
//		(*pShaderBytecodeOutAutoScissor) = ShaderByteCode(*pShaderBytecodeOut);
//	if (!_PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, p_extra_tokens, p_extra_tokens_auto_scissor, p_to_insert, p_insertPos, &tempIndex, &positionIndex, RTArrayReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
//		return false;
//	ToInsert(p_to_insert, p_to_insert_auto_scissor, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
//	return true;
//}
//bool PatchRasterizerShader(ShaderByteCode *pShaderBytecodeOut, ShaderByteCode *pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int32_t *p_extra_tokens, int32_t *p_extra_tokens_auto_scissor, vector<uint32_t> *p_to_insert, int64_t *p_insertPos, vector<uint32_t> *p_to_insert_auto_scissor, int RTArrayReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	int tempIndex = 0;
//	int positionIndex = -1;
//
//	if (!_PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, p_extra_tokens, p_extra_tokens_auto_scissor, p_to_insert, p_insertPos, &tempIndex, &positionIndex, RTArrayReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//, &temp_pos))
//		return false;
//	ToInsert(p_to_insert, p_to_insert_auto_scissor, tempIndex, positionIndex, stereo_reg, RTArrayReg, per_context_reg);
//
//	return true;
//}
void InsertBytes(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int32_t * pExtra_tokens, int64_t origPos, vector<uint32_t>*p_to_insert)
{
	uint64_t insertPos = origPos + *pExtra_tokens;
	LogDebug("Direct Mode Patching - insertPos - %zu \n", insertPos);
	if (p_to_insert->size() > 0)
		pShaderBytecodeOut->insert((pShaderBytecodeOut->begin() + insertPos), p_to_insert->begin(), p_to_insert->end());
	LogDebug("Direct Mode Patching - to_insert.size() - %zu \n", p_to_insert->size());
	*pExtra_tokens += (uint32_t)p_to_insert->size();

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", *pExtra_tokens);
	int32_t extra_bytes = (*pExtra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}
}
void InsertBytes(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, int32_t extra_tokens, int64_t origPos, vector<uint32_t>*p_to_insert)
{
	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, origPos, p_to_insert);
	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;
}
bool PatchRasterizerShaderReplacement(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int RTArrayReg, int stereo_reg, int per_context_reg, bool stereoTransform, int CBNumber, bool containsTexture2DUAV, int vPosReg, bool raster_transform_every_ret)
{
	int32_t extra_tokens = 0;
	if (!_PatchRasterizerShaderReplacement(pShaderBytecodeOut, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, RTArrayReg, per_context_reg, stereoTransform, CBNumber, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
		return false;
	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
	int32_t extra_bytes = (extra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}

	return true;
}
//bool PatchRasterizerShaderReplacement(ShaderByteCode *pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t *p_extra_tokens, vector<uint32_t> *p_to_insert, int64_t *p_retPos, int RTArrayReg, int stereoReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	if (!_PatchRasterizerShaderReplacement(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, p_extra_tokens, p_retPos, RTArrayReg, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//, &temp_pos))
//		return false;
//
//	ToInsertReplacement(p_to_insert, RTArrayReg, true, -1, -1, stereoReg, per_context_reg);
//
//	return true;
//}
//bool PatchRasterizerStereoReg(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, int64_t* p_retPos, int RTArrayReg, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	int tempIndex = 0;
//	int positionIndex = -1;
//	bool NvidiaStereoTransformDisabled = false;
//	if (!_PatchRasterizerShaderStereoReg(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereoReg, p_extra_tokens, p_retPos, &tempIndex, &positionIndex, RTArrayReg, &NvidiaStereoTransformDisabled, patch_stereo_reg, per_context_reg))
//		return false;
//
//	ToInsertReplacement(p_to_insert, RTArrayReg, NvidiaStereoTransformDisabled, tempIndex, positionIndex, stereoReg, per_context_reg);
//
//	return true;
//}
//bool PatchGeometryShaderReplacement(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, std::vector<uint32_t>* pEmitPos, int RTArrayReg, int stereoReg, int per_context_reg, bool stereoTransform)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	//int tempIndex = 0;
//	//int positionIndex = -1;
//	//bool _stereoTransform = stereoTransform;
//	if (!_PatchGeometryShaderReplacement(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, p_extra_tokens, pEmitPos, RTArrayReg, stereoReg, per_context_reg, &_stereoTransform, &tempIndex, &positionIndex))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//, &temp_pos))
//		return false;
//
//	//ToInsertReplacement(p_to_insert, RTArrayReg, _stereoTransform, tempIndex, positionIndex, stereoReg, per_context_reg);
//	//ToInsertReplacement(p_to_insert, RTArrayReg, true, -1, -1, stereoReg, per_context_reg);
//
//	return true;
//}
//bool PatchGSShaderStereoReg(ShaderByteCode* pShaderBytecodeOut, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int32_t* p_extra_tokens, vector<uint32_t>* p_to_insert, std::vector<uint32_t>* pEmitPos, int RTArrayReg, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	int tempIndex = 0;
//	int positionIndex = -1;
//	bool NvidiaStereoTransformDisabled = false;
//	if (!_PatchGSStereoReg(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereoReg, p_extra_tokens, pEmitPos, &tempIndex, &positionIndex, RTArrayReg, &NvidiaStereoTransformDisabled, patch_stereo_reg, per_context_reg))
//		return false;
//
//	ToInsertReplacement(p_to_insert, RTArrayReg, NvidiaStereoTransformDisabled, tempIndex, positionIndex, stereoReg, per_context_reg);
//
//	return true;
//}
bool PatchRasterizerShader(ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutHud, ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int RTArrayReg, int per_context_reg, bool containsTexture2DUAV, int vPosReg, int VertexIDReg, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	int32_t extra_tokens = 0;
	int32_t extra_tokens_hud = 0;
	int32_t extra_tokens_auto_scissor = 0;
	if (!_PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, &extra_tokens_hud, &extra_tokens_auto_scissor, RTArrayReg, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
		return false;
	//if (pShaderBytecodeOutHud)
		//InsertBytes(pShaderBytecodeOutHud, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert_hud);
	//InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
	//if (pShaderBytecodeOutAutoScissor)
		//InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens_auto_scissor, retPos, &to_insert_auto_scissor);
	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
	int32_t extra_bytes = (extra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}

	if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size())
	{
		*(pShaderBytecodeOutHud->begin() + ui32ShaderLengthi) += extra_tokens_hud;

		LogDebug("Direct Mode Patching - extra_tokens_hud - %i \n", extra_tokens_hud);
		int32_t extra_bytes = (extra_tokens_hud * 4);
		LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
		*(pShaderBytecodeOutHud->begin() + shaderChunkHeaderSizei) += extra_bytes;
		for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
			uint32_t* offset = (pShaderBytecodeOutHud->begin() + (*it))._Ptr;
			*offset += extra_bytes;
			LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
		}
	}

	return true;
}
bool PatchRasterizerShaderHud(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int RTArrayReg, int per_context_reg, bool containsTexture2DUAV, int vPosReg, int VertexIDReg, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	int32_t extra_tokens = 0;
	if (!_PatchRasterizerShaderHud(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, RTArrayReg, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
		return false;

	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
	int32_t extra_bytes = (extra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}

	return true;
}
bool PatchGSShader(ShaderByteCode * pShaderBytecodeOut, ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, int RTArrayReg, int per_context_reg, bool containsTexture2DUAV, int vPosReg)
{
	int32_t extra_tokens = 0;
	int32_t extra_tokens_auto_scissor = 0;
	if (!_PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, &extra_tokens_auto_scissor, RTArrayReg, per_context_reg, containsTexture2DUAV, vPosReg))
		return false;

	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
	int32_t extra_bytes = (extra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}

	//if (pShaderBytecodeOutAutoScissor)
	//{
	//	for (UINT i = 0; i < emitPos.size(); i++)
	//		InsertBytes(pShaderBytecodeOutAutoScissor, &extra_tokens_auto_scissor, emitPos[i], &to_insert_auto_scissor);
	//	*(pShaderBytecodeOutAutoScissor->begin() + ui32ShaderLengthi) += extra_tokens_auto_scissor;

	//	LogDebug("Direct Mode Patching - extra_tokens_auto_scissor - %i \n", extra_tokens_auto_scissor);
	//	int32_t extra_bytes = (extra_tokens_auto_scissor * 4);
	//	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	//	*(pShaderBytecodeOutAutoScissor->begin() + shaderChunkHeaderSizei) += extra_bytes;
	//	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
	//		uint32_t* offset = (pShaderBytecodeOutAutoScissor->begin() + (*it))._Ptr;
	//		*offset += extra_bytes;
	//		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	//	}
	//}

	return true;
}
bool PatchShaderAutoScissorPS(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, UINT vPosReg, bool vPosDef, uint32_t * svgInputs)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	int32_t extra_tokens = 0;
	int32_t insertPos = -1;
	vector<uint32_t> to_insert;
	if (!PatchPixelShader(pShaderBytecodeOut, prevShaderLength, FirstTokeni, CurrentTokeni, &extra_tokens, &to_insert, &insertPos, vPosReg, vPosDef, svgInputs))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
		return false;
	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, insertPos, &to_insert);
	return true;
}
bool PatchShaderAutoScissor(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, UINT vPosReg, int inputVPosReg, int* pOutputVPosReg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	int32_t extra_tokens = 0;
	int64_t insertPos = -1;
	vector<uint32_t> to_insert;
	if (!PatchGeometryHullDomainShader(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, &extra_tokens, &to_insert, &insertPos, vPosReg, inputVPosReg, pOutputVPosReg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
		return false;
	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, insertPos, &to_insert);
}
bool PatchGeometryShaderReplacement(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int RTArrayReg, int stereoReg, int per_context_reg, bool stereoTransform, int maxTransform, bool containsTexture2DUAV, int vPosReg)
{
	int32_t extra_tokens = 0;
	if (!_PatchGeometryShaderReplacement(pShaderBytecodeOut, prevShaderLength, FirstTokeni, CurrentTokeni, &extra_tokens, RTArrayReg, stereoReg, per_context_reg, stereoTransform, maxTransform, containsTexture2DUAV, vPosReg))
		return false;

	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;

	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
	int32_t extra_bytes = (extra_tokens * 4);
	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
		*offset += extra_bytes;
		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
	}
	return true;
}
bool PatchShaderReplacement(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int stereo_reg, const wchar_t* shaderType, int RTArrayReg, int per_context_reg, bool stereoTransform, int CBNumber, int maxTransform, bool containsTexture2DUAV, int vPosReg, bool raster_transform_every_ret)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	int64_t retPos = -1;
	//if (shaderType[0] != 'c' && shaderType[0] != 'p')
	if (RTArrayReg >= 0 || stereoTransform)
	{
		if (shaderType[0] == 'g')
		{
			if (!PatchGeometryShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, RTArrayReg, stereo_reg, per_context_reg, stereoTransform, maxTransform, containsTexture2DUAV, vPosReg))
				return false;
		}
		else {
			if (!PatchRasterizerShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, RTArrayReg, stereo_reg, per_context_reg, stereoTransform, CBNumber, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
				return false;
			//if (extra_tokens > 0)
				//InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
		}
	}
	else {
		if (shaderType[0] == 'c')
		{
			if (!_PatchShaderReplacementCS(pShaderBytecodeOut, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, &to_insert, per_context_reg, containsTexture2DUAV, CBNumber))
				return false;
		}
		else {
			if (!_PatchShaderReplacement(pShaderBytecodeOut, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, &extra_tokens, &to_insert, per_context_reg, containsTexture2DUAV))
				return false;
		}

		if (extra_tokens != 0 || to_insert.size() > 0)// {
			//if (to_insert.size() > 0)
			InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
		//else
			//*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;
	//}
	}
	//else {
		//if (!PatchHullDomainShader(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, &extra_tokens, &to_insert, &retPos))
			//return false;
//	}

	//if (pShaderBytecodeOutAutoScissor)
		//InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert_auto_scissor);
	return true;
}
//bool PatchShaderStereoReg(ShaderByteCode* pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>* pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int stereo_reg, int patch_stereo_reg, int per_context_reg)
//{
//	int32_t extra_tokens = 0;
//	vector<uint32_t> to_insert;
//	int64_t retPos = -1;
//	if (!_PatchShaderStereoReg(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, &extra_tokens, &to_insert, patch_stereo_reg, per_context_reg))
//		return false;
//	if (extra_tokens > 0)
//		InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
//	return true;
//}
//bool PatchShaderReplacementRasterizer(ShaderByteCode *pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int RTArrayReg, int stereoReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	int32_t extra_tokens = 0;
//	vector<uint32_t> to_insert;
//	int64_t retPos = -1;
//	//if (shaderType[0] == 'v')
//	//{
//		if (!PatchRasterizerShaderReplacement(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, &extra_tokens, &to_insert, &retPos, RTArrayReg, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
//			return false;
//	//}
//	//else {
//		//if (!PatchHullDomainShader(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, &extra_tokens, &to_insert, &retPos))
//			//return false;
////	}
//	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
//	//if (pShaderBytecodeOutAutoScissor)
//		//InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert_auto_scissor);
//	return true;
//}
//bool PatchShaderStereoRegRasterizer(ShaderByteCode* pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>* pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int RTArrayReg, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	int32_t extra_tokens = 0;
//	vector<uint32_t> to_insert;
//	int64_t retPos = -1;
//	if (!PatchRasterizerStereoReg(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, &extra_tokens, &to_insert, &retPos, RTArrayReg, stereoReg, patch_stereo_reg, per_context_reg))
//		return false;
//	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, ui32ShaderLengthi, extra_tokens, retPos, &to_insert);
//	return true;
//}

//bool PatchShaderStereoRegGS(ShaderByteCode* pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>* pChunk_offsets, int64_t ui32ShaderLengthi, uint32_t prevShaderLength, uint32_t* pui32FirstToken, uint32_t* pui32CurrentToken, int RTArrayReg, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	int32_t extra_tokens = 0;
//	vector<uint32_t> to_insert;
//	std::vector<uint32_t> emitPos;
//	if (!PatchGSShaderStereoReg(pShaderBytecodeOut, prevShaderLength, pui32FirstToken, pui32CurrentToken, &extra_tokens, &to_insert, &emitPos, RTArrayReg, stereoReg, patch_stereo_reg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))
//		return false;
//
//	for (UINT i = 0; i < emitPos.size(); i++)
//		InsertBytes(pShaderBytecodeOut, &extra_tokens, emitPos[i], &to_insert);
//
//	*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extra_tokens;
//
//	LogDebug("Direct Mode Patching - extra_tokens - %i \n", extra_tokens);
//	int32_t extra_bytes = (extra_tokens * 4);
//	LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
//	*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
//	for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
//		uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
//		*offset += extra_bytes;
//		LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
//	}
//	return true;
//}
bool PatchD3D11SignatureAutoScissor(ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, uint32_t pui32i, int Num, const int minPrec, const int streams, UINT vsVPosIndex, std::vector<output_param> *pVSOutputSignature, bool vPos, uint32_t svgInputs)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	uint32_t* pui32 = pShaderBytecodeOutAutoScissor->data() + pui32i;
	//chunck size
	uint32_t prev_chuncksize = *(pShaderBytecodeOutAutoScissor->data() + shaderChunkHeaderSizei);

	uint32_t num_tokens_per_element = 6;
	uint32_t num_extra_elements = 1;
	uint32_t reg_token_offset = 4;
	uint32_t sys_value_offset = 2;
	uint32_t mask_offset = 5;
	LogDebug("svginputs - %i, num - %i \n", svgInputs, Num);
	int nonSVGNum = (Num - svgInputs);
	if (!vPos)
		num_extra_elements += ((vsVPosIndex + 1) - nonSVGNum);
	uint32_t prevNumElements = *pui32;
	*pui32 += num_extra_elements;

	pui32++;
	pui32++;

	uint32_t insertPosi = pui32 - pShaderBytecodeOutAutoScissor->data();
	uint32_t firstOffset = prevNumElements > 0 ? *pui32 : 8;

	if (streams)
	{
		num_tokens_per_element++;
		reg_token_offset++;
		sys_value_offset++;
		mask_offset++;
	}

	if (minPrec)
		num_tokens_per_element++;

	uint32_t num_extra_bytes = num_tokens_per_element * num_extra_elements * 4;
	for (uint32_t i = 0; i < nonSVGNum; ++i)
	{
		*pui32 += num_extra_bytes + 4;
		if (*(pui32 + sys_value_offset) == NAME_POSITION)
			*(pui32 + mask_offset) |= (0x3 << 8);
		*(pui32 + reg_token_offset) += 1;
		pui32 += num_tokens_per_element;
	}
	uint32_t endOfElementsi = pui32 - pShaderBytecodeOutAutoScissor->data();
	int prevNameOffset = -1;
	uint32_t prevName4ByteOffset = 0;
	uint32_t containingTokenValue = 0;
	if (nonSVGNum < Num)
	{
		prevNameOffset = *pui32;
		uint32_t containingOffset = floor((float)prevNameOffset / 4.0f);
		prevName4ByteOffset = (((float)prevNameOffset / 4.0f) - containingOffset) * 4.0f;
		uint32_t containingTokeni = shaderChunkHeaderSizei + containingOffset;
		containingTokenValue = *(pShaderBytecodeOutAutoScissor->data() + containingTokeni + 1);
	}

	//uint32_t endOfElementsi2 = pui32 - pShaderBytecodeOutAutoScissor->data();
	//if (streams)
	//	to_insert.push_back(0);
	//to_insert.push_back(firstOffset + num_extra_bytes);
	//to_insert.push_back(0);
	//to_insert.push_back(NAME_UNDEFINED);
	//to_insert.push_back(3);
	//to_insert.push_back(0);
	//to_insert.push_back(0x101);// (1 & 0x7F) | ((14 << 8) & 0x7F00));
	////to_insert.push_back((1 & 0x7F) | ((14 << 8) & 0x7F00));
	//if (minPrec)
	//	to_insert.push_back(0);
	vector<uint32_t> to_insert_p;

	if (streams)
		to_insert_p.push_back(0);
	to_insert_p.push_back(firstOffset + num_extra_bytes);// (num_tokens_per_element * (num_extra_elements - 1) * 4));
	to_insert_p.push_back(0);
	to_insert_p.push_back(NAME_UNDEFINED);
	to_insert_p.push_back(3);
	to_insert_p.push_back(0);
	to_insert_p.push_back(0xF0F);
	//to_insert.push_back(0xF);
	if (minPrec)
		to_insert_p.push_back(0);

	//to_insert.clear();
	std::vector<uint32_t> names;
	int32_t _extra_tokens = 0;
	LogDebug("Direct Mode Patching - vsVPosIndex - %i \n", vsVPosIndex);
	if (pVSOutputSignature)
		LogDebug("Direct Mode Patching - pVSOutputSignature->size() - %i \n", pVSOutputSignature->size());
	if (!vPos)
	{
		for (UINT i = nonSVGNum; i <= vsVPosIndex; i++)
		{
			LogDebug("Direct Mode Patching - i - %i \n", i);
			output_param* param = &(*pVSOutputSignature)[i];

			if (streams)
				to_insert.push_back(0);

			uint32_t nameOffset;
			if (prevNameOffset != -1)
				nameOffset = prevNameOffset + (4 - prevName4ByteOffset) + num_extra_bytes + 4 + (names.size() * 4);
			else
				nameOffset = prev_chuncksize + num_extra_bytes + 4 + (names.size() * 4);

			to_insert.push_back(nameOffset);
			to_insert.push_back(param->SemanticIndex);
			to_insert.push_back(param->SystemValueType);
			to_insert.push_back(param->ComponentType);
			to_insert.push_back(param->RegIndex + 1);
			//to_insert.push_back(param->Mask);

			if (param->SystemValueType == NAME_POSITION)
				to_insert.push_back(param->Mask | (0x3 << 8));
			else
				to_insert.push_back(param->Mask);
			//if (param->SystemValueType == D3D_NAME_POSITION)
			//	to_insert.push_back(param->Mask);
			//else
			//	to_insert.push_back(0);
			if (minPrec)
				to_insert.push_back(0);

			std::vector<::byte> name(param->SemanticName.begin(), param->SemanticName.end());
			LogDebug("name - %s, size - %i \n", param->SemanticName, name.size());
			std::vector<uint32_t> nameTokens;
			int y = floor((float)name.size() / 4.0f) * 4.0f;
			for (int x = 0; x < y; x += 4)
			{
				nameTokens.push_back(uint32_t((unsigned char)(name[x + 3]) << 24 |
					(unsigned char)(name[x + 2]) << 16 |
					(unsigned char)(name[x + 1]) << 8 |
					(unsigned char)(name[x + 0])));
			}
			if (y < name.size())
			{
				nameTokens.push_back(uint32_t((unsigned char)(y + 3 < name.size() ? name[y + 3] : 0) << 24 |
					(unsigned char)(y + 2 < name.size() ? name[y + 2] : 0) << 16 |
					(unsigned char)(y + 1 < name.size() ? name[y + 1] : 0) << 8 |
					(unsigned char)(name[y])));
			}
			names.insert(names.end(), nameTokens.begin(), nameTokens.end());
			//if (param->RegIndex == vsVPosReg)
				//break;
		}

		for (uint32_t i = nonSVGNum; i < Num; ++i)
		{
			LogDebug("nonSVG loop \n");
			*pui32 += num_extra_bytes + 4 + (names.size() * 4) + 4;
			*(pui32 + reg_token_offset) += 2;
			pui32 += num_tokens_per_element;
		}
		InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, insertPosi, &to_insert_p);
		insertPosi = endOfElementsi + extra_tokens;
		if (prevNameOffset == -1)
			insertPosi -= (num_tokens_per_element * (Num - nonSVGNum));
		InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &_extra_tokens, insertPosi, &to_insert);
		//*(pShaderBytecodeOutAutoScissor->data() + shaderChunkHeaderSizei) += (num_extra_bytes + 4);
		to_insert.clear();
	}
	else
		InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, insertPosi, &to_insert_p);

	to_insert.push_back((uint32_t)'P');
	//to_insert.push_back((uint32_t)'P');

	int32_t __extra_tokens = 0;
	InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &__extra_tokens, shaderChunkHeaderSizei + firstOffset / 4 + extra_tokens + _extra_tokens + 1, &to_insert);

	//to_insert.clear();
	//for (UINT i = Num; i <= vsVPosReg; i++)
	//{
	//	output_param *param = &(*pVSOutputSignature)[i];
	//	std::vector<uint32_t> name = std::vector<uint32_t>(param->SemanticName.begin(), param->SemanticName.end());
	//	to_insert.insert(to_insert.end(), name.begin(), name.end());
	//}
	if (names.size() > 0)
	{
		if (prevNameOffset == -1)
		{
			int32_t ___extra_tokens = 0;
			InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &___extra_tokens, shaderChunkHeaderSizei + prev_chuncksize / 4 + extra_tokens + _extra_tokens + __extra_tokens + 1, &names);
		}
		else {
			names.push_back(containingTokenValue);
			int32_t ___extra_tokens = 0;
			InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &___extra_tokens, shaderChunkHeaderSizei + ((prevNameOffset + prevName4ByteOffset) / 4) + extra_tokens + _extra_tokens + __extra_tokens + 1, &names);
		}
	}
	return true;
}
//bool PatchD3D11InputSignatureHud(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, uint32_t pui32Inputsi, int NumInputs, const int minPrec, const int streams, int VertexIDIndex)
//{
//	int32_t extra_tokens = 0;
//	vector<uint32_t> to_insert;
//	uint32_t* pui32Inputs = pShaderBytecodeOut->data() + pui32Inputsi;
//	//chunck size
//	uint32_t prev_chuncksize = *(pShaderBytecodeOut->data() + shaderChunkHeaderSizei);
//	//element count
//	//uint32_t prev_element_count = *pui32Outputs;
//
//	*pui32Inputs += 1;
//
//	pui32Inputs++;
//	pui32Inputs++;
//
//	uint32_t num_element_tokens = 6;
//	if (streams)
//		num_element_tokens++;
//
//	if (minPrec)
//		num_element_tokens++;
//
//	//first element
//	//uint32_t *pFirstElement = pui32Inputs;
//
//	for (uint32_t i = 0; i < NumInputs; ++i)
//	{
//		*(pui32Inputs + streams) += (num_element_tokens * 4);
//		//if (i < prev_element_count - 1)
//		pui32Inputs += num_element_tokens;
//	}
//
//	if (streams)
//		to_insert.push_back(0);
//	to_insert.push_back(prev_chuncksize + (num_element_tokens * 4));
//	to_insert.push_back(0);
//	to_insert.push_back(NAME_VERTEX_ID);
//	to_insert.push_back(1);
//	to_insert.push_back(VertexIDIndex);
//	to_insert.push_back((1 & 0x7F) | ((14 << 8) & 0x7F00));
//	if (minPrec)
//		to_insert.push_back(0);
//
//	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, pui32Inputs - pShaderBytecodeOut->data(), &to_insert);
//
//	to_insert.clear();
//	to_insert.push_back((uint32_t)'V');
//
//
//	int32_t _extra_tokens = 0;
//	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, &_extra_tokens, shaderChunkHeaderSizei + (prev_chuncksize / 4) + extra_tokens + 1, &to_insert);
//
//
//	return true;
//}
bool PatchD3D11OutputSignatureRTArrayIndex(ShaderByteCode * pShaderBytecodeOut, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, uint32_t pui32Outputsi, int NumOutputs, const int minPrec, const int streams, int RTArrayIndex)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	uint32_t* pui32Outputs = pShaderBytecodeOut->data() + pui32Outputsi;
	//chunck size
	uint32_t prev_chuncksize = *(pShaderBytecodeOut->data() + shaderChunkHeaderSizei);
	//element count
	//uint32_t prev_element_count = *pui32Outputs;
	*pui32Outputs += 1;

	pui32Outputs++;
	pui32Outputs++;

	uint32_t num_element_tokens = 6;
	if (streams)
		num_element_tokens++;

	if (minPrec)
		num_element_tokens++;

	//first element
	//uint32_t *pFirstElement = pui32Inputs;

	for (uint32_t i = 0; i < NumOutputs; ++i)
	{
		*(pui32Outputs + streams) += num_element_tokens * 4;
		//if (i < prev_element_count - 1)
		pui32Outputs += num_element_tokens;
	}

	if (streams)
		to_insert.push_back(0);
	to_insert.push_back(prev_chuncksize + (num_element_tokens * 4));
	to_insert.push_back(0);
	to_insert.push_back(NAME_RENDER_TARGET_ARRAY_INDEX);
	to_insert.push_back(1);
	to_insert.push_back(RTArrayIndex);
	to_insert.push_back((1 & 0x7F) | ((14 << 8) & 0x7F00));
	if (minPrec)
		to_insert.push_back(0);

	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, pui32Outputs - pShaderBytecodeOut->data(), &to_insert);

	to_insert.clear();
	to_insert.push_back((uint32_t)'P');

	int32_t _extra_tokens = 0;
	InsertBytes(pShaderBytecodeOut, shaderChunkHeaderSizei, pChunk_offsets, &_extra_tokens, shaderChunkHeaderSizei + (prev_chuncksize / 4) + extra_tokens + 1, &to_insert);


	return true;

}
bool PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(ShaderByteCode * pShaderBytecodeOutAutoScissor, int64_t shaderChunkHeaderSizei, vector<int64_t> *pChunk_offsets, uint32_t pui32Outputsi, int NumOutputs, const int minPrec, const int streams, int RTArrayIndex)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	uint32_t* pui32Outputs = pShaderBytecodeOutAutoScissor->data() + pui32Outputsi;
	//chunck size
	uint32_t prev_chuncksize = *(pShaderBytecodeOutAutoScissor->data() + shaderChunkHeaderSizei);

	uint32_t num_tokens_per_element = 6;
	uint32_t num_extra_elements = 2;
	uint32_t reg_token_offset = 4;

	*pui32Outputs += num_extra_elements;

	pui32Outputs++;
	pui32Outputs++;

	if (streams)
	{
		num_tokens_per_element++;
		reg_token_offset++;
	}

	if (minPrec)
		num_tokens_per_element++;

	uint32_t* pInsertPos = pui32Outputs;
	uint32_t firstOffset = *pInsertPos;
	uint32_t extra_bytes = num_extra_elements * num_tokens_per_element * 4;
	for (uint32_t i = 0; i < NumOutputs; ++i)
	{
		*pui32Outputs += extra_bytes + 4;
		*(pui32Outputs + reg_token_offset) += 1;
		pui32Outputs += num_tokens_per_element;
	}
	uint32_t endOfOutputsi = pui32Outputs - pShaderBytecodeOutAutoScissor->data();
	/*if (streams)
		to_insert.push_back(0);
	to_insert.push_back(firstOffset + extra_bytes);
	to_insert.push_back(0);
	to_insert.push_back(NAME_UNDEFINED);
	to_insert.push_back(3);
	to_insert.push_back(0);
	to_insert.push_back((1 & 0x7F) | ((14 << 8) & 0x7F00));
	if (minPrec)
		to_insert.push_back(0);*/

	if (streams)
		to_insert.push_back(0);
	to_insert.push_back(firstOffset + extra_bytes);
	to_insert.push_back(0);
	to_insert.push_back(NAME_UNDEFINED);
	to_insert.push_back(3);
	to_insert.push_back(0);
	to_insert.push_back(0xF);
	if (minPrec)
		to_insert.push_back(0);

	uint32_t insertPosi = pInsertPos - pShaderBytecodeOutAutoScissor->data();
	InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &extra_tokens, insertPosi, &to_insert);

	to_insert.clear();

	if (streams)
		to_insert.push_back(0);
	to_insert.push_back(prev_chuncksize + extra_bytes + 4);
	to_insert.push_back(1);
	to_insert.push_back(NAME_RENDER_TARGET_ARRAY_INDEX);
	to_insert.push_back(1);
	to_insert.push_back(RTArrayIndex + 1);
	to_insert.push_back((1 & 0x7F) | ((14 << 8) & 0x7F00));
	if (minPrec)
		to_insert.push_back(0);

	int32_t _extra_tokens = 0;
	InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &_extra_tokens, extra_tokens + endOfOutputsi, &to_insert);

	to_insert.clear();
	to_insert.push_back((uint32_t)'P');
	//to_insert.push_back((uint32_t)'P');

	int32_t __extra_tokens = 0;
	InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &__extra_tokens, shaderChunkHeaderSizei + (firstOffset / 4) + extra_tokens + _extra_tokens + 1, &to_insert);

	to_insert.clear();
	to_insert.push_back((uint32_t)'P');

	int32_t ___extra_tokens = 0;
	InsertBytes(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizei, pChunk_offsets, &___extra_tokens, shaderChunkHeaderSizei + prev_chuncksize / 4 + extra_tokens + _extra_tokens + __extra_tokens + 1, &to_insert);


	return true;

}
bool PatchD3D11ShaderDirectMode(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiInputSignature, int64_t * p_shaderChunkHeaderSizeiInputSignature1, int64_t * p_shaderChunkHeaderSizeiShader, vector<int64_t> *p_chunk_offsets_after_input_signature, vector<int64_t> *p_chunk_offsets_after_shader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32Inputs, uint32_t * *ppui32Inputs1, uint32_t * pNumInputs, uint32_t * pNumInputs1)//, int *p_output_index)//, const wchar_t *shaderType, std::map<UINT, UINT> *pBound2DTextures, bool *pStereoTex, bool *pStereoRes, bool *pStereoUAV)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;

	DXBCChunkHeader* pShaderChunkHeaderInputSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderInputSignature1 = nullptr;

	//DXBCChunkHeader *pShaderChunkHeaderOutputSignature = nullptr;
	//DXBCChunkHeader *pShaderChunkHeaderOutputSignature1 = nullptr;
	//DXBCChunkHeader *pShaderChunkHeaderOutputSignatureStream = nullptr;
	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_ISGN:
		{
			pShaderChunkHeaderInputSignature = chunk;
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			pShaderChunkHeaderInputSignature1 = chunk;
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		/*case FOURCC_OSGN:
		{
			pShaderChunkHeaderOutputSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			break;
		}
		case FOURCC_OSG1:
		{
			pShaderChunkHeaderOutputSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			break;
		}
		case FOURCC_OSG5:
			pShaderChunkHeaderOutputSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			break;*/
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			/*if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());*/
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			/*if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());*/
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	*(pui32CurrentTokeni)++;//Move to shader length
	*(pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());

	*p_shaderChunkHeaderSizeiInputSignature = (&pShaderChunkHeaderInputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiInputSignature1 = (&pShaderChunkHeaderInputSignature1->size - pShaderBytecodeOut->data());

	/**p_shaderChunkHeaderSizeiOutputSignature = (&pShaderChunkHeaderOutputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignature1 = (&pShaderChunkHeaderOutputSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignatureStream = (&pShaderChunkHeaderOutputSignatureStream->size - pShaderBytecodeOut->data());*/

	return true;

}
bool PatchD3D11ShaderDirectMode(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiInputSignature, int64_t * p_shaderChunkHeaderSizeiInputSignature1, int64_t * p_shaderChunkHeaderSizeiOutputSignature, int64_t * p_shaderChunkHeaderSizeiOutputSignature1, int64_t * p_shaderChunkHeaderSizeiOutputSignatureStream, int64_t * p_shaderChunkHeaderSizeiShader, vector<int64_t> *p_chunk_offsets_after_input_signature, vector<int64_t> *p_chunk_offsets_after_output_signature, vector<int64_t> *p_chunk_offsets_after_shader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32Outputs, uint32_t * *ppui32Outputs1, uint32_t * *ppui32OutputsStream, uint32_t * pNumOutputs, uint32_t * pNumOutputs1, uint32_t * pNumOutputsStream, uint32_t * *ppui32Inputs, uint32_t * *ppui32Inputs1, uint32_t * pNumInputs, uint32_t * pNumInputs1)//, int *p_output_index)//, const wchar_t *shaderType, std::map<UINT, UINT> *pBound2DTextures, bool *pStereoTex, bool *pStereoRes, bool *pStereoUAV)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;

	DXBCChunkHeader* pShaderChunkHeaderInputSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderInputSignature1 = nullptr;

	DXBCChunkHeader* pShaderChunkHeaderOutputSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderOutputSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderOutputSignatureStream = nullptr;
	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_ISGN:
		{
			pShaderChunkHeaderInputSignature = chunk;
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			pShaderChunkHeaderInputSignature1 = chunk;
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		case FOURCC_OSGN:
		{
			pShaderChunkHeaderOutputSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			break;
		}
		case FOURCC_OSG1:
		{
			pShaderChunkHeaderOutputSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			break;
		}
		case FOURCC_OSG5:
			pShaderChunkHeaderOutputSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());

	*p_shaderChunkHeaderSizeiInputSignature = (&pShaderChunkHeaderInputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiInputSignature1 = (&pShaderChunkHeaderInputSignature1->size - pShaderBytecodeOut->data());

	*p_shaderChunkHeaderSizeiOutputSignature = (&pShaderChunkHeaderOutputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignature1 = (&pShaderChunkHeaderOutputSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignatureStream = (&pShaderChunkHeaderOutputSignatureStream->size - pShaderBytecodeOut->data());

	return true;

}
bool PatchD3D11ShaderDirectMode(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiInputSignature, int64_t * p_shaderChunkHeaderSizeiInputSignature1, int64_t * p_shaderChunkHeaderSizeiOutputSignature, int64_t * p_shaderChunkHeaderSizeiOutputSignature1, int64_t * p_shaderChunkHeaderSizeiOutputSignatureStream, int64_t * p_shaderChunkHeaderSizeiShader, vector<int64_t>*p_chunk_offsets_after_input_signature, vector<int64_t>*p_chunk_offsets_after_output_signature, vector<int64_t>*p_chunk_offsets_after_shader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32Outputs, uint32_t * *ppui32Outputs1, uint32_t * *ppui32OutputsStream, uint32_t * pNumOutputs, uint32_t * pNumOutputs1, uint32_t * pNumOutputsStream, uint32_t * *ppui32Inputs, uint32_t * *ppui32Inputs1, uint32_t * pNumInputs, uint32_t * pNumInputs1, std::vector<unsigned int> *pChunkOrder)//, int *p_output_index)//, const wchar_t *shaderType, std::map<UINT, UINT> *pBound2DTextures, bool *pStereoTex, bool *pStereoRes, bool *pStereoUAV)
{
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;

	DXBCChunkHeader* pShaderChunkHeaderInputSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderInputSignature1 = nullptr;

	DXBCChunkHeader* pShaderChunkHeaderOutputSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderOutputSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderOutputSignatureStream = nullptr;
	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_ISGN:
		{
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderInputSignature = chunk;
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		}
		case FOURCC_ISG1:
		{
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderInputSignature1 = chunk;
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		}
		case FOURCC_OSGN:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderOutputSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG1:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderOutputSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG5:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderOutputSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
			pChunkOrder->emplace_back(chunk->fourcc);
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		default:
		{
			if (pShaderChunkHeaderInputSignature || pShaderChunkHeaderInputSignature1)
				p_chunk_offsets_after_input_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderOutputSignature || pShaderChunkHeaderOutputSignature1 || pShaderChunkHeaderOutputSignatureStream)
				p_chunk_offsets_after_output_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());

	*p_shaderChunkHeaderSizeiInputSignature = (&pShaderChunkHeaderInputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiInputSignature1 = (&pShaderChunkHeaderInputSignature1->size - pShaderBytecodeOut->data());

	*p_shaderChunkHeaderSizeiOutputSignature = (&pShaderChunkHeaderOutputSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignature1 = (&pShaderChunkHeaderOutputSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiOutputSignatureStream = (&pShaderChunkHeaderOutputSignatureStream->size - pShaderBytecodeOut->data());

	return true;
}
bool PatchD3D11ShaderDirectMode(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiSignature, int64_t * p_shaderChunkHeaderSizeiSignature1, int64_t * p_shaderChunkHeaderSizeiSignatureStream, int64_t * p_shaderChunkHeaderSizeiShader, vector<int64_t> *p_chunk_offsets_after_signature, vector<int64_t> *p_chunk_offsets_after_shader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32Outputs, uint32_t * *ppui32Outputs1, uint32_t * *ppui32OutputsStream, uint32_t * pNumOutputs, uint32_t * pNumOutputs1, uint32_t * pNumOutputsStream, std::vector<unsigned int> *pChunkOrder)//, int *p_output_index)//, const wchar_t *shaderType, std::map<UINT, UINT> *pBound2DTextures, bool *pStereoTex, bool *pStereoRes, bool *pStereoUAV)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignatureStream = nullptr;
	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_OSGN:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG1:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG5:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
			pChunkOrder->emplace_back(chunk->fourcc);
			if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
				p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		default:
			if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
				p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)

	//*ppui32CurrentToken++;//Move to shader length
	//*ppui32CurrentToken++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature = (&pShaderChunkHeaderSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature1 = (&pShaderChunkHeaderSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignatureStream = (&pShaderChunkHeaderSignatureStream->size - pShaderBytecodeOut->data());

	return true;

}
bool PatchD3D11ShaderDirectMode(ShaderByteCode* pShaderBytecodeOut, int64_t* p_shaderChunkHeaderSizeiSignature, int64_t* p_shaderChunkHeaderSizeiSignature1, int64_t* p_shaderChunkHeaderSizeiSignatureStream, int64_t* p_shaderChunkHeaderSizeiShader, vector<int64_t>* p_chunk_offsets_after_signature, vector<int64_t>* p_chunk_offsets_after_shader, int64_t* p_ui32ShaderLengthi, uint32_t* p_prevShaderLength, uint32_t* pui32FirstTokeni, uint32_t* pui32CurrentTokeni, uint32_t* pui32MajorVersion, uint32_t* pui32MinorVersion, uint32_t** ppui32Outputs, uint32_t** ppui32Outputs1, uint32_t** ppui32OutputsStream, uint32_t* pNumOutputs, uint32_t* pNumOutputs1, uint32_t* pNumOutputsStream, std::vector<unsigned int>* pChunkOrder, uint32_t** ppui32Inputs, uint32_t** ppui32Inputs1, uint32_t* pNumInputs, uint32_t* pNumInputs1)//, int *p_output_index)//, const wchar_t *shaderType, std::map<UINT, UINT> *pBound2DTextures, bool *pStereoTex, bool *pStereoRes, bool *pStereoUAV)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignatureStream = nullptr;

	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_ISGN:
		{
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		case FOURCC_OSGN:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG1:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG5:
			pChunkOrder->emplace_back(chunk->fourcc);
			pShaderChunkHeaderSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
			pChunkOrder->emplace_back(chunk->fourcc);
			if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
				p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		default:
			if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
				p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)

	//*ppui32CurrentToken++;//Move to shader length
	//*ppui32CurrentToken++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature = (&pShaderChunkHeaderSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature1 = (&pShaderChunkHeaderSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignatureStream = (&pShaderChunkHeaderSignatureStream->size - pShaderBytecodeOut->data());

	return true;

}
bool PatchD3D11ShaderDirectMode(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiShader, vector<int64_t>*p_chunk_offsets_after_shader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion)
{

	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_OSGN:
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG1:
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_OSG5:
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		default:
			if (pShaderChunkHeaderShader)
				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)

	//*ppui32CurrentToken++;//Move to shader length
	//*ppui32CurrentToken++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());

	return true;

}
bool InputOutputSignatureAndResourceDef(ShaderByteCode* pShaderBytecodeOut, int64_t* p_shaderChunkHeaderSizeiSignature, int64_t* p_shaderChunkHeaderSizeiSignature1, int64_t* p_shaderChunkHeaderSizeiSignatureStream, int64_t* p_shaderChunkHeaderSizeiResDef, int64_t* p_shaderChunkHeaderSizeiShader, int64_t* p_ui32ShaderLengthi, uint32_t* p_prevShaderLength, uint32_t* pui32FirstTokeni, uint32_t* pui32CurrentTokeni, uint32_t* pui32MajorVersion, uint32_t* pui32MinorVersion, uint32_t** ppui32Outputs, uint32_t** ppui32Outputs1, uint32_t** ppui32OutputsStream, uint32_t** ppui32ResDef, uint32_t* pNumOutputs, uint32_t* pNumOutputs1, uint32_t* pNumOutputsStream, uint32_t* pNumResDef, uint32_t** ppui32Inputs, uint32_t** ppui32Inputs1, uint32_t* pNumInputs, uint32_t* pNumInputs1)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignatureStream = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderResDef = nullptr;

	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_RDEF:
			pShaderChunkHeaderResDef = chunk;
			*ppui32ResDef = (uint32_t*)(chunk + 1);
			*pNumResDef = **ppui32ResDef;
			break;
		case FOURCC_ISGN:
		{
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		case FOURCC_OSGN:
		{
			pShaderChunkHeaderSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			break;
		}
		case FOURCC_OSG1:
		{
			pShaderChunkHeaderSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			break;
		}
		case FOURCC_OSG5:
			pShaderChunkHeaderSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			//if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
			//	p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			//if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
		//		p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
	//		if (pShaderChunkHeaderShader)
			///	p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
		//	LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature = (&pShaderChunkHeaderSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature1 = (&pShaderChunkHeaderSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignatureStream = (&pShaderChunkHeaderSignatureStream->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiResDef = (&pShaderChunkHeaderResDef->size - pShaderBytecodeOut->data());
	return true;
}
bool OutputSignatureAndResourceDef(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiSignature, int64_t * p_shaderChunkHeaderSizeiSignature1, int64_t * p_shaderChunkHeaderSizeiSignatureStream, int64_t * p_shaderChunkHeaderSizeiResDef, int64_t * p_shaderChunkHeaderSizeiShader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32Outputs, uint32_t * *ppui32Outputs1, uint32_t * *ppui32OutputsStream, uint32_t * *ppui32ResDef, uint32_t * pNumOutputs, uint32_t * pNumOutputs1, uint32_t * pNumOutputsStream, uint32_t * pNumResDef)
{
	//int64_t ui32ShaderLengthi;
	//uint32_t* pui32FirstToken = nullptr;
	//int64_t shaderChunkHeaderSizei;
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignature1 = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderSignatureStream = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderResDef = nullptr;
	//vector<int64_t> chunk_offsets;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_RDEF:
			pShaderChunkHeaderResDef = chunk;
			*ppui32ResDef = (uint32_t*)(chunk + 1);
			*pNumResDef = **ppui32ResDef;
			break;
		case FOURCC_OSGN:
		{
			pShaderChunkHeaderSignature = chunk;
			*ppui32Outputs = (uint32_t*)(chunk + 1);
			*pNumOutputs = **ppui32Outputs;
			break;
		}
		case FOURCC_OSG1:
		{
			pShaderChunkHeaderSignature1 = chunk;
			*ppui32Outputs1 = (uint32_t*)(chunk + 1);
			*pNumOutputs1 = **ppui32Outputs1;
			break;
		}
		case FOURCC_OSG5:
			pShaderChunkHeaderSignatureStream = chunk;
			*ppui32OutputsStream = (uint32_t*)(chunk + 1);
			*pNumOutputsStream = **ppui32OutputsStream;
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			//if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
			//	p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			//if (pShaderChunkHeaderSignature || pShaderChunkHeaderSignature1 || pShaderChunkHeaderSignatureStream)
		//		p_chunk_offsets_after_signature->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
	//		if (pShaderChunkHeaderShader)
			///	p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
		//	LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature = (&pShaderChunkHeaderSignature->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignature1 = (&pShaderChunkHeaderSignature1->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiSignatureStream = (&pShaderChunkHeaderSignatureStream->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiResDef = (&pShaderChunkHeaderResDef->size - pShaderBytecodeOut->data());
	return true;

}
bool ResourceDef(ShaderByteCode * pShaderBytecodeOut, int64_t * p_shaderChunkHeaderSizeiResDef, int64_t * p_shaderChunkHeaderSizeiShader, int64_t * p_ui32ShaderLengthi, uint32_t * p_prevShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion, uint32_t * *ppui32ResDef, uint32_t * pNumResDef)
{
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderResDef = nullptr;
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_RDEF:
			pShaderChunkHeaderResDef = chunk;
			*ppui32ResDef = (uint32_t*)(chunk + 1);
			*pNumResDef = **ppui32ResDef;
			break;
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiResDef = (&pShaderChunkHeaderResDef->size - pShaderBytecodeOut->data());
	return true;

}
bool ResourceDefInputSignature(ShaderByteCode* pShaderBytecodeOut, int64_t* p_shaderChunkHeaderSizeiResDef, int64_t* p_shaderChunkHeaderSizeiShader, int64_t* p_ui32ShaderLengthi, uint32_t* p_prevShaderLength, uint32_t* pui32FirstTokeni, uint32_t* pui32CurrentTokeni, uint32_t* pui32MajorVersion, uint32_t* pui32MinorVersion, uint32_t** ppui32ResDef, uint32_t* pNumResDef, uint32_t** ppui32Inputs, uint32_t** ppui32Inputs1, uint32_t* pNumInputs, uint32_t* pNumInputs1)
{
	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
	DXBCChunkHeader* pShaderChunkHeaderResDef = nullptr;

	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_RDEF:
			pShaderChunkHeaderResDef = chunk;
			*ppui32ResDef = (uint32_t*)(chunk + 1);
			*pNumResDef = **ppui32ResDef;
			break;
		case FOURCC_ISGN:
		{
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			pShaderChunkHeaderShader = chunk;
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
	*p_prevShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
	*p_shaderChunkHeaderSizeiResDef = (&pShaderChunkHeaderResDef->size - pShaderBytecodeOut->data());

	return true;

}
void PatchedShader(ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut)
{
	*BytecodeLengthOut = pShaderBytecodeOut->size() * 4;
	pShaderBytecodeOut->data()[6] = (uint32_t)*BytecodeLengthOut;
	LogDebug("Direct Mode Patching - shader patched, new size = %zu \n", *BytecodeLengthOut);
	uint32_t hash[4];
	dxbcHash(pShaderBytecodeOut->data() + 5, (uint32_t)(*BytecodeLengthOut - 20), &hash);
	pShaderBytecodeOut->data()[1] = hash[0];
	pShaderBytecodeOut->data()[2] = hash[1];
	pShaderBytecodeOut->data()[3] = hash[2];
	pShaderBytecodeOut->data()[4] = hash[3];
}
bool InitByteCode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode * pShaderBytecodeOut)
{
	pShaderBytecodeOut->reserve(BytecodeLengthIn / 4);
	const uint8_t* ptr = (uint8_t*)pShaderBytecodeIn;
	for (size_t i = 0; i < BytecodeLengthIn; i += 4)
		pShaderBytecodeOut->push_back(*(uint32_t*)(ptr + i));

	if (pShaderBytecodeOut->empty())
	{
		LogDebug("Direct Mode Patching - Got empty shader \n");
		return false;
	}
	return true;
}
bool AutoScissorPassthroughD3D11PS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, UINT vPosReg, UINT vPosIndex, std::vector<output_param> *pVSOutputSignature, bool psVPos)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut)) {
		LogDebug("Direct Mode Patching - failed to init byte code \n");
		return false;
	}

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiInputSignature;
	int64_t shaderChunkHeaderSizeiInputSignature1;

	vector<int64_t> chunk_offsets_after_input_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	//uint32_t* pui32FirstToken = nullptr;
	//uint32_t* pui32CurrentToken = nullptr;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;

	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
	{
		LogDebug("Direct Mode Patching -failed to parse bytecode \n");
		return false;
	}

	uint32_t svgInputs = 0;
	if (pui32Inputs)
	{
		pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
		if (!PatchShaderAutoScissorPS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, vPosReg, psVPos, &svgInputs))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
			return false;
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, vPosIndex, pVSOutputSignature, psVPos, svgInputs))
			return false;
	}

	if (pui32Inputs1)
	{
		pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
		if (!PatchShaderAutoScissorPS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, vPosReg, psVPos, &svgInputs))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
			return false;
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, vPosIndex, pVSOutputSignature, psVPos, svgInputs))
			return false;
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);

	return true;
}
bool AutoScissorPassthroughD3D11(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, UINT vPosReg, UINT vPosIndex, std::vector<output_param> *pVSOutputSignature, int inputVPosReg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	//if (shaderType[0] == 'p')
		//return AutoScissorPassthroughD3D11PS(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut, BytecodeLengthOut, pExistingInputSignature, VSOutputSignatureStartIndex, pVSOutputSignature);
	//return false;
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiInputSignature;
	int64_t shaderChunkHeaderSizeiInputSignature1;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_input_signature;
	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;

	int outputVPosReg = -1;
	uint32_t svgInputs = 0;

	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
		return false;

	if (!PatchShaderAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, vPosReg, inputVPosReg, &outputVPosReg))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
		return false;

	if (pui32Inputs)
	{
		pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, vPosIndex, pVSOutputSignature, inputVPosReg >= 0, svgInputs))
			return false;
	}

	if (pui32Inputs1)
	{
		pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, vPosIndex, pVSOutputSignature, inputVPosReg >= 0, svgInputs))
			return false;
	}

	if (pui32Outputs)
	{
		pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Inputsi, NumOutputs, 0, 0, vPosIndex, pVSOutputSignature, outputVPosReg >= 0, svgInputs))
			return false;
	}

	if (pui32Outputs1)
	{
		pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, vPosIndex, pVSOutputSignature, outputVPosReg >= 0, svgInputs))
			return false;
	}

	if (pui32OutputsStream)
	{
		pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
		if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, vPosIndex, pVSOutputSignature, outputVPosReg >= 0, svgInputs))
			return false;
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);

	return true;
}

bool PatchD3D11ShaderDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, ShaderByteCode * pShaderBytecodeOutHud, SIZE_T * BytecodeLengthOutHud, ShaderByteCode * pShaderBytecodeOutAutoScissor, SIZE_T * BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAV, int vPosReg, bool raster_transform_every_ret)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	std::vector<unsigned int> chunkOrder;

	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder))
		return false;

	if (RTArrayIndex >= 0)
	{
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, -1, nullptr, raster_transform_every_ret))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
							return false;
				}
			}
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, -1, nullptr, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
							return false;
				}
			}
		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, -1, nullptr, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
							return false;
				}
			}
		}
	}
	else
	{
		for (int i = (chunkOrder.size() - 1); i >= 0; i--)
		{
			switch (chunkOrder[i])
			{
			case FOURCC_SHDR:
			case FOURCC_SHEX:
				if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, -1, per_context_reg, containsTexture2DUAV, vPosReg, -1, nullptr, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
					return false;
				break;
			default:
				if (pShaderBytecodeOutAutoScissor)
				{
					if (pui32Outputs)
					{
						pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, 0, nullptr, true, 0))
							return false;
					}

					if (pui32Outputs1)
					{
						pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, 0, nullptr, true, 0))
							return false;
					}

					if (pui32OutputsStream)
					{
						pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, 0, nullptr, true, 0))
							return false;
					}
				}
			}
		}
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
	if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
		PatchedShader(pShaderBytecodeOutHud, BytecodeLengthOutHud);
	if (pShaderBytecodeOutAutoScissor)
		PatchedShader(pShaderBytecodeOutAutoScissor, BytecodeLengthOutAutoScissor);

	return true;
}
bool PatchD3D11ShaderDirectModeRasterizerHud(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, ShaderByteCode * pShaderBytecodeOutHud, SIZE_T * BytecodeLengthOutHud, ShaderByteCode * pShaderBytecodeOutAutoScissor, SIZE_T * BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAV, int vPosReg, int VertexIDIndex, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;

	int64_t shaderChunkHeaderSizeiInputSignature;
	int64_t shaderChunkHeaderSizeiInputSignature1;

	vector<int64_t> chunk_offsets_after_input_signature;

	std::vector<unsigned int> chunkOrder;

	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1, &chunkOrder))
		return false;

	if (RTArrayIndex >= 0)
	{
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0) {
						if (!PatchRasterizerShader(pShaderBytecodeOut, nullptr, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))
							return false;
						if (!PatchRasterizerShaderHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))
							return false;
					}
					else {
						if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))
							return false;
					}
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
							return false;
					break;
				default:
					/*if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() == 0)
						pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->end(), pShaderBytecodeOut->begin(), pShaderBytecodeOut->end());
					if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDIndex))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDIndex))
							return false;
					}*/
					break;
				}
			}
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
						return false;
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
							return false;
					break;
				default:
					/*if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() == 0)
						pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->end(), pShaderBytecodeOut->begin(), pShaderBytecodeOut->end());
					if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDIndex))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDIndex))
							return false;
					}*/
					break;
				}
			}
		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
						return false;
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
						if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOutHud, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
							return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
							return false;
					break;
				default:
					/*if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() == 0)
						pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->end(), pShaderBytecodeOut->begin(), pShaderBytecodeOut->end());
					if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDIndex))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDIndex))
							return false;
					}*/
					break;
				}
			}
		}
	}
	else
	{
		if (pui32Inputs)
			pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
		if (pui32Inputs1)
			pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
		for (int i = (chunkOrder.size() - 1); i >= 0; i--)
		{
			switch (chunkOrder[i])
			{
			case FOURCC_SHDR:
			case FOURCC_SHEX:
				if (!PatchRasterizerShader(pShaderBytecodeOut, pShaderBytecodeOutHud, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, -1, per_context_reg, containsTexture2DUAV, vPosReg, VertexIDIndex, pPosMatrixRelAddress, raster_transform_every_ret))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
					return false;
				break;
			case FOURCC_OSG1:
			case FOURCC_OSG5:
			case FOURCC_OSGN:
				if (pShaderBytecodeOutAutoScissor)
				{
					if (pui32Outputs)
					{
						pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, 0, nullptr, true, 0))
							return false;
					}

					if (pui32Outputs1)
					{
						pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, 0, nullptr, true, 0))
							return false;
					}

					if (pui32OutputsStream)
					{
						pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, 0, nullptr, true, 0))
							return false;
					}
				}
				break;
			default:
				/*if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() == 0)
					pShaderBytecodeOutHud->insert(pShaderBytecodeOutHud->end(), pShaderBytecodeOut->begin(), pShaderBytecodeOut->end());
				if (pui32Inputs)
				{
					if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDIndex))
						return false;
				}
				if (pui32Inputs1)
				{
					if (!PatchD3D11InputSignatureHud(pShaderBytecodeOutHud, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDIndex))
						return false;
				}*/
				break;
			}
		}
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
	if (pShaderBytecodeOutHud && pShaderBytecodeOutHud->size() > 0)
		PatchedShader(pShaderBytecodeOutHud, BytecodeLengthOutHud);
	if (pShaderBytecodeOutAutoScissor)
		PatchedShader(pShaderBytecodeOutAutoScissor, BytecodeLengthOutAutoScissor);

	return true;
}
bool PatchD3D11ShaderDirectModeHud(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAVs, int vPosReg, int VertexIDReg, PosMatrixRelAddress* pPosMatrixRelAddress, bool raster_transform_every_ret)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	std::vector<unsigned int> chunkOrder;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;

	int64_t shaderChunkHeaderSizeiInputSignature;
	int64_t shaderChunkHeaderSizeiInputSignature1;

	vector<int64_t> chunk_offsets_after_input_signature;


	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1, &chunkOrder))
		return false;

	if (RTArrayIndex >= 0)
	{
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShaderHud(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAVs, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
						return false;
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
						return false;
					break;
				default:
					/*if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDReg))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDReg))
							return false;
					}*/
					break;
				}
			}
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShaderHud(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAVs, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
						return false;
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
						return false;
					break;
				default:
					/*if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDReg))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDReg))
							return false;
					}*/
					break;
				}
			}
		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
			if (pui32Inputs)
				pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
			if (pui32Inputs1)
				pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchRasterizerShaderHud(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAVs, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
						return false;
					break;
				case FOURCC_OSG1:
				case FOURCC_OSG5:
				case FOURCC_OSGN:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
						return false;
					break;
				default:
					/*if (pui32Inputs)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDReg))
							return false;
					}
					if (pui32Inputs1)
					{
						if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDReg))
							return false;
					}*/
					break;
				}
			}
		}
	}
	else
	{
		if (pui32Inputs)
			pui32Inputsi = pui32Inputs - pShaderBytecodeOut->data();
		if (pui32Inputs1)
			pui32Inputs1i = pui32Inputs1 - pShaderBytecodeOut->data();
		for (int i = (chunkOrder.size() - 1); i >= 0; i--)
		{
			switch (chunkOrder[i])
			{
			case FOURCC_SHDR:
			case FOURCC_SHEX:
				if (!PatchRasterizerShaderHud(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, -1, per_context_reg, containsTexture2DUAVs, vPosReg, VertexIDReg, pPosMatrixRelAddress, raster_transform_every_ret))
					return false;
				break;
			case FOURCC_ISG1:
			case FOURCC_ISGN:
				/*if (pui32Inputs)
				{
					if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature, &chunk_offsets_after_input_signature, pui32Inputsi, NumInputs, 0, 0, VertexIDReg))
						return false;
				}
				if (pui32Inputs1)
				{
					if (!PatchD3D11InputSignatureHud(pShaderBytecodeOut, shaderChunkHeaderSizeiInputSignature1, &chunk_offsets_after_input_signature, pui32Inputs1i, NumInputs1, 1, 1, VertexIDReg))
						return false;
				}*/
				break;
			}
		}
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);

	return true;
}
bool PatchD3D11ShaderDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, ShaderByteCode * pShaderBytecodeOutAutoScissor, SIZE_T * BytecodeLengthOutAutoScissor, int RTArrayIndex, int per_context_reg, bool containsTexture2DUAV, int vPosReg)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	std::vector<unsigned int> chunkOrder;
	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder))
		return false;

	if (RTArrayIndex >= 0)
	{
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))//!passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
							return false;
				}
			}
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
							return false;
				}
			}
		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, RTArrayIndex, per_context_reg, containsTexture2DUAV, vPosReg))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
						return false;
					if (pShaderBytecodeOutAutoScissor)
						if (!PatchD3D11OutputSignatureAutoScissorAndRTArrayIndex(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
							return false;
				}
			}
		}
	}
	else
	{
		for (int i = (chunkOrder.size() - 1); i >= 0; i--)
		{
			switch (chunkOrder[i])
			{
			case FOURCC_SHDR:
			case FOURCC_SHEX:
				if (!PatchGSShader(pShaderBytecodeOut, pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, -1, per_context_reg, containsTexture2DUAV, vPosReg))
					return false;
				break;
			default:
				if (pShaderBytecodeOutAutoScissor)
				{
					if (pui32Outputs)
					{
						pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature, &chunk_offsets_after_output_signature, pui32Outputsi, NumOutputs, 0, 0, 0, nullptr, true, 0))
							return false;
					}

					if (pui32Outputs1)
					{
						pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignature1, &chunk_offsets_after_output_signature, pui32Outputs1i, NumOutputs1, 1, 1, 0, nullptr, true, 0))
							return false;
					}

					if (pui32OutputsStream)
					{
						pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
						if (!PatchD3D11SignatureAutoScissor(pShaderBytecodeOutAutoScissor, shaderChunkHeaderSizeiOutputSignatureStream, &chunk_offsets_after_output_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, 0, nullptr, true, 0))
							return false;
					}
				}
			}
		}
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
	if (pShaderBytecodeOutAutoScissor)
		PatchedShader(pShaderBytecodeOutAutoScissor, BytecodeLengthOutAutoScissor);

	return true;
}
static void PatchD3D11ShaderDirectModeUAV(ShaderByteCode * pShaderBytecodeOut, uint32_t ShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, int64_t shaderChunkHeaderSizei, vector<int64_t>*pChunk_offsets, int64_t ui32ShaderLengthi)
{
	Shader _shader;
	std::vector<patch> to_patch;
	std::vector<uint32_t> uavRegs;
	uint32_t insExtended = 0;
	std::vector<Operand1> operands;
	int32_t tempOffset = -1;
	uint32_t tempIndex = 0;
	int32_t startPos = -1;
	bool declarations = false;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	while (pui32CurrentToken < (pui32FirstToken + ShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				Declaration decl;
				switch (eOpcode)
				{
				case OPCODE_DCL_TEMPS:
					tempIndex = *(pui32CurrentToken + 1);
					tempOffset = (pui32CurrentToken + 1) - pShaderBytecodeOut->data();
					break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						//clear resource dimension
						*pui32CurrentToken &= ~0x0000f800;
						//upscale to array
						*pui32CurrentToken |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 11) & 0x0000f800);
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							uavRegs.emplace_back(decl.asOperands[x].ui32RegisterNumber);
						}
						//uavRegs.emplace_back(*(pui32CurrentToken + 2 + DecodeIsOperandExtended(*(pui32CurrentToken))));
						break;
					default:
						break;
					}
					break;
				default:
					break;
				}
			}
			else if (declarations)
			{
				if (startPos == -1)
					startPos = pui32CurrentToken - (*pShaderBytecodeOut).data();
				switch (eOpcode)
				{
				case OPCODE_LD_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && std::find(uavRegs.begin(), uavRegs.end(), operands[2].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					operands.clear();
					break;
				case OPCODE_STORE_UAV_TYPED:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					operands.clear();
					break;
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 2 && operands[0].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[0].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[1].operand - (*pShaderBytecodeOut).data()), operands[1] });
					operands.clear();
					break;
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insExtended, &operands);
					if (operands.size() >= 3 && operands[1].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW && std::find(uavRegs.begin(), uavRegs.end(), operands[1].operand_reg) != uavRegs.end())
						to_patch.push_back(patch{ PatchType::UAV, (uint32_t)(pui32CurrentToken - (*pShaderBytecodeOut).data()), ui32TokenLength, insExtended, operands, (uint32_t)(operands[2].operand - (*pShaderBytecodeOut).data()), operands[2] });
					operands.clear();
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}
	std::vector<uint32_t> toInsert;
	int32_t extraTokens = 0;
	int32_t diff = 0;
	int32_t _extraTokens = 0;
	if (to_patch.size() > 0)
	{
		for (int32_t x = (to_patch.size() - 1); x >= 0; x--)
		{
			patch* it = &to_patch[x];
			switch (it->type)
			{
			case PatchType::UAV:
				for (uint32_t i = 0; i < it->ins_extended; i++)
				{
					if (DecodeExtendedOpcodeType(*(pShaderBytecodeOut->data() + it->ins_index + i + 1)) == EXTENDED_OPCODE_RESOURCE_DIM)
					{
						switch (DecodeExtendedResourceDimension((*(pShaderBytecodeOut->data() + it->ins_index + i + 1))))
						{
						case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
							//clear resource dimension
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) &= ~0x000007C0;
							//upscale to array
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY << 6) & 0x000007C0);
							i = it->ins_extended;
							break;
						case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
							//clear resource dimension
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) &= ~0x000007C0;
							//upscale to array
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY << 6) & 0x000007C0);
							i = it->ins_extended;
						case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
							//clear resource dimension
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) &= ~0x000007C0;
							//upscale to array
							*(pShaderBytecodeOut->data() + it->ins_index + i + 1) |= ((RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY << 6) & 0x000007C0);
							i = it->ins_extended;
							break;
						default:
							break;
						}
					}
				}

				toInsert.emplace_back(OPCODE_MOV + ((3 + it->operand.num_tokens) << 24));
				toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_X | OPERAND_4_COMPONENT_MASK_Y) << 4) & 0x000000f0));
				toInsert.emplace_back(tempIndex);
				toInsert.insert(toInsert.end(), (*pShaderBytecodeOut).data() + it->op_index, (*pShaderBytecodeOut).data() + it->op_index + it->operand.num_tokens);

				//toInsert.emplace_back(OPCODE_MOV + (5 << 24));
				//toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
				//toInsert.emplace_back(tempIndex);
				//toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
				//toInsert.emplace_back(0);

				diff = 0;
				if (it->operand.num_tokens != 2)
				{
					diff = 2 - ((int32_t)it->operand.num_tokens);
					if (diff > 0)
						pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + it->op_index + it->operand.num_tokens, diff, 0);
					else
						pShaderBytecodeOut->erase(pShaderBytecodeOut->begin() + it->op_index + 2, pShaderBytecodeOut->begin() + it->op_index + it->operand.num_tokens);

					//clear ins length
					*((*pShaderBytecodeOut).data() + it->ins_index) &= ~0x7f000000;
					*((*pShaderBytecodeOut).data() + it->ins_index) |= (((it->ins_length + diff) << 24) & 0x7f000000);
				}
				*((*pShaderBytecodeOut).data() + it->op_index) = ((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | ((1 << 2) & 0x0000000c) | (((((OPERAND_4_COMPONENT_X) | (OPERAND_4_COMPONENT_Y << 2) | (OPERAND_4_COMPONENT_Z << 4) | (OPERAND_4_COMPONENT_Z << 6)) << 4) & 0x00000ff0));
				*((*pShaderBytecodeOut).data() + it->op_index + 1) = tempIndex;

				_extraTokens = 0;
				InsertBytes(pShaderBytecodeOut, &_extraTokens, it->ins_index, &toInsert);
				extraTokens += (_extraTokens + diff);
				toInsert.clear();
			}
		}
		toInsert.emplace_back(OPCODE_MOV + (5 << 24));
		toInsert.emplace_back(((OPERAND_TYPE_TEMP << 12) & 0x000ff000) | ((1 << 20) & 0x00300000) | (2 & 0x00000003) | (((OPERAND_4_COMPONENT_MASK_Z) << 4) & 0x000000f0));
		toInsert.emplace_back(tempIndex);
		toInsert.emplace_back(((OPERAND_TYPE_IMMEDIATE32 << 12) & 0x000ff000) | (1 & 0x00000003));
		toInsert.emplace_back(0);
		_extraTokens = 0;
		InsertBytes(pShaderBytecodeOut, &_extraTokens, startPos, &toInsert);
		extraTokens += _extraTokens;
		if (tempOffset >= 0)
			*(pShaderBytecodeOut->data() + tempOffset) += 1;
		else if (startPos >= 0)
		{
			pShaderBytecodeOut->insert(pShaderBytecodeOut->begin() + startPos, 2, 0);
			(*pShaderBytecodeOut)[startPos + 0] = OPCODE_DCL_TEMPS + (2 << 24);
			(*pShaderBytecodeOut)[startPos + 1] = 1;
			extraTokens += 2;
		}
		*(pShaderBytecodeOut->begin() + ui32ShaderLengthi) += extraTokens;

		LogDebug("Direct Mode Patching - extra_tokens - %i \n", extraTokens);
		int32_t extra_bytes = (extraTokens * 4);
		LogDebug("Direct Mode Patching - extra_bytes - %i \n", extra_bytes);
		*(pShaderBytecodeOut->begin() + shaderChunkHeaderSizei) += extra_bytes;
		for (auto it = begin(*pChunk_offsets); it != end(*pChunk_offsets); ++it) {
			uint32_t* offset = (pShaderBytecodeOut->begin() + (*it))._Ptr;
			*offset += extra_bytes;
			LogDebug("Direct Mode Patching - Chunk_offsets - %i \n", *offset);
		}
	}

}
bool ParseD3D11Shader(ShaderByteCode* pShaderBytecodeOut, uint32_t* p_ShaderLength, uint32_t* pui32FirstTokeni, uint32_t* pui32CurrentTokeni, uint32_t* pui32MajorVersion, uint32_t* pui32MinorVersion, uint32_t** ppui32Inputs, uint32_t** ppui32Inputs1, uint32_t* pNumInputs, uint32_t* pNumInputs1)
{
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_ISGN:
		{
			*ppui32Inputs = (uint32_t*)(chunk + 1);
			*pNumInputs = **ppui32Inputs;
			break;
		}
		case FOURCC_ISG1:
		{
			*ppui32Inputs1 = (uint32_t*)(chunk + 1);
			*pNumInputs1 = **ppui32Inputs1;
			break;
		}
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)

	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	return true;
}
bool ParseD3D11Shader(ShaderByteCode * pShaderBytecodeOut, uint32_t * p_ShaderLength, uint32_t * pui32FirstTokeni, uint32_t * pui32CurrentTokeni, uint32_t * pui32MajorVersion, uint32_t * pui32MinorVersion)
{
	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
	uint32_t i;
	uint32_t chunkCount;
	uint32_t* chunkOffsets;
	uint32_t* shaderChunk = 0;
	chunkOffsets = (uint32_t*)(pHeader + 1);
	chunkCount = pHeader->chunkCount;
	for (i = 0; i < chunkCount; ++i)
	{
		uint32_t offset = chunkOffsets[i];
		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
		switch (chunk->fourcc)
		{
		case FOURCC_SHDR:
		case FOURCC_SHEX:
		{
			shaderChunk = (uint32_t*)(chunk + 1);
			break;
		}
		default:
		{
			break;
		}
		}
	}
	if (!shaderChunk)
		return false;

	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
	*p_ShaderLength = shaderChunk[1];

	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);

	(*pui32CurrentTokeni)++;//Move to shader length
	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)

	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
	return true;

}
bool PatchD3D11ShaderDirectModeUAV(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	uint32_t ShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;
	uint32_t major_ver;
	uint32_t minor_ver;


	int64_t shaderChunkHeaderSizeiShader;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;

	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, &ui32ShaderLengthi, &ShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver))
		return false;

	PatchD3D11ShaderDirectModeUAV(pShaderBytecodeOut, ShaderLength, FirstTokeni, CurrentTokeni, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi);

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);

	return true;
}
bool PatchD3D11ShaderReplacementDirectMode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode * pShaderBytecodeOut, SIZE_T * BytecodeLengthOut, const wchar_t* shaderType, int RTArrayIndex, int per_context_reg, bool stereoTransform, int CBNumber, int maxTransform, bool containsTexture2DUAV, int vPosReg, bool raster_transform_every_ret)
{
	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
		return false;

	int64_t shaderChunkHeaderSizeiShader;
	int64_t shaderChunkHeaderSizeiSignature;
	int64_t shaderChunkHeaderSizeiSignature1;
	int64_t shaderChunkHeaderSizeiSignatureStream;
	vector<int64_t> chunk_offsets_after_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	std::vector<unsigned int> chunkOrder;
	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiSignature, &shaderChunkHeaderSizeiSignature1, &shaderChunkHeaderSizeiSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder))
		return false;

	if (RTArrayIndex >= 0)
	{
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, shaderType, RTArrayIndex, per_context_reg, stereoTransform, CBNumber, maxTransform, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature, &chunk_offsets_after_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
						return false;
				}
			}
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, shaderType, RTArrayIndex, per_context_reg, stereoTransform, CBNumber, maxTransform, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
						return false;
					break;
				default:
					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature1, &chunk_offsets_after_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
						return false;
				}
			}
		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
			for (int i = (chunkOrder.size() - 1); i >= 0; i--)
			{
				switch (chunkOrder[i])
				{
				case FOURCC_SHDR:
				case FOURCC_SHEX:
					if (!PatchShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, shaderType, RTArrayIndex, per_context_reg, stereoTransform, CBNumber, maxTransform, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
						return false;
					break;
				default:

					if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignatureStream, &chunk_offsets_after_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
						return false;
				}
			}
		}
	}
	else
	{
		if (!PatchShaderReplacement(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, FirstTokeni, CurrentTokeni, stereo_reg, shaderType, -1, per_context_reg, stereoTransform, CBNumber, maxTransform, containsTexture2DUAV, vPosReg, raster_transform_every_ret))
			return false;
	}

	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
	//if (pShaderBytecodeOutAutoScissor)
		//PatchedShader(pShaderBytecodeOutAutoScissor, BytecodeLengthOutAutoScissor);

	return true;
}
//bool PatchD3D11ShaderDirectMode(ShaderByteCode* pShaderBytecodeOut, int64_t* p_shaderChunkHeaderSizeiShader, vector<int64_t>* p_chunk_offsets_after_shader, int64_t* p_ui32ShaderLengthi, uint32_t* p_prevShaderLength, uint32_t* pui32FirstTokeni, uint32_t* pui32CurrentTokeni, uint32_t* pui32MajorVersion, uint32_t* pui32MinorVersion)
//{
//	DXBCChunkHeader* pShaderChunkHeaderShader = nullptr;
//	DXBCContainerHeader* pHeader = (DXBCContainerHeader*)pShaderBytecodeOut->data();
//	uint32_t i;
//	uint32_t chunkCount;
//	uint32_t* chunkOffsets;
//	uint32_t* shaderChunk = 0;
//	chunkOffsets = (uint32_t*)(pHeader + 1);
//	chunkCount = pHeader->chunkCount;
//	for (i = 0; i < chunkCount; ++i)
//	{
//		uint32_t offset = chunkOffsets[i];
//		DXBCChunkHeader* chunk = (DXBCChunkHeader*)((char*)pShaderBytecodeOut->data() + offset);
//		switch (chunk->fourcc)
//		{
//		case FOURCC_SHDR:
//		case FOURCC_SHEX:
//		{
//			pShaderChunkHeaderShader = chunk;
//			shaderChunk = (uint32_t*)(chunk + 1);
//			break;
//		}
//		default:
//		{
//			if (pShaderChunkHeaderShader)
//				p_chunk_offsets_after_shader->push_back(&chunkOffsets[i] - pShaderBytecodeOut->data());
//			LogDebug("Direct Mode Patching - orig chunk offsets %i \n", chunkOffsets[i]);
//			break;
//		}
//		}
//	}
//	if (!shaderChunk)
//		return false;
//
//	*pui32CurrentTokeni = shaderChunk - pShaderBytecodeOut->data();
//	*p_ui32ShaderLengthi = &shaderChunk[1] - pShaderBytecodeOut->data();
//	*p_prevShaderLength = shaderChunk[1];
//
//	*pui32MajorVersion = DecodeProgramMajorVersion(shaderChunk[0]);
//	*pui32MinorVersion = DecodeProgramMinorVersion(shaderChunk[0]);
//
//	(*pui32CurrentTokeni)++;//Move to shader length
//	(*pui32CurrentTokeni)++;//Move to after shader length (usually a declaration)
//	LogDebug("Direct Mode Patching - ui32ShaderLength = %u \n", *p_prevShaderLength);
//	*pui32FirstTokeni = shaderChunk - pShaderBytecodeOut->data();
//	*p_shaderChunkHeaderSizeiShader = (&pShaderChunkHeaderShader->size - pShaderBytecodeOut->data());
//	return true;
//
//}
//bool PatchD3D11ShaderStereoRegDirectMode(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, int stereo_reg, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int patch_stereo_reg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver))
//		return false;
//
//	if (!PatchShaderStereoReg(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, stereo_reg, patch_stereo_reg, per_context_reg))
//		return false;
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//
//	return true;
//}
//bool _PatchD3D11ShaderStereoRegDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	int64_t shaderChunkHeaderSizeiSignature;
//	int64_t shaderChunkHeaderSizeiSignature1;
//	int64_t shaderChunkHeaderSizeiSignatureStream;
//	vector<int64_t> chunk_offsets_after_signature;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	uint32_t* pui32Outputs = nullptr;
//	uint32_t* pui32Outputs1 = nullptr;
//	uint32_t* pui32OutputsStream = nullptr;
//
//	uint32_t pui32Outputsi;
//	uint32_t pui32Outputs1i;
//	uint32_t pui32OutputsStreami;
//
//	uint32_t NumOutputs;
//	uint32_t NumOutputs1;
//	uint32_t NumOutputsStream;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiSignature, &shaderChunkHeaderSizeiSignature1, &shaderChunkHeaderSizeiSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream))
//		return false;
//
//	if (pui32Outputs)
//	{
//		pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature, &chunk_offsets_after_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32Outputs1)
//	{
//		pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature1, &chunk_offsets_after_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32OutputsStream)
//	{
//		pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignatureStream, &chunk_offsets_after_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
//			return false;
//	}
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//	return true;
//}
//bool _PatchD3D11ShaderStereoRegDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver))
//		return false;
//
//	if (!PatchShaderStereoRegRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, -1, stereoReg, patch_stereo_reg, per_context_reg))
//		return false;
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//
//	return true;
//}
//bool PatchD3D11ShaderStereoRegDirectModeRasterizer(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (RTArrayIndex >= 0)
//		return _PatchD3D11ShaderStereoRegDirectModeRasterizer(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut, BytecodeLengthOut, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg);
//	else
//		return _PatchD3D11ShaderStereoRegDirectModeRasterizer(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut, BytecodeLengthOut, stereoReg, patch_stereo_reg, per_context_reg);
//
//}
//bool _PatchD3D11ShaderStereoRegDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	int64_t shaderChunkHeaderSizeiSignature;
//	int64_t shaderChunkHeaderSizeiSignature1;
//	int64_t shaderChunkHeaderSizeiSignatureStream;
//	vector<int64_t> chunk_offsets_after_signature;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	uint32_t* pui32Outputs = nullptr;
//	uint32_t* pui32Outputs1 = nullptr;
//	uint32_t* pui32OutputsStream = nullptr;
//
//	uint32_t pui32Outputsi;
//	uint32_t pui32Outputs1i;
//	uint32_t pui32OutputsStreami;
//
//	uint32_t NumOutputs;
//	uint32_t NumOutputs1;
//	uint32_t NumOutputsStream;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiSignature, &shaderChunkHeaderSizeiSignature1, &shaderChunkHeaderSizeiSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream))
//		return false;
//
//	if (pui32Outputs)
//	{
//		pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature, &chunk_offsets_after_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32Outputs1)
//	{
//		pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature1, &chunk_offsets_after_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32OutputsStream)
//	{
//		pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
//		if (!PatchShaderStereoRegGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignatureStream, &chunk_offsets_after_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
//			return false;
//	}
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//	return true;
//}
//bool _PatchD3D11ShaderStereoRegDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver))
//		return false;
//
//	if (!PatchShaderStereoRegGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, -1, stereoReg, patch_stereo_reg, per_context_reg))
//		return false;
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//
//	return true;
//}
//bool PatchD3D11ShaderStereoRegDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int patch_stereo_reg, int per_context_reg)
//{
//	if (RTArrayIndex >= 0)
//		return _PatchD3D11ShaderStereoRegDirectModeGS(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut, BytecodeLengthOut, RTArrayIndex, stereoReg, patch_stereo_reg, per_context_reg);
//	else
//		return _PatchD3D11ShaderStereoRegDirectModeGS(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut, BytecodeLengthOut, stereoReg, patch_stereo_reg, per_context_reg);
//
//}
//bool PatchD3D11ShaderReplacementDirectModeRasterizer(const void *pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode *pShaderBytecodeOut, SIZE_T *BytecodeLengthOut, int RTArrayIndex, int stereoReg, int per_context_reg)//, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	int64_t shaderChunkHeaderSizeiSignature;
//	int64_t shaderChunkHeaderSizeiSignature1;
//	int64_t shaderChunkHeaderSizeiSignatureStream;
//	vector<int64_t> chunk_offsets_after_signature;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	uint32_t* pui32Outputs = nullptr;
//	uint32_t* pui32Outputs1 = nullptr;
//	uint32_t* pui32OutputsStream = nullptr;
//
//	uint32_t pui32Outputsi;
//	uint32_t pui32Outputs1i;
//	uint32_t pui32OutputsStreami;
//
//	uint32_t NumOutputs;
//	uint32_t NumOutputs1;
//	uint32_t NumOutputsStream;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiSignature, &shaderChunkHeaderSizeiSignature1, &shaderChunkHeaderSizeiSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream))
//		return false;
//
//	if (pui32Outputs)
//	{
//		pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature, &chunk_offsets_after_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32Outputs1)
//	{
//		pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature1, &chunk_offsets_after_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32OutputsStream)
//	{
//		pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementRasterizer(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignatureStream, &chunk_offsets_after_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
//			return false;
//	}
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//	//if (pShaderBytecodeOutAutoScissor)
//		//PatchedShader(pShaderBytecodeOutAutoScissor, BytecodeLengthOutAutoScissor);
//	return true;
//}
//bool PatchD3D11ShaderReplacementDirectModeGS(const void* pShaderBytecodeIn, SIZE_T BytecodeLengthIn, ShaderByteCode* pShaderBytecodeOut, SIZE_T* BytecodeLengthOut, int RTArrayIndex, int stereoReg, int per_context_reg)
//{
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, pShaderBytecodeOut))
//		return false;
//
//	int64_t shaderChunkHeaderSizeiShader;
//	int64_t shaderChunkHeaderSizeiSignature;
//	int64_t shaderChunkHeaderSizeiSignature1;
//	int64_t shaderChunkHeaderSizeiSignatureStream;
//	vector<int64_t> chunk_offsets_after_signature;
//	vector<int64_t> chunk_offsets_after_shader;
//	int64_t ui32ShaderLengthi;
//	uint32_t prevShaderLength;
//	uint32_t* pui32FirstToken = nullptr;
//	uint32_t* pui32CurrentToken = nullptr;
//
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	uint32_t* pui32Outputs = nullptr;
//	uint32_t* pui32Outputs1 = nullptr;
//	uint32_t* pui32OutputsStream = nullptr;
//
//	uint32_t pui32Outputsi;
//	uint32_t pui32Outputs1i;
//	uint32_t pui32OutputsStreami;
//
//	uint32_t NumOutputs;
//	uint32_t NumOutputs1;
//	uint32_t NumOutputsStream;
//
//	if (!PatchD3D11ShaderDirectMode(pShaderBytecodeOut, &shaderChunkHeaderSizeiSignature, &shaderChunkHeaderSizeiSignature1, &shaderChunkHeaderSizeiSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &pui32FirstToken, &pui32CurrentToken, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream))
//		return false;
//
//	if (pui32Outputs)
//	{
//		pui32Outputsi = pui32Outputs - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature, &chunk_offsets_after_signature, pui32Outputsi, NumOutputs, 0, 0, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32Outputs1)
//	{
//		pui32Outputs1i = pui32Outputs1 - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignature1, &chunk_offsets_after_signature, pui32Outputs1i, NumOutputs1, 1, 1, RTArrayIndex))
//			return false;
//	}
//
//	if (pui32OutputsStream)
//	{
//		pui32OutputsStreami = pui32OutputsStream - pShaderBytecodeOut->data();
//		if (!PatchShaderReplacementGS(pShaderBytecodeOut, shaderChunkHeaderSizeiShader, &chunk_offsets_after_shader, ui32ShaderLengthi, prevShaderLength, pui32FirstToken, pui32CurrentToken, RTArrayIndex, stereoReg, per_context_reg))//, pUAVsRead, pUAVsWrite, pUAVsReadWrite))// !passthrough_eye ? -1 : major_ver >= 5 ? 31 : 15, shaderType))//, p_output_index))//, pBound2DTextures, shaderType, pStereoTex, pStereoRes, pStereoUAV))
//			return false;
//		if (!PatchD3D11OutputSignatureRTArrayIndex(pShaderBytecodeOut, shaderChunkHeaderSizeiSignatureStream, &chunk_offsets_after_signature, pui32OutputsStreami, NumOutputsStream, 0, 1, RTArrayIndex))
//			return false;
//	}
//
//	PatchedShader(pShaderBytecodeOut, BytecodeLengthOut);
//	return true;
//}
bool _ParseD3D11Shader(ShaderByteCode * pShaderBytecodeOut, uint32_t ShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, std::vector<UINT> *pUAVsRead, std::vector<UINT> *pUAVsWrite, std::vector<UINT> *pUAVsReadWrite)
{
	vector<Operand> insOperands;
	uint32_t slot;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	while (pui32CurrentToken < (pui32FirstToken + ShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			switch (eOpcode)
			{
			case OPCODE_LD_STRUCTURED:
			case OPCODE_LD_RAW:
			case OPCODE_LD_UAV_TYPED:
				slot = *(pui32CurrentToken + (ui32TokenLength - 1));
				if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) != pUAVsRead->end()) {
					pUAVsRead->emplace_back(slot);
					if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) == pUAVsWrite->end()) {
						for (std::vector<UINT>::iterator iter = pUAVsReadWrite->begin(); iter != pUAVsReadWrite->end(); ++iter)
						{
							if (*iter == slot)
							{
								pUAVsReadWrite->erase(iter);
								if (pUAVsReadWrite->size() == 0)
									return true;
								break;
							}
						}
					}
				}
				break;
			case OPCODE_STORE_STRUCTURED:
			case OPCODE_STORE_RAW:
			case OPCODE_STORE_UAV_TYPED:
				slot = *(pui32CurrentToken + (ui32TokenLength - 1));
				if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) != pUAVsWrite->end()) {
					pUAVsWrite->emplace_back(slot);
					if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) == pUAVsRead->end()) {
						for (std::vector<UINT>::iterator iter = pUAVsReadWrite->begin(); iter != pUAVsReadWrite->end(); ++iter)
						{
							if (*iter == slot)
							{
								pUAVsReadWrite->erase(iter);
								if (pUAVsReadWrite->size() == 0)
									return true;
								break;
							}
						}
					}
				}
				break;
			default:
				break;
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}
	return true;
}
//bool ParseD3D11Shader(const void * pShaderBytecodeIn, SIZE_T BytecodeLengthIn, const wchar_t * shaderType, std::vector<UINT>* pUAVsRead, std::vector<UINT>* pUAVsWrite, std::vector<UINT>* pUAVsReadWrite)
//{
//	ShaderByteCode shaderBytecode;
//	if (!InitByteCode(pShaderBytecodeIn, BytecodeLengthIn, &shaderBytecode))
//		return false;
//
//	uint32_t ShaderLength;
//	uint32_t FirstTokeni = 0;
//	uint32_t CurrentTokeni = 0;
//	uint32_t major_ver;
//	uint32_t minor_ver;
//
//	if (!ParseD3D11Shader(&shaderBytecode, &ShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver))
//		return false;
//
//	return _ParseD3D11Shader(&shaderBytecode, ShaderLength, FirstTokeni, CurrentTokeni, pUAVsRead, pUAVsWrite, pUAVsReadWrite);
//}
struct referencesSort {
	bool operator() (const std::set<uint32_t>* lhs, const std::set<uint32_t>* rhs) const {

		if ((*(lhs->begin())) < (*(rhs->begin()))) return true;
		if ((*(rhs->begin())) < (*(lhs->begin()))) return false;

		if (lhs->size() > rhs->size()) return true;
		if (rhs->size() > lhs->size()) return false;

		if (lhs->size() > 1)
		{
			for (uint32_t i = 1; i < lhs->size(); i++)
			{
				if (*(std::next(lhs->begin(), i)) < (*std::next(rhs->begin(), i))) return true;
				if (*(std::next(rhs->begin(), i)) < (*std::next(lhs->begin(), i))) return false;
			}
		}
		return false;
	}
};
static const std::set<uint32_t>* filterSet(std::map<uint32_t, std::set<const std::set<uint32_t>*, referencesSort>> *pReferences, std::vector<std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>>> *pCurrentSets)
{
	std::map<int32_t, std::vector<std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>>>> currentSetLowestRefCount;
	int32_t highestLowestRefCount = -1;
	for (auto it = pCurrentSets->begin(); it != pCurrentSets->end(); it++) {
		for (auto _it = it->second.begin(); _it != it->second.end(); _it++) {
			std::map<uint32_t, std::set<const std::set<uint32_t>*, referencesSort>> refCopy = *pReferences;
			for (auto __it = (*_it)->begin(); __it != (*_it)->end(); __it++)
				refCopy[(*__it)].erase((*_it));
			int32_t lowestRefCount = -1;
			for (auto ___it = refCopy.begin(); ___it != refCopy.end(); ___it++) {
				if (lowestRefCount == -1)
					lowestRefCount = ___it->second.size();
				else if (it->second.size() < lowestRefCount)
					lowestRefCount = ___it->second.size();
			}
			currentSetLowestRefCount[lowestRefCount].emplace_back((*it));
			if (highestLowestRefCount == -1)
				highestLowestRefCount = lowestRefCount;
			else if (highestLowestRefCount < lowestRefCount)
				highestLowestRefCount = lowestRefCount;
		}
	}
	std::vector<std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>>> filtered = currentSetLowestRefCount[highestLowestRefCount];
	if (filtered.size() == 1 || highestLowestRefCount < 2 || filtered.size() == pCurrentSets->size())
		return filtered.begin()->first;
	else {
		//std::vector<std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>>> next;
		//for (auto _filtered : filtered)
		//{
		//	std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>> _next = std::make_pair(_filtered.first, std::set<const std::set<uint32_t>*, referencesSort>());
		//	for (auto it = _filtered.second.begin(); it != _filtered.second.end(); it++) {
		//		for (auto _it = (*it)->begin(); _it != (*it)->end(); _it++) {
		//			std::set<const std::set<uint32_t>*, referencesSort> set = (*pReferences)[(*_it)];
		//			for (auto __it : set)
		//				_next.second.emplace(__it);
		//				//next[_filtered.first].emplace(__it);
		//		}
		//	}
		//	next.emplace_back(_next);
		//}
		std::map<uint32_t, std::set<const std::set<uint32_t>*, referencesSort>> references;
		for (auto it = filtered.begin(); it != filtered.end(); it++) {
			for (auto _it = it->second.begin(); _it != it->second.end(); _it++) {
				for (auto __it = (*_it)->begin(); __it != (*_it)->end(); __it++)
				{
					std::set<const std::set<uint32_t>*, referencesSort>* pSet = &references[(*__it)];
					pSet->emplace((*_it));
				}
			}
		}
		return filterSet(&references, &filtered);
	}
	//return nullptr;
}

static void _ShaderReflection(ShaderByteCode * pShaderBytecodeOut, uint32_t ShaderLength, uint32_t FirstTokeni, uint32_t CurrentTokeni, std::vector<UINT>*pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>*pUAVs, bool* pContainsTexture2DUAVs, int stereo_reg, int ini_reg, std::vector<UINT>* pOutputTargetRegs = nullptr, int* pOutputDepthReg = nullptr, bool* pUniformTarget = nullptr, bool* pUniformDepth = nullptr, int* pOutputMaxReg = nullptr, int* pOutputVPosReg = nullptr, std::unordered_map<MatrixBinding, std::set<uint32_t>>*pMatrices = nullptr, std::vector<uint32_t>*pCBsPossibleMatricesRelAddress = nullptr, PosMatrixRelAddress* pPosMatrixRelAddress = nullptr, bool* pVPosXYScaled = nullptr, MatrixBinding * pPosMatrix = nullptr, std::set<uint32_t> *pPosMatrixOffsets = nullptr, bool* pPosMatrixDP4 = nullptr, bool* pPosMatrixStandardPattern = nullptr, bool* pPosMatrixFound = nullptr, bool all_matrices_from_bytecode = false)
{
	Shader _shader;
	std::unordered_set<uint32_t> setPosComponents;
	//bool vPosMatrixFound = false;
	bool targetPossiblyNonUniform = false;
	std::vector<UINT> outputTargetRegs;
	UINT target_count = 0;
	std::unordered_set<uint32_t> uniform_reg;
	std::set<UINT> _boundTextures;
	std::map<UINT, UAVAccess> _uavs;
	vector<Operand1> insOperands;
	std::vector<PossibleMatrixDst> possibleMatrices;
	std::map<uint32_t, std::set<std::set<uint32_t>, parsedMatricesSort>> parsedMatrices;
	//std::unordered_map<PossibleMatrixDst, std::vector<PossibleMatrixSrc>> possibleMatricesRelAddress;
	std::unordered_set<uint32_t> parsedPossibleMatricesRelAddress;
	bool declarations = false;
	bool initOutputTargetRegs = false;
	//uint32_t slot;
	int32_t positionReg = -1;
	uint32_t reg = 0;
	//bump along to declarations
	//pui32CurrentToken += 2;
	uint32_t* pui32CurrentToken = pShaderBytecodeOut->data() + CurrentTokeni;
	uint32_t* pui32FirstToken = pShaderBytecodeOut->data() + FirstTokeni;
	while (pui32CurrentToken < (pui32FirstToken + ShaderLength))
	{
		const OPCODE_TYPE eOpcode = DecodeOpcodeType(*pui32CurrentToken);
		uint32_t ui32TokenLength;
		if (eOpcode == OPCODE_CUSTOMDATA)
		{
			//skip past custom data
			ui32TokenLength = pui32CurrentToken[1];
		}
		else {
			ui32TokenLength = DecodeInstructionLength(*pui32CurrentToken);
			if (is_declaration(eOpcode))
			{
				declarations = true;
				Declaration decl;
				switch (eOpcode)
				{
				case OPCODE_DCL_RESOURCE_STRUCTURED:
				case OPCODE_DCL_RESOURCE_RAW:
				case OPCODE_DCL_RESOURCE:
					/*switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DARRAY:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMSARRAY:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBEARRAY:
						*/
						//slot = *(pui32CurrentToken + (ui32TokenLength - 2));

					DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
					for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
					{
						if (decl.asOperands[x].ui32RegisterNumber != stereo_reg && decl.asOperands[x].ui32RegisterNumber != ini_reg)
							_boundTextures.emplace(decl.asOperands[x].ui32RegisterNumber);
					}
					break;
					//if (std::find(pBoundTextures->begin(), pBoundTextures->end(), slot) == pBoundTextures->end())
						//pBoundTextures->emplace_back(slot);
			//		break;
			//	default:
			//		break;
			//	}
			//	break;
				case OPCODE_DCL_UNORDERED_ACCESS_VIEW_TYPED:
					//case OPCODE_DCL_UNORDERED_ACCESS_VIEW_RAW:
					//case OPCODE_DCL_UNORDERED_ACCESS_VIEW_STRUCTURED:
					//if (pUAVs)
					//{
					switch (DecodeResourceDimension(*pui32CurrentToken))
					{
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2D:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURE2DMS:
					case RESOURCE_DIMENSION::RESOURCE_DIMENSION_TEXTURECUBE:
						if (pContainsTexture2DUAVs)
							*pContainsTexture2DUAVs = true;
						break;
					default:
						break;
					}
					//	}
					break;
				case OPCODE_DCL_OUTPUT_SIV:
					if (pPosMatrix)
					{
						if (DecodeOperandSpecialName(*(pui32CurrentToken + 3)) == NAME_POSITION)
							positionReg = *(pui32CurrentToken + 2);
					}
					if (pOutputMaxReg)
					{
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							
							if (decl.asOperands[x].ui32RegisterNumber >= *pOutputMaxReg)
								*pOutputMaxReg = (decl.asOperands[x].ui32RegisterNumber + 1);
						}
					}
					break;
				case OPCODE_DCL_OUTPUT:
					if (pOutputTargetRegs || pOutputMaxReg)
					{
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{
							if (pOutputTargetRegs)
							{
								LogInfo("reg - %i \n", decl.asOperands[x].ui32RegisterNumber);
								pOutputTargetRegs->emplace_back(decl.asOperands[x].ui32RegisterNumber);
							}
							if (pOutputMaxReg && decl.asOperands[x].ui32RegisterNumber >= *pOutputMaxReg)
								*pOutputMaxReg = (decl.asOperands[x].ui32RegisterNumber + 1);
						}
					}
					break;
				case OPCODE_DCL_OUTPUT_SGV:
					if (pOutputMaxReg)
					{
						DecodeDeclaration(&_shader, pui32CurrentToken, &decl);
						for (uint32_t x = 0; x < decl.ui32NumOperands; x++)
						{

							if (decl.asOperands[x].ui32RegisterNumber >= *pOutputMaxReg)
								*pOutputMaxReg = (decl.asOperands[x].ui32RegisterNumber + 1);
						}
					}
					break;
				default:
					break;
				}
			}
			else if (declarations)
			{
				if (!initOutputTargetRegs)
				{
					initOutputTargetRegs = true;
					if (pOutputTargetRegs)
						outputTargetRegs = *pOutputTargetRegs;
					target_count = outputTargetRegs.size();
				}
				//main shader instructions
				switch (eOpcode)
				{
				case OPCODE_LD_UAV_TYPED:
				case OPCODE_LD_STRUCTURED:
				case OPCODE_LD_RAW:
					if (pUAVs)
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands[insOperands.size() - 1].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW)
							_uavs[insOperands[insOperands.size() - 1].operand_reg] |= UAVAccess::Read;
						//if (std::find(pUAVsRead->begin(), pUAVsRead->end(), slot) == pUAVsRead->end())
							//pUAVsRead->emplace_back(slot);
						if (insOperands.size() > 0)
						{
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_TEMP)
								{
									if (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)))
									{
										uniform_reg.emplace(insOperands[0].operand_reg);
									}
									else
										uniform_reg.erase(insOperands[0].operand_reg);
								}
								else if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									bool uniform = (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)));
									std::vector<UINT>::iterator target = std::find(outputTargetRegs.begin(), outputTargetRegs.end(), insOperands[0].operand_reg);
									if (target != outputTargetRegs.end())// || outputDepthReg == insOperands[0].operand_reg)
									{
										if (uniform)
										{
											if (pUniformTarget)
											{
												outputTargetRegs.erase(target);
											}
											//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
											//{
											//	*pUniformDepth = true;
											//}
										}
										else
										{
											std::unordered_set<uint32_t>::iterator it = uniform_reg.find(insOperands[1].operand_reg);
											if (it != uniform_reg.end())
											{
												if (pUniformTarget)
												{
													outputTargetRegs.erase(target);
												}
												//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
												//{
												//	*pUniformDepth = true;
												//}
												//uniform_reg.erase(it);
											}
										}
									}
									if (!uniform && std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									{
										targetPossiblyNonUniform = true;
									}
								}
							}
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}else if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) || (pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_TEMP)
								{
									if (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)))
									{
										uniform_reg.emplace(insOperands[0].operand_reg);
									}else
										uniform_reg.erase(insOperands[0].operand_reg);
								}
								else if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									bool uniform = (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)));
									std::vector<UINT>::iterator target = std::find(outputTargetRegs.begin(), outputTargetRegs.end(), insOperands[0].operand_reg);
									if (target != outputTargetRegs.end())// || outputDepthReg == insOperands[0].operand_reg)
									{
										if (uniform)
										{
											if (pUniformTarget)
											{
												outputTargetRegs.erase(target);
											}
											//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
											//{
											//	*pUniformDepth = true;
											//}
										}
										else
										{
											std::unordered_set<uint32_t>::iterator it = uniform_reg.find(insOperands[1].operand_reg);
											if (it != uniform_reg.end())
											{
												if (pUniformTarget)
												{
													outputTargetRegs.erase(target);
												}
												//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
												//{
												//	*pUniformDepth = true;
												//}
												//uniform_reg.erase(it);
											}
										}
									}
									if (!uniform && std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									{
										targetPossiblyNonUniform = true;
									}
								}
							}
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}

					break;
				case OPCODE_IMM_ATOMIC_ALLOC:
				case OPCODE_IMM_ATOMIC_AND:
				case OPCODE_IMM_ATOMIC_CMP_EXCH:
				case OPCODE_IMM_ATOMIC_CONSUME:
				case OPCODE_IMM_ATOMIC_EXCH:
				case OPCODE_IMM_ATOMIC_IADD:
				case OPCODE_IMM_ATOMIC_IMAX:
				case OPCODE_IMM_ATOMIC_IMIN:
				case OPCODE_IMM_ATOMIC_OR:
				case OPCODE_IMM_ATOMIC_UMAX:
				case OPCODE_IMM_ATOMIC_UMIN:
				case OPCODE_IMM_ATOMIC_XOR:
					if (pUAVs)
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands[1].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW) {
							_uavs[insOperands[1].operand_reg] |= UAVAccess::Read;
							_uavs[insOperands[1].operand_reg] |= UAVAccess::Write;
						}
						if (insOperands.size() > 0)
						{
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}else if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) || (pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}
					break;
				case OPCODE_STORE_UAV_TYPED:
				case OPCODE_STORE_STRUCTURED:
				case OPCODE_STORE_RAW:
				case OPCODE_ATOMIC_AND:
				case OPCODE_ATOMIC_CMP_STORE:
				case OPCODE_ATOMIC_IADD:
				case OPCODE_ATOMIC_IMAX:
				case OPCODE_ATOMIC_IMIN:
				case OPCODE_ATOMIC_OR:
				case OPCODE_ATOMIC_UMAX:
				case OPCODE_ATOMIC_UMIN:
				case OPCODE_ATOMIC_XOR:
					if (pUAVs)
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands[0].type == OPERAND_TYPE_UNORDERED_ACCESS_VIEW)
							_uavs[insOperands[0].operand_reg] |= UAVAccess::Write;
						//slot = insOperands[0].operand_reg;
						//if (std::find(pUAVsWrite->begin(), pUAVsWrite->end(), slot) == pUAVsWrite->end())
						//	pUAVsWrite->emplace_back(slot);
						if (insOperands.size() > 0)
						{
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}
					else if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) || (pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}
					break;
				case OPCODE_MUL:
					//possible matrix
					if ((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if ((pUniformDepth || pUniformTarget))
						{
							if (insOperands.size() > 0)
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
						}
						ParseMatricesMul(&insOperands, &possibleMatrices, &parsedMatrices, positionReg, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);
						insOperands.clear();
					}
					else if ((pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
							{
								if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									targetPossiblyNonUniform = true;
							}
							else if (insOperands[0].type == OPERAND_TYPE_TEMP)
								uniform_reg.erase(insOperands[0].operand_reg);
						}
						insOperands.clear();
					}
					break;
				case OPCODE_MAD:
					//possible matrix
					if ((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if ((pUniformDepth || pUniformTarget))
						{
							if (insOperands.size() > 0)
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
						}
						ParseMatricesMad(&insOperands, &possibleMatrices, &parsedMatrices, positionReg, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);
						insOperands.clear();
					}
					else if ((pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
							{
								if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									targetPossiblyNonUniform = true;
							}
							else if (insOperands[0].type == OPERAND_TYPE_TEMP)
								uniform_reg.erase(insOperands[0].operand_reg);
						}
						insOperands.clear();
					}
					break;
				case OPCODE_ADD:
					//possible matrix
					if ((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if ((pUniformDepth || pUniformTarget))
						{
							if (insOperands.size() > 0)
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
						}
						ParseMatricesAdd(&insOperands, &possibleMatrices, &parsedMatrices, positionReg, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);
						insOperands.clear();
					}
					else if ((pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
							{
								if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									targetPossiblyNonUniform = true;
							}
							else if (insOperands[0].type == OPERAND_TYPE_TEMP)
								uniform_reg.erase(insOperands[0].operand_reg);
						}
						insOperands.clear();
					}
					break;
				case OPCODE_DP3:
				case OPCODE_DP4:
					//possible matrix
					if ((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) {
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if ((pUniformDepth || pUniformTarget))
						{
							if (insOperands.size() > 0)
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}
								else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
						}
						ParseMatricesDP4(&insOperands, &possibleMatrices, &parsedMatrices, &parsedPossibleMatricesRelAddress, pPosMatrixRelAddress, positionReg, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, pShaderBytecodeOut, &setPosComponents);
						insOperands.clear();
					}
					else if ((pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
							{
								if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
									targetPossiblyNonUniform = true;
							}
							else if (insOperands[0].type == OPERAND_TYPE_TEMP)
								uniform_reg.erase(insOperands[0].operand_reg);
						}
						insOperands.clear();
					}
					break;
					/*case OPCODE_DIV:
						if (pMatrices || (pPosMatrix && !(*pVPosMatrixFound))) {
							ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
							ParseMatricesDiv(&insOperands, &possibleMatrices, pMatrices, positionReg, pPosMatrix, pVPosMatrixFound);
							insOperands.clear();
						}
						break;*/
						//case OPCODE_MAD:
						//	//possible matrix
						//	if (pPosMatrix && !vPosMatrixFound) {
						//		ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						//		ParseVPosMatricesMAD(&insOperands, &possibleVPosMatrices, positionReg, pPosMatrix, &vPosMatrixFound);
						//		insOperands.clear();
						//	}
						//	break;
				case OPCODE_MOV:
					if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) || (pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if ((pUniformDepth || pUniformTarget))
						{
							if (insOperands[0].type == OPERAND_TYPE_TEMP)
							{
								std::vector<uint32_t> dstMaskComponents;
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
									dstMaskComponents.push_back(0);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
									dstMaskComponents.push_back(1);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
									dstMaskComponents.push_back(2);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
									dstMaskComponents.push_back(3);
								if (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || insOperands[1].type == OPERAND_TYPE_INPUT || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)))
								{
									uniform_reg.emplace(insOperands[0].operand_reg);
								}
								else
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							else if (insOperands[0].type == OPERAND_TYPE_OUTPUT) 
							{
								std::vector<uint32_t> dstMaskComponents;
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
									dstMaskComponents.push_back(0);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
									dstMaskComponents.push_back(1);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
									dstMaskComponents.push_back(2);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
									dstMaskComponents.push_back(3);
								bool uniform = (dstMaskComponents.size() == 4 && (insOperands[1].type == OPERAND_TYPE_IMMEDIATE32 || insOperands[1].type == OPERAND_TYPE_IMMEDIATE64 || (insOperands[1].type == OPERAND_TYPE_CONSTANT_BUFFER && insOperands[1].relAddress.size() == 0)));
								std::vector<UINT>::iterator target = std::find(outputTargetRegs.begin(), outputTargetRegs.end(), insOperands[0].operand_reg);
								if (target != outputTargetRegs.end())// || outputDepthReg == insOperands[0].operand_reg)
								{
									LogInfo("dstMaskComponents.size() - %i, insOperands[1].type - %i, insOperands[1].relAddress.size() - %i, pUniformTarget - %p\n", dstMaskComponents.size(), insOperands[1].type, insOperands[1].relAddress.size(), pUniformTarget);
									if (uniform)
									{
										if (pUniformTarget)
										{
											outputTargetRegs.erase(target);
											LogInfo("outputTargetRegs.size() - %i \n", outputTargetRegs.size());
										}
										//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
										//{
										//	*pUniformDepth = true;
										//}
									}
									else
									{
										std::unordered_set<uint32_t>::iterator it = uniform_reg.find(insOperands[1].operand_reg);
										if (it != uniform_reg.end())
										{
											if (pUniformTarget)
											{
												outputTargetRegs.erase(target);
											}
											//if (pUniformDepth && outputDepthReg == insOperands[0].operand_reg)
											//{
											//	*pUniformDepth = true;
											//}
											//uniform_reg.erase(it);
										}
									}
								}
								if (!uniform && std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
								{
									targetPossiblyNonUniform = true;
								}
							}
						}
						if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)))
						{
							if (insOperands.size() == 2)
							{
								std::vector<uint32_t> dstMaskComponents;
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
									dstMaskComponents.push_back(0);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
									dstMaskComponents.push_back(1);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
									dstMaskComponents.push_back(2);
								if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
									dstMaskComponents.push_back(3);
								bool vpos = false;
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT && insOperands[0].operand_reg == positionReg)
								{
									vpos = true;
									setPosComponents.insert(dstMaskComponents.begin(), dstMaskComponents.end());
								}
								if (vpos && insOperands[1].type == OPERAND_TYPE_TEMP)
								{
									bool updated = false;
									std::vector<uint32_t> sourceComponents = componentsOfSource(&insOperands[1]);
									std::vector<PossibleMatrixDst>::iterator itSrc = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst{ insOperands[1].type, insOperands[1].operand_reg });
									if (itSrc != possibleMatrices.end())
									{
										std::vector<PossibleMatrixDst>::iterator itDst = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst(OPERAND_TYPE_OUTPUT, insOperands[0].operand_reg));
										PossibleMatrixDst* pDst = nullptr;
										if (itDst != possibleMatrices.end()) {
											pDst = &(*itDst);
											for (uint32_t x = 0; x < dstMaskComponents.size(); x++)
											{
												std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator it = (*itSrc).components.find(componentOfSource(&insOperands[1], dstMaskComponents[x]));
												if (it != (*itSrc).components.end()) {
													std::vector<PossibleMatrixSrc>* pSources = &pDst->components[dstMaskComponents[x]];
													(*pSources) = it->second;
													updated = true;
												}
											}
										}
										else
										{
											PossibleMatrixDst dst = PossibleMatrixDst(OPERAND_TYPE_OUTPUT, insOperands[0].operand_reg);
											for (uint32_t x = 0; x < dstMaskComponents.size(); x++)
											{
												std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator it = (*itSrc).components.find(componentOfSource(&insOperands[1], dstMaskComponents[x]));
												if (it != (*itSrc).components.end()) {
													std::vector<PossibleMatrixSrc>* pSources = &dst.components[dstMaskComponents[x]];
													(*pSources) = it->second;
													updated = true;
												}
											}
											possibleMatrices.emplace_back(dst);
											pDst = &possibleMatrices[possibleMatrices.size() - 1];
										}
										if (updated && pDst->components.size() >= 2) {
											std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>> mapAnalysis;
											RegWrittenByPossibleMatrix(pDst, &mapAnalysis);
											VPos(&mapAnalysis, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound);
										}
									}
								}
								else {
									bool updated = false;
									if (insOperands[1].type == OPERAND_TYPE_TEMP)
									{
										std::vector<PossibleMatrixDst>::iterator itSrc = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst{ insOperands[1].type, insOperands[1].operand_reg });
										if (itSrc != possibleMatrices.end())
										{
											std::vector<PossibleMatrixDst>::iterator itDst = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst{ insOperands[0].type, insOperands[0].operand_reg });
											PossibleMatrixDst* pDst = nullptr;
											if (itDst != possibleMatrices.end())
											{
												pDst = &(*itDst);
												for (uint32_t x = 0; x < dstMaskComponents.size(); x++)
												{
													std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _itSrc = (*itSrc).components.find(componentOfSource(&insOperands[1], dstMaskComponents[x]));
													if (_itSrc != (*itSrc).components.end())
													{
														pDst->components[dstMaskComponents[x]] = _itSrc->second;
														updated = true;
													}
												}
											}
											else {
												PossibleMatrixDst dst = PossibleMatrixDst{ insOperands[0].type, insOperands[0].operand_reg };
												for (uint32_t x = 0; x < dstMaskComponents.size(); x++)
												{
													std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _itSrc = (*itSrc).components.find(componentOfSource(&insOperands[1], dstMaskComponents[x]));
													if (_itSrc != (*itSrc).components.end())
													{
														dst.components[dstMaskComponents[x]] = _itSrc->second;
														updated = true;
													}
												}
												possibleMatrices.emplace_back(dst);
												pDst = &possibleMatrices[possibleMatrices.size() - 1];
											}
											if (updated && pDst->components.size() >= 2) {

												std::unordered_map<uint32_t, std::unordered_set<MatrixAnalysis>> mapAnalysis;
												RegWrittenByPossibleMatrix(pDst, &mapAnalysis);
												for (auto analysis : mapAnalysis) {
													for (auto anal : analysis.second)
														PossibleMatrix(analysis.first, &anal, &parsedMatrices);
												}
											}
										}
									}
									else
									{
										std::vector<PossibleMatrixDst>::iterator itDst = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst{ insOperands[0].type, insOperands[0].operand_reg });
										if (itDst != possibleMatrices.end())
										{
											for (uint32_t i = 0; i < dstMaskComponents.size(); i++)
											{
												std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _itDst = itDst->components.find(dstMaskComponents[i]);
												if (_itDst != itDst->components.end())
												{
													itDst->components.erase(_itDst);
												}
											}
											if (itDst->components.size() == 0)
												possibleMatrices.erase(itDst);
										}
										
											/*if (insOperands.size() > 0)
										{
											std::vector<uint32_t> dstMaskComponents;
											if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
												dstMaskComponents.push_back(0);
											if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
												dstMaskComponents.push_back(1);
											if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
												dstMaskComponents.push_back(2);
											if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
												dstMaskComponents.push_back(3);*/
											//default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

										}
									//}
								}
							}
							else
							{
								if (insOperands.size() > 0)
								{
									std::vector<uint32_t> dstMaskComponents;
									if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
										dstMaskComponents.push_back(0);
									if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
										dstMaskComponents.push_back(1);
									if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
										dstMaskComponents.push_back(2);
									if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
										dstMaskComponents.push_back(3);
									default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

								}
							}
						}
						insOperands.clear();
					}
					break;
				default:
					if (((pMatrices && all_matrices_from_bytecode) || (pPosMatrix && setPosComponents.size() < 4)) || (pUniformDepth || pUniformTarget))
					{
						ParseInstructionOperands1(eOpcode, pui32CurrentToken, ui32TokenLength, &insOperands);
						if (insOperands.size() > 0)
						{
							if ((pUniformDepth || pUniformTarget))
							{
								if (insOperands[0].type == OPERAND_TYPE_OUTPUT)
								{
									if (std::find(pOutputTargetRegs->begin(), pOutputTargetRegs->end(), insOperands[0].operand_reg) != pOutputTargetRegs->end())
										targetPossiblyNonUniform = true;
								}else if (insOperands[0].type == OPERAND_TYPE_TEMP)
									uniform_reg.erase(insOperands[0].operand_reg);
							}
							std::vector<uint32_t> dstMaskComponents;
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_X)
								dstMaskComponents.push_back(0);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Y)
								dstMaskComponents.push_back(1);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_Z)
								dstMaskComponents.push_back(2);
							if (insOperands[0].write_mask & OPERAND_4_COMPONENT_MASK_W)
								dstMaskComponents.push_back(3);
							default(&insOperands, &dstMaskComponents, positionReg, &possibleMatrices, &parsedMatrices, pPosMatrix, pPosMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, &setPosComponents);

						}
						insOperands.clear();
					}
					break;
				}
			}
		}
		pui32CurrentToken = pui32CurrentToken + (ui32TokenLength > 0 ? ui32TokenLength : 1);
	}
	if (pUniformTarget)
		LogInfo(" target_count - %i, outputTargetRegs.size() = %i \n", target_count, outputTargetRegs.size());
	if (pUniformTarget && target_count > 0 && outputTargetRegs.size() == 0 && !targetPossiblyNonUniform)
		*pUniformTarget = true;
	if (pBoundTextures && _boundTextures.size() > 0)
		pBoundTextures->insert(pBoundTextures->begin(), _boundTextures.begin(), _boundTextures.end());
	if (pUAVs && _uavs.size() > 0)
		pUAVs->insert(pUAVs->begin(), _uavs.begin(), _uavs.end());
	if (pCBsPossibleMatricesRelAddress && parsedPossibleMatricesRelAddress.size() > 0)
		pCBsPossibleMatricesRelAddress->insert(pCBsPossibleMatricesRelAddress->begin(), parsedPossibleMatricesRelAddress.begin(), parsedPossibleMatricesRelAddress.end());
	if (pVPosXYScaled && pOutputVPosReg && *pOutputVPosReg >= 0)
	{
		for (uint32_t i = 0; i < 2; i++)
		{
			std::vector<PossibleMatrixDst>::iterator it = std::find(possibleMatrices.begin(), possibleMatrices.end(), PossibleMatrixDst{ OPERAND_TYPE_OUTPUT, (uint32_t)*pOutputVPosReg});
			if (it != possibleMatrices.end())
			{
				std::unordered_map<uint32_t, std::vector<PossibleMatrixSrc>>::iterator _it = it->components.find(i);
					//std::find(it->components.begin(), it->components.end(), i);
				if (_it != it->components.end())
				{
					*pVPosXYScaled = true;
					break;
				}
			}
			//it = possibleMatricesRelAddress.find(PossibleMatrixDst{ OPERAND_TYPE_OUTPUT, (uint32_t)*pOutputVPosReg, i });
			//if (it != possibleMatricesRelAddress.end())
			//{
			//	*pVPosXYScaled = true;
			//	break;
			//}
		}
	}
	//if (pUAVsWrite)
		//pUAVsWrite->insert(pUAVsWrite->begin(), _uavsWrite.begin(), _uavsWrite.end());
	if (pMatrices)
	{
		for (auto matrix : parsedMatrices)
		{
			while (matrix.second.size() > 0)
			{
				std::map<uint32_t, std::set<const std::set<uint32_t>*, referencesSort>> references;
				for (auto it = matrix.second.begin(); it != matrix.second.end(); it++) {
					for (auto _it = (*it).begin(); _it != (*it).end(); _it++) {
						std::set<const std::set<uint32_t>*, referencesSort>* pSet = &references[(*_it)];
						pSet->emplace(&(*it));
					}
				}
				std::vector<std::set<uint32_t>> toErase;
				int32_t lowestRefCount = -1;
				for (auto it = references.begin(); it != references.end(); it++) {
					if (lowestRefCount == -1)
						lowestRefCount = it->second.size();
					else if (it->second.size() < lowestRefCount)
						lowestRefCount = it->second.size();
				}
				//int32_t lowestAnalysisCount =-1;
				const std::set<uint32_t>* pSelectSet = nullptr;
				std::set<const std::set<uint32_t>*, referencesSort> currentSets;
				for (auto it = references.begin(); it != references.end(); it++) {
					if (it->second.size() == lowestRefCount)
					{
						for (auto _it : it->second)
							currentSets.emplace((_it));
					}
				}
				if (currentSets.size() == 1 || lowestRefCount == 1 || currentSets.size() == matrix.second.size())
					pSelectSet = (*currentSets.begin());
				else
				{
					std::vector<std::pair<const std::set<uint32_t>*, std::set<const std::set<uint32_t>*, referencesSort>>> currentSetsVec;
					for (auto currentSet : currentSets)
					{
						std::set<const std::set<uint32_t>*, referencesSort> set = { currentSet };
						currentSetsVec.emplace_back(std::make_pair(currentSet, set));
					}

					pSelectSet = filterSet(&references, &currentSetsVec);
				}
				(*pMatrices)[MatrixBinding((*(pSelectSet->begin())) * 16, matrix.first)] = *pSelectSet;// std::make_pair(matrix.first.second, *(pSelectSet));
				for (auto _it = pSelectSet->begin(); _it != pSelectSet->end(); _it++) {
					std::set<const std::set<uint32_t>*, referencesSort> set = references[(*_it)];
					//for (uint32_t i = 0; i < pVec->size(); i++)
					for (auto __it : set)
						toErase.emplace_back((*__it));
				}
				for (uint32_t i = 0; i < toErase.size(); i++)
					matrix.second.erase(toErase[i]);
			}
		}
	}
}
void ParseOutputSignature(ShaderByteCode * pShaderBytecode, int64_t shaderChunkHeaderSizei, uint32_t pui32i, int Num, const int minPrec, const int streams, std::vector<output_param>*pOutput_signature, int* pOutputVPosReg, int* pOutputVPosIndex, int* pOutputMaxReg, bool* pContainsRTArrayIndex)//, std::vector<UINT>* pTargetOutputs, int *pDepthOutput)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	uint32_t* pui32 = pShaderBytecode->data() + pui32i;
	//chunck size
	uint32_t prev_chuncksize = *(pShaderBytecode->data() + shaderChunkHeaderSizei);

	uint32_t num_tokens_per_element = 6;

	uint32_t element_name_offset = 0;
	uint32_t semantic_index_offset = 1;
	uint32_t sys_value_offset = 2;
	uint32_t component_offset = 3;
	uint32_t reg_token_offset = 4;
	uint32_t mask_offset = 5;

	uint32_t prevNumElements = *pui32;
	//*pui32 += num_extra_elements;

	pui32++;
	pui32++;

	//uint32_t insertPosi = pui32 - pShaderBytecode->data();
	uint32_t firstOffset = prevNumElements > 0 ? *pui32 : 8;

	std::vector<::byte> nameByteVec;
	uint32_t* pStartOfNames = pShaderBytecode->data() + shaderChunkHeaderSizei + (firstOffset / 4) + 1;
	for (uint32_t i = 0; i < ((prev_chuncksize - firstOffset) / 4); i++)
	{
		nameByteVec.push_back((*(pStartOfNames + i)) & 0xff);
		nameByteVec.push_back(((*(pStartOfNames + i)) >> 8) & 0xff);
		nameByteVec.push_back(((*(pStartOfNames + i)) >> 16) & 0xff);
		nameByteVec.push_back(((*(pStartOfNames + i)) >> 24) & 0xff);
	}
	if (streams)
	{
		num_tokens_per_element++;
		element_name_offset++;
		semantic_index_offset++;
		sys_value_offset++;
		component_offset++;
		reg_token_offset++;
		mask_offset++;
	}

	if (minPrec)
		num_tokens_per_element++;

	//uint32_t num_extra_bytes = num_tokens_per_element * num_extra_elements * 4;
	if (pOutputVPosReg)
		*pOutputVPosReg = -1;
	if (pOutputVPosIndex)
		*pOutputVPosIndex = -1;
	if (pOutputMaxReg)
		*pOutputMaxReg = -1;
	if (pContainsRTArrayIndex)
		*pContainsRTArrayIndex = false;
	uint32_t start_offset = *pui32;
	for (uint32_t i = 0; i < Num; ++i)
	{
		uint32_t sys_val = *(pui32 + sys_value_offset);
		uint32_t reg_val = *(pui32 + reg_token_offset);
		uint32_t mask_val = *(pui32 + mask_offset);

		//*pui32 += num_extra_bytes + 4;
		if ((pOutputVPosReg || pOutputVPosIndex) && sys_val == NAME_POSITION)
		{
			if (pOutputVPosIndex)
				*pOutputVPosIndex = i;
			if (pOutputVPosReg)
				*pOutputVPosReg = reg_val;
		}
		else if (pContainsRTArrayIndex && sys_val == NAME_RENDER_TARGET_ARRAY_INDEX)
			*pContainsRTArrayIndex = true;
		/*else if (pTargetOutputs && sys_val == D3D_NAME_TARGET)
		{
			pTargetOutputs->emplace_back(reg_val);
		}
		else if (pDepthOutput && sys_val == D3D_NAME_DEPTH)
		{
			*pDepthOutput = reg_val;
		}*/
	//	LogInfo("sys_val - %i \n", sys_val);

		if (pOutputMaxReg)
		{
			if ((int)(reg_val + 1) > *pOutputMaxReg)
				*pOutputMaxReg = reg_val + 1;
		}
		if (pOutput_signature)
		{
			UINT num_components = 0;
			switch (mask_val & 0xFF)
			{
			case 0xF:
				num_components = 4;
				break;
			case 0x7:
			case 0xE:
				num_components = 3;
				break;
			case 0x3:
			case 0xC:
				num_components = 2;
				break;
			default:
				num_components = 1;
				break;
			}

			std::string semanticName;
			for (uint32_t i = 0; i < nameByteVec.size(); i++)
			{
				::byte c = nameByteVec[(*pui32 - start_offset) + i];
				if (c == 0)
					break;
				semanticName.push_back(c);
			}
			output_param param = { semanticName, *(pui32 + semantic_index_offset), reg_val, (D3D_REGISTER_COMPONENT_TYPE)(*(pui32 + component_offset)), num_components, (D3D_NAME)sys_val, mask_val & 0xFF, (mask_val >> 8) & 0xff };
			//*(pui32 + mask_offset) |= (0x3 << 8);
		//*(pui32 + reg_token_offset) += 1;
		}
		pui32 += num_tokens_per_element;
	}
}

void ParseResourceDefinition(ShaderByteCode * pShaderBytecode, int64_t shaderChunkHeaderSizei, uint32_t pui32i, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> *pMatrixInfos)
{
	uint32_t* pui32 = pShaderBytecode->data() + pui32i;

	uint32_t constantBufferCount = *pui32;
	uint32_t resourceBindingCount = *(pui32 + 2);

	uint32_t offset_to_resource_binding_descriptions = *(pui32 + 3);

	pui32++;
	uint32_t offset_to_constant_buffer_descriptions = *pui32;

	pui32 += (offset_to_constant_buffer_descriptions / 4) - 1;

	//uint32_t number_of_cbs_since_last = 0;
	//uint32_t last_cb_bind = 0;
	//uint32_t last_cb_bind_point = 0;
	uint32_t* first_binding_desc = (pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (offset_to_resource_binding_descriptions / 4));

	std::unordered_map<std::string, uint32_t> cb_bind_points;
	for (uint32_t i = 0; i < constantBufferCount; i++)
	{
		uint32_t bind_point = *(first_binding_desc + (8 * i) + 5);
		std::string cbName;
		uint32_t cb_name_offset = *(first_binding_desc + (8 * i));
		uint32_t* cb_name = pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (cb_name_offset / 4);
		uint32_t n = 0;
		uint32_t remainder = (((float)cb_name_offset / 4.0f) - (cb_name_offset / 4)) * 4;
		while (true)
		{
			if (remainder < 1)
			{
				if (((*(cb_name + n)) & 0xff) == '\0')
					break;
				cbName.push_back((*(cb_name + n)) & 0xff);
			}
			if (remainder < 2)
			{
				if ((((*(cb_name + n)) >> 8) & 0xff) == '\0')
					break;
				cbName.push_back(((*(cb_name + n)) >> 8) & 0xff);
			}
			if (remainder < 3)
			{
				if ((((*(cb_name + n)) >> 16) & 0xff) == '\0')
					break;
				cbName.push_back(((*(cb_name + n)) >> 16) & 0xff);
			}

			if ((((*(cb_name + n)) >> 24) & 0xff) == '\0')
				break;
			cbName.push_back(((*(cb_name + n)) >> 24) & 0xff);
			remainder = 0;
			n++;
		}
		cb_bind_points[cbName] = bind_point;
	}
	for (uint32_t i = 0; i < constantBufferCount; i++)
	{

		std::string cbName;
		uint32_t cb_name_offset = *(pui32 + (6 * i));
		uint32_t* cb_name = pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (cb_name_offset / 4);
		uint32_t n = 0;
		uint32_t remainder = (((float)cb_name_offset / 4.0f) - (cb_name_offset / 4)) * 4;
		while (true)
		{
			if (remainder < 1)
			{
				if (((*(cb_name + n)) & 0xff) == '\0')
					break;
				cbName.push_back((*(cb_name + n)) & 0xff);
			}
			if (remainder < 2)
			{
				if ((((*(cb_name + n)) >> 8) & 0xff) == '\0')
					break;
				cbName.push_back(((*(cb_name + n)) >> 8) & 0xff);
			}
			if (remainder < 3)
			{
				if ((((*(cb_name + n)) >> 16) & 0xff) == '\0')
					break;
				cbName.push_back(((*(cb_name + n)) >> 16) & 0xff);
			}

			if ((((*(cb_name + n)) >> 24) & 0xff) == '\0')
				break;
			cbName.push_back(((*(cb_name + n)) >> 24) & 0xff);
			remainder = 0;
			n++;
		}

		uint32_t bind_point = cb_bind_points[cbName];

		uint32_t var_count = *(pui32 + (6 * i) + 1);
		uint32_t* first_var_description = (pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (*(pui32 + (6 * i) + 2) / 4));
		for (uint32_t x = 0; x < var_count; x++)
		{
			uint32_t var_name_offset = *(first_var_description + (x * 10));
			uint32_t* name = (pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (var_name_offset / 4));
			uint32_t cb_offset = *(first_var_description + (x * 10) + 1);
			uint32_t var_flags = *(first_var_description + (x * 10) + 3);
			if (var_flags == 2)
			{
				//used
				uint32_t var_type_offset = *(first_var_description + (x * 10) + 4);
				uint32_t* var_type = (pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (var_type_offset / 4));
				switch ((*var_type) & 0xFF)
				{
				case D3D_SVC_MATRIX_ROWS:
				case D3D_SVC_MATRIX_COLUMNS:
					//if (((*var_type >> (8)) & 0xFF) == 3 && ((*var_type >> (16)) & 0xFF) == 4 && ((*var_type >> (24)) & 0xFF) == 4)
					if (((*var_type >> (16)) & 0xFF) == 3 && (*(var_type + 1) & 0xFF) >= 3 && ((*(var_type + 1) >> (16)) & 0xFF) >= 3)
					{
						//floating point, 4x4
						//uint32_t* var_name = (pShaderBytecode->data() + shaderChunkHeaderSizei + 1 + (var_name_offset / 4));
						std::string matrixName;
						//std::vector<::byte> nameByteVec;
						uint32_t n = 0;
						uint32_t remainder = (((float)var_name_offset / 4.0f) - (var_name_offset / 4)) * 4;
						while (true)
						{
							if (remainder < 1)
							{
								if (((*(name + n)) & 0xff) == '\0')
									break;
								matrixName.push_back((*(name + n)) & 0xff);
							}
							if (remainder < 2)
							{
								if ((((*(name + n)) >> 8) & 0xff) == '\0')
									break;
								matrixName.push_back(((*(name + n)) >> 8) & 0xff);
							}
							if (remainder < 3)
							{
								if ((((*(name + n)) >> 16) & 0xff) == '\0')
									break;
								matrixName.push_back(((*(name + n)) >> 16) & 0xff);
							}

							if ((((*(name + n)) >> 24) & 0xff) == '\0')
								break;
							matrixName.push_back(((*(name + n)) >> 24) & 0xff);
							remainder = 0;
							n++;
						}
						/*for (uint32_t i = 0; i < nameByteVec.size(); i++)
						{
							byte c = nameByteVec[i];
							if (c == 0)
								break;
							matrixName.push_back(c);
						}*/
						//if (bind_point == -1)// && (last_cb_bind + number_of_cbs_since_last) < resourceBindingCount)
						//{
						//	// +current_res_bind_point + (i - last_cb_bind_point));
						//	//if ((*binding_desc + 1) == 0)
						//	//{
						//	//	//constant buffer
						//	//	bind_point = (*binding_desc + 5);
						//	//	last_cb_bind_point = i + 1;
						//	//	current_res_bind_point++;
						//	//}
						//	//else {
						//	uint32_t next_cb = last_cb_bind;
						//	uint32_t cb_count = number_of_cbs_since_last;
						//	while (true)
						//	{
						//		if (cb_count == 0)
						//		{
						//			if (*(first_binding_desc + (8 * next_cb) + 1) == 0)
						//				break;
						//		}
						//		else {
						//			if (*(first_binding_desc + (8 * next_cb) + 1) == 0)
						//				cb_count--;
						//		}
						//		next_cb++;
						//	}
						//	bind_point = *(first_binding_desc + (8 * next_cb) + 5);
						//	last_cb_bind = next_cb;
						//	number_of_cbs_since_last = 0;
						//	//last_cb_bind_point = i + 1;
						//	//current_res_bind_point++;
						//	//break;
						//	//}
						//}
						uint32_t arrSize = (*(var_type + 2) & 0xFF);
						if (arrSize > 0)
						{
							for (uint32_t ar = 0; ar < arrSize; ar++) {
								(*pMatrixInfos)[std::make_pair(bind_point, cb_offset)] = MatrixDef(matrixName, (*(var_type + 1) & 0xFF), ((*(var_type + 1) >> (16)) & 0xFF), arrSize);
								cb_offset += 64;
							}
						}
						else
							(*pMatrixInfos)[std::make_pair(bind_point, cb_offset)] = MatrixDef(matrixName, *(var_type + 1) & 0xFF, (*(var_type + 1) >> (16)) & 0xFF, 0);
						//pMatrices->push_back(MatrixInfo{matrixName, cb_offset, bind_point});
					}
					break;
				default:
					break;
				}
			}
		}
		//number_of_cbs_since_last++;
	}
}
void ParseInputSignature(ShaderByteCode * pShaderBytecode, uint32_t pui32i, int Num, const int minPrec, const int streams, int* pInputVPosReg, int* pInputMaxReg)
{
	int32_t extra_tokens = 0;
	vector<uint32_t> to_insert;
	uint32_t* pui32 = pShaderBytecode->data() + pui32i;
	//chunck size
	//uint32_t prev_chuncksize = *(pShaderBytecode->data() + shaderChunkHeaderSizei);

	uint32_t num_tokens_per_element = 6;
	uint32_t sys_value_offset = 2;
	uint32_t reg_token_offset = 4;

	pui32++;
	pui32++;

	if (streams)
	{
		num_tokens_per_element++;
		sys_value_offset++;
		reg_token_offset++;
	}

	if (minPrec)
		num_tokens_per_element++;

	//if (pInputVPosReg)
	if (pInputVPosReg)
		*pInputVPosReg = -1;
	if (pInputMaxReg)
		*pInputMaxReg = -1;
	for (uint32_t i = 0; i < Num; ++i)
	{
		//uint32_t sys_val = *(pui32 + sys_value_offset);
		//uint32_t reg_val = *(pui32 + reg_token_offset);
		if (pInputVPosReg)
		{
			if (*(pui32 + sys_value_offset) == NAME_POSITION)
				*pInputVPosReg = *(pui32 + reg_token_offset);
		}
		if (pInputMaxReg)
		{
			if (((int)*(pui32 + reg_token_offset) + 1) > *pInputMaxReg)
				*pInputMaxReg = *(pui32 + reg_token_offset) + 1;
		}
		pui32 += num_tokens_per_element;
	}
}
void DMShaderAnalyzer(const void* pShaderBytecode, SIZE_T BytecodeLength, std::unordered_map<MatrixBinding, MatrixInfo>*pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>*pMatrixDefs, std::vector<uint32_t>*pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding * pPosMatrix, MatrixInfo * pPosMatrixInfo, bool* pPosMatrixDP4, bool* pPosMatrixStandardPattern, bool* pPosMatrixFound, bool all_matrices_from_bytecode, int stereo_reg, int ini_reg, std::vector<UINT>*pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>*pUAVs, bool* pContainsTexture2DUAVs, std::vector<output_param>*pOutput_signature, int* pOutputVPosReg, int* pOutputVPosIndex, int* pOutputMaxReg, bool* pContainsRTArrayIndex, int* pInputMaxReg)
{
	ShaderByteCode shaderBytecode;
	if (!InitByteCode(pShaderBytecode, BytecodeLength, &shaderBytecode))
		return;

	int64_t shaderChunkHeaderSizeiShader;
	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;
	int64_t shaderChunkHeaderSizeiResDef;

	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	//uint32_t* pui32FirstToken = nullptr;
	//uint32_t* pui32CurrentToken = nullptr;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;
	uint32_t* pui32ResDef = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;
	uint32_t NumResDef;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;
	uint32_t pui32ResDefi;

	//std::vector<MatrixInfo> matrix_defs;
	//std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> matrix_defs;
	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;

	if (pPosMatrix)
	{
		if (pOutput_signature || pOutputVPosReg || pOutputVPosIndex || pOutputMaxReg)
		{
			/*if (pInputMaxReg)
			{
				if (!InputOutputSignatureAndResourceDef(&shaderBytecode, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiResDef, &shaderChunkHeaderSizeiShader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &pui32ResDef, &NumOutputs, &NumOutputs1, &NumOutputsStream, &NumResDef, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
				{
					LogDebug("ShaderAnalyzer - failed to parse input signature, output signature and resource def \n");
					return;
				}
				if (pui32Inputs)
				{
					pui32Inputsi = pui32Inputs - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0,  0, nullptr, pInputMaxReg);
				}

				if (pui32Inputs1)
				{
					pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, nullptr, pInputMaxReg);

				}
			}
			else {*/
				if (!OutputSignatureAndResourceDef(&shaderBytecode, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiResDef, &shaderChunkHeaderSizeiShader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &pui32ResDef, &NumOutputs, &NumOutputs1, &NumOutputsStream, &NumResDef))
				{
					LogDebug("ShaderAnalyzer - failed to parse output signature and resource def \n");
					return;
				}
			//}

			if (pui32ResDef)
			{
				pui32ResDefi = pui32ResDef - shaderBytecode.data();
				ParseResourceDefinition(&shaderBytecode, shaderChunkHeaderSizeiResDef, pui32ResDefi, pMatrixDefs);
			}
			if (pui32Outputs)
			{
				pui32Outputsi = pui32Outputs - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature, pui32Outputsi, NumOutputs, 0, 0, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);
			}

			if (pui32Outputs1)
			{
				pui32Outputs1i = pui32Outputs1 - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature1, pui32Outputs1i, NumOutputs1, 1, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);

			}

			if (pui32OutputsStream)
			{
				pui32OutputsStreami = pui32OutputsStream - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignatureStream, pui32OutputsStreami, NumOutputsStream, 0, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);
			}
		}
		else {
			/*if (pInputMaxReg)
			{
				if (!ResourceDefInputSignature(&shaderBytecode, &shaderChunkHeaderSizeiResDef, &shaderChunkHeaderSizeiShader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32ResDef, &NumResDef, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
				{
					LogDebug("ShaderAnalyzer - failed to parse resource def \n");
					return;
				}
				if (pui32Inputs)
				{
					pui32Inputsi = pui32Inputs - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0, 0, nullptr, pInputMaxReg);
				}

				if (pui32Inputs1)
				{
					pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, nullptr, pInputMaxReg);

				}
			}
			else {*/
				if (!ResourceDef(&shaderBytecode, &shaderChunkHeaderSizeiResDef, &shaderChunkHeaderSizeiShader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32ResDef, &NumResDef))
				{
					LogDebug("ShaderAnalyzer - failed to parse resource def \n");
					return;
				}
			//}
			if (pui32ResDef)
			{
				pui32ResDefi = pui32ResDef - shaderBytecode.data();
				ParseResourceDefinition(&shaderBytecode, shaderChunkHeaderSizeiResDef, pui32ResDefi, pMatrixDefs);
			}
		}
	}
	else {
		if (pOutput_signature || pOutputVPosReg || pOutputVPosIndex || pOutputMaxReg)
		{
			std::vector<unsigned int> chunkOrder;
			/*if (pInputMaxReg)
			{
				if (!PatchD3D11ShaderDirectMode(&shaderBytecode, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
				{
					LogDebug("ShaderAnalyzer - failed to parse shader \n");
					return;
				}
				if (pui32Inputs)
				{
					pui32Inputsi = pui32Inputs - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0, 0,  nullptr, pInputMaxReg);
				}

				if (pui32Inputs1)
				{
					pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, nullptr, pInputMaxReg);

				}
			}
			else {*/
				if (!PatchD3D11ShaderDirectMode(&shaderBytecode, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder))
				{
					LogDebug("ShaderAnalyzer - failed to parse shader \n");
					return;
				}
			//}

			if (pui32Outputs)
			{
				pui32Outputsi = pui32Outputs - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature, pui32Outputsi, NumOutputs, 0, 0, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);
			}

			if (pui32Outputs1)
			{
				pui32Outputs1i = pui32Outputs1 - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature1, pui32Outputs1i, NumOutputs1, 1, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);

			}

			if (pui32OutputsStream)
			{
				pui32OutputsStreami = pui32OutputsStream - shaderBytecode.data();
				ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignatureStream, pui32OutputsStreami, NumOutputsStream, 0, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , nullptr, nullptr);
			}
		}
		else
		{
			/*if (pInputMaxReg)
			{
				if (!ParseD3D11Shader(&shaderBytecode, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
				{
					LogDebug("ShaderAnalyzer - failed to parse shader \n");
					return;
				}
				if (pui32Inputs)
				{
					pui32Inputsi = pui32Inputs - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0, 0, nullptr, pInputMaxReg);
				}

				if (pui32Inputs1)
				{
					pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
					ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, nullptr, pInputMaxReg);

				}
			}
			else {*/
				if (!ParseD3D11Shader(&shaderBytecode, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver))
				{
					LogDebug("ShaderAnalyzer - failed to parse shader \n");
					return;
				}
			//}
		}
	}

	std::unordered_map<MatrixBinding, std::set<uint32_t>> matrixAnalysis;
	//MatrixBinding posMatrix;
	std::set<uint32_t> posMatrixOffsets;
	//bool posMatrixStandard = true;
	//bool posMatrixDP4 = false;
	//bool posMatrixFound = false;
	if (pBoundTextures || pUAVs || pMatrices || pPosMatrix)
	{
		if (pPosMatrix && pMatrices)
			_ShaderReflection(&shaderBytecode, prevShaderLength, FirstTokeni, CurrentTokeni, pBoundTextures, pUAVs, pContainsTexture2DUAVs, stereo_reg, ini_reg, nullptr, nullptr, nullptr, nullptr, pOutputMaxReg, pOutputVPosReg, &matrixAnalysis, pCBsPossibleMatricesRelAddress, pPosMatrixRelAddress, pVPosXYScaled, pPosMatrix, &posMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, all_matrices_from_bytecode);
		else if (pPosMatrix)
			_ShaderReflection(&shaderBytecode, prevShaderLength, FirstTokeni, CurrentTokeni, pBoundTextures, pUAVs, pContainsTexture2DUAVs, stereo_reg, ini_reg, nullptr, nullptr, nullptr, nullptr, pOutputMaxReg, nullptr, nullptr, nullptr, pPosMatrixRelAddress, nullptr, pPosMatrix, &posMatrixOffsets, pPosMatrixDP4, pPosMatrixStandardPattern, pPosMatrixFound, all_matrices_from_bytecode);
		else if (pMatrices)
			_ShaderReflection(&shaderBytecode, prevShaderLength, FirstTokeni, CurrentTokeni, pBoundTextures, pUAVs, pContainsTexture2DUAVs, stereo_reg, ini_reg, nullptr, nullptr, nullptr, nullptr, pOutputMaxReg, pOutputVPosReg, &matrixAnalysis, pCBsPossibleMatricesRelAddress, nullptr, pVPosXYScaled, nullptr, nullptr, nullptr, nullptr, nullptr, all_matrices_from_bytecode);
		else
			_ShaderReflection(&shaderBytecode, prevShaderLength, FirstTokeni, CurrentTokeni, pBoundTextures, pUAVs, pContainsTexture2DUAVs, stereo_reg, ini_reg, nullptr, nullptr, nullptr, nullptr, pOutputMaxReg);
	}
	//remove overlapping
	/*int32_t current_offset = -1;
	int32_t current_bind_point = -1;
	std::map<MatrixBinding, MatrixAnalysis>::iterator it;
	for (it = matrixAnalysis.begin(); it != matrixAnalysis.end();) {
		if (current_bind_point != it->first.mBufferBindPoint) {
			current_bind_point = it->first.mBufferBindPoint;
			current_offset = it->first.mMatrixOffset;
			++it;
		}
		else
		{
			if (it->first.mMatrixOffset < (current_offset + (16 * it->second.CBOffsets.size())))
				matrixAnalysis.erase(it++);
			else {
				current_offset = it->first.mMatrixOffset;
				++it;
			}
		}
	}*/

	if (pMatrixDefs->size() != matrixAnalysis.size()) {
		LogDebug("matrix_defs.size() != matrixAnalysis.size() \n");
		std::vector<std::string> printedNames;
		for (auto matrix_def : (*pMatrixDefs)) {
			if (matrix_def.second.arrCount > 0)
			{
				if (std::find(printedNames.begin(), printedNames.end(), matrix_def.second.name) == printedNames.end()) {
					LogDebug("matrix_def : %s contains array with size - %i \n", matrix_def.second.name.c_str(), matrix_def.second.arrCount);
					printedNames.emplace_back(matrix_def.second.name);
				}
			}

		}
	}
	std::vector<std::string> printedNames;
	if (pMatrixDefs->size() > 0 && gLogDebug)
	{
		LogDebug("matrix_defs \n");
		for (auto matrix : (*pMatrixDefs)) {
			if (std::find(printedNames.begin(), printedNames.end(), matrix.second.name) == printedNames.end()) {
				LogDebug("%s\n", matrix.second.name.c_str());
				printedNames.emplace_back(matrix.second.name);
			}
		}
	}
	if (pMatrixDefs->size() > 0 && (matrixAnalysis.size() > 0 || (pPosMatrixFound && *pPosMatrixFound)))
	{
		LogDebug("matrix_defs - %i, matrix_analysis - %i \n", pMatrixDefs->size(), matrixAnalysis.size());

		for (auto matrix : matrixAnalysis) {
			auto it = pMatrixDefs->find(std::make_pair(matrix.first.mBufferBindPoint, matrix.first.mMatrixOffset));// std::find(matrix_defs.begin(), matrix_defs.end(), std::make_pair(Matrix.mBufferBindPoint, Matrix.mMatrixOffset));
			//std::string matchedName = "";
			MatrixDef def;
			if (it != pMatrixDefs->end())
				def = it->second;
			else
				LogDebug("unable to match matrix def \n");
			(*pMatrices)[matrix.first] = MatrixInfo(&def, &matrix.second);
		}
		if (pPosMatrixFound && *pPosMatrixFound)
		{
			auto it = pMatrixDefs->find(std::make_pair(pPosMatrix->mBufferBindPoint, pPosMatrix->mMatrixOffset));
			//std::find(matrix_defs.begin(), matrix_defs.end(), std::make_pair(posMatrix.mBufferBindPoint, posMatrix.mMatrixOffset));
			//std::string matchedName = "";
			//*pVPosMatrixInfo = "";
			if (it != pMatrixDefs->end())
				*pPosMatrixInfo = MatrixInfo(&it->second, &posMatrixOffsets); //it->second;
			else
			{
				*pPosMatrixInfo = MatrixInfo(&posMatrixOffsets);
				LogDebug("unable to match vpos matrix def \n");
			}
			//*pPosMatrix = posMatrix;
		}
	}
	else if (matrixAnalysis.size() > 0 || (pPosMatrixFound && *pPosMatrixFound))
	{
		for (auto matrix : matrixAnalysis)
			(*pMatrices)[matrix.first] = MatrixInfo(&matrix.second);
		if (pPosMatrixFound && *pPosMatrixFound)
			*pPosMatrixInfo = MatrixInfo(&posMatrixOffsets);
		//*pPosMatrix = posMatrix;
	}

	LogDebug("ShaderAnalyzer, boundTextures - %i, boundUAVs - %i , vPosReg - %i \n", pBoundTextures ? pBoundTextures->size() : -1, pUAVs ? pUAVs->size() : -1, pOutputVPosReg ? *pOutputVPosReg : -1);
}
void DMShaderReflection(const void* pShaderBytecode, SIZE_T BytecodeLength, std::vector<UINT>*pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>*pUAVs, bool* pContainsTexture2DUAVs, int stereo_reg, int ini_reg, std::vector<UINT>* pOutputTargetRegs, int* pOutputDepthReg, bool* pUniformTarget, bool* pUniformDepth, int* pInputVPosReg, std::vector<output_param>*pOutput_signature, int* pOutputVPosReg, int* pOutputVPosIndex, int* pOutputMaxReg, bool* pContainsRTArrayIndex, int* pInputMaxReg)
{
	ShaderByteCode shaderBytecode;
	if (!InitByteCode(pShaderBytecode, BytecodeLength, &shaderBytecode))
		return;

	int64_t shaderChunkHeaderSizeiShader;

	int64_t shaderChunkHeaderSizeiInputSignature;
	int64_t shaderChunkHeaderSizeiInputSignature1;

	int64_t shaderChunkHeaderSizeiOutputSignature;
	int64_t shaderChunkHeaderSizeiOutputSignature1;
	int64_t shaderChunkHeaderSizeiOutputSignatureStream;

	vector<int64_t> chunk_offsets_after_input_signature;
	vector<int64_t> chunk_offsets_after_output_signature;
	vector<int64_t> chunk_offsets_after_shader;
	int64_t ui32ShaderLengthi;
	uint32_t prevShaderLength;
	//uint32_t* pui32FirstToken = nullptr;
	//uint32_t* pui32CurrentToken = nullptr;
	uint32_t FirstTokeni = 0;
	uint32_t CurrentTokeni = 0;

	uint32_t major_ver;
	uint32_t minor_ver;

	uint32_t* pui32Outputs = nullptr;
	uint32_t* pui32Outputs1 = nullptr;
	uint32_t* pui32OutputsStream = nullptr;

	uint32_t NumOutputs;
	uint32_t NumOutputs1;
	uint32_t NumOutputsStream;

	uint32_t pui32Outputsi;
	uint32_t pui32Outputs1i;
	uint32_t pui32OutputsStreami;

	uint32_t* pui32Inputs = nullptr;
	uint32_t* pui32Inputs1 = nullptr;

	uint32_t NumInputs;
	uint32_t NumInputs1;

	uint32_t pui32Inputsi;
	uint32_t pui32Inputs1i;
	if (pOutput_signature || pOutputVPosReg || pOutputVPosIndex || pOutputMaxReg || pOutputTargetRegs || pOutputDepthReg)// && (pInputVPosReg || pInputMaxReg))
	{
		if (!PatchD3D11ShaderDirectMode(&shaderBytecode, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
		{
			LogDebug("Shader Reflection - failed to parse shader \n");
			return;
		}

		if (pui32Inputs)
		{
			pui32Inputsi = pui32Inputs - shaderBytecode.data();
			ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0, 0, pInputVPosReg, pInputMaxReg);
		}
		if (pui32Inputs1)
		{

			pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
			ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, pInputVPosReg, pInputMaxReg);
		}
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature, pui32Outputsi, NumOutputs, 0, 0, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature1, pui32Outputs1i, NumOutputs1, 1, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);

		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignatureStream, pui32OutputsStreami, NumOutputsStream, 0, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);

		}
	}
	else if (pOutput_signature || pOutputVPosReg || pOutputVPosIndex || pOutputMaxReg)// || pOutputTargetRegs || pOutputDepthReg)
	{
		std::vector<unsigned int> chunkOrder;
		if (!PatchD3D11ShaderDirectMode(&shaderBytecode, &shaderChunkHeaderSizeiOutputSignature, &shaderChunkHeaderSizeiOutputSignature1, &shaderChunkHeaderSizeiOutputSignatureStream, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_output_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Outputs, &pui32Outputs1, &pui32OutputsStream, &NumOutputs, &NumOutputs1, &NumOutputsStream, &chunkOrder))
		{
			LogDebug("Shader Reflection - failed to parse shader \n");
			return;
		}
		if (pui32Outputs)
		{
			pui32Outputsi = pui32Outputs - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature, pui32Outputsi, NumOutputs, 0, 0, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);
		}

		if (pui32Outputs1)
		{
			pui32Outputs1i = pui32Outputs1 - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignature1, pui32Outputs1i, NumOutputs1, 1, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);

		}

		if (pui32OutputsStream)
		{
			pui32OutputsStreami = pui32OutputsStream - shaderBytecode.data();
			ParseOutputSignature(&shaderBytecode, shaderChunkHeaderSizeiOutputSignatureStream, pui32OutputsStreami, NumOutputsStream, 0, 1, pOutput_signature, pOutputVPosReg, pOutputVPosReg, pOutputMaxReg, pContainsRTArrayIndex);// , pOutputTargetRegs, pOutputDepthReg);

		}
		//ParseOutputSignature(&shaderBytecode, )
		//OutputSignature(pReflector, &shader_desc, pOutput_signature, pOutputVPosReg, pOutputVPosIndex, pOutputMaxReg, pContainsRTArrayIndex);
	}
	else if (pInputVPosReg || pInputMaxReg) {
		if (!PatchD3D11ShaderDirectMode(&shaderBytecode, &shaderChunkHeaderSizeiInputSignature, &shaderChunkHeaderSizeiInputSignature1, &shaderChunkHeaderSizeiShader, &chunk_offsets_after_input_signature, &chunk_offsets_after_shader, &ui32ShaderLengthi, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver, &pui32Inputs, &pui32Inputs1, &NumInputs, &NumInputs1))
		{
			LogDebug("Shader Reflection - failed to parse shader \n");
			return;
		}
		if (pui32Inputs)
		{
			pui32Inputsi = pui32Inputs - shaderBytecode.data();
			ParseInputSignature(&shaderBytecode, pui32Inputsi, NumInputs, 0, 0, pInputVPosReg, pInputMaxReg);
		}
		if (pui32Inputs1)
		{

			pui32Inputs1i = pui32Inputs1 - shaderBytecode.data();
			ParseInputSignature(&shaderBytecode, pui32Inputs1i, NumInputs1, 1, 1, pInputVPosReg, pInputMaxReg);
		}
		//InputSignature(pReflector, &shader_desc, pInputVPosReg);
	}
	else
	{
		if (!ParseD3D11Shader(&shaderBytecode, &prevShaderLength, &FirstTokeni, &CurrentTokeni, &major_ver, &minor_ver))
		{
			LogDebug("Shader Reflection - failed to parse shader \n");
			return;
		}
	}
	//if (pOutputDepthReg)
	//	LogInfo(" outputDepthReg - %i \n", *pOutputDepthReg);
	//if (pOutputTargetRegs)
	//	LogInfo(" outputTargetsReg.size() - %i \n", pOutputTargetRegs->size());
	_ShaderReflection(&shaderBytecode, prevShaderLength, FirstTokeni, CurrentTokeni, pBoundTextures, pUAVs, pContainsTexture2DUAVs, stereo_reg, ini_reg, pOutputTargetRegs, pOutputDepthReg, pUniformTarget, pUniformDepth, pOutputMaxReg);

	//if (pBoundUnorderedAccessViews && pOutputMerger)
		//_ShaderReflection(pReflector, &shader_desc, pBoundTextures, pOutput_signature, pBoundUnorderedAccessViews, pOutputMerger);
	//else
	//_ShaderReflection(pReflector, &shader_desc, pBoundTextures, pUAVs);


	//if (pOutput_signature || pOutputVPosReg || pOutputVPosIndex || pOutputMaxReg)
	//	OutputSignature(pReflector, &shader_desc, pOutput_signature, pOutputVPosReg, pOutputVPosIndex, pOutputMaxReg, pContainsRTArrayIndex);
	//if (pInputVPosReg)
	//	InputSignature(pReflector, &shader_desc, pInputVPosReg);
	//pReflector->Release();
	LogDebug("ShaderReflection, boundTextures - %i, boundUAVs - %i, vPosReg - %i \n", pBoundTextures ? pBoundTextures->size() : -1, pUAVs ? pUAVs->size() : -1, pOutputMaxReg ? *pOutputMaxReg : -1);
}