#ifndef LOG_TASK_H
#define LOG_TASK_H

#include "includes.h"


#define LOG_BUFFER_SIZE     128

typedef struct {
    char message[LOG_BUFFER_SIZE];
} LogMessage;

extern OS_EVENT* log_queue;

void LogTask(void* pdata);

#endif  // LOG_TASK_H
