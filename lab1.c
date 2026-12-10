#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define EVENTS_COUNT 5

typedef struct {
    int id;
    char text[64];
} Event;

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t condition;
    int ready;
    int stopping;
    Event *data;
} Monitor;

static Monitor mon = {
    PTHREAD_MUTEX_INITIALIZER,
    PTHREAD_COND_INITIALIZER,

    0, 0, NULL
};

static int provide(Event *e)
{
    pthread_mutex_lock(&mon.mutex);

    if (mon.ready) {
        pthread_mutex_unlock(&mon.mutex);
        return 0;
    }

    mon.data = e;
    mon.ready = 1;

    printf("[Поставщик] отправил событие #%d: %s\n", e->id, e->text);

    fflush(stdout);
    pthread_cond_signal(&mon.condition);
    pthread_mutex_unlock(&mon.mutex);

    return 1;
}

static Event *consume(void)
{
    pthread_mutex_lock(&mon.mutex);

    while (!mon.ready && !mon.stopping)
        pthread_cond_wait(&mon.condition, &mon.mutex);

    if (!mon.ready) {
        pthread_mutex_unlock(&mon.mutex);
        return NULL;
    }

    Event *e = mon.data;
    mon.data = NULL;
    mon.ready = 0;

    printf("[Потребитель] получил событие #%d: %s\n", e->id, e->text);

    fflush(stdout);
    pthread_mutex_unlock(&mon.mutex);

    return e;
}

static void stop_monitor(void)
{
    pthread_mutex_lock(&mon.mutex);
    mon.stopping = 1;
    pthread_cond_broadcast(&mon.condition);
    pthread_mutex_unlock(&mon.mutex);
}

static void *producer(void *arg)
{
    (void)arg;

    for (int i = 1; i <= EVENTS_COUNT; i++) {
        sleep(1);
        Event *e = malloc(sizeof *e);
        e->id = i;
        snprintf(e->text, sizeof e->text, "данные события %d", i);

        while (!provide(e))
            usleep(10000);
    }

    stop_monitor();

    return NULL;
}

static void *consumer(void *arg)
{
    (void)arg;
    Event *e;

    while ((e = consume()) != NULL) {
        free(e);
    }

    return NULL;
}

int main(void)
{
    pthread_t p, c;

    pthread_create(&c, NULL, consumer, NULL);
    pthread_create(&p, NULL, producer, NULL);

    pthread_join(p, NULL);
    pthread_join(c, NULL);

    pthread_cond_destroy(&mon.condition);
    pthread_mutex_destroy(&mon.mutex);

    return 0;
}
