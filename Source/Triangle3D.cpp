//
//  Triangle.cpp
//
//  Created by Jean-Yves Hervé on 2025-11-25.
//

#include <iostream>
#include "Triangle3D.h"

using namespace std;
using namespace csc406;

unsigned int Triangle3D::count_ = 0;
unsigned int Triangle3D::liveCount_ = 0;

Triangle3D::Triangle3D(const Pose& pose,
					   const csc406::Point3D& v1, const csc406::Point3D& v2, const csc406::Point3D& v3,
					   const Vector3D& vel, const Vector3D& angVel)
:	GraphicObject3D(pose, vel, angVel),
	v1_(v1),
	v2_(v2),
	v3_(v3),
	index_(count_++)
{
	liveCount_++;
}

Triangle3D::~Triangle3D()
{
	liveCount_--;
}

void Triangle3D::draw_() const
{
	setCurrentRenderingMaterial(getMaterial());
	glNormal3f(0.f, 0.f, 1.f);
	glBegin(GL_POLYGON);
	glVertex3fv(v1_.vXYZ);
	glVertex3fv(v2_.vXYZ);
	glVertex3fv(v3_.vXYZ);
	glEnd();
}

bool Triangle3D::rayHits(const Ray3D& ray) const
{
	bool isHit = false;

	switch (ray.type)
	{
		case RefType::CAMERA_REF: {

			TransformationMatrix matrix = getTransformationMatrix(RefType::CAMERA_REF);

			#if MATRIX_COMPUTATION_MODE == USE_GL_MATRIX_COMPUTATIONS
				GLfloat A[16];
				glMatrixMode(GL_MODELVIEW);
				glLoadIdentity();
		
				//	move to the triangle's reference frame
				glMultMatrixf(matrix.glMat);

				// get coordinates of v1 relative to the camera frame
				glPushMatrix();
				glTranslatef(v1_.sXYZ.X, v1_.sXYZ.Y, v1_.sXYZ.Z);
				glGetFloatv(GL_MODELVIEW_MATRIX, A);
				float x1 = A[12], y1 = A[13], z1 = A[14];
				glPopMatrix();

				// get coordinates of v2 relative to the camera frame
				glPushMatrix();
				glTranslatef(v2_.sXYZ.X, v2_.sXYZ.Y, v2_.sXYZ.Z);
				glGetFloatv(GL_MODELVIEW_MATRIX, A);
				float x2 = A[12], y2 = A[13], z2 = A[14];
				glPopMatrix();

				// get coordinates of v3 relative to the camera frame
				glPushMatrix();
				glTranslatef(v3_.sXYZ.X, v3_.sXYZ.Y, v3_.sXYZ.Z);
				glGetFloatv(GL_MODELVIEW_MATRIX, A);
				float x3 = A[12], y3 = A[13], z3 = A[14];
				glPopMatrix();

				//	Now get the coefficients of the SLE
				//		[a   b]   [α]   [e]
				//		[     ] . [ ] = [ ]
				//		[c   d]   [β]   [g]
				const Vector3D& rayVect = ray.direction;
				float ux = rayVect.sXYZ.X, uy = rayVect.sXYZ.Y, uz = rayVect.sXYZ.Z;
				float a = (x2 - x1 - ux*(z2-z1)/uz);
				float b	 = (x3 - x1 - ux*(z3-z1)/uz);
				float c = (y2 - y1 - uy*(z2-z1)/uz);
				float d	 = (y3 - y1 - uy*(z3-z1)/uz);
				//
				float xa = 0.f, ya = 0.f, za = 0.f;
				float e = xa - x1 + ux * (z1 - za)/uz;
				float g = ya - y1 + uy * (z1 - za)/uz;
				
				float det = b*c - a*d;
				float alpha = (b*g - d*e)/det;
				float beta = (c*e - a*g)/det;
				
				isHit = (alpha >=0.f && beta > 0.f && (alpha+beta) <= 1.0f);
				
			#else
				#error not open for business yet
			#endif

			}
		break;
		
		case RefType::WORLD_REF:
			cout << "WORLD_REF ray case not handled yet" << endl;
			exit(100);
			break;

		case RefType::OBJECT_REF:
			cout << "OBJECT_REF ray case not handled yet" << endl;
			exit(100);
			break;
	
	}
	
	return isHit;
}


