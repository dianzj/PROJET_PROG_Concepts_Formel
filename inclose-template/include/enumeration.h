#ifndef ENUMERATION_H
#define ENUMERATION_H

#include <stddef.h>

#include "context.h"

typedef struct {
    const word *extent; /* bitset d'objets    (words_per_att mots) */
    const word *intent; /* bitset d'attributs (words_per_obj mots) */
} Concept;

typedef struct{
    word *extent;
    size_t j;
} child;
/* Fonction de rappel appelée sur chaque concept énuméré.
   Attention : les bitsets pointés par c peuvent être réutilisés après le
   retour du callback ; il faut les copier pour les conserver. */
typedef void (*concept_cb)(const FormalContext *ctx, const Concept *c, void *user);

/* Intersection de deux ensemble du meme type calculer surplace
  -A: premier ensemble (bitset de n mots),Modifie contient A ∩ B apres l appel
  -B=i_prime: second ens (bitset de n mots) ,non modifier;
  -n:nombre de mots de mot de deux bitsets (nb_word_obj pour des obj,nb_word_att pour les att)
  un elemnent k appartient a un ensemble ssi son bit k vaut 1.
  ex:A∩i' avec b=ctx->incident +i*nb_word_obj et n=nb_word_obj
     B∩D avec deux intent et n=nb_word_att*/
static inline void intersection(word *C,const word *A,const word *i_prime,size_t n){
        for (size_t obj=0;obj<n;obj++){ /* concerve les objet qui ont l attribue i */
                C[obj]=A[obj] & i_prime[obj];
            }
        
        }

/* VERIFIE si A est inclus dans B
  -A: premier ensemble (bitset de n mots)
  -B: second ens (bitset de n mots) 
  -n:nombre de mots de mot de deux bitsets (nb_word_obj pour des obj,nb_word_att pour les att)
  A est inclus dans B  ssi pour chaque element k de A tel que si le bit k vaut 1 dans A il le vaut aussi dans B ssi A &~B vaut 0 sur chaque mots
  Renvoi 1  si A inclut dans B 0 sinon
  condition:le bit de remplissage de A doit etre a zero
  */      
static inline int inclusion(const word *A,const word *B,size_t n){
    for(size_t mots =0;mots<n;mots++){
       if((A[mots] &~ B[mots])!=0){
        return 0;
       } 
    }
    return 1;
}    

static inline int test_vide(word *extent,size_t nb_mot){
    
    for(size_t i=0;i<nb_mot;i++){
        if(extent[i]!=0){
            return 0;
        }
    }
    return 1;
}

/* Chaque fonction retourne le nombre de concepts énumérés (extent non vide). */

/* Algorithme naïf (oracle), pour nb_att petit (m <= 20 en pratique). */
size_t enum_naive(const FormalContext *ctx, concept_cb cb, void *user);

/* In-Close, allocations dynamiques à chaque niveau de récursion. */
size_t enum_inclose(const FormalContext *ctx, concept_cb cb, void *user);

/* In-Close avec une arena (pile mémoire) allouée une seule fois. */
size_t enum_inclose_arena(const FormalContext *ctx, concept_cb cb, void *user);

#endif /* ENUMERATION_H */
