FLAGS := -Wall -Wextra
LIBS := `pkg-config --cflags dbus-1` `pkg-config --libs dbus-1`

compile:main.c
	gcc main.c -o andaman_cli ${FLAGS} ${LIBS}
