//
//  OBJLoader.cpp
//  Marble Game
//
//  OBJ file loader implementation
//

#include "glPlatform.h"
#include "OBJLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>
#include <algorithm>
#include <map>

using namespace std;
using namespace csc406;

OBJMesh OBJLoader::load(const string& filepath)
{
    OBJMesh mesh;
    mesh.isValid = false;
    
    ifstream file(filepath);
    if (!file.is_open())
    {
        cerr << "OBJLoader: Failed to open file: " << filepath << endl;
        return mesh;
    }
    
    // Extract name from filepath
    size_t lastSlash = filepath.find_last_of("/\\");
    size_t lastDot = filepath.find_last_of(".");
    if (lastSlash == string::npos) lastSlash = 0;
    else lastSlash++;
    mesh.name = filepath.substr(lastSlash, lastDot - lastSlash);
    
    string line;
    int lineNum = 0;
    
    while (getline(file, line))
    {
        lineNum++;
        
        // Skip empty lines and comments
        if (line.empty() || line[0] == '#')
            continue;
        
        istringstream iss(line);
        string prefix;
        iss >> prefix;
        
        if (prefix == "v")  // Vertex position
        {
            Point3D vertex;
            iss >> vertex.sXYZ.X >> vertex.sXYZ.Y >> vertex.sXYZ.Z;
            mesh.vertices.push_back(vertex);
        }
        else if (prefix == "vn")  // Vertex normal
        {
            Vector3D normal;
            iss >> normal.sXYZ.X >> normal.sXYZ.Y >> normal.sXYZ.Z;
            mesh.normals.push_back(normal);
        }
        else if (prefix == "vt")  // Texture coordinate
        {
            float u, v;
            iss >> u >> v;
            mesh.texCoords.push_back(u);
            mesh.texCoords.push_back(v);
        }
        else if (prefix == "f")  // Face
        {
            // Parse face - can be in formats:
            // f v1 v2 v3
            // f v1/vt1 v2/vt2 v3/vt3
            // f v1/vt1/vn1 v2/vt2/vn2 v3/vt3/vn3
            // f v1//vn1 v2//vn2 v3//vn3
            
            vector<unsigned int> vertIndices;
            vector<unsigned int> texIndices;
            vector<unsigned int> normIndices;
            
            string vertexData;
            while (iss >> vertexData)
            {
                unsigned int vi = 0, ti = 0, ni = 0;
                
                // Replace '/' with spaces for easier parsing
                replace(vertexData.begin(), vertexData.end(), '/', ' ');
                istringstream viss(vertexData);
                
                // Count slashes to determine format
                int slashCount = count(line.begin(), line.end(), '/');
                
                viss >> vi;
                vertIndices.push_back(vi - 1);  // OBJ indices are 1-based
                
                if (viss >> ti)
                {
                    if (ti > 0) texIndices.push_back(ti - 1);
                }
                if (viss >> ni)
                {
                    if (ni > 0) normIndices.push_back(ni - 1);
                }
            }
            
            // Triangulate if more than 3 vertices (fan triangulation)
            for (size_t i = 1; i + 1 < vertIndices.size(); i++)
            {
                OBJFace face;
                face.vertexIndices[0] = vertIndices[0];
                face.vertexIndices[1] = vertIndices[i];
                face.vertexIndices[2] = vertIndices[i + 1];
                
                face.hasTexCoords = !texIndices.empty();
                face.hasNormals = !normIndices.empty();
                
                if (face.hasTexCoords && texIndices.size() > i + 1)
                {
                    face.texCoordIndices[0] = texIndices[0];
                    face.texCoordIndices[1] = texIndices[i];
                    face.texCoordIndices[2] = texIndices[i + 1];
                }
                
                if (face.hasNormals && normIndices.size() > i + 1)
                {
                    face.normalIndices[0] = normIndices[0];
                    face.normalIndices[1] = normIndices[i];
                    face.normalIndices[2] = normIndices[i + 1];
                }
                
                mesh.faces.push_back(face);
            }
        }
    }
    
    file.close();
    
    if (mesh.vertices.empty() || mesh.faces.empty())
    {
        cerr << "OBJLoader: No valid geometry found in: " << filepath << endl;
        return mesh;
    }
    
    // Compute bounds
    computeBounds(mesh);
    
    // Compute normals if not present
    if (mesh.normals.empty())
    {
        computeVertexNormals(mesh);
    }
    
    // Assemble the mesh for rendering
    assembleMesh(mesh);
    
    mesh.isValid = true;
    
    cout << "OBJLoader: Loaded '" << mesh.name << "' with "
         << mesh.vertices.size() << " vertices, "
         << mesh.faces.size() << " faces" << endl;
    
    return mesh;
}

void OBJLoader::computeBounds(OBJMesh& mesh)
{
    if (mesh.vertices.empty()) return;
    
    mesh.minBounds = mesh.vertices[0];
    mesh.maxBounds = mesh.vertices[0];
    
    for (const auto& v : mesh.vertices)
    {
        mesh.minBounds.sXYZ.X = min(mesh.minBounds.sXYZ.X, v.sXYZ.X);
        mesh.minBounds.sXYZ.Y = min(mesh.minBounds.sXYZ.Y, v.sXYZ.Y);
        mesh.minBounds.sXYZ.Z = min(mesh.minBounds.sXYZ.Z, v.sXYZ.Z);
        
        mesh.maxBounds.sXYZ.X = max(mesh.maxBounds.sXYZ.X, v.sXYZ.X);
        mesh.maxBounds.sXYZ.Y = max(mesh.maxBounds.sXYZ.Y, v.sXYZ.Y);
        mesh.maxBounds.sXYZ.Z = max(mesh.maxBounds.sXYZ.Z, v.sXYZ.Z);
    }
    
    mesh.center.sXYZ.X = (mesh.minBounds.sXYZ.X + mesh.maxBounds.sXYZ.X) * 0.5f;
    mesh.center.sXYZ.Y = (mesh.minBounds.sXYZ.Y + mesh.maxBounds.sXYZ.Y) * 0.5f;
    mesh.center.sXYZ.Z = (mesh.minBounds.sXYZ.Z + mesh.maxBounds.sXYZ.Z) * 0.5f;
}

Vector3D OBJLoader::computeTriangleNormal(const Point3D& v0, const Point3D& v1, const Point3D& v2)
{
    // Edge vectors
    float e1x = v1.sXYZ.X - v0.sXYZ.X;
    float e1y = v1.sXYZ.Y - v0.sXYZ.Y;
    float e1z = v1.sXYZ.Z - v0.sXYZ.Z;
    
    float e2x = v2.sXYZ.X - v0.sXYZ.X;
    float e2y = v2.sXYZ.Y - v0.sXYZ.Y;
    float e2z = v2.sXYZ.Z - v0.sXYZ.Z;
    
    // Cross product
    Vector3D normal;
    normal.sXYZ.X = e1y * e2z - e1z * e2y;
    normal.sXYZ.Y = e1z * e2x - e1x * e2z;
    normal.sXYZ.Z = e1x * e2y - e1y * e2x;
    
    // Normalize
    float len = sqrtf(normal.sXYZ.X * normal.sXYZ.X + 
                      normal.sXYZ.Y * normal.sXYZ.Y + 
                      normal.sXYZ.Z * normal.sXYZ.Z);
    
    if (len > 0.0001f)
    {
        normal.sXYZ.X /= len;
        normal.sXYZ.Y /= len;
        normal.sXYZ.Z /= len;
    }
    
    return normal;
}

void OBJLoader::computeFaceNormals(OBJMesh& mesh)
{
    mesh.normals.clear();
    mesh.normals.reserve(mesh.faces.size());
    
    for (auto& face : mesh.faces)
    {
        const Point3D& v0 = mesh.vertices[face.vertexIndices[0]];
        const Point3D& v1 = mesh.vertices[face.vertexIndices[1]];
        const Point3D& v2 = mesh.vertices[face.vertexIndices[2]];
        
        Vector3D normal = computeTriangleNormal(v0, v1, v2);
        mesh.normals.push_back(normal);
        
        // Set the normal index for all vertices of this face
        unsigned int normalIdx = mesh.normals.size() - 1;
        face.normalIndices[0] = normalIdx;
        face.normalIndices[1] = normalIdx;
        face.normalIndices[2] = normalIdx;
        face.hasNormals = true;
    }
}

void OBJLoader::computeVertexNormals(OBJMesh& mesh)
{
    // Initialize normals to zero
    mesh.normals.clear();
    mesh.normals.resize(mesh.vertices.size(), Vector3D::NULL_VECT3D);
    
    // Accumulate face normals at each vertex
    for (auto& face : mesh.faces)
    {
        const Point3D& v0 = mesh.vertices[face.vertexIndices[0]];
        const Point3D& v1 = mesh.vertices[face.vertexIndices[1]];
        const Point3D& v2 = mesh.vertices[face.vertexIndices[2]];
        
        Vector3D faceNormal = computeTriangleNormal(v0, v1, v2);
        
        // Add to each vertex normal
        for (int i = 0; i < 3; i++)
        {
            unsigned int vi = face.vertexIndices[i];
            mesh.normals[vi].sXYZ.X += faceNormal.sXYZ.X;
            mesh.normals[vi].sXYZ.Y += faceNormal.sXYZ.Y;
            mesh.normals[vi].sXYZ.Z += faceNormal.sXYZ.Z;
            
            // Set normal indices to match vertex indices
            face.normalIndices[i] = vi;
        }
        face.hasNormals = true;
    }
    
    // Normalize all vertex normals
    for (auto& normal : mesh.normals)
    {
        float len = sqrtf(normal.sXYZ.X * normal.sXYZ.X + 
                          normal.sXYZ.Y * normal.sXYZ.Y + 
                          normal.sXYZ.Z * normal.sXYZ.Z);
        
        if (len > 0.0001f)
        {
            normal.sXYZ.X /= len;
            normal.sXYZ.Y /= len;
            normal.sXYZ.Z /= len;
        }
    }
}

void OBJLoader::normalizeMesh(OBJMesh& mesh, bool scaleToUnit)
{
    computeBounds(mesh);
    
    // Center the mesh
    for (auto& v : mesh.vertices)
    {
        v.sXYZ.X -= mesh.center.sXYZ.X;
        v.sXYZ.Y -= mesh.center.sXYZ.Y;
        v.sXYZ.Z -= mesh.center.sXYZ.Z;
    }
    
    if (scaleToUnit)
    {
        // Find max dimension
        float dx = mesh.maxBounds.sXYZ.X - mesh.minBounds.sXYZ.X;
        float dy = mesh.maxBounds.sXYZ.Y - mesh.minBounds.sXYZ.Y;
        float dz = mesh.maxBounds.sXYZ.Z - mesh.minBounds.sXYZ.Z;
        float maxDim = max({dx, dy, dz});
        
        if (maxDim > 0.0001f)
        {
            float scale = 1.0f / maxDim;
            for (auto& v : mesh.vertices)
            {
                v.sXYZ.X *= scale;
                v.sXYZ.Y *= scale;
                v.sXYZ.Z *= scale;
            }
        }
    }
    
    // Recompute bounds
    computeBounds(mesh);
    
    // Re-assemble if already assembled
    if (!mesh.assembledVertices.empty())
    {
        assembleMesh(mesh);
    }
}

void OBJLoader::assembleMesh(OBJMesh& mesh)
{
    mesh.assembledVertices.clear();
    mesh.indices.clear();
    
    // Create a map from unique vertex combinations to indices
    map<tuple<unsigned int, unsigned int, unsigned int>, unsigned int> vertexMap;
    
    for (const auto& face : mesh.faces)
    {
        for (int i = 0; i < 3; i++)
        {
            unsigned int vi = face.vertexIndices[i];
            unsigned int ti = face.hasTexCoords ? face.texCoordIndices[i] : 0;
            unsigned int ni = face.hasNormals ? face.normalIndices[i] : vi;
            
            auto key = make_tuple(vi, ti, ni);
            auto it = vertexMap.find(key);
            
            if (it != vertexMap.end())
            {
                mesh.indices.push_back(it->second);
            }
            else
            {
                OBJVertex vertex;
                
                // Position
                vertex.x = mesh.vertices[vi].sXYZ.X;
                vertex.y = mesh.vertices[vi].sXYZ.Y;
                vertex.z = mesh.vertices[vi].sXYZ.Z;
                
                // Normal
                if (face.hasNormals && ni < mesh.normals.size())
                {
                    vertex.nx = mesh.normals[ni].sXYZ.X;
                    vertex.ny = mesh.normals[ni].sXYZ.Y;
                    vertex.nz = mesh.normals[ni].sXYZ.Z;
                }
                else
                {
                    vertex.nx = 0.0f;
                    vertex.ny = 1.0f;
                    vertex.nz = 0.0f;
                }
                
                // Texture coordinates
                if (face.hasTexCoords && (ti * 2 + 1) < mesh.texCoords.size())
                {
                    vertex.u = mesh.texCoords[ti * 2];
                    vertex.v = mesh.texCoords[ti * 2 + 1];
                }
                else
                {
                    vertex.u = 0.0f;
                    vertex.v = 0.0f;
                }
                
                unsigned int newIndex = mesh.assembledVertices.size();
                mesh.assembledVertices.push_back(vertex);
                mesh.indices.push_back(newIndex);
                vertexMap[key] = newIndex;
            }
        }
    }
}
