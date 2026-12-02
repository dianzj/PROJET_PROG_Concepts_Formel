#include "enumeration.h"
static void liberer_enfant(child *enfant,size_t debut,size_t nb_enfant,word *C){
    free(C);
    for(size_t i=debut;i<nb_enfant;i++){
        free(enfant[i].extent);

    }
    free(enfant);
}


/* InClose : partie récursive de l'algorithme In-Close.

   Paramètres :
   - A     : extent du concept courant (bitset de nb_word_obj mots), déjà correct ;
   - B     : intent en construction (bitset de nb_word_att mots).
             À l'entrée, il ne contient que les attributs < y, hérités du parent.
             La boucle y ajoute ceux >= y : B est MODIFIÉ ;
   - y     : premier attribut à examiner ;
   - compt : compteur de concepts, augmenté de 1 à chaque concept produit ;
   - cb, user : callback appelé sur chaque concept, et sa donnée.

   Déroulement :
   1. pour chaque attribut j >= y, on calcule C = A ∩ j′ :
      - si A ⊆ j′ (c'est-à-dire C == A), j appartient à l'intent : on l'ajoute à B ;
      - sinon, si C est non vide et canonique, (C, j) devient un enfant ;
   2. on produit le concept (A, B), maintenant complet ;
   3. pour chaque enfant (C, j), on appelle InClose(C, (B ∩ [0, j-1]) ∪ {j}, j+1).

   Mémoire : chaque enfant possède son propre extent, que cette fonction libère
   après l'appel récursif de l'enfant. A et B appartiennent à l'appelant :
   ils ne sont pas libérés ici.

   Renvoie 0 si tout s'est bien passé, -1 en cas d'échec d'allocation
   (tout ce qui a été alloué ici est alors libéré). */
//retourne -1 si erreur 0 sinon
static int  InClose(const FormalContext *ctx,word * A,word *B,size_t y,size_t *compt, concept_cb cb, void *user){
    
    size_t nb_word_obj=ctx->nb_word_obj;
    size_t nb_att=ctx->nb_att;
    //size_t nb_word_att=ctx->nb_word_att;
     /* Tableau des enfants : au plus un par attribut j, de y à nb_att-1.
       Si y == nb_att, on demande 0 élément : NULL n'est alors pas une erreur. */
    child *enfant=calloc(nb_att-y,sizeof(child));
    if(enfant==NULL && nb_att-y!=0){
        
        fprintf(stderr,"ERRUER allocation enfant dans Inclose\n");
        return -1;
    }
    size_t nb_enfant=0; // nb d enfant reellement ajouter
    
    // Tampon dans lequel on calcul C=A inter j' pour l attribut courant
    word *C=calloc(nb_word_obj,sizeof(word));
    if(C==NULL){
        liberer_enfant(enfant,0,0,C);/*aucun enfant encore:libere tableau*/
        fprintf(stderr,"ERREUR allocation de C dans InClose\n");
        return -1;
    }
    // attribut j>=y
    for(size_t j=y;j<ctx->nb_att;j++){
        /* C=A inter j':les objet de A qui ont l attibut j.
            la collone j' commence a l incidence+j*nb_word_obj*/

        intersection(C,A,ctx->incidence+j*nb_word_obj,nb_word_obj);

        if (inclusion(A,ctx->incidence+j*nb_word_obj,nb_word_obj)){
            /* ca C==A :tous les objet de A ont l attribut j(A inclu j')
                donc j appartient a l intent du concept courant*/
            B[j/WORD_BITS]|=UINT64_C(1)<< (j%WORD_BITS); //j appartient a lintent du concept
        }
        int bl=Est_Canonique(ctx,C,B,j);
        if(bl==-1){
            
        }
        else if(test_vide(C,nb_word_obj)!=1 && Est_Canonique(ctx,C,B,j) ){
            /* cas C!=A,C non vide et canonique : C est l extent d un nouveau concept ,que l
                on traite apres la boucle*/
            enfant[nb_enfant].extent=C;/* l enfant garde ce tableau*/
            enfant[nb_enfant].j=j;
            nb_enfant+=1;
            /*Nouv tampon pour les attribut suivant :l ancien appartient desormais a l enfant*/
            C=calloc(nb_word_obj,sizeof(word));
            if(C==NULL){
                liberer_enfant(enfant,0,nb_enfant,C);
                /*libere les extent des enfants et le tableau*/
                fprintf(stderr,"Erreur allocation de C=A inter j'\n ");
                return -1;
            }

        }
        /* sinon(C vide,ou non canonique):rien a faire ,C sera reecrit au tour suivant*/
    }
    /*le dernier tampon C n a ete pris par aucun enfant.*/
    free(C);

    //sortir(A,B) //// B est maintenant complet
    /*tous les att ont ette examine :B est complet (A,B) concept*/
    Concept cpt;
    cpt.extent=A;
    cpt.intent=B;
    cb(ctx,&cpt,user);
    (*compt)+=1;

    /*TRAITEMENT DES ENFANTS*/
    for(size_t i=0;i<nb_enfant;i++){
        /* Intent de l enfant :(B inter [0,j-1] U {j})
            D represente l ens des att 0,...,j-1*/
        word *D=calloc(ctx->nb_word_att,sizeof(word));
        if(D==NULL){
            /* les enfant i,i+1,... ne sont pas encore liberes*/
            liberer_enfant(enfant,i,nb_enfant,NULL);
            fprintf(stderr,"ERREUR ALLOCATION DE D(l ens de att de 0 a j-1) \n");
            return -1;
        }
        size_t j=enfant[i].j;
        for (size_t k=0;k<j;k++){
            D[k/WORD_BITS]|=UINT64_C(1)<<(k%WORD_BITS);/* D={0,...,j-1}*/   
        }

        /*stck: l intent de lenfant ,dans un Nouveau bitset .B sert encore pourles enfants suivant :il n est pas modifie*/
        word *stck=calloc(ctx->nb_word_att,sizeof(word));

        if (stck==NULL){
            fprintf(stderr,"ERREUR ALLOCATION STCK\n");
            liberer_enfant(enfant,i,nb_enfant,NULL);
            free(D);
            return -1;
        }
        /* stck=B inter [0,j-1]*/
        intersection(stck,B,D,ctx->nb_word_att);
        free(D);
        /**stck=(B inter [0,j-1]) U {j}*/
        stck[j/WORD_BITS]|=UINT64_C(1)<<j%WORD_BITS;

        /*APPEL RECURS sur l enf:extent C, intent stck, on prend j+1*/

        int verif=InClose(ctx,enfant[i].extent,stck,j+1,compt,cb,user);
        
        if (verif==-1){
            liberer_enfant(enfant,i,nb_enfant,NULL);
            free(stck);
            return -1;
            
        }
        free(enfant[i].extent);

        free(stck);
    }
    free(enfant);
    return 0;
}
/*C=A inter j' 
  la fonction vetrifie si C n as pas ete concue au precedement pour un attribut<j*/
static int Est_Canonique(const FormalContext  *ctx,const word *C,const word *B,const size_t j){  
    for(size_t k=0;k<j;k++){
        if((B[k/WORD_BITS] &(UINT64_C(1)<<(k%WORD_BITS)))==0){
            //word *D=calloc(ctx->nb_word_att,sizeof(word));
            
            

            //intersection(C,A,A_k,ctx->nb_word_obj);
            if(inclusion(C,ctx->incidence+k*ctx->nb_word_obj,ctx->nb_word_obj)==1){       
                return 0;
            }
            
        }
        
    }
    
    //free(stck);
    return 1;
}
/* TODO : In-Close, allocation dynamique à chaque niveau de récursion. */
//int  InClose(const FormalContext *ctx,word * A,word *B,size_t y,size_t *compt, concept_cb cb, void *user);
size_t enum_inclose(const FormalContext *ctx, concept_cb cb, void *user)
{   
    if(ctx->nb_obj==0){
        return 0;
    }
    size_t compt=0;
    word *A=calloc(ctx->nb_word_obj,sizeof(word));
    if(A==NULL){
        fprintf(stderr,"ECHEC DANS ENUM_INCLOSE:ALLOCATION DE A ECHOUE\n ");
        return 0;
    }
    word *B=calloc(ctx->nb_word_att,sizeof(word));
     if(B==NULL && ctx->nb_att!=0){
        fprintf(stderr,"ECHEC DANS ENUM_INCLOSE:ALLOCATION DE B ECHOUE\n ");
        free(A);
        return 0;
    }
    for(size_t i=0;i<ctx->nb_obj;i++){
        
        A[i/WORD_BITS]|=UINT64_C(1)<<i%WORD_BITS;
    }
    
    int erre=InClose(ctx,A,B,0,&compt,cb,user);
    if (erre==-1){   
        free(A);
        free(B);
        fprintf(stderr,"ECHEC DANS ENUM_INCLOSE ERREUR DANS INCLOSE\n");
        return 0;
    }
    free(A);
    free(B);
    
    return compt;
}
