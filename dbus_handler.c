#include <dbus/dbus.h>
#include <stdio.h>
#include "dbus_handler.h"


//DBusMessage *dbus_message_new_method_call(
//    const char *bus_name,
//    const char *path,
//    const char *interface,
//    const char *method
//);


int call_method(dbus_data_t *data){

  data->msg = dbus_message_new_method_call("org.bluez",
                                     "/org/bluez/hci0",
                                     "org.freedesktop.DBus.Introspectable",
                                     "Introspect");

  if (!data->msg) {
    fprintf(stderr, "Failed to construct D-Bus message\n");
    return 1;
  }

  data->reply = dbus_connection_send_with_reply_and_block(data->connection,
                                                    data->msg,
                                                    10000,
                                                    &data->error);

  if (dbus_error_is_set(&data->error)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",
            data->error.name, data->error.message);
    return 1;
  }

  return 0;
}
