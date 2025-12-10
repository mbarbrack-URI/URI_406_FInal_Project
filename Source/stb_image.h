/* stb_image - v2.28 - public domain image loader
 * 
 * Download the full version from: https://github.com/nothings/stb/blob/master/stb_image.h
 * 
 * This is a minimal stub - replace with the full stb_image.h for actual use.
 * 
 * USAGE:
 *   #define STB_IMAGE_IMPLEMENTATION
 *   #include "stb_image.h"
 */

#ifndef STBI_INCLUDE_STB_IMAGE_H
#define STBI_INCLUDE_STB_IMAGE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// Basic function declarations
extern unsigned char *stbi_load(char const *filename, int *x, int *y, int *channels_in_file, int desired_channels);
extern void stbi_image_free(void *retval_from_stbi_load);
extern void stbi_set_flip_vertically_on_load(int flag_true_if_should_flip);
extern const char *stbi_failure_reason(void);

#ifdef __cplusplus
}
#endif

#ifdef STB_IMAGE_IMPLEMENTATION

static int stbi__flip_vertically = 0;
static const char* stbi__error_reason = "stb_image stub - please download full version";

void stbi_set_flip_vertically_on_load(int flag_true_if_should_flip)
{
    stbi__flip_vertically = flag_true_if_should_flip;
}

const char *stbi_failure_reason(void)
{
    return stbi__error_reason;
}

// Minimal BMP/TGA loader implementation
unsigned char *stbi_load(char const *filename, int *x, int *y, int *channels_in_file, int desired_channels)
{
    FILE *f = fopen(filename, "rb");
    if (!f) {
        stbi__error_reason = "Unable to open file";
        return NULL;
    }
    
    // Read first bytes to detect format
    unsigned char header[18];
    if (fread(header, 1, 18, f) != 18) {
        fclose(f);
        stbi__error_reason = "Unable to read header";
        return NULL;
    }
    
    // Check for BMP
    if (header[0] == 'B' && header[1] == 'M') {
        // BMP file
        fseek(f, 0, SEEK_SET);
        
        unsigned char bmp_header[54];
        if (fread(bmp_header, 1, 54, f) != 54) {
            fclose(f);
            stbi__error_reason = "Invalid BMP header";
            return NULL;
        }
        
        int width = *(int*)&bmp_header[18];
        int height = *(int*)&bmp_header[22];
        short bpp = *(short*)&bmp_header[28];
        
        if (bpp != 24 && bpp != 32) {
            fclose(f);
            stbi__error_reason = "Only 24/32-bit BMP supported";
            return NULL;
        }
        
        int channels = bpp / 8;
        int row_size = ((width * channels + 3) / 4) * 4;
        
        unsigned char *data = (unsigned char*)malloc(width * height * channels);
        if (!data) {
            fclose(f);
            stbi__error_reason = "Out of memory";
            return NULL;
        }
        
        unsigned char *row = (unsigned char*)malloc(row_size);
        
        for (int y_pos = 0; y_pos < height; y_pos++) {
            int dest_y = stbi__flip_vertically ? (height - 1 - y_pos) : y_pos;
            if (fread(row, 1, row_size, f) != (size_t)row_size) {
                free(data);
                free(row);
                fclose(f);
                stbi__error_reason = "Unexpected end of file";
                return NULL;
            }
            
            for (int x_pos = 0; x_pos < width; x_pos++) {
                int src_idx = x_pos * channels;
                int dst_idx = (dest_y * width + x_pos) * channels;
                
                // BMP stores BGR, convert to RGB
                data[dst_idx + 0] = row[src_idx + 2];
                data[dst_idx + 1] = row[src_idx + 1];
                data[dst_idx + 2] = row[src_idx + 0];
                if (channels == 4) {
                    data[dst_idx + 3] = row[src_idx + 3];
                }
            }
        }
        
        free(row);
        fclose(f);
        
        *x = width;
        *y = height;
        *channels_in_file = channels;
        
        return data;
    }
    
    fclose(f);
    stbi__error_reason = "Unknown image format (stub only supports BMP). Download full stb_image.h";
    return NULL;
}

void stbi_image_free(void *retval_from_stbi_load)
{
    free(retval_from_stbi_load);
}

#endif // STB_IMAGE_IMPLEMENTATION

#endif // STBI_INCLUDE_STB_IMAGE_H
