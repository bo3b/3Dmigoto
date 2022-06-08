#pragma once

#include <memory>
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <wrl.h>

#include "SpriteFont.h"
#include "SpriteBatch.h"
#include "PrimitiveBatch.h"
#include "CommonStates.h"
#include "Effects.h"
#include "VertexTypes.h"

#include "HackerDeviceDirectMode.h"
#include "HackerContextDirectMode.h"

#include <d3d9.h>
#include <D3DFont.h>
#include "SimpleMath.h"
class HackerSwapChain;

enum LogLevel {
	LOG_DIRE,
	LOG_WARNING,
	LOG_WARNING_MONOSPACE,
	LOG_NOTICE,
	LOG_INFO,

	NUM_LOG_LEVELS
};

class OverlayNotice {
public:
	std::wstring message;
	DWORD timestamp;

	OverlayNotice(std::wstring message);
};

class BaseOverlay
{
protected:
	IUnknown* mOrigSwapChain;
	HackerDevice* mHackerDevice;
	DirectX::XMUINT2 mResolution;
	
	bool osd(char *type, UINT64 selectedShader, float *y, bool shader, wchar_t *osdString);
	template<class Overlay>
	void DrawShaderInfoLines(float *y);
	template<class Overlay>
	void DrawNotices(float *y);
	void DrawProfiling(float *y);
	void DrawFPS(float *y);
	void PostDrawOverlay();

	template <class Overlay>
	void DrawOverlay(void);
	//template <class Overlay>
	//void _DrawOverlay(void);
	//virtual void DirectMode(void) = 0;
private:
		
	//virtual HRESULT InitDrawState() = 0;
	//virtual void SaveState() = 0;
	//virtual void RestoreState() = 0;
	//virtual void DrawShaderInfoLine(char *type, UINT64 selectedShader, float *y, bool shader) = 0;
	//virtual void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity) = 0;
	//virtual DirectX::SimpleMath::Vector2 DrawNotice(OverlayNotice *notice, int level, float y) = 0;
	//virtual void DrawOutlinedString(DirectX::SpriteFont *font, wchar_t const *text, DirectX::XMFLOAT2 const &position, DirectX::FXMVECTOR color) = 0;

public:
	BaseOverlay(HackerDevice *pDevice, IUnknown* pSwapChain);
	~BaseOverlay();

};

void ClearNotices();
void LogOverlayW(LogLevel level, wchar_t *fmt, ...);
void LogOverlay(LogLevel level, char *fmt, ...);

class Overlay : public BaseOverlay
{
protected:
	Overlay(HackerDevice* pDevice, HackerContext* pContext, IDXGISwapChain* pSwapChain, ID3D11Device1 *pOrigDevice, ID3D11DeviceContext1 *pOrigContext);
	ID3D11DeviceContext* mOrigContext;

private:
	HackerContext* mHackerContext;
	HackerDevice* mHackerDevice;
	ID3D11Device* mOrigDevice;
	
	IDXGISwapChain* mOrigSwapChainD3D11;

	//ID3D11RenderTargetView *mFakeRightRTV;

	std::unique_ptr<DirectX::SpriteBatch> mSpriteBatch;
	std::unique_ptr<DirectX::CommonStates> mStates;
	std::unique_ptr<DirectX::BasicEffect> mEffect;
	std::unique_ptr<DirectX::PrimitiveBatch<DirectX::VertexPositionColor>> mPrimitiveBatch;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> mInputLayout;

	// These are all state that we save away before drawing the overlay and
	// restore again afterwards. Basically everything that DirectTK
	// SimpleSprite may clobber:
	struct _state {
		_state(UINT UAVSlotCount)
			: om_state(OMState(UAVSlotCount)) {};
		ID3D11BlendState *pBlendState;
		FLOAT BlendFactor[4];
		UINT SampleMask;

		OMState om_state;

		D3D11_VIEWPORT pViewPorts[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
		UINT RSNumViewPorts;

		ID3D11DepthStencilState *pDepthStencilState;
		UINT StencilRef;

		ID3D11RasterizerState *pRasterizerState;

		ID3D11SamplerState *samplers[1];

		D3D11_PRIMITIVE_TOPOLOGY topology;

		ID3D11InputLayout *pInputLayout;

		ID3D11VertexShader *pVertexShader;
		ID3D11ClassInstance *pVSClassInstances[256];
		UINT VSNumClassInstances;
		ID3D11Buffer *pVSConstantBuffers[1];

		ID3D11PixelShader *pPixelShader;
		ID3D11ClassInstance *pPSClassInstances[256];
		UINT PSNumClassInstances;
		ID3D11Buffer *pPSConstantBuffers[1];

		ID3D11Buffer *pVertexBuffers[1];
		UINT Strides[1];
		UINT Offsets[1];

		ID3D11Buffer *IndexBuffer;
		DXGI_FORMAT Format;
		UINT Offset;

		ID3D11ShaderResourceView *pShaderResourceViews[1];
	} state;

//void DirectMode(void) override;
public:
	Overlay(HackerDevice *pDevice, HackerContext *pContext, IDXGISwapChain *pSwapChain);
	std::unique_ptr<DirectX::SpriteFont> mFont;
	std::unique_ptr<DirectX::SpriteFont> mFontNotifications;
	std::unique_ptr<DirectX::SpriteFont> mFontProfiling;
	std::unique_ptr<DirectX::SpriteFont> mFontFPS;
	~Overlay();

	template<class _Overlay>
	void __DrawOverlay(void);
	void _DrawOverlay(void);
	HRESULT InitDrawState();
	void SaveState();
	void RestoreState();
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	//void DrawShaderInfoLines(float *y) override;
	//void DrawNotices(float *y) override;
	void DrawProfiling(float* y);
	void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	DirectX::SimpleMath::Vector2 DrawNotice(OverlayNotice* notice, int level, float y);
	void PostDrawOverlay();
	void DrawOutlinedString(DirectX::SpriteFont* font, wchar_t const* text, DirectX::XMFLOAT2 const& position, DirectX::FXMVECTOR color);
	void DrawOverlay(void);
	void CreateStereoInfoString(wchar_t* info);
};
class OverlayDM : public Overlay
{
protected:
	HackerDeviceDirectMode* mHackerDeviceDM;
public:
	OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain* pSwapChain);

	HRESULT InitDrawState();
	void _DrawOverlay(void);
	void DrawOverlay(void);
	void CreateStereoInfoString(wchar_t* info);
};
class OverlayD3D9 : public OverlayDM
{
	//void DirectMode(void) override;
private:
	IDirect3DDevice9 *mOrigDevice;
	IDirect3DSwapChain9* mOrigSwapChainD3D9;

	IDirect3DStateBlock9 *state;

public:
	OverlayD3D9(HackerDeviceDirectMode *pDevice, HackerContextDirectMode *pContext, IDirect3DSwapChain9 *pSwapChain);
	std::unique_ptr<CD3DFont> mFont;
	std::unique_ptr<CD3DFont> mFontNotifications;
	std::unique_ptr<CD3DFont> mFontProfiling;
	std::unique_ptr<CD3DFont> mFontFPS;
	~OverlayD3D9();

	HRESULT InitDrawState();
	void SaveState();
	void RestoreState();
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	//void DrawShaderInfoLines(float *y) override;
	//void DrawNotices(float *y) override;
	void DrawProfiling(float* y);
	void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	DirectX::SimpleMath::Vector2 DrawNotice(OverlayNotice* notice, int level, float y);
	void DrawOutlinedString(CD3DFont* font, const char* text, DirectX::XMFLOAT2 const& position, DWORD color);
	void _Draw(void);
	void _DrawOverlay(void);
	void DrawOverlay(void);
};

template<class _Overlay>
inline void Overlay::__DrawOverlay(void)
{
	mSpriteBatch->Begin();
	{
		wchar_t osdString[maxstring];
		Vector2 strSize;
		Vector2 textPosition;
		float y = 10.0f;

		if (G->show_fps_monitor)
			DrawFPS(&y);

		if (G->hunting == HUNTING_MODE_ENABLED) {
			// Top of screen
			CreateShaderCountString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mResolution.x - strSize.x) / 2, y);
			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
			y += strSize.y;

			DrawShaderInfoLines<Overlay>(&y);

			// Bottom of screen
			reinterpret_cast<_Overlay*>(this)->CreateStereoInfoString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mResolution.x - strSize.x) / 2, float(mResolution.y - strSize.y - 10));
			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
		}
		else if (G->show_stereo_params)
		{
			// Bottom of screen
			reinterpret_cast<_Overlay*>(this)->CreateStereoInfoString(osdString);
			strSize = mFont->MeasureString(osdString);
			textPosition = Vector2(float(mResolution.x - strSize.x) / 2, float(mResolution.y - strSize.y - 10));
			DrawOutlinedString(mFont.get(), osdString, textPosition, DirectX::Colors::LimeGreen);
		}

		if (has_notice)
			DrawNotices<Overlay>(&y);

		if (Profiling::mode != Profiling::Mode::NONE)
			DrawProfiling(&y);
	}
	mSpriteBatch->End();
}
