ACLOCAL_AMFLAGS = -I m4

AM_CFLAGS=-Wall -Werror -g
AM_CFLAGS+=-D DEBUG
AM_CFLAGS+=-D WARNING
# Uncomment if performance when running with -DDEBUG is an issue
# Warning, if uncommented, issuing calls to debug functions during options
# parsing might result in debug flag incorrectly set to 0 for some files
#AM_CFLAGS+=-D CACHE_DEBUG_FLAG



SUBDIRS=
SUBDIRS+=. Examples_fusion

bin_PROGRAMS=
bin_PROGRAMS+=Options_and_debug_example Read Write


COMMON=debug.h debug.c util.h util.c Utils.h Utils.c


AFFICHE_LIB = source/affiche_entete.c source/affiche_entete.h \
              source/affiche_sections.c source/affiche_sections.h \
              source/affiche_table_sections.c source/affiche_table_sections.h \
              source/afficheTdS.c source/afficheTdS.h \
              source/affiche_reloc.c source/affiche_reloc.h
              
WRITE_LIB = $(AFFICHE_LIB) \
	    source/merge_sections.c source/merge_sections.h \ 
            source/merge_symbols.c source/merge_symbols.h \
            source/merge_reloc.c source/merge_reloc.h           
              
EXTRA_DIST=filtre.pl .gitignore
Options_and_debug_example_SOURCES=$(COMMON) Options_and_debug_example.c
Read_SOURCES = $(COMMON) $(AFFICHE_LIB) source/Read.c
Write_SOURCES = $(COMMON) $(WRITE_LIB) source/write_elf.c source/write_elf.h 

EXTRA_DIST+=

