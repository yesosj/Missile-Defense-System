#ifndef RADAR_SCAN_TASK_H
#define RADAR_SCAN_TASK_H

#include "includes.h"

// 레이더 태스크 우선순위 및 스택 크기 정의



// 전역 변수
extern OS_EVENT* radar_queue;

// 함수 프로토타입
void RadarScanTask(void* pdata);

#endif  // RADAR_SCAN_TASK_H
