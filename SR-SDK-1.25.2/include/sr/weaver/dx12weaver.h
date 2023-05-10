/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once
#include <memory>
#include <d3d12.h>
#include "sr/management/srcontext.h"
#include "sr/weaver/Weaver.h"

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
        DX12WeaverBase();

        /*!
         * \brief Returns the input buffer of the weaver.
         * When weave(...) is called on this object, this buffer should contain a side-by-side view that will be used as input for the weaver.
         *
         * The buffer identifier can be bound using `OMSetRenderTargets` to start rendering to it.
         * Rendering to the buffer is identical to normal rendering and often starts with calling `ClearRenderTargetView`.
         * \returns Pointer to the frame buffer resource that is currently set as input buffer.
         */
        ID3D12Resource* getFrameBuffer();

        /*!
         * \brief Sets the input buffer of the weaver.
         * When weave(...) is called on this object, this buffer should contain a side-by-side view that will be used as input for the weaver.
         *
         * \param frameBuffer The frame buffer resource that will be used as input buffer after this function call. A reference to this resource will be maintained by the object until this function is called again or until the object is destroyed.
         */
        void setInputFrameBuffer(ID3D12Resource* frameBuffer);

        /*!
         * \brief Sets the output buffer of the weaver.
         * After weave(...) has been called on this object, the weaved image will be written to this buffer.
         *
         * \param frameBuffer The frame buffer resource that will be used as output buffer after this function call. No reference to the output framebuffer is kept by the weaver object.
         */
        void setOutputFrameBuffer(ID3D12Resource* frameBuffer);

        /*!
         * \brief Sets the command list for the weaver to use. Must be set before the weave() function can be called.
         * \param commandList To add the weaver rendering commands to
         */
        void setCommandList(ID3D12GraphicsCommandList* commandList);

        /*!
         * \brief Sets the window handle of the application window. If the weaver was created using a deprecated constructor, setting window handle has no effect.
         * \param window Handle of the application window
         */
        void setWindowHandle(HWND handle);

        /*!
         * \deprecated
         * \brief Used to determine if software weaving is possible on this device.
         * Always returns false if the input or output buffer is not set.
         * \returns bool indicating whether weaving can be done. Returns true when software weaving can be performed by DX12Weaver. When false is returned, you can output side-by-side manually or let DX12Weaver handle this if the input and output buffers are set.
         */
        [[deprecated("Use the canWeave(...) functions that accept parameters")]]
        bool canWeave();

        /*!
         * \brief Used to determine if software weaving is possible for certain size and visibility to the currently bound framebuffer.
         * Always returns false if the input or output buffer is not set.
         * \param width of the image to be rendered to the bound framebuffer
         * \param height of the image to be rendered to the bound framebuffer
         * \throw std::runtime_error if the window handle (HWND) becomes invalid during the execution of canWeave
         * \returns bool indicating whether weaving can be done. Returns true when software weaving can be performed by DX12Weaver. When false is returned, you can output side-by-side manually or let DX12Weaver handle this if the input and output buffers are set.
         */
        bool canWeave(unsigned int width, unsigned int height);

        /*!
         * \brief Used to determine if software weaving is possible for certain size and visibility to the currently bound framebuffer.
         * Always returns false if the input or output buffer is not set.
         * \param width of the image to be rendered to the bound framebuffer
         * \param height of the image to be rendered to the bound framebuffer
         * \param xOffset of the image to be rendered to the bound framebuffer
         * \param yOffset of the image to be rendered to the bound framebuffer
         * \throw std::runtime_error if the window handle (HWND) becomes invalid during the execution of canWeave
         * \returns bool indicating whether weaving can be done. Returns true when software weaving can be performed by DX12Weaver. When false is returned, you can output side-by-side manually or let DX12Weaver handle this if the input and output buffers are set.
         */
        bool canWeave(unsigned int width, unsigned int height, unsigned int xOffset, unsigned int yOffset);

        /*!
         * \brief Can be called to render a weaved image of `inputFramebuffer` provided to `DX12Weaver::DX12Weaver(...)` (Must be D3D12_RESOURCE_STATE_UNORDERED_ACCESS) to the currently bound rendertarget (Must be D3D12_RESOURCE_STATE_RENDER_TARGET)
         *  A commandlist must be set before calling this function or weaving will not be executed.
         * \param width of the image to be rendered to the bound rendertarget
         * \param height of the image to be rendered to the bound rendertarget
         */
        void weave(unsigned int width, unsigned int height);

        /*!
         * \brief Can be called to render a weaved image of `inputFramebuffer` provided to `DX12Weaver::DX12Weaver(...)` (Must be D3D12_RESOURCE_STATE_UNORDERED_ACCESS) to the currently bound rendertarget (Must be D3D12_RESOURCE_STATE_RENDER_TARGET)
         *  A commandlist must be set before calling this function or weaving will not be executed.
         * \param width of the image to be rendered to the bound rendertarget
         * \param height of the image to be rendered to the bound rendertarget
         * \param xOffset of the image to be rendered to the bound rendertarget
         * \param yOffset of the image to be rendered to the bound rendertarget
         */
        void weave(unsigned int width, unsigned int height, unsigned int xOffset, unsigned int yOffset);

        /*!
        *  \deprecated
         * \brief Can be called to render a weaved image of `inputFramebuffer` provided to `DX12Weaver::DX12Weaver(...)` (Must be D3D12_RESOURCE_STATE_UNORDERED_ACCESS) to the currently bound rendertarget (Must be D3D12_RESOURCE_STATE_RENDER_TARGET)
         * \param commandList to add the weaver rendering commands to
         * \param width of the image to be rendered to the bound rendertarget
         * \param height of the image to be rendered to the bound rendertarget
         */
        [[deprecated("Please set the commandlist with setCommandList() and use non-deprecated weave function")]]
        void weave(ID3D12GraphicsCommandList* commandList, unsigned int width, unsigned int height);

        /*!
         * \deprecated
         * \brief Can be called to render a weaved image of `inputFramebuffer` provided to `DX12Weaver::DX12Weaver(...)` (Must be D3D12_RESOURCE_STATE_UNORDERED_ACCESS) to the currently bound rendertarget (Must be D3D12_RESOURCE_STATE_RENDER_TARGET)
         * \param commandList to add the weaver rendering commands to
         * \param width of the image to be rendered to the bound rendertarget
         * \param height of the image to be rendered to the bound rendertarget
         * \param xOffset of the image to be rendered to the bound rendertarget
         * \param yOffset of the image to be rendered to the bound rendertarget
         */
        [[deprecated("Please set the commandlist with setCommandList() and use non-deprecated weave function")]]
        void weave(ID3D12GraphicsCommandList* commandList, unsigned int width, unsigned int height, unsigned int xOffset, unsigned int yOffset);
    };

    class DX12Weaver : public DX12WeaverBase {
    public:
        /*!
         * \deprecated
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to, needs to be valid for the lifetime of the weaver object.
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer A pointer to a frame buffer resource containing the side-by-side image to be weaved together. A reference to this resource will be maintained by the object until a different input buffer is set by calling setInputFrameBuffer or until the object is destroyed.
         * \param outputFramebuffer A pointer to a frame buffer resource where the output of the weaver will be written to (usually the backbuffer). No reference to the output framebuffer is kept by the weaver object.
         */
        [[deprecated("Use non-deprecated constructors")]]
        DX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer);

        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to, needs to be valid for the lifetime of the weaver object.
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer A pointer to a frame buffer resource containing the side-by-side image to be weaved together. A reference to this resource will be maintained by the object until a different input buffer is set by calling setInputFrameBuffer or until the object is destroyed.
         * \param outputFramebuffer A pointer to a frame buffer resource where the output of the weaver will be written to (usually the backbuffer). No reference to the output framebuffer is kept by the weaver object.
         * \param window Handle of the application window
         */
        DX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer, HWND window);

        /*!
         * \brief Handles proper destruction of all weaver related classes, buffers and references.
         */
        ~DX12Weaver();
    };

    class PredictingDX12Weaver : public DX12WeaverBase {
    public:
        /*!
         * \deprecated
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to, needs to be valid for the lifetime of the weaver object.
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer A pointer to a frame buffer resource containing the side-by-side image to be weaved together. A reference to this resource will be maintained by the object until a different input buffer is set by calling setInputFrameBuffer or until the object is destroyed.
         * \param outputFramebuffer A pointer to a frame buffer resource where the output of the weaver will be written to (usually the backbuffer). No reference to the output framebuffer is kept by the weaver object.
         */
        [[deprecated("Use non-deprecated constructors")]]
        PredictingDX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer);

        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to, needs to be valid for the lifetime of the weaver object.
         * \param device interface used to create resources
         * \param commandAllocator used for command list generation during setup
         * \param commandQueue used for command list execution during setup
         * \param inputFramebuffer A pointer to a frame buffer resource containing the side-by-side image to be weaved together. A reference to this resource will be maintained by the object until a different input buffer is set by calling setInputFrameBuffer or until the object is destroyed.
         * \param outputFramebuffer A pointer to a frame buffer resource where the output of the weaver will be written to (usually the backbuffer). No reference to the output framebuffer is kept by the weaver object.
         * \param window Handle of the application window
         */
        PredictingDX12Weaver(SR::SRContext& context, ID3D12Device* device, ID3D12CommandAllocator* commandAllocator, ID3D12CommandQueue* commandQueue, ID3D12Resource* inputFramebuffer, ID3D12Resource* outputFramebuffer, HWND window);

        /*!
         * \brief Handles proper destruction of all weaver related classes, buffers and references.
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
