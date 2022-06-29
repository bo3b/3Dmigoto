#pragma once

#include "vr.hpp"

#include <d3d11_1.h>

class vr_d3d11 : public vr
{
public:
    vr_d3d11(IDXGISwapChain* swapchain);
    ~vr_d3d11();

    void CreateSharedTexture();
    void CaptureVRFrame(ID3D11ShaderResourceView* doubleTex);

private:
    IDXGISwapChain* mSwapChain = nullptr;
};
