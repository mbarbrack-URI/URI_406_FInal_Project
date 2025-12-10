//
//  Marble.cpp
//  Marble Game
//
//  Marble implementation with rolling physics
//

#include "Marble.h"
#include "TextureManager.h"
#include <cmath>

using namespace std;
using namespace csc406;

unsigned int Marble::count_ = 0;
unsigned int Marble::liveCount_ = 0;

Marble::Marble(const Pose& pose, float radius, unsigned int numRows, unsigned int numCols)
    : GraphicObject3D(pose),
      radius_(radius),
      textureID_(0),
      numRows_(numRows),
      numCols_(numCols),
      inputForward_(false),
      inputBackward_(false),
      inputLeft_(false),
      inputRight_(false),
      inputJump_(false),
      moveForce_(15.0f),
      jumpImpulse_(5.0f),
      maxSpeed_(8.0f),
      isGrounded_(false),
      canJump_(true),
      index_(count_++)
{
    liveCount_++;
    
    // Initialize physics body
    physicsBody_.position = Point3D{pose.Tx, pose.Ty, pose.Tz};
    physicsBody_.velocity = Vector3D::NULL_VECT3D;
    physicsBody_.angularVelocity = Vector3D::NULL_VECT3D;
    physicsBody_.radius = radius;
    physicsBody_.mass = 1.0f;
    physicsBody_.material = PhysicsMaterial::MARBLE;
    physicsBody_.lastMoveDirection = Vector3D{1, 0, 0};
    
    // Initialize rotation matrix to identity
    for (int i = 0; i < 16; i++)
    {
        rotationMatrix_[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
    
    // Build the mesh
    buildMesh();
}

Marble::~Marble()
{
    liveCount_--;
}

void Marble::buildMesh()
{
    // Create sphere mesh with texture coordinates
    vector<Point3D> singleVertRow(numCols_);
    vertex_ = vector<vector<Point3D>>(numRows_, singleVertRow);
    
    vector<Vector3D> singleNormalRow(numCols_, Vector3D::NULL_VECT3D);
    vertNormal_ = vector<vector<Vector3D>>(numRows_, singleNormalRow);
    
    vector<float> singleTexRow(numCols_, 0.0f);
    texCoordU_ = vector<vector<float>>(numRows_, singleTexRow);
    texCoordV_ = vector<vector<float>>(numRows_, singleTexRow);
    
    // Elevation step (from -π/2 to +π/2)
    float elevStep = M_PI / (numRows_ + 1);
    // Azimuth step (full 2π)
    float azimStep = 2.0f * M_PI / numCols_;
    
    for (unsigned int i = 0; i < numRows_; i++)
    {
        float phi = -M_PI / 2.0f + (i + 1) * elevStep;
        float cphi = cosf(phi), sphi = sinf(phi);
        
        // Texture V coordinate (0 at bottom, 1 at top)
        float v = (float)(i + 1) / (numRows_ + 1);
        
        for (unsigned int j = 0; j < numCols_; j++)
        {
            float theta = j * azimStep;
            float ctheta = cosf(theta), stheta = sinf(theta);
            
            // Normal (points outward from center)
            vertNormal_[i][j] = Vector3D{ctheta * cphi, stheta * cphi, sphi};
            
            // Vertex position
            vertex_[i][j] = Point3D{radius_ * ctheta * cphi,
                                    radius_ * stheta * cphi,
                                    radius_ * sphi};
            
            // Texture U coordinate (0 to 1 around the sphere)
            texCoordU_[i][j] = (float)j / numCols_;
            texCoordV_[i][j] = v;
        }
    }
}

void Marble::updateRotationMatrix(float dt)
{
    // Get angular velocity
    float wx = physicsBody_.angularVelocity.sXYZ.X;
    float wy = physicsBody_.angularVelocity.sXYZ.Y;
    float wz = physicsBody_.angularVelocity.sXYZ.Z;
    
    float angularSpeed = sqrtf(wx*wx + wy*wy + wz*wz);
    
    if (angularSpeed < 0.0001f) return;
    
    // Normalize axis
    float ax = wx / angularSpeed;
    float ay = wy / angularSpeed;
    float az = wz / angularSpeed;
    
    // Rotation angle this frame
    float angle = angularSpeed * dt;
    float c = cosf(angle);
    float s = sinf(angle);
    float t = 1.0f - c;
    
    // Incremental rotation matrix (axis-angle to matrix)
    float incR[16] = {
        t*ax*ax + c,      t*ax*ay - s*az,   t*ax*az + s*ay,   0,
        t*ax*ay + s*az,   t*ay*ay + c,      t*ay*az - s*ax,   0,
        t*ax*az - s*ay,   t*ay*az + s*ax,   t*az*az + c,      0,
        0,                0,                0,                1
    };
    
    // Multiply: newRotation = incR * rotationMatrix_
    float newR[16];
    for (int row = 0; row < 4; row++)
    {
        for (int col = 0; col < 4; col++)
        {
            newR[row * 4 + col] = 0;
            for (int k = 0; k < 4; k++)
            {
                newR[row * 4 + col] += incR[row * 4 + k] * rotationMatrix_[k * 4 + col];
            }
        }
    }
    
    // Copy back
    for (int i = 0; i < 16; i++)
    {
        rotationMatrix_[i] = newR[i];
    }
}

void Marble::updatePhysics(float dt)
{
    // Calculate input direction based on keys
    float forceX = 0.0f, forceY = 0.0f;
    
    if (inputForward_) forceY += 1.0f;
    if (inputBackward_) forceY -= 1.0f;
    if (inputRight_) forceX += 1.0f;
    if (inputLeft_) forceX -= 1.0f;
    
    // Normalize if diagonal
    float forceMag = sqrtf(forceX * forceX + forceY * forceY);
    if (forceMag > 0.001f)
    {
        forceX = forceX / forceMag * moveForce_;
        forceY = forceY / forceMag * moveForce_;
    }
    
    // Apply input force
    Vector3D inputForce = {forceX, forceY, 0.0f};
    Physics::applyForce(physicsBody_, inputForce, dt);
    
    // Apply rolling friction when grounded
    if (isGrounded_)
    {
        float rollingFriction = physicsBody_.material.rollingFriction;
        physicsBody_.velocity.sXYZ.X *= (1.0f - rollingFriction);
        physicsBody_.velocity.sXYZ.Y *= (1.0f - rollingFriction);
    }
    
    // Apply air drag
    Physics::applyDrag(physicsBody_, 0.5f, dt);
    
    // Clamp velocity
    Physics::clampVelocity(physicsBody_, maxSpeed_);
    
    // Update physics (applies gravity and moves position)
    Physics::updateSphere(physicsBody_, dt, true);
    
    // Update rotation matrix based on rolling
    updateRotationMatrix(dt);
    
    // Sync pose with physics position
    Pose newPose = getPose();
    newPose.Tx = physicsBody_.position.sXYZ.X;
    newPose.Ty = physicsBody_.position.sXYZ.Y;
    newPose.Tz = physicsBody_.position.sXYZ.Z;
    setPose(newPose);
    
    // Reset jump ability when grounded
    if (isGrounded_)
    {
        canJump_ = true;
    }
}

void Marble::jump()
{
    if (isGrounded_ && canJump_)
    {
        Vector3D jumpForce = {0, 0, jumpImpulse_};
        Physics::applyImpulse(physicsBody_, jumpForce);
        isGrounded_ = false;
        canJump_ = false;
    }
}

void Marble::setPosition(float x, float y, float z)
{
    physicsBody_.position = Point3D{x, y, z};
    Pose newPose = getPose();
    newPose.Tx = x;
    newPose.Ty = y;
    newPose.Tz = z;
    setPose(newPose);
}

void Marble::setPosition(const Point3D& pos)
{
    setPosition(pos.sXYZ.X, pos.sXYZ.Y, pos.sXYZ.Z);
}

void Marble::setVelocity(float vx, float vy, float vz)
{
    physicsBody_.velocity = Vector3D{vx, vy, vz};
}

void Marble::setVelocity(const Vector3D& vel)
{
    physicsBody_.velocity = vel;
}

void Marble::setGrounded(bool grounded)
{
    isGrounded_ = grounded;
}

void Marble::reset(const Point3D& position)
{
    setPosition(position);
    physicsBody_.velocity = Vector3D::NULL_VECT3D;
    physicsBody_.angularVelocity = Vector3D::NULL_VECT3D;
    
    // Reset rotation matrix to identity
    for (int i = 0; i < 16; i++)
    {
        rotationMatrix_[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
    
    isGrounded_ = false;
    canJump_ = true;
}

void Marble::draw_() const
{
    setCurrentRenderingMaterial(getMaterial());
    
    glPushMatrix();
    
    // Apply accumulated rotation matrix for realistic rolling
    glMultMatrixf(rotationMatrix_);
    
    // Bind texture if available
    bool hasTexture = (textureID_ > 0);
    if (hasTexture)
    {
        TextureManager::bindTexture(textureID_);
    }
    
    // Draw as a stack of rings (triangle strips)
    for (unsigned int i = 0; i < vertex_.size() - 1; i++)
    {
        glBegin(GL_TRIANGLE_STRIP);
        for (size_t j = 0; j < vertex_[0].size(); j++)
        {
            // Upper vertex
            glNormal3fv(vertNormal_[i + 1][j].vXYZ);
            if (hasTexture) glTexCoord2f(texCoordU_[i + 1][j], texCoordV_[i + 1][j]);
            glVertex3fv(vertex_[i + 1][j].vXYZ);
            
            // Lower vertex
            glNormal3fv(vertNormal_[i][j].vXYZ);
            if (hasTexture) glTexCoord2f(texCoordU_[i][j], texCoordV_[i][j]);
            glVertex3fv(vertex_[i][j].vXYZ);
        }
        // Close the ring
        glNormal3fv(vertNormal_[i + 1][0].vXYZ);
        if (hasTexture) glTexCoord2f(1.0f, texCoordV_[i + 1][0]);
        glVertex3fv(vertex_[i + 1][0].vXYZ);
        
        glNormal3fv(vertNormal_[i][0].vXYZ);
        if (hasTexture) glTexCoord2f(1.0f, texCoordV_[i][0]);
        glVertex3fv(vertex_[i][0].vXYZ);
        glEnd();
    }
    
    // Top cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 0.0f, 1.0f);
    if (hasTexture) glTexCoord2f(0.5f, 1.0f);
    glVertex3f(0.f, 0.f, radius_);
    
    size_t lastI = vertex_.size() - 1;
    for (size_t j = 0; j < vertex_[0].size(); j++)
    {
        glNormal3fv(vertNormal_[lastI][j].vXYZ);
        if (hasTexture) glTexCoord2f(texCoordU_[lastI][j], texCoordV_[lastI][j]);
        glVertex3fv(vertex_[lastI][j].vXYZ);
    }
    glNormal3fv(vertNormal_[lastI][0].vXYZ);
    if (hasTexture) glTexCoord2f(1.0f, texCoordV_[lastI][0]);
    glVertex3fv(vertex_[lastI][0].vXYZ);
    glEnd();
    
    // Bottom cap
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0.0f, 0.0f, -1.0f);
    if (hasTexture) glTexCoord2f(0.5f, 0.0f);
    glVertex3f(0.f, 0.f, -radius_);
    
    for (size_t j = 0, invJ = vertex_[0].size() - 1; j < vertex_[0].size(); j++, invJ--)
    {
        glNormal3fv(vertNormal_[0][invJ].vXYZ);
        if (hasTexture) glTexCoord2f(texCoordU_[0][invJ], texCoordV_[0][invJ]);
        glVertex3fv(vertex_[0][invJ].vXYZ);
    }
    glNormal3fv(vertNormal_[0][vertex_[0].size() - 1].vXYZ);
    if (hasTexture) glTexCoord2f(0.0f, texCoordV_[0][0]);
    glVertex3fv(vertex_[0][vertex_[0].size() - 1].vXYZ);
    glEnd();
    
    if (hasTexture)
    {
        TextureManager::unbindTexture();
    }
    
    glPopMatrix();
}

bool Marble::rayHits(const Ray3D& ray) const
{
    // Simple sphere-ray intersection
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
        
        return dist2 <= radius_ * radius_;
    }
    
    return false;
}
