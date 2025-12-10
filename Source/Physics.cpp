//
//  Physics.cpp
//  Marble Game
//
//  Physics system implementation
//

#include "glPlatform.h"
#include "Physics.h"
#include <cmath>
#include <algorithm>

using namespace std;
using namespace csc406;

// Default physics materials
const PhysicsMaterial PhysicsMaterial::DEFAULT = {0.5f, 0.5f, 0.01f};
const PhysicsMaterial PhysicsMaterial::MARBLE = {0.3f, 0.6f, 0.005f};
const PhysicsMaterial PhysicsMaterial::FLOOR = {0.6f, 0.3f, 0.02f};
const PhysicsMaterial PhysicsMaterial::WALL = {0.4f, 0.7f, 0.01f};
const PhysicsMaterial PhysicsMaterial::BOUNCY = {0.2f, 0.95f, 0.001f};

// AABB methods
bool AABB::contains(const Point3D& point) const
{
    return point.sXYZ.X >= min.sXYZ.X && point.sXYZ.X <= max.sXYZ.X &&
           point.sXYZ.Y >= min.sXYZ.Y && point.sXYZ.Y <= max.sXYZ.Y &&
           point.sXYZ.Z >= min.sXYZ.Z && point.sXYZ.Z <= max.sXYZ.Z;
}

bool AABB::intersects(const AABB& other) const
{
    return min.sXYZ.X <= other.max.sXYZ.X && max.sXYZ.X >= other.min.sXYZ.X &&
           min.sXYZ.Y <= other.max.sXYZ.Y && max.sXYZ.Y >= other.min.sXYZ.Y &&
           min.sXYZ.Z <= other.max.sXYZ.Z && max.sXYZ.Z >= other.min.sXYZ.Z;
}

// Plane methods
float Plane::distanceTo(const Point3D& p) const
{
    return (p.sXYZ.X - point.sXYZ.X) * normal.sXYZ.X +
           (p.sXYZ.Y - point.sXYZ.Y) * normal.sXYZ.Y +
           (p.sXYZ.Z - point.sXYZ.Z) * normal.sXYZ.Z;
}

// Physics class implementation
void Physics::updateSphere(SphereBody& body, float dt, bool applyGravity)
{
    // Apply gravity
    if (applyGravity)
    {
        body.velocity.sXYZ.Z += GRAVITY * dt;
    }
    
    // Update position
    body.position.sXYZ.X += body.velocity.sXYZ.X * dt;
    body.position.sXYZ.Y += body.velocity.sXYZ.Y * dt;
    body.position.sXYZ.Z += body.velocity.sXYZ.Z * dt;
    
    // Calculate rolling angular velocity from horizontal movement
    float horizontalSpeed = sqrtf(body.velocity.sXYZ.X * body.velocity.sXYZ.X +
                                  body.velocity.sXYZ.Y * body.velocity.sXYZ.Y);
    
    if (horizontalSpeed > 0.001f)
    {
        // Direction of movement (normalized horizontal)
        float dirX = body.velocity.sXYZ.X / horizontalSpeed;
        float dirY = body.velocity.sXYZ.Y / horizontalSpeed;
        
        // Angular velocity perpendicular to movement direction
        // For rolling: ω = v / r, axis is perpendicular to velocity and up
        float angularSpeed = horizontalSpeed / body.radius;
        
        // Rotation axis is perpendicular to movement (cross with up vector)
        body.angularVelocity.sXYZ.X = -dirY * angularSpeed;
        body.angularVelocity.sXYZ.Y = dirX * angularSpeed;
        body.angularVelocity.sXYZ.Z = 0.0f;
        
        body.lastMoveDirection = Vector3D{dirX, dirY, 0.0f};
    }
}

void Physics::applyForce(SphereBody& body, const Vector3D& force, float dt)
{
    // F = ma, so a = F/m, then v += a*dt
    float invMass = 1.0f / body.mass;
    body.velocity.sXYZ.X += force.sXYZ.X * invMass * dt;
    body.velocity.sXYZ.Y += force.sXYZ.Y * invMass * dt;
    body.velocity.sXYZ.Z += force.sXYZ.Z * invMass * dt;
}

void Physics::applyImpulse(SphereBody& body, const Vector3D& impulse)
{
    float invMass = 1.0f / body.mass;
    body.velocity.sXYZ.X += impulse.sXYZ.X * invMass;
    body.velocity.sXYZ.Y += impulse.sXYZ.Y * invMass;
    body.velocity.sXYZ.Z += impulse.sXYZ.Z * invMass;
}

Vector3D Physics::calculateRollingAngularVelocity(const Vector3D& linearVelocity, float radius)
{
    // ω = v / r
    // For a ball rolling on a horizontal surface, the rotation axis is perpendicular
    // to the velocity vector and the surface normal (up vector)
    
    float vx = linearVelocity.sXYZ.X;
    float vy = linearVelocity.sXYZ.Y;
    float speed = sqrtf(vx * vx + vy * vy);
    
    if (speed < 0.0001f)
    {
        return Vector3D::NULL_VECT3D;
    }
    
    float angularSpeed = speed / radius;
    
    // Rotation axis perpendicular to velocity
    Vector3D axis;
    axis.sXYZ.X = -vy / speed;
    axis.sXYZ.Y = vx / speed;
    axis.sXYZ.Z = 0.0f;
    
    Vector3D angVel;
    angVel.sXYZ.X = axis.sXYZ.X * angularSpeed;
    angVel.sXYZ.Y = axis.sXYZ.Y * angularSpeed;
    angVel.sXYZ.Z = axis.sXYZ.Z * angularSpeed;
    
    return angVel;
}

CollisionResult Physics::spherePlaneCollision(const SphereBody& sphere, const Plane& plane)
{
    CollisionResult result;
    result.hasCollision = false;
    
    float dist = plane.distanceTo(sphere.position);
    
    if (dist < sphere.radius)
    {
        result.hasCollision = true;
        result.penetrationDepth = sphere.radius - dist;
        result.contactNormal = plane.normal;
        
        // Contact point on the plane
        result.contactPoint.sXYZ.X = sphere.position.sXYZ.X - plane.normal.sXYZ.X * dist;
        result.contactPoint.sXYZ.Y = sphere.position.sXYZ.Y - plane.normal.sXYZ.Y * dist;
        result.contactPoint.sXYZ.Z = sphere.position.sXYZ.Z - plane.normal.sXYZ.Z * dist;
    }
    
    return result;
}

CollisionResult Physics::sphereAABBCollision(const SphereBody& sphere, const AABB& box)
{
    CollisionResult result;
    result.hasCollision = false;
    
    // Find closest point on AABB to sphere center
    Point3D closest;
    closest.sXYZ.X = std::max(box.min.sXYZ.X, std::min(sphere.position.sXYZ.X, box.max.sXYZ.X));
    closest.sXYZ.Y = std::max(box.min.sXYZ.Y, std::min(sphere.position.sXYZ.Y, box.max.sXYZ.Y));
    closest.sXYZ.Z = std::max(box.min.sXYZ.Z, std::min(sphere.position.sXYZ.Z, box.max.sXYZ.Z));
    
    // Distance from closest point to sphere center
    float dx = sphere.position.sXYZ.X - closest.sXYZ.X;
    float dy = sphere.position.sXYZ.Y - closest.sXYZ.Y;
    float dz = sphere.position.sXYZ.Z - closest.sXYZ.Z;
    float dist2 = dx*dx + dy*dy + dz*dz;
    
    if (dist2 < sphere.radius * sphere.radius)
    {
        result.hasCollision = true;
        result.contactPoint = closest;
        
        float dist = sqrtf(dist2);
        if (dist > 0.0001f)
        {
            result.contactNormal.sXYZ.X = dx / dist;
            result.contactNormal.sXYZ.Y = dy / dist;
            result.contactNormal.sXYZ.Z = dz / dist;
            result.penetrationDepth = sphere.radius - dist;
        }
        else
        {
            // Sphere center inside box - push out along shortest axis
            float px1 = sphere.position.sXYZ.X - box.min.sXYZ.X;
            float px2 = box.max.sXYZ.X - sphere.position.sXYZ.X;
            float py1 = sphere.position.sXYZ.Y - box.min.sXYZ.Y;
            float py2 = box.max.sXYZ.Y - sphere.position.sXYZ.Y;
            float pz1 = sphere.position.sXYZ.Z - box.min.sXYZ.Z;
            float pz2 = box.max.sXYZ.Z - sphere.position.sXYZ.Z;
            
            float minPen = px1;
            result.contactNormal = Vector3D{-1, 0, 0};
            
            if (px2 < minPen) { minPen = px2; result.contactNormal = Vector3D{1, 0, 0}; }
            if (py1 < minPen) { minPen = py1; result.contactNormal = Vector3D{0, -1, 0}; }
            if (py2 < minPen) { minPen = py2; result.contactNormal = Vector3D{0, 1, 0}; }
            if (pz1 < minPen) { minPen = pz1; result.contactNormal = Vector3D{0, 0, -1}; }
            if (pz2 < minPen) { minPen = pz2; result.contactNormal = Vector3D{0, 0, 1}; }
            
            result.penetrationDepth = minPen + sphere.radius;
        }
    }
    
    return result;
}

CollisionResult Physics::sphereSphereCollision(const SphereBody& sphere1, const SphereBody& sphere2)
{
    CollisionResult result;
    result.hasCollision = false;
    
    float dx = sphere2.position.sXYZ.X - sphere1.position.sXYZ.X;
    float dy = sphere2.position.sXYZ.Y - sphere1.position.sXYZ.Y;
    float dz = sphere2.position.sXYZ.Z - sphere1.position.sXYZ.Z;
    float dist2 = dx*dx + dy*dy + dz*dz;
    
    float radiusSum = sphere1.radius + sphere2.radius;
    
    if (dist2 < radiusSum * radiusSum)
    {
        result.hasCollision = true;
        float dist = sqrtf(dist2);
        
        if (dist > 0.0001f)
        {
            result.contactNormal.sXYZ.X = dx / dist;
            result.contactNormal.sXYZ.Y = dy / dist;
            result.contactNormal.sXYZ.Z = dz / dist;
        }
        else
        {
            result.contactNormal = Vector3D{0, 0, 1};
        }
        
        result.penetrationDepth = radiusSum - dist;
        
        // Contact point at midpoint between surfaces
        float t = sphere1.radius / radiusSum;
        result.contactPoint.sXYZ.X = sphere1.position.sXYZ.X + dx * t;
        result.contactPoint.sXYZ.Y = sphere1.position.sXYZ.Y + dy * t;
        result.contactPoint.sXYZ.Z = sphere1.position.sXYZ.Z + dz * t;
    }
    
    return result;
}

void Physics::resolveCollision(SphereBody& body, const CollisionResult& collision,
                               const PhysicsMaterial& otherMaterial)
{
    if (!collision.hasCollision) return;
    
    // Combined restitution (bounciness)
    float restitution = body.material.restitution * otherMaterial.restitution;
    
    // Combined friction
    float friction = (body.material.friction + otherMaterial.friction) * 0.5f;
    
    // Velocity component along collision normal
    float vn = dot(body.velocity, collision.contactNormal);
    
    // Only resolve if moving into the surface
    if (vn < 0)
    {
        // Reflect velocity
        Vector3D reflected = reflect(body.velocity, collision.contactNormal);
        
        // Apply restitution
        body.velocity.sXYZ.X = reflected.sXYZ.X * restitution;
        body.velocity.sXYZ.Y = reflected.sXYZ.Y * restitution;
        body.velocity.sXYZ.Z = reflected.sXYZ.Z * restitution;
        
        // Apply friction to tangential component
        float newVn = dot(body.velocity, collision.contactNormal);
        Vector3D normalComponent;
        normalComponent.sXYZ.X = collision.contactNormal.sXYZ.X * newVn;
        normalComponent.sXYZ.Y = collision.contactNormal.sXYZ.Y * newVn;
        normalComponent.sXYZ.Z = collision.contactNormal.sXYZ.Z * newVn;
        
        Vector3D tangent;
        tangent.sXYZ.X = body.velocity.sXYZ.X - normalComponent.sXYZ.X;
        tangent.sXYZ.Y = body.velocity.sXYZ.Y - normalComponent.sXYZ.Y;
        tangent.sXYZ.Z = body.velocity.sXYZ.Z - normalComponent.sXYZ.Z;
        
        body.velocity.sXYZ.X = normalComponent.sXYZ.X + tangent.sXYZ.X * (1.0f - friction * 0.1f);
        body.velocity.sXYZ.Y = normalComponent.sXYZ.Y + tangent.sXYZ.Y * (1.0f - friction * 0.1f);
        body.velocity.sXYZ.Z = normalComponent.sXYZ.Z + tangent.sXYZ.Z * (1.0f - friction * 0.1f);
    }
    
    // Push out of collision
    body.position.sXYZ.X += collision.contactNormal.sXYZ.X * collision.penetrationDepth;
    body.position.sXYZ.Y += collision.contactNormal.sXYZ.Y * collision.penetrationDepth;
    body.position.sXYZ.Z += collision.contactNormal.sXYZ.Z * collision.penetrationDepth;
}

void Physics::clampVelocity(SphereBody& body, float maxSpeed)
{
    float speed2 = lengthSquared(body.velocity);
    if (speed2 > maxSpeed * maxSpeed)
    {
        float speed = sqrtf(speed2);
        body.velocity.sXYZ.X = body.velocity.sXYZ.X / speed * maxSpeed;
        body.velocity.sXYZ.Y = body.velocity.sXYZ.Y / speed * maxSpeed;
        body.velocity.sXYZ.Z = body.velocity.sXYZ.Z / speed * maxSpeed;
    }
}

void Physics::applyDrag(SphereBody& body, float dragCoefficient, float dt)
{
    float factor = 1.0f - dragCoefficient * dt;
    if (factor < 0) factor = 0;
    
    body.velocity.sXYZ.X *= factor;
    body.velocity.sXYZ.Y *= factor;
    body.velocity.sXYZ.Z *= factor;
}

Vector3D Physics::reflect(const Vector3D& v, const Vector3D& normal)
{
    float d = 2.0f * dot(v, normal);
    Vector3D result;
    result.sXYZ.X = v.sXYZ.X - d * normal.sXYZ.X;
    result.sXYZ.Y = v.sXYZ.Y - d * normal.sXYZ.Y;
    result.sXYZ.Z = v.sXYZ.Z - d * normal.sXYZ.Z;
    return result;
}

Vector3D Physics::normalize(const Vector3D& v)
{
    float len = length(v);
    if (len < 0.0001f) return Vector3D::NULL_VECT3D;
    
    Vector3D result;
    result.sXYZ.X = v.sXYZ.X / len;
    result.sXYZ.Y = v.sXYZ.Y / len;
    result.sXYZ.Z = v.sXYZ.Z / len;
    return result;
}

float Physics::dot(const Vector3D& a, const Vector3D& b)
{
    return a.sXYZ.X * b.sXYZ.X + a.sXYZ.Y * b.sXYZ.Y + a.sXYZ.Z * b.sXYZ.Z;
}

Vector3D Physics::cross(const Vector3D& a, const Vector3D& b)
{
    Vector3D result;
    result.sXYZ.X = a.sXYZ.Y * b.sXYZ.Z - a.sXYZ.Z * b.sXYZ.Y;
    result.sXYZ.Y = a.sXYZ.Z * b.sXYZ.X - a.sXYZ.X * b.sXYZ.Z;
    result.sXYZ.Z = a.sXYZ.X * b.sXYZ.Y - a.sXYZ.Y * b.sXYZ.X;
    return result;
}

float Physics::length(const Vector3D& v)
{
    return sqrtf(v.sXYZ.X * v.sXYZ.X + v.sXYZ.Y * v.sXYZ.Y + v.sXYZ.Z * v.sXYZ.Z);
}

float Physics::lengthSquared(const Vector3D& v)
{
    return v.sXYZ.X * v.sXYZ.X + v.sXYZ.Y * v.sXYZ.Y + v.sXYZ.Z * v.sXYZ.Z;
}
