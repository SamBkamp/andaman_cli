FLAGS := -Wall -Wextra -ggdb
LIBS := `pkg-config --cflags dbus-1` `pkg-config --libs dbus-1`

compile:main.c dbus_handler.c parsing.c
	gcc main.c dbus_handler.c parsing.c -o andaman_cli ${FLAGS} ${LIBS}
