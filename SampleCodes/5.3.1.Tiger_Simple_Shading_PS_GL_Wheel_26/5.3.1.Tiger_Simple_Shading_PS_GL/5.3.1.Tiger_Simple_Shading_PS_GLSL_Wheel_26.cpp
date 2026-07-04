#pragma warning(disable : 4996)

#include <stdio.h>
#include <stdlib.h>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include "Shaders/LoadShaders.h"
 
#define TO_RADIAN 0.01745329252f  
#define TO_DEGREE 57.295779513f
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))

#define INITIAL_CAMERA_POS 350.0f, 350.0f, 350.0f

#define LIGHT_IN_EC 0
#define LIGHT_IN_WC 1
#define LIGHT_IN_MC 2

#define LIGHT_POS_IN_MC_MOVING_TIGER 0.0f, 0.0f, 15.0f
#define LIGHT_POS_IN_WC 150.0f, 250.0f, -250.0f
#define LIGHT_POS_IN_EC -200.0f, 150.0f, -500.0f

#define LIGHT_GEOMETRY_SPACE LIGHT_IN_EC

#define LOC_POSITION 0
#define LOC_NORMAL 1

GLuint h_ShaderProgram_simple, h_ShaderProgram_PS; // handles to shader programs

// for simple shaders
GLint loc_ModelViewProjectionMatrix_simple, loc_primitive_color_simple;

// for Simple Phone Shading shaders
GLint loc_ModelViewProjectionMatrix_PS, loc_ModelViewMatrix_PS, loc_ModelViewMatrixInvTrans_PS;
GLint loc_Light_Position, loc_Light_La, loc_Light_L;
GLint loc_Material_Ka, loc_Material_Kd, loc_Material_Ks, loc_Material_Shininess;
GLint loc_use_halfway_vector;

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
	int light_geometry_space{ LIGHT_GEOMETRY_SPACE };
};
States states;

// axes object
GLuint axes_VBO, axes_VAO;
GLfloat axes_vertices[6][3] = {
	{ 0.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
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
 GLfloat rectangle_vertices[12][3] = {  // vertices enumerated counterclockwise
	 { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f },
	 { 1.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f },
	 { 1.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f }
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
	 glVertexAttribPointer(LOC_POSITION, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), BUFFER_OFFSET(0));
	 glEnableVertexAttribArray(0);
	 glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), BUFFER_OFFSET(3 * sizeof(float)));
	 glEnableVertexAttribArray(1);

	 glBindBuffer(GL_ARRAY_BUFFER, 0);
	 glBindVertexArray(0);
 }

 void set_material_floor(void) {
	 glUniform3f(loc_Material_Ka, 0.0f, 0.05f, 0.0f);
	 glUniform3f(loc_Material_Kd, 0.4f, 0.5f, 0.4f);
	 glUniform3f(loc_Material_Ks, 0.04f, 0.7f, 0.04f);
	 glUniform1f(loc_Material_Shininess, 2.5f); // [0.0, 128.0]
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
GLfloat *tiger_vertices[N_TIGER_FRAMES];

int read_geometry(GLfloat **object, int bytes_per_primitive, char *filename) {
	int n_triangles;
	FILE *fp;

	// fprintf(stdout, "Reading geometry from the geometry file %s...\n", filename);
	fp = fopen(filename, "rb");
	if (fp == NULL){
		fprintf(stderr, "Cannot open the object file %s ...", filename);
		return -1;
	}
	fread(&n_triangles, sizeof(int), 1, fp);
	*object = (float *)malloc(n_triangles*bytes_per_primitive);
	if (*object == NULL){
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
	glBufferData(GL_ARRAY_BUFFER, tiger_n_total_triangles*n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_TIGER_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, tiger_vertex_offset[i] * n_bytes_per_vertex,
		tiger_n_triangles[i] * n_bytes_per_triangle, tiger_vertices[i]);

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

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_tiger(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(tiger_VAO);
	glDrawArrays(GL_TRIANGLES, tiger_vertex_offset[states.cur_frame_tiger], 
		3 * tiger_n_triangles[states.cur_frame_tiger]);
	glBindVertexArray(0);
}

// callbacks
void display(void) {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	// Draw the WC axes.
	glUseProgram(h_ShaderProgram_simple);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	ModelViewMatrix = glm::scale(ViewMatrix, glm::vec3(50.0f, 50.0f, 50.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glLineWidth(2.0f);
 	draw_axes();
	glLineWidth(1.0f);
	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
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
		if (states.polygon_fill_mode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glUseProgram(0);
	}

	if (states.light_geometry_space == LIGHT_IN_WC) {
		// Draw the light position in MC.
		glUseProgram(h_ShaderProgram_simple);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		ModelViewMatrix = glm::translate(ViewMatrix, glm::vec3(LIGHT_POS_IN_WC));
		ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(10.0f, 10.0f, 10.0f));
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glLineWidth(2.0f);
		draw_axes();
		glLineWidth(1.0f);
		if (states.polygon_fill_mode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glUseProgram(0);
	}

	glUseProgram(h_ShaderProgram_PS);
	// Draw the first tiger with full shading.	
	set_material_tiger(1, 1, 1);
	ModelViewMatrix = glm::rotate(ViewMatrix, -states.rotation_angle_tiger * TO_RADIAN, 
		glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(200.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));

	if (states.light_geometry_space == LIGHT_IN_MC) {
		glm::vec4 Light_Position = { LIGHT_POS_IN_MC_MOVING_TIGER, 1.0f };
		glm::vec4 Light_Position_EC = ModelViewMatrix * Light_Position;
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
	}

	glUseProgram(h_ShaderProgram_PS);
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_tiger();  
	glUseProgram(0);

	if (states.light_geometry_space == LIGHT_IN_MC) {
		// Draw the light position in MC.
		glUseProgram(h_ShaderProgram_simple);
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		ModelViewProjectionMatrix = glm::translate(ModelViewProjectionMatrix, 
			glm::vec3(LIGHT_POS_IN_MC_MOVING_TIGER));
		ModelViewProjectionMatrix = glm::scale(ModelViewProjectionMatrix, glm::vec3(10.0f, 10.0f, 10.0f));
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glLineWidth(2.0f);
		draw_axes();
		glLineWidth(1.0f);
		if (states.polygon_fill_mode)
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glUseProgram(0);
	}

	glUseProgram(h_ShaderProgram_PS);
	// Draw the second tiger with ambient shading only. 	
 	set_material_tiger(1, 0, 0);
	int next_rotation_angle_tiger = (states.rotation_angle_tiger + 90) % 360;
 	ModelViewMatrix = glm::rotate(ViewMatrix, -next_rotation_angle_tiger *TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(200.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f*TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_tiger();  

	// Draw the second tiger with diffuse shading only. 
	set_material_tiger(0, 1, 0);
	next_rotation_angle_tiger = (states.rotation_angle_tiger + 180) % 360;
	ModelViewMatrix = glm::rotate(ViewMatrix, -next_rotation_angle_tiger*TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(200.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_tiger();  

	// Draw the second tiger with specular shading only. 
	set_material_tiger(0, 0, 1);
	next_rotation_angle_tiger = (states.rotation_angle_tiger + 270) % 360;
	ModelViewMatrix = glm::rotate(ViewMatrix, -next_rotation_angle_tiger * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(200.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_tiger();  
	glUseProgram(0);

	// Draw the tiger in its MC.
	glUseProgram(h_ShaderProgram_simple);
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	set_material_tiger(1, 1, 1);
	ModelViewProjectionMatrix = ProjectionMatrix * ViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_simple, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniform3f(loc_primitive_color_simple, 1.0f, 1.0f, 0.0f);
	draw_tiger();
	if (states.polygon_fill_mode)
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	else
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glUseProgram(0);

	// Draw the floor.
	glUseProgram(h_ShaderProgram_PS);
	set_material_floor();
	ModelViewMatrix = glm::translate(ViewMatrix, glm::vec3(-250.0f, 0.0f, 250.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(500.0f, 500.0f, 500.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_floor();
	glUseProgram(0);
	glutSwapBuffers();
}

void timer_scene(int value) {
	static unsigned int _timestamp_scene = 0;
	states.cur_frame_tiger = _timestamp_scene % N_TIGER_FRAMES;
	states.rotation_angle_tiger = _timestamp_scene % 360;
	glutPostRedisplay();
	if (states.animation_mode) {
		_timestamp_scene++;
		glutTimerFunc(100, timer_scene, 0);
	}
}

void keyboard(unsigned char key, int x, int y) {
	switch (key) {
	case 27: // ESC key
		glutLeaveMainLoop(); // Incur destuction callback for cleanups
		break;
	case 'a':
		states.animation_mode = 1 - states.animation_mode;
		if (states.animation_mode) {
			glutTimerFunc(100, timer_scene, 0);
		}
		break;
	case 'p':
		states.polygon_fill_mode = 1 - states.polygon_fill_mode;
		if (states.polygon_fill_mode)  
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		else 
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		glutPostRedisplay();
		break;
	case 'h':
		states.use_halfway_vector = 1 - states.use_halfway_vector;
		if (states.use_halfway_vector) 
			fprintf(stdout, "^^^ Using the halfway vector for specular reflection...\n");
		else 
			fprintf(stdout, "^^^ Using the reflection vector for specular reflection...\n");
		glUseProgram(h_ShaderProgram_PS);
		glUniform1i(loc_use_halfway_vector, states.use_halfway_vector);
		glUseProgram(0);
		glutPostRedisplay();
		break;
	case 'l':
		states.light_geometry_space = (states.light_geometry_space + 1) % 3;
		if (states.light_geometry_space == LIGHT_IN_EC) {
			glUseProgram(h_ShaderProgram_PS);
			glm::vec4 Light_Position_EC = { LIGHT_POS_IN_EC, 1.0f };
			glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
			glUseProgram(0);
			fprintf(stdout, "^^^ The light is defined in EC.\n");
		}
		else if (states.light_geometry_space == LIGHT_IN_WC) {
			glUseProgram(h_ShaderProgram_PS);
			glm::vec4 Light_Position = { LIGHT_POS_IN_WC, 1.0f };
			glm::vec4 Light_Position_EC = ViewMatrix * Light_Position;
			glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
			glUseProgram(0);
			fprintf(stdout, "^^^ The light is defined in WC.\n");
		}
		else {
			// The moving light in MC is updated in display callback, so do nothing here.	
			fprintf(stdout, "^^^ The light is defined in MC.\n");
		}
		glutPostRedisplay();
		break;
	}
}

#define INITIAL_FOVY_RAD		45.0f * TO_RADIAN
#define MINIMUM_FOVY_RAD		10.0f * TO_RADIAN
#define MAXIMUM_FOVY_RAD		90.0f * TO_RADIAN
#define ZOOM_MULTIPLIER			1.02f
float  zoom_factor;
float aspect_ratio; // set in reshape callback
void wheel(int wheel, int direction, int x, int y) {
	if (direction == -1) { // zoom out
		if (INITIAL_FOVY_RAD * zoom_factor * ZOOM_MULTIPLIER <= MAXIMUM_FOVY_RAD) {
			zoom_factor *= ZOOM_MULTIPLIER;
			ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 200.0f, 1000.0f);
			glutPostRedisplay();
		}
	}
	else { // zoom in
		if (INITIAL_FOVY_RAD * zoom_factor / ZOOM_MULTIPLIER >= MINIMUM_FOVY_RAD) {
			zoom_factor /= ZOOM_MULTIPLIER;
			ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 200.0f, 1000.0f);
			glutPostRedisplay();
		}
	}
}

void reshape(int width, int height) {
	glViewport(0, 0, width, height);
	aspect_ratio = (float) width / height;
	ProjectionMatrix = glm::perspective(zoom_factor * INITIAL_FOVY_RAD, aspect_ratio, 200.0f, 1000.0f);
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
	loc_ModelViewProjectionMatrix_simple = glGetUniformLocation(h_ShaderProgram_simple, 
		"u_ModelViewProjectionMatrix");

	h_ShaderProgram_PS = LoadShaders(shader_info_PS);
	loc_ModelViewProjectionMatrix_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewProjectionMatrix");
	loc_ModelViewMatrix_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewMatrix");
	loc_ModelViewMatrixInvTrans_PS = glGetUniformLocation(h_ShaderProgram_PS, "ModelViewMatrixInvTrans");

	loc_Light_Position = glGetUniformLocation(h_ShaderProgram_PS, "Light.Position");
	loc_Light_La = glGetUniformLocation(h_ShaderProgram_PS, "Light.La");
	loc_Light_L = glGetUniformLocation(h_ShaderProgram_PS, "Light.L");

	loc_Material_Ka = glGetUniformLocation(h_ShaderProgram_PS, "Material.Ka");
	loc_Material_Kd = glGetUniformLocation(h_ShaderProgram_PS, "Material.Kd");
	loc_Material_Ks = glGetUniformLocation(h_ShaderProgram_PS, "Material.Ks");
	loc_Material_Shininess = glGetUniformLocation(h_ShaderProgram_PS, "Material.Shininess");

	loc_use_halfway_vector = glGetUniformLocation(h_ShaderProgram_PS, "use_halfway_vector");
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

	if (states.light_geometry_space == LIGHT_IN_EC) {
		// If static, do this once after the shader program is prepared, and before rendering the scene.
		// You can move this light relative to the camera. 	
		glUseProgram(h_ShaderProgram_PS);
		glm::vec4 Light_Position_EC = { LIGHT_POS_IN_EC, 1.0f };
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
		glUseProgram(0);
		fprintf(stdout, "^^^ The light is defined in EC.\n");
	}

	ViewMatrix = glm::lookAt(glm::vec3(INITIAL_CAMERA_POS), glm::vec3(0.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 1.0f, 0.0f));
	if (states.light_geometry_space == LIGHT_IN_WC) {
		// Do this whenever the view matrix is changed, and before rendering the scene.	
		glUseProgram(h_ShaderProgram_PS);
		glm::vec4 Light_Position = { LIGHT_POS_IN_WC, 1.0f };
		glm::vec4 Light_Position_EC = ViewMatrix * Light_Position;
		glUniform4fv(loc_Light_Position, 1, &Light_Position_EC[0]);
		glUseProgram(0);
		fprintf(stdout, "^^^ The light is defined in WC.\n");
	}

	glUseProgram(h_ShaderProgram_PS);
	glUniform3f(loc_Light_La, 0.5f, 0.5f, 0.5f);
	glUniform3f(loc_Light_L, 1.0f, 1.0f, 1.0f);

	fprintf(stdout, "^^^ Using the reflection vector for specular reflection...\n");
	states.use_halfway_vector = 0;
	glUniform1i(loc_use_halfway_vector, states.use_halfway_vector);
	glUseProgram(0);

	zoom_factor = 1.0f;
}

void prepare_scene(void) {
	prepare_axes();
	prepare_floor();
	prepare_tiger();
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

void greetings(char *program_name, char messages[][256], int n_message_lines) {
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
int main(int argc, char *argv[]) {
	char program_name[128] = "Sogang CSE4170/AIE4012 5.3.1.Tiger_Simple_Shading_PS_GLSL_Wheel_26";
	char messages[N_MESSAGE_LINES][256] = { "    - Keys used: 'a', 'h', 'p', 'l, 'ESC'",  "    - Mouse wheel: scroll" };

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