#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

// Task data structure for the O(1) cooperative scheduler
typedef struct {
    void (*pTask) (void); // Pointer to the task function
    uint32_t Delay;       // Remaining ticks (relative to the previous task)
    uint32_t Period;      // Execution period in ticks (0 = one-shot task)
    uint8_t RunMe;        // Flag indicating the task is ready to run
    uint32_t TaskID;      // Unique identifier of the task
} sTask;

// Scheduler public API
void SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc) (void), uint32_t DELAY, uint32_t PERIOD);
uint8_t SCH_Delete_Task(uint32_t taskID);
void SCH_Update(void);
void SCH_Dispatch_Tasks(void);

#endif /* SCHEDULER_H */
