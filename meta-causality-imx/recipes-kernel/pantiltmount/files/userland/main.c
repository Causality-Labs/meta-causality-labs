// pantilt-test: simple read/write tests for /dev/pantilt_mount
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define DEVICE_PATH "/dev/pantilt-mount"

int main(void)
{
	char send_buf[] = "hello world";
	char recv_buf[32] = {0};
	ssize_t r;

	int fd = open(DEVICE_PATH, O_RDWR);
	if (fd < 0)
	{
		perror("open");
		return 1;
	}

	printf("opened %s, fd = %d\n", DEVICE_PATH, fd);

	// test 1
	r = write(fd, send_buf, strlen(send_buf));
	if (r < 0)
	{
		perror("write failed");
	}
	else
	{
		printf("wrote: \"%s\", bytes = %zd\n", send_buf, r);
	}

	r = read(fd, recv_buf, sizeof(recv_buf) - 1);
	if (r < 0)
	{
		perror("read failed");
	}
	else
	{
		printf("read back: \"%s\", bytes = %zd\n", recv_buf, r);
	}

	// test 2: write, then read only part of it, then read the rest
	r = write(fd, send_buf, strlen(send_buf));
	if (r < 0)
	{
		perror("write failed");
	}
	else
	{
		printf("wrote: \"%s\", bytes = %zd\n", send_buf, r);
	}

	memset(recv_buf, 0, sizeof(recv_buf));
	r = read(fd, recv_buf, 5);
	if (r < 0)
	{
		perror("partial read failed");
	}
	else
	{
		printf("partial read: \"%s\", bytes = %zd\n", recv_buf, r);
	}

	memset(recv_buf, 0, sizeof(recv_buf));
	r = read(fd, recv_buf, sizeof(recv_buf) - 1);
	if (r < 0)
	{
		perror("read rest failed");
	}
	else
	{
		printf("read rest: \"%s\", bytes = %zd\n", recv_buf, r);
	}

	close(fd);
	return 0;
}
