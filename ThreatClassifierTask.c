#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "includes.h" // UCOS-II 헤더
#include "ThreatClassifierTask.h"

// 외부에서 정의된 메시지 큐들 (레이더 → 위협분석 → 발사제어 / 로그)
extern OS_EVENT* radar_queue;
extern OS_EVENT* fire_control_queue;
extern OS_EVENT* log_queue;

#define SCAN_INTERVAL_TICKS 10      // 약 1초마다 스캔 주기
#define OS_ERR_NONE 0               // 오류 없음
#define BASE_X 50.0f // 방어 기지의 X 좌표
#define BASE_Y 50.0f // 방어 기지의 Y 좌표
#define BASE_Z 20.0f // 방어 기지의 Z 좌표 (고도)

// 두 벡터 간의 각도(°)를 계산하는 함수
float angle_between_vectors(float vx1, float vy1, float vx2, float vy2) {
    float dot = vx1 * vx2 + vy1 * vy2;                         // 내적
    float mag1 = sqrtf(vx1 * vx1 + vy1 * vy1);                 // 벡터1의 크기
    float mag2 = sqrtf(vx2 * vx2 + vy2 * vy2);                 // 벡터2의 크기
    if (mag1 == 0 || mag2 == 0) return 180.0f;                 // 한 벡터라도 0이면 180도로 간주

    float cos_theta = dot / (mag1 * mag2);                     // 코사인 값 계산
    if (cos_theta > 1.0f) cos_theta = 1.0f;                    // 부동소수점 안정화
    if (cos_theta < -1.0f) cos_theta = -1.0f;

    return acosf(cos_theta) * (180.0f / 3.14159265f);          // 아크코사인 후 라디안 → 도(degree) 변환
}

// 위협 판단 태스크
void ThreatClassifierTask(void* pdata) {
    MissileObject* received;         // 레이더로부터 수신한 미사일 정보
    MissileObject* to_fire_control; // 발사 제어로 보낼 미사일 정보
    char* log_message;              // 로그 메시지
    INT8U err;

    printf("ThreatClassifierTask : 실행\n");

    while (1) {
        // 1. 메시지 수신 대기 (radar_queue로부터)
        printf("ThreatClassifierTask: 큐에서 메시지 대기 중...\n");
        received = (MissileObject*)OSQPend(radar_queue, 0, &err); // 무한 대기
        printf("ThreatClassifierTask: 큐에서 수신 완료\n");

        // 수신 실패 시 종료
        if (err != OS_ERR_NONE || received == NULL) {
            printf("[ThreatClassifierTask] 메시지 수신 실패 (err=%d)\n", err);
            return;
        }

        // 수신된 미사일 정보 출력
        printf("=== 수신된 비행체 정보 ===\n");
        printf("ID: %d\n", received->id);
        printf("위치: (x=%.2f, y=%.2f, z=%.2f)\n", received->x, received->y, received->z);
        printf("속도: %.2f km/h\n", received->speed);
        printf("궤도 각도: %.2f°\n", received->trajectory);

        // 2. 미사일과 기지 사이의 거리 계산
        float dx = BASE_X - received->x;
        float dy = BASE_Y - received->y;
        float dz = BASE_Z - received->z;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz); // 피타고라스 거리 계산

        // 3. 기지를 향한 방향 벡터
        float dir_to_base_x = dx;
        float dir_to_base_y = dy;

        // 4. 미사일의 궤적 방향 벡터 계산
        float traj_rad = received->trajectory * 3.14159265f / 180.0f; // 각도를 라디안으로 변환
        float traj_dir_x = cosf(traj_rad);
        float traj_dir_y = sinf(traj_rad);

        // 5. 미사일 궤도와 기지 방향 간 각도 계산
        float angle_diff = angle_between_vectors(traj_dir_x, traj_dir_y, dir_to_base_x, dir_to_base_y);
        printf("angle_diff : %f \n", angle_diff);

        // 6. 위협 등급 판단
        ThreatLevel level;

        if (angle_diff <= 100.0f) { // 일정 각도 이내이면 위협 판단 가능성 있음
            if (received->speed > 700 && received->z < 50 && distance < 80) {
                level = THREAT_HIGH;    // 고속, 저고도, 가까움 → 고위협
            }
            else if (received->speed > 500 && distance < 120) {
                level = THREAT_MEDIUM;  // 중간 속도, 중간 거리 → 중위협
            }
            else {
                level = THREAT_LOW;     // 그 외는 저위협
            }
        }
        else {
            level = THREAT_LOW;         // 각도차가 크면 저위협
        }

        received->threat = level; // 위협도 설정

        // 7. 판단된 결과 출력
        printf("계산된 비행체 정보 : ID=%d 위협도=%s, 속도=%.1f, 고도=%.1f, 거리=%.1f, 각도차=%.1f°\n\n",
            received->id,
            (level == THREAT_HIGH) ? "고위협" :
            (level == THREAT_MEDIUM) ? "중위협" : "저위협",
            received->speed, received->z, distance, angle_diff);

        // 8. 발사 제어 태스크에 메시지 전송
        to_fire_control = received;
        err = OSQPost(fire_control_queue, (void*)to_fire_control);
        if (err != OS_ERR_NONE) {
            printf("[ThreatClassifierTask] FireControl 큐 전송 실패 (err=%d)\n", err);
            free(received); // 전송 실패 시 메모리 해제
        }

        // 9. 로그 태스크에 로그 메시지 전송
        log_message = (char*)malloc(100); // 로그 문자열 메모리 할당
        if (log_message != NULL) {
            snprintf(log_message, 100,
                "ID=%d 위협등급: %s (속도=%.1f, 고도=%.1f, 거리=%.1f, 각도차=%.1f°)",
                received->id,
                (level == THREAT_HIGH) ? "고위협" :
                (level == THREAT_MEDIUM) ? "중위협" : "저위협",
                received->speed, received->z, distance, angle_diff);

            err = OSQPost(log_queue, (void*)log_message); // 로그 큐에 전송
            if (err != OS_ERR_NONE) {
                printf("[ThreatClassifierTask] 로그 큐 전송 실패 (err=%d)\n", err);
                free(log_message); // 실패 시 메모리 해제
            }
        }

        // 10. 다음 반복까지 딜레이 (1초 정도)
        OSTimeDly(SCAN_INTERVAL_TICKS);
    }
}
