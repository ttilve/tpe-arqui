#include <syscalls.h>

int main() {
	sys_clear_screen();
	sys_write(1, "hola desde el userland!\n", 24);
	sys_write(2, "esto sale por stderr\n", 21);

	char c;
	while (1) {
		if (sys_read(0, &c, 1) == 1)
			sys_write(1, &c, 1);
	}
	return 0;
}