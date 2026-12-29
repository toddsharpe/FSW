using System.Text.Json.Serialization;

namespace Common;

[JsonSourceGenerationOptions(PropertyNameCaseInsensitive = true)]
[JsonSerializable(typeof(WsUpdate))]
[JsonSerializable(typeof(WsCommand))]
public partial class WsJson : JsonSerializerContext
{
}
