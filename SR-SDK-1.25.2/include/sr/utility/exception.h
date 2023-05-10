/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#include <string>
#include <exception>

namespace SR {

/*! \brief Class of exception which indicates a general SR logic error
 *  \ingroup API
 */
class Exception : public std::exception {

public:
    /*! \brief Constructor (C strings).
     *  \param message C-style string error message.
     */
    explicit Exception(const char* message) :
        errorMessage(message)
    {
    }

    /*! \brief Constructor (C++ STL strings).
     *  \param message The error message.
     */
    explicit Exception(const std::string& message) :
        errorMessage(message)
    {}

    /*! \brief Destructor.
     * Virtual to allow for subclassing.
     */
    virtual ~Exception() throw () {}

    /*! \brief Returns a pointer to the (constant) error description.
     *  \return A pointer to a const char* to represent the error description.
     */
    virtual const char* what() const throw () {
        return errorMessage.c_str();
    }

protected:
    /*! \brief Error message.
     */
    std::string errorMessage;
};


//! \brief Class of exception which indicates that a hardware device was not available for use in the SR system
//!
class DeviceNotAvailableException : public Exception {

public: 
    /*! \brief Constructs an instance of DeviceNotAvailableException for a specific device identifier
     *  \param deviceIdentifier contains a string to represent a device which doesn't seem to be available to the system.
     */
    DeviceNotAvailableException(std::string deviceIdentifier);

    //! \brief Constructs an instance of DeviceNotAvailableException
    //!
    DeviceNotAvailableException();
};

//! \brief Class of Exception which indicates that a SR Service was not available to connect with
//!
class ServerNotAvailableException : public Exception {

public:
    //! \brief Constructs an instance of ServerNotAvailableException
    //!
    ServerNotAvailableException();
};
}


