//
//  GraphicObject3D.cpp
//
//  Created by Jean-Yves Hervé on 2024-10-29.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include "glPlatform.h"
#include "GraphicObject3D.h"

using namespace std;
using namespace csc406;

bool GraphicObject3D::drawReferenceFrames_ = false;
unsigned int GraphicObject3D::count_ = 0;
unsigned int GraphicObject3D::liveCount_ = 0;
//
const Pose Pose::NULL_POSE{0.f, 0.f, 0.f, 0.f, 0.f, 0.f};
//
const Vector3D Vector3D::NULL_VECT3D{0.0f, 0.0f, 0.0f};
const Material Material::DEFAULT_MAT{0.6f, 0.8f, 0.6f, 1.f,
									 0.2f, 0.3f, 0.2f, 1.f,
									 0.6f, 0.8f, 0.6f, 1.f,
									 0.1f, 0.4f, 0.1f, 1.f, 1.0f};
const TransformationMatrix TransformationMatrix::identityMatrix{1.0f, 0.0f, 0.0f, 0.0f,
																0.0f, 1.0f, 0.0f, 0.0f,
																0.0f, 0.0f, 1.0f, 0.0f,
																0.0f, 0.0f, 0.0f, 0.0f};

GraphicObject3D::GraphicObject3D(const Pose& pose,
								 const Vector3D& vel,
								 const Vector3D& angVel)
	:	pose_{pose},
		velocity_{vel},
		angularVelocity_{angVel},
		material_{Material::DEFAULT_MAT},
		parent_{nullptr},
		worldTransfMat_{nullptr},
		cameraTransfMat_{nullptr},
		matrixIsUpToDate_{false},
		index_{count_++}
{
	liveCount_++;
}

GraphicObject3D::~GraphicObject3D()
{
	liveCount_--;
}

void GraphicObject3D::update(float dt)
{
	pose_.Tx += velocity_.vXYZ[0]*dt;
	pose_.Ty += velocity_.vXYZ[1]*dt;
	pose_.Tz += velocity_.vXYZ[2]*dt;
	pose_.Roll += angularVelocity_.vXYZ[2]*dt;
	pose_.Pitch += angularVelocity_.vXYZ[0]*dt;
	pose_.Yaw += angularVelocity_.vXYZ[1]*dt;
	
	//	Should we update the transformation matrix???
	matrixIsUpToDate_ = false;
}

void GraphicObject3D::draw() const
{
	glPushMatrix();

	glTranslatef(pose_.Tx, pose_.Ty, pose_.Tz);
	glRotatef(pose_.Roll * RAD_TO_DEG, 0.f, 0.f, 1.f);
	glRotatef(pose_.Yaw * RAD_TO_DEG, 0.f, 1.f, 0.f);
	glRotatef(pose_.Pitch * RAD_TO_DEG, 1.f, 0.f, 0.f);
	
	drawReferenceFrame();
	
	draw_();
	
	glPopMatrix();
}

void GraphicObject3D::setVelocity(const Vector3D& vel)
{
	velocity_.sXYZ = vel.sXYZ;
}
void GraphicObject3D::setAngularVelocity(const Vector3D& angVel)
{
	angularVelocity_.sXYZ = angVel.sXYZ;
}


#if 0
//--------------------------------------
#pragma mark -
#pragma mark Setters and getters
//--------------------------------------
#endif
		
const Pose& GraphicObject3D::getPose() const
{
	return pose_;
}

unsigned int GraphicObject3D::getBaseCount()
{
	return count_;
}

unsigned int GraphicObject3D::getBaseLiveCount()
{
	return liveCount_;
}

const Material& GraphicObject3D::getMaterial() const
{
	return material_;
}

void GraphicObject3D::setMaterial(const Material& mat)
{
	material_ = mat;
}

void GraphicObject3D::setMaterial(GLfloat ambRed, GLfloat ambGreen, GLfloat ambBlue,
						 GLfloat difRed, GLfloat difGreen, GLfloat difBlue,
						 GLfloat specRed, GLfloat specGreen, GLfloat specBlue,
						 GLfloat emitRed, GLfloat emitGren, GLfloat emitBlue,
						 GLfloat shine)
{
	material_ = {ambRed, ambGreen, ambBlue, 1.0f,
				 difRed, difGreen, difBlue, 1.0f,
				 specRed, specGreen, specBlue, 1.0f,
				 emitRed, emitGren, emitBlue, 1.0f,
				 shine};
}

void GraphicObject3D::setPose(const Pose& pose)
{
	pose_ = pose;
		
}

TransformationMatrix GraphicObject3D::getTransformationMatrix(RefType type) const
{
	//	Object's transformation matrix in its own frame is identity matrix
	if (type == RefType::OBJECT_REF)
		return TransformationMatrix::identityMatrix;

	shared_ptr<TransformationMatrix>& matrix = (type == RefType::CAMERA_REF) ?
					cameraTransfMat_ :  worldTransfMat_;
	
	if (!matrixIsUpToDate_)
	{
		if (matrix == nullptr)
		{
			matrix = make_shared<TransformationMatrix>();
		}
		#if MATRIX_COMPUTATION_MODE == USE_GL_MATRIX_COMPUTATIONS
			glMatrixMode(GL_MODELVIEW);
			glLoadIdentity();
	
			//	If we want a transformation relative to the camera, we have to
			//	apply first the camera--->world transformation first
			if (type == RefType::CAMERA_REF)
				cameraToWorld();
			
			//	For objects that are part of a complex graphic object, we first apply
			//	the parent's tranformation
			if (parent_ != nullptr)
			{
				TransformationMatrix parentMat = getParent()->getTransformationMatrix(type);
				glMultMatrixf(parentMat.glMat);
			}

			//	Finally move to the object
			glTranslatef(pose_.Tx, pose_.Ty, pose_.Tz);
			//	And capture the transformation matrix
			glGetFloatv(GL_MODELVIEW_MATRIX, matrix->glMat);
			
		#else
			#error own matrix computation mode not implemented yet
			return TransformationMatrix::identityMatrix;
		#endif
	}
	
	return *matrix;
}



#if 0
//---------------------------------------------
#pragma mark -
#pragma mark Free utility functions
//---------------------------------------------
#endif

//	Draws the three axes of the local reference frame
void csc406::drawReferenceFrame()
{
	//	should be computed so that things scale well
	static const float  MIN_PT = -0.1f,
						MAX_PT = 0.5f;
	
	if (referenceFramesAreDrawn())
	{
		glLineWidth(2.0f);
		glBegin(GL_LINES);
			//	X --> red.
			setCurrentRenderingMaterial(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f);
			glVertex3f(MIN_PT, 0.0f, 0.0f);
			glVertex3f(MAX_PT, 0.0f, 0.0f);
			//	Y --> green
			setCurrentRenderingMaterial(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);
			glVertex3f(0.0f, MIN_PT, 0.0f);
			glVertex3f(0.0f, MAX_PT, 0.0f);
			//	Z --> blue
			setCurrentRenderingMaterial(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
			glVertex3f(0.0f, 0.0f, MIN_PT);
			glVertex3f(0.0f, 0.0f, MAX_PT);
		glEnd();
		glLineWidth(1.0f);
	}
}

bool csc406::referenceFramesAreDrawn()
{
	return GraphicObject3D::drawReferenceFrames_;
}

void  csc406::setDrawReferenceFrames(bool draw)
{
	GraphicObject3D::drawReferenceFrames_ = draw;
}

//	 Allows to define the reflectance properties of the current object's material
void csc406::setCurrentRenderingMaterial(GLfloat ambRed, GLfloat ambGreen, GLfloat ambBlue,
				 GLfloat difRed, GLfloat difGreen, GLfloat difBlue,
				 GLfloat specRed, GLfloat specGreen, GLfloat specBlue,
				 GLfloat emitRed, GLfloat emitGreen, GLfloat emitBlue,
				 GLfloat shine)
{
	GLfloat ambient[4] = {ambRed, ambGreen, ambBlue, 1.f};
	GLfloat diffuse[4] = {difRed, difGreen, difBlue, 1.f};
	GLfloat specular[4] = {specRed, specGreen, specBlue, 1.f};
	GLfloat emission[4] = {emitRed, emitGreen, emitBlue, 1.f};
	glMaterialfv(GL_FRONT, GL_AMBIENT, ambient);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, diffuse);
	glMaterialfv(GL_FRONT, GL_SPECULAR, specular);
	glMaterialfv(GL_FRONT, GL_EMISSION, emission);
	glMaterialf(GL_FRONT, GL_SHININESS, shine * 128.f);
}


void csc406::setCurrentRenderingMaterial(const Material& mat)
{
	glMaterialfv(GL_FRONT, GL_AMBIENT, mat.vMaterial);
	glMaterialfv(GL_FRONT, GL_DIFFUSE, mat.vMaterial+4);
	glMaterialfv(GL_FRONT, GL_SPECULAR, mat.vMaterial+8);
	glMaterialfv(GL_FRONT, GL_EMISSION, mat.vMaterial+12);
	glMaterialf(GL_FRONT, GL_SHININESS, mat.vMaterial[16] * 128.f);
}

#if 0
//--------------------------------------
#pragma mark -
#pragma mark Free functions
//--------------------------------------
#endif
		
//	Move from the camera to the world reference frame:  Start from the camera and apply
//	a series of transformations to end up in the world reference frame, where the drawing
//	will take place
void csc406::cameraToWorld(float tx, float ty, float tz,
							float roll, float pitch, float yaw)
{
	glTranslatef(tx, ty, tz);
	glRotatef(roll, 0.0f, 0.0f, 1.0f);
	glRotatef(yaw, 0.0f, 1.0f, 0.0f);
	glRotatef(pitch, 1.0f, 0.0f, 0.0f);
}

void csc406::cameraToWorld(const Pose& pose)
{
	glTranslatef(pose.Tx, pose.Ty, pose.Tz);
	glRotatef(pose.Roll, 0.0f, 0.0f, 1.0f);
	glRotatef(pose.Yaw, 0.0f, 1.0f, 0.0f);
	glRotatef(pose.Pitch, 1.0f, 0.0f, 0.0f);
}

//	Move from the world to the camera reference frame.  Simply apply in reverse
//	order the opposite of the camera-to-world transformation
void csc406::worldToCamera(float tx, float ty, float tz,
							float roll, float pitch, float yaw)
{
	glRotatef(-pitch, 1.0f, 0.0f, 0.0f);
	glRotatef(-yaw, 0.0f, 1.0f, 0.0f);
	glRotatef(-roll, 0.0f, 0.0f, 1.0f);
	glTranslatef(-tx, -ty, -tz);
}

void csc406::worldToCamera(const Pose& pose)
{
	glLoadIdentity();
	glRotatef(-pose.Pitch, 1.0f, 0.0f, 0.0f);
	glRotatef(-pose.Yaw, 0.0f, 1.0f, 0.0f);
	glRotatef(-pose.Roll, 0.0f, 0.0f, 1.0f);
	glTranslatef(-pose.Tx, -pose.Ty, -pose.Tz);
}
