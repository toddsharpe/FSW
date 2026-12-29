using System;
using System.Collections.Generic;

namespace Common;

//Hex is the value's bytes as its frame has them, little-endian. A composite is an array or struct, whose value is those bytes, and whose elements or fields are devices of their own.
public record WsDevice(string Name, string Service, string Type, bool Composite, string Value, string Hex);
public record WsConsole(string Text, DateTime Seen);
public record WsNode(string Name, bool Commandable, List<WsConsole> Console, List<WsDevice> Devices)
{
	public override string ToString()
	{
		return Name;
	}
}
//The nodes heard since the last update, each with what it sent since then.
public record WsUpdate(List<WsNode> Nodes);
public record WsCommand(string Node, string Command, string Type, string Value);
