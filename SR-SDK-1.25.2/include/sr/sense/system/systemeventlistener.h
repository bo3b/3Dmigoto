/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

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
     * SystemEvents will never be dropped.
     */
    virtual void accept(const SystemEvent& frame) = 0;
};

}
