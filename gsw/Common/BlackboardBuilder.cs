using System;
using System.Collections.Generic;

namespace Common;

public record Token(string Name, TypeCode Code);
public record Token<T>(string Name) : Token(Name, TypeCodes.GetTypeCode<T>());

public class BlackboardBuilder
{
	private readonly Blackboard _blackboard;

	public BlackboardBuilder(Blackboard blackboard)
	{
		_blackboard = blackboard;
	}

	public Token<T> Add<T>(string name, T value = default)
	{
		_blackboard.Set<T>(name, value);
		return new Token<T>(name);
	}

	public Token Add(string name, TypeCode code, object value = null)
	{
		return code switch
		{
			TypeCode.bool_ => Add(name, value is bool v0 ? v0 : default),
			TypeCode.u8 => Add(name, value is byte v1 ? v1 : default),
			TypeCode.u16 => Add(name, value is ushort v2 ? v2 : default),
			TypeCode.u32 => Add(name, value is uint v3 ? v3 : default),
			TypeCode.u64 => Add(name, value is ulong v4 ? v4 : default),
			TypeCode.i8 => Add(name, value is sbyte v5 ? v5 : default),
			TypeCode.i16 => Add(name, value is short v6 ? v6 : default),
			TypeCode.i32 => Add(name, value is int v7 ? v7 : default),
			TypeCode.i64 => Add(name, value is long v8 ? v8 : default),
			TypeCode.f32 => Add(name, value is float v9 ? v9 : default),
			TypeCode.f64 => Add(name, value is double v10 ? v10 : default),
			_ => throw new NotImplementedException($"TypeCode {code} not implemented"),
		};
	}

	public Token<T> Get<T>(string name)
	{
		if (!_blackboard.Contains<T>(name))
			throw new KeyNotFoundException($"Key '{name}' not found in blackboard");

		return new Token<T>(name);
	}

	public Token Get(string name, TypeCode code) => code switch
	{
		TypeCode.bool_ => Get<bool>(name),
		TypeCode.u8 => Get<byte>(name),
		TypeCode.u16 => Get<ushort>(name),
		TypeCode.u32 => Get<uint>(name),
		TypeCode.u64 => Get<ulong>(name),
		TypeCode.i8 => Get<sbyte>(name),
		TypeCode.i16 => Get<short>(name),
		TypeCode.i32 => Get<int>(name),
		TypeCode.i64 => Get<long>(name),
		TypeCode.f32 => Get<float>(name),
		TypeCode.f64 => Get<double>(name),
		_ => throw new NotImplementedException($"TypeCode {code} not implemented"),
	};

	public BlackboardView View() => new BlackboardView(_blackboard);
}
