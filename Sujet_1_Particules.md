# Sujet 1 - Particules

## Le programme

Quelques dizaines de milliers de particules tombent dans une boîte et se repoussent quand elles se touchent. Il y a deux matériaux : du sable, et de la glu (le premier quart des particules créées, en haut au départ) dont les grains s'attirent un peu à distance.

Chaque frame est découpée en 8 sous-pas. Un sous-pas enchaîne l'intégration (gravité, turbulence, souris), le rangement des particules dans une grille, les collisions (avec le maintien dans la boîte), puis la cohésion de la glu. Une fois par frame, on construit les sommets et on dessine.

Le code est réparti en petites classes : ParticleSimulation (la simulation), ContactStats (les statistiques du HUD), ParticleRenderer (les sommets), et ParticleWindow, ParticleTest, ParticleBench pour les trois façons de lancer le programme. La grille vient de Common/UniformGrid.h.

Le code fonctionne et donne le bon résultat, mais il tourne sur un seul thread, et il est lent.


## Ce qui est demandé

Rendre la simulation multithread. Le mode mono doit rester disponible (touche M), et le résultat doit être exactement le même en mono et en multi, quel que soit le nombre de threads : le test doit afficher TEST OK.

Ensuite, aller le plus vite possible. Le défi (touche C) ajoute des particules tant que le programme tient 60 images par seconde ; votre record sert de score.

Le code de départ contient plusieurs choix qui ne gênent pas en mono, mais qui vont casser ou ralentir votre version multithread. Vous n'avez pas à changer les algorithmes : le travail porte sur le multithreading. On ne vous dit pas où ils sont : c'est à vous de les trouver, en mesurant.

Pour chaque problème que vous trouvez, on attend trois choses dans le rapport : la mesure qui le met en évidence, la solution que vous avez retenue et pourquoi vous l'avez préférée aux autres, et la mesure après correction. Ajouter un mutex qui rend tout séquentiel ne compte pas comme une solution.


## Les outils

Lancez le programme avec F5 : un menu s'affiche dans la console.

- 1 ouvre la fenêtre. Le HUD affiche le temps de chaque étape et un graphe des dernières frames.
- 2 lance le test : le mono et le multi sont comparés pendant 300 frames.
- 3 lance le bench : 1, 2, 4 et 8 threads sans fenêtre, résultats dans bench_particules.csv.
- 4 enregistre une capture d'écran au bout de 120 frames, puis ferme.

Les mêmes modes existent en argument (--test, --bench, --capture), si vous préférez lancer sans menu.

Les fichiers produits (résultats du bench en .csv, captures en .png, traces en .json) sont rangés dans le dossier Resultats, à côté des sources du projet. Dans Visual Studio, les fichiers du projet sont rangés en dossiers : Application (fenêtre, test, bench, menu), les classes du sujet, et Common (le code commun).

Dans la fenêtre, T enregistre une seconde de trace dans trace_particules.json, à ouvrir sur ui.perfetto.dev. M bascule entre mono et multi, les flèches haut et bas changent le nombre de threads.

Mesurez toujours en Release. Le profileur de Visual Studio (Débogage > Profileur de performances > Utilisation du processeur) complète bien la trace.


## Quelques conseils

Faites un bench avant de modifier quoi que ce soit : ce sera votre point de comparaison.

Une étape qui ne va pas plus vite avec plus de threads, ce n'est pas une fatalité, c'est un indice. Un test qui échoue « de temps en temps » non plus. Sur la trace, regardez si tous les threads terminent en même temps.

Corriger un problème en fait parfois apparaître un autre. C'est normal.


## À rendre

Le code, qui compile en Debug et en Release et passe le test.

Un rapport de quelques pages avec, pour chaque problème trouvé, la mesure avant, la solution choisie et la mesure après. Joignez le graphe du bench (1, 2, 4 et 8 threads) et une capture de trace Perfetto.

Votre record au défi, et la soutenance.
