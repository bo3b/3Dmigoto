#pragma once
#include "WeaverTypes.h"
#include <string>

namespace Dimenco {

class DIMENCOSR_API Weaver {

public:
    /**
     * @brief Set global shader parameters needed for weaving.
     * @param userPos Centered location between the left-and right eye.
     */
    static void SetGlobalParameters(FLOAT3 userPos);

    /**
     * @brief Set global shader parameters needed for weaving, using a different .ini file.
     * @param configPath Custom path for loading shader parameters.
     * @param userPos Centered location between the left-and right eye.
     */
    static void SetGlobalParameters(const char* configPath, FLOAT3 userPos);

    /**
     * @brief Fill the vertex attributes needed for weaving.
     * @param[in] TextureRes Size of the back buffer.
     * @param[in] Position Vertex position.
     * @param[out] phases
     * @param[out] dxy
     * @param[out] ScreenPos
     * @param[out] WeaverVars
     */
    static void FillAttributes(const FLOAT2& TextureRes, const FLOAT4& Position, FLOAT4& phases, FLOAT4& dxy, FLOAT2& ScreenPos, FLOAT2& WeaverVars);

    /**
     * @brief Load a weaver texture.
     * @param[in] type Weaver texture type.
     * @param[out] out_pTexture Pointer to a texture.
     * @param[out] out_width Width in pixels.
     * @param[out] out_height Height in pixels.
     * @param[out] out_channels Amount of channels.
     * @param[out] out_bitsPerPixel Bits per pixel.
     * @return Error code
     */
    static WeaverErrorCode LoadTexture(WeaverTextureType type, unsigned char** out_pTexture, int* out_width, int* out_height, int* out_channels, int* out_bitsPerPixel);

    /**
     * @brief Unloads a texture.
     * @param in_pTexture Pointer to a texture.
     */
    static void UnLoadCorrectionTexture(unsigned char** in_pTexture);

    static float GetPattern();
    static float GetXTalkFactor();
    static float GetFilterWidth();
    static float GetFilterSlope();

private:
    static void _SetGlobalParameters(FLOAT3 userPos);
};

}
