This C program is an **interactive real-time scheduling simulator** designed to demonstrate how two fundamental scheduling algorithms—**Deadline Monotonic Scheduling (DMS)** and **Earliest Deadline First (EDF)**—work in an **Operating System’s real-time environment**.

It allows users to input a set of *periodic tasks* with specific attributes, then runs a time-based simulation showing which task is executed at each moment, which deadlines are missed, and the overall performance of the scheduler.

---

### 🔹 Purpose

The program helps visualise how real-time scheduling works for tasks with strict timing constraints. It shows how tasks are released periodically, how deadlines are assigned and checked, and how different scheduling algorithms prioritize these tasks.

By running the code, students can observe how **Deadline Monotonic (fixed-priority)** and **EDF (dynamic-priority)** schedulers behave differently when managing tasks under various timing conditions.

---

### 🔹 Concepts Demonstrated

1. **Real-Time Tasks:**
   Each task represents a repetitive process that must execute within its period and meet its deadline. For example, a task could be a sensor reading that must occur every 10 milliseconds.

2. **Deadline-Monotonic Scheduling (DMS):**

   * A **fixed-priority** algorithm.
   * Tasks with **shorter relative deadlines** are given higher priority.
   * Once priorities are assigned, they remain constant throughout execution.

3. **Earliest Deadline First (EDF):**

   * A **dynamic-priority** algorithm.
   * At any given moment, the task whose next deadline is soonest gets the highest priority.
   * This allows priorities to change dynamically as deadlines approach.

---

### 🔹 How It Works (Step-by-Step)

1. **User Input Phase:**

   * The user specifies:

     * The number of tasks.
     * For each task: **period**, **execution time**, and **relative deadline**.
     * The type of scheduler to simulate (1 = DMS, 2 = EDF).
     * The total simulation time (how long to run the simulation).

2. **Job Generation:**

   * Each task periodically releases *jobs* (instances of the task).
   * A job’s attributes include:

     * Release time (when it becomes ready)
     * Execution time (how long it needs CPU)
     * Absolute deadline (release time + relative deadline)

3. **Scheduling Logic:**

   * For each time unit, the scheduler decides which job should run:

     * In **EDF**, it picks the job with the *earliest absolute deadline*.
     * In **DMS**, it picks the job whose *task has the smallest relative deadline* (fixed priority).

4. **Execution Simulation:**

   * Time advances step-by-step.
   * Each selected job runs for one time unit, decreasing its remaining execution time.
   * If a job’s deadline passes before it finishes, it is marked as a **missed deadline**.
   * If it completes within its deadline, it is recorded as **completed**.

5. **Output Generation:**

   * **Timeline:** Displays which job ran at each time step (or “Idle” if none).
   * **Job Table:** Lists details of every job released, including release time, deadline, completion time, and whether it missed its deadline.
   * **Summary:** Provides total jobs released, total missed deadlines, and task-wise statistics.

---

### 🔹 Example Output (Simplified)

```
==== Real-Time Scheduling Demo: Deadline-Monotonic vs EDF ====
Enter number of tasks: 2
Task 1: 4 1 4
Task 2: 6 2 6
Choose scheduler: 2
Enter simulation time: 20

Timeline (time: Job)
  0: T1(jid=1)
  1: T2(jid=2)
  2: T2(jid=2)
  3: Idle
  ...

--- Summary ---
Scheduler: EDF (Earliest Deadline First)
Simulation length: 20
Total jobs released: 6
Total missed deadlines: 0
Task 1: released=5  completed=5  missed=0
Task 2: released=3  completed=3  missed=0
```

This shows how EDF dynamically schedules jobs to meet all deadlines.

---

### 🔹 Summary

The code simulates a **real-time preemptive scheduling system**, allowing users to:

* Input task parameters.
* Choose between **Deadline Monotonic** or **Earliest Deadline First** scheduling.
* View a detailed, step-by-step simulation of how tasks are executed over time.
