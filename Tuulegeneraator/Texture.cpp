#include "Texture.h"

namespace
{
    GLenum getFormatFromChannels(int channels)
    {
        switch (channels)
        {
        case 1:
            return GL_RED;
        case 3:
            return GL_RGB;
        case 4:
            return GL_RGBA;
        default:
            return 0;
        }
    }
}

Texture::Texture(const char* image, const char* texType, GLuint slot)
{
    ID = 0;
    loaded = false;
    type = texType;

    int widthImg = 0, heightImg = 0, numColCh = 0;
    // glTF texture coordinates are authored for top-left image origin.
    // Keeping image data unflipped matches glTF UVs for imported models
    // (e.g. sword scene) and avoids rotated/upside-down-looking details.
    stbi_set_flip_vertically_on_load(false);

    unsigned char* bytes = stbi_load(image, &widthImg, &heightImg, &numColCh, 0);

    if (bytes == nullptr)
    {
        std::cout << "Failed to load texture: " << image;
        const char* reason = stbi_failure_reason();
        if (reason != nullptr)
        {
            std::cout << " (" << reason << ")";
        }
        std::cout << std::endl;
        return;
    }

    GLenum detectedFormat = getFormatFromChannels(numColCh);
    if (detectedFormat == 0)
    {
        std::cout << "Unsupported channel count " << numColCh << " for texture: " << image << std::endl;
        stbi_image_free(bytes);
        return;
    }

    GLenum format = detectedFormat;

    glGenTextures(1, &ID);
    glActiveTexture(GL_TEXTURE0 + slot);
	unit = slot;
    glBindTexture(GL_TEXTURE_2D, ID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    if (numColCh == 4)
        glTexImage2D
        (
            GL_TEXTURE_2D,
            0,
            format,
            widthImg,
            heightImg,
            0,
            format,
            GL_UNSIGNED_BYTE,
            bytes
        );
    else if (numColCh == 3)
        glTexImage2D
        (
            GL_TEXTURE_2D,
            0,
            format,
            widthImg,
            heightImg,
            0,
            format,
            GL_UNSIGNED_BYTE,
            bytes
        );
    else if (numColCh == 1)
        glTexImage2D
        (
            GL_TEXTURE_2D,
            0,
            format,
            widthImg,
            heightImg,
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            bytes
        );
    else
        throw std::invalid_argument("Automatic Texture type recognition failed");

    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(bytes);
    glBindTexture(GL_TEXTURE_2D, 0);

    loaded = true;
}

void Texture::texUnit(Shader& shader, const char* uniform, GLuint unit)
{
    if (!loaded) return;
    GLuint texUni = glGetUniformLocation(shader.ID, uniform);
    shader.Activate();
    glUniform1i(texUni, unit);
}

void Texture::Bind()
{
    if (!loaded) return;
	glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, ID);
}

void Texture::Unbind()
{
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Texture::Delete()
{
    if (ID != 0)
        glDeleteTextures(1, &ID);
}
