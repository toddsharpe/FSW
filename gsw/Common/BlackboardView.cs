using System;

using System.Collections.Generic;

namespace Common;

public class BlackboardView
{
	private Blackboard _blackboard;

	public BlackboardView(Blackboard blackboard)
	{
		_blackboard = blackboard;
	}

	public T Get<T>(Token<T> token)
	{
		return _blackboard.Get<T>(token.Name);
	}

	public void Set<T>(Token<T> token, T value)
	{
		_blackboard.Set<T>(token.Name, value);
	}

	public object Get(Token token) => Get(token.Name, token.Code);
	public object Get(string name, TypeCode code) => code switch
	{
		TypeCode.bool_ => _blackboard.Get<bool>(name),
		TypeCode.u8    => _blackboard.Get<byte>(name),
		TypeCode.u16   => _blackboard.Get<ushort>(name),
		TypeCode.u32   => _blackboard.Get<uint>(name),
		TypeCode.u64   => _blackboard.Get<ulong>(name),
		TypeCode.i8    => _blackboard.Get<sbyte>(name),
		TypeCode.i16   => _blackboard.Get<short>(name),
		TypeCode.i32   => _blackboard.Get<int>(name),
		TypeCode.i64   => _blackboard.Get<long>(name),
		TypeCode.f32   => _blackboard.Get<float>(name),
		TypeCode.f64   => _blackboard.Get<double>(name),
		_ => throw new NotImplementedException($"TypeCode {code} not implemented")
	};

	//public void Set(Token token, object value) => Set(token.Name, token.Code, value);
	public void Set(string name, TypeCode code, object value)
	{
		switch (code)
		{
			case TypeCode.bool_: _blackboard.Set<bool>(name, (bool)value);     break;
			case TypeCode.u8:    _blackboard.Set<byte>(name, (byte)value);     break;
			case TypeCode.u16:   _blackboard.Set<ushort>(name, (ushort)value); break;
			case TypeCode.u32:   _blackboard.Set<uint>(name, (uint)value);     break;
			case TypeCode.u64:   _blackboard.Set<ulong>(name, (ulong)value);   break;
			case TypeCode.i8:    _blackboard.Set<sbyte>(name, (sbyte)value);   break;
			case TypeCode.i16:   _blackboard.Set<short>(name, (short)value);   break;
			case TypeCode.i32:   _blackboard.Set<int>(name, (int)value);       break;
			case TypeCode.i64:   _blackboard.Set<long>(name, (long)value);     break;
			case TypeCode.f32:   _blackboard.Set<float>(name, (float)value);   break;
			case TypeCode.f64:   _blackboard.Set<double>(name, (double)value); break;
			default: throw new NotImplementedException($"TypeCode {code} not implemented");
		}
	}
}

