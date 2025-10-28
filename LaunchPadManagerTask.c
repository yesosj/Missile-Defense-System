#include <stdio.h>
#include <stdlib.h>
#include "includes.h"  // μC/OS-II 관련 헤더 파일 (OS 정의 포함)

#define LAUNCH_PAD_IDLE 0   // 발사대가 사용 가능함을 나타내는 상태
#define LAUNCH_PAD_BUSY 1   // 발사대가 사용 중임을 나타내는 상태
#define OS_ERR_NONE 0       // 오류 없음

// 외부에서 선언된 OS 큐 및 세마포어
extern OS_EVENT* launch_pad_queue;      // 발사 요청을 수신하는 큐
extern OS_EVENT* launch_pad_semaphore;  // 발사대 접근 제어용 세마포어
extern OS_EVENT* log_queue;             // 로그 메시지를 저장할 큐

INT8U launch_pad_state = LAUNCH_PAD_IDLE; // 현재 발사대 상태 (초기값: 사용 가능)

// 미사일 객체 구조체 정의
typedef struct {
    int id;
    float x, y, z;         // 위치 정보
    float speed;           // 속도
    float trajectory;      // 궤적
    int threat_level;      // 위협 수준
} MissileObject;

// 로그 메시지 구조체 정의
typedef struct {
    char message[128];     // 로그 메시지를 저장할 문자열
} LogMessage;

// 발사대 관리 태스크 함수 정의
void LaunchPadManagerTask(void* pdata) {
    (void)pdata;  // 사용하지 않는 인자 제거
    INT8U err;
    MissileObject* target;

    printf("LaunchPadManagerTask: 실행\n");

    while (1) {
        // 1. FireControlTask로부터 발사 요청 수신
        printf("LaunchPadManagerTask: 큐에서 메시지 대기 중...\n\n");
        target = (MissileObject*)OSQPend(launch_pad_queue, 0, &err);  // 큐에서 대기하며 수신

        printf("LaunchPadManagerTask: 큐에서 수신 완료\n\n");

        if (err != OS_ERR_NONE || target == NULL) {
            // 수신 실패 시
            printf("[LaunchPadManagerTask] 발사 요청 수신 실패 (err=%d)\n", err);
            if (target != NULL) free(target);  // 메모리 해제
            continue;
        }

        // 2. 발사대 상태 확인
        if (launch_pad_state == LAUNCH_PAD_BUSY) {
            // 발사대가 이미 사용 중이면 요청 무시
            printf("[LaunchPadManagerTask] 발사대 사용 중 - 요청 무시\n");
            free(target);  // 메모리 해제
            continue;
        }

        printf("세마포어 획득 시도 중..\n");

        // 3. 세마포어 획득 시도 (다른 태스크와의 동기화)
        OSSemPend(launch_pad_semaphore, 0, &err);
        if (err != OS_ERR_NONE) {
            printf("[LaunchPadManagerTask] 세마포어 획득 실패 (err=%d)\n", err);
            free(target);  // 메모리 해제
            continue;
        }

        printf("세마포어 획득 성공\n");

        // 4. 발사대 상태를 '사용 중'으로 설정
        launch_pad_state = LAUNCH_PAD_BUSY;

        // 5. 미사일 발사 준비 및 정보 출력
        printf("[LaunchPadManagerTask] 타겟(ID=%d) 요격 준비 중...\n", target->id);
        printf("[LaunchPadManagerTask] 위치: (%.1f, %.1f, %.1f) 속도: %.1f 궤도: %.1f\n",
            target->x, target->y, target->z, target->speed, target->trajectory);

        // 6. 미사일 발사 시뮬레이션
        printf("[LaunchPadManagerTask] 요격 미사일 발사!\n");

        // 발사 지연 시뮬레이션 (3초 동안 대기)
        OSTimeDlyHMSM(0, 0, 3, 0);  // 0시간 0분 3초 동안 대기

        // 7. 발사 완료 후 발사대 상태 복귀 및 세마포어 반환
        launch_pad_state = LAUNCH_PAD_IDLE;   // 발사대 사용 가능 상태로 변경
        OSSemPost(launch_pad_semaphore);      // 세마포어 반환

        // 8. 로그 메시지 생성 및 전송
        LogMessage* log = (LogMessage*)malloc(sizeof(LogMessage));
        if (log != NULL) {
            // 로그 메시지 생성
            sprintf(log->message, "[LaunchPadManagerTask] 타겟(ID=%d) 요격 완료", target->id);

            // 로그 큐에 전송
            err = OSQPost(log_queue, (void*)log);
            if (err != OS_ERR_NONE) {
                printf("[LaunchPadManagerTask] 로그 전송 실패 (err=%d)\n", err);
                free(log);  // 전송 실패 시 메모리 해제
            }
        }
        else {
            printf("[LaunchPadManagerTask] 로그 메모리 할당 실패\n");
        }

        // 9. 타겟 객체 메모리 해제
        free(target);
    }
}
