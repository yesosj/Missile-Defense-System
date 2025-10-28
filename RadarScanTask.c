#include <stdio.h>
#include "includes.h"  // μC/OS-II에서 제공하는 기본 헤더 포함
#include "RadarScanTask.h"
#include "app_cfg.h" 

#define SCAN_INTERVAL_TICKS 10  // 스캔 간격 (10틱 = 약 1초, 시스템 설정에 따라 달라질 수 있음)
#define TRUE 1
#define OS_ERR_NONE 0  // OS 작업 성공을 의미하는 매크로

// 미사일 객체 정보를 담는 구조체
typedef struct {
    int id;             // 비행체 ID
    float x, y, z;      // 3차원 위치 좌표
    float speed;        // 속도 (km/h)
    float trajectory;   // 궤적 (각도, 0~359도)
} MissileObject;

// 외부 전역 변수 선언 (다른 파일에서 정의되어 있어야 함)
extern OS_EVENT* radar_queue;     // 레이더 큐
extern INT8U radar_object_id;     // 미사일 객체 ID를 위한 전역 변수

// 레이더 스캔 태스크
void RadarScanTask(void* pdata) {
    (void)pdata;  // 사용하지 않는 매개변수 무시

    srand((unsigned int)time(NULL));  // 현재 시간 기준으로 난수 시드 초기화

    OS_Q_DATA queue_data;  // 큐 상태 정보를 담기 위한 구조체
    INT8U err;             // 에러 코드 변수
    MissileObject* detected;  // 감지된 미사일 데이터를 가리킬 포인터

    printf("RadarScanTask: 실행\n");

    // 큐가 제대로 생성되었는지 확인
    if (radar_queue == NULL) {
        printf("Radar 큐 생성 실패\n");
    }
    else {
        printf("Radar 큐 생성 성공\n");

        // 현재 큐 상태를 확인
        err = OSQQuery(radar_queue, &queue_data);
        if (err == OS_NO_ERR) {
            printf("큐의 최대 크기: %d\n", queue_data.OSQSize);
            printf("현재 큐에 저장된 메시지 수: %d\n", queue_data.OSNMsgs);
        }
        else {
            printf("OSQQuery 실패: 오류 코드 %d\n", err);
        }
    }

    // 무한 루프: 주기적으로 비행체를 스캔
    while (TRUE) {
        // 1초 대기 (다른 태스크에게 CPU 양보)
        //OSTimeDly(SCAN_INTERVAL_TICKS);

        // 1/3 확률로 미사일 감지
        if (rand() % 3 == 0) {

            // 감지된 미사일 구조체를 동적 메모리로 생성
            detected = (MissileObject*)malloc(sizeof(MissileObject));
            if (detected == NULL) {
                printf("메모리 할당 실패!\n");
                continue;
            }
            else {
                printf("메모리 할당 성공\n");
            }

            // 랜덤한 비행체 데이터 생성
            detected->id = (int)radar_object_id++;
            detected->x = (float)(rand() % 100);         // X좌표 (0~99)
            detected->y = (float)(rand() % 100);         // Y좌표 (0~99)
            detected->z = (float)(rand() % 50 + 10);     // 고도 Z좌표 (10~59)
            detected->speed = (float)(rand() % 900 + 100);  // 속도 (100~999)
            detected->trajectory = (float)(rand() % 360);   // 궤도 각도 (0~359도)

            // 탐지된 미사일 정보 출력
            printf("=== 탐지된 비행체 정보 ===\n");
            printf("ID: %d\n", detected->id);
            printf("위치: (x=%.2f, y=%.2f, z=%.2f)\n", detected->x, detected->y, detected->z);
            printf("속도: %.2f km/h\n", detected->speed);
            printf("궤도 각도: %.2f°\n", detected->trajectory);

            // 메시지 큐에 미사일 정보 전송 시도
            printf("RadarScanTask: 큐에 전송 시도 중...\n");
            err = OSQPost(radar_queue, (void*)detected);

            if (err != OS_ERR_NONE) {  // 전송 실패
                printf("RadarScanTask: 메시지 큐 전송 실패 (err=%d)\n", err);
                free(detected);  // 할당한 메모리 해제
            }
            else {  // 전송 성공
                printf("RadarScanTask: 비행체 감지(ID=%d) 후 큐 전송 완료\n\n", detected->id);
            }

            // 다음 스캔까지 대기 (다른 태스크에게 CPU 양보)
            OSTimeDly(SCAN_INTERVAL_TICKS);
        }
    }
}
