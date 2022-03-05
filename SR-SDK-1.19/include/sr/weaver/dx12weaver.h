#pragma once
#include <memory>
#include <d3d12.h>
#include "sr/management/srcontext.h"

/*!
 * \brief class to be used to add Weaving to DirectX 12 based SR applications
 *
 * \ingroup API
 */
namespace SR
{
    class DX12WeaverBase {
    protected:
        class Impl;
        std::unique_ptr<Impl> pimpl;
    public:
        /*!
         * \brief Used to get a buffer to render a side-by-side image to, to be weaved
         * \returns ID3D12Resource provided to `DX12Weaver::DX12Weaver(...)`
         *
         * The buffer identifier can be bound using `OMSetRenderTargets` to start rendering to it.
         * Rendering to the buffer is identical to normal rendering and often starts with calling `ClearRenderTargetView`.
         */
        ID3D12Resource* getFrameBuffer();

        /*!
         * \brief Used to determine if software weaving is possible on this device
         * \returns bool indicating whether weaving can be done
         *
         *  This function return true when software weaving can be performed by DX12Weaver. When false is returned, you can output side-by-side manually or let DX12Weaver handle this.
         */
        bool canWeave();

        /*!
         * \brief Can be called to render a weaved image of `inputFramebuffer` provided to `DX12Weaver::DX12Weaver(...)` (Must be D3D12_RESOURCE_STATE_UNORDERED_ACCESS) to the currently bound rendertarget (Must be D3D12_RESOURCE_STATE_RENDER_TARGET)
         * \param commandList to add the weaver rendering commands to
         * \param width of the image to be rendered to the bound rendertarget
         * \param height of the image to be rendered to the bound rendertarget
         */
        void weave(ID3D12GraphicsCommandList* commandList, unsigned int width, unsigned int height);
        void weave(ID3D12GraphicsCommandList* commandList, unsigned int width, unsigned int height, unsigned int xOffset, unsigned int yOffset);

        /*!
         * \brief Set the latency to match the expected duration of the rendering pipeline
         * \param latency The latency to be set in microseconds
         */
        void setLatency(uint64_t latency);
    };

    class DX12Weaver : public DX12WeaverBase {
    public:
        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer containing the side-by-side image to be weaved together
         * \param outputFramebuffer the framebuffer (usually the a backbuffer) to output to
         */
        DX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer);
        DX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer, HWND window);

        /*!
         * \brief Handles proper destruction of all weaver related classes and buffers
         */
        ~DX12Weaver();
    };

    class PredictingDX12Weaver : public DX12WeaverBase {
    public:
        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer containing the side-by-side image to be weaved together
         * \param outputFramebuffer the framebuffer (usually the a backbuffer) to output to
         */
        PredictingDX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer);
        PredictingDX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer, HWND window);

        /*!
         * \brief Handles proper destruction of all weaver related classes and buffers
         */
        ~PredictingDX12Weaver();

        /*!
         * \brief Set the latency to match the expected duration of the full rendering pipeline
         * \param latency The latency until presenting the current frame to the user, in microseconds from the current time.
         *
         * The eye positions should be predicted to the timepoint at which the frame is visible to the user
         * Internally the prediction is already taking care of all other latency, only the rendering pipieline latency is application dependant
         * A low latency app would have 1 framebuffer latency, so 16666 microseconds (the generated frame will be presented at next v-sync)
         * When using v-sync, the driver adds at least 1 buffer latency, and maybe the windows display manager also adds a buffer latency.
         * Typically, the latency is n * 1000*1000/framerate microseconds
         */
        void setLatency(uint64_t latency);
    };
}
