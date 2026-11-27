/* The few Snes9x C++ calls snes_core.c needs, with C names. */
void S9xReset(void);   /* cpuexec.h */

extern "C" void s9x_power(void) { S9xReset(); }   /* full power cycle: RAM refilled */
