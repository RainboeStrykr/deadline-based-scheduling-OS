/* rt_sched_demo_fixed.c
   Interactive demo for:
   1) Deadline-Monotonic Scheduling (fixed priority by relative deadline)
   2) Earliest Deadline First (EDF) Scheduling (dynamic)
   Fixed for C89/C99 compatibility and loop-variable redefinition issues.
   Compile: gcc -O2 -std=c99 -o rt_sched_demo_fixed rt_sched_demo_fixed.c
   Run: ./rt_sched_demo_fixed
*/

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define MAX_TASKS 20
#define MAX_JOBS 10000

typedef struct {
    int id;             /* task id starting 1 */
    int period;         /* period (time units) */
    int exec;           /* WCET / execution time (time units) */
    int rel_deadline;   /* relative deadline (<= period) */
} Task;

typedef struct {
    int job_id;         /* unique job id */
    int task_id;        /* parent task id */
    int release;        /* release time (absolute) */
    int rem;            /* remaining execution time */
    int abs_deadline;   /* absolute deadline (release + rel_deadline) */
    int exec_time;      /* original execution time */
    int finished;       /* 0 or 1 */
    int completion_time;
} Job;

int gcd_int(int a, int b) {
    if (b == 0) return a;
    return gcd_int(b, a % b);
}

long long lcm_int(long long a, long long b) {
    if (a == 0 || b == 0) return 0;
    return a / gcd_int((int)a, (int)b) * b;
}

/* add job to job pool */
int add_job(Job jobs[], int *job_count, int job_id, int task_id, int release, int exec_time, int abs_deadline) {
    if (*job_count >= MAX_JOBS) return -1;
    Job *j = &jobs[*job_count];
    j->job_id = job_id;
    j->task_id = task_id;
    j->release = release;
    j->rem = exec_time;
    j->exec_time = exec_time;
    j->abs_deadline = abs_deadline;
    j->finished = 0;
    j->completion_time = -1;
    (*job_count)++;
    return 0;
}

/* select job index in jobs array to run at time t.
   scheduler = 1 -> Deadline-Monotonic (fixed priority by relative deadline)
   scheduler = 2 -> EDF (earliest absolute deadline)
   returns index in jobs[] or -1 for idle
*/
int select_job(Job jobs[], int job_count, Task tasks[], int task_count, int t, int scheduler) {
    int best_idx = -1;
    int i;
    for (i = 0; i < job_count; ++i) {
        Job *j = &jobs[i];
        if (j->finished) continue;
        if (j->release > t) continue; /* not released yet */
        if (j->rem <= 0) continue;
        if (scheduler == 2) { /* EDF: choose smallest abs_deadline */
            if (best_idx == -1) {
                best_idx = i;
            } else if (j->abs_deadline < jobs[best_idx].abs_deadline ||
                       (j->abs_deadline == jobs[best_idx].abs_deadline && j->task_id < jobs[best_idx].task_id)) {
                best_idx = i;
            }
        } else { /* Deadline-Monotonic: fixed priority by relative deadline (smaller rel_deadline -> higher priority) */
            if (best_idx == -1) {
                best_idx = i;
            } else {
                int rel_dead_i = tasks[j->task_id - 1].rel_deadline;
                int rel_dead_b = tasks[jobs[best_idx].task_id - 1].rel_deadline;
                if (rel_dead_i < rel_dead_b ||
                    (rel_dead_i == rel_dead_b && j->task_id < jobs[best_idx].task_id)) {
                    best_idx = i;
                }
            }
        }
    }
    return best_idx;
}

int main() {
    printf("\n==== Real-Time Scheduling Demo: Deadline-Monotonic vs EDF ====\n\n");

    int n;
    printf("Enter number of tasks (max %d): ", MAX_TASKS);
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX_TASKS) {
        printf("Invalid number.\n");
        return 1;
    }

    Task tasks[MAX_TASKS];
    printf("For each task enter: period execution_time relative_deadline\n");
    printf("(relative_deadline should be <= period). Examples: 10 2 10\n\n");

    {
        int i;
        int min_period = INT_MAX;
        for (i = 0; i < n; ++i) {
            tasks[i].id = i + 1;
            printf("Task %d: ", i + 1);
            if (scanf("%d %d %d", &tasks[i].period, &tasks[i].exec, &tasks[i].rel_deadline) != 3) {
                printf("Input error.\n");
                return 1;
            }
            if (tasks[i].period <= 0 || tasks[i].exec <= 0 || tasks[i].rel_deadline <= 0 || tasks[i].rel_deadline > tasks[i].period) {
                printf("Invalid parameters for Task %d. Ensure positive and rel_deadline <= period.\n", i + 1);
                return 1;
            }
            if (tasks[i].exec > tasks[i].period) {
                printf("Warning: exec > period for Task %d — will always miss deadlines unless exec reduced.\n", i + 1);
            }
            if (tasks[i].period < min_period) min_period = tasks[i].period;
        }
    }

    int scheduler = 0;
    printf("\nChoose scheduler:\n 1) Deadline-Monotonic (fixed priority by relative deadline)\n 2) EDF (Earliest Deadline First)\nChoice: ");
    if (scanf("%d", &scheduler) != 1 || (scheduler != 1 && scheduler != 2)) {
        printf("Invalid choice.\n");
        return 1;
    }

    int sim_time;
    printf("Enter simulation time length (suggest at least LCM of periods or multiple of it; e.g., 100): ");
    if (scanf("%d", &sim_time) != 1 || sim_time <= 0) {
        printf("Invalid simulation time.\n");
        return 1;
    }

    printf("\nSimulating... (time 0 to %d)\n\n", sim_time - 1);

    /* Prepare job pool */
    Job jobs[MAX_JOBS];
    int job_count = 0;
    int next_job_global_id = 1;

    /* Stats */
    int timeline_capacity = sim_time;
    int *timeline = (int *) malloc(sizeof(int) * timeline_capacity); /* -1 idle or job index (job array index) */
    if (timeline == NULL) {
        printf("Memory allocation failed.\n");
        return 1;
    }
    {
        int i;
        for (i = 0; i < timeline_capacity; i++) timeline[i] = -1;
    }

    int missed_deadlines = 0;
    int misses_per_task[MAX_TASKS];
    int completions_per_task[MAX_TASKS];
    int total_jobs_released = 0;
    {
        int i;
        for (i = 0; i < n; i++) {
            misses_per_task[i] = 0;
            completions_per_task[i] = 0;
        }
    }

    /* Main simulation loop */
    {
        int t;
        for (t = 0; t < sim_time; ++t) {
            int i;
            /* release new jobs at time t for each task if t % period == 0 */
            for (i = 0; i < n; ++i) {
                if (t % tasks[i].period == 0) {
                    int rel = tasks[i].rel_deadline;
                    int abs_dead = t + rel;
                    add_job(jobs, &job_count, next_job_global_id++, tasks[i].id, t, tasks[i].exec, abs_dead);
                    total_jobs_released++;
                }
            }

            /* check any job that already missed deadline before selecting (deadline <= t and rem>0 and not counted) */
            {
                int j;
                for (j = 0; j < job_count; ++j) {
                    if (!jobs[j].finished && jobs[j].rem > 0 && jobs[j].abs_deadline <= t) {
                        /* This job missed its deadline (deadline already passed) */
                        missed_deadlines++;
                        misses_per_task[jobs[j].task_id - 1]++;
                        /* Mark finished to avoid double counting; keep rem as is but mark finished to remove from scheduling */
                        jobs[j].finished = 1;
                        jobs[j].completion_time = -2; /* missed */
                    }
                }
            }

            /* select job to run at time t */
            {
                int sel = select_job(jobs, job_count, tasks, n, t, scheduler);

                if (sel == -1) {
                    timeline[t] = -1; /* idle */
                } else {
                    timeline[t] = sel; /* store job array index */
                    /* execute 1 time unit */
                    jobs[sel].rem -= 1;
                    if (jobs[sel].rem <= 0) {
                        jobs[sel].finished = 1;
                        jobs[sel].completion_time = t + 1; /* finished at end of this time unit */
                        completions_per_task[jobs[sel].task_id - 1]++;
                    }
                }
            }

            /* after incrementing time to t+1, check deadlines that equal t+1 */
            {
                int j;
                for (j = 0; j < job_count; ++j) {
                    if (!jobs[j].finished && jobs[j].rem > 0 && jobs[j].abs_deadline == t + 1) {
                        /* missed exactly when time advanced to t+1 */
                        missed_deadlines++;
                        misses_per_task[jobs[j].task_id - 1]++;
                        jobs[j].finished = 1;
                        jobs[j].completion_time = -2; /* mark as missed */
                    }
                }
            }
        }
    }

    /* Print timeline (compact) */
    printf("Timeline (time: Job) -- job shows Task#(job-id) or Idle\n");
    {
        int t;
        for (t = 0; t < sim_time; ++t) {
            if (timeline[t] == -1) {
                printf("%3d: Idle\n", t);
            } else {
                Job *j = &jobs[timeline[t]];
                printf("%3d: T%d(jid=%d)\n", t, j->task_id, j->job_id);
            }
        }
    }
    printf("\n");

    /* Detailed job table */
    printf("Jobs released: %d\n", total_jobs_released);
    printf("Job table (job-id, Task, release, exec, abs_deadline, finished?, completion_time)\n");
    {
        int j;
        for (j = 0; j < job_count; ++j) {
            printf("jid=%3d  T%d   rel=%3d  exec=%3d  abs_dl=%3d  finished=%d  completion=%d\n",
                   jobs[j].job_id, jobs[j].task_id, jobs[j].release, jobs[j].exec_time, jobs[j].abs_deadline,
                   jobs[j].finished, jobs[j].completion_time);
        }
    }

    /* Summary */
    printf("\n--- Summary ---\n");
    printf("Scheduler: %s\n", (scheduler == 1) ? "Deadline-Monotonic (fixed priority by relative deadline)" : "EDF (Earliest Deadline First)");
    printf("Simulation length: %d time units\n", sim_time);
    printf("Total jobs released: %d\n", total_jobs_released);
    printf("Total missed deadlines: %d\n", missed_deadlines);
    {
        int i;
        for (i = 0; i < n; ++i) {
            printf("Task %d: released=%d  completed=%d  missed=%d\n",
                   tasks[i].id,
                   /* compute released count for task i */
                   (sim_time + tasks[i].period - 1) / tasks[i].period,
                   completions_per_task[i],
                   misses_per_task[i]);
        }
    }

    printf("\nNotes:\n - A job that has remaining time > 0 at its absolute deadline is counted as a missed deadline and removed from scheduling.\n - This simulation uses integer time units and 1-unit preemptive steps.\n\n");

    free(timeline);
    return 0;
}

