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

int Resolution(Instance * instance);
 

int main(int argc, const char * argv[])
{ 
    try
    {
        string s_tmp;
        string s_chemin=CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_FICHIER_DONNEES);
        
        ifstream fichier(s_chemin.c_str(), std::ios::in);std::ofstream fichier_Sortie_Resume;
        s_chemin=CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_SORTIE);
        ofstream fichier_Sortie(s_chemin.c_str(), std::ios::out | std::ios::app);

        if(fichier)
        {
            if(fichier_Sortie)
            {
                fichier_Sortie<<" Fichier données\t Tps de résolution \t Best solution"<<endl;
                getline(fichier,s_tmp);
                while(s_tmp!="")
                {
                    Instance * instance = new Instance();
                    chrono::time_point<chrono::system_clock> chrono_start, chrono_end;
                    chrono::duration<double> elapsed;
                    int i_best_solution_score=0;
                    s_chemin=CHEMIN_DOSSIER_DONNEES;
                    cout<< " Résolution de "<<s_tmp<<endl;
                    s_chemin.append(s_tmp);
                    s_chemin.erase(remove(s_chemin.begin(), s_chemin.end(), '\r'), s_chemin.end());
                    s_chemin.erase(remove(s_chemin.begin(), s_chemin.end(), '\n'), s_chemin.end());
                    
                    instance->chargement_Instance(s_chemin);
                    chrono_start = chrono::system_clock::now();
                    i_best_solution_score=Resolution(instance);
                    cout<< " Fin de résolution de "<<s_tmp<<endl;
                    chrono_end = chrono::system_clock::now();
                    elapsed=chrono_end-chrono_start;
                    fichier_Sortie<<s_chemin <<"\t"<<elapsed.count()<<"\t"<< i_best_solution_score <<endl;
                    s_tmp="";
                    getline(fichier,s_tmp);
                    delete instance;
                }
                fichier_Sortie.close();
            }
            else
            {
                cout<<" Erreur lecture des données : chemin vers la sortie non valide. "<<endl;
            }
            fichier.close();
        }
        else
        {
            cout<<" Erreur lecture des données : chemin listant l'ensemble des données non valide. "<<endl;
        }
    }
    
    catch(string err)
    {
        cout << "Erreur fatale : " <<endl;
        cout << err <<endl;
    }
    return 0;
}

int Resolution(Instance * instance)
{
    int i_val_Retour_Fct_obj=0;
    Solution * uneSolution = new Solution();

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
    for (int j = 0; j < instance->get_Nombre_Jour(); j++) {
        uneSolution->v_Date_Depart.push_back(0.0);
        vector<int> seq_jour;
        bool b_Retour_Hotel = true;
        float f_Heure_Passee = 0.0;


        while (b_Retour_Hotel == true) {
            int i_Meilleur_POI = -1 ;            
            float f_Meilleure_fermeture = 10000.0 ;
            int i_Meilleur_Score = -1 ;
            float f_Meilleur_Cout_Temps = 10000.0 ;
            float f_Heure_Depart = 0;
            float f_Duree;

            for (int i = 0; i < instance->get_Nombre_POI(); i++) {
                if (std::find(seq_jour.begin(), seq_jour.end(), i) != seq_jour.end() || (std::find(uneSolution->v_v_Sequence_Id_Par_Jour.begin(), uneSolution->v_v_Sequence_Id_Par_Jour.end(), i) != uneSolution->v_v_Sequence_Id_Par_Jour.end())) {
                    continue;
                }
                if (uneSolution->v_v_Sequence_Id_Par_Jour.empty()) {
                    f_Duree = instance->get_distance_Hotel_POI(instance->get_Id_Hotel_depart(), i);
                }else if (seq_jour.empty()) {
                    f_Duree = instance->get_distance_Hotel_POI(uneSolution->v_Id_Hotel_Intermedaire.back(), i);
                } else {
                    f_Duree = instance->get_distance_POI_POI(seq_jour.back(),i);
                }
                float f_Heure_Arrivee = f_Heure_Passee + f_Duree;
                if (f_Heure_Arrivee > instance->get_POI_Heure_fermeture(i)) {
                    continue;
                }
                float f_Attente = std::max(0.0f,instance->get_POI_Heure_ouverture(i)-f_Heure_Arrivee);
                f_Heure_Depart = f_Heure_Arrivee + f_Attente;
                bool b_Retour_Hotel_possible = false;
                for (int h = 0; h < instance->get_Nombre_Hotel();h++) {
                    if (instance->get_distance_Hotel_POI(h, i) <= instance->get_POI_Duree_Max_Voyage(j)-f_Heure_Passee) {
                        b_Retour_Hotel_possible = true;
                    }
                }
                if (b_Retour_Hotel_possible == false) {
                    continue;
                }
                float f_Cout_Temps = f_Duree + f_Attente;
                bool b_Est_Meilleur = false;
                if (f_Cout_Temps < f_Meilleur_Cout_Temps) {
                    b_Est_Meilleur = true;
                } else if (f_Cout_Temps - f_Meilleur_Cout_Temps == 0.0) {
                    if (instance->get_POI_Score(i)>i_Meilleur_Score){
                        b_Est_Meilleur = true;
                    }
                    else if (instance->get_POI_Score(i) == i_Meilleur_Score){
                        if (instance->get_POI_Heure_fermeture(i) < f_Meilleure_fermeture) {
                            b_Est_Meilleur = true;
                        }
                    }
                }
                if (b_Est_Meilleur == true) {
                    i_Meilleur_POI = i;
                    f_Meilleure_fermeture = instance->get_POI_Heure_fermeture(i);
                    i_Meilleur_Score = instance->get_POI_Score(i);
                    f_Meilleur_Cout_Temps = f_Cout_Temps;

                }
            }
            if (i_Meilleur_POI == -1) {
                b_Retour_Hotel = false;
            }
            else {
                seq_jour.push_back(i_Meilleur_POI);
                f_Heure_Passee = f_Heure_Passee + f_Meilleur_Cout_Temps;
            }
            
        }

        if (j<instance->get_Nombre_Jour()-1){
            for (int h = 0; h < instance->get_Nombre_Hotel();h++) {
                if (instance->get_distance_Hotel_POI(h, seq_jour.back()) <= instance->get_POI_Duree_Max_Voyage(j) - f_Heure_Passee) {
                    seq_jour.push_back(h);
                    uneSolution->v_Id_Hotel_Intermedaire.push_back(h);
                }
            }
        }


        uneSolution->v_v_Sequence_Id_Par_Jour.push_back(seq_jour);
    }

    
    uneSolution->Verification_Solution(instance);
    
    i_val_Retour_Fct_obj=uneSolution->i_valeur_fonction_objectif;
    delete uneSolution;
    return i_val_Retour_Fct_obj;
}

