/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once
#include "headposelistener.h"
#include "head.h"
#include <memory>

namespace SR {

class HeadPoseTracker; //forward declaration

/**
 * \brief Stream of SR_headPose objects
 *
 * Connects an HeadPoseTracker Sense to a HeadPoseListener object.
 *
 * \ingroup HeadPoseTracker API
 */
class HeadPoseStream {
private:
    class Impl;
    std::unique_ptr<Impl> pimpl;
public:
    using Frame = SR_headPose;

    /**
     * \brief Construct a new HeadPoseStream
     *
     * \param sense refers to the HeadPoseTracker providing updates
     * \param listener refers to the HeadPoseListener receiving updates
     *
     * Called by the HeadPoseTracker when requested for an HeadPoseListener through an openHeadPoseStream call.
     */
    HeadPoseStream(HeadPoseTracker* sense, HeadPoseListener* listener);
    ~HeadPoseStream();

    /**
     * \brief Stop listening and notify sense to stop sending new frames. (Called by listener)
     */
    void stopListening();

    /**
     * \brief Close the stream. (Called by sense)
     */
    void close();

    /**
     * \brief Send new frame to listener.
     *
     * \param frame represents a single update
     */
    void update(Frame& frame);
};

}
