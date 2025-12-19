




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


///////////////  Robot Arm Joint Rotation  ///////////////////////////////////////////

// 관절 회전 각도 (라디안)
static float joint1_angle = 0.0f;	// 첫 번째 관절 (Q/E)
static float joint2_angle = 0.0f;	// 두 번째 관절 (Z/C)

const float JOINT_ROTATION_SPEED = 0.05f;	// 회전 속도

// 관절 각도 getter
float Get_Joint1_Angle( void ) { return joint1_angle; }
float Get_Joint2_Angle( void ) { return joint2_angle; }

// 관절 회전 함수 (키 입력에서 호출)
void Rotate_Joint1( float direction ) { joint1_angle += direction * JOINT_ROTATION_SPEED; }
void Rotate_Joint2( float direction ) { joint2_angle += direction * JOINT_ROTATION_SPEED; }


// 로봇팔 World Matrix 계산 (계층적 변환)
// 큐브 크기: 1x1x1 기준, 링크 길이를 고려하여 연결

// Link1 (Base) - ArcBall로 전체 회전
mat4 Get_Link1_WorldMatrix( void )
{
	return drag_rotation;	// ArcBall 회전만 적용
}

// Link2 (Joint1) - Link1에 연결, Q/E로 회전
mat4 Get_Link2_WorldMatrix( void )
{
	mat4 base = Get_Link1_WorldMatrix();

	// Link1 오른쪽 끝(관절 위치)으로 이동 → 회전 → Link2 중심으로 이동
	mat4 toJoint = translate( mat4(1.0f), vec3(0.5f, 0.0f, 0.0f) );	// Link1 반쪽 (관절 위치)
	mat4 jointRot = rotate( mat4(1.0f), joint1_angle, vec3(0.0f, 0.0f, 1.0f) );	// Z축 회전
	mat4 toCenter = translate( mat4(1.0f), vec3(0.5f, 0.0f, 0.0f) );	// Link2 반쪽 (중심으로)

	return base * toJoint * jointRot * toCenter;
}

// Link3 (Joint2) - Link2에 연결, Z/C로 회전
mat4 Get_Link3_WorldMatrix( void )
{
	mat4 base = Get_Link1_WorldMatrix();

	// Link1 → Joint1 → Link2 → Joint2 → Link3 중심
	mat4 toJoint1 = translate( mat4(1.0f), vec3(0.5f, 0.0f, 0.0f) );	// Link1 반쪽
	mat4 joint1Rot = rotate( mat4(1.0f), joint1_angle, vec3(0.0f, 0.0f, 1.0f) );
	mat4 toJoint2 = translate( mat4(1.0f), vec3(1.0f, 0.0f, 0.0f) );	// Link2 전체 (Joint2 위치)
	mat4 joint2Rot = rotate( mat4(1.0f), joint2_angle, vec3(0.0f, 0.0f, 1.0f) );
	mat4 toCenter = translate( mat4(1.0f), vec3(0.5f, 0.0f, 0.0f) );	// Link3 반쪽

	return base * toJoint1 * joint1Rot * toJoint2 * joint2Rot * toCenter;
}


// For DX (DirectX용 행렬 변환)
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


// DX용 Link Matrix getter 함수들
void Fill_Link1_Matrix( float f[16] )
{
	mat4 m = Get_Link1_WorldMatrix();
	const float *pSource = (const float*)value_ptr(m);
	for (int i = 0; i < 16; ++i) f[i] = pSource[i];
}

void Fill_Link2_Matrix( float f[16] )
{
	mat4 m = Get_Link2_WorldMatrix();
	const float *pSource = (const float*)value_ptr(m);
	for (int i = 0; i < 16; ++i) f[i] = pSource[i];
}

void Fill_Link3_Matrix( float f[16] )
{
	mat4 m = Get_Link3_WorldMatrix();
	const float *pSource = (const float*)value_ptr(m);
	for (int i = 0; i < 16; ++i) f[i] = pSource[i];
}