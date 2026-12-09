#ifndef DBUS_HANDLER_H
#define DBUS_HANDLER_H

#include <dbus/dbus.h>

typedef struct{
  DBusConnection *connection;
  DBusMessage *msg;
  DBusMessage *reply;
  DBusError error;  
}dbus_data_t;

typedef struct{
  char* bus_name;
  char* path;
  char* interface;
  char* method;
  char** arguments;
}method_call_data_t;


int call_method(dbus_data_t* data, method_call_data_t* call_data);

#endif
