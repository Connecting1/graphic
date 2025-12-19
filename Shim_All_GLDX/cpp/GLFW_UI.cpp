
#include <iostream>

#include "./GLFW/glfw3.h"

using namespace std;




void error_callback(int error, const char* description)
{
	printf("Error: %s\n", description);
}


// 로봇팔 관절 회전 함수 (User_Input.cpp에서 정의)
void Rotate_Joint1( float direction );
void Rotate_Joint2( float direction );

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if ( key == GLFW_KEY_ESCAPE && action == GLFW_PRESS )		glfwSetWindowShouldClose(window, GLFW_TRUE);

	// 로봇팔 관절 회전 키 입력 (PRESS 또는 REPEAT일 때 반응)
	if ( action == GLFW_PRESS || action == GLFW_REPEAT )
	{
		switch( key )
		{
			case GLFW_KEY_Q:	// Joint1 +방향 회전
				Rotate_Joint1( 1.0f );
				cout << "Joint1 rotate +\n";
				break;
			case GLFW_KEY_E:	// Joint1 -방향 회전
				Rotate_Joint1( -1.0f );
				cout << "Joint1 rotate -\n";
				break;
			case GLFW_KEY_Z:	// Joint2 +방향 회전
				Rotate_Joint2( 1.0f );
				cout << "Joint2 rotate +\n";
				break;
			case GLFW_KEY_C:	// Joint2 -방향 회전
				Rotate_Joint2( -1.0f );
				cout << "Joint2 rotate -\n";
				break;
		}
	}
}




void On_Mouse_Button_Press( bool is_left, double xpos, double ypos );
void On_Mouse_Button_Release( bool is_left );

static bool IS_PRESS = false;
static bool IS_LEFT = true;

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{

//	if ( (button==GLFW_MOUSE_BUTTON_LEFT)  ||  (button==GLFW_MOUSE_BUTTON_RIGHT)  )

	if ( button <= GLFW_MOUSE_BUTTON_RIGHT )	// if any button (left or right) is in action
	{
		IS_LEFT = (button == GLFW_MOUSE_BUTTON_LEFT) ? true : false;

		switch( action )
		{
			case GLFW_PRESS:

				IS_PRESS = true;				
				IS_LEFT ? cout << "Left button pressed\n" : cout << "Right button pressed\n";

				double xpos, ypos;
				glfwGetCursorPos(window, &xpos, &ypos);
				On_Mouse_Button_Press( IS_LEFT, xpos, ypos );
	
			break;


			case GLFW_RELEASE:

				IS_PRESS = false;
				IS_LEFT ? cout << "Left button released!\n" : cout << "Right button released!\n";

				On_Mouse_Button_Release( IS_LEFT );
	
			break;
		}

	}


}



static bool IS_DX = false;		// Set by main.cpp --> Create_GLFW_Wnd_and_CallBacks( bool is_dx )

void On_Cursor_Move( bool IS_DX , bool is_left, double xpos, double ypos );

// when cursor is moving (regardless button pressed)
void cursor_position_callback( GLFWwindow* window, double xpos, double ypos )
{
	// Console Message
	char str[20];
	strcpy( str , IS_PRESS ? "Drag: " : "Hover:" );

	printf( "%s %4.0lf, %4.0lf\n" , str , xpos , ypos );

	cout << "\33[2K"; //line clear
	cout << "\x1b[A"; //up line (ESC [ A) must be support VT100 escape seq

	// Proceed only when button pressed (when dragging, not hovering)
	if ( IS_PRESS )	On_Cursor_Move( IS_DX, IS_LEFT, xpos, ypos );
}



// change view-z by mouse wheel
void On_Wheel_Scroll( double yoffset );

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	cout << "Scroll mouse wheel: " << xoffset << ", " << yoffset << "\n";

	On_Wheel_Scroll( yoffset );
}



void On_Window_Resize( bool IS_DX, int width, int height );

void framebuffer_size_callback( GLFWwindow* window, int width, int height )
{
	cout << "Window size changed to: " << width << "x" << height << "\n";

	On_Window_Resize( IS_DX, width, height );
}




GLFWwindow* win = NULL;

// To completely separate GL from GLFW @ GL_Main.cpp
void Get_GLFW_Wnd_Size( int* width, int* height ){	glfwGetFramebufferSize(win, width, height);	}


// Create a window
GLFWwindow* Init_GLFW( bool is_dx )
{
	cout << "Initialising GLFW and Callback Functions...\n\n";


	IS_DX = is_dx;
	
	if( !glfwInit() )	exit(EXIT_FAILURE);

	if( IS_DX )	
	{
		glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	}
	else
	{
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	}

	
	win = glfwCreateWindow(640, 480, "Simple GL-DX example", NULL, NULL);

    if (!win)
    {
        glfwTerminate();
        exit(EXIT_FAILURE);
    }


	// All CallBack Functions
	glfwSetErrorCallback			( error_callback );	
	glfwSetKeyCallback				( win , key_callback );
	glfwSetMouseButtonCallback		( win , mouse_button_callback );
	glfwSetCursorPosCallback		( win , cursor_position_callback );
	glfwSetScrollCallback			( win , scroll_callback	);
	
	glfwSetFramebufferSizeCallback( win , framebuffer_size_callback );


	if( !IS_DX )
	{
		// glfw windows to GL context
		glfwMakeContextCurrent(win);

		// V-Sync: 0/1 --> framerate goes approx 60/750 Hz
		glfwSwapInterval(1);
	}
	

	return win;

}




void Clear_GLFW( void )
{
	printf( "Clear GLFW...\n" );

	glfwDestroyWindow(win);
  
    glfwTerminate();
    exit(EXIT_SUCCESS);
}



