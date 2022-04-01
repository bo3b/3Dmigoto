#include "HackerView.h"

//void HackerView::set_right_view(ID3D11View * pRightView)
//{
//	mRightView = pRightView;
//}

//void HackerView::Bound()
//{
//	LogDebug("HackerView::Bound this=%p\n", this);
//	mBoundCount++;
//}
//
//void HackerView::Unbound()
//{
//	LogDebug("HackerView::Bound this=%p\n", this);
//	mBoundCount--;
//	if (mBoundCount == 0 && mZeroRef)
//		Delete();
//}
//
//ULONG __stdcall HackerView::AddRef(void)
//{
//	mZeroRef = false;
//	return mOrigView->AddRef();
//}
//
//ULONG __stdcall HackerView::Release(void)
//{
//	UINT ref = mOrigView->Release();
//	if (ref == 0)
//	{
//		if (mBoundCount == 0)
//			Delete();
//		else
//			mZeroRef = true;
//	}
//	return ref;
//}
//
//void HackerView::Delete()
//{
//	if (mHackerTexture2D)
//		mHackerTexture2D->Unbound();
//}

HackerView* HackerView::hackerView()
{
	return this;
}

HackerView::HackerView(HackerDeviceDirectMode* pHackerDevice, HackerResource *pHackerResource, ID3D11View* pOrigView, ID3D11View* pRightView)// bool is_shader_resource)
	: //mOrigView(pView)
	mHackerDevice(pHackerDevice), mHackerResource(pHackerResource)//, mRightView(pRightView)//mono_bound(0), mRightView(pRightView), mBoundCount(0)//, mZeroRef(false)//m_is_shader_resource(is_shader_resource), mono_bound(0), mRightView(nullptr)//m_is_stereo(pHackerTexture2D && pHackerTexture2D->is_stereo() ? true : false), m_is_shader_resource(is_shader_resource), mono_bound(0)
	, deferredViews(pHackerResource ? pHackerResource->deferredViews() : false)
	,origView(pOrigView)
	,rightView(pRightView)
	//,stereoAllowed(pHackerResource ? pHackerResource->stereoAllowed : false)
{
	//if (pHackerTexture2D)
		//pHackerTexture2D->Bound();
}

bool HackerView::is_stereo()
{
	//return (mRightView != nullptr);
	return (mHackerResource && mHackerResource->is_stereo() ? true : false);
}

//bool HackerView::is_shader_resource()
//{
//	return m_is_shader_resource;
//}

//ID3D11View * HackerView::get(Eye eye)
//{
//	if (eye == Eye::Right)
//		return mRightView;
//	else
//		return mOrigView;
//}
//
//ID3D11View * HackerView::left_eye()
//{
//	return mOrigView;
//}
//
//ID3D11View * HackerView::right_eye()
//{
//	return mRightView;
//}

//ID3D11View * HackerView::orig()
//{
//	return mOrigView;
//}
//
//HackerResource * HackerView::hacker_resource()
//{
//	return mHackerResource;
//}
//
//HackerDevice * HackerView::hacker_device()
//{
//	return mHackerDevice;
//}

//ID3D11View * HackerView::bind(Eye eye)
//{
//	return nullptr;
//}
