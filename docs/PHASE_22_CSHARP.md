# Phase 22 — Intégration de C#

## Ce qui est ajouté

- SDK C# Mo2.SDK ciblant .NET 8.
- Classe de base Mo2Script avec OnStart, OnUpdate et OnStop.
- ScriptContext en lecture seule sur le snapshot de scène et commandes tamponnées : Log, SetProperty, Spawn, Destroy.
- Host .NET chargeant une DLL de script et échangeant du JSON ligne par ligne avec Python.
- Pont Python CSharpRuntime : démarrage, mise à jour, arrêt et validation des messages.
- Application des commandes C# à la scène : propriétés dans le composant CSharpProperties, création/suppression d'objets et journalisation.
- Projet exemple SampleGame avec ScoreScript.
- Tests Python du pont et de l'application des commandes.
- CI séparée pour construire les projets .NET 8.

## Construction

```bash
dotnet build integrations/csharp/Mo2.Host/Mo2.Host.csproj -c Release
dotnet build integrations/csharp/SampleGame/SampleGame.csproj -c Release
```

Puis utiliser CSharpRuntime en fournissant les chemins des DLL construites.

## Architecture

Mo2-3D reste le langage principal et le runtime Python reste le moteur actuel. C# est un langage de script complémentaire, exécuté dans un processus .NET séparé. Le protocole JSON empêche les scripts de modifier directement la mémoire du moteur : ils reçoivent un instantané et renvoient des commandes contrôlées.

## Limites

- .NET 8 doit être installé séparément.
- Les scripts C# doivent être compilés en DLL avant chargement.
- L'exécutable Windows PyInstaller existant n'embarque pas le runtime .NET.
- L'API C# couvre les commandes de base ; les composants spécialisés, événements physiques, animations, éditeur/inspecteur C# et débogage intégré seront étendus plus tard.
- Le pont n'est pas encore automatiquement activé pour chaque projet ; l'application choisit explicitement les DLL du host et du script.


## Sécurité et limites d'exécution

Le processus séparé évite le partage direct de mémoire avec le moteur, mais ce n'est pas un bac à sable de sécurité : un script C# compilé peut utiliser les permissions du compte qui lance le jeu. Ne charge que des DLL de confiance. La restriction des commandes JSON limite les modifications de scène demandées au moteur, elle ne bloque pas les opérations système effectuées directement par le code .NET.
