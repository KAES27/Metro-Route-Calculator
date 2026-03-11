#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <inttypes.h>
#include <assert.h>

#define CHANGEMENT_LIGNE 5
#define PARCOURS_CONNEXION 1

//toute les connexion possible pour une station
typedef struct _connexion {
    char* ligne;
    uint32_t dest;
    struct _connexion* suivant;
}connexion;

//liste contenant le nom de la station et qui pointe vers le premiÃ¨re connexion pour une station
typedef struct Station {
    uint32_t id;
    uint32_t taille;
    connexion *tete;
} Station;

//le graphe
typedef struct {
    uint32_t nbStations;
    Station **stations; //tableau de station(liste)
} reseau_idf;

//struct dans le tableau Ms
typedef struct{
    uint32_t id;
    uint32_t explored;
    uint32_t val;

}tabDist;

typedef struct{
    uint32_t id;
    char* ligne; //ligne pour retourner au predecesseur id
}predecesseur;

connexion* newConnection(char* lignee, uint32_t destination );
Station* newStation(uint32_t numId);
void addConnection(Station* station, connexion* conx);
void remConnection(Station* station, connexion* conx);
reseau_idf *new_graphe(uint32_t nbstation);
char** loadStationTab(uint32_t* nbStation);
void loadConnections(reseau_idf *g, const char *filename);
void afficherToutesLesStations(char** tabStation, uint32_t nbStations);
uint32_t demanderStation(const char* message, uint32_t nbStations);


tabDist* newTabDist(uint32_t nbstation);
predecesseur* newTabPred(uint32_t nbstation); //tableau qui decrit le chemin le plus court
void initTabDist(tabDist* Ms, uint32_t nbstation, uint32_t depart);//initialiser a infini pour station diff de depart et a 0 pour depart
uint32_t cherchePlusPetitDist(tabDist* Ms, uint32_t nbstation);//return l id de la station non exploree et ayant la plus petite dist
void majDistPred(Station* stationX, tabDist* Ms, uint32_t xId,  uint32_t depart, predecesseur* pred);//mettre a jour Ms, derniereLigne c'est celle qui nous permis darriver a la station x 
predecesseur* djikstra(reseau_idf* g, uint32_t depart, uint32_t arrivee, uint32_t* cout);

void afficherItineraire(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee,uint32_t cout);

//il faut creer des fonctions pour liberer la memoire
// et des fonctions logo
//et des fonction pour afficher l'itineraire optimale


int main(){
    uint32_t nbStation;
    char **tab_station;
    tab_station=loadStationTab(&nbStation);
    uint32_t cout;
    reseau_idf *g;
    g=new_graphe(nbStation);
    
    loadConnections(g, "Metro Paris Data - Aretes.csv");
    afficherToutesLesStations(tab_station,nbStation);
    uint32_t depart;
    uint32_t arrivee;
    uint32_t game_over=1;
    do{
        depart= demanderStation("Choisissez l'id d'une station de départ", nbStation );
        arrivee= demanderStation("Choisissez l'id d'une station d'arrivee", nbStation );
        predecesseur* pred=djikstra( g, depart, arrivee, &cout);
        afficherItineraire( pred, tab_station, depart, arrivee, cout);
        printf("Voulez vous calculez un nouvelle itinéraire ?\n 0)non\n 1)oui:\n");
        do{
            scanf("%u",&game_over);
        }while(game_over<0 && game_over>1);
    }while (game_over);

    
    
    
    
    
    return EXIT_SUCCESS;
}

predecesseur* djikstra(reseau_idf* g, uint32_t depart, uint32_t arrivee, uint32_t* cout){
    tabDist* Ms=newTabDist(g->nbStations);
    initTabDist( Ms, g->nbStations, depart);
    predecesseur* pred=newTabPred(g->nbStations);
    uint32_t xId;
    for(uint32_t i=0; i<g->nbStations; i++){
    
        xId=cherchePlusPetitDist( Ms, g->nbStations);
        if(xId>0){
            Ms[xId-1].explored=1;
            majDistPred(g->stations[xId-1], Ms, xId,  depart, pred);
        }
    }

    
    *cout=Ms[arrivee-1].val;
    return pred;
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

uint32_t cherchePlusPetitDist(tabDist* Ms, uint32_t nbstation){
    //uint32_t existence=0; //existence dune station non exploree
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

tabDist* newTabDist(uint32_t nbstation){
    tabDist* Ms=(tabDist*) malloc(sizeof(tabDist)* nbstation);
    assert(Ms!=NULL);
    return Ms;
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


Station *newStation(uint32_t numId){
    Station *s=(Station*) malloc(sizeof(Station));
    assert(s!=NULL);
    s->taille=0;
    s->tete=NULL;
    s->id=numId;
    return s;
}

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

void addConnection(Station *s, connexion *c){
    c->suivant=s->tete;
    s->tete=c;
    s->taille++;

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
        sscanf(ligne, "%u,%u,%15[^,\n]",&origine, &destination, ligneStr);

        //on la rajoute dans notre struct de graphe 
        connexion *c = newConnection(ligneStr, destination);
        addConnection(g->stations[origine - 1], c);
        
    }

    fclose(f); 
}
void afficherToutesLesStations(char** tabStation, uint32_t nbStations){
    printf("===== Liste des stations =====\n");
    for(uint32_t i = 0; i < nbStations; i++) {
        printf("%u : %s\n", i + 1, tabStation[i]);
    }
    printf("==============================\n");
}
uint32_t demanderStation(const char* message, uint32_t nbStations){
    uint32_t choix = 0;

    do {
        printf("%s (1-%u) : ", message, nbStations);
        scanf("%u", &choix);
        if (choix < 1 || choix > nbStations) {
          printf("Choix invalide. Reessayez.\n");
        }

    } while (choix < 1 || choix > nbStations);

    return choix;
}

void afficherItineraire(predecesseur* pred, char** tab_station,  uint32_t depart, uint32_t arrivee,uint32_t cout){
  uint32_t courant =arrivee;
  printf("Votre itinéraire:\n");
  while(courant!=depart){
      uint32_t predecesseur=pred[courant-1].id;
      printf("%s --(ligne:%s)-->%s\n",tab_station[predecesseur-1],pred[courant-1].ligne,tab_station[courant-1]);

      courant=predecesseur;
  }
  printf("Temps de trajet:%" PRIu32"min\n BON VOYAGE \n",cout);
}
