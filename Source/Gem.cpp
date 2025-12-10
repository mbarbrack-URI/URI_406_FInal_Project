//
//  Gem.cpp
//  Marble Game
//
//  Collectible gem implementation
//

#include "Gem.h"
#include <cmath>

using namespace std;
using namespace csc406;

unsigned int Gem::count_ = 0;
unsigned int Gem::liveCount_ = 0;

Gem::Gem(const Pose& pose, float size, GemType type)
    : GraphicObject3D(pose),
      size_(size),
      rotationSpeed_(2.0f),
      bobSpeed_(3.0f),
      bobAmplitude_(0.1f),
      baseHeight_(pose.Tz),
      animTime_(0.0f),
      gemType_(type),
      collected_(false),
      collisionRadius_(size * 1.2f),
      index_(count_++)
{
    liveCount_++;
    
    // Set point value based on gem type
    switch (gemType_)
    {
        case GemType::DIAMOND:  pointValue_ = 100; break;
        case GemType::RUBY:     pointValue_ = 75;  break;
        case GemType::EMERALD:  pointValue_ = 50;  break;
        case GemType::SAPPHIRE: pointValue_ = 25;  break;
    }
    
    // Set material based on gem type
    switch (gemType_)
    {
        case GemType::DIAMOND:
            setMaterial(0.8f, 0.8f, 0.9f,   // ambient
                       0.9f, 0.9f, 1.0f,   // diffuse
                       1.0f, 1.0f, 1.0f,   // specular
                       0.3f, 0.3f, 0.4f,   // emission
                       1.0f);              // shininess
            break;
        case GemType::RUBY:
            setMaterial(0.6f, 0.1f, 0.1f,
                       0.9f, 0.1f, 0.1f,
                       1.0f, 0.5f, 0.5f,
                       0.3f, 0.05f, 0.05f,
                       0.9f);
            break;
        case GemType::EMERALD:
            setMaterial(0.1f, 0.6f, 0.2f,
                       0.1f, 0.9f, 0.2f,
                       0.5f, 1.0f, 0.5f,
                       0.05f, 0.3f, 0.1f,
                       0.85f);
            break;
        case GemType::SAPPHIRE:
            setMaterial(0.1f, 0.2f, 0.7f,
                       0.1f, 0.3f, 0.9f,
                       0.5f, 0.6f, 1.0f,
                       0.05f, 0.1f, 0.3f,
                       0.9f);
            break;
    }
    
    buildMesh();
}

Gem::~Gem()
{
    liveCount_--;
}

void Gem::buildMesh()
{
    // Build an octahedron (diamond shape)
    vertices_.clear();
    normals_.clear();
    indices_.clear();
    
    // 6 vertices of octahedron
    float s = size_;
    Point3D top    = {0, 0, s * 1.5f};
    Point3D bottom = {0, 0, -s * 0.5f};
    Point3D front  = {0, s, s * 0.5f};
    Point3D back   = {0, -s, s * 0.5f};
    Point3D left   = {-s, 0, s * 0.5f};
    Point3D right  = {s, 0, s * 0.5f};
    
    vertices_ = {top, bottom, front, back, left, right};
    
    // 8 triangular faces
    // Top 4 faces
    indices_ = {
        0, 2, 5,  // top-front-right
        0, 5, 3,  // top-right-back
        0, 3, 4,  // top-back-left
        0, 4, 2,  // top-left-front
        // Bottom 4 faces
        1, 5, 2,  // bottom-right-front
        1, 3, 5,  // bottom-back-right
        1, 4, 3,  // bottom-left-back
        1, 2, 4   // bottom-front-left
    };
    
    // Calculate face normals
    normals_.resize(8);  // One normal per face
    for (int face = 0; face < 8; face++)
    {
        int i0 = indices_[face * 3 + 0];
        int i1 = indices_[face * 3 + 1];
        int i2 = indices_[face * 3 + 2];
        
        Point3D& v0 = vertices_[i0];
        Point3D& v1 = vertices_[i1];
        Point3D& v2 = vertices_[i2];
        
        // Edge vectors
        float e1x = v1.sXYZ.X - v0.sXYZ.X;
        float e1y = v1.sXYZ.Y - v0.sXYZ.Y;
        float e1z = v1.sXYZ.Z - v0.sXYZ.Z;
        
        float e2x = v2.sXYZ.X - v0.sXYZ.X;
        float e2y = v2.sXYZ.Y - v0.sXYZ.Y;
        float e2z = v2.sXYZ.Z - v0.sXYZ.Z;
        
        // Cross product
        float nx = e1y * e2z - e1z * e2y;
        float ny = e1z * e2x - e1x * e2z;
        float nz = e1x * e2y - e1y * e2x;
        
        // Normalize
        float len = sqrtf(nx*nx + ny*ny + nz*nz);
        if (len > 0.0001f)
        {
            normals_[face] = {nx/len, ny/len, nz/len};
        }
        else
        {
            normals_[face] = {0, 0, 1};
        }
    }
}

void Gem::updateAnimation(float dt)
{
    if (collected_) return;
    
    animTime_ += dt;
    
    // Update rotation (spin around Z axis)
    Pose pose = getPose();
    pose.Yaw += rotationSpeed_ * dt;
    
    // Bob up and down
    pose.Tz = baseHeight_ + sinf(animTime_ * bobSpeed_) * bobAmplitude_;
    
    setPose(pose);
}

bool Gem::checkCollection(const Point3D& marblePos, float marbleRadius)
{
    if (collected_) return false;
    
    const Pose& pose = getPose();
    
    float dx = marblePos.sXYZ.X - pose.Tx;
    float dy = marblePos.sXYZ.Y - pose.Ty;
    float dz = marblePos.sXYZ.Z - pose.Tz;
    
    float dist2 = dx*dx + dy*dy + dz*dz;
    float collisionDist = marbleRadius + collisionRadius_;
    
    if (dist2 < collisionDist * collisionDist)
    {
        collect();
        return true;
    }
    
    return false;
}

void Gem::collect()
{
    collected_ = true;
}

void Gem::reset()
{
    collected_ = false;
    animTime_ = 0.0f;
    
    Pose pose = getPose();
    pose.Tz = baseHeight_;
    pose.Yaw = 0.0f;
    setPose(pose);
}

Point3D Gem::getPosition() const
{
    const Pose& pose = getPose();
    return Point3D{pose.Tx, pose.Ty, pose.Tz};
}

void Gem::draw_() const
{
    if (collected_) return;
    
    setCurrentRenderingMaterial(getMaterial());
    
    // Draw octahedron faces
    glBegin(GL_TRIANGLES);
    for (int face = 0; face < 8; face++)
    {
        glNormal3fv(normals_[face].vXYZ);
        
        for (int v = 0; v < 3; v++)
        {
            int idx = indices_[face * 3 + v];
            glVertex3fv(vertices_[idx].vXYZ);
        }
    }
    glEnd();
}

bool Gem::rayHits(const Ray3D& ray) const
{
    if (collected_) return false;
    
    // Simple bounding sphere test
    if (ray.type == RefType::CAMERA_REF)
    {
        TransformationMatrix matrix = getTransformationMatrix(RefType::CAMERA_REF);
        float cx = matrix.mat[3][0];
        float cy = matrix.mat[3][1];
        float cz = matrix.mat[3][2];
        
        const Vector3D& dir = ray.direction;
        
        float dot = cx * dir.sXYZ.X + cy * dir.sXYZ.Y + cz * dir.sXYZ.Z;
        
        float closestX = dot * dir.sXYZ.X;
        float closestY = dot * dir.sXYZ.Y;
        float closestZ = dot * dir.sXYZ.Z;
        
        float distX = cx - closestX;
        float distY = cy - closestY;
        float distZ = cz - closestZ;
        float dist2 = distX*distX + distY*distY + distZ*distZ;
        
        return dist2 <= collisionRadius_ * collisionRadius_;
    }
    
    return false;
}
