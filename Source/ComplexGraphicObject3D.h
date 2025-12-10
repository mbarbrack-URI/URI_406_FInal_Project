//
//  ComplexGraphicObject3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#ifndef COMPLEX_GRAPHIC_OBJECT_3D_H
#define COMPLEX_GRAPHIC_OBJECT_3D_H

#include <memory>
#include <vector>
#include "GraphicObject3D.h"

namespace csc406
{

	class ComplexGraphicObject3D : public csc406::GraphicObject3D
	{
		private:
			
			std::vector<std::shared_ptr<csc406::GraphicObject3D> > partList_;
			unsigned int index_;
			static unsigned int count_;
			static unsigned int liveCount_;
		
		protected:
		
			virtual void draw_() const override;
		
		public:
			
			ComplexGraphicObject3D(const csc406::Pose& pose,
							const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
							const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);

			~ComplexGraphicObject3D();

			void addPart(std::shared_ptr<csc406::GraphicObject3D> part);

			bool rayHits(const Ray3D& ray) const override;

			unsigned int getIndex() const override
			{
				return index_;
			}
	};
}
	
#endif // COMPLEX_GRAPHIC_OBJECT_3D_H
