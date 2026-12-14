#include <dlfcn.h>
#include <pthread.h>
#include <unistd.h>

#define SPEED 2.0f
#define START_DELAY 15

typedef void *(*resolve_icall_t)(const char *);
typedef void (*set_timescale_t)(float);
typedef float (*get_timescale_t)(void);

static void *worker(void *arg) {
    (void)arg;
    sleep(START_DELAY);

    resolve_icall_t resolve = NULL;
    for (int i = 0; i < 120 && !resolve; i++) {
        resolve = (resolve_icall_t)dlsym(RTLD_DEFAULT, "il2cpp_resolve_icall");
        if (!resolve) sleep(1);
    }
    if (!resolve) return NULL;

    set_timescale_t setTS = NULL;
    get_timescale_t getTS = NULL;
    for (int i = 0; i < 120 && (!setTS || !getTS); i++) {
        setTS = (set_timescale_t)resolve("UnityEngine.Time::set_timeScale(System.Single)");
        getTS = (get_timescale_t)resolve("UnityEngine.Time::get_timeScale()");
        if (!setTS || !getTS) sleep(1);
    }
    if (!setTS || !getTS) return NULL;

    while (1) {
        float cur = getTS();
        if (cur > 0.99f && cur < 1.01f) setTS(SPEED);
        sleep(1);
    }
    return NULL;
}

__attribute__((constructor)) static void init(void) {
    pthread_t t;
    pthread_create(&t, NULL, worker, NULL);
    pthread_detach(t);
}
