#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucos_ii.h>                  // uC/OS-II 커널 헤더 파일
#include "kernel_func.c"             // 사용자 정의 커널 함수 (커널 메시지 출력 등)
#include "RadarScanTask.h"           // 레이더 스캔 작업 헤더
#include "ThreatClassifierTask.h"    // 위협 분류 작업 헤더
#include "FireControlTask.h"         // 사격 통제 작업 헤더
#include "LaunchPadManagerTask.h"    // 발사대 관리 작업 헤더
#include "LogTask.h"                 // 로그 기록 작업 헤더

// 정의: 성공을 나타내는 에러 코드
#define OS_ERR_NONE 0

// 메시지 및 태스크 관련 상수
#define MAX_MSG_LENGTH 256           // 메시지 최대 길이
#define TASK_STACK_SIZE 1024         // 각 태스크 스택 크기
#define QUEUE_SIZE 1000              // 메시지 큐 크기

// 각 태스크 우선순위 정의
#define RADAR_TASK_PRIORITY 1
#define THREAT_TASK_PRIORITY 2
#define FIRE_CONTROL_TASK_PRIORITY 3
#define LAUNCH_PAD_TASK_PRIORITY 4
#define LOG_TASK_PRIORITY 5

// 발사대 접근을 위한 세마포어
OS_EVENT* launch_pad_semaphore;

// 레이더에서 식별한 객체 ID (초기값 0)
INT8U radar_object_id = 0;

// 각 태스크의 스택 (정적 할당)
static OS_STK radar_stack[TASK_STACK_SIZE];
static OS_STK threat_stack[TASK_STACK_SIZE];
static OS_STK fire_control_stack[TASK_STACK_SIZE];
static OS_STK launch_pad_stack[TASK_STACK_SIZE];
static OS_STK log_stack[TASK_STACK_SIZE];
static OS_STK custom_msg_stack[TASK_STACK_SIZE];  // 커널 메시지 출력용 태스크 스택

// 메시지 구조체 정의
typedef struct {
    char message[MAX_MSG_LENGTH];  // 메시지 내용
    int priority;                  // 우선순위
} Message;

// 메시지 큐 핸들 선언
OS_EVENT* radar_queue;
OS_EVENT* fire_control_queue;
OS_EVENT* launch_pad_queue;
OS_EVENT* log_queue;

// 커널 메시지 출력 태스크 생성 함수
void CreateKernelPrintMessageTask(void) {
    static OS_STK kernel_print_stack[TASK_STACK_SIZE];
    OSTaskCreate(KernelPrintMessage, NULL, &kernel_print_stack[TASK_STACK_SIZE - 1], 1);
}

// 메인 함수
int main() {
    // uC/OS-II 커널 초기화
    OSInit();

    // 각 메시지 큐를 위한 동적 메모리 공간 할당
    void** queue_storage = (void**)malloc(sizeof(void*) * QUEUE_SIZE);
    void** threat_storage = (void**)malloc(sizeof(void*) * QUEUE_SIZE);
    void** fire_control_storage = (void**)malloc(sizeof(void*) * QUEUE_SIZE);
    void** launch_pad_storage = (void**)malloc(sizeof(void*) * QUEUE_SIZE);
    void** log_storage = (void**)malloc(sizeof(void*) * QUEUE_SIZE);

    OS_Q_DATA queue_data;  // 큐 상태 확인용 구조체
    INT8U err;             // 에러 상태 저장 변수

    // 레이더 메시지 큐 생성
    radar_queue = OSQCreate(queue_storage, QUEUE_SIZE);
    if (radar_queue == NULL) {
        printf("Radar 큐 생성 실패\n");
    }

    // 사격 통제 메시지 큐 생성
    fire_control_queue = OSQCreate(fire_control_storage, QUEUE_SIZE);
    if (fire_control_queue == NULL) {
        printf("Fire 큐 생성 실패\n");
    }
    else {
        // 성공 시 디버깅용 정보 출력
        printf("Fire 큐 생성 성공: %p\n", fire_control_queue);
        printf("OSQStart 포인터: %p\n", ((OS_Q*)(fire_control_queue->OSEventPtr))->OSQStart);
        printf("OSQSize: %d\n", ((OS_Q*)(fire_control_queue->OSEventPtr))->OSQSize);
    }

    // 발사대 메시지 큐 생성
    launch_pad_queue = OSQCreate(launch_pad_storage, QUEUE_SIZE);
    if (launch_pad_queue == NULL) {
        printf("launch 큐 생성 실패\n");
    }

    // 로그 메시지 큐 생성
    log_queue = OSQCreate(log_storage, QUEUE_SIZE);
    if (log_queue == NULL) {
        printf("Log 큐 생성 실패\n");
    }

    // 발사대 접근 제어용 세마포어 생성 (1 = 뮤텍스 역할)
    launch_pad_semaphore = OSSemCreate(1);

    // 각 기능을 수행하는 태스크 생성
    OSTaskCreate(RadarScanTask, NULL, &radar_stack[TASK_STACK_SIZE - 1], RADAR_TASK_PRIORITY);           // 레이더 스캔
    OSTaskCreate(ThreatClassifierTask, NULL, &threat_stack[TASK_STACK_SIZE - 1], THREAT_TASK_PRIORITY); // 위협 분류
    OSTaskCreate(FireControlTask, NULL, &fire_control_stack[TASK_STACK_SIZE - 1], FIRE_CONTROL_TASK_PRIORITY); // 사격 통제
    OSTaskCreate(LaunchPadManagerTask, NULL, &launch_pad_stack[TASK_STACK_SIZE - 1], LAUNCH_PAD_TASK_PRIORITY); // 발사대 관리
    OSTaskCreate(LogTask, NULL, &log_stack[TASK_STACK_SIZE - 1], LOG_TASK_PRIORITY); // 로그 처리

    // 태스크 스케줄러 시작
    OSStart();

    return 0;
}
