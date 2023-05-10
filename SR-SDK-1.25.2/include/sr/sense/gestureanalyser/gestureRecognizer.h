/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once
#include "sr/sense/handtracker/handpose.h"
#include "opencv2/opencv.hpp"
#include <fstream>
#include <cstring>
#include "sr/utility/exception.h"
#include "sr/utility/logging.h"
#include <memory>

namespace SR {
    /**
     * \brief Class of Exception which indicates the Tensorflow gesture classifier can not be initialized correctly
     * \ingroup GestureAnalyser API
     */
    class GestureRecognizerException : public SR::Exception {
    public:
        /**
         * \brief Construct a new GestureRecognizerException
         * \param specificErrorMessage indicates the detailed error message
         */
        GestureRecognizerException(std::string specificErrorMessage);
    };

    /**
     * \brief Enumeration containing gesture name
     * \ingroup GestureAnalyser API,
     */
    enum SR_gestureName {
        FIST,
        POINT,
        PINCH,
        FLAT,
        PINCHGRABRELEASE
    };

    /**
     * \brief Enumeration containing gesture classification model
     * \ingroup GestureAnalyser API
     */
    enum SR_gestureClassificationModel {
        NN4,
        NN5
    };

    /**
     * \brief SR_gestureData is a structure containing enumeration with SR_gestureName and float with probability of the gesture prediction
     * \ingroup GestureAnalyser API
     */
    struct SR_gestureData {
        SR_gestureName gestureName;
        float prob;
    };

    /**
     * \brief Class that recognizes hand state from hand pose represented by SR_handPose
     * This class uses neural network (NN) to predict hand state from a hand model represented by 21 hand landmarks. NN is built
     * using Tensorflow library.
     * The previously trained NN model is loaded and further applied to the input hand model to predict hand state.
     *
     * \ingroup GestureAnalyser API
     */
    class GestureRecognizer {
    private:
        class Impl;
        std::unique_ptr<Impl> pimpl;

    public:
        /**
         * \brief construct GestureRecognizer from the pre-trained tensorflow model
         * \param nnModel could be either SR_gestureClassificationModel::NN4 or SR_gestureClassificationModel::NN5. If it's NN5, the predicted gesture is among POINT, PINCH, FLAT, FIST and PINCHGRABRELEASE(NO GESTURE).
         * If it's NN4, the predicted gesture is among POINT, PINCH, FLAT and FIST
         * \throw std::runtime_error when classificationmodel.pb cannot be found in ProgramData/Simulated Reality/Server/Resources/model/gesture-detection/classificationmodel. If not there, please reinstall the Simulated Reality package
         * \throw GestureRecognizerException when unable to import the graph provided by classificationmodel.pd.
         * \throw GestureRecognizerException when unable to create a session on the graph created from classificationmodel.pd
         */
        GestureRecognizer(SR_gestureClassificationModel nnModel);

        /**
         * \brief Cleans up GestureRecognizer implementation
         */
        ~GestureRecognizer();

        /**
         * \brief predict() predicts hand gesture from SR_handpose
         * \throw GestureRecognizerException when prediction fails due to failure when running operations on the model
         * \return SR_gestureData structure that contains enumeration with gesture name and prediction probability
         */
        SR_gestureData predict(SR_handPose pose);
    };
}
