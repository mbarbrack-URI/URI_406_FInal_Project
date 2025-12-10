//
//  Sphere3D.cpp
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#include <iostream>
#include "Sphere3D.h"

using namespace std;
using namespace csc406;

unsigned int Sphere3D::count_ = 0;
unsigned int Sphere3D::liveCount_ = 0;

Sphere3D::Sphere3D(const Pose& pose, unsigned int numRows, unsigned int numCols,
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
	float elevStep = M_PI / (numRows+1);
	//	Horizontally we go the full 2π, so
	float azimStep = 2.0f*M_PI / numCols;
	//
	for (unsigned int i=0; i<numRows; i++)
	{
		//	elevation
		float phi = -M_PI/2.0f + (i+1)*elevStep;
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

Sphere3D::~Sphere3D()
{
	liveCount_--;
}

void Sphere3D::draw_() const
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
			glNormal3fv(vertNormal_[i][j].vXYZ);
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
	for (size_t j=0; j<vertex_[0].size(); j++)
	{
		glNormal3fv(vertNormal_[lastI][j].vXYZ);
		glVertex3fv(vertex_[lastI][j].vXYZ);
	}
	//	and close the face by putting back the first vertex
	glNormal3fv(vertNormal_[lastI][0].vXYZ);
	glVertex3fv(vertex_[lastI][0].vXYZ);

	glEnd();



	//	bottom cap
	glBegin(GL_TRIANGLE_FAN);
	glNormal3f(0.0f, 0.0f, -1.0f);
	glVertex3f(0.f, 0.f, -radius_);
	for (size_t j=0, invJ=vertex_[0].size()-1; j<vertex_[0].size(); j++,invJ--)
	{
		glNormal3fv(vertNormal_[0][invJ].vXYZ);
		glVertex3fv(vertex_[0][invJ].vXYZ);
	}
	//	and close the face by putting back the first vertex
	glNormal3fv(vertNormal_[0][vertex_[0].size()-1].vXYZ);
	glVertex3fv(vertex_[0][vertex_[0].size()-1].vXYZ);
	glEnd();
}

bool Sphere3D::rayHits(const Ray3D& ray) const
{
	bool isHit = false;

	switch (ray.type)
	{
		case RefType::CAMERA_REF: {
			//	We use the center's coordinates in the camera's reference
			//	frame.
			TransformationMatrix matrix = getTransformationMatrix(RefType::CAMERA_REF);
			//	remember that matrix.mat stores the matrix in column order
			float xC = matrix.mat[3][0], yC = matrix.mat[3][1], zC = matrix.mat[3][2];
			//	ray:  A + λ u  (A is ray's origin, u is ray's unit direction)

			//	compute distance from sphere center to the ray
			//		AC = C - A = α u + d up
			//	up is some unit vector orthogonal to u.
			//	d ≥ 0 is the distance from C to the ray, what we want.
			//	α is a real number that we don't really care about, since it's not even
			//	the distance from the ray's origin to the sphere, although it could serve
			//	as a decent approximation if the sphere is sufficiently far from the ray's
			//	origin, relative to its diameter.
			//		 AC x u  = 0 + d up x u
			//		|AC x u| = d (since u and up are both unit vectors, and orthogonal
			//						to one another)
			//	Coordinates of AC (in world reference frame)
			float 	xAC = xC,// - ray.origin.X,
					yAC = yC,// - ray.origin.Y,
					zAC = zC;// - ray.origin.Z;
			//	Cross-product AC x u
			const Vector3D& rayVect = ray.direction;
			float	cpX = yAC*rayVect.sXYZ.Z - zAC*rayVect.sXYZ.Y,
					cpY = zAC*rayVect.sXYZ.X - xAC*rayVect.sXYZ.Z,
					cpZ = xAC*rayVect.sXYZ.Y - yAC*rayVect.sXYZ.X;
			//	Norm of cross-product
			float d2 = cpX*cpX + cpY*cpY + cpZ*cpZ;
			isHit = d2 < radius_*radius_;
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
