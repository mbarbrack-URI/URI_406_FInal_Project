//
//  Terrain.cpp
//
//  Created by Jean-Yves Hervé on 2024-11-25.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include "Quad3D.h"

using namespace std;
using namespace csc406;

unsigned int Quad3D::count_ = 0;
unsigned int Quad3D::liveCount_ = 0;

Quad3D::Quad3D(const Pose& pose, unsigned int numRows, unsigned int numCols,
					 float xMin, float xMax, float yMin, float yMax,
					 const Vector3D& vel, const Vector3D& angVel)
:	GraphicObject3D(pose, vel, angVel),
	index_(count_++)
{
	liveCount_++;
	
	float xStep = (xMax - xMin) / (numCols-1),
		  yStep = (yMax - yMin) / (numRows-1);
	
	vector<Point3D> singleVertRow(numCols, Vector3D::NULL_VECT3D);
	vertex_ = vector<vector<Point3D> >(numRows, singleVertRow);
	for (unsigned int i=0; i<numRows; i++)
	{
		for (unsigned int j=0; j<numCols; j++)
		{
			vertex_[i][j] = Point3D{xMin + j*xStep, yMin + i*yStep, 0.f};
		}
	}
}

Quad3D::~Quad3D()
{
	liveCount_--;
}

void Quad3D::draw_() const
{
	setCurrentRenderingMaterial(getMaterial());
	glNormal3f(0.f, 0.f, 1.f);
	for (unsigned int i=0; i<vertex_.size()-1; i++)
	{
		glBegin(GL_TRIANGLE_STRIP);
		for (unsigned int j=0; j<vertex_[0].size(); j++)
		{
			glVertex3fv(vertex_[i+1][j].vXYZ);
			glVertex3fv(vertex_[i][j].vXYZ);
		}
		glEnd();
	}
}


