//
//  TextureManager.h
//  Marble Game
//
//  Texture loading and management using stb_image
//

#ifndef TEXTURE_MANAGER_H
#define TEXTURE_MANAGER_H

#include "glPlatform.h"
#include <string>
#include <unordered_map>

namespace csc406
{

class TextureManager
{
private:
    static std::unordered_map<std::string, GLuint> textureCache_;
    
public:
    /**
     * Load a texture from file and return its OpenGL texture ID
     * @param filepath Path to the image file (supports PNG, JPG, BMP, TGA)
     * @param wrapMode GL_REPEAT, GL_CLAMP, etc.
     * @param filterMode GL_LINEAR, GL_NEAREST, etc.
     * @return OpenGL texture ID, or 0 on failure
     */
    static GLuint loadTexture(const std::string& filepath,
                              GLenum wrapMode = GL_REPEAT,
                              GLenum filterMode = GL_LINEAR);
    
    /**
     * Get a previously loaded texture by name
     * @param name The filepath used when loading
     * @return OpenGL texture ID, or 0 if not found
     */
    static GLuint getTexture(const std::string& name);
    
    /**
     * Bind a texture for rendering
     * @param textureID The OpenGL texture ID
     */
    static void bindTexture(GLuint textureID);
    
    /**
     * Unbind current texture
     */
    static void unbindTexture();
    
    /**
     * Free all loaded textures
     */
    static void cleanup();
    
    /**
     * Generate a procedural checker texture
     * @param size Texture size (power of 2 recommended)
     * @param checkerSize Size of each checker square
     * @param color1 First color (RGB, 0-255)
     * @param color2 Second color (RGB, 0-255)
     * @return OpenGL texture ID
     */
    static GLuint createCheckerTexture(int size, int checkerSize,
                                       unsigned char r1, unsigned char g1, unsigned char b1,
                                       unsigned char r2, unsigned char g2, unsigned char b2);
    
    /**
     * Generate a procedural marble texture
     * @param size Texture size
     * @return OpenGL texture ID
     */
    static GLuint createMarbleTexture(int size);
};

} // namespace csc406

#endif // TEXTURE_MANAGER_H
