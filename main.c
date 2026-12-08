#include <stdio.h>
#include <stdlib.h>
#include <dbus/dbus.h>
#include <string.h>
#include <stdint.h>

//DBusMessage *dbus_message_new_method_call(
//    const char *bus_name,
//    const char *path,
//    const char *interface,
//    const char *method
//);


typedef struct{
  char* uuid;
  char* name;
}device;

void start_discovery(DBusConnection *connection){
  DBusError error;
  DBusMessage *msg = dbus_message_new_method_call("org.bluez",
                                                  "/org/bluez/hci0",
                                                  "org.bluez.Adapter1",
                                                  "StartDiscovery");
  if (!msg) {
    fprintf(stderr, "Failed to construct D-Bus message\n");
    return;
  }

  DBusMessage *reply = dbus_connection_send_with_reply_and_block(connection,
                                                                 msg,
                                                                 10000,
                                                                 &error);

  dbus_message_unref(msg);

  if (dbus_error_is_set(&error)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",
            error.name, error.message);
    dbus_error_free(&error);
    return;
  }

  if (reply)
    dbus_message_unref(reply);

  printf("Discovery started!\n");

}

//efficiency? no. A fish in sea
void parse_discover_xml(char *data, device *devices){
  char* location = (data+5); //+5 because the start of the xml has a random "node" in it
  char* end;
  long closing_xml_len = sizeof("/></node>");
  int dev_name_size = 21;
  uint8_t i = 0;

  //strips the preamble with all the other introspection data
  //delivers only the section with <node> and its data
  while(*location != 0){
    if(strncmp(location, "<node ", strlen("<node ")) == 0) break;
    location++;
  }
  end = location+strlen(location);
  //printf("%s\n", location);
  //extracts the UUIDs by finding opening quotes (")
  while(end - location > closing_xml_len && i < 10){
    for(; *location != '"' && *location != 0; location++){}
    devices[i].uuid = malloc((dev_name_size+1)*sizeof(char));
    strncpy(devices[i].uuid, ++location, dev_name_size);
    devices[i].uuid[dev_name_size] = 0;
    location+=(dev_name_size+1);
    i++;
  }

  devices[i].uuid = 0;

}


int main(void){
  DBusConnection *connection = NULL;
  DBusError error;
  device *devices = malloc(sizeof(device)*10);


  dbus_error_init(&error);
  connection = dbus_bus_get(DBUS_BUS_SYSTEM, &error);
  if(dbus_error_is_set(&error)) {
    fprintf(stderr, "DBUS ERROR: %s\n", error.message);
  }
  puts(dbus_bus_get_unique_name(connection));


  DBusMessage *msg = dbus_message_new_method_call("org.bluez",
                                                  "/org/bluez/hci0",
                                                  "org.freedesktop.DBus.Introspectable",
                                                  "Introspect");
  if (!msg) {
    fprintf(stderr, "Failed to construct D-Bus message\n");
    return 1;
  }

  DBusMessage *reply = dbus_connection_send_with_reply_and_block(connection,
                                                                 msg,
                                                                 10000,
                                                                 &error);
  if (dbus_error_is_set(&error)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",
            error.name, error.message);
    dbus_error_free(&error);
    return 1;
  }

  int type = dbus_message_get_type(reply);

  if (type == DBUS_MESSAGE_TYPE_ERROR) {
    printf("D-Bus error: %s\n",
           dbus_message_get_error_name(reply));
  }
  else if (type == DBUS_MESSAGE_TYPE_METHOD_RETURN) {
    char *data;
    if (!dbus_message_get_args(reply, &error, DBUS_TYPE_STRING, &data, DBUS_TYPE_INVALID)) {
      fprintf(stderr, "D-Bus error: %s: %s\n",error.name, error.message);
      dbus_error_free(&error);
      return 1;
    }
    parse_discover_xml(data, devices);
  }
  dbus_message_unref(reply);

  for(uint8_t i = 0; devices[i].uuid != NULL; i++){
    printf("%s\n", devices[i].uuid);
  }

  return 0;
}
