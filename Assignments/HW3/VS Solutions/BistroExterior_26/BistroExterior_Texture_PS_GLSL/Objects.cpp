#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include "Objects.h"
#include "StaticObjects.h"
#include "DynamicObjects.h"

int read_geometry_vnt(GLfloat** object, int bytes_per_primitive, const char* filename) {
	FILE* fp = fopen(filename, "rb");
	if (fp == NULL) return -1;
	int n_triangles;
	fread(&n_triangles, sizeof(int), 1, fp);
	*object = (float*)malloc(n_triangles * bytes_per_primitive);
	fread(*object, bytes_per_primitive, n_triangles, fp);
	fclose(fp);
	return n_triangles;
}

void prepare_my_objects_20221629(void) {
	prepare_static_objects();
	prepare_dynamic_objects();
}

void draw_my_objects_20221629(void) {
	draw_static_objects();
	draw_dynamic_objects();
}