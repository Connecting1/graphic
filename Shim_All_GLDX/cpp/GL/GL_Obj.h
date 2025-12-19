

#include "./GLAD/glad.h"	// This is GL Object so we use OpenGL

#include "../GO_Mesh.h"	// this includes GLM headers & GAMEOBJECT class




class GLOBJ : public GAMEOBJECT
{
public:

	GLuint shaderProgram = 0;

	GLuint VAO = 0;
	GLuint VBO = 0, EBO = 0;

	GLuint texture = 0;

	GLuint UBO = 0;
	

	GLOBJ(){}
	~GLOBJ()	
	{		
		glDeleteProgram( shaderProgram );

		glDeleteVertexArrays( 1, &VAO );
		glDeleteBuffers( 1, &VBO );	// As long as VAO is referencing VBO, this is maintained in memory despite of early deletion...
		glDeleteBuffers( 1, &EBO );	// BUT it is recommended not to delete buffers until all things are done...

		glDeleteBuffers(1, &UBO);

		glDeleteTextures( 1, &texture );
	}


	void Setup_V_Buffers_from_Mesh( MESH* mesh );	// Set VAO, VBO, EBO from loaded MESH

	void Setup_Shader( const char *vs_file, const char *tex_file );

	void Update_Shader( void );
	
};


