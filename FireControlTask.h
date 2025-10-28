#ifndef FIRE_CONTROL_TASK_H
#define FIRE_CONTROL_TASK_H

#include "includes.h"
#include "ThreatClassifierTask.h"



extern OS_EVENT* fire_control_queue;
extern OS_EVENT* launch_pad_semaphore;
extern OS_EVENT* log_queue;

void FireControlTask(void* pdata);

#endif  // FIRE_CONTROL_TASK_H
