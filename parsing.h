#ifndef PARSING_H
#define PARSING_H

typedef struct{
  char* uuid;
  char* name;
  char* address;
}device;


void parse_discover_xml(char *data, device *devices);
void traverse_getall(DBusMessage *reply, device* dev);

#endif
