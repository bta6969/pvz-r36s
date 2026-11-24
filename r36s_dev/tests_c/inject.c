// Inyector de entrada via uinput (mouse relativo + teclas) para probar el juego sin tocar la consola.
// Compilar: gcc -O1 inject.c -o inject      Uso (root): ./inject "sleep 60" "move 200 150" "click" "down" "move 50 0" "up" "key esc"
#include <linux/uinput.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fd;

static void emit(int type, int code, int val)
{
	struct input_event ie;
	memset(&ie, 0, sizeof(ie));
	ie.type = type; ie.code = code; ie.value = val;
	write(fd, &ie, sizeof(ie));
}

static void syn(void) { emit(EV_SYN, SYN_REPORT, 0); }

static void move(int dx, int dy)
{
	// en pasos chicos para que SDL lo vea como movimiento continuo
	int steps = 20;
	for (int i = 0; i < steps; i++)
	{
		emit(EV_REL, REL_X, dx / steps);
		emit(EV_REL, REL_Y, dy / steps);
		syn();
		usleep(10000);
	}
}

static int keycode(const char* name)
{
	if (!strcmp(name, "esc")) return KEY_ESC;
	if (!strcmp(name, "enter")) return KEY_ENTER;
	if (!strcmp(name, "space")) return KEY_SPACE;
	return KEY_ESC;
}

int main(int argc, char** argv)
{
	fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if (fd < 0) { perror("open /dev/uinput"); return 1; }
	ioctl(fd, UI_SET_EVBIT, EV_KEY);
	ioctl(fd, UI_SET_KEYBIT, BTN_LEFT);
	ioctl(fd, UI_SET_KEYBIT, BTN_RIGHT);
	ioctl(fd, UI_SET_KEYBIT, KEY_ESC);
	ioctl(fd, UI_SET_KEYBIT, KEY_ENTER);
	ioctl(fd, UI_SET_KEYBIT, KEY_SPACE);
	ioctl(fd, UI_SET_EVBIT, EV_REL);
	ioctl(fd, UI_SET_RELBIT, REL_X);
	ioctl(fd, UI_SET_RELBIT, REL_Y);

	// Kernel 4.4 (R36S) no tiene UI_DEV_SETUP: usar uinput_user_dev (API clasica)
	struct uinput_user_dev ud;
	memset(&ud, 0, sizeof(ud));
	ud.id.bustype = BUS_USB; ud.id.vendor = 0x1234; ud.id.product = 0x5678; ud.id.version = 1;
	strcpy(ud.name, "pvz-test-injector");
	if (write(fd, &ud, sizeof(ud)) != sizeof(ud)) { perror("write uinput_user_dev"); return 1; }
	if (ioctl(fd, UI_DEV_CREATE) < 0) { perror("UI_DEV_CREATE"); return 1; }
	sleep(1);

	for (int i = 1; i < argc; i++)
	{
		char cmd[32] = {0}; int a = 0, b = 0; char key[32] = {0};
		sscanf(argv[i], "%31s", cmd);
		printf("inject: %s\n", argv[i]); fflush(stdout);
		if (!strcmp(cmd, "sleep")) { sscanf(argv[i], "%*s %d", &a); sleep(a); }
		else if (!strcmp(cmd, "move")) { sscanf(argv[i], "%*s %d %d", &a, &b); move(a, b); }
		else if (!strcmp(cmd, "click")) { emit(EV_KEY, BTN_LEFT, 1); syn(); usleep(80000); emit(EV_KEY, BTN_LEFT, 0); syn(); }
		else if (!strcmp(cmd, "down")) { emit(EV_KEY, BTN_LEFT, 1); syn(); }
		else if (!strcmp(cmd, "up")) { emit(EV_KEY, BTN_LEFT, 0); syn(); }
		else if (!strcmp(cmd, "key")) { sscanf(argv[i], "%*s %31s", key); emit(EV_KEY, keycode(key), 1); syn(); usleep(80000); emit(EV_KEY, keycode(key), 0); syn(); }
		usleep(100000);
	}
	sleep(1);
	ioctl(fd, UI_DEV_DESTROY);
	close(fd);
	return 0;
}
