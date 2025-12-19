
#ifndef GAMEOBJECT_H
#define GAMEOBJECT_H



enum class VSTYPE
{
	COLOR_ONLY,
	PHONG,
	COOK_TORRANCE,
	FLAT
};

enum class WMTYPE
{
	ORBIT,
	ARCBALL
};


class GAMEOBJECT
{
public:

	unsigned int numIndices;	// number of triangle * 3

	VSTYPE renderKind;
	WMTYPE motionKind;

	GAMEOBJECT(){}
	~GAMEOBJECT(){}

	void Select_Shader_Types( VSTYPE vKind, WMTYPE mKind )
	{
		renderKind = vKind;
		motionKind = mKind;
	}
	
};



/// Just for Loading Mesh File (But using GLM) ////////////////////////

#include "./glm/glm.hpp"

struct VERTEX 
{
    glm::vec3 Position;
    glm::vec3 Normal;
	glm::vec3 NormalFlat;
	glm::vec2 TexCoord;
	glm::vec4 Color;
};




#include <vector>

class MESH
{
public:
	// Common for mesh data
	std::vector<VERTEX> vertices;
	std::vector<unsigned int> indices;
	
		
	// this should be later lecture
	unsigned int Load_OBJ( const char *path );

	MESH(){ }
	~MESH(){ }

};







#endif