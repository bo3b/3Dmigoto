/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#ifndef SYSTEMEVENT_H
#define SYSTEMEVENT_H

#include "sr/types.h"
#include <stdint.h>

#ifdef __cplusplus
enum SR_eventType : uint64_t {
    Info = 0, //!< The application is being informed of some changes to or within the system that do not affect it directly
    ContextInvalid = 1, //!< Context needs to be re-initialized for the application to recover
    SRUnavailable = 2, //!< Application should only display 2D content because SR content will not be experienced as intended (The lens could be forcefully deactivated)
    SRRestored = 3, //!< Application can display SR content again after an occurrence of SR_eventType::SRUnavailable
    USBNotConnected = 4, //!< SR Device's USB cable is not connected
    USBNotConnectedResolved = 5, //!< SR Device's USB cable has been successfully connected after an occurance of SR_eventType::USBNotConnected
    DisplayNotConnected = 6, //!< SR Device's display cable is not connected
    DisplayNotConnectedResolved = 7, //!< SR Device's display cable has been successfully connected after an occurrence of SR_eventType::DisplayNotConnected
    Duplicated = 8, //!< SR Display is in duplicated mode and can not be used by SR applications to show SR content
    DuplicatedResolved = 9, //!< SR Display is in extended mode and can now be used by SR applications to show SR content after an occurrence of SR_eventType::Duplicated
    NonNativeResolution = 10, //!< SR Display is configured to use a non-native resolution and can not be used by SR applications to show SR content
    NonNativeResolutionResolved = 11, //!< SR Display is configured to use the correct resolution and can now be used by SR applications to show SR content after an occurrence of SR_eventType::NonNativeResolution
    DeviceConnectedAndReady = 12, //!< SR Device is connected and ready to use
    DeviceDisconnected = 13, //!< SR Device is disconnected and can not be used
    LensOn = 14, //!< The lens of the SR device has been enabled
    LensOff = 15 //!< The lens of the SR device has been disabled
};
#else
typedef uint64_t SR_eventType;
#endif //__cplusplus

/**
 * \brief C-compatible struct containing a system-wide event
 *
 * \ingroup System API
 */
typedef struct {
    uint64_t time; //!< Time since epoch in microseconds
    SR_eventType eventType; //!< Type of the event
    uint64_t messageLength; //!< Full message string length
    const char* message; //!< Start of full string message
} SR_systemEvent;

#ifdef __cplusplus
#include <string>

namespace SR {

/**
 * \brief C++ only struct to pass around dynamic-length event messages
 *
 * The struct can be converted to a C-compatible one when required, the original C++ struct should be kept in scope to guarantee the message data being available.
 *
 * \ingroup System API
 */
typedef struct {
    uint64_t time; //!< Time since epoch in microseconds
    SR_eventType eventType; //!< Type of the event
    std::string message; //!< Full description of the event

    operator SR_systemEvent() {
        return {
            time,
            eventType,
            message.length(),
            message.c_str(),
        };
    }
} SystemEvent;

}
#endif //__cplusplus

#endif //SYSTEMEVENT_H
