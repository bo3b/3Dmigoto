#pragma once
class OverlayIMGUITruGame : public OverlayIMGUI
{
private:
	int mOSDScale;
	int prevShowStereoParams;
	ID3D11ShaderResourceView* mOSDSmall;
	ID3D11ShaderResourceView* mOSDLarge;
	ID3D11ShaderResourceView* mOSDClose;
	ID3D11ShaderResourceView* mOSDZoom;
	std::unique_ptr<ImFont> mFontStereoParams;
	std::unique_ptr<ImFont> mFontStereoParams1;
	std::unique_ptr<ImFont> mFontIndicator;
	std::unique_ptr<ImFont> mFontIndicator1;
	ImVec2 window_pos;
	float osdWidth, osdHeight;
public:
	OverlayIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	virtual ~OverlayIMGUITruGame();

	HCURSOR mOSDCursor;

	ImColor logColour(LogColour colour) override;
	ImFont* logFont(LogFont font) override;

	void CreateDeviceObjects();
	void LayoutOverlay() override;
	void LayoutEye(std::string truGameWindow, int& next_frame_show_stereo_params, bool& isHovered, bool& popup, ImVec2& popupPos, ImVec2& popupSize, ImVec4& popupBg, int& hoveredCorner);
	void DrawFPS(float *y) override;
	void DrawNotice(OverlayNotice* notice, int level, float *y) override;
	ImVec2 OffsetCoords(ImVec2 pos) override;
	ImVec2 ScaleCoords(ImVec2 pos) override;

	bool IsMouseHovering(POINT p, bool popup, ImVec2 popupPos, ImVec2 popupSize, int next_frame_show_stereo_params);
	bool IsMouseHoveringImageButton(POINTS p);
};