//
//  GraphicObject3D.h
//
//  Created by Jean-Yves Hervé on 2025-11-16.
//

#ifndef GRAPHIC_OBJECT_3D_H
#define GRAPHIC_OBJECT_3D_H

#include <memory>
#include <vector>
#include "glPlatform.h"
#include "common.h"

namespace csc406
{
	union Material
	{
		GLfloat vMaterial[17];

		struct sMaterial{
			GLfloat ambient[4];
			GLfloat diffuse[4];
			GLfloat specular[4];
			GLfloat emission[4];
			GLfloat shiny;
		};
		
		static const csc406::Material DEFAULT_MAT;
	};

	bool referenceFramesAreDrawn();
	void setDrawReferenceFrames(bool draw);

	class GraphicObject3D
	{
		friend bool csc406::referenceFramesAreDrawn();
		friend void csc406::setDrawReferenceFrames(bool draw);


		private:

			csc406::Pose pose_;
			csc406::Vector3D velocity_;
			csc406::Vector3D angularVelocity_;
			/** Renderinng material of the object
			 */
			csc406::Material material_;

			//NEW
			const GraphicObject3D* parent_;
			//	In practice, we would only ever want to use one of the two
			mutable std::shared_ptr<csc406::TransformationMatrix> worldTransfMat_;
			mutable std::shared_ptr<csc406::TransformationMatrix> cameraTransfMat_;
			//	and so I only use one boolean
			bool matrixIsUpToDate_;

			unsigned int index_;
			
			
			static unsigned int count_;
			static unsigned int liveCount_;


			virtual void draw_() const = 0;


			static bool drawReferenceFrames_;
			
		public:
			
			GraphicObject3D(const csc406::Pose& pose,
							const csc406::Vector3D& vel = csc406::Vector3D::NULL_VECT3D,
							const csc406::Vector3D& angVel = csc406::Vector3D::NULL_VECT3D);
			~GraphicObject3D();
			void update(float dt);
			virtual void draw() const;
			
			void setVelocity(const csc406::Vector3D& vel);
			void setAngularVelocity(const csc406::Vector3D& angVel);

			const csc406::Pose& getPose() const;
			void setPose(const csc406::Pose& pose);
			
			const csc406::Material& getMaterial() const;

			void setMaterial(const csc406::Material& mat);
			void setMaterial(GLfloat ambRed, GLfloat ambGreen, GLfloat ambBlue,
							 GLfloat difRed, GLfloat difGreen, GLfloat difBlue,
							 GLfloat specRed, GLfloat specGreen, GLfloat specBlue,
							 GLfloat emitRed, GLfloat emitGren, GLfloat emitBlue,
							 GLfloat shine);

			virtual bool rayHits(const Ray3D& ray) const = 0;


			/** Returns this object's creation index as a GraphicObject2D
			 *	@RETURN this object's creation index
			 */
			inline unsigned int getBaseIndex() const
			{
				return index_;
			}

			const csc406::GraphicObject3D* getParent() const
			{
				return parent_;
			}

			void setParent(const csc406::GraphicObject3D* parent)
			{
				parent_ = parent;
			}

			csc406::TransformationMatrix getTransformationMatrix(RefType type) const;
			
			/** Returns this object's creation index in its final class
			 *	@RETURN this object's creation index in its final class
			 */
			virtual unsigned int getIndex() const = 0;

			static unsigned int getBaseCount();
			static unsigned int getBaseLiveCount();

	};

	void drawReferenceFrame();
	void setCurrentRenderingMaterial(GLfloat ambRed, GLfloat ambGreen, GLfloat ambBlue,
					 GLfloat difRed, GLfloat difGreen, GLfloat difBlue,
					 GLfloat specRed, GLfloat specGreen, GLfloat specBlue,
					 GLfloat emitRed, GLfloat emitGren, GLfloat emitBlue,
					 GLfloat shine);
	void setCurrentRenderingMaterial(const csc406::Material& mat);
	void cameraToWorld(float tx, float ty, float tz,
								float roll, float pitch, float yaw);
	void cameraToWorld(const csc406::Pose& pose);
	
	void worldToCamera(float tx, float ty, float tz,
								float roll, float pitch, float yaw);
	void worldToCamera(const csc406::Pose& pose);

	//	Implemented in main, using local variables
	void cameraToWorld();
	void worldToCamera();

}

#endif // GRAPHIC_OBJECT_3D_H
