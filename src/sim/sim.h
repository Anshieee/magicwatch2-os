/* Simulator internals. None of this runs on the watch. */
#ifndef SIM_H
#define SIM_H

#include <stdint.h>

/* Replace the PC clock with one that only moves when told to. */
void     sim_use_virtual_clock(void);
void     sim_advance_clock(uint32_t ms);
uint32_t sim_virtual_tick(void);

/* Add the round bezel mask and the brightness dimmer above the UI. */
void sim_add_bezel(void);

/* Drive every screen without a window and save screenshots into `dir`. */
int sim_run_tour(const char * dir);

#endif /* SIM_H */
