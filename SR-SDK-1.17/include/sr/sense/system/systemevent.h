#ifndef SYSTEMEVENT_H
#define SYSTEMEVENT_H

#include "sr/types.h"
#include <stdint.h>

#ifdef __cplusplus
enum SR_eventType : uint64_t {
    Info = 0, //!< The application is being informed of some changes to or within the system that do not affect it directly
    ContextInvalid = 1, //!< Context needs to be re-initialized for the application to recover
    SRUnavailable = 2, //!< Application should only display 2D content because SR content will not be experienced as intended (The lens could be forcefully deactivated)
    SRRestored = 3, //!< Application can display SR content again after an occurance of SR_eventType::SRUnavailable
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
