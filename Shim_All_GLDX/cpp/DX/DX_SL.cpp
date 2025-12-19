



#include "./DX_Obj.h"	// This includes --> { "../GO_Mesh.h"  <windows.h>  <d3d11_1.h> }



#include <iostream>



//--------------------------------------------------------------------------------------
// Helper for compiling shaders with D3DCompile
// With VS 11, we could load up prebuilt .cso files instead...
//--------------------------------------------------------------------------------------
#include <d3dcompiler.h>

HRESULT CompileShaderFromFile( const WCHAR* szFileName, LPCSTR szEntryPoint, LPCSTR szShaderModel, ID3DBlob** ppBlobOut )
{
	printf( "Shader: %s token compile ---> " , szEntryPoint );


    HRESULT hr = S_OK;

    DWORD dwShaderFlags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    // Set the D3DCOMPILE_DEBUG flag to embed debug information in the shaders.
    // Setting this flag improves the shader debugging experience, but still allows 
    // the shaders to be optimized and to run exactly the way they will run in 
    // the release configuration of this program.
    dwShaderFlags |= D3DCOMPILE_DEBUG;

    // Disable optimizations to further improve shader debugging
    dwShaderFlags |= D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    ID3DBlob* pErrorBlob = nullptr;
	hr = D3DCompileFromFile( szFileName, nullptr, nullptr, szEntryPoint, szShaderModel,
							 dwShaderFlags, 0, ppBlobOut, &pErrorBlob );
    if( FAILED(hr) )
    {
        if( pErrorBlob )
        {
			const char* msg = reinterpret_cast<const char*>( pErrorBlob->GetBufferPointer() );
			OutputDebugStringA( msg );

			printf( msg );

           // OutputDebugStringA( reinterpret_cast<const char*>( pErrorBlob->GetBufferPointer() ) );
            pErrorBlob->Release();
        }
        return hr;
    }

    if( pErrorBlob ) pErrorBlob->Release();


	printf( "done.\n\n" );

    return S_OK;
}





// Exist through lifetime but created only at Initialisation
extern ID3D11Device*	g_pd3dDevice;	// Main variable is in DX_Func.cpp


HRESULT DX_Init_Constant_Buffers(ID3D11Buffer** pp_CB);
HRESULT DX_Setup_Texture( const WCHAR* filename , ID3D11ShaderResourceView** pp_TextureRV , ID3D11SamplerState** pp_SamplerLinear );


HRESULT DXOBJ::Setup_Shader( const WCHAR* filepath , const WCHAR* texfile )
{
	HRESULT hr = S_OK;
	

	D3D11_INPUT_ELEMENT_DESC vtx_layout[10] = { 0, };	// The structure has 7 members
	
	// prepare a big single buffer in Host memory which will be copied to GPU memory
	// An object can CHANGE BETWEEN MULTIPLE SHADINGS, despite of some memory inefficiency

		UINT num_layout = 5;	// how many vertex attributes ?

		vtx_layout[0] = { "POSITION",	0, DXGI_FORMAT_R32G32B32_FLOAT,		0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 };
		vtx_layout[1] = { "NORMAL",		0, DXGI_FORMAT_R32G32B32_FLOAT,		0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 };
		vtx_layout[2] = { "NORMAL",		1, DXGI_FORMAT_R32G32B32_FLOAT,		0, 24, D3D11_INPUT_PER_VERTEX_DATA, 0 };
		vtx_layout[3] = { "TEXCOORD",	0, DXGI_FORMAT_R32G32_FLOAT,		0, 36, D3D11_INPUT_PER_VERTEX_DATA, 0 };
		vtx_layout[4] = { "COLOR",		0, DXGI_FORMAT_R32G32B32A32_FLOAT,	0, 44, D3D11_INPUT_PER_VERTEX_DATA, 0 };
	

	
	// Shader function names --> Prepare two vtx types with layouts
	const char *vs_Entry_Name = "VS_All_Main";
	const char *ps_Entry_Name = "PS_All_Main";

	
	// 1. Compile the vertex shader
    ID3DBlob* pVSBlob = nullptr;	// compiled shader binaries
    hr = CompileShaderFromFile( filepath , vs_Entry_Name, "vs_5_0", &pVSBlob );
    if( FAILED( hr ) )
    {
        MessageBox( nullptr, L"Vertex Shader file cannot be compiled.", L"Error", MB_OK );
        return hr;
    }

	LPVOID vs_blob_pointer	= pVSBlob->GetBufferPointer();
	SIZE_T vs_blob_size		= pVSBlob->GetBufferSize();

    // 2. Create the vertex shader
    hr = g_pd3dDevice->CreateVertexShader( vs_blob_pointer, vs_blob_size, nullptr, &this->pVertexShader );
    if( FAILED( hr ) ){	pVSBlob->Release();	return hr;	}

	// 3. Create the vertex input layout
	hr = g_pd3dDevice->CreateInputLayout( vtx_layout, num_layout, vs_blob_pointer, vs_blob_size, &this->pVertexLayout );
	if (FAILED(hr))	return hr;
	
	pVSBlob->Release();
	


    // 1. Compile the pixel (fragment) shader
    ID3DBlob* pPSBlob = nullptr;
    hr = CompileShaderFromFile( filepath , ps_Entry_Name, "ps_5_0", &pPSBlob );
    if( FAILED( hr ) )
    {
        MessageBox( nullptr, L"Pixel Shader file cannot be compiled.", L"Error", MB_OK );
        return hr;
    }

    // 2. Create the pixel shader
	hr = g_pd3dDevice->CreatePixelShader( pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize(), nullptr, &this->pPixelShader );
	if (FAILED(hr)){ pPSBlob->Release(); return hr; }

	pPSBlob->Release();



	// Initialize this object's Const Buffer
	if (FAILED( hr = DX_Init_Constant_Buffers(&this->pCB) ))		return hr;


	// Texure Init (If exists)
	if( texfile )
	{
		hr = DX_Setup_Texture( texfile , &this->pTextureRV , &this->pSamplerLinear );
		if( FAILED( hr ) )
        return hr;

	}

	
	return hr;

}







////////////////////////////////// ON Window Resize ///////////////////////////////////////////////////////////

#include <directxmath.h>
using namespace DirectX;	// for using DX math functions (as GLM in OpenGL)


XMMATRIX ProjectionMatrix;




void DX_Set_Viewport( int width, int height );

// Used in GLFW resizing
void DX_Change_Aspect_Ratio( int width , int height )
{		
	float FoV = 3.141592f * 45.0f / 180.0f;
	float nearZ = 0.1f;
	float farZ = 200.0f;
	float AR = (float)width / (float)height;

	// Set the projection matrix --> BUT no change in framebuffer size (resolution)
	ProjectionMatrix = XMMatrixPerspectiveFovLH( FoV, AR, nearZ, farZ );


	// Viewport update in DX_Main.cpp
	DX_Set_Viewport( width, height );


	
	printf( "Window Size (DX: not frame buffer size!) %dx%d\n" , width , height );
}



////////////////////////////////// IN LOOP ///////////////////////////////////////////////////////////





// from GLFW ArcBall
void Fill_Drag_Rotation( float f[16] );

XMMATRIX Get_ArcBall_DX( void )
{
	float rotation[16];
	Fill_Drag_Rotation( rotation );		// ArcBall rotation

	return XMMATRIX( rotation );
}


// 로봇팔 Link Matrix getter (User_Input.cpp에서 정의)
void Fill_Link2_Matrix( float f[16] );
void Fill_Link3_Matrix( float f[16] );

XMMATRIX Get_Link2_DX( void )
{
	float mat[16];
	Fill_Link2_Matrix( mat );
	return XMMATRIX( mat );
}

XMMATRIX Get_Link3_DX( void )
{
	float mat[16];
	Fill_Link3_Matrix( mat );
	return XMMATRIX( mat );
}



// Defined in GLFW_UI.cpp for common usage... 2023-10-26
float Get_My_Time( void );	//float Get_DX_Time( void );

XMMATRIX Orbit_Motion( void )
{
	float time = Get_My_Time();

	XMMATRIX rotMat	  = XMMatrixRotationAxis( XMVectorSet( 0.0f, 1.0f, 0.0f, 0.0f ) , -time  );
	XMMATRIX scaleMat = XMMatrixScaling(0.1f, 0.2f, 0.1f);
	XMMATRIX transMat = XMMatrixTranslation( 15.0f, 7.0f, 0.0f );
	
	return XMMatrixMultiply(  XMMatrixMultiply( scaleMat, transMat )  ,  rotMat   );
}






// 16-byte align required ??
// Constant Buffer to be passed to Shaders --> Currently used for two kinds of shaders
// The order of the members of this structure must be same in Shader Code

// HLSL�� CB_InLoop DX CPU-side ����ü
struct alignas(16) CB_InLoop
{
	XMMATRIX  MVP;				// ...(64 byte)

	XMMATRIX  worldMat;			// ...(64 byte)

	// Light & Camera world positions
	XMFLOAT3  LightPos_World;	// ...(12 byte)
	int _pad0;					// ...( 4 byte) padding

	XMFLOAT3  CameraPos_World;	// ...(12 byte)
	int _pad1;					// ...( 4 byte) padding

	// inverse transpose of L matrix
	XMMATRIX  litMat;			// ...(64 byte)

	// Flag
	int	is_Tex_Global = 0;		// ...( 4 byte)	Textur ON/OFF (except COLOR_ONLY)
	int is_Light = 0;			// ...( 4 byte)	-1: Shadow, 0: COLOR_ONLY, 1:PHONG, 2:COOKTORRANCE, 3:FLAT
	int	_pad2[2];				// ...( 8 byte) padding
};

static_assert(sizeof(CB_InLoop) % 16 == 0, "cbuffer size must be 16x byte aligned");

HRESULT DX_Init_Constant_Buffers(ID3D11Buffer** pp_CB)
{
	HRESULT hr = S_OK;

	// Create the constant buffers
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.ByteWidth = sizeof(CB_InLoop);	// Inc. WorldMat, ViewMat, Color

	hr = g_pd3dDevice->CreateBuffer(&bd, nullptr, pp_CB);
	if (FAILED(hr))	return hr;

	return hr;
}





// Common from GLFW_UI.cpp
float* Get_Camera_Pos( void );

void DX_Set_Shader_MVP_Matrices( CB_InLoop &cb , XMMATRIX WorldMatrix )
{
	// Update view matrix
	float* cam = Get_Camera_Pos();

	XMMATRIX ViewMatrix = XMMatrixLookAtLH(	XMVectorSet(cam[0], cam[1], -cam[2], 0.0f),
											XMVectorSet(0.0f, 0.0f, 0.0f, 0.0f), 
											XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f)  );

	cb.MVP = XMMatrixMultiply( XMMatrixMultiply( WorldMatrix, ViewMatrix ) , ProjectionMatrix );
}



static XMVECTOR g_lightPos = XMVectorSet(0.0f, 0.0f, 0.0f, 1.0f);

void DXOBJ::Update_Shader( ID3D11DeviceContext* g_pImmediateContext )
{

	XMMATRIX WorldMatrix = XMMatrixIdentity();

	switch( this->motionKind )
	{
		case WMTYPE::ORBIT:
			WorldMatrix = Orbit_Motion( );
			g_lightPos =  XMVector3Transform( g_lightPos , WorldMatrix );
		break;

		case WMTYPE::ARCBALL:
			WorldMatrix = Get_ArcBall_DX( );
		break;

		case WMTYPE::JOINT1:
			WorldMatrix = Get_Link2_DX( );	// Link2 = Joint1
		break;

		case WMTYPE::JOINT2:
			WorldMatrix = Get_Link3_DX( );	// Link3 = Joint2
		break;
	}

		
	
	CB_InLoop cbuf;

	// Select shader inside...
	cbuf.is_Light = (int)this->renderKind;

	cbuf.is_Tex_Global = ( this->pTextureRV ) ? 1 : 0;

	// cbuf is call by reference (&)
	DX_Set_Shader_MVP_Matrices( cbuf , WorldMatrix );



	// Render Type
	if( this->renderKind != VSTYPE::COLOR_ONLY )
	{
		// Send necessary Const Buf data for Phong Shading
		
		// world matrix		
		cbuf.worldMat = WorldMatrix;

		// inverse-transpose of world-L matrix for vertex normal world transform
		XMFLOAT3X3 wMat33;		XMStoreFloat3x3( &wMat33 , WorldMatrix );
		XMMATRIX wMat44 = XMLoadFloat3x3( &wMat33 );
		cbuf.litMat	 = XMMatrixTranspose( XMMatrixInverse( nullptr , wMat44 ) );
	
			
		// Light pos world space
		XMStoreFloat3( &cbuf.LightPos_World , g_lightPos );

		// Camera pos world space
		float* cam = Get_Camera_Pos();
		cbuf.CameraPos_World = XMFLOAT3(cam[0], cam[1], -cam[2]);


		// Set texture for the T&L shader --> TexPhong: PS_TexPhong_Main( )
		g_pImmediateContext->PSSetShaderResources( 0, 1, &this->pTextureRV );	// Use this texture resource
		g_pImmediateContext->PSSetSamplers( 0, 1, &this->pSamplerLinear );
	}	


	// Update Constant Buffer in Shader
	g_pImmediateContext->UpdateSubresource( this->pCB, 0, nullptr, &cbuf, 0, 0 );

	// Update Constant Buffers in Shaders
	g_pImmediateContext->VSSetConstantBuffers( 0, 1, &this->pCB );	// slot 0, a single (1) const buffer
	g_pImmediateContext->PSSetConstantBuffers( 0, 1, &this->pCB );


}


