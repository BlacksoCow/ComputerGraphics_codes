#define _CRT_SECURE_NO_WARNINGS

#include "DynamicObjects.h"
#include <glm/gtc/matrix_transform.hpp>
#include <GL/freeglut.h>

/* Calculate interpolated position */
glm::vec3 catmull_rom_position(float t, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3) {
	return 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t * t + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t * t * t);
}

/* Calculate path factors */
PathTransform calculate_path_transform(float path_time, const glm::vec3* waypoints, int n_waypoints, PathOption path_option) {
	float max_segment = (float)(n_waypoints - 1);
	float loop_time = fmodf(path_time, max_segment * 2.0f);

	bool is_reversing = loop_time > max_segment;
	float total_t = !is_reversing ? loop_time : (max_segment * 2.0f) - loop_time;

	int current_segment = (int)total_t;
	float t = total_t - (float)current_segment;
	
	PathTransform result;
	glm::vec3 direction;

	if (path_option == LINEAR) {
		/* Calculate indices with segments */
		int idx1 = current_segment;
		int idx2 = idx1 < n_waypoints - 1 ? idx1 + 1 : idx1;

		/* Calculate path line */
		result.pos = glm::mix(waypoints[idx1], waypoints[idx2], t);
		glm::vec3 diff = waypoints[idx2] - waypoints[idx1];
		glm::vec3 dir = idx1 == idx2 ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::normalize(diff);
		direction = !is_reversing ? dir : -dir;
	}
	else if (path_option == CURVE) {
		/* Calculate indices with segments */
		int idx1 = current_segment;
		int idx2 = idx1 < n_waypoints - 1 ? idx1 + 1 : idx1 - 1;
		int idx0 = idx1 > 0 ? idx1 - 1 : idx1 + 1;
		int idx3 = idx2 < n_waypoints - 1 ? idx2 + 1 : idx2 - 1;

		/* Calculate path curve */
		result.pos = catmull_rom_position(t, waypoints[idx0], waypoints[idx1], waypoints[idx2], waypoints[idx3]);
		glm::vec3 next_pos = catmull_rom_position(t + 0.01f, waypoints[idx0], waypoints[idx1], waypoints[idx2], waypoints[idx3]);
		direction = !is_reversing ? glm::normalize(next_pos - result.pos) : glm::normalize(result.pos - next_pos);
	}

	/* Calculate heading direction */
	result.yaw_angle = atan2f(direction.y, direction.x) * TO_DEGREE;
	result.pitch_angle = -asinf(glm::clamp(direction.z, -1.0f, 1.0f)) * TO_DEGREE;

	return result;
}

/********* Tiger object *********/
#define N_TIGER_FRAMES 12
#define N_TIGER_WAYPOINTS 5
#define N_FRAME_PER_TIGER 2

GLuint tiger_VBO = 0, tiger_VAO = 0;
int tiger_n_triangles[N_TIGER_FRAMES];
int tiger_vertex_offset[N_TIGER_FRAMES];
GLfloat* tiger_vertices[N_TIGER_FRAMES];

float tiger_model_scale = 2.0f;
int cur_frame_tiger = 0;
float tiger_path_time = 0.0f;
bool tiger_animated = true;
PathTransform tiger_transform;

namespace tiger_camera {
	float follow_dist = 400.0f, follow_height = 300.0f;
	float forward_look_offset = 300.0f, height_look_offset = 80.0f;
}

glm::vec3 tiger_waypoints[N_TIGER_WAYPOINTS] = {
	glm::vec3(5782.671387f, -1852.906738f, 0.0f), // Square
	glm::vec3(2841.118652f, -1833.316650f, 0.0f), // Tunnel
	glm::vec3(-752.281128f, -344.100952f, 0.0f), // Restaurant
	glm::vec3(1155.411621f, 2699.993896f, 0.0f), // Alley
	glm::vec3(1302.159424f, 4345.746094f, 0.0f) // Return
};

void toggle_tiger_animation(void) {
	tiger_animated = !tiger_animated;
}

void prepare_tiger(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, tiger_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_TIGER_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/tiger/Tiger_%d%d_triangles_vnt.geom", i / 10, i % 10);
		tiger_n_triangles[i] = read_geometry_vnt(&tiger_vertices[i], n_bytes_per_triangle, filename);
		// Assume all geometry files are effective
		tiger_n_total_triangles += tiger_n_triangles[i];

		if (i == 0)
			tiger_vertex_offset[i] = 0;
		else
			tiger_vertex_offset[i] = tiger_vertex_offset[i - 1] + 3 * tiger_n_triangles[i - 1];
	}

	// Initialize vertex buffer object
	glGenBuffers(1, &tiger_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, tiger_VBO);
	glBufferData(GL_ARRAY_BUFFER, tiger_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_TIGER_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, tiger_vertex_offset[i] * n_bytes_per_vertex, tiger_n_triangles[i] * n_bytes_per_triangle, tiger_vertices[i]);

	// As the geometry data exists now in graphics memory
	for (i = 0; i < N_TIGER_FRAMES; i++)
		free(tiger_vertices[i]);

	// Initialize vertex array object
	glGenVertexArrays(1, &tiger_VAO);
	glBindVertexArray(tiger_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, tiger_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));

	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_tiger(void) {
	glBindVertexArray(tiger_VAO);
	glDrawArrays(GL_TRIANGLES, tiger_vertex_offset[cur_frame_tiger], 3 * tiger_n_triangles[cur_frame_tiger]);
	glBindVertexArray(0);
}

void update_tiger_camera(void) {
	Camera* pCamera;
	glm::vec3 camera_pos;
	glm::vec3 n_axis, u_axis, v_axis;
	float yaw_rad = tiger_transform.yaw_angle * TO_RADIAN;
	float pitch_rad = tiger_transform.pitch_angle * TO_RADIAN;

	/* Fixed first person tiger view */
	pCamera = &camera_info[Camera_t];

	float nod_speed = 25.0f, nod_height = 5.0f;
	float nod_pitch_rad = nod_height * sinf(nod_speed * tiger_path_time) * TO_RADIAN + pitch_rad;

	glm::vec3 tiger_front;
	tiger_front.x = cosf(yaw_rad) * cosf(nod_pitch_rad);
	tiger_front.y = sinf(yaw_rad) * cosf(nod_pitch_rad);
	tiger_front.z = sinf(nod_pitch_rad);
	tiger_front = glm::normalize(tiger_front);

	glm::vec3 world_up = glm::vec3(0.0f, 0.0f, 1.0f);
	camera_pos = tiger_transform.pos + (tiger_front * 88.0f * tiger_model_scale) + (world_up * 62.0f * tiger_model_scale);

	n_axis = -tiger_front;
	u_axis = glm::normalize(glm::cross(world_up, n_axis));
	v_axis = glm::normalize(glm::cross(n_axis, u_axis));

	pCamera->pos[0] = camera_pos.x; pCamera->pos[1] = camera_pos.y; pCamera->pos[2] = camera_pos.z;
	pCamera->uaxis[0] = u_axis.x; pCamera->uaxis[1] = u_axis.y; pCamera->uaxis[2] = u_axis.z;
	pCamera->vaxis[0] = v_axis.x; pCamera->vaxis[1] = v_axis.y; pCamera->vaxis[2] = v_axis.z;
	pCamera->naxis[0] = n_axis.x; pCamera->naxis[1] = n_axis.y; pCamera->naxis[2] = n_axis.z;

	if (current_camera_index == Camera_t)
		set_current_camera(current_camera_index);

	/* Fixed third person tiger view */
	pCamera = &camera_info[Camera_g];

	glm::vec3 path_front;
	path_front.x = cosf(yaw_rad) * cosf(pitch_rad);
	path_front.y = sinf(yaw_rad) * cosf(pitch_rad);
	path_front.z = sinf(pitch_rad);
	path_front = glm::normalize(path_front);

	camera_pos = tiger_transform.pos - (path_front * tiger_camera::follow_dist) + (world_up * tiger_camera::follow_height);
	glm::vec3 look_target = tiger_transform.pos + (path_front * tiger_camera::forward_look_offset) + (world_up * tiger_camera::height_look_offset);
	
	n_axis = glm::normalize(camera_pos - look_target);
	u_axis = glm::normalize(glm::cross(world_up, n_axis));
	v_axis = glm::normalize(glm::cross(n_axis, u_axis));

	pCamera->pos[0] = camera_pos.x; pCamera->pos[1] = camera_pos.y; pCamera->pos[2] = camera_pos.z;
	pCamera->uaxis[0] = u_axis.x; pCamera->uaxis[1] = u_axis.y; pCamera->uaxis[2] = u_axis.z;
	pCamera->vaxis[0] = v_axis.x; pCamera->vaxis[1] = v_axis.y; pCamera->vaxis[2] = v_axis.z;
	pCamera->naxis[0] = n_axis.x; pCamera->naxis[1] = n_axis.y; pCamera->naxis[2] = n_axis.z;

	if (current_camera_index == Camera_g)
		set_current_camera(current_camera_index);
}

PathTransform* get_tiger_path_transform(void) {
	return &tiger_transform;
}

/********* Wolf object *********/
#define N_WOLF_FRAMES 17
#define N_WOLF_WAYPOINTS 10
#define N_FRAME_PER_WOLF 2

GLuint wolf_VBO = 0, wolf_VAO = 0;
int wolf_n_triangles[N_WOLF_FRAMES];
int wolf_vertex_offset[N_WOLF_FRAMES];
GLfloat* wolf_vertices[N_WOLF_FRAMES];

float wolf_model_scale = 300.0f;
int cur_frame_wolf = 0;
float wolf_path_time = 0.0f;
bool wolf_animated = true;
PathTransform wolf_transform;

glm::vec3 wolf_waypoints[N_WOLF_WAYPOINTS] = {
	glm::vec3(-2763.016602f, 787.758667f, 1700.0f), // Start
	glm::vec3(-1569.098877f, -619.249817f, 1700.0f), // Jump 1
	glm::vec3(-1488.483154f, -1479.396973f, 1100.0f), // Land 1 (Jump 2)
	glm::vec3(-709.529663f, -1612.366211f, 1551.0f), // On Air 2
	glm::vec3(159.327545f, -1813.702026f, 1375.0f), // Land 2 (Jump 3)
	glm::vec3(774.408264f, -1785.367920f, 1910.0f), // Land 3
	glm::vec3(1760.617188f, -1670.262573f, 1910.0f), // Move position
	glm::vec3(1754.935669f, 219.185959f, 1930.0f), // Jump 4
	glm::vec3(836.473389f, 484.901306f, 1690.0f), // Land 4
	glm::vec3(470.415161f, 334.618713f, 1690.0f) // Endpoint
};

void toggle_wolf_animation(void) {
	wolf_animated = !wolf_animated;
}

void prepare_wolf(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, wolf_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_WOLF_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/wolf/wolf_%02d_vnt.geom", i);
		wolf_n_triangles[i] = read_geometry_vnt(&wolf_vertices[i], n_bytes_per_triangle, filename);

		// Assume all geometry files are effective
		wolf_n_total_triangles += wolf_n_triangles[i];

		if (i == 0)
			wolf_vertex_offset[i] = 0;
		else
			wolf_vertex_offset[i] = wolf_vertex_offset[i - 1] + 3 * wolf_n_triangles[i - 1];
	}

	// Initialize vertex buffer object
	glGenBuffers(1, &wolf_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, wolf_VBO);
	glBufferData(GL_ARRAY_BUFFER, wolf_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_WOLF_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, wolf_vertex_offset[i] * n_bytes_per_vertex,
			wolf_n_triangles[i] * n_bytes_per_triangle, wolf_vertices[i]);

	// As the geometry data exists now in graphics memory
	for (i = 0; i < N_WOLF_FRAMES; i++)
		free(wolf_vertices[i]);

	// Initialize vertex array object
	glGenVertexArrays(1, &wolf_VAO);
	glBindVertexArray(wolf_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, wolf_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_wolf(void) {
	glBindVertexArray(wolf_VAO);
	glDrawArrays(GL_TRIANGLES, wolf_vertex_offset[cur_frame_wolf], 3 * wolf_n_triangles[cur_frame_wolf]);
	glBindVertexArray(0);
}

PathTransform* get_wolf_path_transform(void) {
	return &wolf_transform;
}

/********* Spider object *********/
#define N_SPIDER_FRAMES 16
#define N_SPIDER_WAYPOINTS 10
#define N_FRAME_PER_SPIDER 1

GLuint spider_VBO, spider_VAO;
int spider_n_triangles[N_SPIDER_FRAMES];
int spider_vertex_offset[N_SPIDER_FRAMES];
GLfloat* spider_vertices[N_SPIDER_FRAMES];

float spider_model_scale = 50.0f;
int cur_frame_spider = 0;
float spider_path_time = 0.0f;
bool spider_animated = true;
PathTransform spider_transform;

glm::vec3 spider_waypoints[N_SPIDER_WAYPOINTS] = {
	glm::vec3(150.641174, 885.838867, 100.0f), // Start
	glm::vec3(150.741174, 885.838867, 1500.0f), // Climb
	glm::vec3(254.017334, 888.414978, 1650.0f), // Move
	glm::vec3(551.564575, 690.868164, 1690.0f), // Move
	glm::vec3(1420.001953, 127.076660, 1690.0f), // Move
	glm::vec3(1420.101953, 127.076660, 1950.0), // Climb
	glm::vec3(2164.801123f, -836.779297f, 1950.0f), // Move
	glm::vec3(2164.901123f, -836.779297f, 1750.0), // Fall
	glm::vec3(3585.340820f, -1407.215576f, 1750.0f), // Move
	glm::vec3(3585.440820f, -1407.215576f, 100.0f) // Fall (End)
};

void toggle_spider_animation(void) {
	spider_animated = !spider_animated;
}

void prepare_spider(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, spider_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_SPIDER_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/spider/spider_vnt_%d%d.geom", i / 10, i % 10);
		spider_n_triangles[i] = read_geometry_vnt(&spider_vertices[i], n_bytes_per_triangle, filename);
		// Assume all geometry files are effective
		spider_n_total_triangles += spider_n_triangles[i];

		if (i == 0)
			spider_vertex_offset[i] = 0;
		else
			spider_vertex_offset[i] = spider_vertex_offset[i - 1] + 3 * spider_n_triangles[i - 1];
	}

	// Initialize vertex buffer object
	glGenBuffers(1, &spider_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, spider_VBO);
	glBufferData(GL_ARRAY_BUFFER, spider_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_SPIDER_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, spider_vertex_offset[i] * n_bytes_per_vertex,
			spider_n_triangles[i] * n_bytes_per_triangle, spider_vertices[i]);

	// As the geometry data exists now in graphics memory
	for (i = 0; i < N_SPIDER_FRAMES; i++)
		free(spider_vertices[i]);

	// Initialize vertex array object
	glGenVertexArrays(1, &spider_VAO);
	glBindVertexArray(spider_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, spider_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_spider(void) {
	glBindVertexArray(spider_VAO);
	glDrawArrays(GL_TRIANGLES, spider_vertex_offset[cur_frame_spider], 3 * spider_n_triangles[cur_frame_spider]);
	glBindVertexArray(0);
}

PathTransform* get_spider_path_transform(void) {
	return &spider_transform;
}

/********* Nathan object *********/
#define N_NATHAN_FRAMES 69
#define N_FRAME_PER_NATHAN 1

GLuint nathan_VBO, nathan_VAO;
int nathan_n_triangles[N_NATHAN_FRAMES];
int nathan_vertex_offset[N_NATHAN_FRAMES];
GLfloat* nathan_vertices[N_NATHAN_FRAMES];

float nathan_model_scale = 100.0f;
int cur_frame_nathan = 0;
bool nathan_animated = true;
bool nathan_walking = false;
PathTransform nathan_transform = { glm::vec3(1512.0f, 3725.0f, 20.0f), -90.0f, 0.0f, false };

namespace nathan_camera {
	float follow_dist = 400.0f, follow_height = 300.0f;
	float forward_look_offset = 300.0f, height_look_offset = 80.0f;
}

void toggle_nathan_animation(void) {
	nathan_animated = !nathan_animated;
}

void prepare_nathan(void) {
	int i, n_bytes_per_vertex, n_bytes_per_triangle, nathan_n_total_triangles = 0;
	char filename[512];

	n_bytes_per_vertex = 8 * sizeof(float); // 3 for vertex, 3 for normal, and 2 for texcoord
	n_bytes_per_triangle = 3 * n_bytes_per_vertex;

	for (i = 0; i < N_NATHAN_FRAMES; i++) {
		sprintf(filename, "Data/dynamic_objects/nathan/rp_nathan_animated_003_walking%d.geom", i);
		nathan_n_triangles[i] = read_geometry_vnt(&nathan_vertices[i], n_bytes_per_triangle, filename);
		// Assume all geometry files are effective
		nathan_n_total_triangles += nathan_n_triangles[i];

		if (i == 0)
			nathan_vertex_offset[i] = 0;
		else
			nathan_vertex_offset[i] = nathan_vertex_offset[i - 1] + 3 * nathan_n_triangles[i - 1];
	}

	// Initialize vertex buffer object
	glGenBuffers(1, &nathan_VBO);

	glBindBuffer(GL_ARRAY_BUFFER, nathan_VBO);
	glBufferData(GL_ARRAY_BUFFER, nathan_n_total_triangles * n_bytes_per_triangle, NULL, GL_STATIC_DRAW);

	for (i = 0; i < N_NATHAN_FRAMES; i++)
		glBufferSubData(GL_ARRAY_BUFFER, nathan_vertex_offset[i] * n_bytes_per_vertex, nathan_n_triangles[i] * n_bytes_per_triangle, nathan_vertices[i]);

	// As the geometry data exists now in graphics memory
	for (i = 0; i < N_NATHAN_FRAMES; i++)
		free(nathan_vertices[i]);

	// Initialize vertex array object
	glGenVertexArrays(1, &nathan_VAO);
	glBindVertexArray(nathan_VAO);

	glBindBuffer(GL_ARRAY_BUFFER, nathan_VBO);
	glVertexAttribPointer(LOC_VERTEX, 3, GL_FLOAT, GL_FALSE, n_bytes_per_vertex, BUFFER_OFFSET(0));
	
	glEnableVertexAttribArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
}

void draw_nathan(void) {
	glBindVertexArray(nathan_VAO);
	glDrawArrays(GL_TRIANGLES, nathan_vertex_offset[cur_frame_nathan], 3 * nathan_n_triangles[cur_frame_nathan]);
	glBindVertexArray(0);
}

void update_nathan_camera(void) {
	Camera* pCamera;
	glm::vec3 camera_pos;
	glm::vec3 n_axis, u_axis, v_axis;
	float yaw_rad = nathan_transform.yaw_angle * TO_RADIAN;
	float pitch_rad = nathan_transform.pitch_angle * TO_RADIAN;
	
	/* View third person nathan view */
	pCamera = &camera_info[Camera_n];

	glm::vec3 path_front;
	path_front.x = cosf(yaw_rad) * cosf(pitch_rad);
	path_front.y = sinf(yaw_rad) * cosf(pitch_rad);
	path_front.z = sinf(pitch_rad);
	path_front = glm::normalize(path_front);

	glm::vec3 world_up = glm::vec3(0.0f, 0.0f, 1.0f);
	camera_pos = nathan_transform.pos - (path_front * nathan_camera::follow_dist) + (world_up * nathan_camera::follow_height);
	glm::vec3 look_target = nathan_transform.pos + (path_front * nathan_camera::forward_look_offset) + (world_up * nathan_camera::height_look_offset);

	n_axis = glm::normalize(camera_pos - look_target);
	u_axis = glm::normalize(glm::cross(world_up, n_axis));
	v_axis = glm::normalize(glm::cross(n_axis, u_axis));

	pCamera->pos[0] = camera_pos.x; pCamera->pos[1] = camera_pos.y; pCamera->pos[2] = camera_pos.z;
	pCamera->uaxis[0] = u_axis.x; pCamera->uaxis[1] = u_axis.y; pCamera->uaxis[2] = u_axis.z;
	pCamera->vaxis[0] = v_axis.x; pCamera->vaxis[1] = v_axis.y; pCamera->vaxis[2] = v_axis.z;
	pCamera->naxis[0] = n_axis.x; pCamera->naxis[1] = n_axis.y; pCamera->naxis[2] = n_axis.z;

	if (current_camera_index == Camera_n)
		set_current_camera(current_camera_index);
}

PathTransform* get_nathan_path_transform(void) {
	return &nathan_transform;
}

/********* Prepare and draw *********/
void prepare_dynamic_objects(void) {
	prepare_tiger();
	prepare_wolf();
	prepare_spider();
	prepare_nathan();
}

void draw_dynamic_objects(void) {
	glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	glUseProgram(h_ShaderProgram_simple);
	glUniform3f(loc_primitive_color, 0.0f, 1.0f, 1.0f);

	tiger_transform = calculate_path_transform(tiger_path_time, tiger_waypoints, N_TIGER_WAYPOINTS, CURVE);
	ModelViewMatrix = glm::translate(ViewMatrix, tiger_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, tiger_transform.yaw_angle * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, tiger_transform.pitch_angle * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(tiger_model_scale, tiger_model_scale, tiger_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_tiger();

	wolf_transform = calculate_path_transform(wolf_path_time, wolf_waypoints, N_WOLF_WAYPOINTS, CURVE);
	ModelViewMatrix = glm::translate(ViewMatrix, wolf_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, wolf_transform.yaw_angle * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, wolf_transform.pitch_angle * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(wolf_model_scale, wolf_model_scale, wolf_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_wolf();

	spider_transform = calculate_path_transform(spider_path_time, spider_waypoints, N_SPIDER_WAYPOINTS, LINEAR);
	ModelViewMatrix = glm::translate(ViewMatrix, spider_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, spider_transform.yaw_angle * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, spider_transform.pitch_angle * TO_RADIAN, glm::vec3(0.0f, 1.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, -90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(spider_model_scale, spider_model_scale, spider_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_spider();

	float frame_ratio = (float)cur_frame_nathan / N_NATHAN_FRAMES;
	float max_push_distance = 294.0f;
	float correction_dist = frame_ratio * max_push_distance;
	ModelViewMatrix = glm::translate(ViewMatrix, nathan_transform.pos);
	ModelViewMatrix = glm::rotate(ModelViewMatrix, nathan_transform.yaw_angle * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::translate(ModelViewMatrix, glm::vec3(-correction_dist, 0.0f, 0.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
	ModelViewMatrix = glm::rotate(ModelViewMatrix, 90.0f * TO_RADIAN, glm::vec3(1.0f, 0.0f, 0.0f));
	ModelViewMatrix = glm::scale(ModelViewMatrix, glm::vec3(nathan_model_scale, nathan_model_scale, nathan_model_scale));
	ModelViewProjectionMatrix = ProjectionMatrix * ModelViewMatrix;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
	draw_nathan();

	glUseProgram(0);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void scene_timer(int value) {
	float delta_time = 0.01f;

	/* Tiger */
	if (tiger_animated) {
		tiger_path_time += delta_time * 1.0f;
		static int tiger_count = 0;
		tiger_count++;
		if (tiger_count % N_FRAME_PER_TIGER == 0)
			cur_frame_tiger = (cur_frame_tiger + 1) % N_TIGER_FRAMES;
	}

	/* Wolf */
	if (wolf_animated) {
		wolf_path_time += delta_time * 1.5f;
		static int wolf_count = 0;
		wolf_count++;
		if (wolf_count % N_FRAME_PER_WOLF == 0)
			cur_frame_wolf = (cur_frame_wolf + 1) % N_WOLF_FRAMES;
	}

	/* Spider */
	if (spider_animated) {
		spider_path_time += delta_time * 2.0f;
		static int spider_count = 0;
		spider_count++;
		if (spider_count % N_FRAME_PER_SPIDER == 0)
			cur_frame_spider = (cur_frame_spider + 1) % N_SPIDER_FRAMES;
	}

	/* Nathan */
	if (nathan_animated && nathan_transform.is_moving) {
		static int nathan_count = 0;
		nathan_count++;
		if (nathan_count % N_FRAME_PER_NATHAN == 0)
			cur_frame_nathan = (cur_frame_nathan + 1) % N_NATHAN_FRAMES;
	}

	glutPostRedisplay();
	glutTimerFunc(33, scene_timer, 0);
}