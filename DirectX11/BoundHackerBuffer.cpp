#include "BoundHackerBuffer.h"
#include "HackerBuffer.h"
HRESULT __stdcall BoundHackerBuffer::QueryInterface(REFIID riid, void** ppvObject)
{
	return E_NOTIMPL;
}

ULONG __stdcall BoundHackerBuffer::AddRef(void)
{
	if (buffer)
		return buffer->AddRefGeo11();
	return 0;
}

ULONG __stdcall BoundHackerBuffer::Release(void)
{
	if (buffer)
		return (buffer->ReleaseGeo11() + buffer->geo11Ref);
	return 0;
}