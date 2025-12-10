//
//  Gem.h
//  Marble Game
//
//  Collectible gem object
//

#ifndef GEM_H
#define GEM_H

#include "GraphicObject3D.h"
#include "Physics.h"

namespace csc406
{

enum class GemType
{
    DIAMOND,
    RUBY,
    EMERALD,
    SAPPHIRE
};

class Gem : public GraphicObject3D
{
private:
    // Mesh data for the gem (octahedron shape)
    std::vector<Point3D> vertices_;
    std::vector<Vector3D> normals_;
    std::vector<unsigned int> indices_;
    
    float size_;
    float rotationSpeed_;
    float bobSpeed_;
    float bobAmplitude_;
    float baseHeight_;
    float animTime_;
    
    GemType gemType_;
    bool collected_;
    int pointValue_;
    
    // Collision
    float collisionRadius_;
    
    unsigned int index_;
    static unsigned int count_;
    static unsigned int liveCount_;

protected:
    void draw_() const override;
    void buildMesh();

public:
    Gem(const Pose& pose, float size = 0.3f, GemType type = GemType::DIAMOND);
    ~Gem();
    
    // Animation
    void updateAnimation(float dt);
    
    // Collection
    bool checkCollection(const Point3D& marblePos, float marbleRadius);
    void collect();
    bool isCollected() const { return collected_; }
    void reset();
    
    // Properties
    GemType getGemType() const { return gemType_; }
    int getPointValue() const { return pointValue_; }
    float getCollisionRadius() const { return collisionRadius_; }
    
    // Position
    Point3D getPosition() const;
    
    bool rayHits(const Ray3D& ray) const override;
    unsigned int getIndex() const override { return index_; }
    
    static unsigned int getCount() { return count_; }
    static unsigned int getLiveCount() { return liveCount_; }
};

} // namespace csc406

#endif // GEM_H
