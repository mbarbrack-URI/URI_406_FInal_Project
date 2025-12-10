//
//  Level.cpp
//  Marble Game
//
//  Level management implementation
//

#include "Level.h"
#include <cmath>
#include <random>
#include <iostream>
#include <fstream>

using namespace std;
using namespace csc406;

// ============================================================================
// Portal Implementation
// ============================================================================

unsigned int Portal::count_ = 0;
unsigned int Portal::liveCount_ = 0;

Portal::Portal(const Pose& pose, float radius)
    : GraphicObject3D(pose),
      radius_(radius),
      animTime_(0.0f),
      activated_(false),
      index_(count_++)
{
    liveCount_++;
    
    // Glowing blue material
    setMaterial(0.1f, 0.3f, 0.8f,   // ambient
               0.2f, 0.5f, 1.0f,   // diffuse
               0.5f, 0.7f, 1.0f,   // specular
               0.1f, 0.3f, 0.6f,   // emission
               0.8f);              // shininess
}

Portal::~Portal()
{
    liveCount_--;
}

void Portal::updateAnimation(float dt)
{
    animTime_ += dt;
}

bool Portal::checkActivation(const Point3D& marblePos, float marbleRadius)
{
    if (activated_) return true;
    
    const Pose& pose = getPose();
    
    float dx = marblePos.sXYZ.X - pose.Tx;
    float dy = marblePos.sXYZ.Y - pose.Ty;
    float dz = marblePos.sXYZ.Z - pose.Tz;
    
    float dist2 = dx*dx + dy*dy + dz*dz;
    float activationDist = radius_ + marbleRadius;
    
    if (dist2 < activationDist * activationDist)
    {
        activated_ = true;
        return true;
    }
    
    return false;
}

void Portal::draw_() const
{
    setCurrentRenderingMaterial(getMaterial());
    
    // Animated rotation
    glRotatef(animTime_ * 60.0f, 0, 0, 1);
    
    // Draw as a torus (ring)
    float innerRadius = radius_ * 0.1f;
    float outerRadius = radius_;
    int numSides = 16;
    int numRings = 32;
    
    for (int i = 0; i < numRings; i++)
    {
        float theta1 = (float)i / numRings * 2.0f * M_PI;
        float theta2 = (float)(i + 1) / numRings * 2.0f * M_PI;
        
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= numSides; j++)
        {
            float phi = (float)j / numSides * 2.0f * M_PI;
            
            for (int k = 0; k < 2; k++)
            {
                float theta = (k == 0) ? theta1 : theta2;
                
                float x = (outerRadius + innerRadius * cosf(phi)) * cosf(theta);
                float y = (outerRadius + innerRadius * cosf(phi)) * sinf(theta);
                float z = innerRadius * sinf(phi);
                
                float nx = cosf(phi) * cosf(theta);
                float ny = cosf(phi) * sinf(theta);
                float nz = sinf(phi);
                
                glNormal3f(nx, ny, nz);
                glVertex3f(x, y, z);
            }
        }
        glEnd();
    }
    
    // Inner glow (simple disc)
    float pulseScale = 0.8f + 0.2f * sinf(animTime_ * 5.0f);
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 0, 1);
    glVertex3f(0, 0, 0);
    for (int i = 0; i <= 32; i++)
    {
        float angle = (float)i / 32 * 2.0f * M_PI;
        glVertex3f(cosf(angle) * outerRadius * pulseScale,
                  sinf(angle) * outerRadius * pulseScale, 0);
    }
    glEnd();
}

bool Portal::rayHits(const Ray3D& ray) const
{
    return false;  // Portal is not clickable
}

// ============================================================================
// Level Implementation
// ============================================================================

Level::Level()
    : levelNumber_(1),
      totalGems_(0),
      collectedGems_(0),
      score_(0),
      completed_(false),
      spawnPoint_{0, 0, 1.0f},
      deathPlaneZ_(-10.0f),
      platformTexture_(0),
      gemTexture_(0)
{
}

Level::~Level()
{
}

void Level::generate(int levelNumber)
{
    levelNumber_ = levelNumber;
    completed_ = false;
    collectedGems_ = 0;
    score_ = 0;
    
    // Clear existing level
    platforms_.clear();
    gems_.clear();
    walls_.clear();
    portal_.reset();
    
    // Configure level generation based on level number
    LevelGenerator::LevelConfig config;
    config.numPlatforms = 5 + levelNumber * 2;
    config.minPlatformSize = 3.0f - levelNumber * 0.1f;
    config.maxPlatformSize = 6.0f - levelNumber * 0.15f;
    config.maxGapDistance = 1.5f + levelNumber * 0.2f;
    config.heightVariation = 0.5f + levelNumber * 0.1f;
    config.difficulty = min(1.0f, levelNumber * 0.1f);
    
    // Clamp sizes
    config.minPlatformSize = max(1.5f, config.minPlatformSize);
    config.maxPlatformSize = max(2.5f, config.maxPlatformSize);
    
    // Generate platforms
    spawnPoint_ = {0, 0, 0.5f};
    platforms_ = LevelGenerator::generateLevel(config, spawnPoint_);
    
    // Apply texture to platforms
    if (platformTexture_ > 0)
    {
        for (auto& platform : platforms_)
        {
            platform->setTexture(platformTexture_);
        }
    }
    
    // Generate gem positions
    vector<Point3D> gemPositions = LevelGenerator::generateGemPositions(
        platforms_, 1.5f + levelNumber * 0.3f);
    
    // Create gems with varying types
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<float> typeDist(0.0f, 1.0f);
    
    for (const auto& pos : gemPositions)
    {
        GemType type;
        float r = typeDist(gen);
        if (r < 0.1f) type = GemType::DIAMOND;
        else if (r < 0.3f) type = GemType::RUBY;
        else if (r < 0.5f) type = GemType::EMERALD;
        else type = GemType::SAPPHIRE;
        
        Pose gemPose = {pos.sXYZ.X, pos.sXYZ.Y, pos.sXYZ.Z, 0, 0, 0};
        gems_.push_back(make_shared<Gem>(gemPose, 0.25f, type));
    }
    
    totalGems_ = gems_.size();
    
    // Create portal at the last platform
    if (!platforms_.empty())
    {
        const Pose& lastPlatform = platforms_.back()->getPose();
        Pose portalPose = {lastPlatform.Tx, lastPlatform.Ty,
                          lastPlatform.Tz + platforms_.back()->getHeight() + 1.0f,
                          M_PI / 2, 0, 0};
        portal_ = make_shared<Portal>(portalPose, 1.2f);
    }
    
    // Set death plane below lowest platform
    deathPlaneZ_ = -5.0f;
    for (const auto& platform : platforms_)
    {
        float z = platform->getPose().Tz;
        if (z < deathPlaneZ_ + 5.0f)
        {
            deathPlaneZ_ = z - 10.0f;
        }
    }
    
    cout << "Level " << levelNumber << " generated: "
         << platforms_.size() << " platforms, "
         << gems_.size() << " gems" << endl;
}

bool Level::loadFromFile(const string& filepath)
{
    // TODO: Implement level loading from file
    // For now, just generate a level
    generate(1);
    return true;
}

void Level::update(float dt)
{
    // Update platform animations
    for (auto& platform : platforms_)
    {
        platform->updateAnimation(dt);
    }
    
    // Update gem animations
    for (auto& gem : gems_)
    {
        gem->updateAnimation(dt);
    }
    
    // Update portal animation
    if (portal_)
    {
        portal_->updateAnimation(dt);
    }
}

void Level::draw() const
{
    // Draw platforms
    for (const auto& platform : platforms_)
    {
        platform->draw();
    }
    
    // Draw gems
    for (const auto& gem : gems_)
    {
        gem->draw();
    }
    
    // Draw portal
    if (portal_)
    {
        portal_->draw();
    }
}

void Level::checkCollisions(Marble& marble)
{
    SphereBody& body = marble.getPhysicsBody();
    bool grounded = false;
    
    // Check collision with each platform
    for (const auto& platform : platforms_)
    {
        CollisionResult result = platform->checkSphereCollision(body);
        
        if (result.hasCollision)
        {
            Physics::resolveCollision(body, result, platform->getMaterialPhysics());
            
            // Check if grounded (collision from above)
            if (result.contactNormal.sXYZ.Z > 0.7f)
            {
                grounded = true;
            }
        }
    }
    
    // Check collision with walls
    for (const auto& wall : walls_)
    {
        CollisionResult result = Physics::sphereAABBCollision(body, wall.bounds);
        
        if (result.hasCollision)
        {
            Physics::resolveCollision(body, result, wall.material);
        }
    }
    
    marble.setGrounded(grounded);
    
    // Sync marble position with physics body
    marble.setPosition(body.position);
}

int Level::checkGemCollection(const Marble& marble)
{
    int pointsEarned = 0;
    Point3D marblePos = marble.getPosition();
    float marbleRadius = marble.getRadius();
    
    for (auto& gem : gems_)
    {
        if (gem->checkCollection(marblePos, marbleRadius))
        {
            pointsEarned += gem->getPointValue();
            collectedGems_++;
        }
    }
    
    score_ += pointsEarned;
    return pointsEarned;
}

bool Level::checkPortal(const Marble& marble)
{
    if (!portal_ || completed_) return false;
    
    if (portal_->checkActivation(marble.getPosition(), marble.getRadius()))
    {
        completed_ = true;
        return true;
    }
    
    return false;
}

bool Level::checkFall(const Marble& marble) const
{
    return marble.getPosition().sXYZ.Z < deathPlaneZ_;
}

void Level::reset()
{
    completed_ = false;
    collectedGems_ = 0;
    score_ = 0;
    
    // Reset all gems
    for (auto& gem : gems_)
    {
        gem->reset();
    }
    
    // Reset portal
    if (portal_)
    {
        portal_->reset();
    }
}

void Level::setPlatformTexture(GLuint textureID)
{
    platformTexture_ = textureID;
    for (auto& platform : platforms_)
    {
        platform->setTexture(textureID);
    }
}

void Level::setGemTexture(GLuint textureID)
{
    gemTexture_ = textureID;
}

void Level::addWall(const AABB& bounds, const PhysicsMaterial& material)
{
    walls_.push_back({bounds, material});
}

void Level::addBoundaryWalls(float minX, float maxX, float minY, float maxY, float height)
{
    float wallThickness = 0.5f;
    
    // Left wall
    addWall({{minX - wallThickness, minY, -10}, {minX, maxY, height}});
    
    // Right wall
    addWall({{maxX, minY, -10}, {maxX + wallThickness, maxY, height}});
    
    // Front wall
    addWall({{minX, minY - wallThickness, -10}, {maxX, minY, height}});
    
    // Back wall
    addWall({{minX, maxY, -10}, {maxX, maxY + wallThickness, height}});
}
