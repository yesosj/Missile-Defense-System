#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "includes.h"  // μC/OS-II 관련 정의 포함

#define LOG_BUFFER_SIZE 128
#define OS_ERR_NONE 0

// 외부 선언 (다른 태스크에서 사용되는 큐와 공유됨)
extern OS_EVENT* log_queue;

// 로그 메시지 구조체
typedef struct {
    char message[LOG_BUFFER_SIZE];
} LogMessage;

// 로그 태스크 정의
void LogTask(void* pdata) {
    (void)pdata;
    INT8U err;
    LogMessage* log;

    FILE* logfile = fopen("log_output.txt", "a");  // 로그 파일 열기 (추가 모드)
    if (logfile == NULL) {
        printf("[LogTask] 로그 파일 열기 실패\n");
        return;
    }

    printf("[LogTask] 로그 태스크 시작됨\n");

    while (1) {
        // 로그 큐에서 메시지 대기
        log = (LogMessage*)OSQPend(log_queue, 0, &err);
        if (err != OS_ERR_NONE || log == NULL) {
            printf("[LogTask] 로그 수신 실패 (err=%d)\n", err);
            continue;
        }

        // 현재 시간 가져오기 (시스템 시간 가정)
        // ※ 실제 RTOS에서는 RTC 또는 Tick 기반 시간으로 대체 가능
        time_t now = time(NULL);
        struct tm* tm_info = localtime(&now);
        char time_str[32];
        strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);

        // 로그 출력 (콘솔 및 파일)
        printf("[LogTask] [%s] %s\n", time_str, log->message);
        fprintf(logfile, "[%s] %s\n", time_str, log->message);
        fflush(logfile);

        // 메모리 해제
        free(log);
    }

    fclose(logfile);  // 이 코드는 사실상 도달하지 않음
}
