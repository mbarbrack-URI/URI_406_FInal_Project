//
//  Box3D.cpp
//
//  Created by Jean-Yves Hervé on 2024-11-06.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include "Box3D.h"

using namespace std;
using namespace csc406;

unsigned int Box3D::count_ = 0;
unsigned int Box3D::liveCount_ = 0;

Box3D::Box3D(const Pose& pose, unsigned int numPtsX, unsigned int numPtsY, unsigned int numPtsZ,
			  float width, float depth, float height,
			  const Vector3D& vel, const Vector3D& angVel)
	:	GraphicObject3D(pose, vel, angVel),
		width_{width},
		depth_{depth},
		height_{height},
		index_{count_++}
{
	liveCount_++;
}

Box3D::~Box3D()
{
	liveCount_--;
}

void Box3D::draw_() const
{
	setCurrentRenderingMaterial(getMaterial());
	glPushMatrix();
	glScalef(width_, depth_, height_);
	glutSolidCube(1.0);
	glPopMatrix();
}


