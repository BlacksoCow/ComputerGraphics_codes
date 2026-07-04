#pragma once

#include <GL/glew.h>
#include <glm/glm.hpp>
#include "Camera.h"

#define TO_RADIAN 0.01745329252f
#define TO_DEGREE 57.295779513f
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))

#define LOC_VERTEX 0
#define LOC_NORMAL 1
#define LOC_TEXCOORD 2

extern Camera camera_info[NUM_CAMERAS];
extern Camera current_camera;
extern CAMERA_INDEX current_camera_index;

extern GLuint h_ShaderProgram_simple;
extern GLint loc_ModelViewProjectionMatrix, loc_primitive_color;

extern glm::mat4 ModelViewMatrix, ViewMatrix;
extern glm::mat4 ProjectionMatrix, ViewProjectionMatrix;
extern glm::mat4 ModelViewProjectionMatrix;
extern void set_current_camera(CAMERA_INDEX camera_index);

typedef struct _PathTransform {
	glm::vec3 pos;
	float yaw_angle;
	float pitch_angle;
	bool is_moving = false;
} PathTransform;

int read_geometry_vnt(GLfloat** object, int bytes_per_primitive, const char* filename);
void prepare_my_objects_20221629(void);
void draw_my_objects_20221629(void);