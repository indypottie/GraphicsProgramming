//=====================
// Globals
//=====================
float4x4        gWorldViewProj  : WorldViewProjection;
float4x4        gWorldMatrix    : WorldMatrix;
Texture2D       gDiffuseMap     : DiffuseMap;
Texture2D       gNormalMap      : NormalMap;
Texture2D       gSpecularMap    : SpecularMap;
Texture2D       gGlossinessMap  : GlossinessMap;
float3          gCameraPos      : CameraPos;
SamplerState    gSamplerState   : SampleState;
bool            gUseNormalMap   : UseNormalMap;


//=====================
// Constants
//=====================
static const float3 gLightDirection    = { 0.577f, -0.577f, 0.577f };
static const float  PI                 = 3.141592654f;
static const float  gLightIntensity    = 7.f;
static const float  gShininess         = 25.f;
static const float3 gAmbientColor      = { 0.03f, 0.03f, 0.03f };


//=====================
// Rasterizer state
//=====================
RasterizerState gRasterizerState
{
    CullMode = back;
    FrontCounterClockwise = false;
};


//=====================
// Blend state
//=====================
BlendState gBlendState
{
    BlendEnable[0] = false;
};


//=====================
// Depth stencil state
//=====================
DepthStencilState gDepthStencilState
{
    DepthEnable = true;
    DepthWriteMask = all;
    DepthFunc = less;
    StencilEnable = false;
};


//=====================
// Sampler states
//=====================
SamplerState samPoint
{
    Filter = MIN_MAG_MIP_Point;
    AddressU = Wrap;
    AddressV = Wrap;
};

SamplerState samLinear
{
    Filter = MIN_MAG_MIP_Linear;
    AddressU = Wrap;
    AddressV = Wrap;
};

SamplerState samAnisotropic
{
    Filter = ANISOTROPIC;
    MaxAnisotropy = 16;
    AddressU = Wrap;
    AddressV = Wrap;
};

//=====================
// input output structs
//=====================
struct VS_INPUT
{
    float3 Position         : POSITION;
    float2 UV               : TEXCOORD;
    float3 Normal           : NORMAL;
    float3 Tangent          : TANGENT;
};

struct VS_OUTPUT
{
    float4 Position         : SV_POSITION;
    float3 WorldPosition    : WORLD;
    float2 UV               : TEXCOORD;
    float3 Normal           : NORMAL;
    float3 Tangent          : TANGENT;
};


//=====================
// vertex shader
//=====================
VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    
    output.Position      = mul(float4(input.Position, 1.0f),  gWorldViewProj);
    output.WorldPosition = mul(float4(input.Position, 1.0f), gWorldMatrix);
    output.UV            = input.UV;
    output.Normal        = mul(normalize(input.Normal), (float3x3) gWorldMatrix);
    output.Tangent       = mul(normalize(input.Tangent),(float3x3) gWorldMatrix);
    
    return output;
}


//=====================
// shader helper functions
//=====================
float4 Sample(VS_OUTPUT input, Texture2D targetTexture, SamplerState samplerState)
{
    return targetTexture.Sample(samplerState, input.UV);
}

float3 NormalMap(VS_OUTPUT input, SamplerState samplerState)
{
    float3 binormal = cross(input.Normal, input.Tangent);
    float3x3 tangentToWorldMatrix = float3x3(
        input.Tangent,
        binormal,
        input.Normal
    );
	
    float3 normalMapColour = Sample(input, gNormalMap, samplerState).rgb;
    
    float3 sampledNormal = 2.0f * normalMapColour - float3(1.0f, 1.0f, 1.0f);
    
    return normalize(mul(sampledNormal, tangentToWorldMatrix));
}

float4 Lambert(VS_OUTPUT input, float3 normal, SamplerState samplerState)
{
    float4 lambertDiffuse = (gLightIntensity * saturate(Sample(input, gDiffuseMap, samplerState))) / PI;
    float observedArea = max(dot(normal, -gLightDirection), 0.0f);
    return lambertDiffuse * observedArea;
}

float4 Phong(VS_OUTPUT input, float3 normal, SamplerState samplerState)
{
    float glossiness        = saturate(Sample(input, gGlossinessMap, samplerState).r) * gShininess;
    float4 specularColor    = saturate(Sample(input, gSpecularMap, samplerState));
    
    float3 invViewDirection = normalize(gCameraPos - input.WorldPosition.xyz);
    float3 refResult        = reflect(gLightDirection, normal);
    
    float angle             = max(dot(refResult, invViewDirection), 0.0f);
    float powRes            = pow(angle, glossiness);
    
    float specReflection    = specularColor * powRes;
    
    return specReflection;
}


//=====================
// pixel shader main shade function
//=====================
float4 ShadePixel(VS_OUTPUT input, SamplerState samplerState)
{
    float3 normal   = NormalMap(input,         samplerState);
    float4 lambert  = Lambert(  input, normal, samplerState);
    float4 phong    = Phong(    input, normal, samplerState);
    
    return lambert + phong;
}


//=====================
// pixel shader(s)
//=====================
float4 PS_Point(VS_OUTPUT input) : SV_TARGET
{
    return ShadePixel(input, samPoint);
}

float4 PS_Linear(VS_OUTPUT input) : SV_TARGET
{
    return ShadePixel(input, samLinear);
}

float4 PS_Anisotropic(VS_OUTPUT input) : SV_TARGET
{
    return ShadePixel(input, samAnisotropic);
}


//=====================
// techniques
//=====================
technique11 PointTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS_Point()));
    }
}

technique11 LinearTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS_Linear()));
    }
}

technique11 AnisotropicTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(0.0f, 0.0f, 0.0f, 0.0f), 0xFFFFFFFF);
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS_Anisotropic()));
    }
}