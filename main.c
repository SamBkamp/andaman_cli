#include <stdio.h>
#include <stdlib.h>
#include <dbus/dbus.h>
#include <string.h>
#include <stdint.h>
#include "dbus_handler.h"


typedef struct{
  char* uuid;
  char* name;
}device;

void start_discovery(dbus_data_t *data){
  char *arguments[2];
  method_call_data_t call_data = {
    .bus_name = "org.bluez",
    .path = "/org/bluez/hci0",
    .interface = "org.bluez.Adapter1",
    .method = "StartDiscovery",
    .arguments = arguments
  };
  arguments[0] = NULL;

  call_method(data, &call_data);

  dbus_message_unref(data->msg);
  dbus_message_unref(data->reply);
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


//recursive hell!!
void traverse_getall(DBusMessage *reply){
  DBusMessageIter array; //the whole return array
  DBusMessageIter entry; //dict_entry
  DBusMessageIter fields; //contains string (key), then variant (value) in a list
  DBusMessageIter value; //finally, the actual value

  if (dbus_message_iter_init(reply, &array)) {
    printf("return type: %c\n", dbus_message_iter_get_arg_type(&array));
    dbus_message_iter_recurse(&array, &entry); //recurse into the dict_entry
    while (dbus_message_iter_get_arg_type(&entry) != DBUS_TYPE_INVALID) {
      dbus_message_iter_recurse(&entry, &fields); //recurse into fields (contains key and variant)

      //first element of fields is a string (key)
      char *key;
      dbus_message_iter_get_basic(&fields, &key);
      printf("key: %s - ", key);

      //second element of fields is a variant (value)
      dbus_message_iter_next(&fields);
      dbus_message_iter_recurse(&fields, &value);
      int type = dbus_message_iter_get_arg_type(&value);
      switch(type){
      case DBUS_TYPE_STRING:
        dbus_message_iter_get_basic(&value, &key);
        printf("%s\n", key);
        break;
      default:
        printf("\n");
        break;
      }
      dbus_message_iter_next(&entry);
    }
  }
}


int main(void){
  device *devices = malloc(sizeof(device)*10);
  dbus_data_t data;
  char *arguments[2];
  int type;
  method_call_data_t call_data = {
    .bus_name = "org.bluez",
    .path = "/org/bluez/hci0",
    .interface = "org.freedesktop.DBus.Introspectable",
    .method = "Introspect",
    .arguments = arguments
  };


  arguments[0] = NULL;
  data.connection = NULL;

  dbus_error_init(&data.error);
  data.connection = dbus_bus_get(DBUS_BUS_SYSTEM, &data.error);
  if(dbus_error_is_set(&data.error)) {
    fprintf(stderr, "DBUS ERROR: %s\n", data.error.message);
  }
  puts(dbus_bus_get_unique_name(data.connection));


  if(call_method(&data, &call_data) != 0){
    fprintf(stderr, "couldn't call method\n");
    return 1;
  }

  type = dbus_message_get_type(data.reply);

  if (type == DBUS_MESSAGE_TYPE_ERROR) {
    printf("D-Bus error: %s\n",
           dbus_message_get_error_name(data.reply));
    return 1;
  }

  char *ret_data;
  if (!dbus_message_get_args(data.reply, &data.error,
                             DBUS_TYPE_STRING, &ret_data, DBUS_TYPE_INVALID)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",data.error.name, data.error.message);
    dbus_error_free(&data.error);
    return 1;
  }

  parse_discover_xml(ret_data, devices);
  dbus_message_unref(data.reply);

  for(uint8_t i = 0; devices[i].uuid != NULL; i++){
    printf("%s\n", devices[i].uuid);
  }


  char help[100];
  char *interface = "org.bluez.Device1";
  sprintf(help, "/org/bluez/hci0/%s", devices[1].uuid);

  printf("path is: %s\n", help);

  call_data.path = help;
  call_data.interface = "org.freedesktop.DBus.Properties";
  call_data.method = "GetAll";
  call_data.arguments[0] = interface;
  call_data.arguments[1] = NULL;

  if(call_method(&data, &call_data) != 0){
    fprintf(stderr, "couldn't call method\n");
    return 1;
  }

  traverse_getall(data.reply);

  dbus_message_unref(data.reply);

  return 0;
}
