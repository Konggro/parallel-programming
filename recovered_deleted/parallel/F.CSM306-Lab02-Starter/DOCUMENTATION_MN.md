# F.CSM306 Лаборатори №2 — Ажил (Task) Системийн Бүрэн Документаци

## 1. Ерөнхий зорилго

Энэхүү лабораторийн зорилго нь **олон цөмт процессорын нөөцийг оновчтой удирдах**, **өндөр гүйцэтгэлтэй ажил (task) систем** хөгжүүлэхэд оршино. Дараах 4 төрлийн системийг хэрэгжүүлсэн:

| Систем | Тайлбар | Үр дүн (хурд) |
|--------|---------|----------------|
| Serial | Нэг thread дээр дарааллаар | Хамгийн удаан |
| Parallel Spawn | run() бүрт thread үүсгэж устгана | Дунд зэрэг |
| Parallel Spinning Pool | Thread pool + mutex, ажилгүй үед spin | Хурдан |
| Parallel Sleeping Pool | Thread pool + condition_variable, ажилгүй үед унтана | Хамгийн хурдан |

Хүлээгдэх дараалал: **Serial > Parallel Spawn > Parallel Spinning Pool > Parallel Sleeping Pool**.

---

## 2. Интерфейс (itasksys.h)

### 2.1 IRunnable

Ажил бүрийг гүйцэтгэх **интерфейс**. Дараах виртуал функцтай:

- **`runTask(int task_id, int num_total_tasks)`**  
  Нэг ажил (task) гүйцэтгэнэ. `task_id` нь 0-ээс `num_total_tasks - 1` хооронд. Систем энэ функцийг олон thread-ээс дуудаж болно.

### 2.2 ITaskSystem

Бүх ажил системийн **суурь класс**. Дараах үндсэн функцуудтай:

- **`run(runnable, num_total_tasks)`**  
  `num_total_tasks` ширхэг ажлыг **синхрон** гүйцэтгэнэ. Дуудагдах thread бүх ажил дуустал хүлээнэ.

- **`runAsyncWithDeps(runnable, num_total_tasks, deps)`**  
  Ажилуудыг **асинхрон** эхлүүлнэ; `deps` дахь өмнөх batch-ууд дууссаны дараа л энэ batch эхэлнэ. **Шууд буцна** (block хийхгүй). Буцах **TaskID**-г дараагийн хамааралд ашиглана.

- **`sync()`**  
  Одоогоос өмнө дуудагдаад дараалалд орсон **бүх ажлууд** дуустал хүлээнэ.

---

## 3. Дэлгэрэнгүй систем бүрийн тайлбар

### 3.1 TaskSystemSerial (Цуваа)

**Файл:** `tasksys.cpp` (мөр 16–45)

**Юу болж байгаа вэ:**  
Бүх ажлыг **нэг thread** (дуудаж буй thread) дээр **дарааллаар** гүйцэтгэнэ.

**Гол код:**

```cpp
void TaskSystemSerial::run(IRunnable *runnable, int num_total_tasks)
{
    for (int i = 0; i < num_total_tasks; i++)
        runnable->runTask(i, num_total_tasks);
}
```

**Үр дүн:**  
- `run()` дуудагдах бүрд 0, 1, 2, ..., num_total_tasks-1 дугаартай ажлууд дараалан гүйцэтгэгдэнэ.  
- Олон цөм ашигладаггүй тул **хамгийн удаан** хугацаа гарна (жишээ нь ~0.016s).

---

### 3.2 TaskSystemParallelSpawn (Thread үүсгэж/устгах)

**Файл:** `tasksys.cpp` (мөр 55–95), `tasksys.h` — `num_threads_` гишүүн

**Юу болж байгаа вэ:**  
`run()` дуудагдах **бүрт** шинэ thread-үүд үүсч, ажлыг **статик хуваарилж**, дууссаны дараа бүгдийг нь **join** хийж устгана.

**Гол код:**

```cpp
const int n = std::min(num_threads_, num_total_tasks);  // thread-ийн тоо
long long chunk = num_total_tasks / n;                  // thread бүрт ногдох ажил

for (int t = 0; t < n; ++t) {
    int start = t * chunk;
    int end = (t == n - 1) ? num_total_tasks : (t + 1) * chunk;
    threads.emplace_back([runnable, num_total_tasks, start, end]() {
        for (int i = start; i < end; ++i)
            runnable->runTask(i, num_total_tasks);
    });
}
for (auto &th : threads)
    th.join();
```

**Үр дүн:**  
- Ажилууд n ширхэг thread-д хуваагдана (жишээ: 8 thread, 5000 ажил → thread бүр ~625 ажил).  
- Олон цөм ашиглагдана тул Serial-аас **хурдан** (жишээ нь ~0.006s).  
- **Сул тал:** run() бүрт thread үүсгэж/устгадаг тул давтагдах run()-д **overhead** их.

---

### 3.3 TaskSystemParallelThreadPoolSpinning (Thread pool + Spin)

**Файл:** `tasksys.cpp` (мөр 105–163), `tasksys.h` — workers_, mutex_, next_task_index_, completed_count_, shutdown_, current_runnable_, num_total_tasks_

**Юу болж байгаа вэ:**  
- **Байгуулагч:** Програмын эхэнд **нэг удаа** `num_threads_` ширхэг worker thread үүсгэж, тэдгээр нь `workerLoop()` ажиллуулна.  
- **run():** Одоогийн ажил (runnable, num_total_tasks) тохируулаад, worker-ууд **mutex-ээр** дараагийн task index авч, `runTask()` дуудаж, дууссан тоог нэмэгдүүлнэ. Үндсэн thread **completed_count == num_total_tasks** болтол **spin** (while давталт) хийнэ.  
- **Ажилгүй үед:** Worker-ууд **while (!shutdown)** давталтаар байж, дахин ажил ирэхийг хүлээнэ (CPU-г **идэвхтэй** ашиглана — spinning).

**Гол код:**

**Байгуулагч — thread pool үүсгэх:**

```cpp
for (int i = 0; i < num_threads_; ++i)
    workers_.emplace_back(&TaskSystemParallelThreadPoolSpinning::workerLoop, this);
```

**Worker — mutex-ээр нэг ажил авах, гүйцэтгэх:**

```cpp
std::lock_guard<std::mutex> lock(mutex_);
if (next_task_index_.load() < num_total_tasks_)
    my_task = next_task_index_++;
// ...
current_runnable_->runTask(my_task, num_total_tasks_);
completed_count_++;
```

**run() — үндсэн thread хүлээх:**

```cpp
current_runnable_ = runnable;
num_total_tasks_ = num_total_tasks;
next_task_index_.store(0);
completed_count_.store(0);
while (completed_count_.load() < num_total_tasks)
    ;  // spin хүлээх
```

**Үр дүн:**  
- Thread дахин үүсгэгдэхгүй тул Spawn-аас **хурдан** (жишээ нь ~0.006s).  
- **Сул тал:** Ажил дууссан үед worker-ууд **spin** хийсээр CPU-г шатаадаг.

---

### 3.4 TaskSystemParallelThreadPoolSleeping (Thread pool + Унтах/Сэрэх)

**Файл:** `tasksys.cpp` (мөр 171–272), `tasksys.h` — cv_worker_, cv_master_, ready_queue_, batches_, reverse_deps_, next_batch_id_, batches_in_flight_, WorkItem, BatchState

**Юу болж байгаа вэ:**  
- Thread pool нэг удаа үүснэ (Spinning-тэй адил).  
- Ажилууд **дараалал (ready_queue_)**-д орно. Worker-ууд дараалалаас ажил авч гүйцэтгэнэ.  
- **Ажилгүй үед:** Worker-ууд **condition_variable (cv_worker_)** дээр **wait** хийнэ — CPU ашиглахгүй.  
- **Шинэ ажил ирэхэд:** run() эсвэл batch бэлэн болоход **notify_all()** дуудагдаж, worker-ууд сэрнэ.  
- **Бүх ажил дууссан үед:** Сүүлчийн ажил дуусгасан worker **cv_master_.notify_all()** дуудаж, run() эсвэл sync() хүлээж буй thread-ийг сэргээнэ.

**Part I — run():**  
Одоо `run()` нь дотооддоо **runAsyncWithDeps(runnable, num_total_tasks, {})** дуудаад дараа нь **sync()** дуудаж байгаа тул, доорх Part II-ийн нэг batch + sync логиктой ижил урсгал ашиглана.

**Үр дүн:**  
- Spinning-аас ялгаатай нь ажилгүй үед CPU шатаахгүй тул ихэвчлэн **хамгийн бага хугацаа** (жишээ нь ~0.006s) гарна.

---

## 4. Part II — Асинхрон ажил + Хамаарал (runAsyncWithDeps, sync)

Зөвхөн **TaskSystemParallelThreadPoolSleeping** дээр энэ хэсгийг бүрэн хэрэгжүүлсэн.

### 4.0 Part II шаардлагууд — Кодтой холбох

| Шаардлага | Хэрэгжүүлэлт (tasksys.cpp / tasksys.h) |
|-----------|----------------------------------------|
| **runAsyncWithDeps() дуудагдахад ажил шууд дуусах албагүй, зөвхөн дараалалд бүртгэж шууд буцана (Non-blocking)** | `runAsyncWithDeps()` нь batch-ийг `batches_` болон (шаардлагатай бол) `reverse_deps_`-д бүртгээд, deps хоосон бол `enqueueBatch()` дуудаад **даруй return batch_id** хийнэ. Ажил дуусахыг хүлээхгүй. |
| **Хамааралгүй ажил → шууд "ready queue"-д оруулах** | `deps.empty()` үед `enqueueBatch(batch_id, runnable, num_total_tasks, batch_state_ptr)` дуудагдаж, бүх даалгавар `ready_queue_`-д орно. Worker-ууд дарааллаас ажил авч ажиллана. |
| **Хамааралтай ажил → ready queue-д орохгүй, хүлээлгийн жагсаалтанд; өмнөх дууссаны дараа бэлэн болгох** | `deps` байхад batch нь зөвхөн `batches_` болон `reverse_deps_[dep].push_back(batch_id)`-аар бүртгэгдэнэ. Өмнөх batch дуусахад `workerLoop()` дотор `dep_count--` хийгээд `dep_count == 0` бол `enqueueBatch(...)` дуудаж тухайн batch-ийн ажлуудыг ready queue-д оруулна. |
| **sync() дуудагдах үед дараалалд байсан бүх ажил бүрэн дуустал хүлээх** | `sync()` нь `batches_in_flight_ > 0` байхад `cv_master_.wait(lock)` хийнэ. Сүүлчийн даалгавар дуусмагц worker `batches_in_flight_--` болон `cv_master_.notify_all()` хийж, sync() сэрж гарна. |

### 4.1 Өгөгдлийн бүтэц (tasksys.h)

- **WorkItem:** Нэг ажил — ямар runnable, ямар task_id, хэдэн нийт ажилтай, ямар batch_id-тай.
- **BatchState:** Нэг “batch” (нэг runAsyncWithDeps-ийн бүх ажил) — runnable, num_total_tasks, хэд дууссан (completed_count), хэд хамаарал үлдсэн (dep_count).
- **ready_queue_:** Гүйцэтгэхэд бэлэн ажлуудын дараалал (WorkItem-ууд).
- **batches_:** batch_id → BatchState.
- **reverse_deps_:** Өгөгдсөн batch_id дууссаны дараа ямар batch-ууд “бэлэн” болох вэ (тэдгээр batch-ийн dep_count буурна).
- **next_batch_id_:** Дараагийн batch-д өгөх ID.
- **batches_in_flight_:** Одоогоор дуусаагүй batch-уудын тоо; sync() энэ 0 болтол хүлээнэ.

### 4.2 runAsyncWithDeps() — Юу болж байгаа вэ (tasksys.cpp, мөр 241–262)

1. **mutex** барьж, **batch_id = next_batch_id_++** авна.  
2. **num_total_tasks <= 0** бол ямар ч ажил нэмэхгүй, **batch_id** буцаана.  
3. **BatchState** үүсгэж: runnable, num_total_tasks, completed_count = 0, dep_count = deps.size().  
4. **batches_[batch_id] = state**.  
5. **deps** бүрийн хувьд **reverse_deps_[dep].push_back(batch_id)** — энэ batch нь “dep дууссанаас хамаарна”.  
6. **batches_in_flight_++** — шинэ batch нэмэгдлээ.  
7. **deps хоосон** бол **enqueueBatch(...)** дуудаж бүх ажлыг ready_queue_-д оруулж, **cv_worker_.notify_all()** — worker-ууд сэрнэ.  
8. **Шууд буцаана** (хүлээхгүй).

**Үр дүн:**  
Дуудалт бүр **TaskID** буцаадаг. Энэ ID-г дараагийн runAsyncWithDeps-ийн **deps** векторт өгч “энэ batch дууссаны дараа эхлэх” гэж зааж өгнө.

### 4.3 enqueueBatch() — Бэлэн ажлуудыг дараалалд оруулах (мөр 191–196)

- Batch-ийн **бүх ажил** (task_id 0 .. num_total_tasks-1)-ийг **WorkItem** болгон **ready_queue_**-д push хийнэ.  
- **cv_worker_.notify_all()** дуудаж worker-уудыг сэргээнэ.

Энэ функц нь **runAsyncWithDeps** (deps хоосон үед) болон **workerLoop** (өөр batch дууссаны дараа dep_count 0 болсон batch-ийн ажлуудыг нэмэхэд) аль аль дээр ашиглагдана.

### 4.4 workerLoop() — Ажил авах, гүйцэтгэх, batch дууссан эсэхийг шийдэх (мөр 198–234)

1. **cv_worker_.wait(lock)** — ready_queue_ хоосон бол унтана.  
2. **ready_queue_**-аас **WorkItem** авч, lock суллаад **runTask(task_id, num_total_tasks)** дуудана.  
3. Дахин lock барьж **batches_[batch_id]** олно. **completed_count++**.  
4. **completed_count == num_total_tasks** бол энэ batch **дууссан**:
   - **reverse_deps_[batch_id]** дахь batch бүрийн **dep_count--**.
   - **dep_count == 0** болсон batch бүрийн ажлуудыг **enqueueBatch(...)**-аар дараалалд оруулж, **cv_worker_.notify_all()**.
   - **batches_in_flight_--** болгоод **cv_master_.notify_all()** — sync() хүлээж буй thread сэрнэ.

**Үр дүн:**  
Ажилууд зөв дарааллаар (хамаарлын дагуу) гүйцэтгэгдэж, batch дууссаны дараа хамааралтай batch-ууд автоматаар “бэлэн” болж дараалалд орно.

### 4.5 sync() (мөр 264–270)

- **mutex** барьж **batches_in_flight_ > 0** бол **cv_master_.wait(lock)** хийж хүлээнэ.  
- Сүүлчийн ажил дуусгасан worker **batches_in_flight_--** хийгээд **cv_master_.notify_all()** дуудахад sync() сэрж, дахин шалгаад 0 болоход гарна.

**Үр дүн:**  
runAsyncWithDeps-ээр дараалалд орсон **бүх** batch дуустал дуудалт блоклогдоно.

---

## 5. main.cpp — Юу ямар үр дүн өгч байгаа вэ

### 5.1 ComputeTask (мөр 10–27)

- **runTask(taskID, num_total_tasks):**  
  `workload_intensity` удаа `sin/cos` тооцоолж, үр дүнг **results[taskID]**-д хадгална.  
- Энэ нь бүх 4 системд ижил ачаалал өгч, **зөвхөн системийн ялгаанаас** шалтгаалсан хугацааны ялгаа гарна.

### 5.2 runBenchmark (мөр 31–39)

- **system->run(task, num_tasks)** дуудаж, эхлэх/дуусах цагийг хэмжинэ.  
- Консолд жишээ нь: `Testing [Serial System]... Done. Time: 0.0159s`.

### 5.3 Part I — Дөрвөн системийн benchmark (мөр 59–76)

- **Serial:** TaskSystemSerial — дарааллаар, хамгийн удаан.  
- **Parallel Spawn:** TaskSystemParallelSpawn — thread spawn/join, дунд.  
- **Parallel Spinning Pool:** TaskSystemParallelThreadPoolSpinning — pool + spin.  
- **Parallel Sleeping Pool:** TaskSystemParallelThreadPoolSleeping — pool + wait/notify.

Код бүр **runBenchmark(system, &task, num_tasks, "...")** дуудагдаж, тус бүрийн **хугацаа** хэвлэгдэнэ. Ижил **ComputeTask** ашиглагдана.

### 5.4 Part II — Хамаарлын туршилт (мөр 78–94)

```cpp
TaskID idA = asyncSystem.runAsyncWithDeps(&taskA, 128, {});           // A: 128 ажил, хамааралгүй
TaskID idB = asyncSystem.runAsyncWithDeps(&taskB, 2, {idA});          // B: A дууссаны дараа
TaskID idC = asyncSystem.runAsyncWithDeps(&taskC, 6, {idA});          // C: A дууссаны дараа
TaskID idD = asyncSystem.runAsyncWithDeps(&taskD, 32, {idB, idC});    // D: B, C дууссаны дараа
asyncSystem.sync();  // Дөрвөн batch дуустал хүлээх
```

**Үр дүн:**  
- A шууд дараалалд орно, worker-ууд 128 ажил гүйцэтгэнэ.  
- A дуусмагц B, C-ийн dep_count 0 болж, тэдний ажилууд дараалалд орно.  
- B, C дуусмагц D-ийн ажилууд дараалалд орно.  
- sync() бүгдийг дуустал хүлээсний дараа “Done.” хэвлэгдэнэ. Энэ нь **код яг энэ дарааллаар ажиллаж, хамаарал зөв хангагддаг** гэдгийг харуулна.

---

## 6. Файл болон код–үр дүнгийн холбоо (товч хүснэгт)

| Файл/функц | Юу хийнэ | Үр дүн |
|------------|----------|--------|
| `TaskSystemSerial::run` | for давталтаар runTask(i) | Цуваа гүйцэтгэлт, хамгийн удаан хугацаа |
| `TaskSystemParallelSpawn::run` | thread үүсгэж, chunk хувааж, join | Параллел гүйцэтгэлт, дунд хугацаа |
| `TaskSystemParallelThreadPoolSpinning::run` + workerLoop | pool-оос index авч runTask, main spin | Параллел, thread дахин үүсгэхгүй, spin-ийн зардал |
| `TaskSystemParallelThreadPoolSleeping::run` | runAsyncWithDeps(..., {}) + sync() | Нэг batch дараалалд орж, sync хүртэл хүлээнэ |
| `TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps` | batch үүсгэж, deps-аас хамаарлыг тооцоолж, бэлэн болсон ажлыг queue-д оруулна | TaskID буцаана, ажилууд дараалалд орно (эсвэл хамаарал дууссаны дараа) |
| `TaskSystemParallelThreadPoolSleeping::workerLoop` | queue-аас WorkItem авч runTask, batch дууссан эсэхийг шалгаж reverse_deps, batches_in_flight шинэчилнэ | Ажилууд гүйцэтгэгдэж, хамааралтай batch-ууд нэг нэгээр “бэлэн” болно |
| `TaskSystemParallelThreadPoolSleeping::sync` | batches_in_flight_ == 0 болтол cv_master_.wait | Одоогоос өмнө орсон бүх ажил дуустал блоклогдоно |
| `main` Part I | 4 систем дээр runBenchmark | Консолд дөрвөн мөрийн “Testing [...] Done. Time: X.XXXXs” |
| `main` Part II | A→B,C→D runAsyncWithDeps + sync | “Launch A(128) -> B(2), C(6) -> D(32). Waiting for sync()... Done.” |

---

## 7. Дүгнэлт

- **Serial:** Нэг thread, бүх ажил дарааллаар — хамгийн удаан хугацааны шалтгаан.  
- **Spawn:** Олон thread ашиглана гэхдээ run() бүрт thread үүсгэж/устгадаг тул overhead-ээс болж Spinning/Sleeping-аас удаан.  
- **Spinning:** Thread pool + mutex-ээр ажил хуваарилна, гэхдээ ажилгүй үед CPU spin хийдэг тул Sleeping-аас ихэвчлэн бага зэрэг удаан эсвэл ижил хугацаа.  
- **Sleeping:** Thread pool + condition_variable, ажилгүй үед wait хийдэг тул CPU хэмнээд, ихэвчлэн хамгийн бага хугацаа гарна.  
- **Part II:** runAsyncWithDeps болон sync-ээр хамаарлын граф (A→B,C→D) зөв дарааллаар гүйцэтгэгдэж, sync() бүх batch дуустал хүлээнэ — энэ нь консол дээрх “Done.” гэсэн үр дүнг өгдөг кодын шууд үр дагавар юм.
