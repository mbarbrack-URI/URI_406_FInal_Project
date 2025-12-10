//
//  MeshObject3D.h
//  Marble Game
//
//  A GraphicObject3D that renders loaded mesh data from OBJ files
//

#ifndef MESH_OBJECT_3D_H
#define MESH_OBJECT_3D_H

#include "GraphicObject3D.h"
#include "OBJLoader.h"
#include <string>

namespace csc406
{

class MeshObject3D : public GraphicObject3D
{
private:
    OBJMesh mesh_;
    GLuint textureID_;
    float scale_;
    
    unsigned int index_;
    static unsigned int count_;
    static unsigned int liveCount_;

protected:
    void draw_() const override;

public:
    /**
     * Construct from an OBJ file path
     */
    MeshObject3D(const Pose& pose, const std::string& objFilePath,
                 float scale = 1.0f,
                 const Vector3D& vel = Vector3D::NULL_VECT3D,
                 const Vector3D& angVel = Vector3D::NULL_VECT3D);
    
    /**
     * Construct from an already-loaded mesh
     */
    MeshObject3D(const Pose& pose, const OBJMesh& mesh,
                 float scale = 1.0f,
                 const Vector3D& vel = Vector3D::NULL_VECT3D,
                 const Vector3D& angVel = Vector3D::NULL_VECT3D);
    
    ~MeshObject3D();
    
    /**
     * Set texture for this mesh
     */
    void setTexture(GLuint textureID);
    
    /**
     * Get the underlying mesh data
     */
    const OBJMesh& getMesh() const { return mesh_; }
    
    /**
     * Get/set scale factor
     */
    float getScale() const { return scale_; }
    void setScale(float scale) { scale_ = scale; }
    
    /**
     * Get bounds in world coordinates
     */
    void getWorldBounds(Point3D& minBounds, Point3D& maxBounds) const;
    
    bool rayHits(const Ray3D& ray) const override;
    
    unsigned int getIndex() const override { return index_; }
    
    static unsigned int getCount() { return count_; }
    static unsigned int getLiveCount() { return liveCount_; }
};

} // namespace csc406

#endif // MESH_OBJECT_3D_H
