
#include "GO_Mesh.h"



/////////////////////////////// Loading OBJ ///////////////////////////////////////

#include <string>
#include <stdio.h>

using namespace glm;

unsigned int MESH::Load_OBJ( const char * filePath )
{
	printf("Loading OBJ file: \"%s\" ---> ", filePath );

	// First data read from the file before manipulation (rd_ --> read)
	std::vector<unsigned int> rd_pos_Idxs, rd_uv_Idxs, rd_norm_Idxs;
	std::vector<vec3> rd_poss;
	std::vector<vec2> rd_uvs;
	std::vector<vec3> rd_norms;
	std::vector<vec4> rd_cols;	// Newly added attrib for vertex color


	FILE *file = fopen(filePath, "r");
	if (file == NULL) 
	{
		printf("Impossible to open the file !\n");
		return -1;
	}


	while (1) 
	{

		char lineHeader[10];
		// read the first word of the line (v, vt, vc, f, etc. )
		int res = fscanf(file, "%s", lineHeader);
		if (res == EOF)	break; // EOF = End Of File. Quit the loop.


		// else : parse lineHeader

		if (strcmp(lineHeader, "v") == 0) 
		{
			vec3 vertex;
			fscanf(file, "%f %f %f\n", &vertex.x, &vertex.y, &vertex.z);
			rd_poss.push_back(vertex);
		}
		else if (strcmp(lineHeader, "vt") == 0) 
		{
			vec2 uv;
			fscanf(file, "%f %f\n", &uv.x, &uv.y);
		
			// Invert V coordinate since we will only use DDS texture, which are inverted. 
			// Remove if you want to use TGA or BMP loaders.
			uv.y = -uv.y;

			rd_uvs.push_back(uv);
		}
		else if (strcmp(lineHeader, "vn") == 0) 
		{
			vec3 normal;
			fscanf(file, "%f %f %f\n", &normal.x, &normal.y, &normal.z);
			normal = normalize( normal );
			rd_norms.push_back(normal);
		}
		else if (strcmp(lineHeader, "vc") == 0)		// vertex color added by Y.S.Shim - 2021.09.28
		{
			vec4 col;
			float r,g,b,a;
			fscanf(file, "%f %f %f %f\n", &r, &g, &b, &a );
			col = vec4(r,g,b,a);
			
			rd_cols.push_back(col);
		}
		else if (strcmp(lineHeader, "f") == 0) 
		{
			std::string vertex1, vertex2, vertex3;
			unsigned int vertexIndex[3], uvIndex[3], normalIndex[3];
			int matches = fscanf(file, "%d/%d/%d %d/%d/%d %d/%d/%d\n",	&vertexIndex[0], &uvIndex[0], &normalIndex[0], 
																		&vertexIndex[1], &uvIndex[1], &normalIndex[1], 
																		&vertexIndex[2], &uvIndex[2], &normalIndex[2]  );
			// Currently index for color is same as that of position index
			// Can change later into quadruple inc color: f/f/f/f
			if (matches != 9) 
			{
				printf("File can't be read by our simple parser :-( Try exporting with other options\n");
				fclose(file);
				return -1;
			}

			rd_pos_Idxs.push_back(vertexIndex[0]);
			rd_pos_Idxs.push_back(vertexIndex[1]);
			rd_pos_Idxs.push_back(vertexIndex[2]);

			rd_uv_Idxs.push_back(uvIndex[0]);
			rd_uv_Idxs.push_back(uvIndex[1]);
			rd_uv_Idxs.push_back(uvIndex[2]);

			rd_norm_Idxs.push_back(normalIndex[0]);
			rd_norm_Idxs.push_back(normalIndex[1]);
			rd_norm_Idxs.push_back(normalIndex[2]);
		}
		else 
		{
			// Other tags: Probably a comment, eat up the rest of the line
			char dummy_Buffer[1000];
			fgets(dummy_Buffer, 1000, file);	// long enough (1000 bytes) to read off an entire line
		}

	}


	
	// Here we rearrange mesh data into triangle-list 
	// --> expanding data to have redundant vertices, especially for the mismatch between number of vertices and normals

	// Re-Arrange Attributes & Indices
	std::vector<vec3> tmp_pos;
	std::vector<vec3> tmp_norms;
	std::vector<vec2> tmp_uvs;
	std::vector<vec4> tmp_cols;

	// For each vertex of each triangle
	for (unsigned int i = 0 ; i < rd_pos_Idxs.size() ; i++ )
	{
		// Get the indices of its attributes (OBJ file uses index starting from 1)
		unsigned int pi = rd_pos_Idxs[i] - 1;
		unsigned int ui = rd_uv_Idxs[i] - 1;
		unsigned int ni = rd_norm_Idxs[i] - 1;
				
		// Get the attributes thanks to the index
		tmp_pos.push_back( rd_poss[pi] );
		
		if( rd_norms.size() )	tmp_norms.push_back( rd_norms[ni] );
		
		if( rd_uvs.size() )		tmp_uvs.push_back( rd_uvs[ui] );
				
		if( rd_cols.size() )	tmp_cols.push_back( rd_cols[pi] );	// color index is same as position index
		

		this->indices.push_back(i);
	}


	// Finally put into MESH class member variables
	unsigned int num_vert = (unsigned int)tmp_pos.size();
	for (unsigned int v = 0; v < num_vert; v += 3) // 삼각형 단위
	{
		// 삼각형의 세 꼭짓점
		glm::vec3 p0 = tmp_pos[v+0];
		glm::vec3 p1 = tmp_pos[v+1];
		glm::vec3 p2 = tmp_pos[v+2];

		// Flat normal 계산 (외적)
		glm::vec3 nFlat = glm::normalize(glm::cross(p1 - p0, p2 - p0));

		for (unsigned int k = 0; k < 3; ++k)
		{
			VERTEX vtx;
			vtx.Position = tmp_pos[v+k];

			// Smooth normal (OBJ에서 제공)
			if (rd_norms.size()) vtx.Normal = tmp_norms[v+k];
			else                 vtx.Normal = nFlat; // 없으면 flat normal을 대체 사용

			// Flat normal (삼각형 기반)
			vtx.NormalFlat = nFlat;

			if (rd_uvs.size())  vtx.TexCoord = tmp_uvs[v+k];
			if (rd_cols.size()) vtx.Color    = tmp_cols[v+k];
			else                vtx.Color    = glm::vec4(1,1,1,1); // 기본값

			this->vertices.push_back(vtx);
		}
	}

	


	fclose(file);

	printf( "Done!\n\n" );

	return indices.size();	// return size for using Render() Loop

}


