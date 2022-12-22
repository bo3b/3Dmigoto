#pragma once
class OverlayIMGUITruGame : public OverlayIMGUI
{
private:
	ID3D11ShaderResourceView* mSpatialLabsLogo;
	std::unique_ptr<ImFont> mFontStereoParams;
	std::unique_ptr<ImFont> mFontTruGames;
public:
	OverlayIMGUITruGame(HackerDeviceDirectMode* pDevice, HackerContextDirectMode* pContext, IDXGISwapChain1* pSwapChain);
	virtual ~OverlayIMGUITruGame();

	ImColor logColour(LogColour colour) override;
	ImFont* logFont(LogFont font) override;

	void CreateDeviceObjects();
	void LayoutOverlay() override;
	void LayoutEye(std::string truGameWindow);
	void DrawFPS(float *y) override;
	void DrawNotice(OverlayNotice* notice, int level, float *y) override;
	ImVec2 OffsetCoords(ImVec2 pos) override;
	ImVec2 ScaleCoords(ImVec2 pos) override;
};