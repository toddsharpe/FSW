using System;
using System.IO;

namespace Synth.Tests;

//The programs the tests run, as the board's Makefile builds them.
public static class Repo
{
	public static readonly string Root = Find();

	private static string Find()
	{
		for (DirectoryInfo at = new(AppContext.BaseDirectory); at != null; at = at.Parent)
			if (File.Exists(Path.Combine(at.FullName, "build.sh")))
				return at.FullName;
		throw new DirectoryNotFoundException("the tests run from inside the repository");
	}

	public static Image Program(string path, string made)
	{
		string elf = Path.Combine(Root, "build", "stm32h7", path);
		if (!File.Exists(elf))
			Assert.Fail($"no {elf}: build it with {made}");
		return new Image(elf);
	}
}
