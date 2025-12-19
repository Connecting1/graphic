



#include "../GO_Mesh.h"	// this includes GLM headers & GAMEOBJECT class

#include <windows.h>

#define D3D11_NO_HELPERS
#define D3D11_VIDEO_NO_HELPERS

#include <d3d11_1.h>

class DXOBJ : public GAMEOBJECT
{
public:

	// Object-wise DX variables
	ID3D11VertexShader*	pVertexShader = nullptr;
	ID3D11PixelShader*	pPixelShader = nullptr;
	
	ID3D11InputLayout*	pVertexLayout = nullptr;	// Vertex Layout (similar to setting glVertexAttribPointer() in OpenGL)

	ID3D11Buffer*		pVertexBuffer = nullptr;
	ID3D11Buffer*		pIndexBuffer = nullptr;

	ID3D11ShaderResourceView*	pTextureRV = nullptr;
	ID3D11SamplerState*			pSamplerLinear = nullptr;


	ID3D11Buffer* pCB;	// Constant buffer (similar to uniform in OpenGL)
	
	UINT stride = 0;	// Need stride for vertex when rendering in loop

	DXOBJ(){}
	~DXOBJ()
	{
		if( pVertexShader )	pVertexShader->Release();
		if( pPixelShader )	pPixelShader->Release();
	
		if( pVertexLayout )	pVertexLayout->Release();

		if( pVertexBuffer )	pVertexBuffer->Release();
		if( pIndexBuffer )	pIndexBuffer->Release();

		if( pTextureRV )	 pTextureRV->Release();
		if( pSamplerLinear ) pSamplerLinear->Release();

		if( pCB ) pCB->Release();
	}


	HRESULT Setup_V_Buffers_from_Mesh( MESH* mesh );	// Set vertex & index buffers from loaded MESH

	HRESULT Setup_Shader( const WCHAR* filepath , const WCHAR* texfile );

	void Update_Shader( ID3D11DeviceContext* g_pImmediateContext );
	
};

