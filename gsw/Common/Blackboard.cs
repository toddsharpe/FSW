using System.Collections.Generic;

namespace Common;

public class Blackboard
{
	private readonly Dictionary<string, object> _entries;

	public Blackboard()
	{
		_entries = new Dictionary<string, object>();
	}

	public void Set<T>(string name, T value)
	{
		_entries[name] = value;
	}

	public T Get<T>(string name)
	{
		if (!_entries.ContainsKey(name))
			throw new KeyNotFoundException($"Key '{name}' not found in blackboard");

		return (T)_entries[name];
	}

	public bool Contains<T>(string name)
	{
		return _entries.ContainsKey(name) && _entries[name] is T;
	}
}