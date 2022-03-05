#pragma once

#include <string>
#include <ostream>

namespace SR {

/**
 * \brief Verbosity level enumeration
 */
enum Verbosity : int {
    HighVerbosity = 0,
    MediumVerbosity = 1,
    LowVerbosity = 2,
    NoLogging = 3
};

/**
 * \brief Class with static logging functionality
 *
 * Third-party dependencies are not exposed when used in header files
 *
 * \ingroup Core API
 */
class Log {

private:

    /**
     * \brief Clean up old log files after a some days
     */
    static void cleanUpOldLogFiles(unsigned int days, std::string logPath);

    static void crashCallBack(const  char* data, int size);

public:
    /**
     * \brief Initialize underlying logging implementation (GLog)
     * Verbosity level can be set to LowVerbosity, MediumVerbosity, HighVerbosity or NoLogging.
     * Default is set to LowVerbosity, for which only errors will be logged.
     * MediumVerbosity - errors and warnings are logged.
     * HighVerbosity - errors, warnings and info messages are logged.
     * NoLogging - all logging messages are suppressed.
     * \param - verbosity defines verbosity level to be set
     */
    static void initialize(Verbosity verbosity, std::string logPath, std::string logFilePrefix);

    /**
     * \brief Logs an informative message if the compiled in debug mode
     *
     * \param Message to be displayed in debug mode
     */
    static void debugInfo(std::string message);
    /**
     * \brief Logs an informative message
     *
     * \param Non-essential message to be displayed as info
     */
    static void info(std::string message);
    /**
     * \brief Logs an warning message
     *
     * \param Message to be displayed as warning
     */
    static void warning(std::string message);
    /**
     * \brief Logs an error message
     *
     * Ensures that the buffer is flushed and that message will be output.
     *
     * \param Message to be displayed as error
     */
    static void error(std::string message);

    /**
    * Call Google Crash handler (call back). This Should be call 
    * for each thread independently
    **/
    static void initializeCrashCallBack();
};

}