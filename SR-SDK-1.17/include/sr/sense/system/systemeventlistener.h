#pragma once
#include "systemevent.h"

namespace SR {

/**
 * \brief Interface for listening to SR_systemEvent updates
 *
 * \ingroup System API
 */
class SystemEventListener {
public:
    /**
     * \brief Accept an SR_systemEvent frame
     *
     * \param frame represents a new SR_systemEvent update
     *
     * This function is called from an SystemEventStream.
     * Updates will be frequent, but the next update will only be receivable once accept has returned control to the stream.
     */
    virtual void accept(const SystemEvent& frame) = 0;
};

}