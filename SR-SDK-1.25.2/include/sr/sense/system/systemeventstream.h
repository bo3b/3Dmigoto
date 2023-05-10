/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#include "systemevent.h"
#include "systemeventlistener.h"

#include <memory>

namespace SR {

class SystemSense; //forward declaration

/**
 * \brief Stream of SR_systemEvent objects
 *
 * Connects a SystemSense to a SystemEventListener object.
 *
 * \ingroup System API
 */
class SystemEventStream {
    class Impl;
    std::unique_ptr<Impl> pimpl;

public:
    using Frame = SystemEvent; //!< Used in OutputStreams template

    /**
     * \brief Construct a new SystemEventStream
     *
     * \param sense refers to the SystemSense providing updates
     * \param listener refers to the SystemEventListener receiving updates
     *
     * Called by the SystemSense when requested for an SystemEventListener through an openSystemEventStream call.
     */
    SystemEventStream(SystemSense* sense, SystemEventListener* listener);
    ~SystemEventStream();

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
    void update(SystemEvent frame);
};

}
