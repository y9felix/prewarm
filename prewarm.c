#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define BUF_SIZE 65536
#define DEFAULT_MIB 1024

static void
warm_file(const char *path, size_t *rem)
{
	char buf[BUF_SIZE];
	ssize_t n;
	size_t want;
	int fd;

	fd = open(path, O_RDONLY);
	if (fd < 0) {
		fprintf(stderr, "prewarm: %s: %s\n", path, strerror(errno));
		return;
	}
	(void)posix_fadvise(fd, 0, 0, POSIX_FADV_WILLNEED);
	while (*rem > 0) {
		want = *rem < sizeof(buf) ? *rem : sizeof(buf);
		n = read(fd, buf, want);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
			break;
		*rem -= (size_t)n;
	}
	close(fd);
}

static void
warm_path(const char *path, size_t *rem)
{
	char sub[PATH_MAX];
	struct dirent *ent;
	struct stat st;
	DIR *d;
	int len;

	if (*rem == 0)
		return;
	if (lstat(path, &st) < 0) {
		fprintf(stderr, "prewarm: %s: %s\n", path, strerror(errno));
		return;
	}
	if (S_ISREG(st.st_mode)) {
		warm_file(path, rem);
		return;
	}
	if (!S_ISDIR(st.st_mode))
		return;
	d = opendir(path);
	if (!d) {
		fprintf(stderr, "prewarm: %s: %s\n", path, strerror(errno));
		return;
	}
	while (*rem > 0 && (ent = readdir(d))) {
		if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0)
			continue;
		len = snprintf(sub, sizeof(sub), "%s/%s", path, ent->d_name);
		if (len < 0 || (size_t)len >= sizeof(sub))
			continue;
		warm_path(sub, rem);
	}
	closedir(d);
}

static int
parse_mib(const char *s, size_t *out)
{
	unsigned long long v;
	char *end;

	end = NULL;
	errno = 0;
	v = strtoull(s, &end, 10);
	if (errno != 0 || end == s || *end != '\0' || v == 0)
		return -1;
	if (v > SIZE_MAX / (1024UL * 1024UL))
		return -1;
	*out = (size_t)v * 1024UL * 1024UL;
	return 0;
}

int
main(int argc, char **argv)
{
	size_t rem;
	int opt;
	int i;

	rem = (size_t)DEFAULT_MIB * 1024UL * 1024UL;
	while ((opt = getopt(argc, argv, "m:")) >= 0) {
		if (opt != 'm') {
			fprintf(stderr, "usage: prewarm [-m max_mib] path ...\n");
			return 2;
		}
		if (parse_mib(optarg, &rem) < 0) {
			fprintf(stderr, "prewarm: invalid size: %s\n", optarg);
			return 2;
		}
	}
	if (optind >= argc) {
		fprintf(stderr, "usage: prewarm [-m max_mib] path ...\n");
		return 2;
	}
	for (i = optind; i < argc && rem > 0; i++)
		warm_path(argv[i], &rem);
	return 0;
}
