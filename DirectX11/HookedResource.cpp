#include "profiling.h"
//Profiling::State profiling_state;
//static void startProfiling()
//{
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::start(&profiling_state);
//}
//static void stopProfiling()
//{
//	if (Profiling::mode == Profiling::Mode::SUMMARY)
//		Profiling::end(&profiling_state, &Profiling::dm_hooked_query_interface_overhead);
//}

#define CINTERFACE
#define D3D11_NO_HELPERS
#define COBJMACROS
#include <d3d11_1.h>
#undef COBJMACROS
#undef D3D11_NO_HELPERS
#undef CINTERFACE

#include "HookedResource.h"
#include "DLLMainHook.h"

static struct ID3D11ResourceVtbl orig_vtable;

static bool hooks_installed = false;
static HRESULT STDMETHODCALLTYPE QueryInterface(ID3D11Resource *This, REFIID riid, void **ppvObject)
{
	//Profiling::State profiling_state;
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::start(&profiling_state);
	if (ppvObject && IsEqualIID(riid, IID_HackerResource))
	//{
		//stopProfiling();
		//if (Profiling::mode == Profiling::Mode::SUMMARY)
			//Profiling::end(&profiling_state, &Profiling::dm_hooked_query_interface_overhead);
		return E_NOINTERFACE;
	//}
	//stopProfiling();
	//if (Profiling::mode == Profiling::Mode::SUMMARY)
		//Profiling::end(&profiling_state, &Profiling::dm_hooked_query_interface_overhead);
	return orig_vtable.QueryInterface(This, riid, ppvObject);
}

//static ULONG STDMETHODCALLTYPE AddRef(ID3D11Resource *This)
//{
//	ID3D11DeviceContext1 *context = lookup_hooked_context(This);
//
//	HookDebug("HookedContext::AddRef()\n");
//
//	if (context)
//		return ID3D11DeviceContext1_AddRef(context);
//
//	return orig_vtable.AddRef(This);
//}

//static ULONG STDMETHODCALLTYPE Release(ID3D11Resource *This)
//{
//	ULONG ref = orig_vtable.Release(This);
//	if (ref == 0)
//	{
//		cHookMgr.Unhook();
//	}
//
//	return ref;
//}
void hook_resource(ID3D11Resource * pResource)
{
	// Hooks should only be installed once as they will affect all contexts
	if (hooks_installed)
		return;
	SIZE_T hook_id;
	//InitializeCriticalSectionPretty(&context_map_lock);
	hooks_installed = true;

	// Make sure that everything in the orig_vtable is filled in just in
	// case we miss one of the hooks below:
	memcpy(&orig_vtable, pResource->lpVtbl, sizeof(struct ID3D11ResourceVtbl));

	// At the moment we are just throwing away the hook IDs - we should
	// probably hold on to them incase we need to remove the hooks later:
	cHookMgr.Hook(&hook_id, (void**)&orig_vtable.QueryInterface, pResource->lpVtbl->QueryInterface, QueryInterface);
	//cHookMgr.Hook(&hook_id, (void**)&orig_vtable.Release, pResource->lpVtbl->Release, Release);
}
//typedef struct ID3D11ResourceTrampoline {
//	CONST_VTBL struct ID3D11ResourceVtbl *lpVtbl;
//	ID3D11Resource *orig_this;
//} ID3D11ResourceTrampoline;


// IUnknown
HRESULT STDMETHODCALLTYPE TrampolineQueryInterface(ID3D11Resource *This, REFIID riid, void **ppvObject)
{
	return orig_vtable.QueryInterface(This, riid, ppvObject);
}
//static CONST_VTBL struct ID3D11ResourceVtbl trampoline_vtable = {
//	TrampolineQueryInterface,
//	orig_vtable.AddRef,
//	orig_vtable.Release,
//	orig_vtable.GetDevice,
//	orig_vtable.GetPrivateData,
//	orig_vtable.SetPrivateData,
//	orig_vtable.SetPrivateDataInterface,
//	orig_vtable.GetType,
//	orig_vtable.SetEvictionPriority,
//	orig_vtable.GetEvictionPriority
//};
//typedef struct ID3D11ResourceTrampoline {
//	CONST_VTBL struct ID3D11ResourceVtbl *lpVtbl;
//} ID3D11ResourceTrampoline;
//void trampoline_tex2D(ID3D11Resource *pResource)
//{
//	hook_resource(pResource);
//
//	memcpy(pResource->lpVtbl, &TrampolineQueryInterface, sizeof(TrampolineQueryInterface));
//	//ID3D11ResourceTrampoline *trampoline_resource = new ID3D11ResourceTrampoline();
//	//trampoline_resource->lpVtbl = &trampoline_vtable;
//	//pResource->lpVtbl->QueryInterface = TrampolineQueryInterface;
//	//return (ID3D11Texture2D*)trampoline_resource;
//}