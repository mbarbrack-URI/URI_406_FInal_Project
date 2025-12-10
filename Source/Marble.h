//
//  Marble.h
//  Marble Game
//
//  Player-controlled marble with rolling and bouncing physics
//

#ifndef MARBLE_H
#define MARBLE_H

#include "GraphicObject3D.h"
#include "Physics.h"
#include <vector>

namespace csc406
{

class Marble : public GraphicObject3D
{
private:
    // Mesh data for textured sphere
    std::vector<std::vector<Point3D>> vertex_;
    std::vector<std::vector<Vector3D>> vertNormal_;
    std::vector<std::vector<float>> texCoordU_;
    std::vector<std::vector<float>> texCoordV_;
    
    // Physics body
    SphereBody physicsBody_;
    
    // Accumulated rotation matrix for realistic rolling
    float rotationMatrix_[16];
    
    // Rendering properties
    float radius_;
    GLuint textureID_;
    unsigned int numRows_;
    unsigned int numCols_;
    
    // Input state
    bool inputForward_;
    bool inputBackward_;
    bool inputLeft_;
    bool inputRight_;
    bool inputJump_;
    
    // Movement parameters
    float moveForce_;
    float jumpImpulse_;
    float maxSpeed_;
    bool isGrounded_;
    bool canJump_;
    
    // Object tracking
    unsigned int index_;
    static unsigned int count_;
    static unsigned int liveCount_;

protected:
    void draw_() const override;
    
    // Helper to update rotation matrix from angular velocity
    void updateRotationMatrix(float dt);
    
    // Build the sphere mesh with texture coordinates
    void buildMesh();

public:
    Marble(const Pose& pose, float radius, unsigned int numRows = 32, unsigned int numCols = 64);
    ~Marble();
    
    // Physics update
    void updatePhysics(float dt);
    
    // Input handling
    void setInputForward(bool pressed) { inputForward_ = pressed; }
    void setInputBackward(bool pressed) { inputBackward_ = pressed; }
    void setInputLeft(bool pressed) { inputLeft_ = pressed; }
    void setInputRight(bool pressed) { inputRight_ = pressed; }
    void jump();
    
    // Physics access
    SphereBody& getPhysicsBody() { return physicsBody_; }
    const SphereBody& getPhysicsBody() const { return physicsBody_; }
    
    // Set position directly
    void setPosition(float x, float y, float z);
    void setPosition(const Point3D& pos);
    
    // Get position
    Point3D getPosition() const { return physicsBody_.position; }
    
    // Set velocity
    void setVelocity(float vx, float vy, float vz);
    void setVelocity(const Vector3D& vel);
    
    // Get velocity
    Vector3D getVelocity() const { return physicsBody_.velocity; }
    
    // Ground state
    void setGrounded(bool grounded);
    bool isGrounded() const { return isGrounded_; }
    
    // Movement parameters
    void setMoveForce(float force) { moveForce_ = force; }
    void setJumpImpulse(float impulse) { jumpImpulse_ = impulse; }
    void setMaxSpeed(float speed) { maxSpeed_ = speed; }
    
    // Texture
    void setTexture(GLuint textureID) { textureID_ = textureID; }
    
    // Radius access
    float getRadius() const { return radius_; }
    
    // Reset marble to starting position
    void reset(const Point3D& position);
    
    bool rayHits(const Ray3D& ray) const override;
    unsigned int getIndex() const override { return index_; }
    
    static unsigned int getCount() { return count_; }
    static unsigned int getLiveCount() { return liveCount_; }
};

} // namespace csc406

#endif // MARBLE_H
