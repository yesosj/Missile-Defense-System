#ifndef THREAT_CLASSIFIER_TASK_H
#define THREAT_CLASSIFIER_TASK_H
#define MAX_TARGETS 10
#include "includes.h"
#include "RadarScanTask.h"  // MissileObject 사용


// 전역 큐 선언
extern OS_EVENT* threat_queue;
extern OS_EVENT* log_queue;


typedef enum {
    THREAT_LOW,
    THREAT_MEDIUM,
    THREAT_HIGH
} ThreatLevel;

typedef struct {
    int id;
    float x, y, z;
    float speed;
    float trajectory;
    ThreatLevel threat;
} MissileObject;
MissileObject* target_list[MAX_TARGETS];
// 함수 프로토타입
void ThreatClassifierTask(void* pdata);

#endif  // THREAT_CLASSIFIER_TASK_H
