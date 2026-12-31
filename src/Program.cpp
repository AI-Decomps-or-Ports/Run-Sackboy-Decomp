#include "Shaders.h"

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>
#include <stdio.h>
#include <stdlib.h>

#define GL_SAMPLER_2D_SHADOW 0x8b62

namespace Resource { int GetDeviceVariant(); }

Program* g_pCurrentProgram;

/** Tells the shader which kind of device it runs on, with a line in front of its source. */
void ShaderSource(int shader, const char* source, bool es3) {
    if (es3 == true) {
        const char* parts[2] = {"#version 300 es\n", source};
        glShaderSource(shader, 2, parts, NULL);
    } else if (Resource::GetDeviceVariant() == 3) {
        const char* parts[2] = {"#define ADRENO\n", source};
        glShaderSource(shader, 2, parts, NULL);
    } else if (Resource::GetDeviceVariant() == 2) {
        const char* parts[2] = {"#define TEGRA\n", source};
        glShaderSource(shader, 2, parts, NULL);
    } else if (Resource::GetDeviceVariant() == 1) {
        const char* parts[2] = {"#define PVR\n", source};
        glShaderSource(shader, 2, parts, NULL);
    } else {
        const char* parts[2] = {"#define UNKNOWN\n", source};
        glShaderSource(shader, 2, parts, NULL);
    }
}

/** Compiles and links. ORIGINAL BEHAVIOR: error messages are fetched but shown nowhere. */
bool Program::Init(const char* vertexSource, const char* fragmentSource, bool es3) {
    id = 0;
    int logLength;
    int status;
    u32 vertexShader = glCreateShader(GL_VERTEX_SHADER);
    ShaderSource(vertexShader, vertexSource, es3);
    glCompileShader(vertexShader);
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &status);
    if (status == 0) {
        glGetShaderiv(vertexShader, GL_INFO_LOG_LENGTH, &logLength);
        int size = logLength;
        if (size > 0) {
            char* log = (char*)malloc(size);
            glGetShaderInfoLog(vertexShader, size, &logLength, log);
            free(log);
        }
        glDeleteShader(vertexShader);
        return false;
    }
    u32 fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    ShaderSource(fragmentShader, fragmentSource, es3);
    glCompileShader(fragmentShader);
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &status);
    if (status == 0) {
        glGetShaderiv(fragmentShader, GL_INFO_LOG_LENGTH, &logLength);
        int size = logLength;
        if (size > 0) {
            char* log = (char*)malloc(size);
            glGetShaderInfoLog(fragmentShader, size, &logLength, log);
            free(log);
        }
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return false;
    }
    id = glCreateProgram();
    glAttachShader(id, vertexShader);
    glAttachShader(id, fragmentShader);
    glLinkProgram(id);
    glGetProgramiv(id, GL_LINK_STATUS, &status);
    if (status == 0) {
        glGetProgramiv(id, GL_INFO_LOG_LENGTH, &logLength);
        int size = logLength;
        if (size > 0) {
            char* log = (char*)malloc(size);
            glGetProgramInfoLog(id, size, &logLength, log);
            free(log);
        }
        glDeleteProgram(id);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        id = 0;
        return false;
    }
    glUseProgram(id);
    glGetProgramiv(id, GL_ACTIVE_UNIFORMS, &uniformCount);
    int unit = 0;
    for (int i = 0; i < uniformCount; i++) {
        char name[256];
        int nameLength;
        int size;
        GLenum type;
        glGetActiveUniform(id, i, sizeof(name), &nameLength, &size, &type, name);
        glGetError();
        if (type == GL_SAMPLER_2D || type == GL_SAMPLER_CUBE || type == GL_SAMPLER_2D_SHADOW) {
            samplerLocations[unit] = glGetUniformLocation(id, name);
            glUniform1i(samplerLocations[unit], unit);
            if (glGetError()) {
                char message[256];
                sprintf(message, "Uniform: %s (#%d) assigning to sampler %d\n", name, i, unit);
            }
            unit++;
        }
    }
    textureUnitCount = unit;
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return true;
}

int Program::GetUniformIndex(const char* name) { return glGetUniformLocation(id, name); }

Program::~Program() {
    if (id)
        glDeleteProgram(id);
}

int Program::GetAttributeIndex(const char* name) { return glGetAttribLocation(id, name); }

/** Which texture unit a texture input reads from, or -1. */
int Program::GetSamplerTexUnit(const char* name) {
    int location = glGetUniformLocation(id, name);
    if (location != -1) {
        for (int i = 0; i < textureUnitCount; i++) {
            if (samplerLocations[i] == location)
                return i;
        }
    }
    return -1;
}

void Program::SetConstant(u32 location, int componentCount, const float* values) {
    switch (componentCount) {
    case 1: glUniform1fv(location, 1, values); break;
    case 2: glUniform2fv(location, 1, values); break;
    case 3: glUniform3fv(location, 1, values); break;
    case 4: glUniform4fv(location, 1, values); break;
    }
}

void Program::SetConstant(u32 location, float value) { glUniform1f(location, value); }
void Program::SetConstant(u32 location, const FVec1& value) { glUniform1f(location, value.x); }

void Program::SetConstant(u32 location, const FVec2& value) {
    glGetError();
    glUniform2fv(location, 1, &value.x);
}

void Program::SetConstant(u32 location, const FVec3& value) { glUniform3f(location, value.x, value.y, value.z); }

void Program::SetConstant(u32 location, const FVec4& value) {
    glUniform4f(location, value.x, value.y, value.z, value.w);
}

void Program::SetConstant(u32 location, const Matrix44& value) {
    glUniformMatrix4fv(location, 1, GL_FALSE, &value.m[0][0]);
}

/** The lowest byte is the first component (red). */
void Program::SetConstant(u32 location, u32 colour) {
    glUniform4f(location, (colour & 0xff) / 255.0f, ((colour >> 8) & 0xff) / 255.0f, ((colour >> 16) & 0xff) / 255.0f,
                (colour >> 24) / 255.0f);
}

void Program::SetConstant(u32 location, const UBNVec4& value) {
    glUniform4f(location, (u32)value.x / 255.0f, (u32)value.y / 255.0f, (u32)value.z / 255.0f, (u32)value.w / 255.0f);
}

void Program::Enable() {
    if (g_pCurrentProgram != this) {
        glUseProgram(id);
        g_pCurrentProgram = this;
    }
}
