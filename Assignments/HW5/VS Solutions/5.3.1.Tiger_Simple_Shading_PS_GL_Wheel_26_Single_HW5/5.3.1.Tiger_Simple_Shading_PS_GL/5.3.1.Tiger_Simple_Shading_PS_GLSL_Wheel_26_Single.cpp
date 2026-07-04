#pragma warning(disable : 4996)

#include <stdio.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include <FreeImage/FreeImage.h>
#include "Shaders/LoadShaders.h"
#include "Objects.h"
#include "StaticObjects.h"
#include "DynamicObjects.h"

#define TO_RADIAN 0.01745329252f  
#define TO_DEGREE 57.295779513f
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))

#define LIGHT_IN_EC 0
#define LIGHT_IN_WC 1
#define LIGHT_IN_MC 2

#define LOC_POSITION 0
#define LOC_NORMAL 1

#define FLOOR_SIZE 3000.0f	
#define WALL_HEIGHT FLOOR_SIZE / 3.0f
#define INITIAL_CAMERA_PRP FLOOR_SIZE / 2.0f, FLOOR_SIZE / 3.0f, FLOOR_SIZE / 2.0f
#define INITIAL_CAMERA_VRP -0.0f, 0.0f, -0.0f

#define LIGHT_ATTENUATION_FACTORS 1.0f, 0.002f, 0.000005f, 1.0f
#define LIGHT_SPOT_CUTOFF_ANGLE 30.0f
#define LIGHT_SPOT_EXPONENT 20.0f

#define LIGHT_POS_IN_MC_MOVING_TIGER 0.0f, 0.0f, 15.0f
#define LIGHT_SPOT_DIRECTION_IN_TIGER_MC 0.0f, 0.0f, -1.0f
#define LIGHT_POS_IN_WC -150.0f, 700.0f, -300.0f
#define LIGHT_SPOT_DIRECTION_IN_WC 0.0f, -1.0f, 0.0f
#define LIGHT_POS_IN_EC -50.0f, 50.0f, -800.0f
#define LIGHT_SPOT_DIRECTION_IN_EC 0.0f, 0.0f, -1.0f

#define DIRECT_LIGHT_L_IN_MC 0.9f, 1.0f, 0.2f
#define DIRECT_LIGHT_L_IN_WC 0.9f, 0.9f, 0.9f
#define DIRECT_LIGHT_L_IN_EC 0.9f, 0.1f, 0.9f

GLuint h_ShaderProgram_simple, h_ShaderProgram_PS; // handles to shader programs

// for simple shaders
GLint loc_ModelViewProjectionMatrix_simple, loc_primitive_color_simple;

// for Simple Phone Shading shaders
GLint loc_ModelViewProjectionMatrix_PS, loc_ModelViewMatrix_PS, loc_ModelViewMatrixInvTrans_PS;
GLint loc_Light_Position, loc_Light_La, loc_Light_L;
GLint loc_Light_attenuation_factors;
GLint loc_Light_Spot_direction, loc_Light_Spot_cutoff_angle, loc_Light_Spot_exponent;
GLint loc_Material_Ka, loc_Material_Kd, loc_Material_Ks, loc_Material_Shininess;
GLint loc_use_halfway_vector, loc_apply_spot_light, loc_apply_light_attenuation;
GLint loc_flag_texture_mapping, loc_base_texture, loc_flip_v;
GLint loc_alpha;
GLint loc_rim_enabled, loc_rim_color;
GLint loc_dissolve_enabled, loc_dissolve_threshold, loc_dissolve_edge_color;

GLuint tiger_texture;
GLuint floor_texture, wall_texture;

// include glm/*.hpp only if necessary
//#include <glm/glm.hpp> 
#include <glm/gtc/matrix_transform.hpp> //translate, rotate, scale, lookAt, perspective, etc.
#include <glm/gtc/matrix_inverse.hpp> // inverseTranspose, etc.
glm::mat4 ModelViewProjectionMatrix, ModelViewMatrix;
glm::mat3 ModelViewMatrixInvTrans;
glm::mat4 ViewMatrix, ProjectionMatrix;

struct States {
	int cur_frame_tiger{ 0 };
	int rotation_angle_tiger{ 0 };
	int animation_mode{ 1 };
	int use_halfway_vector{ 0 };
	int polygon_fill_mode{ 1 };
	int light_geometry_space{ LIGHT_IN_EC };
	int use_spot_light_for_EC_light{ 0 };
	int use_spot_light_for_WC_light{ 0 };
	int use_spot_light_for_circling_tiger_MC{ 0 };
	int use_light_attenuation_for_MC_light{ 0 };
	int rotation_angle_WC_light{ 0 };
	int rotate_circle_for_WC_light{ 0 };
	int flag_texture_mapping{ 0 };
	int flag_floor_texture{ 0 };
	int blending_tiger{ 0 };
	float tiger_opacity{ 0.5f };
	int rim_enabled{ 0 };
	int dissolve_enabled{ 0 };
	float dissolve_threshold{ 0.0f };
};
States states;

int g_texture_enabled = 0;

// axes object
GLuint axes_VBO, axes_VAO;
GLfloat axes_vertices[6][3] = {
	{ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
	{ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }
};
GLfloat axes_color[3][3] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

void prepare_axes(void) { // draw coordinate axes
	// initialize vertex buffer object
	glGenBuffers(1, &axes_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, axes_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(axes_vertices), &axes_vertices[0][0], GL_STATIC_DRAW);

	// initialize vertex array object
	glGenVertexArrays(1, &axes_VAO);
	glBindVertexArray(axes_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, axes_VBO);
	glVertexAttribPointer(LOC_POSITION, 3, GL_FLOAT, GL_FALSE, 0, BUFFER_OFFSET(0));

	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_axes(void) {
	// assume ShaderProgram_simple is used
	glBindVertexArray(axes_VAO);
	glUniform3fv(loc_primitive_color_simple, 1, axes_color[0]);
	glDrawArrays(GL_LINES, 0, 2);
	glUniform3fv(loc_primitive_color_simple, 1, axes_color[1]);
	glDrawArrays(GL_LINES, 2, 2);
	glUniform3fv(loc_primitive_color_simple, 1, axes_color[2]);
	glDrawArrays(GL_LINES, 4, 2);
	glBindVertexArray(0);
}

// floor object
GLuint rectangle_VBO, rectangle_VAO;
GLfloat rectangle_vertices[6][8] = {
	{ 0.0f,0.0f,0.0f,  0.0f,0.0f,1.0f,  0.0f,0.0f },
	{ 1.0f,0.0f,0.0f,  0.0f,0.0f,1.0f,  1.0f,0.0f },
	{ 1.0f,1.0f,0.0f,  0.0f,0.0f,1.0f,  1.0f,1.0f },
	{ 0.0f,0.0f,0.0f,  0.0f,0.0f,1.0f,  0.0f,0.0f },
	{ 1.0f,1.0f,0.0f,  0.0f,0.0f,1.0f,  1.0f,1.0f },
	{ 0.0f,1.0f,0.0f,  0.0f,0.0f,1.0f,  0.0f,1.0f }
};

void prepare_floor(void) { // Draw coordinate axes.
   // Initialize vertex buffer object.
	glGenBuffers(1, &rectangle_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, rectangle_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(rectangle_vertices), &rectangle_vertices[0][0], GL_STATIC_DRAW);

	// Initialize vertex array object.
	glGenVertexArrays(1, &rectangle_VAO);
	glBindVertexArray(rectangle_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, rectangle_VBO);
	glVertexAttribPointer(LOC_POSITION, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	glGenTextures(1, &floor_texture);
	glBindTexture(GL_TEXTURE_2D, floor_texture);
	My_glTexImage2D_from_file("Data/static_objects/trollface.jpg");
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glGenTextures(1, &wall_texture);
	glBindTexture(GL_TEXTURE_2D, wall_texture);
	My_glTexImage2D_from_file("Data/static_objects/trollface.jpg");
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);

}

void set_material_floor(void) {
	glUniform3f(loc_Material_Ka, 0.19225f, 0.19225f, 0.19225f);
	glUniform3f(loc_Material_Kd, 0.50754f, 0.50754f, 0.50754f);
	glUniform3f(loc_Material_Ks, 0.508273f, 0.508273f, 0.508273f);
	glUniform1f(loc_Material_Shininess, 128.2f);
}

void draw_floor(void) {
	glFrontFace(GL_CCW);
	glBindVertexArray(rectangle_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 6);
	glBindVertexArray(0);
}

// tiger object
#define N_TIGER_FRAMES 12
GLuint tiger_VBO, tiger_VAO;
int tiger_n_triangles[N_TIGER_FRAMES];
int tiger_vertex_offset[N_TIGER_FRAMES];
GLfloat* tiger_vertices[N_TIGER_FRAMES];

int read_geometry(GLfloat** object, int bytes_per_primitive, char* filename) {
	int n_triangles;
	FILE* fp;

	// fprintf(stdout, "Reading geometry from the geometry file %s...\n", filename);
	fp = fopen(filename, "rb");
	if (fp == NULL) {
		fprintf(stderr, "Cannot open the object file %s ...", filename);
		return -1;
	}
	fread(&n_triangles, sizeof(int), 1, fp);
	*object = (float*)malloc(n_triangles * bytes_per_primitive);
	if (*object == NULL) {
		fprintf(stderr, "Cannot allocate memory for the geometry file %s ...", filename);
		return -1;
	}

	fread(*object, bytes_per_primitive, n_triangles, fp);
	// fprintf(stdout, "Read %d primitives successfully.\n\n", n_triangles);
	fclose(fp);

	return n_triangles;
}

void set_material_tiger(int ambient, int diffuse, int specular) {

	if (ambient)
		glUniform3f(loc_Material_Ka, 0.4f, 0.3f, 0.1f);
	else
		glUniform3f(loc_Material_Ka, 0.0f, 0.0f, 0.0f);
	if (diffuse)
		glUniform3f(loc_Material_Kd, 0.95164f, 0.60648f, 0.22648f);
	else
		glUniform3f(loc_Material_Kd, 0.0f, 0.0f, 0.0f);
	if (specular) {
		glUniform3f(loc_Material_Ks, 0.628281f, 0.555802f, 0.555802f);
		glUniform1f(loc_Material_Shininess, 21.2f); // [0.0, 128.0]
	}
	else {
		glUniform3f(loc_Material_Ks, 0.0f, 0.0f, 0.0f);
		glUniform1f(loc_Material_Shininess, 1.0f); // [0.0, 128.0]
	}
}

void prepare_tiger(void) { // vertices enumerated clockwise
	int i, n_bytes_per_vertex, n_bytes_per_triangle, tiger_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_TIGER_FRAMES; i++) {
		sprintf(filename, "Data/Tiger_%d%d_triangles_vnt.geom", i / 10, i % 10);
		tiger_n_triangles[i] = read_geometry(&tiger_vertices[i], n_bytes_per_triangle, filename);
		// assume all geometry files are effective
		tiger_n_total_triangles += tiger_n_triangles[i];

		if (i == 0)
			tiger_vertex_offset[i] = 0;
		else
			tiger_vertex_offset[i] = tiger_vertex_offset[i - 1] + 3 * tiger_n_triangles[i - 1];
	}

	// initialize vertex buffer object
	glGenBuffers(1, &tiger_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, tiger_VBO);
	glBufferData(GL_ARRAY_BUFFER, tiger_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_TIGER_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, tiger_vertex_offset[i] * n_bytes_per_vertex, tiger_n_triangles[i] * n_bytes_per_triangle, tiger_vertices[i]);

	// as the geometry data exists now in graphics memory, ...
	for (i = 0; i < N_TIGER_FRAMES; i++)
		free(tiger_vertices[i]);

	// initialize vertex array object
	glGenVertexArrays(1, &tiger_VAO);
	glBindVertexArray(tiger_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, tiger_VBO);
	glVertexAttribPointer(LOC_POSITION, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	glGenTextures(1, &tiger_texture);
	glBindTexture(GL_TEXTURE_2D, tiger_texture);
	My_glTexImage2D_from_file("Data/dynamic_objects/tiger/tiger_tex.jpg");
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);

}

void draw_tiger(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(tiger_VAO);
	glDrawArrays(GL_TRIANGLES, tiger_vertex_offset[states.cur_frame_tiger], 3 * tiger_n_triangles[states.cur_frame_tiger]);
	glBindVertexArray(0);
}

// callbacks
void display(void) {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	// Draw the WC axes.
	glUseProgram(h_ShaderProgram_simple);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	ModelViewMatrix = glm::scale(ViewMatrix, glm::vec3(100.0f, 100.0f, 100.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glLineWidth(2.0f);
	draw_axes();
	glLineWidth(1.0f);
	glUseProgram(0);

	if (states.light_geometry_space == LIGHT_IN_EC) {
		// Draw the light position in EC.
		glUseProgram(h_ShaderProgram_simple);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		ModelViewMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(LIGHT_POS_IN_EC));
		ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(10.0f, 10.0f, 10.0f));
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glLineWidth(2.0f);
		draw_axes();
		glLineWidth(1.0f);
		glUseProgram(0);

		glUseProgram(h_ShaderProgram_PS);
		glm::vec4 Light_Position_EC = glm::vec4(LIGHT_POS_IN_EC, 1.0f);
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
		glm::vec3 Spot_Direction_EC = glm::vec3(LIGHT_SPOT_DIRECTION_IN_EC);
		glUniform3fv(loc_Light_Spot_direction, 1, &Spot_Direction_EC[0]);
		glUseProgram(0);
	}

	if (states.light_geometry_space == LIGHT_IN_WC) {
		// Draw the light position in WC.
		glUseProgram(h_ShaderProgram_simple);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

		glm::mat4 LightMatrix = ViewMatrix;
		if (states.rotate_circle_for_WC_light)
			LightMatrix = glm::rotate(LightMatrix, states.rotation_angle_WC_light * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
		ModelViewMatrix = glm::translate(LightMatrix, glm::vec3(LIGHT_POS_IN_WC));
		ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(10.0f, 10.0f, 10.0f));
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glLineWidth(2.0f);
		draw_axes();
		glLineWidth(1.0f);
		glUseProgram(0);

		glUseProgram(h_ShaderProgram_PS);
		glm::vec4 Light_Position_EC = LightMatrix * glm::vec4(LIGHT_POS_IN_WC, 1.0f);
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
		glm::vec3 Spot_Direction_EC = glm::mat3(LightMatrix) * glm::vec3(LIGHT_SPOT_DIRECTION_IN_WC);
		glUniform3fv(loc_Light_Spot_direction, 1, &Spot_Direction_EC[0]);
		glUseProgram(0);
	}

	// Draw the circling tiger with full shading.	
	glUseProgram(h_ShaderProgram_PS);
	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	set_material_tiger(1, 1, 1);

	ModelViewMatrix = glm::rotate(ViewMatrix, -states.rotation_angle_tiger * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	float jump_height_x = (states.rotation_angle_tiger % 180) / 180.0f;
	float jump_height_y = 4.0f * 100.0f * jump_height_x * (1.0f - jump_height_x);
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(500.0f, jump_height_y, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));

	if (states.light_geometry_space == LIGHT_IN_MC) {
		glm::vec4 Light_Position_EC = ModelViewMatrix * glm::vec4(LIGHT_POS_IN_MC_MOVING_TIGER, 1.0f);
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
		if (states.use_spot_light_for_circling_tiger_MC) {
			glm::vec3 Spot_Direction_EC = glm::mat3(ModelViewMatrix) * glm::vec3(LIGHT_SPOT_DIRECTION_IN_TIGER_MC);
			glUniform3fv(loc_Light_Spot_direction, 1, &Spot_Direction_EC[0]);
		}
	}

	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);

	glm::mat4 tiger_MVM = ModelViewMatrix;

	glUniform1i(loc_flag_texture_mapping, states.flag_texture_mapping);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tiger_texture);
	glUniform1i(loc_base_texture, 0);
	if (!states.blending_tiger)
		draw_tiger();
	glUseProgram(0);

	if (states.light_geometry_space == LIGHT_IN_MC) {
		// Draw the light position in MC.
		glUseProgram(h_ShaderProgram_simple);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		ModelViewProjectionMatrix = glm::translate(ModelViewProjectionMatrix, glm::vec3(LIGHT_POS_IN_MC_MOVING_TIGER));
		ModelViewProjectionMatrix = glm::scale(ModelViewProjectionMatrix, glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glLineWidth(2.0f);
		draw_axes();
		glLineWidth(1.0f);
		glUseProgram(0);
	}

	// Draw the floor and a billboard.
	glUseProgram(h_ShaderProgram_PS);
	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	glUniform1i(loc_flag_texture_mapping, states.flag_floor_texture);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, floor_texture);
	glUniform1i(loc_base_texture, 0);

	set_material_floor();
	ModelViewMatrix = glm::translate(ViewMatrix, glm::vec3(-FLOOR_SIZE / 2.0f, 0.0f, FLOOR_SIZE / 2.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(FLOOR_SIZE, FLOOR_SIZE, FLOOR_SIZE));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_floor();

	glUniform1i(loc_flip_v, 1);
	glBindTexture(GL_TEXTURE_2D, wall_texture);
	ModelViewMatrix = glm::translate(ViewMatrix, glm::vec3(-FLOOR_SIZE / 2.0f, 0.0f, -FLOOR_SIZE / 2.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(FLOOR_SIZE, WALL_HEIGHT, 1.0));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_floor();  // use the same floor geometry for drawing walls.

	glBindTexture(GL_TEXTURE_2D, wall_texture);
	ModelViewMatrix = glm::translate(ViewMatrix, glm::vec3(-FLOOR_SIZE / 2.0f, 0.0f, FLOOR_SIZE / 2.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(1.0f, WALL_HEIGHT, FLOOR_SIZE));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_floor();  // use the same floor geometry for drawing walls.
	glUniform1i(loc_flip_v, 0);
	glUseProgram(0);

	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	draw_static_objects();
	draw_dynamic_objects();

	if (states.blending_tiger) {
		glUseProgram(h_ShaderProgram_PS);
		ModelViewMatrix = tiger_MVM;
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
		glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);

		set_material_tiger(1, 1, 1);
		glUniform1i(loc_flag_texture_mapping, states.flag_texture_mapping);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, tiger_texture);
		glUniform1i(loc_base_texture, 0);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glUniform1f(loc_alpha, states.tiger_opacity);
		draw_tiger();
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
		glUniform1f(loc_alpha, 1.0f);
		glUseProgram(0);
	}

	glutSwapBuffers();
}

void timer_scene(int value) {
	static unsigned int _timestamp_scene = 0;
	static unsigned int _timestamp_WC_light = 0;
	if (states.animation_mode) {
		_timestamp_scene++;
		states.cur_frame_tiger = _timestamp_scene % N_TIGER_FRAMES;
		states.rotation_angle_tiger = _timestamp_scene % 360;
		update_dynamic_frames();
	}
	if (states.rotate_circle_for_WC_light) {
		_timestamp_WC_light += 5;
		states.rotation_angle_WC_light = _timestamp_WC_light % 360;
	}
	glutPostRedisplay();
	glutTimerFunc(100, timer_scene, 0);
}

void keyboard(unsigned char key, int x, int y) {
	switch (key) {
	case 27: // ESC key
		glutLeaveMainLoop(); // Incur destuction callback for cleanups
		break;
	case 'A': case 'a':
		states.animation_mode = 1 - states.animation_mode;
		break;
	case 'P': case 'p':
		states.polygon_fill_mode = 1 - states.polygon_fill_mode;
		if (states.polygon_fill_mode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glutPostRedisplay();
		break;
	case 'H': case 'h':
		states.blending_tiger = 1 - states.blending_tiger;
		if (states.blending_tiger)
			states.tiger_opacity = 0.5f;
		fprintf(stdout, "^^^ Tiger blending: %s (opacity=%.2f)\n", states.blending_tiger ? "ON" : "OFF", states.tiger_opacity);
		glutPostRedisplay();
		break;
	case 'I': case 'i':
		if (states.blending_tiger) {
			states.tiger_opacity += 0.1f;
			if (states.tiger_opacity > 1.0f) states.tiger_opacity = 1.0f;
			fprintf(stdout, "^^^ opacity = %.2f\n", states.tiger_opacity);
			glutPostRedisplay();
		}
		break;
	case 'J': case 'j':
		if (states.blending_tiger) {
			states.tiger_opacity -= 0.1f;
			if (states.tiger_opacity < 0.0f) states.tiger_opacity = 0.0f;
			fprintf(stdout, "^^^ opacity = %.2f\n", states.tiger_opacity);
			glutPostRedisplay();
		}
		break;
	case 'L': case 'l':
		states.light_geometry_space = (states.light_geometry_space + 1) % 3;
		if (states.light_geometry_space == LIGHT_IN_EC) {
			states.use_spot_light_for_EC_light = 0;
			glUseProgram(h_ShaderProgram_PS);
			glUniform3f(loc_Light_L, DIRECT_LIGHT_L_IN_EC);
			glUniform1i(loc_apply_spot_light, states.use_spot_light_for_EC_light);
			glm::vec4 Light_Position_EC = { LIGHT_POS_IN_EC, 1.0f };
			glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
			glUseProgram(0);
			fprintf(stdout, "^^^ The light is defined in EC.\n");
		}
		else if (states.light_geometry_space == LIGHT_IN_WC) {
			// Could be more effcient...
			glUseProgram(h_ShaderProgram_PS);
			glUniform3f(loc_Light_L, DIRECT_LIGHT_L_IN_WC);
			states.use_spot_light_for_WC_light = 0;
			glUniform1i(loc_apply_spot_light, states.use_spot_light_for_WC_light);
			glm::vec4 Light_Position_EC = ViewMatrix * glm::vec4(LIGHT_POS_IN_WC, 1.0f);
			glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
			glm::vec3 Spot_Direction_EC = glm::mat3(ViewMatrix) * glm::vec3(LIGHT_SPOT_DIRECTION_IN_WC);
			glUniform3fv(loc_Light_Spot_direction, 1, &Spot_Direction_EC[0]);
			glUseProgram(0);
			fprintf(stdout, "^^^ The light is defined in WC.\n");
		}
		else {
			// The moving light in MC is updated in display callback, so do nothing here.	
			states.use_spot_light_for_circling_tiger_MC = 0;
			glUseProgram(h_ShaderProgram_PS);
			glUniform3f(loc_Light_L, DIRECT_LIGHT_L_IN_MC);
			glUniform1i(loc_apply_spot_light, states.use_spot_light_for_circling_tiger_MC);
			glUseProgram(0);
			fprintf(stdout, "^^^ The light is defined in MC.\n");
		}
		glutPostRedisplay();
		break;
	case 'B': case 'b':
		if (states.light_geometry_space == LIGHT_IN_MC) {
			states.use_light_attenuation_for_MC_light = 1 - states.use_light_attenuation_for_MC_light;
			glUseProgram(h_ShaderProgram_PS);
			glUniform1i(loc_apply_light_attenuation, states.use_light_attenuation_for_MC_light);
			glUseProgram(0);

			if (states.use_light_attenuation_for_MC_light)
				fprintf(stdout, "^^^ Applying light attenuation for the light defined in MC...\n");
			else
				fprintf(stdout, "^^^ Remove light attenuation for the light defined in MC...\n");
			glutPostRedisplay();
		}
		break;
	case 'M': case 'm':
		if (states.light_geometry_space != LIGHT_IN_MC) break;
		states.use_spot_light_for_circling_tiger_MC = 1 - states.use_spot_light_for_circling_tiger_MC;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_apply_spot_light, states.use_spot_light_for_circling_tiger_MC);
		glUseProgram(0);
		if (states.use_spot_light_for_circling_tiger_MC) {
			fprintf(stdout, "^^^ Applying the spot light feature for the light defined for the circling tiger...\n");
		}
		else {
			fprintf(stdout, "^^^ Not applying the spot light feature for the light defined for the circling tiger...\n");
		}
		glutPostRedisplay();
		break;
	case 'W': case 'w':
		if (states.light_geometry_space != LIGHT_IN_WC) break;
		states.use_spot_light_for_WC_light = 1 - states.use_spot_light_for_WC_light;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_apply_spot_light, states.use_spot_light_for_WC_light);
		glUseProgram(0);
		if (states.use_spot_light_for_WC_light) {
			fprintf(stdout, "^^^ Applying the spot light feature for the light defined in WC...\n");
		}
		else {
			fprintf(stdout, "^^^ Not applying the spot light feature for the light defined in WC...\n");
		}
		glutPostRedisplay();
		break;
	case 'E': case 'e':
		if (states.light_geometry_space != LIGHT_IN_EC) break;
		states.use_spot_light_for_EC_light = 1 - states.use_spot_light_for_EC_light;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_apply_spot_light, states.use_spot_light_for_EC_light);
		glUseProgram(0);
		if (states.use_spot_light_for_EC_light) {
			fprintf(stdout, "^^^ Applying the spot light feature for the light defined in EC...\n");
		}
		else {
			fprintf(stdout, "^^^ Not applying the spot light feature for the light defined in EC...\n");
		}
		glutPostRedisplay();
		break;
	case 'D': case 'd':
		if (states.light_geometry_space == LIGHT_IN_WC) {
			states.rotate_circle_for_WC_light = 1 - states.rotate_circle_for_WC_light;
			fprintf(stdout, "^^^ WC Light Rotation: %s\n", states.rotate_circle_for_WC_light ? "ON" : "OFF");
			glutPostRedisplay();
		}
		break;
	case 'F': case 'f':
		states.flag_texture_mapping = 1 - states.flag_texture_mapping;
		g_texture_enabled = states.flag_texture_mapping;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_flag_texture_mapping, states.flag_texture_mapping);
		glUseProgram(0);
		if (states.flag_texture_mapping) {
			fprintf(stdout, "^^^ Applying the texture feature...\n");
		}
		else {
			fprintf(stdout, "^^^ Removing the texture feature...\n");
		}
		glutPostRedisplay();
		break;
	case 'G': case 'g':
		states.flag_floor_texture = 1 - states.flag_floor_texture;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_flag_texture_mapping, states.flag_floor_texture);
		glUseProgram(0);
		if (states.flag_floor_texture)
			fprintf(stdout, "^^^ Applying floor/wall texture...\n");
		else
			fprintf(stdout, "^^^ Removing floor/wall texture...\n");
		glutPostRedisplay();
		break;
	case 'R': case 'r':
		states.rim_enabled = 1 - states.rim_enabled;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_rim_enabled, states.rim_enabled);
		glUseProgram(0);
		fprintf(stdout, "^^^ Rim lighting: %s\n", states.rim_enabled ? "ON" : "OFF");
		glutPostRedisplay();
		break;
	case 'K': case 'k':
		states.dissolve_enabled = 1 - states.dissolve_enabled;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_dissolve_enabled, states.dissolve_enabled);
		glUseProgram(0);
		fprintf(stdout, "^^^ Dissolve: %s\n", states.dissolve_enabled ? "ON" : "OFF");
		glutPostRedisplay();
		break;
	case '+': case '=':
		states.dissolve_threshold += 0.05f;
		if (states.dissolve_threshold > 1.0f) states.dissolve_threshold = 1.0f;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1f(loc_dissolve_threshold, states.dissolve_threshold);
		glUseProgram(0);
		glutPostRedisplay();
		break;
	case '-': case '_':
		states.dissolve_threshold -= 0.05f;
		if (states.dissolve_threshold < 0.0f) states.dissolve_threshold = 0.0f;
		glUseProgram(h_ShaderProgram_PS);
		glUniform1f(loc_dissolve_threshold, states.dissolve_threshold);
		glUseProgram(0);
		glutPostRedisplay();
		break;
	default:
		break;
	}

}

int mouse_button = -1;
int prevx = 0, prevy = 0;
bool is_mouse_dragging = false;
void mouse(int button, int state, int x, int y) {
	if (button == GLUT_LEFT_BUTTON) {
		if (state == GLUT_DOWN) {
			mouse_button = button;
			prevx = x, prevy = y;
			is_mouse_dragging = true;
		}
		else if (state == GLUT_UP) {
			is_mouse_dragging = false;
			mouse_button = -1;
		}
	}
}

void motion(int x, int y) {
	if (!is_mouse_dragging || mouse_button != GLUT_LEFT_BUTTON) return;
	float sensitivity = 0.15f;
	float dx = (prevx - x) * sensitivity;
	float dy = (prevy - y) * sensitivity;

	prevx = x, prevy = y;
	glm::vec3 camera_right = glm::vec3(ViewMatrix[0][0], ViewMatrix[1][0], ViewMatrix[2][0]);
	glm::vec3 camera_up = glm::vec3(ViewMatrix[0][1], ViewMatrix[1][1], ViewMatrix[2][1]);
	ViewMatrix = glm::rotate(glm::mat4(1.0f), -dx * TO_RADIAN, camera_up) * ViewMatrix;
	ViewMatrix = glm::rotate(glm::mat4(1.0f), -dy * TO_RADIAN, camera_right) * ViewMatrix;
	glutPostRedisplay();
}

#define INITIAL_FOVY_RAD		35.0f * TO_RADIAN
#define MINIMUM_FOVY_RAD		5.0f * TO_RADIAN
#define MAXIMUM_FOVY_RAD		60.0f * TO_RADIAN
#define ZOOM_MULTIPLIER			1.02f
float zoom_factor;
float aspect_ratio; // set in reshape callback
void wheel(int wheel, int direction, int x, int y) {
	if (direction == -1) { // zoom out
		if (INITIAL_FOVY_RAD * zoom_factor * ZOOM_MULTIPLIER <= MAXIMUM_FOVY_RAD) {
			zoom_factor *= ZOOM_MULTIPLIER;
			ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 10.0f, 5000.0f);
			glutPostRedisplay();
		}
	}
	else { // zoom in
		if (INITIAL_FOVY_RAD * zoom_factor / ZOOM_MULTIPLIER >= MINIMUM_FOVY_RAD) {
			zoom_factor /= ZOOM_MULTIPLIER;
			ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 10.0f, 5000.0f);
			glutPostRedisplay();
		}
	}
}

void reshape(int width, int height) {
	glViewport(0, 0, width, height);
	aspect_ratio = (float)width / height;
	ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 10.0f, 5000.0f);
	glutPostRedisplay();
}

void cleanup(void) {
	glDeleteVertexArrays(1, &axes_VAO);
	glDeleteBuffers(1, &axes_VBO);
	glDeleteVertexArrays(1, &rectangle_VAO);
	glDeleteBuffers(1, &rectangle_VBO);
	glDeleteVertexArrays(1, &tiger_VAO);
	glDeleteBuffers(1, &tiger_VBO);
}

void register_callbacks(void) {
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutMouseFunc(mouse);
	glutMotionFunc(motion);
	glutMouseWheelFunc(wheel);
	glutReshapeFunc(reshape);
	glutTimerFunc(100, timer_scene, 0);
	glutCloseFunc(cleanup);
}

void prepare_shader_program(void) {
	ShaderInfo shader_info_simple[3] = {
		{ GL_VERTEX_SHADER, "Shaders/simple.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/simple.frag" },
		{ GL_NONE, NULL }
	};
	ShaderInfo shader_info_PS[3] = {
		{ GL_VERTEX_SHADER, "Shaders/Simple_Phong.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/Simple_Phong.frag" },
		{ GL_NONE, NULL }
	};

	h_ShaderProgram_simple = LoadShaders(shader_info_simple);
	loc_primitive_color_simple = glGetUniformLocation(h_ShaderProgram_simple, "u_primitive_color");
	loc_ModelViewProjectionMatrix_simple = glGetUniformLocation(h_ShaderProgram_simple, "u_ModelViewProjectionMatrix");

	h_ShaderProgram_PS = LoadShaders(shader_info_PS);
	loc_ModelViewProjectionMatrix_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewProjectionMatrix");
	loc_ModelViewMatrix_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewMatrix");
	loc_ModelViewMatrixInvTrans_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewMatrixInvTrans");

	loc_Light_Position = glGetUniformLocation(h_ShaderProgram_PS, "Light.Position");
	loc_Light_La = glGetUniformLocation(h_ShaderProgram_PS, "Light.La");
	loc_Light_L = glGetUniformLocation(h_ShaderProgram_PS, "Light.L");
	loc_Light_attenuation_factors = glGetUniformLocation(h_ShaderProgram_PS, "Light.light_attenuation_factors");
	loc_Light_Spot_direction = glGetUniformLocation(h_ShaderProgram_PS, "Light.Spot_direction");
	loc_Light_Spot_cutoff_angle = glGetUniformLocation(h_ShaderProgram_PS, "Light.Spot_cutoff_angle");
	loc_Light_Spot_exponent = glGetUniformLocation(h_ShaderProgram_PS, "Light.Spot_exponent");

	loc_Material_Ka = glGetUniformLocation(h_ShaderProgram_PS, "Material.Ka");
	loc_Material_Kd = glGetUniformLocation(h_ShaderProgram_PS, "Material.Kd");
	loc_Material_Ks = glGetUniformLocation(h_ShaderProgram_PS, "Material.Ks");
	loc_Material_Shininess = glGetUniformLocation(h_ShaderProgram_PS, "Material.Shininess");

	loc_use_halfway_vector = glGetUniformLocation(h_ShaderProgram_PS, "use_halfway_vector");
	loc_apply_spot_light = glGetUniformLocation(h_ShaderProgram_PS, "apply_spot_light");
	loc_apply_light_attenuation = glGetUniformLocation(h_ShaderProgram_PS, "apply_light_attenuation");

	loc_flag_texture_mapping = glGetUniformLocation(h_ShaderProgram_PS, "u_flag_texture_mapping");
	loc_base_texture = glGetUniformLocation(h_ShaderProgram_PS, "u_base_texture");
	loc_flip_v = glGetUniformLocation(h_ShaderProgram_PS, "u_flip_v");

	loc_alpha = glGetUniformLocation(h_ShaderProgram_PS, "u_alpha");

	loc_rim_enabled = glGetUniformLocation(h_ShaderProgram_PS, "u_rim_enabled");
	loc_rim_color = glGetUniformLocation(h_ShaderProgram_PS, "u_rim_color");

	loc_dissolve_enabled = glGetUniformLocation(h_ShaderProgram_PS, "u_dissolve_enabled");
	loc_dissolve_threshold = glGetUniformLocation(h_ShaderProgram_PS, "u_dissolve_threshold");
	loc_dissolve_edge_color = glGetUniformLocation(h_ShaderProgram_PS, "u_dissolve_edge_color");
}

void initialize_OpenGL(void) {
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_MULTISAMPLE);

	glCullFace(GL_BACK);
	glEnable(GL_CULL_FACE);

	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

	glUseProgram(h_ShaderProgram_PS);
	glUniform3f(loc_Light_La, 0.5f, 0.5f, 0.5f);
	glUniform4f(loc_Light_attenuation_factors, LIGHT_ATTENUATION_FACTORS);
	glUniform1f(loc_Light_Spot_cutoff_angle, LIGHT_SPOT_CUTOFF_ANGLE);
	glUniform1f(loc_Light_Spot_exponent, LIGHT_SPOT_EXPONENT);
	glUniform1i(loc_flag_texture_mapping, states.flag_texture_mapping);
	glUniform1f(loc_alpha, 1.0f);
	glUniform1i(loc_rim_enabled, 0.0f);
	glUniform3f(loc_rim_color, 0.2f, 0.6f, 1.0f);
	glUniform1i(loc_dissolve_enabled, 0.0f);
	glUniform1f(loc_dissolve_threshold, 0.0f);
	fprintf(stdout, "^^^ Using the reflection vector for specular reflection...\n");
	glUseProgram(0);

	states.light_geometry_space = LIGHT_IN_EC;
	states.use_spot_light_for_EC_light = 0;
	// If static, do this once after the shader program is prepared, and before rendering the scene.
	// You can move this light relative to the camera. 	
	glUseProgram(h_ShaderProgram_PS);
	glUniform3f(loc_Light_L, DIRECT_LIGHT_L_IN_EC);
	glUniform1i(loc_apply_spot_light, states.use_spot_light_for_EC_light);
	glm::vec4 Light_Position_EC = { LIGHT_POS_IN_EC, 1.0f };
	glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
	glUseProgram(0);
	fprintf(stdout, "^^^ The light is defined in EC.\n");

	ViewMatrix = glm::lookAt(glm::vec3(INITIAL_CAMERA_PRP), glm::vec3(INITIAL_CAMERA_VRP), glm::vec3(0.0f, 1.0f, 0.0f));
	zoom_factor = 1.0f;
}

void prepare_scene(void) {
	prepare_axes();
	prepare_floor();
	prepare_tiger();
	prepare_static_objects();
	prepare_dynamic_objects();
}

void initialize_renderer(void) {
	register_callbacks();
	prepare_shader_program();
	initialize_OpenGL();
	prepare_scene();
}

void initialize_glew(void) {
	GLenum error = glewInit();
	if (error != GLEW_OK) {
		fprintf(stderr, "Error: %s\n", glewGetErrorString(error));
		exit(-1);
	}
	fprintf(stdout, "*********************************************************\n");
	fprintf(stdout, " - GLEW version supported: %s\n", glewGetString(GLEW_VERSION));
	fprintf(stdout, " - OpenGL renderer: %s\n", glGetString(GL_RENDERER));
	fprintf(stdout, " - OpenGL version supported: %s\n", glGetString(GL_VERSION));
	fprintf(stdout, "*********************************************************\n\n");
}

void greetings(char* program_name, char messages[][256], int n_message_lines) {
	fprintf(stdout, "**************************************************************\n\n");
	fprintf(stdout, "  PROGRAM NAME: %s\n\n", program_name);
	fprintf(stdout, "    This program was coded for CSE4170 students\n");
	fprintf(stdout, "      of Dept. of Comp. Sci. & Eng., Sogang University.\n\n");

	for (int i = 0; i < n_message_lines; i++)
		fprintf(stdout, "%s\n", messages[i]);
	fprintf(stdout, "\n**************************************************************\n\n");

	initialize_glew();
}

#define N_MESSAGE_LINES 2
int main(int argc, char* argv[]) {
	char program_name[128] = "Sogang CSE4170/AIE4012 5.3.1.Tiger_Simple_Shading_PS_GLSL_Wheel_26_Single";
	char messages[N_MESSAGE_LINES][256] = { "    - Keys used: 'a', 'h', 'p', 'l, 'm', 'w', 'e', 'ESC'",  "    - Mouse wheel: scroll" };

	glutInit(&argc, argv);
	glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH | GLUT_MULTISAMPLE);
	glutInitWindowSize(1280, 1024);
	glutInitContextVersion(3, 2);
	glutInitContextProfile(GLUT_CORE_PROFILE);
	glutCreateWindow(program_name);

	greetings(program_name, messages, N_MESSAGE_LINES);
	initialize_renderer();

	glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
	glutMainLoop();
	return 1;
}