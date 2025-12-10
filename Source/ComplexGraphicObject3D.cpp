//
//  ComplexGraphicObject3D.cpp
//
//  Created by Jean-Yves Hervé on 2024-10-29.
//  Copyright © 2024 URI 3D Group. All rights reserved.
//

#include "glPlatform.h"
#include "ComplexGraphicObject3D.h"

using namespace csc406;

unsigned int ComplexGraphicObject3D::count_ = 0;
unsigned int ComplexGraphicObject3D::liveCount_ = 0;

ComplexGraphicObject3D::ComplexGraphicObject3D(const Pose& pose,
								 const Vector3D& vel,
								 const Vector3D& angVel)
	:	GraphicObject3D(pose, vel, angVel),
		index_{count_++}
{
	liveCount_++;
}

ComplexGraphicObject3D::~ComplexGraphicObject3D()
{
	liveCount_--;
}

void ComplexGraphicObject3D::draw_() const
{
	for (auto part : partList_)
		part->draw();
}

void ComplexGraphicObject3D::addPart(std::shared_ptr<GraphicObject3D> part)
{
	partList_.push_back(part);
	part->setParent(this);
}

bool ComplexGraphicObject3D::rayHits(const Ray3D& ray) const
{
	bool isHit = false;

	for (auto part : partList_)
		if (part->rayHits(ray))
		{
			isHit = true;
			break;
		}

	return isHit;
}

