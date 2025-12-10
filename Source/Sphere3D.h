//
//  Sphere3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#ifndef SPHERE3D_H
#define SPHERE3D_H

#include "GraphicObject3D.h"

namespace csc406
{

	class Sphere3D : public csc406::GraphicObject3D
	{
		private:

			std::vector<std::vector<csc406::Point3D> > vertex_;
			std::vector<std::vector<csc406::Vector3D> > vertNormal_;
			std::vector<std::vector<csc406::Vector3D> > faceNormal_;

			/** radius of the sphere
			 */
			float radius_;
			
			/** Y radius of the cylinder
			 */
			float radiusY_;
					
			
			/** creation index of the Sphere3D
			 */
			unsigned int index_;
			
			/**	Counter of the number of Sphere3D objects created
			 */
			static unsigned int count_;

			/**	Counter of the number of Sphere3D objects still "alive"
			 */
			static unsigned int liveCount_;
			
		protected:
		
			/**	Private rendering function for this class.  Translation and rotation
			 *	have already been applied by the root class, so this function only applies
			 *	scaling prior to rendering.
			 */
			void draw_() const override;

		public:
		
			Sphere3D(const csc406::Pose& pose, unsigned int numRows, unsigned int numCols,
					   float radius,
					   const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
					   const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
		
			~Sphere3D();

			unsigned int getIndex() const override
			{
				return index_;
			}

			bool rayHits(const Ray3D& ray) const override;

	};
}

#endif 	//	SPHERE3D_H
