#include <stdio.h>
#include <stdlib.h>
#include <dbus/dbus.h>
#include <string.h>
#include <stdint.h>
#include "dbus_handler.h"
#include "parsing.h"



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


void connect_to_dbus(dbus_data_t *data){
  dbus_error_init(&data->error);
  data->connection = dbus_bus_get(DBUS_BUS_SYSTEM, &data->error);
  if(dbus_error_is_set(&data->error)) {
    fprintf(stderr, "DBUS ERROR: %s\n", data->error.message);
  }
  puts(dbus_bus_get_unique_name(data->connection));
}


int discover_devices(dbus_data_t *data, device* devices){
  char *ret_data;
  int type;
  char *arguments[] = {NULL, NULL};
  method_call_data_t call_data = {
    .bus_name = "org.bluez",
    .path = "/org/bluez/hci0",
    .interface = "org.freedesktop.DBus.Introspectable",
    .method = "Introspect",
    .arguments = arguments
  };
  //call introspection method to see discovered devices
  if(call_method(data, &call_data) != 0){
    fprintf(stderr, "couldn't call method\n");
    return 1;
  }

  //extract actual response
  type = dbus_message_get_type(data->reply);
  if (type == DBUS_MESSAGE_TYPE_ERROR) {
    printf("D-Bus error: %s\n",
           dbus_message_get_error_name(data->reply));
    return 1;
  }
  if (!dbus_message_get_args(data->reply, &data->error,
                             DBUS_TYPE_STRING, &ret_data, DBUS_TYPE_INVALID)) {
    fprintf(stderr, "D-Bus error: %s: %s\n",data->error.name, data->error.message);
    dbus_error_free(&data->error);
    return 1;
  }
  //parse the chaos
  parse_discover_xml(ret_data, devices);
  dbus_message_unref(data->reply);
  dbus_message_unref(data->msg);

  return 0;
}

int device_selection(dbus_data_t *data, device *devices, device **selected_device){
  char in_string[5];
  uint8_t sel_dev_idx = 0;
  char help[1024];
  char **arguments = malloc(sizeof(char*) * 2);
  method_call_data_t call_data = {
    .bus_name = "org.bluez",
    .path = help,
    .interface = "org.freedesktop.DBus.Properties",
    .method = "GetAll",
    .arguments = arguments
  };
  //print devices
  for(uint8_t i = 0; devices[i].uuid != NULL; i++){

    //get properties from devices
    snprintf(help, 1023, "/org/bluez/hci0/%s", devices[i].uuid);
    call_data.arguments[0] = "org.bluez.Device1";
    call_data.arguments[1] = NULL;

    if(call_method(data, &call_data) != 0){
      fprintf(stderr, "couldn't call method\n");
      return 1;
    }

    //parse response
    traverse_getall(data->reply, &devices[i]);
    dbus_message_unref(data->msg);
    dbus_message_unref(data->reply);
    printf("[%d] %s\t%s\t%s\n", i, devices[i].uuid, devices[i].address, devices[i].name);
  }

  printf("Select Device: ");
  fgets(in_string, 5, stdin);
  sscanf(in_string, "%hhu", &sel_dev_idx);
  *selected_device = &devices[sel_dev_idx];
  return 0;
}

int main(void){
  device *devices = malloc(sizeof(device)*10);
  device *selected_device = NULL;
  dbus_data_t data;
  char **arguments = malloc(sizeof(char*) * 2);
  arguments[0] = NULL;
  data.connection = NULL;

  connect_to_dbus(&data);
  if(discover_devices(&data, devices) > 0) return 1;
  if(device_selection(&data, devices, &selected_device) > 0) return 1;

  printf("[%s]> ", selected_device->name);
   
  return 0;
}
