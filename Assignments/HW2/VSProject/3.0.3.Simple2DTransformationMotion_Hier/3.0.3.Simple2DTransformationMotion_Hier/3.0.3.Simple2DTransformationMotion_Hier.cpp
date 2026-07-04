#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <GL/glew.h>
#include <GL/freeglut.h>

#include "Shaders/LoadShaders.h"
GLuint h_ShaderProgram; // handle to shader program
GLint loc_ModelViewProjectionMatrix, loc_primitive_color; // indices of uniform variables

#include <glm/gtc/matrix_transform.hpp> // translate, rotate, scale, ortho, etc.
glm::mat4 ModelViewProjectionMatrix;
glm::mat4 ViewMatrix, ProjectionMatrix, ViewProjectionMatrix;

#define TO_RADIAN 0.01745329252f
#define TO_DEGREE 57.295779513f
#define BUFFER_OFFSET(offset) ((GLvoid *) (offset))

#define LOC_VERTEX 0

#define RADIUS_MIN 10.0f
#define RADIUS_MAX 400.0f
#define SPEED_MIN 0.0f
#define SPEED_MAX 30.0f
#define SCALE_MIN 0.2f
#define SCALE_MAX 4.0f
#define LEVEL_COUNT_MAX 10

float zoom_factor = 1.0f;
int win_width = 0, win_height = 0; 
float centerx = 0.0f, centery = 0.0f;

/* 2D 물체 정의 부분은 objects.h 파일로 분리
새로운 물체 추가 시 prepare_scene() 함수에서 해당 물체에 대한 prepare_***() 함수를 수행함.
cleanup() 함수에서 해당 resource를 free 시킴. */
#include "objects.h"

bool leftbuttonpressed = false;
bool animation_mode = true;

int total_level = 4;
int selected_level = 1;

float level_phase[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
float level_radius[5] = { 0.0f, 200.0f, 150.0f, 100.0f, 50.0f };
float level_speed[5] = { 0.0f, 1.0f, 0.5f, 2.0f, 10.0f };
float level_scale[5] = { 1.3f, 0.8f, 1.0f, 1.0f, 1.0f };
int level_count[5] = { 1, 2, 2, 1, 4 };

bool draw_level[5] = { false, };
bool halt_level[5] = { false, };
bool lissajous_mode = false;
bool bounce_mode = false;

unsigned int timestamp = 0;

void timer(int value) {
	if (glutGetWindow() == 0) return;
	if (animation_mode) {
		for (int i = 1; i <= 4; i++) {
			if (!halt_level[i]) {
				level_phase[i] += level_speed[i];
				if (level_phase[i] > 36000.0f)
					level_phase[i] -= 36000.0f;
			}
		}
		timestamp = (timestamp + 1) % UINT_MAX;
	}
	glutPostRedisplay();
	glutTimerFunc(10, timer, 0);
}

void update_title() {
	char title[256];
	if (!animation_mode)
		sprintf(title, "Pause mode");
	else {
		sprintf(title, "LEVEL %d SELECTED | [Count: %d] [Speed: %.1f] [Radius: %.1f] [Scale: %.1f] [Halt: %s] [8-curve mode: %s] [Bounce mode: %s]",
			selected_level,
			level_count[selected_level],
			level_speed[selected_level],
			level_radius[selected_level],
			level_scale[selected_level],
			halt_level[selected_level] ? "true" : "false",
			lissajous_mode ? "true" : "false",
			bounce_mode ? "true" : "false"
		);
	}
	glutSetWindowTitle(title);
}

void display(void) {
	glm::mat4 ModelMatrix;
	glClear(GL_COLOR_BUFFER_BIT);
	
	/* Drawing level0 at center */
	ModelMatrix = glm::mat4(1.0f);
	glm::mat4 ModelMatrix_0;
	ModelMatrix_0 = glm::translate(ModelMatrix, glm::vec3(centerx, centery, 0.0f));
	ModelViewProjectionMatrix = ViewProjectionMatrix * ModelMatrix_0;
	glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
    draw_house();

	/* Drawing level1 */
	if (draw_level[1]) {
		for (int i = 0; i < level_count[1]; i++) {
			/* Square orbit */
			int period = 1600;
			int current_dist = (int)fmod(level_phase[1] + i * (period / level_count[1]), (float)period);
			float tx, ty;
			float half_side = level_radius[1];
			float side_len = 2.0f * half_side;

			/* Determine current side and progress */
			int side_num = current_dist * 4 / period;
			float progress = (float)(current_dist % (period / 4)) / (period / 4);
			float pos = progress * side_len - half_side;

			/* Set coordinates based on side number */
			if (side_num == 0) { tx = pos; ty = half_side; } // Top
			else if (side_num == 1) { tx = half_side; ty = -pos; } // Right
			else if (side_num == 2) { tx = -pos; ty = -half_side; } // Bottom
			else { tx = -half_side; ty = pos; } // Left

			/* Separate translate and draw matrix */
			glm::mat4 ModelMatrix_1_no_scale, ModelMatrix_1;
			ModelMatrix_1_no_scale = glm::translate(ModelMatrix_0, glm::vec3(tx, ty, 0.0f));
			ModelMatrix_1 = glm::rotate(ModelMatrix_1_no_scale, -side_num * 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));

			/* Bouncing mode */
			if (bounce_mode) {
				float squash = 1.0f + 0.3f * sin(level_phase[1] * 0.1f);
				float stretch = 1.0f / squash;
				ModelMatrix_1 = glm::scale(ModelMatrix_1, glm::vec3(squash * level_scale[1], stretch * level_scale[1], 1.0f));
			}
			/* Normal orbit */
			else
				ModelMatrix_1 = glm::scale(ModelMatrix_1, glm::vec3(level_scale[1], level_scale[1], 1.0f));

			ModelViewProjectionMatrix = ViewProjectionMatrix * ModelMatrix_1;
			glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
			draw_radar();
			
			/* Drawing level2 */
			if (draw_level[2]) {
				for (int j = 0; j < level_count[2]; j++) {
					float angle_offset = j * (360.0f / level_count[2]);
					glm::mat4 ModelMatrix_2_no_scale, ModelMatrix_2;

					/* 8-curve mode */
					if (lissajous_mode) {
						/* Calculate lissajous curve equation */
						float current_phase = (level_phase[2] + angle_offset) * TO_RADIAN;
						float tx = level_radius[2] * cos(current_phase);
						float ty = level_radius[2] * sin(current_phase * 2.0f) * 0.5f;
						/* Airplane heads front */
						float tangent_angle = atan2(cos(current_phase * 2.0f), -sin(current_phase));

						ModelMatrix_2_no_scale = glm::translate(ModelMatrix_1_no_scale, glm::vec3(tx, ty, 0.0f));
						ModelMatrix_2_no_scale = glm::rotate(ModelMatrix_2_no_scale, tangent_angle + 90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
					}
					/* sine-curve mode */
					else {
						float wavy_r = (level_radius[2] / 2) * sin(level_phase[2] * 0.05f) + (level_radius[2] / 2);
						ModelMatrix_2_no_scale = glm::rotate(ModelMatrix_1_no_scale, -(angle_offset + level_phase[2]) * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
						ModelMatrix_2_no_scale = glm::translate(ModelMatrix_2_no_scale, glm::vec3(wavy_r, 0.0f, 0.0f));
					}

					/* Common scaling and draw */
					ModelMatrix_2 = glm::scale(ModelMatrix_2_no_scale, glm::vec3(level_scale[2], level_scale[2], 1.0f));
					ModelViewProjectionMatrix = ViewProjectionMatrix * ModelMatrix_2;
					glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
					draw_airplane();
					
					/* Drawing level3 */
					if (draw_level[3]) {
						for (int k = 0; k < level_count[3]; k++) {
							float angle_offset = k * 360.0f / level_count[3];
							float scale_val = level_scale[3] + 0.5f * sin(level_phase[3] * 0.05f);

							glm::mat4 ModelMatrix_3_no_scale, ModelMatrix_3;
							ModelMatrix_3_no_scale = glm::rotate(ModelMatrix_2_no_scale, -(angle_offset + level_phase[3]) * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
							ModelMatrix_3_no_scale = glm::translate(ModelMatrix_3_no_scale, glm::vec3(level_radius[3], 0.0f, 0.0f));
							ModelMatrix_3 = glm::scale(ModelMatrix_3_no_scale, glm::vec3(scale_val, scale_val, 1.0f));
							ModelMatrix_3 = glm::rotate(ModelMatrix_3, -90.0f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
							ModelViewProjectionMatrix = ViewProjectionMatrix * ModelMatrix_3;
							glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
							draw_missile();

							/* Drawing level4 */
							if (draw_level[4]) {
								for (int l = 0; l < level_count[4]; l++) {
									float angle_offset = l * 360.0f / level_count[4];

									glm::mat4 ModelMatrix_4_no_scale, ModelMatrix_4;
									ModelMatrix_4_no_scale = glm::rotate(ModelMatrix_3_no_scale, -(angle_offset + level_phase[4]) * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
									ModelMatrix_4_no_scale = glm::translate(ModelMatrix_4_no_scale, glm::vec3(level_radius[4], 0.0f, 0.0f));
									ModelMatrix_4 = glm::rotate(ModelMatrix_4_no_scale, 180.f * TO_RADIAN, glm::vec3(0.0f, 0.0f, 1.0f));
									ModelMatrix_4 = glm::scale(ModelMatrix_4, glm::vec3(level_scale[4], level_scale[4], 1.0f));
									ModelViewProjectionMatrix = ViewProjectionMatrix * ModelMatrix_4;
									glUniformMatrix4fv(loc_ModelViewProjectionMatrix, 1, GL_FALSE, &ModelViewProjectionMatrix[0][0]);
									draw_sword();
								}
							}
						}
					}
				}
			}
		}
	}
	update_title();
	glFlush();
}   

void keyboard(unsigned char key, int x, int y) {
	switch (key) {
	/* Toggle animation mode */
	case 'A':
	case 'a':
		animation_mode = !animation_mode;
		break;

	/* Select level */
	case '1':
	case '2':
	case '3':
	case '4':
		selected_level = key - '0';
		break;

	/* Toggle draw mode */
	case 'D':
	case 'd': {
		if (selected_level == -1) break;
		/* Deactivate all lower levels when toggle off */
		if (draw_level[selected_level]) {
			draw_level[selected_level] = false;
			for (int i = selected_level + 1; i <= total_level; i++)
				draw_level[i] = false;
		}
		/* Check higher levels when toggle on */
		else {
			bool drawable = true;
			for (int i = 1; i < selected_level; i++) {
				if (!draw_level[i]) {
					drawable = false;
					break;
				}
			}
			/* Activate current level when drawable */
			if (drawable)
				draw_level[selected_level] = true;
		}
		glutPostRedisplay();
		break;
	}

	/* Toggle halt mode */
	case 'H':
	case 'h':
		if (selected_level == -1) break;
		halt_level[selected_level] = !halt_level[selected_level];
		glutPostRedisplay();
		break;

	/* Manipulate radius */
	case '[':
		if (selected_level == -1) break;
		if (level_radius[selected_level] - 10.0f >= RADIUS_MIN)
			level_radius[selected_level] -= 10.0f;
		glutPostRedisplay();
		break;
	case ']':
		if (selected_level == -1) break;
		if (level_radius[selected_level] + 10.0f <= RADIUS_MAX)
			level_radius[selected_level] += 10.0f;
		glutPostRedisplay();
		break;

	/* Manipulate speed */
	case '-':
		if (selected_level == -1) break;
		if (level_speed[selected_level] - 0.1f >= SPEED_MIN)
			level_speed[selected_level] -= 0.1f;
		glutPostRedisplay();
		break;
	case '=': // '+' key
		if (selected_level == -1) break;
		if (level_speed[selected_level] + 0.1f <= SPEED_MAX)
			level_speed[selected_level] += 0.1f;
		glutPostRedisplay();
		break;

	/* Manipulate scale */
	case 'o':
	case 'O':
		if (selected_level == -1) break;
		if (level_scale[selected_level] - 0.1f >= SCALE_MIN)
			level_scale[selected_level] -= 0.1f;
		glutPostRedisplay();
		break;
	case 'p':
	case 'P':
		if (selected_level == -1) break;
		if (level_scale[selected_level] + 0.1f <= SCALE_MAX)
			level_scale[selected_level] += 0.1f;
		glutPostRedisplay();
		break;
	/* Activate lissajous curve(8-curve) orbit */
	case '8':
		if (selected_level == -1) break;
		lissajous_mode = !lissajous_mode;
		break;
	/* Activate bouncing effect */
	case 'B':
	case 'b':
		bounce_mode = !bounce_mode;
		break;
	/* Exit */
	case 27: // ESC key
		glutLeaveMainLoop(); // Incur destruction callback for cleanups.
		break;
	}
}

void special_key(int key, int x, int y) {
	switch (key) {
	/* Manipulate object counts */
	case GLUT_KEY_UP:
		if (selected_level == -1) break;
		if (level_count[selected_level] < LEVEL_COUNT_MAX)
			level_count[selected_level]++;
		glutPostRedisplay();
		break;
	case GLUT_KEY_DOWN:
		if (selected_level == -1) break;
		if (level_count[selected_level] > 1)
			level_count[selected_level]--;
		glutPostRedisplay();
		break;
	}
}

void mouse(int button, int state, int x, int y) {
	if ((button == GLUT_LEFT_BUTTON) && (state == GLUT_DOWN))
		leftbuttonpressed = true;
	else if ((button == GLUT_LEFT_BUTTON) && (state == GLUT_UP))
		leftbuttonpressed = false;
}

void motion(int x, int y) {
    if (leftbuttonpressed) {
        centerx = x - win_width / 2.0f;
        centery = (win_height - y) - win_height / 2.0f;
        glutPostRedisplay();
    }
}

void reshape(int width, int height) {
	win_width = width, win_height = height;
  	glViewport(0, 0, win_width, win_height);
	ProjectionMatrix = glm::ortho(-win_width * zoom_factor / 2.0f, win_width * zoom_factor / 2.0f,
		-win_height * zoom_factor / 2.0f, win_height * zoom_factor / 2.0f,
		-1000.0f, 1000.0f);
	ViewProjectionMatrix = ProjectionMatrix * ViewMatrix;

	update_axes();

	glutPostRedisplay();
}

void mouse_wheel(int wheel, int direction, int x, int y) {
	if (direction > 0)
		zoom_factor *= 0.95f;
	else
		zoom_factor *= 1.05f;

	/* Set limit to zoom rate */
	if (zoom_factor < 0.1f) zoom_factor = 0.1f;
	if (zoom_factor > 10.0f) zoom_factor = 10.0f;

	/* Recalculate projection matrix */
	reshape(win_width, win_height);
	glutPostRedisplay();
}

void cleanup(void) {
	glDeleteVertexArrays(1, &VAO_axes);
	glDeleteBuffers(1, &VBO_axes);

	glDeleteVertexArrays(1, &VAO_airplane);
	glDeleteBuffers(1, &VBO_airplane);

	glDeleteVertexArrays(1, &VAO_shirt);
	glDeleteBuffers(1, &VBO_shirt);

	glDeleteVertexArrays(1, &VAO_house);
	glDeleteBuffers(1, &VBO_house);

	glDeleteVertexArrays(1, &VAO_car);
	glDeleteBuffers(1, &VBO_car);

	glDeleteVertexArrays(1, &VAO_cocktail);
	glDeleteBuffers(1, &VBO_cocktail);

	glDeleteVertexArrays(1, &VAO_car2);
	glDeleteBuffers(1, &VBO_car2);

	glDeleteVertexArrays(1, &VAO_hat);
	glDeleteBuffers(1, &VBO_hat);

	glDeleteVertexArrays(1, &VAO_cake);
	glDeleteBuffers(1, &VBO_cake);

	glDeleteVertexArrays(1, &VAO_sword);
	glDeleteBuffers(1, &VBO_sword);

	glDeleteVertexArrays(1, &VAO_missile);
	glDeleteBuffers(1, &VBO_missile);

	glDeleteVertexArrays(1, &VAO_radar);
	glDeleteBuffers(1, &VBO_radar);
}

void register_callbacks(void) {
	glutDisplayFunc(display);
	glutKeyboardFunc(keyboard);
	glutSpecialFunc(special_key);
	glutMouseFunc(mouse);
	glutMotionFunc(motion);
	glutMouseWheelFunc(mouse_wheel);
	glutReshapeFunc(reshape);
	glutTimerFunc(10, timer, 0); // animation_mode = true
	glutCloseFunc(cleanup);
}

void prepare_shader_program(void) {
	ShaderInfo shader_info[3] = {
		{ GL_VERTEX_SHADER, "Shaders/simple.vert" },
		{ GL_FRAGMENT_SHADER, "Shaders/simple.frag" },
		{ GL_NONE, NULL }
	};

	h_ShaderProgram = LoadShaders(shader_info);
	glUseProgram(h_ShaderProgram);

	loc_ModelViewProjectionMatrix = glGetUniformLocation(h_ShaderProgram, "u_ModelViewProjectionMatrix");
	loc_primitive_color = glGetUniformLocation(h_ShaderProgram, "u_primitive_color");
}

void initialize_OpenGL(void) {
	glEnable(GL_MULTISAMPLE); 
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	
	glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
	ViewMatrix = glm::mat4(1.0f);
}

void prepare_scene(void) {
	prepare_axes();
	prepare_airplane();
	prepare_shirt();
	prepare_house();
	prepare_car();
	prepare_cocktail();
	prepare_car2();
	prepare_hat();
	prepare_cake();
	prepare_sword();
	prepare_missile();
	prepare_radar();
}

void initialize_renderer(void) {
	register_callbacks();
	prepare_shader_program(); 
	initialize_OpenGL();
	prepare_scene();
}

void initialize_glew(void) {
	GLenum error;

	glewExperimental = GL_TRUE;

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
	fprintf(stdout, "    This program was coded for CSE4170 students\n");
	fprintf(stdout, "      of Dept. of Comp. Sci. & Eng., Sogang University.\n\n");

	for (int i = 0; i < n_message_lines; i++)
		fprintf(stdout, "%s\n", messages[i]);
	fprintf(stdout, "\n**************************************************************\n\n");

	initialize_glew();
}

#define N_MESSAGE_LINES 13
int main(int argc, char *argv[]) {
	char program_name[64] = "cse20221629 Interactive Motion Hierarchy Simulator";
	char messages[N_MESSAGE_LINES][256] = {
		"    - Select level: '1', '2', '3', '4'",
		"    - Draw level: 'D'",
		"    - Toggle animation: 'A'",
		"    - Halt level: 'H'",
		"    - Adjust level count: ArrowUp / ArrowDown",
		"    - Adjust level speed: '-' / '='",
		"    - Adjust level radius: '[' / ']'",
		"    - Adjust level scale: 'O' / 'P'",
		"    - Activate bouncing radar: 'B'",
		"    - Activate 8-curve airplane: '8'",
		"    - Move level0: Mouse left click",
		"    - Zoom in / out: Mouse wheel up / down",
		"    - Quit: 'ESC'",
	};

	glutInit (&argc, argv);
 	glutInitDisplayMode(GLUT_RGBA | GLUT_MULTISAMPLE);
	glutInitWindowSize (1200, 800);
	glutInitContextVersion(3, 3);
	glutInitContextProfile(GLUT_CORE_PROFILE);
	glutCreateWindow(program_name);

	greetings(program_name, messages, N_MESSAGE_LINES);
	initialize_renderer();

	glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_GLUTMAINLOOP_RETURNS);
	glutMainLoop();
	return 0;
}


