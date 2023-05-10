/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#include "sr/sense/eyetracker/eyetracker.h"
#include "sr/sense/eyetracker/eyepairlistener.h"

namespace SR {

/**
 * \brief Sense class which provides predictive eye tracking functionality
 *
 * \ingroup DownstreamInterface EyeTracker API
 */
class PredictingEyeTracker : public EyeTracker, public EyePairListener {
    class Impl;
    std::unique_ptr<Impl> pimpl;

public:
    /*!
     * \brief Returns a class of PredictingEyeTracker
     *
     * Only one PredictingEyeTracker can be created per context, if one has already been created a pointer to that one is returned.
     * If one had not been created yet, a new one will be added to the context.
     *
     * \param context to contain the PredictingEyeTracker
     */
    static PredictingEyeTracker* create(SRContext& context);

    /*!
     * \brief Constructs a PredictingEyeTracker
     */
    PredictingEyeTracker(EyeTracker* rawEyeTracker);

    /*!
     * \brief Predict for a certain latency, output an SR_eyePair and trigger stream output
     *
     * Listeners will receive a new SR_eyePair after predict is called
     *
     * \param uint64_t latency in microseconds to predict for
     * \param SR_eyePair to output
     */
    void predict(uint64_t latency, SR_eyePair& output);

    /*!
     * \brief Predict for a certain latency and trigger stream output
     *
     * Listeners will receive a new SR_eyePair after predict is called
     *
     * \param uint64_t latency in microseconds to predict for
     */
    void predict(uint64_t latency);

    // Inherited via EyeTracker
    virtual std::string getName() override;
    virtual std::string getDescription() override;
    virtual void start() override;
    virtual void stop() override;
    virtual std::shared_ptr<EyePairStream> openEyePairStream(EyePairListener* listener) override;
    virtual void streamClosed(EyePairStream* stream) override;

    // Inherited via EyePairListener

    /*!
     * \brief Receives SR_eyePair to filter and use in predictions
     *
     * \param frame of incoming SR_eyePair
     */
    virtual void accept(const SR_eyePair& frame) override;
};

}
