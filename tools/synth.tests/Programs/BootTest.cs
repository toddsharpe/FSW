using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using Common;

namespace Synth.Tests;

//The boot chain, from the images make puts in build/stm32h7/nighthawk/rocket: the bootrom is loaded as it is flashed, and the bootloader's and the app's signed images are put in their places in flash.
[TestClass]
public class BootTest
{
	private const string Made = "make -C src/platform/stm32h7";
	private const string BootloaderName = "Bootloader_NucleoH755.img";
	private const string AppName = "pyro1.img";
	private const int HeaderSize = 2048;
	private const int Trust = 0x1FC00;
	private const int App = 0x100000;
	private static readonly int[] Slots = [0x40000, 0x80000, 0xC0000];

	private static byte[] Built(string name)
	{
		string path = Path.Combine(Repo.Root, "build", "stm32h7", "nighthawk", "rocket", name);
		if (!File.Exists(path))
			Assert.Fail($"no {path}; run {Made}");
		return File.ReadAllBytes(path);
	}

	private static readonly byte[] Bootloader = Built(BootloaderName);
	private static readonly byte[] Pyro = Built(AppName);

	private static RSA TestKey()
	{
		RSA key = RSA.Create();
		key.ImportFromPem(File.ReadAllText(Path.Combine(Repo.Root, "keys", "test.pem")));
		return key;
	}

	private static byte[] Hash(RSA key) => SHA256.HashData(key.ExportParameters(false).Modulus);

	//Signs a body anew, as Signing.py does.
	private static byte[] Signed(byte[] body, RSA key, byte[] next = null)
	{
		byte[] image = new byte[HeaderSize + body.Length];
		Array.Fill(image, (byte)0xFF);
		BinaryPrimitives.WriteUInt32LittleEndian(image, 0x42575346);
		BinaryPrimitives.WriteUInt32LittleEndian(image.AsSpan(4), (uint)body.Length);
		SHA256.HashData(body).CopyTo(image, 8);
		key.ExportParameters(false).Modulus.CopyTo(image, 40);
		(next ?? new byte[32]).CopyTo(image, 552);
		key.SignData(image, 0, 584, HashAlgorithmName.SHA256, RSASignaturePadding.Pkcs1).CopyTo(image, 584);
		body.CopyTo(image, HeaderSize);
		return image;
	}

	//The same programs with 32 more bytes after the M7's, so another image that does the same.
	private static byte[] Newer(byte[] image)
	{
		byte[] body = image[HeaderSize..];
		uint m7 = BinaryPrimitives.ReadUInt32LittleEndian(body);
		byte[] longer = [.. body[..(int)(32 + m7)], .. new byte[32], .. body[(int)(32 + m7)..]];
		BinaryPrimitives.WriteUInt32LittleEndian(longer, m7 + 32);
		using RSA key = TestKey();
		return Signed(longer, key);
	}

	//The same image but for its first instruction, which branches to itself.
	private static byte[] Dead(byte[] image)
	{
		byte[] body = image[HeaderSize..];
		int first = (int)(BinaryPrimitives.ReadUInt32LittleEndian(body.AsSpan(32 + 4)) & ~1u) - 0x24000000;
		BinaryPrimitives.WriteUInt16LittleEndian(body.AsSpan(32 + first), 0xE7FE);
		using RSA key = TestKey();
		return Signed(body, key);
	}

	private static byte[] Md5Line(byte[] image) => Encoding.ASCII.GetBytes($"{Convert.ToHexString(MD5.HashData(image))} 0x{image.Length:X8}\n");

	private const string Rebooting = "Bootloader: Rebooting.\n";

	//What the bootloader says of a line it fetched, and of a place it holds against it.
	private static string Fetched(string name, byte[] image) => $"Bootloader: Fetching {name}.md5\nBootloader: - Hash: {Md5Of(image)} Length: 0x{image.Length:X8}\n";
	private static string Is(string place, ReadOnlySpan<byte> held, byte[] image) => $"Bootloader: {place} Hash: {Md5Of(held)} - {(held.SequenceEqual(image) ? "Updated" : "Needs update")}\n";
	private static readonly string AppUpdated = Is("App", Pyro, Pyro) + Rebooting;

	private static string Md5Of(ReadOnlySpan<byte> bytes) => Convert.ToHexString(MD5.HashData(bytes));

	private sealed class Bench
	{
		private readonly Wire _wire;
		private readonly Dictionary<string, byte[]> _files = [];

		public Nucleo Board { get; } = new();
		public Machine Machine => Board.Machine;
		public byte[] Flash => Machine.Memories["flash"].Data;

		public Bench(byte[] slot, byte[] app, params (string Name, byte[] File)[] ground)
		{
			Array.Fill(Flash, (byte)0xFF);
			Board.Load(Repo.Program("nighthawk/rocket/bootrom.elf", Made), null);
			foreach (int at in Slots)
				slot.CopyTo(Flash, at);
			app.CopyTo(Flash, App);
			foreach ((string name, byte[] file) in ground)
				Serve(name, file);
			Board.Phy.Plugged = ground.Length > 0;
			if (ground.Length > 0)
			{
				_wire = new Wire(Board);
				_wire.Serve(_files);
			}
		}

		public void Serve(string name, byte[] file)
		{
			_files[name] = file;
			_files[name + ".md5"] = Md5Line(file);
		}

		public void Expect(string text, int seconds = 10) => Assert.IsTrue(Board.Expect(text, seconds * Time.Second), $"no \"{text}\"; the console has:\n{Board.Console}\nand the boot log:\n{Log}");

		//What the bootrom printed last, still in SRAM2 when nothing ran after it to send it on.
		public string Log
		{
			get
			{
				byte[] sram = Machine.Memories["SRAM2"].Data;
				int head = (int)BinaryPrimitives.ReadUInt32LittleEndian(sram.AsSpan(24));
				return Encoding.ASCII.GetString(sram, 32, Math.Min(head, 2048));
			}
		}

		//Faults the bootloader each time this slot starts this image, when it is called as the board runs; true once it has.
		public Func<bool> Stops(int slot, byte[] image)
		{
			int seen = 0;
			bool stopped = false;
			return () =>
			{
				int at = Board.Console.IndexOf($"Bootloader: Boot slot {slot}\n", seen, StringComparison.Ordinal);
				if (at < 0)
					return stopped;
				seen = at + 1;
				if (Holds(Slots[slot], image))
				{
					Machine.Core("m7").Cpu.R[15] = 0xE0000000;
					stopped = true;
				}
				return stopped;
			};
		}

		public bool Holds(int at, byte[] image) => Flash.AsSpan(at, image.Length).SequenceEqual(image);

		//The console frames the board has sent, each with the node it says it is from and its text.
		public IEnumerable<(ushort Node, string Text)> Sent => _wire.Frames
			.Where(i => i.Length > 106 && i[23] == 17 && i.AsSpan(42, 4).SequenceEqual("NMP1"u8) && i[46] == 4)
			.Select(i => (BinaryPrimitives.ReadUInt16LittleEndian(i.AsSpan(48)), Encoding.ASCII.GetString(i, 106, i.Length - 106)));

		//The app is up on both cores, and nothing on the way broke a rule of the chip's.
		public void Flies()
		{
			Expect("pyro1 on NUCLEO-H755ZI-Q");
			Expect("pyro_co1 on NUCLEO-H755ZI-Q", 1);
			Clean();
		}

		public void Clean() => Assert.AreEqual(0, Machine.Violations.Count, string.Join('\n', Machine.Violations));
	}

	[TestMethod]
	public void StartsTheAppWithNoCable()
	{
		Bench bench = new(Bootloader, Pyro);
		bench.Expect("eth: no link, going on without it");
		bench.Expect($"Bootloader: No {BootloaderName}.md5 from the ground\n{Rebooting}");
		bench.Flies();
		StringAssert.Contains(bench.Board.Console, "Bootloader: Boot slot 0\n");
	}

	[TestMethod]
	public void StartsTheAppTheGroundHas()
	{
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro));
		bench.Expect(AppUpdated);
		bench.Flies();
		Assert.IsFalse(bench.Board.Console.Contains("Needs update"), bench.Board.Console);
		StringAssert.Contains(bench.Board.Console, "Bootloader: Boot slot 0\n" + Fetched(BootloaderName, Bootloader) + Is("Slot0", Bootloader, Bootloader) + Is("Slot1", Bootloader, Bootloader) + Is("Slot2", Bootloader, Bootloader) + Fetched(AppName, Pyro) + AppUpdated);
	}

	//Each of the id's four pins alone, none and all.
	[TestMethod]
	[DataRow(0)]
	[DataRow(1)]
	[DataRow(2)]
	[DataRow(4)]
	[DataRow(8)]
	[DataRow(15)]
	public void IsTheNodeItsPinsSayInTheBootloaderAndTheApp(int id)
	{
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro));
		bench.Board.Node = (ushort)id;
		bench.Expect("Bootloader: Boot slot 0\n");
		bench.Flies();
		//Printed before the app's link is up, and held until it is.
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Sent.Any(i => i.Text.Contains("pyro1 on")), 5 * Time.Second), "the app's first lines did not reach the ground");
		Assert.IsTrue(bench.Sent.Any(i => i.Text.Contains(Rebooting)), "the bootloader's lines did not reach the ground");
		foreach ((ushort node, string text) in bench.Sent)
			Assert.AreEqual((ushort)id, node, text);
	}

	//The bootrom, the bootloader and the app print to one RTT ring, each going on from the last, and the ground hears all of it too.
	[TestMethod]
	public void PrintsTheBootAsOneLog()
	{
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro));
		bench.Flies();
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Sent.Any(i => i.Text.Contains("pyro_co1 on")), 5 * Time.Second), "the app's first lines did not reach the ground");
		string ground = string.Concat(bench.Sent.Select(i => i.Text));
		foreach (string log in (string[])[bench.Board.Console, ground])
		{
			int at = 0;
			foreach (string line in (string[])["Bootrom: boot 1, reset ", "Bootrom: trying slot 0\n", "Bootrom: starting slot 0\n", "Bootloader: Boot slot 0\n", AppUpdated, "Bootrom: boot 1, reset ", "Bootrom: trying the app\n", "Bootrom: starting the app\n", "pyro1 on "])
			{
				int found = log.IndexOf(line, at, StringComparison.Ordinal);
				Assert.IsTrue(found >= 0, $"no \"{line}\" after {at} in:\n{log}");
				at = found + line.Length;
			}
			Assert.AreEqual(2, log.Split("Bootrom: boot ").Length - 1, log);
		}
	}

	//An M7 that stops petting the watchdog restarts the whole board, which comes back by the boot chain, and RTT still has why.
	[TestMethod]
	public void AStoppedM7RestartsTheBoard()
	{
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro));
		bench.Board.Node = 10;
		bench.Flies();
		Assert.AreEqual(10 * Time.Second, bench.Machine.Device<Watchdog>("IWDG1").Timeout);
		Assert.IsFalse(bench.Machine.Device<Watchdog>("IWDG2").Started);
		//It is petted once a cycle.
		bench.Machine.RunFor(100 * Time.Millisecond);
		string cause = null;
		bench.Machine.ChipReset += by => cause ??= by;
		bench.Machine.Core("m7").Cpu.R[15] = 0xE0000000;
		long faulted = bench.Machine.Now;
		Assert.IsTrue(bench.Machine.RunUntil(() => cause != null, 11 * Time.Second), "nothing reset the board");
		Assert.AreEqual("IWDG1", cause);
		Assert.AreEqual(10.0, (bench.Machine.Now - faulted) / (double)Time.Second, 0.1);

		bench.Expect("Bootrom: boot 2, reset 4\n");
		int again = bench.Board.Console.IndexOf("Bootrom: boot 2", StringComparison.Ordinal);
		StringAssert.Contains(bench.Board.Console[..again], "fault 3: pc 0xe0000000");
		bench.Expect("Bootloader: Boot slot 0\n" + Fetched(BootloaderName, Bootloader));
		StringAssert.StartsWith(bench.Board.Console[again..], "Bootrom: boot 2, reset 4\nBootrom: trying slot 0\n");
		Assert.IsTrue(bench.Machine.RunUntil(() => bench.Board.Console.IndexOf("pyro_co1 on", again, StringComparison.Ordinal) > 0, 10 * Time.Second), bench.Board.Console);
		Assert.IsFalse(bench.Board.Red);
		StringAssert.Contains(bench.Board.Console[again..], "Bootloader: No node has id 10\n");
		bench.Clean();
	}

	[TestMethod]
	public void FetchesANewApp()
	{
		byte[] newer = Newer(Pyro);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, newer));
		//The hash is of as many bytes as the new image has.
		string held = Is("App", bench.Flash.AsSpan(App, newer.Length), newer);
		bench.Expect(Fetched(AppName, newer) + held + $"Bootloader: Fetching {AppName}\n{Rebooting}", 20);
		Assert.IsTrue(bench.Holds(App, newer));
		bench.Flies();
	}

	//The ground has an image for each node, and the board takes the one named for the node its pins say.
	[TestMethod]
	public void FetchesTheAppOfItsNode()
	{
		byte[] newer = Newer(Pyro);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro), ("motor1.img", newer));
		bench.Board.Node = (ushort)NodeIds.motor1;
		bench.Expect(Fetched("motor1.img", newer));
		bench.Expect($"Bootloader: Fetching motor1.img\n{Rebooting}", 20);
		Assert.IsTrue(bench.Holds(App, newer));
		Assert.IsFalse(bench.Board.Console.Contains(AppName), bench.Board.Console);
		bench.Flies();
	}

	//A board whose id has no image there, or is no node's, starts the app it has, with its bootloader brought up to date first.
	[TestMethod]
	[DataRow(4, "Bootloader: No fc1.img.md5 from the ground\n")]
	[DataRow(12, "Bootloader: No node has id 12\n")]
	public void KeepsItsAppWhenItsNodeHasNone(int id, string why)
	{
		byte[] newer = Newer(Bootloader);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, newer), (AppName, Newer(Pyro)));
		bench.Board.Node = (ushort)id;
		bench.Expect(why, 40);
		foreach (int slot in Slots)
			Assert.IsTrue(bench.Holds(slot, newer), $"the slot at 0x{slot:x}");
		bench.Flies();
		Assert.IsTrue(bench.Holds(App, Pyro));
	}

	[TestMethod]
	public void WalksANewBootloaderRoundTheSlots()
	{
		byte[] newer = Newer(Bootloader);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, newer), (AppName, Pyro));
		string SlotLines() => string.Concat(Slots.Select((at, i) => Is($"Slot{i}", bench.Flash.AsSpan(at, newer.Length), newer)));
		string before = SlotLines();
		bench.Expect("Bootloader: Boot slot 0\n" + Fetched(BootloaderName, newer) + before + $"Bootloader: Fetching {BootloaderName}\n{Rebooting}", 20);
		bench.Expect(AppUpdated, 40);
		foreach (int slot in Slots)
			Assert.IsTrue(bench.Holds(slot, newer), $"the slot at 0x{slot:x}");
		//Every slot looks at all three before it writes the next.
		string after = SlotLines();
		foreach (string says in (string[])["Bootloader: Boot slot 1\n", "Bootloader: Boot slot 2\n"])
			StringAssert.Contains(bench.Board.Console, says + Fetched(BootloaderName, newer));
		StringAssert.Contains(bench.Board.Console, "Bootloader: Boot slot 0\n" + Fetched(BootloaderName, newer) + after);
		bench.Flies();
	}

	//A bootloader that dies in one slot is left for the slot before it, which takes a mended one from the ground.
	[TestMethod]
	[DataRow(0, 2)]
	[DataRow(1, 0)]
	[DataRow(2, 1)]
	public void GoesBackASlotWhenOneStops(int bad, int before)
	{
		byte[] newer = Newer(Bootloader), mended = Newer(newer);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, newer), (AppName, Pyro));
		Func<bool> stops = bench.Stops(bad, newer);
		Assert.IsTrue(bench.Machine.RunUntil(stops, 40 * Time.Second), bench.Board.Console);
		bench.Serve(BootloaderName, mended);
		bench.Expect($", reset 4\nBootrom: trying slot {before}\n", 11);
		Assert.IsTrue(bench.Machine.RunUntil(() => stops() && bench.Board.Console.Contains("pyro_co1 on"), 60 * Time.Second), bench.Board.Console);
		foreach (int slot in Slots)
			Assert.IsTrue(bench.Holds(slot, mended), $"the slot at 0x{slot:x}");
	}

	//The bootrom has the watchdog running before a bootloader's first instruction.
	[TestMethod]
	public void GoesBackASlotWhenOneNeverRuns()
	{
		byte[] mended = Newer(Bootloader);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Dead(Bootloader)), (AppName, Pyro));
		bench.Expect("Bootrom: starting slot 1\n", 20);
		bench.Serve(BootloaderName, mended);
		bench.Expect(", reset 4\nBootrom: trying slot 0\n", 11);
		bench.Expect("pyro_co1 on", 40);
		foreach (int slot in Slots)
			Assert.IsTrue(bench.Holds(slot, mended), $"the slot at 0x{slot:x}");
	}

	//Once all three slots hold a bootloader that dies in slot 0, slot 2 starts the app.
	[TestMethod]
	public void StartsTheAppFromSlot2WhenSlot0Stops()
	{
		byte[] newer = Newer(Bootloader);
		Bench bench = new(Bootloader, Pyro, (BootloaderName, newer), (AppName, Pyro));
		Assert.IsTrue(bench.Machine.RunUntil(bench.Stops(0, newer), 40 * Time.Second), bench.Board.Console);
		bench.Expect(", reset 4\nBootrom: trying slot 2\n", 11);
		bench.Expect(AppUpdated);
		bench.Flies();
		foreach (int slot in Slots)
			Assert.IsTrue(bench.Holds(slot, newer), $"the slot at 0x{slot:x}");
	}

	[TestMethod]
	public void PassesOverABrokenSlotAndMendsIt()
	{
		Bench bench = new(Bootloader, Pyro, (BootloaderName, Bootloader), (AppName, Pyro));
		bench.Flash[Slots[0] + HeaderSize + 1000] ^= 1;
		bench.Expect("Bootrom: trying slot 0\nimage: slot 0 sha256 does not match\nBootrom: trying slot 1\n");
		bench.Expect("Bootloader: Boot slot 1\n");
		bench.Expect(AppUpdated, 40);
		Assert.IsTrue(bench.Holds(Slots[0], Bootloader));
		bench.Flies();
	}

	[TestMethod]
	[DataRow(HeaderSize + 5000, "image: app sha256 does not match")]
	[DataRow(600, "image: app signature does not verify")]
	[DataRow(100, "not trusted")]
	[DataRow(0, "image: app magic")]
	public void RefusesAnAppThatWasChanged(int at, string why)
	{
		Bench bench = new(Bootloader, Pyro);
		bench.Flash[App + at] ^= 1;
		bench.Expect(why);
		bench.Machine.RunFor(Time.Second);
		Assert.IsFalse(bench.Board.Console.Contains("pyro1 on"), bench.Board.Console);
		bench.Clean();
	}

	[TestMethod]
	public void HaltsWithNoSlotItTrusts()
	{
		using RSA other = RSA.Create(4096);
		Bench bench = new(Signed(Bootloader[HeaderSize..], other), Pyro);
		bench.Expect("Bootrom: no valid slot, halted\n", 2);
		bench.Machine.RunFor(Time.Second);
		Assert.IsFalse(bench.Board.Console.Contains("Bootloader:"), bench.Board.Console);
		bench.Clean();
	}

	//A pending key's bootloader that names itself is committed, and then the test key is refused.
	[TestMethod]
	public void CommitsAKeyAndDropsTheTestKey()
	{
		using RSA other = RSA.Create(4096);
		Bench bench = new(Signed(Bootloader[HeaderSize..], other, Hash(other)), Pyro);
		Hash(other).CopyTo(bench.Flash, Trust);
		bench.Expect("Bootrom: trust committed");
		Assert.IsTrue(bench.Holds(Trust + 32, Hash(other)));
		bench.Expect("not trusted");
		bench.Machine.RunFor(Time.Second);
		Assert.IsFalse(bench.Board.Console.Contains("pyro1 on"), bench.Board.Console);
		bench.Clean();
	}
}
