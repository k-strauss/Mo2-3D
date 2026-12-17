using System.Text.Json.Nodes;
using Mo2.SDK;

public sealed class ScoreScript : Mo2Script
{
    private double _elapsed;
    public override void OnStart(ScriptContext context) => context.Log("ScoreScript démarré.");
    public override void OnUpdate(ScriptContext context, double deltaTime)
    {
        _elapsed += Math.Max(0, deltaTime);
        if (_elapsed >= 1.0)
        {
            _elapsed = 0;
            var player = context.Objects.FirstOrDefault(item => item.Name == "joueur");
            if (player is not null)
                context.SetProperty(player.Id, "last_csharp_tick",
                    JsonValue.Create(DateTimeOffset.UtcNow.ToUnixTimeSeconds()));
        }
    }
}
