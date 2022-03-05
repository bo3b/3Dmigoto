#ifndef DISPLAYS_ADMIN_C_H
#define DISPLAYS_ADMIN_C_H

#include "sr/core_c.h"

typedef void* SR_screen;

#ifdef WIN32
#ifdef __cplusplus
#define SRAPI extern "C" __declspec(dllexport)
#else
#define SRAPI __declspec(dllimport)
#endif
#else
#define SRAPI
#endif

typedef void* SR_switchableLensHintAdmin;

/**
 * \brief Creates a functional SwitchableLensHintAdmin instance
 *
 * \param context is the environment in which created senses are kept track of
 * \return pointer to instance of underlying SR::SwitchableLensHintAdmin
 *
 * \ingroup ADMIN_C
 */
SRAPI SR_switchableLensHintAdmin createSwitchableLensHintAdmin(SRContext context);

/**
 * Expresses preference to enable the lens such that it affects the light transmitted through it
 *
 * \ingroup ADMIN_C
 */
SRAPI void lensEnableHintAdmin(SR_switchableLensHintAdmin lensAdmin);

/**
 * Expresses preference to disable the lens to minimize the effect on the light transmitted through it
 *
 * \ingroup ADMIN_C
 */
SRAPI void lensDisableHintAdmin(SR_switchableLensHintAdmin lensAdmin);

/**
 * Allows switching the lens such that it affects the light transmitted through it
 *
 * \ingroup ADMIN_C
 */
SRAPI void enableDefaultSwitching(SR_switchableLensHintAdmin lensAdmin);

/**
 * Disable the lens to minimize the effect on the light transmitted through it
 *
 * \ingroup ADMIN_C
 */
SRAPI void disableByForce(SR_switchableLensHintAdmin lensAdmin);

/**
 * \brief Cleans up underlying object instances used to facilitate indicating lens switch admin features
 *
 * \param lensAdmin ( void* ) provided by the createSwitchableLensHintAdmin function.
 *
 * \ingroup ADMIN_C
 */
SRAPI void deleteSwitchableLensHintAdmin(SR_switchableLensHintAdmin lensAdmin);

/**
 * \brief Get the Version info of the switchable lens
 *
 * \param lensAdmin ( void* ) provided by the createSwitchableLensHintAdmin function.
 *
 * \ingroup ADMIN_C
 */

SRAPI char* getVersion(SR_switchableLensHintAdmin lensAdmin);

/**
 * \brief Get the Serial Number of the switchable lens
 *
 * \param lensAdmin ( void* ) provided by the createSwitchableLensHintAdmin function.
 *
 * \ingroup ADMIN_C
 */

SRAPI char* getSerialNumber(SR_switchableLensHintAdmin lensAdmin);

/**
 * \brief Get the Additional Serial Numbers of the switchable lens
 *
 * \param lensAdmin ( void* ) provided by the createSwitchableLensHintAdmin function.
 *
 * \param index refers to the number of serial number which can be between 1-4, otherwise it returns ""
 *
 * \ingroup ADMIN_C
 */

SRAPI char* getAdditionalSerialNumber(SR_switchableLensHintAdmin lensAdmin, unsigned char index);

#endif  // DISPLAYS_ADMIN_C_H
