/* **************************************************************** *
 *                                                                  *
 *  APRX -- 2nd generation APRS iGate and digi with                 *
 *          minimal requirement of esoteric facilities or           *
 *          libraries of any kind beyond UNIX system libc.          *
 *                                                                  *
 *  ea7ext.c -- Copyright (C) 2026 Manuel - EA7JRS                  *
 *                                                                  *
 *  This file is free software: you can redistribute it and/or      *
 *  modify it under the terms of the GNU General Public License as  *
 *  published by the Free Software Foundation, either version 3 of  *
 *  the License, or (at your option) any later version.             *
 *  See LICENSE.  (The original aprx files keep their 3-clause BSD  *
 *  licence: see LICENSE.BSD.)                                      *
 *                                                                  *
 *  Additions of the EA7JRS fork, taken from the rules of the       *
 *  APRS LoRa+ iGate (same author):                                 *
 *                                                                  *
 *   - APRS-IS session rules: the "# logresp" line of the server,   *
 *     reconnection delays and the passcode of a callsign.          *
 *   - Mic-E "Emergency" status detection and its own log.          *
 *   - Configuration checker:  aprx -C [-f aprx.conf]               *
 *                                                                  *
 *  Everything here is plain C without aprx internals, so that it   *
 *  can be tested on its own:  make check                           *
 *                                                                  *
 * **************************************************************** */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#include "ea7ext.h"

/* ---------------------------------------------------------------- *
 *  APRS-IS session
 * ---------------------------------------------------------------- */

/*
 * The server answers the login with:
 *     # logresp CALL verified, server T2XXX
 *     # logresp CALL unverified, server T2XXX
 * Only that line, and only for our own login, says how we got in.
 * Returns 1 = verified, -1 = unverified, 0 = not a logresp for us.
 */
int ea7_logresp(const char *line, const char *login)
{
	size_t n;
	const char *p;

	if (line == NULL || login == NULL)
		return 0;
	if (strncmp(line, "# logresp ", 10) != 0)
		return 0;
	p = line + 10;
	n = strlen(login);
	if (n == 0 || strncasecmp(p, login, n) != 0 || p[n] != ' ')
		return 0;
	p += n + 1;
	if (strncmp(p, "unverified", 10) == 0)
		return -1;
	if (strncmp(p, "verified", 8) == 0)
		return 1;
	return 0;
}

/* Delay before the next connection attempt: 5 s, doubling up to 5 min */
int ea7_backoff_next(int current)
{
	if (current < EA7_BACKOFF_MIN)
		return EA7_BACKOFF_MIN;
	current *= 2;
	return current > EA7_BACKOFF_MAX ? EA7_BACKOFF_MAX : current;
}

/* The APRS-IS passcode that belongs to a callsign (its SSID does not count) */
int ea7_passcode(const char *call)
{
	unsigned int hash = 0x73e2;
	size_t i, len;

	if (call == NULL)
		return -1;
	for (len = 0; call[len] != 0 && call[len] != '-'; ++len)
		;
	for (i = 0; i < len; i += 2) {
		hash ^= (unsigned int)toupper((unsigned char)call[i]) << 8;
		if (i + 1 < len)
			hash ^= (unsigned int)toupper((unsigned char)call[i + 1]);
	}
	return (int)(hash & 0x7fff);
}

/* ---------------------------------------------------------------- *
 *  Mic-E emergency
 * ---------------------------------------------------------------- */

/*
 * TNC2 text "SRC>DEST,PATH:payload".  A Mic-E packet (data type ` or ')
 * carries its status in the first three characters of the destination:
 * 0-9 and L mean bit 0, A-K custom 1, P-Z standard 1.  Three zero bits
 * are "Emergency".  Returns 1 and copies the source callsign.
 */
int ea7_mice_emergency(const char *tnc2, int len, char *src, int srcsize)
{
	const char *gt, *colon, *dest, *end;
	int i, destlen;

	if (tnc2 == NULL || len < 12)
		return 0;
	end = tnc2 + len;
	gt = memchr(tnc2, '>', (size_t)len);
	if (gt == NULL || gt == tnc2 || gt - tnc2 > 9)
		return 0;
	colon = memchr(gt, ':', (size_t)(end - gt));
	if (colon == NULL || end - colon < 10)		/* type + 8 bytes of position */
		return 0;
	if (colon[1] != '`' && colon[1] != '\'')
		return 0;
	dest = gt + 1;
	for (destlen = 0; dest + destlen < colon && dest[destlen] != ',' && dest[destlen] != '-'; ++destlen)
		;
	if (destlen != 6)
		return 0;
	for (i = 0; i < 6; ++i) {
		const int c = (unsigned char)dest[i];
		const int digit = (c >= '0' && c <= '9') || c == 'L';
		if (i < 3) {
			if (!digit)
				return 0;			/* a message bit is set, or not Mic-E */
		} else if (!digit && !(c >= 'P' && c <= 'Z')) {
			return 0;				/* not a Mic-E destination */
		}
	}
	if (src != NULL && srcsize > 0) {
		int n = (int)(gt - tnc2);
		if (n > srcsize - 1)
			n = srcsize - 1;
		memcpy(src, tnc2, (size_t)n);
		src[n] = 0;
	}
	return 1;
}

/* One notice per station every EA7_EMERGENCY_REPEAT seconds */
#define EMG_SLOTS 16
static struct { char call[12]; time_t when; } emg_seen[EMG_SLOTS];

int ea7_emergency_is_new(const char *src, time_t now)
{
	int i, oldest = 0;

	for (i = 0; i < EMG_SLOTS; ++i) {
		if (emg_seen[i].call[0] != 0 && strcmp(emg_seen[i].call, src) == 0) {
			if (now - emg_seen[i].when < EA7_EMERGENCY_REPEAT)
				return 0;
			emg_seen[i].when = now;
			return 1;
		}
		if (emg_seen[i].when < emg_seen[oldest].when)
			oldest = i;
	}
	strncpy(emg_seen[oldest].call, src, sizeof(emg_seen[oldest].call) - 1);
	emg_seen[oldest].call[sizeof(emg_seen[oldest].call) - 1] = 0;
	emg_seen[oldest].when = now;
	return 1;
}

/* ---------------------------------------------------------------- *
 *  Configuration checker
 * ---------------------------------------------------------------- */

#define MAXTOK   48
#define MAXIF    16
#define LINEMAX  4000

struct chk {
	FILE *out;
	const char *name;
	int errors, warnings, notes;

	char mycall[32];	int mycall_line;
	int has_myloc;

	int aprsis_line, aprsis_servers, aprsis_heartbeat, has_passcode;
	char login[32], passcode[32];

	int has_rflog, logging_line;

	struct { char call[32]; int tx, line; } ifs[MAXIF];
	int nifs;

	int digi_line, digi_sources;
	char transmitter[32];

	int beacons, beacon_line, cycle_seconds;
};

static void say(struct chk *c, const char *level, int line, const char *fmt, const char *a, const char *b)
{
	if (level[0] == 'E') c->errors++;
	else if (level[0] == 'W') c->warnings++;
	else c->notes++;
	if (line > 0)
		fprintf(c->out, "%s:%d: %s: ", c->name, line, level);
	else
		fprintf(c->out, "%s: %s: ", c->name, level);
	fprintf(c->out, fmt, a ? a : "", b ? b : "");
	fputc('\n', c->out);
}

static void upcase(char *s) { for (; *s; ++s) *s = (char)toupper((unsigned char)*s); }
static void lowcase(char *s) { for (; *s; ++s) *s = (char)tolower((unsigned char)*s); }

/* Splits a line into words; "quoted text" is one word; # starts a comment */
static int tokenize(char *line, char **tok, int max)
{
	int n = 0;
	char *s = line;

	while (*s && n < max) {
		while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') ++s;
		if (*s == 0 || *s == '#')
			break;
		if (*s == '"') {
			const char q = *s++;
			char *d = s;
			tok[n++] = s;
			while (*s && *s != q) {
				if (*s == '\\' && s[1]) ++s;
				*d++ = *s++;
			}
			if (*s) ++s;
			*d = 0;
		} else {
			tok[n++] = s;
			while (*s && *s != ' ' && *s != '\t' && *s != '\r' && *s != '\n') ++s;
			if (*s) *s++ = 0;
		}
	}
	return n;
}

static int is_nocall(const char *call)
{
	return strncmp(call, "N0CALL", 6) == 0 || strncmp(call, "NOCALL", 6) == 0;
}

/* 0 = not a callsign, 1 = fine on the radio, 2 = fine on APRS-IS only (letters in the SSID) */
int ea7_callsign_kind(const char *call)
{
	int i, digits = 0, letters = 0;
	const char *ssid;

	for (i = 0; call[i] && call[i] != '-'; ++i) {
		if (isdigit((unsigned char)call[i])) digits++;
		else if (isupper((unsigned char)call[i])) letters++;
		else return 0;
	}
	if (i < 3 || i > 6 || digits == 0 || letters == 0)
		return 0;
	if (call[i] == 0)
		return 1;
	ssid = call + i + 1;
	if (ssid[0] == 0 || strlen(ssid) > 2)
		return 0;
	if (isdigit((unsigned char)ssid[0]) && (ssid[1] == 0 || isdigit((unsigned char)ssid[1])))
		return atoi(ssid) <= 15 && !(ssid[0] == '0' && ssid[1] != 0) ? 1 : 0;
	for (i = 0; ssid[i]; ++i)
		if (!isalnum((unsigned char)ssid[i])) return 0;
	return 2;
}

static int latitude_ok(const char *s)		/* ddmm.mmN */
{
	return strlen(s) == 8 && isdigit((unsigned char)s[0]) && isdigit((unsigned char)s[1]) &&
	       isdigit((unsigned char)s[2]) && isdigit((unsigned char)s[3]) && s[4] == '.' &&
	       isdigit((unsigned char)s[5]) && isdigit((unsigned char)s[6]) && (s[7] == 'N' || s[7] == 'S') &&
	       atoi(s) / 100 <= 90 && (s[2] - '0') < 6;
}

static int longitude_ok(const char *s)		/* dddmm.mmE */
{
	return strlen(s) == 9 && isdigit((unsigned char)s[0]) && isdigit((unsigned char)s[1]) &&
	       isdigit((unsigned char)s[2]) && isdigit((unsigned char)s[3]) && isdigit((unsigned char)s[4]) &&
	       s[5] == '.' && isdigit((unsigned char)s[6]) && isdigit((unsigned char)s[7]) &&
	       (s[8] == 'E' || s[8] == 'W') && atoi(s) / 100 <= 180 && (s[3] - '0') < 6;
}

/*
 * The path of a beacon, by the usual rules for a fixed station.
 * 0 = fine, 1 = worth a look, 2 = wrong.  The reason goes to why.
 */
int ea7_path_advice(const char *path, const char **why)
{
	char buf[128], *t, *save = NULL;
	int hops = 0, level = 0, n = 0;
	const char *dummy;

	if (why == NULL) why = &dummy;
	*why = "";
	if (path == NULL || path[0] == 0)
		return 0;
	strncpy(buf, path, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	upcase(buf);
	for (t = strtok_r(buf, ",", &save); t != NULL; t = strtok_r(NULL, ",", &save)) {
		++n;
		if (strncmp(t, "RELAY", 5) == 0 || strncmp(t, "TRACE", 5) == 0 || strcmp(t, "WIDE") == 0) {
			*why = "RELAY, TRACE and plain WIDE are obsolete: use WIDE2-1, or no path at all";
			return 2;
		}
		if (strncmp(t, "WIDE", 4) == 0 && isdigit((unsigned char)t[4])) {
			const int big = t[4] - '0';
			const int left = (t[5] == '-' && isdigit((unsigned char)t[6])) ? atoi(t + 6) : 0;
			if (left > big) {
				*why = "WIDEn-N with N larger than n is not a valid path";
				return 2;
			}
			if (big > 2 && level < 2) {
				*why = "WIDEn-N with n above 2 loads the channel: WIDE2-1 is enough for a fixed station";
				level = 1;
			}
			if (big == 1 && level == 0) {
				*why = "WIDE1-1 is meant for mobile stations: a fixed station uses WIDE2-1 or no path";
				level = 1;
			}
			hops += left;
		} else {
			hops += 1;
		}
	}
	if (hops > 3) {
		*why = "more than 3 hops";
		return 2;
	}
	if (level == 0 && (hops > 2 || n > 2)) {
		*why = "a fixed station needs one hop (WIDE2-1) or none";
		level = 1;
	}
	return level;
}

static int interval_seconds(const char *s)
{
	char *end;
	long v = strtol(s, &end, 10);

	if (end == s || v < 0) return -1;
	if (*end == 'm' || *end == 'M') v *= 60;
	else if (*end == 'h' || *end == 'H') v *= 3600;
	return (int)v;
}

static const char *resolve_call(struct chk *c, const char *v)
{
	return strcasecmp(v, "$mycall") == 0 ? c->mycall : v;
}

static void check_beacon(struct chk *c, int line, char **tok, int n)
{
	const char *symbol = NULL, *lat = NULL, *lon = NULL, *via = NULL, *comment = NULL;
	int i, own_text = 0, myloc = 0;
	const char *why;

	c->beacons++;
	for (i = 1; i < n; ++i) {
		char key[32];
		strncpy(key, tok[i], sizeof(key) - 1);
		key[sizeof(key) - 1] = 0;
		lowcase(key);
		if (strcmp(key, "$myloc") == 0) { myloc = 1; continue; }
		if (i + 1 >= n) break;
		if (strcmp(key, "symbol") == 0) symbol = tok[++i];
		else if (strcmp(key, "lat") == 0) lat = tok[++i];
		else if (strcmp(key, "lon") == 0) lon = tok[++i];
		else if (strcmp(key, "via") == 0) via = tok[++i];
		else if (strcmp(key, "comment") == 0) comment = tok[++i];
		else if (strcmp(key, "raw") == 0 || strcmp(key, "file") == 0 || strcmp(key, "exec") == 0) { own_text = 1; ++i; }
		else ++i;
	}
	if (via != NULL) {
		const int level = ea7_path_advice(via, &why);
		if (level == 2) say(c, "ERROR", line, "beacon path '%s': %s", via, why);
		else if (level == 1) say(c, "WARNING", line, "beacon path '%s': %s", via, why);
	}
	if (own_text)
		return;					/* the text comes ready-made: nothing else to look at */
	if (myloc && !c->has_myloc)
		say(c, "ERROR", line, "the beacon uses $myloc, but there is no 'myloc lat ... lon ...' line before it", NULL, NULL);
	if (!myloc) {
		if (lat == NULL || lon == NULL)
			say(c, "ERROR", line, "the beacon has no position: lat \"ddmm.mmN\" lon \"dddmm.mmE\", or $myloc", NULL, NULL);
		else {
			if (!latitude_ok(lat)) say(c, "ERROR", line, "latitude '%s' is not ddmm.mmN (degrees, minutes and hundredths)", lat, NULL);
			if (!longitude_ok(lon)) say(c, "ERROR", line, "longitude '%s' is not dddmm.mmE (three digits of degrees)", lon, NULL);
			if (strncmp(lat, "0000.00", 7) == 0 && strncmp(lon, "00000.00", 8) == 0)
				say(c, "ERROR", line, "the position is still the 0000.00N 00000.00E of the example", NULL, NULL);
		}
	}
	if (symbol == NULL)
		say(c, "WARNING", line, "the beacon has no symbol", NULL, NULL);
	else if (strlen(symbol) != 2)
		say(c, "ERROR", line, "symbol '%s' must be two characters: table (or overlay) and symbol", symbol, NULL);
	else {
		const int tx = c->digi_line > 0;
		if (c->digi_line > 0 && symbol[1] != '#')
			say(c, "NOTE", line, "this station digipeats: its usual symbol is a digipeater one (\"/#\", or an overlay such as \"L#\" or \"1#\"), not \"%s\"", symbol, NULL);
		else if (!tx && c->aprsis_line > 0 && symbol[1] != '&')
			say(c, "NOTE", line, "an iGate usually shows \"R&\" (receive only) or \"I&\" (it also transmits), not \"%s\"", symbol, NULL);
	}
	if (comment != NULL && strlen(comment) > 43)
		say(c, "WARNING", line, "the comment is longer than the 43 characters of an APRS position comment", NULL, NULL);
}

int ea7_cfgcheck(const char *filename, FILE *out)
{
	struct chk C, *c = &C;
	FILE *fp;
	char line[LINEMAX], joined[LINEMAX];
	char *tok[MAXTOK];
	char section[32] = "", sub[32] = "";
	int linenum = 0, startline = 0, n, i, pending = 0;
	int if_tx = 0, if_line = 0, if_open = 0, if_subs = 0;
	char if_call[32] = "";
	int sub_tx = 0, sub_line = 0;
	char sub_call[32] = "";

	memset(c, 0, sizeof(*c));
	c->out = out;
	c->name = filename;
	c->aprsis_heartbeat = 120;
	c->cycle_seconds = -1;

	fp = fopen(filename, "r");
	if (fp == NULL) {
		say(c, "ERROR", 0, "cannot read the file", NULL, NULL);
		return 1;
	}
	joined[0] = 0;
	while (fgets(line, sizeof(line), fp) != NULL) {
		size_t len = strlen(line);
		++linenum;
		while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
		if (!pending) { startline = linenum; joined[0] = 0; }
		if (strlen(joined) + len + 2 < sizeof(joined)) strcat(joined, line);
		len = strlen(joined);
		pending = len > 0 && joined[len - 1] == '\\';	/* continues on the next line */
		if (pending) {
			joined[len - 1] = ' ';
			continue;
		}
		n = tokenize(joined, tok, MAXTOK);
		if (n == 0) continue;
		lowcase(tok[0]);

		if (tok[0][0] == '<') {
			if (tok[0][1] == '/') {
				if (sub[0] != 0 && strncmp(tok[0] + 2, sub, strlen(sub)) == 0) {
					if (strcmp(section, "interface") == 0 && strcmp(sub, "kiss-subif") == 0) {	/* each KISS port is a radio of its own */
						const char *call = sub_call[0] ? sub_call : c->mycall;
						if (c->nifs < MAXIF) {
							strncpy(c->ifs[c->nifs].call, call, sizeof(c->ifs[0].call) - 1);
							c->ifs[c->nifs].tx = sub_tx;
							c->ifs[c->nifs].line = sub_line;
							c->nifs++;
						}
						if (is_nocall(call))
							say(c, "ERROR", sub_line, "this interface would use the callsign %s", call, NULL);
					}
					sub[0] = 0;
					continue;
				}
				if (strcmp(section, "interface") == 0 && if_open && if_subs > 0) {
					if_open = 0;
				} else if (strcmp(section, "interface") == 0 && if_open) {
					const char *call = if_call[0] ? if_call : c->mycall;
					if (c->nifs < MAXIF) {
						strncpy(c->ifs[c->nifs].call, call, sizeof(c->ifs[0].call) - 1);
						c->ifs[c->nifs].tx = if_tx;
						c->ifs[c->nifs].line = if_line;
						c->nifs++;
					}
					if (is_nocall(call))
						say(c, "ERROR", if_line, "this interface would use the callsign %s", call, NULL);
					if_open = 0;
				}
				section[0] = 0; sub[0] = 0;
				continue;
			}
			if (section[0] == 0) {
				size_t l;
				strncpy(section, tok[0] + 1, sizeof(section) - 1);
				section[sizeof(section) - 1] = 0;
				l = strlen(section);
				if (l > 0 && section[l - 1] == '>') section[l - 1] = 0;
				if (strcmp(section, "aprsis") == 0) c->aprsis_line = startline;
				else if (strcmp(section, "logging") == 0) c->logging_line = startline;
				else if (strcmp(section, "digipeater") == 0) c->digi_line = startline;
				else if (strcmp(section, "beacon") == 0) c->beacon_line = startline;
				else if (strcmp(section, "interface") == 0) { if_open = 1; if_tx = 0; if_line = startline; if_call[0] = 0; if_subs = 0; }
			} else {
				size_t l;
				strncpy(sub, tok[0] + 1, sizeof(sub) - 1);
				sub[sizeof(sub) - 1] = 0;
				l = strlen(sub);
				if (l > 0 && sub[l - 1] == '>') sub[l - 1] = 0;
				if (strcmp(section, "digipeater") == 0 && strcmp(sub, "source") == 0) c->digi_sources++;
				if (strcmp(section, "interface") == 0 && strcmp(sub, "kiss-subif") == 0) { if_subs++; sub_tx = 0; sub_line = startline; sub_call[0] = 0; }
			}
			continue;
		}

		if (section[0] == 0) {
			if (strcmp(tok[0], "mycall") == 0 && n > 1) {
				strncpy(c->mycall, tok[1], sizeof(c->mycall) - 1);
				upcase(c->mycall);
				c->mycall_line = startline;
			} else if (strcmp(tok[0], "myloc") == 0) {
				const char *lat = NULL, *lon = NULL;
				for (i = 1; i + 1 < n; i += 2) {
					lowcase(tok[i]);
					if (strcmp(tok[i], "lat") == 0) lat = tok[i + 1];
					if (strcmp(tok[i], "lon") == 0) lon = tok[i + 1];
				}
				c->has_myloc = 1;
				if (lat == NULL || !latitude_ok(lat)) say(c, "ERROR", startline, "myloc: latitude '%s' is not ddmm.mmN", lat ? lat : "", NULL);
				if (lon == NULL || !longitude_ok(lon)) say(c, "ERROR", startline, "myloc: longitude '%s' is not dddmm.mmE", lon ? lon : "", NULL);
			}
			continue;
		}

		if (strcmp(section, "aprsis") == 0) {
			if (strcmp(tok[0], "server") == 0 && n > 1) c->aprsis_servers++;
			else if (strcmp(tok[0], "login") == 0 && n > 1) { strncpy(c->login, tok[1], sizeof(c->login) - 1); upcase(c->login); }
			else if (strcmp(tok[0], "passcode") == 0 && n > 1) { strncpy(c->passcode, tok[1], sizeof(c->passcode) - 1); c->has_passcode = 1; }
			else if (strcmp(tok[0], "heartbeat-timeout") == 0 && n > 1) c->aprsis_heartbeat = interval_seconds(tok[1]);
		} else if (strcmp(section, "logging") == 0) {
			if (strcmp(tok[0], "rflog") == 0 && n > 1) c->has_rflog = 1;
		} else if (strcmp(section, "interface") == 0) {
			char *call = sub[0] ? sub_call : if_call;
			int  *tx   = sub[0] ? &sub_tx : &if_tx;
			if ((strcmp(tok[0], "callsign") == 0 || strcmp(tok[0], "ax25-device") == 0) && n > 1) { strncpy(call, resolve_call(c, tok[1]), 31); call[31] = 0; upcase(call); }
			else if (strcmp(tok[0], "tx-ok") == 0 && n > 1) { lowcase(tok[1]); *tx = strcmp(tok[1], "true") == 0 || strcmp(tok[1], "yes") == 0 || strcmp(tok[1], "1") == 0; }
		} else if (strcmp(section, "digipeater") == 0) {
			if (sub[0] == 0 && strcmp(tok[0], "transmitter") == 0 && n > 1) {
				strncpy(c->transmitter, resolve_call(c, tok[1]), sizeof(c->transmitter) - 1);
				upcase(c->transmitter);
			} else if (strcmp(tok[0], "viscous-delay") == 0 && n > 1) {
				const int v = atoi(tok[1]);
				if (v < 0 || v > 9) say(c, "ERROR", startline, "viscous-delay %s: from 0 to 9 seconds", tok[1], NULL);
			} else if ((strcmp(sub, "wide") == 0 || strcmp(sub, "trace") == 0) && strcmp(tok[0], "maxreq") == 0 && n > 1) {
				if (atoi(tok[1]) > 3) say(c, "WARNING", startline, "maxreq %s: repeating paths longer than 3 hops loads the channel", tok[1], NULL);
			}
		} else if (strcmp(section, "beacon") == 0) {
			if (strcmp(tok[0], "beacon") == 0) check_beacon(c, startline, tok, n);
			else if (strcmp(tok[0], "cycle-size") == 0 && n > 1) c->cycle_seconds = interval_seconds(tok[1]);
		}
	}
	fclose(fp);

	/* ---- what only shows once the whole file is read ---- */
	if (c->mycall[0] == 0)
		say(c, "ERROR", 0, "there is no 'mycall' line", NULL, NULL);
	else if (is_nocall(c->mycall))
		say(c, "ERROR", c->mycall_line, "mycall is still %s: write your own callsign", c->mycall, NULL);
	else {
		const int kind = ea7_callsign_kind(c->mycall);
		if (kind == 0) say(c, "ERROR", c->mycall_line, "mycall '%s' is not a callsign with an SSID from 0 to 15", c->mycall, NULL);
		else if (kind == 2) say(c, "WARNING", c->mycall_line, "mycall '%s' has letters in the SSID: fine on APRS-IS, not valid on the radio", c->mycall, NULL);
	}

	if (c->aprsis_line > 0) {
		const char *login = c->login[0] ? c->login : c->mycall;
		if (c->aprsis_servers == 0)
			say(c, "ERROR", c->aprsis_line, "<aprsis> has no 'server' line", NULL, NULL);
		if (!c->has_passcode || strcmp(c->passcode, "-1") == 0)
			say(c, "WARNING", c->aprsis_line, "passcode -1: the server logs %s in as unverified and drops everything it gates", login, NULL);
		else if (login[0] != 0 && !is_nocall(login) && atoi(c->passcode) != ea7_passcode(login))
			say(c, "ERROR", c->aprsis_line, "passcode %s does not belong to %s: the server would log it in as unverified", c->passcode, login);
		if (c->aprsis_heartbeat == 0)
			say(c, "WARNING", c->aprsis_line, "heartbeat-timeout 0: a connection that dies silently is never noticed", NULL, NULL);
	}

	if (c->digi_line > 0) {
		if (c->transmitter[0] == 0)
			say(c, "ERROR", c->digi_line, "<digipeater> has no 'transmitter'", NULL, NULL);
		else {
			int found = 0;
			for (i = 0; i < c->nifs; ++i) {
				if (strcmp(c->ifs[i].call, c->transmitter) != 0) continue;
				found = 1;
				if (!c->ifs[i].tx)
					say(c, "ERROR", c->ifs[i].line, "the digipeater transmits on %s, but this interface has no 'tx-ok true'", c->transmitter, NULL);
			}
			if (!found)
				say(c, "ERROR", c->digi_line, "the digipeater transmits on %s, but no <interface> has that callsign", c->transmitter, NULL);
		}
		if (c->digi_sources == 0)
			say(c, "ERROR", c->digi_line, "<digipeater> has no <source>: it would repeat nothing", NULL, NULL);
	}

	if (c->aprsis_line == 0 && c->digi_line == 0)
		say(c, "WARNING", 0, "neither <aprsis> nor <digipeater>: the station is not an iGate and not a digipeater", NULL, NULL);
	if (c->nifs == 0)
		say(c, "WARNING", 0, "there is no <interface>: nothing comes in from the radio", NULL, NULL);
	if (c->beacons == 0)
		say(c, "WARNING", c->beacon_line, "no beacon defined: the station will not show on the maps", NULL, NULL);
	if (c->cycle_seconds >= 0 && c->cycle_seconds < 600)
		say(c, "WARNING", c->beacon_line, "cycle-size under 10 minutes is too often for a fixed station", NULL, NULL);
	if (!c->has_rflog)
		say(c, "NOTE", c->logging_line, "no 'rflog' in <logging>: there will be no record of the radio traffic", NULL, NULL);

	fprintf(out, "%s: %d error(s), %d warning(s), %d note(s)\n", filename, c->errors, c->warnings, c->notes);
	return c->errors;
}
