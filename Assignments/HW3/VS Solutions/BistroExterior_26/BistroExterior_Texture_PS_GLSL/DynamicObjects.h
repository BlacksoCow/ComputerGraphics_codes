#pragma once

#include "Objects.h"

typedef enum _PathOption { LINEAR, CURVE } PathOption;

/* PathTransform calculations */
glm::vec3 catmull_rom_position(float t, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2, glm::vec3 p3);
PathTransform calculate_path_transform(float path_time, const glm::vec3* waypoints, int n_waypoints, PathOption path_option);

/* Dynamic objects */
void toggle_tiger_animation(void);
void prepare_tiger(void);
void draw_tiger(void);
void update_tiger_camera(void);
PathTransform* get_tiger_path_transform(void);

void toggle_wolf_animation(void);
void prepare_wolf(void);
void draw_wolf(void);
PathTransform* get_wolf_path_transform(void);

void toggle_spider_animation(void);
void prepare_spider(void);
void draw_spider(void);
PathTransform* get_spider_path_transform(void);

void toggle_nathan_animation(void);
void prepare_nathan(void);
void draw_nathan(void);
void update_nathan_camera(void);
PathTransform* get_nathan_path_transform(void);

/* Prepare and draw dynamic objects */
void prepare_dynamic_objects(void);
void draw_dynamic_objects(void);

/* Timer consolidation */
void scene_timer(int value);