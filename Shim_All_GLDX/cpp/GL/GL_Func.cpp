

#include "./GL_Obj.h"	// this include MESH class



////////////   V Buffers   /////////////////////////////////////////////////

void Set_Loaded_Mesh_GL( MESH* mesh, float *vdata, int NUM_VTX )
{
	int cc = 0;

	// Position
	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		vdata[cc] = mesh->vertices[n].Position.x;	cc++;
		vdata[cc] = mesh->vertices[n].Position.y;	cc++;
		vdata[cc] = mesh->vertices[n].Position.z;	cc++;
	}
		
	// Normal
	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		vdata[cc] = mesh->vertices[n].Normal.x;	cc++;
		vdata[cc] = mesh->vertices[n].Normal.y;	cc++;
		vdata[cc] = mesh->vertices[n].Normal.z;	cc++;
	}

	// Normal-Flat
	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		vdata[cc] = mesh->vertices[n].NormalFlat.x;	cc++;
		vdata[cc] = mesh->vertices[n].NormalFlat.y;	cc++;
		vdata[cc] = mesh->vertices[n].NormalFlat.z;	cc++;
	}

	// TexCoord
	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		vdata[cc] = mesh->vertices[n].TexCoord.x;	cc++;
		vdata[cc] = mesh->vertices[n].TexCoord.y;	cc++;
	}

	// Color
	for( int n=0 ; n<NUM_VTX ; n++ )
	{
		vdata[cc] = mesh->vertices[n].Color.r;	cc++;
		vdata[cc] = mesh->vertices[n].Color.g;	cc++;
		vdata[cc] = mesh->vertices[n].Color.b;	cc++;
		vdata[cc] = mesh->vertices[n].Color.a;	cc++;
	}
}


void GLOBJ::Setup_V_Buffers_from_Mesh( MESH* mesh )		// Fill the member variables of: GLOBJ::{VAO, VBO, EBO}
{
	this->numIndices = mesh->indices.size();	// this info is necessary in Render Loop

		
	glGenVertexArrays(1, &VAO);		glGenBuffers(1, &VBO);		glGenBuffers(1, &EBO);

  
	int NUM_VTX = mesh->vertices.size();

    glBindVertexArray(VAO);	// Vertex Array Object for holding reference of VBO's & EBO's

		
		// Index Buffer (EBO) for above VAO
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh->indices.size() * sizeof(unsigned int), &mesh->indices[0], GL_STATIC_DRAW);
    

		// Vertex Buffer (VBO) -- Set Attrib & Fill data
		glBindBuffer(GL_ARRAY_BUFFER, VBO);

			// Input layout indices in Vertex Shader (Let all different shaders keep this layout indexing rule...)
			int pos_slot = 0;
			int nom_slot = 1;
			int nfl_slot = 2;
			int tex_slot = 3;
			int col_slot = 4;
			

			// Array Layout
			// [ ... pos ... | ... norm ... | ... normFlat ... | ... tex ... | ... col ... ]

			int vOffset = 0;	// Offset (accumulated with new attrib)
	
			// positions			
			glEnableVertexAttribArray(pos_slot);	
			glVertexAttribPointer(pos_slot, 3, GL_FLOAT, GL_FALSE, sizeof(GL_FLOAT)*3, (void*)(sizeof(float)*vOffset) );
			vOffset += NUM_VTX * 3;
									
			// normals
			glEnableVertexAttribArray(nom_slot);	
			glVertexAttribPointer(nom_slot, 3, GL_FLOAT, GL_FALSE, sizeof(GL_FLOAT)*3, (void*)(sizeof(float)*vOffset) );
			vOffset += NUM_VTX * 3;

			// normal-Flat
			glEnableVertexAttribArray(nfl_slot);
			glVertexAttribPointer(nfl_slot, 3, GL_FLOAT, GL_FALSE, sizeof(GL_FLOAT)*3, (void*)(sizeof(float)*vOffset) );
			vOffset += NUM_VTX * 3;

			// texture coords					
			glEnableVertexAttribArray(tex_slot);
			glVertexAttribPointer(tex_slot, 2, GL_FLOAT, GL_FALSE, sizeof(GL_FLOAT)*2, (void*)(sizeof(float)*vOffset) );
			vOffset += NUM_VTX * 2;

			// colors			
			glEnableVertexAttribArray(col_slot);	
			glVertexAttribPointer(col_slot, 4, GL_FLOAT, GL_FALSE, sizeof(GL_FLOAT)*4, (void*)(sizeof(float)*vOffset) );
			vOffset += NUM_VTX * 4;
			
			// More Attrib can be added here ... 



			// Prepare a big single buffer in Host memory which will be copied to GPU memory
			// An object can change between multiple shading, despite of some memory inefficiency
			float *vdata = (float*)malloc( sizeof(float) * (NUM_VTX*15) );	// enough to contain all five attributes

			Set_Loaded_Mesh_GL( mesh, vdata, NUM_VTX );

			int total_f_num = vOffset;
			glBufferData(GL_ARRAY_BUFFER, sizeof(float)*total_f_num, vdata, GL_STATIC_DRAW);

			free( vdata );
							

    glBindVertexArray(0);	// Unbind VAO


}







//////////// Load Textures (this is called at Setup_Shader() ///////////////////////////////////////////

// for texture
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"	// header-only library like glm (cOoL !!)

void GL_Setup_Textures( GLuint &m_Texture , const char *filename )
{
	glGenTextures(1, &m_Texture);
	glBindTexture(GL_TEXTURE_2D, m_Texture);


	int width, height, nrChannels;
	unsigned char *data = stbi_load( filename , &width, &height, &nrChannels, 0);	
																 // original channel numbers, required(desired) channels 

	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);	
	
	stbi_image_free(data);	



//	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
//	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	// Currently not using MipMap
//	glGenerateMipmap(GL_TEXTURE_2D);
//	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);	

}


