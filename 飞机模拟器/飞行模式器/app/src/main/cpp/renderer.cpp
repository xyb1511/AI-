#include "game_engine.h"
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ==================== 着色器 ====================

static const char* g_vertexShaderSrc =
    "uniform mat4 u_mvpMatrix;"
    "attribute vec4 a_position;"
    "attribute vec4 a_color;"
    "varying vec4 v_color;"
    "void main() {"
    "  gl_Position = u_mvpMatrix * a_position;"
    "  v_color = a_color;"
    "}";

static const char* g_fragmentShaderSrc =
    "precision mediump float;"
    "varying vec4 v_color;"
    "void main() {"
    "  gl_FragColor = v_color;"
    "}";

static const char* g_skyVertexSrc =
    "attribute vec4 a_position;"
    "attribute vec4 a_color;"
    "varying vec4 v_color;"
    "void main() {"
    "  gl_Position = a_position;"
    "  v_color = a_color;"
    "}";

static const char* g_skyFragmentSrc =
    "precision mediump float;"
    "varying vec4 v_color;"
    "void main() {"
    "  gl_FragColor = v_color;"
    "}";

static GLuint g_program3D = 0;
static GLuint g_programSky = 0;
static GLint g_mvpLoc = -1;
static GLint g_posLoc3D = -1;
static GLint g_colLoc3D = -1;
static GLint g_posLocSky = -1;
static GLint g_colLocSky = -1;

static GLuint compileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);
    GLint compiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            char* infoLog = (char*)malloc(infoLen);
            glGetShaderInfoLog(shader, infoLen, NULL, infoLog);
            glDeleteShader(shader);
            free(infoLog);
        }
        return 0;
    }
    return shader;
}

static GLuint createProgram(const char* vs, const char* fs) {
    GLuint vsObj = compileShader(GL_VERTEX_SHADER, vs);
    GLuint fsObj = compileShader(GL_FRAGMENT_SHADER, fs);
    if (!vsObj || !fsObj) {
        if (vsObj) glDeleteShader(vsObj);
        if (fsObj) glDeleteShader(fsObj);
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vsObj);
    glAttachShader(program, fsObj);
    glLinkProgram(program);
    GLint linked = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        glDeleteProgram(program);
        program = 0;
    }
    glDeleteShader(vsObj);
    glDeleteShader(fsObj);
    return program;
}

// ==================== 顶点缓冲 ====================

struct MeshBuffer {
    float* vertices;
    int count;
    GLuint vbo;
};

static MeshBuffer g_terrainMesh;
static MeshBuffer g_planeMesh;
static MeshBuffer g_skyMesh;
static MeshBuffer g_cloudMesh;
static MeshBuffer g_uiMesh;

static void mesh_create(MeshBuffer& mesh, int maxVerts) {
    mesh.count = 0;
    mesh.vertices = (float*)malloc(maxVerts * 7 * sizeof(float)); // pos3 + color4
    mesh.vbo = 0;
}

static void mesh_add_vertex(MeshBuffer& mesh, float x, float y, float z,
                             float r, float g, float b, float a) {
    int i = mesh.count * 7;
    mesh.vertices[i+0] = x;
    mesh.vertices[i+1] = y;
    mesh.vertices[i+2] = z;
    mesh.vertices[i+3] = r;
    mesh.vertices[i+4] = g;
    mesh.vertices[i+5] = b;
    mesh.vertices[i+6] = a;
    mesh.count++;
}

static void mesh_add_triangle(MeshBuffer& mesh,
    float x1,float y1,float z1, float r1,float g1,float b1,float a1,
    float x2,float y2,float z2, float r2,float g2,float b2,float a2,
    float x3,float y3,float z3, float r3,float g3,float b3,float a3) {
    mesh_add_vertex(mesh, x1,y1,z1, r1,g1,b1,a1);
    mesh_add_vertex(mesh, x2,y2,z2, r2,g2,b2,a2);
    mesh_add_vertex(mesh, x3,y3,z3, r3,g3,b3,a3);
}

static void mesh_add_quad(MeshBuffer& mesh,
    float x1,float y1,float z1, float r,float g,float b,float a,
    float x2,float y2,float z2,
    float x3,float y3,float z3,
    float x4,float y4,float z4) {
    mesh_add_triangle(mesh, x1,y1,z1, r,g,b,a, x2,y2,z2, r,g,b,a, x3,y3,z3, r,g,b,a);
    mesh_add_triangle(mesh, x1,y1,z1, r,g,b,a, x3,y3,z3, r,g,b,a, x4,y4,z4, r,g,b,a);
}

static void mesh_upload(MeshBuffer& mesh) {
    glGenBuffers(1, &mesh.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.count * 7 * sizeof(float), mesh.vertices, GL_STATIC_DRAW);
    free(mesh.vertices);
    mesh.vertices = NULL;
}

static void mesh_draw(MeshBuffer& mesh, GLint posLoc, GLint colLoc) {
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glEnableVertexAttribArray(posLoc);
    glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(colLoc);
    glVertexAttribPointer(colLoc, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3*sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, mesh.count);
    glDisableVertexAttribArray(posLoc);
    glDisableVertexAttribArray(colLoc);
}

// ==================== 模型构建 ====================

static void build_terrain_mesh(const GameState& state) {
    mesh_create(g_terrainMesh, TERRAIN_SIZE * TERRAIN_SIZE * 6);

    for (int z = 0; z < TERRAIN_SIZE - 1; z++) {
        for (int x = 0; x < TERRAIN_SIZE - 1; x++) {
            float wx0 = (x - TERRAIN_SIZE/2) * TERRAIN_SCALE;
            float wz0 = (z - TERRAIN_SIZE/2) * TERRAIN_SCALE;
            float wx1 = wx0 + TERRAIN_SCALE;
            float wz1 = wz0 + TERRAIN_SCALE;
            float h00 = state.terrain[z][x];
            float h10 = state.terrain[z][x+1];
            float h01 = state.terrain[z+1][x];
            float h11 = state.terrain[z+1][x+1];

            // 根据高度着色
            float maxH = TERRAIN_HEIGHT_MAX;
            float c00 = h00 / maxH;
            float c10 = h10 / maxH;
            float c01 = h01 / maxH;
            float c11 = h11 / maxH;

            // 低处绿色，中处棕色，高出白色
            float r00, g00, b00, r10, g10, b10, r01, g01, b01, r11, g11, b11;

            #define COLOR_BY_HEIGHT(c, r, g, b) \
                if (c < 0.2f) { r=0.2f; g=0.6f+c*1.5f; b=0.1f; } \
                else if (c < 0.5f) { r=0.35f+c; g=0.65f-c*0.5f; b=0.15f; } \
                else if (c < 0.8f) { r=0.6f+c*0.5f; g=0.4f-c*0.3f; b=0.25f; } \
                else { r=0.85f+c*0.15f; g=0.75f+c*0.25f; b=0.7f+c*0.3f; }

            COLOR_BY_HEIGHT(c00, r00, g00, b00);
            COLOR_BY_HEIGHT(c10, r10, g10, b10);
            COLOR_BY_HEIGHT(c01, r01, g01, b01);
            COLOR_BY_HEIGHT(c11, r11, g11, b11);

            mesh_add_triangle(g_terrainMesh,
                wx0, h00, wz0, r00,g00,b00,1,
                wx1, h10, wz0, r10,g10,b10,1,
                wx0, h01, wz1, r01,g01,b01,1);
            mesh_add_triangle(g_terrainMesh,
                wx1, h10, wz0, r10,g10,b10,1,
                wx1, h11, wz1, r11,g11,b11,1,
                wx0, h01, wz1, r01,g01,b01,1);
        }
    }
    mesh_upload(g_terrainMesh);
}

static void build_plane_mesh() {
    // 飞机模型：机身 + 机翼 + 尾翼 + 引擎
    mesh_create(g_planeMesh, 200);

    // 机身颜色
    float br=0.95f, bg=0.95f, bb=0.95f, ba=1.0f; // 白色机身
    float wr=0.85f, wg=0.85f, wb=0.85f, wa=1.0f; // 机翼灰色
    float rr=0.8f, rg=0.15f, rb=0.15f, ra=1.0f;  // 红色装饰
    float er=0.3f, eg=0.3f, eb=0.35f, ea=1.0f;   // 引擎深色

    // 机身 (沿Z轴)
    // 前半段
    float L = 8.0f; // 半长
    float R = 0.8f; // 半径
    int segs = 8;
    for (int i = 0; i < segs; i++) {
        float a1 = (i * 2.0f * 3.14159f) / segs;
        float a2 = ((i+1) * 2.0f * 3.14159f) / segs;
        float cx1 = cosf(a1) * R, cy1 = sinf(a1) * R;
        float cx2 = cosf(a2) * R, cy2 = sinf(a2) * R;

        // 机身前段 (锥形)
        float rFront = R * 0.3f;
        float fx1 = cosf(a1) * rFront, fy1 = sinf(a1) * rFront;
        float fx2 = cosf(a2) * rFront, fy2 = sinf(a2) * rFront;

        mesh_add_triangle(g_planeMesh,
            cx1, cy1, -L, br,bg,bb,ba,
            cx2, cy2, -L, br,bg,bb,ba,
            fx1, fy1, -L*1.5f, br,bg,bb,ba);
        mesh_add_triangle(g_planeMesh,
            cx2, cy2, -L, br,bg,bb,ba,
            fx2, fy2, -L*1.5f, br,bg,bb,ba,
            fx1, fy1, -L*1.5f, br,bg,bb,ba);

        // 机身后段
        float rBack = R * 0.5f;
        float bx1 = cosf(a1) * rBack, by1 = sinf(a1) * rBack;
        float bx2 = cosf(a2) * rBack, by2 = sinf(a2) * rBack;

        mesh_add_triangle(g_planeMesh,
            cx1, cy1, L, br,bg,bb,ba,
            bx1, by1, L*1.3f, br,bg,bb,ba,
            cx2, cy2, L, br,bg,bb,ba);
        mesh_add_triangle(g_planeMesh,
            cx2, cy2, L, br,bg,bb,ba,
            bx1, by1, L*1.3f, br,bg,bb,ba,
            bx2, by2, L*1.3f, br,bg,bb,ba);
    }

    // 主翼
    float wingSpan = 6.0f;
    float wingChord = 1.2f;
    float wingZ = -0.5f;
    mesh_add_quad(g_planeMesh, 0,0,wingZ-wingChord, wr,wg,wb,wa,  wingSpan,0,wingZ-wingChord,  wingSpan,0,wingZ+wingChord,  0,0,wingZ+wingChord);
    mesh_add_quad(g_planeMesh, 0,0,wingZ-wingChord, wr,wg,wb,wa,  -wingSpan,0,wingZ-wingChord,  -wingSpan,0,wingZ+wingChord,  0,0,wingZ+wingChord);

    // 水平尾翼
    float htailSpan = 2.0f;
    float htailChord = 0.5f;
    float tailZ = L * 1.1f;
    mesh_add_quad(g_planeMesh, 0,0,tailZ-htailChord, wr,wg,wb,wa,  htailSpan,0,tailZ-htailChord,  htailSpan,0,tailZ+htailChord,  0,0,tailZ+htailChord);
    mesh_add_quad(g_planeMesh, 0,0,tailZ-htailChord, wr,wg,wb,wa,  -htailSpan,0,tailZ-htailChord,  -htailSpan,0,tailZ+htailChord,  0,0,tailZ+htailChord);

    // 垂直尾翼
    float vtailH = 1.8f;
    float vtailChord = 0.6f;
    mesh_add_triangle(g_planeMesh, 0,0,tailZ, rr,rg,rb,ra, 0,vtailH,tailZ, rr,rg,rb,ra, 0,0,tailZ+vtailChord, rr,rg,rb,ra);

    // 引擎 (底部)
    float engR = 0.25f;
    float engLen = 1.0f;
    float engY = -R - 0.1f;
    float engZ = 0;
    for (int i = 0; i < segs; i++) {
        float a1 = (i * 2.0f * 3.14159f) / segs;
        float a2 = ((i+1) * 2.0f * 3.14159f) / segs;
        float cx1 = cosf(a1)*engR, cy1 = sinf(a1)*engR + engY;
        float cx2 = cosf(a2)*engR, cy2 = sinf(a2)*engR + engY;
        mesh_add_triangle(g_planeMesh,
            cx1,cy1,engZ-engLen, er,eg,eb,ea,
            cx2,cy2,engZ-engLen, er,eg,eb,ea,
            cx2,cy2,engZ+engLen, er,eg,eb,ea);
        mesh_add_triangle(g_planeMesh,
            cx1,cy1,engZ-engLen, er,eg,eb,ea,
            cx2,cy2,engZ+engLen, er,eg,eb,ea,
            cx1,cy1,engZ+engLen, er,eg,eb,ea);
    }

    // 红色翼尖装饰
    mesh_add_quad(g_planeMesh, wingSpan,0,wingZ-wingChord, rr,rg,rb,ra,  wingSpan+0.3f,0,wingZ-wingChord,  wingSpan+0.3f,0,wingZ+wingChord,  wingSpan,0,wingZ+wingChord);
    mesh_add_quad(g_planeMesh, -wingSpan,0,wingZ-wingChord, rr,rg,rb,ra,  -wingSpan-0.3f,0,wingZ-wingChord,  -wingSpan-0.3f,0,wingZ+wingChord,  -wingSpan,0,wingZ+wingChord);

    mesh_upload(g_planeMesh);
}

static void build_sky_mesh() {
    mesh_create(g_skyMesh, 6);
    // 天空渐变：上方深蓝，下方浅蓝
    mesh_add_triangle(g_skyMesh, -1,-1,0, 0.4f,0.7f,1.0f,1,  1,-1,0, 0.4f,0.7f,1.0f,1,  1,1,0, 0.15f,0.3f,0.7f,1);
    mesh_add_triangle(g_skyMesh, -1,-1,0, 0.4f,0.7f,1.0f,1,  1,1,0, 0.15f,0.3f,0.7f,1,  -1,1,0, 0.15f,0.3f,0.7f,1);
    mesh_upload(g_skyMesh);
}

static void build_cloud_mesh() {
    mesh_create(g_cloudMesh, MAX_CLOUDS * 6);
    // 云朵是白色方块，在渲染时动态定位
    for (int i = 0; i < MAX_CLOUDS; i++) {
        float s = 1.0f;
        float cr=0.98f, cg=0.98f, cb=0.98f, ca=0.7f;
        mesh_add_quad(g_cloudMesh, -s,-s*0.3f,0, cr,cg,cb,ca,  s,-s*0.3f,0, cr,cg,cb,ca,  s,s*0.3f,0, cr,cg,cb,ca,  -s,s*0.3f,0, cr,cg,cb,ca);
    }
    mesh_upload(g_cloudMesh);
}

// ==================== 渲染管线 ====================

static void set_uniform_mat4(GLint loc, const Mat4& mat) {
    glUniformMatrix4fv(loc, 1, GL_FALSE, mat.m);
}

static void draw_sky() {
    glUseProgram(g_programSky);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glBindBuffer(GL_ARRAY_BUFFER, g_skyMesh.vbo);
    glEnableVertexAttribArray(g_posLocSky);
    glVertexAttribPointer(g_posLocSky, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)0);
    glEnableVertexAttribArray(g_colLocSky);
    glVertexAttribPointer(g_colLocSky, 4, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)(3*sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, g_skyMesh.count);
    glDisableVertexAttribArray(g_posLocSky);
    glDisableVertexAttribArray(g_colLocSky);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

static void draw_terrain(const GameState& state) {
    glUseProgram(g_program3D);
    float aspect = state.screenWidth / state.screenHeight;

    // 相机跟随飞机后面上方
    Vec3 planePos = state.plane.position;
    float camDist = 25.0f;
    float camHeight = 8.0f;
    float behindX = -sinf(state.plane.yaw) * camDist;
    float behindZ = -cosf(state.plane.yaw) * camDist;
    Vec3 camPos(planePos.x + behindX, planePos.y + camHeight, planePos.z + behindZ);
    Vec3 lookAt(planePos.x + sinf(state.plane.yaw)*30.0f, planePos.y, planePos.z + cosf(state.plane.yaw)*30.0f);

    Mat4 view = mat4_lookat(camPos, lookAt, Vec3(0,1,0));
    Mat4 proj = mat4_perspective(0.8f, aspect, 1.0f, 3000.0f);
    Mat4 vp = mat4_multiply(proj, view);
    Mat4 model = mat4_translation(Vec3(0,0,0));
    Mat4 mvp = mat4_multiply(vp, model);

    set_uniform_mat4(g_mvpLoc, mvp);
    mesh_draw(g_terrainMesh, g_posLoc3D, g_colLoc3D);
}

static void draw_clouds(const GameState& state, const CloudData* clouds) {
    glUseProgram(g_program3D);
    float aspect = state.screenWidth / state.screenHeight;

    Vec3 planePos = state.plane.position;
    float camDist = 25.0f;
    float camHeight = 8.0f;
    float behindX = -sinf(state.plane.yaw) * camDist;
    float behindZ = -cosf(state.plane.yaw) * camDist;
    Vec3 camPos(planePos.x + behindX, planePos.y + camHeight, planePos.z + behindZ);
    Vec3 lookAt(planePos.x + sinf(state.plane.yaw)*30.0f, planePos.y, planePos.z + cosf(state.plane.yaw)*30.0f);

    Mat4 view = mat4_lookat(camPos, lookAt, Vec3(0,1,0));
    Mat4 proj = mat4_perspective(0.8f, aspect, 1.0f, 3000.0f);
    Mat4 vp = mat4_multiply(proj, view);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);

    glBindBuffer(GL_ARRAY_BUFFER, g_cloudMesh.vbo);
    glEnableVertexAttribArray(g_posLoc3D);
    glVertexAttribPointer(g_posLoc3D, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)0);
    glEnableVertexAttribArray(g_colLoc3D);
    glVertexAttribPointer(g_colLoc3D, 4, GL_FLOAT, GL_FALSE, 7*sizeof(float), (void*)(3*sizeof(float)));

    for (int i = 0; i < MAX_CLOUDS; i++) {
        float dx = clouds[i].x - camPos.x;
        float dz = clouds[i].z - camPos.z;
        float dist = sqrtf(dx*dx + dz*dz);
        if (dist > 800.0f) continue;

        float s = clouds[i].size;
        Mat4 model = mat4_translation(Vec3(clouds[i].x, clouds[i].y, clouds[i].z));
        // 云始终面向相机 (billboard)
        // 简化：只缩放
        Mat4 scaleMat;
        memset(scaleMat.m, 0, sizeof(scaleMat.m));
        scaleMat.m[0] = s;
        scaleMat.m[5] = s * 0.3f;
        scaleMat.m[10] = s;
        scaleMat.m[15] = 1;
        Mat4 m = mat4_multiply(model, scaleMat);
        Mat4 mvp = mat4_multiply(vp, m);
        set_uniform_mat4(g_mvpLoc, mvp);
        glDrawArrays(GL_TRIANGLES, 0, g_cloudMesh.count / MAX_CLOUDS);
    }

    glDisableVertexAttribArray(g_posLoc3D);
    glDisableVertexAttribArray(g_colLoc3D);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

static void draw_plane(const GameState& state) {
    glUseProgram(g_program3D);
    float aspect = state.screenWidth / state.screenHeight;

    Vec3 planePos = state.plane.position;
    float camDist = 25.0f;
    float camHeight = 8.0f;
    float behindX = -sinf(state.plane.yaw) * camDist;
    float behindZ = -cosf(state.plane.yaw) * camDist;
    Vec3 camPos(planePos.x + behindX, planePos.y + camHeight, planePos.z + behindZ);
    Vec3 lookAt(planePos.x + sinf(state.plane.yaw)*30.0f, planePos.y, planePos.z + cosf(state.plane.yaw)*30.0f);

    Mat4 view = mat4_lookat(camPos, lookAt, Vec3(0,1,0));
    Mat4 proj = mat4_perspective(0.8f, aspect, 1.0f, 3000.0f);
    Mat4 vp = mat4_multiply(proj, view);

    Mat4 trans = mat4_translation(state.plane.position);
    Mat4 rotY = mat4_rotation_y(-state.plane.yaw);
    Mat4 rotX = mat4_rotation_x(-state.plane.pitch);
    Mat4 rotZ = mat4_rotation_z(state.plane.roll);
    Mat4 model = mat4_multiply(trans, rotY);
    model = mat4_multiply(model, rotX);
    model = mat4_multiply(model, rotZ);
    Mat4 mvp = mat4_multiply(vp, model);

    set_uniform_mat4(g_mvpLoc, mvp);
    mesh_draw(g_planeMesh, g_posLoc3D, g_colLoc3D);
}

// ==================== UI 渲染 (虚拟摇杆) ====================

// 画填充圆
static void add_circle_verts(float* v, int& vi, float cx, float cy, float r, float aspect,
                              float cr, float cg, float cb, float ca, int segs) {
    for (int i = 0; i < segs; i++) {
        float a1 = (float)i / segs * 6.28318f;
        float a2 = (float)(i+1) / segs * 6.28318f;
        v[vi++] = cx*2-1; v[vi++] = cy*2-1; v[vi++] = 0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++] = (cx+cosf(a1)*r)*2-1; v[vi++] = (cy+sinf(a1)*r*aspect)*2-1; v[vi++] = 0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++] = (cx+cosf(a2)*r)*2-1; v[vi++] = (cy+sinf(a2)*r*aspect)*2-1; v[vi++] = 0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
    }
}

// 画环
static void add_ring_verts(float* v, int& vi, float cx, float cy, float innerR, float outerR, float aspect,
                            float cr, float cg, float cb, float ca, int segs) {
    for (int i = 0; i < segs; i++) {
        float a1 = (float)i / segs * 6.28318f;
        float a2 = (float)(i+1) / segs * 6.28318f;
        float ix1 = cx+cosf(a1)*innerR, iy1 = cy+sinf(a1)*innerR*aspect;
        float ox1 = cx+cosf(a1)*outerR, oy1 = cy+sinf(a1)*outerR*aspect;
        float ix2 = cx+cosf(a2)*innerR, iy2 = cy+sinf(a2)*innerR*aspect;
        float ox2 = cx+cosf(a2)*outerR, oy2 = cy+sinf(a2)*outerR*aspect;
        // 三角形1
        v[vi++]=ix1*2-1; v[vi++]=iy1*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++]=ox1*2-1; v[vi++]=oy1*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++]=ix2*2-1; v[vi++]=iy2*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        // 三角形2
        v[vi++]=ox1*2-1; v[vi++]=oy1*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++]=ox2*2-1; v[vi++]=oy2*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
        v[vi++]=ix2*2-1; v[vi++]=iy2*2-1; v[vi++]=0; v[vi++]=cr; v[vi++]=cg; v[vi++]=cb; v[vi++]=ca;
    }
}

static void draw_ui_joystick(const GameState& state) {
    glUseProgram(g_programSky);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float sw = state.screenWidth;
    float sh = state.screenHeight;
    float aspect = sw / sh;

    float baseCX = 0.15f;
    float baseCY = 0.22f;
    float baseR = 0.12f;
    int segs = 24;

    // 32段 × 3顶点 × 2(圆+环) × 7 + 32段 × 3顶点 × 7(把手) = 需要约 3360 floats
    float verts[3500];
    int vi = 0;

    // 底座圆
    add_circle_verts(verts, vi, baseCX, baseCY, baseR, aspect, 0.5f,0.5f,0.5f,0.25f, segs);
    // 外环
    add_ring_verts(verts, vi, baseCX, baseCY, baseR*0.85f, baseR, aspect, 0.7f,0.7f,0.7f,0.4f, segs);

    // 把手
    float joyX = state.joystickX * baseR * 0.5f;
    float joyY = state.joystickY * baseR * 0.5f;
    float handleCX = baseCX + joyX;
    float handleCY = baseCY + joyY;
    float handleR = baseR * 0.3f;
    add_circle_verts(verts, vi, handleCX, handleCY, handleR, aspect, 0.9f,0.9f,0.9f,0.6f, segs);

    glEnableVertexAttribArray(g_posLocSky);
    glVertexAttribPointer(g_posLocSky, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), verts);
    glEnableVertexAttribArray(g_colLocSky);
    glVertexAttribPointer(g_colLocSky, 4, GL_FLOAT, GL_FALSE, 7*sizeof(float), verts+3);
    glDrawArrays(GL_TRIANGLES, 0, vi / 7);

    glDisableVertexAttribArray(g_posLocSky);
    glDisableVertexAttribArray(g_colLocSky);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

static void draw_ui_throttle(const GameState& state) {
    glUseProgram(g_programSky);
    glDepthMask(GL_FALSE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float sw = state.screenWidth;
    float sh = state.screenHeight;

    float barX = 0.88f;
    float barBottom = 0.1f;
    float barTop = 0.7f;
    float barW = 0.03f;

    float verts[120];
    int vi = 0;

    float bx1 = barX - barW, bx2 = barX + barW;
    // 背景条
    verts[vi++]=bx1*2-1; verts[vi++]=barBottom*2-1; verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;
    verts[vi++]=bx2*2-1; verts[vi++]=barBottom*2-1; verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;
    verts[vi++]=bx2*2-1; verts[vi++]=barTop*2-1;   verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;
    verts[vi++]=bx1*2-1; verts[vi++]=barBottom*2-1; verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;
    verts[vi++]=bx2*2-1; verts[vi++]=barTop*2-1;   verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;
    verts[vi++]=bx1*2-1; verts[vi++]=barTop*2-1;   verts[vi++]=0; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f; verts[vi++]=0.3f;

    // 油门指示
    float throttleY = barBottom + state.plane.throttle * (barTop - barBottom);
    float th = 0.04f;
    float ty1 = throttleY - th, ty2 = throttleY + th;
    float tx1 = barX - barW - 0.015f, tx2 = barX + barW + 0.015f;
    verts[vi++]=tx1*2-1; verts[vi++]=ty1*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;
    verts[vi++]=tx2*2-1; verts[vi++]=ty1*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;
    verts[vi++]=tx2*2-1; verts[vi++]=ty2*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;
    verts[vi++]=tx1*2-1; verts[vi++]=ty1*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;
    verts[vi++]=tx2*2-1; verts[vi++]=ty2*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;
    verts[vi++]=tx1*2-1; verts[vi++]=ty2*2-1; verts[vi++]=0; verts[vi++]=0.2f; verts[vi++]=0.8f; verts[vi++]=0.3f; verts[vi++]=0.8f;

    glEnableVertexAttribArray(g_posLocSky);
    glVertexAttribPointer(g_posLocSky, 3, GL_FLOAT, GL_FALSE, 7*sizeof(float), verts);
    glEnableVertexAttribArray(g_colLocSky);
    glVertexAttribPointer(g_colLocSky, 4, GL_FLOAT, GL_FALSE, 7*sizeof(float), verts+3);
    glDrawArrays(GL_TRIANGLES, 0, vi / 7);

    glDisableVertexAttribArray(g_posLocSky);
    glDisableVertexAttribArray(g_colLocSky);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
}

// ==================== 公开接口 ====================

void render_init() {
    g_program3D = createProgram(g_vertexShaderSrc, g_fragmentShaderSrc);
    g_programSky = createProgram(g_skyVertexSrc, g_skyFragmentSrc);

    g_mvpLoc = glGetUniformLocation(g_program3D, "u_mvpMatrix");
    g_posLoc3D = glGetAttribLocation(g_program3D, "a_position");
    g_colLoc3D = glGetAttribLocation(g_program3D, "a_color");
    g_posLocSky = glGetAttribLocation(g_programSky, "a_position");
    g_colLocSky = glGetAttribLocation(g_programSky, "a_color");
}

void render_frame(const GameState& state) {
    glClearColor(0.3f, 0.6f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    draw_sky();
    draw_terrain(state);
    draw_clouds(state, engine_get_clouds());
    draw_plane(state);
    draw_ui_joystick(state);
    draw_ui_throttle(state);
}

void render_cleanup() {
    if (g_program3D) glDeleteProgram(g_program3D);
    if (g_programSky) glDeleteProgram(g_programSky);
    if (g_terrainMesh.vbo) glDeleteBuffers(1, &g_terrainMesh.vbo);
    if (g_planeMesh.vbo) glDeleteBuffers(1, &g_planeMesh.vbo);
    if (g_skyMesh.vbo) glDeleteBuffers(1, &g_skyMesh.vbo);
    if (g_cloudMesh.vbo) glDeleteBuffers(1, &g_cloudMesh.vbo);
}

// 初始化场景（在引擎init之后调用）
void render_build_scene(const GameState& state) {
    build_terrain_mesh(state);
    build_plane_mesh();
    build_sky_mesh();
    build_cloud_mesh();
}