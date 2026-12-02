#include "enumeration.h"


/* Intersection de deux ensemble du meme type calculer surplace
  -A: premier ensemble (bitset de n mots),Modifie contient A ∩ B apres l appel
  -B=i_prime: second ens (bitset de n mots) ,non modifier;
  -n:nombre de mots de mot de deux bitsets (nb_word_obj pour des obj,nb_word_att pour les att)
  un elemnent k appartient a un ensemble ssi son bit k vaut 1.
  ex:A∩i' avec b=ctx->incident +i*nb_word_obj et n=nb_word_obj
     B∩D avec deux intent et n=nb_word_att*/
/*static void intersection(word *A,const word *i_prime,size_t n){
        for (size_t obj=0;obj<n;obj++){ /* concerve les objet qui ont l attribue i */
        /*        A[obj]=A[obj] & i_prime[obj];
            }
        
        }

/* VERIFIE si A est inclus dans B
  -A: premier ensemble (bitset de n mots)
  -B: second ens (bitset de n mots) 
  -n:nombre de mots de mot de deux bitsets (nb_word_obj pour des obj,nb_word_att pour les att)
  A est inclus dans B  ssi pour chaque element k de A tel que si le bit k vaut 1 dans A il le vaut aussi dans B ssi A &~B vaut 0 sur chaque mots
  Renvoi 1  si A inclut dans B 0 sinon
  condition:le bit de remplissage de A doit etre a zero
        
static int inclusion(const word *A,const word *B,size_t n){
    for(size_t mots =0;mots<n;mots++){
       if((A[mots] &~ B[mots])!=0){
        return 0;
       } 
    }
    return 1;
}  */  


/*Soit B un un ens d attribut la fonction renvoie l ens de tous les objet qui ont comme attribut tous les 
   les attribut de B  et c est B'*/
static word* derive_intent(const FormalContext *ctx,const word *intent ){
    word *extent=calloc(ctx->nb_word_obj,sizeof(word));
    
    if(extent==NULL){
        fprintf(stderr, "Erreur d allocation d extent dans derive_intent.\n");
        return NULL;
    }
    for (size_t g=0;g<ctx->nb_obj;g++){
        extent[g/WORD_BITS]|=UINT64_C(1)<<g%WORD_BITS;
    }

    for(size_t i=0;i<ctx->nb_att;i++){
        if ((intent[i/WORD_BITS] & (UINT64_C(1)<<(i%WORD_BITS)))!=0){
            intersection(extent,extent,ctx->incidence+i*ctx->nb_word_obj,ctx->nb_word_obj);
        }
    }
    return extent;

}


/* l extent passer a la fct doit avoir ces bit de remplissage a 0
   et la fct prent A=extent (a verifie) et retourne A'
   */
static word* derive_extent(const FormalContext *ctx,const word *extent ){
    word *intent;
    if(ctx->nb_att!=0){
        intent=calloc(ctx->nb_word_att,sizeof(word));/*aloue de la mem pour stocker les attribue representer par des mots binaire 
        le bit de position i vaut 0 si l attribut i n est pas commun*/
    }    
    else{
        intent=calloc(1,sizeof(word));/* on allue pour que enum_naive puisse lire intent[0] quand nb_att=0*/
    }

    if(intent==NULL){
        fprintf(stderr, "Erreur d allocation d intent dans derive_extent.\n");
        return NULL;
    }
    int V=1;

    /* on recupere les mots d attribut i et on regarde si extent inclus dans ces mots 
       si oui i est l un des attribut commun 
    */
    for(size_t i=0;i<ctx->nb_att;i++){
        V=1;
        /*for (size_t obj=0;obj<ctx->nb_word_obj;obj++){ on verifie chaque mot au cas on a plus de 64 objet 
            if (extent[obj] & ~ctx->incidence[i*ctx->nb_word_obj +obj]){  si extent[obj] n est pas inclus dans le mots d attibue i 
                V=0;
                break;
            }
        }*/
       V=inclusion(extent,ctx->incidence+i*ctx->nb_word_obj,ctx->nb_word_obj);
        if(V==1){
          intent[i/WORD_BITS]|=UINT64_C(1)<< i%WORD_BITS ; /* si V=1 alors extent est inclu dans le mots d attribut i donc
          i est un attribut commun*/
        }

    }
    return intent;    
}

/* rnevoi 1 si l ens est vide (ne contiet que 0 pour chaque mot) 0 sinon*/
/*static int test_vide(word *extent,size_t nb_mot){
    
    for(size_t i=0;i<nb_mot;i++){
        if(extent[i]!=0){
            return 0;
        }
    }
    return 1;
}*/

/* TODO : pour chaque B de 2^M, calculer B' puis B'' ; B est un intent ssi B'' = B.
   Ne garder que les concepts d'extent non vide. */

size_t enum_naive(const FormalContext *ctx, concept_cb cb, void *user)
{
    if(ctx->nb_att>63){
        fprintf(stderr, "Erreur nb_att trop grand calul trop long.\n");
        return 0;
    }
    word M=(word)1<<ctx->nb_att;
    size_t compt=0;
    for(word intent=0;intent<M;intent++){
        word *extent=derive_intent(ctx,&intent);
        if(extent!=NULL && test_vide(extent,ctx->nb_word_obj)!=1){

            word *extent_sec=derive_extent(ctx,extent);
            if(extent_sec!=NULL && *extent_sec==intent){
                compt+=1;
                Concept C;
                C.extent=extent;
                C.intent=&intent;
                cb(ctx,&C,user);
            }
            
            
            free(extent_sec); 
        }
        free(extent);
        
           
    }

    return compt;
}
