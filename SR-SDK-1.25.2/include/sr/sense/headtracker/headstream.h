/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once
#include "headlistener.h"
#include <memory>

namespace SR {

class HeadTracker; //forward declaration

/**
 * \brief Stream of SR_head objects
 *
 * Connects an HeadTracker Sense to a HeadListener object.
 *
 * \ingroup HeadTracker API
 */
class HeadStream {
private:
    class Impl;
    std::unique_ptr<Impl> pimpl;
public:
    using Frame = SR_head;

    /**
     * \brief Construct a new HeadStream
     *
     * \param sense refers to the HeadTracker providing updates
     * \param listener refers to the HeadListener receiving updates
     *
     * Called by the HeadTracker when requested for an HeadListener through an openHeadStream call.
     */
    HeadStream(HeadTracker* sense, HeadListener* listener);
    ~HeadStream();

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
