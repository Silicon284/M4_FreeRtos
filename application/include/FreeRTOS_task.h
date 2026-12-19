#ifndef FREERTOS_TASK_H
#define FREERTOS_TASK_H

#define QUEUE_LENGTH 10
#define MSG_LEN 128

typedef struct {
    char text[MSG_LEN];
} UartMessage_t;

extern void SM_Task_TerminalPrint(void *pvParameters);
extern void SM_Task_RedLedBlink(void *pvParameters);
extern void SM_Task_YellowLedBlink(void *pvParameters);
extern void SM_Task_Motor_CurrentA (void *pvParameters);
extern void SM_Task_Ultrasonic_Trigger_Pulse(void *pvParameters);
extern void SM_Task_Ultrasonic_Calculate_distance(void *pvParameters);
extern void SM_Task_Actuate_MotorA(void *pvParameters);
extern void SM_Task_Actuate_MotorB(void *pvParameters);

#endif