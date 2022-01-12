#pragma once
//-----------------------------------------------------------------------------
// File: D3DFont.h
//
// Desc: Texture-based font class
//
// Copyright (c) 1999-2001 Microsoft Corporation. All rights reserved.
//-----------------------------------------------------------------------------


/*
* This file has been heavily modified to accommodate for new features, originally by Renkokuken (Sakuri) then by Topblast
*
*      This file has been modified to include various new features such as:
*          - Batch Drawing
*          - Inline Coloring
*          - Primitive Backgrounds
*
* This file was then modified to add new features and change the framework.
*
*    Features include:
*        Fix / Added shadow font
*        Added Right Align
*        Added Light Effect
*        D3D9 Framework
*        Adjust Spacing
*        Fix RenderState issue
*
*
*    Credits:
*        Atom0s
*        Topblast
*        Direct3D 9 SDK
*        Renkokuken  (Sakuri)
*
*    Source:
*        https://www.unknowncheats.me/forum/d3d-tutorials-and-source/74839-modified-cd3dfont-d3d9-shadows-light-effect.html
*/

#pragma once

#ifndef __D3DFONT_HEADER__
#define __D3DFONT_HEADER__

#include <windows.h>
#include <string>
#include <stdio.h>
#include <d3d9.h>
//#include <d3dx9.h>
//#include "SimpleMath.h"
//using namespace DirectX::SimpleMath;
//-----------------------------------------------------------------------------
// Custom vertex types for rendering text
//-----------------------------------------------------------------------------
#define D3DFVF_FONT2DVERTEX ( D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 )
#define D3DFVF_FONTEFFECTVERTEX ( D3DFVF_XYZRHW | D3DFVF_DIFFUSE )

#define MAX_NUM_VERTICES 4096
#define MAX( A, B ) ( A > B ? A : B )
struct XMFLOAT4
{
	float x;
	float y;
	float z;
	float w;

	XMFLOAT4() = default;

	XMFLOAT4(const XMFLOAT4&) = default;
	XMFLOAT4& operator=(const XMFLOAT4&) = default;

	XMFLOAT4(XMFLOAT4&&) = default;
	XMFLOAT4& operator=(XMFLOAT4&&) = default;

	XMFLOAT4(float _x, float _y, float _z, float _w) : x(_x), y(_y), z(_z), w(_w) {};

	explicit XMFLOAT4(_In_reads_(4) const float *pArray) : x(pArray[0]), y(pArray[1]), z(pArray[2]), w(pArray[3]) {}
};
struct Vector4 : public XMFLOAT4
{
	Vector4() : XMFLOAT4(0.f, 0.f, 0.f, 0.f) {}
	explicit Vector4(float x) : XMFLOAT4(x, x, x, x) {}
	Vector4(float _x, float _y, float _z, float _w) : XMFLOAT4(_x, _y, _z, _w) {}
	explicit Vector4(_In_reads_(4) const float *pArray) : XMFLOAT4(pArray) {}
	Vector4(const XMFLOAT4& V) { this->x = V.x; this->y = V.y; this->z = V.z; this->w = V.w; }

	// Comparison operators
	bool operator == (const Vector4& V) const;
	bool operator != (const Vector4& V) const;

	// Assignment operators
	Vector4& operator= (const Vector4& V) { x = V.x; y = V.y; z = V.z; w = V.w; return *this; }
	Vector4& operator= (const XMFLOAT4& V) { x = V.x; y = V.y; z = V.z; w = V.w; return *this; }
	Vector4& operator+= (const Vector4& V);
	Vector4& operator-= (const Vector4& V);
	Vector4& operator*= (const Vector4& V);
	Vector4& operator*= (float S);
	Vector4& operator/= (float S);

	// Unary operators
	Vector4 operator+ () const { return *this; }
	Vector4 operator- () const;

	// Vector operations
	bool InBounds(const Vector4& Bounds) const;

	float Length() const;
	float LengthSquared() const;

	float Dot(const Vector4& V) const;
	void Cross(const Vector4& v1, const Vector4& v2, Vector4& result) const;
	Vector4 Cross(const Vector4& v1, const Vector4& v2) const;

	void Normalize();
	void Normalize(Vector4& result) const;

	void Clamp(const Vector4& vmin, const Vector4& vmax);
	void Clamp(const Vector4& vmin, const Vector4& vmax, Vector4& result) const;

	// Static functions
	static float Distance(const Vector4& v1, const Vector4& v2);
	static float DistanceSquared(const Vector4& v1, const Vector4& v2);

	static void Min(const Vector4& v1, const Vector4& v2, Vector4& result);
	static Vector4 Min(const Vector4& v1, const Vector4& v2);

	static void Max(const Vector4& v1, const Vector4& v2, Vector4& result);
	static Vector4 Max(const Vector4& v1, const Vector4& v2);

	static void Lerp(const Vector4& v1, const Vector4& v2, float t, Vector4& result);
	static Vector4 Lerp(const Vector4& v1, const Vector4& v2, float t);

	static void SmoothStep(const Vector4& v1, const Vector4& v2, float t, Vector4& result);
	static Vector4 SmoothStep(const Vector4& v1, const Vector4& v2, float t);

	static void Barycentric(const Vector4& v1, const Vector4& v2, const Vector4& v3, float f, float g, Vector4& result);
	static Vector4 Barycentric(const Vector4& v1, const Vector4& v2, const Vector4& v3, float f, float g);

	static void CatmullRom(const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& v4, float t, Vector4& result);
	static Vector4 CatmullRom(const Vector4& v1, const Vector4& v2, const Vector4& v3, const Vector4& v4, float t);

	static void Hermite(const Vector4& v1, const Vector4& t1, const Vector4& v2, const Vector4& t2, float t, Vector4& result);
	static Vector4 Hermite(const Vector4& v1, const Vector4& t1, const Vector4& v2, const Vector4& t2, float t);

	static void Reflect(const Vector4& ivec, const Vector4& nvec, Vector4& result);
	static Vector4 Reflect(const Vector4& ivec, const Vector4& nvec);

	static void Refract(const Vector4& ivec, const Vector4& nvec, float refractionIndex, Vector4& result);
	static Vector4 Refract(const Vector4& ivec, const Vector4& nvec, float refractionIndex);

	// Constants
	static const Vector4 Zero;
	static const Vector4 One;
	static const Vector4 UnitX;
	static const Vector4 UnitY;
	static const Vector4 UnitZ;
	static const Vector4 UnitW;
};

struct FONT2DVERTEX {
	Vector4 vXYZRHW;
	DWORD dwColor;
	FLOAT TU, TV;
};
struct FONTEFFECTVERTEX {
	Vector4 vXYZRHW;
	DWORD dwColor;
};

inline FONT2DVERTEX InitFont2DVertex(const Vector4& pVertex, D3DCOLOR dwColor, FLOAT TU, FLOAT TV)
{
	FONT2DVERTEX textVertex;

	textVertex.vXYZRHW = pVertex;
	textVertex.dwColor = dwColor;
	textVertex.TU = TU;
	textVertex.TV = TV;

	return textVertex;
}

inline FONTEFFECTVERTEX InitFontEffectVertex(const Vector4& pVertex, D3DCOLOR dwColor)
{
	FONTEFFECTVERTEX fxVertex;

	fxVertex.vXYZRHW = pVertex;
	fxVertex.dwColor = dwColor;

	return fxVertex;
}

#define SAFE_RELEASE( p ) if( p ){ p->Release(); p = NULL; }


// Font creation flags
#define D3DFONT_BOLD        0x0001
#define D3DFONT_ITALIC      0x0002
#define D3DFONT_ZENABLE     0x0004

// Font rendering flags
#define D3DFONT_CENTERED    0x0001
#define D3DFONT_FILTERED    0x0002
#define D3DFONT_BACKGROUND  0x0004
#define D3DFONT_COLORTABLE  0x0008
#define D3DFONT_RIGHT       0x0010
#define D3DFONT_SHADOW      0x0020
#define D3DFONT_LIGHTEFFECT 0x0040


//-----------------------------------------------------------------------------
// Name: class CD3DFont
// Desc: Texture-based font class for doing text in a 3D scene.
//-----------------------------------------------------------------------------
class CD3DFont {
public:

	// Constructor / destructor
	CD3DFont(const char* strFontName, DWORD dwHeight, DWORD dwFlags = 0L);
	~CD3DFont(void);

	// Getter
	float CD3DFont::GetFontHeight(void); // Added by Sean Pesce

										 // Begin/End batch drawing
	HRESULT BeginDrawing(void);
	HRESULT EndDrawing(void);

	// 2D text drawing functions
	HRESULT DrawText(float fXPos, float fYPos, DWORD dwColor, const char* strText, DWORD dwFlags = 0L, DWORD dwBackgroundColor = 0L);

	// Function to get extent of text
	HRESULT GetTextExtent(const char* strText, SIZE* pSize);

	// Static drawing functions
	HRESULT BeginStatic(void);
	HRESULT AddStaticText(float fXPos, float fYPos, DWORD dwColor, const char* strText, DWORD dwFlags = 0L, DWORD dwBackgroundColor = 0L);
	HRESULT EndStatic(void);
	HRESULT RenderStaticPrimitives(void);
	HRESULT ClearStaticBuffer(void);

	// Initializing and destroying device-dependent objects
	HRESULT InitializeDeviceObjects(LPDIRECT3DDEVICE9 pD3DDevice, bool ex);
	HRESULT RestoreDeviceObjects(void);
	HRESULT InvalidateDeviceObjects(void);
	HRESULT DeleteDeviceObjects(void);

	// Stateblocks for setting and restoring render states
	LPDIRECT3DSTATEBLOCK9 m_pStateBlockSaved;
	LPDIRECT3DSTATEBLOCK9 m_pStateBlockDrawText;

	inline DWORD LightColor(DWORD color);
	inline DWORD DarkColor(DWORD  color);

protected:

	char m_strFontName[80]; // Font properties

	float m_fFontHeight;
	DWORD m_dwFontFlags;

	LPDIRECT3DDEVICE9 m_pD3DDevice; // A D3DDevice used for rendering
	LPDIRECT3DTEXTURE9 m_pTexture; // The d3d texture for this font

	DWORD m_dwUsedFontVerts;
	LPDIRECT3DVERTEXBUFFER9 m_pVB; // VertexBuffer for rendering text

	DWORD   m_dwSpacing;                  // Character pixel spacing per side
	DWORD m_dwUsedEffectVerts;
	LPDIRECT3DVERTEXBUFFER9 m_pEffectVB;

	FONT2DVERTEX* m_pFontVertices;
	FONTEFFECTVERTEX* m_pEffectVertices;

	DWORD m_dwTexWidth; // Texture dimensions
	DWORD m_dwTexHeight;

	float m_fTextScale;
	float m_fTexCoords[96][4];
};

#endif // __D3DFONT_HEADER__
