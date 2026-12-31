#include "android_native_app_glue.h"

#include <android/log.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* android_native_app_glue, Google's public NDK sample (Apache License 2.0). The game's copy logs more than the sample. */

#define LOGE(...) ((void)__android_log_print(ANDROID_LOG_ERROR, "RSBR", __VA_ARGS__))
#define LOGV(...) ((void)__android_log_print(ANDROID_LOG_VERBOSE, "RSBR", __VA_ARGS__))

static void free_saved_state(android_app* app) {
    pthread_mutex_lock(&app->mutex);
    if (app->savedState != 0) {
        free(app->savedState);
        app->savedState = 0;
        app->savedStateSize = 0;
    }
    pthread_mutex_unlock(&app->mutex);
}

extern "C" int8_t android_app_read_cmd(android_app* app) {
    int8_t cmd;
    if (read(app->msgread, &cmd, sizeof(cmd)) == sizeof(cmd)) {
        switch (cmd) {
            case APP_CMD_SAVE_STATE:
                free_saved_state(app);
                break;
        }
        return cmd;
    } else {
        LOGE("No data on command pipe!");
    }
    return -1;
}

static void print_cur_config(android_app* app) {
    char language[2], country[2];
    AConfiguration_getLanguage(app->config, language);
    AConfiguration_getCountry(app->config, country);
    LOGV("Config: mcc=%d mnc=%d lang=%c%c cnt=%c%c orien=%d touch=%d dens=%d keys=%d nav=%d keysHid=%d navHid=%d sdk=%d "
         "size=%d long=%d modetype=%d modenight=%d",
         AConfiguration_getMcc(app->config), AConfiguration_getMnc(app->config), language[0], language[1], country[0],
         country[1], AConfiguration_getOrientation(app->config), AConfiguration_getTouchscreen(app->config),
         AConfiguration_getDensity(app->config), AConfiguration_getKeyboard(app->config),
         AConfiguration_getNavigation(app->config), AConfiguration_getKeysHidden(app->config),
         AConfiguration_getNavHidden(app->config), AConfiguration_getSdkVersion(app->config),
         AConfiguration_getScreenSize(app->config), AConfiguration_getScreenLong(app->config),
         AConfiguration_getUiModeType(app->config), AConfiguration_getUiModeNight(app->config));
}

extern "C" void android_app_pre_exec_cmd(android_app* app, int8_t cmd) {
    switch (cmd) {
        case APP_CMD_INPUT_CHANGED:
            LOGV("APP_CMD_INPUT_CHANGED\n");
            pthread_mutex_lock(&app->mutex);
            if (app->inputQueue != 0)
                AInputQueue_detachLooper(app->inputQueue);
            app->inputQueue = app->pendingInputQueue;
            if (app->inputQueue != 0) {
                LOGV("Attaching input queue to looper");
                AInputQueue_attachLooper(app->inputQueue, app->looper, LOOPER_ID_INPUT, 0, &app->inputPollSource);
            }
            pthread_cond_broadcast(&app->cond);
            pthread_mutex_unlock(&app->mutex);
            break;
        case APP_CMD_INIT_WINDOW:
            LOGV("APP_CMD_INIT_WINDOW\n");
            pthread_mutex_lock(&app->mutex);
            app->window = app->pendingWindow;
            pthread_cond_broadcast(&app->cond);
            pthread_mutex_unlock(&app->mutex);
            break;
        case APP_CMD_TERM_WINDOW:
            LOGV("Activity: APP_CMD_TERM_WINDOW\n");
            pthread_cond_broadcast(&app->cond);
            break;
        case APP_CMD_RESUME:
        case APP_CMD_START:
        case APP_CMD_PAUSE:
        case APP_CMD_STOP:
            if (cmd == APP_CMD_RESUME)
                LOGV("activityState=%d (RESUME)\n", cmd);
            else if (cmd == APP_CMD_START)
                LOGV("activityState=%d (START)\n", cmd);
            else if (cmd == APP_CMD_PAUSE)
                LOGV("activityState=%d (PAUSE)\n", cmd);
            else if (cmd == APP_CMD_STOP)
                LOGV("activityState=%d (STOP)\n", cmd);
            else
                LOGV("activityState=%d\n", cmd);
            pthread_mutex_lock(&app->mutex);
            app->activityState = cmd;
            pthread_cond_broadcast(&app->cond);
            pthread_mutex_unlock(&app->mutex);
            break;
        case APP_CMD_CONFIG_CHANGED:
            LOGV("APP_CMD_CONFIG_CHANGED\n");
            AConfiguration_fromAssetManager(app->config, app->activity->assetManager);
            print_cur_config(app);
            break;
        case APP_CMD_DESTROY:
            LOGV("APP_CMD_DESTROY\n");
            app->destroyRequested = 1;
            break;
    }
}

extern "C" void android_app_post_exec_cmd(android_app* app, int8_t cmd) {
    switch (cmd) {
        case APP_CMD_TERM_WINDOW:
            LOGV("APP_CMD_TERM_WINDOW\n");
            pthread_mutex_lock(&app->mutex);
            app->window = 0;
            pthread_cond_broadcast(&app->cond);
            pthread_mutex_unlock(&app->mutex);
            break;
        case APP_CMD_SAVE_STATE:
            LOGV("APP_CMD_SAVE_STATE\n");
            pthread_mutex_lock(&app->mutex);
            app->stateSaved = 1;
            pthread_cond_broadcast(&app->cond);
            pthread_mutex_unlock(&app->mutex);
            break;
        case APP_CMD_RESUME:
            free_saved_state(app);
            break;
    }
}

extern "C" void app_dummy() {}

static void android_app_destroy(android_app* app) {
    LOGV("android_app_destroy!");
    free_saved_state(app);
    pthread_mutex_lock(&app->mutex);
    if (app->inputQueue != 0)
        AInputQueue_detachLooper(app->inputQueue);
    AConfiguration_delete(app->config);
    app->destroyed = 1;
    pthread_cond_broadcast(&app->cond);
    pthread_mutex_unlock(&app->mutex);
    // The app must not be touched from here on: the main thread frees it.
}

static void process_input(android_app* app, android_poll_source* source) {
    AInputEvent* event = 0;
    while (AInputQueue_getEvent(app->inputQueue, &event) >= 0) {
        if (AInputQueue_preDispatchEvent(app->inputQueue, event))
            continue;
        int32_t handled = 0;
        if (app->onInputEvent != 0)
            handled = app->onInputEvent(app, event);
        AInputQueue_finishEvent(app->inputQueue, event, handled);
    }
}

static void process_cmd(android_app* app, android_poll_source* source) {
    int8_t cmd = android_app_read_cmd(app);
    android_app_pre_exec_cmd(app, cmd);
    if (app->onAppCmd != 0)
        app->onAppCmd(app, cmd);
    android_app_post_exec_cmd(app, cmd);
}

/** The game's own thread. */
static void* android_app_entry(void* param) {
    android_app* app = (android_app*)param;
    app->config = AConfiguration_new();
    AConfiguration_fromAssetManager(app->config, app->activity->assetManager);
    print_cur_config(app);

    app->cmdPollSource.id = LOOPER_ID_MAIN;
    app->cmdPollSource.app = app;
    app->cmdPollSource.process = process_cmd;
    app->inputPollSource.id = LOOPER_ID_INPUT;
    app->inputPollSource.app = app;
    app->inputPollSource.process = process_input;

    ALooper* looper = ALooper_prepare(ALOOPER_PREPARE_ALLOW_NON_CALLBACKS);
    ALooper_addFd(looper, app->msgread, LOOPER_ID_MAIN, ALOOPER_EVENT_INPUT, 0, &app->cmdPollSource);
    app->looper = looper;

    pthread_mutex_lock(&app->mutex);
    app->running = 1;
    pthread_cond_broadcast(&app->cond);
    pthread_mutex_unlock(&app->mutex);

    android_main(app);

    android_app_destroy(app);
    return 0;
}

// The rest runs on the main thread of the activity.

static android_app* android_app_create(ANativeActivity* activity, void* savedState, size_t savedStateSize) {
    android_app* app = (android_app*)malloc(sizeof(android_app));
    memset(app, 0, sizeof(android_app));
    app->activity = activity;

    pthread_mutex_init(&app->mutex, 0);
    pthread_cond_init(&app->cond, 0);

    if (savedState != 0) {
        app->savedState = malloc(savedStateSize);
        app->savedStateSize = savedStateSize;
        memcpy(app->savedState, savedState, savedStateSize);
    }

    int msgpipe[2];
    if (pipe(msgpipe)) {
        LOGE("could not create pipe: %s", strerror(errno));
        return 0;
    }
    app->msgread = msgpipe[0];
    app->msgwrite = msgpipe[1];

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_create(&app->thread, &attr, android_app_entry, app);

    pthread_mutex_lock(&app->mutex);
    while (!app->running)
        pthread_cond_wait(&app->cond, &app->mutex);
    pthread_mutex_unlock(&app->mutex);

    return app;
}

static void android_app_write_cmd(android_app* app, int8_t cmd) {
    if (write(app->msgwrite, &cmd, sizeof(cmd)) != sizeof(cmd))
        LOGE("Activity: Failure writing android_app cmd: %s\n", strerror(errno));
}

static void android_app_set_input(android_app* app, AInputQueue* inputQueue) {
    pthread_mutex_lock(&app->mutex);
    app->pendingInputQueue = inputQueue;
    android_app_write_cmd(app, APP_CMD_INPUT_CHANGED);
    while (app->inputQueue != app->pendingInputQueue)
        pthread_cond_wait(&app->cond, &app->mutex);
    pthread_mutex_unlock(&app->mutex);
}

static void android_app_set_window(android_app* app, ANativeWindow* window) {
    pthread_mutex_lock(&app->mutex);
    if (app->pendingWindow != 0)
        android_app_write_cmd(app, APP_CMD_TERM_WINDOW);
    app->pendingWindow = window;
    if (window != 0)
        android_app_write_cmd(app, APP_CMD_INIT_WINDOW);
    while (app->window != app->pendingWindow)
        pthread_cond_wait(&app->cond, &app->mutex);
    pthread_mutex_unlock(&app->mutex);
}

static void android_app_set_activity_state(android_app* app, int8_t cmd) {
    pthread_mutex_lock(&app->mutex);
    android_app_write_cmd(app, cmd);
    while (app->activityState != cmd)
        pthread_cond_wait(&app->cond, &app->mutex);
    LOGV("SetActivityState: success %d\n", cmd);
    pthread_mutex_unlock(&app->mutex);
}

static void android_app_free(android_app* app) {
    pthread_mutex_lock(&app->mutex);
    android_app_write_cmd(app, APP_CMD_DESTROY);
    while (!app->destroyed)
        pthread_cond_wait(&app->cond, &app->mutex);
    pthread_mutex_unlock(&app->mutex);

    close(app->msgread);
    close(app->msgwrite);
    pthread_cond_destroy(&app->cond);
    pthread_mutex_destroy(&app->mutex);
    free(app);
}

static void onDestroy(ANativeActivity* activity) {
    LOGV("Activity: Destroy: %p\n", activity);
    android_app_free((android_app*)activity->instance);
}

static void onStart(ANativeActivity* activity) {
    LOGV("Activity: Start: %p\n", activity);
    android_app_set_activity_state((android_app*)activity->instance, APP_CMD_START);
}

static void onResume(ANativeActivity* activity) {
    LOGV("Activity: Resume: %p\n", activity);
    android_app_set_activity_state((android_app*)activity->instance, APP_CMD_RESUME);
}

static void* onSaveInstanceState(ANativeActivity* activity, size_t* outLen) {
    android_app* app = (android_app*)activity->instance;
    void* savedState = 0;

    LOGV("SaveInstanceState: %p\n", activity);
    pthread_mutex_lock(&app->mutex);
    app->stateSaved = 0;
    android_app_write_cmd(app, APP_CMD_SAVE_STATE);
    while (!app->stateSaved)
        pthread_cond_wait(&app->cond, &app->mutex);

    if (app->savedState != 0) {
        savedState = app->savedState;
        *outLen = app->savedStateSize;
        app->savedState = 0;
        app->savedStateSize = 0;
    }
    pthread_mutex_unlock(&app->mutex);

    return savedState;
}

static void onPause(ANativeActivity* activity) {
    LOGV("Activity: Pause: %p\n", activity);
    android_app_set_activity_state((android_app*)activity->instance, APP_CMD_PAUSE);
}

static void onStop(ANativeActivity* activity) {
    LOGV("Activity: Stop: %p\n", activity);
    android_app_set_activity_state((android_app*)activity->instance, APP_CMD_STOP);
}

static void onConfigurationChanged(ANativeActivity* activity) {
    android_app* app = (android_app*)activity->instance;
    LOGV("ConfigurationChanged: %p\n", activity);
    android_app_write_cmd(app, APP_CMD_CONFIG_CHANGED);
}

static void onLowMemory(ANativeActivity* activity) {
    android_app* app = (android_app*)activity->instance;
    LOGV("LowMemory: %p\n", activity);
    android_app_write_cmd(app, APP_CMD_LOW_MEMORY);
}

static void onWindowFocusChanged(ANativeActivity* activity, int focused) {
    LOGV("WindowFocusChanged: %p -- %d\n", activity, focused);
    android_app_write_cmd((android_app*)activity->instance, focused ? APP_CMD_GAINED_FOCUS : APP_CMD_LOST_FOCUS);
}

static void onNativeWindowCreated(ANativeActivity* activity, ANativeWindow* window) {
    LOGV("NativeWindowCreated: %p -- %p\n", activity, window);
    android_app_set_window((android_app*)activity->instance, window);
}

static void onNativeWindowDestroyed(ANativeActivity* activity, ANativeWindow* window) {
    LOGV("NativeWindowDestroyed: %p -- %p\n", activity, window);
    android_app_set_window((android_app*)activity->instance, 0);
}

static void onInputQueueCreated(ANativeActivity* activity, AInputQueue* queue) {
    LOGV("InputQueueCreated: %p -- %p\n", activity, queue);
    android_app_set_input((android_app*)activity->instance, queue);
}

static void onInputQueueDestroyed(ANativeActivity* activity, AInputQueue* queue) {
    LOGV("InputQueueDestroyed: %p -- %p\n", activity, queue);
    android_app_set_input((android_app*)activity->instance, 0);
}

/** The entry point of the library. */
extern "C" void ANativeActivity_onCreate(ANativeActivity* activity, void* savedState, size_t savedStateSize) {
    LOGV("Creating: %p\n", activity);
    activity->callbacks->onDestroy = onDestroy;
    activity->callbacks->onStart = onStart;
    activity->callbacks->onResume = onResume;
    activity->callbacks->onSaveInstanceState = onSaveInstanceState;
    activity->callbacks->onPause = onPause;
    activity->callbacks->onStop = onStop;
    activity->callbacks->onConfigurationChanged = onConfigurationChanged;
    activity->callbacks->onLowMemory = onLowMemory;
    activity->callbacks->onWindowFocusChanged = onWindowFocusChanged;
    activity->callbacks->onNativeWindowCreated = onNativeWindowCreated;
    activity->callbacks->onNativeWindowDestroyed = onNativeWindowDestroyed;
    activity->callbacks->onInputQueueCreated = onInputQueueCreated;
    activity->callbacks->onInputQueueDestroyed = onInputQueueDestroyed;

    activity->instance = android_app_create(activity, savedState, savedStateSize);
}
