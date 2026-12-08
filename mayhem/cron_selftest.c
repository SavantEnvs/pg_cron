/*
 * Known-answer test for parse_cron_entry: reads one schedule per line from argv[1] and prints
 * "<schedule> => <bitmaps/flags>" or "<schedule> => NULL"; test.sh diffs this against the
 * golden file mayhem/selftest/expected.txt.
 */
#include "cron_dump.h"

int main(int argc, char **argv)
{
	if (argc != 2) {
		fprintf(stderr, "usage: %s schedules.txt\n", argv[0]);
		return 2;
	}
	FILE *in = fopen(argv[1], "r");
	if (!in) {
		perror(argv[1]);
		return 2;
	}
	char line[2048];
	while (fgets(line, sizeof(line), in)) {
		line[strcspn(line, "\n")] = '\0';
		printf("%s => ", line);
		entry *e = parse_cron_entry(line);
		if (!e) {
			printf("NULL\n");
			continue;
		}
		check_entry(e);
		dump_entry(stdout, e);
		free_entry(e);
	}
	fclose(in);
	return 0;
}
