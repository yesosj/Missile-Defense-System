#ifndef LAUNCH_PAD_MANAGER_TASK_H
#define LAUNCH_PAD_MANAGER_TASK_H

#include "includes.h"
#include "ThreatClassifierTask.h"



extern OS_EVENT* launch_pad_queue;
extern OS_EVENT* launch_pad_semaphore;
extern OS_EVENT* log_queue;

void LaunchPadManagerTask(void* pdata);

#endif  // LAUNCH_PAD_MANAGER_TASK_H
