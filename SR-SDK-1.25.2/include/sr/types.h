/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once
#include <stdint.h>

/**
 * \ingroup API
 * \brief C-compatible 2d integer vector representation
 */
typedef union {
    int64_t p[2]; //!< Array of two integer values to represent a vector or point in 2d space
    struct {
        int64_t x; //!< First value in the 2d vector
        int64_t y; //!< Second value in the 2d vector
    }; //!< \private
} SR_vector2i, SR_point2i;

/**
 * \ingroup API
 * \brief C-compatible 2d double vector representation
 */
typedef union {
    double p[2]; //!< Array of two doubles to represent a vector or point in 2d space
    struct {
        double x; //!< First value in the 2d vector
        double y; //!< Second value in the 2d vector
    }; //!< \private
} SR_vector2d, SR_point2d;

/**
 * \ingroup API
 * \brief C-compatible 3d double vector representation
 */
typedef union {
    double p[3]; //!< Array of three doubles to represent a vector or point in 3d space
    struct {
        double x; //!< First value in the 3d vector
        double y; //!< Second value in the 3d vector
        double z; //!< Third value in the 3d vector
    }; //!< \private
} SR_vector3d, SR_point3d;

/**
 * \ingroup API
 * \brief C-compatible integer rectangle representation
 */
typedef union {
    int64_t p[4]; //! Array of 4 integer values to represent a rectangle
    struct {
        SR_point2i topLeft; // Top-left corner of the rectangle
        SR_point2i bottomRight; // Bottom-right corner of the rectangle
    };
    struct {
        int64_t left;   //!< Left-most border in the rectangle
        int64_t top;    //!< Top-most border in the rectangle
        int64_t right;  //!< Right-most border in the rectangle
        int64_t bottom; //!< Bottom-most border in the rectangle
    };
} SR_recti;
