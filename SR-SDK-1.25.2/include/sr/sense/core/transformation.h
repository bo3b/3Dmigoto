/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#include "opencv2/opencv.hpp"
#include "sr/types.h"

namespace SR {

/**
 * \brief Class of objects defining the relation between different coordinate systems
 *
 * \ingroup DownstreamInterface Core API
 */
class Transformation {
private:
    bool verifyRotation();

    cv::Mat scaling;
    cv::Mat rotation;
    cv::Mat translation;

    //Combined for efficiency
    cv::Mat transformation;
    cv::Mat untransformation;

public:
    Transformation(cv::Matx31d scaling, cv::Matx33d rotation, cv::Matx31d translation);
    Transformation(cv::Matx33d rotation, cv::Matx31d translation);
    Transformation();
    Transformation(const Transformation& other);
    Transformation& operator=(const Transformation& other);

    cv::Mat getRotation();
    cv::Mat getTranslation();
    cv::Mat getMatrix();

    cv::Mat apply(cv::Mat points);
    cv::Mat apply(SR_point3d* points, size_t size);
    cv::Mat reverse(cv::Mat points);
};

}
