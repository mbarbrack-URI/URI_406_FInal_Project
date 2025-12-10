//
//  Cylinder3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.

#ifndef CYLINDER3D_H
#define CYLINDER3D_H

#include <vector>
#include <memory>
#include "GraphicObject3D.h"

namespace csc406
{

	class Cylinder3D : public csc406::GraphicObject3D
	{
		private:

			std::vector<std::vector<csc406::Point3D> > vertex_;
			std::vector<csc406::Vector3D> vertNormal_;
			std::vector<csc406::Vector3D> faceNormal_;

			/** X radius of the cylinder
			 */
			float radiusX_;
			
			/** Y radius of the cylinder
			 */
			float radiusY_;
			
			/** length of the cylinder
			 */
			float length_;
			
			/**	Indicates whether the cylinder is closed on top and bottom
			 */
			bool isClosed_;
			
			
			/** creation index of the Terrain3D
			 */
			unsigned int index_;
			
			/**	Counter of the number of Cylinder3D objects created
			 */
			static unsigned int count_;

			/**	Counter of the number of Cylinder3D objects still "alive"
			 */
			static unsigned int liveCount_;
			
		protected:

			/**	Private rendering function for this class.  Translation and rotation
			 *	have already been applied by the root class, so this function only applies
			 *	scaling prior to rendering.
			 */
			void draw_() const override;

		public:
		
			Cylinder3D(const csc406::Pose& pose, unsigned int numRows, unsigned int numCols,
					   float radX, float radY, float length,
					   bool isClosed,
					   const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
					   const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
		
			~Cylinder3D();

			bool rayHits(const Ray3D& ray) const override;

			unsigned int getIndex() const override
			{
				return index_;
			}



	};
}

#endif 	//	CYLINDER3D_H
