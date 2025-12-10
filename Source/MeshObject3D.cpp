//
//  MeshObject3D.cpp
//  Marble Game
//
//  MeshObject3D implementation
//

#include "MeshObject3D.h"
#include "TextureManager.h"
#include <iostream>

using namespace std;
using namespace csc406;

unsigned int MeshObject3D::count_ = 0;
unsigned int MeshObject3D::liveCount_ = 0;

MeshObject3D::MeshObject3D(const Pose& pose, const string& objFilePath,
                           float scale,
                           const Vector3D& vel, const Vector3D& angVel)
    : GraphicObject3D(pose, vel, angVel),
      textureID_(0),
      scale_(scale),
      index_(count_++)
{
    liveCount_++;
    mesh_ = OBJLoader::load(objFilePath);
    
    if (!mesh_.isValid)
    {
        cerr << "MeshObject3D: Failed to load mesh from: " << objFilePath << endl;
    }
}

MeshObject3D::MeshObject3D(const Pose& pose, const OBJMesh& mesh,
                           float scale,
                           const Vector3D& vel, const Vector3D& angVel)
    : GraphicObject3D(pose, vel, angVel),
      mesh_(mesh),
      textureID_(0),
      scale_(scale),
      index_(count_++)
{
    liveCount_++;
}

MeshObject3D::~MeshObject3D()
{
    liveCount_--;
}

void MeshObject3D::setTexture(GLuint textureID)
{
    textureID_ = textureID;
}

void MeshObject3D::draw_() const
{
    if (!mesh_.isValid || mesh_.assembledVertices.empty())
        return;
    
    setCurrentRenderingMaterial(getMaterial());
    
    glPushMatrix();
    glScalef(scale_, scale_, scale_);
    
    // Bind texture if available
    bool hasTexture = (textureID_ > 0);
    if (hasTexture)
    {
        TextureManager::bindTexture(textureID_);
    }
    
    // Draw triangles
    glBegin(GL_TRIANGLES);
    for (size_t i = 0; i < mesh_.indices.size(); i++)
    {
        const OBJVertex& v = mesh_.assembledVertices[mesh_.indices[i]];
        
        glNormal3f(v.nx, v.ny, v.nz);
        
        if (hasTexture)
        {
            glTexCoord2f(v.u, v.v);
        }
        
        glVertex3f(v.x, v.y, v.z);
    }
    glEnd();
    
    if (hasTexture)
    {
        TextureManager::unbindTexture();
    }
    
    glPopMatrix();
}

void MeshObject3D::getWorldBounds(Point3D& minBounds, Point3D& maxBounds) const
{
    const Pose& pose = getPose();
    
    // Simple axis-aligned bounds (doesn't account for rotation properly)
    minBounds.sXYZ.X = pose.Tx + mesh_.minBounds.sXYZ.X * scale_;
    minBounds.sXYZ.Y = pose.Ty + mesh_.minBounds.sXYZ.Y * scale_;
    minBounds.sXYZ.Z = pose.Tz + mesh_.minBounds.sXYZ.Z * scale_;
    
    maxBounds.sXYZ.X = pose.Tx + mesh_.maxBounds.sXYZ.X * scale_;
    maxBounds.sXYZ.Y = pose.Ty + mesh_.maxBounds.sXYZ.Y * scale_;
    maxBounds.sXYZ.Z = pose.Tz + mesh_.maxBounds.sXYZ.Z * scale_;
}

bool MeshObject3D::rayHits(const Ray3D& ray) const
{
    // Simple bounding sphere test for now
    const Pose& pose = getPose();
    
    // Compute bounding sphere radius
    float dx = mesh_.maxBounds.sXYZ.X - mesh_.minBounds.sXYZ.X;
    float dy = mesh_.maxBounds.sXYZ.Y - mesh_.minBounds.sXYZ.Y;
    float dz = mesh_.maxBounds.sXYZ.Z - mesh_.minBounds.sXYZ.Z;
    float radius = sqrtf(dx*dx + dy*dy + dz*dz) * 0.5f * scale_;
    
    // Get center in world coordinates
    float cx = pose.Tx + mesh_.center.sXYZ.X * scale_;
    float cy = pose.Ty + mesh_.center.sXYZ.Y * scale_;
    float cz = pose.Tz + mesh_.center.sXYZ.Z * scale_;
    
    // Ray-sphere intersection (simplified for camera-space ray)
    if (ray.type == RefType::CAMERA_REF)
    {
        TransformationMatrix matrix = getTransformationMatrix(RefType::CAMERA_REF);
        cx = matrix.mat[3][0];
        cy = matrix.mat[3][1];
        cz = matrix.mat[3][2];
        
        const Vector3D& dir = ray.direction;
        
        // Vector from ray origin (0,0,0) to sphere center
        float dot = cx * dir.sXYZ.X + cy * dir.sXYZ.Y + cz * dir.sXYZ.Z;
        
        // Closest point on ray to sphere center
        float closestX = dot * dir.sXYZ.X;
        float closestY = dot * dir.sXYZ.Y;
        float closestZ = dot * dir.sXYZ.Z;
        
        // Distance from closest point to center
        float distX = cx - closestX;
        float distY = cy - closestY;
        float distZ = cz - closestZ;
        float dist2 = distX*distX + distY*distY + distZ*distZ;
        
        return dist2 <= radius * radius;
    }
    
    return false;
}
