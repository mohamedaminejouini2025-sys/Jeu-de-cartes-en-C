//Bibliotheque utilisées
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <conio.h>
#include <ctype.h>
#include <windows.h>
//Couleur du texte
#define RESET    "\033[0m"
#define GREEN       "\033[0;32m"
#define RED      "\033[0;31m"
#define YELLOW   "\033[0;33m"
#define PINK     "\033[1;31m"
#define BT_MAGENTA "\033[1;35m"
#define BT_CYAN    "\033[1;36m"
//Représentation d'une carte du jeu
typedef struct CARTE{
    int valeur;//entier de 2 à 14 (Valet=11|Dame=12|Roi=13|As=14)
    char *type;//carte numérotées | VALET | DAME | ROI | As
    char *couleur;//Coeur | Carreau | Trefle | Pique
    struct CARTE *suivant;//pointeur vers la carte suivante (liste chainée)
}carte;

//Stocke les informations d'une partie terminée
typedef struct HISTO{
    char *gagnant;
    char *perdant;//gagnant | perdant : noms des joueurs
    int score_gagnant;
    int score_perdant;//score_gagnant | score_perdant : nombre final de cartes
    int manche_joues;//nombre de manches jouées
    struct HISTO *suivant;//pour permettre une liste chainée d'historique
}histo;

//Variable globale :
//Nombre total de parties jouées (pour l'historique)
int nbr_partie=0;
//combo
int combo_j1=0,combo_j2=0;
//Pour le résumé à la fin de chaque match
int nbr_bataille_total=0,nbr_bataille_j1=0,nbr_bataille_j2=0;
int nbr_manche_j1=0,nbr_manche_j2=0,nbr_manche_jouee=0;
int nbr_event=0;
//Noms des deux joueurs saisis avant chaque partie
char *nom_joueur1;
char *nom_joueur2;

//Listes de cartes utilisées pendant le jeu
carte* paquet=NULL;//Le paquet complet (52 cartes)
carte* file_joueur_1=NULL;//File du joueur 1 (ses cartes)
carte* file_joueur_2=NULL;//File du joueur 2
carte* pile=NULL;//Pile centrale servant à rassembler et stocker les cartes jouées au cours des manches

//Liste chainée des résultats des anciennes parties
histo* historique_list=NULL;

//Prototypes des fonctions du programme
//Menu et interface
void fond();
void aide();
void jeu_principale();
void quitter_jeu();
void historique();
//Gestion du paquet et des cartes
carte* initialisation_paquet (carte*);
carte* creation_carte (carte*,int,char*,char*);
void affichage (carte*);
carte* melange (carte*);
void distribution ();
//Opérations sur les listes de cartes
carte* empiler (carte*,carte*);
int taille_liste (carte*);
carte* defiler (carte*);
carte* emfiler (carte*,carte*);
void liberer_liste(carte*);
//Gestion des nom
void nom_joueurs();
char demande_nom();
//Logique du jeu
void manche(int);
void bataille();
int longeur_jeu();
void evenement_special();
//Historique
histo* ajout_historique(histo*,char*,char*,int,int,int);

//Fonction principale
int main(){
    //Active le traitement ANSI dans le terminal
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
    SetConsoleMode(hOut, dwMode);

    char choix;
    do{
            //On libère l'ancien paquet pour le prochain match
            liberer_liste(paquet);
            paquet=NULL;
            //On recrée un paquet complet de 52 cartes
            paquet=initialisation_paquet(paquet);
            // Affichage du menu principal
            fond();
            //Lecture du choix utilisateur
            gets(&choix);
            choix=toupper(choix);
            //Traitement du choix
            switch(choix){
                case 'A' : aide(); break;//Afficher les règles
                case 'C' : jeu_principale(); break;//Lancer une partie
                case 'P' : affichage(paquet);break;//Afficher le paquet
                case 'H' : historique(); break;//Afficher l'historique des parties
                case 'Q' : quitter_jeu(); break;//Quitter le programme
                }
     }while (choix!='Q');//On boucle tant qu'on ne quitte pas
}

void fond(){
    system("cls");//Nettoie l'écran
    printf("\t\t\t===========================================\n"
           BT_CYAN"\t\t\t\t JEU DE CARTE : LA BATAILLE \n"RESET
           "\t\t\t===========================================\n"
           BT_CYAN"\t\t\t >TAPEZ C POUR COMMENCER LE JEU\n"
           "\t\t\t >TAPEZ P POUR VOIR LE PAQUET\n"
           "\t\t\t >TAPEZ H POUR VOIR L'HISTORIQUE\n"
           "\t\t\t >TAPEZ A POUR L'AIDE ET L'EXPLICATION\n"
           "\t\t\t >TAPEZ Q POUR QUITTER\n"RESET
           "\t\t\t===========================================\n"
           ">Votre choix : ");
}

void aide(){
    system("cls");
    printf(" ==============================================\n"
           RED"    Aide : Regles detaillees de LA BATAILLE \n"RESET
           " ==============================================\n"

           PINK" >>>Objectif du jeu :\n"RESET
           " >La Bataille est un jeu de cartes pour 2 joueurs.\n"
           " >Le but est de gagner le plus de cartes possible (ou toutes les cartes) avant la fin de la partie.\n\n"

           PINK" >>>Mise en place :\n"RESET
           " >Le jeu contient 52 cartes sous forme d'un paquet .\n"
           " >Les sont melangees puis distribuees : chaque joueur recoit 26 cartes.\n"
           " >Chaque joueur place ses cartes en une pile face cachée devant lui.\n\n"

           PINK" >>>Deroulement d'un tour :\n"RESET
           " >A chaque tour, les deux joueurs retournent la premiere carte de leur pile en meme temps.\n\n"

           PINK" >>>Qui gagne le tour ?\n"RESET
           " >Le joueur qui a la valeur la plus elevee gagne le tour.\n"
           " >Il recupere les deux cartes et les place en dessous de sa pile.\n\n"

           PINK" >>>En cas d'egalite (Bataille) :\n"RESET
           " >Chaque joueur pose 1 carte face visible.\n"
           " >Ensuite, chaque joueur pose 1 carte face cachee.\n"
           " >Les cartes face cachee sont ensuite revelees.\n"
           " >La valeur des deux cartes (visible + cachee) est additionnee pour chaque joueur.\n"
           " >Le joueur ayant le total le plus eleve gagne toutes les cartes joueess.\n\n"

           PINK" >>>Evenements speciaux :\n"RESET
           " >Pendant la partie, un evenement special peut se produire au hasard .(1 chance sur 20 = 5%)\n"
           " >Quand cela arrive, un des effets suivants est choisi aleatoirement :\n"
           " >Carte Bonus : L'un des deux joueurs peut recevoir une carte bonus, prise directement dans la main de l'adversaire.\n"
           " >Echange des mains : Les deux joueurs echangent entierement leurs mains.\n\n"

           PINK" >>>Fin de la partie :\n"RESET
           " >Le jeu se termine lorsque :\n"
           " >Un joueur possede toutes les cartes,\n"
           " >Le nombre maximum de tours est atteint.\n\n"

           PINK" >>>Victoire :\n"RESET
           " >Si la limite de tours est atteinte, le gagnant est le joueur qui possede le plus de cartes.\n"
           " >Si un joueur n'a plus de cartes avant la fin, il perd immediatement.\n\n"

           PINK" >>>Astuce :\n"RESET
           " >Le jeu depend surtout de la chance, alors sois patient... une bataille peut tout changer !\n\n\n"

           ">>Appuyez sur une touche pour revenir a la page principale<<");
    getch();
}

void quitter_jeu(){
    system("cls");
    printf(">>Tu as quittee le jeu. \n>>Merci de jouer :) \n");
    system("exit");

}

void historique(){
    system("cls");
    //Parcourt la liste chaînée 'historique_list' et affiche toutes les parties jouées précédemment
    histo* parcours=historique_list;
    printf(" =========================================\n"
           RED" \tHISTORIQUE DES PARTIES \n"RESET
           " =========================================\n");
    if (nbr_partie!=0){
        //Parcours et affichage de chaque partie enregistrée
         while (parcours!=NULL){
            if (parcours->score_gagnant!=parcours->score_perdant){
            printf(" --------------------"PINK"Partie : %s VS %s"RESET"--------------------\n"
                   PINK" Vainqueur :"RESET" %s\n"
                   PINK" Manches jouees :"RESET" %d\n"
                   PINK" Score final :"RESET" %s : %d Cartes   |   %s : %d Cartes\n"
                   " ---------------------------------------------------------\n",
                   parcours->gagnant,parcours->perdant,
                   parcours->gagnant,
                   parcours->manche_joues,
                   parcours->gagnant,parcours->score_gagnant,
                   parcours->perdant,parcours->score_perdant);}
            else {
                //Cas match nul
                printf(" --------------------"PINK"Partie : %s VS %s"RESET"--------------------\n"
                       PINK" Vainqueur : "YELLOW"Match Nul \n"RESET
                       PINK" Manches jouees :"RESET" %d\n"
                       PINK" Score final :"RESET" %s : %d Cartes   |   %s : %d Cartes\n"
                       " ---------------------------------------------------------\n",
                       parcours->gagnant,parcours->perdant,
                       parcours->manche_joues,
                       parcours->gagnant,parcours->score_gagnant,
                       parcours->perdant,parcours->score_perdant);}

            parcours=parcours->suivant;
         }
    }
    //Aucun historique encore
    else
      printf(" >Aucun historique pour le moment.\n");

    printf("\n\n >>Appuyez sur une touche pour revenir a la page principale<<");
    getch();
}

void jeu_principale(){
    system("cls");
    printf(" ==========================\n"
           RED"     PARAMETRE DE JEU\n"RESET
           " ==========================\n");
    //Saisie des noms des joueurs
    nom_joueurs();
    //Nettoyer les anciennes cartes du joueur 1
    liberer_liste(file_joueur_1);
    file_joueur_1=NULL;
    //Nettoyer les anciennes cartes du joueur 2
    liberer_liste(file_joueur_2);
    file_joueur_2=NULL;
    //Mélange du paquet
    paquet=melange(paquet);
    //Distribution des cartes
    distribution();
    //Saisie du nombre maximales de manche
    int max_manches;
    max_manches=longeur_jeu();
    printf("\t+-----------------"YELLOW"%s VS %s"RESET"-----------------+\n\n"
            ,nom_joueur1,nom_joueur2);
    //Numéro de la manche
    int num_manche;
    num_manche=1;
    //Boucle du jeu principale
    while (num_manche<=max_manches && taille_liste(file_joueur_1)!=0 && taille_liste(file_joueur_2)!=0){
         getch();
         manche(num_manche);
         //Déterminer le vainqueur de la manche
         Sleep(250);
         if (pile->valeur > (pile->suivant)->valeur){
            printf("| "BT_MAGENTA"%s"RESET" REMPORTE LA MANCHE ! |  (+%d cartes)\n",nom_joueur1,taille_liste(pile));
            file_joueur_1=emfiler(file_joueur_1,pile);
            nbr_manche_j1++;
            combo_j1++;combo_j2=0;
                if (combo_j1>=2)
                    printf("| "YELLOW"%s"RESET" remporte %d manches consecutives !\n",nom_joueur1,combo_j1);
            }

         else if (pile->valeur < (pile->suivant)->valeur){
            printf("| "BT_MAGENTA"%s"RESET" REMPORTE LA MANCHE ! |  (+%d cartes)\n",nom_joueur2,taille_liste(pile));
            file_joueur_2=emfiler(file_joueur_2,pile);
            nbr_manche_j2++;
            combo_j2++;combo_j1=0;
                if (combo_j2>=2)
                    printf("| "YELLOW"%s"RESET" remporte %d manches consecutives !\n",nom_joueur2,combo_j2);}
         //Bataille en cas d'égalité
         else{
            bataille();
            if (taille_liste(file_joueur_1)<2 || taille_liste(file_joueur_2)<2)
                break;//Si un joueur n'a pas assez de cartes on sort
         }
        if (taille_liste(file_joueur_1)!=0||taille_liste(file_joueur_2)!=0){
                pile=NULL;
                evenement_special();
        }
        num_manche++;
        //Affichage du score intermédiaire
        printf(BT_CYAN"score ->   "RESET  GREEN"%s"RESET" : %d Cartes   |   "GREEN"%s"RESET" : %d Cartes\n"
               ,nom_joueur1,taille_liste(file_joueur_1),nom_joueur2,taille_liste(file_joueur_2));
        printf("=======================\n");
    }
    nbr_manche_jouee=num_manche-1;
    //Affichage du score final et ajout à l'historique
    printf("score final : "RED"%s"RESET" : %d Cartes   |   "RED"%s"RESET" : %d Cartes\n"
            ,nom_joueur1,taille_liste(file_joueur_1),nom_joueur2,taille_liste(file_joueur_2));
    printf("Le vaiqueur est ... \n");
    Sleep(500);
    if (taille_liste(file_joueur_1) > taille_liste(file_joueur_2)){
        printf("\n>>>"RED"%s"RESET" REMPORTE LE MATCH!!!<<<",nom_joueur1);
        historique_list=ajout_historique(historique_list,nom_joueur1,nom_joueur2
                                         ,taille_liste(file_joueur_1),taille_liste(file_joueur_2),nbr_manche_jouee);}
    else if (taille_liste(file_joueur_1) < taille_liste(file_joueur_2)){
        printf("\n>>>"RED"%s"RESET" REMPORTE LE MATCH!!!<<<",nom_joueur2);
        historique_list=ajout_historique(historique_list,nom_joueur2,nom_joueur1
                                         ,taille_liste(file_joueur_2),taille_liste(file_joueur_1),nbr_manche_jouee);}
    else {
        printf("\n>>>Aucun vainqueur cette fois ! Preparez-vous pour un autre match decisive !");
        historique_list=ajout_historique(historique_list,nom_joueur1,nom_joueur2
                                         ,taille_liste(file_joueur_1),taille_liste(file_joueur_2),nbr_manche_jouee);}
    getch();
    //Résumé du match
    printf(" \n ==========================\n"
           RED"    RESUME DU MATCH\n"RESET
           " ==========================\n"
           PINK" Manche jouee(s) :"RESET" %d \n"
           PINK" Bataille(s) entrees :"RESET" %d \n"
           PINK" Evenement special :"RESET" %d\n"
           BT_MAGENTA" Statistiques %s : \n"RESET
           PINK"\tManche(s) remportees :"RESET" %d\n"
           PINK"\tBataille(s) remportees :"RESET" %d\n"
           BT_MAGENTA" Statistiques %s : \n"RESET
           PINK"\tManche(s) remportees :"RESET" %d\n"
           PINK"\tBataille(s) remportees :"RESET" %d\n"
           ,nbr_manche_jouee,
           nbr_bataille_total,
           nbr_event,
           nom_joueur1,nbr_manche_j1,nbr_bataille_j1,
           nom_joueur2,nbr_manche_j2,nbr_bataille_j2);
    //Incrémenter le nombre de parties jouées
    nbr_partie++;
    getch();
}


void bataille (){
    /*-----------------------------------------------------------
     | Fonction appelée lorsqu'il y a égalité entre deux cartes
     | Chaque joueur pose 2 cartes : 1 face visible et 1 face cachée
     | Le total des valeurs est calculé pour déterminer le vainqueur
     -----------------------------------------------------------*/
    int val_total_1,val_total_2;
    carte* parcours=NULL;
    if (taille_liste(file_joueur_1)>1 && taille_liste(file_joueur_2)>1){
            printf("+----------------------------------------------------+\n");
            printf(RED"|     BATAILLE ! Cartes cachees sur la table...      |\n"RESET);
            printf("+----------------------------------------------------+\n");
         //Chaque joueur pose 2 cartes sur la pile
            for (int i=0;i<2;i++){
                pile=empiler(pile,file_joueur_2);
                file_joueur_2=defiler(file_joueur_2);
                pile=empiler(pile,file_joueur_1);
                file_joueur_1=defiler(file_joueur_1);
                }
                //Calcul des valeurs totales
                parcours=pile;
                val_total_1=parcours->valeur;
                val_total_2=(parcours->suivant)->valeur;
               //Affichage des cartes visibles
               Sleep(250);
                if (parcours->valeur<11)
                    printf(GREEN"%s"RESET" joue : [%d de %s]\t(Valeur : %d)\n"
                           ,nom_joueur1,parcours->valeur,parcours->couleur,parcours->valeur);
                else
                    printf(GREEN"%s"RESET" joue : [%s de %s]\t(Valeur : %d)\n"
                           ,nom_joueur1,parcours->type,parcours->couleur,parcours->valeur);
                if ((parcours->suivant)->valeur<11)
                    printf(GREEN"%s"RESET" joue : [%d de %s]\t(Valeur : %d)\n"
                           ,nom_joueur2,(parcours->suivant)->valeur,(parcours->suivant)->couleur,(parcours->suivant)->valeur);
                else
                    printf(GREEN"%s"RESET" joue : [%s de %s]\t(Valeur : %d)\n"
                           ,nom_joueur2,(parcours->suivant)->type,(parcours->suivant)->couleur,(parcours->suivant)->valeur);
                printf(RED">>>Les cartes cachees se revelent !<<<\n"RESET);
                // Avancer le parcours sur les cartes cachées
                for (int i=0;i<2;i++){parcours=parcours->suivant;}
                val_total_1=val_total_1+parcours->valeur;
                val_total_2=val_total_2+(parcours->suivant)->valeur;
                //Affichage des cartes découvertes
                Sleep(250);
                if (parcours->valeur<11)
                    printf(GREEN"%s"RESET" decouvre : [%d de %s]\t(Valeur : %d) (Valeur total : %d)\n"
                           ,nom_joueur1,parcours->valeur,parcours->couleur,parcours->valeur,val_total_1);
                else
                    printf(GREEN"%s"RESET" decouvre : [%s de %s]\t(Valeur : %d) (Valeur total : %d)\n"
                           ,nom_joueur1,parcours->type,parcours->couleur,parcours->valeur,val_total_1);
                if ((parcours->suivant)->valeur<11)
                    printf(GREEN"%s"RESET" decouvre : [%d de %s]\t(Valeur : %d) (Valeur total : %d)\n"
                           ,nom_joueur2,(parcours->suivant)->valeur,(parcours->suivant)->couleur,(parcours->suivant)->valeur,val_total_2);
                else
                    printf(GREEN"%s"RESET" decouvre : [%s de %s]\t(Valeur : %d) (Valeur total : %d)\n"
                           ,nom_joueur2,(parcours->suivant)->type,(parcours->suivant)->couleur,(parcours->suivant)->valeur,val_total_2);
                Sleep(250);
                if (val_total_1 > val_total_2 ){
                    printf("| "BT_MAGENTA"%s"RESET" REMPORTE LA BATAILLE ! |  (+%d cartes)\n",nom_joueur1,taille_liste(pile));
                    file_joueur_1=emfiler(file_joueur_1,pile);
                    nbr_manche_j1++;
                    nbr_bataille_j1++;
                    combo_j1++;combo_j2=0;
                    if (combo_j1>=2)
                        printf("| "YELLOW"%s"RESET" remporte %d manches consecutives !\n",nom_joueur1,combo_j1);
                    }
                else if (val_total_1 < val_total_2){
                    printf("| "BT_MAGENTA"%s"RESET" REMPORTE LA BATAILLE ! |  (+%d cartes)\n",nom_joueur2,taille_liste(pile));
                    file_joueur_2=emfiler(file_joueur_2,pile);
                    nbr_manche_j2++;
                    nbr_bataille_j2++;
                    combo_j2++;combo_j1=0;
                    if (combo_j2>=2)
                        printf("| "YELLOW"%s"RESET" remporte %d manches consecutives !\n",nom_joueur2,combo_j2);
                    }
                else
                    bataille();//Nouvelle bataille en cas d'égalité
                nbr_bataille_total++;
            }
        else{
                //Cas où un joueur n'a pas assez de cartes
                if (taille_liste(file_joueur_1)<2)
                    printf(">>Nombre de cartes du "YELLOW"%s"RESET" est insuffisant pour entrer dans une bataille <<",nom_joueur1);
                else
                    printf(">>Nombre de cartes du "YELLOW"%s"RESET" est insuffisant pour entrer dans une bataille <<",nom_joueur2);
            }
}

void manche (int n_man){
         pile=NULL;//Réinitialiser la pile de cartes sur la table
         Sleep(250);
         printf("\n====== "RED"MANCHE %d "RESET"======\n",n_man);
         //Chaque joueur pose une carte sur la pile
         pile=empiler(pile,file_joueur_2);
         file_joueur_2=defiler(file_joueur_2);
         pile=empiler(pile,file_joueur_1);
         file_joueur_1=defiler(file_joueur_1);
         //Affichage des cartes jouées
         Sleep(250);
         if (pile->valeur<11)
            printf(GREEN"%s"RESET" joue : [%d de %s]\t(Valeur : %d)\n"
                   ,nom_joueur1,pile->valeur,pile->couleur,pile->valeur);
         else
            printf(GREEN"%s"RESET" joue : [%s de %s]\t(Valeur : %d)\n"
                   ,nom_joueur1,pile->type,pile->couleur,pile->valeur);
         if ((pile->suivant)->valeur<11)
            printf(GREEN"%s"RESET" joue : [%d de %s]\t(Valeur : %d)\n"
                   ,nom_joueur2,(pile->suivant)->valeur,(pile->suivant)->couleur,(pile->suivant)->valeur);
         else
            printf(GREEN"%s"RESET" joue : [%s de %s]\t(Valeur : %d)\n"
                   ,nom_joueur2,(pile->suivant)->type,(pile->suivant)->couleur,(pile->suivant)->valeur);

}

int longeur_jeu(){
    int choix;
    printf("Veuillez choisir le nombre de manches que vous souhaitez jouer : ");
    scanf("%d",&choix);
    system("cls");
    return choix;

}

void evenement_special(){
  if (rand()%20==10){
    printf(RED"| Evenement special !|\n"RESET);
    if (rand()%3==0){
        printf("| %s gagne 1 carte bonus |\n",nom_joueur1);
        pile=empiler(pile,file_joueur_2);
        file_joueur_2=defiler(file_joueur_2);
        file_joueur_1=emfiler(file_joueur_1,pile);
    }
    else if (rand()%3==1){
        printf("| %s gagne 1 carte bonus |\n",nom_joueur2);
        pile=empiler(pile,file_joueur_1);
        file_joueur_1=defiler(file_joueur_1);
        file_joueur_2=emfiler(file_joueur_2,pile);
    }
    else{
        printf("| Echanger les mains |\n");
        pile=file_joueur_1;
        file_joueur_1=file_joueur_2;
        file_joueur_2=pile;
    }
    nbr_event++;
  }
}


carte* initialisation_paquet (carte* tete){
     /*---------------------------------------------------------
     | Crée un paquet complet de 52 cartes et renvoie la tête de liste
     | On crée les cartes pour chaque couleur (Coeur, Carreau, Trefle, Pique)
     | Chaque couleur a 13 cartes : 2..10, Valet, Dame, Roi, As
     | On utilise la fonction creation_carte() pour ajouter
     | chaque carte à la fin de la liste chainée
     ---------------------------------------------------------*/
    //Coeur :
    for (int i=2;i<15;i++){ //valeur=i
        if (i<11)       //carte numérotées 2..10 :
            tete=creation_carte(tete,i,"Coeur","carte numérotées");
        else if (i==11) //VALET :
            tete=creation_carte(tete,i,"Coeur","VALET");
        else if (i==12) //DAME :
           tete=creation_carte(tete,i,"Coeur","DAME");
        else if (i==13) //ROI :
            tete=creation_carte(tete,i,"Coeur","ROI");
        else            //As:
            tete=creation_carte(tete,i,"Coeur","As");
        }

    //Carreau :
    for (int i=2;i<15;i++){
        if (i<11)
            tete=creation_carte(tete,i,"Carreau","carte numérotées");
        else if (i==11)
            tete=creation_carte(tete,i,"Carreau","VALET");
        else if (i==12)
           tete=creation_carte(tete,i,"Carreau","DAME");
        else if (i==13)
            tete=creation_carte(tete,i,"Carreau","ROI");
        else
            tete=creation_carte(tete,i,"Carreau","As");
        }

    //Trefle :
    for (int i=2;i<15;i++){
        if (i<11)
            tete=creation_carte(tete,i,"Trefle","carte numérotées");
        else if (i==11)
            tete=creation_carte(tete,i,"Trefle","VALET");
        else if (i==12)
           tete=creation_carte(tete,i,"Trefle","DAME");
        else if (i==13)
            tete=creation_carte(tete,i,"Trefle","ROI");
        else
            tete=creation_carte(tete,i,"Trefle","As");
        }

    //Pique :
    for (int i=2;i<15;i++){
        if (i<11)
            tete=creation_carte(tete,i,"Pique","carte numérotées");
        else if (i==11)
            tete=creation_carte(tete,i,"Pique","VALET");
        else if (i==12)
           tete=creation_carte(tete,i,"Pique","DAME");
        else if (i==13)
            tete=creation_carte(tete,i,"Pique","ROI");
        else
            tete=creation_carte(tete,i,"Pique","As");
        }
    return  tete;
}

carte* creation_carte(carte* tete,int valeur,char *couleur,char *type){
    /*----------------------------------------------------------------
     | Crée une carte individuelle et l'ajoute à la fin de la liste.
     | Paramètres :
     | - tete : pointeur vers la tête de la liste
     | - valeur : valeur numérique de la carte (2..14)
     | - couleur : "Coeur","Carreau","Trefle","Pique"
     | - type : "carte numérotées","VALET","DAME","ROI","As"
     | Retour :
     | - Retourne le nouveau pointeur tête de la liste.
     ----------------------------------------------------------------*/
    carte* parcours=tete;//Pour parcourir la liste
    carte* nouveau=malloc(sizeof(carte));
    //Allocation dynamique des chaînes
    nouveau->couleur=malloc(strlen(couleur)+1);
    nouveau->type=malloc(strlen(type)+1);
    //Initialisation des champs
    nouveau->valeur=valeur;
    strcpy(nouveau->couleur,couleur);
    strcpy(nouveau->type,type);
    nouveau->suivant=NULL;
    //Ajout à la fin de la liste
    if (parcours==NULL)
        tete=nouveau;
    else{
    while (parcours->suivant!=NULL){
        parcours=parcours->suivant;}
        parcours->suivant=nouveau;
        }
    return tete;
}

void affichage(carte* tete){
    system("cls");
    carte* parcours=tete;
    printf(" ==================\n"
           RED"    LE PAQUET\n"RESET
           " ==================\n");
    while (parcours!=NULL){
        //Affiche la valeur numérique ou le type (Valet,Dame,Roi,As)
           if (parcours->valeur<11)
               printf(" [%d de %s]\n",parcours->valeur,parcours->couleur);
           else
               printf(" [%s de %s]\n",parcours->type,parcours->couleur);
           //Passer à la carte suivante
           parcours=parcours->suivant;
        }
    printf("\n\n>>Appuyez sur une touche pour revenir a la page principale<<");
    getch();
}

carte* melange(carte* tete){
     /*-----------------------------------------------------------
     | Mélange le paquet en échangeant aléatoirement les valeurs
     | types et couleurs de 2 cartes
     -----------------------------------------------------------*/
     //variables de parcour de la liste
     carte* parcours_1;
     carte* parcours_2;
     //Variables temporaires pour swap
     int temp_valeur;
     char *tmp;
     //Initialisation de rand
     time_t t;
     srand((unsigned) time(&t));
     //Valeurs aleatoires
     int val_1;
     int val_2;
     for (int rep=0;rep<200;rep++){
            //aléatoriser
            val_1=rand()%52;
            val_2=rand()%52;
            parcours_1=tete;
            parcours_2=tete;
            for (int i=0;i<val_1;i++)
                parcours_1=parcours_1->suivant;
            for (int i=0;i<val_2;i++)
                parcours_2=parcours_2->suivant;
            //Échange des données
            //Valeurs :
            temp_valeur=parcours_1->valeur;
            parcours_1->valeur=parcours_2->valeur;
            parcours_2->valeur=temp_valeur;
            //Couleurs :
            tmp=parcours_1->couleur;
            parcours_1->couleur=parcours_2->couleur;
            parcours_2->couleur=tmp;
            //Types :
            tmp = parcours_1->type;
            parcours_1->type=parcours_2->type;
            parcours_2->type=tmp;
     }
    return tete;
}

void distribution(){
    /*------------------------------------------------------------
     | Distribue les 52 cartes du paquet aux deux joueurs carte par carte
     | La logique :
     | - Joueur 1 reçoit les cartes aux indices pairs
     | - Joueur 2 reçoit les cartes aux indices impairs
     ------------------------------------------------------------*/
    carte* parcours=paquet;
    for (int i=0;i<52;i++){
       if ((i%2)==0)
           file_joueur_1=empiler(file_joueur_1,parcours);
       else
           file_joueur_2=empiler(file_joueur_2,parcours);

       parcours=parcours->suivant;
    }
}


carte* empiler(carte* tete, carte* joueur){
    //Ajouter une carte au sommet
    carte* nouveau=malloc(sizeof(carte));
    nouveau->couleur=malloc(strlen(joueur->couleur)+1);
    nouveau->type=malloc(strlen(joueur->type)+1);
    nouveau->valeur=joueur->valeur;
    strcpy(nouveau->couleur,joueur->couleur);
    strcpy(nouveau->type,joueur->type);
    nouveau->suivant=tete;
    return nouveau;
}

int taille_liste(carte* tete){
    int taille=0;
    carte* parcours=tete;
    while(parcours!=NULL){
        parcours=parcours->suivant;
        taille++;
        }
    return taille;
}

carte* defiler (carte* tete){
    //Retirer la première carte
    carte* temp;
    temp=tete;
    tete=tete->suivant;
    free(temp);
    return tete;
}

carte* emfiler(carte* tete1,carte *tete2){
    //Ajouter une pile à la fin d'une file
    carte* parcours=tete1;
        while(parcours->suivant!=NULL)
            parcours=parcours->suivant;

        parcours->suivant=tete2;
        return tete1;
}

void liberer_liste(carte* tete){
    carte* temp;
    while(tete!=NULL){
            temp=tete;
            tete=tete->suivant;
            free(temp->type);
            free(temp->couleur);
            free(temp);
            }
}


void nom_joueurs(){
    nom_joueur1=malloc(50*sizeof(char));
    nom_joueur2=malloc(50*sizeof(char));
    char choix;
    //Saisie du nom du joueur 1
    printf("Veuillez saisir le nom du joueur 1 : ");
    gets(nom_joueur1);
    printf("Joueur 1 est : "GREEN"%s"RESET"\n",nom_joueur1);
    //Saisie du nom du joueur 2
    printf("\nVeuillez saisir le nom du joueur 2 : ");
    gets(nom_joueur2);
    printf("Joueur 2 est : "GREEN"%s"RESET"\n",nom_joueur2);
    //On demande si l'utilisateur veut modifier les noms
    choix=demande_nom();
    //Si l'utilisateur veut changer les noms
    if (choix=='O'){
        free(nom_joueur1);
        free(nom_joueur2);
        nom_joueurs();
        }
    //Sinon : on garde les noms
}

char demande_nom(){
    char choix;
    printf("Souhaitez-vous modifier les noms des joueurs ?(O:oui/N:non)\n"
           "votre choix : ");
    gets(&choix);
    choix=toupper(choix);
    if (choix=='O' || choix=='N')
        return choix;
    else {
        printf("Entree invalide ! Veuillez taper O ou N.\n");
        return demande_nom();
    }

}


histo* ajout_historique(histo* tete,char* nom_gagnant,char*nom_perdant,int score_g,int score_p,int man_jou){
    /*------------------------------------------------------------
     | Ajoute une nouvelle entrée dans l'historique des parties
     | Paramètres :
     | - tete : pointeur vers la tête de la liste historique
     | - nom_gagnant : nom du joueur vainqueur
     | - nom_perdant : nom du joueur perdant
     | - score_g : score du vainqueur
     | - score_p : score du perdant
     | Retourne : nouvelle tête de la liste historique
     ------------------------------------------------------------*/
    histo* nouveau=malloc(sizeof(histo));
    nouveau->gagnant=malloc(strlen(nom_gagnant)+1);
    nouveau->perdant=malloc(strlen(nom_perdant)+1);
    strcpy(nouveau->gagnant,nom_gagnant);
    strcpy(nouveau->perdant,nom_perdant);
    nouveau->score_gagnant=score_g;
    nouveau->score_perdant=score_p;
    nouveau->manche_joues=man_jou;
    nouveau->suivant=tete;
    return nouveau;
}

