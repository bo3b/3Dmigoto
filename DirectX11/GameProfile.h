#pragma once
#include "GameProfile_generated.h"
#include "GameProfileLocalSC_generated.h"
#include "GameProfileLocalSF_generated.h"
#include "GameProfileLocalUC_generated.h"
#include <Windows.h>
#include <unordered_map>
#include <atomic>

struct NewShaderFix
{
	std::vector<uint8_t> bin;
};
struct NewShaderCache
{
	std::vector<uint8_t> bin;
	std::vector<uint8_t> dat;
};
struct Geo11GPShaderFixes
{
	const flatbuffers::Vector<flatbuffers::Offset<Geo11::ShaderFix>>* GPShaderFixes;
	const flatbuffers::Vector<flatbuffers::Offset<Geo11::ShaderFix>>* GPShaderFixesDM;
	const flatbuffers::Vector<flatbuffers::Offset<Geo11Local::ShaderFix>>* GPShaderFixesDMLocal;
	CRITICAL_SECTION GPShaderFixesDMNewCS;
	std::unordered_map<UINT64, NewShaderFix>* GPShaderFixesDMNew;
	Geo11GPShaderFixes()
		: GPShaderFixes(nullptr)
		, GPShaderFixesDM(nullptr)
		, GPShaderFixesDMLocal(nullptr)
		, GPShaderFixesDMNew(nullptr)
	{
		InitializeCriticalSection(&GPShaderFixesDMNewCS);
	}

	~Geo11GPShaderFixes()
	{
		DeleteCriticalSection(&GPShaderFixesDMNewCS);
	}
};
struct Geo11GPShaderCaches
{
	const flatbuffers::Vector<flatbuffers::Offset<Geo11::ShaderCache>>* GPShaderCacheDM;
	const flatbuffers::Vector<flatbuffers::Offset<Geo11Local::ShaderCache>>* GPShaderCacheDMLocal;
	CRITICAL_SECTION GPShaderCacheDMNewCS;
	std::unordered_map<UINT64, NewShaderCache>* GPShaderCacheDMNew;
	Geo11GPShaderCaches()
		:
		GPShaderCacheDM(nullptr)
		, GPShaderCacheDMLocal(nullptr)
		, GPShaderCacheDMNew(nullptr)
	{
		InitializeCriticalSection(&GPShaderCacheDMNewCS);
	}

	~Geo11GPShaderCaches()
	{
		DeleteCriticalSection(&GPShaderCacheDMNewCS);
	}
};
struct Geo11GameProfile
{
private:
	std::unordered_map<std::string, std::vector<uint8_t>> _GPShaderFixesDMDirNew;

	std::unordered_map<UINT64, NewShaderFix> _GPVSShaderFixesDMNew;
	std::unordered_map<UINT64, NewShaderFix> _GPPSShaderFixesDMNew;
	std::unordered_map<UINT64, NewShaderFix> _GPDSShaderFixesDMNew;
	std::unordered_map<UINT64, NewShaderFix> _GPHSShaderFixesDMNew;
	std::unordered_map<UINT64, NewShaderFix> _GPGSShaderFixesDMNew;
	std::unordered_map<UINT64, NewShaderFix> _GPCSShaderFixesDMNew;

	std::unordered_map<UINT64, NewShaderCache> _GPVSShaderCacheDMNew;
	std::unordered_map<UINT64, NewShaderCache> _GPPSShaderCacheDMNew;
	std::unordered_map<UINT64, NewShaderCache> _GPDSShaderCacheDMNew;
	std::unordered_map<UINT64, NewShaderCache> _GPHSShaderCacheDMNew;
	std::unordered_map<UINT64, NewShaderCache> _GPGSShaderCacheDMNew;
	std::unordered_map<UINT64, NewShaderCache> _GPCSShaderCacheDMNew;

public:
	flatbuffers::FlatBufferBuilder builder;
	flatbuffers::FlatBufferBuilder builderLocalSF;
	flatbuffers::FlatBufferBuilder builderLocalSC;
	flatbuffers::FlatBufferBuilder builderLocalUC;

	std::unordered_map<std::string, std::vector<uint8_t>> GPDecryptedFiles;
	std::vector<uint8_t> GPDecryptedD3DXini;
	std::vector<uint8_t> GPDecryptedD3DXDMini;

	std::atomic<bool> GPShaderCacheDMDirty;
	std::atomic<bool> GPShaderFixesDMDirty;

	const Geo11::ShaderFixes* GPShaderFixes;
	const Geo11::ShaderFixes* GPShaderFixesDM;
	const Geo11::ShaderCaches* GPShaderCacheDM;

	CRITICAL_SECTION GPShaderFixesDMDirNewCS;
	std::unordered_map<std::string, std::vector<uint8_t>>* GPShaderFixesDMDirNew;

	std::string GPUserConfigNew;
	std::atomic<bool> GPUserConfigDirty;

	void InitGP(const Geo11::GameProfile* gp, const Geo11Local::ShaderFixes* gpsf, const Geo11Local::ShaderCaches* gpsc, const Geo11Local::UserConfig* gpuc)
	{
		GP = gp;
		GPLocalSF = gpsf;
		GPLocalSC = gpsc;
		GPLocalUC = gpuc;

		GPShaderFixes = GP->shaderFixes();
		GPShaderFixesDM = GP->shaderFixesDM();
		GPShaderCacheDM = GP->shaderCacheDM();

		GPVSShaderFixes.GPShaderFixes = GPShaderFixes->vs_shaders();
		GPVSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->vs_shaders();
		GPVSShaderFixes.GPShaderFixesDMNew = &_GPVSShaderFixesDMNew;

		GPPSShaderFixes.GPShaderFixes = GPShaderFixes->ps_shaders();
		GPPSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->ps_shaders();
		GPPSShaderFixes.GPShaderFixesDMNew = &_GPPSShaderFixesDMNew;

		GPDSShaderFixes.GPShaderFixes = GPShaderFixes->ds_shaders();
		GPDSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->ds_shaders();
		GPDSShaderFixes.GPShaderFixesDMNew = &_GPDSShaderFixesDMNew;

		GPHSShaderFixes.GPShaderFixes = GPShaderFixes->hs_shaders();
		GPHSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->hs_shaders();
		GPHSShaderFixes.GPShaderFixesDMNew = &_GPHSShaderFixesDMNew;

		GPGSShaderFixes.GPShaderFixes = GPShaderFixes->gs_shaders();
		GPGSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->gs_shaders();
		GPGSShaderFixes.GPShaderFixesDMNew = &_GPGSShaderFixesDMNew;

		GPCSShaderFixes.GPShaderFixes = GPShaderFixes->cs_shaders();
		GPCSShaderFixes.GPShaderFixesDM = GPShaderFixesDM->cs_shaders();
		GPCSShaderFixes.GPShaderFixesDMNew = &_GPCSShaderFixesDMNew;

		if (GPLocalSF) {
			GPVSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->vs_shaders();
			GPPSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->ps_shaders();
			GPDSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->ds_shaders();
			GPHSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->hs_shaders();
			GPGSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->gs_shaders();
			GPCSShaderFixes.GPShaderFixesDMLocal = GPLocalSF->cs_shaders();
		}

		GPVSShaderCache.GPShaderCacheDM = GPShaderCacheDM->vs_shaders();
		GPVSShaderCache.GPShaderCacheDMNew = &_GPVSShaderCacheDMNew;

		GPPSShaderCache.GPShaderCacheDM = GPShaderCacheDM->ps_shaders();
		GPPSShaderCache.GPShaderCacheDMNew = &_GPPSShaderCacheDMNew;

		GPDSShaderCache.GPShaderCacheDM = GPShaderCacheDM->ds_shaders();
		GPDSShaderCache.GPShaderCacheDMNew = &_GPDSShaderCacheDMNew;

		GPHSShaderCache.GPShaderCacheDM = GPShaderCacheDM->hs_shaders();
		GPHSShaderCache.GPShaderCacheDMNew = &_GPHSShaderCacheDMNew;

		GPGSShaderCache.GPShaderCacheDM = GPShaderCacheDM->gs_shaders();
		GPGSShaderCache.GPShaderCacheDMNew = &_GPGSShaderCacheDMNew;

		GPCSShaderCache.GPShaderCacheDM = GPShaderCacheDM->cs_shaders();
		GPCSShaderCache.GPShaderCacheDMNew = &_GPCSShaderCacheDMNew;

		if (GPLocalSC) {
			GPVSShaderCache.GPShaderCacheDMLocal = GPLocalSC->vs_shaders();
			GPPSShaderCache.GPShaderCacheDMLocal = GPLocalSC->ps_shaders();
			GPDSShaderCache.GPShaderCacheDMLocal = GPLocalSC->ds_shaders();
			GPHSShaderCache.GPShaderCacheDMLocal = GPLocalSC->hs_shaders();
			GPGSShaderCache.GPShaderCacheDMLocal = GPLocalSC->gs_shaders();
			GPCSShaderCache.GPShaderCacheDMLocal = GPLocalSC->cs_shaders();
		}

		GPShaderFixesDMDirNew = &_GPShaderFixesDMDirNew;
	};

	Geo11GPShaderFixes GPVSShaderFixes;
	Geo11GPShaderFixes GPPSShaderFixes;
	Geo11GPShaderFixes GPDSShaderFixes;
	Geo11GPShaderFixes GPHSShaderFixes;
	Geo11GPShaderFixes GPGSShaderFixes;
	Geo11GPShaderFixes GPCSShaderFixes;

	Geo11GPShaderCaches GPVSShaderCache;
	Geo11GPShaderCaches GPPSShaderCache;
	Geo11GPShaderCaches GPDSShaderCache;
	Geo11GPShaderCaches GPHSShaderCache;
	Geo11GPShaderCaches GPGSShaderCache;
	Geo11GPShaderCaches GPCSShaderCache;

	const Geo11::GameProfile* GP;
	const Geo11Local::ShaderFixes* GPLocalSF;
	const Geo11Local::ShaderCaches* GPLocalSC;
	const Geo11Local::UserConfig* GPLocalUC;

	Geo11GameProfile() :
		builder(1024)
		, builderLocalSF(1024)
		, builderLocalSC(1024)
		, builderLocalUC(1024)
		, GPShaderFixes(nullptr)
		, GPShaderFixesDM(nullptr)
		, GPShaderCacheDM(nullptr)
		, GPShaderFixesDMDirNew(nullptr)
		, GP(nullptr)
		, GPShaderCacheDMDirty(false)
		, GPShaderFixesDMDirty(false)
		, GPUserConfigDirty(false)
		, GPUserConfigNew("")
	{
		InitializeCriticalSection(&GPShaderFixesDMDirNewCS);
	};
	~Geo11GameProfile()
	{
		DeleteCriticalSection(&GPShaderFixesDMDirNewCS);
	};
};