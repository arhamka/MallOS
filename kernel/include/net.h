#pragma once
#include "device.h"
#define MAX_FRAME 1514
struct device *network_card(unsigned);
const u8 *network_mac(unsigned);
bool network_up(unsigned);
extern bool net_test;
extern u64 net_busy, net_resets;
void net_init(void);
void net_poll(unsigned, void (*receive)(const u8 *, unsigned));
long net_send(unsigned, const void *, unsigned);
void ethernet_test(void);
extern bool ip_test;
void stack_start(void);
void stack_poll(void);
void stack_test(void);
