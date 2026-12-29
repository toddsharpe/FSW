using System;
using System.Collections.Concurrent;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.WebSockets;
using System.Text;
using System.Text.Json;
using System.Threading;
using System.Threading.Tasks;
using Common;

namespace Prism;

public sealed class WebServer : IDisposable
{
	private static readonly TimeSpan KeepAlive = TimeSpan.FromSeconds(15);
	private static readonly TimeSpan SendTimeout = TimeSpan.FromSeconds(2);

	//The most a command's JSON may be.
	private const int MostCommand = 4096;

	private static readonly Dictionary<string, string> Types = new(StringComparer.OrdinalIgnoreCase)
	{
		[".html"] = "text/html; charset=utf-8",
		[".js"] = "text/javascript",
		[".css"] = "text/css",
		[".json"] = "application/json",
		[".svg"] = "image/svg+xml",
		[".png"] = "image/png",
		[".ico"] = "image/x-icon"
	};

	private readonly HttpListener _listener = new();
	private readonly string _root;
	private readonly Func<WsCommand, string> _command;
	private readonly ConcurrentDictionary<WebSocket, Client> _clients = new();
	private readonly CancellationTokenSource _closing = new();

	private Token<uint> _clientsToken;
	private BlackboardView _view;

	public int Port { get; }

	//command sends one of the page's, and says why when it does not.
	public WebServer(int port, string root, Func<WsCommand, string> command)
	{
		Port = port;
		_root = Path.GetFullPath(root);
		_command = command;
		_listener.Prefixes.Add($"http://+:{port}/");
		try
		{
			_listener.Start();
		}
		catch (HttpListenerException ex)
		{
			throw new IOException($"port {port}: {ex.Message}", ex);
		}
	}

	public void Init(BlackboardBuilder blackboard)
	{
		_clientsToken = blackboard.Add<uint>("web.clients");
		_view = blackboard.View();

		_ = AcceptAsync();
	}

	public void Dispatch()
	{
		_view.Set(_clientsToken, (uint)_clients.Count);
	}

	public bool Watched => !_clients.IsEmpty;

	//Sends every page the message, after those it is still being sent. A page that falls SendTimeout behind is let go, and connects again.
	public void Broadcast(byte[] message)
	{
		foreach (Client client in _clients.Values)
			client.Sending = SendAsync(client.Sending, client.Socket, message);
	}

	private static async Task SendAsync(Task last, WebSocket socket, byte[] message)
	{
		using CancellationTokenSource timeout = new(SendTimeout);
		try
		{
			await last;
			await socket.SendAsync(message, WebSocketMessageType.Text, true, timeout.Token);
		}
		catch (Exception)
		{
			socket.Abort();
		}
	}

	private async Task AcceptAsync()
	{
		while (true)
		{
			HttpListenerContext context;
			try
			{
				context = await _listener.GetContextAsync();
			}
			catch (Exception) when (_closing.IsCancellationRequested)
			{
				return;
			}
			catch (HttpListenerException ex)
			{
				Console.WriteLine($"Prism: {Port} could not accept: {ex.Message}");
				continue;
			}

			if (context.Request.IsWebSocketRequest && context.Request.Url?.AbsolutePath == "/ws")
				_ = WatchAsync(context);
			else if (context.Request.IsWebSocketRequest)
				Refuse(context, "Prism's one WebSocket is its page's, /ws");
			else if (context.Request.Url?.AbsolutePath == "/command")
				_ = CommandAsync(context);
			else
				_ = ServeAsync(context);
		}
	}

	//A request Prism does not take, answered with why.
	private static void Refuse(HttpListenerContext context, string why)
	{
		try
		{
			byte[] body = Encoding.UTF8.GetBytes(why + "\n");
			context.Response.StatusCode = 400;
			context.Response.ContentType = "text/plain; charset=utf-8";
			context.Response.ContentLength64 = body.Length;
			context.Response.OutputStream.Write(body);
			context.Response.Close();
		}
		catch (Exception ex) when (ex is HttpListenerException or IOException or ObjectDisposedException)
		{
		}
	}

	//A command from the page, as JSON: 204 once it is sent, or 400 and why not. Only as application/json, which a browser lets no other site's page post here.
	private async Task CommandAsync(HttpListenerContext context)
	{
		string peer = context.Request.RemoteEndPoint?.ToString();
		try
		{
			if (context.Request.HttpMethod != "POST" || context.Request.ContentType?.Split(';')[0].Trim() != "application/json")
			{
				Refuse(context, "a command is a POST of application/json");
				return;
			}
			if (context.Request.ContentLength64 is < 0 or > MostCommand)
			{
				Refuse(context, $"a command is at most {MostCommand} bytes");
				return;
			}

			WsCommand command = await JsonSerializer.DeserializeAsync(context.Request.InputStream, WsJson.Default.WsCommand);
			if (command == null)
			{
				Refuse(context, "no command");
				return;
			}
			string refusal = _command(command);
			if (refusal != null)
			{
				Console.WriteLine($"Prism: {peer} could not send {command.Command} to {command.Node}: {refusal}");
				Refuse(context, refusal);
				return;
			}
			Console.WriteLine($"Prism: {peer} sent {command.Node} {command.Command} = {command.Value} ({command.Type})");
			context.Response.StatusCode = 204;
			context.Response.Close();
		}
		catch (JsonException ex)
		{
			Refuse(context, $"not a command: {ex.Message}");
		}
		catch (Exception ex)
		{
			Console.WriteLine($"Prism: a command from {peer} failed: {ex.Message}");
			context.Response.Abort();
		}
	}

	private async Task WatchAsync(HttpListenerContext context)
	{
		string peer = context.Request.RemoteEndPoint?.ToString();
		WebSocket socket;
		try
		{
			socket = (await context.AcceptWebSocketAsync(null, KeepAlive)).WebSocket;
		}
		catch (Exception ex)
		{
			Console.WriteLine($"Prism: {peer} could not open a websocket: {ex.Message}");
			return;
		}

		//On the terminal alone, as is its leaving: in Prism's console, it would be the first line of every page.
		_clients[socket] = new Client(socket);
		Console.Error.WriteLine($"Prism: {peer} watching");

		string reason = "closed by the page";
		byte[] buffer = new byte[1024];
		try
		{
			while (socket.State == WebSocketState.Open)
			{
				WebSocketReceiveResult result = await socket.ReceiveAsync(buffer, _closing.Token);
				if (result.MessageType == WebSocketMessageType.Close)
				{
					await socket.CloseOutputAsync(WebSocketCloseStatus.NormalClosure, null, CancellationToken.None);
					break;
				}
			}
		}
		catch (Exception ex)
		{
			reason = ex.Message;
		}

		_clients.TryRemove(socket, out _);
		socket.Dispose();
		if (!_closing.IsCancellationRequested)
			Console.Error.WriteLine($"Prism: {peer} left: {reason}");
	}

	private async Task ServeAsync(HttpListenerContext context)
	{
		HttpListenerResponse response = context.Response;
		try
		{
			string path = Uri.UnescapeDataString(context.Request.Url?.AbsolutePath ?? "/").TrimStart('/');
			string file = Path.GetFullPath(Path.Combine(_root, path.Length == 0 ? "index.html" : path));
			if (context.Request.HttpMethod != "GET")
				response.StatusCode = 405;
			else if (!file.StartsWith(_root + Path.DirectorySeparatorChar, StringComparison.Ordinal) || !File.Exists(file))
				response.StatusCode = 404;
			else
			{
				byte[] body = await File.ReadAllBytesAsync(file);
				response.ContentType = Types.GetValueOrDefault(Path.GetExtension(file), "application/octet-stream");
				response.Headers["Cache-Control"] = "no-cache";
				response.ContentLength64 = body.Length;
				await response.OutputStream.WriteAsync(body);
			}
			response.Close();
		}
		catch (Exception ex)
		{
			Console.WriteLine($"Prism: serving {context.Request.Url?.AbsolutePath} failed: {ex.Message}");
			response.Abort();
		}
	}

	public void Dispose()
	{
		_closing.Cancel();
		_listener.Stop();
		foreach (WebSocket socket in _clients.Keys)
			socket.Abort();
	}

	private sealed class Client(WebSocket socket)
	{
		public WebSocket Socket { get; } = socket;
		public Task Sending { get; set; } = Task.CompletedTask;
	}
}
