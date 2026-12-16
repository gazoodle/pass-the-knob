// Copyright (c) 2026 Gazoodle
// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct CaveState {
  int location;
  int departure;
  int transition;
  int dark;
  int opening;
  int confirming;
  int finished;
  int dwarves;
  int pirate;
  int place[101];
  int fixed[101];
  int property[101];
};

void cave_begin(uint32_t seed);
void cave_command(const char *command);
struct CaveState cave_state(void);
int cave_open_exit(const char *direction);
int cave_seen(int room);
const char *cave_output(void);

#ifdef __cplusplus
}
#endif

void cave_adventure(void);

#ifdef CAVE_TERMINAL
#include <err.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef __COPYRIGHT
#define __COPYRIGHT(note)
#endif
#ifndef __RCSID
#define __RCSID(note)
#endif

void cave_note_location(int location, int forced, int dark);
void cave_note_message(int message);
void cave_confirming(int on);
int cave_getchar(void);
int cave_putchar(int ch);
int cave_printf(const char *format, ...);
_Noreturn void cave_exit(int status);
_Noreturn void cave_err(int status, const char *format, ...);
int ran(int range);

#define getchar cave_getchar
#define putchar cave_putchar
#define printf cave_printf
#define exit cave_exit
#define err cave_err
#define errx cave_err
#endif
