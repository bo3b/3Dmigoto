#pragma once
#include "eyepair.h"
#include "eyepairlistener.h"

namespace SR {

class EyeTracker; //forward declaration

/**
 * \brief Stream of SR_eyePair objects
 *
 * Connects an EyeTracker Sense to a EyePairListener object.
 *
 * \ingroup EyeTracker API
 */
class EyePairStream {
private:
    class Impl;
    Impl* pimpl;
public:
    using Frame = SR_eyePair;

    /**
     * \brief Construct a new EyePairStream
     *
     * \param sense refers to the EyeTracker providing updates
     * \param listener refers to the EyePairListener receiving updates
     *
     * Called by the EyeTracker when requested for an EyePairListener through an openEyePairStream call.
     */
    EyePairStream(EyeTracker* sense, EyePairListener* listener);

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
    void update(Frame frame);
};

}