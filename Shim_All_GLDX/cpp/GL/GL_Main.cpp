


#include "./GL_Obj.h"	// This already has GLAD, GLM, MESH and <vector> included

#include <iostream>		// But here, it needs <iostream> to display some GL-info in debug console



#define NUM_OBJECT	4	// 팔각형(광원) 1개 + 로봇팔 큐브 3개

GLOBJ *myGLObj = NULL;	// GL GameObject Array



void Get_GLFW_Wnd_Size( int* width, int* height );
void GL_Change_Aspect_Ratio( int , int );




bool Init_GL( void )
{
	std::cout << "Initialising OpenGL...\n\n";

	// Init GL	
//	gladLoadGLES2Loader((GLADloadproc)glfwGetProcAddress);	// If you want to use OpenGL ES...
	gladLoadGL( );	// for Desktop

	// Show some GL Info
	std::cout	<< "[OpenGL ver] \t"	<< glGetString(GL_VERSION)					<< "\n"
				<< "[GLSL ver] \t"		<< glGetString(GL_SHADING_LANGUAGE_VERSION) << "\n"
				<< "[Vendor] \t"		<< glGetString(GL_VENDOR)					<< "\n"
				<< "[Renderer] \t"		<< glGetString(GL_RENDERER)					<< "\n"	  
	<< std::endl;


	// Global GL settings
	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);
	glClearDepthf(1.0f);
	glClearColor(0.2f, 0.2f, 0.5f, 0.0f);




	// OpenGL Game Objects
	myGLObj = new GLOBJ[NUM_OBJECT];

	const char *m_shader_File = "./cpp/shaders/GL_ALL.glsl";
	

	/// Object #0 - 팔각형 (광원 역할, 360도 회전) ////////////
	myGLObj[0].Select_Shader_Types( VSTYPE::COLOR_ONLY, WMTYPE::ORBIT );

	MESH *mesh = new MESH;
	mesh->Load_OBJ( "./cpp/assets/octahedron.obt" );
		myGLObj[0].Setup_V_Buffers_from_Mesh( mesh );
	delete mesh;

	myGLObj[0].Setup_Shader( m_shader_File , NULL );


	/// Object #1 - 로봇팔 Link1 (베이스, ArcBall로 전체 회전) ////////////
	myGLObj[1].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::ARCBALL );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		myGLObj[1].Setup_V_Buffers_from_Mesh( mesh );
	delete mesh;

	myGLObj[1].Setup_Shader( m_shader_File , "./cube_assets/cube1.jpg" );


	/// Object #2 - 로봇팔 Link2 (Joint1, Q/E로 회전) ////////////
	myGLObj[2].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::JOINT1 );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		myGLObj[2].Setup_V_Buffers_from_Mesh( mesh );
	delete mesh;

	myGLObj[2].Setup_Shader( m_shader_File , "./cube_assets/cube2.jpg" );


	/// Object #3 - 로봇팔 Link3 (Joint2, Z/C로 회전) ////////////
	myGLObj[3].Select_Shader_Types( VSTYPE::PHONG, WMTYPE::JOINT2 );

	mesh = new MESH;
	mesh->Load_OBJ( "./cube_assets/cube.obt" );
		myGLObj[3].Setup_V_Buffers_from_Mesh( mesh );
	delete mesh;

	myGLObj[3].Setup_Shader( m_shader_File , "./cube_assets/cube3.jpg" );

		
	




	// Initialise Projection Matrix & ViewPort
	int width, height;
	Get_GLFW_Wnd_Size( &width, &height );		// from GLFW_UI.cpp to obtain window width & height
	GL_Change_Aspect_Ratio( width, height );	// from GL_Func.cpp to set glViewPort() and then change Proj_Matrix
	
	return 1;
}



//--------------------------------------------------------------------------------------
// Render Loop
//--------------------------------------------------------------------------------------

void RenderScene_GL( void )		// Draw on back-buffer without swap
{
	// Clear Back & Depth Buffers
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

				
		for( int i=0 ; i<NUM_OBJECT ; i++ )
		{
			glUseProgram( myGLObj[i].shaderProgram );	// Select Shader Program for Obj #n
				myGLObj[i].Update_Shader(  );			// Update Shader Uniforms and Other variables

			glBindVertexArray( myGLObj[i].VAO );	// Bind VAO for Obj #n
				glDrawElements(GL_TRIANGLES, (GLsizei)myGLObj[i].numIndices, GL_UNSIGNED_INT, 0);
		}	


		// UnBind VAOs
		glBindVertexArray(0);


//	glfwSwapBuffers(window);	//	Swap is done by GLFW elsewhere --> main.cpp

}



//--------------------------------------------------------------------------------------
// Clean up GL objects we've created
//--------------------------------------------------------------------------------------

void Clean_GL( void )
{
	printf( "Clean OpenGL...\n" );

	delete [] myGLObj;
}




