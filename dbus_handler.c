#include <dbus/dbus.h>
#include <stdio.h>
#include "dbus_handler.h"


//DBusMessage *dbus_message_new_method_call(
//    const char *bus_name,
//    const char *path,
//    const char *interface,
//    const char *method
//);


int call_method(dbus_data_t* data, method_call_data_t* call_data){
  char **arguments = call_data->arguments; //local copy to prevent memory weirdness
  data->msg = dbus_message_new_method_call(call_data->bus_name,
                                     call_data->path,
                                     call_data->interface,
                                     call_data->method);

  if (!data->msg) {
    fprintf(stderr, "Failed to construct D-Bus message\n");
    return 1;
  }

  while(*arguments != NULL){
    dbus_message_append_args(data->msg,
                             DBUS_TYPE_STRING, arguments,
                             DBUS_TYPE_INVALID);
    arguments++;
  }

  data->reply = dbus_connection_send_with_reply_and_block(data->connection,
                                                    data->msg,
                                                    10,
                                                    &data->error);

  if (dbus_error_is_set(&data->error)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",
            data->error.name, data->error.message);
    return 1;
  }

  return 0;
}
