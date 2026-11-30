#include "scheduler.h"

// Maximum number of tasks supported by the scheduler
#define SCH_MAX_TASKS 40

// Task queue array (sorted by relative delay) and active task counter
sTask SCH_tasks_G[SCH_MAX_TASKS];
uint8_t SCH_count = 0;
static uint32_t current_task_id = 0; // Auto-incrementing unique task ID generator

/* --------------------------------------------------------
 * 1. Initialize the scheduler
 * -------------------------------------------------------- */
void SCH_Init(void) {
    SCH_count = 0;
    current_task_id = 0;

    // Clear all entries in the task array
    for (int i = 0; i < SCH_MAX_TASKS; i++) {
        SCH_tasks_G[i].pTask = 0;
        SCH_tasks_G[i].Delay = 0;
        SCH_tasks_G[i].Period = 0;
        SCH_tasks_G[i].RunMe = 0;
        SCH_tasks_G[i].TaskID = 0;
    }
}

/* --------------------------------------------------------
 * 2. Periodic tick update (called inside the 10ms Timer ISR)
 *    O(1) time complexity: only updates the head task
 * -------------------------------------------------------- */
void SCH_Update(void) {
    // Exit immediately if no tasks are registered
    if (SCH_count == 0) return;

    // Only decrement the delay of the first task (index 0) to guarantee O(1) complexity
    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }

    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

/* --------------------------------------------------------
 * 3. Add a task to the sorted relative-delay queue
 * -------------------------------------------------------- */
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    // 1. Check for task array overflow
    if (SCH_count >= SCH_MAX_TASKS) {
        return 0; // Return 0 if the queue is full
    }

    uint32_t newDelay = DELAY;
    uint8_t index = 0;

    // 2. Find insertion position and compute relative delay
    for (index = 0; index < SCH_count; index++) {
        if (newDelay >= SCH_tasks_G[index].Delay) {
            newDelay -= SCH_tasks_G[index].Delay;
        } else {
            break;
        }
    }

    // 3. Shift subsequent tasks right by 1 slot to make room
    for (int i = SCH_count; i > index; i--) {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1];
    }

    // 4. Adjust the relative delay of the task immediately following the inserted task
    if (index < SCH_count) {
        SCH_tasks_G[index + 1].Delay -= newDelay;
    }

    // 5. Insert the new task at 'index'
    SCH_tasks_G[index].pTask = pFunc;
    SCH_tasks_G[index].Delay = newDelay;
    SCH_tasks_G[index].Period = PERIOD;
    SCH_tasks_G[index].RunMe = (newDelay == 0) ? 1 : 0;

    current_task_id++;
    SCH_tasks_G[index].TaskID = current_task_id;

    SCH_count++;
    return SCH_tasks_G[index].TaskID;
}

/* --------------------------------------------------------
 * 4. Delete a task from the queue by its TaskID
 * -------------------------------------------------------- */
uint8_t SCH_Delete_Task(uint32_t taskID) {
    uint8_t index;
    uint8_t found = 0;

    // Locate the task by its TaskID
    for (index = 0; index < SCH_count; index++) {
        if (SCH_tasks_G[index].TaskID == taskID) {
            found = 1;
            break;
        }
    }

    if (found == 0) return 0; // Return 0 if the task was not found

    // If the removed task is not the last element, add its remaining relative delay
    // to the next task so the overall timeline remains intact
    if (index + 1 < SCH_count) {
        SCH_tasks_G[index + 1].Delay += SCH_tasks_G[index].Delay;
    }

    // Shift remaining tasks left by 1 slot
    for (int i = index; i < SCH_count - 1; i++) {
        SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    }

    // Clear the vacated last slot
    SCH_tasks_G[SCH_count - 1].pTask = 0;
    SCH_tasks_G[SCH_count - 1].Delay = 0;
    SCH_tasks_G[SCH_count - 1].Period = 0;
    SCH_tasks_G[SCH_count - 1].RunMe = 0;
    SCH_tasks_G[SCH_count - 1].TaskID = 0;

    SCH_count--;

    // If the new head task also has Delay == 0, mark it ready to run
    if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }

    return 1; // Successfully deleted
}

/* --------------------------------------------------------
 * 5. Dispatch ready tasks (called continuously in while(1))
 * -------------------------------------------------------- */
void SCH_Dispatch_Tasks(void) {
    // Execute all tasks at the head of the queue whose timer has expired (RunMe > 0)
    while (SCH_count > 0 && SCH_tasks_G[0].RunMe > 0) {
        void (*pFunction)(void) = SCH_tasks_G[0].pTask;
        uint32_t period = SCH_tasks_G[0].Period;
        uint32_t id = SCH_tasks_G[0].TaskID;

        // 1. Execute the task callback
        if (pFunction != 0) {
            (*pFunction)();
        }

        // 2. Remove the executed task from the head of the queue
        SCH_Delete_Task(id);

        // 3. Re-schedule periodic tasks (Period > 0); one-shot tasks (Period == 0) are not re-added
        if (period > 0) {
            SCH_Add_Task(pFunction, period, period);
        }
    }
}
