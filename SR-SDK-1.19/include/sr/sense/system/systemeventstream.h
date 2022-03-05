#pragma once

#include "systemevent.h"
#include "systemeventlistener.h"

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
    Impl* pimpl;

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
