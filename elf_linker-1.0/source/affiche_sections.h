#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <elf.h>
#include "affiche_table_sections.h"


int is_integer(const char *str);
int getsection(SectionTable s, const char* c, int be);
void print_bytes(SectionTable s, int index, int be);
int print_sections(SectionTable s, const char* nomfichier_ou_nombre , int be);
