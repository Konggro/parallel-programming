#include "tasksys.h"
#include <algorithm>
#include <queue>

IRunnable::~IRunnable() {}

ITaskSystem::ITaskSystem(int num_threads) {}
ITaskSystem::~ITaskSystem() {}

/*
 * ================================================================
 * Serial task system implementation
 * ================================================================
 */

const char *TaskSystemSerial::name()
{
    return "Serial";
}

TaskSystemSerial::TaskSystemSerial(int num_threads) : ITaskSystem(num_threads)
{
}

TaskSystemSerial::~TaskSystemSerial() {}

void TaskSystemSerial::run(IRunnable *runnable, int num_total_tasks)
{
    for (int i = 0; i < num_total_tasks; i++)
    {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemSerial::runAsyncWithDeps(IRunnable *runnable, int num_total_tasks,
                                          const std::vector<TaskID> &deps)
{
   
    return 0;
}

void TaskSystemSerial::sync()
{
    
    return;
}

/*
 * ================================================================
 * Parallel Task System Implementation
 * ================================================================
 */

const char *TaskSystemParallelSpawn::name()
{
    return "Parallel + Always Spawn";
}

TaskSystemParallelSpawn::TaskSystemParallelSpawn(int num_threads) : ITaskSystem(num_threads), num_threads_(num_threads)
{
}

TaskSystemParallelSpawn::~TaskSystemParallelSpawn() {}

void TaskSystemParallelSpawn::run(IRunnable *runnable, int num_total_tasks)
{
    const int n = std::min(num_threads_, num_total_tasks);
    if (n <= 0) return;
    const long long chunk = num_total_tasks / n;
    std::vector<std::thread> threads;
    threads.reserve(n);

    for (int t = 0; t < n; ++t) {
        const int start = t * chunk;
        const int end = (t == n - 1) ? num_total_tasks : (t + 1) * chunk;
        threads.emplace_back([runnable, num_total_tasks, start, end]() {
            for (int i = start; i < end; ++i)
                runnable->runTask(i, num_total_tasks);
        });
    }
    for (auto &th : threads)
        th.join();
}

TaskID TaskSystemParallelSpawn::runAsyncWithDeps(IRunnable *runnable, int num_total_tasks,
                                                 const std::vector<TaskID> &deps)
{
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelSpawn::sync()
{
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Thread Pool Spinning Task System Implementation
 * ================================================================
 */

const char *TaskSystemParallelThreadPoolSpinning::name()
{
    return "Parallel + Thread Pool + Spin";
}

TaskSystemParallelThreadPoolSpinning::TaskSystemParallelThreadPoolSpinning(int num_threads) : ITaskSystem(num_threads),
    num_threads_(num_threads), next_task_index_(0), completed_count_(0), shutdown_(false),
    current_runnable_(nullptr), num_total_tasks_(0)
{
    workers_.reserve(num_threads_);
    for (int i = 0; i < num_threads_; ++i)
        workers_.emplace_back(&TaskSystemParallelThreadPoolSpinning::workerLoop, this);
}

TaskSystemParallelThreadPoolSpinning::~TaskSystemParallelThreadPoolSpinning()
{
    shutdown_.store(true);
    for (std::thread &w : workers_)
        w.join();
}

void TaskSystemParallelThreadPoolSpinning::workerLoop()
{
    const int CHUNK = 32;
    while (!shutdown_.load()) {
        const int start = next_task_index_.fetch_add(CHUNK);
        if (start >= num_total_tasks_) continue;
        const int end = std::min(start + CHUNK, num_total_tasks_);
        IRunnable *r = current_runnable_;
        int total = num_total_tasks_;
        for (int i = start; i < end; ++i)
            r->runTask(i, total);
        completed_count_.fetch_add(end - start);
    }
}

void TaskSystemParallelThreadPoolSpinning::run(IRunnable *runnable, int num_total_tasks)
{
    if (num_total_tasks <= 0) return;
    current_runnable_ = runnable;
    num_total_tasks_ = num_total_tasks;
    next_task_index_.store(0);
    completed_count_.store(0);

    while (completed_count_.load() < num_total_tasks)
        ;
}

TaskID TaskSystemParallelThreadPoolSpinning::runAsyncWithDeps(IRunnable *runnable, int num_total_tasks,
                                                              const std::vector<TaskID> &deps)
{
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelThreadPoolSpinning::sync()
{
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Thread Pool Sleeping Task System Implementation
 * ================================================================
 */

const char *TaskSystemParallelThreadPoolSleeping::name()
{
    return "Parallel + Thread Pool + Sleep";
}

TaskSystemParallelThreadPoolSleeping::TaskSystemParallelThreadPoolSleeping(int num_threads) : ITaskSystem(num_threads),
    num_threads_(num_threads), shutdown_(false), next_batch_id_(0), batches_in_flight_(0)
{
    workers_.reserve(num_threads_);
    for (int i = 0; i < num_threads_; ++i)
        workers_.emplace_back(&TaskSystemParallelThreadPoolSleeping::workerLoop, this);
}

TaskSystemParallelThreadPoolSleeping::~TaskSystemParallelThreadPoolSleeping()
{
    shutdown_.store(true);
    cv_worker_.notify_all();
    for (std::thread &w : workers_)
        w.join();
}

void TaskSystemParallelThreadPoolSleeping::enqueueBatch(TaskID batch_id, IRunnable *runnable, int num_total_tasks, BatchState *batch_state)
{
    const int CHUNK = 256;
    for (int start = 0; start < num_total_tasks; start += CHUNK) {
        int end = std::min(start + CHUNK, num_total_tasks);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (int i = start; i < end; ++i)
                ready_queue_.push(WorkItem{runnable, i, num_total_tasks, batch_id, batch_state});
        }
        cv_worker_.notify_all();
    }
}

void TaskSystemParallelThreadPoolSleeping::workerLoop()
{
    while (!shutdown_.load()) {
        WorkItem item = {nullptr, -1, 0, -1};
        {
            std::unique_lock<std::mutex> lock(mutex_);
            while (!shutdown_.load() && ready_queue_.empty())
                cv_worker_.wait(lock);
            if (shutdown_.load()) break;
            item = ready_queue_.front();
            ready_queue_.pop();
        }
        if (item.runnable) {
            item.runnable->runTask(item.task_id, item.num_total_tasks);
            const int prev = item.batch_state->completed_count.fetch_add(1);
            if (prev + 1 == item.num_total_tasks) {
                std::vector<std::tuple<TaskID, IRunnable *, int, BatchState *>> to_enqueue;
                {
                    std::unique_lock<std::mutex> lock(mutex_);
                    auto rev_it = reverse_deps_.find(item.batch_id);
                    if (rev_it != reverse_deps_.end()) {
                        for (TaskID dep_batch_id : rev_it->second) {
                            auto db_it = batches_.find(dep_batch_id);
                            if (db_it != batches_.end()) {
                                BatchState &db = db_it->second;
                                db.dep_count--;
                                if (db.dep_count == 0)
                                    to_enqueue.emplace_back(dep_batch_id, db.runnable, db.num_total_tasks, &db);
                            }
                        }
                    }
                    batches_in_flight_--;
                    cv_master_.notify_all();
                }
                for (const auto &t : to_enqueue)
                    enqueueBatch(std::get<0>(t), std::get<1>(t), std::get<2>(t), std::get<3>(t));
            }
        }
    }
}

void TaskSystemParallelThreadPoolSleeping::run(IRunnable *runnable, int num_total_tasks)
{
    runAsyncWithDeps(runnable, num_total_tasks, std::vector<TaskID>());
    sync();
}

TaskID TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps(IRunnable *runnable, int num_total_tasks,
                                                              const std::vector<TaskID> &deps)
{
    TaskID batch_id;
    bool should_enqueue = false;
    BatchState *batch_state_ptr = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        batch_id = next_batch_id_++;
        if (num_total_tasks <= 0)
            return batch_id;
        batch_state_ptr = &batches_[batch_id];
        batch_state_ptr->runnable = runnable;
        batch_state_ptr->num_total_tasks = num_total_tasks;
        batch_state_ptr->completed_count.store(0);
        batch_state_ptr->dep_count = static_cast<int>(deps.size());
        for (TaskID dep : deps)
            reverse_deps_[dep].push_back(batch_id);
        batches_in_flight_++;
        should_enqueue = deps.empty();
    }
    if (should_enqueue)
        enqueueBatch(batch_id, runnable, num_total_tasks, batch_state_ptr);
    return batch_id;
}

void TaskSystemParallelThreadPoolSleeping::sync()
{
    std::unique_lock<std::mutex> lock(mutex_);
    while (batches_in_flight_ > 0)
        cv_master_.wait(lock);
}