// Clon virtual del "GO-Super Gamepad" de la R36S via uinput (mismo bus/vendor/product/version
// y mismos botones/ejes -> SDL calcula el mismo GUID y aplica el mismo mapeo de ArkOS).
// Sirve para probar gptokeyb + juego sin tocar la consola.
// Compilar: gcc -O1 padclone.c -o padclone
// Uso (root): ./padclone "sleep 5" "press a" "hold right 1500" "press b"
// Botones: a=0x131(b1) b=0x130(b0) x=0x133 y=0x134 up/down/left/right=0x220..0x223 select=0x2c0 start=0x2c1
#include <linux/uinput.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int fd;
static const int KEYS[] = { 0x130,0x131,0x133,0x134,0x136,0x137,0x138,0x139,0x220,0x221,0x222,0x223,0x2c0,0x2c1,0x2c2,0x2c3,0x2c4 };

static void emit(int type, int code, int val)
{
	struct input_event ie; memset(&ie, 0, sizeof(ie));
	ie.type = type; ie.code = code; ie.value = val;
	if (write(fd, &ie, sizeof(ie)) < 0) perror("write");
}
static void syn(void) { emit(EV_SYN, SYN_REPORT, 0); }

static int code_of(const char* n)
{
	if (!strcmp(n,"a")) return 0x131; if (!strcmp(n,"b")) return 0x130;
	if (!strcmp(n,"x")) return 0x133; if (!strcmp(n,"y")) return 0x134;
	if (!strcmp(n,"up")) return 0x220; if (!strcmp(n,"down")) return 0x221;
	if (!strcmp(n,"left")) return 0x222; if (!strcmp(n,"right")) return 0x223;
	if (!strcmp(n,"select")) return 0x2c0; if (!strcmp(n,"start")) return 0x2c1;
	if (!strcmp(n,"l1")) return 0x136; if (!strcmp(n,"r1")) return 0x137;
	if (!strcmp(n,"l2")) return 0x138; if (!strcmp(n,"r2")) return 0x139;
	if (!strcmp(n,"l3")) return 0x2c2; if (!strcmp(n,"r3")) return 0x2c3;
	return strtol(n, NULL, 0);
}

int main(int argc, char** argv)
{
	int real = open("/dev/input/event2", O_RDONLY); // copiar rangos de ejes del control real
	fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
	if (fd < 0) { perror("open /dev/uinput"); return 1; }

	struct uinput_user_dev ud; memset(&ud, 0, sizeof(ud));
	strcpy(ud.name, "GO-Super Gamepad");
	ud.id.bustype = 0x19; ud.id.vendor = 0x484b; ud.id.product = 0x1100; ud.id.version = 0x0100;

	ioctl(fd, UI_SET_EVBIT, EV_KEY);
	for (unsigned i = 0; i < sizeof(KEYS)/sizeof(KEYS[0]); i++) ioctl(fd, UI_SET_KEYBIT, KEYS[i]);
	ioctl(fd, UI_SET_EVBIT, EV_ABS);
	const int AXES[] = { ABS_X, ABS_Y, ABS_RX, ABS_RY };
	for (int i = 0; i < 4; i++)
	{
		ioctl(fd, UI_SET_ABSBIT, AXES[i]);
		struct input_absinfo ai; memset(&ai, 0, sizeof(ai)); ai.minimum = -1800; ai.maximum = 1800; ai.flat = 32;
		if (real >= 0) ioctl(real, EVIOCGABS(AXES[i]), &ai);
		ud.absmin[AXES[i]] = ai.minimum; ud.absmax[AXES[i]] = ai.maximum; ud.absflat[AXES[i]] = ai.flat; ud.absfuzz[AXES[i]] = ai.fuzz;
	}
	if (real >= 0) close(real);

	if (write(fd, &ud, sizeof(ud)) != sizeof(ud)) { perror("write uinput_user_dev"); return 1; }
	if (ioctl(fd, UI_DEV_CREATE) < 0) { perror("UI_DEV_CREATE"); return 1; }
	sleep(1);

	for (int i = 1; i < argc; i++)
	{
		char cmd[32] = {0}, name[32] = {0}; int ms = 0;
		sscanf(argv[i], "%31s %31s %d", cmd, name, &ms);
		printf("pad: %s\n", argv[i]); fflush(stdout);
		if (!strcmp(cmd, "sleep")) sleep(atoi(name));
		else if (!strcmp(cmd, "press")) { int c = code_of(name); emit(EV_KEY, c, 1); syn(); usleep(120000); emit(EV_KEY, c, 0); syn(); }
		else if (!strcmp(cmd, "axis")) { // axis <x|y|rx|ry> <valor> <ms>
			int ax = !strcmp(name,"x")?ABS_X:!strcmp(name,"y")?ABS_Y:!strcmp(name,"rx")?ABS_RX:ABS_RY; int val=0, dur=0;
			sscanf(argv[i], "%*s %*s %d %d", &val, &dur);
			emit(EV_ABS, ax, val); syn(); usleep(dur * 1000); emit(EV_ABS, ax, 0); syn(); }
		else if (!strcmp(cmd, "down")) { emit(EV_KEY, code_of(name), 1); syn(); } // down/up: combinaciones (Select+Start)
		else if (!strcmp(cmd, "up"))   { emit(EV_KEY, code_of(name), 0); syn(); }
		else if (!strcmp(cmd, "hold"))  { int c = code_of(name); emit(EV_KEY, c, 1); syn(); usleep(ms * 1000); emit(EV_KEY, c, 0); syn(); }
		usleep(150000);
	}
	sleep(1);
	ioctl(fd, UI_DEV_DESTROY);
	close(fd);
	return 0;
}
