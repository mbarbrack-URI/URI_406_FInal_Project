//
//  Platform3D.cpp
//  Marble Game
//
//  Platform implementation with procedural generation
//

#include "Platform3D.h"
#include "TextureManager.h"
#include <cmath>
#include <random>
#include <algorithm>

using namespace std;
using namespace csc406;

unsigned int Platform3D::count_ = 0;
unsigned int Platform3D::liveCount_ = 0;

Platform3D::Platform3D(const Pose& pose, float width, float depth, float height,
                       PlatformType type, unsigned int numRows, unsigned int numCols)
    : GraphicObject3D(pose),
      width_(width),
      depth_(depth),
      height_(height),
      type_(type),
      animTime_(0.0f),
      animSpeed_(1.0f),
      animAmplitude_(1.0f),
      textureID_(0),
      numRows_(numRows),
      numCols_(numCols),
      index_(count_++)
{
    liveCount_++;
    
    // Set default material (gray stone)
    setMaterial(0.4f, 0.4f, 0.45f,   // ambient
               0.6f, 0.6f, 0.65f,   // diffuse
               0.3f, 0.3f, 0.3f,    // specular
               0.0f, 0.0f, 0.0f,    // emission
               0.3f);               // shininess
    
    buildMesh();
    updateBoundingBox();
}

Platform3D::~Platform3D()
{
    liveCount_--;
}

void Platform3D::buildMesh()
{
    float halfWidth = width_ * 0.5f;
    float halfDepth = depth_ * 0.5f;
    
    float xStep = width_ / (numCols_ - 1);
    float yStep = depth_ / (numRows_ - 1);
    
    // Initialize mesh arrays
    vector<Point3D> singleVertRow(numCols_, Point3D::NULL_VECT3D);
    vertex_ = vector<vector<Point3D>>(numRows_, singleVertRow);
    
    vector<Vector3D> singleNormalRow(numCols_, Vector3D::NULL_VECT3D);
    vertNormal_ = vector<vector<Vector3D>>(numRows_, singleNormalRow);
    
    vector<float> singleTexRow(numCols_, 0.0f);
    texCoordU_ = vector<vector<float>>(numRows_, singleTexRow);
    texCoordV_ = vector<vector<float>>(numRows_, singleTexRow);
    
    // Generate vertices based on platform type
    for (unsigned int i = 0; i < numRows_; i++)
    {
        float y = -halfDepth + i * yStep;
        float v = (float)i / (numRows_ - 1);
        
        for (unsigned int j = 0; j < numCols_; j++)
        {
            float x = -halfWidth + j * xStep;
            float u = (float)j / (numCols_ - 1);
            float z = height_;
            
            // Modify Z based on platform type
            switch (type_)
            {
                case PlatformType::FLAT:
                    // Already flat
                    break;
                    
                case PlatformType::RAMP:
                    // Ramp from back to front
                    z = height_ * (1.0f - v);
                    break;
                    
                case PlatformType::BRIDGE:
                    // Curved bridge shape
                    {
                        float centerDist = fabsf(u - 0.5f) * 2.0f;
                        z = height_ * (1.0f + 0.3f * (1.0f - centerDist * centerDist));
                    }
                    break;
                    
                case PlatformType::BUMPY:
                    // Wavy surface
                    z = height_ + 0.1f * sinf(u * M_PI * 4) * sinf(v * M_PI * 4);
                    break;
                    
                case PlatformType::ROTATING:
                case PlatformType::MOVING:
                    // These are animated, start flat
                    break;
            }
            
            vertex_[i][j] = Point3D{x, y, z};
            texCoordU_[i][j] = u * 2.0f;  // Tile texture
            texCoordV_[i][j] = v * 2.0f;
        }
    }
    
    computeNormals();
}

void Platform3D::computeNormals()
{
    // Compute vertex normals by averaging adjacent face normals
    for (unsigned int i = 0; i < numRows_; i++)
    {
        for (unsigned int j = 0; j < numCols_; j++)
        {
            Vector3D normal = {0, 0, 0};
            int count = 0;
            
            // Sample neighboring triangles
            for (int di = -1; di <= 0; di++)
            {
                for (int dj = -1; dj <= 0; dj++)
                {
                    int ni = i + di;
                    int nj = j + dj;
                    
                    if (ni >= 0 && ni < (int)numRows_ - 1 &&
                        nj >= 0 && nj < (int)numCols_ - 1)
                    {
                        // Compute face normal for this quad
                        Point3D& v0 = vertex_[ni][nj];
                        Point3D& v1 = vertex_[ni][nj + 1];
                        Point3D& v2 = vertex_[ni + 1][nj];
                        
                        float e1x = v1.sXYZ.X - v0.sXYZ.X;
                        float e1y = v1.sXYZ.Y - v0.sXYZ.Y;
                        float e1z = v1.sXYZ.Z - v0.sXYZ.Z;
                        
                        float e2x = v2.sXYZ.X - v0.sXYZ.X;
                        float e2y = v2.sXYZ.Y - v0.sXYZ.Y;
                        float e2z = v2.sXYZ.Z - v0.sXYZ.Z;
                        
                        normal.sXYZ.X += e1y * e2z - e1z * e2y;
                        normal.sXYZ.Y += e1z * e2x - e1x * e2z;
                        normal.sXYZ.Z += e1x * e2y - e1y * e2x;
                        count++;
                    }
                }
            }
            
            // Normalize
            float len = sqrtf(normal.sXYZ.X * normal.sXYZ.X +
                             normal.sXYZ.Y * normal.sXYZ.Y +
                             normal.sXYZ.Z * normal.sXYZ.Z);
            
            if (len > 0.0001f)
            {
                vertNormal_[i][j] = {normal.sXYZ.X / len,
                                     normal.sXYZ.Y / len,
                                     normal.sXYZ.Z / len};
            }
            else
            {
                vertNormal_[i][j] = {0, 0, 1};
            }
        }
    }
}

void Platform3D::updateBoundingBox()
{
    const Pose& pose = getPose();
    float halfWidth = width_ * 0.5f;
    float halfDepth = depth_ * 0.5f;
    
    boundingBox_.min = {pose.Tx - halfWidth, pose.Ty - halfDepth, pose.Tz};
    boundingBox_.max = {pose.Tx + halfWidth, pose.Ty + halfDepth, pose.Tz + height_};
    
    // Setup collision planes
    collisionPlanes_.clear();
    
    // Top surface
    collisionPlanes_.push_back({
        {pose.Tx, pose.Ty, pose.Tz + height_},
        {0, 0, 1}
    });
    
    // Side walls (for bouncing)
    collisionPlanes_.push_back({{pose.Tx - halfWidth, pose.Ty, pose.Tz}, {-1, 0, 0}});
    collisionPlanes_.push_back({{pose.Tx + halfWidth, pose.Ty, pose.Tz}, {1, 0, 0}});
    collisionPlanes_.push_back({{pose.Tx, pose.Ty - halfDepth, pose.Tz}, {0, -1, 0}});
    collisionPlanes_.push_back({{pose.Tx, pose.Ty + halfDepth, pose.Tz}, {0, 1, 0}});
}

void Platform3D::updateAnimation(float dt)
{
    animTime_ += dt;
    
    Pose pose = getPose();
    
    switch (type_)
    {
        case PlatformType::ROTATING:
            pose.Yaw = animTime_ * animSpeed_;
            break;
            
        case PlatformType::MOVING:
            pose.Tx = pose.Tx + sinf(animTime_ * animSpeed_) * animAmplitude_ * dt;
            break;
            
        default:
            break;
    }
    
    setPose(pose);
    updateBoundingBox();
}

CollisionResult Platform3D::checkSphereCollision(const SphereBody& sphere) const
{
    // Check against bounding box first
    CollisionResult result = Physics::sphereAABBCollision(sphere, boundingBox_);
    
    if (result.hasCollision)
    {
        // Refine with top surface plane if collision is from above
        if (sphere.position.sXYZ.Z > boundingBox_.max.sXYZ.Z - sphere.radius * 2)
        {
            // Check if within X/Y bounds
            if (sphere.position.sXYZ.X >= boundingBox_.min.sXYZ.X &&
                sphere.position.sXYZ.X <= boundingBox_.max.sXYZ.X &&
                sphere.position.sXYZ.Y >= boundingBox_.min.sXYZ.Y &&
                sphere.position.sXYZ.Y <= boundingBox_.max.sXYZ.Y)
            {
                // Use top plane collision
                result = Physics::spherePlaneCollision(sphere, collisionPlanes_[0]);
            }
        }
    }
    
    return result;
}

PhysicsMaterial Platform3D::getMaterialPhysics() const
{
    return PhysicsMaterial::FLOOR;
}

void Platform3D::draw_() const
{
    setCurrentRenderingMaterial(getMaterial());
    
    bool hasTexture = (textureID_ > 0);
    if (hasTexture)
    {
        TextureManager::bindTexture(textureID_);
    }
    
    // Draw top surface as triangle strips
    for (unsigned int i = 0; i < numRows_ - 1; i++)
    {
        glBegin(GL_TRIANGLE_STRIP);
        for (unsigned int j = 0; j < numCols_; j++)
        {
            glNormal3fv(vertNormal_[i + 1][j].vXYZ);
            if (hasTexture) glTexCoord2f(texCoordU_[i + 1][j], texCoordV_[i + 1][j]);
            glVertex3fv(vertex_[i + 1][j].vXYZ);
            
            glNormal3fv(vertNormal_[i][j].vXYZ);
            if (hasTexture) glTexCoord2f(texCoordU_[i][j], texCoordV_[i][j]);
            glVertex3fv(vertex_[i][j].vXYZ);
        }
        glEnd();
    }
    
    // Draw sides
    float halfWidth = width_ * 0.5f;
    float halfDepth = depth_ * 0.5f;
    
    glBegin(GL_QUADS);
    
    // Front side
    glNormal3f(0, -1, 0);
    glVertex3f(-halfWidth, -halfDepth, 0);
    glVertex3f(halfWidth, -halfDepth, 0);
    glVertex3f(halfWidth, -halfDepth, height_);
    glVertex3f(-halfWidth, -halfDepth, height_);
    
    // Back side
    glNormal3f(0, 1, 0);
    glVertex3f(halfWidth, halfDepth, 0);
    glVertex3f(-halfWidth, halfDepth, 0);
    glVertex3f(-halfWidth, halfDepth, height_);
    glVertex3f(halfWidth, halfDepth, height_);
    
    // Left side
    glNormal3f(-1, 0, 0);
    glVertex3f(-halfWidth, halfDepth, 0);
    glVertex3f(-halfWidth, -halfDepth, 0);
    glVertex3f(-halfWidth, -halfDepth, height_);
    glVertex3f(-halfWidth, halfDepth, height_);
    
    // Right side
    glNormal3f(1, 0, 0);
    glVertex3f(halfWidth, -halfDepth, 0);
    glVertex3f(halfWidth, halfDepth, 0);
    glVertex3f(halfWidth, halfDepth, height_);
    glVertex3f(halfWidth, -halfDepth, height_);
    
    // Bottom
    glNormal3f(0, 0, -1);
    glVertex3f(-halfWidth, -halfDepth, 0);
    glVertex3f(-halfWidth, halfDepth, 0);
    glVertex3f(halfWidth, halfDepth, 0);
    glVertex3f(halfWidth, -halfDepth, 0);
    
    glEnd();
    
    if (hasTexture)
    {
        TextureManager::unbindTexture();
    }
}

bool Platform3D::rayHits(const Ray3D& ray) const
{
    // Simple AABB ray intersection
    // For now, return false - could implement proper ray-AABB test
    return false;
}

// ============================================================================
// LevelGenerator Implementation
// ============================================================================

vector<shared_ptr<Platform3D>> LevelGenerator::generateLevel(
    const LevelConfig& config,
    const Point3D& startPos)
{
    vector<shared_ptr<Platform3D>> platforms;
    
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<float> sizeDist(config.minPlatformSize, config.maxPlatformSize);
    uniform_real_distribution<float> gapDist(0.5f, config.maxGapDistance);
    uniform_real_distribution<float> heightDist(-config.heightVariation, config.heightVariation);
    uniform_real_distribution<float> angleDist(-M_PI / 4, M_PI / 4);
    uniform_real_distribution<float> typeDist(0.0f, 1.0f);
    
    Point3D currentPos = startPos;
    float currentAngle = 0.0f;
    
    for (int i = 0; i < config.numPlatforms; i++)
    {
        float width = sizeDist(gen);
        float depth = sizeDist(gen);
        
        // Adjust size based on difficulty (harder = smaller platforms)
        float sizeMultiplier = 1.0f - config.difficulty * 0.3f;
        width *= sizeMultiplier;
        depth *= sizeMultiplier;
        
        // Minimum size
        width = max(width, 1.5f);
        depth = max(depth, 1.5f);
        
        // Get platform type
        PlatformType type = getRandomPlatformType(config.difficulty);
        
        // Create platform
        Pose pose = {currentPos.sXYZ.X, currentPos.sXYZ.Y, currentPos.sXYZ.Z,
                    0, 0, 0};
        
        auto platform = make_shared<Platform3D>(pose, width, depth, 0.3f, type);
        platforms.push_back(platform);
        
        // Calculate next platform position
        float gap = gapDist(gen) * (1.0f + config.difficulty * 0.5f);
        float heightChange = heightDist(gen);
        
        // Change direction occasionally
        if (typeDist(gen) > 0.7f)
        {
            currentAngle += angleDist(gen);
        }
        
        // Move to next position
        float moveDistance = depth * 0.5f + gap + sizeDist(gen) * 0.5f;
        currentPos.sXYZ.X += cosf(currentAngle) * moveDistance;
        currentPos.sXYZ.Y += sinf(currentAngle) * moveDistance;
        currentPos.sXYZ.Z += heightChange;
        
        // Keep Z positive
        if (currentPos.sXYZ.Z < 0) currentPos.sXYZ.Z = 0;
    }
    
    return platforms;
}

vector<Point3D> LevelGenerator::generateGemPositions(
    const vector<shared_ptr<Platform3D>>& platforms,
    float gemsPerPlatform)
{
    vector<Point3D> gemPositions;
    
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<float> countDist(0.0f, 1.0f);
    uniform_real_distribution<float> posDist(-0.3f, 0.3f);
    
    for (const auto& platform : platforms)
    {
        // Determine number of gems for this platform
        int numGems = 0;
        float accumulator = gemsPerPlatform;
        while (accumulator >= 1.0f)
        {
            numGems++;
            accumulator -= 1.0f;
        }
        if (countDist(gen) < accumulator)
        {
            numGems++;
        }
        
        // Place gems on platform
        const Pose& pose = platform->getPose();
        float width = platform->getWidth();
        float depth = platform->getDepth();
        float height = platform->getHeight();
        
        for (int i = 0; i < numGems; i++)
        {
            Point3D gemPos;
            gemPos.sXYZ.X = pose.Tx + posDist(gen) * width;
            gemPos.sXYZ.Y = pose.Ty + posDist(gen) * depth;
            gemPos.sXYZ.Z = pose.Tz + height + 0.5f;  // Float above platform
            
            gemPositions.push_back(gemPos);
        }
    }
    
    return gemPositions;
}

PlatformType LevelGenerator::getRandomPlatformType(float difficulty)
{
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<float> dist(0.0f, 1.0f);
    
    float r = dist(gen);
    
    // More complex platforms at higher difficulty
    if (difficulty < 0.3f)
    {
        return PlatformType::FLAT;
    }
    else if (difficulty < 0.5f)
    {
        if (r < 0.7f) return PlatformType::FLAT;
        else return PlatformType::RAMP;
    }
    else if (difficulty < 0.7f)
    {
        if (r < 0.4f) return PlatformType::FLAT;
        else if (r < 0.6f) return PlatformType::RAMP;
        else if (r < 0.8f) return PlatformType::BRIDGE;
        else return PlatformType::BUMPY;
    }
    else
    {
        if (r < 0.2f) return PlatformType::FLAT;
        else if (r < 0.4f) return PlatformType::RAMP;
        else if (r < 0.6f) return PlatformType::BRIDGE;
        else if (r < 0.8f) return PlatformType::BUMPY;
        else return PlatformType::MOVING;
    }
}
