
#include <d3d11.h>
#include <d3d11_1.h>

#ifdef _WIN64

#include "SR\SpatialLabs3D.h"
#include "SR\\RenderToTex.h"


//***************************************************************************
// SpatialLabs3D integration for 3DMigoto
// Helifax (Octavian Vasilovici) Jan. 2022
//***************************************************************************

//#pragma optimize("", off)
namespace SR
{
	bool _is_sr_started = false;
	bool _resources_removed = false;
	TextureRenderer::RenderToTex* _render_to_tex = nullptr;
	// ----------------------------------------------------------------------------

	void RenderFrame(IDXGISwapChain1* swapChain, ID3D11Texture2D* back_buffer)
	{
		// The reason we need all this stuff is simple;
		// The weaver has a RTV in a special from a texture in a fixed format!
		// We cannot simply copy our textures into it's texture due to format mismatch.
		// So, as a result we render to a quad and position both views to be side by side scaled to the correct full SBS resolution for the weaver to display the image right
		// This resolution is always 2x 3860 x 2160.

		//ID3D11Texture2D* back_buffer = nullptr;
		D3D11_TEXTURE2D_DESC desc;
		ID3D11Device* device = nullptr;
		ID3D11DeviceContext* context = nullptr;

		if (back_buffer)
		{
			back_buffer->GetDesc(&desc);
			back_buffer->GetDevice(&device);
			device->GetImmediateContext(&context);

			if (!SR::_is_sr_started)
			{
				SpatialLabs3D::WeavingInfo info;
				info._device = device;
				info._deviceContext = context;
				info._render_width = GetSystemMetrics(SM_CXSCREEN);
				info._render_height = GetSystemMetrics(SM_CYSCREEN);

				SpatialLabs3D::StartSRWeaver(info);
				SR::_is_sr_started = true;
			}

			// Render to texture 
			if (SR::_render_to_tex == nullptr)
			{
				SR::_render_to_tex = new TextureRenderer::RenderToTex;
				TextureRenderer::RenderDetails newSwapChainDetails;

				newSwapChainDetails._device = device;
				newSwapChainDetails._context = context;
				newSwapChainDetails._game_swap_chain = swapChain;
				newSwapChainDetails._game_width = (float)desc.Width;
				newSwapChainDetails._game_height = (float)desc.Height;
				SR::_render_to_tex->UpdateDetails(newSwapChainDetails);
			}

			// Update our information
			if (_resources_removed)
			{
				TextureRenderer::RenderDetails newSwapChainDetails;
				newSwapChainDetails._device = device;
				newSwapChainDetails._context = context;
				newSwapChainDetails._game_swap_chain = swapChain;
				newSwapChainDetails._game_width = (float)desc.Width;
				newSwapChainDetails._game_height = (float)desc.Height;
				SR::_render_to_tex->UpdateDetails(newSwapChainDetails);
				_resources_removed = false;
			}

			D3D11_VIEWPORT viewport{};
			ID3D11RenderTargetView* view = nullptr;

			// Save the game D3D State before we go further as we are going to start rendering!
			SR::_render_to_tex->SaveD3DState();

			// Because SpatialLabs format is locked in and the game back buffer is different, we can't simply just copy the resource (format mismatch)
			// So we render to the texture instead!
			SpatialLabs3D::GetRTV(&view);
			SR::_render_to_tex->GetDeviceContext()->OMSetRenderTargets(1, &view, nullptr);

			// LEFT EYE
			viewport.TopLeftX = 0;
			viewport.TopLeftY = 0;
			viewport.Width = (float)desc.Width;
			viewport.Height = (float)desc.Height;
			viewport.MinDepth = 0.0f;
			viewport.MaxDepth = 1.0f;
			SR::_render_to_tex->SetViewPort(viewport);
			SR::_render_to_tex->Render(back_buffer, 0);

			// RIGHT EYE
			viewport.TopLeftX = (float)desc.Width;
			viewport.TopLeftY = 0;
			viewport.Width = (float)desc.Width;
			viewport.Height = (float)desc.Height;
			SR::_render_to_tex->SetViewPort(viewport);
			SR::_render_to_tex->Render(back_buffer, 1);

			// Weave the final image and present it
			view = SR::_render_to_tex->GetRTV();
			SR::_render_to_tex->GetDeviceContext()->OMSetRenderTargets(1, &view, nullptr);

			viewport.TopLeftX = 0.0f;
			viewport.TopLeftY = 0.0f;
			viewport.Width = SR::_render_to_tex->_details._game_width;
			viewport.Height = SR::_render_to_tex->_details._game_height;
			viewport.MinDepth = 0.0f;
			viewport.MaxDepth = 1.0f;
			SR::_render_to_tex->GetDeviceContext()->RSSetViewports(1, &viewport);

			// Do the rendering
			SpatialLabs3D::Render();

			// Finished rendering, so restore the game D3D state!
			SR::_render_to_tex->RestoreD3DState();

			context->Release();
			device->Release();
		}
	}
	// ----------------------------------------------------------------------------

	void RemoveResources()
	{
		if (SR::_render_to_tex)
		{
			SR::_render_to_tex->RemoveResources();
			SR::_resources_removed = true;
		}
	}
	// ----------------------------------------------------------------------------
}

#endif