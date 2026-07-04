#pragma once

/* Background colors */
#define WAIT_BACKGROUND_COLOR 0.62f, 0.88f, 0.75f
#define CREATE_BACKGROUD_COLOR 0.85f, 0.82f, 0.75f
#define SELECT_BACKGROUND_COLOR 0.70f, 0.80f, 0.90f
#define ANIMATION_BACKGROUND_COLOR 0.80f, 0.75f, 0.85f

/* Polygon component colors */
#define POINT_COLOR 0.0f, 0.0f, 0.0f
#define LINE_COLOR_UNSELECTED 0.0f, 0.0f, 1.0f
#define LINE_COLOR_SELECTED 1.0f, 0.0f, 1.0f
#define CENTER_POINT_COLOR_UNSELECTED 0.0f, 0.0f, 0.0f
#define CENTER_POINT_COLOR_SELECTED 1.0f, 0.0f, 0.0f

/* Factor settings */
#define CENTER_SELECTION_SENSITIVITY 0.03f
#define RADIAN 3.141592f / 180.0f
#define SCALE_UP_FACTOR 1.02f
#define SCALE_DOWN_FACTOR 1.0f / SCALE_UP_FACTOR
#define SHEAR_OFFSET 0.05f
#define COLOR_OFFSET 0.1f
#define FILL_TRANSPARENCY 0.5F
#define CONCAVE_LINE_THICKNESS 5.0f

/* Animation settings */
#define ANIMATION_ROTATION_ANGLE -3.0f
#define ANIMATION_ROTATION_STEP 30
#define ANIMATION_SCALE_UPPER_BOUND 1.3f
#define ANIMATION_SCALE_LOWER_BOUND 0.7f

/* Polygon limits */
#define MAX_NUMBER_OF_VERTICES_PER_POLYGON 128
#define MAX_NUMBER_OF_POLYGONS 10

/* Window */
typedef struct {
	int width, height;
	int initial_anchor_x, initial_anchor_y;
} Window;

/* Polygon status */
typedef struct {
	bool create_mode; // Polygon create mode
	bool select_mode; // Polygon select mode
	bool move_mode; // Polygon move mode
	bool rotation_mode; // Polygon rotation mode
	bool animation_mode; // Polygon animation mode

	bool scaling_up_direction; // Scaling direction in animation mode
	float current_scale;   // Current scale in animation mode
} Status;

/* Polygon */
typedef struct {
	bool is_occupied; // Determine whether array space is occupied
	float point[MAX_NUMBER_OF_VERTICES_PER_POLYGON][2]; // Maximum MAX_POSITIONS {x, y} pairs
	int n_points; // Number of points
	float center_x, center_y; // Center of polygon
	float rgb_color[3]; // Color info stored as RGB array
	bool is_filled; // Determine whether polygon is colored
	Status status; // Current status of the polygon
} My_Polygon;

/* My_Polygon functions */
bool is_convex(My_Polygon* pg);
void add_point(My_Polygon* pg, Window* wd, int x, int y);
void draw_lines_by_points(My_Polygon* pg, float line_color_r, float line_color_g, float line_color_b);
void update_center_of_gravity(My_Polygon* pg);
void move_points(My_Polygon* pg, float del_x, float del_y);
void rotate_points_around_center_of_gravity(My_Polygon* pg, float angle, float aspect_ratio);
void scale_points_around_center_of_gravity(My_Polygon* pg, float scale_factor, float aspect_ratio);
void shear_points_around_center_of_gravity(My_Polygon* pg, float shx, float shy, float aspect_ratio);