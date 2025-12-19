

#include "./GL_Obj.h"	// This already has GLAD, GLM, MESH and <vector> included

#include <iostream>		// for displaying shader build status in debug console






//////////// Load Shader & Compile for gl-Programs /////////////////////////////////////////////////////////////////////////////

void Check_Shader_Compile_Error( GLuint vs_ID , GLuint fs_ID , GLuint program_ID )
{
	GLint Result = GL_FALSE;
	int InfoLogLength;


	printf( "Vertex Shader Compile Status\t---> " );

	glGetShaderiv(vs_ID, GL_COMPILE_STATUS, &Result);
	glGetShaderiv(vs_ID, GL_INFO_LOG_LENGTH, &InfoLogLength);

	if ( InfoLogLength > 0 )
	{
		printf( "Error!\n" );
		std::vector<char> VertexShaderErrorMessage(InfoLogLength+1);
		glGetShaderInfoLog(vs_ID, InfoLogLength, NULL, &VertexShaderErrorMessage[0]);
		printf("%s\n", &VertexShaderErrorMessage[0]);
	}
	else
	{
		printf( "Done!\n" );
	}


	
	printf( "Fragment Shader Compile Status  ---> " );

	glGetShaderiv(fs_ID, GL_COMPILE_STATUS, &Result);
	glGetShaderiv(fs_ID, GL_INFO_LOG_LENGTH, &InfoLogLength);

	if ( InfoLogLength > 0 )
	{
		printf( "Error!\n" );
		std::vector<char> FragmentShaderErrorMessage(InfoLogLength+1);
		glGetShaderInfoLog(fs_ID, InfoLogLength, NULL, &FragmentShaderErrorMessage[0]);
		printf("%s\n", &FragmentShaderErrorMessage[0]);
	}
	else
	{
		printf( "Done!\n" );
	}


	
	printf( "Program Link Status\t\t---> " );
	
	glGetProgramiv(program_ID, GL_LINK_STATUS, &Result);
	glGetProgramiv(program_ID, GL_INFO_LOG_LENGTH, &InfoLogLength);

	if ( InfoLogLength > 0 )
	{
		printf( "Error!\n" );
		std::vector<char> ProgramErrorMessage(InfoLogLength+1);
		glGetProgramInfoLog(program_ID, InfoLogLength, NULL, &ProgramErrorMessage[0]);
		printf("%s\n", &ProgramErrorMessage[0]);
	}
	else
	{
		printf( "Done!\n\n" );
	}

}



#include <fstream>
#include <string>

std::string Read_File_String(const char *filePath)
{	
	std::ifstream fileStream(filePath, std::ios::in);	// constructor: mode: in --> read mode

	if (!fileStream.is_open()) 
	{
		std::cerr << "Could not read file " << filePath << ". File does not exist." << std::endl;
		return "";
	}

	
	std::string code;

	std::string line = "";
	while (!fileStream.eof()) {
		std::getline(fileStream, line);
		code.append(line + "\n");
	}

	fileStream.close();

	return code;
}








GLuint Create_and_Bind_UBO( GLuint );

void GL_Setup_Textures( GLuint &m_Texture , const char *filename );


void GLOBJ::Setup_Shader( const char* shader_file, const char* tex_file )
{
    // 1) ���� ���̴� ���� �ϳ��� �д´� (VS+FS ���� �ڵ�)
    std::string shader_string = Read_File_String(shader_file);
    const char* shader_src = shader_string.c_str();

    // 2) Vertex Shader ����
    GLuint vs_ID = glCreateShader(GL_VERTEX_SHADER);

    // prefix: version + VERTEX_SHADER define -- C/C++ ���ڿ� ���ͷ� �ڵ� ����
    const char* vs_prefix = "#version 460 core\n"
							"#define VERTEX_SHADER\n";

    const GLchar* vs_srcs[] = { vs_prefix, shader_src };
    glShaderSource(vs_ID, 2, vs_srcs, nullptr);		// prefix�� ������ 2�� ���ڿ��� �ٿ���
    glCompileShader(vs_ID);

    // 3) Fragment Shader ����
    GLuint fs_ID = glCreateShader(GL_FRAGMENT_SHADER);

    const char* fs_prefix = "#version 460 core\n"
							"#define FRAGMENT_SHADER\n";

    const GLchar* fs_srcs[] = { fs_prefix, shader_src };
    glShaderSource(fs_ID, 2, fs_srcs, nullptr);
    glCompileShader(fs_ID);

    // 4) Program ��ũ
    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vs_ID);
    glAttachShader(shaderProgram, fs_ID);
    glLinkProgram(shaderProgram);

    // 5) ���� üũ (���� �Լ� ����)
    Check_Shader_Compile_Error(vs_ID, fs_ID, shaderProgram);

    // 6) Shader object�� Program�� �پ����� ����
    glDeleteShader(vs_ID);
    glDeleteShader(fs_ID);

    // 7) UBO ���� �� shaderProgram�� ���ε�
    //    (�տ��� ���� Create_and_Bind_UBO(program) �״�� ����)
    this->UBO = Create_and_Bind_UBO(this->shaderProgram);

    // 8) �ؽ�ó �ε�
    if (tex_file)	GL_Setup_Textures(this->texture, tex_file);
}




/////////// IN LOOP Shader Update ///////////////////////////////////////////////////////////////////////////////

#include "../glm/gtc/matrix_transform.hpp"

using namespace glm;

mat4 g_ProjectionMatrix;

// Set ProjMat & Viewport from window width & height
// Used for Wnd size change (GLFW_UI.cpp) and after Init_GL()
void GL_Change_Aspect_Ratio( int width , int height )
{
	float FoV = radians(45.0f);
	float near = 0.1f;
	float far = 200.0f;
	float AR = (float)width / (float)height;

	g_ProjectionMatrix  = perspective( FoV, AR, near, far );

	glViewport(0, 0, width, height);

	printf( "Frame Buffer Size %dx%d\n" , width , height );
}











float Get_My_Time(void);	// Defined in GLFW_UI.cpp for common usage...

// World Matrix for the object that self-rotates autonomously
mat4 Orbit_Motion( void )
{
	float time = Get_My_Time();	//Get_DX_Time();

	mat4 rotMat   = rotate	 ( mat4(1.0f) , time , vec3(0.0f,1.0f,0.0f) );
	mat4 scaleMat = scale	 ( mat4(1.0f) , vec3( 0.1f, 0.2f, 0.1f )	);
	mat4 transMat = translate( mat4(1.0f) , vec3( 15.0f, 7.0f, 0.0f )   );

	return rotMat * transMat * scaleMat;
}






// GLSL�� CB_InLoop �� std140 ��Ģ�� ���� CPU-side ����ü
struct alignas(16) UBO_InLoop
{
    glm::mat4 MVP;				// mat4 (64 byte)

    glm::mat4 worldMat;			// mat4 (64 byte)

	// Light & Camera world positions
    glm::vec3 LightPos_World;
    int _pad0;					// vec3 + float = 16 byte

    glm::vec3 CameraPos_World;
    int _pad1;					// 16 byte

	// inverse transpose of L matrix
    glm::mat4 litMat;			// mat4 (64 byte)

	// Flag
    int is_Tex_Global = 0;		// 4 byte
    int is_Light = 0;			// 4 byte
    int _pad2[2];				// 8 byte �� ��ü 16 byte ����
};

static_assert(sizeof(UBO_InLoop) % 16 == 0, "UBO size must be 16x byte aligned");

GLuint Create_and_Bind_UBO( GLuint program )
{
	// 1) UBO ����
    GLuint ubo = 0;
    glGenBuffers(1, &ubo);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(UBO_InLoop), nullptr, GL_DYNAMIC_DRAW);
    glBindBuffer(GL_UNIFORM_BUFFER, 0);

    // 2) UBO �� binding point 0 ���� ����
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);

    // 3) shader program �� uniform block "CB_InLoop" �� binding=0 �� ��Ī
	const char *bname = "UBO_InLoop";
    GLuint blockIndex = glGetUniformBlockIndex(program, bname);

    if (blockIndex == GL_INVALID_INDEX)	printf("Error: %s uniform block not found in program!\n", bname );
    else 
        glUniformBlockBinding( program, blockIndex, 0 );    

    return ubo;   // ���� �������� ������Ʈ�� �� �ʿ��ϹǷ� ��ȯ
}




// Common for all Objects and Shaders !!
float* Get_Camera_Pos( void );	// Defined in GLFW_UI.cpp for common usage...

void GL_Send_Shader_MVP_Matrices( UBO_InLoop &cb , mat4 WorldMatrix )
{
	float* cam = Get_Camera_Pos();
	mat4 ViewMatrix = lookAt(	vec3( cam[0], cam[1], cam[2] ),	// cam pos
								vec3( 0.0f, 0.0f, 0.0f	),		// At
								vec3( 0.0f, 1.0f, 0.0f	)	);	// Up
	
	cb.MVP = g_ProjectionMatrix * ViewMatrix * WorldMatrix;
}




// for lightPos in global scene (actually moving with an object in this example)
static vec4 g_lightPos = vec4(0.0f, 0.0f, 0.0f, 1.0f);


mat4 Get_ArcBall( void );	// World Matrix for the object controlled by ArcBall in User_Input.cpp

// 로봇팔 Link World Matrix getter (User_Input.cpp에서 정의)
mat4 Get_Link1_WorldMatrix( void );
mat4 Get_Link2_WorldMatrix( void );
mat4 Get_Link3_WorldMatrix( void );

void GLOBJ::Update_Shader( void )
{

	mat4 WorldMatrix = mat4(1.0);

	// Motion Type
	switch( motionKind )
	{
		case WMTYPE::ORBIT:
			WorldMatrix = Orbit_Motion( );
			g_lightPos =  WorldMatrix * vec4(0.0f, 0.0f, 0.0f, 1.0f);	// for moving light pos
		break;

		case WMTYPE::ARCBALL:		WorldMatrix = Get_ArcBall();		break;

		case WMTYPE::JOINT1:		WorldMatrix = Get_Link2_WorldMatrix();	break;	// Link2 = Joint1

		case WMTYPE::JOINT2:		WorldMatrix = Get_Link3_WorldMatrix();	break;	// Link3 = Joint2
	}

		
	UBO_InLoop cbuf{};

	// Select shader inside...
	cbuf.is_Light = (int)this->renderKind;

	cbuf.is_Tex_Global = ((int)this->texture > 0) ? 1 : 0;


	GL_Send_Shader_MVP_Matrices( cbuf , WorldMatrix );


	if( this->renderKind != VSTYPE::COLOR_ONLY )
	{
		cbuf.worldMat = WorldMatrix;

		// inverse-transpose of world-L matrix for vertex normal world transform
		cbuf.litMat = mat4( transpose( inverse( mat3( WorldMatrix ) ) ) );

		// light world pos (vec3)
		cbuf.LightPos_World = vec3( g_lightPos );

		// camera world pos (vec3)
		float* cam = Get_Camera_Pos();
		cbuf.CameraPos_World = vec3( cam[0] , cam[1] , cam[2] );


		// This may go at initialise if does not change
		// Bind our texture in Texture Unit 0
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, this->texture);	// Use this texture resource

		// Set our "myTextureSampler" sampler to use Texture Unit 0
		glUniform1i( glGetUniformLocation(this->shaderProgram, "TextureMap") , 0 );
	}


	// Send Ubuf data to shader
	// Bind this->UBO
	glBindBuffer( GL_UNIFORM_BUFFER, this->UBO );
		// ���ε��� ������ 0�� �����º��� sizeof(UBO_InLoop) ��ŭ�� &cbuf �������� ���
		glBufferSubData( GL_UNIFORM_BUFFER, 0, sizeof(UBO_InLoop), &cbuf);
		// uniform buffer binding slot 0�� (layout(std140, binding = 0)) �� this->UBO�� �ȴ´�
		glBindBufferBase( GL_UNIFORM_BUFFER, 0, this->UBO );
	// UnBind: this->UBO
	glBindBuffer( GL_UNIFORM_BUFFER, 0 );

}

