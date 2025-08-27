#include <jni.h>
#include <string>
#include <pthread.h>
#include <android/log.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define LOG_TAG "native_threads"
#define ALOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define ALOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

extern "C" JNIEXPORT jstring JNICALL
Java_com_lightwind1_nativethreadsapp_MainActivity_stringFromJNI(
        JNIEnv* env,
        jobject /* this */) {
    std::string hello = "Hello from C++";
    return env->NewStringUTF(hello.c_str());
}

/* ---- Simple ring buffer for int ---- */
typedef struct {
    int *data;
    int capacity;
    int head; // next read index
    int tail; // next write index
    int count;
} ring_buffer_t;

static ring_buffer_t rb;

/* synchronization */
static pthread_mutex_t rb_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t rb_cond = PTHREAD_COND_INITIALIZER;

/* thread handles */
static pthread_t producer_thread;
static pthread_t consumer_thread;

/* running flag */
static volatile int running = 0;

/* helper: init ring buffer */
static int rb_init(ring_buffer_t *r, int capacity) {
    r->data = (int*)malloc(sizeof(int) * capacity);
    if (!r->data) return -1;
    r->capacity = capacity;
    r->head = r->tail = r->count = 0;
    return 0;
}

static void rb_free(ring_buffer_t *r) {
    if (r->data) free(r->data);
    r->data = NULL;
    r->capacity = r->head = r->tail = r->count = 0;
}

/* push: return 0 on success, -1 if full */
static int rb_push(ring_buffer_t *r, int v) {
    if (r->count == r->capacity) return -1; // full
    r->data[r->tail] = v;
    r->tail = (r->tail + 1) % r->capacity;
    r->count++;
    return 0;
}

/* pop: return 0 on success, -1 if empty */
static int rb_pop(ring_buffer_t *r, int *out) {
    if (r->count == 0) return -1; // empty
    *out = r->data[r->head];
    r->head = (r->head + 1) % r->capacity;
    r->count--;
    return 0;
}

/* Producer thread: produce integers 0,1,2,... */
static void* producer_func(void *arg) {
    int counter = 0;
    ALOGI("Producer thread started");
    while (running) {
        pthread_mutex_lock(&rb_mutex);
        if (rb_push(&rb, counter) == 0) {
            ALOGI("Produced: %d (buffer count=%d)", counter, rb.count);
            counter++;
            // notify consumer that data available
            pthread_cond_signal(&rb_cond);
            pthread_mutex_unlock(&rb_mutex);
            // production rate
            usleep(300 * 1000); // 300ms
        } else {
            // buffer full, wait until consumer consumes
            ALOGI("Buffer full, producer waiting");
            // wait for space (release lock while waiting)
            pthread_cond_wait(&rb_cond, &rb_mutex);
            pthread_mutex_unlock(&rb_mutex);
        }
    }
    ALOGI("Producer thread exiting");
    return NULL;
}

/* Consumer thread: read integers and log */
static void* consumer_func(void *arg) {
    ALOGI("Consumer thread started");
    while (running) {
        pthread_mutex_lock(&rb_mutex);
        int value;
        while (rb_pop(&rb, &value) != 0 && running) {
            // buffer empty, wait for producer
            ALOGI("Buffer empty, consumer waiting");
            pthread_cond_wait(&rb_cond, &rb_mutex);
        }
        if (!running) {
            pthread_mutex_unlock(&rb_mutex);
            break;
        }
        // we got a value
        ALOGI("Consumed: %d (buffer count=%d)", value, rb.count);
        // signal producer (in case it was waiting due to full)
        pthread_cond_signal(&rb_cond);
        pthread_mutex_unlock(&rb_mutex);

        // processing time
        usleep(500 * 1000); // 500ms to simulate work
    }
    ALOGI("Consumer thread exiting");
    return NULL;
}

/* JNI start/stop functions */
extern "C"
JNIEXPORT void JNICALL
//JNIEXPORT void JNICALL
Java_com_lightwind1_nativethreadsapp_MainActivity_startNativeThreads(JNIEnv *env, jobject thiz) {
    if (running) {
        ALOGI("Native threads already running");
        return;
    }
    if (rb_init(&rb, 8) != 0) {
        ALOGE("Failed to init ring buffer");
        return;
    }

    running = 1;

    // create producer
    if (pthread_create(&producer_thread, NULL, producer_func, NULL) != 0) {
        ALOGE("Failed to create producer thread");
        running = 0;
        rb_free(&rb);
        return;
    }
    // create consumer
    if (pthread_create(&consumer_thread, NULL, consumer_func, NULL) != 0) {
        ALOGE("Failed to create consumer thread");
        running = 0;
        // notify producer to exit
        pthread_cond_broadcast(&rb_cond);
        pthread_join(producer_thread, NULL);
        rb_free(&rb);
        return;
    }

    ALOGI("Native threads started");
}

//JNIEXPORT void JNICALL
extern "C"
JNIEXPORT void JNICALL
Java_com_lightwind1_nativethreadsapp_MainActivity_stopNativeThreads(JNIEnv *env, jobject thiz) {
    if (!running) {
        ALOGI("Native threads not running");
        return;
    }

    running = 0;

    // wake up any waiting threads
    pthread_mutex_lock(&rb_mutex);
    pthread_cond_broadcast(&rb_cond);
    pthread_mutex_unlock(&rb_mutex);

    // join threads
    pthread_join(producer_thread, NULL);
    pthread_join(consumer_thread, NULL);

    // cleanup buffer
    pthread_mutex_lock(&rb_mutex);
    rb_free(&rb);
    pthread_mutex_unlock(&rb_mutex);

    ALOGI("Native threads stopped and cleaned up");
}