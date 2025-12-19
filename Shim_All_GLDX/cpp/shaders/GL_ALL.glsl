

//#version 450 core


// Uniform Buffer Object
// Constant Buffer in DX (cbuffer cb)
layout(std140, binding = 0) uniform UBO_InLoop
{
    mat4 MVP;

    mat4 worldMat;

	// Light & Camera world positions
    vec3 LightPos_World;
    int _pad0;

    vec3 CameraPos_World;
    int _pad1;

	// inverse transpose of L matrix
    mat4 litMat;

    int  is_Tex_Global;
    int  is_Light;
    int _pad2[2];
};


//-----------------------------------------------
// 공통 함수들
//-----------------------------------------------
#define EPS 1E-7f
vec3 safe_normalize(vec3 v)
{
	float len2 = dot(v, v);
    return (len2 > EPS) ? v * inversesqrt(len2) : vec3(0.0f);
}


//------------------------------------------------------------------------------------------
//                 VERTEX SHADER
//------------------------------------------------------------------------------------------
#ifdef VERTEX_SHADER

// DX의 VS_INPUT 대응 (변수명 동일 유지)
layout(location = 0) in vec3 pos_Model;
layout(location = 1) in vec3 norm_Model;
layout(location = 2) in vec3 norm_Flat;
layout(location = 3) in vec2 texCoord;
layout(location = 4) in vec4 vertexCol;

// VS → FS varyings (변수명 DX와 동일)
out vec2 UV;
out vec3 pos_World;
out vec3 normVec_World;
flat out vec3 normFlat_World;    // HLSL nointerpolation
out vec4 fragCol;


//---------------------------------------
// Vertex Shader GL entry (for all shaders)
//---------------------------------------
void main()
{

    vec4 mPos = vec4(pos_Model, 1.0f);
    gl_Position = MVP * mPos;

	if (is_Light > 0)
	{
		UV = texCoord;
				
		pos_World = (worldMat * mPos).xyz;
				
		mat3 Nmat = mat3(litMat);
		normVec_World  = safe_normalize(Nmat * norm_Model);
		normFlat_World = safe_normalize(Nmat * norm_Flat);
	}
    
	// frag color
    fragCol = vertexCol;
}

#endif // VERTEX_SHADER





//------------------------------------------------------------------------------------------
//                 FRAGMENT SHADER
//------------------------------------------------------------------------------------------
#ifdef FRAGMENT_SHADER

in vec2 UV;
in vec3 pos_World;
in vec3 normVec_World;
flat in vec3 normFlat_World;
in vec4 fragCol;

out vec4 outCol;



//-----------------------------------------------------
// Fragment shader Entry main()
//-----------------------------------------------------

uniform sampler2D TextureMap;

vec4 TexPhong(vec3 norm_world, vec3 view_world, vec3 light_world, vec3 albedo);
vec4 FlatShading(vec3 norm_world, vec3 view_world, vec3 light_world, vec3 albedo);
vec4 CookTorrance_BRDF(vec3 norm_world, vec3 view_world, vec3 light_world, vec3 albedo);


void main()
{
    // 1) Albedo 결정: 텍스처가 있으면 텍스처, 아니면 fragCol 사용
    vec3 albedo = (is_Tex_Global > 0) ? texture(TextureMap, UV).rgb : fragCol.rgb;
		    
    vec3 viewVec_World  = vec3(0.0f);
	vec3 lightVec_World = vec3(0.0f);

	// fragment 위치에서 직접 view/light 계산
	if( is_Light > 0 )
	{
		viewVec_World  = CameraPos_World - pos_World;
		lightVec_World = LightPos_World  - pos_World;
	}

    switch( is_Light )
    {	
		case 0:		outCol = fragCol;	break;

        case 1:		outCol = TexPhong(normVec_World, viewVec_World, lightVec_World, albedo);			break;
        case 2:		outCol = CookTorrance_BRDF(normVec_World, viewVec_World, lightVec_World, albedo);	break;
        case 3:		outCol = FlatShading(normFlat_World, viewVec_World, lightVec_World, albedo);		break;

        default:
            outCol = vec4(albedo, 1.0f);            
    }

}



// GL has no saturate, only clamp. DX has it.
float saturate(float x) { return clamp(x, 0.0f, 1.0f); }

//-----------------------------------------------------
// FlatShading
//-----------------------------------------------------

vec4 FlatShading(vec3 norm_world, vec3 view_world, vec3 light_world, vec3 albedo)
{
    vec3 N = safe_normalize(norm_world);
    vec3 L = safe_normalize(light_world);
	vec3 V = safe_normalize(view_world);
	vec3 H = safe_normalize(L + V);

	// Lambert diffuse + 간단한 specular
    float diff = saturate(dot(N, L));

	//	vec3 finalColor = albedo * diff;	// plain flat shading

	float spec = pow(saturate(dot(N, H)), 32.0f);
	vec3 finalColor = albedo * (0.1 + 0.9*diff) + vec3(spec); // Blinn-Phong specular 


    return vec4(finalColor, 1.0f);
}


// OpenGL does not allow usage of keyword 'static' 


//-----------------------------------------------------
// Phong (TexPhong)
//-----------------------------------------------------

const float AMBIENT_MUL = 0.04f;
const float SPECULAR_MUL = 0.3f;
const float SHINENESS = 25.0f;

const float LIGHT_POW_PHONG = 150.0f;
const vec3 LIGHT_COL_PHONG = vec3(1.0f, 1.0f, 1.0f);

vec4 TexPhong(vec3 norm_world, vec3 view_world, vec3 light_world, vec3 Mat_Diffuse_Col)
{ 

	float dist2 = max( dot(light_world, light_world), EPS );
    vec3 LightIntensity = LIGHT_COL_PHONG * ( LIGHT_POW_PHONG / dist2 );

    vec3 MaterialAmbientColor  = vec3(AMBIENT_MUL) * Mat_Diffuse_Col;
    vec3 MaterialSpecularColor = vec3(SPECULAR_MUL);

	// Diffuse angle
    vec3 n = safe_normalize(norm_world);
    vec3 l = safe_normalize(light_world);
    float cosTheta = saturate( dot(n,l) );

	// Specular angle
    vec3 E = safe_normalize(view_world);
    vec3 R = reflect(-l, n);
    float cosAlpha = saturate( dot(E,R) );


    vec3 finalCol = MaterialAmbientColor +
						Mat_Diffuse_Col * LightIntensity * cosTheta +
							MaterialSpecularColor * LightIntensity * pow(cosAlpha, SHINENESS);

    return vec4(finalCol, 1.0f);
}





//-----------------------------------------------------
// Cook–Torrance BRDF (GGX/Schlick/Smith)
//-----------------------------------------------------


vec3 FresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0f - F0) * pow(1.0f - cosTheta, 5.0f);
}

#define PI  3.14159265359f

float D_GGX(float NdotH, float alpha)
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
    k = (k * k) * 0.125f;
    return G_SchlickGGX(NdotV, k) * G_SchlickGGX(NdotL, k);
}


// 3) PBR 파라미터
const float METALLIC  = 0.0f;		// 기본 0.0 비금속, 금속이면 1.0
const float ROUGHNESS = 0.3f;		// 기본 0.5 권장
const float AO        = 1.0f;		// AO 맵 없으면 1.0

const float LIGHT_POW = 300.0f;
const vec3  LIGHT_COL = vec3(1.0f);

vec4 CookTorrance_BRDF( vec3 norm_world, vec3 view_world, vec3 light_world, vec3 albedo )
{
    vec3 F0 = mix(vec3(0.04f), albedo, METALLIC);

    vec3 N = safe_normalize(norm_world);
    vec3 V = safe_normalize(view_world);
    vec3 L = safe_normalize(light_world);
    vec3 H = safe_normalize(V + L);


    float NdotL = saturate(dot(N, L));
    float NdotV = saturate(dot(N, V));
    if (NdotL <= 0.0f || NdotV <= 0.0f)
        return vec4(vec3(0.0f), 1.0f);

	float G = G_Smith(NdotV, NdotL, ROUGHNESS);


	float VpL = dot(V + L, V + L);	// length^2
	bool hOk = (VpL > EPS);
    float NdotH = hOk ? saturate(dot(N, H)) : 0.0f;
    float HdotV = hOk ? saturate(dot(H, V)) : 0.0f;


    float alpha = max(ROUGHNESS * ROUGHNESS, EPS);
    float D = D_GGX(NdotH, alpha);
    vec3  F = FresnelSchlick(HdotV, F0);
    


    vec3 numerator = F * D * G;
    float denom = max(4.0f * NdotV * NdotL, EPS);
    vec3 specular = numerator / denom;

    vec3 kS = F;
    vec3 kD = (vec3(1.0f) - kS) * (1.0f - METALLIC);


    float dist2 = dot(light_world, light_world);
	vec3 radiance = LIGHT_COL * ( LIGHT_POW / max(dist2, EPS) );
    

    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;

	// simple ambient (IBL 없을 때 최소치)
    vec3 ambient = albedo * 0.03f * AO;

    return vec4(Lo + ambient, 1.0f);
}





#endif // FRAGMENT_SHADER
