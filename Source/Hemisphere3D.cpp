//
//  Hemisphere3D.cpp
//
//  Created by Jean-Yves Hervé on 2024-11-06.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include "Hemisphere3D.h"

using namespace std;
using namespace csc406;

unsigned int Hemisphere3D::count_ = 0;
unsigned int Hemisphere3D::liveCount_ = 0;

Hemisphere3D::Hemisphere3D(const Pose& pose, unsigned int numRows, unsigned int numCols,
					 float radius,
					 const Vector3D& vel, const Vector3D& angVel)
:	GraphicObject3D(pose, vel, angVel),
	radius_{radius},
	index_{count_++}
{
	liveCount_++;
	
	//	I store my mesh as a stack of rings
	//		outer index:  Z index
	//		inner index:  angle index
	vector<Point3D> singleVertRow(numCols);
	vertex_ = vector<vector<Point3D> >(numRows, singleVertRow);
	//	Vertex normals:  One normal vector for each vertex
	vector<Vector3D> singleNormalRow(numCols, Vector3D::NULL_VECT3D);
	vertNormal_ = vector<vector<Vector3D> >(numRows, singleNormalRow);
	//	We store vertices for numRows elevation angles (top and bottom not
	//	stored), so the step between elevation levels is
	float elevStep = 0.5f * M_PI / (numRows-1);
	//	Horizontally we go the full 2π, so
	float azimStep = 2.0f*M_PI / numCols;
	//
	for (unsigned int i=0; i<numRows; i++)
	{
		//	elevation
		float phi = i*elevStep;
		float cphi = cosf(phi), sphi = sinf(phi);
		
		for (unsigned int j=0; j<numCols; j++)
		{
			float theta = j*azimStep;
			float ctheta = cosf(theta), stheta = sinf(theta);

			vertNormal_[i][j] = Vector3D{ctheta*cphi, stheta*cphi, sphi};
			vertex_[i][j] = Point3D{radius*ctheta*cphi, radius*stheta*cphi, radius*sphi};
		}
	}
}

Hemisphere3D::~Hemisphere3D()
{
	liveCount_--;
}

void Hemisphere3D::draw_() const
{
	setCurrentRenderingMaterial(getMaterial());

	//	draw as a stack of rings
	for (unsigned int i=0; i<vertex_.size()-1; i++)
	{
		// draws the i-th ring
		glBegin(GL_TRIANGLE_STRIP);
		for (size_t j=0; j<vertex_[0].size(); j++)
		{
			glNormal3fv(vertNormal_[i+1][j].vXYZ);
			glVertex3fv(vertex_[i+1][j].vXYZ);
			glNormal3fv(vertNormal_[i+1][j].vXYZ);
			glVertex3fv(vertex_[i][j].vXYZ);
		}
		//	close the ring
		glNormal3fv(vertNormal_[i+1][0].vXYZ);
		glVertex3fv(vertex_[i+1][0].vXYZ);
		glNormal3fv(vertNormal_[i][0].vXYZ);
		glVertex3fv(vertex_[i][0].vXYZ);
		glEnd();
	}
	//	Top cap
	glBegin(GL_TRIANGLE_FAN);
	glNormal3f(0.0f, 0.0f, +1.0f);
	glVertex3f(0.f, 0.f, radius_);
	size_t lastI = vertex_.size() - 1;
	for (size_t j=0, invJ=vertex_[0].size()-1; j<vertex_[0].size(); j++,invJ--)
	{
		glNormal3fv(vertNormal_[lastI][invJ].vXYZ);
		glVertex3fv(vertex_[lastI][invJ].vXYZ);
	}
	//	and close the face by putting back the first vertex
	glNormal3fv(vertNormal_[lastI][vertex_[0].size()-1].vXYZ);
	glVertex3fv(vertex_[lastI][vertex_[0].size()-1].vXYZ);
	glEnd();
}


