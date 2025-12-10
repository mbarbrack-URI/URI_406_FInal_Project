/*==================================================================================+
#																					#
#	File:		main_v1.cpp	 														#
#																					#
#	This small program creates, renders, and picks basic 3D objects.						#
#																					#
#-----------------------------------------------------------------------------------#
#	Author:			jean-yves herve', Dept of CS, U. of Rhode Island				#
#																					#
#	Date Creation:	Fall 2025														#
#																					#
+==================================================================================*/

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstdio>
//
#include "glPlatform.h"
#include <GL/glut.h>
#include <GL/glu.h>
#include <GL/gl.h>
#include "common.h"
#include "Sphere3D.h"
#include "Terrain3D.h"
#include "Quad3D.h"
#include "Hemisphere3D.h"
#include "Cylinder3D.h"
#include "Triangle3D.h"
#include "Box3D.h"
#include "ComplexGraphicObject3D.h"

using namespace std;
using namespace csc406;

#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Custom data types
//---------------------------------------------
#endif

enum class CameraType
{
	ORTHOGRAPHIC_CAMERA = 0,
	PERSPECTIVE_CAMERA
};

#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Prototypes for local functions
//---------------------------------------------
#endif

void readModel();
void setupCamera();
void myDisplayFunc();
void myResizeFunc(int w, int h);
void myMouseFunc(int b, int s, int x, int y);
void mySpecialKeyFunc(int key, int x, int y);
void myKeyboard(unsigned char c, int x, int y);
void myTimerFunc(int dt);
void createSomeObjects();
void myInit();

#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Globals
//---------------------------------------------
#endif

//	Used for orthographic camera
const float X_MIN = -2.f, X_MAX = 2.f,
			Y_MIN = -2.f, Y_MAX = 2.f;

const string MODEL_FILE_PATH = "house-with-door.obj";

//	Last week, I setup my camera to coincide with a real physical
//	CCTV camera (albeit of an old generation security-level kind).
//	This week, I do it the other way around and specify the desired
//	vertical field of view.
float		FOV = 50.f;				//	vertical field of view (in degree).
float		nearZ = 0.5f,			//	depth clipping planes
			farZ = 30.0f,
			focalLength;			//	computed when window gets resized
//
//float		c2wRoll = 30.f,			//	Roll, pitch, yaw, and translation (Tx, Ty, Tz)
//			c2wPitch = -20.f,			//	  of the Camera--> World transformation
//			c2wYaw = 10.f,
float		c2wRoll = 0.f,			//	Roll, pitch, yaw, and translation (Tx, Ty, Tz)
			c2wPitch = 0.f,			//	  of the Camera--> World transformation
			c2wYaw = 0.f,
			c2wTx = 1.0f,
			c2wTy = 1.0f,
			c2wTz = -5.f;
//
const float coordIncr = 0.1f,		//	increments for object RPY angles
			angleIncr = 0.035f;		//	radian increments for object RPY angles
			//
bool		smoothShading = true,
			wireframeMode = false,
			animate = true,
			light0Switch = true,
			light1Switch = true,
			drawReferenceFrames = true;

int			winWidth = 1200, winHeight = 900;
CameraType 	camType = CameraType::PERSPECTIVE_CAMERA;

vector<shared_ptr<GraphicObject3D> > objList;
vector<bool> isSelected;


#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Picking utility functions
//---------------------------------------------
#endif


void csc406::cameraToWorld()
{
	cameraToWorld(c2wTx, c2wTy, c2wTz, c2wRoll, c2wPitch, c2wYaw);
}

void csc406::worldToCamera()
{
	worldToCamera(c2wTx, c2wTy, c2wTz, c2wRoll, c2wPitch, c2wYaw);
}

Ray3D computeCameraRay(int ix, int iy)
{
	//	We have the same scaling factor along the x and y directions
	GLfloat ux = ix - 0.5f*winWidth,
			uy = 0.5f*winHeight - iy,
			uz = -focalLength;

	GLfloat un = sqrtf(ux*ux + uy*uy + uz*uz);
	Ray3D ray = {RefType::CAMERA_REF, Point3D{0.f, 0.f, 0.f}, Vector3D{ux/un, uy/un, uz/un}};
	return ray;
}

//Ray3D computeWorldRay(int ix, int iy)
//{
//	//	We have the same scaling factor along the x and y directions
//	GLfloat ux = ix - 0.5f*winWidth,
//			uy = 0.5f*winHeight - iy,
//			uz = -foc;
//	//	Multiply the vector by worldToCamera, to put it in world reference
//	//	frame
//	float wux = worldToCamMat[0][0]*ux + worldToCamMat[0][1]*uy + worldToCamMat[0][2]*uz;
//	float wuy = worldToCamMat[1][0]*ux + worldToCamMat[1][1]*uy + worldToCamMat[1][2]*uz;
//	float wuz = worldToCamMat[2][0]*ux + worldToCamMat[2][1]*uy + worldToCamMat[2][2]*uz;
//	
//	GLfloat wun = sqrtf(wux*wux + wuy*wuy + wuz*wuz);
//	Vector3D wu{wux/wun, wuy/wun, wuz/wun};
//	Point3D camCenter{worldToCamMat[0][3], worldToCamMat[1][3], worldToCamMat[2][3]};
//	Ray3D ray = {RayType::WORLD_REF, camCenter, wu};
//	return ray;
//}


#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Callback functions
//---------------------------------------------
#endif

//	This is the function that does the actual scene drawing
//
void myDisplayFunc(void)
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glPushMatrix();

	//	Move from the camera to the world reference frame
	glLoadIdentity();
	cameraToWorld(c2wTx, c2wTy, c2wTz, c2wRoll, c2wPitch, c2wYaw);
	
	//	Now I am in the world reference frame.
	//	I draw axes so that we can see what the local frame looks like.
	drawReferenceFrame();
	
	//	save world reference frame
	glPushMatrix();

	//	draw the scene
	for (auto k=0; k<objList.size(); k++)
	{
		objList[k]->draw();
		if (isSelected[k])
		{
			objList[k]->setMaterial(1.f, 0.f, 0.f,
									1.f, 0.f, 0.f,
									0.f, 0.f, 0.f,
									.5f, 0.f, 0.f,
									0.f);
		}
		else
		{
			objList[k]->setMaterial(Material::DEFAULT_MAT);
		}
	}
	
	//	back to world reference frame
	glPopMatrix();
	
	//	back to camera reference frame
	glPopMatrix();

	//	We were drawing into the back buffer, now it should be brought
	//	to the forefront.
	glutSwapBuffers();
}

//	This callback function is called when the window is resized
//	(generally by the user of the application).
//
void myResizeFunc(int w, int h)
{
	//	update projection transformations
	glViewport(0, 0, w, h);
	
	//	When it's done, request a refresh of the display
	glutPostRedisplay();
}


//	This function is called when a mouse event occurs.  This event, of type s
//	(up, down, dragged, etc.), occurs on a particular button of the mouse.
//
void myMouseFunc(int b, int s, int ix, int iy)
{
	switch (b)
	{
		case GLUT_LEFT_BUTTON:
			if (s == GLUT_DOWN)
			{
				Ray3D ray = computeCameraRay(ix, iy);
				//	Iterate over all objects, to see if we hit one
				for (auto k=0; k<objList.size(); k++)
				{
					if (objList[k]->rayHits(ray))
						isSelected[k] = !isSelected[k];
				}
			}
			break;
			
		default:
			break;
	}
}

//	This callback function is called when a keyboard event occurs
//
void myKeyboardFunc(unsigned char c, int ix, int iy)
{
	switch (c)
	{
		case 27:
			exit(0);
			break;
			
		//-----------------------------------
		//	Toggles on/off model animation
		//-----------------------------------
		case ' ':
			animate = !animate;
			break;
			
		//-----------------------------------
		//	Toggles on/off wireframe mode
		//-----------------------------------
		case 'w':
		case 'W':
			wireframeMode = !wireframeMode;
			if(wireframeMode)
			{
				glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
			}
			else
			{
				glPolygonMode(GL_FRONT, GL_FILL);
			}
			glutPostRedisplay();
			break;
			
		//-----------------------------------
		//	Toggles on/off the Smooth/Flat shading model
		//-----------------------------------
		case 's':
		case 'S':
			smoothShading = !smoothShading;
			if (smoothShading)
				glShadeModel(GL_SMOOTH);
			else
				glShadeModel(GL_FLAT);

			glutPostRedisplay();
			break;

		case 'f':
		case 'F':
			setDrawReferenceFrames(!referenceFramesAreDrawn());
			break;

		//----------------------
		//	Camera type
		//----------------------
		case 'p':
		case 'P':
			camType = CameraType::PERSPECTIVE_CAMERA;
			setupCamera();
			break;

		case 'o':
		case 'O':
			camType = CameraType::ORTHOGRAPHIC_CAMERA;
			setupCamera();
			break;

		//--------------------------------
		//	Near and far clipping planes
		//--------------------------------
		case 'y':
		case 'Y':
			nearZ *= 0.9f;
			setupCamera();
			cout << "nearZ = " << nearZ << endl;
			break;

		case 'h':
		case 'H':
			nearZ *= 1.1f;
			setupCamera();
			cout << "nearZ = " << nearZ << endl;
			break;
			
		case 'u':
		case 'U':
			farZ *= 0.9f;
			setupCamera();
			cout << "nearZ = " << farZ << endl;
			break;

		case 'j':
		case 'J':
			farZ *= 1.1f;
			setupCamera();
			cout << "nearZ = " << farZ << endl;
			break;
			
		//----------------------
		//	Object translation
		//----------------------
//		case '[': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx - coordIncr, pose.Ty, pose.Tz,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;
//		case ']': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx + coordIncr, pose.Ty, pose.Tz,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;
//		case ';': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty - coordIncr, pose.Tz,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;
//		case '\'': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty + coordIncr, pose.Tz,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;
//		case ',': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz - coordIncr,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;
//		case '.': {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz + coordIncr,
//							 pose.Roll, pose.Pitch, pose.Yaw});
//			}
//			break;

		//---------------
		//	Lighting
		//---------------
		case '0':
			light0Switch = !light0Switch;
			if (light0Switch) {
			  glEnable(GL_LIGHT0);
			} else {
			  glDisable(GL_LIGHT0);
			}
			break;
			
		case '1':
			light1Switch = !light1Switch;
			if (light1Switch) {
			  glEnable(GL_LIGHT1);
			} else {
			  glDisable(GL_LIGHT1);
			}
			break;
			
		default:
			break;
	}
}

void mySpecialKeyFunc(int key, int x, int y)
{
//	switch (key)
//	{
//		case GLUT_KEY_LEFT: {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz,
//							  pose.Roll, pose.Pitch, pose.Yaw + angleIncr});
//			}
//			break;
//			
//		case GLUT_KEY_RIGHT: {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz,
//							  pose.Roll, pose.Pitch, pose.Yaw - angleIncr});
//			}
//			break;
//			
//		case GLUT_KEY_UP: {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz,
//							  pose.Roll, pose.Pitch - angleIncr, pose.Yaw});
//			}
//			break;
//			
//		case GLUT_KEY_DOWN: {
//			const Pose& pose = obj->getPose();
//			obj->setPose(Pose{pose.Tx, pose.Ty, pose.Tz,
//							  pose.Roll, pose.Pitch + angleIncr, pose.Yaw});
//			}
//			break;
//			
//		default:
//			break;
//	}
	glutPostRedisplay();
}

//	This function is called after (at least) the specified time has ellapsed
//	since it was last "primed" (pushed back on the queue).
//
void myTimerFunc(int dt)
{
	//	Set up next timer event
	glutTimerFunc(10, myTimerFunc, 0);

	//	At each tick, I just increment the value of theta.s
	if (animate)
	{
	}
	
	glutPostRedisplay();
}

#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Setup and main
//---------------------------------------------
#endif

void createSomeObjects()
{
//	obj = make_shared<Terrain3D>(pose, 11, 12, -2.0, 2.0, 0.0, 4.0, 0.0, 0.2f);
//	obj = make_shared<Hemisphere3D>(pose, 16, 32, 2.0f);
//	obj = make_shared<Box3D>(pose, 8, 10, 12, 2.0f, 1.0f, 3.0f);
//	obj = make_shared<Quad3D>(pose, 8, 10, -2.0f, 1.0f, -1.f, 1.f);
//	shared_ptr<ComplexGraphicObject3D> complex = make_shared<ComplexGraphicObject3D>(pose);
//	complex->addPart(make_shared<Cylinder3D>(Pose{0,0,0,0,0,0}, 16, 32, 2.0f, 2.0f, 3.f, false));
//	complex->addPart(make_shared<Hemisphere3D>(Pose{0,0,3.0f,0,0,0}, 32, 64, 2.0f));
//	obj = complex;

	//-------------------------------
	//	A few spheres
	//-------------------------------
//	objList.push_back(make_shared<Sphere3D>(Pose{-1.f, 4.f, -4.f,
//												 0.f, M_PI/2.f,0},
//											16, 32, 1.0f));
//	isSelected.push_back(false);
//
//	objList.push_back(make_shared<Sphere3D>(Pose{1.5f, -1.f, -7.f,
//												 0.f, M_PI/2.f,0},
//											16, 32, 1.0f));
//	isSelected.push_back(false);
//
//	objList.push_back(make_shared<Sphere3D>(Pose{2.5f, -3.f, -10.f,
//												 0.f, M_PI/2.f,0},
//											16, 32, 1.0f));
//	isSelected.push_back(false);
//
//	objList.push_back(make_shared<Sphere3D>(Pose{-6.5f, -5.f, -12.f,
//												 0.f, M_PI/2.f,0},
//											16, 32, 1.0f));
//	isSelected.push_back(false);
//
//	objList.push_back(make_shared<Sphere3D>(Pose{-6.5f, 6.f, -15.f,
//												 0.f, M_PI/2.f,0},
//											16, 32, 1.0f));
//	isSelected.push_back(false);
//
	//-------------------------------
	//	A few cylinders
	//-------------------------------
	objList.push_back(make_shared<Cylinder3D>(Pose{0.f, -2.f, -0.f,
												   0.f, 0.f,0},
											  16, 32, 0.2f, 0.5f, 1.0f, true));
	isSelected.push_back(false);

	objList.push_back(make_shared<Cylinder3D>(Pose{-3.5f, 6.f, -12.f,
												   0.f, -M_PI/4.f,0},
											  16, 32, 1.0f, 1.5f, 2.0f, true));
	isSelected.push_back(false);

	objList.push_back(make_shared<Cylinder3D>(Pose{2.5f, 2.f, -8.f,
												   0.f, -3*M_PI/5.f,0},
											  16, 32, 1.0f, 1.5f, 2.0f, true));
	isSelected.push_back(false);

	objList.push_back(make_shared<Cylinder3D>(Pose{8.5f, 6.f, -17.f,
												   0.f, M_PI/6.f,0},
											  16, 32, 1.5f, 1.0f, 3.0f, true));
	isSelected.push_back(false);

	//	A few Triangles
	objList.push_back(make_shared<Triangle3D>(Pose{-4.5f, 6.f, -17.f,
												   0.f, M_PI/6.f,0},
											  Point3D{-1.0f, -1.f, 0.f},
											  Point3D{1.f, -1.f, 0.f},
											  Point3D{0.f, 1.f, 0.f}));
	isSelected.push_back(false);
	
	objList.push_back(make_shared<Triangle3D>(Pose{-6.5f, -2.f, -18.f,
												   0.f, M_PI/6.f, 0.f},
											  Point3D{-1.0f, -1.f, 0.f},
											  Point3D{1.f, -1.f, 0.f},
											  Point3D{0.f, 1.f, 0.f}));
	isSelected.push_back(false);

	objList.push_back(make_shared<Triangle3D>(Pose{-6.5f, -4.f, -18.f,
												   1.0f, M_PI/6.f, 1.f},
											  Point3D{-1.1f, -1.f, 0.1f},
											  Point3D{1.1f, -1.f, 0.f},
											  Point3D{0.2f, 1.f, -0.1f}));
	isSelected.push_back(false);

}
void myInit(void)
{
//	GLfloat		light0Ambient[] = {0.5f, 0.5f, 0.5f, 1.0f};
	GLfloat		light0Diffuse[] = {0.8f, 0.8f, 0.8f, 1.0f};	//	white
	GLfloat		light0Position[] = {-3.0f, 3.0f, 1.0f, 1.0f};
//	GLfloat		light1Ambient[] = {0.1f, 0.1f, 0.1f, 1.0f};
	GLfloat		light1Diffuse[] = {0.8f, 1.0f, 0.8f, 1.0f};	// greenish
	GLfloat		light1Position[] = {8.0f, 5.0f, 2.0f, 1.0f};

//	GLfloat		lmodel_ambient[] = {0.2f, 0.2f, 0.2f, 1.0f};
//	GLfloat		local_view[] = {0.0f};

	glMatrixMode( GL_PROJECTION );
	glEnable(GL_CULL_FACE);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_LIGHTING);

	glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1);

//	glLightfv(GL_LIGHT0, GL_AMBIENT, light0Ambient);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diffuse);
	glLightfv(GL_LIGHT0, GL_POSITION, light0Position);
//	glLightf(GL_LIGHT0, GL_CONSTANT_ATTENUATION, 0.6);
//	glLightf(GL_LIGHT0, GL_LINEAR_ATTENUATION, 0.15);

//	glLightfv(GL_LIGHT1, GL_AMBIENT, light1Ambient);
	glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diffuse);
	glLightfv(GL_LIGHT1, GL_POSITION, light1Position);

//	glLightModelfv(GL_LIGHT_MODEL_AMBIENT, lmodel_ambient);
//	glLightModelfv(GL_LIGHT_MODEL_LOCAL_VIEWER, local_view);
	glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, 1);

	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHT1);

	glFrontFace(GL_CCW);
	glEnable(GL_AUTO_NORMAL);

	//	It's preferable to normalize normal vector in the application.  This statement
	//	asks OpenGL to do re-normalize normals at each rendering, which is a significant
	//	performance hit.
	glEnable(GL_NORMALIZE);
	
	if (wireframeMode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	else
		glPolygonMode(GL_FRONT, GL_FILL);
	
	if (smoothShading)
		glShadeModel(GL_SMOOTH);
	else
		glShadeModel(GL_FLAT);
	
	//	 replaces the gluOrtho2D call.
	setupCamera();

	createSomeObjects();
}

void setupCamera(void)
{
	if (camType == CameraType::PERSPECTIVE_CAMERA)
	{
		float FOVxy = static_cast<float>(winWidth) / winHeight;
		focalLength = winHeight / (2.f * tanf(DEG_TO_RAD*FOV/2.f));
		glMatrixMode( GL_PROJECTION );
		glLoadIdentity();
		gluPerspective(FOV, FOVxy, nearZ, farZ);
		glMatrixMode( GL_MODELVIEW );
	}
	else	//	ORTHOGRAPHIC_CAMERA
	{
		glMatrixMode(GL_PROJECTION);
		glLoadIdentity();
		glOrtho(X_MIN, X_MAX, Y_MIN, Y_MAX, nearZ, farZ);
		glMatrixMode( GL_MODELVIEW );
	}
}


int main(int argc, char** argv)
{
	//	Initialize glut and create a new window
	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
	glutInitWindowSize(winWidth, winHeight);
	glutInitWindowPosition(100, 40);
	glutCreateWindow("3D Graphic objects Demo");
	glViewport(0, 0, winWidth, winHeight);
	// make the background BLACK
	glClearColor(0.0, 0.0, 0.0, 1.0);
	
	//	set up the callbacks
	glutDisplayFunc(myDisplayFunc);
	glutReshapeFunc(myResizeFunc);
	glutMouseFunc(myMouseFunc);
	glutKeyboardFunc(myKeyboardFunc);
	glutSpecialFunc(mySpecialKeyFunc);
	glutTimerFunc(10, myTimerFunc, 0);
	
	//	Now we can do application-level
	myInit();

	//	Now we enter the main loop of the program and to a large extend
	//	"loose control" over its execution.  The callback functions that 
	//	we set up earlier will be called when the corresponding event
	//	occurs
	glutMainLoop();
	
	//	This will never be executed (the exit point will be in one of the
	//	call back functions).
	return 0;
}
