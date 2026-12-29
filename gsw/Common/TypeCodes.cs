using System;

namespace Common;

public enum TypeCode : byte
{
	bool_,
	u8,
	u16,
	u32,
	u64,
	i8,
	i16,
	i32,
	i64,
	f32,
	f64,
}

public static class TypeCodes
{
	private static readonly string[] TypeCodeNames =
	[
		"bool",
		"u8",
		"u16",
		"u32",
		"u64",
		"i8",
		"i16",
		"i32",
		"i64",
		"f32",
		"f64",
	];

	public static TypeCode GetTypeCode<T>()
	{
		if (typeof(T) == typeof(bool))   return TypeCode.bool_;
		if (typeof(T) == typeof(byte))   return TypeCode.u8;
		if (typeof(T) == typeof(ushort)) return TypeCode.u16;
		if (typeof(T) == typeof(uint))   return TypeCode.u32;
		if (typeof(T) == typeof(ulong))  return TypeCode.u64;
		if (typeof(T) == typeof(sbyte))  return TypeCode.i8;
		if (typeof(T) == typeof(short))  return TypeCode.i16;
		if (typeof(T) == typeof(int))    return TypeCode.i32;
		if (typeof(T) == typeof(long))   return TypeCode.i64;
		if (typeof(T) == typeof(float))  return TypeCode.f32;
		if (typeof(T) == typeof(double)) return TypeCode.f64;
		throw new NotImplementedException($"TypeCode for {typeof(T)} not implemented");
	}

	public static Type GetType(TypeCode code)
	{
		return code switch
		{
			TypeCode.bool_ => typeof(bool),
			TypeCode.u8    => typeof(byte),
			TypeCode.u16   => typeof(ushort),
			TypeCode.u32   => typeof(uint),
			TypeCode.u64   => typeof(ulong),
			TypeCode.i8    => typeof(sbyte),
			TypeCode.i16   => typeof(short),
			TypeCode.i32   => typeof(int),
			TypeCode.i64   => typeof(long),
			TypeCode.f32   => typeof(float),
			TypeCode.f64   => typeof(double),
			_ => throw new NotImplementedException($"TypeCode {code} not implemented")
		};
	}

	public static int GetTypeSize(TypeCode code)
	{
		return code switch
		{
			TypeCode.bool_               => sizeof(bool),
			TypeCode.u8  or TypeCode.i8  => sizeof(byte),
			TypeCode.u16 or TypeCode.i16 => sizeof(ushort),
			TypeCode.u32 or TypeCode.i32 => sizeof(uint),
			TypeCode.u64 or TypeCode.i64 => sizeof(ulong),
			TypeCode.f32                 => sizeof(float),
			TypeCode.f64                 => sizeof(double),
			_ => throw new NotImplementedException($"TypeCode {code} not implemented")
		};
	}

	public static string GetTypeName(TypeCode code)
	{
		return TypeCodeNames[(int)code];
	}

	//A type by the name GetTypeName gives it, bool rather than the enum's bool_, whatever its case.
	public static bool TryParse(string name, out TypeCode code)
	{
		int at = Array.FindIndex(TypeCodeNames, n => string.Equals(n, name, StringComparison.OrdinalIgnoreCase));
		code = at < 0 ? default : (TypeCode)at;
		return at >= 0;
	}
}
