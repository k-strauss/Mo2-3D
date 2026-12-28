using System.Text.Json.Nodes;

namespace Mo2.SDK;

public abstract class Mo2Script
{
    public virtual void OnStart(ScriptContext context) { }
    public virtual void OnUpdate(ScriptContext context, double deltaTime) { }
    public virtual void OnStop(ScriptContext context) { }
}

public sealed class ScriptContext
{
    private readonly JsonArray _objects;
    private readonly JsonArray _commands = new();

    public ScriptContext(JsonArray objects) => _objects = objects;

    public IReadOnlyList<ScriptObject> Objects =>
        _objects.OfType<JsonObject>().Select(item => new ScriptObject(item)).ToArray();

    public ScriptObject? FindObject(string id) => Objects.FirstOrDefault(item => item.Id == id);

    public void Log(string message) =>
        _commands.Add(new JsonObject { ["type"] = "log", ["message"] = message });

    public void SetProperty(string objectId, string property, JsonNode? value)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(objectId);
        ArgumentException.ThrowIfNullOrWhiteSpace(property);
        _commands.Add(new JsonObject { ["type"] = "set_property", ["object_id"] = objectId,
            ["property"] = property, ["value"] = value?.DeepClone() });
    }

    public void Spawn(string name, string objectType = "GameObject")
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(name);
        _commands.Add(new JsonObject { ["type"] = "spawn", ["name"] = name, ["object_type"] = objectType });
    }

    public void Destroy(string objectId)
    {
        ArgumentException.ThrowIfNullOrWhiteSpace(objectId);
        _commands.Add(new JsonObject { ["type"] = "destroy", ["object_id"] = objectId });
    }

    public JsonArray TakeCommands()
    {
        var copy = (JsonArray)_commands.DeepClone();
        _commands.Clear();
        return copy;
    }
}

public sealed class ScriptObject
{
    private readonly JsonObject _data;
    internal ScriptObject(JsonObject data) => _data = data;
    public string Id => _data["id"]?.GetValue<string>() ?? "";
    public string Name => _data["label"]?.GetValue<string>() ?? "";
    public bool Active => _data["active"]?.GetValue<bool>() ?? true;
    public JsonObject Data => (JsonObject)_data.DeepClone();
}
