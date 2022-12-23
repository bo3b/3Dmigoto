#include "Overlay.h"
#include <locale> 
#include <codecvt>
#include "FPSMonitor.h"
#include <WICTextureLoader.h>
OverlayIMGUITruGame::OverlayIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain)
	: OverlayIMGUI(pDevice, pContext, pSwapChain, ImGui::Colors::TruGameLightBlue), mSpatialLabsLogo(nullptr), mFontTruGames(nullptr), mFontStereoParams(nullptr)
{
	Init(pDevice->GetPassThroughOrigDevice1(), pContext->GetActualPassThroughOrigContext1());
}

OverlayIMGUITruGame::~OverlayIMGUITruGame()
{
	if (mSpatialLabsLogo)
		mSpatialLabsLogo->Release();
	if (mFontStereoParams)
		mFontStereoParams.release();
	if (mFontTruGames)
		mFontTruGames.release();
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
	if (G->show_stereo_params && !mSpatialLabsLogo)
	{
		ImGuiIO& io = ImGui::GetIO();
		HMODULE handle = NULL;
		GetModuleHandleEx(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
			| GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCWSTR)LogOverlay, &handle);
		HRSRC rc = FindResource(handle, MAKEINTRESOURCE(140), L"PNG");
		HGLOBAL rcData = LoadResource(handle, rc);
		size_t pngSize = (size_t)SizeofResource(handle, rc);
		uint8_t const* pngBlob = static_cast<const uint8_t*>(LockResource(rcData));

		ID3D11Resource* pRes = nullptr;
		HRESULT hr = DirectX::CreateWICTextureFromMemory(mOrigDevice, pngBlob, pngSize, &pRes, &mSpatialLabsLogo);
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
			mSpatialLabsLogo = nullptr;
		}
	}
	coord_x_offset = 0.0f;
	LayoutEye("TruGameLeft");
	coord_x_offset = mOutputDimensions.x;
	LayoutEye("TruGameRight");
}
void OverlayIMGUITruGame::LayoutEye(std::string truGameWindow)
{
	char osdString[maxstring];
	ImVec2 strSize;
	ImVec2 textPosition;
	float y = 10.0f;

	if (G->hunting == HUNTING_MODE_ENABLED) {
		// Top of screen
		CreateShaderCountString(osdString);
		strSize = mFont->CalcTextSizeA(mFont->FontSize / scale, FLT_MAX, 0.0f, osdString);
		textPosition = ImVec2(float((mOutputDimensions.x) - strSize.x) / 2, y);
		DrawOutlinedString(mFont.get(), osdString, textPosition, primaryColour);
		y += strSize.y;

		DrawShaderInfoLines<OverlayIMGUI>(&y);
	}
	if (G->show_stereo_params)
	{
		ImGui::PopStyleColor();
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 8.0f);
		ImGui::PushStyleColor(ImGuiCol_Border, ImGui::Colors::TruGameLightBlue.Value);
		ImGui::Begin(truGameWindow.c_str(), reinterpret_cast<bool*>(true), ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoInputs);

		float y = 50.0f;

		ImGui::SetWindowPos(OffsetCoords(ImVec2(50, 50)), ImGuiCond_Always);

		ImGui::GetWindowDrawList()->AddRectFilled(OffsetCoords(ImVec2(50.0f, 50.0f)), OffsetCoords(ImVec2(646.0f, 196.0f)), IM_COL32_WHITE);
		ImGui::GetWindowDrawList()->AddImage((void*)mSpatialLabsLogo, OffsetCoords(ImVec2(50.0f, 50.0f)), OffsetCoords(ImVec2(646.0f, 196.0f)));// , ImVec2(0, 0), ImVec2(1, 1), ImColor(1, 1, 1, 1));

		strSize = mFont->CalcTextSizeA(mFontTruGames->FontSize / scale, FLT_MAX, 0.0f, "TrueGame");
		textPosition = ImVec2(50.0f + ((600.0f - strSize.x) / 2), 196.0f + ((196.0f - 50.0f) - strSize.y) / 2);
		ImGui::GetWindowDrawList()->AddText(mFontTruGames.get(), mFontTruGames->FontSize, OffsetCoords(textPosition), ImGui::Colors::TruGameLightBlue, "TrueGame");
		y = 196.0f + (196.0f - 50.0f);
		ImGui::GetWindowDrawList()->AddLine(OffsetCoords(ImVec2(70.f, y)), OffsetCoords(ImVec2(50.0f + 580.0f, y)), ImGui::Colors::TruGameLightBlue, 8.0f);
		y += 100.0f;
		if (G->dm_stereo_enabled)
			ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(100.0f, y)), ImGui::Colors::TruGameLightGrey, "3D Mode: [ON]");
		else
			ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(100.0f, y)), ImGui::Colors::TruGameLightGrey, "3D Mode: [OFF]");

		y += 62.0f;
		strSize = mFont->CalcTextSizeA(mFontStereoParams->FontSize / scale, FLT_MAX, 0.0f, "CTRL + T");
		ImVec2 circleCenter = ImVec2(125.0f, y + (strSize.y / 2));
		ImGui::GetWindowDrawList()->AddCircleFilled(OffsetCoords(circleCenter), 10.0f, ImGui::Colors::TruGameLightBlue);
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(200.0f, y)), ImGui::Colors::TruGameLightGrey, "CTRL + T");
		y += 75.0f;
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(100.0f, y)), ImGui::Colors::TruGameLightGrey, "OSD Toggle");
		y += 62.0f;
		strSize = mFont->CalcTextSizeA(mFontStereoParams->FontSize / scale, FLT_MAX, 0.0f, "CTRL + F1");
		circleCenter = ImVec2(125.0f, y + (strSize.y / 2));
		ImGui::GetWindowDrawList()->AddCircleFilled(OffsetCoords(circleCenter), 10.0f, ImGui::Colors::TruGameLightBlue);
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(200.0f, y)), ImGui::Colors::TruGameLightGrey, "CTRL + F1");

		y += strSize.y + 100.0f;
		sprintf_s(osdString, maxstring, "Depth: [%.0f%%]", G->dm_separation);

		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(100.0f, y)), ImGui::Colors::TruGameLightGrey, osdString);
		y += 62.0f;
		strSize = mFont->CalcTextSizeA(mFontStereoParams->FontSize / scale, FLT_MAX, 0.0f, "CTRL + F3/F4");
		circleCenter = ImVec2(125.0f, y + (strSize.y / 2));
		ImGui::GetWindowDrawList()->AddCircleFilled(OffsetCoords(circleCenter), 10.0f, ImGui::Colors::TruGameLightBlue);
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(200.0f, y)), ImGui::Colors::TruGameLightGrey, "CTRL + F3/F4");

		y += 75.0f;
		if (G->popout_override >= 0.0f)
			sprintf_s(osdString, maxstring, "Popout: [%.0f%%]", G->popout_override);
		else {
			if (G->dm_auto_convergence > 0)
				sprintf_s(osdString, maxstring, "Popout: [%.0f%%]", (max((G->dm_popout_bias - G->popout_ac_bias_min), 0.0f) / G->popout_ac_bias_step));
			else
				sprintf_s(osdString, maxstring, "Popout: [%.0f%%]", (max((G->dm_convergence - G->popout_conv_min), 0.0f) / G->popout_conv_step));
		}
		
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(100.0f, y)), ImGui::Colors::TruGameLightGrey, osdString);
		y += 62.0f;
		strSize = mFont->CalcTextSizeA(mFontStereoParams->FontSize / scale, FLT_MAX, 0.0f, "CTRL + F5/F6");
		circleCenter = ImVec2(125.0f, y + (strSize.y / 2));
		ImGui::GetWindowDrawList()->AddCircleFilled(OffsetCoords(circleCenter), 10.0f, ImGui::Colors::TruGameLightBlue);
		ImGui::GetWindowDrawList()->AddText(mFontStereoParams.get(), mFontStereoParams->FontSize, OffsetCoords(ImVec2(200.0f, y)), ImGui::Colors::TruGameLightGrey, "CTRL + F5/F6");
		y += strSize.y + 100.0f;

		ImGui::SetWindowSize(ScaleCoords(ImVec2(600, y - 50.0f)), ImGuiCond_Always);

		ImGui::End();
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
	}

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
	if (mFontTruGames) {
		mFontTruGames.release();
		mFontTruGames = nullptr;
	}
	if (mFontStereoParams) {
		mFontStereoParams.release();
		mFontStereoParams = nullptr;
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
	mFontStereoParams.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 48.0f * scale, &cfg));
	mFontTruGames.reset(io.Fonts->AddFontFromMemoryTTF((void*)fontBlob, fontSize, 56.0f * scale, &cfg));
};
