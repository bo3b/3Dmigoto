#pragma once
#include <d3d11_1.h>
//#include "profiling.h"
//#include "HackerTexture2D.h"
DEFINE_GUID(IID_HackerResource,
	0x40e147e7, 0x964e, 0x4588, 0xb4, 0x8d, 0x09, 0x95, 0x25, 0xd7, 0xaa, 0x2b);

void hook_resource(ID3D11Resource *pResource);
extern HRESULT STDMETHODCALLTYPE TrampolineQueryInterface(ID3D11Resource *This, REFIID riid, void **ppvObject);
