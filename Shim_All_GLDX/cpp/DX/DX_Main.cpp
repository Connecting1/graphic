//--------------------------------------------------------------------------------------
//
// This application demonstrates DX-11 with different shaders
// based on: Tutorial07.cpp
// http://msdn.microsoft.com/en-us/library/windows/apps/ff729724.aspx
// 
// Now will be used for PCU-GME CG Lecture
//--------------------------------------------------------------------------------------



#include "./DX_Obj.h"	// This includes --> { "../GO_Mesh.h"  <windows.h>  <d3d11_1.h> }




//---------------------------------------------------------------------------------------------------------------------
// Below 4 are --> Global DX Variables common for all game objects
// Also shared in DX_Func.cpp as "extern" for initialization in DX_Initialise_Device_SwapChain_Context_ETC( hWnd )
// (Don't really wanna use double pointers as arguments...)

// Used in All DX_Main.cpp functions
ID3D11DeviceContext*		g_pImmediateContext = nullptr;

// Used in RenderScene_DX()
ID3D11RenderTargetView*		g_pRenderTargetView = nullptr;	// back-buffer to draw
ID3D11DepthStencilView*		g_pDepthStencilView = nullptr;	// depth-stencil buffer
IDXGISwapChain*				g_pSwapChain = nullptr;			// swapchain for Present()

//---------------------------------------------------------------------------------------------------------------------


#define NUM_OBJECT	4	// 팔각형(광원) 1개 + 로봇팔 큐브 3개

DXOBJ *myDXObj = NULL;	// DX GameObject Array



void Get_GLFW_Wnd_Size( int* width, int* height );		// Get window size from GLFW
void DX_Change_Aspect_Ratio(int width, int height);

HRESULT DX_Initialise_Device_SwapChain_Context_ETC( HWND hWnd );	// DX init routine (code is long)


HRESULT InitDevice( HWND hWnd )
{
    HRESULT hr = S_OK;
	
	if (FAILED( hr = DX_Initialise_Device_SwapChain_Context_ETC( hWnd ) ))	return hr;



	// DX Game Objects
	myDXObj = new DXOBJ[NUM_OBJECT];

	const WCHAR *m_shader_File = L"./cpp/shaders/dxPhong.fxh";
	

	/// Game Object #0 - 팔각형 (광원 역할, 360도 회전) ////////////
	myDXObj[0].Select_Shader_Types( VSTYPE::COLOR_ONLY, WMTYPE::ORBIT );

	MESH *mesh = new MESH;
	mesh->Load_OBJ( "./cpp/assets/octahedron.obt" );
		if( FAILED( hr = myDXObj[0].Setup_V_Buffers_from_Mesh( mesh ) ) )	return hr;
	delete mesh;

	if( FAILED( hr = myDXObj[0].Setup_Shader( m_shader_File ,  NULL ) ) )	return hr;


	/// Game Object #1 - 로봇팔 Link1 (베이스, ArcBall로 전체 회전) ////////////
	myDXObj[1].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::ARCBALL );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		if( FAILED( hr = myDXObj[1].Setup_V_Buffers_from_Mesh( mesh ) ) )	return hr;
	delete mesh;

	if( FAILED( hr = myDXObj[1].Setup_Shader( m_shader_File ,  L"./cube_assets/cube1.dds" ) ) )	return hr;


	/// Game Object #2 - 로봇팔 Link2 (Joint1, Q/E로 회전) ////////////
	myDXObj[2].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::JOINT1 );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		if( FAILED( hr = myDXObj[2].Setup_V_Buffers_from_Mesh( mesh ) ) )	return hr;
	delete mesh;

	if( FAILED( hr = myDXObj[2].Setup_Shader( m_shader_File ,  L"./cube_assets/cube2.dds" ) ) )	return hr;


	/// Game Object #3 - 로봇팔 Link3 (Joint2, Z/C로 회전) ////////////
	myDXObj[3].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::JOINT2 );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		if( FAILED( hr = myDXObj[3].Setup_V_Buffers_from_Mesh( mesh ) ) )	return hr;
	delete mesh;

	if( FAILED( hr = myDXObj[3].Setup_Shader( m_shader_File ,  L"./cube_assets/cube3.dds" ) ) )	return hr;


		
    // Set primitive topology
    g_pImmediateContext->IASetPrimitiveTopology( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
		

	// Currently Viewport is set once at initial width & height --> swap chain and others are already set by (w x h)
	int width, height;
	Get_GLFW_Wnd_Size( &width, &height );
	DX_Change_Aspect_Ratio( width, height );

    return S_OK;
}


//---------------------------------------------------------------------------------------------
// Entry point to the program. Initializes everything and goes into a message processing loop.
// Idle time of wnd msg pump is used to render the scene.
//---------------------------------------------------------------------------------------------
void Clean_DX();

bool Init_DX( HWND hWnd )
{
	printf( "Initialising DirectX...\n" );

    if( FAILED( InitDevice( hWnd ) ) )
    {
        Clean_DX();
        return 0;
    }

 	return 1;
}





//--------------------------------------------------------------------------------------
// Render Loop
//--------------------------------------------------------------------------------------

UINT g_Offset = 0;

void RenderScene_DX( void )
{

    // Clear the back buffer
	float bgCol[4] = { 0.2f, 0.2f, 0.5f, 1.0f };
	g_pImmediateContext->ClearRenderTargetView( g_pRenderTargetView, bgCol );

	// Clear the depth buffer to 1.0 (max depth)    
	g_pImmediateContext->ClearDepthStencilView( g_pDepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0 );


		for( int i=0 ; i<NUM_OBJECT ; i++ )
		{		
			// Select Shader
			g_pImmediateContext->VSSetShader( myDXObj[i].pVertexShader, nullptr, 0 );
			g_pImmediateContext->PSSetShader( myDXObj[i].pPixelShader , nullptr, 0 );

			myDXObj[i].Update_Shader( g_pImmediateContext );

	
			// Set vertex layout, vertex buffer, index buffer (GL does this using VAO)
			g_pImmediateContext->IASetInputLayout( myDXObj[i].pVertexLayout );			// vertex input layout (Input Assembly)
			g_pImmediateContext->IASetVertexBuffers( 0, 1, &myDXObj[i].pVertexBuffer, &myDXObj[i].stride, &g_Offset );	// Set vertex buffer
			g_pImmediateContext->IASetIndexBuffer( myDXObj[i].pIndexBuffer, DXGI_FORMAT_R16_UINT, 0 );	// Set index buffer


			// Draw !!
			g_pImmediateContext->DrawIndexed( myDXObj[i].numIndices, 0, 0 );
		}

    // Present our back buffer to our front buffer (Nothing to do with GLFW)
    g_pSwapChain->Present( 0, 0 );
}





//--------------------------------------------------------------------------------------
// Clean up DX objects we've created
//--------------------------------------------------------------------------------------

void Clean_D3D_Device( void );	// D3DDevice is created and used only in DX_Func.cpp to create other DX-objects

void Clean_DX()
{
	printf( "Clean DirectX...\n" );

	delete [] myDXObj;

		
    if( g_pDepthStencilView ) g_pDepthStencilView->Release();    
	if( g_pRenderTargetView ) g_pRenderTargetView->Release();
    	
    if( g_pSwapChain ) g_pSwapChain->Release();    
	
	if( g_pImmediateContext ) 
	{
		g_pImmediateContext->ClearState();
		g_pImmediateContext->Release();
	}

	Clean_D3D_Device( );
}













