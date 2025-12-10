//
//  TextureManager.cpp
//  Marble Game
//
//  Texture loading and management implementation
//

#include "TextureManager.h"
#include <iostream>
#include <cmath>
#include <cstdlib>

// stb_image implementation
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;
using namespace csc406;

unordered_map<string, GLuint> TextureManager::textureCache_;

GLuint TextureManager::loadTexture(const string& filepath, GLenum wrapMode, GLenum filterMode)
{
    // Check cache first
    auto it = textureCache_.find(filepath);
    if (it != textureCache_.end())
    {
        return it->second;
    }
    
    // Load image using stb_image
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);  // OpenGL expects bottom-left origin
    unsigned char* data = stbi_load(filepath.c_str(), &width, &height, &channels, 0);
    
    if (!data)
    {
        cerr << "TextureManager: Failed to load texture: " << filepath << endl;
        cerr << "  Reason: " << stbi_failure_reason() << endl;
        return 0;
    }
    
    // Determine format based on channels
    GLenum format;
    switch (channels)
    {
        case 1: format = GL_LUMINANCE; break;
        case 2: format = GL_LUMINANCE_ALPHA; break;
        case 3: format = GL_RGB; break;
        case 4: format = GL_RGBA; break;
        default:
            cerr << "TextureManager: Unsupported channel count: " << channels << endl;
            stbi_image_free(data);
            return 0;
    }
    
    // Generate OpenGL texture
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    // Set texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filterMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filterMode);
    
    // Upload texture data
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    
    // Generate mipmaps if using mipmap filter
    if (filterMode == GL_LINEAR_MIPMAP_LINEAR || filterMode == GL_LINEAR_MIPMAP_NEAREST)
    {
        gluBuild2DMipmaps(GL_TEXTURE_2D, format, width, height, format, GL_UNSIGNED_BYTE, data);
    }
    
    // Cleanup
    stbi_image_free(data);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Cache the texture
    textureCache_[filepath] = textureID;
    
    cout << "TextureManager: Loaded texture '" << filepath << "' (" 
         << width << "x" << height << ", " << channels << " channels)" << endl;
    
    return textureID;
}

GLuint TextureManager::getTexture(const string& name)
{
    auto it = textureCache_.find(name);
    if (it != textureCache_.end())
    {
        return it->second;
    }
    return 0;
}

void TextureManager::bindTexture(GLuint textureID)
{
    if (textureID > 0)
    {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, textureID);
    }
}

void TextureManager::unbindTexture()
{
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
}

void TextureManager::cleanup()
{
    for (auto& pair : textureCache_)
    {
        glDeleteTextures(1, &pair.second);
    }
    textureCache_.clear();
}

GLuint TextureManager::createCheckerTexture(int size, int checkerSize,
                                            unsigned char r1, unsigned char g1, unsigned char b1,
                                            unsigned char r2, unsigned char g2, unsigned char b2)
{
    unsigned char* data = new unsigned char[size * size * 3];
    
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            int idx = (y * size + x) * 3;
            bool isChecker1 = ((x / checkerSize) + (y / checkerSize)) % 2 == 0;
            
            if (isChecker1)
            {
                data[idx + 0] = r1;
                data[idx + 1] = g1;
                data[idx + 2] = b1;
            }
            else
            {
                data[idx + 0] = r2;
                data[idx + 1] = g2;
                data[idx + 2] = b2;
            }
        }
    }
    
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    
    delete[] data;
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Cache with a generated name
    string name = "checker_" + to_string(size) + "_" + to_string(checkerSize);
    textureCache_[name] = textureID;
    
    return textureID;
}

GLuint TextureManager::createMarbleTexture(int size)
{
    unsigned char* data = new unsigned char[size * size * 3];
    
    // Simple procedural marble using sine waves
    for (int y = 0; y < size; y++)
    {
        for (int x = 0; x < size; x++)
        {
            int idx = (y * size + x) * 3;
            
            // Create marble-like pattern
            float fx = (float)x / size;
            float fy = (float)y / size;
            
            // Turbulence-like effect
            float noise = sinf(fx * 10.0f + sinf(fy * 15.0f) * 2.0f) * 0.5f + 0.5f;
            noise += sinf(fy * 8.0f + sinf(fx * 12.0f) * 1.5f) * 0.25f;
            noise = fminf(1.0f, fmaxf(0.0f, noise));
            
            // Blue-gray marble color
            unsigned char base = 180;
            unsigned char variation = (unsigned char)(noise * 60);
            
            data[idx + 0] = base - 40 + variation;      // R
            data[idx + 1] = base - 20 + variation;      // G
            data[idx + 2] = base + variation;           // B (more blue)
        }
    }
    
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    
    delete[] data;
    glBindTexture(GL_TEXTURE_2D, 0);
    
    string name = "marble_procedural_" + to_string(size);
    textureCache_[name] = textureID;
    
    return textureID;
}
