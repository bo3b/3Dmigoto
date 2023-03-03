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

enum LogColour
{
	LogDire,
	LogWarning,
	LogNotice,
	LogInfo
};
enum LogFont
{
	LogFontNotifications,
	LogFontProfiling
};
class HackerSwapChain;
enum LogLevel {
	LOG_DIRE,
	LOG_WARNING,
	LOG_WARNING_MONOSPACE,
	LOG_NOTICE,
	LOG_INFO,
	LOG_INFO_RELEASE,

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

struct _stateDM{
	ID3D11BlendState* pBlendState;
	FLOAT BlendFactor[4];
	UINT SampleMask;

	//D3D11_VIEWPORT pViewPorts[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
	//UINT RSNumViewPorts;

	ID3D11DepthStencilState* pDepthStencilState;
	UINT StencilRef;

	ID3D11RasterizerState* pRasterizerState;

	ID3D11SamplerState* samplers[1];

	D3D11_PRIMITIVE_TOPOLOGY topology;

	ID3D11InputLayout* pInputLayout;

	ID3D11Buffer* pVSConstantBuffers[1];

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
	DirectX::XMUINT2 mOutputDimensions;
	DirectX::XMUINT2 mViewportDimensions;
	
	bool osd(char *type, UINT64 selectedShader, float *y, bool shader, wchar_t *osdString);
	template<class Overlay>
	void DrawShaderInfoLines(float *y);
	template<class Overlay, class Vector2>
	void DrawNotices(float *y);
	void DrawProfiling(float *y);
	void DrawFPS(float *y);
	void PostDrawOverlay();

	float coord_x_offset;

public:
	BaseOverlay(HackerDevice *pDevice, HackerContext *pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain);
	virtual ~BaseOverlay();

	virtual void DrawOverlay() {};
};

void ClearNotices();
void LogOverlayW(LogLevel level, const wchar_t *fmt, ...);
void LogOverlay(LogLevel level, char *fmt, ...);
class Overlay : public BaseOverlay
{
protected:
	Overlay(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain);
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
	virtual ~Overlay();

	DirectX::FXMVECTOR logColour(LogColour colour);
	DirectX::SpriteFont* logFont(LogFont font);

	template<class _Overlay>
	void __DrawOverlay(void);
	void _DrawOverlay(void);
	HRESULT InitDrawState();
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	void DrawProfiling(float* y);
	void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	void DrawNotice(OverlayNotice* notice, int level, float *y);
	void PostDrawOverlay();
	void DrawOutlinedString(DirectX::SpriteFont* font, wchar_t const* text, DirectX::XMFLOAT2 const& position, DirectX::FXMVECTOR color);
	//void DrawOverlay() override;
	void CreateStereoInfoString(wchar_t* info);

	template<class O>
	void DrawOverlay();

	virtual DirectX::XMFLOAT2 OffsetCoords(DirectX::XMFLOAT2 pos);
};

class Overlay3DMigoto : public Overlay
{
private:
	_state state;
public:
	Overlay3DMigoto(HackerDevice* pDevice, HackerContext* pContext, IDXGISwapChain1* pSwapChain);
	void SaveState();
	void RestoreState();
	void DrawOverlay() override;
};
class OverlayIMGUI : public BaseOverlay
{
protected:
	OverlayIMGUI(HackerDevice* pDevice, HackerContext* pContext, ID3D11Device1* pOrigDevice, ID3D11DeviceContext1* pOrigContext, IDXGISwapChain1* pSwapChain);
	ImColor primaryColour;
	void AddText(const ImFont* font, float font_size, const ImVec2& pos, ImU32 col, const char* text_begin, const char* text_end, float wrap_width, const ImVec4* cpu_fine_clip_rect);
	void AddRect(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags, float thickness);
	void AddRectFilled(const ImVec2& p_min, const ImVec2& p_max, ImU32 col, float rounding, ImDrawFlags flags);
	virtual ImVec2 ScaleCoords(ImVec2 pos);
	virtual ImVec2 OffsetCoords(ImVec2 pos);
	float scale;
	void CreateDeviceObjects();
private:
	bool _imgui_init;
	bool osd(char* type, UINT64 selectedShader, float* y, bool shader, char* osdString);
public:
	OverlayIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	OverlayIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain, ImColor primaryColour);
	std::unique_ptr<ImFont> mFont;
	std::unique_ptr<ImFont> mFontNotifications;
	std::unique_ptr<ImFont> mFontProfiling;
	virtual ~OverlayIMGUI();
	void Init(ID3D11Device1 *pOrigDevice, ID3D11DeviceContext1 *pOrigContext);

	bool IMGUIIsInit();

	virtual ImColor logColour(LogColour colour);
	virtual ImFont* logFont(LogFont font);

	void __DrawOverlay(void);
	void DrawShaderInfoLine(char* type, UINT64 selectedShader, float* y, bool shader);
	void DrawProfiling(float* y);
	virtual void DrawFPS(float* y);
	void DrawRectangle(float x, float y, float w, float h, float r, float g, float b, float opacity);
	virtual void DrawNotice(OverlayNotice* notice, int level, float *y);
	void PostDrawOverlay();
	void DrawOutlinedString(ImFont* font, char const* text, ImVec2 const& position, ImColor color);
	void CreateStereoInfoString(char* info);
	virtual void LayoutOverlay();
	template<class Overlay>
	void DrawOverlay();
};
template<class Overlay>
class OverlayDM : public Overlay
{
private:
	_stateDM state;
protected:
	HackerDeviceDirectMode* mHackerDeviceDM;
public:
	OverlayDM(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);

	HRESULT InitDrawState();
	void _DrawOverlay(void);
	//void DrawOverlay() override;
	void CreateStereoInfoString(wchar_t* info);
};
class OverlayDM1 : public OverlayDM<Overlay>
{
private:
	_stateDM state;
public:
	OverlayDM1(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	void SaveState();
	void RestoreState();
	void DrawOverlay() override;
};
class OverlayDMIMGUI : public OverlayDM<OverlayIMGUI>
{
public:
	OverlayDMIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	void DrawOverlay() override;
};
//template<class OverlayDM>
//class OverlayDM3DV : public OverlayDM
//{
//public:
//	OverlayDM3DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//	void DrawOverlay() override;
//	void DrawOverlayRight() override;
//};
//class OverlayDM13DV : public OverlayDM3DV<OverlayDM1>
//{
//public:
//	OverlayDM13DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//};
//class OverlayDMIMGUI3DV : public OverlayDM3DV<OverlayDMIMGUI>
//{
//public:
//	OverlayDMIMGUI3DV(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//};
//template<class O>
//class OverlayDoubleWidthOutput : public OverlayDM<O>
//{
//public:
//	OverlayDoubleWidthOutput(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//	void _DrawOverlay(void);
//	HRESULT InitDrawState();
//};
//class OverlayDoubleWidthOutputDM1 : public OverlayDoubleWidthOutput<Overlay>
//{
//public:
//	OverlayDoubleWidthOutputDM1(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//	DirectX::XMFLOAT2 OffsetCoords(DirectX::XMFLOAT2 pos) override;
//};
//class OverlayDoubleWidthOutputIMGUI : public OverlayDoubleWidthOutput<OverlayIMGUI>
//{
//public:
//	OverlayDoubleWidthOutputIMGUI(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
//	//ImVec2 ScaleCoords(ImVec2 pos) override;
//	ImVec2 OffsetCoords(ImVec2 pos) override;
//};
#include "OverlayIMGUITruGame.h"
class OverlayDMIMGUITruGame : public OverlayDM<OverlayIMGUITruGame>
{
public:
	OverlayDMIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	void DrawOverlay() override;
	HRESULT InitDrawState();
	void _DrawOverlay(void);
};
extern bool has_notice;
void CreateShaderCountString(char* counts);
// Max expected on-screen string size, used for buffer safe calls.
const int maxstring = 1024;
namespace ImGui
{
	namespace Colors
	{
		static ImColor LimeGreen = ImColor(DirectX::Colors::LimeGreen.f[0], DirectX::Colors::LimeGreen.f[1], DirectX::Colors::LimeGreen.f[2], DirectX::Colors::LimeGreen.f[3]);
		static ImColor Goldenrod = ImColor(DirectX::Colors::Goldenrod.f[0], DirectX::Colors::Goldenrod.f[1], DirectX::Colors::Goldenrod.f[2], DirectX::Colors::Goldenrod.f[3]);
		static ImColor Red = ImColor(DirectX::Colors::Red.f[0], DirectX::Colors::Red.f[1], DirectX::Colors::Red.f[2], DirectX::Colors::Red.f[3]);
		static ImColor OrangeRed = ImColor(DirectX::Colors::OrangeRed.f[0], DirectX::Colors::OrangeRed.f[1], DirectX::Colors::OrangeRed.f[2], DirectX::Colors::OrangeRed.f[3]);
		static ImColor Orange = ImColor(DirectX::Colors::Orange.f[0], DirectX::Colors::Orange.f[1], DirectX::Colors::Orange.f[2], DirectX::Colors::Orange.f[3]);
		static ImColor TruGameLightBlue = ImColor(44.0f / 255.0f, 166.0f / 255.0f, 224.0f / 255.0f);//#2CA6E0
		static ImColor TruGameBlue = ImColor(35.0f / 255.0f, 99.0f / 255.0f, 173.0f / 255.0f);//#2363AD
		static ImColor TruGameGrey = ImColor(128.0f / 255.0f, 128.0f / 255.0f, 128.0f / 255.0f);//#808080
		static ImColor TruGameLightGrey = ImColor(178.0f / 255.0f, 178.0f / 255.0f, 178.0f / 255.0f);//#B2B2B2
	}
};
//struct Colour
//{
//	Colour(DirectX::XMVECTORF32 colour, ImColor colourIMGUI) : colour(colour), colourIMGUI(colourIMGUI) {};
//	DirectX::XMVECTORF32 colour;
//	ImColor colourIMGUI;
//};
//struct LogFont
//{
//	LogFont(std::unique_ptr<DirectX::SpriteFont> Overlay::* logfont, std::unique_ptr<ImFont> OverlayIMGUI::* logfontIMGUI) : logfont(logfont), logfontIMGUI(logfontIMGUI) {};
//	std::unique_ptr<DirectX::SpriteFont> Overlay::* logfont;
//	std::unique_ptr<ImFont> OverlayIMGUI::* logfontIMGUI;
//};

//static Colour LogRed = Colour(DirectX::Colors::Red, ImGui::Colors::Red);
//static Colour LogOrangeRed = Colour(DirectX::Colors::OrangeRed, ImGui::Colors::OrangeRed);
//static Colour LogOrange = Colour(DirectX::Colors::Orange, ImGui::Colors::Orange);
//static Colour LogLimeGreen = Colour(DirectX::Colors::LimeGreen, ImGui::Colors::LimeGreen);
//
//static LogFont LogFontNotifications = LogFont(&Overlay::mFontNotifications, &OverlayIMGUI::mFontNotifications);
//static LogFont LogFontProfiling = LogFont(&Overlay::mFontNotifications, &OverlayIMGUI::mFontProfiling);
using namespace DirectX::Colors;
struct LogLevelParams {
	LogColour colour;
	DWORD duration;
	bool hide_in_release;
	LogFont font;
};
static struct LogLevelParams log_levels[] = {
	{LogColour::LogDire, 20000, false, LogFont::LogFontNotifications},     // DIRE
	{LogColour::LogWarning, 10000, false, LogFont::LogFontNotifications},  // WARNING
	{LogColour::LogWarning, 10000, false, LogFont::LogFontProfiling},      // WARNING_MONOSPACE
	{LogColour::LogNotice, 5000, true, LogFont::LogFontNotifications},     // NOTICE
	{LogColour::LogInfo, 2000, true, LogFont::LogFontNotifications},	   // INFO
	{LogColour::LogInfo, 2000, false, LogFont::LogFontNotifications},      // INFO_RELEASE
};