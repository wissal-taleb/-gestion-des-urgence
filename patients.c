#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FICHIER "urgences.txt"

typedef enum { ATTENTE, CONSULTATION, TRAITE } Etat;

typedef struct Patient {
    int id;
    char nom[50];
    char prenom[50];
    int heure_arrivee;    
    int urgence;           
    char service[50];
    Etat etat;
    struct Patient *suiv;
} Patient;

void vider_buffer(void){
    int c;
    while((c = getchar()) != '\n' && c != EOF);
}

const char *texte_etat(Etat e){
    switch(e){
        case ATTENTE:      return "En attente";
        case CONSULTATION: return "En consultation";
        default:           return "Traite";
    }
}

void afficher_patient(const Patient *p){
    printf("ID %d | %s %s | urgence %d | arrivee %02d:%02d | service %s | %s\n",
           p->id, p->nom, p->prenom, p->urgence,
           p->heure_arrivee / 60, p->heure_arrivee % 60,
           p->service, texte_etat(p->etat));
}

void ajouter_en_fin(Patient **tete, Patient *p){
    p->suiv = NULL;
    Patient **cur = tete;
    while(*cur != NULL){
        cur = &(*cur)->suiv;
    }
    *cur = p;
}

Patient *creer_patient(void){
    Patient *p = malloc(sizeof(Patient));
    if(p == NULL){
        return NULL;
    }

    int h, m;

    printf("Identifiant : ");
    scanf("%d", &p->id);

    printf("Nom : ");
    scanf("%49s", p->nom);

    printf("Prenom : ");
    scanf("%49s", p->prenom);

    printf("Heure d'arrivee (HH MM) : ");
    scanf("%d %d", &h, &m);
    p->heure_arrivee = h * 60 + m;

    do {
        printf("Urgence (1 = critique, 2 = urgent, 3 = normal) : ");
        scanf("%d", &p->urgence);
    } while(p->urgence < 1 || p->urgence > 3);

    printf("Service : ");
    scanf("%49s", p->service);

    vider_buffer();

    p->etat = ATTENTE;
    p->suiv = NULL;
    return p;
}

int inserer(Patient **tete, Patient *nouveau){
    for(Patient *p = *tete; p != NULL; p = p->suiv){
        if(p->id == nouveau->id){
            return 0;                
        }
    }

    Patient **cur = tete;
    while(*cur != NULL && (*cur)->urgence <= nouveau->urgence){
        cur = &(*cur)->suiv;
    }

    nouveau->suiv = *cur;
    *cur = nouveau;
    return 1;
}

Patient *traiter_suivant(Patient **tete){
    if(*tete == NULL){
        return NULL;
    }
    Patient *p = *tete;
    *tete = p->suiv;
    p->suiv = NULL;
    p->etat = CONSULTATION;
    return p;
}

Patient *detacher(Patient **tete, int id){
    Patient **cur = tete;
    while(*cur != NULL){
        if((*cur)->id == id){
            Patient *trouve = *cur;
            *cur = trouve->suiv;
            trouve->suiv = NULL;
            return trouve;
        }
        cur = &(*cur)->suiv;
    }
    return NULL;
}

void supprimer(Patient **tete, int id){
    Patient *p = detacher(tete, id);
    if(p != NULL){
        free(p);
    } else {
        printf("Patient introuvable.\n");
    }
}

int modifier_urgence(Patient **tete, int id, int nouvelle){
    Patient *p = detacher(tete, id);
    if(p == NULL){
        return 0;
    }
    p->urgence = nouvelle;
    if(!inserer(tete, p)){
        free(p);
        return 0;
    }
    return 1;
}

Patient *rechercher(Patient *tete, int id){
    for(Patient *p = tete; p != NULL; p = p->suiv){
        if(p->id == id){
            return p;
        }
    }
    return NULL;
}

void afficher(Patient *tete){
    if(tete == NULL){
        printf("La liste est vide.\n");
        return;
    }
    int rang = 1;
    for(Patient *p = tete; p != NULL; p = p->suiv){
        printf("%d. ", rang++);
        afficher_patient(p);
    }
}

int compter(Patient *tete){
    int n = 0;
    for(Patient *p = tete; p != NULL; p = p->suiv){
        n++;
    }
    return n;
}

void liberer(Patient **tete){
    while(*tete != NULL){
        Patient *p = *tete;
        *tete = p->suiv;
        free(p);
    }
}

int contient_id(Patient *tete, int id){
    for(Patient *p = tete; p != NULL; p = p->suiv){
        if(p->id == id){
            return 1;
        }
    }
    return 0;
}

void separer_par_urgence(Patient *src, Patient **critiques, Patient **autres){
    *critiques = NULL;
    *autres = NULL;
    Patient **fin1 = critiques;
    Patient **fin2 = autres;

    while(src != NULL){
        Patient *p = src;
        src = src->suiv;
        p->suiv = NULL;

        if(p->urgence == 1){
            *fin1 = p;
            fin1 = &p->suiv;
        } else {
            *fin2 = p;
            fin2 = &p->suiv;
        }
    }
}

Patient *fusionner(Patient *a, Patient *b){
    Patient *tete = NULL;
    Patient **fin = &tete;

    while(a != NULL || b != NULL){
        Patient *p;

        if(b == NULL ||
           (a != NULL && (a->urgence < b->urgence ||
                         (a->urgence == b->urgence && a->heure_arrivee <= b->heure_arrivee)))){
            p = a;
            a = a->suiv;
        } else {
            p = b;
            b = b->suiv;
        }

        p->suiv = NULL;

        if(contient_id(tete, p->id)){
            free(p);
        } else {
            *fin = p;
            fin = &p->suiv;
        }
    }
    return tete;
}

Patient *lire_liste_secondaire(void){
    Patient *tete = NULL;
    int n;

    printf("Nombre de patients dans la deuxieme liste : ");
    scanf("%d", &n);
    vider_buffer();

    for(int i = 0; i < n; i++){
        Patient *p = creer_patient();
        if(p == NULL){
            break;
        }
        if(!inserer(&tete, p)){
            printf("Identifiant deja existant, patient ignore.\n");
            free(p);
        }
    }
    return tete;
}

Patient *kieme_depuis_fin(Patient *tete, int k){
    if(k < 1){
        return NULL;
    }

    Patient *rapide = tete;
    for(int i = 0; i < k; i++){
        if(rapide == NULL){
            return NULL;
        }
        rapide = rapide->suiv;
    }

    Patient *lent = tete;
    while(rapide != NULL){
        rapide = rapide->suiv;
        lent = lent->suiv;
    }
    return lent;
}

int supprimer_doublons(Patient *tete){
    int supprimes = 0;

    for(Patient *p = tete; p != NULL; p = p->suiv){
        Patient *prev = p;
        Patient *q = p->suiv;

        while(q != NULL){
            if(q->id == p->id){
                prev->suiv = q->suiv;
                free(q);
                q = prev->suiv;
                supprimes++;
            } else {
                prev = q;
                q = q->suiv;
            }
        }
    }
    return supprimes;
}

void niveau_plus_frequent(Patient *tete){
    if(tete == NULL){
        printf("La liste d'attente est vide.\n");
        return;
    }

    int compte[4] = {0};
    for(Patient *p = tete; p != NULL; p = p->suiv){
        compte[p->urgence]++;
    }

    int max = 0;
    for(int n = 1; n <= 3; n++){
        if(compte[n] > max){
            max = compte[n];
        }
    }

    printf("Niveau(x) le(s) plus frequent(s) avec %d patient(s) :", max);
    for(int n = 1; n <= 3; n++){
        if(compte[n] == max){
            printf(" %d", n);
        }
    }
    printf("\n");
}

void statistiques(Patient *attente, Patient *traites){
    int total = compter(attente);
    int niveaux[4] = {0};

    for(Patient *p = attente; p != NULL; p = p->suiv){
        niveaux[p->urgence]++;
    }

    printf("\n--- Statistiques ---\n");
    printf("1. Patients en attente : %d\n", total);

    printf("2. Patients par niveau d'urgence :\n");
    for(int n = 1; n <= 3; n++){
        double pourcentage = total > 0 ? 100.0 * niveaux[n] / total : 0.0;
        printf("   Niveau %d : %d patient(s) (%.1f %%)\n", n, niveaux[n], pourcentage);
    }

    printf("3. Patients pris en charge : %d\n", compter(traites));

    printf("4. Patients par service (en attente) :\n");
    for(Patient *p = attente; p != NULL; p = p->suiv){
        int deja_affiche = 0;
        for(Patient *q = attente; q != p; q = q->suiv){
            if(strcmp(q->service, p->service) == 0){
                deja_affiche = 1;
                break;
            }
        }
        if(!deja_affiche){
            int n = 0;
            for(Patient *q = attente; q != NULL; q = q->suiv){
                if(strcmp(q->service, p->service) == 0){
                    n++;
                }
            }
            printf("   %s : %d patient(s)\n", p->service, n);
        }
    }

    printf("5. Niveau d'urgence le plus represente : ");
    niveau_plus_frequent(attente);
}

int sauvegarder(Patient *attente, Patient *traites, const char *nomfichier){
    FILE *f = fopen(nomfichier, "w");
    if(f == NULL){
        return 0;
    }

    for(Patient *p = attente; p != NULL; p = p->suiv){
        fprintf(f, "0 %d %d %s %s %d %d %s\n",
                (int)p->etat, p->id, p->nom, p->prenom,
                p->heure_arrivee, p->urgence, p->service);
    }
    for(Patient *p = traites; p != NULL; p = p->suiv){
        fprintf(f, "1 %d %d %s %s %d %d %s\n",
                (int)p->etat, p->id, p->nom, p->prenom,
                p->heure_arrivee, p->urgence, p->service);
    }

    fclose(f);
    return 1;
}

int charger(Patient **attente, Patient **traites, const char *nomfichier){
    FILE *f = fopen(nomfichier, "r");
    if(f == NULL){
        return 0;
    }

    liberer(attente);
    liberer(traites);

    int liste, etat;
    while(1){
        Patient *p = malloc(sizeof(Patient));
        if(p == NULL){
            break;
        }
        if(fscanf(f, "%d %d %d %49s %49s %d %d %49s",
                  &liste, &etat, &p->id, p->nom, p->prenom,
                  &p->heure_arrivee, &p->urgence, p->service) != 8){
            free(p);
            break;
        }

        p->etat = (Etat)etat;
        p->suiv = NULL;

        if(liste == 0){
            if(!inserer(attente, p)){
                free(p);
            }
        } else {
            ajouter_en_fin(traites, p);
        }
    }

    fclose(f);
    return 1;
}

int main(void){
    Patient *tete = NULL;      
    Patient *traites = NULL;   
    int choix;

    do {
        printf("\n--- Gestion des urgences ---\n");
        printf("1. Enregistrer un patient\n");
        printf("2. Prendre en charge le patient suivant\n");
        printf("3. Supprimer un patient\n");
        printf("4. Modifier le niveau d'urgence\n");
        printf("5. Rechercher un patient\n");
        printf("6. Afficher la liste d'attente\n");
        printf("7. Compter les patients en attente\n");
        printf("8. Separer les patients selon leur urgence\n");
        printf("9. Fusionner avec une autre liste\n");
        printf("10. Rechercher le k-ieme patient depuis la fin\n");
        printf("11. Supprimer les doublons\n");
        printf("12. Niveau d'urgence le plus frequent\n");
        printf("13. Afficher les statistiques\n");
        printf("14. Sauvegarder les donnees\n");
        printf("15. Charger les donnees\n");
        printf("16. Afficher les patients pris en charge\n");
        printf("0. Quitter\n");
        printf("Choix : ");
        scanf("%d", &choix);
        vider_buffer();

        switch(choix){
            case 1: {
                Patient *p = creer_patient();
                if(p == NULL){
                    printf("Erreur d'allocation.\n");
                    break;
                }
                if(inserer(&tete, p)){
                    printf("Patient enregistre.\n");
                } else {
                    printf("Identifiant deja existant : enregistrement refuse.\n");
                    free(p);
                }
                break;
            }
            case 2: {
                Patient *p = traiter_suivant(&tete);
                if(p == NULL){
                    printf("Aucun patient en attente.\n");
                } else {
                    printf("Prise en charge : %s %s (ID %d)\n", p->nom, p->prenom, p->id);
                    ajouter_en_fin(&traites, p);
                }
                break;
            }
            case 3: {
                int id;
                printf("Identifiant du patient : ");
                scanf("%d", &id);
                vider_buffer();
                supprimer(&tete, id);
                break;
            }
            case 4: {
                int id, nouvelle;
                printf("Identifiant du patient : ");
                scanf("%d", &id);
                printf("Nouveau niveau (1-3) : ");
                scanf("%d", &nouvelle);
                vider_buffer();
                if(nouvelle < 1 || nouvelle > 3){
                    printf("Niveau invalide.\n");
                } else if(modifier_urgence(&tete, id, nouvelle)){
                    printf("Niveau modifie.\n");
                } else {
                    printf("Patient introuvable.\n");
                }
                break;
            }
            case 5: {
                int id;
                printf("Identifiant du patient : ");
                scanf("%d", &id);
                vider_buffer();
                Patient *p = rechercher(tete, id);
                if(p == NULL){
                    printf("Patient introuvable.\n");
                } else {
                    afficher_patient(p);
                }
                break;
            }
            case 6:
                afficher(tete);
                break;
            case 7:
                printf("Patients en attente : %d\n", compter(tete));
                break;
            case 8: {
                Patient *critiques, *autres;
                separer_par_urgence(tete, &critiques, &autres);
                tete = NULL;

                printf("Liste 1 (critique) :\n");
                afficher(critiques);
                printf("Liste 2 (urgent et normal) :\n");
                afficher(autres);

                tete = fusionner(critiques, autres);
                printf("La liste initiale a ete restauree.\n");
                break;
            }
            case 9: {
                Patient *seconde = lire_liste_secondaire();
                tete = fusionner(tete, seconde);
                printf("Fusion effectuee. Patients en attente : %d\n", compter(tete));
                break;
            }
            case 10: {
                int k;
                printf("Valeur de k : ");
                scanf("%d", &k);
                vider_buffer();
                Patient *p = kieme_depuis_fin(tete, k);
                if(p == NULL){
                    printf("Position invalide.\n");
                } else {
                    afficher_patient(p);
                }
                break;
            }
            case 11:
                printf("%d doublon(s) supprime(s).\n", supprimer_doublons(tete));
                break;
            case 12:
                niveau_plus_frequent(tete);
                break;
            case 13:
                statistiques(tete, traites);
                break;
            case 14:
                if(sauvegarder(tete, traites, FICHIER)){
                    printf("Donnees sauvegardees dans %s.\n", FICHIER);
                } else {
                    printf("Erreur lors de la sauvegarde.\n");
                }
                break;
            case 15:
                if(charger(&tete, &traites, FICHIER)){
                    printf("Donnees chargees depuis %s.\n", FICHIER);
                } else {
                    printf("Fichier introuvable ou illisible.\n");
                }
                break;
            case 16:
                afficher(traites);
                break;
            case 0:
                break;
            default:
                printf("Choix invalide.\n");
        }
    } while(choix != 0);

    liberer(&tete);
    liberer(&traites);
    return 0;
}