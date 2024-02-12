#include <d3d11_1.h>
//#include <unordered_map>
#include "HackerDevice.h"
#include "HackerContextDirectMode.h"
//DEFINE_GUID(IID_VertexShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe1);
//DEFINE_GUID(IID_PixelShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe2);
//DEFINE_GUID(IID_HullShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe3);
//DEFINE_GUID(IID_GeometryShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe4);
//DEFINE_GUID(IID_DomainShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe5);
//DEFINE_GUID(IID_ComputeShader,
//	0x83ffd841, 0xa5c9, 0x46f4, 0x81, 0x9, 0xbc, 0x25, 0x95, 0x58, 0xfe, 0xe6);
//struct bound_textures
//{
//	UINT BindPoint;
//	UINT BindCount;
//};
//class HackerDevice;

class HackerShader 
{
protected:
	ID3D11DeviceChild *mRealOrigShader;
	INT geo11Ref;
	ID3D11DeviceChild* wrappedShader;
public:
	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)(THIS) PURE;
	STDMETHOD_(ULONG, Release)(THIS) PURE;

	STDMETHOD_(void, GetDevice)(THIS_
	//virtual void STDMETHODCALLTYPE GetDevice(
		/* [annotation] */
		_Out_  ID3D11Device **ppDevice) PURE;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) PURE;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) PURE;

	STDMETHOD(SetPrivateDataInterface)(THIS_
	//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) PURE;

	HackerDevice *mHackerDevice;
	ID3D11DeviceChild *mOrigShader;
	ID3D11DeviceChild *mNonFixedShader;
	//ID3D11DeviceChild *mAutoScissorShader;

	bool mShaderFix;
	bool mShaderFixHLSL;
	bool mShaderRegexReloadPending;
	ID3DBlob* dm_pre_patched_bytecode;

	std::wstring mShaderType;
	std::string shaderModel;
	ID3D11ClassLinkage* linkage;
	ID3DBlob* byteCode;
	FILETIME timeStamp;
	ID3D11DeviceChild* replacement;
	bool found;
	bool deferred_replacement_candidate;
	bool deferred_replacement_processed;
	bool deferred_replacement_async_posted;
	std::wstring infoText;
	//bool mDMstereoTex;
	//bool mDMstereoRes;
	UINT64 mHash;
	std::vector<UINT> mBoundTextures;
	std::vector<UINT> mBoundTexturesOrig;
	std::vector<std::pair<UINT, UAVAccess>> mUAVs;
	std::vector<std::pair<UINT, UAVAccess>> mUAVsOrig;
	bool mContains2DUAV;
	void Delete();
	void ReleaseResources();
	ULONG AddRefGeo11();
	ULONG ReleaseGeo11();
	virtual bool CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte> *pPatched_bytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSize);
	bool PostShaderRegexDMPatching(bool all_dm, vector<::byte> *pPatched_bytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSize);
	virtual bool CopyToFixes(bool* pSuccess, string* pErrText, bool asm_enabled, std::wstring *pTagline);
	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, ID3DBlob *pBytecode, std::wstring* pTagline, const wchar_t *suffix);
	bool CopyToFixesFullname(bool *pSuccess, string *pErrText, bool asm_enabled, ID3DBlob *pBytecode, wchar_t *fullname);
	ShaderOverride *mShaderOverride;
	//virtual void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext) = 0;
	//virtual void SwitchPerEyeBuffer(HackerContext *pContext, ID3D11Buffer *pBuffer) = 0;
	//virtual void SetAutoScissorShader(HackerContext* pContext) = 0;
	//HackerShader(HackerDevice *pHackerDevice, ID3D11DeviceChild *pShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr);
	//HackerShader(HackerDevice *pHackerDevice, ID3D11DeviceChild *pShader, ID3D11DeviceChild *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr);
	HackerShader(HackerDevice *pHackerDevice, ID3D11DeviceChild *pShader, ID3D11DeviceChild *pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>> *pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);// , std::vector<UINT> *pUAVsRead = nullptr, std::vector<UINT> *pUAVsWrite = nullptr);
	//virtual void BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info) = 0;		
	//std::vector<UINT> mUAVsInput;
	//std::vector<UINT> mUAVsOutput;
	virtual ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) = 0;
	virtual ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) = 0;
	virtual ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) = 0;
	virtual ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) = 0;

	virtual bool RevertShader(HackerDevice* pDevice);
	virtual bool RevertShader(HackerDeviceDirectMode* pDevice);
};
class HackerOutputMergerShader : public HackerShader
{

public:

	ID3DBlob* mAutoScissorBytecode;
	bool mScissorRectShaderPermitted;
	HackerOutputMergerShader(HackerDevice* pHackerDevice, ID3D11DeviceChild* pShader, ID3D11DeviceChild* pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3DBlob* pAutoScissorBytecode, std::vector<UINT>* pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);
	//virtual void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext) {};
	//virtual void DeferredSetNonFixedShader(HackerContextDirectMode* pContext) {};
};
class HackerRasterizerShader : public HackerOutputMergerShader
{
public:
	std::size_t m_auto_scissor_output_signature_hash;
	int mVPosReg;
	int mVPosIndex;
	UINT mMaxReg;
	bool mContainsRTArrayIndex;
	std::vector<output_param> m_output_signature;
	
	HackerRasterizerShader(HackerDevice* pHackerDevice, ID3D11DeviceChild* pShader, ID3D11DeviceChild* pNonFixedShader, UINT64 hash, std::wstring shaderType, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT>* pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);

	bool CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize) override;
	bool PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize);
	//virtual void DeferredSetRealShader(HackerContext* pContext) = 0;
	//virtual void DeferredSetAutoScissorShader(HackerContext* pContext) = 0;
	//virtual void SetPerContextBuffer(HackerContextDirectMode* pContext) = 0;
//	virtual void DeferredSetTransformShader(HackerContextDirectMode* pContext) = 0;
	//virtual void DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext) = 0;
	//virtual bool ScissorRectShaderPermitted() = 0;
};
struct _CopiedMatrix
{
	bool has_copied_matrix;
	D3D11_COMPARISON_FUNC copied_matrix_depth_func;
	ID3D11Buffer* copied_matrix_buffer;
	int mMatrixHud;
	_CopiedMatrix() : has_copied_matrix(false), copied_matrix_depth_func(D3D11_COMPARISON_FUNC::D3D11_COMPARISON_LESS_EQUAL), copied_matrix_buffer(nullptr), mMatrixHud(-2) {};
};
struct CopiedMatrixRelAddress : _CopiedMatrix
{
	ID3D11UnorderedAccessView* mPosMatrixRelAddressUAV;
	ID3D11Buffer* mPosMatrixRelAddressStagingBuf;
	RelativeMatrix copied_rel_address_matrix;
	CopiedMatrixRelAddress() : _CopiedMatrix(), mPosMatrixRelAddressUAV(nullptr), mPosMatrixRelAddressStagingBuf(nullptr) {};
};
struct CopiedMatrix : _CopiedMatrix
{
	DirectX::XMFLOAT4X4 copied_matrix;
	CopiedMatrix() : _CopiedMatrix() {};
};
class HackerVertexShader : public ID3D11VertexShader, public HackerRasterizerShader
{
protected:
	void ReleaseResources();
private:
	ID3D11VertexShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
	//ID3D11Buffer *matrix_copied_buffer;
public:
	//bool possible_hud;
	ID3D11VertexShader *mHudShader;
	ID3DBlob* mHudBytecode;
	ID3D11VertexShader *mAutoScissorShader;
	
	//bool mFailedAutoScissorPatch;

	ID3D11VertexShader *mOrigShader;
	ID3D11VertexShader *mNonFixedShaderVS;
	ID3D11VertexShader* mNonTransformShader;
	//HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, UINT64 hash, bool shaderFix, std::unordered_map<std::string, buffer_info> *pMatrices, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);
	//HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);w

	HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, ID3D11VertexShader *pNonFixedShader, ID3D11VertexShader* pNonTransformShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11VertexShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param> *pOutputSignature, std::size_t *pAutoScissorOutput_signature_hash, std::size_t *pOutput_signature_hash, std::unordered_map<MatrixBinding, MatrixInfo>* pMatrices, std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash>* pMatrixDefs, std::vector<uint32_t>* pCBsPossibleMatricesRelAddress, PosMatrixRelAddress* pPosMatrixRelAddress, bool* pVPosXYScaled, MatrixBinding* pPosMatrix, MatrixInfo* pPosMatrixInfo, bool posMatrixDP4, bool posMatrixStandardPattern, bool posMatrixFound, int maxInputReg, ID3D11VertexShader *pHudShader = nullptr, ID3DBlob *pHudBytecode = nullptr, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>> *pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);// , ID3D11VertexShader *p_VS_DMPatched = nullptr);
	HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, ID3D11VertexShader *pNonFixedShader, ID3D11VertexShader* pNonTransformShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11VertexShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param> *pOutputSignature, std::size_t *pAutoScissorOutput_signature_hash, std::size_t *pOutput_signature_hash, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);// , ID3D11VertexShader *p_VS_DMPatched = nullptr);
	
	std::size_t m_output_signature_hash;
	std::unordered_map<MatrixBinding, MatrixInfo> m_matrices;
	std::unordered_map<std::pair<uint32_t, uint32_t>, MatrixDef, pair_hash> m_matrix_defs;
	bool mVPosXYScaled;
	std::vector<uint32_t> mCBPosRelAddressMatrices;
	//int mMatrixMulCount;
	int mIsHudShader;
	//std::unordered_map<HackerPixelShader*, std::pair<int, int>> mHudPassFail;
	//int mHudFail;
	MatrixBinding mPosMatrix;
	bool mPosMatrixFound;
	bool mPosMatrixDP4;
	bool mPosMatrixStandardPattern;
	//bool mCopyMatrixPermitted;
	MatrixInfo mPosMatrixInfo;
	PosMatrixRelAddress mPosMatrixRelAddress;

	CRITICAL_SECTION mCopiedMatricesCS;
	CRITICAL_SECTION mCopiedMatricesRelAddressCS;
	std::unordered_map<HackerPixelShader*, CopiedMatrix> mCopiedMatrices;
	std::unordered_map<HackerPixelShader*, CopiedMatrixRelAddress> mCopiedMatricesRelAddress;

	int maxInputReg;
//	CRITICAL_SECTION matrix_blacklisted_cs;
	//std::string matrix_blacklisted;
	//std::vector<std::size_t> m_output_signature_hashes;
	
	//std::vector<std::vector<output_param>> m_output_signatures;
	/*ID3D11GeometryShader *m_GS_PointList_Slice;
	ID3D11GeometryShader *m_GS_LineStrip_Slice;
	ID3D11GeometryShader *m_GS_LineAdjStrip_Slice;
	ID3D11GeometryShader *m_GS_TriangleStrip_Slice;
	ID3D11GeometryShader *m_GS_TriangleAdjStrip_Slice;
	ID3D11GeometryShader *m_GS_LineList_Slice;
	ID3D11GeometryShader *m_GS_LineAdjList_Slice;
	ID3D11GeometryShader *m_GS_TriangleList_Slice;
	ID3D11GeometryShader *m_GS_TriangleAdjList_Slice;*/

	//ID3D11VertexShader *m_VS_DMPatched;

	ID3D11GeometryShader *m_GS_PointList;
	ID3D11GeometryShader *m_GS_LineStrip;
	ID3D11GeometryShader *m_GS_LineAdjStrip;
	ID3D11GeometryShader *m_GS_TriangleStrip;
	ID3D11GeometryShader *m_GS_TriangleAdjStrip;
	ID3D11GeometryShader *m_GS_LineList;
	ID3D11GeometryShader *m_GS_LineAdjList;
	ID3D11GeometryShader *m_GS_TriangleList;
	ID3D11GeometryShader *m_GS_TriangleAdjList;
	//ID3D11Buffer* copy_matrix_buffer(buffer_info info, HackerContext *pContext);
	
	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;

	bool PostShaderRegexDMPatching(bool all_dm, vector<::byte> *pPatched_bytecode, ShaderByteCode *pBytecodeOut, SIZE_T *pBytecodeSize);
	//HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, ID3D11VertexShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::unordered_map<std::string, buffer_info> *pMatrices, ID3D11VertexShader *pHudShader = nullptr, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);// , ID3D11VertexShader *p_VS_DMPatched = nullptr);
	//HackerVertexShader(HackerDevice *pHackerDevice, ID3D11VertexShader *pVertexShader, ID3D11VertexShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);// , ID3D11VertexShader *p_VS_DMPatched = nullptr);
	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline) override;
	bool CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize) override;


	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode*pContext, DrawCallInfoDM* call_info);
	void BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	//void DeferredSetRealShader(HackerContext* pContext) override;
	//void DeferredSetAutoScissorShader(HackerContext* pContext) override;
	void SetPerContextBuffer(HackerContextDirectMode* pContext);
	//void SetAutoScissorShader(HackerContext* pContext) override;
	void DeferredSetHudShader(HackerContextDirectMode* pContext);
	void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetNonTransformShader(HackerContextDirectMode* pContext);
	void DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetTransformShader(HackerContextDirectMode* pContext);
	void DeferredSetReplacementShader(HackerContextDirectMode* pContext);
	void DeferredSetNonFixedShader(HackerContextDirectMode* pContext);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;
};
class HackerPixelShader : public ID3D11PixelShader, public HackerOutputMergerShader
{
protected:
	void ReleaseResources();
private:
	ID3D11PixelShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
public:
	//bool mScissorRectShaderPermitted;
	//bool mDMstereoUAV;
	ID3D11PixelShader *mOrigShader;
	ID3D11PixelShader *mNonFixedShaderPS;
	//bool vPos;
	//CRITICAL_SECTION csAutoScissorPatch;
	//bool mFailedAutoScissorPatch;
	ID3D11PixelShader *mAutoScissorShader;
	//ID3DBlob* mAutoScissorBytecode;
	//std::vector<ID3DBlob*> mAutoScissorDeferredBytecode;
	int mInputVPosReg;

	std::vector<UINT> mTargetRegs;
	int mDepthReg;
	bool mUniformTargets;
	bool mUniformDepth;
	//std::unordered_map<std::size_t, ID3D11PixelShader*>mAutoScissorShaders;
	//std::size_t m_input_signature_hash;
	//ID3D11PixelShader *mAutoScissorShader;
	//std::unordered_map<std::size_t, ID3D11PixelShader*>mAutoScissorShaders;
	//std::vector<output_param> m_input_signature;
	//bool mShaderFix;
	//HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader *pPixelShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, bool DMstereoUAV = false, std::map<UINT, UINT> *pBoundTextures = nullptr);// , std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);
	//HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader *pPixelShader, ID3D11PixelShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr);
	
	HackerPixelShader(HackerDevice *pHackerDevice, ID3D11PixelShader *pPixelShader, ID3D11PixelShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11PixelShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int inputVPosReg, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false, std::vector<UINT>* pOutputTargetRegs = nullptr, int outputDepthReg = -1, bool uniformTargets = false, bool uniformDepth = false);// , std::vector<UINT> *pUAVsRead = nullptr, std::vector<UINT> *pUAVsWrite = nullptr);
	/*std::size_t m_output_signature;

	ID3D11GeometryShader *m_GS_PointList;
	ID3D11GeometryShader *m_GS_LineStrip;
	ID3D11GeometryShader *m_GS_LineAdjStrip;
	ID3D11GeometryShader *m_GS_TriangleStrip;
	ID3D11GeometryShader *m_GS_TriangleAdjStrip;
	ID3D11GeometryShader *m_GS_LineList;
	ID3D11GeometryShader *m_GS_LineAdjList;
	ID3D11GeometryShader *m_GS_TriangleList;
	ID3D11GeometryShader *m_GS_TriangleAdjList;*/

	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;

	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline) override;
	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	void BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	//void SwitchPerEyeBuffer(HackerContext *pContext, ID3D11Buffer *pBuffer) override;
	//void SetAutoScissorShader(HackerContext* pContext) override;
	void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetOrigShader(HackerContextDirectMode* pContext);
	void DeferredSetReplacementShader(HackerContextDirectMode* pContext);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;
};
class HackerGeometryShader : public ID3D11GeometryShader, public HackerRasterizerShader
{
protected:
	void ReleaseResources();
private:
	ID3D11GeometryShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
public:
	ID3D11GeometryShader *mOrigShader;
	ID3D11GeometryShader *mNonFixedShaderGS;
	//bool vPos;
	//CRITICAL_SECTION csAutoScissorPatch;
	//bool mFailedAutoScissorPatch;
	ID3D11GeometryShader *mAutoScissorShader;
	//ID3DBlob* mAutoScissorBytecode;

	//std::size_t m_auto_scissor_output_signature_hash;
	//UINT mVPosReg;
	//UINT mVPosIndex;
	//UINT mMaxReg;
	//std::vector<output_param> m_output_signature;
	//std::vector<ID3DBlob*> mAutoScissorDeferredBytecode;
	//int mInputVPosReg;
	//std::unordered_map<std::size_t, ID3D11GeometryShader *>mAutoScissorShaders;
	//std::vector<output_param> m_input_output_signature;
	//bool mShaderFix;
	//HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader *pGeometryShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr);
	//HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader *pGeometryShader, ID3D11GeometryShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr);
	
	HackerGeometryShader(HackerDevice *pHackerDevice, ID3D11GeometryShader *pGeometryShader, ID3D11GeometryShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11GeometryShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);// , std::vector<UINT> *pUAVsRead = nullptr, std::vector<UINT> *pUAVsWrite = nullptr);

	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;

	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline) override;
	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	void BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	//void SwitchPerEyeBuffer(HackerContext *pContext, ID3D11Buffer *pBuffer) override;
	//void DeferredSetRealShader(HackerContext* pContext) override;
	//void DeferredSetAutoScissorShader(HackerContext* pContext) override;
	void SetPerContextBuffer(HackerContextDirectMode* pContext);
	//void SetAutoScissorShader(HackerContext* pContext) override;

	//void DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext);
	//void DeferredSetTransformShader(HackerContextDirectMode* pContext);

	void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetOrigShader(HackerContextDirectMode* pContext);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;

};
class HackerHullShader : public ID3D11HullShader, public HackerOutputMergerShader
{
protected:
	void ReleaseResources();
private:
	ID3D11HullShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
public:
	ID3D11HullShader *mOrigShader;
	ID3D11HullShader *mNonFixedShaderHS;
	//bool vPos;
	//CRITICAL_SECTION csAutoScissorPatch;
	//bool mFailedAutoScissorPatch;
	ID3D11HullShader *mAutoScissorShader;
	//ID3DBlob* mAutoScissorBytecode;

	//std::size_t m_auto_scissor_output_signature_hash;
	//UINT mVPosReg;
	//UINT mVPosIndex;
	//UINT mMaxReg;
	//std::vector<output_param> m_output_signature;
	//std::vector<ID3DBlob*> mAutoScissorDeferredBytecode;
	//int mInputVPosReg;
	//bool mOutputVPos;
	//std::unordered_map<std::size_t, ID3D11HullShader *>mAutoScissorShaders;
	//bool mShaderFix;
	//HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader *pHullShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr);
	//HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader *pHullShader, ID3D11HullShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);
	

	HackerHullShader(HackerDevice* pHackerDevice, ID3D11HullShader* pHullShader, ID3D11HullShader* pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride* pShaderOverride, std::wstring* pinfoText, bool scissorRectShaderPermitted, ID3D11HullShader* pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, std::vector<UINT>* pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);

	//HackerHullShader(HackerDevice *pHackerDevice, ID3D11HullShader *pHullShader, ID3D11HullShader *pNonFixedShader, UINT64 hash, bool shaderFix, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11HullShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, bool contains2DUAV = false, std::size_t *pOutput_signature_hash = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);

	std::size_t m_output_signature_hash;
	//std::vector<output_param> m_input_output_signature;

	//ID3D11GeometryShader *m_GS_PointList;
	//ID3D11GeometryShader *m_GS_LineStrip;
	//ID3D11GeometryShader *m_GS_LineAdjStrip;
	//ID3D11GeometryShader *m_GS_TriangleStrip;
	//ID3D11GeometryShader *m_GS_TriangleAdjStrip;
	//ID3D11GeometryShader *m_GS_LineList;
	//ID3D11GeometryShader *m_GS_LineAdjList;
	//ID3D11GeometryShader *m_GS_TriangleList;
	//ID3D11GeometryShader *m_GS_TriangleAdjList;

	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;

	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline) override;
	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	void BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	//void SwitchPerEyeBuffer(HackerContext *pContext, ID3D11Buffer *pBuffer) override;
	//void DeferredSetRealShader(HackerContext* pContext) override;
	//void DeferredSetAutoScissorShader(HackerContext* pContext) override;
	void SetPerContextBuffer(HackerContextDirectMode* pContext);
	//void SetAutoScissorShader(HackerContext* pContext) override;
	//void DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext);
	//void DeferredSetTransformShader(HackerContextDirectMode* pContext);
	void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetOrigShader(HackerContextDirectMode* pContext);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;
};
class HackerDomainShader : public ID3D11DomainShader, public HackerRasterizerShader
{
protected:
	void ReleaseResources();
private:
	ID3D11DomainShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
public:
	ID3D11DomainShader *mOrigShader;
	ID3D11DomainShader *mNonFixedShaderDS;
	ID3D11DomainShader* mNonTransformShader;
	//bool vPos;
	//CRITICAL_SECTION csAutoScissorPatch;
	//bool mFailedAutoScissorPatch;
	ID3D11DomainShader *mAutoScissorShader;
	//ID3DBlob* mAutoScissorBytecode;

	//std::size_t m_auto_scissor_output_signature_hash;
	//UINT mVPosReg;
	//UINT mVPosIndex;
	//UINT mMaxReg;
	//std::vector<output_param> m_output_signature;
	//std::vector<ID3DBlob*> mAutoScissorDeferredBytecode;
	//int mInputVPosReg;
	//std::unordered_map<std::size_t, ID3D11DomainShader *>mAutoScissorShaders;
	//bool mShaderFix;
	//HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader *pDomainShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr);
	//HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader *pDomainShader, ID3D11DomainShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr, std::size_t *pOutput_signature = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);
	
	HackerDomainShader(HackerDevice *pHackerDevice, ID3D11DomainShader *pDomainShader, ID3D11DomainShader *pNonFixedShader, ID3D11DomainShader* pNonTransformShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, bool scissorRectShaderPermitted, ID3D11DomainShader *pAutoScissorShader, ID3DBlob* pAutoScissorBytecode, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<output_param>* pOutputSignature, std::size_t* pAutoScissorOutput_signature_hash, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false, std::size_t *pOutput_signature_hash = nullptr, std::array<ID3D11GeometryShader*, 9> *dm_geometry_shaders = nullptr);

	std::size_t m_output_signature_hash;
	//std::vector<output_param> m_input_output_signature;

	ID3D11GeometryShader *m_GS_PointList;
	ID3D11GeometryShader *m_GS_LineStrip;
	ID3D11GeometryShader *m_GS_LineAdjStrip;
	ID3D11GeometryShader *m_GS_TriangleStrip;
	ID3D11GeometryShader *m_GS_TriangleAdjStrip;
	ID3D11GeometryShader *m_GS_LineList;
	ID3D11GeometryShader *m_GS_LineAdjList;
	ID3D11GeometryShader *m_GS_TriangleList;
	ID3D11GeometryShader *m_GS_TriangleAdjList;

	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;

	bool CopyToFixes(bool *pSuccess, string *pErrText, bool asm_enabled, std::wstring* pTagline) override;
	bool CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize) override;
	bool PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize);

	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	void BindMonoBuffers(HackerContextDirectMode* pContext, DrawCallInfoDM* call_info);
	//void SwitchPerEyeBuffer(HackerContext *pContext, ID3D11Buffer *pBuffer) override;
	//void DeferredSetRealShader(HackerContext* pContext) override;
	//void DeferredSetAutoScissorShader(HackerContext* pContext) override;
	void SetPerContextBuffer(HackerContextDirectMode* pContext);
	//void SetAutoScissorShader(HackerContext* pContext) override;
	void DeferredSetTransformAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetTransformShader(HackerContextDirectMode* pContext);
	void DeferredSetAutoScissorShader(HackerContextDirectMode* pContext);
	void DeferredSetNonTransformShader(HackerContextDirectMode* pContext);
	void DeferredSetReplacementShader(HackerContextDirectMode* pContext);
	void DeferredSetNonFixedShader(HackerContextDirectMode* pContext);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;
};

class HackerComputeShader : public ID3D11ComputeShader, public HackerShader
{
private:
	ID3D11ComputeShader *mRealOrigShader;
	//HackerDevice *mHackerDevice;
public:
	//bool mOutputMerger;
	//std::map<UINT, UINT> mBoundUnorderedAccessViews;
	ID3D11ComputeShader *mOrigShader;
	ID3D11ComputeShader *mNonFixedShaderCS;

//	std::vector<std::pair<UINT, UAVAccess>> mUAVs;
	//std::vector<UINT> mUAVsWriteOnly;

	//std::vector<UINT> mUAVsRead;
	//bool mShaderFix;
	//HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader *pComputeShader, UINT64 hash, bool shaderFix, bool DMstereoTex = false, bool DMstereoRes = false, std::map<UINT, UINT> *pBoundTextures = nullptr);
	//HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader *pComputeShader, ID3D11ComputeShader *pNonFixedShader, UINT64 hash, bool shaderFix, std::map<UINT, UINT> *pBoundTextures = nullptr);
	HackerComputeShader(HackerDevice *pHackerDevice, ID3D11ComputeShader *pComputeShader, ID3D11ComputeShader *pNonFixedShader, UINT64 hash, bool shaderFix, bool shaderFixHlsl, ShaderOverride *pShaderOverride, std::wstring *pinfoText, std::vector<UINT> *pBoundTextures = nullptr, std::vector<UINT>* pBoundTexturesOrig = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVs = nullptr, std::vector<std::pair<UINT, UAVAccess>>* pUAVsOrig = nullptr, bool contains2DUAV = false);

	STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) override;
	STDMETHOD_(ULONG, AddRef)(THIS) override;
	STDMETHOD_(ULONG, Release)(THIS) override;

	STDMETHOD_(void, GetDevice)(THIS_
		//virtual void STDMETHODCALLTYPE GetDevice(
			/* [annotation] */
		_Out_  ID3D11Device **ppDevice) override;

	//virtual HRESULT STDMETHODCALLTYPE GetPrivateData(
	STDMETHOD(GetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_Inout_  UINT *pDataSize,
		/* [annotation] */
		_Out_writes_bytes_opt_(*pDataSize)  void *pData) override;

	//virtual HRESULT STDMETHODCALLTYPE SetPrivateData(
	STDMETHOD(SetPrivateData)(THIS_
		/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_  UINT DataSize,
		/* [annotation] */
		_In_reads_bytes_opt_(DataSize)  const void *pData) override;

	STDMETHOD(SetPrivateDataInterface)(THIS_
		//virtual HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(
			/* [annotation] */
		_In_  REFGUID guid,
		/* [annotation] */
		_In_opt_  const IUnknown *pData) override;
	void BindStereoResourcesForShaderFix(ID3D11DeviceContext*pContext);
	void BindBuffers(HackerContextDirectMode* pContext, DispatchCallInfoDM* call_info);

	ShaderRegexCache ShaderReplacementRegEx(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegEx(HackerDeviceDirectMode* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDevice* pDevice) override;
	ShaderRegexCache ShaderReplacementRegExAsync(HackerDeviceDirectMode* pDevice) override;

	bool PostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize);
	bool CopyToFixesPostShaderRegexDMPatching(bool all_dm, vector<::byte>* pPatched_bytecode, ShaderByteCode* pBytecodeOut, SIZE_T* pBytecodeSize) override;

	bool RevertShader(HackerDevice* pDevice) override;
	bool RevertShader(HackerDeviceDirectMode* pDevice) override;
};


class HackerVertexShaderProxy : public HackerVertexShader
{
public:
	HackerVertexShaderProxy(HackerDevice* pHackerDevice, ID3D11VertexShader* pVertexShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);

	STDMETHOD_(ULONG, Release)(THIS) override;
};

class HackerPixelShaderProxy : public HackerPixelShader
{
public:
	HackerPixelShaderProxy(HackerDevice* pHackerDevice, ID3D11PixelShader* pPixelShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);

	STDMETHOD_(ULONG, Release)(THIS) override;
};

class HackerDomainShaderProxy : public HackerDomainShader
{
public:
	HackerDomainShaderProxy(HackerDevice* pHackerDevice, ID3D11DomainShader* pDomainShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);

	STDMETHOD_(ULONG, Release)(THIS) override;
};
class HackerHullShaderProxy : public HackerHullShader
{
public:
	HackerHullShaderProxy(HackerDevice* pHackerDevice, ID3D11HullShader* pHullShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);
	STDMETHOD_(ULONG, Release)(THIS) override;
};
class HackerGeometryShaderProxy : public HackerGeometryShader
{
public:
	HackerGeometryShaderProxy(HackerDevice* pHackerDevice, ID3D11GeometryShader* pGeometryShader, bool shaderFixHlsl, int vPosReg, int vPosIndex, UINT maxReg, bool containsRTArrayIndex, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);
	STDMETHOD_(ULONG, Release)(THIS) override;
};
class HackerComputeShaderProxy : public HackerComputeShader
{
public:
	HackerComputeShaderProxy(HackerDevice* pHackerDevice, ID3D11ComputeShader* pComputeShader, bool shaderFixHlsl, std::vector<UINT>* pBoundTextures, std::vector<std::pair<UINT, UAVAccess>>* pUAVs, bool contains2DUAV);
	STDMETHOD_(ULONG, Release)(THIS) override;
};