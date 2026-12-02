typedef struct {
    void   (*pTask)(void);
    uint32_t Delay;
    uint32_t Period;
    uint8_t  RunMe;
    uint32_t TaskID;
} sTask;

#define SCH_MAX_TASKS 40

sTask SCH_tasks_G[SCH_MAX_TASKS];
uint8_t SCH_count = 0;
static uint32_t current_task_id = 0;    