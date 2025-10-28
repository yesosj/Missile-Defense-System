#include <stdio.h>
#include <stdlib.h>
#include "includes.h"
#include "app_cfg.h" 
#include "os_q.h"
#include "ThreatClassifierTask.h"

// 외부에서 선언된 OS 큐 및 세마포어
extern OS_EVENT* fire_control_queue;
extern OS_EVENT* launch_pad_semaphore;
extern OS_EVENT* launch_pad_queue;
extern OS_EVENT* log_queue;

// 스캔 주기 설정 (10틱 마다)
#define SCAN_INTERVAL_TICKS 10
#define OS_ERR_NONE 0

void FireControlTask(void* pdata) {
    MissileObject* received;
    INT8U err;
    int target_count = 0;
    printf("FireControlTask : 실행\n");

    while (1) {
        printf("FireControlTask: 큐에서 메시지 대기 중...\n");

        // 1. 위협 객체를 fire_control_queue에서 수신 (대기)
        received = (MissileObject*)OSQPend(fire_control_queue, 0, &err);

        printf("FireControlTask: 큐에서 수신 완료\n");

        // 수신 실패 시 다음 루프로
        if (err != OS_ERR_NONE || received == NULL) {
            printf("[FireControlTask] 수신 실패 (err=%d)\n", err);
            continue;
        }

        // 2. 수신한 위협 정보를 타겟 리스트에 추가
        if (target_count < MAX_TARGETS) {
            target_list[target_count++] = received;
            printf("위협정보를 list에 저장 성공\n\n");
        }

        // 3개 이상 수신했을 경우, 요격 우선순위 판단
        if (target_count >= 3) {

            // 고위협 미사일 개수 확인
            INT8U high_threats = CountHighThreatsInArray(target_list, target_count);
            printf("현재 큐 내 고위협 미사일 수: %d\n\n", high_threats);

            // 3. 위협도 기준 정렬 (높은 위협도가 먼저 오도록)
            for (int i = 0; i < target_count - 1; i++) {
                for (int j = i + 1; j < target_count; j++) {
                    if (target_list[i]->threat < target_list[j]->threat) {
                        MissileObject* temp = target_list[i];
                        target_list[i] = target_list[j];
                        target_list[j] = temp;
                        printf("위협도 기준 정렬 완료\n");
                    }
                }
            }

            // 4. 고위협 또는 중위협 미사일을 요격 대상으로 판단
            for (int i = 0; i < target_count; i++) {
                if (target_list[i]->threat == THREAT_HIGH || target_list[i]->threat == THREAT_MEDIUM) {

                    // 5. 발사대 관리 큐에 발사 명령 전달
                    err = OSQPost(launch_pad_queue, (void*)target_list[i]);
                    if (err != OS_ERR_NONE) {
                        printf("[FireControlTask] LaunchPad 큐 전송 실패 (err=%d)\n", err);
                        free(target_list[i]);

                        // 나머지 타겟도 메모리 해제
                        for (int j = 0; j < target_count; j++) {
                            if (j != i) free(target_list[j]);
                        }
                        target_count = 0;
                        continue;
                    }
                    printf("발사 명령 전송 성공\n");

                    // 6. 로그 메시지 생성 및 로그 큐 전송
                    char* log_message = (char*)malloc(100);
                    if (log_message != NULL) {
                        snprintf(log_message, 100, "ID=%d 타겟 요격 명령 전송됨 [우선도: %s]",
                            target_list[i]->id,
                            (target_list[i]->threat == THREAT_HIGH) ? "고위협" :
                            (target_list[i]->threat == THREAT_MEDIUM) ? "중위협" : "저위협");

                        err = OSQPost(log_queue, (void*)log_message);
                        if (err != OS_ERR_NONE) {
                            printf("[FireControlTask] 로그 전송 실패 (err=%d)\n", err);
                            free(log_message);
                        }
                    }

                    // 다음 라운드를 위해 카운터 초기화
                    target_count = 0;
                    break; // 한 번에 한 미사일만 요격
                }
            }
        }

        // 7. 다음 스캔 주기까지 대기
        OSTimeDly(SCAN_INTERVAL_TICKS);
    }
}
