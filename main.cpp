#define CHEMIN_DOSSIER_DONNEES "Data/"
#define NOM_FICHIER_LISTE_FICHIER_DONNEES "data.txt"
#define NOM_FICHIER_LISTE_SORTIE "sortie.txt"

#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>
#include <cstdlib> 
#include <ctime>
#include "Instance.hpp"
#include "Solution.hpp"

using namespace std;

int Resolution(Instance* instance);
vector<vector<bool>> calculerHotelsDormables(Instance* instance);
int choisirMeilleurPOI(Instance* instance, int jour, int i_Hotel_Depart, const vector<int>& seq_jour, const Solution* uneSolution, const vector<vector<bool>>& dormable, float& f_Heure_Passee);
int choisirHotelFinJournee(Instance* instance, int jour, int i_Hotel_Depart, const vector<int>& seq_jour, const Solution* uneSolution, const vector<vector<bool>>& dormable, float f_Heure_Passee);
vector<int> genererChaineHotelsAleatoire(Instance* instance, const vector<vector<bool>>& dormable);
Solution* construireAvecChaine(Instance* instance, const vector<int>& chaineHotels);


int main(int argc, const char* argv[])
{
    try
    {
        string s_tmp;
        string s_chemin = CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_FICHIER_DONNEES);

        ifstream fichier(s_chemin.c_str(), std::ios::in);std::ofstream fichier_Sortie_Resume;
        s_chemin = CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_SORTIE);
        ofstream fichier_Sortie(s_chemin.c_str(), std::ios::out | std::ios::app);

        if (fichier)
        {
            if (fichier_Sortie)
            {
                fichier_Sortie << " Fichier données\t Tps de résolution \t Best solution" << endl;
                getline(fichier, s_tmp);
                while (s_tmp != "")
                {
                    Instance* instance = new Instance();
                    chrono::time_point<chrono::system_clock> chrono_start, chrono_end;
                    chrono::duration<double> elapsed;
                    int i_best_solution_score = 0;
                    s_chemin = CHEMIN_DOSSIER_DONNEES;
                    cout << " Résolution de " << s_tmp << endl;
                    s_chemin.append(s_tmp);
                    s_chemin.erase(remove(s_chemin.begin(), s_chemin.end(), '\r'), s_chemin.end());
                    s_chemin.erase(remove(s_chemin.begin(), s_chemin.end(), '\n'), s_chemin.end());

                    instance->chargement_Instance(s_chemin);
                    chrono_start = chrono::system_clock::now();
                    i_best_solution_score = Resolution(instance);
                    cout << " Fin de résolution de " << s_tmp << endl;
                    chrono_end = chrono::system_clock::now();
                    elapsed = chrono_end - chrono_start;
                    fichier_Sortie << s_chemin << "\t" << elapsed.count() << "\t" << i_best_solution_score << endl;
                    s_tmp = "";
                    getline(fichier, s_tmp);
                    delete instance;
                }
                fichier_Sortie.close();
            }
            else
            {
                cout << " Erreur lecture des données : chemin vers la sortie non valide. " << endl;
            }
            fichier.close();
        }
        else
        {
            cout << " Erreur lecture des données : chemin listant l'ensemble des données non valide. " << endl;
        }
    }

    catch (string err)
    {
        cout << "Erreur fatale : " << endl;
        cout << err << endl;
    }
    return 0;
}

// CALCUL DES HOTELS DORMABLES
vector<vector<bool>> calculerHotelsDormables(Instance* instance) {
    int i_Nb_Jour = instance->get_Nombre_Jour();
    int i_Nb_Hotel = instance->get_Nombre_Hotel();
    int i_Hotel_Arr = instance->get_Id_Hotel_Arrivee();
  
    // Tableau 2D de bool
    // Pour savoir si on peut dormir à l'hotel h le jour j : dormable[j][h]
    vector<vector<bool>> dormable(i_Nb_Jour, vector<bool>(i_Nb_Hotel, false));

    dormable[i_Nb_Jour - 1][i_Hotel_Arr] = true; //Le dernier jour on doit être à l'hotel d'arrivée

    for (int j = i_Nb_Jour - 2; j >= 0; j--) { //On parcourt les jours à l'envers
        float f_Budget_Lendemain = instance->get_POI_Duree_Max_Voyage(j + 1);

        // Si on peut dormir au h2 le lendemain, on peut dormir à h1 aujourd'hui
        for (int h1 = 0; h1 < i_Nb_Hotel; h1++) {
            for (int h2 = 0; h2 < i_Nb_Hotel; h2++) {
                if (dormable[j + 1][h2] == true && instance->get_distance_Hotel_Hotel(h1, h2) <= f_Budget_Lendemain) {
                    dormable[j][h1] = true;
                    break;
                }
            }
        }
    }
    return dormable;
}


// SELECTION DU MEILLEUR POI
// --> Plus proche POI puis meilleur score
int choisirMeilleurPOI(Instance* instance, int jour, int i_Hotel_Depart, const vector<int>& seq_jour, const Solution* uneSolution, const vector<vector<bool>>& dormable, float& f_Heure_Passee) {
    int i_Nb_POI = instance->get_Nombre_POI();
    int i_Nb_Hotel = instance->get_Nombre_Hotel();

    int i_Meilleur_POI = -1;            // Initalisation du "meilleur" POI entre chaque visite de POI
    float f_Meilleure_fermeture = 10000.0;
    int i_Meilleur_Score = -1;
    float f_Meilleur_Cout_Temps = 10000.0;
    float f_Meilleure_Heure_Depart = 0;
    float f_Duree;

    for (int i = 0; i < i_Nb_POI; i++) { // Parcours de chaque POI pour trouver le meilleur
        bool b_Deja_Visite = (find(seq_jour.begin(), seq_jour.end(), i) != seq_jour.end()); //Vérification de si on a déjà visité le POI
        if (!b_Deja_Visite) {
            for (const auto& seq_precedente : uneSolution->v_v_Sequence_Id_Par_Jour) {
                if (find(seq_precedente.begin(), seq_precedente.end(), i) != seq_precedente.end()) {
                    b_Deja_Visite = true;
                    break;
                }
            }
        }
        if (b_Deja_Visite) {
            continue;
        }

        if (!seq_jour.empty()) { //Si on a djà visité des POI aujourd'hui
            f_Duree = instance->get_distance_POI_POI(seq_jour.back(), i);
        }
        else if (jour == 0) { // Si on a jamais visité ded POI et que c'est le premier jour = on part de l'hotel de depart
            f_Duree = instance->get_distance_Hotel_POI(i_Hotel_Depart, i); //On calcule le temps (distance) qu'on met de l'hotel au POI
        }
        else { //Si on a pas encore visité de POI aujourd'hui, mais d'autres jours si
            f_Duree = instance->get_distance_Hotel_POI(uneSolution->v_Id_Hotel_Intermedaire.back(), i);
        }

        float f_Heure_Arrivee = f_Heure_Passee + f_Duree; //Calcul de l'heure d'arrivée au POI 
        if (f_Heure_Arrivee > instance->get_POI_Heure_fermeture(i)) { //Si l'heure d'arrivée est plus tard que l'heure de fermeture du POI on passe au prochain POI
            continue;
        }

        float f_Attente = max(0.0f, instance->get_POI_Heure_ouverture(i) - f_Heure_Arrivee); //On calcule le temps d'attente au POI s'il n'est pas encore ouvert
        float f_Heure_Depart = max(f_Heure_Arrivee, instance->get_POI_Heure_ouverture(i)); //On calcule l'heure de départ du POI, après visite             
        float f_Cout_Temps = f_Duree + f_Attente; //Le temps que ça coute d'aller au POI + d'attendre l'ouverture


        bool b_Retour_Hotel_possible = false;
        for (int h = 0; h < i_Nb_Hotel;h++) { //Parcours de tous les hôtels

            if (dormable[jour][h] == true) { // Verification de si on peut dormir à l'hotel
                if (f_Heure_Passee + f_Cout_Temps + instance->get_distance_Hotel_POI(h, i) <= instance->get_POI_Duree_Max_Voyage(jour)) {
                    //Vérification que l'on peut retourner à l'hôtel d'arrivée après avoir visité le POI
                    b_Retour_Hotel_possible = true;
                    break;
                }
            }
        }

        if (b_Retour_Hotel_possible == false) { //Si on ne peut pas retouner à l'hôtel on passe au prochain POI
            continue;
        }

        bool b_Est_Meilleur = false; //On vérifie si le POI est meilleur que notre meilleur actuel
        if (f_Cout_Temps < f_Meilleur_Cout_Temps) { //On vérifie si on y accède plus rapidement
            b_Est_Meilleur = true;
        }
        else if (f_Cout_Temps - f_Meilleur_Cout_Temps == 0.0) { //Si c'est le même temps d'accès
            if (instance->get_POI_Score(i) > i_Meilleur_Score) { //On cherche le meilleur score
                b_Est_Meilleur = true;
            }
            else if (instance->get_POI_Score(i) == i_Meilleur_Score) { //Si les deux ont le même score
                if (instance->get_POI_Heure_fermeture(i) < f_Meilleure_fermeture) { //On vérifie quel POI ferme le plus tôt
                    b_Est_Meilleur = true;
                }
            }
        }

        if (b_Est_Meilleur == true) { //Si le POI qu'on regarde est meilleur, on met tout à jour
            i_Meilleur_POI = i;
            f_Meilleure_fermeture = instance->get_POI_Heure_fermeture(i);
            i_Meilleur_Score = instance->get_POI_Score(i);
            f_Meilleur_Cout_Temps = f_Cout_Temps;
            f_Meilleure_Heure_Depart = f_Heure_Depart;

        }
    }

    if (i_Meilleur_POI != -1) { //Si Aucun POI n'est bien, on arrête tout
        f_Heure_Passee = f_Meilleure_Heure_Depart;
    }
    return i_Meilleur_POI;
}


// SELECTION DE L'HOTEL
// --> Plus proche et où on peut dormir
int choisirHotelFinJournee(Instance* instance, int jour, int i_Hotel_Depart, const vector<int>& seq_jour, const Solution* uneSolution, const vector<vector<bool>>& dormable, float f_Heure_Passee) {
    int i_Nb_Hotel = instance->get_Nombre_Hotel();
    int i_Meilleur_Hotel = -1;
    float f_Meilleure_Distance = 10000.0;
    float f_Temps_Restant = instance->get_POI_Duree_Max_Voyage(jour) - f_Heure_Passee;

    for (int h = 0; h < i_Nb_Hotel;h++) {
        if (dormable[jour][h] == true) {
            float f_Dist_Hotel;
            if (seq_jour.empty()) { //Si aucun POI a été visité
                int i_Hotel_Matin;
                if (jour == 0) {
                    i_Hotel_Matin = i_Hotel_Depart;
                }
                else {
                    i_Hotel_Matin = uneSolution->v_Id_Hotel_Intermedaire.back();
                }
                f_Dist_Hotel = instance->get_distance_Hotel_Hotel(i_Hotel_Matin, h);
            }
            else {
                f_Dist_Hotel = instance->get_distance_Hotel_POI(h, seq_jour.back());
            }

            if (f_Dist_Hotel <= f_Temps_Restant && f_Dist_Hotel < f_Meilleure_Distance) {
                f_Meilleure_Distance = f_Dist_Hotel;
                i_Meilleur_Hotel = h;
            }
        }
    }
    return i_Meilleur_Hotel;
}

// Parcours d'hotels aléatoire
vector<int> genererChaineHotelsAleatoire(Instance* instance, const vector<vector<bool>>& dormable) {
    int i_Nb_Jour = instance->get_Nombre_Jour();
    int i_Nb_Hotel = instance->get_Nombre_Hotel();
    int i_Hotel_Courant = instance->get_Id_Hotel_depart();
    int i_Hotel_Arr = instance->get_Id_Hotel_Arrivee();

    vector<int> chaine;
    if (i_Nb_Jour <= 1) return chaine;

    for (int j = 0; j < i_Nb_Jour - 1; j++) {
        float f_Budget = instance->get_POI_Duree_Max_Voyage(j);
        vector<pair<float, int>> candidats; 

        for (int h = 0; h < i_Nb_Hotel; h++) {
            float f_Distance_Etape = instance->get_distance_Hotel_Hotel(i_Hotel_Courant, h);
            if (dormable[j][h] == true && f_Distance_Etape <= f_Budget) {
                float f_Distance_Fin = instance->get_distance_Hotel_Hotel(h, i_Hotel_Arr);
                candidats.push_back({ f_Distance_Etape + 0.5 * f_Distance_Fin, h });
            }
        }

        sort(candidats.begin(), candidats.end());
        int i_limite = min((int)candidats.size(), (int)candidats.size()); //Tirage au sort parmis les X meilleurs // A MODIFIER
        int i_index_choisi = rand() % i_limite;
        int i_Hotel_Choisi = candidats[i_index_choisi].second;

        chaine.push_back(i_Hotel_Choisi);
        i_Hotel_Courant = i_Hotel_Choisi;
    }
    return chaine;
}


// CONSTRUCTION DU PARCOURS DES POI A PARTIR DE LA SUITE D'HOTELS
Solution* construireAvecChaine(Instance* instance, const vector<int>& chaineHotels) {
    Solution* nouvelle_solution = new Solution();
    int i_Nb_Jour = instance->get_Nombre_Jour();
    int i_Nb_POI = instance->get_Nombre_POI();

    nouvelle_solution->v_Id_Hotel_Intermedaire = chaineHotels;
    vector<bool> Deja_Visite(i_Nb_POI, false);

    for (int j = 0; j < i_Nb_Jour; j++) {
        nouvelle_solution->v_Date_Depart.push_back(0.0);
        vector<int> seq_jour;
        float f_Heure_Passee = 0.0;
        float f_Budget = instance->get_POI_Duree_Max_Voyage(j);

        int i_Hotel_Dep;
        if (j == 0) {
            i_Hotel_Dep = instance->get_Id_Hotel_depart();
        }
        else {
            i_Hotel_Dep = chaineHotels[j - 1];
        }

        int i_Hotel_Arr;
        if (j == i_Nb_Jour - 1) {
            i_Hotel_Arr = instance->get_Id_Hotel_Arrivee();
        }
        else {
            i_Hotel_Arr = chaineHotels[j];
        }

        while (true) {
            int i_Meilleur_POI = -1;
            float f_Meilleur_Cout_Temps = 10000.0;
            int i_Meilleur_Score = -1;
            float f_Meilleure_fermeture = 10000.0;
            float f_Meilleure_Heure_Depart = 0.0;

            for (int i = 0; i < i_Nb_POI; i++) {
                if (Deja_Visite[i] == true) {
                    continue;
                }
                
                float f_Duree;
                if (seq_jour.empty()) {
                    f_Duree = instance->get_distance_Hotel_POI(i_Hotel_Dep, i);
                }
                else {
                    f_Duree = instance->get_distance_POI_POI(seq_jour.back(), i);
                }

                float f_Heure_Arrivee = f_Heure_Passee + f_Duree;
                if (f_Heure_Arrivee > instance->get_POI_Heure_fermeture(i)) {
                    continue;
                }

                float f_Attente = 0.0;
                if (instance->get_POI_Heure_ouverture(i) > f_Heure_Arrivee) {
                    f_Attente = instance->get_POI_Heure_ouverture(i) - f_Heure_Arrivee;
                }

                float f_Heure_Depart = max(f_Heure_Arrivee, instance->get_POI_Heure_ouverture(i));

                float f_Cout_Temps = f_Duree + f_Attente;

                if (f_Heure_Passee + f_Cout_Temps + instance->get_distance_Hotel_POI(i_Hotel_Arr, i) > f_Budget) {
                    continue;
                }

                bool b_Est_Meilleur = false;
                if (f_Cout_Temps < f_Meilleur_Cout_Temps) {
                    b_Est_Meilleur = true;
                }
                else if (f_Cout_Temps - f_Meilleur_Cout_Temps == 0.0) {
                    if (instance->get_POI_Score(i) > i_Meilleur_Score) {
                        b_Est_Meilleur = true;
                    }
                    else if (instance->get_POI_Score(i) == i_Meilleur_Score) {
                        if (instance->get_POI_Heure_fermeture(i) < f_Meilleure_fermeture) {
                            b_Est_Meilleur = true;
                        }
                    }
                }

                if (b_Est_Meilleur == true) {
                    i_Meilleur_POI = i;
                    f_Meilleur_Cout_Temps = f_Cout_Temps;
                    i_Meilleur_Score = instance->get_POI_Score(i);
                    f_Meilleure_fermeture = instance->get_POI_Heure_fermeture(i);
                    f_Meilleure_Heure_Depart = f_Heure_Depart;
                }
            }
            
            if (i_Meilleur_POI == -1) {
                break;
            }

            seq_jour.push_back(i_Meilleur_POI);
            Deja_Visite[i_Meilleur_POI] = true;
            f_Heure_Passee = f_Meilleure_Heure_Depart;
            nouvelle_solution->i_valeur_fonction_objectif += instance->get_POI_Score(i_Meilleur_POI);
        }
        nouvelle_solution->v_v_Sequence_Id_Par_Jour.push_back(seq_jour);
    
    }
    return nouvelle_solution;
}



int Resolution(Instance* instance)
{
    int i_val_Retour_Fct_obj = 0;
    Solution* uneSolution = new Solution();

    /*INITIALISATION D'UN SOLUTION EN DUR POUR L'INSTANCE 1 */
    /*    v_i_tmp.clear();
        uneSolution->v_Id_Hotel_Intermedaire.push_back(2);
        uneSolution->v_Date_Depart.push_back(0.0);
        uneSolution->v_Date_Depart.push_back(0.0);
        v_i_tmp ={0, 2, 5, 9, 14, 21, 28, 20, 27, 35, 42, 36, 29, 22, 30, 31};
        uneSolution->v_v_Sequence_Id_Par_Jour.push_back(v_i_tmp);
        v_i_tmp ={24, 32, 40, 33, 25, 19, 26, 34, 41, 47, 52, 56, 59, 61};
        uneSolution->v_v_Sequence_Id_Par_Jour.push_back(v_i_tmp);
        uneSolution->i_valeur_fonction_objectif=816;
    /* */

    int i_Nb_Jour = instance->get_Nombre_Jour();
    int i_Hotel_Depart = instance->get_Id_Hotel_depart();
    

    vector<vector<bool>> dormable = calculerHotelsDormables(instance); 


    for (int j = 0; j < i_Nb_Jour; j++) { //On parcourt chaque jour
        uneSolution->v_Date_Depart.push_back(0.0);
        vector<int> seq_jour;
        float f_Heure_Passee = 0.0;


        while (true) { 
            // Choix du Meilleur POI avec la fonction
            int i_Meilleur_POI = choisirMeilleurPOI(instance, j, i_Hotel_Depart, seq_jour, uneSolution, dormable, f_Heure_Passee); 
            

            if (i_Meilleur_POI == -1) { //Si Aucun POI n'est bien, on arrête tout
                break;
            }

            seq_jour.push_back(i_Meilleur_POI);  
            uneSolution->i_valeur_fonction_objectif += instance->get_POI_Score(i_Meilleur_POI);
        }

        if (j < i_Nb_Jour - 1) {
            int i_Meilleur_Hotel = choisirHotelFinJournee(instance, j, i_Hotel_Depart, seq_jour, uneSolution, dormable, f_Heure_Passee);
            uneSolution->v_Id_Hotel_Intermedaire.push_back(i_Meilleur_Hotel);
        }

        uneSolution->v_v_Sequence_Id_Par_Jour.push_back(seq_jour);
    }

    // MULTI-START ICI
    Solution* meilleureSolution = uneSolution; 

    if (i_Nb_Jour > 1 && instance->get_Nombre_Hotel() > 2) {
        srand(42);
        int K = 5000; //A MODIFIER

        for (int k = 0; k < K; k++) {
            vector<int> chaine = genererChaineHotelsAleatoire(instance, dormable);
            Solution* candidate = construireAvecChaine(instance, chaine);

     
            if (candidate->i_valeur_fonction_objectif > meilleureSolution->i_valeur_fonction_objectif) {
                delete meilleureSolution;
                meilleureSolution = candidate;
            }
            else {
                delete candidate;
            }
        }
    }
    
    //uneSolution->Verification_Solution(instance);
    meilleureSolution->Verification_Solution(instance);

    /*
    //AFFICHAGE DES HOTELS :
    cout << "Hotels ou on a dormi : ";
    for (int h : meilleureSolution->v_Id_Hotel_Intermedaire) {
        cout << h << " ";
    }
    cout << endl;
    //FIN
    */

    //i_val_Retour_Fct_obj = uneSolution->i_valeur_fonction_objectif;
    //delete uneSolution;
    i_val_Retour_Fct_obj = meilleureSolution->i_valeur_fonction_objectif;
    delete meilleureSolution;    
    return i_val_Retour_Fct_obj;
}