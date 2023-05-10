/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#ifdef __cplusplus
#include <memory>
#include "opencv2/core/mat.hpp"
#endif

/**
 * \brief C-compatible struct containing an image recorded by a Camera
 *
 * \ingroup Camera API
 */
typedef struct {
    uint64_t frameId;
    uint64_t time;
    uint64_t streamId;
    uint64_t channels;
    uint64_t height;
    uint64_t width;
    int64_t valueType;

    uint64_t cropY;
    uint64_t cropX;
    uint64_t originalHeight;
    uint64_t originalWidth;

    void *data;
} SR_videoFrame;

#ifdef __cplusplus
namespace SR {

/**
 * \brief C++ only struct containing an image recorded by a Camera
 *
 * The struct can be converted to a C-compatible one when required, the original C++ struct should be kept in scope to guarantee the image data being available.
 * If the memory is copied the ownership is no longer governed by the shared_ptr.
 *
 * \ingroup Camera API
 */
typedef struct {
    uint64_t frameId;
    uint64_t time;
    uint64_t streamId;
    std::shared_ptr<cv::Mat> image;

    operator SR_videoFrame() {
        return {
            frameId,
            time,
            streamId,
            (uint64_t)image->channels(),
            (uint64_t)image->size().height,
            (uint64_t)image->size().width,
            image->type(),
            0, 0, 0, 0,
            image->data,
        };
    }
} VideoFrame;

}
#endif
