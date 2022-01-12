#pragma once
#include "d3d9Wrapper.h"
#include "HookedStateBlock.h"

inline void D3D9Wrapper::IDirect3DStateBlock9::Delete()
{
	LogInfo("IDirect3DStateBlock9::Delete\n");
	LogInfo("  deleting self\n");

	if (mState.mDevice_state.pIndexBuffer)
		mState.mDevice_state.pIndexBuffer->Unbound();
	for (auto it = mState.mDevice_state.mVertexBuffers.cbegin(); it != mState.mDevice_state.mVertexBuffers.cend(); it++)
	{
		if (it->second.m_vertexBuffer)
			it->second.m_vertexBuffer->Unbound();
	}
	for (auto it = mState.mDevice_state.mTextureStages.cbegin(); it != mState.mDevice_state.mTextureStages.cend(); it++)
	{
		if (it->second)
			it->second->Unbound();
	}
	if (mState.mVertex_state.pVertexDeclaration)
		mState.mVertex_state.pVertexDeclaration->Unbound();
	if (mState.mVertex_state.pVertexShader)
		mState.mVertex_state.pVertexShader->Unbound();
	if (mState.mPixel_state.pPixelShader)
		mState.mPixel_state.pPixelShader->Unbound();
	if (mDirectModeStateBlockDuplication)
		mDirectModeStateBlockDuplication->Release();
	if (m_pRealUnk) m_List.DeleteMember(m_pRealUnk);
	m_pUnk = 0;
	m_pRealUnk = 0;
	delete this;
}

void D3D9Wrapper::IDirect3DStateBlock9::HookStateBlock()
{
	m_pUnk = hook_stateblock(GetD3DStateBlock9(), (::IDirect3DStateBlock9*)this);
}

inline D3D9Wrapper::IDirect3DStateBlock9::IDirect3DStateBlock9(LPDIRECT3DSTATEBLOCK9 pStateBlock, D3D9Wrapper::IDirect3DDevice9 *hackerDevice, device_state *pDevice_state, vertex_state *pVertex_state, pixel_state *pPixel_state)
	: D3D9Wrapper::IDirect3DUnknown((IUnknown*)pStateBlock),
	mDirectModeStateBlockDuplication(NULL),
	hackerDevice(hackerDevice),
	mState(state(pDevice_state, pVertex_state, pPixel_state))
{
	if ((G->enable_hooks >= EnableHooksDX9::ALL) && pStateBlock) {
		this->HookStateBlock();
	}
	if (mState.mDevice_state.pIndexBuffer)
		mState.mDevice_state.pIndexBuffer->Bound();
	for (auto it = mState.mDevice_state.mVertexBuffers.cbegin(); it != mState.mDevice_state.mVertexBuffers.cend(); it++)
	{
		if (it->second.m_vertexBuffer)
			it->second.m_vertexBuffer->Bound();
	}
	for (auto it = mState.mDevice_state.mTextureStages.cbegin(); it != mState.mDevice_state.mTextureStages.cend(); it++)
	{
		if (it->second)
			it->second->Bound();
	}
	if (mState.mVertex_state.pVertexDeclaration)
		mState.mVertex_state.pVertexDeclaration->Bound();
	if (mState.mVertex_state.pVertexShader)
		mState.mVertex_state.pVertexShader->Bound();
	if (mState.mPixel_state.pPixelShader)
		mState.mPixel_state.pPixelShader->Bound();
}

inline D3D9Wrapper::IDirect3DStateBlock9 * D3D9Wrapper::IDirect3DStateBlock9::GetDirect3DStateBlock9(LPDIRECT3DSTATEBLOCK9 pStateBlock, D3D9Wrapper::IDirect3DDevice9 *hackerDevice, device_state *pDevice_state, vertex_state *pVertex_state, pixel_state *pPixel_state)
{
	D3D9Wrapper::IDirect3DStateBlock9* p = new D3D9Wrapper::IDirect3DStateBlock9(pStateBlock, hackerDevice, pDevice_state, pVertex_state, pPixel_state);
	if (pStateBlock) m_List.AddMember(pStateBlock, p);
	return p;
}
inline D3D9Wrapper::IDirect3DStateBlock9::IDirect3DStateBlock9(LPDIRECT3DSTATEBLOCK9 pStateBlock, D3D9Wrapper::IDirect3DDevice9 *hackerDevice, state *pRecordedState)
	: D3D9Wrapper::IDirect3DUnknown((IUnknown*)pStateBlock),
	mDirectModeStateBlockDuplication(NULL),
	hackerDevice(hackerDevice),
	mState(state(*pRecordedState))
{
	if ((G->enable_hooks >= EnableHooksDX9::ALL) && pStateBlock) {
		this->HookStateBlock();
	}
}

inline D3D9Wrapper::IDirect3DStateBlock9 * D3D9Wrapper::IDirect3DStateBlock9::GetDirect3DStateBlock9(LPDIRECT3DSTATEBLOCK9 pStateBlock, D3D9Wrapper::IDirect3DDevice9 *hackerDevice, state *pRecordedState)
{
	D3D9Wrapper::IDirect3DStateBlock9* p = new D3D9Wrapper::IDirect3DStateBlock9(pStateBlock, hackerDevice, pRecordedState);
	if (pStateBlock) m_List.AddMember(pStateBlock, p);
	return p;
}

STDMETHODIMP D3D9Wrapper::IDirect3DStateBlock9::QueryInterface(THIS_ REFIID riid, void ** ppvObj)
{
	LogDebug("D3D9Wrapper::IDirect3DStateBlock9::QueryInterface called\n");// at 'this': %s\n", type_name_dx9((IUnknown*)this));
	HRESULT hr = NULL;
	if (QueryInterface_DXGI_Callback(riid, ppvObj, &hr))
		return hr;
	LogInfo("QueryInterface request for %s on %p\n", NameFromIID(riid), this);
	hr = m_pUnk->QueryInterface(riid, ppvObj);
	if (hr == S_OK) {
		if ((*ppvObj) == GetRealOrig()) {
			if (!(G->enable_hooks >= EnableHooksDX9::ALL)) {
				*ppvObj = this;
				++m_ulRef;
				LogInfo("  interface replaced with IDirect3DStateBlock9 wrapper.\n");
				LogInfo("  result = %x, handle = %p\n", hr, *ppvObj);
				return hr;
			}
		}
		D3D9Wrapper::IDirect3DUnknown *unk = QueryInterface_Find_Wrapper(*ppvObj);
		if (unk)
			*ppvObj = unk;
	}
	LogInfo("  result = %x, handle = %p\n", hr, *ppvObj);
	return hr;
}

inline STDMETHODIMP_(ULONG __stdcall) D3D9Wrapper::IDirect3DStateBlock9::AddRef(void)
{
	++m_ulRef;
	return m_pUnk->AddRef();
}

inline STDMETHODIMP_(ULONG __stdcall) D3D9Wrapper::IDirect3DStateBlock9::Release(void)
{
	LogDebug("IDirect3DStateBlock9::Release handle=%p, counter=%d, this=%p\n", m_pUnk, m_ulRef, this);

	ULONG ulRef = m_pUnk ? m_pUnk->Release() : 0;
	LogDebug("  internal counter = %d\n", ulRef);

	--m_ulRef;

	if (ulRef == 0)
	{
		if (!gLogDebug) LogInfo("IDirect3DStateBlock9::Release handle=%p, counter=%d, internal counter = %d\n", m_pUnk, m_ulRef, ulRef);

		Delete();
	}
	return ulRef;
}
static void applyViewPortState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	hackerDevice->mDevice_state.mCurrentViewportWidth = pState->mDevice_state.mCurrentViewportWidth;
	hackerDevice->mDevice_state.mCurrentViewportHeight = pState->mDevice_state.mCurrentViewportHeight;
}
static void applyIndexBufferState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	if (pState->mDevice_state.pIndexBuffer != hackerDevice->mDevice_state.pIndexBuffer) {
		if (pState->mDevice_state.pIndexBuffer)
			pState->mDevice_state.pIndexBuffer->Bound();
		if (hackerDevice->mDevice_state.pIndexBuffer)
			hackerDevice->mDevice_state.pIndexBuffer->Unbound();
		hackerDevice->mDevice_state.pIndexBuffer = pState->mDevice_state.pIndexBuffer;
	}
}
static void applyRecordedVertexBufferState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	for (auto it = pState->mDevice_state.mVertexBuffers.cbegin(); it != pState->mDevice_state.mVertexBuffers.cend(); it++)
	{
		if (it->second.m_vertexBuffer) {
			auto it_d = hackerDevice->mDevice_state.mVertexBuffers.find(it->first);
			if (it_d != hackerDevice->mDevice_state.mVertexBuffers.end()) {
				if (it->second.m_vertexBuffer != it_d->second.m_vertexBuffer) {
					D3D9Wrapper::activeVertexBuffer avb;
					avb.m_offsetInBytes = it->second.m_offsetInBytes;
					avb.m_pStride = it->second.m_pStride;
					avb.m_vertexBuffer = it->second.m_vertexBuffer;
					it->second.m_vertexBuffer->Bound();
					it_d->second.m_vertexBuffer->Unbound();
					it_d->second = avb;
				}
				else {
					it_d->second.m_offsetInBytes = it->second.m_offsetInBytes;
					it_d->second.m_pStride = it->second.m_pStride;
				}
			}
			else {
				D3D9Wrapper::activeVertexBuffer avb;
				avb.m_offsetInBytes = it->second.m_offsetInBytes;
				avb.m_pStride = it->second.m_pStride;
				avb.m_vertexBuffer = it->second.m_vertexBuffer;
				it->second.m_vertexBuffer->Bound();
				hackerDevice->mDevice_state.mVertexBuffers.emplace(it->first, avb);
			}
		}
		else {
			auto it_d = hackerDevice->mDevice_state.mVertexBuffers.find(it->first);
			if (it_d != hackerDevice->mDevice_state.mVertexBuffers.end()) {
				it_d->second.m_vertexBuffer->Unbound();
				hackerDevice->mDevice_state.mVertexBuffers.erase(it_d);
			}
		}
	}
}
static void applyRecordedTextureStageState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	for (auto it = pState->mDevice_state.mTextureStages.cbegin(); it != pState->mDevice_state.mTextureStages.cend(); it++)
	{
		if (it->second) {
			auto it_d = hackerDevice->mDevice_state.mTextureStages.find(it->first);
			if (it_d != hackerDevice->mDevice_state.mTextureStages.end()) {
				if (it_d->second != it->second) {
					it->second->Bound();
					it_d->second->Unbound();
					it_d->second = it->second;
				}
			}
			else {
				it->second->Bound();
				hackerDevice->mDevice_state.mTextureStages.emplace(it->first, it->second);
			}
		}
		else {
			auto it_d = hackerDevice->mDevice_state.mTextureStages.find(it->first);
			if (it_d != hackerDevice->mDevice_state.mTextureStages.end()) {
				it_d->second->Unbound();
				hackerDevice->mDevice_state.mTextureStages.erase(it_d);
			}
		}
	}
}
static void applyVertexBufferState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	unordered_map<DWORD, D3D9Wrapper::activeVertexBuffer> existingVertexBuffers = hackerDevice->mDevice_state.mVertexBuffers;
	for (auto it = pState->mDevice_state.mVertexBuffers.cbegin(); it != pState->mDevice_state.mVertexBuffers.cend(); it++)
	{
		auto it_d = hackerDevice->mDevice_state.mVertexBuffers.find(it->first);
		if (it_d != hackerDevice->mDevice_state.mVertexBuffers.end()) {
			if (it->second.m_vertexBuffer != it_d->second.m_vertexBuffer) {
				D3D9Wrapper::activeVertexBuffer avb;
				avb.m_offsetInBytes = it->second.m_offsetInBytes;
				avb.m_pStride = it->second.m_pStride;
				avb.m_vertexBuffer = it->second.m_vertexBuffer;
				it->second.m_vertexBuffer->Bound();
				it_d->second.m_vertexBuffer->Unbound();
				it_d->second = avb;
			}
			else {
				it_d->second.m_offsetInBytes = it->second.m_offsetInBytes;
				it_d->second.m_pStride = it->second.m_pStride;
			}
			existingVertexBuffers.erase(it->first);
		}
		else {
			D3D9Wrapper::activeVertexBuffer avb;
			avb.m_offsetInBytes = it->second.m_offsetInBytes;
			avb.m_pStride = it->second.m_pStride;
			avb.m_vertexBuffer = it->second.m_vertexBuffer;
			it->second.m_vertexBuffer->Bound();
			hackerDevice->mDevice_state.mVertexBuffers.emplace(it->first, avb);
		}
	}
	for (auto it_e = existingVertexBuffers.cbegin(); it_e != existingVertexBuffers.cend(); it_e++)
	{
		it_e->second.m_vertexBuffer->Unbound();
		hackerDevice->mDevice_state.mVertexBuffers.erase(it_e->first);
	}
}
static void applyTextureStageState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	unordered_map<DWORD, D3D9Wrapper::IDirect3DBaseTexture9*> existing = hackerDevice->mDevice_state.mTextureStages;
	//for (const auto& entry : hackerDevice->mDevice_state.mTextureStages)
		//existing.emplace(entry.first, entry.second);

	for (auto it = pState->mDevice_state.mTextureStages.cbegin(); it != pState->mDevice_state.mTextureStages.cend(); it++)
	{
		auto it_d = hackerDevice->mDevice_state.mTextureStages.find(it->first);
		if (it_d != hackerDevice->mDevice_state.mTextureStages.end()) {
			if (it_d->second != it->second) {
				it->second->Bound();
				it_d->second->Unbound();
				it_d->second = it->second;
			}
			existing.erase(it->first);
		}
		else {
			it->second->Bound();
			hackerDevice->mDevice_state.mTextureStages.emplace(it->first, it->second);
		}
	}
	for (auto it_e = existing.cbegin(); it_e != existing.cend(); it_e++) {
		it_e->second->Unbound();
		hackerDevice->mDevice_state.mTextureStages.erase(it_e->first);
	}
}
static void applyVertexDeclarationState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState) {
	if (pState->mVertex_state.pVertexDeclaration != hackerDevice->mVertex_state.pVertexDeclaration)
	{
		if (pState->mVertex_state.pVertexDeclaration)
			pState->mVertex_state.pVertexDeclaration->Bound();
		if (hackerDevice->mVertex_state.pVertexDeclaration)
			hackerDevice->mVertex_state.pVertexDeclaration->Unbound();
		hackerDevice->mVertex_state.pVertexDeclaration = pState->mVertex_state.pVertexDeclaration;
	}
}
static void applyVertexShaderState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState) {
	if (pState->mVertex_state.pVertexShader != hackerDevice->mVertex_state.pVertexShader)
	{
		if (pState->mVertex_state.pVertexShader)
			pState->mVertex_state.pVertexShader->Bound();
		if (hackerDevice->mVertex_state.pVertexShader)
			hackerDevice->mVertex_state.pVertexShader->Unbound();
		hackerDevice->mVertex_state.pVertexShader = pState->mVertex_state.pVertexShader;
	}
}
static void applyPixelShaderState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState) {
	if (pState->mPixel_state.pPixelShader != hackerDevice->mPixel_state.pPixelShader)
	{
		if (pState->mPixel_state.pPixelShader)
			pState->mPixel_state.pPixelShader->Bound();
		if (hackerDevice->mPixel_state.pPixelShader)
			hackerDevice->mPixel_state.pPixelShader->Unbound();
		hackerDevice->mPixel_state.pPixelShader = pState->mPixel_state.pPixelShader;
	}
}
static void captureVertexBufferState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	for (auto it = pState->mDevice_state.mVertexBuffers.begin(); it != pState->mDevice_state.mVertexBuffers.end(); it++)
	{
		auto it_d = hackerDevice->mDevice_state.mVertexBuffers.find(it->first);
		if (it_d != hackerDevice->mDevice_state.mVertexBuffers.end()) {
			if (it->second.m_vertexBuffer != it_d->second.m_vertexBuffer) {
				it_d->second.m_vertexBuffer->Bound();
				it->second.m_vertexBuffer->Unbound();
				it->second.m_offsetInBytes = it_d->second.m_offsetInBytes;
				it->second.m_pStride = it_d->second.m_pStride;
				it->second.m_vertexBuffer = it_d->second.m_vertexBuffer;
			}
			else {
				it->second.m_offsetInBytes = it_d->second.m_offsetInBytes;
				it->second.m_pStride = it_d->second.m_pStride;
			}
		}
		else {
			it->second.m_vertexBuffer->Unbound();
			it->second.m_vertexBuffer = NULL;
		}
	}
}
static void captureTextureStageState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	for (auto it = pState->mDevice_state.mTextureStages.begin(); it != pState->mDevice_state.mTextureStages.end(); it++)
	{
		auto it_d = hackerDevice->mDevice_state.mTextureStages.find(it->first);
		if (it_d != hackerDevice->mDevice_state.mTextureStages.end()) {
			if (it_d->second != it->second) {
				it_d->second->Bound();
				it->second->Unbound();
				it->second = it_d->second;
			}
		}
		else {
			it->second->Unbound();
			it->second = NULL;
		}
	}
}
static void captureViewPortState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	pState->mDevice_state.mCurrentViewportWidth = hackerDevice->mDevice_state.mCurrentViewportWidth;
	pState->mDevice_state.mCurrentViewportHeight = hackerDevice->mDevice_state.mCurrentViewportHeight;
}
static void captureIndexBufferState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	if (pState->mDevice_state.pIndexBuffer != hackerDevice->mDevice_state.pIndexBuffer)
	{
		if (hackerDevice->mDevice_state.pIndexBuffer)
			hackerDevice->mDevice_state.pIndexBuffer->Bound();
		if (pState->mDevice_state.pIndexBuffer)
			pState->mDevice_state.pIndexBuffer->Unbound();
		pState->mDevice_state.pIndexBuffer = hackerDevice->mDevice_state.pIndexBuffer;
	}
}
static void captureVertexDeclarationState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	if (pState->mVertex_state.pVertexDeclaration != hackerDevice->mVertex_state.pVertexDeclaration)
	{
		if (hackerDevice->mVertex_state.pVertexDeclaration)
			hackerDevice->mVertex_state.pVertexDeclaration->Bound();
		if (pState->mVertex_state.pVertexDeclaration)
			pState->mVertex_state.pVertexDeclaration->Unbound();
		pState->mVertex_state.pVertexDeclaration = hackerDevice->mVertex_state.pVertexDeclaration;
	}
}
static void captureVertexShaderState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	if (pState->mVertex_state.pVertexShader != hackerDevice->mVertex_state.pVertexShader)
	{
		if (hackerDevice->mVertex_state.pVertexShader)
			hackerDevice->mVertex_state.pVertexShader->Bound();
		if (pState->mVertex_state.pVertexShader)
			pState->mVertex_state.pVertexShader->Unbound();
		pState->mVertex_state.pVertexShader = hackerDevice->mVertex_state.pVertexShader;
	}
}
static void capturePixelShaderState(D3D9Wrapper::IDirect3DDevice9 *hackerDevice, D3D9Wrapper::state *pState)
{
	if (pState->mPixel_state.pPixelShader != hackerDevice->mPixel_state.pPixelShader)
	{
		if (hackerDevice->mPixel_state.pPixelShader)
			hackerDevice->mPixel_state.pPixelShader->Bound();
		if (pState->mPixel_state.pPixelShader)
			pState->mPixel_state.pPixelShader->Unbound();
		pState->mPixel_state.pPixelShader = hackerDevice->mPixel_state.pPixelShader;
	}
}
inline STDMETHODIMP_(HRESULT __stdcall) D3D9Wrapper::IDirect3DStateBlock9::Apply()
{
	LogDebug("IDirect3DStateBlock9::Apply called\n");
	HRESULT hr = GetD3DStateBlock9()->Apply();
	if (!FAILED(hr))
	{
		switch (mState.mType)
		{
		case device:
			applyViewPortState(hackerDevice, &mState);
			applyIndexBufferState(hackerDevice, &mState);
			applyVertexBufferState(hackerDevice, &mState);
			applyTextureStageState(hackerDevice, &mState);
			applyVertexDeclarationState(hackerDevice, &mState);
			applyVertexShaderState(hackerDevice, &mState);
			applyPixelShaderState(hackerDevice, &mState);
			break;
		case vertex:
			applyVertexDeclarationState(hackerDevice, &mState);
			applyVertexShaderState(hackerDevice, &mState);
			break;
		case pixel:
			applyPixelShaderState(hackerDevice, &mState);
			break;
		case recorded:
			if (mState.rec_viewport)
				applyViewPortState(hackerDevice, &mState);
			if (mState.rec_index_buf)
				applyIndexBufferState(hackerDevice, &mState);
			if (mState.rec_vertex_buf)
				applyRecordedVertexBufferState(hackerDevice, &mState);
			if (mState.rec_tex)
				applyRecordedTextureStageState(hackerDevice, &mState);
			if (mState.rec_decl)
				applyVertexDeclarationState(hackerDevice, &mState);
			if (mState.rec_vertex_shader)
				applyVertexShaderState(hackerDevice, &mState);
			if (mState.rec_pixel_shader)
				applyPixelShaderState(hackerDevice, &mState);
			break;
		}
	}
	return hr;
}

inline STDMETHODIMP_(HRESULT __stdcall) D3D9Wrapper::IDirect3DStateBlock9::Capture()
{
	LogDebug("IDirect3DStateBlock9::Capture called\n");
	HRESULT hr = GetD3DStateBlock9()->Capture();
	if (!FAILED(hr))
	{
		switch (mState.mType)
		{
		case device:
			//mState.mDevice_state = hackerDevice->mDevice_state;
			//mState.mVertex_state = hackerDevice->mVertex_state;
			//mState.mPixel_state = hackerDevice->mPixel_state;
			captureViewPortState(hackerDevice, &mState);
			captureIndexBufferState(hackerDevice, &mState);
			captureVertexBufferState(hackerDevice, &mState);
			captureTextureStageState(hackerDevice, &mState);
			captureVertexDeclarationState(hackerDevice, &mState);
			captureVertexShaderState(hackerDevice, &mState);
			capturePixelShaderState(hackerDevice, &mState);
			break;
		case vertex:
			captureVertexDeclarationState(hackerDevice, &mState);
			captureVertexShaderState(hackerDevice, &mState);
			break;
		case pixel:
			capturePixelShaderState(hackerDevice, &mState);
			break;
		case recorded:
			if (mState.rec_viewport)
				captureViewPortState(hackerDevice, &mState);
			if (mState.rec_index_buf)
				captureIndexBufferState(hackerDevice, &mState);
			if (mState.rec_vertex_buf)
				captureVertexBufferState(hackerDevice, &mState);
			if (mState.rec_tex)
				captureTextureStageState(hackerDevice, &mState);
			if (mState.rec_decl)
				captureVertexDeclarationState(hackerDevice, &mState);
			if (mState.rec_vertex_shader)
				captureVertexShaderState(hackerDevice, &mState);
			if (mState.rec_pixel_shader)
				capturePixelShaderState(hackerDevice, &mState);
			break;
		}
	}
	return hr;
}

inline STDMETHODIMP_(HRESULT __stdcall) D3D9Wrapper::IDirect3DStateBlock9::GetDevice(D3D9Wrapper::IDirect3DDevice9 ** ppDevice)
{
	LogDebug("IDirect3DStateBlock9::GetDevice called\n");
	if (hackerDevice) {
		hackerDevice->GetD3D9Device()->AddRef();
	}
	else {
		return D3DERR_NOTFOUND;
	}
	if (!(G->enable_hooks & EnableHooksDX9::DEVICE)) {
		*ppDevice = hackerDevice;
	}
	else {
		*ppDevice = reinterpret_cast<D3D9Wrapper::IDirect3DDevice9*>(hackerDevice->GetD3D9Device());
	}
	return D3D_OK;
}
