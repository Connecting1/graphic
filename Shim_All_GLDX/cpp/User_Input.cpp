




// change view-z by mouse wheel
static float camPos[3] = {0.0f, 0.0f, 30.0f};
float* Get_Camera_Pos( void ){	return camPos;	}

void On_Wheel_Scroll( double yoffset )
{
	camPos[2] -= (float)yoffset*2.0f;
}




void GL_Change_Aspect_Ratio( int , int );
void DX_Change_Aspect_Ratio( int , int );

void On_Window_Resize( bool IS_DX, int width, int height )
{
	if( IS_DX )	DX_Change_Aspect_Ratio( width , height );
	else		GL_Change_Aspect_Ratio( width , height );
}







///////////////  Generating World Matrix by ArcBall Rotation using GLM ///////////////////////////////////////////

#include "./glm/glm.hpp"
#include "./glm/gtc/matrix_transform.hpp"

using namespace glm;


vec2 drag_start(0.0f);		// cursor position when button pressed

// roation by left-click dragging
mat4 model_rotation(1.0f);	// previous rotation before drag (memorizes the result of previous drag session)
mat4 drag_rotation(1.0f);	// total rotation by adding current drag session

// translation by right-click dragging
mat4 model_translation(1.0f);
mat4 drag_translation(1.0f);




void On_Mouse_Button_Press( bool is_left, double xpos, double ypos )
{	
	drag_start = vec2(xpos, ypos);	// cursor position when button pressed (drag start)
}

void On_Mouse_Button_Release( bool is_left )
{
	if( is_left )	model_rotation = drag_rotation;		// Memorize final orientation after drag session is finished
	else			model_rotation = drag_translation;
}


// when cursor is moving with button pressed (dragging not hovering)
void On_Cursor_Move( bool IS_DX , bool is_left, double xpos, double ypos )
{
					
	// drag in screen space
	vec2 drag_vec = vec2( xpos - drag_start.x , drag_start.y - ypos );	// y-coord is flipped to match viewport coordinates
	float dragLen = length(drag_vec);


	mat4 view_matrix(1.0f);						// currently camera orientation is same as world coord. (no cam rotation)
	mat3 inv_viewMat = inverse(mat3(view_matrix));	// This has to be done if camera moves		

	if( is_left )
	{
		vec3 rot_axis = inv_viewMat * normalize( vec3( -drag_vec.y, drag_vec.x, 0.0f )  );

		float angle = (dragLen / 800.0f) * 1.5707963f;	// Let's assume dragging 800 units = 90 degrees rotation...
		if( IS_DX )	angle = -angle;	// Left-hand coordinate system for DX
	
		drag_rotation = rotate(mat4(1.0f), angle, rot_axis) * model_rotation;	// (current rotation) x (prev roation)

	}
	else	// INCOMPLETE !! --> drag with right button (here tries to translate something...)
	{
		float dist = dragLen * 0.01f;
		vec2 transVec = normalize(drag_vec) * dist;

		drag_translation = translate( mat4(1.0f),  vec3(transVec,0.0f) ) * model_translation;
	}


//	drag_rotation = drag_translation * drag_rotation;	// if use translation

}



// For GL
mat4 Get_ArcBall( void ){	return drag_rotation;	}

// For DX
#include "./glm/gtc/type_ptr.hpp"
void Fill_Drag_Rotation( float f[16] )
{
	const float *pSource = (const float*)value_ptr(drag_rotation);

	for (int i = 0; i < 16; ++i )	f[i] = pSource[i];
}





#include <time.h>
#define ULONGLONG	unsigned long long

float Get_My_Time(void)
{
	// Update our time
	static float t = 0.0f;

		static ULONGLONG timeStart = 0;
		ULONGLONG timeCur = clock();	//GetTickCount64();
		
		if (timeStart == 0)		timeStart = timeCur;

		t = (timeCur - timeStart) / 1000.0f;	// ms --> sec
	

	return t;
}