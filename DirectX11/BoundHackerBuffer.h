#pragma once
#include <atlbase.h> 
class HackerBuffer;
struct BoundHackerBuffer : public IUnknown
{
private:
	HackerBuffer* buffer;
public:

	HRESULT STDMETHODCALLTYPE QueryInterface(
		/* [in] */ REFIID riid,
		/* [iid_is][out] */ _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject);

	ULONG STDMETHODCALLTYPE AddRef(void);

	ULONG STDMETHODCALLTYPE Release(void);

	BoundHackerBuffer(HackerBuffer* buffer) : buffer(buffer) {};
	HackerBuffer* getBuffer() { return buffer; }
	void setBuffer(HackerBuffer* _buffer) { buffer = _buffer; };
};