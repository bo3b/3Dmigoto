/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#include "sr/sense/core/sense.h"
#include "sr/sense/core/transformation.h"

namespace SR {
/**
 * \brief Class representing the configuration of a single Sense in the SRContext
 *
 * \ingroup API
 * \deprecated Senses should handle their own configuration.
 */
class SenseConfiguration {
    Transformation transformation;

public:
    SenseConfiguration(cv::Mat scaling, cv::Mat rotation, cv::Mat translation);
    SenseConfiguration(cv::Vec3d rotation, cv::Vec3d translation);
    SenseConfiguration();

    SenseConfiguration(const SenseConfiguration& other);
    SenseConfiguration& operator=(const SenseConfiguration& other);

    Transformation getCalibration();
};

/// Class representing the configuration of the SRContext
class Configuration {
    // Mapping from Sense names to calibrations, any names that match the constructable senses will actually be usable and calibrated
    std::map<std::string, SenseConfiguration> senseConfigurations;

    // The default height and width associated with instances of Screen
    float displayHeight;
    float displayWidth;

    void load(const char* path);

public:
    Configuration(std::string path);

    Configuration();

    void calibrate(Sense* sense);

    float getDisplayHeight();

    float getDisplayWidth();
};

}
