#pragma once

#include <unordered_map>
#include <nvapi.h>
#include <string>

typedef std::unordered_map<NvU32, NVDRS_SETTING> ProfileSettings;
extern ProfileSettings profile_settings;

void log_nv_driver_version();
void log_check_and_update_nv_profiles();
int parse_ini_profile_line(std::wstring *lhs, std::wstring *rhs);
NvDRSProfileHandle get_cur_nv_profile(NvDRSSessionHandle session);

void update_globals_from_profile_flags();
void direct_mode_profile_flags();
void disable_direct_mode_profile_flags();
