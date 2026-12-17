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

int calculerScoreSolution(Instance* instance, const Solution& sol);
int hotelFinJourneeEffectif(Instance* instance, const Solution& sol, int jour);
bool jourValide(Instance* instance, const Solution& sol, int jour, const std::vector<int>& seq_jour, int id_hotel_fin);
bool voisinRemove2Insert1(Instance* instance, Solution& sol);
bool voisinRemove1Insert2(Instance* instance, Solution& sol);
bool voisinInsert1(Instance* instance, Solution& sol);
bool voisinRelocateInterJours(Instance* instance, Solution& sol);
void rechercheLocale(Instance* instance, Solution& meilleureSol);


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




// Calcule la somme des scores d'une solution
int calculerScoreSolution(Instance* instance, const Solution& solution) {
    int total = 0;
    for (const auto& seq_jour : solution.v_v_Sequence_Id_Par_Jour) {
        for (int id_poi : seq_jour) {
            total += instance->get_POI_Score(id_poi);
        }
    }
    return total;
}


// Retourne l'hôtel de fin de journée effectif pour le jour j
int hotelFinJourneeEffectif(Instance* instance, const Solution& solution, int jour) {
    int nb_jours = instance->get_Nombre_Jour();
    if (jour >= nb_jours - 1) {
        return instance->get_Id_Hotel_Arrivee();
    }
    if (jour < (int)solution.v_Id_Hotel_Intermedaire.size()) {
        return solution.v_Id_Hotel_Intermedaire[jour];
    }
    return instance->get_Id_Hotel_Arrivee();
}


// Vérifie fenêtres horaires + durée max jusqu'à l'hôtel de fin de journée sur un jour donné
bool jourValide(Instance* instance, const Solution& solution, int jour, const vector<int>& seq_jour, int id_hotel_fin) {
    if (id_hotel_fin < 0 || id_hotel_fin >= instance->get_Nombre_Hotel()) {
        return false;
    }

    float date_depart = (jour < (int)solution.v_Date_Depart.size()) ? solution.v_Date_Depart[jour] : 0.0f;
    float f_date = date_depart;
    int id_hotel_debut = (jour == 0) ? instance->get_Id_Hotel_depart() : solution.v_Id_Hotel_Intermedaire[jour - 1];

    if (id_hotel_debut < 0 || id_hotel_debut >= instance->get_Nombre_Hotel()) {
        return false;
    }

    if (seq_jour.empty()) {
        f_date += instance->get_distance_Hotel_Hotel(id_hotel_debut, id_hotel_fin);
        return (f_date - date_depart) <= instance->get_POI_Duree_Max_Voyage(jour);
    }

    f_date += instance->get_distance_Hotel_POI(id_hotel_debut, seq_jour[0]);

    for (size_t k = 0; k < seq_jour.size(); ++k) {
        int poi = seq_jour[k];
        if (f_date < instance->get_POI_Heure_ouverture(poi)) {
            f_date = instance->get_POI_Heure_ouverture(poi);
        }
        else if (f_date > instance->get_POI_Heure_fermeture(poi)) {
            return false;
        }

        if (k + 1 < seq_jour.size()) {
            f_date += instance->get_distance_POI_POI(poi, seq_jour[k + 1]);
        }
    }

    f_date += instance->get_distance_Hotel_POI(id_hotel_fin, seq_jour.back());
    return (f_date - date_depart) <= instance->get_POI_Duree_Max_Voyage(jour);
}


// Pré-filtre rapide : vérifie si la somme des distances seules dépasse déjà la durée max du jour
bool depasseDureeMin(Instance* instance, const Solution& sol, int jour, const std::vector<int>& seq_jour, int id_hotel_fin) {
    if (id_hotel_fin < 0 || id_hotel_fin >= instance->get_Nombre_Hotel()) {
        return true;
    }

    float date_depart = (jour < (int)sol.v_Date_Depart.size()) ? sol.v_Date_Depart[jour] : 0.0f;
    int id_hotel_debut = (jour == 0) ? instance->get_Id_Hotel_depart() : sol.v_Id_Hotel_Intermedaire[jour - 1];
    if (id_hotel_debut < 0 || id_hotel_debut >= instance->get_Nombre_Hotel()) {
        return true;
    }

    float duree_min = 0.0f;
    if (seq_jour.empty()) {
        duree_min = instance->get_distance_Hotel_Hotel(id_hotel_debut, id_hotel_fin);
    }
    else {
        duree_min += instance->get_distance_Hotel_POI(id_hotel_debut, seq_jour[0]);
        for (size_t k = 0; k + 1 < seq_jour.size(); ++k) {
            duree_min += instance->get_distance_POI_POI(seq_jour[k], seq_jour[k + 1]);
        }
        duree_min += instance->get_distance_Hotel_POI(id_hotel_fin, seq_jour.back());
    }

    return duree_min > instance->get_POI_Duree_Max_Voyage(jour);
}


// Voisinage remove 2 -> insert 1 en first improvement
bool voisinRemove2Insert1(Instance* instance, Solution& sol) {
    int nb_poi = instance->get_Nombre_POI();
    vector<bool> visite(nb_poi, false);
    for (const auto& seq_jour : sol.v_v_Sequence_Id_Par_Jour) {
        for (int poi : seq_jour) {
            if (poi >= 0 && poi < nb_poi) {
                visite[poi] = true;
            }
        }
    }
    vector<int> non_visites;
    for (int p = 0; p < nb_poi; ++p) {
        if (!visite[p]) {
            non_visites.push_back(p);
        }
    }
    if (non_visites.empty()) {
        return false;
    }

    int nb_jours = (int)sol.v_v_Sequence_Id_Par_Jour.size();
    for (int j = 0; j < nb_jours; ++j) {
        auto& seq = sol.v_v_Sequence_Id_Par_Jour[j];
        if (seq.size() < 2) {
            continue;
        }
        int hotel_fin = hotelFinJourneeEffectif(instance, sol, j);

        for (size_t i1 = 0; i1 < seq.size(); ++i1) {
            for (size_t i2 = i1 + 1; i2 < seq.size(); ++i2) {
                int p1 = seq[i1];
                int p2 = seq[i2];
                int gain_requis = instance->get_POI_Score(p1) + instance->get_POI_Score(p2);

                vector<int> seq_reduite = seq;
                seq_reduite.erase(seq_reduite.begin() + i2);
                seq_reduite.erase(seq_reduite.begin() + i1);

                for (int p_in : non_visites) {
                    int score_in = instance->get_POI_Score(p_in);
                    if (score_in <= gain_requis) {
                        continue;
                    }

                    for (size_t pos = 0; pos <= seq_reduite.size(); ++pos) {
                        vector<int> seq_test = seq_reduite;
                        seq_test.insert(seq_test.begin() + pos, p_in);

                        if (depasseDureeMin(instance, sol, j, seq_test, hotel_fin)) {
                            continue;
                        }

                        if (jourValide(instance, sol, j, seq_test, hotel_fin)) {
                            seq = std::move(seq_test);
                            sol.i_valeur_fonction_objectif += (score_in - gain_requis);
                            return true; // First improvement
                        }
                    }
                }
            }
        }
    }
    return false;
}




// Voisinage remove 1 -> insert 2 en first improvement
bool voisinRemove1Insert2(Instance* instance, Solution& sol) {
    int nb_poi = instance->get_Nombre_POI();
    vector<bool> visite(nb_poi, false);
    for (const auto& seq_jour : sol.v_v_Sequence_Id_Par_Jour) {
        for (int poi : seq_jour) {
            if (poi >= 0 && poi < nb_poi) {
                visite[poi] = true;
            }
        }
    }
    vector<int> non_visites;
    for (int p = 0; p < nb_poi; ++p) {
        if (!visite[p]) {
            non_visites.push_back(p);
        }
    }
    if (non_visites.size() < 2) {
        return false;
    }

    int nb_jours = (int)sol.v_v_Sequence_Id_Par_Jour.size();
    for (int j = 0; j < nb_jours; ++j) {
        auto& seq = sol.v_v_Sequence_Id_Par_Jour[j];
        if (seq.empty()) {
            continue;
        }
        int hotel_fin = hotelFinJourneeEffectif(instance, sol, j);

        for (size_t idx = 0; idx < seq.size(); ++idx) {
            int p_out = seq[idx];
            int score_out = instance->get_POI_Score(p_out);

            vector<int> seq_reduite = seq;
            seq_reduite.erase(seq_reduite.begin() + idx);

            for (size_t a = 0; a < non_visites.size(); ++a) {
                for (size_t b = a + 1; b < non_visites.size(); ++b) {
                    int p1 = non_visites[a];
                    int p2 = non_visites[b];
                    int score_in = instance->get_POI_Score(p1) + instance->get_POI_Score(p2);
                    if (score_in <= score_out) {
                        continue;
                    }

                    // Ordre 1 : p1 puis p2
                    for (size_t pos1 = 0; pos1 <= seq_reduite.size(); ++pos1) {
                        vector<int> seq_tmp = seq_reduite;
                        seq_tmp.insert(seq_tmp.begin() + pos1, p1);
                        for (size_t pos2 = 0; pos2 <= seq_tmp.size(); ++pos2) {
                            vector<int> seq_test = seq_tmp;
                            seq_test.insert(seq_test.begin() + pos2, p2);

                            if (depasseDureeMin(instance, sol, j, seq_test, hotel_fin)) {
                                continue;
                            }

                            if (jourValide(instance, sol, j, seq_test, hotel_fin)) {
                                seq = std::move(seq_test);
                                sol.i_valeur_fonction_objectif += (score_in - score_out);
                                return true; // First improvement
                            }
                        }
                    }

                    // Ordre 2 : p2 puis p1
                    for (size_t pos1 = 0; pos1 <= seq_reduite.size(); ++pos1) {
                        vector<int> seq_tmp = seq_reduite;
                        seq_tmp.insert(seq_tmp.begin() + pos1, p2);
                        for (size_t pos2 = 0; pos2 <= seq_tmp.size(); ++pos2) {
                            vector<int> seq_test = seq_tmp;
                            seq_test.insert(seq_test.begin() + pos2, p1);
                            if (depasseDureeMin(instance, sol, j, seq_test, hotel_fin)) {
                                continue;
                            }

                            if (jourValide(instance, sol, j, seq_test, hotel_fin)) {
                                seq = std::move(seq_test);
                                sol.i_valeur_fonction_objectif += (score_in - score_out);
                                return true; // First improvement
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Insertion simple d'un POI non visité (first improvement)
bool voisinInsert1(Instance* instance, Solution& sol) {
    int nb_poi = instance->get_Nombre_POI();
    vector<bool> visite(nb_poi, false);
    for (const auto& seq_jour : sol.v_v_Sequence_Id_Par_Jour) {
        for (int poi : seq_jour) {
            if (poi >= 0 && poi < nb_poi) {
                visite[poi] = true;
            }
        }
    }

    vector<int> non_visites;
    for (int p = 0; p < nb_poi; ++p) {
        if (!visite[p]) {
            non_visites.push_back(p);
        }
    }
    if (non_visites.empty()) {
        return false;
    }

    int nb_jours = (int)sol.v_v_Sequence_Id_Par_Jour.size();
    for (int p_in : non_visites) {
        int gain = instance->get_POI_Score(p_in);
        for (int j = 0; j < nb_jours; ++j) {
            auto& seq = sol.v_v_Sequence_Id_Par_Jour[j];
            int hotel_fin = hotelFinJourneeEffectif(instance, sol, j);

            for (size_t pos = 0; pos <= seq.size(); ++pos) {
                vector<int> seq_test = seq;
                seq_test.insert(seq_test.begin() + pos, p_in);

                if (depasseDureeMin(instance, sol, j, seq_test, hotel_fin)) {
                    continue;
                }

                if (jourValide(instance, sol, j, seq_test, hotel_fin)) {
                    seq = std::move(seq_test);
                    sol.i_valeur_fonction_objectif += gain;
                    return true; // First improvement
                }
            }
        }
    }
    return false;
}

// Déplace 1 POI du jour j1 vers le jour j2 si les deux jours restent valides
// et que le score total augmente (soit directement, soit en insérant 1 POI non visité sur j1)
bool voisinRelocateInterJours(Instance* instance, Solution& sol) {
    int nb_poi = instance->get_Nombre_POI();
    int nb_jours = (int)sol.v_v_Sequence_Id_Par_Jour.size();
    if (nb_jours <= 1) {
        return false;
    }

    vector<bool> visite(nb_poi, false);
    for (const auto& seq_jour : sol.v_v_Sequence_Id_Par_Jour) {
        for (int poi : seq_jour) {
            if (poi >= 0 && poi < nb_poi) {
                visite[poi] = true;
            }
        }
    }

    vector<int> non_visites;
    for (int p = 0; p < nb_poi; ++p) {
        if (!visite[p]) {
            non_visites.push_back(p);
        }
    }

    for (int j1 = 0; j1 < nb_jours; ++j1) {
        auto& seq1 = sol.v_v_Sequence_Id_Par_Jour[j1];
        if (seq1.empty()) {
            continue;
        }
        int hotel_fin1 = hotelFinJourneeEffectif(instance, sol, j1);

        for (size_t idx1 = 0; idx1 < seq1.size(); ++idx1) {
            int poi_move = seq1[idx1];
            vector<int> seq1_sans = seq1;
            seq1_sans.erase(seq1_sans.begin() + idx1);

            if (depasseDureeMin(instance, sol, j1, seq1_sans, hotel_fin1) ||
                !jourValide(instance, sol, j1, seq1_sans, hotel_fin1)) {
                continue;
            }

            for (int j2 = 0; j2 < nb_jours; ++j2) {
                if (j2 == j1) {
                    continue;
                }
                auto& seq2 = sol.v_v_Sequence_Id_Par_Jour[j2];
                int hotel_fin2 = hotelFinJourneeEffectif(instance, sol, j2);

                for (size_t pos2 = 0; pos2 <= seq2.size(); ++pos2) {
                    vector<int> seq2_avec = seq2;
                    seq2_avec.insert(seq2_avec.begin() + pos2, poi_move);

                    if (depasseDureeMin(instance, sol, j2, seq2_avec, hotel_fin2) ||
                        !jourValide(instance, sol, j2, seq2_avec, hotel_fin2)) {
                        continue;
                    }

                    // Cas A : essayer d'insérer un POI non visité dans j1 libéré
                    for (int p_in : non_visites) {
                        int score_in = instance->get_POI_Score(p_in);
                        if (score_in <= 0) {
                            continue;
                        }
                        for (size_t pos1 = 0; pos1 <= seq1_sans.size(); ++pos1) {
                            vector<int> seq1_test = seq1_sans;
                            seq1_test.insert(seq1_test.begin() + pos1, p_in);

                            if (depasseDureeMin(instance, sol, j1, seq1_test, hotel_fin1)) {
                                continue;
                            }
                            if (jourValide(instance, sol, j1, seq1_test, hotel_fin1)) {
                                seq1 = std::move(seq1_test);
                                seq2 = std::move(seq2_avec);
                                sol.i_valeur_fonction_objectif += score_in;
                                return true; // First improvement
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}


// Boucle de recherche locale (first improvement)
void rechercheLocale(Instance* instance, Solution& sol) {
    sol.i_valeur_fonction_objectif = calculerScoreSolution(instance, sol);
    bool ameliore = true;
    while (ameliore) {
        ameliore = false;
        if (voisinInsert1(instance, sol)) {
            ameliore = true;
            continue;
        }
        if (voisinRelocateInterJours(instance, sol)) {
            ameliore = true;
            continue;
        }   
        if (voisinRemove1Insert2(instance, sol)) {
            ameliore = true;
            continue;
        }
        if (voisinRemove2Insert1(instance, sol)) {
            ameliore = true;
            continue;
        }
    }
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
        int K = 3000; //A MODIFIER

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
    rechercheLocale(instance, *meilleureSolution);

    if (meilleureSolution->Verification_Solution(instance)) {
        i_val_Retour_Fct_obj = meilleureSolution->i_valeur_fonction_objectif;
    }

    delete meilleureSolution;
    //i_val_Retour_Fct_obj = uneSolution->i_valeur_fonction_objectif;
    //delete uneSolution;
    return i_val_Retour_Fct_obj;
}