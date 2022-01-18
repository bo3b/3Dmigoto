#ifndef DISPLAYS_C_H
#define DISPLAYS_C_H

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

/*!
 * \brief Creates a functional Screen instance
 *
 * \param context is the environment in which created senses are kept track of
 * \return SR_screen ( void* ) which is the address of the C++ SR::Screen implementation. 
 *  It can be used to provide screen data. 
 *
 * The screen class reads the current screen parameters and makes calls to get those parameters
 * available. 
 *
 * \ingroup API_C
 */
SRAPI SR_screen createScreen(SRContext context);

/*!
 * \brief Returns resolution height of screen instance as seen by user.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const int ) Screen resolution height. 
 *
 * \ingroup API_C
 */
SRAPI const int getResolutionHeight(SR_screen screen);

/*!
 * \brief Returns resolution width of screen instance as seen by user.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const int ) Screen resolution width.
 *
 * \ingroup API_C
 */
SRAPI const int getResolutionWidth(SR_screen screen);

/*!
 * \brief Returns physical resolution height of screen instance.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const int ) Screen physical resolution height.
 *
 * \ingroup API_C
 */
SRAPI const int getPhysicalResolutionHeight(SR_screen screen);

/*!
 * \brief Returns physical resolution width of screen instance.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const int ) Screen physical resolution width.
 *
 * \ingroup API_C
 */
SRAPI const int getPhysicalResolutionWidth(SR_screen screen);

/*!
 * \brief Returns physical screen height in cm.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const float ) Screen physical height.
 *
 * \ingroup API_C
 */
SRAPI const float getPhysicalSizeHeight(SR_screen screen);

/*!
 * \brief Returns physical screen width in cm.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const float ) Screen physical width.
 *
 * \ingroup API_C
 */
SRAPI const float getPhysicalSizeWidth(SR_screen screen);

/*!
 * \brief Returns distance between pixels in cm.
 *
 * \param screen ( SR::Screen* ) is the screen object created through the C API.
 * \return ( const float ) Distance between pixels in screen.
 *
 * \ingroup API_C
 */
SRAPI const float getDotPitch(SR_screen screen);

typedef void* SR_switchableLensHint;

/**
 * \brief Creates a functional SwitchableLensHints instance
 *
 * \param context is the environment in which created senses are kept track of
 * \return pointer to instance of underlying SR::SwitchableLensHint
 *
 * \ingroup API_C
 */
SRAPI SR_switchableLensHint createSwitchableLensHint(SRContext context);

/**
 * Expresses preference to enable the lens such that it affects the light transmitted through it
 *
 * \ingroup API_C
 */
SRAPI void lensEnableHint(SR_switchableLensHint lensHint);

/**
 * Expresses preference to disable the lens to minimize the effect on the light transmitted through it
 *
 * \ingroup API_C
 */
SRAPI void lensDisableHint(SR_switchableLensHint lensHint);

/**
 * \brief Cleans up underlying object instances used to facilitate indicating lens switch preferance
 *
 * \param lensHint ( void* ) provided by the createSwitchableLensHint function.
 *
 * \ingroup API_C
 */
SRAPI void deleteSwitchableLensHint(SR_switchableLensHint lensHint);

#endif  // DISPLAYS_C_H
