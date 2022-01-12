#pragma once
#include<nvapi.h>
#include<d3d11_1.h>
typedef int *(*NvAPI_QueryInterface_t)(unsigned int offset);
typedef NvAPI_Status(__cdecl *NvAPI_Initialize_t)(void);
typedef NvAPI_Status(__cdecl *NvAPI_Stereo_Enable_t)(void);
//typedef NvAPI_Status(__cdecl *NvAPI_Stereo_Activate_t)(StereoHandle stereoHandle);
typedef NvAPI_Status(__cdecl *NvAPI_Stereo_CreateHandleFromIUnknown_t)(
	IUnknown *pDevice, StereoHandle *pStereoHandle);

extern HMODULE old_nvapi;

//static NvAPI_QueryInterface_t old_NvAPI_QueryInterface;
//static NvAPI_Initialize_t old_NvAPI_Initialize;
//static NvAPI_Stereo_Enable_t old_NvAPI_Stereo_Enable;
//static NvAPI_Stereo_CreateHandleFromIUnknown_t old_NvAPI_Stereo_CreateHandleFromIUnknown;
