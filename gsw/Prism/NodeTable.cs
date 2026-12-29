using System;
using System.Collections.Generic;
using System.Linq;
using Common;

namespace Prism;

//What was heard from each node since the last update, and nothing from before it: a node gone quiet is not here.
public sealed class NodeTable
{
	private readonly Dictionary<string, Node> _nodes = [];

	//A frame came from this node, whatever it carried.
	public void Heard(string node) => Get(node);

	public void SetDevice(string node, string service, string name, string type, bool composite, string value, string hex)
	{
		Get(node).Devices[name] = new WsDevice(name, service, type, composite, value, hex);
	}

	public void AddConsole(string node, string text, DateTime seen)
	{
		Get(node).Console.Add(new WsConsole(text, seen));
	}

	//The update, which leaves the table empty for the next.
	public WsUpdate Take()
	{
		WsUpdate update = new([.. _nodes.Select(i => new WsNode(i.Key, Commandable(i.Key), i.Value.Console, [.. i.Value.Devices.Values]))]);
		_nodes.Clear();
		return update;
	}

	private static bool Commandable(string node) => Enum.TryParse(node, out NodeIds id) && Services.Commands.ContainsKey(id);

	private Node Get(string name)
	{
		if (!_nodes.TryGetValue(name, out Node node))
		{
			node = new Node();
			_nodes[name] = node;
		}
		return node;
	}

	private sealed class Node
	{
		public SortedDictionary<string, WsDevice> Devices { get; } = new(StringComparer.Ordinal);
		public List<WsConsole> Console { get; } = [];
	}
}
