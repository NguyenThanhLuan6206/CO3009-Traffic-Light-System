void SCH_Update(void) {
    if (SCH_count == 0) return;

    if (SCH_tasks_G[0].Delay > 0) {
        SCH_tasks_G[0].Delay--;
    }
    if (SCH_tasks_G[0].Delay == 0) {
        SCH_tasks_G[0].RunMe = 1;
    }
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD) {
    if (SCH_count >= SCH_MAX_TASKS) return 0;

    uint32_t newDelay = DELAY;
    uint8_t index = 0;

    for (index = 0; index < SCH_count; index++) {
        if (newDelay >= SCH_tasks_G[index].Delay) {
            newDelay -= SCH_tasks_G[index].Delay;
        } else {
            break;
        }
    }

    for (int i = SCH_count; i > index; i--) {
        SCH_tasks_G[i] = SCH_tasks_G[i - 1];
    }

    if (index < SCH_count) {
        SCH_tasks_G[index + 1].Delay -= newDelay;
    }

    SCH_tasks_G[index].pTask  = pFunc;
    SCH_tasks_G[index].Delay  = newDelay;
    SCH_tasks_G[index].Period = PERIOD;
    SCH_tasks_G[index].RunMe  = (newDelay == 0) ? 1 : 0;

    current_task_id++;
    SCH_tasks_G[index].TaskID = current_task_id;
    SCH_count++;
    return SCH_tasks_G[index].TaskID;
}

void SCH_Dispatch_Tasks(void) {
    while (SCH_count > 0 && SCH_tasks_G[0].RunMe > 0) {
        void (*pFunction)(void) = SCH_tasks_G[0].pTask;
        uint32_t period = SCH_tasks_G[0].Period;
        uint32_t id     = SCH_tasks_G[0].TaskID;

        if (pFunction != 0) {
            (*pFunction)();
        }

        SCH_Delete_Task(id);

        if (period > 0) {
            SCH_Add_Task(pFunction, period, period);
        }
    }
}