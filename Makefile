FLAGS := -Wall -Wextra
LIBS := `pkg-config --cflags dbus-1` `pkg-config --libs dbus-1`

compile:main.c dbus_handler.c
	gcc main.c dbus_handler.c -o andaman_cli ${FLAGS} ${LIBS}
