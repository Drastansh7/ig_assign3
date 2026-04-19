// CS6533 hw3 — rolling sphere + shadows / lighting (shader path)
#include "Angel-yjc.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

typedef Angel::vec3 color3;
typedef Angel::vec3 point3;

GLuint Angel::InitShader(const char* vShaderFile, const char* fShaderFile);

GLuint program;
GLuint ground_buffer;
GLuint axes_buffer;
GLuint sphere_buffer;

GLfloat fovy = 50.0f;
GLfloat aspect = 1.0f;
GLfloat zNear = 0.1f;
GLfloat zFar = 250.0f;

vec4 init_eye(7.0f, 3.0f, -10.0f, 1.0f);
vec4 eye = init_eye;

const vec3 A(3.0f, 1.0f, 5.0f);
const vec3 B(-2.0f, 1.0f, -2.5f);
const vec3 C(2.0f, 1.0f, -4.0f);

vec3 path_start[3] = { A, B, C };
vec3 path_end[3] = { B, C, A };
float path_len[3];

int roll_seg = 0;
float seg_progress = 0.0f;
vec3 sphere_center = A;
mat4 accum_rot(1.0f);

bool began_rolling = false;
bool rolling_paused = false;

int sphere_num_vertices = 0;

static int roll_prev_ms = -1;

static const float ROLL_SPEED = 1.65f;
static const float SPHERE_RADIUS = 1.0f;

const vec4 L_shadow(-14.0f, 12.0f, -3.0f, 1.0f);
const color3 shadow_color(0.25f, 0.25f, 0.25f);
const float shadow_alpha = 0.65f;

bool option_shadow = true;
bool option_lighting = false;
bool option_wireframe = false;
enum { SHADE_FLAT = 0, SHADE_SMOOTH = 1 };
int option_shading = SHADE_SMOOTH;
enum { LIGHT_POINT = 0, LIGHT_SPOT = 1 };
int option_light_source = LIGHT_SPOT;

static mat4 shadow_matrix_from_light(const vec4& Lh) {
    float lx = Lh.x;
    float ly = Lh.y;
    float lz = Lh.z;
    mat4 N = mat4(ly, 0.0f, 0.0f, 0.0f,
                  -lx, 0.0f, -lz, -1.0f,
                  0.0f, 0.0f, ly, 0.0f,
                  0.0f, 0.0f, 0.0f, ly);
    vec4 testp(0.0f, 1.0f, 0.0f, 1.0f);
    vec4 q = N * testp;
    if (q.w < 0.0f)
        N = N * (-1.0f);
    return N;
}

struct VertexFull {
    point3 pos;
    point3 nflat;
    point3 nsmooth;
    color3 col;
};

static bool read_sphere_file(const char* filename, std::vector<VertexFull>& out) {
    std::ifstream in(filename);
    if (!in) {
        std::cerr << "can't open " << filename << "\n";
        return false;
    }
    const color3 gold(1.0f, 0.84f, 0.0f);
    int nTri;
    in >> nTri;
    if (!in || nTri <= 0) return false;
    for (int t = 0; t < nTri; ++t) {
        int nv;
        in >> nv;
        if (nv != 3) return false;
        point3 tri[3];
        for (int k = 0; k < 3; ++k) {
            float x, y, z;
            in >> x >> y >> z;
            if (!in) return false;
            tri[k] = point3(x, y, z);
        }
        vec3 e1 = tri[1] - tri[0];
        vec3 e2 = tri[2] - tri[0];
        vec3 fn = cross(e1, e2);
        float ln = length(fn);
        if (ln > 1e-20f)
            fn = fn / ln;
        else
            fn = vec3(0.0f, 1.0f, 0.0f);
        for (int k = 0; k < 3; ++k) {
            VertexFull v;
            v.pos = tri[k];
            v.nflat = fn;
            vec3 sn = tri[k];
            float sl = length(sn);
            v.nsmooth = (sl > 1e-20f) ? (sn / sl) : vec3(0.0f, 1.0f, 0.0f);
            v.col = gold;
            out.push_back(v);
        }
    }
    return true;
}

static GLsizei stride_vf() {
    return sizeof(VertexFull);
}

static void setup_vf_attribs(int num_vertices) {
    GLuint vPosition = glGetAttribLocation(program, "vPosition");
    GLuint vNormalFlat = glGetAttribLocation(program, "vNormalFlat");
    GLuint vNormalSmooth = glGetAttribLocation(program, "vNormalSmooth");
    GLuint vColor = glGetAttribLocation(program, "vColor");

    GLsizeiptr stride = stride_vf();
    glEnableVertexAttribArray(vPosition);
    glVertexAttribPointer(vPosition, 3, GL_FLOAT, GL_FALSE, stride,
                          BUFFER_OFFSET(0));
    glEnableVertexAttribArray(vNormalFlat);
    glVertexAttribPointer(vNormalFlat, 3, GL_FLOAT, GL_FALSE, stride,
                          BUFFER_OFFSET(sizeof(point3)));
    glEnableVertexAttribArray(vNormalSmooth);
    glVertexAttribPointer(vNormalSmooth, 3, GL_FLOAT, GL_FALSE, stride,
                          BUFFER_OFFSET(sizeof(point3) * 2));
    glEnableVertexAttribArray(vColor);
    glVertexAttribPointer(vColor, 3, GL_FLOAT, GL_FALSE, stride,
                          BUFFER_OFFSET(sizeof(point3) * 3));
}

static void disable_vf_attribs() {
    GLuint vPosition = glGetAttribLocation(program, "vPosition");
    GLuint vNormalFlat = glGetAttribLocation(program, "vNormalFlat");
    GLuint vNormalSmooth = glGetAttribLocation(program, "vNormalSmooth");
    GLuint vColor = glGetAttribLocation(program, "vColor");
    glDisableVertexAttribArray(vPosition);
    glDisableVertexAttribArray(vNormalFlat);
    glDisableVertexAttribArray(vNormalSmooth);
    glDisableVertexAttribArray(vColor);
}

void draw_vf_obj(GLuint buffer, int num_vertices) {
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    setup_vf_attribs(num_vertices);
    glDrawArrays(GL_TRIANGLES, 0, num_vertices);
    disable_vf_attribs();
}

void draw_vf_lines(GLuint buffer, int num_vertices) {
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    setup_vf_attribs(num_vertices);
    glDrawArrays(GL_LINES, 0, num_vertices);
    disable_vf_attribs();
}

static void set_lit_uniforms(const mat4& mv, int sphere_norm_mode) {
    GLint loc;

    loc = glGetUniformLocation(program, "draw_kind");
    glUniform1i(loc, 1);

    loc = glGetUniformLocation(program, "normal_matrix");
    mat3 nm = NormalMatrix(mv, 0);
    glUniformMatrix3fv(loc, 1, GL_TRUE, nm);

    loc = glGetUniformLocation(program, "draw_kind");
    glUniform1i(loc, 1);

    loc = glGetUniformLocation(program, "sphere_normal_mode");
    glUniform1i(loc, sphere_norm_mode);

    vec4 ga(1.0f, 1.0f, 1.0f, 1.0f);
    glUniform4fv(glGetUniformLocation(program, "global_ambient"), 1, ga);

    vec4 dir_dir(0.1f, 0.0f, -1.0f, 0.0f);
    glUniform4fv(glGetUniformLocation(program, "light_dir_eye"), 1, dir_dir);

    glUniform4fv(glGetUniformLocation(program, "dir_ambient"), 1,
                 vec4(0.0f, 0.0f, 0.0f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "dir_diffuse"), 1,
                 vec4(0.8f, 0.8f, 0.8f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "dir_specular"), 1,
                 vec4(0.2f, 0.2f, 0.2f, 1.0f));

    glUniform4fv(glGetUniformLocation(program, "pos_ambient"), 1,
                 vec4(0.0f, 0.0f, 0.0f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "pos_diffuse"), 1,
                 vec4(1.0f, 1.0f, 1.0f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "pos_specular"), 1,
                 vec4(1.0f, 1.0f, 1.0f, 1.0f));

    glUniform1f(glGetUniformLocation(program, "att_const"), 2.0f);
    glUniform1f(glGetUniformLocation(program, "att_linear"), 0.01f);
    glUniform1f(glGetUniformLocation(program, "att_quad"), 0.001f);

    glUniform1i(glGetUniformLocation(program, "pos_light_spot"),
                (option_light_source == LIGHT_SPOT) ? 1 : 0);
    glUniform1f(glGetUniformLocation(program, "spot_exponent"), 15.0f);
    glUniform1f(glGetUniformLocation(program, "spot_cutoff_cos"),
                cos(20.0f * float(M_PI) / 180.0f));
}

static void set_unlit_uniforms() {
    glUniform1i(glGetUniformLocation(program, "draw_kind"), 0);
    glUniform1i(glGetUniformLocation(program, "unlit_color_mode"), 0);
}

static void set_shadow_uniforms() {
    glUniform1i(glGetUniformLocation(program, "draw_kind"), 0);
    glUniform1i(glGetUniformLocation(program, "unlit_color_mode"), 1);
    glUniform4fv(glGetUniformLocation(program, "shadow_color_u"), 1,
                 vec4(shadow_color.x, shadow_color.y, shadow_color.z,
                      shadow_alpha));
}

void init(const std::vector<VertexFull>& sphere_verts) {
    sphere_num_vertices = static_cast<int>(sphere_verts.size());

    const point3 green(0.0f, 1.0f, 0.0f);
    const point3 upn(0.0f, 1.0f, 0.0f);

    VertexFull ground[6];
    ground[0].pos = point3(5.0f, 0.0f, 8.0f);
    ground[1].pos = point3(5.0f, 0.0f, -4.0f);
    ground[2].pos = point3(-5.0f, 0.0f, -4.0f);
    ground[3] = ground[2];
    ground[4].pos = point3(-5.0f, 0.0f, 8.0f);
    ground[5] = ground[0];

    for (int i = 0; i < 6; ++i) {
        ground[i].nflat = upn;
        ground[i].nsmooth = upn;
        ground[i].col = green;
    }

    const float eps = 0.02f;
    const float ax = 7.0f;
    VertexFull ax_pts[6];
    color3 rc(1.0f, 0.0f, 0.0f);
    color3 gc(1.0f, 0.0f, 1.0f);
    color3 bc(0.0f, 0.0f, 1.0f);
    ax_pts[0].pos = point3(-ax, eps, 0.0f);
    ax_pts[1].pos = point3(ax, eps, 0.0f);
    ax_pts[2].pos = point3(0.0f, 0.0f, 0.0f);
    ax_pts[3].pos = point3(0.0f, ax, 0.0f);
    ax_pts[4].pos = point3(0.0f, eps, -ax);
    ax_pts[5].pos = point3(0.0f, eps, ax);
    for (int i = 0; i < 6; ++i) {
        ax_pts[i].nflat = point3(0.0f);
        ax_pts[i].nsmooth = point3(0.0f);
    }
    ax_pts[0].col = ax_pts[1].col = rc;
    ax_pts[2].col = ax_pts[3].col = gc;
    ax_pts[4].col = ax_pts[5].col = bc;

    glGenBuffers(1, &ground_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, ground_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(ground), ground, GL_STATIC_DRAW);

    glGenBuffers(1, &axes_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, axes_buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(ax_pts), ax_pts, GL_STATIC_DRAW);

    glGenBuffers(1, &sphere_buffer);
    glBindBuffer(GL_ARRAY_BUFFER, sphere_buffer);
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(VertexFull) * sphere_verts.size(),
                 sphere_verts.data(), GL_STATIC_DRAW);

    program = InitShader("vshader42.glsl", "fshader42.glsl");

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.529f, 0.807f, 0.92f, 0.0f);
    glLineWidth(1.5f);

    for (int i = 0; i < 3; ++i)
        path_len[i] = length(path_end[i] - path_start[i]);
}

static void update_rolling(float dt) {
    if (dt <= 0.0f) return;
    float rem = ROLL_SPEED * dt;
    const float r = SPHERE_RADIUS;

    while (rem > 1e-7f) {
        vec3 P0 = path_start[roll_seg];
        vec3 P1 = path_end[roll_seg];
        vec3 delta = P1 - P0;
        float segLen = path_len[roll_seg];
        vec3 dir = delta / segLen;
        float left = segLen - seg_progress;
        float step = rem < left ? rem : left;

        vec3 axv = cross(vec3(0.0f, 1.0f, 0.0f), dir);
        float axmag = length(axv);
        if (axmag > 1e-6f) {
            axv = axv / axmag;
            float dtheta_deg = (step / r) * (180.0f / float(M_PI));
            accum_rot = Rotate(dtheta_deg, axv.x, axv.y, axv.z) * accum_rot;
        }

        seg_progress += step;
        sphere_center = P0 + dir * seg_progress;
        rem -= step;

        if (seg_progress >= segLen - 1e-5f) {
            sphere_center = P1;
            seg_progress = 0.0f;
            roll_seg = (roll_seg + 1) % 3;
        }
    }
}

static void draw_ground_pass(const mat4& base_mv) {
    GLuint model_view = glGetUniformLocation(program, "model_view");

    if (!option_lighting) {
        set_unlit_uniforms();
        glUniformMatrix4fv(model_view, 1, GL_TRUE, base_mv);
        draw_vf_obj(ground_buffer, 6);
        return;
    }

    mat4 mv = base_mv;
    set_lit_uniforms(mv, 0);
    glUniform4fv(glGetUniformLocation(program, "mat_ambient"), 1,
                 vec4(0.2f, 0.2f, 0.2f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "mat_diffuse"), 1,
                 vec4(0.0f, 1.0f, 0.0f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "mat_specular"), 1,
                 vec4(0.0f, 0.0f, 0.0f, 1.0f));
    glUniform1f(glGetUniformLocation(program, "mat_shininess"), 1.0f);

    vec4 pos_eye = base_mv * L_shadow;
    glUniform4fv(glGetUniformLocation(program, "light_pos_eye"), 1, pos_eye);

    vec3 spot_w(-6.0f - (-14.0f), 0.0f - 12.0f, -4.5f - (-3.0f));
    spot_w = normalize(spot_w);
    vec4 sd = base_mv * vec4(spot_w.x, spot_w.y, spot_w.z, 0.0f);
    vec3 se = vec3(sd.x, sd.y, sd.z);
    if (length(se) > 1e-20f)
        se = normalize(se);
    glUniform3fv(glGetUniformLocation(program, "spot_dir_eye"), 1, se);

    glUniformMatrix4fv(model_view, 1, GL_TRUE, mv);
    draw_vf_obj(ground_buffer, 6);
}

static void draw_axes(const mat4& base_mv) {
    set_unlit_uniforms();
    glUniformMatrix4fv(glGetUniformLocation(program, "model_view"), 1, GL_TRUE,
                       base_mv);
    draw_vf_lines(axes_buffer, 6);
}

static void draw_sphere_main(const mat4& base_mv) {
    GLuint model_view = glGetUniformLocation(program, "model_view");
    mat4 mv_sphere =
        base_mv * Translate(sphere_center.x, sphere_center.y, sphere_center.z) *
        accum_rot;

    bool wire = option_wireframe;
    bool lit = option_lighting && !wire;

    if (!lit) {
        set_unlit_uniforms();
        glUniformMatrix4fv(model_view, 1, GL_TRUE, mv_sphere);
        if (wire)
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        draw_vf_obj(sphere_buffer, sphere_num_vertices);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        return;
    }

    int norm_mode = (option_shading == SHADE_FLAT) ? 1 : 2;
    set_lit_uniforms(mv_sphere, norm_mode);
    glUniform4fv(glGetUniformLocation(program, "mat_ambient"), 1,
                 vec4(0.2f, 0.2f, 0.2f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "mat_diffuse"), 1,
                 vec4(1.0f, 0.84f, 0.0f, 1.0f));
    glUniform4fv(glGetUniformLocation(program, "mat_specular"), 1,
                 vec4(1.0f, 0.84f, 0.0f, 1.0f));
    glUniform1f(glGetUniformLocation(program, "mat_shininess"), 125.0f);

    vec4 pos_eye = base_mv * L_shadow;
    glUniform4fv(glGetUniformLocation(program, "light_pos_eye"), 1, pos_eye);

    vec3 spot_w(-6.0f - (-14.0f), 0.0f - 12.0f, -4.5f - (-3.0f));
    spot_w = normalize(spot_w);
    vec4 sd = base_mv * vec4(spot_w.x, spot_w.y, spot_w.z, 0.0f);
    vec3 se = vec3(sd.x, sd.y, sd.z);
    if (length(se) > 1e-20f)
        se = normalize(se);
    glUniform3fv(glGetUniformLocation(program, "spot_dir_eye"), 1, se);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glUniformMatrix4fv(model_view, 1, GL_TRUE, mv_sphere);
    draw_vf_obj(sphere_buffer, sphere_num_vertices);
}

static void draw_shadow_obj(const mat4& base_mv) {
    mat4 N = shadow_matrix_from_light(L_shadow);
    mat4 mv_roll =
        Translate(sphere_center.x, sphere_center.y, sphere_center.z) * accum_rot;
    mat4 mv_sh = base_mv * N * mv_roll;

    set_shadow_uniforms();
    glUniformMatrix4fv(glGetUniformLocation(program, "model_view"), 1, GL_TRUE,
                       mv_sh);

    if (option_wireframe)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    else
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    draw_vf_obj(sphere_buffer, sphere_num_vertices);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void display(void) {
    GLuint projection = glGetUniformLocation(program, "projection");

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);

    mat4 p = Perspective(fovy, aspect, zNear, zFar);
    glUniformMatrix4fv(projection, 1, GL_TRUE, p);

    vec4 at(0.0f, 0.0f, 0.0f, 1.0f);
    vec4 up(0.0f, 1.0f, 0.0f, 0.0f);
    mat4 base_mv = LookAt(eye, at, up);

    // skip shadow if we're under the floor — looks wrong otherwise
    const bool shadow_this_frame =
        option_shadow && (eye.y >= 0.0f);

    if (shadow_this_frame) {
        // ground: z-only first, then paint (need LEQUAL on pass 2 or same-depth pixels die on GL_LESS)
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        draw_ground_pass(base_mv);

        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthFunc(GL_LEQUAL);
        draw_ground_pass(base_mv);

        glDepthMask(GL_FALSE);
        // shadow sits on y=0; LEQUAL so it actually shows up next to the ground depth
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (option_wireframe) {
            glEnable(GL_POLYGON_OFFSET_LINE);
            glPolygonOffset(-1.0f, -1.0f);
        } else {
            glEnable(GL_POLYGON_OFFSET_FILL);
            glPolygonOffset(-1.0f, -1.0f);
        }

        draw_shadow_obj(base_mv);

        if (option_wireframe)
            glDisable(GL_POLYGON_OFFSET_LINE);
        else
            glDisable(GL_POLYGON_OFFSET_FILL);
        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    } else {
        draw_ground_pass(base_mv);
    }

    draw_axes(base_mv);
    draw_sphere_main(base_mv);

    glutSwapBuffers();
}

void idle(void) {
    if (!began_rolling || rolling_paused) return;

    int now = glutGet(GLUT_ELAPSED_TIME);
    if (roll_prev_ms < 0) {
        roll_prev_ms = now;
        glutPostRedisplay();
        return;
    }
    int delta_ms = now - roll_prev_ms;
    if (delta_ms <= 0) {
        glutPostRedisplay();
        return;
    }
    roll_prev_ms = now;
    float dt = delta_ms / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;

    update_rolling(dt);
    glutPostRedisplay();
}

void keyboard(unsigned char key, int, int) {
    switch (key) {
    case 033:
    case 'q':
    case 'Q':
        std::exit(EXIT_SUCCESS);
        break;

    case 'b':
    case 'B':
        if (!began_rolling) {
            began_rolling = true;
            rolling_paused = false;
            roll_prev_ms = -1;
            glutIdleFunc(idle);
        }
        break;

    case 'X':
        eye[0] += 1.0f;
        break;
    case 'x':
        eye[0] -= 1.0f;
        break;
    case 'Y':
        eye[1] += 1.0f;
        break;
    case 'y':
        eye[1] -= 1.0f;
        break;
    case 'Z':
        eye[2] += 1.0f;
        break;
    case 'z':
        eye[2] -= 1.0f;
        break;

    default:
        break;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int, int) {
    if (!began_rolling) return;
    if (button != GLUT_RIGHT_BUTTON || state != GLUT_DOWN) return;
    rolling_paused = !rolling_paused;
    if (rolling_paused) {
        glutIdleFunc(NULL);
    } else {
        roll_prev_ms = -1;
        glutIdleFunc(idle);
    }
    glutPostRedisplay();
}

enum {
    MID_RESET = 1,
    MID_QUIT,
    MID_SHADOW_OFF,
    MID_SHADOW_ON,
    MID_LIGHT_OFF,
    MID_LIGHT_ON,
    MID_WIRE_TOGGLE,
    MID_SHADE_FLAT,
    MID_SHADE_SMOOTH,
    MID_LIGHT_POINT,
    MID_LIGHT_SPOT
};

void menu(int id) {
    switch (id) {
    case MID_RESET:
        eye = init_eye;
        glutPostRedisplay();
        break;
    case MID_QUIT:
        std::exit(EXIT_SUCCESS);
        break;
    case MID_SHADOW_OFF:
        option_shadow = false;
        glutPostRedisplay();
        break;
    case MID_SHADOW_ON:
        option_shadow = true;
        glutPostRedisplay();
        break;
    case MID_LIGHT_OFF:
        option_lighting = false;
        glutPostRedisplay();
        break;
    case MID_LIGHT_ON:
        option_lighting = true;
        glutPostRedisplay();
        break;
    case MID_WIRE_TOGGLE:
        option_wireframe = !option_wireframe;
        glutPostRedisplay();
        break;
    case MID_SHADE_FLAT:
        option_shading = SHADE_FLAT;
        glutPostRedisplay();
        break;
    case MID_SHADE_SMOOTH:
        option_shading = SHADE_SMOOTH;
        glutPostRedisplay();
        break;
    case MID_LIGHT_POINT:
        option_light_source = LIGHT_POINT;
        glutPostRedisplay();
        break;
    case MID_LIGHT_SPOT:
        option_light_source = LIGHT_SPOT;
        glutPostRedisplay();
        break;
    default:
        break;
    }
}

void reshape(int width, int height) {
    int side = width < height ? width : height;
    if (side <= 0) side = 1;
    int x0 = (width - side) / 2;
    int y0 = (height - side) / 2;
    glViewport(x0, y0, side, side);
    aspect = 1.0f;
    glutPostRedisplay();
}

int main(int argc, char** argv) {
    std::string fname;
    if (argc >= 2) {
        fname = argv[1];
    } else {
        std::cout << "Enter name of sphere input file: " << std::flush;
        if (!(std::cin >> fname)) {
            std::cerr << "read error\n";
            return 1;
        }
    }

    std::vector<VertexFull> sphere_verts;
    if (!read_sphere_file(fname.c_str(), sphere_verts)) return 1;

    // only pass prog name into glutInit so it doesn't eat the .txt filename
    int glut_argc = 1;
    glutInit(&glut_argc, argv);
#ifdef __APPLE__
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH | GLUT_3_2_CORE_PROFILE);
#else
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE | GLUT_DEPTH);
#endif
    glutInitWindowSize(800, 600);
    glutCreateWindow("CS6533 Assignment 3");

#ifdef __APPLE__
    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
#else
    int err = glewInit();
    if (GLEW_OK != err) {
        std::cerr << "glewInit failed\n";
        return 1;
    }
#endif

    int menu_shadow = glutCreateMenu(menu);
    glutAddMenuEntry(" No ", MID_SHADOW_OFF);
    glutAddMenuEntry(" Yes ", MID_SHADOW_ON);

    int menu_light = glutCreateMenu(menu);
    glutAddMenuEntry(" No ", MID_LIGHT_OFF);
    glutAddMenuEntry(" Yes ", MID_LIGHT_ON);

    int menu_shade = glutCreateMenu(menu);
    glutAddMenuEntry(" Flat Shading ", MID_SHADE_FLAT);
    glutAddMenuEntry(" Smooth Shading ", MID_SHADE_SMOOTH);

    int menu_spot_pt = glutCreateMenu(menu);
    glutAddMenuEntry(" Spot Light ", MID_LIGHT_SPOT);
    glutAddMenuEntry(" Point Source ", MID_LIGHT_POINT);

    int main_menu = glutCreateMenu(menu);
    glutAddMenuEntry(" Default View Point ", MID_RESET);
    glutAddMenuEntry(" Quit ", MID_QUIT);
    glutAddSubMenu(" Shadow ", menu_shadow);
    glutAddSubMenu(" Enable Lighting ", menu_light);
    glutAddMenuEntry(" Wire Frame Sphere ", MID_WIRE_TOGGLE);
    glutAddSubMenu(" Shading ", menu_shade);
    glutAddSubMenu(" Light Source ", menu_spot_pt);

#ifdef _WIN32
    glutSetMenuFont(main_menu, GLUT_BITMAP_HELVETICA_18);
#endif

    glutAttachMenu(GLUT_LEFT_BUTTON);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutMouseFunc(mouse);
    glutIdleFunc(NULL);

    init(sphere_verts);

    std::cout << "Press b to start rolling. Right mouse pauses after that.\n";

    glutMainLoop();
    return 0;
}
