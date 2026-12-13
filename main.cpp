#define CHEMIN_DOSSIER_DONNEES "Data/"
#define NOM_FICHIER_LISTE_FICHIER_DONNEES "data.txt"
#define NOM_FICHIER_LISTE_SORTIE "sortie.txt"

#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>
#include "Instance.hpp"
#include "Solution.hpp"

using namespace std;

int Resolution(Instance* instance);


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
    int i_Nb_Hotel = instance->get_Nombre_Hotel();
    int i_Hotel_Arr = instance->get_Id_Hotel_Arrivee();
    int i_Nb_POI = instance->get_Nombre_POI();
    int i_Hotel_Depart = instance->get_Id_Hotel_depart();
    
    // Tableau 2D de bool
    // Pour savoir si on peut dormir à l'hotel h le jour j : dormable[j][h]
    vector<vector<bool>> dormable(i_Nb_Jour, vector<bool>(i_Nb_Hotel, false)); 

    dormable[i_Nb_Jour - 1][i_Hotel_Arr] = true; //Le dernier jour on doit être à l'hotel d'arrivée

    for (int j = i_Nb_Jour - 2; j >= 0; j--) { //On parcourt les jours à l'envers
        float f_Budget_Lendemain = instance->get_POI_Duree_Max_Voyage(j + 1);

        // Si on peut dormir au h2 le lendemain, on peut dormir à h1 aujourd'hui
        for (int h1 = 0; h1 < i_Nb_Hotel; h1++) {
            for (int h2 = 0; h2 < i_Nb_Hotel; h2++) {
                if (dormable[j+1][h2] == true && instance->get_distance_Hotel_Hotel(h1,h2) <= f_Budget_Lendemain) {
                    dormable[j][h1] = true;
                    break;
                }
            }
        }
    }



    for (int j = 0; j < i_Nb_Jour; j++) { //On parcourt chaque jour
        uneSolution->v_Date_Depart.push_back(0.0);
        vector<int> seq_jour;
        bool b_Retour_Hotel = true;
        float f_Heure_Passee = 0.0;


        while (b_Retour_Hotel == true) { //Tant qu'on peut retourner à un hôtel on continue à chercher des POI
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
                else if (j==0) { // Si on a jamais visité ded POI et que c'est le premier jour = on part de l'hotel de depart
                    f_Duree = instance->get_distance_Hotel_POI(i_Hotel_Depart, i); //On calcule le temps (distance) qu'on met de l'hotel au POI
                }
                else { //Si on a pas encore visité de POI aujourd'hui, mais d'autres jours si
                    f_Duree = instance->get_distance_Hotel_POI(uneSolution->v_Id_Hotel_Intermedaire.back(), i);
                }

                /*
                if (uneSolution->v_v_Sequence_Id_Par_Jour.empty()) { //Si on a encore jamais visité de POI
                    f_Duree = instance->get_distance_Hotel_POI(i_Hotel_Depart, i); //On calcule le temps (distance) qu'on met de l'hotel au POI
                }
                else if (seq_jour.empty()) { //Si on a pas encore visité de POI aujourd'hui, mais d'autres jours si
                    f_Duree = instance->get_distance_Hotel_POI(uneSolution->v_Id_Hotel_Intermedaire.back(), i);
                }
                else { //Si on a déjà visité des POI aujourd'hui
                    f_Duree = instance->get_distance_POI_POI(seq_jour.back(), i);
                }
                */

                float f_Heure_Arrivee = f_Heure_Passee + f_Duree; //Calcul de l'heure d'arrivée au POI 
                if (f_Heure_Arrivee > instance->get_POI_Heure_fermeture(i)) { //Si l'heure d'arrivée est plus tard que l'heure de fermeture du POI on passe au prochain POI
                    continue;
                }
               
                /*if (i == 4) {
                    cout << "DEBUG j=" << j
                        << " | seq_vide=" << seq_jour.empty()
                        << " | f_Heure_Passee=" << f_Heure_Passee
                        << " | f_Duree=" << f_Duree
                        << " | f_Heure_Arrivee=" << f_Heure_Arrivee
                        << " | fermeture(4)=" << instance->get_POI_Heure_fermeture(4)
                        << endl;
                }*/

                float f_Attente = max(0.0f, instance->get_POI_Heure_ouverture(i) - f_Heure_Arrivee); //On calcule le temps d'attente au POI s'il n'est pas encore ouvert
                
                float f_Heure_Depart = f_Heure_Arrivee; //On calcule l'heure de départ du POI, après visite
                if (f_Heure_Depart < instance->get_POI_Heure_ouverture(i)) {
                    f_Heure_Depart = instance->get_POI_Heure_ouverture(i);
                }
                
                float f_Cout_Temps = f_Duree + f_Attente; //Le temps que ça coute d'aller au POI + d'attendre l'ouverture

                bool b_Retour_Hotel_possible = false;

                for (int h = 0; h < i_Nb_Hotel;h++) { //Parcours de tous les hôtels
                    
                    if (dormable[j][h] == true) { // Verification de si on peut dormir à l'hotel
                        if (f_Heure_Passee + f_Cout_Temps + instance->get_distance_Hotel_POI(h, i) <= instance->get_POI_Duree_Max_Voyage(j)) {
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

            if (i_Meilleur_POI == -1) { //Si Aucun POI n'est bien, on arrête tout
                b_Retour_Hotel = false;
            }

            else { //Sinon on ajoute le POI à la liste des POI visité
                seq_jour.push_back(i_Meilleur_POI);
                f_Heure_Passee = f_Meilleure_Heure_Depart;
                uneSolution->i_valeur_fonction_objectif += instance->get_POI_Score(i_Meilleur_POI);

                /*cout << "AJOUT j=" << j << " poi=" << i_Meilleur_POI
                    << " heure_passee_avant=" << f_Heure_Passee
                    << " cout=" << f_Meilleur_Cout_Temps
                    << " heure_passee_apres=" << (f_Heure_Passee + f_Meilleur_Cout_Temps)
                    << endl;*/
            }

        }

        if (j < i_Nb_Jour - 1) {
            int i_Meilleur_Hotel = -1;
            float f_Meilleure_Distance = 10000.0;
            float f_Temps_Restant = instance->get_POI_Duree_Max_Voyage(j) - f_Heure_Passee;

            for (int h = 0; h < i_Nb_Hotel;h++) {
                if (dormable[j][h] == true) {
                    float f_Dist_Hotel;
                    if (seq_jour.empty()) { //Si aucun POI a été visité
                        int i_Hotel_Matin;
                        if (j == 0) {
                            i_Hotel_Matin = i_Hotel_Depart;
                        }
                        else {
                            i_Hotel_Matin = uneSolution->v_Id_Hotel_Intermedaire.back();
                        }
                        f_Dist_Hotel = instance->get_distance_Hotel_Hotel(i_Hotel_Matin, h);
                    } else {
                        f_Dist_Hotel = instance->get_distance_Hotel_POI(h, seq_jour.back());
                    }

                    if (f_Dist_Hotel <= f_Temps_Restant && f_Dist_Hotel < f_Meilleure_Distance) {
                        f_Meilleure_Distance = f_Dist_Hotel;
                        i_Meilleur_Hotel = h;
                    }
                }
            }
            //seq_jour.push_back(i_Meilleur_Hotel);
            uneSolution->v_Id_Hotel_Intermedaire.push_back(i_Meilleur_Hotel);
        }


        uneSolution->v_v_Sequence_Id_Par_Jour.push_back(seq_jour);
    }


    uneSolution->Verification_Solution(instance);

    i_val_Retour_Fct_obj = uneSolution->i_valeur_fonction_objectif;
    delete uneSolution;
    return i_val_Retour_Fct_obj;
}