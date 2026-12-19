#pragma once
#include "device.h"
#define MAX_FRAME 1514
extern u8 mac[6];
extern struct device nic;
extern bool link_up, net_test;
extern u64 net_busy, net_resets;
void net_init(void);
void net_poll(void (*receive)(const u8 *, unsigned));
long net_send(const void *, unsigned);
void ethernet_test(void);
extern bool ip_test;
void stack_start(void);
void stack_poll(void);
void stack_test(void);
