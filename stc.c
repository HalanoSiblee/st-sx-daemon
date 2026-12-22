/*
 * stc: minimal client for the st instaspawn daemon.
 * It links no X or font libraries (static when possible), so it starts
 * instantly even when those were evicted from memory. Falls back to st.
 * Usage: stc [directory]        (protocol must match patch/instaspawn.c)
 */
#define _GNU_SOURCE
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <unistd.h>

#define ISP_MAGIC 0x53544950u
#define ISP_SPAWN 5

int
main(int argc, char *argv[])
{
	struct { uint32_t magic, type, len; } msg = { ISP_MAGIC, ISP_SPAWN, 0 };
	struct { uint32_t magic; int32_t status; uint32_t warm; } reply;
	struct sockaddr_un addr = { .sun_family = AF_UNIX };
	struct timeval tv = { .tv_sec = 3 };
	const char *run = getenv("XDG_RUNTIME_DIR"), *dpy = getenv("DISPLAY"), *s;
	char cwd[PATH_MAX];
	uint32_t h = 2166136261u;
	int fd;

	if (argc > 1 ? !realpath(argv[1], cwd) : !getcwd(cwd, sizeof cwd))
		goto fallback;
	msg.len = strlen(cwd);
	for (s = (dpy && *dpy) ? dpy : "default"; *s; s++)
		h = (h ^ (unsigned char)*s) * 16777619u;
	snprintf(addr.sun_path, sizeof addr.sun_path, "%s/st-sx-%lu-%08lx.sock",
	         (run && *run) ? run : "/tmp", (unsigned long)getuid(), (unsigned long)h);
	if ((fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0)) < 0)
		goto fallback;
	setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
	if (connect(fd, (struct sockaddr *)&addr, sizeof addr) == 0 &&
	    send(fd, &msg, sizeof msg, MSG_NOSIGNAL) == sizeof msg &&
	    send(fd, cwd, msg.len, MSG_NOSIGNAL) == (ssize_t)msg.len &&
	    recv(fd, &reply, sizeof reply, MSG_WAITALL) == sizeof reply &&
	    reply.magic == ISP_MAGIC && reply.status == 0)
		return 0;
	close(fd);
fallback:
	if (argc > 1)
		execlp("st", "st", "-d", argv[1], (char *)NULL);
	else
		execlp("st", "st", (char *)NULL);
	perror("stc: st");
	return 1;
}
