#include <stdio.h>
#include <stdlib.h>
#include <dbus/dbus.h>
#include <string.h>
#include <stdint.h>
#include "dbus_handler.h"
#include "parsing.h"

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
void traverse_getall(DBusMessage *reply, device* dev){
  DBusMessageIter array; //the whole return array
  DBusMessageIter entry; //dict_entry
  DBusMessageIter fields; //contains string (key), then variant (value) in a list
  DBusMessageIter value; //finally, the actual value

  if (dbus_message_iter_init(reply, &array)) {
    dbus_message_iter_recurse(&array, &entry); //recurse into the dict_entry
    while (dbus_message_iter_get_arg_type(&entry) != DBUS_TYPE_INVALID) {
      dbus_message_iter_recurse(&entry, &fields); //recurse into fields (contains key and variant)

      //first element of fields is a string (key)
      char *key;
      dbus_message_iter_get_basic(&fields, &key);
      int address_check = strcmp(key, "Address");
      int name_check = strcmp(key, "Name");
      if(address_check && name_check) goto skip;

      //printf("key: %s - ", key);

      //second element of fields is a variant (value)
      dbus_message_iter_next(&fields);
      dbus_message_iter_recurse(&fields, &value);
      int type = dbus_message_iter_get_arg_type(&value);
      switch(type){
      case DBUS_TYPE_STRING:
        dbus_message_iter_get_basic(&value, &key);
        if(address_check == 0){dev->address=malloc(strlen(key));strcpy(dev->address, key);}
        else{dev->name=malloc(strlen(key));strcpy(dev->name, key);}
        //printf("%s\n", key);
        break;
      default:
        //printf("\n");
        break;
      }
      
    skip:
      dbus_message_iter_next(&entry);
    }
  }
}
