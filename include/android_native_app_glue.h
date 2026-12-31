#pragma once
#include <android/configuration.h>
#include <android/looper.h>
#include <android/native_activity.h>
#include <pthread.h>

/* android_native_app_glue, Google's public NDK sample (Apache License 2.0), as the game uses it. It runs the game on its
 * own thread and passes the callbacks of the Android activity to that thread through a pipe. */

struct android_app;

/** Something the looper waits for. */
struct android_poll_source {
    int32_t id;          /* LOOPER_ID_... */
    android_app* app;
    void (*process)(android_app* app, android_poll_source* source);
};

struct android_app {
    void* userData;                                                  /* 0x0 */
    void (*onAppCmd)(android_app* app, int32_t cmd);                 /* 0x4 */
    int32_t (*onInputEvent)(android_app* app, AInputEvent* event);   /* 0x8 */
    ANativeActivity* activity;                                       /* 0xc */
    AConfiguration* config;                                          /* 0x10 */
    void* savedState;                                                /* 0x14 */
    size_t savedStateSize;                                           /* 0x18 */
    ALooper* looper;                                                 /* 0x1c */
    AInputQueue* inputQueue;                                         /* 0x20 */
    ANativeWindow* window;                                           /* 0x24 */
    ARect contentRect;                                               /* 0x28 */
    int activityState;                                               /* 0x38: APP_CMD_START, _RESUME, _PAUSE or _STOP */
    int destroyRequested;                                            /* 0x3c */

    /* Private to the glue code. */
    pthread_mutex_t mutex;                                           /* 0x40 */
    pthread_cond_t cond;                                             /* 0x44 */
    int msgread;                                                     /* 0x48 */
    int msgwrite;                                                    /* 0x4c */
    pthread_t thread;                                                /* 0x50 */
    android_poll_source cmdPollSource;                               /* 0x54 */
    android_poll_source inputPollSource;                             /* 0x60 */
    int running;                                                     /* 0x6c */
    int stateSaved;                                                  /* 0x70 */
    int destroyed;                                                   /* 0x74 */
    int redrawNeeded;                                                /* 0x78 */
    AInputQueue* pendingInputQueue;                                  /* 0x7c */
    ANativeWindow* pendingWindow;                                    /* 0x80 */
    ARect pendingContentRect;                                        /* 0x84 */
};

enum { LOOPER_ID_MAIN = 1, LOOPER_ID_INPUT = 2, LOOPER_ID_USER = 3 };

enum {
    APP_CMD_INPUT_CHANGED,
    APP_CMD_INIT_WINDOW,
    APP_CMD_TERM_WINDOW,
    APP_CMD_WINDOW_RESIZED,
    APP_CMD_WINDOW_REDRAW_NEEDED,
    APP_CMD_CONTENT_RECT_CHANGED,
    APP_CMD_GAINED_FOCUS,
    APP_CMD_LOST_FOCUS,
    APP_CMD_CONFIG_CHANGED,
    APP_CMD_LOW_MEMORY,
    APP_CMD_START,
    APP_CMD_RESUME,
    APP_CMD_SAVE_STATE,
    APP_CMD_PAUSE,
    APP_CMD_STOP,
    APP_CMD_DESTROY
};

extern "C" {
int8_t android_app_read_cmd(android_app* app);
void android_app_pre_exec_cmd(android_app* app, int8_t cmd);
void android_app_post_exec_cmd(android_app* app, int8_t cmd);
void app_dummy();
void android_main(android_app* app);
}
