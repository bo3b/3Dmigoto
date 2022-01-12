//#pragma once
//#include "HackerContext.h"
//
//////{73fa5fa8 - 7099 - 40e8 - be94 - 256116de130c}
////DEFINE_GUID(IID_HackerDepthStencilView,
////	0x73fa5fa8, 0x7099, 0x40e8, 0xbe, 0x94, 0x25, 0x61, 0x16, 0xde, 0x13, 0x0c);
//
////40e147e7-964e-4588-b48d-099525d7aa2b
////DEFINE_GUID(IID_HackerTexture,
////	0x40e147e7, 0x964e, 0x4588, 0xb4, 0x8d, 0x09, 0x95, 0x25, 0xd7, 0xaa, 0x2b);
//class HackerTexture : public ID3D11Resource
//{
//private:
//	bool m_is_stereo;
//public:
//	ID3D11Resource *mOrigTexture;
//	HackerDevice *mHackerDevice;
//	ID3D11Resource *mRightTexture;
//	//ID3D11Resource* get(Eye eye);
//	//ID3D11Resource* left_eye();
//	//ID3D11Resource* right_eye();
//	bool is_stereo();
//	HackerTexture(ID3D11Resource *pOrigTexture, HackerDevice *pHackerDevice, bool is_stereo);
//};