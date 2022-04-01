#pragma once
//#include <d3d11_1.h>
//#include "HackerContext.h"
//#include "HackerResource.h"
#include "HackerResource.h"
//enum BoundEye
//{
//	Left, 
//	Right, 
//	Unbound
//};
//b9423b3e - 87fe - 4d69 - 818f - 0f11d0e5f6c8
DEFINE_GUID(IID_HackerView,
	0xb9423b3e, 0x87fe, 0x4d69, 0x81, 0x8f, 0x0f, 0x11, 0xd0, 0xe5, 0xf6, 0xc8);
class HackerView// : public ID3D11View
{
//private:
	//UINT mBoundCount;
//
protected:
	HackerView* hackerView();
	//bool mZeroRef;
	//ULONG STDMETHODCALLTYPE AddRef(void);
	//ULONG STDMETHODCALLTYPE Release(void);
	//virtual void Delete();
//	void set_right_view(ID3D11View *pRightView);
	//bool m_is_shader_resource;
//protected:
	//bool m_is_stereo;
public:
	bool deferredViews;
	//bool stereoAllowed;
	//void Bound();
	//void Unbound();
	ID3D11View* rightView;
	ID3D11View* origView;
	//UINT mono_bound;
	//ID3D11View *mOrigView;
	//ID3D11View *mRightView;
	//HackerResource *mHackerResource;
	HackerResource* mHackerResource;
	HackerDeviceDirectMode* mHackerDevice;
	HackerView(HackerDeviceDirectMode* pHackerDevice, HackerResource* pHackerResource, ID3D11View *pOrigView, ID3D11View *pRightView);
	bool is_stereo();
	//bool is_shader_resource();
	//ID3D11View* get(Eye eye);
	//ID3D11View* left_eye();
	//ID3D11View* right_eye();
	///*** IUnknown methods ***/
	//STDMETHOD(QueryInterface)(THIS_ REFIID riid, void** ppvObj) PURE;
	//STDMETHOD_(ULONG, AddRef)(THIS) PURE;
	//STDMETHOD_(ULONG, Release)(THIS) PURE;
};