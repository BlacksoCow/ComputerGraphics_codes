#pragma once
#include "Objects.h"

void My_glTexImage2D_from_file(const char* filename);

void prepare_wolf(void);
void draw_wolf(void);
void prepare_spider(void);
void draw_spider(void);

void prepare_dynamic_objects(void);
void draw_dynamic_objects(void);
void update_dynamic_frames(void);