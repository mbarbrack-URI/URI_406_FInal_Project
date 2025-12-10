//
//  Level.h
//  Marble Game
//
//  Level management - holds platforms, gems, obstacles, and portal
//

#ifndef LEVEL_H
#define LEVEL_H

#include "Platform3D.h"
#include "Gem.h"
#include "Marble.h"
#include "MeshObject3D.h"
#include <vector>
#include <memory>

namespace csc406
{

/**
 * Exit portal that completes the level
 */
class Portal : public GraphicObject3D
{
private:
    float radius_;
    float animTime_;
    bool activated_;
    
    unsigned int index_;
    static unsigned int count_;
    static unsigned int liveCount_;

protected:
    void draw_() const override;

public:
    Portal(const Pose& pose, float radius = 1.0f);
    ~Portal();
    
    void updateAnimation(float dt);
    bool checkActivation(const Point3D& marblePos, float marbleRadius);
    bool isActivated() const { return activated_; }
    void reset() { activated_ = false; }
    
    bool rayHits(const Ray3D& ray) const override;
    unsigned int getIndex() const override { return index_; }
};

/**
 * Wall obstacle for bouncing
 */
struct Wall
{
    AABB bounds;
    PhysicsMaterial material;
};

/**
 * Level class that manages all level elements
 */
class Level
{
private:
    // Level elements
    std::vector<std::shared_ptr<Platform3D>> platforms_;
    std::vector<std::shared_ptr<Gem>> gems_;
    std::vector<Wall> walls_;
    std::shared_ptr<Portal> portal_;
    
    // Level state
    int levelNumber_;
    int totalGems_;
    int collectedGems_;
    int score_;
    bool completed_;
    
    // Spawn point
    Point3D spawnPoint_;
    
    // Floor plane (for falling detection)
    float deathPlaneZ_;
    
    // Textures
    GLuint platformTexture_;
    GLuint gemTexture_;

public:
    Level();
    ~Level();
    
    /**
     * Generate a new level
     * @param levelNumber Level difficulty (1-10)
     */
    void generate(int levelNumber);
    
    /**
     * Load level from file (OBJ-based levels)
     * @param filepath Path to level definition file
     */
    bool loadFromFile(const std::string& filepath);
    
    /**
     * Update all level elements
     * @param dt Delta time
     */
    void update(float dt);
    
    /**
     * Draw all level elements
     */
    void draw() const;
    
    /**
     * Check marble collision with all platforms
     * @param marble The marble to check
     */
    void checkCollisions(Marble& marble);
    
    /**
     * Check gem collection
     * @param marble The marble
     * @return Points earned from collected gems
     */
    int checkGemCollection(const Marble& marble);
    
    /**
     * Check if marble reached the portal
     * @param marble The marble
     * @return True if level complete
     */
    bool checkPortal(const Marble& marble);
    
    /**
     * Check if marble fell below death plane
     * @param marble The marble
     * @return True if marble fell
     */
    bool checkFall(const Marble& marble) const;
    
    /**
     * Reset level state (gems, portal)
     */
    void reset();
    
    // Getters
    const Point3D& getSpawnPoint() const { return spawnPoint_; }
    int getScore() const { return score_; }
    int getCollectedGems() const { return collectedGems_; }
    int getTotalGems() const { return totalGems_; }
    bool isCompleted() const { return completed_; }
    int getLevelNumber() const { return levelNumber_; }
    
    // Textures
    void setPlatformTexture(GLuint textureID);
    void setGemTexture(GLuint textureID);
    
    // Add walls for bouncing
    void addWall(const AABB& bounds, const PhysicsMaterial& material = PhysicsMaterial::WALL);
    void addBoundaryWalls(float minX, float maxX, float minY, float maxY, float height);
};

} // namespace csc406

#endif // LEVEL_H
