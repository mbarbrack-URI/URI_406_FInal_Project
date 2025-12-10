//
//  OBJLoader.h
//  Marble Game
//
//  Simple OBJ file loader supporting vertices, normals, and texture coordinates
//

#ifndef OBJ_LOADER_H
#define OBJ_LOADER_H

#include "glPlatform.h"
#include <string>
#include <vector>
#include "common.h"

namespace csc406
{

/**
 * Structure to hold a single vertex with all its attributes
 */
struct OBJVertex
{
    float x, y, z;      // Position
    float nx, ny, nz;   // Normal
    float u, v;         // Texture coordinates
};

/**
 * Structure to hold face indices
 */
struct OBJFace
{
    unsigned int vertexIndices[3];
    unsigned int normalIndices[3];
    unsigned int texCoordIndices[3];
    bool hasNormals;
    bool hasTexCoords;
};

/**
 * Structure to hold the loaded mesh data
 */
struct OBJMesh
{
    std::vector<Point3D> vertices;
    std::vector<Vector3D> normals;
    std::vector<float> texCoords;  // Stored as pairs (u, v)
    std::vector<OBJFace> faces;
    
    // Computed bounds
    Point3D minBounds;
    Point3D maxBounds;
    Point3D center;
    
    // Final assembled vertex data for rendering
    std::vector<OBJVertex> assembledVertices;
    std::vector<unsigned int> indices;
    
    bool isValid;
    std::string name;
};

/**
 * OBJ file loader class
 */
class OBJLoader
{
public:
    /**
     * Load an OBJ file
     * @param filepath Path to the .obj file
     * @return Loaded mesh data
     */
    static OBJMesh load(const std::string& filepath);
    
    /**
     * Compute face normals for a mesh that doesn't have them
     * @param mesh The mesh to compute normals for
     */
    static void computeFaceNormals(OBJMesh& mesh);
    
    /**
     * Compute smooth vertex normals by averaging face normals
     * @param mesh The mesh to compute normals for
     */
    static void computeVertexNormals(OBJMesh& mesh);
    
    /**
     * Center the mesh at origin and optionally scale to unit size
     * @param mesh The mesh to normalize
     * @param scaleToUnit If true, scale to fit in unit cube
     */
    static void normalizeMesh(OBJMesh& mesh, bool scaleToUnit = false);
    
    /**
     * Assemble the mesh data into a format ready for rendering
     * (combines vertices, normals, and texcoords based on face definitions)
     * @param mesh The mesh to assemble
     */
    static void assembleMesh(OBJMesh& mesh);
    
private:
    static void computeBounds(OBJMesh& mesh);
    static Vector3D computeTriangleNormal(const Point3D& v0, const Point3D& v1, const Point3D& v2);
};

} // namespace csc406

#endif // OBJ_LOADER_H
