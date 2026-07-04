#define _CRT_SECURE_NO_WARNINGS
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <FreeImage/FreeImage.h>
#include <cmath>
#include "DynamicObjects.h"
#include "My_Shading.h"

GLuint wolf_texture, spider_texture;
extern GLint loc_base_texture;
extern GLint loc_flag_texture_mapping;
extern int g_texture_enabled;

static void set_material(Material_Parameters* m) {
	glUniform3f(loc_Material_Ka, m->ambient_color[0], m->ambient_color[1], m->ambient_color[2]);
	glUniform3f(loc_Material_Kd, m->diffuse_color[0], m->diffuse_color[1], m->diffuse_color[2]);
	glUniform3f(loc_Material_Ks, m->specular_color[0], m->specular_color[1], m->specular_color[2]);
	glUniform1f(loc_Material_Shininess, m->specular_exponent);
}

#define N_WOLF_FRAMES 17
GLuint wolf_VBO, wolf_VAO;
int wolf_n_triangles[N_WOLF_FRAMES];
int wolf_vertex_offset[N_WOLF_FRAMES];
GLfloat* wolf_vertices[N_WOLF_FRAMES];
int cur_frame_wolf = 0;
float wolf_path_t = 0.0f;
Material_Parameters material_wolf;

glm::vec3 wolf_circle_center = glm::vec3(-900.0f, 0.0f, -900.0f);
float wolf_circle_radius = 500.0f;
float wolf_path_angle = 0.0f;

void prepare_wolf(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, wolf_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float);
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_WOLF_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/wolf/wolf_%02d_vnt.geom", i);
		wolf_n_triangles[i] = read_geometry_vnt(&wolf_vertices[i], n_bytes_per_triangle, filename);
		wolf_n_total_triangles += wolf_n_triangles[i];
		if (i == 0) wolf_vertex_offset[i] = 0;
		else wolf_vertex_offset[i] = wolf_vertex_offset[i - 1] + 3 * wolf_n_triangles[i - 1];
	}

	glGenBuffers(1, &wolf_VBO);
	glBindBuffer(GL_ARRAY_BUFFER, wolf_VBO);
	glBufferData(GL_ARRAY_BUFFER, wolf_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);
	for (i = 0; i < N_WOLF_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, wolf_vertex_offset[i] * n_bytes_per_vertex, wolf_n_triangles[i] * n_bytes_per_triangle, wolf_vertices[i]);
	for (i = 0; i < N_WOLF_FRAMES; i++)
		free(wolf_vertices[i]);

	glGenVertexArrays(1, &wolf_VAO);
	glBindVertexArray(wolf_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, wolf_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(LOC_TEXCOORD, 2, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	material_wolf.ambient_color[0] = 0.5f;
	material_wolf.ambient_color[1] = 0.5f;
	material_wolf.ambient_color[2] = 0.5f;
	material_wolf.ambient_color[3] = 1.0f;

	material_wolf.diffuse_color[0] = 0.5f;
	material_wolf.diffuse_color[1] = 0.5f;
	material_wolf.diffuse_color[2] = 0.5f;
	material_wolf.diffuse_color[3] = 1.0f;

	material_wolf.specular_color[0] = 0.005f;
	material_wolf.specular_color[1] = 0.005f;
	material_wolf.specular_color[2] = 0.005f;
	material_wolf.specular_color[3] = 1.0f;

	material_wolf.specular_exponent = 5.334717f;

	material_wolf.emissive_color[0] = 0.0f;
	material_wolf.emissive_color[1] = 0.0f;
	material_wolf.emissive_color[2] = 0.0f;
	material_wolf.emissive_color[3] = 1.0f;

	glGenTextures(1, &wolf_texture);

	glBindTexture(GL_TEXTURE_2D, wolf_texture);

	My_glTexImage2D_from_file("Data/dynamic_objects/wolf/Wolf_Body.jpg");

	glGenerateMipmap(GL_TEXTURE_2D);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBindTexture(GL_TEXTURE_2D, 0);
}

void draw_wolf(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(wolf_VAO);
	glDrawArrays(GL_TRIANGLES, wolf_vertex_offset[cur_frame_wolf], 3 * wolf_n_triangles[cur_frame_wolf]);
	glBindVertexArray(0);
}

#define N_SPIDER_FRAMES 16
GLuint spider_VBO, spider_VAO;
int spider_n_triangles[N_SPIDER_FRAMES];
int spider_vertex_offset[N_SPIDER_FRAMES];
GLfloat* spider_vertices[N_SPIDER_FRAMES];
int cur_frame_spider = 0;
float spider_path_t = 0.0f;
Material_Parameters material_spider;

glm::vec3 spider_fig8_center = glm::vec3(1000.0f, 0.0f, -200.0f);
float spider_path_amplitude = 400.0f;
float spider_path_angle = 0.0f;

void prepare_spider(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, spider_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float);
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_SPIDER_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/spider/spider_vnt_%d%d.geom", i / 10, i % 10);
		spider_n_triangles[i] = read_geometry_vnt(&spider_vertices[i], n_bytes_per_triangle, filename);
		spider_n_total_triangles += spider_n_triangles[i];
		if (i == 0) spider_vertex_offset[i] = 0;
		else spider_vertex_offset[i] = spider_vertex_offset[i - 1] + 3 * spider_n_triangles[i - 1];
	}

	glGenBuffers(1, &spider_VBO);
	glBindBuffer(GL_ARRAY_BUFFER, spider_VBO);
	glBufferData(GL_ARRAY_BUFFER, spider_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);
	for (i = 0; i < N_SPIDER_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, spider_vertex_offset[i] * n_bytes_per_vertex, spider_n_triangles[i] * n_bytes_per_triangle, spider_vertices[i]);
	for (i = 0; i < N_SPIDER_FRAMES; i++) free(spider_vertices[i]);

	glGenVertexArrays(1, &spider_VAO);
	glBindVertexArray(spider_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, spider_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(LOC_TEXCOORD, 2, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	material_spider.ambient_color[0] = 0.5f;
	material_spider.ambient_color[1] = 0.5f;
	material_spider.ambient_color[2] = 0.5f;
	material_spider.ambient_color[3] = 1.0f;

	material_spider.diffuse_color[0] = 0.9f;
	material_spider.diffuse_color[1] = 0.5f;
	material_spider.diffuse_color[2] = 0.1f;
	material_spider.diffuse_color[3] = 1.0f;

	material_spider.specular_color[0] = 0.5f;
	material_spider.specular_color[1] = 0.5f;
	material_spider.specular_color[2] = 0.5f;
	material_spider.specular_color[3] = 1.0f;

	material_spider.specular_exponent = 11.334717f;

	material_spider.emissive_color[0] = 0.0f;
	material_spider.emissive_color[1] = 0.0f;
	material_spider.emissive_color[2] = 0.0f;
	material_spider.emissive_color[3] = 1.0f;

	glGenTextures(1, &spider_texture);

	glBindTexture(GL_TEXTURE_2D, spider_texture);

	My_glTexImage2D_from_file("Data/dynamic_objects/spider/Spinnen_Bein_tex.jpg");

	glGenerateMipmap(GL_TEXTURE_2D);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glBindTexture(GL_TEXTURE_2D, 0);
}

void draw_spider(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(spider_VAO);
	glDrawArrays(GL_TRIANGLES, spider_vertex_offset[cur_frame_spider], 3 * spider_n_triangles[cur_frame_spider]);
	glBindVertexArray(0);
}

void prepare_dynamic_objects(void) {
	prepare_wolf();
	prepare_spider();
}

void draw_dynamic_objects(void) {
	glUseProgram(h_ShaderProgram_PS);
	glUniform1i(loc_flag_texture_mapping, g_texture_enabled);

	float wolf_current_angle = wolf_path_angle;
	glm::vec3 wolf_position = wolf_circle_center + glm::vec3(wolf_circle_radius * cosf(wolf_current_angle), 0.0f, wolf_circle_radius * sinf(wolf_current_angle));
	float wolf_velocity_x = -wolf_circle_radius * sinf(wolf_current_angle);
	float wolf_velocity_z = wolf_circle_radius * cosf(wolf_current_angle);
	float wolf_heading_yaw = atan2f(-wolf_velocity_z, wolf_velocity_x);
	set_material(&material_wolf);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, wolf_texture);
	glUniform1i(loc_base_texture, 0);
	ModelViewMatrix = glm::translate(ViewMatrix, wolf_position);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, wolf_heading_yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(300.0f, 300.0f, 300.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_wolf();


	float spider_current_angle = spider_path_angle;
	glm::vec3 spider_position = spider_fig8_center + glm::vec3(spider_path_amplitude * sinf(spider_current_angle), 0.0f, spider_path_amplitude * sinf(spider_current_angle) * cosf(spider_current_angle));
	float spider_velocity_x = spider_path_amplitude * cosf(spider_current_angle);
	float spider_velocity_z = spider_path_amplitude * cosf(2.0f * spider_current_angle);
	float spider_heading_yaw = atan2f(-spider_velocity_z, spider_velocity_x);
	set_material(&material_spider);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, spider_texture);
	glUniform1i(loc_base_texture, 0);
	ModelViewMatrix = glm::translate(ViewMatrix, spider_position);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, spider_heading_yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(100.0f, -100.0f, 100.0f));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
	glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
	draw_spider();

	glBindTexture(GL_TEXTURE_2D, 0);
	glUseProgram(0);
}


void update_dynamic_frames(void) {
	cur_frame_wolf = (cur_frame_wolf + 1) % N_WOLF_FRAMES;
	cur_frame_spider = (cur_frame_spider + 1) % N_SPIDER_FRAMES;

	wolf_path_angle += 0.04f;
	spider_path_angle += 0.05f;
	if (wolf_path_angle > 6.2831853f) wolf_path_angle -= 6.2831853f;
	if (spider_path_angle > 6.2831853f) spider_path_angle -= 6.2831853f;
}