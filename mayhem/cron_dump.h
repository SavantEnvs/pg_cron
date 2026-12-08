/* Shared by the fuzz harness and the self-test: render a parsed entry canonically and
 * check invariants of the parsed bitmaps. */
#ifndef MAYHEM_CRON_DUMP_H
#define MAYHEM_CRON_DUMP_H
#include "postgres.h"
#include "cron.h"
#include <stddef.h>

static void dump_bits(FILE *out, const char *name, bitstr_t *bits, int count)
{
	fprintf(out, "%s=", name);
	for (int i = 0; i < count; i++)
		fputc(bit_test(bits, i) ? '1' : '0', out);
	fputc(' ', out);
}

/* The entry is calloc'd, so the padding bytes between the last bitmap (dow) and flags must
 * still be zero; a set one means the parser wrote past the end of a field's bitmap (e.g. the
 * pre-347e768676 bit_nset(e->dow, 0, 8) writing bit 8). ASan cannot see such an
 * intra-struct overflow. Spare bits *inside* a field's last byte are not checked: reversed
 * ranges ("11-7") legitimately-by-upstream set them via bit_nset without leaving the field. */
static void check_entry(entry *e)
{
	const unsigned char *p = (const unsigned char *) e;
	for (size_t off = offsetof(entry, dow) + sizeof(e->dow); off < offsetof(entry, flags); off++)
		if (p[off]) {
			fprintf(stderr, "parse_cron_entry wrote padding byte at offset %zu (past dow)\n", off);
			abort();
		}
}

static void dump_entry(FILE *out, entry *e)
{
	dump_bits(out, "min", e->minute, MINUTE_COUNT);
	dump_bits(out, "hr", e->hour, HOUR_COUNT);
	dump_bits(out, "dom", e->dom, DOM_COUNT);
	dump_bits(out, "mon", e->month, MONTH_COUNT);
	dump_bits(out, "dow", e->dow, DOW_COUNT);
	fprintf(out, "flags=0x%02x\n", e->flags);
}
#endif
