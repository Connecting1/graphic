




#include "./DX_Obj.h"	// This includes --> { "../GO_Mesh.h"  <windows.h>  <d3d11_1.h> }


ID3D11Device*	g_pd3dDevice;	// This is the main variable (used as extern in DX_SL.cpp)


#include <directxmath.h>
using namespace DirectX;	// for using DX math functions (as GLM in OpenGL)



struct VTX_ALL {	XMFLOAT3 pos;	XMFLOAT3 norm;	XMFLOAT3 normflat;    XMFLOAT2 tex;		XMFLOAT4 col;	};

static std::vector<VTX_ALL> Set_Loaded_Mesh_DX( MESH* mesh )
{
    std::vector<VTX_ALL> vertices;
    vertices.clear();

	
	int NUM_VTX = mesh->vertices.size();

	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		glm::vec3 mPos		= mesh->vertices[n].Position;
		glm::vec3 mNorm		= mesh->vertices[n].Normal;
		glm::vec3 mNormflat = mesh->vertices[n].NormalFlat;
		glm::vec2 mTex		= mesh->vertices[n].TexCoord;
		glm::vec4 mCol		= mesh->vertices[n].Color;
		

		VTX_ALL vtx{};

		vtx.pos = XMFLOAT3( mPos.x , mPos.y , -mPos.z );
		vtx.norm = XMFLOAT3( mNorm.x , mNorm.y , -mNorm.z );
		vtx.normflat = XMFLOAT3( mNormflat.x , mNormflat.y , -mNormflat.z );
		vtx.tex = XMFLOAT2( mTex.x , mTex.y );
		vtx.col = XMFLOAT4( mCol.r , mCol.g , mCol.b , mCol.a );

		vertices.push_back(vtx);
	}	
	
    return vertices;
}


HRESULT DXOBJ::Setup_V_Buffers_from_Mesh( MESH* mesh )
{

	std::vector<VTX_ALL> mesh_verts = Set_Loaded_Mesh_DX( mesh );

	this->numIndices = mesh_verts.size();
	this->stride = sizeof(VTX_ALL);


	HRESULT hr = S_OK;
	
	// Prepare VB & IB data (this is not realtime VB)		
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_DEFAULT; //D3D11_USAGE_IMMUTABLE;
	bd.ByteWidth = this->stride * this->numIndices;
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = 0;
		
	D3D11_SUBRESOURCE_DATA vtx_Data = {};	// This can be a pointer to an array of either vertices or indices
	vtx_Data.pSysMem = mesh_verts.data();

	if( FAILED( hr = g_pd3dDevice->CreateBuffer( &bd, &vtx_Data, &pVertexBuffer ) )	)	return hr;



	// OBJ file index is CCW winding.. (default for OpenGL)
	std::vector<WORD> indices;	indices.clear();
	for( unsigned int i=0 ; i<this->numIndices ; i+=3 )
	{	// Change to CW order for DX
		indices.push_back( (WORD)mesh->indices[i+2] );
		indices.push_back( (WORD)mesh->indices[i+1] );
		indices.push_back( (WORD)mesh->indices[i+0] );
	}
	
	bd.ByteWidth = sizeof( WORD ) * this->numIndices;
	bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
	
	D3D11_SUBRESOURCE_DATA idx_Data = {};
	idx_Data.pSysMem = indices.data();

	if( FAILED( hr = g_pd3dDevice->CreateBuffer( &bd, &idx_Data, &pIndexBuffer ) ) )	return hr;


	return hr;
}





#include "DDSTextureLoader.h"

HRESULT DX_Setup_Texture( const WCHAR* filename , ID3D11ShaderResourceView** pp_TextureRV , ID3D11SamplerState** pp_SamplerLinear )
{
	HRESULT hr = S_OK;


	// Load the Texture
	hr = CreateDDSTextureFromFile( g_pd3dDevice, filename , nullptr, pp_TextureRV );
	if( FAILED( hr ) )	return hr;

	// Create the sample state
	D3D11_SAMPLER_DESC sampDesc = {};
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;	// filtering optiomns suach as: D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;		// WRAP, MIRROR, CLAMP etc.
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sampDesc.MinLOD = 0;
	sampDesc.MaxLOD = D3D11_FLOAT32_MAX;

	hr = g_pd3dDevice->CreateSamplerState( &sampDesc, pp_SamplerLinear );
	if( FAILED( hr ) )	return hr;


	return hr;
}







// Replaced by Get_My_Time() using standard C++ functions... 2023-10-26
D3D_DRIVER_TYPE	g_driverType = D3D_DRIVER_TYPE_NULL;	// BUT This is used in DX_Initialise_Device_SwapChain_Context_ETC( HWND hWnd ) 


// Declared in DX_Main.cpp
// These externs are used in RenderScene()
extern ID3D11DeviceContext*		g_pImmediateContext;

extern ID3D11RenderTargetView*	g_pRenderTargetView;
extern ID3D11DepthStencilView*	g_pDepthStencilView;
extern IDXGISwapChain*			g_pSwapChain;


// Current DX ver
//D3D_FEATURE_LEVEL	g_featureLevel = D3D_FEATURE_LEVEL_11_0;
D3D_FEATURE_LEVEL	g_featureLevel = D3D_FEATURE_LEVEL_11_1;

void Print_DX_Info( IDXGIAdapter* adapter );

HRESULT DX_Initialise_Device_SwapChain_Context_ETC( HWND hWnd )
{
	HRESULT hr = S_OK;


	RECT rc;    GetClientRect( hWnd, &rc );		// Windows API function for getting width & height

    UINT width = rc.right - rc.left;
    UINT height = rc.bottom - rc.top;


    UINT createDeviceFlags = 0;
#ifdef _DEBUG
    createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    D3D_DRIVER_TYPE driverTypes[] = {	D3D_DRIVER_TYPE_HARDWARE,
										D3D_DRIVER_TYPE_WARP,
										D3D_DRIVER_TYPE_REFERENCE    };
    UINT numDriverTypes = ARRAYSIZE( driverTypes );	// In winnt.h

	// D3D Feature levels history: 9_1, 9_2, 9_3 --> 10_0, 10_1 --> 11_0, 11_1 --> 12_0, 12_1, 12_2
    D3D_FEATURE_LEVEL featureLevels[] = {	D3D_FEATURE_LEVEL_11_1,
											D3D_FEATURE_LEVEL_11_0,
											D3D_FEATURE_LEVEL_10_1,
											D3D_FEATURE_LEVEL_10_0    };
    UINT numFeatureLevels = ARRAYSIZE( featureLevels );



    for( UINT d = 0; d<numDriverTypes; d++ )
    {        
        hr = D3D11CreateDevice( nullptr, driverTypes[d], nullptr, 
								createDeviceFlags, featureLevels, numFeatureLevels, D3D11_SDK_VERSION, 
								&g_pd3dDevice, &g_featureLevel, &g_pImmediateContext );

        if ( hr == E_INVALIDARG )
        {
            // DirectX 11.0 platforms will not recognize D3D_FEATURE_LEVEL_11_1 so we need to retry without it
            hr = D3D11CreateDevice( nullptr, driverTypes[d], nullptr, 
									createDeviceFlags, &featureLevels[1], numFeatureLevels-1, D3D11_SDK_VERSION, 
									&g_pd3dDevice, &g_featureLevel, &g_pImmediateContext );
        }

        if( SUCCEEDED(hr) )	break;
    }

    if( FAILED(hr) )	return hr;




	
    // Obtain DXGI factory from device (since we used nullptr for pAdapter above)
    IDXGIFactory1* dxgiFactory = nullptr;
    {
        IDXGIDevice* dxgiDevice = nullptr;
        hr = g_pd3dDevice->QueryInterface( __uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDevice) );
        if (SUCCEEDED(hr))
        {
            IDXGIAdapter* adapter = nullptr;
            hr = dxgiDevice->GetAdapter(&adapter);
            if (SUCCEEDED(hr))
            {
				Print_DX_Info( adapter );

                hr = adapter->GetParent( __uuidof(IDXGIFactory1), reinterpret_cast<void**>(&dxgiFactory) );
                adapter->Release();
            }
            dxgiDevice->Release();
        }
    }

    if ( FAILED(hr) )	return hr;



    // Create swap chain
    IDXGIFactory2* dxgiFactory2 = nullptr;
    hr = dxgiFactory->QueryInterface( __uuidof(IDXGIFactory2), reinterpret_cast<void**>(&dxgiFactory2) );
    if ( dxgiFactory2 )
    {
        // DirectX 11.1 or later
		ID3D11Device1*			pd3dDevice1 = nullptr;
		ID3D11DeviceContext1*	pImmediateContext1 = nullptr;

        hr = g_pd3dDevice->QueryInterface( __uuidof(ID3D11Device1), reinterpret_cast<void**>(&pd3dDevice1) );
        if (SUCCEEDED(hr))
        {
            (void) g_pImmediateContext->QueryInterface( __uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&pImmediateContext1) );
        }
		// Never used ?
		if( pImmediateContext1 )	pImmediateContext1->Release();
		if( pd3dDevice1 )			pd3dDevice1->Release();
		


        DXGI_SWAP_CHAIN_DESC1 sd = {};
        sd.Width = width;
        sd.Height = height;
        sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;				// 32bit color
        sd.SampleDesc.Count = 1;							// 1X multisample anti-aliasing
        sd.SampleDesc.Quality = 0;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;	// how swap chain used
        sd.BufferCount = 1;									// One back buffer
				
		IDXGISwapChain1* g_pSwapChain1 = nullptr;

		hr = dxgiFactory2->CreateSwapChainForHwnd( g_pd3dDevice, hWnd, &sd, nullptr, nullptr, &g_pSwapChain1 );
        if (SUCCEEDED(hr))
        {
			// backward compatibility ?
            hr = g_pSwapChain1->QueryInterface( __uuidof(IDXGISwapChain), reinterpret_cast<void**>(&g_pSwapChain) );

			if( g_pSwapChain1 )		g_pSwapChain1->Release();
        }

        dxgiFactory2->Release();
    }
    else
    {
        // DirectX 11.0 systems
        DXGI_SWAP_CHAIN_DESC sd = {};
        sd.BufferCount = 1;
        sd.BufferDesc.Width = width;
        sd.BufferDesc.Height = height;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hWnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;

        hr = dxgiFactory->CreateSwapChain( g_pd3dDevice, &sd, &g_pSwapChain );
    }

    // Note this tutorial doesn't handle full-screen swapchains so we block the ALT+ENTER shortcut
    dxgiFactory->MakeWindowAssociation( hWnd, DXGI_MWA_NO_ALT_ENTER );
    dxgiFactory->Release();

    if ( FAILED(hr) )	return hr;


	// No flip in Wnd Mode. . .

    // Create a render target view
    ID3D11Texture2D* pBackBuffer = nullptr;
    hr = g_pSwapChain->GetBuffer( 0, __uuidof( ID3D11Texture2D ), reinterpret_cast<void**>( &pBackBuffer ) );
    if( FAILED( hr ) )
        return hr;

    hr = g_pd3dDevice->CreateRenderTargetView( pBackBuffer, nullptr, &g_pRenderTargetView );
    pBackBuffer->Release();
    if( FAILED( hr ) )
        return hr;


    // Create depth stencil texture
    D3D11_TEXTURE2D_DESC descDepth = {};
    descDepth.Width = width;
    descDepth.Height = height;
    descDepth.MipLevels = 1;
    descDepth.ArraySize = 1;
    descDepth.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    descDepth.SampleDesc.Count = 1;
    descDepth.SampleDesc.Quality = 0;
    descDepth.Usage = D3D11_USAGE_DEFAULT;
    descDepth.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    descDepth.CPUAccessFlags = 0;
    descDepth.MiscFlags = 0;
    
	
	// Texure-type memory resource for depth-stencil (I'm testing this to be --> use local then just release)
	ID3D11Texture2D* g_pDepthStencil;
	
	hr = g_pd3dDevice->CreateTexture2D( &descDepth, nullptr, &g_pDepthStencil );
    if( FAILED( hr ) )
        return hr;



    // Create the depth stencil view
    D3D11_DEPTH_STENCIL_VIEW_DESC descDSV = {};
    descDSV.Format = descDepth.Format;
    descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    descDSV.Texture2D.MipSlice = 0;
    
	hr = g_pd3dDevice->CreateDepthStencilView( g_pDepthStencil, &descDSV, &g_pDepthStencilView );
    if( FAILED( hr ) )
        return hr;



    g_pImmediateContext->OMSetRenderTargets( 1, &g_pRenderTargetView, g_pDepthStencilView );



	if( g_pDepthStencil )	g_pDepthStencil->Release();		// Release resource after creating resource-view..??


	return hr;

}






////////// Clean Objects Here //////////////////

void Clean_D3D_Device( void )
{
    if( g_pd3dDevice ) g_pd3dDevice->Release();
}



// For proper window resizing, back buffer & others should also be re-set.. kinda annoying...
// Viewport setting is separated in DX
void DX_Set_Viewport(int width, int height)
{
	D3D11_VIEWPORT vp;
	vp.Width = (FLOAT)width;
	vp.Height = (FLOAT)height;
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;
	vp.TopLeftX = 0;
	vp.TopLeftY = 0;
	g_pImmediateContext->RSSetViewports(1, &vp);
}




void Print_DX_Info( IDXGIAdapter* adapter )
{
	DXGI_ADAPTER_DESC desc;
	adapter->GetDesc(&desc);
				
	char gpuName[128];	wcstombs(gpuName, desc.Description, 128);				
	printf( "GPU (VRAM): %s (%d Mb)\n", gpuName, (desc.DedicatedVideoMemory / 1024 / 1024) );
	// x64 can display memory amount properly...(need to change GLFW libraries for x64)

	
	D3D_FEATURE_LEVEL featureLevel = g_pd3dDevice->GetFeatureLevel();

	char flvl[50];
	switch (featureLevel)
    {
		case D3D_FEATURE_LEVEL_11_1:	sprintf( flvl, "Direct3D Feature Level 11.1" );	break;
		case D3D_FEATURE_LEVEL_11_0:	sprintf( flvl, "Direct3D Feature Level 11.0" );	break;
		case D3D_FEATURE_LEVEL_10_1:	sprintf( flvl, "Direct3D Feature Level 10.1" );	break;
		case D3D_FEATURE_LEVEL_10_0:	sprintf( flvl, "Direct3D Feature Level 10.0" );	break;
		case D3D_FEATURE_LEVEL_9_3:		sprintf( flvl, "Direct3D Feature Level 9.3" );	break;
		case D3D_FEATURE_LEVEL_9_2:		sprintf( flvl, "Direct3D Feature Level 9.2" );	break;
		case D3D_FEATURE_LEVEL_9_1:		sprintf( flvl, "Direct3D Feature Level 9.1" );	break;
		default:						sprintf( flvl, "Unknown Feature Level" );	break;
    }
	printf( "Feature Level: %s\n", flvl );

	printf("\n");
}


