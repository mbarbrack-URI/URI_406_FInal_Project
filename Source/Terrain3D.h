//
//  Terrain3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#ifndef TERRAIN3D_H
#define TERRAIN3D_H

#include <vector>
#include <memory>
#include "GraphicObject3D.h"

namespace csc406
{

	class Terrain3D : public csc406::GraphicObject3D
	{
		private:

			std::vector<std::vector<csc406::Point3D> > vertex_;
			std::vector<std::vector<csc406::Vector3D> > vertNormal_;
			std::vector<std::vector<csc406::Vector3D> > faceNormal_;

			/** creation index of the Terrain3D
			 */
			unsigned int index_;
			
			/**	Counter of the number of Terrain3D objects created
			 */
			static unsigned int count_;

			/**	Counter of the number of Terrain3D objects still "alive"
			 */
			static unsigned int liveCount_;
			

		protected:
		
			/**	Private rendering function for this class.  Translation and rotation
			 *	have already been applied by the root class, so this function only applies
			 *	scaling prior to rendering.
			 */
			void draw_() const override;

		public:
		
			Terrain3D(const csc406::Pose& pose, unsigned int numRows, unsigned int numCols,
					  float xMin, float xMax, float yMin, float yMax, float zMin, float zMax,
					  const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
					  const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
		
			~Terrain3D();

			unsigned int getIndex() const override
			{
				return index_;
			}

			bool rayHits(const Ray3D& ray) const override
			{
				return false;
			}
			
	};
}

#endif //	TERRAIN3D_H
