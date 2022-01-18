#include "sr/core_c.h"

#include "sr/sense/eyetracker/eyepair.h"

typedef void* SR_eyeTracker;
typedef void* SR_eyePairListener;

#ifdef WIN32
#ifdef __cplusplus
#define SRAPI extern "C" __declspec(dllexport)
#else
#define SRAPI __declspec(dllimport)
#endif
#else
#define SRAPI
#endif

/**
 * \brief Creates a functional EyeTracker instance
 *
 * \param context is the environment in which created senses are kept track of
 * \return SR_eyeTracker ( void* ) which is the address of the C++ SR::EyeTracker implementation. It can be used to provide streams of eye position data
 *
 * The EyeTracker class is abstract and requires a device specific implementation to be used in applications.
 * This function constructs an EyeTracker suitable for use in your application on the current device.
 *
 * \ingroup API_C
 */
SRAPI SR_eyeTracker createEyeTracker(SRContext context);

/**
 * \brief Create a new callback function to listen to a specific eyetracker
 *
 * \param eyeTracker is the address of the C++ SR::EyeTracker implementation to connect with. It is provided by the createEyeTracker function.
 * \param acceptEyePairCallback is a function pointer to a callback function which will be called when new SR_eyePair data is available.
 * \return SR_eyePairListener ( void* ) which should be used to clean up the underlying objects used to facilitate the eye position update callbacks.
 *
 * \ingroup API_C
 */
SRAPI SR_eyePairListener createEyePairListener(SR_eyeTracker eyeTracker, void (*acceptEyePairCallback)(SR_eyePair));

/**
 * \brief Cleans up underlying object instances used to facilitate eye position update callbacks.
 *
 * \param eyePairListener ( void* ) provided by the createEyePairListener function.
 *
 * \ingroup API_C
 */
SRAPI void deleteEyePairListener(SR_eyePairListener eyePairListener);
