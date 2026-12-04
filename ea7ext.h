/* **************************************************************** *
 *  APRX -- ea7ext.h -- Copyright (C) 2026 Manuel - EA7JRS          *
 *  Additions of the EA7JRS fork (see ea7ext.c).                    *
 *  GPL-3.0-or-later: see LICENSE.                                  *
 * **************************************************************** */
#ifndef EA7EXT_H
#define EA7EXT_H

#include <stdio.h>
#include <time.h>

#define EA7_BACKOFF_MIN        5	/* seconds before the first reconnection */
#define EA7_BACKOFF_MAX      300	/* and the longest wait */
#define EA7_EMERGENCY_REPEAT 600	/* one notice per station every 10 minutes */

/* APRS-IS session */
extern int ea7_logresp(const char *line, const char *login);	/* 1 verified, -1 unverified, 0 not for us */
extern int ea7_backoff_next(int current);
extern int ea7_passcode(const char *call);

/* Mic-E emergency */
extern int ea7_mice_emergency(const char *tnc2, int len, char *src, int srcsize);
extern int ea7_emergency_is_new(const char *src, time_t now);

/* Configuration checker; returns the number of errors */
extern int ea7_cfgcheck(const char *filename, FILE *out);
extern int ea7_callsign_kind(const char *call);
extern int ea7_path_advice(const char *path, const char **why);

#endif
