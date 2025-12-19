




// Constant Buffer Variables (Uniform in OpenGL), b0~b7 ? slot 0
// The order of the members of this structure must be same in the host DX code (struct CB_InLoop in DX_SL.cpp)
cbuffer cb : register( b0 )
{	
	matrix MVP;
	
	matrix worldMat;
	
	// Light & Camera world positions
	float3 LightPos_World;
	int _pad0;
	
	float3 CameraPos_World;
	int _pad1;
	
	// inverse transpose of L matrix
	matrix litMat;
	
	int is_Tex_Global;
	int is_Light;
	int _pad2[2];
};


//--------------------------------------------------------------------------------------
// In and Out Structures are shared for all different shaders...
//--------------------------------------------------------------------------------------
struct VS_INPUT
{
    float3 pos_Model 	: POSITION;
	float3 norm_Model 	: NORMAL;
	float3 norm_Flat	: NORMAL1;
    float2 texCoord 	: TEXCOORD;	
	float4 vertexCol	: COLOR;
};

struct PS_INPUT
{
    float4 pos_Clip : SV_POSITION;
    float2 UV 		: TEXCOORD;
	
	float3 pos_World 		: POSITION1;
	float3 normVec_World 	: NORMAL;
	
	nointerpolation float3 normFlat_World : NORMAL1;
	
	float4 fragCol			: COLOR;	// Rasterized fragment color
};


#define EPS 1e-7f
float3 safe_normalize(float3 v)
{
	float len2 = dot(v, v);
	return (len2 > EPS) ? v * rsqrt(len2) : float3(0.0f, 0.0f, 0.0f);
}


//------------------------------------------------
// Vertex Shader DX entry (for all shaders)
//------------------------------------------------
PS_INPUT VS_All_Main( VS_INPUT vs )
{
	PS_INPUT ps = (PS_INPUT)0;
		
	float4 mPos = float4( vs.pos_Model , 1.0f );
	ps.pos_Clip = mul( MVP, mPos ); // Position in Clip-Space
		
	if (is_Light > 0)
	{
		ps.UV = vs.texCoord;
	
		ps.pos_World = mul(worldMat, mPos).xyz;
		
		
		ps.normVec_World  = safe_normalize(mul(litMat, float4(vs.norm_Model, 0.0f)).xyz);
		ps.normFlat_World = safe_normalize(mul(litMat, float4(vs.norm_Flat,  0.0f)).xyz);
	}
	
	// frag color
	ps.fragCol = vs.vertexCol;
    
	return ps;
}




//-----------------------------------------------------
// Pixel shader DX Entry
//-----------------------------------------------------
Texture2D txDiffuse : register(t0);
SamplerState samLinear : register(s0);

float4 TexPhong(float3 norm_world, float3 view_world, float3 light_world, float3 Mat_Diffuse_Col);
float4 CookTorrance_BRDF(float3 norm_world, float3 view_world, float3 light_world, float3 albedo);
float4 FlatShading(float3 norm_world, float3 view_world, float3 light_world, float3 Mat_Diffuse_Col);


float4 PS_All_Main(PS_INPUT ps) : SV_Target
{
    // 1) Albedo 결정: 텍스처가 있으면 텍스처, 아니면 fragCol 사용	
	float3 albedo = (is_Tex_Global > 0) ? txDiffuse.Sample(samLinear, ps.UV).rgb : ps.fragCol.rgb;
		
	float3 viewVec_World  = float3(0.0f, 0.0f, 0.0f);
	float3 lightVec_World = float3(0.0f, 0.0f, 0.0f);
	
	// 2) 보간된 world position으로부터 각 fragment마다 view / light vector 계산
	if( is_Light > 0 )
	{
		viewVec_World  = CameraPos_World - ps.pos_World;
		lightVec_World = LightPos_World  - ps.pos_World;
	}
	
	switch ( is_Light )
	{
		case 0:		return ps.fragCol;
		
		case 1:		return TexPhong(ps.normVec_World, viewVec_World, lightVec_World, albedo);
		case 2:		return CookTorrance_BRDF(ps.normVec_World, viewVec_World, lightVec_World, albedo);
		case 3:		return FlatShading(ps.normFlat_World, viewVec_World, lightVec_World, albedo);
		
		default:
			return float4(albedo, 1.0);
	}
	
}






//--------------------------------------------------------------------------------------
// Pixel Shader (Flat)
//--------------------------------------------------------------------------------------

float4 FlatShading(float3 norm_world, float3 view_world, float3 light_world, float3 albedo)
{	
	float3 N = safe_normalize(norm_world);
	float3 L = safe_normalize(light_world);
	float3 V = safe_normalize(view_world);
	float3 H = safe_normalize(L + V);

    // Lambert diffuse + 간단한 specular
	float diff = saturate(dot(N, L));
	
	//	float3 finalColor = albedo * diff;		// plain flat shade
	
	float spec = pow(saturate(dot(N, H)), 32.0f);
	float3 finalColor = albedo * (0.1 + 0.9 * diff) + spec.xxx; // Blinn-Phong specular 모델 테스트


	return float4(finalColor, 1.0f);
	
}




//--------------------------------------------------------------------------------------
// Pixel Shader (TexPhong)
//--------------------------------------------------------------------------------------

static const float AMBIENT_MUL = 0.04f;
static const float SPECULAR_MUL = 0.3f;
static const float SHINENESS = 25.0f;

static const float LIGHT_POW_PHONG = 150.0f;
static const float3 LIGHT_COL_PHONG = float3(1.0f, 1.0f, 1.0f);

float4 TexPhong(float3 norm_world, float3 view_world, float3 light_world, float3 Mat_Diffuse_Col)
{	
	
	float dist2 = max( dot(light_world, light_world), EPS );
	float3 LightIntensity = LIGHT_COL_PHONG * ( LIGHT_POW_PHONG / dist2 );
			
	float3 MaterialAmbientColor = Mat_Diffuse_Col * AMBIENT_MUL;
	float3 MaterialSpecularColor = float3(1.0f, 1.0f, 1.0f) * SPECULAR_MUL;		
	
	// Diffuse angle
	float3 n = safe_normalize(norm_world);
	float3 l = safe_normalize(light_world);
	float cosTheta = saturate( dot(n,l) );
	
	// Specular angle
	float3 E = safe_normalize(view_world);
	float3 R = reflect(-l, n);
	float cosAlpha = saturate( dot(E,R) );
   	
	
	float3 finalCol =	MaterialAmbientColor +
							Mat_Diffuse_Col * LightIntensity * cosTheta +
								MaterialSpecularColor * LightIntensity * pow(cosAlpha, SHINENESS);	
	
	return float4(finalCol, 1.0f);	
}





//-----------------------------------------------------
// Cook–Torrance BRDF (GGX/Schlick/Smith)
//-----------------------------------------------------


float3 Fresnel_Schlick(float cosTheta, float3 F0)
{
	return F0 + (1.0f - F0) * pow(1.0f - cosTheta, 5.0f);
}

#define PI  3.14159265359f

float D_GGX(float NdotH, float alpha) // alpha = roughness^2
{
	float a2 = alpha * alpha;
	float d = (NdotH * NdotH) * (a2 - 1.0f) + 1.0f;
	return a2 / max(PI*d*d, EPS);
}

float G_SchlickGGX(float NdotX, float k)
{
	return NdotX / (NdotX * (1.0f - k) + k);
}

float G_Smith(float NdotV, float NdotL, float roughness)
{
	float r = saturate(roughness);
	float k = (r + 1.0f);
	k = (k * k) * 0.125f; // direct lighting variant
	return G_SchlickGGX(NdotV, k) * G_SchlickGGX(NdotL, k);
}


// 3) PBR 파라미터
static const float METALLIC	 = 0.0f;	// 기본 0.0 비금속, 금속이면 1.0
static const float ROUGHNESS = 0.3f;	// 기본 0.5 권장
static const float AO		 = 1.0f;	// AO 맵 없으면 1.0
	
static const float LIGHT_POW = 300.0f;
static const float3 LIGHT_COL = float3(1.0f, 1.0f, 1.0f);

float4 CookTorrance_BRDF( float3 norm_world, float3 view_world, float3 light_world, float3 albedo )							
{
	float3 F0 = lerp(float3(0.04f, 0.04f, 0.04f), albedo, METALLIC);
		
	float3 N = safe_normalize(norm_world);
	float3 V = safe_normalize(view_world);
	float3 L = safe_normalize(light_world);
	float3 H = safe_normalize(V + L);
	
	
	float NdotL = saturate(dot(N, L));
	float NdotV = saturate(dot(N, V));
	if (NdotL <= 0.0f || NdotV <= 0.0f)
		return float4(0.0f, 0.0f, 0.0f, 1.0f);
	
	float G = G_Smith(NdotV, NdotL, ROUGHNESS);
		
	
	float VpL = dot(V + L, V + L);	// length^2
	bool hOk = (VpL > EPS);
	float NdotH = hOk ? saturate(dot(N, H)) : 0.0f;
	float HdotV = hOk ? saturate(dot(H, V)) : 0.0f;

	
	float alpha = max(ROUGHNESS * ROUGHNESS, EPS);
	float D = D_GGX(NdotH, alpha);
	float3 F = Fresnel_Schlick(HdotV, F0);
	
		
	
	float3 numerator = F * D * G;
	float denom = max(4.0f * NdotV * NdotL, EPS);
	float3 specular = numerator / denom;

	float3 kS = F;
	float3 kD = (1.0f - kS) * (1.0f - METALLIC);	// 1.0f-kS : becomes float3
	    
	
	float dist2 = dot(light_world, light_world);
	float3 radiance = LIGHT_COL * ( LIGHT_POW / max(dist2, EPS) );
	

	float3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;

    // simple ambient (IBL 없을 때 최소치)
	float3 ambient = albedo * 0.03f * AO;

	return float4(ambient + Lo, 1.0f);
	
}




