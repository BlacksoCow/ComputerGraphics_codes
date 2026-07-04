#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <GL/glew.h>
#include <GL/freeglut.h>
#include "Definitions_26.h"

Window wd;
My_Polygon pg[MAX_NUMBER_OF_POLYGONS];

static bool mouse_moved = false; // Detect mouse movement
static int cur_idx = -1; // Current index of the editing polygon
static float aspect_ratio; // Window asprect ratio, set in reshape
static int prev_x, prev_y; // Previous coordinates

/********************************* GLUT callbacks *********************************/
void animationTimer(int value) {
	/* Rotate first */
	rotate_points_around_center_of_gravity(&(pg[cur_idx]), ANIMATION_ROTATION_ANGLE, aspect_ratio);
	float scale_factor;
	/* Case when current state is up scaling */
	if (pg[cur_idx].status.scaling_up_direction) {
		scale_points_around_center_of_gravity(&(pg[cur_idx]), SCALE_UP_FACTOR, aspect_ratio);
		if (pg[cur_idx].status.current_scale >= ANIMATION_SCALE_UPPER_BOUND)
			pg[cur_idx].status.scaling_up_direction = false;
	}
	
	/* Case when current state is down scaling */
	else {
		scale_points_around_center_of_gravity(&(pg[cur_idx]), SCALE_DOWN_FACTOR, aspect_ratio);
		if (pg[cur_idx].status.current_scale <= ANIMATION_SCALE_LOWER_BOUND)
			pg[cur_idx].status.scaling_up_direction = true;
	}
	glutPostRedisplay();

	/* Recursive call when animation_mode is activated */
	if (pg[cur_idx].status.animation_mode)
		glutTimerFunc(ANIMATION_ROTATION_STEP, animationTimer, 0);
}

void display(void) {
	/* wait_mode */
	if (cur_idx == -1)
		glClearColor(WAIT_BACKGROUND_COLOR, 1.0f);

	/* create_mode */
	else if (pg[cur_idx].status.create_mode)
		glClearColor(CREATE_BACKGROUD_COLOR, 1.0f);

	/* select_mode */
	else if (pg[cur_idx].status.select_mode)
		glClearColor(SELECT_BACKGROUND_COLOR, 1.0f);

	/* animation_mode */
	else if (pg[cur_idx].status.animation_mode)
		glClearColor(ANIMATION_BACKGROUND_COLOR, 1.0f);
	
	/* Draw background and all polygons */
	glClear(GL_COLOR_BUFFER_BIT);
	for (int i = 0; i < MAX_NUMBER_OF_POLYGONS; i++) {
		if (!pg[i].is_occupied) continue;

		if (pg[i].n_points > 0) {
			/* If polygon is move_mode draw with LINE_COLOR_SELECTED */
			if (pg[i].status.move_mode)
				draw_lines_by_points(&(pg[i]), LINE_COLOR_SELECTED);
			
			/* Otherwise draw with own color */
			else
				draw_lines_by_points(&(pg[i]), pg[i].rgb_color[0], pg[i].rgb_color[1], pg[i].rgb_color[2]);
		}

		/* Draw center of polygon when create_mode has ended */
		if (!pg[i].status.create_mode) {
			if (pg[i].status.select_mode)
				glColor3f(CENTER_POINT_COLOR_SELECTED);
			else
				glColor3f(CENTER_POINT_COLOR_UNSELECTED);
			glBegin(GL_POINTS);
			glVertex2f(pg[i].center_x, pg[i].center_y);
			glEnd();
		}
	}
	glutSwapBuffers();
}

void keyboard(unsigned char key, int x, int y) {
	switch (key) {
	/******* Enter create_mode *******/
	case 'S':
	case 's':
		/* Other process is running */
		if (cur_idx != -1) {
			/* If create process is running toggle create_mode */
			if (pg[cur_idx].status.create_mode) {
				pg[cur_idx].is_occupied = false;
				pg[cur_idx].status.create_mode = false;
				cur_idx = -1;
				fprintf(stdout, "Exiting create mode\n");
			}

			/* Otherwise print out error message */
			else
				fprintf(stdout, "You must complete current process first!\n");
			
			glutPostRedisplay();
			break;
		}

		/* Retrieve empty space index */
		for (int i = 0; i < MAX_NUMBER_OF_POLYGONS; i++) {
			if (!pg[i].is_occupied) {
				cur_idx = i; break;
			}
		}

		/* Ignore when array is full */
		if (cur_idx == -1) {
			fprintf(stdout, "Unable to create more polygons\n");
			glutPostRedisplay();
			break;
		}
		fprintf(stdout, "Entering create_mode\n");

		/* Initialize occupation and number of points */
		pg[cur_idx].is_occupied = true;
		pg[cur_idx].n_points = 0;

		/* Initialize colors without filling */
		pg[cur_idx].rgb_color[0] = (float)rand() / RAND_MAX;
		pg[cur_idx].rgb_color[1] = (float)rand() / RAND_MAX;
		pg[cur_idx].rgb_color[2] = (float)rand() / RAND_MAX;
		pg[cur_idx].is_filled = false;

		/* Initialize status and enter create mode */
		pg[cur_idx].status.create_mode = true;
		pg[cur_idx].status.select_mode = false;
		pg[cur_idx].status.move_mode = false;
		pg[cur_idx].status.rotation_mode = false;
		pg[cur_idx].status.animation_mode = false;

		pg[cur_idx].status.scaling_up_direction = true;
		pg[cur_idx].status.current_scale = 1.0f;

		glutPostRedisplay();
		break;
	
	/******* Exit create_mode *******/
	case 'E':
	case 'e':
		if (cur_idx == -1 || !pg[cur_idx].status.create_mode) break;

		/* Exit polygon mode and initialize other states */
		if (pg[cur_idx].n_points >= 3) {
			pg[cur_idx].status.create_mode = false;
			update_center_of_gravity(&(pg[cur_idx]));
			cur_idx = -1;
			fprintf(stdout, "Exiting create_mode: Polygon save complete\n");
		}

		/* Error when less than 3 points selected */
		else
			fprintf(stdout, "Error: You must select at least 3 points!\n");

		glutPostRedisplay();
		break;

	/******* Fill polygon with transparency *******/
	case ' ':
		if (cur_idx == -1 || !pg[cur_idx].status.select_mode) break;

		/* Toggle is_filled and fill polygon */
		pg[cur_idx].is_filled = !pg[cur_idx].is_filled;
		glutPostRedisplay();
		break;

	/******* Control RGB values(R: 1, G: 2, B: 3) *******/
	case '1': /* R value */
		if (cur_idx == -1 || !pg[cur_idx].status.select_mode) break;
		
		/* Set red value */
		pg[cur_idx].rgb_color[0] += COLOR_OFFSET;
		if (pg[cur_idx].rgb_color[0] > 1.05f) {
			pg[cur_idx].rgb_color[0] = 0.0f;
			fprintf(stdout, "Red Reset to 0.0\n");
		}
		fprintf(stdout, "Current Red: %.1f\n", pg[cur_idx].rgb_color[0]);

		glutPostRedisplay();
		break;
	case '2': /* G value */
		if (cur_idx == -1 || !pg[cur_idx].status.select_mode) break;

		/* Set green value */
		pg[cur_idx].rgb_color[1] += COLOR_OFFSET;
		if (pg[cur_idx].rgb_color[1] > 1.05f) {
			pg[cur_idx].rgb_color[1] = 0.0f;
			fprintf(stdout, "Green Reset to 0.0\n");
		}
		fprintf(stdout, "Current Green: %.1f\n", pg[cur_idx].rgb_color[1]);

		glutPostRedisplay();
		break;
	case '3': /* B value */
		if (cur_idx == -1 || !pg[cur_idx].status.select_mode) break;
		
		/* Set blue value */
		pg[cur_idx].rgb_color[2] += COLOR_OFFSET;
		if (pg[cur_idx].rgb_color[2] > 1.05f) {
			pg[cur_idx].rgb_color[2] = 0.0f;
			fprintf(stdout, "Blue Reset to 0.0\n");
		}
		fprintf(stdout, "Current Blue: %.1f\n", pg[cur_idx].rgb_color[2]);

		glutPostRedisplay();
		break;

	/******* Clear selected polygon *******/
	case 'C':
	case 'c':
		if (cur_idx == -1 || !pg[cur_idx].status.select_mode) return;

		/* Clear status and return to wait_mode */
		pg[cur_idx].is_occupied = false;
		pg[cur_idx].n_points = 0;
		pg[cur_idx].is_filled = false;

		pg[cur_idx].status.create_mode = false;
		pg[cur_idx].status.select_mode = false;
		pg[cur_idx].status.move_mode = false;
		pg[cur_idx].status.rotation_mode = false;
		pg[cur_idx].status.animation_mode = false;
		
		cur_idx = -1;
		glutPostRedisplay();
		break;
	
	/******* Enter animation_mode *******/
	case 'A':
	case 'a':
		if (cur_idx == -1) {
			fprintf(stdout, "You must select a polygon first!\n");
			glutPostRedisplay();
			break;
		}
		if (!(pg[cur_idx].status.select_mode || pg[cur_idx].status.animation_mode)) break;

		pg[cur_idx].status.select_mode = !pg[cur_idx].status.select_mode;
		pg[cur_idx].status.animation_mode = !pg[cur_idx].status.animation_mode;

		if (pg[cur_idx].status.animation_mode) {
			pg[cur_idx].status.scaling_up_direction = true;
			pg[cur_idx].status.current_scale = 1.0f;
			fprintf(stdout, "Entering animation mode\n");

			/* Start timer when animation_mode */
			if (pg[cur_idx].status.animation_mode)
				glutTimerFunc(ANIMATION_ROTATION_STEP, animationTimer, 0);
		}

		if (pg[cur_idx].status.select_mode) {
			fprintf(stdout, "Exiting animation mode\n");
			glutPostRedisplay();
			break;
		}
		glutPostRedisplay();
		break;

	/******* Exit program *******/
	case 'F':
	case 'f':
		glutLeaveMainLoop(); 
		break;
	}
}

void wheel(int wheel, int direction, int x, int y) {
	if (cur_idx == -1 || !pg[cur_idx].status.select_mode) return;

	/* Determine zoom in or out by scale factor */
	float scale_factor = direction == -1 ? SCALE_UP_FACTOR : SCALE_DOWN_FACTOR;
	scale_points_around_center_of_gravity(&(pg[cur_idx]), scale_factor, aspect_ratio);
	glutPostRedisplay();
}

void special(int key, int x, int y) {
	if (cur_idx == -1 || !pg[cur_idx].status.select_mode) return;

	switch (key) {
	case GLUT_KEY_LEFT:
		shear_points_around_center_of_gravity(&(pg[cur_idx]), -SHEAR_OFFSET, 0.0f, aspect_ratio);
		glutPostRedisplay();
		break;
	case GLUT_KEY_RIGHT:
		shear_points_around_center_of_gravity(&(pg[cur_idx]), SHEAR_OFFSET, 0.0f, aspect_ratio);
		glutPostRedisplay();
		break;
	case GLUT_KEY_DOWN:
		shear_points_around_center_of_gravity(&(pg[cur_idx]), 0.0f, -SHEAR_OFFSET, aspect_ratio);
		glutPostRedisplay();
		break;
	case GLUT_KEY_UP:
		shear_points_around_center_of_gravity(&(pg[cur_idx]), 0.0f, SHEAR_OFFSET, aspect_ratio);
		glutPostRedisplay();
		break;
	}
}

void mousepress(int button, int state, int x, int y) {
	/* Case when status is wait_mode */
	if (cur_idx == -1) {
		/* Left click up activates select_mode */
		if (button == GLUT_LEFT_BUTTON && state == GLUT_UP) {
			/* Search target polygon */
			float x_normalized = 2.0f * ((float)x) / wd.width - 1.0f;
			float y_normalized = 2.0f * ((float)wd.height - y) / wd.height - 1.0f;

			for (int i = 0; i < MAX_NUMBER_OF_POLYGONS; i++) {
				if (!pg[i].is_occupied || pg[i].status.create_mode) continue;

				/* Calculate distance between center and click point */
				float dx = fabsf(x_normalized - pg[i].center_x);
				float dy = fabsf(y_normalized - pg[i].center_y) * aspect_ratio;
				if ((dx < CENTER_SELECTION_SENSITIVITY) && (dy < CENTER_SELECTION_SENSITIVITY)) {
					cur_idx = i; break;
				}
			}

			/* Activate select mode if target exists */
			if (cur_idx != -1) {
				pg[cur_idx].status.select_mode = true;
				fprintf(stdout, "Activating select mode\n");
			}
		}
		glutPostRedisplay();
		return;
	}
	
	/* Case when status is create_mode */
	if (pg[cur_idx].status.create_mode) {
		if ((button == GLUT_LEFT_BUTTON) && (state == GLUT_DOWN)) {
			int key_state = glutGetModifiers();
			if (key_state & GLUT_ACTIVE_SHIFT) {
				if (pg[cur_idx].n_points <= MAX_NUMBER_OF_VERTICES_PER_POLYGON)
					add_point(&(pg[cur_idx]), &wd, x, y);
				else
					fprintf(stdout, "Error: Maximum vertex limit exceeded!\n");
			}
		}
		glutPostRedisplay();
		return;
	}

	/* Case when status is select_mode */
	if (pg[cur_idx].status.select_mode) {
		/* Left click down -> Activate move_mode */
		if ((button == GLUT_LEFT_BUTTON) && (state == GLUT_DOWN)) {
			pg[cur_idx].status.move_mode = true;
			prev_x = x; prev_y = y;
			mouse_moved = false;
		}

		/* Left click up -> Deactivate move_mode */
		if ((button == GLUT_LEFT_BUTTON) && (state == GLUT_UP)) {
			pg[cur_idx].status.move_mode = false;

			/* Click up coordinates */
			float x_normalized = 2.0f * ((float)x) / wd.width - 1.0f;
			float y_normalized = 2.0f * ((float)wd.height - y) / wd.height - 1.0f;

			/* If no displacement, compare coordinates and reset to wait_mode */
			if (!mouse_moved) {
				float dx = fabsf(x_normalized - pg[cur_idx].center_x);
				float dy = fabsf(y_normalized - pg[cur_idx].center_y) * aspect_ratio;
				if ((dx < CENTER_SELECTION_SENSITIVITY) && (dy < CENTER_SELECTION_SENSITIVITY)) {
					pg[cur_idx].status.select_mode = 0;
					cur_idx = -1;
					fprintf(stdout, "Resetting to wait mode\n");
				}
			}
			else
				fprintf(stdout, "Deactivating move mode\n");
		}

		/* Right click down -> Activate rotation mode */
		if ((button == GLUT_RIGHT_BUTTON) && (state == GLUT_DOWN)) {
			pg[cur_idx].status.rotation_mode = true;
			prev_x = x; prev_y = y;
		}

		/* Right click up -> Deactivate rotation mode */
		if ((button == GLUT_RIGHT_BUTTON) && (state == GLUT_UP))
			pg[cur_idx].status.rotation_mode = false;

		glutPostRedisplay();
		return;
	}
}

void mousemove(int x, int y) {
	if (cur_idx == -1 || !pg[cur_idx].status.select_mode) return;

	/* Drag mouse at move_mode */
	if (pg[cur_idx].status.move_mode) {
		mouse_moved = true;
		float delx = 2.0f * ((float) x - prev_x) / wd.width;
		float dely = 2.0f * ((float) prev_y - y) / wd.height;
		prev_x = x, prev_y = y;
		move_points(&(pg[cur_idx]), delx, dely);
		update_center_of_gravity(&(pg[cur_idx]));
		glutPostRedisplay();
	}

	/* Drag mouse at rotation_mode, clockwise rotation when right dragged */
	if (pg[cur_idx].status.rotation_mode) {
		float delx = (float)(x - prev_x);
		float sensitivity = 0.5f;
		rotate_points_around_center_of_gravity(&(pg[cur_idx]), -delx * sensitivity, aspect_ratio);
		prev_x = x;
		glutPostRedisplay();
	}
}
	
void reshape(int width, int height) {
	/* Update window size */
	fprintf(stdout, "### The new window size is %dx%d.\n", width, height);
	wd.width = width, wd.height = height;

	/* Update aspect ratio */
	if (height <= 0) height = 1;
	aspect_ratio = (float)width / (float)height;

	glViewport(0, 0, wd.width, wd.height);
}

void close(void) {
	fprintf(stdout, "\nThe control is at the callback function now\n");
}
/********************************* End of GLUT callbacks *********************************/

void initialize_polygon_editor(void) {
	wd.width = 800, wd.height = 600;
	wd.initial_anchor_x = 500, wd.initial_anchor_y = 200;
}

void register_callbacks(void) {
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutMouseWheelFunc(wheel);
	glutSpecialFunc(special);
	glutMouseFunc(mousepress);
	glutMotionFunc(mousemove);
	glutReshapeFunc(reshape);
	glutCloseFunc(close);
}

void initialize_renderer(void) {
	register_callbacks();

	glPointSize(5.0);
	glClearColor(WAIT_BACKGROUND_COLOR, 1.0f);
}

void initialize_glew(void) {
	GLenum error;

	glewExperimental = TRUE;
	error = glewInit();
	if (error != GLEW_OK) {
		fprintf(stderr, "Error: %s\n", glewGetErrorString(error));
		exit(-1);
	}
	fprintf(stdout, "*********************************************************\n");
	fprintf(stdout, " - GLEW version supported: %s\n", glewGetString(GLEW_VERSION));
	fprintf(stdout, " - OpenGL renderer: %s\n", glGetString(GL_RENDERER));
	fprintf(stdout, " - OpenGL version supported: %s\n", glGetString(GL_VERSION));
	fprintf(stdout, "*********************************************************\n\n");
}

void greetings(char *program_name, char messages[][256], int n_message_lines) {
	fprintf(stdout, "**************************************************************\n\n");
	fprintf(stdout, "  PROGRAM NAME: %s\n\n", program_name);
	fprintf(stdout, "    This program was coded by 20221629 HanKwanwoo\n");
	fprintf(stdout, "      of Dept. of Comp. Sci. & Eng., Sogang University.\n\n");

	for (int i = 0; i < n_message_lines; i++)
		fprintf(stdout, "%s\n", messages[i]);
	fprintf(stdout, "\n**************************************************************\n\n");

	initialize_glew();
}

#define N_MESSAGE_LINES 5
int main(int argc, char *argv[]) {
	srand((unsigned int)time(NULL));
	
	char program_name[64] = "Sogang CSE4170 SimplefreeGLUTcode_Polygon_Editor";
	char messages[N_MESSAGE_LINES][256] = {
		"    - Edit: 'S/s'(Create polygon), 'E/e'(End create), 'C/c'(Clear polygon)",
		"    - View: 'Space'(Toggle fill), '1/2/3'(Adjust RGB value)",
		"    - Transform: Mouse Wheel(Scale), Arrow Keys(Shear)",
		"    - Interaction: L-Drag(Move), R-Drag(Rotate), 'A'(Animation)",
		"    - System: 'F'(Exit Program)"
	};

	glutInit(&argc, argv);
	initialize_polygon_editor();

	glutInitContextVersion(4, 0);
	glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);

	glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);

	glutInitWindowSize(wd.width, wd.height);
	glutInitWindowPosition(wd.initial_anchor_x, wd.initial_anchor_y);
	glutCreateWindow(program_name);

	greetings(program_name, messages, N_MESSAGE_LINES);
	initialize_renderer();

	glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
	
	glutMainLoop();
	fprintf(stdout, "\nExit program\n");
	return 0;
}
