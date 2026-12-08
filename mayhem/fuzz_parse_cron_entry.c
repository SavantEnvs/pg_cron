/*
 * Fuzz pg_cron's cron schedule parser, parse_cron_entry() (src/entry.c, reading through the
 * in-memory get_char/unget_char/skip_comments of src/misc.c). This is the code every SQL
 * cron.schedule()/cron.alter_job() schedule string, and every row re-read from cron.job,
 * goes through (job_metadata.c:ParseSchedule).
 */
#include "cron_dump.h"
#include <stdint.h>

static volatile unsigned sink;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	/* parse_cron_entry takes a NUL-terminated C string (it calls strlen/strcpy). */
	char *buf = malloc(size + 1);
	if (!buf)
		return 0;
	memcpy(buf, data, size);
	buf[size] = '\0';

	entry *e = parse_cron_entry(buf);
	if (e) {
		check_entry(e);
		/* Read every bitmap back so bad writes are observed by the sanitizers. */
		unsigned acc = (unsigned) e->flags;
		for (int i = 0; i < MINUTE_COUNT; i++) acc += bit_test(e->minute, i) ? 1u : 0u;
		for (int i = 0; i < HOUR_COUNT; i++)   acc += bit_test(e->hour, i) ? 1u : 0u;
		for (int i = 0; i < DOM_COUNT; i++)    acc += bit_test(e->dom, i) ? 1u : 0u;
		for (int i = 0; i < MONTH_COUNT; i++)  acc += bit_test(e->month, i) ? 1u : 0u;
		for (int i = 0; i < DOW_COUNT; i++)    acc += bit_test(e->dow, i) ? 1u : 0u;
		sink = acc;
		free_entry(e);
	}
	free(buf);
	return 0;
}
