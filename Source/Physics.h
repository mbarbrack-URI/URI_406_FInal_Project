//
//  Physics.h
//  Marble Game
//
//  Physics system for ball rolling, bouncing, and collision detection
//

#ifndef PHYSICS_H
#define PHYSICS_H

#include "glPlatform.h"
#include "common.h"
#include <vector>

namespace csc406
{

/**
 * Axis-Aligned Bounding Box
 */
struct AABB
{
    Point3D min;
    Point3D max;
    
    bool contains(const Point3D& point) const;
    bool intersects(const AABB& other) const;
};

/**
 * Plane defined by point and normal
 */
struct Plane
{
    Point3D point;
    Vector3D normal;
    
    float distanceTo(const Point3D& p) const;
};

/**
 * Collision result information
 */
struct CollisionResult
{
    bool hasCollision;
    Point3D contactPoint;
    Vector3D contactNormal;
    float penetrationDepth;
};

/**
 * Physics material properties
 */
struct PhysicsMaterial
{
    float friction;      // 0 to 1
    float restitution;   // Bounciness, 0 to 1
    float rollingFriction;
    
    static const PhysicsMaterial DEFAULT;
    static const PhysicsMaterial MARBLE;
    static const PhysicsMaterial FLOOR;
    static const PhysicsMaterial WALL;
    static const PhysicsMaterial BOUNCY;
};

/**
 * Physics body for a sphere (the marble)
 */
struct SphereBody
{
    Point3D position;
    Vector3D velocity;
    Vector3D angularVelocity;
    float radius;
    float mass;
    PhysicsMaterial material;
    
    // For rolling calculation
    Vector3D lastMoveDirection;
};

/**
 * Physics system class
 */
class Physics
{
public:
    // Gravity constant
    static constexpr float GRAVITY = -9.81f;
    
    /**
     * Update a sphere body with physics simulation
     * @param body The sphere body to update
     * @param dt Delta time in seconds
     * @param applyGravity Whether to apply gravity
     */
    static void updateSphere(SphereBody& body, float dt, bool applyGravity = true);
    
    /**
     * Apply force to a sphere
     * @param body The sphere body
     * @param force Force vector
     * @param dt Delta time
     */
    static void applyForce(SphereBody& body, const Vector3D& force, float dt);
    
    /**
     * Apply impulse (instant velocity change) to a sphere
     * @param body The sphere body
     * @param impulse Impulse vector
     */
    static void applyImpulse(SphereBody& body, const Vector3D& impulse);
    
    /**
     * Calculate rolling angular velocity from linear velocity
     * For a rolling sphere: ω = v / r (perpendicular to velocity)
     * @param linearVelocity The linear velocity
     * @param radius Sphere radius
     * @return Angular velocity vector
     */
    static Vector3D calculateRollingAngularVelocity(const Vector3D& linearVelocity, float radius);
    
    /**
     * Check collision between sphere and plane
     */
    static CollisionResult spherePlaneCollision(const SphereBody& sphere, const Plane& plane);
    
    /**
     * Check collision between sphere and AABB
     */
    static CollisionResult sphereAABBCollision(const SphereBody& sphere, const AABB& box);
    
    /**
     * Check collision between two spheres
     */
    static CollisionResult sphereSphereCollision(const SphereBody& sphere1, const SphereBody& sphere2);
    
    /**
     * Resolve collision by reflecting velocity
     * @param body The sphere body
     * @param collision Collision information
     * @param otherMaterial Material of the collided surface
     */
    static void resolveCollision(SphereBody& body, const CollisionResult& collision,
                                 const PhysicsMaterial& otherMaterial);
    
    /**
     * Clamp velocity to prevent tunneling
     */
    static void clampVelocity(SphereBody& body, float maxSpeed);
    
    /**
     * Apply air resistance / drag
     */
    static void applyDrag(SphereBody& body, float dragCoefficient, float dt);
    
    /**
     * Reflect a vector about a normal
     */
    static Vector3D reflect(const Vector3D& v, const Vector3D& normal);
    
    /**
     * Normalize a vector
     */
    static Vector3D normalize(const Vector3D& v);
    
    /**
     * Vector dot product
     */
    static float dot(const Vector3D& a, const Vector3D& b);
    
    /**
     * Vector cross product
     */
    static Vector3D cross(const Vector3D& a, const Vector3D& b);
    
    /**
     * Vector length
     */
    static float length(const Vector3D& v);
    
    /**
     * Vector length squared
     */
    static float lengthSquared(const Vector3D& v);
};

} // namespace csc406

#endif // PHYSICS_H
