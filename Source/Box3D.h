//
//  Box3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.

#ifndef BOX3D_H
#define BOX3D_H

#include <vector>
#include <memory>
#include "GraphicObject3D.h"

namespace csc406
{

	class Box3D : public csc406::GraphicObject3D
	{
		private:

			std::vector<std::vector<csc406::Point3D> > vertex_;
			std::vector<std::vector<csc406::Vector3D> > faceNormal_;

			/** width of the box
			 */
			float width_;
			
			/** depth of the box
			 */
			float depth_;

			/** height of the box
			 */
			float height_;
			
			/** creation index of the Box3D
			 */
			unsigned int index_;
			
			/**	Counter of the number of Box3D objects created
			 */
			static unsigned int count_;

			/**	Counter of the number of Box3D objects still "alive"
			 */
			static unsigned int liveCount_;
			
		protected:

			/**	Private rendering function for this class.  Translation and rotation
			 *	have already been applied by the root class, so this function only applies
			 *	scaling prior to rendering.
			 */
			void draw_() const override;

		public:
		
			Box3D(const csc406::Pose& pose, unsigned int numPtsX, unsigned int numPtsY, unsigned int numPtsZ,
				  float width, float depth, float height,
				  const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
				  const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
		
			~Box3D();

			bool rayHits(const Ray3D& ray) const override
			{
				return false;
			}

			unsigned int getIndex() const override
			{
				return index_;
			}



	};
}

#endif 	//	BOX3D_H
