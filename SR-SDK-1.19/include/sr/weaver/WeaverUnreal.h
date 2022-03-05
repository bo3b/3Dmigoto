#pragma once
#ifndef DimencoSR_EXPORT

#include "Weaver.h"

// Unreal Engine includes, requiring the following public modules:
// - Core
// - RenderCore
#include "Containers/ResourceArray.h"
#include "PixelShaderUtils.h"

namespace Dimenco {

DECLARE_LOG_CATEGORY_EXTERN(DimencoWeaverLog, Log, All);
DEFINE_LOG_CATEGORY(DimencoWeaverLog);


/**
 * Interface for managing resource data.
 * Used by RHICreateTexture2D() to initialize and cleanup a texture resource.
 */
class FWeavingTexture : public FResourceBulkDataInterface {
public:
    FWeavingTexture(unsigned char** InData, uint32_t InDataSize)
        : Data(InData)
          , DataSize(InDataSize) { }

    virtual const void* GetResourceBulkData() const override {
        return *Data;
    }

    virtual uint32 GetResourceBulkDataSize() const override {
        return DataSize;
    }

    virtual void Discard() override {
        Weaver::UnLoadCorrectionTexture(Data);
    }

private:
    unsigned char** Data;
    uint32_t DataSize;
};

FLOAT4 MakeFloat4(const FVector4& v) { return FLOAT4(v.X, v.Y, v.Z, v.W); }
FLOAT3 MakeFloat3(const FVector& v) { return FLOAT3(v.X, v.Y, v.Z); }
FLOAT2 MakeFloat2(const FVector2D& v) { return FLOAT2(v.X, v.Y); }
FLOAT2 MakeFloat2(const FIntPoint& v) { return FLOAT2(v.X, v.Y); }

FVector4 Convert(const FLOAT4& v) { return FVector4(v.x, v.y, v.z, v.w); }
FVector Convert(const FLOAT3& v) { return FVector(v.x, v.y, v.z); }
FVector2D Convert(const FLOAT2& v) { return FVector2D(v.x, v.y); }

class WeaverUnreal {
public:
    /**
     * @brief Set global shader parameters needed for weaving.
     * @param InEyeCenterLocation Center location between the left-and right eye.
     */
    static void SetGlobalParameters(const FVector& InEyeCenterLocation);
    /**
     * @brief Set global shader parameters needed for weaving, using a different .ini file.
     * @param ConfigPath Path to a folder, containing a config file.
     * @param InEyeCenterLocation Center location between the left-and right eye.
     */
    static void SetGlobalParameters(const char* ConfigPath, const FVector& InEyeCenterLocation);

    /**
     * @brief Fill the vertex attributes needed for weaving.
     * @param[in] InBackBufferSize Size of the back buffer.
     * @param[in] InPosition Vertex position.
     * @param[out] OutPhases
     * @param[out] OutDxy
     * @param[out] OutScreenPos
     * @param[out] OutWeaverVars
     */
    static void FillAttributes(const FIntPoint& InBackBufferSize, const FVector4& InPosition, FVector4& OutPhases, FVector4& OutDxy, FVector2D& OutScreenPos, FVector2D& OutWeaverVars);

    /**
     * @brief Create a 2D weaver texture resource, compatible with RHI.
     * @param[in] Type The weaver texture type.
     * @return RHI compatible 2D Texture.
     */
    static FTexture2DRHIRef CreateTextureResource(WeaverTextureType Type);
};

inline void WeaverUnreal::SetGlobalParameters(const FVector& InEyeCenterLocation) {
    Weaver::SetGlobalParameters(MakeFloat3(InEyeCenterLocation));
}

inline void WeaverUnreal::SetGlobalParameters(const char* ConfigPath, const FVector& InEyeCenterLocation) {
    Weaver::SetGlobalParameters(ConfigPath, MakeFloat3(InEyeCenterLocation));
}

inline void WeaverUnreal::FillAttributes(const FIntPoint& InBackBufferSize, const FVector4& InPosition, FVector4& OutPhases, FVector4& OutDxy, FVector2D& OutScreenPos, FVector2D& OutWeaverVars) {
    FLOAT2 lTextureRes(MakeFloat2(InBackBufferSize));
    FLOAT4 lPosition(MakeFloat4(InPosition));
    FLOAT4 lphases(MakeFloat4(OutPhases));
    FLOAT4 ldxy(MakeFloat4(OutDxy));
    FLOAT2 lScreenPos(MakeFloat2(OutScreenPos));
    FLOAT2 lWeaverVars(MakeFloat2(OutWeaverVars));

    Weaver::FillAttributes(lTextureRes, lPosition, lphases, ldxy, lScreenPos, lWeaverVars);

    OutPhases = Convert(lphases);
    OutDxy = Convert(ldxy);
    OutScreenPos = Convert(lScreenPos);
    OutWeaverVars = Convert(lWeaverVars);
}

inline FTexture2DRHIRef WeaverUnreal::CreateTextureResource(WeaverTextureType Type) {
    unsigned char* pTexture = nullptr;
    int Width, Height, Channels, BitsPerPixel;

    auto result = Weaver::LoadTexture(Type, &pTexture, &Width, &Height, &Channels, &BitsPerPixel);
    if (result != WeaverSuccess) {
        UE_LOG(DimencoWeaverLog, Error, TEXT("Failed to load weaver texture type: %i, ErrorCode: %i"), Type, result);
        return nullptr;
    }

    EPixelFormat PixelFormat = PF_Unknown;
    if (Channels == 1 && BitsPerPixel == 8) {
        PixelFormat = PF_G8;
    } else if (Channels == 1 && BitsPerPixel == 16) {
        PixelFormat = PF_G16;
    }

    if(PixelFormat == PF_Unknown) {
        UE_LOG(DimencoWeaverLog, Error, TEXT("WeaverUnreal::CreateTextureResource() - Trying to load an unknown pixel format for type: %i"), Type);
        return nullptr;
    }

    const auto& DataSize = CalculateImageBytes(Width, Height, 1, PixelFormat);
    FWeavingTexture BulkDataInterface(&pTexture, DataSize);
    FRHIResourceCreateInfo CreateInfo(&BulkDataInterface);
    return RHICreateTexture2D(Width, Height, PixelFormat, 1, 1, TexCreate_ShaderResource, CreateInfo);
}

}

#endif
