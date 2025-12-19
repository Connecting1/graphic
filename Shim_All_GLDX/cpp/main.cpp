

#define GLFW_EXPOSE_NATIVE_WIN32	// extracting HWND for DX
#include "./GLFW/glfw3.h"
#include "./GLFW/glfw3native.h"		// extracting HWND for DX


bool is_dx = true;

bool Init_GL( void );			void RenderScene_GL( void );		void Clean_GL( void );
bool Init_DX( HWND hwnd );		void RenderScene_DX( void );		void Clean_DX( void );

GLFWwindow* Init_GLFW( bool );	void Clear_GLFW( void );

int main( void )
{
	GLFWwindow* window = Init_GLFW( is_dx );	// if DX, window hint is NO_API, ArcBall angle negation, different Wnd init stuff
	
	
	if( is_dx )	/////////	[ Direct3D 11.1 ]	//////////////	
	{
		Init_DX( glfwGetWin32Window(window) );	
			while ( !glfwWindowShouldClose(window) )	// If not Quit
			{				
			//	glfwWaitEventsTimeout(0.01);	// Similar to PeekMessage() with timeout
				glfwPollEvents();				// Process all events
					RenderScene_DX();			// Swap is included in DX --> Present()
			}
		Clean_DX( );
	}

	else		/////////	[  OpenGL 4.6 ]	//////////////

	{		
		Init_GL( );		
			while ( !glfwWindowShouldClose(window) )
			{			
			//	glfwWaitEventsTimeout(0.01);
				glfwPollEvents();
					RenderScene_GL( );
					glfwSwapBuffers(window);	// Swap is done here by GLFW					
			}
		Clean_GL( );
	}


	Clear_GLFW( );

	return 0;
}


