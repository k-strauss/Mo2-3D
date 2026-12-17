# Intégration C# Mo2-3D

## Prérequis
- .NET SDK 8.0
- Python 3.10+ pour le pont vers le runtime actuel

## Construire
Depuis la racine du dépôt :

    dotnet build integrations/csharp/Mo2.Host/Mo2.Host.csproj -c Release
    dotnet build integrations/csharp/SampleGame/SampleGame.csproj -c Release

Le script exemple produit SampleGame.dll dans bin/Release/net8.0.

## Pont Python
    from mo2_engine.csharp import CSharpRuntime
    runtime = CSharpRuntime(
        host_dll="integrations/csharp/Mo2.Host/bin/Release/net8.0/Mo2.Host.dll",
        script_dll="integrations/csharp/SampleGame/bin/Release/net8.0/SampleGame.dll",
    )
    runtime.start(objects=[{"id": "p1", "label": "joueur", "active": True}])
    commands = runtime.update(1 / 60, objects=[{"id": "p1", "label": "joueur", "active": True}])
    runtime.stop()

Le protocole est JSON ligne par ligne sur stdin/stdout. Les diagnostics sont écrits sur stderr.

## API C#
- Mo2Script.OnStart, OnUpdate, OnStop
- ScriptContext.Objects et FindObject
- ScriptContext.Log, SetProperty, Spawn, Destroy

Les commandes sont renvoyées à Python et doivent être appliquées par l'hôte. Le snapshot des objets est en lecture seule. Les scripts sont compilés en DLL avant exécution. Le runtime .NET n'est pas embarqué dans l'exécutable Windows actuel.
