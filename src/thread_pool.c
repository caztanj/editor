#define INITIAL_THREAD_POOL_QUEUE_CAPACITY 64

typedef void (*Thread_Pool_Task_Procedure)(void *user_data);

typedef struct thread_pool_task {
    Thread_Pool_Task_Procedure procedure;
    void *user_data;
} Thread_Pool_Task;

typedef struct thread_pool {
    Platform_Thread **workers;
    int worker_count;

    Platform_Mutex *mutex;
    Platform_Condition_Variable *work_available;
    Platform_Condition_Variable *all_idle;

    Thread_Pool_Task *task_queue;
    int task_queue_capacity;
    int task_queue_head;
    int task_queue_tail;
    int task_queue_count;

    int active_worker_count;
    bool initialized;
    bool shutting_down;
} Thread_Pool;

#define global_thread_pool (*active_editor_context->thread_pool)

void thread_pool_worker_main(void *user_data) {
    Thread_Pool *pool = (Thread_Pool *)user_data;

    for (;;) {
        platform_mutex_lock(pool->mutex);

        while (pool->task_queue_count == 0 && !pool->shutting_down) {
            platform_condition_variable_wait(pool->work_available, pool->mutex);
        }

        if (pool->shutting_down && pool->task_queue_count == 0) {
            platform_mutex_unlock(pool->mutex);
            break;
        }

        Thread_Pool_Task task = pool->task_queue[pool->task_queue_head];
        pool->task_queue_head = (pool->task_queue_head + 1) % pool->task_queue_capacity;

        pool->task_queue_count -= 1;
        pool->active_worker_count += 1;

        platform_mutex_unlock(pool->mutex);

        task.procedure(task.user_data);
        reset_temporary_storage();

        platform_mutex_lock(pool->mutex);

        pool->active_worker_count -= 1;

        if (pool->active_worker_count == 0 && pool->task_queue_count == 0) {
            platform_condition_variable_broadcast(pool->all_idle);
        }

        platform_mutex_unlock(pool->mutex);
    }
}

void thread_pool_initialize(Thread_Pool *pool, int requested_worker_count) {
    assert(pool != NULL);

    if (pool->initialized) return;

    int resolved_worker_count = requested_worker_count;

    if (resolved_worker_count <= 0) {
        resolved_worker_count = MIN(MAX(1, platform_get_processor_count() - 1), 8);
    }

    pool->worker_count        = resolved_worker_count;
    pool->task_queue_capacity = INITIAL_THREAD_POOL_QUEUE_CAPACITY;
    pool->task_queue_head     = 0;
    pool->task_queue_tail     = 0;
    pool->task_queue_count    = 0;
    pool->active_worker_count = 0;
    pool->shutting_down       = false;

    pool->task_queue     = calloc((size_t)pool->task_queue_capacity, sizeof(Thread_Pool_Task));
    pool->workers        = calloc((size_t)pool->worker_count, sizeof(Platform_Thread *));
    pool->mutex          = platform_mutex_create();
    pool->work_available = platform_condition_variable_create();
    pool->all_idle       = platform_condition_variable_create();

    assert(pool->task_queue != NULL && pool->workers != NULL);

    pool->initialized = true;

    for (int i = 0; i < pool->worker_count; i++) {
        pool->workers[i] = platform_thread_create(thread_pool_worker_main, pool);
    }
}

void thread_pool_submit(Thread_Pool *pool, Thread_Pool_Task_Procedure procedure, void *user_data) {
    assert(pool != NULL && pool->initialized && procedure != NULL);

    platform_mutex_lock(pool->mutex);

    if (pool->shutting_down) {
        platform_mutex_unlock(pool->mutex);
        return;
    }

    if (pool->task_queue_count == pool->task_queue_capacity) {
        int new_capacity            = pool->task_queue_capacity * 2;
        Thread_Pool_Task *new_queue = calloc((size_t)new_capacity, sizeof(Thread_Pool_Task));

        assert(new_queue != NULL);

        for (int i = 0; i < pool->task_queue_count; i++) {
            int source_index = (pool->task_queue_head + i) % pool->task_queue_capacity;
            new_queue[i]     = pool->task_queue[source_index];
        }

        free(pool->task_queue);

        pool->task_queue          = new_queue;
        pool->task_queue_capacity = new_capacity;
        pool->task_queue_head     = 0;
        pool->task_queue_tail     = pool->task_queue_count;
    }

    pool->task_queue[pool->task_queue_tail] = (Thread_Pool_Task) {
        .procedure = procedure,
        .user_data = user_data,
    };

    pool->task_queue_tail   = (pool->task_queue_tail + 1) % pool->task_queue_capacity;
    pool->task_queue_count += 1;

    platform_condition_variable_signal(pool->work_available);
    platform_mutex_unlock(pool->mutex);
}

void thread_pool_wait_idle(Thread_Pool *pool) {
    if (!pool || !pool->initialized) return;

    platform_mutex_lock(pool->mutex);

    while (pool->task_queue_count > 0 || pool->active_worker_count > 0) {
        platform_condition_variable_wait(pool->all_idle, pool->mutex);
    }

    platform_mutex_unlock(pool->mutex);
}

bool thread_pool_has_active_work(Thread_Pool *pool) {
    if (!pool || !pool->initialized) return false;

    platform_mutex_lock(pool->mutex);

    bool active = (pool->task_queue_count > 0 || pool->active_worker_count > 0);

    platform_mutex_unlock(pool->mutex);

    return active;
}

void thread_pool_shutdown(Thread_Pool *pool) {
    if (!pool || !pool->initialized) return;

    platform_mutex_lock(pool->mutex);

    pool->shutting_down = true;

    platform_condition_variable_broadcast(pool->work_available);
    platform_mutex_unlock(pool->mutex);

    for (int i = 0; i < pool->worker_count; i++) {
        platform_thread_join(pool->workers[i]);
    }

    platform_condition_variable_destroy(pool->all_idle);
    platform_condition_variable_destroy(pool->work_available);
    platform_mutex_destroy(pool->mutex);

    free(pool->workers);
    free(pool->task_queue);

    *pool = (Thread_Pool) { 0 };
}

int thread_pool_get_worker_count(Thread_Pool *pool) {
    if (!pool || !pool->initialized || pool->worker_count < 1) return 1;
    return pool->worker_count;
}
