/*!
 * Copyright (C) 2022  Dimenco
 *
 * This software has been provided under the Dimenco EULA. (End User License Agreement)
 * You can find the agreement at https://www.dimenco.eu/eula
 *
 * This source code is considered Protected Code under the definitions of the EULA.
 */

#pragma once

#include <Windows.h>
#include <SetupAPI.h>
#include <tuple>
#include <vector>
#include <set>
#include <string>
#include <fstream>
#include <map>
#include <physicalmonitorEnumerationapi.h>

#include "sr/types.h"

namespace SR {
    union EdidData {
        unsigned char buffer[128];
        struct {
            unsigned char pad[8];
            unsigned char manufacturerId[2];
            unsigned char productId[2];       //10-11
            unsigned char serialNumber[4];    //12-15
        };
    };

    struct Resolution {
        int height;
        int width;
    };

    struct MonitorData {
        HMONITOR monitorHandle;
        SR_recti rectangle;
        EdidData edid;
        Resolution displayResolution;
        Resolution nativeResolution;
        bool isDuplicated;
    };

    /**
     * \brief checks if the given productCode is supported
     *
     * \param productCode the productCode to check
     *
     * \return true if the productCode is supported, false otherwise.
     */
    bool isProductCodeSupported(std::string productCode);

    /**
     * \brief Gets preferred or recommended resolutions of the monitor
     *
     * \param adapterLuid adpater luid of the target monitor
     * \param targetId id of the monitor which resolution will be selected
     * \param PreferredMode resolution of the target monitor will be added here
     *
     * \return true if getting the configuration is successful otherwise false
     */
    bool getNativeResolution(const LUID adapterLuid, const UINT32 targetId, DISPLAYCONFIG_TARGET_PREFERRED_MODE& PreferredMode);

    /**
     * \brief Gets path of the given monitor handler
     *
     * \param hMonitor handler of the monitor
     * \param pPathInfo contains information about display configuration path
     *
     * \return HRESULT success if monitor information retrieval is successful otherwise fail
     */
    HRESULT GetPathInfo(HMONITOR hMonitor, _Out_ DISPLAYCONFIG_PATH_INFO* pPathInfo);

    /**
     * \brief Get display resolution of the given monitor
     *
     * \param[in] deviceName name of the monitor
     * \param[out] height monitor's height set in display resolution
     * \param[out] width monitor's width set in display resolution
     */
    bool getDisplayResolution(LPCSTR deviceName, int& height, int& width);

    /**
     * \brief Gets all active monitor handles and EDID information
     *
     * \param monitors vector containing MonitorData structs
     *
     * return true if found displays, otherwise false
     */
    bool getMonitorList(std::vector<MonitorData>& monitors);

    /**
     * \brief Gets edid data given a key from the registry and parses the data
     *
     * \param hDevRegKey Windows registry key. Assumed it is valid.
     * \param EdidData A valid EdidData struct
     *
     * TODO Parse the data
     * TODO clean code
     */
    bool getEdidData(const HKEY& hDevRegKey, EdidData& edid);

    /**
     * \brief logs the virtual rectangle, virtual position and the srDisplay boolean
     *
     * \param data A valid MonitorData structure
     * \param srDisplay wheter data is an SR display
     */
    void logSrMonitor(MonitorData data, bool srDisplay);

    /**
     * \brief logs all members for a given list of MonitorData
     *
     * \param monitors A valid vector of MonitorData objects
     */
    void printMonitorList(std::vector<MonitorData> monitors);

    /**
     * \brief Gets a list of SR displays from a list of displays.
     * Clears knownMonitors and appends SR monitors found in monitors.
     *
     * \param[in]  monitors A list of active monitors
     * \param[out] knownMonitors A list of monitors known to be SR monitors
     *
     * \return true if one or more SR displays are found, otherwise false
     */
    bool getKnownMonitors(const std::vector<MonitorData>& monitors, std::vector<MonitorData>& knownMonitors);

    /**
     * \brief gets a list of DS1 displays.
     *  Clears knownMonitors and appends DS1 monitors found in monitors.
     *
     * \param[in]  monitors A list of active monitors
     * \param[out] knownMonitors A list of monitors known to be DS1 monitors
     *
     * \return true if one or more DS1 displays are found, otherwise false
     */
    bool getDS1Monitors(const std::vector<MonitorData>& monitors, std::vector<MonitorData>& knownMonitors);

    /*!
     * \brief Check expected EDID productId for a given product code
     *
     * \param[in] productCode identifying an SR product, such as AJ, D1 or AN
     * \param[in] monitorData struct containing EDID data to check
     * \return true if the productCode matches the EDID in monitorData or false otherwise
     *
     * Will also return false if the product code is not known
     */
    bool matchProductId(const std::string productCode, const MonitorData& monitorData);

    /**
     * \brief add preferred resolution of the given monitors
     *
     * \param externalMonitors list of connected monitors which preferred resolution would be added
     */
    void addPreferredResolution(std::vector<MonitorData>& externalMonitors);

    /**
     * \brief add clone or duplicate status of connected monitors
     *
     * \param externalMonitors list of connected monitors which clone status will be added
     */
    void addCloneStatus(std::vector<MonitorData>& externalMonitors);

    /**
     * \brief Compare two given monitors and see if they are the equal based on the EDID data in MonitorData.
     *
     * \param monitorA A valid MonitorData object
     * \param monitorB A valid MonitorData object
     *
     * \return True if both given monitors are equal based on the EDID data.
     */
    bool monitorEquals(const SR::MonitorData& monitorA, const SR::MonitorData& monitorB);

    /**
     * \brief Compare two given monitors and see if they are the equal based on the resolution and duplication values.
     * Specifically, the rectangle, isDuplicated, and displayResolution members are compared.
     *
     * \param monitorA A valid MonitorData object
     * \param monitorB A valid MonitorData object
     *
     * \return True if both given monitors are equal based on resolution and duplication values.
     */
    bool monitorConfigurationEquals(const SR::MonitorData& monitorA, const SR::MonitorData& monitorB);

    /**
     * \brief Compare the displayResolution and the nativeResolution of the given monitor
     *
     * \param monitor A valid MonitorData object
     *
     * \return True if both the displayResolution and the nativeResolution of the given monitorData are equal.
     */
    bool hasNonNativeResolution(const SR::MonitorData& monitor);

    /*!
     * \brief Extract RECT rectangles from a list of MonitorData monitors
     */
    std::vector<RECT> getMonitorRectangles(const std::vector<MonitorData>& monitors);

    /*!
     * \brief Updates monitorRectangles with the rectangles of the monitors currently returned by getMonitorList() and blocks until this list has changed (as a set)
     *
     * \param monitorRectangles is a reference to a vector of RECTs that will be updated, this function blocks until the contents of this vector has changed (as a set).
     * \param timeBetweenChecks is an integer expressing the number of milliseconds to wait between attempts to get the monitor list
     * \param active is a reference to a boolean that reflects whether the function should keep waiting, if it is ever set to false the function will stop blocking
     */
    void waitForChangeMonitorRectangles(std::vector<RECT>& monitorRectangles, unsigned int timeBetweenChecks, bool& active);
}
