#define _CRT_SECURE_NO_WARNINGS

#include <glm/gtc/matrix_transform.hpp>
#include "StaticObjects.h"

/********* Ironman object *********/
GLuint ironman_VBO = 0, ironman_VAO = 0;
int ironman_n_triangles = 0;
GLfloat* ironman_vertices = NULL;

float ironman_model_scale = 150.0f;
PathTransform ironman_transform = { glm::vec3(4319.149414f, -3276.831787f, 0.0f), 143.0f, 0.0f, false };

namespace ironman_camera {
	float follow_dist = 1500.0f, follow_height = 2000.0f;
	float forward_look_offset = 300.0f, height_look_offset = 800.0f;
}

void prepare_ironman(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, ironman_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/ironman_vnt.geom");
	ironman_n_triangles = read_geometry_vnt(&ironman_vertices, n_bytes_per_triangle, filename);
	// Assume all geometry files are effective
	ironman_n_total_triangles += ironman_n_triangles;

	// Initialize vertex buffer object
	glGenBuffers(1, &ironman_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, ironman_VBO);
	glBufferData(GL_ARRAY_BUFFER, ironman_n_total_triangles * 3 * n_bytes_per_vertex, ironman_vertices, GL_STATIC_DRAW);

	// As the geometry data exists now in graphics memory
	free(ironman_vertices);

	// Initialize vertex array object
	glGenVertexArrays(1, &ironman_VAO);
	glBindVertexArray(ironman_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, ironman_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_ironman(void) {
	glBindVertexArray(ironman_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * ironman_n_triangles);
	glBindVertexArray(0);
}

void update_ironman_camera(void) {
	Camera* pCamera;
	glm::vec3 camera_pos;
	glm::vec3 n_axis, u_axis, v_axis;
	float yaw_rad = ironman_transform.yaw_angle * TO_RADIAN;
	float pitch_rad = ironman_transform.pitch_angle * TO_RADIAN;

	// View third person ironman view
	pCamera = &camera_info[Camera_m];

	glm::vec3 path_front;
	path_front.x = cosf(yaw_rad) * cosf(pitch_rad);
	path_front.y = sinf(yaw_rad) * cosf(pitch_rad);
	path_front.z = sinf(pitch_rad);
	path_front = glm::normalize(path_front);

	glm::vec3 world_up = glm::vec3(0.0f, 0.0f, 1.0f);
	camera_pos = ironman_transform.pos - (path_front * ironman_camera::follow_dist) + (world_up * ironman_camera::follow_height);
	glm::vec3 look_target = ironman_transform.pos + (path_front * ironman_camera::forward_look_offset) + (world_up * ironman_camera::height_look_offset);

	n_axis = glm::normalize(camera_pos - look_target);
	u_axis = glm::normalize(glm::cross(glm::vec3(0.0f, 0.0f, 1.0f), n_axis));
	v_axis = glm::normalize(glm::cross(n_axis, u_axis));

	pCamera->pos[0] = camera_pos.x; pCamera->pos[1] = camera_pos.y; pCamera->pos[2] = camera_pos.z;
	pCamera->uaxis[0] = u_axis.x; pCamera->uaxis[1] = u_axis.y; pCamera->uaxis[2] = u_axis.z;
	pCamera->vaxis[0] = v_axis.x; pCamera->vaxis[1] = v_axis.y; pCamera->vaxis[2] = v_axis.z;
	pCamera->naxis[0] = n_axis.x; pCamera->naxis[1] = n_axis.y; pCamera->naxis[2] = n_axis.z;

	if (current_camera_index == Camera_m)
		set_current_camera(current_camera_index);
}

PathTransform* get_ironman_path_transform(void) {
	return &ironman_transform;
}

/********* Tank object *********/
GLuint tank_VBO = 0, tank_VAO = 0;
int tank_n_triangles = 0;
GLfloat* tank_vertices = NULL;

float tank_model_scale = 120.0f;
PathTransform tank_transform = { glm::vec3(4500.201660f, -2400.119385f, 1700.0f) , 0.0f, 0.0f, false };

void prepare_tank(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, tank_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/tank_vnt.geom");
	tank_n_triangles = read_geometry_vnt(&tank_vertices, n_bytes_per_triangle, filename);
	// Assume all geometry files are effective
	tank_n_total_triangles += tank_n_triangles;

	// Initialize vertex buffer object
	glGenBuffers(1, &tank_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, tank_VBO);
	glBufferData(GL_ARRAY_BUFFER, tank_n_total_triangles * 3 * n_bytes_per_vertex, tank_vertices, GL_STATIC_DRAW);

	// As the geometry data exists now in graphics memory
	free(tank_vertices);

	// Initialize vertex array object
	glGenVertexArrays(1, &tank_VAO);
	glBindVertexArray(tank_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, tank_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_tank(void) {
	glBindVertexArray(tank_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * tank_n_triangles);
	glBindVertexArray(0);
}

PathTransform* get_tank_path_transform(void) {
	return &tank_transform;
}

/********* Optimus object *********/
GLuint optimus_VBO = 0, optimus_VAO = 0;
int optimus_n_triangles = 0;
GLfloat* optimus_vertices = NULL;

float optimus_model_scale = 5.0f;
PathTransform optimus_transform = { glm::vec3(5588.010254f, 100.0f, 0.0f) , 0.0f, 0.0f, false };

void prepare_optimus(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, optimus_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/optimus_vnt.geom");
	optimus_n_triangles = read_geometry_vnt(&optimus_vertices, n_bytes_per_triangle, filename);
	// Assume all geometry files are effective
	optimus_n_total_triangles += optimus_n_triangles;

	// Initialize vertex buffer object
	glGenBuffers(1, &optimus_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, optimus_VBO);
	glBufferData(GL_ARRAY_BUFFER, optimus_n_total_triangles * 3 * n_bytes_per_vertex, optimus_vertices, GL_STATIC_DRAW);

	// As the geometry data exists now in graphics memory
	free(optimus_vertices);

	// Initialize vertex array object
	glGenVertexArrays(1, &optimus_VAO);
	glBindVertexArray(optimus_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, optimus_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_optimus(void) {
	glBindVertexArray(optimus_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * optimus_n_triangles);
	glBindVertexArray(0);
}

PathTransform* get_optimus_path_transform(void) {
	return &optimus_transform;
}

/********* Godzilla object *********/
GLuint godzilla_VBO = 0, godzilla_VAO = 0;
int godzilla_n_triangles = 0;
GLfloat* godzilla_vertices = NULL;

float godzilla_model_scale = 40.0f;
PathTransform godzilla_transform = { glm::vec3(-3847.160400f, -1595.212402f, 0.0f) , 0.0f, 0.0f, false };

void prepare_godzilla(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, godzilla_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/godzilla_vnt.geom");
	godzilla_n_triangles = read_geometry_vnt(&godzilla_vertices, n_bytes_per_triangle, filename);
	// Assume all geometry files are effective
	godzilla_n_total_triangles += godzilla_n_triangles;

	// Initialize vertex buffer object
	glGenBuffers(1, &godzilla_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, godzilla_VBO);
	glBufferData(GL_ARRAY_BUFFER, godzilla_n_total_triangles * 3 * n_bytes_per_vertex, godzilla_vertices, GL_STATIC_DRAW);

	// As the geometry data exists now in graphics memory
	free(godzilla_vertices);

	// Initialize vertex array object
	glGenVertexArrays(1, &godzilla_VAO);
	glBindVertexArray(godzilla_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, godzilla_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_godzilla(void) {
	glBindVertexArray(godzilla_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * godzilla_n_triangles);
	glBindVertexArray(0);
}

PathTransform* get_godzilla_path_transform(void) {
	return &godzilla_transform;
}

/********* Dragon object *********/
GLuint dragon_VBO = 0, dragon_VAO = 0;
int dragon_n_triangles = 0;
GLfloat* dragon_vertices = NULL;

float dragon_model_scale = 20.0f;
PathTransform dragon_transform = { glm::vec3(-806.116882, 1903.152100, 1890.0f) , 0.0f, 0.0f, false };

void prepare_dragon(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, dragon_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/dragon_vnt.geom");
	dragon_n_triangles = read_geometry_vnt(&dragon_vertices, n_bytes_per_triangle, filename);
	// Assume all geometry files are effective
	dragon_n_total_triangles += dragon_n_triangles;

	// Initialize vertex buffer object
	glGenBuffers(1, &dragon_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, dragon_VBO);
	glBufferData(GL_ARRAY_BUFFER, dragon_n_total_triangles * 3 * n_bytes_per_vertex, dragon_vertices, GL_STATIC_DRAW);

	// As the geometry data exists now in graphics memory
	free(dragon_vertices);

	// Initialize vertex array object
	glGenVertexArrays(1, &dragon_VAO);
	glBindVertexArray(dragon_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, dragon_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_dragon(void) {
	glBindVertexArray(dragon_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * dragon_n_triangles);
	glBindVertexArray(0);
}

PathTransform* get_dragon_path_transform(void) {
	return &dragon_transform;
}

/********* Prepare and draw *********/
void prepare_static_objects(void) {
	prepare_ironman();
	prepare_tank();
	prepare_optimus();
	prepare_godzilla();
	prepare_dragon();
}

void draw_static_objects(void) {
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glUseProgram(h_ShaderProgram_simple);
	glUniform3f(loc_primitive_color, 1.0f, 1.0f, 0.0f);
	
	ModelViewMatrix = glm::translate(ViewMatrix, ironman_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, ironman_transform.yaw_angle * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(150.0f, 150.0f, 150.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_ironman();
	
	ModelViewMatrix = glm::translate(ViewMatrix, tank_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -113.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(tank_model_scale, tank_model_scale, tank_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_tank();
	
	ModelViewMatrix = glm::translate(ViewMatrix, optimus_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 20.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(-optimus_model_scale, optimus_model_scale, optimus_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_optimus();
	
	ModelViewMatrix = glm::translate(ViewMatrix, godzilla_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(godzilla_model_scale, godzilla_model_scale, godzilla_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_godzilla();
	
	ModelViewMatrix = glm::translate(ViewMatrix, dragon_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -30.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(dragon_model_scale, dragon_model_scale, dragon_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_dragon();

	glUseProgram(0);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}