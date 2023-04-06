#include "Overlay.h"
#include <locale> 
#include <codecvt>
#include "FPSMonitor.h"
#include <WICTextureLoader.h>
#include "Input.h"
OverlayIMGUITruGame::OverlayIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayIMGUI(pDevice, pContext, pSwapChain, ImGui::Colors::TruGameLightBlue), mOSDSmall(nullptr), mOSDLarge(nullptr), mFontStereoParams(nullptr), mFontStereoParams1(nullptr), mFontIndicator(nullptr), mFontIndicator1(nullptr), mOSDScale(3)
	, mOSDClose(nullptr), mOSDZoom(nullptr), 
	mOSDCursor(nullptr), window_pos(ImVec2(-1.0f, -1.0f)), osdWidth(-1.0f), osdHeight(-1.0f), prevShowStereoParams((*G->show_stereo_params->get_pval()))
{
	Init(pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1());

	HMODULE handle = NULL;
	GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
		| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCWSTR)LogOverlay, &handle);

	mOSDCursor = (HICON)LoadImage(handle, MAKEINTRESOURCE(159), IMAGE_ICON, 48, 48, 0);
}

OverlayIMGUITruGame::~OverlayIMGUITruGame()
{
	if (mOSDSmall)
		mOSDSmall->Release();
	if (mOSDLarge)
		mOSDLarge->Release();
	if (mOSDClose)
		mOSDClose->Release();
	if (mOSDZoom)
		mOSDZoom->Release();
	if (mFontStereoParams)
		mFontStereoParams.release();
	if (mFontStereoParams1)
		mFontStereoParams1.release();
	if (mFontIndicator)
		mFontIndicator.release();
	if (mFontIndicator1)
		mFontIndicator1.release();
	if (mOSDCursor)
		DestroyCursor(mOSDCursor);

	if (_imgui_init && ImGui::GetIO().WantSaveIniSettings)
	{
		size_t iniDatSize = 0;
		const char* iniDat = ImGui::SaveIniSettingsToMemory(&iniDatSize);
		if (iniDatSize > 0)
		{
			G->imgui_config.clear();
			G->imgui_config.insert(G->imgui_config.begin(), iniDat, iniDat + iniDatSize);
			G->user_config_dirty |= (int)UserConfigDirty::TG;
		}
		ImGui::GetIO().WantSaveIniSettings = false;
	}	
}
ImColor OverlayIMGUITruGame::logColour(LogColour colour)
{
	switch (colour)
	{
	case LogColour::LogInfo:
		return ImGui::Colors::TruGameLightBlue;
	case LogColour::LogNotice:
		return ImGui::Colors::Orange;
	case LogColour::LogWarning:
		return ImGui::Colors::OrangeRed;
	case LogColour::LogDire:
		return ImGui::Colors::Red;
	};
}

ImFont* OverlayIMGUITruGame::logFont(LogFont font)
{
	switch (font)
	{
	case LogFont::LogFontNotifications:
		return mFontNotifications.get();
	case LogFont::LogFontProfiling:
		return mFontProfiling.get();
	}
}
void OverlayIMGUITruGame::LayoutOverlay()
{
	if ((*G->show_stereo_params->get_pval()))
	{
		if (!mOSDSmall)
		{
			ImGuiIO& io = ImGui::GetIO();
			HMODULE handle = NULL;
			GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
				| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCWSTR)LogOverlay, &handle);
			HRSRC rc = FindResource(handle, MAKEINTRESOURCE(145 + mOSDScale), L"PNG");
			HGLOBAL rcData = LoadResource(handle, rc);
			size_t pngSize = (size_t)SizeofResource(handle, rc);
			uint8_t const* pngBlob = static_cast<const uint8_t*>(LockResource(rcData));

			ID3D11Resource* pRes = nullptr;
			HRESULT hr = DirectX::CreateWICTextureFromMemory(mOrigDevice, pngBlob, pngSize, &pRes, &mOSDSmall);
			if (!FAILED(hr) && pRes)
			{
				/*if (gLogDebug)
				{
					D3D11_TEXTURE2D_DESC desc;
					ID3D11Texture2D* pTex = nullptr;
					hr = pRes->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&pTex);
					if (!FAILED(hr) && pTex)
					{
						pTex->GetDesc(&desc);
						LogDebug("Created spatial labs logo - width - %i, height - %i \n", desc.Width, desc.Height);
						pTex->Release();
					}
				}*/
				pRes->Release();
			}
			else {
				LogDebug("Failed to create spatial labs logo - %i,  pngSize - %i \n", hr, pngSize);
				mOSDSmall = nullptr;
			}
		}
		if (!mOSDLarge)
		{
			ImGuiIO& io = ImGui::GetIO();
			HMODULE handle = NULL;
			GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
				| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCWSTR)LogOverlay, &handle);
			HRSRC rc = FindResource(handle, MAKEINTRESOURCE(142 + mOSDScale), L"PNG");
			HGLOBAL rcData = LoadResource(handle, rc);
			size_t pngSize = (size_t)SizeofResource(handle, rc);
			uint8_t const* pngBlob = static_cast<const uint8_t*>(LockResource(rcData));

			ID3D11Resource* pRes = nullptr;
			HRESULT hr = DirectX::CreateWICTextureFromMemory(mOrigDevice, pngBlob, pngSize, &pRes, &mOSDLarge);
			if (!FAILED(hr) && pRes)
			{
				/*if (gLogDebug)
				{
					D3D11_TEXTURE2D_DESC desc;
					ID3D11Texture2D* pTex = nullptr;
					hr = pRes->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&pTex);
					if (!FAILED(hr) && pTex)
					{
						pTex->GetDesc(&desc);
						LogDebug("Created spatial labs logo - width - %i, height - %i \n", desc.Width, desc.Height);
						pTex->Release();
					}
				}*/
				pRes->Release();
			}
			else {
				LogDebug("Failed to create spatial labs logo - %i,  pngSize - %i \n", hr, pngSize);
				mOSDLarge = nullptr;
			}
		}
		if (!mOSDClose)
		{
			ImGuiIO& io = ImGui::GetIO();
			HMODULE handle = NULL;
			GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
				| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCWSTR)LogOverlay, &handle);
			HRSRC rc = FindResource(handle, MAKEINTRESOURCE(148 + mOSDScale), L"PNG");
			HGLOBAL rcData = LoadResource(handle, rc);
			size_t pngSize = (size_t)SizeofResource(handle, rc);
			uint8_t const* pngBlob = static_cast<const uint8_t*>(LockResource(rcData));

			ID3D11Resource* pRes = nullptr;
			HRESULT hr = DirectX::CreateWICTextureFromMemory(mOrigDevice, pngBlob, pngSize, &pRes, &mOSDClose);
			if (!FAILED(hr) && pRes)
			{
				/*if (gLogDebug)
				{
					D3D11_TEXTURE2D_DESC desc;
					ID3D11Texture2D* pTex = nullptr;
					hr = pRes->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&pTex);
					if (!FAILED(hr) && pTex)
					{
						pTex->GetDesc(&desc);
						LogDebug("Created spatial labs logo - width - %i, height - %i \n", desc.Width, desc.Height);
						pTex->Release();
					}
				}*/
				pRes->Release();
			}
			else {
				LogDebug("Failed to create spatial labs logo - %i,  pngSize - %i \n", hr, pngSize);
				mOSDClose = nullptr;
			}
		}
		if (!mOSDZoom)
		{
			ImGuiIO& io = ImGui::GetIO();
			ImGui::GetIO().WantCaptureMouse = true;
			HMODULE handle = NULL;
			GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
				| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				(LPCWSTR)LogOverlay, &handle);
			HRSRC rc = FindResource(handle, MAKEINTRESOURCE(151 + mOSDScale), L"PNG");
			HGLOBAL rcData = LoadResource(handle, rc);
			size_t pngSize = (size_t)SizeofResource(handle, rc);
			uint8_t const* pngBlob = static_cast<const uint8_t*>(LockResource(rcData));

			ID3D11Resource* pRes = nullptr;
			HRESULT hr = DirectX::CreateWICTextureFromMemory(mOrigDevice, pngBlob, pngSize, &pRes, &mOSDZoom);
			if (!FAILED(hr) && pRes)
			{
				/*if (gLogDebug)
				{
					D3D11_TEXTURE2D_DESC desc;
					ID3D11Texture2D* pTex = nullptr;
					hr = pRes->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&pTex);
					if (!FAILED(hr) && pTex)
					{
						pTex->GetDesc(&desc);
						LogDebug("Created spatial labs logo - width - %i, height - %i \n", desc.Width, desc.Height);
						pTex->Release();
					}
				}*/
				pRes->Release();
			}
			else {
				LogDebug("Failed to create spatial labs logo - %i,  pngSize - %i \n", hr, pngSize);
				mOSDZoom = nullptr;
			}
			/*if (!mBlendState)
			{
				D3D11_BLEND_DESC desc;
				desc.AlphaToCoverageEnable = FALSE;
				desc.IndependentBlendEnable = FALSE;
				for (int i = 0; i < 8; i++) {
					desc.RenderTarget[i].BlendEnable = TRUE;
					desc.RenderTarget[i].SrcBlend = D3D11_BLEND_ONE;
					desc.RenderTarget[i].DestBlend = D3D11_BLEND_INV_BLEND_FACTOR;
					desc.RenderTarget[i].BlendOp = D3D11_BLEND_OP_ADD;
					desc.RenderTarget[i].SrcBlendAlpha = D3D11_BLEND_ONE;
					desc.RenderTarget[i].DestBlendAlpha = D3D11_BLEND_ZERO;
					desc.RenderTarget[i].BlendOpAlpha = D3D11_BLEND_OP_ADD;
					desc.RenderTarget[i].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
				}
				mOrigDevice->CreateBlendState(&desc, &mBlendState);
			}*/
		}
	}
	if (G->imgui_config.size() == 0 || ImGui::GetIO().WantSaveIniSettings)
	{
		size_t iniDatSize = 0;
		const char* iniDat = ImGui::SaveIniSettingsToMemory(&iniDatSize);
		if (iniDatSize > 0)
		{
			G->imgui_config.insert(G->imgui_config.begin(), iniDat, iniDat + iniDatSize);
		}
		ImGui::GetIO().WantSaveIniSettings = false;
	}
	/*float blendFactor[] = { 1.0f, 1.0f, 1.0f, 0.5f };
	mOrigContext->OMSetBlendState(mBlendState, blendFactor, 0xffffffff);*/

	int next_frame_show_stereo_params = (*G->show_stereo_params->get_pval());
	coord_x_offset = 0.0f;
	bool isHovered = false;
	bool popup = false;
	ImVec2 popupPos;
	ImVec2 popupSize;
	ImVec4 popupBg;
	int hoveredCorner = -2;
	LayoutEye("TrueGame", next_frame_show_stereo_params, isHovered, popup, popupPos, popupSize, popupBg, hoveredCorner);
	
	POINT pos;
	real_GetCursorPos(&pos);
	HCURSOR curCursor = real_GetCursor();
	CURSORINFO ci;
	G->osd_override_cursor = G->osd_override_cursor_allowed && IsMouseHovering(pos, popup, popupPos, popupSize, next_frame_show_stereo_params) && (G->osd_override_cursor_enable || G->hide_cursor || (real_GetCursorInfo(&ci) && ci.hCursor != nullptr && (ci.flags & CURSOR_SHOWING)));
	if (G->osd_override_cursor) {
		if (curCursor != mOSDCursor)
			real_SetCursor(mOSDCursor);
	}
	else
	{
		if (curCursor == mOSDCursor)
			SetCurrentCursor();
	}

	if (G->stereo_osd) {
		coord_x_offset = mOutputDimensions.x;
		LayoutEye("TrueGameRight", next_frame_show_stereo_params, isHovered, popup, popupPos, popupSize, popupBg, hoveredCorner);
	}

	G->show_stereo_params->set_fval(next_frame_show_stereo_params);

	prevShowStereoParams = next_frame_show_stereo_params;

}
const float Pi = 3.141592f;
static void AddCircularProgressBar(const ImVec2& center, float radius, ImU32 col, float progress, float thickness, int num_segments = 0)
{
	if ((col & IM_COL32_A_MASK) == 0 || radius <= 0.0f)
		return;

	if (num_segments <= 0)
	{
		// Automatic segment count
		num_segments = ImGui::GetWindowDrawList()->_CalcCircleAutoSegmentCount(radius);
	}
	const float a_max = progress * Pi * 2;
	ImGui::GetWindowDrawList()->PathArcTo(center, radius, 0.0f, a_max, num_segments);
	ImGui::GetWindowDrawList()->PathStroke(col, ImDrawFlags_None, thickness);
}
void OverlayIMGUITruGame::LayoutEye(std::string truGameWindow, int &next_frame_show_stereo_params, bool &isHovered, bool& popup, ImVec2& popupPos, ImVec2& popupSize, ImVec4& popupBg, int& hoveredCorner)
{
	char osdString[maxstring];
	ImVec2 strSize;
	ImVec2 textPosition;
	float y = 10.0f;

	G->osd_opacity = min(max(G->osd_opacity, G->osd_opacity_min), G->osd_opacity_max);
	OSDDockPosition prevDockingPos = G->osd_dock_position;
	G->osd_dock_position = (OSDDockPosition)(int)(*G->next_osd_dock_position->get_pval());
	if (G->hunting == HUNTING_MODE_ENABLED) {
		// Top of screen
		CreateShaderCountString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		textPosition = ImVec2(float((mOutputDimensions.x) - strSize.x) / 2, y);
		DrawOutlinedString(mFont.get(), osdString, textPosition, primaryColour);
		y += strSize.y;

		DrawShaderInfoLines<OverlayIMGUI>(&y);

		// Bottom of screen
		CreateStereoInfoString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		textPosition = ImVec2(float(3840 - strSize.x) / 2, float(2160 - strSize.y - 20));
		DrawOutlinedString(mFont.get(), osdString, textPosition, primaryColour);
	}
	float thickness = 5.0f;
	ImColor col = ImColor(ImGui::Colors::TruGameLightBlue.Value.x, ImGui::Colors::TruGameLightBlue.Value.y, ImGui::Colors::TruGameLightBlue.Value.z, ImGui::Colors::TruGameLightBlue.Value.w * G->osd_change_indicator_opacity);
	if (G->show_osd_change_indicator == 1)
	{
		ImGui::GetWindowDrawList()->AddCircleFilled(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), (40.0f - (thickness / 2.0f)) * scale * mOSDScale, ImColor(0.0f, 0.0f, 0.0f, G->osd_change_indicator_opacity));
		AddCircularProgressBar(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), 40.0f * scale * mOSDScale, col, ((G->osd_depth - G->osd_depth_min) / (G->osd_depth_max - G->osd_depth_min)), thickness * scale * mOSDScale, (G->osd_depth_max - G->osd_depth_min));

		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, G->osd_change_indicator_opacity));
		ImGui::PushFont(mFontIndicator1.get());
		sprintf_s(osdString, maxstring, "Depth");
		strSize = mFontIndicator1->CalcTextSizeA(mFontIndicator1->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f - (((((40.0f - (thickness / 2.0f)) - (strSize.y / mOSDScale)) / 2.0f) + (strSize.y / mOSDScale)) * mOSDScale))))); 
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();

		ImGui::PushFont(mFontIndicator.get());
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(col));
		sprintf_s(osdString, maxstring, "%.0f%%", G->osd_depth);
		strSize = mFontIndicator->CalcTextSizeA(mFontIndicator->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f + ((((40.0f - (thickness / 2.0f)) - strSize.y) / 2.0f) * mOSDScale / 2.0f)))));
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();
	}
	else if (G->show_osd_change_indicator == 2)
	{
		ImGui::GetWindowDrawList()->AddCircleFilled(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), (40.0f - (thickness / 2.0f)) * scale * mOSDScale, ImColor(0.0f, 0.0f, 0.0f, G->osd_change_indicator_opacity));
		AddCircularProgressBar(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), 40.0f * scale * mOSDScale, col, ((G->osd_popout - G->osd_popout_min) / (G->osd_popout_max - G->osd_popout_min)), thickness  * scale * mOSDScale, (G->osd_popout_max - G->osd_popout_min));
		
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, G->osd_change_indicator_opacity));
		ImGui::PushFont(mFontIndicator1.get());
		sprintf_s(osdString, maxstring, "Popout");
		strSize = mFontIndicator1->CalcTextSizeA(mFontIndicator1->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f - (((((40.0f - (thickness / 2.0f)) - (strSize.y / mOSDScale)) / 2.0f) + (strSize.y / mOSDScale)) * mOSDScale)))));
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();

		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(col));
		ImGui::PushFont(mFontIndicator.get());
		sprintf_s(osdString, maxstring, "%.0f%%", G->popout_override >= 0 ? G->popout_override : G->osd_popout);
		strSize = mFontIndicator->CalcTextSizeA(mFontIndicator->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f + ((((40.0f - (thickness / 2.0f)) - strSize.y) / 2.0f) * mOSDScale / 2.0f)))));
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();
	}
	else if (G->show_osd_change_indicator == 3)
	{
		ImGui::GetWindowDrawList()->AddCircleFilled(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), (40.0f - (thickness / 2.0f)) * scale * mOSDScale, ImColor(0.0f, 0.0f, 0.0f, G->osd_change_indicator_opacity));
		AddCircularProgressBar(ScaleCoords(ImVec2(3840.0f / 2.0f, 2160.0f - 400.0f)), 40.0f * scale * mOSDScale, col, ((G->osd_opacity - G->osd_opacity_min) / (G->osd_opacity_max - G->osd_opacity_min)), thickness * scale * mOSDScale, (G->osd_opacity_max - G->osd_opacity_min));

		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 1, G->osd_change_indicator_opacity));
		ImGui::PushFont(mFontIndicator1.get());
		sprintf_s(osdString, maxstring, "Opacity");
		strSize = mFontIndicator1->CalcTextSizeA(mFontIndicator1->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f - (((((40.0f - (thickness / 2.0f)) - (strSize.y / mOSDScale)) / 2.0f) + (strSize.y / mOSDScale)) * mOSDScale))))); 
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();

		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(col));
		ImGui::PushFont(mFontIndicator.get());
		sprintf_s(osdString, maxstring, "%.0f%%", G->osd_opacity * 100.0f);
		strSize = mFontIndicator->CalcTextSizeA(mFontIndicator->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
		ImGui::SetCursorPos(ScaleCoords(ImVec2((3840.0f / 2.0f) - ((strSize.x / 2.0f) * mOSDScale), (2160.0f - 400.0f + ((((40.0f - (thickness / 2.0f)) - strSize.y) / 2.0f) * mOSDScale / 2.0f)))));
		ImGui::TextUnformatted(osdString);
		ImGui::PopFont();
		ImGui::PopStyleColor();
	}

	if ((*G->show_stereo_params->get_pval())){
		ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoBackground;
		window_pos = ImVec2(50.0f, 50.0f);
		if (G->osd_dock_position != OSDDockPosition::INVALID)
		{
			const float PAD = 50.0f;
			const ImGuiViewport* viewport = ImGui::GetMainViewport();
			ImVec2 work_pos = viewport->WorkPos; // Use work area to avoid menu-bar/task-bar, if any!
			ImVec2 work_size = viewport->WorkSize;
			if (G->stereo_osd)
				work_size.x /= 2;
			ImVec2 window_pos_pivot;
			window_pos.x = ((int)G->osd_dock_position & 1) ? (work_pos.x + work_size.x - PAD) : (work_pos.x + PAD);
			window_pos.y = ((int)G->osd_dock_position & 2) ? (work_pos.y + work_size.y - PAD) : (work_pos.y + PAD);
			window_pos_pivot.x = ((int)G->osd_dock_position & 1) ? 1.0f : 0.0f;
			window_pos_pivot.y = ((int)G->osd_dock_position & 2) ? 1.0f : 0.0f;
			ImGui::SetNextWindowPos(OffsetCoords(window_pos), ImGuiCond_Always, window_pos_pivot);
			window_flags |= ImGuiWindowFlags_NoMove;
		}
		else
			ImGui::SetNextWindowPos(OffsetCoords(window_pos), ImGuiCond_Always);

		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::Begin(truGameWindow.c_str(), reinterpret_cast<bool*>(true), window_flags);// ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground);

		float y = 50.0f;

		ImColor color = ImColor(ImGui::Colors::TruGameLightBlue.Value.x, ImGui::Colors::TruGameLightBlue.Value.y, ImGui::Colors::TruGameLightBlue.Value.z, ImGui::Colors::TruGameLightBlue.Value.w * G->osd_opacity);
		if (G->osd_override_cursor)
		{
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(color));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(color));
		}
		else {
			ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
		}
		ImGui::PushFont(mFontStereoParams.get());
		ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(color));
		if ((*G->show_stereo_params->get_pval()) == 2)
		{
			osdWidth = 168.0f * mOSDScale;
			osdHeight = 260.0f * mOSDScale;
			ImGui::SetWindowSize(ScaleCoords(ImVec2(osdWidth, osdHeight)), ImGuiCond_Always);
			ImGui::SetCursorPos(ImVec2(0, 0));
			ImGui::Image((void*)mOSDLarge, OffsetCoords(ImVec2(osdWidth, osdHeight)), ImVec2(0, 0), ImVec2(1, 1), ImColor(1.0f, 1.0f, 1.0f, G->osd_opacity));
			
			float closeX = (140.0f * mOSDScale);
			float closeY = (18.0f * mOSDScale);
			
			ImGui::SetCursorPos(ScaleCoords(ImVec2(closeX, closeY)));

			if (coord_x_offset == 0)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (isHovered)
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(color));
			else
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));


			if (ImGui::ImageButton("icon_close", (void*)mOSDClose, ScaleCoords(ImVec2((12.0f * mOSDScale), (12.0f * mOSDScale))), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0, 0, 0, 0), ImVec4(1.0f, 1.0f, 1.0f, G->osd_opacity)))
			{
				if (coord_x_offset == 0)
				{
					next_frame_show_stereo_params = 0;
				}
			}

			if (coord_x_offset == 0 && ImGui::IsItemHovered())
				isHovered = true;

			ImGui::PopStyleColor();

			if (G->dm_stereo_enabled) {
				strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, "On");
				ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (54.19f * mOSDScale))));
				ImGui::TextUnformatted("On");
			}
			else {
				strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, "Off");
				ImGui::SetCursorPos(ScaleCoords(ImVec2((151.28f - strSize.x) * mOSDScale, (54.19f * mOSDScale))));
				ImGui::TextUnformatted("Off");
			}

			sprintf_s(osdString, maxstring, "%.0f%%", G->osd_depth);
			strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (94.19f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%.0f%%", G->popout_override >= 0 ? G->popout_override :  G->osd_popout);
			strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (134.19f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%.0f%%", G->osd_opacity * 100.0f);
			strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (175.33f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			float top_right_x = 151.28f;
			float top_right_y = 216.33f;
			float length = 15.31f;
			ImVec2 curPos = ImGui::GetWindowPos();
			switch (G->osd_dock_position)
			{
			case OSDDockPosition::TopRight:
				ImGui::GetWindowDrawList()->AddTriangleFilled(OffsetCoords(ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), color);
				break;
			case OSDDockPosition::BottomRight:
				ImGui::GetWindowDrawList()->AddTriangleFilled(OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), OffsetCoords(ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), color);
				break;
			case OSDDockPosition::BottomLeft:
				ImGui::GetWindowDrawList()->AddTriangleFilled(OffsetCoords(ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), OffsetCoords( ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), color);
				break;
			default:
				ImGui::GetWindowDrawList()->AddTriangleFilled(OffsetCoords(ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2((top_right_x * mOSDScale) + curPos.x, (top_right_y * mOSDScale) + curPos.y)), OffsetCoords(ImVec2(((top_right_x - length) * mOSDScale) + curPos.x, ((top_right_y + length) * mOSDScale) + curPos.y)), color);
				break;
			}
			
			ImGui::PushFont(mFontStereoParams1.get());
			ImColor color1 = ImColor(ImGui::Colors::TruGameLightGrey.Value.x, ImGui::Colors::TruGameLightGrey.Value.y, ImGui::Colors::TruGameLightGrey.Value.z, ImGui::Colors::TruGameLightGrey.Value.w * G->osd_opacity);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(color1));

			sprintf_s(osdString, maxstring, "%s", osd_cycle_display_mode.c_str());
			strSize = mFontStereoParams1->CalcTextSizeA(mFontStereoParams1->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((131.28f - strSize.x)* mOSDScale), (19.89f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%s", osd_toggle_stereo.c_str());
			ImGui::SetCursorPos(ScaleCoords(ImVec2((24.28f * mOSDScale), (69.89f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%s / %s", osd_decrease_depth.c_str(), osd_increase_depth.c_str());
			ImGui::SetCursorPos(ScaleCoords(ImVec2((24.28f * mOSDScale), (109.89f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%s / %s", osd_decrease_popout.c_str(), osd_increase_popout.c_str());
			ImGui::SetCursorPos(ScaleCoords(ImVec2((24.28f * mOSDScale), (150.89f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%s / %s", osd_decrease_opacity.c_str(), osd_increase_opacity.c_str());
			ImGui::SetCursorPos(ScaleCoords(ImVec2((24.28f * mOSDScale), (192.23f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%s", osd_cycle_docking_position.c_str());
			ImGui::SetCursorPos(ScaleCoords(ImVec2((24.28f * mOSDScale), (233.23f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			ImGui::PopStyleColor();
			ImGui::PopFont();
		}
		else {
			osdWidth = 168.0f * mOSDScale;
			osdHeight = 136.0f * mOSDScale;
			ImGui::SetWindowSize(ScaleCoords(ImVec2(osdWidth, osdHeight)), ImGuiCond_Always);
			ImGui::SetCursorPos(ImVec2(0, 0));
			ImGui::Image((void*)mOSDSmall, OffsetCoords(ImVec2(osdWidth, osdHeight)), ImVec2(0, 0), ImVec2(1, 1), ImColor(1.0f, 1.0f, 1.0f, G->osd_opacity));
						
			float zoomX = (140.0f * mOSDScale);
			float zoomY = (18.0f * mOSDScale);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(zoomX, zoomY)));
			if (coord_x_offset == 0)
			{
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			}
			else if (isHovered)
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(color));
			else
				ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
			
			if (ImGui::ImageButton("icon_zoom", (void*)mOSDZoom, ScaleCoords(ImVec2(12.0f * mOSDScale, 12.0f * mOSDScale)), ImVec2(0, 0), ImVec2(1, 1), ImVec4(0, 0, 0, 0), ImVec4(1.0f, 1.0f, 1.0f, G->osd_opacity)))
			{
				if (coord_x_offset == 0)
					next_frame_show_stereo_params = 2;
			}

			if (coord_x_offset == 0 && ImGui::IsItemHovered())
				isHovered = true;

			ImGui::PopStyleColor();

			if (G->dm_stereo_enabled) {
				strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, "On");
				ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (54.19f * mOSDScale))));
				ImGui::TextUnformatted("On");
			}
			else {
				strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, "Off");
				ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x)* mOSDScale), (54.19f * mOSDScale))));
				ImGui::TextUnformatted("Off");
			}
			sprintf_s(osdString, maxstring, "%.0f%%", G->osd_depth);
			strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (78.19f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			sprintf_s(osdString, maxstring, "%.0f%%", G->popout_override >= 0 ? G->popout_override : G->osd_popout);
			strSize = mFontStereoParams->CalcTextSizeA(mFontStereoParams->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((151.28f - strSize.x) * mOSDScale), (102.19f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			ImGui::PushFont(mFontStereoParams1.get());
			ImColor color1 = ImColor(ImGui::Colors::TruGameLightGrey.Value.x, ImGui::Colors::TruGameLightGrey.Value.y, ImGui::Colors::TruGameLightGrey.Value.z, ImGui::Colors::TruGameLightGrey.Value.w * G->osd_opacity);
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(color1));

			sprintf_s(osdString, maxstring, "%s", osd_cycle_display_mode.c_str());
			strSize = mFontStereoParams1->CalcTextSizeA(mFontStereoParams1->FontSize / (scale * mOSDScale), FLT_MAX, 0.0f, osdString);
			ImGui::SetCursorPos(ScaleCoords(ImVec2(((131.28f - strSize.x)* mOSDScale), (19.89f * mOSDScale))));
			ImGui::TextUnformatted(osdString);

			ImGui::PopStyleColor();
			ImGui::PopFont();

		}
		ImGui::PopStyleColor();
		
		if (coord_x_offset == 0) {
			if (ImGui::BeginPopupContextWindow())
			{
				popup = true;
				popupPos = ImGui::GetMousePosOnOpeningCurrentPopup();
				popupSize = ImGui::GetWindowSize();
				popupBg = ImGui::GetStyleColorVec4(ImGuiCol_PopupBg);
				
				if (ImGui::MenuItem("Top-left", NULL, G->osd_dock_position == OSDDockPosition::TopLeft))  G->osd_dock_position = OSDDockPosition::TopLeft;
				if (ImGui::IsItemHovered(0))
					hoveredCorner = 0;
				if (ImGui::MenuItem("Top-right", NULL, G->osd_dock_position == OSDDockPosition::TopRight))  G->osd_dock_position = OSDDockPosition::TopRight;
				if (ImGui::IsItemHovered(0))
					hoveredCorner = 1;
				if (ImGui::MenuItem("Bottom-left", NULL, G->osd_dock_position == OSDDockPosition::BottomLeft))  G->osd_dock_position = OSDDockPosition::BottomLeft;
				if (ImGui::IsItemHovered(0))
					hoveredCorner = 2;
				if (ImGui::MenuItem("Bottom-right", NULL, G->osd_dock_position == OSDDockPosition::BottomRight))  G->osd_dock_position = OSDDockPosition::BottomRight;
				if (ImGui::IsItemHovered(0))
					hoveredCorner = 3;
				ImGui::EndPopup();
			}
		}
		ImGui::PopFont();

		ImGui::PopStyleColor();
		ImGui::PopStyleColor();

		window_pos = ImGui::GetWindowPos();
		ImGui::End();
	
		if (coord_x_offset > 0)
		{
			if (popup)
			{
				ImGui::PushStyleColor(ImGuiCol_WindowBg, popupBg);
				ImGui::SetNextWindowPos(OffsetCoords(popupPos), ImGuiCond_Always);
				ImGui::SetNextWindowSize(popupSize, ImGuiCond_Always);
				ImGui::Begin("docking_right", reinterpret_cast<bool*>(true), ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoTitleBar);
				
				if (hoveredCorner == 0) {
					if (ImGui::MenuItem("Top-left", NULL, G->osd_dock_position == OSDDockPosition::TopLeft))  G->osd_dock_position = OSDDockPosition::TopLeft;
				}else
					if (ImGui::MenuItem("Top-left", NULL, G->osd_dock_position == OSDDockPosition::TopLeft))  G->osd_dock_position = OSDDockPosition::TopLeft;
				
				if (hoveredCorner == 1) {
					if (ImGui::MenuItem("Top-right", NULL, G->osd_dock_position == OSDDockPosition::TopRight))  G->osd_dock_position = OSDDockPosition::TopRight;
				}else
					if (ImGui::MenuItem("Top-right", NULL, G->osd_dock_position == OSDDockPosition::TopRight))  G->osd_dock_position = OSDDockPosition::TopRight;

				if (hoveredCorner == 2) {
					if (ImGui::MenuItem("Bottom-left", NULL, G->osd_dock_position == OSDDockPosition::BottomLeft))  G->osd_dock_position = OSDDockPosition::BottomLeft;
				}else
					if (ImGui::MenuItem("Bottom-left", NULL, G->osd_dock_position == OSDDockPosition::BottomLeft))  G->osd_dock_position = OSDDockPosition::BottomLeft;

				if (hoveredCorner == 3) {
					if (ImGui::MenuItem("Bottom-right", NULL, G->osd_dock_position == OSDDockPosition::BottomRight))  G->osd_dock_position = OSDDockPosition::BottomRight;
				}else
					if (ImGui::MenuItem("Bottom-right", NULL, G->osd_dock_position == OSDDockPosition::BottomRight))  G->osd_dock_position = OSDDockPosition::BottomRight;

				ImGui::End();
				ImGui::PopStyleColor();
			}
		}
		ImGui::PopStyleVar();
	}

	if (ImGui::GetIO().WantSaveIniSettings || prevDockingPos != G->osd_dock_position || prevShowStereoParams != next_frame_show_stereo_params || G->prev_osd_opacity != G->osd_opacity) {
		G->user_config_dirty |= (int)UserConfigDirty::TG;
	}
	G->next_osd_dock_position->set_fval((float)G->osd_dock_position);
	G->prev_osd_opacity = G->osd_opacity;
	float _y = (mOutputDimensions.y) - 10.0f;

	if (G->show_fps_monitor)
		DrawFPS(&_y);

	if (has_notice)
		DrawNotices<OverlayIMGUI, ImVec2>(&_y);

	if (Profiling::mode != Profiling::Mode::NONE)
		DrawProfiling(&y);
}
void OverlayIMGUITruGame::DrawFPS(float *y)
{
	BaseOverlay::DrawFPS(y);
	using convert_type = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_type, wchar_t> converter;
	std::string converted_str = converter.to_bytes(FPSText);
	ImVec2 strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, converted_str.c_str());
	if (strSize.y > 0) {
		*y -= (strSize.y + 10);
		DrawOutlinedString(mFont.get(), converted_str.c_str(), ImVec2(0, *y), primaryColour);
	}
}

void OverlayIMGUITruGame::DrawNotice(OverlayNotice* notice, int level, float* y)
{
	using convert_type = std::codecvt_utf8<wchar_t>;
	std::wstring_convert<convert_type, wchar_t> converter;
	std::string converted_str = converter.to_bytes(notice->message);
	ImFont* font = logFont(log_levels[level].font);
	ImVec2 strSize = font->CalcTextSizeA(font->FontSize / scale, FLT_MAX, 0.0f, converted_str.c_str());

	if (strSize.y > 0)
	{
		*y -= (strSize.y + 10);

		DrawRectangle(0, *y, strSize.x + 6, strSize.y, 0, 0, 0, 0.75);

		ImColor colour = logColour(log_levels[level].colour);
		AddText(font, font->FontSize, ImVec2(0, *y), colour, converted_str.c_str(), 0, 0.0f, 0);
	}
}
ImVec2 OverlayIMGUITruGame::ScaleCoords(ImVec2 pos)
{
	return ImVec2(ceil(pos.x * scale), ceil(pos.y * scale));
}
bool OverlayIMGUITruGame::IsMouseHovering(POINT p, bool popup, ImVec2 popupPos, ImVec2 popupSize, int next_frame_show_stereo_params)
{
	if (next_frame_show_stereo_params == 0 || window_pos.x == -1.0f || window_pos.y == -1.0f || osdWidth == -1.0f || osdHeight == 1.0f)
		return false;
	ImVec2 scaled_window_pos_xy = ScaleCoords(window_pos);
	ImVec2 scaled_window_pos_zw = ScaleCoords(ImVec2(window_pos.x + osdWidth, window_pos.y + osdHeight));
	if (p.x >= scaled_window_pos_xy.x && p.x <= scaled_window_pos_zw.x && p.y >= scaled_window_pos_xy.y && p.y <= scaled_window_pos_zw.y)
		return true;

	if (popup)
	{
		if (p.x >= popupPos.x && p.x <= (popupPos.x + popupSize.x) && p.y >= popupPos.y && p.y <= (popupPos.y + popupSize.y))
			return true;
	}

	return false;
}
bool OverlayIMGUITruGame::IsMouseHoveringImageButton(POINTS p)
{
	if ((*G->show_stereo_params->get_pval()) == 0 || window_pos.x == -1.0f || window_pos.y == -1.0f || osdWidth == -1.0f || osdHeight == 1.0f)
		return false;
	float X = 140.0f;
	float Y = 18.0f;
	ImVec2 scaled_pos_xy = ScaleCoords(ImVec2(window_pos.x + X, window_pos.y + Y));
	ImVec2 scaled_pos_zw = ScaleCoords(ImVec2(window_pos.x + X + 12.0f, window_pos.y + Y + 12.0f));
	if (p.x >= scaled_pos_xy.x && p.x <= scaled_pos_zw.x && p.y >= scaled_pos_xy.y && p.y <= scaled_pos_zw.y)
		return true;
	return false;
}
ImVec2 OverlayIMGUITruGame::OffsetCoords(ImVec2 pos)
{
	return ImVec2(ceil(coord_x_offset + (pos.x * scale)), ceil(pos.y * scale));
}
void OverlayIMGUITruGame::CreateDeviceObjects()
{
	if (mFont) {
		mFont.release();
		mFont = nullptr;
	}
	if (mFontNotifications) {
		mFontNotifications.release();
		mFontNotifications = nullptr;
	}
	if (mFontProfiling) {
		mFontProfiling.release();
		mFontProfiling = nullptr;
	}
	if (mFontStereoParams) {
		mFontStereoParams.release();
		mFontStereoParams = nullptr;
	}
	if (mFontStereoParams1) {
		mFontStereoParams1.release();
		mFontStereoParams1 = nullptr;
	}
	if (mFontIndicator) {
		mFontIndicator.release();
		mFontIndicator = nullptr;
	}
	if (mFontIndicator1) {
		mFontIndicator1.release();
		mFontIndicator1 = nullptr;
	}

	ImGuiIO& io = ImGui::GetIO();
	HMODULE handle = NULL;
	GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
		| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
		(LPCWSTR)LogOverlay, &handle);
	HRSRC rc = FindResource(handle, MAKEINTRESOURCE(136), L"TTF");
	HGLOBAL rcData = LoadResource(handle, rc);
	DWORD fontSize = SizeofResource(handle, rc);
	LPVOID fontBlob = LockResource(rcData);

	ImFontConfig cfg;
	cfg.FontDataOwnedByAtlas = false;
	mFont.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 72.0f * scale, &cfg));
	mFontNotifications.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 48.0f * scale, &cfg));
	mFontProfiling.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 36.0f * scale, &cfg));
	mFontStereoParams.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 15.0f * mOSDScale * scale, &cfg));
	mFontStereoParams1.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 12.5f * mOSDScale * scale, &cfg));
	mFontIndicator.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 15.0f * mOSDScale * scale * 1.05f, &cfg));
	mFontIndicator1.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 15.0f * mOSDScale * scale * 1.1f, &cfg));
};
