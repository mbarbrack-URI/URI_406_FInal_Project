//
//  Cylinder3D.cpp
//
//  Created by Jean-Yves Hervé on 2024-11-06.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include <iostream>
#include "Cylinder3D.h"

using namespace std;
using namespace csc406;

unsigned int Cylinder3D::count_ = 0;
unsigned int Cylinder3D::liveCount_ = 0;

Cylinder3D::Cylinder3D(const Pose& pose, unsigned int numRows, unsigned int numCols,
					 float radX, float radY, float length,
					 bool isClosed,
					 const Vector3D& vel, const Vector3D& angVel)
:	GraphicObject3D(pose, vel, angVel),
	radiusX_{radX},
	radiusY_{radY},
	length_{length},
	isClosed_{isClosed},
	index_{count_++}
{
	liveCount_++;
	
	float zStep = length / (numRows-1);
	
	//	I store my mesh as a stack of rings
	//		outer index:  Z index
	//		inner index:  angle index
	vector<Vector3D> singleVertRow(numCols, Vector3D::NULL_VECT3D);
	vertex_ = vector<vector<Vector3D> >(numRows, singleVertRow);
	//	Vertex normals:  One normal vector for each vertex
	vertNormal_ = vector<Vector3D>(numCols, Vector3D::NULL_VECT3D);
	for (unsigned int j=0; j<numCols; j++)
	{
		float angle = 2.0f * j * M_PI / numCols,
			  ca = cosf(angle), sa = sinf(angle);
		
		// vertex
		for (unsigned int i=0; i<numRows; i++)
		{
			vertex_[i][j] = Point3D{radX*ca, radY*sa, i*zStep};
		}
		
		// normal
		float nX = -radiusY_*ca, nY = -radiusX_*sa;
		float n = sqrtf(nX*nX + nY*nY);
		vertNormal_[j] = Vector3D{nX/n, nY/n, 0.f};
	}
}

Cylinder3D::~Cylinder3D()
{
	liveCount_--;
}

void Cylinder3D::draw_() const
{
	setCurrentRenderingMaterial(getMaterial());

	//	draw as a stack of rings
	for (unsigned int i=0; i<vertex_.size()-1; i++)
	{
		// draws the i-th ring
		glBegin(GL_TRIANGLE_STRIP);
		for (unsigned int j=0; j<vertex_[0].size(); j++)
		{
			glNormal3fv(vertNormal_[j].vXYZ);
			glVertex3fv(vertex_[i+1][j].vXYZ);
			glNormal3fv(vertNormal_[j].vXYZ);
			glVertex3fv(vertex_[i][j].vXYZ);
		}
		//	close the ring
		glVertex3fv(vertex_[i+1][0].vXYZ);
		glVertex3fv(vertex_[i][0].vXYZ);
		glEnd();
	}
	if (isClosed_)
	{
		//	bottom face
		glNormal3f(0.0f, 0.0f, -1.0f);
		glBegin(GL_TRIANGLE_FAN);
		glVertex3f(0.f, 0.f, 0.f);
		size_t lastJ = vertex_[0].size()-1;
		glVertex3fv(vertex_[0][0].vXYZ);
		for (size_t j=0, invJ=lastJ; j<vertex_[0].size() ; j++, invJ--)
		{
			glVertex3fv(vertex_[0][invJ].vXYZ);
		}
		//	and close the face by putting back the first vertex
		glVertex3fv(vertex_[0][lastJ].vXYZ);
		glEnd();


		//	top face
		glNormal3f(0.0f, 0.0f, +1.0f);
		glBegin(GL_TRIANGLE_FAN);
		glVertex3f(0.f, 0.f, length_);
		size_t lastI = vertex_.size() - 1;

		for (unsigned int j=0; j<vertex_[0].size(); j++)
		{
			glVertex3fv(vertex_[lastI][j].vXYZ);
		}
		//	and close the face by putting back the first vertex
		glVertex3fv(vertex_[lastI][0].vXYZ);
		glEnd();
	}
}

bool Cylinder3D::rayHits(const Ray3D& ray) const
{
	//	Ray = (A, u), where u is a unit vector
	//	Cylinder of origin B(xB, yB, zB), direction unit vector b(bx, by, bz), radius r
	//	We need to compute two values
	//		d = orthogonal distance between ray and cylinder axis (must be ≤ radius)
	//
	//		Z = signed distance from the based (must be 0 ≤ Z ≤ H)

	bool isHit = false;

	switch (ray.type)
	{
		case RefType::CAMERA_REF: {
			//	We use the cylinder's base's coordinates in the camera's reference
			//	frame.
			TransformationMatrix matrix = getTransformationMatrix(RefType::CAMERA_REF);
			//	remember that matrix.mat stores the matrix in column order
			//	base point coordinates --> fourth column
			float xB = matrix.mat[3][0], yB = matrix.mat[3][1], zB = matrix.mat[3][2];
			//	axis direction = local Z axis --> 3rd column
			float bx = matrix.mat[2][0], by = matrix.mat[2][1], bz = matrix.mat[2][2];
			//	major and minor axes --> 1st and second columns
			float mx = matrix.mat[0][0], my = matrix.mat[0][1], mz = matrix.mat[0][2];
			float lx = matrix.mat[1][0], ly = matrix.mat[1][1], lz = matrix.mat[1][2];
		
			//	ray:  A + λ u  (A is ray's origin, u is ray's unit direction)
			const Vector3D& rayVect = ray.direction;
			float ux = rayVect.sXYZ.X, uy = rayVect.sXYZ.Y, uz = rayVect.sXYZ.Z;
			//	Compute crossproduct u x b and normalize it
			float 	wx = bz * uy - by * uz,
					wy = -bz * ux + bx * uz,
					wz = by * ux - bx * uy;
			float wn = sqrtf(wx*wx + wy*wy + wz*wz);
			wx /= wn; wy /= wn; wz /= wn;
			
			//	Coordinates of AB vector
			float 	xAB = xB,// - ray.origin.X,
					yAB = yB,// - ray.origin.Y,
					zAB = zB;// - ray.origin.Z;

			//	If we were dealing with a circular cylinder (radiusX = radiusY),
			//	then we would only have to compute the dot product
			//		|AB . w| / ||w|| = |AB . w|
			//	and check that it is ≤ radius
			float d = fabsf(xAB*wx + yAB*wy + zAB*wz);

			//	Here we need a bit more work.
			//	Get component of d.w along the major axis, scale by major radius
			float scaledMajor = d * (wx*mx + wy*my + wz*mz) / radiusX_;
			//	Get component of d.w along the minor axis, scale by minor radius
			float scaledMinor = d * (wx*lx + wy*ly + wz*lz) / radiusY_;
		
			//	If we are inside the tube...
			//	Same test as in 2D case
			if (scaledMajor*scaledMajor + scaledMinor*scaledMinor <= 1.0f)
			{
				//	Now we need to verify that 0 ≤ Z ≤ length
				//	where the closest point is at B + Z.b
				//	AB           =  AH     +    HK  +  KB
				//		            λ u         d w   -Z b
				//  AB . (w x u) =   0     +     0  + -Z b.(w x u)
				//
				//		Z = -AB.(w x u) / b.(w x u)
				//		  = -det(AB, w, u) / det(b, w, u)
				//	Let's first compute the crossproduct w x u
				float	cpx = uz*wy - uy*wz,
						cpy = -uz*wx + ux*wz,
						cpz = uy*wx - ux*wy;
						
				//	There is definitely room for optimization below, as I just
				//	copied code out of MMA
				float Z = - (cpx*xAB + cpy*yAB + cpz*zAB) /
							(bx*cpx + by*cpy + bz*cpz);
				isHit = true;//(Z >= 0.f) && (Z <= length_);
			}
		}break;
		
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

	return false;
}

