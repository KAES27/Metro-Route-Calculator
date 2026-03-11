#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include <assert.h>

#define CHANGEMENT_LIGNE 5
#define PARCOURS_CONNEXION 1

/////////////// Les structures ////////////////
//toute les connexion possible pour une station
typedef struct _connexion {
    char* ligne;
    uint32_t dest;
    struct _connexion* suivant;
}connexion;

//liste contenant le nom de la station et qui pointe vers la premiere connexion depuis la station
typedef struct Station {
    uint32_t id;
    uint32_t taille;
    connexion *tete;
} Station;

//le graphe contenant le tableau de listes associées aux stations
typedef struct {
    uint32_t nbStations;
    Station **stations; 
} reseau_idf;

//struct du tableau Ms qui represente le cout pour aller de la station depart a la station id
typedef struct{
    uint32_t id;
    uint32_t explored;
    uint32_t val;

}tabDist;


//struct du tableau Ms qui represente le cout pour aller de la station depart a la station id
typedef struct{
    uint32_t id;
    char* ligne; //ligne pour retourner au predecesseur de la station id
}predecesseur;

///////////// fonctions d'allocations de memoire ////////////////
connexion* newConnection(char* lignee, uint32_t destination );
Station* newStation(uint32_t numId);
reseau_idf *new_graphe(uint32_t nbstation);
tabDist* newTabDist(uint32_t nbstation);
predecesseur* newTabPred(uint32_t nbstation); 

//////////// fonctions d'initialisation des structures ///////////////
void addConnection(Station* station, connexion* conx);
void initTabPred(predecesseur* pred, uint32_t nbstation);
char** loadStationTab(uint32_t* nbStation);
void loadConnections(reseau_idf *g, const char *filename);
void initTabDist(tabDist* Ms, uint32_t nbstation, uint32_t depart);

///////////// fonctions de l'lagorithme djikstra ///////////////
uint32_t cherchePlusPetitDist(tabDist* Ms, uint32_t nbstation);
void majDistPred(Station* stationX, tabDist* Ms, uint32_t xId,  uint32_t depart, predecesseur* pred); 
void djikstra(reseau_idf* g,predecesseur* pred, tabDist* Ms, uint32_t depart, uint32_t arrivee, uint32_t* cout);

//////////// fonctions d'affichage et interaction avec l'utilisateur ///////////////
void afficherToutesLesStations(char** tabStation, uint32_t nbStations);
void afficherDepartArrivee(uint32_t depart, uint32_t arrivee,char** tab_station);
void afficherItineraire(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee,uint32_t cout);
void afficherItineraireRec(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee);
uint32_t demanderStation(const char* message, uint32_t nbStations);

////////////// fonctions de liberation de memoire ///////////////
void freeStationTab(char** tabStation, uint32_t nbStation);
void freeGraphe(reseau_idf* g, uint32_t nbStation);
void freeStation(Station* station);
void freeTabPred(predecesseur* pred, uint32_t nbStation);




int main(){
    uint32_t nbStation;
    char **tab_station=loadStationTab(&nbStation);
    reseau_idf *g=new_graphe(nbStation);
    tabDist* Ms=newTabDist(nbStation);
    predecesseur* pred=newTabPred(nbStation);
    loadConnections(g, "Metro Paris Data - Aretes.csv");
    afficherToutesLesStations(tab_station,nbStation);
    uint32_t cout;
    uint32_t depart;
    uint32_t arrivee;
    char game_over;
    int c;
    do{
        depart= demanderStation("Choisissez l'id d'une station de départ", nbStation );
        arrivee= demanderStation("Choisissez l'id d'une station d'arrivee", nbStation );
        afficherDepartArrivee(depart, arrivee,tab_station);
        djikstra( g,pred, Ms, depart, arrivee, &cout);
        afficherItineraire( pred, tab_station, depart, arrivee, cout);
        printf("\nVoulez vous calculez un nouvel itinéraire ? y pour yes et n pour no\n\n0)n\n \n1)y:\n");
        do{
            scanf(" %c",&game_over);
            while ((c = getchar()) != '\n' && c != EOF);
            if (game_over!='y' && game_over!='n') {
                printf("\nChoix invalide. Reessayez.\n");
            }
        }while(game_over!='y' && game_over!='n');
    }while (game_over=='y');

    freeTabPred(pred, nbStation);
    free(Ms);
    freeStationTab(tab_station, nbStation);
    freeGraphe(g, nbStation);
    return EXIT_SUCCESS;
}


//////////////fonctions d'allocations de memoire////////////////

connexion *newConnection(char* lignee, uint32_t destination){
    connexion *c=(connexion*) malloc(sizeof(connexion));
    assert(c!=NULL);
    c->suivant=NULL;
    c->ligne= (char*) malloc(strlen(lignee)+1);
    assert(c->ligne!=NULL);
    strcpy(c->ligne,lignee);
    c->dest=destination;

    return c;
}

Station *newStation(uint32_t numId){
    Station *s=(Station*) malloc(sizeof(Station));
    assert(s!=NULL);
    s->taille=0;
    s->tete=NULL;
    s->id=numId;
    return s;
}

reseau_idf *new_graphe(uint32_t nbstation) {
    reseau_idf *g = (reseau_idf*) malloc(sizeof(reseau_idf));
    assert(g != NULL);
    g->nbStations=nbstation;

    g->stations = (Station**) malloc(nbstation* sizeof(Station*));
    for(uint32_t i=0;i<nbstation;i++){
        g->stations[i]=newStation(i+1);
    }
    return g;
}

tabDist* newTabDist(uint32_t nbstation){
    tabDist* Ms=(tabDist*) malloc(sizeof(tabDist)* nbstation);
    assert(Ms!=NULL);
    return Ms;
}

predecesseur* newTabPred(uint32_t nbstation){
    predecesseur* pred=(predecesseur*) malloc(sizeof(predecesseur) * nbstation);
    assert(pred!=NULL);
    for(int i=0; i<nbstation; i++){
        pred[i].id=UINT32_MAX; //pas de pred
        pred[i].ligne= (char*)malloc(16*sizeof(char));
        assert(pred[i].ligne!=NULL);
        pred[i].ligne[0]='\0';
    }

    return pred;
}

//////////////fonctions d'initialisation des structures///////////////

void addConnection(Station *s, connexion *c){
    c->suivant=s->tete;
    s->tete=c;
    s->taille++;

    return;
}

void initTabPred(predecesseur* pred, uint32_t nbstation){
    for(int i=0; i<nbstation; i++){
        pred[i].id=UINT32_MAX; //pas de pred
        pred[i].ligne[0]='\0';
    }
    return;
}

char** loadStationTab(uint32_t* nbStation){
    //calculer nbStation
    FILE* f= fopen("Metro Paris Data - Stations.csv", "r");
    assert(f!=NULL);

    char ligne[256];
    *nbStation=0;
    if(fgets(ligne, sizeof(ligne),f)==NULL){
        fclose(f);
    }
    //on compte les lignes du fichier(=nombre des stations)
    while(fgets(ligne, sizeof(ligne), f)){
        *nbStation+=1;
    }

 
    //allocation de memoire
    char** tabStation= (char**)malloc(*nbStation * sizeof(char*));
    assert(tabStation!=NULL);
    for(uint32_t i=0; i<*nbStation; i++){
        tabStation[i]=(char*)malloc(sizeof(char)*128);
        assert(tabStation[i]!=NULL);
    }

    rewind(f);

    //remplir le tableau 
    fgets(ligne, sizeof(ligne),f); //ignorer la premiere ligne

    for(uint32_t i=0; i<*nbStation; i++){
        if(fgets(ligne, sizeof(ligne),f)==NULL)
            break;
        sscanf(ligne,"%127[^,]",tabStation[i]);
    }
    fclose(f);
    return tabStation;
}

void loadConnections(reseau_idf *g, const char *filename) {
    FILE *f = fopen(filename, "r");
    assert(f);

    char ligne[256];

    uint32_t origine, destination;
    char ligneStr[16];

    if(fgets(ligne, sizeof(ligne),f)==NULL){
        fclose(f);
    }

    while (fgets(ligne, sizeof(ligne), f)) {
        // lire la connection
        sscanf(ligne, "%" PRIu32 ",%" PRIu32 ",%15[^,\n]",&origine, &destination, ligneStr);

        //on la rajoute dans notre struct de graphe 
        connexion *c = newConnection(ligneStr, destination);
        addConnection(g->stations[origine - 1], c);
        
    }

    fclose(f); 
}

void initTabDist(tabDist* Ms, uint32_t nbstation, uint32_t depart){
    for(uint32_t i=0; i<nbstation; i++){
        Ms[i].id=i+1;
        Ms[i].explored=0;
        if(i==depart-1){
            Ms[i].val=0;
        }
        else{
            Ms[i].val=UINT32_MAX;
        }
    }
    return;
}


////////////fonctions de l'lagorithme djikstra////////////////

uint32_t cherchePlusPetitDist(tabDist* Ms, uint32_t nbstation){
    uint32_t min=UINT32_MAX;
    uint32_t ind=-1;
    for(uint32_t i=0; i<nbstation; i++){
        if(Ms[i].explored==0 && min>=Ms[i].val){
            min=Ms[i].val;
            ind=Ms[i].id;
        }
    }
    return ind;
}

void majDistPred(Station* stationX, tabDist* Ms, uint32_t xId,  uint32_t depart, predecesseur* pred){
    uint32_t cout;
    connexion* cnx= stationX->tete;
    while(cnx!=NULL){
        if(Ms[cnx->dest-1].explored==0){ //si la station na pas ete encore exploree
            cout=PARCOURS_CONNEXION;
            if(depart!=xId){ 
                if(strcmp(pred[xId-1].ligne,cnx->ligne)!=0){ //si changement de ligne
                    cout=PARCOURS_CONNEXION + CHANGEMENT_LIGNE;
                }
            }
            if(Ms[cnx->dest-1].val==UINT32_MAX || Ms[cnx->dest-1].val>Ms[xId-1].val+cout ){ 
                Ms[cnx->dest-1].val=Ms[xId-1].val+cout;
                pred[cnx->dest-1].id=xId;
                strcpy(pred[cnx->dest-1].ligne , cnx->ligne);
            }
        }
        cnx=cnx->suivant; //on passe au prochain successeur
    }
    return;
}

void djikstra(reseau_idf* g,predecesseur* pred, tabDist* Ms,uint32_t depart, uint32_t arrivee, uint32_t* cout){
    initTabDist( Ms, g->nbStations, depart);
    initTabPred(pred,g->nbStations);
    uint32_t xId;
    for(uint32_t i=0; i<g->nbStations; i++){
    
        xId=cherchePlusPetitDist( Ms, g->nbStations);
        if(xId>0){
            Ms[xId-1].explored=1;
            majDistPred(g->stations[xId-1], Ms, xId,  depart, pred);
        }
    }

    
    *cout=Ms[arrivee-1].val;
    
    return;
}

//////////////fonctions de liberation de memoire///////////

void freeStationTab(char** tabStation, uint32_t nbStation){
    for(uint32_t i=0; i<nbStation; i++){
        free(tabStation[i]);
    }
    free(tabStation);
    return;
}

void freeGraphe(reseau_idf* g, uint32_t nbStation){
    for(uint32_t i=0;i<nbStation;i++){
        freeStation(g->stations[i]);
    }
    free(g->stations);
    free(g);
    return;
}

void freeStation(Station* station){
    connexion* cnx;
    while(station->taille!=0){
        cnx=station->tete;
        station->tete=station->tete->suivant;
        station->taille-=1;
        free(cnx->ligne);
        free(cnx);
    }
    free(station);
}

void freeTabPred(predecesseur* pred, uint32_t nbStation){
    for(int i=0; i<nbStation; i++){
        free(pred[i].ligne);
    }
    free(pred);
    return;
}


//////////////fonctions d'affichage et interaction avec l'utilisateur/////////

void afficherToutesLesStations(char** tabStation, uint32_t nbStations){
    printf("===== Liste des stations =====\n");
    for(uint32_t i = 0; i < nbStations; i++) {
        printf("%" PRIu32 " : %s\n", i + 1, tabStation[i]);
    }
    printf("==============================\n");
}

void afficherDepartArrivee(uint32_t depart, uint32_t arrivee,char** tab_station){
    printf("\nDEPART:[%s] -------> ARRIVEE:[%s] \n",tab_station[depart-1],tab_station[arrivee-1]);
    return;
}

void afficherItineraire(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee,uint32_t cout){
    printf("\nVOTRE ITINERAIRE:\n");
    afficherItineraireRec(pred,tab_station,depart,arrivee);
    printf("\nTemps de trajet:%" PRIu32"min\n \nBON VOYAGE \n",cout);
}

void afficherItineraireRec(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee){
  if(arrivee!=depart){
      afficherItineraireRec(pred,tab_station,depart,pred[arrivee-1].id);
      printf("\n[%s] ---->[%s] : (LIGNE:%s)\n",tab_station[pred[arrivee-1].id-1],tab_station[arrivee-1],pred[arrivee-1].ligne);
  }
  return;
}

uint32_t demanderStation(const char* message, uint32_t nbStations){
    uint32_t choix = 0;
    
    do {
        printf("\n%s (1-%" PRIu32 ") : \n", message, nbStations);

        if(scanf("%" PRIu32, &choix)!=1){
            printf("\nEntrée invalide. Veuillez entrer un nombre.\n");
            while (getchar() != '\n'); 
            continue;
        }
        if (choix < 1 || choix > nbStations) {
          printf("\nChoix invalide. Reessayez.\n");
        }

    } while (choix < 1 || choix > nbStations);

    return choix;
}