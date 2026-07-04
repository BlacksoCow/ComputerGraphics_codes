#pragma once

#include <glm/glm.hpp>

typedef enum _CAMERA_INDEX {
	Camera_y,
	Camera_u,
	Camera_i,
	Camera_o,
	Camera_p,
	Camera_t,
	Camera_g,
	Camera_m,
	Camera_n,
	Camera_a,
	NUM_CAMERAS
} CAMERA_INDEX;

typedef enum _CAMERA_TYPE {
	FIXED_CAMERA, // Move = false, Control = false
	STATIC_CAMERA, // Move = false, Control = true, yaw by v_axis
	VIEW_CAMERA, // Move = false, Control = true, yaw by world up vector
	DYNAMIC_CAMERA // Move = true, Control = true
} CAMERA_TYPE;

typedef struct _Camera {
	float pos[3];
	float uaxis[3], vaxis[3], naxis[3];
	float fovy, aspect_ratio, near_c, far_c;
	CAMERA_TYPE camera_type;
	glm::vec3 original_v_axis, original_n_axis;
	bool disabled = false;
} Camera;