/* The few Snes9x C++ calls snes_core.c needs, with C names. */
#include "port.h"
#include "65c816.h"
void S9xReset(void);   /* cpuexec.h */

extern "C" void s9x_power(void) { S9xReset(); }   /* full power cycle: RAM refilled */
/* The 65816's bank:PC (24 bits): where the game is when a frame ends (slowdown tools). */
extern "C" unsigned s9x_pc(void) { return Registers.PBPC & 0xFFFFFF; }
/* The 65816 stack pointer (stack in WRAM bank 0): at the NMI entry the interrupted
 * PB:PC is at S+2..S+4 (native mode pushes PB, PCH, PCL, P). */
extern "C" unsigned s9x_sp(void) { return Registers.S.W; }
