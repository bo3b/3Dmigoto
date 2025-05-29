// This file is for different output modes as specified by the
// d3dxdm.ini current_mode parameter.  These are subclasses of
// HackerSwapChainDirectMode.

// We want to just use std::min
#define NOMINMAX

#include "HackerSwapChainOutput.h"

#include "HackerDXGI.h"
#include "HackerTexture2D.h"
#include "vr_d3d11.hpp"

#include <d3d11_1.h>
#include <d3d9.h>
#include <vector>
#include <Windows.h>
#include "D3D11Wrapper.h"

struct vertex_t
{
	float x, y;
};

    // -----------------------------------------------------------------------------
    // Create a HackerSwapChain wrap specifically for D3D9 use.
    // As a DXGISwapChain it will call Present and all other calls like a normal
    // DX11 SwapChain, but we'll route them for our use in drawing stereo to the
    // DX9 output.
    //
	// For NVidia_DX9 mode, we want the main game window to be showing the DX9 output.  It
	// will be using SetActiveEye to make each eye the proper view, and then Present so that
	// the 3D Vision can run the shutter glasses.  The DX11 output will be to a child window
	// targeted by that swapchain, and that child window will not be visible.
	//
	// We do always need fullscreen for the DX9 path. It appears that for driver 5xx
	// that only fullscreen will work, so we'll support it mainly.  As part of this,
    // we only make the DX9 swapchain fullscreen with ResetEx, leaving the DX11 as is.
	//
	// Some notes for a full debugging workup on AC4.
	//  Was getting a hang for DX9 output, and this happens because we are violating the DXGI
	//  threading rules in this game. The game itself calls DXGI->CreateSwapChain from the
	//  MainThread, but then uses a worker thread to do the actual rendering, and critically,
	//  to make calls to ResizeTarget, and SetFullScreenState. There also seems to be a open
	//  race condition in the game, probably a long standing game bug.
	//  In DX9 mode, this is worse, because we were creating the DX9 device at CreateSwapChain
	//  on the MainThread, but then getting the call to ResizeTarget from the drawing thread.
	//  That then calls ResetEx to set up the DX9 output window... but this fails because
	//  ResetEx cannot be called from a thread that did not create the original DX9 object.
	//  Looks like the answer is to do lazy initialization of the DX9 output state, so that we
	//  can create and ResizeTarget and Present from the correct thread.
	//
	// As part of fixing this problem, we now do a lazy instantiation of the DX9 Device, by
	// waiting until it is needed in Present, SetFullScreenState, ResizeTarget, ResizeBuffers.
	// By waiting until then, we can assure that the DX9 Device is created on the thread required.

HackerSwapChainD3D9::HackerSwapChainD3D9(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pOverrideSwapChainDesc, IDXGISwapChain* pDX11SwapChain)
    : HackerSwapChainDirectMode(pDX11SwapChain, pHackerDeviceDM, pHackerContextDM, pOverrideSwapChainDesc, pOverrideSwapChainDesc->BufferDesc.Width, pOverrideSwapChainDesc->BufferDesc.Height),
      mSampleLeftPS(nullptr),
      mSampleRightPS(nullptr),
      mFullScreenQuadD3D9VS(nullptr),
      mD3D9VertexBuffer(nullptr),
      mD3D9VertexDeclaration(nullptr),
      mDevice9Ex(nullptr),
      mD3D9BackBuffer(nullptr),
      m11to9Queue(nullptr),
      m9to11Queue(nullptr),
      mD3D9Producer(nullptr),
      mD3D11Producer(nullptr),
      mD3D9Consumer(nullptr),
      mD3D11Consumer(nullptr),
      mD3D11RTV(nullptr)
{
    LogInfo("HackerSwapChainD3D9::HackerSwapChainD3D9(%s@%p) on thread %d\n", type_name(this), this, GetThreadId(GetCurrentThread()));

    mDevice9Ex = nullptr;   // Must wait until it's actually needed.

    mHackerDeviceDM  = pHackerDeviceDM;
    mHackerContextDM = pHackerContextDM;
    mOrigDesc        = *pOverrideSwapChainDesc;
    
    //mChildWindow = pOverrideSwapChainDesc->OutputWindow;    // Original DX11 window
    
    if (mOrigDesc.BufferDesc.Width == 0 || mOrigDesc.BufferDesc.Height == 0)
    {
        RECT rect;
        GetClientRect(G->hWnd, &rect);
        if (mOrigDesc.BufferDesc.Width == 0)
            mOrigDesc.BufferDesc.Width = rect.right - rect.left;
        if (mOrigDesc.BufferDesc.Height == 0)
            mOrigDesc.BufferDesc.Height = rect.bottom - rect.top;
    }

    mBackgroundColor = DXGI_RGBA{ 0, 0, 0, 1 };
    mDisplayMode = mOrigDesc.BufferDesc;

  
    // TODO: Not sure we'll need upscaling for DX9 output.  The dx11 chain
    // will be whatever the game wants, and it's surface copied over to the
    // dx9 chain, where it can be stretched to fit fullscreen of whatever
    // monitor is set to.
    //if (G->SCREEN_UPSCALING == 0)		// Normal case
    //{

    /*mDisplayModeDesc.Format = format;
	mDisplayModeDesc.Scaling = scaling;
	mDisplayModeDesc.ScanlineOrdering = scanlineOrdering;
	mDisplayModeDesc.RefreshRate = refreshrate;
	if (fullscreen)
	{
		mDisplayModeDesc.Height = 0;
		mDisplayModeDesc.Width = 0;
	}
	else
	{
		mDisplayModeDesc.Height = height;
		mDisplayModeDesc.Width = width;
	}*/

    // TODO: possibly want this, but it would need to ResetEx instead.
    //// For 3DMigoto's crash handler emergency switch to windowed mode function:
    //if (overrideSwapChainDesc && !overrideSwapChainDesc->Windowed)
    //	last_fullscreen_swap_chain = origSwapChain;


    // TODO: Maybe necessary for shared surface draw? Check FrameActions
    //D3D11_RASTERIZER_DESC rsDesc = {};
    //rsDesc.ScissorEnable = false;
    //GetPassThroughOrigDevice1()->CreateRasterizerState(&rsDesc, &mD3D11RSState);
    //migotoResourceCount++;

    // No longer creating a DX9 specific Overlay, because the DX11 one will
    // be visible as long as we let it draw before we Present.

    // TODO: not sure about these cursor handling for fullscreen.
    //Clip(!origSwapChainDesc->Windowed);
    // TODO: not sure we need upscaling hook protection.
    get_tls()->upscaling_hooks_armed = true;
}

	// Because of threading requirements, we want to do a lazy/late initialization of
	// the DX9 objects we are going to use. Drawing with Present, and screen modifications
	// like SetFullScreenState, ResizeTarget, must be on the same thread, or the DX9
	// API will return InvalidParam errors.
	//
	// This is called when mDx9Obj is null at Present, SetFullScreenState, ResizeTargets, ResizeBuffers.

void HackerSwapChainD3D9::LazyInitializeDX9()
{
    LogInfo("HackerSwapChainD3D9::LazyInitializeDX9 called on thread: %d\n", GetThreadId(GetCurrentThread()));

    EnterCriticalSection(&G->mCriticalSection);

    // Can be reentered. Should only run once from CriticalSection guard.
    if (mDevice9Ex != nullptr)
    {
        LogInfo("*** HackerSwapChainD3D9::LazyInitializeDX9 reentered: %d\n", GetThreadId(GetCurrentThread()));
        return;
    }

	HRESULT               hr = E_FAIL;

	D3DPRESENT_PARAMETERS windowed_params   = {};
	D3DDISPLAYMODEEX      fullscreen_params = {};

    // This took a very long time to work out. We want the DX9 device to *also* target
    // the main G->hWnd window, so both swapchains DX9+DX11 are in the same window.
    // This is not supposed to work, but on a whim I tested it after cleaning up the
    // thread ResetEx problems and it works brilliantly. Previously we used a
    // child window for the DX11 drawing, but that fails to work in more games than
    // we'd like. In particular AC4 did not work at all.
    windowed_params.hDeviceWindow = G->hWnd;

    windowed_params.BackBufferCount = mOrigDesc.BufferCount;
    windowed_params.BackBufferWidth = mOrigDesc.BufferDesc.Width;
    windowed_params.BackBufferHeight = mOrigDesc.BufferDesc.Height;
    windowed_params.BackBufferFormat = D3D9BackBufferFormat(mOrigDesc.BufferDesc.Format);

    windowed_params.MultiSampleQuality = 0;                 // pDesc->SampleDesc.Quality;
    windowed_params.MultiSampleType = D3DMULTISAMPLE_NONE;  // (D3DMULTISAMPLE_TYPE)pDesc->SampleDesc.Count;
    windowed_params.EnableAutoDepthStencil = false;
    windowed_params.PresentationInterval = D3DPRESENT_INTERVAL_DEFAULT;
    windowed_params.Flags = D3D9PresentFlags(mOrigDesc.Flags);

    // There doesn't appear to be any reason to use flip effects, the games
    // will always draw a new frame regardless.  Some flip modes also make
    // the dx11 child window fail, so let's always use DISCARD. ???
    // Test app suggests using FLIPEX is best for 3D Vision on 5xx.
    // However DISCARD also seems to work, and FLIP doesn't matter for fullscreen.
    windowed_params.SwapEffect = D3DSWAPEFFECT_DISCARD;

    // We might want to force always fullscreen here.
    if (mOrigDesc.Windowed)
    {
        windowed_params.Windowed = true;
        windowed_params.FullScreen_RefreshRateInHz = 0;    // Must be zero for windowed.
    }
    else
    {
        windowed_params.Windowed = false;
        windowed_params.FullScreen_RefreshRateInHz = 120;  // Must be 120 for 3D Vision fullscreen.

        fullscreen_params.Size = sizeof(D3DDISPLAYMODEEX);
        fullscreen_params.Width = windowed_params.BackBufferWidth;
        fullscreen_params.Height = windowed_params.BackBufferHeight;
        fullscreen_params.Format = windowed_params.BackBufferFormat;  // D3D9DisplayModeFormat(pDesc->BufferDesc.Format);
        fullscreen_params.RefreshRate = 120;                          // pDesc->BufferDesc.RefreshRate.Numerator / pDesc->BufferDesc.RefreshRate.Denominator;
        fullscreen_params.ScanLineOrdering = D3DSCANLINEORDERING_UNKNOWN;
    }

	IDirect3D9Ex* d3d9 = nullptr;

    // Create the D3D object, which is needed to create the D3DDevice.
    hr = Direct3DCreate9Ex(D3D_SDK_VERSION, &d3d9);
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 output unable to Direct3DCreate9Ex.");

    // Create the Direct3D device for drawing the stereo to 3D Vision.
    // Worth noting that the hFocusWindow parameter is critical to have
    // here.  Without it, resolutions below native monitor will not go
    // into fullscreen mode, and will just move to top left corner.
    hr = d3d9->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, windowed_params.hDeviceWindow, D3DCREATE_HARDWARE_VERTEXPROCESSING, &windowed_params, windowed_params.Windowed ? nullptr : &fullscreen_params, &mDevice9Ex);
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 output unable to d3d9->CreateDeviceEx.");

    // Only needed this to create mDevice9Ex
    d3d9->Release();

    LogInfo("  lazy direct_mode=nvidia_dx9 DX9 device created: %p\n", mDevice9Ex);

    // -------------
    // Must be done before swapchain creation
    hr = Setup3DVision(mDevice9Ex);
    if (FAILED(hr))
        FatalBox(L"Failed to setup 3D Vision DX9 output mode.");

    // -------------
    IDirect3DSwapChain9* pDX9SwapChain;
    hr = mDevice9Ex->GetSwapChain(0, &pDX9SwapChain);
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 failed on mDevice9Ex->GetSwapChain.");
    hr = pDX9SwapChain->QueryInterface(__uuidof(IDirect3DSwapChain9Ex), (void**)&mOrigSwapChainD3D9Ex);
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 failed upcast to mOrigSwapChainD3D9Ex.");

    // -------------
    // Fetch, compile, and setup the DX9 output shader and pipeline.
    hr = InitFullScreenQuad();
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 Failed to InitFullScreenQuad shaders.");

    // Bind the resources we need for drawing quad to the DX9 pipeline.
	hr = BindD3D9();
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 Failed to Bind resources for Fullscreen copies.");

	// Create shared surface queues for transferring DX11->DX9 output.
    hr = CreateSharedResource();
    if (FAILED(hr))
        FatalBox(L"nvidia_dx9 Failed to create Shared Surfaces.");

    LeaveCriticalSection(&G->mCriticalSection);
}



	// Once we have a IDirect3DDevice9Ex device created, attached to the main game
    // window, we want to finish setting up the DX11 SwapChain this call is requesting.
    // However, we want this new DX11 SwapChain to target a child window of the main
    // window, so let's set that up now.  We'll leave it invisible.

HWND HackerSwapChainD3D9::CreateChildWindow()
{
    LogInfo("HackerSwapChainD3D9::CreateChildWindow called on thread: %d\n", GetThreadId(GetCurrentThread()));

	HRESULT hr;

    // Make a new window class for the child window.  It does not have to match
    // the parent window, and shouldn't, because we don't know their WndProc.
	// This needs to be done, otherwise we crash for bad WndProc.

    WNDCLASSEX wc = {};
	wc.cbSize        = sizeof(WNDCLASSEX);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = DefWindowProc;
    wc.hInstance     = GetModuleHandle(nullptr);
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)COLOR_WINDOW;
    wc.lpszClassName = L"ChildWindow";

    // register the window class
    RegisterClassEx(&wc);

    HWND child_hwnd = CreateWindowEx(WS_EX_NOPARENTNOTIFY, wc.lpszClassName, nullptr, WS_POPUP, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, G->hWnd, nullptr, GetModuleHandle(nullptr), nullptr);
    if (!child_hwnd)
    {
        hr = GetLastError();
        LogInfo("->Failed CreateWindowEx for child window %#x\n\n", hr);
        return nullptr;
    }

    LogInfo("->Created child window for dx11 swapchain: %#p\n", child_hwnd);

    return child_hwnd;
}

// Don't know of any cases where we need DXGI_SWAP_CHAIN_DESC1?
//IDirect3DDevice9Ex* HackerSwapChainD3D9::CreateDX9Device(const DXGI_SWAP_CHAIN_DESC1 *pOrigDesc1)
//{
//    DXGI_SWAP_CHAIN_DESC pDesc = {};
//    pDesc.BufferDesc.Width           = pOrigDesc1->Width;
//    pDesc.BufferDesc.Height          = pOrigDesc1->Height;
//    pDesc.BufferDesc.Format          = pOrigDesc1->Format;
//    pDesc.BufferUsage                = pOrigDesc1->BufferUsage;
//    pDesc.BufferCount                = pOrigDesc1->BufferCount;
//    pDesc.SwapEffect                 = pOrigDesc1->SwapEffect;
//    pDesc.Flags                      = pOrigDesc1->Flags;
//	
//	return CreateDX9Device(&pDesc);
//}

	// Set up the DX9 resources we need to be able to copy from the DX11 shared surfaces,
	// into the DX9 output swap chain, using shaders to copy the full screen quad.

HRESULT HackerSwapChainD3D9::InitFullScreenQuad()
{
    HRESULT hr;
    HRSRC   hResource;
    HGLOBAL hMemory;
    DWORD   dwSize;
    LPVOID  lpAddress;

	// TODO: Is it better to use this shader approach to copy the bits from the
	// DX11 shared surface, or is better to use StretchRect?  I use StretchRect
	// in HelixVision. Current thinking is that drawing is better, because we can
    // also scale and convert as needed, and it will match DX11 modes where scaling
    // is part of the output.

	hResource = FindResource(migoto_handle, MAKEINTRESOURCE(110), L"TEXT"); // substitute RESOURCE_ID and RESOURCE_TYPE.
	hMemory = LoadResource(migoto_handle, hResource);
	dwSize = SizeofResource(migoto_handle, hResource);
	lpAddress = LockResource(hMemory);

	std::vector<char> dm_shaders;
	dm_shaders.resize(dwSize);
	std::memcpy(dm_shaders.data(), lpAddress, dwSize);

	ID3DBlob* pBytecode = nullptr;
	ID3DBlob* pErrorMsgs = nullptr;

	hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "SampleLeftPS", "ps_3_0", 0, 0, &pBytecode, &pErrorMsgs);

	if (pErrorMsgs) {
		LPVOID errMsg = pErrorMsgs->GetBufferPointer();
		SIZE_T errSize = pErrorMsgs->GetBufferSize();
		LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
		LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
		LogInfo("---------------------------------------------- END ----------------------------------------------\n");
		pErrorMsgs->Release();
	}

	if (FAILED(hr))
	{
		LogOverlay(LOG_WARNING, "Error compiling direct mode SampleLeftPS shader\n");
		LogInfo(" Error compiling direct mode SampleLeftPS shader\n");
		return hr;
	}
	else
	{
		hr = mDevice9Ex->CreatePixelShader((const DWORD*)pBytecode->GetBufferPointer(), &mSampleLeftPS);
		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Failed to create direct mode mSampleLeftPS shader\n");
			LogInfo(" Failed to create direct mode mSampleLeftPS shader\n");
			return hr;
		}
		else {
			//migotoResourceCount++;
			pBytecode->Release();
		}
		pBytecode = nullptr;
	}

	hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "SampleRightPS", "ps_3_0", 0, 0, &pBytecode, &pErrorMsgs);

	if (pErrorMsgs) {
		LPVOID errMsg = pErrorMsgs->GetBufferPointer();
		SIZE_T errSize = pErrorMsgs->GetBufferSize();
		LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
		LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
		LogInfo("---------------------------------------------- END ----------------------------------------------\n");
		pErrorMsgs->Release();
	}

	if (FAILED(hr))
	{
		LogOverlay(LOG_WARNING, "Error compiling direct mode SampleRightPS shader\n");
		LogInfo(" Error compiling direct mode SampleRightPS shader\n");
		return hr;
	}
	else
	{
		hr = mDevice9Ex->CreatePixelShader((const DWORD*)pBytecode->GetBufferPointer(), &mSampleRightPS);
		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Failed to create direct mode mSampleRightPS shader\n");
			LogInfo(" Failed to create direct mode mSampleRightPS shader\n");
			return hr;
		}
		else {
			//migotoResourceCount++;
			pBytecode->Release();
		}
		pBytecode = nullptr;
	}

	hr = D3DCompile(dm_shaders.data(), dm_shaders.size(), NULL, NULL, NULL, "FullScreenQuadD3D9", "vs_3_0", 0, 0, &pBytecode, &pErrorMsgs);

	if (pErrorMsgs) {
		LPVOID errMsg = pErrorMsgs->GetBufferPointer();
		SIZE_T errSize = pErrorMsgs->GetBufferSize();
		LogInfo("--------------------------------------------- BEGIN ---------------------------------------------\n");
		LogOverlay(LOG_NOTICE, "%*s\n", errSize, errMsg);
		LogInfo("---------------------------------------------- END ----------------------------------------------\n");
		pErrorMsgs->Release();
	}

	if (FAILED(hr))
	{
		LogOverlay(LOG_WARNING, "Error compiling direct mode FullScreenQuadD3D9 shader\n");
		LogInfo(" Error compiling direct mode FullScreenQuadD3D9 shader\n");
		return hr;
	}
	else
	{
		hr = mDevice9Ex->CreateVertexShader((const DWORD*)pBytecode->GetBufferPointer(), &mFullScreenQuadD3D9VS);
		if (FAILED(hr))
		{
			LogOverlay(LOG_WARNING, "Failed to create direct mode mFullScreenQuadD3D9VS shader\n");
			LogInfo(" Failed to create direct mode mFullScreenQuadD3D9VS shader\n");
			return hr;
		}
		else {
			//migotoResourceCount++;
			pBytecode->Release();
		}
		pBytecode = nullptr;
	}
	/*struct v2 { v2() {}; v2(float x_in, float y_in) { x = x_in; y = y_in; } float x, y; };
	struct vertex_t { v2 pos;};
	v2 operator*(v2 a, float b) { return v2(a.x * b, a.y * b); };
	v2 operator*(v2 a, v2 b) { return v2(a.x * b.x, a.y * b.y); };*/
	// Setup static vertex buffer for a full-screen quad.
	D3DVERTEXELEMENT9 desc[2];
	//IDirect3DVertexDeclaration9* decl;
	desc[0].Stream = 0;
	desc[0].Offset = 0;
	desc[0].Type = D3DDECLTYPE_FLOAT2;
	desc[0].Method = (BYTE)D3DDECLMETHOD_DEFAULT;
	desc[0].Usage = (BYTE)D3DDECLUSAGE_POSITION;
	desc[0].UsageIndex = 0;
	desc[1] = D3DDECL_END();

	if (FAILED(hr = mDevice9Ex->CreateVertexDeclaration(desc, &mD3D9VertexDeclaration)))
		return hr;
//	migotoResourceCount++;
	if (FAILED(hr = mDevice9Ex->CreateVertexBuffer(sizeof(vertex_t) * 4, 0, 0, D3DPOOL_DEFAULT, &mD3D9VertexBuffer, NULL)))
		return hr;
	//migotoResourceCount++;

	void* vertices;
	if (FAILED(hr = mD3D9VertexBuffer->Lock(0, sizeof(vertex_t) * 4, &vertices, D3DLOCK_NOOVERWRITE)))
		return hr;
	vertex_t quad[4];

	quad[0] = vertex_t{ -1.0f, -1.0f };//, 0.0f, 1.0f };
	quad[1] = vertex_t{ -1.0f, 1.0f };// , 0.0f, 1.0f};
	quad[2] = vertex_t{ 1.0f, -1.0f };// , 0.0f, 1.0f};

	//quad[3] = vertex_t{ -1.0f, 1.0f, 0.0f, 1.0f };
	quad[3] = vertex_t{ 1.0f, 1.0f };//, 0.0f, 1.0f};
	//quad[5] = vertex_t{ 1.0f, -1.0f , 0.0f, 1.0f };

	//for (int i = 0; i < 6; ++i)
	//{
	//	quad[i].pos = quad[i].pos * v2(2.0f, 2.0f);
	//}

	std::memcpy(vertices, quad, sizeof(vertex_t) * 4);
	if (FAILED(hr = mD3D9VertexBuffer->Unlock()))
		return hr;

    return hr;
}

// This must be done as part of DX9 setup, because the stereo interface requires the
// IUnknown for the DX9ExDevice.  

HRESULT HackerSwapChainD3D9::Setup3DVision(IDirect3DDevice9Ex* pDevice9Ex)
{
    NvAPI_Status nvret;

	NvAPIOverride();
	nvret = NvAPI_Stereo_CreateHandleFromIUnknown(pDevice9Ex, &mHackerDeviceDM->mStereoHandle);
	if (nvret != NVAPI_OK)
	{
		mHackerDeviceDM->mStereoHandle = nullptr;
		LogInfo("HackerSwapChainD3D9::Setup3DVision NvAPI_Stereo_CreateHandleFromIUnknown failed: %d\n", nvret);

        FatalBox(L"3D Vision is disabled or not installed");
	}

	NvAPIOverride();
	nvret = NvAPI_Stereo_Activate(mHackerDeviceDM->mStereoHandle);
	if (nvret != NVAPI_OK)
	{
		mHackerDeviceDM->mStereoHandle = nullptr;
		LogInfo("HackerSwapChainD3D9::Setup3DVision NvAPI_Stereo_Activate failed: %d\n", nvret);

        FatalBox(L"3D Vision failed to activate for nvidia_dx9 output mode.");
	}

	LogInfo("  created NVAPI stereo handle. Handle = %p\n", mHackerDeviceDM->mStereoHandle);

    mHackerDeviceDM->mParamTextureManager.mStereoHandle = mHackerDeviceDM->mStereoHandle;

    return NVAPI_OK;
}

// Since these are specific to the DX9 output path, we don't need to unbind these,
// because no other drawing other than our output will happen.

HRESULT HackerSwapChainD3D9::BindD3D9()
{
	HRESULT hr;
	IDirect3DSwapChain9 *pSwapChain = nullptr;
	if (FAILED(hr = mDevice9Ex->GetSwapChain(0, &pSwapChain)))
		return hr;
	if (FAILED(hr = pSwapChain->GetBackBuffer(0, D3DBACKBUFFER_TYPE_MONO, &mD3D9BackBuffer)))
		return hr;
	pSwapChain->Release();
	if (FAILED(hr = mDevice9Ex->SetRenderTarget(0, mD3D9BackBuffer)))
		return hr;
	mD3D9BackBuffer->Release();
	if (FAILED(hr = mDevice9Ex->SetVertexShader(mFullScreenQuadD3D9VS)))
		return hr;
	if (FAILED(hr = mDevice9Ex->SetVertexDeclaration(mD3D9VertexDeclaration)))
		return hr;
	if (FAILED(hr = mDevice9Ex->SetStreamSource(0, mD3D9VertexBuffer, 0, sizeof(vertex_t))))
		return hr;
	if (FAILED(hr = mDevice9Ex->SetStreamSourceFreq(0, 1)))
		return hr;

	mDevice9Ex->SetRenderState(D3DRS_ZENABLE, FALSE);
	mDevice9Ex->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
	mDevice9Ex->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
	//mDevice9Ex->SetRenderState(D3DRS_ALPHAREF, 0x08);
	//mDevice9Ex->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
	//mDevice9Ex->SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
	//mDevice9Ex->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
	mDevice9Ex->SetRenderState(D3DRS_STENCILENABLE, FALSE);
	mDevice9Ex->SetRenderState(D3DRS_CLIPPING, FALSE);
	//mDevice9Ex->SetRenderState( D3DRS_EDGEANTIALIAS, FALSE );
	mDevice9Ex->SetRenderState(D3DRS_CLIPPLANEENABLE, FALSE);
	mDevice9Ex->SetRenderState(D3DRS_VERTEXBLEND, FALSE);
	mDevice9Ex->SetRenderState(D3DRS_FOGENABLE, FALSE);

	//mDevice9Ex->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	//mDevice9Ex->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
	//mDevice9Ex->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	mDevice9Ex->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);

	//mDevice9Ex->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	mDevice9Ex->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	mDevice9Ex->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	mDevice9Ex->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
	//mDevice9Ex->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	//mDevice9Ex->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	//mDevice9Ex->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
	//mDevice9Ex->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	return hr;
}
//#define CUSTOMFVF (D3DFVF_PSIZE | D3DFVF_PSIZE)

// We do need to unbind the resources if we have to call ResetEx, during
// a ResizeTargets, SetFullScreenState, or ResizeBuffers.

HRESULT HackerSwapChainD3D9::UnBindD3D9()
{
    LogInfo("HackerSwapChainD3D9::UnBindD3D9(%s@%p)\n", type_name(this), this);

	HRESULT hr;

    for (int i = 0; i < 16; ++i) {
        hr = mDevice9Ex->SetTexture(i, NULL);
        if (FAILED(hr))
            return hr;
    }
    hr = mDevice9Ex->SetStreamSource(0, NULL, 0, 0);
    if (FAILED(hr))
        return hr;
    hr = mDevice9Ex->SetIndices(NULL);
    if (FAILED(hr))
        return hr;
    hr = mDevice9Ex->SetVertexShader(NULL);
    if (FAILED(hr))
        return hr;
    hr = mDevice9Ex->SetPixelShader(NULL);
    if (FAILED(hr))
        return hr;
    hr = mDevice9Ex->SetVertexDeclaration(NULL);
    if (FAILED(hr))
        return hr;
    hr = mDevice9Ex->SetDepthStencilSurface(NULL);
    if (FAILED(hr))
        return hr;

    return hr;
}

// We use the Delete to handle releasing objects we created in constructors.
// Probably should use destructors, but this is called from Release.

void HackerSwapChainD3D9::Delete()
{
    LogInfo("HackerSwapChainD3D9::Delete(%s@%p)\n", type_name(this), this);

    ReleaseSharedResources();

    if (mHackerDeviceDM->mStereoHandle)
    {
        NvAPI_Status disable = NvAPI_Stereo_Disable();
        NvAPI_Status deactivate = NvAPI_Stereo_Deactivate(mHackerDeviceDM->mStereoHandle);
        NvAPI_Status destroy = NvAPI_Stereo_DestroyHandle(mHackerDeviceDM->mStereoHandle);
        mHackerDeviceDM->mStereoHandle = nullptr;
		LogInfo("  Stereo Deactivate, result = %d, %d, %d\n", disable, deactivate, destroy);
    }

	if (mSampleLeftPS)
	{
		long result = mSampleLeftPS->Release();
		mSampleLeftPS = nullptr;
		LogInfo("  releasing mSampleLeftPS, result = %d\n", result);
	}
	if (mSampleRightPS)
	{
		long result = mSampleRightPS->Release();
		mSampleRightPS = nullptr;
		LogInfo("  releasing mSampleRightPS, result = %d\n", result);
	}
	if (mFullScreenQuadD3D9VS)
	{
		long result = mFullScreenQuadD3D9VS->Release();
		mFullScreenQuadD3D9VS = nullptr;
		LogInfo("  releasing mFullScreenQuadD3D9VS, result = %d\n", result);
	}
	if (mD3D9VertexBuffer)
	{
		long result = mD3D9VertexBuffer->Release();
		mD3D9VertexBuffer = nullptr;
		LogInfo("  releasing mD3D9VertexBuffer, result = %d\n", result);
	}
	if (mD3D9VertexDeclaration)
	{
		long result = mD3D9VertexDeclaration->Release();
		mD3D9VertexDeclaration = nullptr;
		LogInfo("  releasing mD3D9VertexDeclaration, result = %d\n", result);
	}

    BOOL destroyed = DestroyWindow(mChildWindow);

	if (mDevice9Ex)
	{
		long result = mDevice9Ex->Release();
		mDevice9Ex = nullptr;
		LogInfo("  releasing mDevice9Ex, result = %d\n", result);
	}

    HackerSwapChainDirectMode::Delete();
}

IDirect3DSwapChain9 * HackerSwapChainD3D9::GetOrigSwapChainD3D9()
{
	return mOrigSwapChainD3D9Ex;
}

void HackerSwapChainD3D9::ReleaseSharedResources()
{
    LogInfo("HackerSwapChainD3D9::ReleaseSharedResources(%s@%p)\n", type_name(this), this);

    if (mD3D9Producer == nullptr)
    {
        LogInfo("*** ReleaseSharedResource failure. *** Should not be null.");
        if (LogFile) fflush(LogFile);
    }

	//if (newWidth == mOrigDesc.BufferDesc.Width && newHeight == mOrigDesc.BufferDesc.Height && newFormat == mOrigDesc.BufferDesc.Format)
		//return D3D_OK;
	if (mD3D11RTV) 
    {
		mD3D11RTV->Release();
		mD3D11RTV = nullptr;
	}

    if (mD3D9Producer)
		mD3D9Producer->Release();
    if (mD3D9Consumer)
        mD3D9Consumer->Release();
    if (mD3D11Producer)
        mD3D11Producer->Release();
    if (mD3D11Consumer)
        mD3D11Consumer->Release();
    if (m11to9Queue)
        m11to9Queue->Release();
    if (m9to11Queue)
        m9to11Queue->Release();

	mD3D9Producer = nullptr;
	mD3D9Consumer = nullptr;
	mD3D11Producer = nullptr;
	mD3D11Consumer = nullptr;
	m11to9Queue = nullptr;
	m9to11Queue = nullptr;
}


HRESULT HackerSwapChainD3D9::CreateSharedResource()
{
    LogInfo("HackerSwapChainD3D9::CreateSharedResource(%s@%p)\n", type_name(this), this);

	HRESULT hr;

    float viewportsize[4] = { (float)mActualBBWidth , (float)mActualBBHeight, 0.0f, 0.0f };
    hr = mDevice9Ex->SetVertexShaderConstantF(0, viewportsize, 1);
    if (FAILED(hr))
    {
        LogInfo("  *** Failed to mDevice9Ex->SetVertexShaderConstantF  hr: %x\n", hr);
        return hr;
    }

	// This shared surface description needs to be the output size and format.
	// This will be for the DX11 side, but already converted in size and format.
	// It is transferred as a single double-width surface to DX9 side.
    SURFACE_QUEUE_DESC Desc;
    Desc.Width            = mActualBBWidth * 2;
    Desc.Height           = mActualBBHeight;
    Desc.Format           =  D3D11_D3D9_BackBufferSharedSurfaceFormat(mActualBBFormat);
	Desc.NumSurfaces      = 1;  // Not sure why, but anything bigger than 1 flickers
	Desc.MetaDataSize     = 0;  // sizeof(UINT);
	Desc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;

   	hr = CreateSurfaceQueue(&Desc, mDevice9Ex, &m11to9Queue);
    if (FAILED(hr))
    {
        LogInfo("  *** Failed to CreateSurfaceQueue  hr: %x\n", hr);
        return hr;
    }
	LogInfo("   CreateSurfaceQueue  hr: %x\n", hr);

	SURFACE_QUEUE_CLONE_DESC cDesc;
	cDesc.MetaDataSize = 0;
	cDesc.Flags = SURFACE_QUEUE_FLAG_SINGLE_THREADED;

	hr = m11to9Queue->Clone(&cDesc, &m9to11Queue);
    if (FAILED(hr))
    {
        LogInfo("  *** Failed to Clone SurfaceQueue  hr: %x\n", hr);
        return hr;
    }

	// Open for m_p9to11Queue.
	hr = m9to11Queue->OpenProducer(mDevice9Ex, &mD3D9Producer);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to D3D9 OpenProducer   hr: %x\n", hr);
        return hr;
    }
    hr = m9to11Queue->OpenConsumer(mHackerDevice->GetPassThroughOrigDevice1(), &mD3D11Consumer);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to D3D11 OpenConsumer   hr: %x\n", hr);
        return hr;
    }

	// Open for m_p11to9Queue.
	hr = m11to9Queue->OpenProducer(mHackerDevice->GetPassThroughOrigDevice1(), &mD3D11Producer);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to D3D11 OpenProducer   hr: %x\n", hr);
        return hr;
    }
    hr = m11to9Queue->OpenConsumer(mDevice9Ex, &mD3D9Consumer);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to D3D9 OpenConsumer   hr: %x\n", hr);
        return hr;
    }

	IDirect3DTexture9* pTexture9  = nullptr;
    REFIID             textureID9 = __uuidof(IDirect3DTexture9);
	hr = mD3D9Consumer->Dequeue(textureID9,	(IUnknown**)&pTexture9,NULL,0,INFINITE);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to Dequeue D3D9   hr: %x\n", hr);
        return hr;
    }
    hr = mD3D9Producer->Enqueue(pTexture9, nullptr,0,0);
	if (FAILED(hr))
    {
        LogInfo("  *** Failed to Enqueue D3D9   hr: %x\n", hr);
        return hr;
    }

	return hr;
}

	
// TODO: Release shared surfaces, dx9 device, or destructor?
ULONG __stdcall HackerSwapChainD3D9::Release(void)
{
    ULONG ulRef = mOrigSwapChainD3D9Ex->Release();

    LogInfo("HackerSwapChainD3D9::Release(%s@%p), counter=%d, this=%p\n", type_name(this), this, ulRef, this);

	if (ulRef <= 0)
	{
        Delete();

		LogInfo("  counter=%d, this=%p, deleting self.\n", ulRef, this);

		delete this;
		return 0L;
	}
	return ulRef;
}

    // Copy the frame data from the DX11 side into the DX9 side.
    // Saves and restores GPU state to avoid breaking the game pipeline.
    // For the DX9 output, we need a double width buffer so that
    // the Left/Right shaders can output the frame.
    // TODO: Is it better to use this shader copy approach for blit from
    // DX11 shared surface to DX9 output surface, or is StretchRect better?
    // Leaving as Draw commands for now, because it might be helpful for
    // format conversions.

void HackerSwapChainD3D9::CopyToOutput()
{
    HRESULT                   hr;
    ID3D11ShaderResourceView* saved_tex           = nullptr;
    ID3D11ShaderResourceView* saved_tex_right     = nullptr;
    ID3D11VertexShader*       saved_vertex        = nullptr;
    ID3D11PixelShader*        saved_pixel         = nullptr;
    ID3D11RasterizerState*    saved_rs_state      = nullptr;
    UINT                      num_saved_viewports = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT            saved_viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    D3D11_PRIMITIVE_TOPOLOGY  saved_topology;

    LogDebug(" gDirectMode=nvidia_dx9\n");

    OMState state = OMState(mHackerContextDM->UAVSlotCount);
    save_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);
    {
        // Save current GPU state that we will break.
        // Could maybe use Overlay::Save/RestoreState
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetViewports(&num_saved_viewports, saved_viewports);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShaderResources(100, 1, &saved_tex);
        mHackerContextDM->GetActualPassThroughOrigContext1()->VSGetShader(&saved_vertex, nullptr, nullptr);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSGetShader(&saved_pixel, nullptr, nullptr);
        mHackerContextDM->GetActualPassThroughOrigContext1()->IAGetPrimitiveTopology(&saved_topology);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSGetState(&saved_rs_state);
        {
            mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

            D3D11_VIEWPORT viewport;
            viewport.Width    = mActualBBWidth * 2;
            viewport.Height   = mActualBBHeight;
            viewport.TopLeftX = 0;
            viewport.TopLeftY = 0;
            viewport.MinDepth = 0;
            viewport.MaxDepth = 1;
            mHackerDeviceDM->GetPassThroughOrigContext1()->RSSetViewports(1, &viewport);
            LogDebug("viewport.Width - %f\n", viewport.Width);

            mHackerDeviceDM->GetPassThroughOrigContext1()->VSSetShader(mHackerDeviceDM->mFullscreenQuadVS, nullptr, 0);
            if (mHackerBackBuffers[0]->orig_desc.SampleDesc.Count > 1)
            {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mArrayToDoubleWidthMSPS3DV : mHackerDeviceDM->mArrayToDoubleWidthMSPS, nullptr, 0);
                LogDebug("mArrayToDoubleWidthMSPS\n");
            }
            else
            {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShader(mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft ? mHackerDeviceDM->mArrayToDoubleWidthPS3DV : mHackerDeviceDM->mArrayToDoubleWidthPS, nullptr, 0);
            }

            ID3D11Texture2D*   pTexture11  = nullptr;
            REFIID             textureID11 = __uuidof(ID3D11Texture2D);

            IDirect3DTexture9* pTexture9   = nullptr;
            REFIID             textureID9  = __uuidof(IDirect3DTexture9);

             hr                             = mD3D11Consumer->Dequeue(textureID11, (IUnknown**)&pTexture11, NULL, 0, INFINITE);
            if (FAILED(hr))
                LogInfo("mD3D11Consumer->Dequeue failed: %d\n", hr);

            if (!mD3D11RTV)
            {
                hr = mHackerDeviceDM->GetPassThroughOrigDevice1()->CreateRenderTargetView(pTexture11, nullptr, &mD3D11RTV);
                if (FAILED(hr))
                    LogInfo("FrameActions()->CreateRenderTargetView failed: %d\n", hr);
                mHackerDeviceDM->migotoResourceCount++;
            }

            // Draw the current stereo results into the shared pTexture11, so dx9 side will see it.
            mHackerDeviceDM->GetPassThroughOrigContext1()->OMSetRenderTargets(1, &mD3D11RTV, nullptr);
                      
            if (mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft)
            {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSGetShaderResources(101, 1, &saved_tex_right);
                ID3D11ShaderResourceView* srvs[2] = { mHackerDeviceDM->mFakeBackBufferShaderResourceViewLeft, mHackerDeviceDM->mFakeBackBufferShaderResourceViewRight};
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShaderResources(100, 2, srvs);
                mHackerDeviceDM->GetPassThroughOrigContext1()->Draw(4, 0);

                mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(101, 1, &saved_tex_right);
                if (saved_tex_right)
                    saved_tex_right->Release();
            }
            else {
                mHackerDeviceDM->GetPassThroughOrigContext1()->PSSetShaderResources(100, 1, &mHackerDeviceDM->mFakeBackBufferShaderResourceView);
                mHackerDeviceDM->GetPassThroughOrigContext1()->Draw(4, 0);
            }

            hr = mD3D11Producer->Enqueue(pTexture11, nullptr, 0, 0);
            if (FAILED(hr))
                LogInfo("mD3D11Producer->Enqueue failed: %d\n", hr);
            pTexture11->Release();

            // Get the shared surface texture from the surface queue.  It is double width and was just
            // filled by the dx11 side.
            hr = mD3D9Consumer->Dequeue(textureID9, (IUnknown**)&pTexture9, NULL, 0, INFINITE);
            if (FAILED(hr))
                LogInfo("mD3D9Consumer->Dequeue failed: %d\n", hr);
            hr = mDevice9Ex->SetTexture(0, pTexture9);
            if (FAILED(hr))
                LogInfo("mD3D9Device->SetTexture failed: %d\n", hr);

            // Draw Left and Right eyes from that pTexture9 shared surface into 3D Vision output.
            hr = mDevice9Ex->BeginScene();
            if (FAILED(hr))
                LogInfo("mDevice9Ex->BeginScene failed: %d\n", hr);
            {
                NvAPIOverride();
                NvAPI_Status nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_LEFT);
                if (nvret != NVAPI_OK)
                    LogInfo("NvAPI_Stereo_SetActiveEye left failed: %d\n", nvret);
                hr = mDevice9Ex->SetPixelShader(mSampleLeftPS);
                if (FAILED(hr))
                    LogInfo("mDevice9Ex->SetPixelShader failed: %d\n", hr);
                hr = mDevice9Ex->DrawPrimitive(D3DPRIMITIVETYPE::D3DPT_TRIANGLESTRIP, 0, 2);
                if (FAILED(hr))
                    LogInfo("mDevice9Ex->DrawPrimitive failed: %d\n", hr);

                NvAPIOverride();
                nvret = NvAPI_Stereo_SetActiveEye(mHackerDeviceDM->mStereoHandle, NV_STEREO_ACTIVE_EYE::NVAPI_STEREO_EYE_RIGHT);
                if (nvret != NVAPI_OK)
                    LogInfo("NvAPI_Stereo_SetActiveEye right failed: %d\n", nvret);
                hr = mDevice9Ex->SetPixelShader(mSampleRightPS);
                if (FAILED(hr))
                    LogInfo("mDevice9Ex->SetPixelShader failed: %d\n", hr);
                hr = mDevice9Ex->DrawPrimitive(D3DPRIMITIVETYPE::D3DPT_TRIANGLESTRIP, 0, 2);
                if (FAILED(hr))
                    LogInfo("mDevice9Ex->DrawPrimitive failed: %d\n", hr);
            }
            hr = mDevice9Ex->EndScene();
            if (FAILED(hr))
                LogInfo("mDevice9Ex->EndScene failed: %d\n", hr);


#if _DEBUG_LAYER
            // StretchRect the stereo snapshot back onto the backbuffer so we can see what we got.
            // Keep aspect ratio intact, because we want to see if it's a stretched image.
            IDirect3DSurface9* backBuffer;
            HRESULT            hr;
            hr = (mDevice9Ex->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuffer));
            {
                D3DSURFACE_DESC bufferDesc;
                hr                                 = backBuffer->GetDesc(&bufferDesc);
                RECT               stereoImageRect = {0, 0, bufferDesc.Width * 2, bufferDesc.Height};

                int                insetW          = 300;
                int                insetH          = 300.0 * stereoImageRect.bottom / stereoImageRect.right;
                RECT               topScreen       = {5, 5, insetW, insetH};
                IDirect3DSurface9* surface;
                hr = pTexture9->GetSurfaceLevel(0, &surface);
                hr = (mDevice9Ex->StretchRect(surface, &stereoImageRect, backBuffer, &topScreen, D3DTEXF_NONE));
            }
            backBuffer->Release();
#endif

            // Release the shared surface back to the queue to dx11 can fill it anew.
            hr = mD3D9Producer->Enqueue(pTexture9, nullptr, 0, 0);
            if (FAILED(hr))
                LogInfo("mD3D9Producer->Enqueue failed: %d\n", hr);
            pTexture9->Release();
        }
        // Restore game's GPU state
        mHackerContextDM->GetActualPassThroughOrigContext1()->VSSetShader(saved_vertex, nullptr, 0);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShader(saved_pixel, nullptr, 0);
        mHackerContextDM->GetActualPassThroughOrigContext1()->PSSetShaderResources(100, 1, &saved_tex);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetViewports(num_saved_viewports, saved_viewports);
        mHackerContextDM->GetActualPassThroughOrigContext1()->IASetPrimitiveTopology(saved_topology);
        mHackerContextDM->GetActualPassThroughOrigContext1()->RSSetState(saved_rs_state);

        if (saved_vertex)
            saved_vertex->Release();
        if (saved_pixel)
            saved_pixel->Release();
        if (saved_tex)
            saved_tex->Release();
        if (saved_rs_state)
            saved_rs_state->Release();
    }
    restore_om_state(mHackerContextDM->GetActualPassThroughOrigContext1(), &state);
}

    // Once we get here, this will will call the DX11 Present so that
    // the frame can be finalized, and any hooked code can run, including
    // overlays like Steam/Epic/Afterburner. Then copy the stereo buffers
    // for the frame to the DX9 SwapChain and draw using SetActiveEye.
    // Lastly, we'll Present via our DX9 SwapChain.

HRESULT __stdcall HackerSwapChainD3D9::Present(UINT SyncInterval, UINT Flags)
{
	HRESULT hr = S_OK;

    LogDebug("HackerSwapChainD3D9::Present(%s@%p) called on thread: %d\n", type_name(this), this, GetThreadId(GetCurrentThread()));
    LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", Flags);

    // Lazy Initialization of the DX9 drawing so we can be on the right thread.
    if (mDevice9Ex == nullptr)
        LazyInitializeDX9();

	Profiling::State profiling_state = {};
	bool profiling = false;
	bool depth_buffer_detect_run;
	bool depth_buffer_changed;

	if (!(Flags & DXGI_PRESENT_TEST)) 
	{
		// Profiling::mode may change below, so make a copy
		profiling = Profiling::mode == Profiling::Mode::SUMMARY;
		if (profiling)
			Profiling::start(&profiling_state);

		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DetectDepthBuffer(&depth_buffer_detect_run, &depth_buffer_changed);

		// Every presented frame, we want to take some CPU time to run our actions,
		// which enables hunting, and snapshots, and aiming overrides and other inputs
		RunFrameActions<HackerDeviceDirectMode, HackerContextDirectMode, HackerSwapChainDirectMode, OverlayDM>();
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	//get_tls()->upscaling_hooks_armed = false;

    // The normal Present from the DX11 swapchain will also run after this, but
    // since it's targeting an invisible child window it won't do anything visible.
	// Getting status Occluded is expected.  SyncInterval=0 can be set from d3dx.ini
	// so we don't wait for vsync here, but otherwise we let game values go through.
    if (G->SYNC_INTERVAL != -1)
        SyncInterval = G->SYNC_INTERVAL;
    if (G->PRESENT_FLAGS != -1)
        Flags = G->PRESENT_FLAGS;
	hr = mOrigSwapChain->Present(SyncInterval, Flags);
    if (hr == DXGI_STATUS_OCCLUDED)
        hr = S_OK;

	// DX11 is finalized, copy frame across to DX9 swapchain.
	CopyToOutput();

    // Now that the bits are copied to the DX9 output backbuffer, we can Present.
    // This is the one the user will see, and it will use 3D Vision to swap eyes
    // for monitor+glasses users.
	DWORD d3d9Flags = 0;
	if (Flags & DXGI_PRESENT_DO_NOT_WAIT)
		d3d9Flags |= D3DPRESENT_DONOTWAIT;

    hr = mDevice9Ex->PresentEx(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
    if (FAILED(hr))
        LogInfo("mDevice9Ex->PresentEx failed: %d\n", hr);

    //get_tls()->upscaling_hooks_armed = true;
	if (!(Flags & DXGI_PRESENT_TEST)) {
		if (profiling)
			Profiling::start(&profiling_state);

		// Update the stereo params texture just after the present so that 
		// shaders get the new values for the current frame:
		if (G->dm_auto_convergence_post_present)
		{
			OMState state = OMState(mHackerContextDM->UAVSlotCount);
		    save_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		    {
			    Autoconvergence();
		    }
		    restore_om_state(mHackerDeviceDM->GetPassThroughOrigContext1(), &state);
		}
		UpdateStereoParams();

		G->bb_is_upscaling_bb = !!G->SCREEN_UPSCALING && G->upscaling_command_list_using_explicit_bb_flip;

		// Run the post present command list now, which can be used to restore
		// state changed in the pre-present command list, or to perform some
		// action at the start of a frame:
		RunCommandList(mHackerDeviceDM, mHackerContextDM, &G->post_present_command_list, NULL, true);
		if (G->auto_detect_depth_buffer)
			mHackerDeviceDM->DepthBufferPostCommandList(depth_buffer_detect_run, depth_buffer_changed);
		if (G->matrix_analyzer)
			mHackerDeviceDM->matrix_buffer_copied_this_frame = false;
		if (profiling)
			Profiling::end(&profiling_state, &Profiling::present_overhead);
	}

	LogDebug("  returns %x\n", hr);
	return hr;
	//return HackerSwapChain::Present(Flags, [this, SyncInterval, Flags]()->HRESULT {
	//	DWORD d3d9Flags = 0;
	//	if (Flags & DXGI_PRESENT_DO_NOT_WAIT)
	//		d3d9Flags |= D3DPRESENT_DONOTWAIT;
	//	HRESULT hr = GetOrigSwapChainD3D9()->Present(nullptr, nullptr, nullptr, nullptr, d3d9Flags);
	//	LogInfo("  returns result = %x\n", hr);
	//	/*D3DDISPLAYMODEEX displaymode;
	//	mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);*/
	//	return hr;
	//});
}

    // Utility routine to setup the D3DPRESENT state in a consistent
    // way.  This routine is a bit tricky, any misplaced settings
    // causes it to fail with Invalid_Parameters.
    // Also worth noting that GetDisplayModeEx fails in unclear
    // circumstances, so it cannot be used to setup D3DDISPLAYMODEEX.
    // After some fairly painstaking debugging with sample app, this
    // is the most correct parameter setup.

void SetupResetState(
    BOOL                   windowed,
    D3DPRESENT_PARAMETERS& windowed_params,
    D3DDISPLAYMODEEX&      fullscreen_params)
{
    windowed_params.Windowed = windowed;

    if (windowed)
    {
        windowed_params.FullScreen_RefreshRateInHz = 0;
        windowed_params.BackBufferFormat           = D3DFMT_UNKNOWN;
    }
    else
    {
        windowed_params.FullScreen_RefreshRateInHz = 120;
    }

    fullscreen_params = {};
    fullscreen_params.Size             = sizeof(D3DDISPLAYMODEEX);
    fullscreen_params.Width            = windowed_params.BackBufferWidth;
    fullscreen_params.Height           = windowed_params.BackBufferHeight;
    fullscreen_params.RefreshRate      = windowed_params.FullScreen_RefreshRateInHz;
    fullscreen_params.Format           = windowed_params.BackBufferFormat;
    fullscreen_params.ScanLineOrdering = D3DSCANLINEORDERING_UNKNOWN;

    LogInfo("  DX9 SetupResetState Windowed:\n");
    LogInfo("    BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, BackBufferCount=%d, MultiSampleType=%d, MultiSampleQuality=%d\n",
            windowed_params.BackBufferWidth, windowed_params.BackBufferHeight, windowed_params.BackBufferFormat, windowed_params.BackBufferCount, windowed_params.MultiSampleType, windowed_params.MultiSampleQuality);
    LogInfo("    SwapEffect=%d, DeviceWindow=%p, Windowed=%d, EnableAutoDepthStencil=%d, AutoDepthStencilFormat=%d, Flags=%d, FullScreen_RefreshRateInHz=%d, PresentationInterval=%d\n",
            windowed_params.SwapEffect, windowed_params.hDeviceWindow, windowed_params.Windowed, windowed_params.EnableAutoDepthStencil, windowed_params.AutoDepthStencilFormat, windowed_params.Flags, windowed_params.FullScreen_RefreshRateInHz, windowed_params.PresentationInterval);
    LogInfo("  DX9 SetupResetState Fullscreen:\n");
    LogInfo("    Width=%d, Height=%d, RefreshRate=%d, Format=%d, ScanLineOrdering=%d\n",
            fullscreen_params.Width, fullscreen_params.Height, fullscreen_params.RefreshRate, fullscreen_params.Format, fullscreen_params.ScanLineOrdering);
}

    // When called by game to fullscreen, we want to ignore that for dx11,
    // but set the dx9 to fullscreen.
    //
    // This crashes at exit in Flame In the Flood, and I think the reason is because we are
    // called here from a different thread than where the mDevice9Ex is created. The
    // documentation says the call will fail in that case, and I get an Invalid_Params
    // result for identical code that works in the test sample.
    // Same happens in ABZU, and presumably all UE4 games.

HRESULT __stdcall HackerSwapChainD3D9::SetFullscreenState(
    BOOL         Fullscreen,
    IDXGIOutput* pTarget)
{
    LogInfo("HackerSwapChainD3D9::SetFullscreenState(%s@%p) called\n", type_name(this), this);
    LogInfo("  Fullscreen: %d, pTarget: %p\n", Fullscreen, pTarget);

    // Lazy Initialization of the DX9 drawing so we can be on the right thread.
    if (mDevice9Ex == nullptr)
        LazyInitializeDX9();

    //EnterCriticalSection(&G->mCriticalSection);

    HRESULT               hr = D3D_OK;
    D3DPRESENT_PARAMETERS windowed_params = {};
    D3DDISPLAYMODEEX      fullscreen_params = {};

    // ------------
    // TODO: Call through to DX11 if we aren't changing it?
	//  Trying to see if setting it windowed always works.
    //  The AC4 does not *require* exclusive, but always asks for it.
    //  It will run and play in a borderless window.
    
	//hr = mOrigSwapChain->SetFullscreenState(false, nullptr);
    hr = HackerSwapChainDirectMode::SetFullscreenState(Fullscreen, pTarget);
    //hr = HackerSwapChainDirectMode::SetFullscreenState(false, nullptr);
    if (FAILED(hr))
    {
        LogInfo("  failed HackerSwapChainDirectMode::SetFullscreenState, hr: %x\n", hr);
        return hr;
    }
    LogInfo("  HackerSwapChainDirectMode::SetFullscreenState set windowed result = %x\n", hr);

    //return hr;

	// ------------
    hr   = mOrigSwapChainD3D9Ex->GetPresentParameters(&windowed_params);
    if (FAILED(hr))
    {
        LogInfo("  failed mOrigSwapChainD3D9Ex->GetPresentParameters, hr: %x\n", hr);
        return hr;
    }

    if (Fullscreen == windowed_params.Windowed)  // If mode is changing
    {
        LogInfo("  changing fullscreen state = %i\n", Fullscreen);
        LogInfo("  current params BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, BackBufferCount=%d, SwapEffect=%d, FullScreen_RefreshRateInHz=%d\n",
                windowed_params.BackBufferWidth, windowed_params.BackBufferHeight, windowed_params.BackBufferFormat, windowed_params.BackBufferCount, windowed_params.SwapEffect, windowed_params.FullScreen_RefreshRateInHz);

        // Unbind all resources we are using, otherwise ResetEx fails.
        ReleaseSharedResources();

        hr = UnBindD3D9();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->UnBindD3D9, hr: %x\n", hr);
            return hr;
        }

    	SetupResetState(!windowed_params.Windowed, windowed_params, fullscreen_params);

        hr = mDevice9Ex->ResetEx(&windowed_params, Fullscreen ? &fullscreen_params : nullptr);
        if (FAILED(hr))
        {
            LogInfo("  failed mDevice9Ex->ResetEx, hr: %x\n", hr);

            // Can be simply occluded
            //hr = mDevice9Ex->CheckDeviceState(mChildWindow);
            if (FAILED(hr))
            {
                LogInfo("  failed mDevice9Ex->CheckDeviceState, hr: %x\n", hr);
                return hr;
            }
        }

        mOrigDesc.Windowed           = !Fullscreen;
        mOrigFullScreenDesc.Windowed = !Fullscreen;

        // ------------
        // Post ResetEx, we want to restore our drawing bindings, and recreate shared surfaces.

        hr = CreateSharedResource();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->CreateSharedResource, hr: %x\n", hr);
            return hr;
        }

        hr = BindD3D9();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->BindD3D9, hr: %x\n", hr);
            return hr;
        }
    }

    LogInfo("  returns result = %x\n", hr);

    //LeaveCriticalSection(&G->mCriticalSection);

    // We might have gotten an error from ResetEx, if this thread is not the one used to create
    // the DX9Ex Device. So switching mode on exit may not work. Regardless, we don't want to
    // return an error to the game.

    return hr;
}

HRESULT __stdcall HackerSwapChainD3D9::GetFullscreenState(BOOL* pFullscreen, IDXGIOutput** ppTarget)
{
    LogInfo("HackerSwapChainD3D9::GetFullscreenState(%s@%p) called\n", type_name(this), this);
    LogInfo("  pFullscreen: %p, ppTarget: %p\n", pFullscreen, ppTarget);

    // Lazy Initialization of the DX9 drawing so we can be on the right thread.
    if (mDevice9Ex == nullptr)
        LazyInitializeDX9();

	HRESULT hr;

    // TODO: Do we need to call through to DX11 side if we don't return it?
    hr = HackerSwapChainDirectMode::GetFullscreenState(pFullscreen, ppTarget);
	//hr = mOrigSwapChain->GetFullscreenState(pFullscreen, ppTarget);
    if (FAILED(hr))
    {
        LogInfo("  failed mOrigSwapChain->GetFullscreenState, hr: %x\n", hr);
        return hr;
    }
    //return hr;

    D3DPRESENT_PARAMETERS params;
    hr = mOrigSwapChainD3D9Ex->GetPresentParameters(&params);
    if (FAILED(hr))
    {
        LogInfo("  failed mOrigSwapChainD3D9Ex->GetPresentParameters, hr: %x\n", hr);
        return hr;
    }

    // Lie about the DX11 side, and return the state of the DX9 window.
    if (pFullscreen)
    {
        if (params.Windowed)
            *pFullscreen = false;
        else
            *pFullscreen = true;
    }

    LogInfo("  returns FullScreen: %d, pFullScreen: %p, *ppTarget = %p\n", !params.Windowed, pFullscreen ? pFullscreen : nullptr, ppTarget ? *ppTarget : nullptr);

    return hr;
}

	// When game calls ResizeBuffers for DX11, we want to allow that to go through to 
	// the dx11 swapchain like usual, so that it can change internal resolutions.
	// We also want to pass this along to the dx9 output swap chain and resize to fit.

HRESULT __stdcall HackerSwapChainD3D9::ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
    HRESULT hr = S_OK;

	LogInfo("HackerSwapChainD3D9::ResizeBuffers(%s@%p) called on thread: %d\n", type_name(this), this, GetThreadId(GetCurrentThread()));
    LogInfo("  BufferCount: %d, Width: %d, Height: %d, NewFormat: %s, SwapChainFlags: %x\n", BufferCount, Width, Height,TexFormatStr(NewFormat), SwapChainFlags);

    // Lazy Initialization of the DX9 drawing so we can be on the right thread.
    if (mDevice9Ex == nullptr)
        LazyInitializeDX9();


    // -----------
    if (heuristic_could_be_possible_resolution(Width, Height))
	{
		//G->GAME_CLIENTRECT_WIDTH = Width;
		//G->GAME_CLIENTRECT_HEIGHT = Height;
		ProcessResolution(Width, Height);
		//InternalDimensionsSet();
	}
	
	if (G->SCREEN_UPSCALING > 0 && G->SCREEN_WIDTH > 0 && G->SCREEN_HEIGHT > 0)
	{
		ReleaseFakeBackBufferResources();
		CreateFakeBackBufferResources(BufferCount, Width, Height);
	}
	else 
	{
        // -----------
        // Resize the buffers for the DX11 side, to match what game is asking for.

		ReleaseFakeBackBufferResources();
		ReleaseRealBackBufferResources();

#if _DEBUG_LAYER
        // Report on any leftovers as ResizeBuffers fails if anything is still bound.
        ID3D11Debug* d3dDebug = nullptr;
        hr = mHackerDevice->QueryInterface(__uuidof(ID3D11Debug), (void**)&d3dDebug);
        //    hr                    = d3dDebug->ReportLiveDeviceObjects(D3D11_RLDO_SUMMARY | D3D11_RLDO_DETAIL);
        d3dDebug->Release();
#endif

        //hr = mOrigSwapChain->ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
        hr = HackerSwapChainDirectMode::ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainDirectMode::ResizeBuffers, hr: %x\n", hr);
            return hr;
        }
        LogInfo("  HackerSwapChainDirectMode::ResizeBuffers result = %x\n", hr);

        // -----------
		// Resize the DX9 swap chain buffers to match request.

		// Unbind all resources we are using, otherwise ResetEx fails.
        ReleaseSharedResources();

        hr = UnBindD3D9();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->UnBindD3D9, hr: %x\n", hr);
            return hr;
        }

		D3DPRESENT_PARAMETERS windowed_params = {};
        D3DDISPLAYMODEEX      fullscreen_params = {};

        hr   = mOrigSwapChainD3D9Ex->GetPresentParameters(&windowed_params);
        if (FAILED(hr))
        {
            LogInfo("  failed GetPresentParameters, hr: %x\n", hr);
            return hr;
        }

		// TODO: Not sure this is right to have DX9 side match the DX11
		// side in BufferCount.  But there is a chance this helps
		// performance so we'll leave this for now.
		if (BufferCount)
    		windowed_params.BackBufferCount = BufferCount;
		windowed_params.BackBufferWidth = Width;
		windowed_params.BackBufferHeight = Height;
		windowed_params.BackBufferFormat = D3D9BackBufferFormat(NewFormat);
		windowed_params.Flags = D3D9PresentFlags(SwapChainFlags);

		SetupResetState(windowed_params.Windowed, windowed_params, fullscreen_params);


		//if (!wind.Windowed)
		//{
		//	LogInfo("  _ResizeBuffers fullscreen \n");

		//	displaymode.Size = sizeof(D3DDISPLAYMODEEX);
		//	displaymode.RefreshRate = 120;
		//	displaymode.ScanLineOrdering = D3DSCANLINEORDERING_PROGRESSIVE;
		//	displaymode.Format = wind.BackBufferFormat;
		//	displaymode.Height = Height;
		//	displaymode.Width = Width;

		//	LogInfo("  new displaymode, Width=%d, Height=%d, Format=%d, RefreshRate=%d\n",
		//		displaymode.Width, displaymode.Height, displaymode.Format, displaymode.RefreshRate);
		//}

	    LogInfo("  new params, Windowed=%i, BackBufferCount=%d, BackBufferWidth=%d, BackBufferHeight=%d, BackBufferFormat=%d, FullScreen_RefreshRateInHz=%d, SwapChainFlags=%d\n",
			windowed_params.Windowed, windowed_params.BackBufferCount, windowed_params.BackBufferWidth, windowed_params.BackBufferHeight, windowed_params.BackBufferFormat, windowed_params.FullScreen_RefreshRateInHz, windowed_params.Flags);

		hr = mDevice9Ex->ResetEx(&windowed_params, windowed_params.Windowed ? nullptr : &fullscreen_params);
        if (FAILED(hr))
        {
            LogInfo("  mDevice9Ex->ResetEx failed = %x\n", hr);

            if (FAILED(hr))
            {
                LogInfo("  failed mDevice9Ex->CheckDeviceState, hr: %x\n", hr);
            }
            return hr;
        }

	    if (BufferCount)
			mOrigDesc.BufferCount = BufferCount;
		UINT _Width = Width;
		UINT _Height = Height;
		if (Width == 0 || Height == 0)
		{
			RECT rect;
			GetClientRect(G->hWnd, &rect);
			if (Width == 0)
				_Width = rect.right - rect.left;
			if (Height == 0)
				_Height = rect.bottom - rect.top;
		}
		mOrigDesc.BufferDesc.Width = _Width;
		mOrigDesc.BufferDesc.Height = _Height;
		mOrigDesc.BufferDesc.Format = NewFormat;
		mOrigDesc.Flags = SwapChainFlags;

		if (BufferCount)
			mOrigDesc1.BufferCount = BufferCount;
		mOrigDesc1.Width = _Width;
		mOrigDesc1.Height = _Height;
		mOrigDesc1.Format = NewFormat;
		mOrigDesc1.Flags = SwapChainFlags;

        // ------------
        // Post ResetEx, we want to restore our drawing bindings, and recreate shared surfaces.

        hr = CreateSharedResource();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->CreateSharedResource, hr: %x\n", hr);
            return hr;
        }

        hr = BindD3D9();
        if (FAILED(hr))
        {
            LogInfo("  failed HackerSwapChainD3D9->BindD3D9, hr: %x\n", hr);
            return hr;
        }
	}

	
    mActualBBWidth  = Width;
    mActualBBHeight = Height;
    LogDebug("  mActualBBWidth: %u, mActualBBHeight: %u \n", mActualBBWidth, mActualBBHeight);

    // ---------
    // Restore the buffers for DX11 side.
    CreateFakeBackBufferResources(BufferCount, Width, Height);
    CreateRealBackBufferResources();

	LogInfo("  returns result = %x\n", hr);
	return hr;
}

    // For ResizeTarget, we also want to pass this through to the dX11 swap chain,
    // because it can make a more accurate match of window size to what the game
    // wants.  We'll also resize the actual output of dx9 swap chain.

HRESULT __stdcall HackerSwapChainD3D9::ResizeTarget(const DXGI_MODE_DESC* pNewTargetParameters)
{
    LogInfo("HackerSwapChainD3D9::ResizeTarget(%s@%p) called\n", type_name(this), this);
    LogInfo("  Width: %d, Height: %d, RefreshRate: %d/%d, ScanLineOrdering: %d, Scaling: %d\n",
            pNewTargetParameters->Width, pNewTargetParameters->Height,
            pNewTargetParameters->RefreshRate.Numerator, pNewTargetParameters->RefreshRate.Denominator,
            pNewTargetParameters->ScanlineOrdering, pNewTargetParameters->Scaling);

    // Lazy Initialization of the DX9 drawing so we can be on the right thread.
    if (mDevice9Ex == nullptr)
        LazyInitializeDX9();

    HRESULT               hr = D3D_OK;

    // -----------
    // Resize DX11 window, even though it's not visible, so that the game has the right size.
    //hr = mOrigSwapChain->ResizeTarget(pNewTargetParameters);
    hr = HackerSwapChainDirectMode::ResizeTarget(pNewTargetParameters);
    if (FAILED(hr))
    {
        LogInfo("  failed HackerSwapChainDirectMode::ResizeTarget, hr: %x\n", hr);
        return hr;
    }
    LogInfo("  HackerSwapChainDirectMode::ResizeTarget result = %x\n", hr);

    //return hr;

    // -----------
    // Resize the DX9 output window to match input.

    // Unbind all resources we are using, otherwise ResetEx fails.
    ReleaseSharedResources();

	hr = UnBindD3D9();
    if (FAILED(hr))
    {
        LogInfo("  failed HackerSwapChainD3D9->UnBindD3D9, hr: %x\n", hr);
        return hr;
    }

    D3DPRESENT_PARAMETERS windowed_params = {};
    D3DDISPLAYMODEEX      fullscreen_params = {};

    hr = mOrigSwapChainD3D9Ex->GetPresentParameters(&windowed_params);
    if (FAILED(hr))
    {
        LogInfo("  failed mOrigSwapChainD3D9Ex->GetPresentParameters, hr: %x\n", hr);
        return hr;
    }

    LogInfo("  current Windowed = %d\n", windowed_params.Windowed);
    LogInfo("  current Width = %d\n", windowed_params.BackBufferWidth);
    LogInfo("  current Height = %d\n", windowed_params.BackBufferHeight);
    LogInfo("  current Refresh rate = %f\n", (float)windowed_params.FullScreen_RefreshRateInHz);

    windowed_params.BackBufferWidth            = pNewTargetParameters->Width;
    windowed_params.BackBufferHeight           = pNewTargetParameters->Height;
    windowed_params.FullScreen_RefreshRateInHz = pNewTargetParameters->RefreshRate.Denominator ? (pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator) : 0;
    windowed_params.BackBufferFormat           = D3D9BackBufferFormat(pNewTargetParameters->Format);

    mDisplayMode = *pNewTargetParameters;
    mOrigDesc.BufferDesc.Scaling = pNewTargetParameters->Scaling;
    mOrigFullScreenDesc.Scaling = pNewTargetParameters->Scaling;
    if (!mOrigDesc.Windowed)
    {
        mOrigDesc.BufferDesc.RefreshRate = pNewTargetParameters->RefreshRate;
        mOrigDesc.BufferDesc.ScanlineOrdering = pNewTargetParameters->ScanlineOrdering;
        mOrigFullScreenDesc.RefreshRate = pNewTargetParameters->RefreshRate;
        mOrigFullScreenDesc.ScanlineOrdering = pNewTargetParameters->ScanlineOrdering;
    }

    SetupResetState(windowed_params.Windowed, windowed_params, fullscreen_params);


    // Finally, ResetEx to match new desired window size.
    hr = mDevice9Ex->ResetEx(&windowed_params, windowed_params.Windowed ? nullptr : &fullscreen_params);
	if (FAILED(hr))
	{
        LogInfo("  failed mDevice9Ex->ResetEx, hr: %x\n", hr);

		//hr = mDevice9Ex->CheckDeviceState(mChildWindow);
        if (FAILED(hr))
        {
            LogInfo("  failed mDevice9Ex->CheckDeviceState, hr: %x\n", hr);
        }

        return hr;
	}

    // ------------
    // Post ResetEx, we want to restore our drawing bindings, and recreate shared surfaces.

    hr = CreateSharedResource();
    if (FAILED(hr))
    {
        LogInfo("  failed HackerSwapChainD3D9->CreateSharedResource, hr: %x\n", hr);
        return hr;
    }

	hr = BindD3D9();
    if (FAILED(hr))
    {
        LogInfo("  failed HackerSwapChainD3D9->BindD3D9, hr: %x\n", hr);
        return hr;
    }

    LogInfo("  returns result = %x\n", hr);
    return hr;

    // original Dave code:
    //HRESULT hr = D3D_OK;
    //D3DPRESENT_PARAMETERS params;
    //mOrigSwapChainD3D9Ex->GetPresentParameters(&params);
    ////if (params.Windowed)
    ////{
    //	/*RECT rect;
    //	GetWindowRect(G->hWnd, &rect);
    //	if (((rect.right - rect.left) != pNewTargetParameters->Width) || ((rect.bottom - rect.top) != pNewTargetParameters->Height))
    //		SetWindowPos(G->hWnd, 0, 0, 0, pNewTargetParameters->Width, pNewTargetParameters->Height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);*/
    //	//if (mDisplayModeDesc.Format != pNewTargetParameters->Format || mDisplayModeDesc.Width != pNewTargetParameters->Width != mDisplayModeDesc.Height != pNewTargetParameters->Height)
    //	//{

    //		/*mDisplayModeDesc.Format = pNewTargetParameters->Format;
    //		mDisplayModeDesc.Width = pNewTargetParameters->Width;
    //		mDisplayModeDesc.Height = pNewTargetParameters->Height;
    //		mDisplayModeDesc.RefreshRate = pNewTargetParameters->RefreshRate*/
    //		D3DDISPLAYMODEEX displaymode;
    //		mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
    //		displaymode.Format = D3D9DisplayModeFormat(pNewTargetParameters->Format);
    //		displaymode.Width = pNewTargetParameters->Width;
    //		displaymode.Height = pNewTargetParameters->Height;
    //		//if (newFormat != displaymode.Format || displaymode.Width)
    //		//{
    //			hr = mDevice9Ex->ResetEx(&params, &displaymode);
    //			if (SUCCEEDED(hr))
    //				BindD3D9();
    //		//}
    //	//}
    ////}else if (mDisplayModeDesc.RefreshRate.Numerator != pNewTargetParameters->RefreshRate.Numerator || mDisplayModeDesc.RefreshRate.Denominator != pNewTargetParameters->RefreshRate.Denominator || mDisplayModeDesc.Format != pNewTargetParameters->Format)
    ////{
    ////	mDisplayModeDesc.Format = pNewTargetParameters->Format;
    ////	mDisplayModeDesc.RefreshRate.Numerator = pNewTargetParameters->RefreshRate.Numerator;
    ////	mDisplayModeDesc.RefreshRate.Denominator = pNewTargetParameters->RefreshRate.Denominator;

    ////	D3DDISPLAYMODEEX displaymode;
    ////	mOrigSwapChainD3D9Ex->GetDisplayModeEx(&displaymode, nullptr);
    ////	D3DFORMAT newFormat = D3D9DisplayModeFormat(pNewTargetParameters->Format);
    ////	if (displaymode.Format != newFormat || displaymode.RefreshRate != (pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator))
    ////	{
    ////		hr = mDevice9Ex->ResetEx(&params, &displaymode);
    ////		if (SUCCEEDED(hr))
    ////			BindD3D9();
    ////	}
    ////	//displaymode.RefreshRate = pNewTargetParameters->RefreshRate.Numerator / pNewTargetParameters->RefreshRate.Denominator;
    ////	//hr = mDevice9Ex->ResetEx(&params, &displaymode);
    ////	//if (SUCCEEDED(hr))
    ////	//{
    ////	//	mOrigDesc.BufferDesc.Format = pNewTargetParameters->Format;
    ////	//	mOrigDesc.BufferDesc.RefreshRate.Numerator = pNewTargetParameters->RefreshRate.Numerator;
    ////	//	mOrigDesc.BufferDesc.RefreshRate.Denominator = pNewTargetParameters->RefreshRate.Denominator;

    ////	//	mOrigDesc1.Format = pNewTargetParameters->Format;

    ////	//	mOrigFullScreenDesc.RefreshRate = pNewTargetParameters->RefreshRate;

    ////	//	BindD3D9();
    ////	//}
    ////}
    //return hr;
}

HRESULT __stdcall HackerSwapChainD3D9::Present1(UINT SyncInterval, UINT PresentFlags, const DXGI_PRESENT_PARAMETERS * pPresentParameters)
{
	LogDebug("HackerSwapChainD3D9::Present1(%s@%p) called with\n", type_name(this), this);
	LogDebug("  SyncInterval = %d\n", SyncInterval);
	LogDebug("  Flags = %d\n", PresentFlags);

    FatalBox(L"HackerSwapChainD3D9::Present1 not yet implemented.");

    return E_FAIL;
}

// -----------------------------------------------------------------------------

    // Create an object for Katanga VR output.  This will use the katangaVR of
    // vr_d3d11.cpp to implement the IPC for the katanga app that is part of
    // HelixVision. There is no general solution for VR outside of SBS, and
    // this will be full-SBS.

HackerSwapChainKatanga::HackerSwapChainKatanga(HackerDeviceDirectMode* pHackerDeviceDM, HackerContextDirectMode* pHackerContextDM, DXGI_SWAP_CHAIN_DESC* pDesc, IDXGISwapChain* pSwapChain)
    : HackerSwapChainDirectMode(pSwapChain, pHackerDeviceDM, pHackerContextDM, pDesc, pDesc->BufferDesc.Width, pDesc->BufferDesc.Height)
{
    mVR = new vr_d3d11(pSwapChain);
}

HRESULT HackerSwapChainKatanga::Present(UINT SyncInterval, UINT Flags)
{
    HRESULT hr = S_OK;

    LogDebug("HackerSwapChainKatanga::Present(%s@%p) called with\n", type_name(this), this);
    LogDebug("  SyncInterval = %d\n", SyncInterval);
    LogDebug("  Flags = %d\n", Flags);

    // The superclass needs to do some work we'd rather not copy, so let it run,
    // and it will also do the actual dx11 Present call, and show the game
    // display in TAB mode in game window. That seems OK, and shows that it is
    // working.
    hr = HackerSwapChainDirectMode::Present(SyncInterval, Flags);
    if (FAILED(hr))
    {
        LogInfo("  HackerSwapChainDirectMode::Present failed: %x\n", hr);
        return hr;
    }

    // DX11 is finalized, copy frame across to VR output surface.  We can't use the
    // backbuffer for this part, because it's already been drawn as TAB.  We use
    // the full width geo-11 buffers.
    mVR->CaptureVRFrame(mHackerDeviceDM->mFakeBackBufferShaderResourceView);

	LogDebug("  returns %x\n", hr);
	return hr;
}

HRESULT HackerSwapChainKatanga::ResizeBuffers(UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
    mVR->DestroySharedTexture();

    return HackerSwapChainDirectMode::ResizeBuffers(BufferCount, Width, Height, NewFormat, SwapChainFlags);
}

HRESULT HackerSwapChainKatanga::ResizeTarget(const DXGI_MODE_DESC* pNewTargetParameters)
{
    return HackerSwapChainDirectMode::ResizeTarget(pNewTargetParameters);
}

