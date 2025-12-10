//
//  Triangle3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#ifndef Triangle3D_H
#define Triangle3D_H

#include <vector>
#include <memory>
#include "GraphicObject3D.h"

namespace csc406
{

	class Triangle3D : public csc406::GraphicObject3D
	{
		private:

			csc406::Point3D v1_;
			csc406::Point3D v2_;
			csc406::Point3D v3_;

			/** creation index of the Triangle3D
			 */
			unsigned int index_;
			
			/**	Counter of the number of Triangle3D objects created
			 */
			static unsigned int count_;

			/**	Counter of the number of Triangle3D objects still "alive"
			 */
			static unsigned int liveCount_;
			
		protected:
		
			/**	Private rendering function for this class.  Translation and rotation
			 *	have already been applied by the root class, so this function only applies
			 *	scaling prior to rendering.
			 */
			void draw_() const override;

		public:
		
			Triangle3D(const csc406::Pose& pose,
					   const csc406::Point3D& v1, const csc406::Point3D& v2, const csc406::Point3D& v3,
					   const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
					   const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
		
			~Triangle3D();

			bool rayHits(const Ray3D& ray) const override;


			unsigned int getIndex() const override
			{
				return index_;
			}

			
	};
}

#endif //	Triangle3D_H
