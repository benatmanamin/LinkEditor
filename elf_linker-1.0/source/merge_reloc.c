#include <stdio.h>
#include <stdlib.h>
#include <elf.h>
#include <string.h>

#include "affiche_entete.h"
#include "affiche_table_sections.h"
#include "affiche_sections.h"
#include "afficheTdS.h"
#include "affiche_reloc.h"
#include "merge_sections.h"
#include "merge_symbols.h"
#include "Utils.h"


/**
 * FONCTION : mergeRelocations
 * Fusionne une table de réimplantation (ex: .rel.text) du Fichier 1 avec celle du Fichier 2.
 * Elle corrige les index des symboles, les offsets et les addends .
 */
Relocations mergeRelocations(
    Relocations r1, Relocations r2, 
     SymbolsTable sym2, int offsetAdj, 
     char* content,int be
) {
    // Récupération des mappings d'index générés lors de la fusion des symboles (Etape 7)

    extern int* sym_mapping1;
    extern int* sym_mapping2;

    Relocations out;
    out.nbRel = r1.nbRel + r2.nbRel;
    // Allocation de l'espace mem pour la table fusionnée
    out.rel = (out.nbRel > 0) ? calloc(out.nbRel, sizeof(Elf32_Rel)) : NULL;
    if (!out.rel && out.nbRel <= 0){
        perror("echec allocation output.rel dans merge_reloc\n");
        exit(EXIT_FAILURE);
    }
    // On conserve le nom de la section (ex: .rel.text)
    out.name_reloc = (r1.rel) ? r1.name_reloc : r2.name_reloc;
     
    // Fichier 1
    if (r1.rel) {
        for (int i = 0; i < r1.nbRel; i++) {
            Elf32_Rel r = r1.rel[i];
            // Mise à jour de l'index du symbole via sym_mapping1
            int newIdx = sym_mapping1[ELF32_R_SYM(read32(r.r_info, be))];
            int type = ELF32_R_TYPE(read32(r.r_info, be));

            // On reconstruit r_info avec le nouvel index
            r.r_info = read32(ELF32_R_INFO(newIdx,type),be);
            out.rel[i] = r; //L'offset ne change pas (car Fichier 1 est en tete)
        }
    }

    // Fichier 2 
    if (r2.rel) {
        for (int i = 0; i < r2.nbRel; i++) {
            Elf32_Rel r = r2.rel[i];
            int oldIdx = ELF32_R_SYM(read32(r.r_info, be));
            int old_offset = read32(r.r_offset, be);

            // correction de l'offset : on décale l'adresse de modification
            // pour tenir compte de la taille du code du Fichier 1 placé avant.
            r.r_offset = read32(old_offset + offsetAdj, be);

            //correction de l'index du symbole via sym_mapping2
            int newIdx = sym_mapping2[oldIdx];
            int type = ELF32_R_TYPE(read32(r.r_info, be));
            r.r_info = read32(ELF32_R_INFO(newIdx,type),be);

            // correction de l'Addend
            // indispensable pour les symboles locaux (STT_SECTION) car l'addend est dans le code.
            if (content != NULL && ELF32_ST_TYPE(sym2.symbols[oldIdx].st_info) == STT_SECTION) {
                // On va lire directement dans le buffer de données du Fichier 2
                uint32_t *addend = (uint32_t *)(content +offsetAdj +old_offset);
                int val = read32(*addend, be);

                // Cas ARM : On ajuste la valeur selon le type de réimplantation
                if (type == R_ARM_ABS32) {
                    val += offsetAdj;  //adresse absolue : décalage simple
                } 
                else if (type == R_ARM_CALL || type == R_ARM_JUMP24) {
                    // On doit diviser l'offset par 4 avant de l'ajouter.
                    val += (offsetAdj/4);
                }
                *addend = read32(val, be);
            }
            //on place ces réimplantations à la suite de celles du Fichier 1
            out.rel[r1.nbRel+i] = r;

        }
    }
    return out;
}


/*
 * FONCTION : mergeRelocationsTable
 * parcourt avec 2 boucles imbriques les sections pour identifier les paires de tables .rel à fusionner.
 */
RelocationTable mergeRelocationsTable(
    RelocationTable relTab1, RelocationTable relTab2, 
    SectionTable sections, SectionTable sections1,SectionTable sections2, 
    SymbolsTable sym2 ,int be
) {
    extern int* sym_mapping1;
    extern int* sym_mapping2;
    Relocations relNull; relNull.rel = NULL; relNull.nbRel=0;

    RelocationTable relTab;
    relTab.capacity=relTab1.size+relTab2.size;
    relTab.size=0;
    relTab.relocations=malloc(sizeof(Relocations)*relTab.capacity);
    if (!relTab.relocations){
        perror("echec malloc reltab.relocations \n");
        exit(EXIT_FAILURE);
    }

    //première boucle on traite toutes les tables présentes dans le Fichier 1
    for (int i = 0; i < relTab1.size; i++)
    {   
        Relocations r1 = relTab1.relocations[i];
        char* name = r1.name_reloc;
        int j = 0;
        // On cherche la table de meme nom dans le Fichier 2
        for (; j < relTab2.size; j++)
        {
            Relocations r2 = relTab2.relocations[j];
            if(strcmp(name,r2.name_reloc)==0){
                // On récupère l'offset d'ajustement (taille de la section cible dans F1)
                int rel1_idx = get_section_idx(sections1,name,be);
                int sec1_idx = read32(sections1.headers[rel1_idx].sh_info,be);
                int offsetAdj = read32(sections1.headers[sec1_idx].sh_size,be);

                // On récupère le contenu de la section du Fichier 2 
                int rel_idx = get_section_idx(sections,name,be);
                int sec_idx = read32(sections.headers[rel_idx].sh_info,be);
                char* content = sections.content[sec_idx];

                // Appel de la fusion avec tous les paramètres de correction
                relTab.relocations[relTab.size++]=mergeRelocations(r1,r2,sym2,offsetAdj,content,be);
                break;

            }

        }

        // le cas ou la table n'existe que dans le Fichier 1
        if(j==relTab2.size){
            relTab.relocations[relTab.size++]=mergeRelocations(r1,relNull,sym2,0,NULL,be);
        }
        
    }

    // la deuxième boucle : on traite les tables qui n'existent QUE dans le Fichier 2 
    for (int j=0; j < relTab2.size; j++)
    {
        Relocations r2 = relTab2.relocations[j];
        char* name = r2.name_reloc;
        int i = 0;
        // Vérification si cette table a déjà été traitée lors de la Boucle A
        for (; i < relTab.size; i++)
        {
            if(strcmp(r2.name_reloc,relTab.relocations[i].name_reloc)==0)
            break;
        }
        if(i==relTab.size){
            // meme si r1 n'existe pas, on doit décaler r2 si la section cible existe dans f1
            int rel2_idx = get_section_idx(sections2,name,be);
            int sec2_idx = read32(sections2.headers[rel2_idx].sh_info,be);
            char* sec_name = get_section_name(sections2,sec2_idx,be);
            int sec1_idx  = get_section_idx(sections1,sec_name,be);
            int offsetAdj = read32(sections1.headers[sec1_idx].sh_size,be);
            int rel_idx = get_section_idx(sections,name,be);
            int sec_idx = read32(sections.headers[rel_idx].sh_info,be);
            char* content = sections.content[sec_idx];
            relTab.relocations[relTab.size++]=mergeRelocations(relNull,r2,sym2,offsetAdj,content,be);
        }
    }
    
    //content copy
    // on transfere les données fusionnées dans la structure de sections globale
    for (int i = 0; i < relTab.size; i++)
    {
        int sec_idx=get_section_idx(sections,relTab.relocations[i].name_reloc,be);
        int size=relTab.relocations[i].nbRel*sizeof(Elf32_Rel);
        sections.content[sec_idx]=malloc(size);
        memcpy(sections.content[sec_idx],relTab.relocations[i].rel,size);
    }

    return relTab;


}



void free_reloc(RelocationTable *r){
    r->capacity = 0;
    for (int i=0; i<r->size; i++){
        if (r->relocations[i].rel)
        free(r->relocations[i].rel);
    }
    r->size = 0;
    if (r->relocations && r->size >0) free(r->relocations);
}

