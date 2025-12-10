//
//  Platform3D.h
//  Marble Game
//
//  Procedurally generated platforms for the marble game
//

#ifndef PLATFORM3D_H
#define PLATFORM3D_H

#include "GraphicObject3D.h"
#include "Physics.h"
#include <vector>

namespace csc406
{

enum class PlatformType
{
    FLAT,           // Simple flat platform
    RAMP,           // Angled ramp
    BRIDGE,         // Narrow bridge
    ROTATING,       // Platform that rotates
    MOVING,         // Platform that moves back and forth
    BUMPY           // Platform with bumps/waves
};

class Platform3D : public GraphicObject3D
{
private:
    // Mesh data
    std::vector<std::vector<Point3D>> vertex_;
    std::vector<std::vector<Vector3D>> vertNormal_;
    std::vector<std::vector<float>> texCoordU_;
    std::vector<std::vector<float>> texCoordV_;
    
    // Platform dimensions
    float width_;
    float depth_;
    float height_;
    
    // Platform type and behavior
    PlatformType type_;
    float animTime_;
    float animSpeed_;
    float animAmplitude_;
    
    // Collision bounds
    AABB boundingBox_;
    std::vector<Plane> collisionPlanes_;
    
    // Texture
    GLuint textureID_;
    
    // Mesh resolution
    unsigned int numRows_;
    unsigned int numCols_;
    
    unsigned int index_;
    static unsigned int count_;
    static unsigned int liveCount_;

protected:
    void draw_() const override;
    void buildMesh();
    void computeNormals();
    void updateBoundingBox();

public:
    Platform3D(const Pose& pose, float width, float depth, float height = 0.2f,
               PlatformType type = PlatformType::FLAT,
               unsigned int numRows = 8, unsigned int numCols = 8);
    ~Platform3D();
    
    // Animation update for moving/rotating platforms
    void updateAnimation(float dt);
    
    // Collision detection
    const AABB& getBoundingBox() const { return boundingBox_; }
    const std::vector<Plane>& getCollisionPlanes() const { return collisionPlanes_; }
    
    /**
     * Check collision with a sphere (marble)
     * @return Collision result with contact info
     */
    CollisionResult checkSphereCollision(const SphereBody& sphere) const;
    
    // Properties
    float getWidth() const { return width_; }
    float getDepth() const { return depth_; }
    float getHeight() const { return height_; }
    PlatformType getType() const { return type_; }
    
    // Texture
    void setTexture(GLuint textureID) { textureID_ = textureID; }
    
    // Physics material for collision response
    PhysicsMaterial getMaterialPhysics() const;
    
    bool rayHits(const Ray3D& ray) const override;
    unsigned int getIndex() const override { return index_; }
    
    static unsigned int getCount() { return count_; }
    static unsigned int getLiveCount() { return liveCount_; }
};

/**
 * Level generator that creates connected platforms
 */
class LevelGenerator
{
public:
    struct LevelConfig
    {
        int numPlatforms;
        float minPlatformSize;
        float maxPlatformSize;
        float maxGapDistance;
        float heightVariation;
        float difficulty;  // 0.0 to 1.0, affects gaps and platform sizes
    };
    
    /**
     * Generate a level with connected platforms
     * @param config Level configuration
     * @param startPos Starting position
     * @return Vector of generated platforms
     */
    static std::vector<std::shared_ptr<Platform3D>> generateLevel(
        const LevelConfig& config,
        const Point3D& startPos);
    
    /**
     * Generate gem positions for a level
     * @param platforms The platforms in the level
     * @param gemsPerPlatform Average gems per platform
     * @return Vector of gem positions
     */
    static std::vector<Point3D> generateGemPositions(
        const std::vector<std::shared_ptr<Platform3D>>& platforms,
        float gemsPerPlatform = 2.0f);
    
    /**
     * Get a random platform type based on difficulty
     */
    static PlatformType getRandomPlatformType(float difficulty);
};

} // namespace csc406

#endif // PLATFORM3D_H
