//
//  DrawScene.cpp
//
//  Written for CSE4170
//  Department of Computer Science and Engineering
//  Copyright © 2023 Sogang University. All rights reserved.
//
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <algorithm>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include "LoadScene.h"

// Begin of shader setup
#include "Shaders/LoadShaders.h"
#include "ShadingInfo.h"

// Include custom objects
#include "Objects.h"
#include "StaticObjects.h"
#include "DynamicObjects.h"

extern SCENE scene;

// For simple shaders
GLuint h_ShaderProgram_simple; // Handle to shader program
GLuint h_ShaderProgram_background, h_ShaderProgram_equiToCube;
GLint loc_ModelViewProjectionMatrix, loc_primitive_color; // Indices of uniform variables

// For PBR
GLuint h_ShaderProgram_TXPBR;
#define NUMBER_OF_LIGHT_SUPPORTED 1
GLint loc_global_ambient_color;
GLint loc_lightCount;
loc_light_Parameters loc_light[NUMBER_OF_LIGHT_SUPPORTED];
loc_Material_Parameters loc_material;
GLint loc_ModelViewProjectionMatrix_TXPBR, loc_ModelViewMatrix_TXPBR, loc_ModelViewMatrixInvTrans_TXPBR;
GLint loc_cameraPos;

#define TEXTURE_INDEX_DIFFUSE	(0)
#define TEXTURE_INDEX_NORMAL	(1)
#define TEXTURE_INDEX_SPECULAR	(2)
#define TEXTURE_INDEX_EMISSIVE	(3)
#define TEXTURE_INDEX_SKYMAP	(4)

// For skybox shaders
GLuint h_ShaderProgram_skybox;
GLint loc_cubemap_skybox;
GLint loc_ModelViewProjectionMatrix_SKY;

#include <glm/gtc/matrix_transform.hpp> // For translate, rotate, scale, lookAt, perspective, etc.
glm::mat4 ViewProjectionMatrix, ViewMatrix, ProjectionMatrix;
glm::mat4 ModelViewProjectionMatrix; // This one is sent to vertex shader when ready.
glm::mat4 ModelViewMatrix;
glm::mat3 ModelViewMatrixInvTrans;

#define TO_RADIAN 0.01745329252f
#define TO_DEGREE 57.295779513f

/*********************************  START: Camera *********************************/
#include "Camera.h"

Camera camera_info[NUM_CAMERAS];
Camera current_camera;
CAMERA_INDEX current_camera_index;
Camera camera_backup[NUM_CAMERAS];

void set_ViewMatrix_from_camera_frame(CAMERA_INDEX camera_index) {
	Camera* pCamera = &camera_info[camera_index];
	ViewMatrix = glm::mat4(
		pCamera->uaxis[0], pCamera->vaxis[0], pCamera->naxis[0], 0.0f,
		pCamera->uaxis[1], pCamera->vaxis[1], pCamera->naxis[1], 0.0f,
		pCamera->uaxis[2], pCamera->vaxis[2], pCamera->naxis[2], 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	);
	ViewMatrix = glm::translate(ViewMatrix, glm::vec3(-pCamera->pos[0], -pCamera->pos[1], -pCamera->pos[2]));
}

void set_current_camera(CAMERA_INDEX camera_index) {
	Camera* pCamera = &camera_info[camera_index];
	
	current_camera_index = camera_index;
	memcpy(&current_camera, pCamera, sizeof(Camera));

	set_ViewMatrix_from_camera_frame(camera_index);
	ProjectionMatrix = glm::perspective(current_camera.fovy, current_camera.aspect_ratio, current_camera.near_c, current_camera.far_c);
	ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
}

void initialize_camera(void) {
	Camera* pCamera;

	/* Camera_y : Static top view */
	pCamera = &camera_info[Camera_y];
	pCamera->pos[0] = -326.858063f; pCamera->pos[1] = -5490.165527f; pCamera->pos[2] = 10200.0f;
	pCamera->uaxis[0] = 0.933247f; pCamera->uaxis[1] = -0.357899f; pCamera->uaxis[2] = -0.030970f;
	pCamera->vaxis[0] = 0.308307f; pCamera->vaxis[1] = 0.753710f; pCamera->vaxis[2] = 0.580404f;
	pCamera->naxis[0] = -0.184385f; pCamera->naxis[1] = -0.551211f; pCamera->naxis[2] = 0.813737f;
	pCamera->camera_type = STATIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_u : Static square view */
	pCamera = &camera_info[Camera_u];
	pCamera->pos[0] = 4820.665527f; pCamera->pos[1] = -5019.131836; pCamera->pos[2] = 2769.759277f;
	pCamera->uaxis[0] = 0.969936f; pCamera->uaxis[1] = 0.242732f; pCamera->uaxis[2] = 0.017453f;
	pCamera->vaxis[0] = -0.176495f; pCamera->vaxis[1] = 0.652256f; pCamera->vaxis[2] = 0.737165f;
	pCamera->naxis[0] = 0.167550f; pCamera->naxis[1] = -0.718084f; pCamera->naxis[2] = 0.675487f;
	pCamera->camera_type = STATIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_i : Static tunnel view */
	pCamera = &camera_info[Camera_i];
	pCamera->pos[0] = 1872.835083f; pCamera->pos[1] = -1741.073730f; pCamera->pos[2] = 595.349670f;
	pCamera->uaxis[0] = 0.637506f; pCamera->uaxis[1] = 0.766761f; pCamera->uaxis[2] = -0.075256f;
	pCamera->vaxis[0] = -0.171742f; pCamera->vaxis[1] = 0.236650f; pCamera->vaxis[2] = 0.956296f;
	pCamera->naxis[0] = 0.751059f; pCamera->naxis[1] = -0.596722f; pCamera->naxis[2] = 0.282547f;
	pCamera->camera_type = STATIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_o : Static street view */
	pCamera = &camera_info[Camera_o];
	pCamera->pos[0] = -1681.214722f; pCamera->pos[1] = 1365.895874f; pCamera->pos[2] = 2152.636719f;
	pCamera->uaxis[0] = -0.754861f; pCamera->uaxis[1] = -0.654742f; pCamera->uaxis[2] = 0.038704f;
	pCamera->vaxis[0] = 0.343043f; pCamera->vaxis[1] = -0.343828f; pCamera->vaxis[2] = 0.874130f;
	pCamera->naxis[0] = -0.559018f; pCamera->naxis[1] = 0.673131f; pCamera->naxis[2] = 0.484142f;
	pCamera->camera_type = STATIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_p : Static alley view */
	pCamera = &camera_info[Camera_p];
	pCamera->pos[0] = 1865.448730f; pCamera->pos[1] = 4184.497559f; pCamera->pos[2] = 2065.207275f;
	pCamera->uaxis[0] = -0.753572f; pCamera->uaxis[1] = 0.657272f; pCamera->uaxis[2] = 0.011071f;
	pCamera->vaxis[0] = -0.397242f; pCamera->vaxis[1] = -0.468748f; pCamera->vaxis[2] = 0.788971f;
	pCamera->naxis[0] = 0.523749f; pCamera->naxis[1] = 0.590159f; pCamera->naxis[2] = 0.614329f;
	pCamera->camera_type = STATIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_t : Fixed first person tiger view */
	pCamera = &camera_info[Camera_t];
	pCamera->pos[0] = 5782.671387f; pCamera->pos[1] = -1852.906738f; pCamera->pos[2] = 0.0f;
	pCamera->uaxis[0] = 1.0f; pCamera->uaxis[1] = 0.0f; pCamera->uaxis[2] = 0.0f;
	pCamera->vaxis[0] = 0.0f; pCamera->vaxis[1] = 1.0f; pCamera->vaxis[2] = 0.0f;
	pCamera->naxis[0] = 0.0f; pCamera->naxis[1] = 0.0f; pCamera->naxis[2] = 1.0f;
	pCamera->camera_type = FIXED_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_g: Fixed third person tiger view */
	pCamera = &camera_info[Camera_g];
	pCamera->pos[0] = 0.0f; pCamera->pos[1] = 0.0f; pCamera->pos[2] = 0.0f;
	pCamera->uaxis[0] = 1.0f; pCamera->uaxis[1] = 0.0f; pCamera->uaxis[2] = 0.0f;
	pCamera->vaxis[0] = 0.0f; pCamera->vaxis[1] = 1.0f; pCamera->vaxis[2] = 0.0f;
	pCamera->naxis[0] = 0.0f; pCamera->naxis[1] = 0.0f; pCamera->naxis[2] = 1.0f;
	pCamera->camera_type = FIXED_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_m: View third person ironman view */
	pCamera = &camera_info[Camera_m];
	pCamera->pos[0] = 0.0f; pCamera->pos[1] = 0.0f; pCamera->pos[2] = 0.0f;
	pCamera->uaxis[0] = 1.0f; pCamera->uaxis[1] = 0.0f; pCamera->uaxis[2] = 0.0f;
	pCamera->vaxis[0] = 0.0f; pCamera->vaxis[1] = 1.0f; pCamera->vaxis[2] = 0.0f;
	pCamera->naxis[0] = 0.0f; pCamera->naxis[1] = 0.0f; pCamera->naxis[2] = 1.0f;
	pCamera->camera_type = VIEW_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_n: View third person nathan view */
	pCamera = &camera_info[Camera_n];
	pCamera->pos[0] = 0.0f; pCamera->pos[1] = 0.0f; pCamera->pos[2] = 0.0f;
	pCamera->uaxis[0] = 1.0f; pCamera->uaxis[1] = 0.0f; pCamera->uaxis[2] = 0.0f;
	pCamera->vaxis[0] = 0.0f; pCamera->vaxis[1] = 1.0f; pCamera->vaxis[2] = 0.0f;
	pCamera->naxis[0] = 0.0f; pCamera->naxis[1] = 0.0f; pCamera->naxis[2] = 1.0f;
	pCamera->camera_type = VIEW_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Camera_a : Dynamic free view */
	pCamera = &camera_info[Camera_a];
	pCamera->pos[0] = -1970.950439f; pCamera->pos[1] = -222.962494f; pCamera->pos[2] = 4009.717773f;
	pCamera->uaxis[0] = 0.279787f; pCamera->uaxis[1] = -0.959903f; pCamera->uaxis[2] = 0.017452f;
	pCamera->vaxis[0] = 0.770841f; pCamera->vaxis[1] = 0.235442f; pCamera->vaxis[2] = 0.591922f;
	pCamera->naxis[0] = -0.572300f; pCamera->naxis[1] = -0.152159f; pCamera->naxis[2] = 0.805804f;
	pCamera->camera_type = DYNAMIC_CAMERA;
	pCamera->fovy = TO_RADIAN * scene.camera.fovy, pCamera->aspect_ratio = scene.camera.aspect, pCamera->near_c = 0.1f; pCamera->far_c = 50000.0f;
	pCamera->original_v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	pCamera->original_n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
	pCamera->disabled = false;

	/* Backup and start from Camera_u */
	memcpy(camera_backup, camera_info, sizeof(camera_info));
	set_current_camera(Camera_u);
}

void print_camera_info(void) {
	fprintf(stdout, " * Camera position: (%f, %f, %f)\n", current_camera.pos[0], current_camera.pos[1], current_camera.pos[2]);
	fprintf(stdout, " * Camera orientation (u, v, n): (%f, %f, %f), (%f, %f, %f), (%f, %f, %f)\n",
		current_camera.uaxis[0], current_camera.uaxis[1], current_camera.uaxis[2],
		current_camera.vaxis[0], current_camera.vaxis[1], current_camera.vaxis[2],
		current_camera.naxis[0], current_camera.naxis[1], current_camera.naxis[2]);
	fprintf(stdout, " * Camera fovy: %f\n", current_camera.fovy);
}
/*********************************  END: Camera *********************************/

/******************************  START: Shader setup ****************************/
// Begin of Callback function definitions
void prepare_shader_program(void) {
	char string[256];

	ShaderInfo shader_info[3] = {
		{ GL_VERTEX_SHADER, "Shaders/simple.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/simple.frag" },
		{ GL_NONE, NULL }
	};

	h_ShaderProgram_simple = LoadShaders(shader_info);
	glUseProgram(h_ShaderProgram_simple);

	loc_ModelViewProjectionMatrix = glGetUniformLocation(h_ShaderProgram_simple, "u_ModelViewProjectionMatrix");
	loc_primitive_color = glGetUniformLocation(h_ShaderProgram_simple, "u_primitive_color");

	ShaderInfo shader_info_TXPBR[3] = {
		{ GL_VERTEX_SHADER, "Shaders/Background/PBR_Tx.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/Background/PBR_Tx.frag" },
		{ GL_NONE, NULL }
	};

	h_ShaderProgram_TXPBR = LoadShaders(shader_info_TXPBR);
	glUseProgram(h_ShaderProgram_TXPBR);

	loc_ModelViewProjectionMatrix_TXPBR = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_ModelViewProjectionMatrix");
	loc_ModelViewMatrix_TXPBR = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_ModelViewMatrix");
	loc_ModelViewMatrixInvTrans_TXPBR = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_ModelViewMatrixInvTrans");

	loc_lightCount = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_light_count");

	for (int i = 0; i < NUMBER_OF_LIGHT_SUPPORTED; i++) {
		sprintf(string, "u_light[%d].position", i);
		loc_light[i].position = glGetUniformLocation(h_ShaderProgram_TXPBR, string);
		sprintf(string, "u_light[%d].color", i);
		loc_light[i].color = glGetUniformLocation(h_ShaderProgram_TXPBR, string);
	}

	loc_cameraPos = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_camPos");

	// Textures
	loc_material.diffuseTex = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_albedoMap");
	loc_material.normalTex = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_normalMap");
	loc_material.specularTex = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_metallicRoughnessMap");
	loc_material.emissiveTex = glGetUniformLocation(h_ShaderProgram_TXPBR, "u_emissiveMap");

	ShaderInfo shader_info_skybox[3] = {
		{ GL_VERTEX_SHADER, "Shaders/Background/skybox.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/Background/skybox.frag" },
		{ GL_NONE, NULL }
	};

	h_ShaderProgram_skybox = LoadShaders(shader_info_skybox);
	loc_cubemap_skybox = glGetUniformLocation(h_ShaderProgram_skybox, "u_skymap");
	loc_ModelViewProjectionMatrix_SKY = glGetUniformLocation(h_ShaderProgram_skybox, "u_ModelViewProjectionMatrix");
}
/*******************************  END: Shader setup ******************************/

/*****************************  START: Geometry setup ****************************/
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))
#define INDEX_VERTEX_POSITION	0
#define INDEX_NORMAL			1
#define INDEX_TEX_COORD			2

bool b_draw_grid = false;

// Axes
GLuint axes_VBO, axes_VAO;
GLfloat axes_vertices[6][3] = {
	{ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }
};
GLfloat axes_color[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

void prepare_axes(void) {
	// Initialize vertex buffer object.
	glGenBuffers(1, &axes_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, axes_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(axes_vertices), &axes_vertices[0][0], GL_STATIC_DRAW);

	// Initialize vertex array object.
	glGenVertexArrays(1, &axes_VAO);
	glBindVertexArray(axes_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, axes_VBO);
	glVertexAttribPointer(INDEX_VERTEX_POSITION, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(INDEX_VERTEX_POSITION);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	fprintf(stdout, " * Loaded axes into graphics memory.\n");
}

void draw_axes(void) {
	if (!b_draw_grid) return;

	glUseProgram(h_ShaderProgram_simple);
	ModelViewMatrix = glm::scale(ViewMatrix, glm::vec3(8000.0f, 8000.0f, 8000.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glLineWidth(2.0f);
	glBindVertexArray(axes_VAO);
	glUniform3fv(loc_primitive_color, 1, axes_color[0]);
	glDrawArrays(GL_LINES, 0, 2);
	glUniform3fv(loc_primitive_color, 1, axes_color[1]);
	glDrawArrays(GL_LINES, 2, 2);
	glUniform3fv(loc_primitive_color, 1, axes_color[2]);
	glDrawArrays(GL_LINES, 4, 2);
	glBindVertexArray(0);
	glLineWidth(1.0f);
	glUseProgram(0);
}

// Grid
#define GRID_LENGTH			(100)
#define NUM_GRID_VETICES	((2 * GRID_LENGTH + 1) * 4)
GLuint grid_VBO, grid_VAO;
GLfloat grid_vertices[NUM_GRID_VETICES][3];
GLfloat grid_color[3] = { 0.5f, 0.5f, 0.5f };

void prepare_grid(void) {

	// Set grid vertices
	int vertex_idx = 0;
	for (int x_idx = -GRID_LENGTH; x_idx <= GRID_LENGTH; x_idx++)
	{
		grid_vertices[vertex_idx][0] = x_idx;
		grid_vertices[vertex_idx][1] = -GRID_LENGTH;
		grid_vertices[vertex_idx][2] = 0.0f;
		vertex_idx++;

		grid_vertices[vertex_idx][0] = x_idx;
		grid_vertices[vertex_idx][1] = GRID_LENGTH;
		grid_vertices[vertex_idx][2] = 0.0f;
		vertex_idx++;
	}

	for (int y_idx = -GRID_LENGTH; y_idx <= GRID_LENGTH; y_idx++)
	{
		grid_vertices[vertex_idx][0] = -GRID_LENGTH;
		grid_vertices[vertex_idx][1] = y_idx;
		grid_vertices[vertex_idx][2] = 0.0f;
		vertex_idx++;

		grid_vertices[vertex_idx][0] = GRID_LENGTH;
		grid_vertices[vertex_idx][1] = y_idx;
		grid_vertices[vertex_idx][2] = 0.0f;
		vertex_idx++;
	}

	// Initialize vertex buffer object.
	glGenBuffers(1, &grid_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, grid_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(grid_vertices), &grid_vertices[0][0], GL_STATIC_DRAW);

	// Initialize vertex array object.
	glGenVertexArrays(1, &grid_VAO);
	glBindVertexArray(grid_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, grid_VAO);
	glVertexAttribPointer(INDEX_VERTEX_POSITION, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(INDEX_VERTEX_POSITION);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	fprintf(stdout, " * Loaded grid into graphics memory.\n");
}

void draw_grid(void) {
	if (!b_draw_grid) return;

	glUseProgram(h_ShaderProgram_simple);
	ModelViewMatrix = glm::scale(ViewMatrix, glm::vec3(100.0f, 100.0f, 100.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glLineWidth(1.0f);
	glBindVertexArray(grid_VAO);
	glUniform3fv(loc_primitive_color, 1, grid_color);
	glDrawArrays(GL_LINES, 0, NUM_GRID_VETICES);
	glBindVertexArray(0);
	glLineWidth(1.0f);
	glUseProgram(0);
}

// Bistro_exterior
GLuint* bistro_exterior_VBO;
GLuint* bistro_exterior_VAO;
int* bistro_exterior_n_triangles;
int* bistro_exterior_vertex_offset;
GLfloat** bistro_exterior_vertices;
GLuint* bistro_exterior_texture_names;

int flag_fog;
bool* flag_texture_mapping;

void initialize_lights(void) { // Follow OpenGL conventions for initialization
	glUseProgram(h_ShaderProgram_TXPBR);

	glUniform1f(loc_lightCount, scene.n_lights);

	for (int i = 0; i < scene.n_lights; i++) {
		glUniform4f(loc_light[i].position,
			scene.light_list[i].pos[0],
			scene.light_list[i].pos[1],
			scene.light_list[i].pos[2],
			0.0f);

		glUniform3f(loc_light[i].color,
			scene.light_list[i].color[0],
			scene.light_list[i].color[1],
			scene.light_list[i].color[2]);
	}

	glUseProgram(0);
}

bool readTexImage2D_from_file(char* filename) {
	FREE_IMAGE_FORMAT tx_file_format;
	int tx_bits_per_pixel;
	FIBITMAP* tx_pixmap, * tx_pixmap_32;

	int width, height;
	GLvoid* data;

	tx_file_format = FreeImage_GetFileType(filename, 0);
	// Assume everything is fine with reading texture from file: no error checking
	tx_pixmap = FreeImage_Load(tx_file_format, filename);
	if (tx_pixmap == NULL)
		return false;
	tx_bits_per_pixel = FreeImage_GetBPP(tx_pixmap);

	// fprintf(stdout, " * A %d-bit texture was read from %s.\n", tx_bits_per_pixel, filename);
	GLenum format, internalFormat;
	if (tx_bits_per_pixel == 32) {
		format = GL_BGRA;
		internalFormat = GL_RGBA;
	}
	else if (tx_bits_per_pixel == 24) {
		format = GL_BGR;
		internalFormat = GL_RGB;
	}
	else {
		fprintf(stdout, " * Converting texture from %d bits to 32 bits...\n", tx_bits_per_pixel);
		tx_pixmap = FreeImage_ConvertTo32Bits(tx_pixmap);
		format = GL_BGRA;
		internalFormat = GL_RGBA;
	}

	width = FreeImage_GetWidth(tx_pixmap);
	height = FreeImage_GetHeight(tx_pixmap);
	data = FreeImage_GetBits(tx_pixmap);

	glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	// fprintf(stdout, " * Loaded %dx%d RGBA texture into graphics memory.\n\n", width, height);

	FreeImage_Unload(tx_pixmap);

	return true;
}

void prepare_bistro_exterior(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	// VBO, VAO malloc
	bistro_exterior_VBO = (GLuint*)malloc(sizeof(GLuint) * scene.n_materials);
	bistro_exterior_VAO = (GLuint*)malloc(sizeof(GLuint) * scene.n_materials);

	bistro_exterior_n_triangles = (int*)malloc(sizeof(int) * scene.n_materials);
	bistro_exterior_vertex_offset = (int*)malloc(sizeof(int) * scene.n_materials);

	flag_texture_mapping = (bool*)malloc(sizeof(bool) * scene.n_textures);

	// Vertices
	bistro_exterior_vertices = (GLfloat**)malloc(sizeof(GLfloat*) * scene.n_materials);

	for (int materialIdx = 0; materialIdx < scene.n_materials; materialIdx++) {
		MATERIAL* pMaterial = &(scene.material_list[materialIdx]);
		GEOMETRY_TRIANGULAR_MESH* tm = &(pMaterial->geometry.tm);

		// Vertex
		bistro_exterior_vertices[materialIdx] = (GLfloat*)malloc(sizeof(GLfloat) * 8 * tm->n_triangle * 3);

		int vertexIdx = 0;
		for (int triIdx = 0; triIdx < tm->n_triangle; triIdx++) {
			TRIANGLE tri = tm->triangle_list[triIdx];
			for (int triVertex = 0; triVertex < 3; triVertex++) {
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.position[triVertex].x;
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.position[triVertex].y;
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.position[triVertex].z;

				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.normal_vetcor[triVertex].x;
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.normal_vetcor[triVertex].y;
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.normal_vetcor[triVertex].z;

				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.texture_list[triVertex][0].u;
				bistro_exterior_vertices[materialIdx][vertexIdx++] = tri.texture_list[triVertex][0].v;
			}
		}

		// Number of triangles
		bistro_exterior_n_triangles[materialIdx] = tm->n_triangle;

		if (materialIdx == 0)
			bistro_exterior_vertex_offset[materialIdx] = 0;
		else
			bistro_exterior_vertex_offset[materialIdx] = bistro_exterior_vertex_offset[materialIdx - 1] + 3 * bistro_exterior_n_triangles[materialIdx - 1];

		glGenBuffers(1, &bistro_exterior_VBO[materialIdx]);

		glBindBuffer(GL_ARRAY_BUFFER, bistro_exterior_VBO[materialIdx]);
		glBufferData(GL_ARRAY_BUFFER, bistro_exterior_n_triangles[materialIdx] * 3 * n_bytes_per_vertex,
			bistro_exterior_vertices[materialIdx], GL_STATIC_DRAW);

		// As the geometry data exists now in graphics memory
		free(bistro_exterior_vertices[materialIdx]);

		// Initialize vertex array object
		glGenVertexArrays(1, &bistro_exterior_VAO[materialIdx]);
		glBindVertexArray(bistro_exterior_VAO[materialIdx]);

		glBindBuffer(GL_ARRAY_BUFFER, bistro_exterior_VBO[materialIdx]);
		glVertexAttribPointer(INDEX_VERTEX_POSITION, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(0));
		glEnableVertexAttribArray(INDEX_VERTEX_POSITION);
		glVertexAttribPointer(INDEX_NORMAL, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(3 * sizeof(float)));
		glEnableVertexAttribArray(INDEX_NORMAL);
		glVertexAttribPointer(INDEX_TEX_COORD, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(6 * sizeof(float)));
		glEnableVertexAttribArray(INDEX_TEX_COORD);

		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindVertexArray(0);

		if ((materialIdx > 0) && (materialIdx % 100 == 0))
			fprintf(stdout, " * Loaded %d bistro exterior materials into graphics memory.\n", materialIdx / 100 * 100);
	}
	fprintf(stdout, " * Loaded %d bistro exterior materials into graphics memory.\n", scene.n_materials);

	// Textures
	bistro_exterior_texture_names = (GLuint*)malloc(sizeof(GLuint) * scene.n_textures);
	glGenTextures(scene.n_textures, bistro_exterior_texture_names);

	for (int texId = 0; texId < scene.n_textures; texId++) {
		glBindTexture(GL_TEXTURE_2D, bistro_exterior_texture_names[texId]);

		bool bReturn = readTexImage2D_from_file(scene.texture_file_name[texId]);

		if (bReturn) {
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
			glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
			// GlGenerateMipmap(GL_TEXTURE_2D);
			flag_texture_mapping[texId] = true;
		}
		else {
			flag_texture_mapping[texId] = false;
		}

		glBindTexture(GL_TEXTURE_2D, 0);
	}
	fprintf(stdout, " * Loaded bistro exterior textures into graphics memory.\n");

	free(bistro_exterior_vertices);
}

void bindTexture(GLuint tex, int glTextureId, int texId) {
	if (INVALID_TEX_ID != texId) {
		glActiveTexture(GL_TEXTURE0 + glTextureId);
		glBindTexture(GL_TEXTURE_2D, bistro_exterior_texture_names[texId]);
		glUniform1i(tex, glTextureId);
	}
}

void draw_bistro_exterior(void) {
	glUseProgram(h_ShaderProgram_TXPBR);
	ModelViewMatrix = ViewMatrix;
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::transpose(glm::inverse(glm::mat3(ModelViewMatrix)));

	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_TXPBR, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_TXPBR, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_TXPBR, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);

	glUniform4fv(loc_cameraPos, 1, current_camera.pos);

	for (int materialIdx = 0; materialIdx < scene.n_materials; materialIdx++) {
		int diffuseTexId = scene.material_list[materialIdx].diffuseTexId;
		int normalMapTexId = scene.material_list[materialIdx].normalMapTexId;
		int specularTexId = scene.material_list[materialIdx].specularTexId;
		int emissiveTexId = scene.material_list[materialIdx].emissiveTexId;

		bindTexture(loc_material.diffuseTex, TEXTURE_INDEX_DIFFUSE, diffuseTexId);
		bindTexture(loc_material.normalTex, TEXTURE_INDEX_NORMAL, normalMapTexId);
		bindTexture(loc_material.specularTex, TEXTURE_INDEX_SPECULAR, specularTexId);
		bindTexture(loc_material.emissiveTex, TEXTURE_INDEX_EMISSIVE, emissiveTexId);
		glEnable(GL_TEXTURE_2D);

		glBindVertexArray(bistro_exterior_VAO[materialIdx]);
		glDrawArrays(GL_TRIANGLES, 0, 3 * bistro_exterior_n_triangles[materialIdx]);

		glBindVertexArray(0);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	glUseProgram(0);
}

// Skybox
GLuint skybox_VBO, skybox_VAO;
GLuint skybox_texture_name;

GLfloat cube_vertices[72][3] = {
	// Vertices enumerated clockwise
	// 6 * 2 * 3 * 2 (POS & NORM)

	// Position
	-1.0f,  1.0f, -1.0f,    1.0f,  1.0f, -1.0f,    1.0f,  1.0f,  1.0f, // Right
	 1.0f,  1.0f,  1.0f,   -1.0f,  1.0f,  1.0f,   -1.0f,  1.0f, -1.0f,

	-1.0f, -1.0f, -1.0f,   -1.0f, -1.0f,  1.0f,    1.0f, -1.0f, -1.0f, // Left
	 1.0f, -1.0f, -1.0f,   -1.0f, -1.0f,  1.0f,    1.0f, -1.0f,  1.0f,

	-1.0f, -1.0f,  1.0f,   -1.0f,  1.0f,  1.0f,    1.0f,  1.0f,  1.0f, // Top
	 1.0f,  1.0f,  1.0f,    1.0f, -1.0f,  1.0f,   -1.0f, -1.0f,  1.0f,

	-1.0f,  1.0f, -1.0f,   -1.0f, -1.0f, -1.0f,    1.0f, -1.0f, -1.0f, // Bottom
	 1.0f, -1.0f, -1.0f,    1.0f,  1.0f, -1.0f,   -1.0f,  1.0f, -1.0f,

	-1.0f, -1.0f,  1.0f,   -1.0f, -1.0f, -1.0f,   -1.0f,  1.0f, -1.0f, // Back
	-1.0f,  1.0f, -1.0f,   -1.0f,  1.0f,  1.0f,   -1.0f, -1.0f,  1.0f,

	 1.0f, -1.0f, -1.0f,    1.0f, -1.0f,  1.0f,    1.0f,  1.0f,  1.0f, // Front
	 1.0f,  1.0f,  1.0f,    1.0f,  1.0f, -1.0f,    1.0f, -1.0f, -1.0f,

	 // Normal
	 0.0f, 0.0f, -1.0f,      0.0f, 0.0f, -1.0f,     0.0f, 0.0f, -1.0f,
	 0.0f, 0.0f, -1.0f,      0.0f, 0.0f, -1.0f,     0.0f, 0.0f, -1.0f,

	-1.0f, 0.0f,  0.0f,     -1.0f, 0.0f,  0.0f,    -1.0f, 0.0f,  0.0f,
	-1.0f, 0.0f,  0.0f,     -1.0f, 0.0f,  0.0f,    -1.0f, 0.0f,  0.0f,

	 1.0f, 0.0f,  0.0f,      1.0f, 0.0f,  0.0f,     1.0f, 0.0f,  0.0f,
	 1.0f, 0.0f,  0.0f,      1.0f, 0.0f,  0.0f,     1.0f, 0.0f,  0.0f,

	 0.0f, 0.0f, 1.0f,      0.0f, 0.0f, 1.0f,     0.0f, 0.0f, 1.0f,
	 0.0f, 0.0f, 1.0f,      0.0f, 0.0f, 1.0f,     0.0f, 0.0f, 1.0f,

	 0.0f, 1.0f, 0.0f,      0.0f, 1.0f, 0.0f,     0.0f, 1.0f, 0.0f,
	 0.0f, 1.0f, 0.0f,      0.0f, 1.0f, 0.0f,     0.0f, 1.0f, 0.0f,

	 0.0f, -1.0f, 0.0f,      0.0f, -1.0f, 0.0f,     0.0f, -1.0f, 0.0f,
	 0.0f, -1.0f, 0.0f,      0.0f, -1.0f, 0.0f,     0.0f, -1.0f, 0.0f
};

void readTexImage2DForCubeMap(const char* filename, GLenum texture_target) {
	FREE_IMAGE_FORMAT tx_file_format;
	int tx_bits_per_pixel;
	FIBITMAP* tx_pixmap;

	int width, height;
	GLvoid* data;

	tx_file_format = FreeImage_GetFileType(filename, 0);
	// Assume everything is fine with reading texture from file: no error checking
	tx_pixmap = FreeImage_Load(tx_file_format, filename);
	tx_bits_per_pixel = FreeImage_GetBPP(tx_pixmap);

	// fprintf(stdout, " * A %d-bit texture was read from %s.\n", tx_bits_per_pixel, filename);

	width = FreeImage_GetWidth(tx_pixmap);
	height = FreeImage_GetHeight(tx_pixmap);
	FreeImage_FlipVertical(tx_pixmap);
	data = FreeImage_GetBits(tx_pixmap);

	glTexImage2D(texture_target, 0, GL_RGB, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, data);
	// fprintf(stdout, " * Loaded %dx%d RGBA texture into graphics memory.\n\n", width, height);

	FreeImage_Unload(tx_pixmap);
}

void prepare_skybox(void) {
	glGenVertexArrays(1, &skybox_VAO);
	glGenBuffers(1, &skybox_VBO);

	glBindVertexArray(skybox_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, skybox_VBO);
	glBufferData(GL_ARRAY_BUFFER, 36 * 3 * sizeof(GLfloat), &cube_vertices[0][0], GL_STATIC_DRAW);

	glEnableVertexAttribArray(INDEX_VERTEX_POSITION);
	glVertexAttribPointer(INDEX_VERTEX_POSITION, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), BUFFER_OFFSET(0));

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	glGenTextures(1, &skybox_texture_name);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox_texture_name);

	readTexImage2DForCubeMap("Scene/Cubemap/px.png", GL_TEXTURE_CUBE_MAP_POSITIVE_X);
	readTexImage2DForCubeMap("Scene/Cubemap/nx.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_X);
	readTexImage2DForCubeMap("Scene/Cubemap/py.png", GL_TEXTURE_CUBE_MAP_POSITIVE_Y);
	readTexImage2DForCubeMap("Scene/Cubemap/ny.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_Y);
	readTexImage2DForCubeMap("Scene/Cubemap/pz.png", GL_TEXTURE_CUBE_MAP_POSITIVE_Z);
	readTexImage2DForCubeMap("Scene/Cubemap/nz.png", GL_TEXTURE_CUBE_MAP_NEGATIVE_Z);
	fprintf(stdout, " * Loaded cube map textures into graphics memory.\n\n");

	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

void draw_skybox(void) {
	glUseProgram(h_ShaderProgram_skybox);

	glUniform1i(loc_cubemap_skybox, TEXTURE_INDEX_SKYMAP);

	ModelViewMatrix = ViewMatrix * glm::mat4(1.0f, 0.0f, 0.0f, 0.0f,
											 0.0f, 0.0f, 1.0f, 0.0f,
											 0.0f, 1.0f, 0.0f, 0.0f,
											 0.0f, 0.0f, 0.0f, 1.0f);
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(20000.0f, 20000.0f, 20000.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::transpose(glm::inverse(glm::mat3(ModelViewMatrix)));

	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_SKY, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);

	glBindVertexArray(skybox_VAO);
	glActiveTexture(GL_TEXTURE0 + TEXTURE_INDEX_SKYMAP);
	glBindTexture(GL_TEXTURE_CUBE_MAP, skybox_texture_name);

	glFrontFace(GL_CW);
	glDrawArrays(GL_TRIANGLES, 0, 6 * 2 * 3);
	glBindVertexArray(0);
	glDisable(GL_CULL_FACE);
	glUseProgram(0);
}
/*****************************  END: Geometry setup *****************************/

/*************************  START: Additional functions *************************/
int window_width = 800;
int window_height = 600;

bool cctv_mode = false;
bool camera_cctv_disabled[NUM_CAMERAS] = { false, };

void draw_scene(void) {
	draw_grid();
	draw_axes();
	draw_bistro_exterior();
	draw_skybox();
	draw_my_objects_20221629();
}

void render_scene(void) {
	if (cctv_mode) {
		Camera* pCamera;
		int width = window_width / 2, height = window_height / 2;
		float cctv_aspect_ratio = (float)width / (float)height;

		glEnable(GL_SCISSOR_TEST);

		/* Upper left: Camera_u */
		pCamera = &camera_info[Camera_u];
		glViewport(0, height, width, height);
		glScissor(0, height, width, height);
		if (camera_info[Camera_u].disabled) {
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		}
		else {
			set_ViewMatrix_from_camera_frame(Camera_u);
			ProjectionMatrix = glm::perspective(pCamera->fovy, cctv_aspect_ratio, pCamera->near_c, pCamera->far_c);
			ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
			draw_scene();
		}
		
		/* Upper right: Camera_i */
		pCamera = &camera_info[Camera_i];
		glViewport(width, height, width, height);
		glScissor(width, height, width, height);
		if (camera_info[Camera_i].disabled) {
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		}
		else {
			set_ViewMatrix_from_camera_frame(Camera_i);
			ProjectionMatrix = glm::perspective(pCamera->fovy, cctv_aspect_ratio, pCamera->near_c, pCamera->far_c);
			ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
			draw_scene();
		}

		/* Lower left: Camera_o */
		pCamera = &camera_info[Camera_o];
		glViewport(0, 0, width, height);
		glScissor(0, 0, width, height);
		if (camera_info[Camera_o].disabled) {
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		}
		else {
			set_ViewMatrix_from_camera_frame(Camera_o);
			ProjectionMatrix = glm::perspective(pCamera->fovy, cctv_aspect_ratio, pCamera->near_c, pCamera->far_c);
			ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
			draw_scene();
		}

		/* Lower right: Camera_p */
		pCamera = &camera_info[Camera_p];
		glViewport(width, 0, width, height);
		glScissor(width, 0, width, height);
		if (camera_info[Camera_p].disabled) {
			glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		}
		else {
			set_ViewMatrix_from_camera_frame(Camera_p);
			ProjectionMatrix = glm::perspective(pCamera->fovy, cctv_aspect_ratio, pCamera->near_c, pCamera->far_c);
			ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
			draw_scene();
		}

		glDisable(GL_SCISSOR_TEST);
	}
	else {
		glViewport(0, 0, window_width, window_height);
		draw_scene();
	}
}

bool target_in_view(CAMERA_INDEX camera_index, glm::vec3 target_pos) {
	Camera* pCamera = &camera_info[camera_index];
	glm::vec3 pos = glm::vec3(pCamera->pos[0], pCamera->pos[1], pCamera->pos[2]);
	glm::vec3 vaxis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
	glm::vec3 naxis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);

	/* Calculate ViewMatrix and ProjectionMatrix of camera corresponding to index */
	glm::mat4 view_matrix = glm::lookAt(pos, pos - naxis, vaxis);
	glm::mat4 projection_matrix = glm::perspective(pCamera->fovy, pCamera->aspect_ratio, pCamera->near_c, pCamera->far_c);

	/* Transform target WC to CC */
	glm::vec4 target_CC_pos = projection_matrix * view_matrix * glm::vec4(target_pos, 1.0f);
	if (target_CC_pos.w == 0.0f) return false;

	/* Normalize target CC to NDC */
	float ndc_x = target_CC_pos.x / target_CC_pos.w;
	float ndc_y = target_CC_pos.y / target_CC_pos.w;
	float ndc_z = target_CC_pos.z / target_CC_pos.w;

	return -1.0f <= ndc_x && ndc_x <= 1.0f && -1.0f <= ndc_y && ndc_y <= 1.0f && -1.0f <= ndc_z && ndc_z <= 1.0f;
}

void track_target(CAMERA_INDEX camera_index, glm::vec3 target_pos) {
	Camera* pCamera = &camera_info[camera_index];
	if (!(cctv_mode && pCamera->camera_type == STATIC_CAMERA)) return;

	bool trackable = false;
	glm::vec3 dir;

	if (target_in_view(camera_index, target_pos)) {
		glm::vec3 cam_pos = glm::vec3(pCamera->pos[0], pCamera->pos[1], pCamera->pos[2]);
		dir = glm::normalize(cam_pos - target_pos);

		float yaw_dot = glm::dot(dir, pCamera->original_n_axis);
		float pitch_dot = glm::dot(dir, pCamera->original_v_axis);

		/* Check FOV range */
		trackable = (yaw_dot > 0.01f && std::fabs(pitch_dot) < 0.99f);
	}
	if (trackable) {
		/* Calculate new camera axis */
		glm::vec3 new_n_axis = dir;
		glm::vec3 new_u_axis = glm::normalize(glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), new_n_axis));
		glm::vec3 new_v_axis = glm::normalize(glm::cross(new_n_axis, new_u_axis));

		/* Update camera axis */
		pCamera->uaxis[0] = new_u_axis.x; pCamera->uaxis[1] = new_u_axis.y; pCamera->uaxis[2] = new_u_axis.z;
		pCamera->vaxis[0] = new_v_axis.x; pCamera->vaxis[1] = new_v_axis.y; pCamera->vaxis[2] = new_v_axis.z;
		pCamera->naxis[0] = new_n_axis.x; pCamera->naxis[1] = new_n_axis.y; pCamera->naxis[2] = new_n_axis.z;
	}
	else {
		pCamera->uaxis[0] = camera_backup[camera_index].uaxis[0]; pCamera->uaxis[1] = camera_backup[camera_index].uaxis[1]; pCamera->uaxis[2] = camera_backup[camera_index].uaxis[2];
		pCamera->vaxis[0] = camera_backup[camera_index].vaxis[0]; pCamera->vaxis[1] = camera_backup[camera_index].vaxis[1]; pCamera->vaxis[2] = camera_backup[camera_index].vaxis[2];
		pCamera->naxis[0] = camera_backup[camera_index].naxis[0]; pCamera->naxis[1] = camera_backup[camera_index].naxis[1]; pCamera->naxis[2] = camera_backup[camera_index].naxis[2];
	}
}

PathTransform* get_target_path_transform(void) {
	switch (current_camera_index) {
	case Camera_t:
	case Camera_g: return get_tiger_path_transform();
	case Camera_m: return get_ironman_path_transform();
	case Camera_n: return get_nathan_path_transform();
	default: return NULL;
	}
}

void update_cameras(void) {
	if (!cctv_mode) {
		switch (current_camera_index) {
		case Camera_t:
		case Camera_g: update_tiger_camera();
		case Camera_m: update_ironman_camera();
		case Camera_n: update_nathan_camera();
		}
	}
}
/**************************  END: Additional functions ***************************/

/********************  START: Callback function definitions **********************/
#define MIN_FOVY   (10.0f * TO_RADIAN)
#define MAX_FOVY   (90.0f * TO_RADIAN)
#define DELTA_FOVY (2.0f * TO_RADIAN)

#define INITIAL_MOUSE_X (-1)
#define INITIAL_MOUSE_Y (-1)
#define ROTATE_SPEED (0.05f * TO_RADIAN) // Yaw, Pitch
#define ROLL_SPEED (0.5f * TO_RADIAN) // Roll

#define MOVE_SPEED (100.0f) // Translate

int prev_mouse_x = INITIAL_MOUSE_X;
int prev_mouse_y = INITIAL_MOUSE_Y;

void display(void) {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	update_cameras();

	track_target(Camera_u, get_spider_path_transform()->pos);
	track_target(Camera_i, get_tiger_path_transform()->pos);
	track_target(Camera_o, get_wolf_path_transform()->pos);
	track_target(Camera_p, get_tiger_path_transform()->pos);

	render_scene();

	glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
	/* Camera independent keys */
	switch (key) {
	case 'L': case 'l':
		print_camera_info();
		glutPostRedisplay();
		return; 
	case 'F': case 'f':
		b_draw_grid = !b_draw_grid;
		glutPostRedisplay();
		return;
	case 'R': case 'r':
		toggle_tiger_animation();
		toggle_wolf_animation();
		toggle_spider_animation();
		toggle_nathan_animation();
		glutPostRedisplay();
		return;
	case 'C': case 'c':
		if (!cctv_mode) {
			for (int i = 0; i < NUM_CAMERAS; i++) {
				if (camera_info[i].camera_type == STATIC_CAMERA) {
					camera_backup[i].uaxis[0] = camera_info[i].uaxis[0]; camera_backup[i].uaxis[1] = camera_info[i].uaxis[1]; camera_backup[i].uaxis[2] = camera_info[i].uaxis[2];
					camera_backup[i].vaxis[0] = camera_info[i].vaxis[0]; camera_backup[i].vaxis[1] = camera_info[i].vaxis[1]; camera_backup[i].vaxis[2] = camera_info[i].vaxis[2];
					camera_backup[i].naxis[0] = camera_info[i].naxis[0]; camera_backup[i].naxis[1] = camera_info[i].naxis[1]; camera_backup[i].naxis[2] = camera_info[i].naxis[2];
					camera_info[i].disabled = camera_cctv_disabled[i];
				}
			}
		}
		else {
			for (int i = 0; i < NUM_CAMERAS; i++) {
				if (camera_info[i].camera_type == STATIC_CAMERA) {
					camera_info[i].uaxis[0] = camera_backup[i].uaxis[0]; camera_info[i].uaxis[1] = camera_backup[i].uaxis[1]; camera_info[i].uaxis[2] = camera_backup[i].uaxis[2];
					camera_info[i].vaxis[0] = camera_backup[i].vaxis[0]; camera_info[i].vaxis[1] = camera_backup[i].vaxis[1]; camera_info[i].vaxis[2] = camera_backup[i].vaxis[2];
					camera_info[i].naxis[0] = camera_backup[i].naxis[0]; camera_info[i].naxis[1] = camera_backup[i].naxis[1]; camera_info[i].naxis[2] = camera_backup[i].naxis[2];
					camera_cctv_disabled[i] = camera_info[i].disabled;
					camera_info[i].disabled = false;
				}
			}
		}
		cctv_mode = !cctv_mode;
		if (camera_info[current_camera_index].camera_type == STATIC_CAMERA)
			set_current_camera(current_camera_index);
		glutPostRedisplay();
		return;

	/* Static cameras */
	case 'Y': case 'y':
		set_current_camera(Camera_y);
		glutPostRedisplay();
		return;
	case 'U': case 'u':
		if (cctv_mode) camera_info[Camera_u].disabled = !camera_info[Camera_u].disabled;
		else set_current_camera(Camera_u);
		glutPostRedisplay();
		return;
	case 'I': case 'i':
		if (cctv_mode) camera_info[Camera_i].disabled = !camera_info[Camera_i].disabled;
		else set_current_camera(Camera_i);
		glutPostRedisplay();
		return;
	case 'O': case 'o':
		if (cctv_mode) camera_info[Camera_o].disabled = !camera_info[Camera_o].disabled;
		else set_current_camera(Camera_o);
		glutPostRedisplay();
		return;
	case 'P': case 'p':
		if (cctv_mode) camera_info[Camera_p].disabled = !camera_info[Camera_p].disabled;
		else set_current_camera(Camera_p);
		glutPostRedisplay();
		return;

	/* View cameras */
	case 'T': case 't':
		set_current_camera(Camera_t);
		glutPostRedisplay();
		return;
	case 'G': case 'g':
		set_current_camera(Camera_g);
		glutPostRedisplay();
		return;
	case 'M': case 'm':
		set_current_camera(Camera_m);
		glutPostRedisplay();
		return;
	case 'N': case 'n':
		set_current_camera(Camera_n);
		glutPostRedisplay();
		return;

	/* Dynamic camera */
	case 'A': case 'a':
		if (current_camera.camera_type == STATIC_CAMERA || current_camera.camera_type == FIXED_CAMERA) {
			set_current_camera(Camera_a);
			glutPostRedisplay();
			return;
		}
		else break;

	/* Quit */
	case 27: // ESC key
		glutLeaveMainLoop(); // Incur destruction callback for cleanups.
		return;
	}

	/* Dynamic camera options */
	if(!cctv_mode && current_camera.camera_type == DYNAMIC_CAMERA) {
		Camera* pCamera = &camera_info[current_camera_index];
		
		glm::vec3 pos = glm::vec3(pCamera->pos[0], pCamera->pos[1], pCamera->pos[2]);
		glm::vec3 u = glm::vec3(pCamera->uaxis[0], pCamera->uaxis[1], pCamera->uaxis[2]);
		glm::vec3 v = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
		glm::vec3 n = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
		glm::mat4 roll_matrix;

		switch (key) {
		case 'W': case 'w': pos -= n * MOVE_SPEED; break;
		case 'A': case 'a': pos -= u * MOVE_SPEED; break;
		case 'S': case 's': pos += n * MOVE_SPEED; break;
		case 'D': case 'd': pos += u * MOVE_SPEED; break;
		case ' ':			pos += glm::vec3(0.0f, 0.0f, 1.0f) * MOVE_SPEED; break;
		case 'V': case 'v': pos -= glm::vec3(0.0f, 0.0f, 1.0f) * MOVE_SPEED; break;
		case 'Q': case 'q': case 'E': case 'e':
			roll_matrix = glm::rotate(glm::mat4(1.0f), (key == 'Q' || key == 'q') ? ROLL_SPEED : -ROLL_SPEED, n);
			u = glm::normalize(glm::vec3(roll_matrix * glm::vec4(u, 0.0f)));
			v = glm::normalize(glm::vec3(roll_matrix * glm::vec4(v, 0.0f)));
			break;
		}
		pCamera->pos[0] = pos.x; pCamera->pos[1] = pos.y; pCamera->pos[2] = pos.z;
		pCamera->uaxis[0] = u.x; pCamera->uaxis[1] = u.y; pCamera->uaxis[2] = u.z;
		pCamera->vaxis[0] = v.x; pCamera->vaxis[1] = v.y; pCamera->vaxis[2] = v.z;
		set_current_camera(current_camera_index);

		glutPostRedisplay();
		return;
	}

	/* View camera options */
	else if (current_camera.camera_type == VIEW_CAMERA) {
		PathTransform* target_path_transform = get_target_path_transform();
		float yaw_angle = target_path_transform->yaw_angle * TO_RADIAN;
		float speed = 20.0f, min_z = 20.0f, max_z = 10000.0f;

		switch (key) {
		case 'W': case 'w':
			target_path_transform->pos.x += cosf(yaw_angle) * speed;
			target_path_transform->pos.y += sinf(yaw_angle) * speed;
			target_path_transform->is_moving = true;
			break;
		case 'S': case 's':
			target_path_transform->pos.x -= cosf(yaw_angle) * speed;
			target_path_transform->pos.y -= sinf(yaw_angle) * speed;
			target_path_transform->is_moving = true;
			break;
		case 'A': case 'a':
			target_path_transform->pos.x += -sinf(yaw_angle) * speed;
			target_path_transform->pos.y += cosf(yaw_angle) * speed;
			target_path_transform->is_moving = true;
			break;
		case 'D': case 'd':
			target_path_transform->pos.x -= -sinf(yaw_angle) * speed;
			target_path_transform->pos.y -= cosf(yaw_angle) * speed;
			target_path_transform->is_moving = true;
			break;
		case ' ':
			target_path_transform->pos.z = std::min(target_path_transform->pos.z + speed, max_z);
			break;
		case 'V': case 'v':
			target_path_transform->pos.z = std::max(target_path_transform->pos.z - speed, min_z);
			break;
		}
		update_cameras();

		glutPostRedisplay();
		return;
	}
}

void keyboard_up(unsigned char key, int x, int y) {
	if (current_camera.camera_type == VIEW_CAMERA) {
		switch (key) {
		case 'W': case 'w': case 'A': case 'a':
		case 'S': case 's': case 'D': case 'd':
			get_target_path_transform()->is_moving = false;
			break;
		}
	}
}

void mousewheel(int wheel, int direction, int x, int y) {
	Camera* pCamera = &camera_info[current_camera_index];
	if (cctv_mode || pCamera->camera_type == FIXED_CAMERA || pCamera->camera_type == VIEW_CAMERA) return;

	if (glutGetModifiers() & GLUT_ACTIVE_CTRL) {
		pCamera->fovy = direction > 0 ? std::max(pCamera->fovy - DELTA_FOVY, MIN_FOVY) : std::min(pCamera->fovy + DELTA_FOVY, MAX_FOVY);
		set_current_camera(current_camera_index);

		glutPostRedisplay();
	}
}

void mousemove(int x, int y) {
	Camera* pCamera = &camera_info[current_camera_index];
	if (cctv_mode || pCamera->camera_type == FIXED_CAMERA) return;

	if (!(glutGetModifiers() & GLUT_ACTIVE_CTRL)) {
		prev_mouse_x = INITIAL_MOUSE_X;
		prev_mouse_y = INITIAL_MOUSE_Y;
		return;
	}

	if (prev_mouse_x == INITIAL_MOUSE_X || prev_mouse_y == INITIAL_MOUSE_Y) {
		prev_mouse_x = x;
		prev_mouse_y = y;
		return;
	}

	int dx = prev_mouse_x - x;
	int dy = prev_mouse_y - y;

	if (dx != 0 || dy != 0) {
		glm::vec3 u_axis = glm::vec3(pCamera->uaxis[0], pCamera->uaxis[1], pCamera->uaxis[2]);
		glm::vec3 v_axis = glm::vec3(pCamera->vaxis[0], pCamera->vaxis[1], pCamera->vaxis[2]);
		glm::vec3 n_axis = glm::vec3(pCamera->naxis[0], pCamera->naxis[1], pCamera->naxis[2]);
		
		glm::mat4 yaw_matrix = glm::rotate(glm::mat4(1.0f), dx * ROTATE_SPEED, v_axis);
		glm::mat4 pitch_matrix = glm::rotate(glm::mat4(1.0f), dy * ROTATE_SPEED, u_axis);

		bool is_changed = false;
		/****** View camera: Enable only pitch angle limit ******/
		if (pCamera->camera_type == VIEW_CAMERA) {
			PathTransform* target_transform = get_target_path_transform();
			if (!target_transform) return;

			target_transform->yaw_angle += dx * (ROTATE_SPEED * TO_DEGREE);
			target_transform->pitch_angle += dy * (ROTATE_SPEED * TO_DEGREE);
			target_transform->pitch_angle = glm::clamp(target_transform->pitch_angle, -89.0f, 89.0f);

			update_cameras();
			is_changed = true;
		}
		/****** Static camera: Enable every rotation angle limits ******/
		else if (pCamera->camera_type == STATIC_CAMERA) {
			if (dx != 0) {
				glm::vec3 n_axis_temp = glm::normalize(glm::vec3(yaw_matrix * glm::vec4(n_axis, 0.0f)));
				float yaw_dot = glm::dot(n_axis_temp, pCamera->original_n_axis);
				
				/* Yaw limit set to 90 degrees */
				if (yaw_dot > 0.01f) {
					u_axis = glm::normalize(glm::vec3(yaw_matrix * glm::vec4(u_axis, 0.0f)));
					v_axis = glm::normalize(glm::vec3(yaw_matrix * glm::vec4(v_axis, 0.0f)));
					n_axis = n_axis_temp;
					is_changed = true;
				}
			}
			if (dy != 0) {
				glm::vec3 n_axis_temp = glm::normalize(glm::vec3(pitch_matrix * glm::vec4(n_axis, 0.0f)));
				glm::vec3 v_axis_temp = glm::normalize(glm::vec3(pitch_matrix * glm::vec4(v_axis, 0.0f)));

				float pitch_dot = glm::dot(n_axis_temp, pCamera->original_v_axis);
				float up_dot = glm::dot(v_axis_temp, pCamera->original_v_axis);

				/* Pitch limit set to 90 degrees */
				if (std::fabs(pitch_dot) < 0.99f && up_dot > 0.0f) {
					u_axis = glm::normalize(glm::vec3(pitch_matrix * glm::vec4(u_axis, 0.0f)));
					v_axis = v_axis_temp;
					n_axis = n_axis_temp;
					is_changed = true;
				}
			}
		}
		/****** Dynamic camera: Disable every rotation angle limits ******/
		else if (pCamera->camera_type == DYNAMIC_CAMERA) {
			glm::mat4 rotation_matrix = yaw_matrix * pitch_matrix;

			u_axis = glm::normalize(glm::vec3(rotation_matrix * glm::vec4(u_axis, 0.0f)));
			v_axis = glm::normalize(glm::vec3(rotation_matrix * glm::vec4(v_axis, 0.0f)));
			n_axis = glm::normalize(glm::vec3(rotation_matrix * glm::vec4(n_axis, 0.0f)));
			is_changed = true;
		}

		if (is_changed) {
			prev_mouse_x = x; prev_mouse_y = y;
			pCamera->uaxis[0] = u_axis.x; pCamera->uaxis[1] = u_axis.y; pCamera->uaxis[2] = u_axis.z;
			pCamera->vaxis[0] = v_axis.x; pCamera->vaxis[1] = v_axis.y; pCamera->vaxis[2] = v_axis.z;
			pCamera->naxis[0] = n_axis.x; pCamera->naxis[1] = n_axis.y; pCamera->naxis[2] = n_axis.z;
			set_current_camera(current_camera_index);

			glutPostRedisplay();
		}
	}
}

void reshape(int width, int height) {
	if (width == 0 || height == 0) return;

	window_width = width; window_height = height;
	current_camera.aspect_ratio = (float)width / (float)height;

	glViewport(0, 0, width, height);

	ProjectionMatrix = glm::perspective(current_camera.fovy, current_camera.aspect_ratio, current_camera.near_c, current_camera.far_c);
	ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;

	glutPostRedisplay();
}

void cleanup(void) {
	glDeleteVertexArrays(1, &axes_VAO);
	glDeleteBuffers(1, &axes_VBO);

	glDeleteVertexArrays(1, &grid_VAO);
	glDeleteBuffers(1, &grid_VBO);

	glDeleteVertexArrays(scene.n_materials, bistro_exterior_VAO);
	glDeleteBuffers(scene.n_materials, bistro_exterior_VBO);
	glDeleteTextures(scene.n_textures, bistro_exterior_texture_names);

	glDeleteVertexArrays(1, &skybox_VAO);
	glDeleteBuffers(1, &skybox_VBO);

	free(bistro_exterior_n_triangles);
	free(bistro_exterior_vertex_offset);

	free(bistro_exterior_VAO);
	free(bistro_exterior_VBO);

	free(bistro_exterior_texture_names);
	free(flag_texture_mapping);
}
/*********************  END: Callback function definitions **********************/

void register_callbacks(void) {
	glutTimerFunc(33, scene_timer, 0);
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutKeyboardUpFunc(keyboard_up);
	glutMouseWheelFunc(mousewheel);
	glutMotionFunc(mousemove);
	glutPassiveMotionFunc(mousemove);
	glutReshapeFunc(reshape);
	glutCloseFunc(cleanup);
}

void initialize_OpenGL(void) {
	glEnable(GL_DEPTH_TEST);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

	ViewMatrix = glm::mat4(1.0f);
	ProjectionMatrix = glm::mat4(1.0f);
	ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;

	initialize_lights();
}

void prepare_scene(void) {
	prepare_axes();
	prepare_grid();
	prepare_bistro_exterior();
	prepare_skybox();
	prepare_my_objects_20221629();
}

void initialize_renderer(void) {
	register_callbacks();
	prepare_shader_program();
	initialize_OpenGL();
	prepare_scene();
	initialize_camera();
}

void initialize_glew(void) {
	GLenum error;

	glewExperimental = GL_TRUE;

	error = glewInit();
	if (error != GLEW_OK) {
		fprintf(stderr, "Error: %s\n", glewGetErrorString(error));
		exit(-1);
	}
	fprintf(stdout, "********************************************************************************\n");
	fprintf(stdout, " - GLEW version supported: %s\n", glewGetString(GLEW_VERSION));
	fprintf(stdout, " - OpenGL renderer: %s\n", glGetString(GL_RENDERER));
	fprintf(stdout, " - OpenGL version supported: %s\n", glGetString(GL_VERSION));
	fprintf(stdout, "********************************************************************************\n\n");
}

void print_message(const char* m) {
	fprintf(stdout, "%s\n\n", m);
}

void greetings(char* program_name, char messages[][256], int n_message_lines) {
	fprintf(stdout, "********************************************************************************\n\n");
	fprintf(stdout, "  PROGRAM NAME: %s\n\n", program_name);
	fprintf(stdout, "    This program was created by cse20221629 Kwanwoo Han\n");
	fprintf(stdout, "      from Dept. of Comp. Sci. & Eng., Sogang University.\n\n");

	for (int i = 0; i < n_message_lines; i++)
		fprintf(stdout, "%s\n", messages[i]);
	fprintf(stdout, "********************************************************************************\n\n");

	initialize_glew();
}

#define N_MESSAGE_LINES 41
void drawScene(int argc, char* argv[]) {
	char program_name[128] = "Sogang CSE4170/AIE4012 Bistro Exterior Scene Open Version by cse20221629";
	char messages[N_MESSAGE_LINES][256] = {
		"		<Common options>",
		"		'L' : Print current camera transform",
		"		'F' : Draw x, y, z axes and grid",
		"		'R' : Toggle dynamic objects animation",
		"		'C' : Toggle cctv mode",
		"		'ESC' : Exit\n",

		"		<Camera set options>",
		"		'Y' : Set camera to debug view",
		"		'U' : Set camera to square view",
		"		'I' : Set camera to tunnel view",
		"		'O' : Set camera to street view",
		"		'P' : Set camera to alley view",
		"		'T' : Set camera to tiger first person view",
		"		'G' : Set camera to tiger third person view",
		"		'M' : Set camera to ironman control view",
		"		'N' : Set camera to nathan control view",
		"		'A' : Set camera to free view\n",

		"		<Camera control options>",
		"		'W' : Move camera front",
		"		'A' : Move camera left",
		"		'S' : Move camera back",
		"		'D' : Move camera right",
		"		' ' : Move camera up",
		"		'V' : Move camera down",
		"		'Q' : Roll camera left",
		"		'E' : Roll camera right",
		"		'CTRL + Mouse' : Rotate camera",
		"		'CTRL + Mousewheel up' : Zoom in camera",
		"		'CTRL + Mousewheel down' : Zoom out camera\n",

		"		<CCTV mode options>",
		"		'U' : Toggle square view camera",
		"		'I' : Toggle tunnel view camera",
		"		'O' : Toggle street view camera",
		"		'P' : Toggle alley view camera\n",

		"		<Object control options>",
		"		'W' : Move front",
		"		'A' : Movet left",
		"		'S' : Move back",
		"		'D' : Move right",
		"		' ' : Move up",
		"		'V' : Move down"
	};

	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
	glutInitWindowSize(900, 600);
	glutInitWindowPosition(20, 20);
	glutInitContextVersion(3, 3);
	glutInitContextProfile(GLUT_CORE_PROFILE);
	glutCreateWindow(program_name);

	greetings(program_name, messages, N_MESSAGE_LINES);
	initialize_renderer();

	glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
	glutMainLoop();
}