#pragma once

#include "sr/management/srcontext.h"

namespace SR {

/**
 * \brief Pure virtual interface for controlling switchable lenses from applications
 *
 * The eventual effect is dependent on all SR applications that are currently running.
 * If there is only one SR application, this interface will provide direct control.
 *
 * \ingroup API
 */
class SwitchableLensHint : public Sense {
public:
    /**
     * \brief Creates a functional SwitchableLensHints instance
     *
     * \param context is the environment in which created senses are kept track of
     * \return SwitchableLensHints* which provides access to an available switchable lens controller
     */
    static SwitchableLensHint* create(SRContext &context);

    /**
     * Virtual destructor
     */
    virtual ~SwitchableLensHint() {};

    /**
     * Expresses preference to enable the lens such that it affects the light transmitted through it
     */
    virtual void enable() = 0;

    /**
     * Expresses preference to disable the lens to minimize the effect on the light transmitted through it
     */
    virtual void disable() = 0;

    /**
     * Returns a boolean representing whether the Lens is currently enabled
     */
    virtual bool isEnabled() = 0;
};

}
