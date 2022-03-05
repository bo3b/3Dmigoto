#pragma once

#include <GL/glew.h>
#include "../../glm-0.9.7.1/glm/glm.hpp"
#include<memory>
#include "sr/management/srcontext.h"
#include "windows.h"

// GL types
typedef unsigned int GLuint;
typedef int GLsizei;

namespace SR {
    /*!
     * \brief class to be used to add Weaving to OpenGL based SR applications
     *
     * \ingroup API
     */
    class GLWeaverBase {
    protected:
        class Impl;
        std::unique_ptr<Impl> pimpl;
    public:
        /*!
         * \brief Used to get a buffer to render a side-by-side image to, to be weaved
         * \returns GLuint identifying a buffer generated with `glGenFramebuffers`
         *
         * The buffer identifier can be bound using `glBindFramebuffer` to start rendering to it.
         * Rendering to the buffer is identical to normal rendering and often starts with calling `glClear`.
         */
        GLuint getFrameBuffer();

        /*!
         * \brief Used to determine if software weaving is possible on this device
         * \returns bool indicating whether weaving can be done
         *
         *  This function return true when software weaving can be performed by GLWeaver. When false is returned, you can output side-by-side manually or let GLWeaver handle this.
         */
        bool canWeave();

        /*!
         * \brief Can be called to render a weaved image of a certain size to the currently bound framebuffer
         * \param width of the image to be rendered to the bound framebuffer
         * \param height of the image to be rendered to the bound framebuffer
         * Should often be preceeded by `glBindFramebuffer(GL_FRAMEBUFFER, 0)` to start rendering to the default framebuffer again.
         * The relative position of the user to the display in full-screen mode is equal to the direct output of the SR::EyeTracker class.
         */
        void weave(unsigned int width, unsigned int height);
        void weave(unsigned int width, unsigned int height, unsigned int xOffset, unsigned int yOffset);
    };

    class GLWeaver : public GLWeaverBase {
    public:
        /*!
         * \deprecated Calling delete on the returned pointer causes crashing, developers should use the constructor of GLWeaver directly
         *
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to
         * \param width of the side-by-side image to be weaved together
         * \param height of the side-by-side image to be weaved together
         * \returns pointer to new GLWeaver instance
         */
        static GLWeaver* create(SR::SRContext& context, unsigned int width, unsigned int height);

        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to
         * \param width of the side-by-side image to be weaved together
         * \param height of the side-by-side image to be weaved together
         */
        GLWeaver(SR::SRContext& context, unsigned int width, unsigned int height);

        /*!
         * \brief Handles proper destruction of all weaver related classes and buffers
         */
        ~GLWeaver();
    };

    class PredictingGLWeaver : public GLWeaverBase {
    public:
        /*!
         * \brief Constructs a class to be used for weaving an input image of a certain size
         * \param context to connect to
         * \param width of the side-by-side image to be weaved together
         * \param height of the side-by-side image to be weaved together
         */
        PredictingGLWeaver(SR::SRContext& context, unsigned int width, unsigned int height);
        PredictingGLWeaver(SR::SRContext& context, unsigned int width, unsigned int height, HWND window);

        /*!
         * \brief Handles proper destruction of all weaver related classes and buffers
         */
        ~PredictingGLWeaver();

        /*!
         * \brief Set the latency to match the expected duration of the rendering pipeline
         * \param latency The latency to be set in microseconds
         */
        void setLatency(uint64_t latency);
    };
}
