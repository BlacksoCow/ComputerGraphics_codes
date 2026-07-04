#pragma once

#include "Objects.h"

/* Static objects */
void prepare_ironman(void);
void draw_ironman(void);
void update_ironman_camera(void);
PathTransform* get_ironman_path_transform(void);

void prepare_tank(void);
void draw_tank(void);
PathTransform* get_tank_path_transform(void);

void prepare_optimus(void);
void draw_optimus(void);
PathTransform* get_optimus_path_transform(void);

void prepare_godzilla(void);
void draw_godzilla(void);
PathTransform* get_godzilla_path_transform(void);

void prepare_dragon(void);
void draw_dragon(void);
PathTransform* get_dragon_path_transform(void);

/* Prepare and draw static objects */
void prepare_static_objects(void);
void draw_static_objects(void);