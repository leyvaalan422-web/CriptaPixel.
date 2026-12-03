#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>
#include <algorithm>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "CriptaPixel", __VA_ARGS__)

struct Game {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0, height = 0;
    bool ready = false;
    float px = 0.0f, py = 0.0f;
    int hp = 5, potions = 3, floor = 1, xp = 0, level = 1;
    int enemyHp = 3;
    int chestState = 0;
    bool won = false;
    float moveX = 0, moveY = 0;
    bool moving = false;
    bool attack = false;
    bool potion = false;
    bool up = false, down = false, left = false, right = false;
};

static const char* VERT = R"(
attribute vec2 aPos;
uniform vec2 uScale;
void main(){ gl_Position=vec4(aPos*uScale,0.0,1.0); }
)";
static const char* FRAG = R"(
precision mediump float;
uniform vec4 uColor;
void main(){ gl_FragColor=uColor; }
)";

GLuint program = 0;
GLint posLoc = -1, scaleLoc = -1, colorLoc = -1;

GLuint makeShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[512]; glGetShaderInfoLog(s, 512, nullptr, log); LOGI("Shader: %s", log); }
    return s;
}
void setupGL() {
    GLuint vs=makeShader(GL_VERTEX_SHADER, VERT), fs=makeShader(GL_FRAGMENT_SHADER, FRAG);
    program=glCreateProgram(); glAttachShader(program,vs); glAttachShader(program,fs);
    glBindAttribLocation(program,0,"aPos"); glLinkProgram(program);
    posLoc=0; scaleLoc=glGetUniformLocation(program,"uScale"); colorLoc=glGetUniformLocation(program,"uColor");
}
void rect(float x,float y,float w,float h,float r,float g,float b) {
    if (!program) return;
    float v[]={x,y, x+w,y, x,y+h, x+w,y+h};
    glUseProgram(program);
    glUniform2f(scaleLoc, 2.0f, 2.0f);
    glUniform4f(colorLoc,r,g,b,1.0f);
    glEnableVertexAttribArray(posLoc);
    glVertexAttribPointer(posLoc,2,GL_FLOAT,GL_FALSE,0,v);
    glDrawArrays(GL_TRIANGLE_STRIP,0,4);
    glDisableVertexAttribArray(posLoc);
}
void draw(Game& g) {
    if (!g.ready) return;
    glViewport(0,0,g.width,g.height);
    glClearColor(0.035f,0.045f,0.075f,1); glClear(GL_COLOR_BUFFER_BIT);
    // Dungeon floor tiles
    for(int y=0;y<6;y++) for(int x=0;x<10;x++) {
        float xx=-0.92f+x*0.185f, yy=-0.78f+y*0.25f;
        rect(xx,yy,0.17f,0.22f, ((x+y)%2)?0.20f:0.16f, ((x+y)%2)?0.22f:0.18f, 0.27f);
        rect(xx+0.01f,yy+0.01f,0.15f,0.20f,0.22f,0.23f,0.28f);
    }
    // walls and passage
    for(int x=0;x<10;x++){ rect(-0.96f+x*0.19f,0.73f,0.17f,0.12f,0.08f,0.10f,0.16f); rect(-0.96f+x*0.19f,-0.91f,0.17f,0.12f,0.08f,0.10f,0.16f); }
    // chest, enemy and player
    rect(0.58f,0.34f,0.12f,0.10f,0.75f,0.48f,0.12f);
    rect(0.58f,0.31f,0.12f,0.025f,0.95f,0.72f,0.20f);
    if(g.enemyHp>0){ rect(0.22f,-0.10f,0.13f,0.13f,0.55f,0.12f,0.18f); rect(0.245f,-0.045f,0.025f,0.025f,1,0.9f,0.7f); rect(0.30f,-0.045f,0.025f,0.025f,1,0.9f,0.7f); }
    rect(g.px-0.045f,g.py-0.045f,0.09f,0.09f,0.20f,0.68f,0.95f);
    rect(g.px-0.025f,g.py+0.015f,0.018f,0.018f,1,1,1);
    // HUD and control pad
    rect(-0.96f,0.84f,0.55f,0.07f,0.25f,0.08f,0.12f);
    rect(-0.94f,0.86f,0.50f*(float)g.hp/5.0f,0.03f,0.85f,0.16f,0.20f);
    rect(-0.96f,0.76f,0.28f,0.045f,0.12f,0.35f,0.65f);
    // movement controls on left
    rect(-0.93f,-0.58f,0.18f,0.18f,0.15f,0.28f,0.42f);
    rect(-0.93f,-0.84f,0.18f,0.18f,0.15f,0.28f,0.42f);
    rect(-0.72f,-0.71f,0.18f,0.18f,0.15f,0.28f,0.42f);
    rect(-1.0f,-0.71f,0.18f,0.18f,0.15f,0.28f,0.42f);
    // action controls right
    rect(0.62f,-0.80f,0.30f,0.22f,0.62f,0.12f,0.16f);
    rect(0.32f,-0.80f,0.22f,0.22f,0.12f,0.42f,0.25f);
    eglSwapBuffers(g.display,g.surface);
}
bool initDisplay(Game& g, ANativeWindow* window) {
    const EGLint attribs[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_BLUE_SIZE,8,EGL_GREEN_SIZE,8,EGL_RED_SIZE,8,EGL_NONE};
    g.display=eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(g.display,0,0);
    EGLConfig config; EGLint n;
    eglChooseConfig(g.display,attribs,&config,1,&n);
    EGLint fmt; eglGetConfigAttrib(g.display,config,EGL_NATIVE_VISUAL_ID,&fmt);
    ANativeWindow_setBuffersGeometry(window,0,0,fmt);
    const EGLint ctx[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
    g.surface=eglCreateWindowSurface(g.display,config,window,nullptr);
    g.context=eglCreateContext(g.display,config,EGL_NO_CONTEXT,ctx);
    if(eglMakeCurrent(g.display,g.surface,g.surface,g.context)==EGL_FALSE) return false;
    eglQuerySurface(g.display,g.surface,EGL_WIDTH,&g.width); eglQuerySurface(g.display,g.surface,EGL_HEIGHT,&g.height);
    g.ready=true; setupGL(); return true;
}
void termDisplay(Game& g) {
    g.ready=false;
    if(g.display!=EGL_NO_DISPLAY){ eglMakeCurrent(g.display,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT); if(g.context!=EGL_NO_CONTEXT) eglDestroyContext(g.display,g.context); if(g.surface!=EGL_NO_SURFACE) eglDestroySurface(g.display,g.surface); eglTerminate(g.display); }
    g.display=EGL_NO_DISPLAY; g.context=EGL_NO_CONTEXT; g.surface=EGL_NO_SURFACE;
}
int32_t input(android_app* app, AInputEvent* e) {
    if(AInputEvent_getType(e)!=AINPUT_EVENT_TYPE_MOTION) return 0;
    Game* g=(Game*)app->userData;
    int action=AMotionEvent_getAction(e)&AMOTION_EVENT_ACTION_MASK;
    float x=AMotionEvent_getX(e,0)/(float)std::max(1,g->width)*2.0f-1.0f;
    float y=1.0f-AMotionEvent_getY(e,0)/(float)std::max(1,g->height)*2.0f;
    if(action==AMOTION_EVENT_ACTION_DOWN || action==AMOTION_EVENT_ACTION_MOVE){
        g->moving=true; g->moveX=x; g->moveY=y;
        if(x>0.58f && y<-0.55f) g->attack=true;
        else if(x>0.28f && x<0.58f && y<-0.55f) g->potion=true;
        else {
            g->left=x<-0.78f; g->right=x<-0.55f && x>-0.76f;
            g->up=x<-0.55f && y<-0.48f && y>-0.68f;
            g->down=x<-0.55f && y<-0.72f;
        }
    } else if(action==AMOTION_EVENT_ACTION_UP || action==AMOTION_EVENT_ACTION_CANCEL){
        g->moving=false; g->left=g->right=g->up=g->down=false;
    }
    return 1;
}
void command(android_app* app,int32_t cmd) {
    Game* g=(Game*)app->userData;
    if(cmd==APP_CMD_INIT_WINDOW && app->window) initDisplay(*g,app->window);
    if(cmd==APP_CMD_TERM_WINDOW) termDisplay(*g);
}
void android_main(android_app* app) {
    app_dummy();
    Game game; app->userData=&game; app->onAppCmd=command; app->onInputEvent=input;
    while(true) {
        int events; android_poll_source* source;
        while(ALooper_pollOnce.(game.ready?16: -1,nullptr,&events,(void**)&source)>=0) {
            if(source) source->process(app,source);
            if(app->destroyRequested){ termDisplay(game); return; }
            if(game.ready) break;
        }
        if(!game.ready) continue;
        if(game.left) game.px=std::max(-0.82f,game.px-0.018f);
        if(game.right) game.px=std::min(0.82f,game.px+0.018f);
        if(game.up) game.py=std::min(0.62f,game.py+0.018f);
        if(game.down) game.py=std::max(-0.68f,game.py-0.018f);
        if(game.attack){ if(game.enemyHp>0 && std::abs(game.px-0.28f)<0.45f && std::abs(game.py+0.10f)<0.45f){ game.enemyHp--; if(game.enemyHp==0){ game.xp+=25; if(game.xp>=50){game.level++;game.xp=0;} } } game.attack=false; }
        if(game.potion){ if(game.potions>0 && game.hp<5){game.hp++;game.potions--;} game.potion=false; }
        if(game.enemyHp==0 && game.chestState==0 && std::abs(game.px-0.64f)<0.25f && std::abs(game.py-0.38f)<0.25f){game.chestState=1;game.potions++;game.xp+=10;}
        if(game.px>0.82f && game.py>0.55f){game.floor++;game.px=-0.7f;game.py=-0.55f;game.enemyHp=3;game.chestState=0;}
        draw(game);
    }
}
