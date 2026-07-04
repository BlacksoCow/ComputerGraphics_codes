#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>

#define TO_RADIAN 0.01745329252f
#define TO_DEGREE 57.295779513f
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))

#define LOC_VERTEX 0
#define LOC_NORMAL 1
#define LOC_TEXCOORD 2

extern GLuint h_ShaderProgram_PS;
extern GLint loc_ModelViewProjectionMatrix_PS, loc_ModelViewMatrix_PS, loc_ModelViewMatrixInvTrans_PS;
extern GLint loc_Material_Ka, loc_Material_Kd, loc_Material_Ks, loc_Material_Shininess;
extern GLint loc_flag_texture_mapping, loc_base_texture;

extern glm::mat4 ModelViewMatrix, ViewMatrix;
extern glm::mat4 ProjectionMatrix;
extern glm::mat4 ModelViewProjectionMatrix;
extern glm::mat3 ModelViewMatrixInvTrans;
extern int g_texture_enabled;

int read_geometry_vnt(GLfloat** object, int bytes_per_primitive, const char* filename);
void My_glTexImage2D_from_file(const char* filename);
void prepare_my_objects(void);
void draw_static_objects(void);