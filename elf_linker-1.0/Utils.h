#ifndef __UTILS_H__ 
#define __UTILS_H__

#include <stdio.h>

// Return 1 if little endian , 2 if big endian
int system_endian();

uint16_t read16(uint16_t v, int be);
uint32_t read32(uint32_t v, int be);
int get_endian(Elf32_Ehdr *eh);
void verif_fread(void *ptr, size_t size, size_t nmemb, FILE *stream, const char *error_msg);

#endif
