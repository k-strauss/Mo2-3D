using System.Runtime.Loader;
using System.Text.Json.Nodes;
using Mo2.SDK;

if (args.Length != 1)
{
    Console.Error.WriteLine("Usage: Mo2.Host <script-assembly.dll>");
    return 2;
}
var assemblyPath = Path.GetFullPath(args[0]);
if (!File.Exists(assemblyPath))
{
    Console.Error.WriteLine($"Script assembly not found: {assemblyPath}");
    return 2;
}
var assembly = AssemblyLoadContext.Default.LoadFromAssemblyPath(assemblyPath);
var scripts = assembly.GetTypes()
    .Where(type => !type.IsAbstract && typeof(Mo2Script).IsAssignableFrom(type)
                   && type.GetConstructor(Type.EmptyTypes) is not null)
    .Select(type => (Mo2Script?)Activator.CreateInstance(type))
    .Where(script => script is not null).Cast<Mo2Script>().ToArray();
if (scripts.Length == 0)
{
    Console.Error.WriteLine("No instantiable Mo2Script implementation found (requires a public parameterless constructor).");
    return 3;
}
var started = false;
string? input;
while ((input = Console.ReadLine()) is not null)
{
    try
    {
        var request = JsonNode.Parse(input)?.AsObject() ?? throw new InvalidDataException("Expected JSON object.");
        var eventName = request["event"]?.GetValue<string>() ?? "update";
        var deltaTime = request["delta_time"]?.GetValue<double>() ?? 0.0;
        if (!double.IsFinite(deltaTime) || deltaTime < 0.0)
            throw new InvalidDataException("delta_time must be a finite non-negative number.");
        var objects = request["objects"] as JsonArray ?? new JsonArray();
        var context = new ScriptContext(objects);
        foreach (var script in scripts)
        {
            switch (eventName)
            {
                case "start": script.OnStart(context); break;
                case "update":
                    if (!started) { script.OnStart(context); started = true; }
                    script.OnUpdate(context, deltaTime); break;
                case "stop": script.OnStop(context); break;
                default: throw new InvalidDataException($"Unsupported event: {eventName}");
            }
        }
        if (eventName == "start") started = true;
        Console.WriteLine(new JsonObject { ["ok"] = true, ["commands"] = context.TakeCommands() }.ToJsonString());
        if (eventName == "stop") break;
    }
    catch (Exception exception)
    {
        Console.WriteLine(new JsonObject { ["ok"] = false,
            ["error"] = exception.GetBaseException().Message, ["commands"] = new JsonArray() }.ToJsonString());
    }
}
return 0;
