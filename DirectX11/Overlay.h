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

#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"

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

struct _state {
	_state(UINT UAVSlotCount)
		: om_state(OMState(UAVSlotCount)) {};
	ID3D11BlendState* pBlendState;
	FLOAT BlendFactor[4];
	UINT SampleMask;

	OMState om_state;

	D3D11_VIEWPORT pViewPorts[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	UINT RSNumViewPorts;

	ID3D11DepthStencilState* pDepthStencilState;
	UINT StencilRef;

	ID3D11RasterizerState* pRasterizerState;

	ID3D11SamplerState* samplers[1];

	D3D11_PRIMITIVE_TOPOLOGY topology;

	ID3D11InputLayout* pInputLayout;

	ID3D11VertexShader* pVertexShader;
	ID3D11ClassInstance* pVSClassInstances[256];
	UINT VSNumClassInstances;
	ID3D11Buffer* pVSConstantBuffers[1];

	ID3D11PixelShader* pPixelShader;
	ID3D11ClassInstance* pPSClassInstances[256];
	UINT PSNumClassInstances;
	ID3D11Buffer* pPSConstantBuffers[1];

	ID3D11Buffer* pVertexBuffers[1];
	UINT Strides[1];
	UINT Offsets[1];

	ID3D11Buffer* IndexBuffer;
	DXGI_FORMAT Format;
	UINT Offset;

	ID3D11ShaderResourceView* pShaderResourceViews[1];
};
class BaseOverlay
{
protected:
	IDXGISwapChain1* mOrigSwapChain;
	HackerDevice* mHackerDevice;
	HackerContext* mHackerContext;
	ID3D11Device1* mOrigDevice;
	ID3D11DeviceContext1* mOrigContext;
	DirectX::XMUINT2 mResolution;
	
	bool osd(char *type, UINT64 selectedShader, float *y, bool shader, wchar_t *osdString);
	template<class Overlay>
	void DrawShaderInfoLines(float *y);
	template<class Overlay, class Vector2>
	void DrawNotices(float *y);
	void DrawProfiling(float *y);
	void DrawFPS(float *y);
	void PostDrawOverlay();
	template<class Overlay>
	void DrawOverlay();

	//template <class Overlay>
	//void _DrawOverlay(void);
	//virtual void DirectMode(void) = 0;
private:
	// These are all state that we save away before drawing the overlay and
// restore again afterwards. Basically everything that DirectTK
// SimpleSprite may clobber:
	_state state;

public:
	BaseOverlay(HackerDevice *pDevice, HackerContext *pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain);
	~BaseOverlay();

	void SaveState();
	void RestoreState();

	virtual void DrawOverlay() {};
};

void ClearNotices();
void LogOverlayW(LogLevel level, const wchar_t *fmt, ...);
void LogOverlay(LogLevel level, char *fmt, ...);
class Overlay : public BaseOverlay
{
protected:
	Overlay(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1 *pOrigDevice, ID3D11DeviceContext1 *pOrigContext, IDXGISwapChain1* pSwapChain);

private:
	std::unique_ptr<DirectX::SpriteBatch> mSpriteBatch;
	std::unique_ptr<DirectX::CommonStates> mStates;
	std::unique_ptr<DirectX::BasicEffect> mEffect;
	std::unique_ptr<DirectX::PrimitiveBatch<DirectX::VertexPositionColor>> mPrimitiveBatch;
	Microsoft::WRL::ComPtr<ID3D11InputLayout> mInputLayout;

public:
	Overlay(HackerDevice *pDevice, HackerContext *pContext, IDXGISwapChain1 *pSwapChain);
	std::unique_ptr<DirectX::SpriteFont> mFont;
	std::unique_ptr<DirectX::SpriteFont> mFontNotifications;
	std::unique_ptr<DirectX::SpriteFont> mFontProfiling;
	std::unique_ptr<DirectX::SpriteFont> mFontFPS;
	~Overlay();

	template<class _Overlay>
	void __DrawOverlay(void);
	void _DrawOverlay(void);
	HRESULT InitDrawState();
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	void DrawProfiling(float* y);
	void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	DirectX::SimpleMath::Vector2 DrawNotice(OverlayNotice* notice, int level, float y);
	void PostDrawOverlay();
	void DrawOutlinedString(DirectX::SpriteFont* font, wchar_t const* text, DirectX::XMFLOAT2 const& position, DirectX::FXMVECTOR color);
	void DrawOverlay() override;
	void CreateStereoInfoString(wchar_t* info);
};
class OverlayIMGUI : public BaseOverlay
{
protected:
	OverlayIMGUI(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain);

private:


	void AddText(const ImFont* font, float font_size, const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end, float wrap_width, const ImVec4* cpu_fine_clip_rect);
	void AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags, float thickness);
	void AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags);

	bool osd(char* type, UINT64 selectedShader, float* y, bool shader, char* osdString);

	_state state;

public:
	OverlayIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);

	std::unique_ptr<ImFont> mFont;
	std::unique_ptr<ImFont> mFontNotifications;
	std::unique_ptr<ImFont> mFontProfiling;
	~OverlayIMGUI();

	void __DrawOverlay(void);
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	void DrawProfiling(float* y);
	void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	ImVec2 DrawNotice(OverlayNotice* notice, int level, float y);
	void PostDrawOverlay();
	void DrawOutlinedString(ImFont* font, char const* text, ImVec2 const& position, ImColor color);
	void CreateStereoInfoString(char* info);
};
template<class Overlay>
class OverlayDM : public Overlay
{
protected:
	HackerDeviceDirectMode* mHackerDeviceDM;
public:
	OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);

	HRESULT InitDrawState();
	void _DrawOverlay(void);
	void DrawOverlay() override;
	void CreateStereoInfoString(wchar_t* info);
};