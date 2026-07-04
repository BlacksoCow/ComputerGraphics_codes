#include <math.h>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include "Definitions_26.h"

bool is_convex(My_Polygon* pg) {
	if (pg->n_points < 3) return true;

	bool is_positive = false;
	bool is_negative = false;

	/* For every 3 consecutive vertices, calculate cross product */
	for (int i = 0; i < pg->n_points; i++) {
		float* p1 = pg->point[i];
		float* p2 = pg->point[(i + 1) % pg->n_points];
		float* p3 = pg->point[(i + 2) % pg->n_points];

		/* Calculate vectors and cross product value */
		float v1x = p2[0] - p1[0], v1y = p2[1] - p1[1];
		float v2x = p3[0] - p2[0], v2y = p3[1] - p2[1];
		float cross_product = v1x * v2y - v1y * v2x;

		if (cross_product > 0) is_positive = true;
		else if (cross_product < 0) is_negative = true;

		/* If there exist 2 cross product values that have different sign, polygon is concave */
		if (is_positive && is_negative) return false;
	}
	return true;
}

void add_point(My_Polygon *pg, Window *wd, int x, int y) {
	pg->point[pg->n_points][0] = 2.0f * ((float)x) / wd->width - 1.0f;
	pg->point[pg->n_points][1] = 2.0f * ((float)wd->height - y) / wd->height - 1.0f;
	pg->n_points++;
}

void draw_lines_by_points(My_Polygon* pg, float line_color_r, float line_color_g, float line_color_b) {
	/* Only fill when polygon is convex */
	if (pg->is_filled && pg->n_points >= 3) {
		if (is_convex(pg)) {
			/* Enable alpha value */
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

			/* Fill with transparency */
			glColor4f(line_color_r, line_color_g, line_color_b, FILL_TRANSPARENCY);
			glBegin(GL_POLYGON);
			for (int i = 0; i < pg->n_points; i++)
				glVertex2f(pg->point[i][0], pg->point[i][1]);
			glEnd();

			/* Disable alpha value */
			glDisable(GL_BLEND);
		}
		else
			glLineWidth(CONCAVE_LINE_THICKNESS);
	}
	
	/* Drawing points */
	glColor3f(POINT_COLOR);
	for (int i = 0; i < pg->n_points; i++) {
		glBegin(GL_POINTS);
		glVertex2f(pg->point[i][0], pg->point[i][1]);
		glEnd();
	}

	/* Drawing lines */
	glColor3f(line_color_r, line_color_g, line_color_b);
	glBegin(GL_LINE_LOOP);
	for (int i = 0; i < pg->n_points; i++)
		glVertex2f(pg->point[i][0], pg->point[i][1]);
	glEnd();
	glLineWidth(1.0f);
}

void update_center_of_gravity(My_Polygon* pg) {
	pg->center_x = pg->center_y = 0.0f;
	if (pg->n_points == 0) return;
	for (int i = 0; i < pg->n_points; i++)
		pg->center_x += pg->point[i][0], pg->center_y += pg->point[i][1];
	pg->center_x /= (float)pg->n_points, pg->center_y /= (float)pg->n_points;
}

void move_points(My_Polygon* pg, float del_x, float del_y) {
	for (int i = 0; i < pg->n_points; i++)
		pg->point[i][0] += del_x, pg->point[i][1] += del_y;
}

void rotate_points_around_center_of_gravity(My_Polygon* pg, float angle, float aspect_ratio) {
	/* Calculate trig values in float type */
	float cos_angle = cosf(angle * RADIAN);
	float sin_angle = sinf(angle * RADIAN);
	
	for (int i = 0; i < pg->n_points; i++) {
		/* Scale to sqaure */
		float dx = pg->point[i][0] - pg->center_x;
		float dy = (pg->point[i][1] - pg->center_y) / aspect_ratio;

		/* Rotate by angle */
		float new_dx = cos_angle * dx - sin_angle * dy;
		float new_dy = sin_angle * dx + cos_angle * dy;

		/* Scale back to original aspect ratio */
		pg->point[i][0] = new_dx + pg->center_x;
		pg->point[i][1] = (new_dy * aspect_ratio) + pg->center_y;
	}
}

void scale_points_around_center_of_gravity(My_Polygon* pg, float scale_factor, float aspect_ratio) {
	for (int i = 0; i < pg->n_points; i++) {
		/* Scale to square */
		float dx = pg->point[i][0] - pg->center_x;
		float dy = (pg->point[i][1] - pg->center_y) / aspect_ratio;

		/* Scale by scale_factor */
		float new_dx = dx * scale_factor;
		float new_dy = dy * scale_factor;

		/* Scale back to original aspect ratio */
		pg->point[i][0] = new_dx + pg->center_x;
		pg->point[i][1] = (new_dy * aspect_ratio) + pg->center_y;
	}
	/* Upate current scale status */
	pg->status.scaling_up_direction = scale_factor >= 1.0f ? true : false;
	pg->status.current_scale *= scale_factor;
}

void shear_points_around_center_of_gravity(My_Polygon* pg, float shx, float shy, float aspect_ratio) {
	for (int i = 0; i < pg->n_points; i++) {
		/* Scale to sqaure */
		float dx = pg->point[i][0] - pg->center_x;
		float dy = (pg->point[i][1] - pg->center_y) / aspect_ratio;

		/* Shear by shear factors */
		float new_dx = dx + shx * dy;
		float new_dy = shy * dx + dy;

		/* Scale back to original aspect ratio */
		pg->point[i][0] = new_dx + pg->center_x;
		pg->point[i][1] = (new_dy * aspect_ratio) + pg->center_y;
	}
}