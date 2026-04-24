#include <stdint.h>
#include <stdlib.h> 
#include <elf.h>
#include "Utils.h"


// Return 1 if little endian , 2 if big endian
int system_endian(){
    unsigned int x=1;
    return *((unsigned char* )&x)==1 ? 1 : 2 ;
}

/*convert endian if be false , be is true if the system_endian is compataile with the file endian*/
uint16_t read16(uint16_t v, int be) {
    if (be) return v;
    return (v >> 8) | (v << 8);
}

/*convert endian if be false , be is true if the system_endian is compataile with the file endian*/
uint32_t read32(uint32_t v, int be) {
    if (be) return v;
    return ((v >> 24) & 0x000000FF) |
           ((v >> 8)  & 0x0000FF00) |
           ((v << 8)  & 0x00FF0000) |
           ((v << 24) & 0xFF000000);
}

int get_endian(Elf32_Ehdr *eh) {
    return eh->e_ident[EI_DATA];
}

void verif_fread(void *ptr, size_t size, size_t nmemb, FILE *stream, const char *error_msg) {
    if (size == 0 || nmemb == 0) return;

    size_t result = fread(ptr, size, nmemb, stream);
    
    if (result != nmemb) {
        fprintf(stderr, "Erreur : %s\n", error_msg);
        if (feof(stream)) {
            fprintf(stderr, "Fin de fichier (EOF) atteinte prématurément.\n");
        } else if (ferror(stream)) {
            perror("Erreur système lors de la lecture");
        }
        exit(EXIT_FAILURE);
    }
}
