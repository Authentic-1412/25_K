#ifndef __K230_H
#define __K230_H

extern char K230_RxPacket[];
extern uint8_t K230_RxFlag;

void K230_Init(void);
void K230_SendByte(uint8_t Byte);
void K230_SendString(char *String);

#endif
