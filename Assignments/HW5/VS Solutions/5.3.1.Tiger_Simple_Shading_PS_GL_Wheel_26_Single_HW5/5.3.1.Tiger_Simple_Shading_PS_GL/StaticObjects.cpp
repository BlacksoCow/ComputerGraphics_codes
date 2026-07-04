#define _CRT_SECURE_NO_WARNINGS
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include "StaticObjects.h"
#include "My_Shading.h"

extern GLint loc_flag_texture_mapping;
extern GLint loc_base_texture;
extern int g_texture_enabled;

GLuint ironman_VBO, ironman_VAO, ironman_texture;
int ironman_n_triangles;
GLfloat* ironman_vertices;
Material_Parameters material_ironman;

void prepare_ironman(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, ironman_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float);
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/ironman_vnt.geom");
	ironman_n_triangles = read_geometry_vnt(&ironman_vertices, n_bytes_per_triangle, filename);
	ironman_n_total_triangles += ironman_n_triangles;

	glGenBuffers(1, &ironman_VBO);
	glBindBuffer(GL_ARRAY_BUFFER, ironman_VBO);
	glBufferData(GL_ARRAY_BUFFER, ironman_n_total_triangles * 3 * n_bytes_per_vertex, ironman_vertices, GL_STATIC_DRAW);
	free(ironman_vertices);

	glGenVertexArrays(1, &ironman_VAO);
	glBindVertexArray(ironman_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, ironman_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(LOC_TEXCOORD, 2, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	material_ironman.ambient_color[0] = 0.4f;
	material_ironman.ambient_color[1] = 0.4f;
	material_ironman.ambient_color[2] = 0.4f;
	material_ironman.ambient_color[3] = 1.0f;

	material_ironman.diffuse_color[0] = 0.900000f;
	material_ironman.diffuse_color[1] = 0.200000f;
	material_ironman.diffuse_color[2] = 0.200000f;
	material_ironman.diffuse_color[3] = 1.0f;

	material_ironman.specular_color[0] = 1.0f;
	material_ironman.specular_color[1] = 1.0f;
	material_ironman.specular_color[2] = 1.0f;
	material_ironman.specular_color[3] = 1.0f;

	material_ironman.specular_exponent = 52.334717f;

	material_ironman.emissive_color[0] = 0.000000f;
	material_ironman.emissive_color[1] = 0.000000f;
	material_ironman.emissive_color[2] = 0.000000f;
	material_ironman.emissive_color[3] = 1.0f;

	glGenTextures(1, &ironman_texture);
	glBindTexture(GL_TEXTURE_2D, ironman_texture);
	My_glTexImage2D_from_file("Data/static_objects/Ironman_Body.png");
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void draw_ironman(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(ironman_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * ironman_n_triangles);
	glBindVertexArray(0);
}


GLuint tank_VBO, tank_VAO, tank_texture;
int tank_n_triangles;
GLfloat* tank_vertices;
Material_Parameters material_tank;

void prepare_tank(void) {
	int n_bytes_per_vertex, n_bytes_per_triangle, tank_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float);
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	sprintf(filename, "Data/static_objects/tank_vnt.geom");
	tank_n_triangles = read_geometry_vnt(&tank_vertices, n_bytes_per_triangle, filename);
	tank_n_total_triangles += tank_n_triangles;

	glGenBuffers(1, &tank_VBO);
	glBindBuffer(GL_ARRAY_BUFFER, tank_VBO);
	glBufferData(GL_ARRAY_BUFFER, tank_n_total_triangles * 3 * n_bytes_per_vertex, tank_vertices, GL_STATIC_DRAW);
	free(tank_vertices);

	glGenVertexArrays(1, &tank_VAO);
	glBindVertexArray(tank_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, tank_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(LOC_NORMAL, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(LOC_TEXCOORD, 2, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(6 * sizeof(float)));
	glEnableVertexAttribArray(2);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);

	material_tank.ambient_color[0] = 0.0f;
	material_tank.ambient_color[1] = 0.0f;
	material_tank.ambient_color[2] = 0.0f;
	material_tank.ambient_color[3] = 1.0f;

	material_tank.diffuse_color[0] = 0.200000f;
	material_tank.diffuse_color[1] = 0.980000f;
	material_tank.diffuse_color[2] = 0.500000f;
	material_tank.diffuse_color[3] = 1.0f;

	material_tank.specular_color[0] = 1.0f;
	material_tank.specular_color[1] = 1.0f;
	material_tank.specular_color[2] = 1.0f;
	material_tank.specular_color[3] = 1.0f;

	material_tank.specular_exponent = 52.334717f;

	material_tank.emissive_color[0] = 0.000000f;
	material_tank.emissive_color[1] = 0.000000f;
	material_tank.emissive_color[2] = 0.000000f;
	material_tank.emissive_color[3] = 1.0f;

	glGenTextures(1, &tank_texture);
	glBindTexture(GL_TEXTURE_2D, tank_texture);
	My_glTexImage2D_from_file("Data/static_objects/tank.jpg");  // 실제 경로로
	glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void draw_tank(void) {
	glFrontFace(GL_CW);
	glBindVertexArray(tank_VAO);
	glDrawArrays(GL_TRIANGLES, 0, 3 * tank_n_triangles);
	glBindVertexArray(0);
}

void prepare_static_objects(void) {
	prepare_ironman();
	prepare_tank();
}

static void set_material(Material_Parameters* m) {
	glUniform3f(loc_Material_Ka, m->ambient_color[0], m->ambient_color[1], m->ambient_color[2]);
	glUniform3f(loc_Material_Kd, m->diffuse_color[0], m->diffuse_color[1], m->diffuse_color[2]);
	glUniform3f(loc_Material_Ks, m->specular_color[0], m->specular_color[1], m->specular_color[2]);
	glUniform1f(loc_Material_Shininess, m->specular_exponent);
}

void draw_static_objects(void) {
	glUseProgram(h_ShaderProgram_PS);
	glUniform1i(loc_flag_texture_mapping, g_texture_enabled);

	set_material(&material_ironman);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, ironman_texture);
	glUniform1i(loc_base_texture, 0);

	glm::vec3 ironman_pos[3] = {
		glm::vec3(0.0f, 10.0f, -600.0f),
		glm::vec3(600.0f, 10.0f, 600.0f),
		glm::vec3(-600.0f, 10.0f, 600.0f)
	};
	float ironman_rot[3] = { 60.0f, -60.0f, -120.0f };

	for (int i = 0; i < 3; i++) {
		ModelViewMatrix = glm::translate(ViewMatrix, ironman_pos[i]);
		ModelViewMatrix = glm::rotate(ModelViewMatrix, ironman_rot[i] * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
		ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(50.0f, 50.0f, 50.0f));
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
		glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
		draw_ironman();
	}


	set_material(&material_tank);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tank_texture);
	glUniform1i(loc_base_texture, 0);

	glm::vec3 tank_pos[3] = {
		glm::vec3(0.0f, 0.0f, 700.0f),
		glm::vec3(-700.0f, 0.0f, 0.0f),
		glm::vec3(700.0f, 0.0f, 0.0f)
	};
	float tank_yaw[3] = { -90.0f, -180.0f, 0.0f };

	for (int i = 0; i < 3; i++) {
		ModelViewMatrix = glm::translate(ViewMatrix, tank_pos[i]);
		if (tank_yaw[i] != 0.0f)
			ModelViewMatrix = glm::rotate(ModelViewMatrix, tank_yaw[i] * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
		ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
		ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(40.0f, 40.0f, 40.0f));
		ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(0.0f, -15.0f, 0.0f));
		ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
		ModelViewMatrixInvTrans = glm::inverseTranspose(glm::mat3(ModelViewMatrix));
		glUniformMatrix4fv(loc_ModelViewProjectionMatrix_PS, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
		glUniformMatrix4fv(loc_ModelViewMatrix_PS, 1, GL_FALSE, &ModelViewMatrix[0][0]);
		glUniformMatrix3fv(loc_ModelViewMatrixInvTrans_PS, 1, GL_FALSE, &ModelViewMatrixInvTrans[0][0]);
		draw_tank();
	}

	glBindTexture(GL_TEXTURE_2D, 0);
	glUseProgram(0);
}
