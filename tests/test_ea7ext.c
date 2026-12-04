/* APRX -- tests of ea7ext.c -- Copyright (C) 2026 Manuel - EA7JRS -- GPL-3.0-or-later
 *   make check        (or:  cc -I. -o t tests/test_ea7ext.c ea7ext.c && ./t tests) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "ea7ext.h"

static int total, fails;
static void ok(const char *what, int cond) { total++; if (!cond) { fails++; printf("FAIL %s\n", what); } }

static char report[20000];
static int check(const char *dir, const char *text)
{
	char name[512];
	FILE *fp, *out;
	int errors;
	size_t n;

	snprintf(name, sizeof(name), "%s/check.tmp.conf", dir);
	fp = fopen(name, "w");
	if (!fp) { printf("cannot write %s\n", name); exit(2); }
	fputs(text, fp);
	fclose(fp);
	out = tmpfile();
	errors = ea7_cfgcheck(name, out);
	rewind(out);
	n = fread(report, 1, sizeof(report) - 1, out);
	report[n] = 0;
	fclose(out);
	remove(name);
	return errors;
}
static int has(const char *s) { return strstr(report, s) != NULL; }

#define GOOD_HEAD "mycall EA7JRS-10\nmyloc lat 3631.80N lon 00617.00W\n"
#define GOOD_IS   "<aprsis>\n passcode 21434\n server rotate.aprs2.net\n</aprsis>\n"
#define GOOD_LOG  "<logging>\n rflog /var/log/aprx/aprx-rf.log\n</logging>\n"
#define GOOD_IF   "<interface>\n serial-device /dev/ttyUSB0 19200 8n1 KISS\n callsign $mycall\n tx-ok true\n</interface>\n"

int main(int argc, char **argv)
{
	const char *dir = argc > 1 ? argv[1] : ".";
	const char *why;
	char src[12];
	char conf[4000];
	int pass = ea7_passcode("EA7JRS");

	/* ---- APRS-IS session ---- */
	ok("logresp verified", ea7_logresp("# logresp EA7JRS-10 verified, server T2SPAIN", "EA7JRS-10") == 1);
	ok("logresp unverified", ea7_logresp("# logresp EA7JRS-10 unverified, server T2SPAIN", "EA7JRS-10") == -1);
	ok("logresp case", ea7_logresp("# logresp ea7jrs-10 verified, server X", "EA7JRS-10") == 1);
	ok("logresp of another login", ea7_logresp("# logresp EA7JRS-1 verified, server X", "EA7JRS-10") == 0);
	ok("logresp prefix of ours", ea7_logresp("# logresp EA7JRS-100 verified", "EA7JRS-10") == 0);
	ok("a packet that says verified", ea7_logresp("EA1XX>APRS,TCPIP*:>verified", "EA7JRS-10") == 0);
	ok("server banner", ea7_logresp("# aprsc 2.1.19-g730c5c0", "EA7JRS-10") == 0);
	ok("keepalive", ea7_logresp("# aprsc 2.1 4 Dec 2026 21:00:00 GMT T2SPAIN 1.2.3.4:14580", "EA7JRS-10") == 0);
	ok("backoff", ea7_backoff_next(0) == 5 && ea7_backoff_next(5) == 10 && ea7_backoff_next(160) == 300 && ea7_backoff_next(300) == 300);
	ok("passcode N0CALL", ea7_passcode("N0CALL") == 13023);
	ok("passcode ignores the SSID and the case", ea7_passcode("n0call-10") == 13023 && ea7_passcode("EA7JRS-10") == pass);

	/* ---- Mic-E emergency ---- */
	ok("emergency", ea7_mice_emergency("EA7JRS-9>3L3QRS,WIDE1-1:`(_fn\"Oj/]test", 37, src, sizeof(src)) == 1 && strcmp(src, "EA7JRS-9") == 0);
	ok("emergency with digits only", ea7_mice_emergency("EA7JRS-9>363QRS:`(_fn\"Oj/", 25, src, sizeof(src)) == 1);
	ok("emergency, old data type", ea7_mice_emergency("EA7JRS-9>363QRS:'(_fn\"Oj/", 25, src, sizeof(src)) == 1);
	ok("off duty is not", ea7_mice_emergency("EA7JRS-9>S6SQRS:`(_fn\"Oj/", 25, src, sizeof(src)) == 0);
	ok("custom status is not", ea7_mice_emergency("EA7JRS-9>A63QRS:`(_fn\"Oj/", 25, src, sizeof(src)) == 0);
	ok("a position to APRS is not", ea7_mice_emergency("EA7JRS-9>APRS:!3631.80N/00617.00W>", 34, src, sizeof(src)) == 0);
	ok("a status text is not", ea7_mice_emergency("EA7JRS-9>363QRS:>hello there", 28, src, sizeof(src)) == 0);
	ok("short destination is not", ea7_mice_emergency("EA7JRS-9>363QR:`(_fn\"Oj/]", 25, src, sizeof(src)) == 0);
	ok("destination with SSID", ea7_mice_emergency("EA7JRS-9>363QRS-2,WIDE2-1:`(_fn\"Oj/", 35, src, sizeof(src)) == 1);
	ok("first notice", ea7_emergency_is_new("EA7JRS-9", 1000) == 1);
	ok("repeated within 10 min", ea7_emergency_is_new("EA7JRS-9", 1300) == 0);
	ok("another station", ea7_emergency_is_new("EA7XXX-9", 1300) == 1);
	ok("again after 10 min", ea7_emergency_is_new("EA7JRS-9", 1601) == 1);

	/* ---- callsigns and paths ---- */
	ok("callsigns", ea7_callsign_kind("EA7JRS") == 1 && ea7_callsign_kind("EA7JRS-10") == 1 && ea7_callsign_kind("EA7JRS-15") == 1);
	ok("bad callsigns", ea7_callsign_kind("EA7JRS-16") == 0 && ea7_callsign_kind("EA7JRSXX") == 0 && ea7_callsign_kind("EA") == 0 && ea7_callsign_kind("EA7JRS-") == 0 && ea7_callsign_kind("ABCDEF") == 0);
	ok("APRS-IS only callsign", ea7_callsign_kind("EA7JRS-WX") == 2);
	ok("path empty", ea7_path_advice("", &why) == 0);
	ok("path WIDE2-1", ea7_path_advice("WIDE2-1", &why) == 0);
	ok("path WIDE1-1", ea7_path_advice("WIDE1-1", &why) == 1);
	ok("path WIDE1-1,WIDE2-1", ea7_path_advice("WIDE1-1,WIDE2-1", &why) == 1);
	ok("path WIDE3-3", ea7_path_advice("WIDE3-3", &why) == 1);
	ok("path WIDE2-3", ea7_path_advice("WIDE2-3", &why) == 2);
	ok("path RELAY", ea7_path_advice("RELAY,WIDE", &why) == 2);
	ok("path too long", ea7_path_advice("WIDE1-1,WIDE2-2,EA7XX-1", &why) == 2);

	/* ---- configuration checker ---- */
	snprintf(conf, sizeof(conf), "mycall EA7JRS-10\nmyloc lat 3631.80N lon 00617.00W\n<aprsis>\n passcode %d\n server rotate.aprs2.net\n</aprsis>\n"
		GOOD_LOG GOOD_IF "<beacon>\n cycle-size 20m\n beacon symbol \"I&\" $myloc comment \"iGate\"\n</beacon>\n", pass);
	ok("a good iGate", check(dir, conf) == 0 && has("0 error(s), 0 warning(s), 0 note(s)"));

	ok("the example file", check(dir, "mycall  N0CALL-1\n<aprsis>\npasscode -1\nserver rotate.aprs2.net\n</aprsis>\n<logging>\nrflog /x\n</logging>\n<beacon>\n</beacon>\n") > 0
		&& has("mycall is still N0CALL-1") && has("passcode -1") && has("no beacon defined") && has("no <interface>"));
	ok("no mycall", check(dir, GOOD_LOG) > 0 && has("no 'mycall' line"));
	ok("bad mycall", check(dir, "mycall EA7JRS-16\n") > 0 && has("not a callsign"));
	ok("wrong passcode", check(dir, GOOD_HEAD "<aprsis>\n passcode 12345\n server x\n</aprsis>\n") > 0 && has("does not belong to EA7JRS-10"));
	snprintf(conf, sizeof(conf), "mycall EA7JRS-10\n<aprsis>\n login EA7XXX-1\n passcode %d\n</aprsis>\n", pass);
	ok("passcode of another login, no server", check(dir, conf) > 0 && has("does not belong to EA7XXX-1") && has("no 'server' line"));
	ok("heartbeat off", (check(dir, GOOD_HEAD "<aprsis>\n passcode -1\n server x\n heartbeat-timeout 0\n</aprsis>\n"), has("heartbeat-timeout 0")));
	ok("no rflog is a note", (check(dir, GOOD_HEAD), has("NOTE: no 'rflog'")));

	ok("example position", check(dir, GOOD_HEAD GOOD_IF "<beacon>\n beacon symbol \"R&\" lat \"0000.00N\" lon \"00000.00E\" comment \"Rx-only iGate\"\n</beacon>\n") > 0 && has("of the example"));
	ok("bad latitude", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&\" lat \"36.53N\" lon \"00617.00W\"\n</beacon>\n") > 0 && has("latitude '36.53N'"));
	ok("longitude with two digits", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&\" lat \"3631.80N\" lon \"0617.00W\"\n</beacon>\n") > 0 && has("longitude '0617.00W'"));
	ok("minutes above 59", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&\" lat \"3661.80N\" lon \"00617.00W\"\n</beacon>\n") > 0);
	ok("$myloc without myloc", check(dir, "mycall EA7JRS-10\n<beacon>\n beacon symbol \"R&\" $myloc\n</beacon>\n") > 0 && has("uses $myloc"));
	ok("symbol of three characters", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&x\" $myloc\n</beacon>\n") > 0 && has("two characters"));
	ok("beacon path", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&\" $myloc via WIDE3-3\n</beacon>\n") == 0 && has("WARNING: beacon path 'WIDE3-3'"));
	ok("beacon path wrong", check(dir, GOOD_HEAD "<beacon>\n beacon symbol \"R&\" $myloc via RELAY,WIDE\n</beacon>\n") > 0 && has("obsolete"));
	ok("beacon on two lines", check(dir, GOOD_HEAD GOOD_IF GOOD_LOG "<beacon>\n beacon symbol \"R&\" lat \"3631.80N\" \\\n   lon \"00617.00W\" comment \"x\"\n</beacon>\n") == 0 && !has("no position"));
	ok("raw beacon is left alone", check(dir, GOOD_HEAD GOOD_IF GOOD_LOG "<beacon>\n beacon raw \"!3631.80N/00617.00W#digi\"\n</beacon>\n") == 0);
	ok("short cycle", (check(dir, GOOD_HEAD "<beacon>\n cycle-size 5m\n beacon symbol \"R&\" $myloc\n</beacon>\n"), has("under 10 minutes")));
	ok("iGate symbol note", (check(dir, GOOD_HEAD GOOD_IS "<beacon>\n beacon symbol \"/-\" $myloc\n</beacon>\n"), has("an iGate usually shows")));

	ok("digipeater without tx-ok", check(dir, GOOD_HEAD "<interface>\n serial-device /dev/ttyUSB0 19200 8n1 KISS\n callsign $mycall\n</interface>\n"
		"<digipeater>\n transmitter $mycall\n <source>\n  source $mycall\n </source>\n</digipeater>\n") > 0 && has("no 'tx-ok true'"));
	ok("digipeater on an unknown radio", check(dir, GOOD_HEAD GOOD_IF "<digipeater>\n transmitter EA7XXX-1\n <source>\n  source $mycall\n </source>\n</digipeater>\n") > 0 && has("no <interface> has that callsign"));
	ok("digipeater without source", check(dir, GOOD_HEAD GOOD_IF "<digipeater>\n transmitter $mycall\n</digipeater>\n") > 0 && has("no <source>"));
	ok("a good digipeater", check(dir, GOOD_HEAD GOOD_IF GOOD_LOG "<digipeater>\n transmitter $mycall\n <source>\n  source $mycall\n  viscous-delay 5\n </source>\n</digipeater>\n"
		"<beacon>\n beacon symbol \"L#\" $myloc via WIDE2-1\n</beacon>\n") == 0 && has("0 warning(s), 0 note(s)"));
	ok("digipeater symbol note", (check(dir, GOOD_HEAD GOOD_IF GOOD_LOG "<digipeater>\n transmitter $mycall\n <source>\n  source $mycall\n </source>\n</digipeater>\n"
		"<beacon>\n beacon symbol \"R&\" $myloc\n</beacon>\n"), has("this station digipeats")));
	ok("viscous-delay", check(dir, GOOD_HEAD GOOD_IF "<digipeater>\n transmitter $mycall\n <source>\n  source $mycall\n  viscous-delay 30\n </source>\n</digipeater>\n") > 0 && has("viscous-delay 30"));
	ok("maxreq", (check(dir, GOOD_HEAD GOOD_IF "<digipeater>\n transmitter $mycall\n <wide>\n  maxreq 7\n </wide>\n <source>\n  source $mycall\n </source>\n</digipeater>\n"), has("maxreq 7")));
	ok("KISS ports", check(dir, GOOD_HEAD "<interface>\n serial-device /dev/ttyUSB0 19200 8n1 KISS\n <kiss-subif 0>\n  callsign EA7JRS-1\n  tx-ok true\n </kiss-subif>\n <kiss-subif 1>\n  callsign EA7JRS-2\n </kiss-subif>\n</interface>\n"
		"<digipeater>\n transmitter EA7JRS-2\n <source>\n  source EA7JRS-1\n </source>\n</digipeater>\n") > 0 && has("transmits on EA7JRS-2, but this interface has no 'tx-ok true'"));
	ok("interface with N0CALL", check(dir, GOOD_HEAD "<interface>\n ax25-device N0CALL-1\n</interface>\n") > 0 && has("would use the callsign N0CALL-1"));
	ok("comments and quotes", check(dir, "# mycall N0CALL-1\nmycall EA7JRS-10   # mine\n" GOOD_IF GOOD_LOG "<beacon>\n beacon symbol \"/#\" lat \"3631.80N\" lon \"00617.00W\" comment \"It's a #1 digi\"\n</beacon>\n") == 0);
	ok("missing file", ea7_cfgcheck("/nonexistent/aprx.conf", stdout) == 1);

	printf("%d checks, %d failed\n", total, fails);
	return fails ? 1 : 0;
}
