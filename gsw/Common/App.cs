using System;
using System.Diagnostics;
using System.Threading;

namespace Common;
using nano_t = Int64;

public abstract class App
{
	private readonly nano_t _period;

	private BlackboardView _view;

	private Token<nano_t> _cycleTime;
	private Token<UInt64> _cycles;
	private Token<UInt32> _skips;
	private Token<UInt64> _cycleDuration;
	private Token<UInt32> _uptime;

	//Whole seconds since this process started, which is the node's boot.
	private readonly Stopwatch _sinceStart = Stopwatch.StartNew();

	public App(nano_t period)
	{
		_period = period;
	}

	public void Init(BlackboardBuilder blackboard)
	{
		_cycleTime = blackboard.Add<nano_t>("cycle.time");
		_cycles = blackboard.Add<UInt64>("cycle.count");
		_skips = blackboard.Add<UInt32>("cycle.skipped");
		_cycleDuration = blackboard.Add<UInt64>("cycle.duration");
		_uptime = blackboard.Add<UInt32>("app.uptime");

		_view = blackboard.View();
	}

	//Cancelled by a signal handler; the loop ends after the cycle it is in, without sleeping out the rest of it, so the app can finish what it holds before the process goes. It is never disposed, since a signal can come at any time.
	private readonly CancellationTokenSource _stopping = new();

	public void Stop() => _stopping.Cancel();

	public void Run()
	{
		while (!_stopping.IsCancellationRequested)
		{
			nano_t startTime = Time.Now();
			nano_t cycleTime = startTime / _period * _period;

			/*
			 * Skips.
			 */
			if (_view.Get(_cycleTime) > 0)
			{
				nano_t elapsed = cycleTime - _view.Get(_cycleTime);
				uint skips = (uint)((elapsed / _period) - 1);
				_view.Set(_skips, _view.Get(_skips) + skips);
			}
			_view.Set(_cycleTime, cycleTime);
			_view.Set(_uptime, (UInt32)(_sinceStart.ElapsedMilliseconds / 1000));

			/*
			 * Dispatch.
			 */
			Dispatch(cycleTime);
			_view.Set(_cycles, _view.Get(_cycles) + 1);

			/*
			 * Cycle duration.
			 */
			nano_t duration = Time.Now() - startTime;
			_view.Set(_cycleDuration, (UInt64)duration);

			//Sleep
			nano_t nextTime = cycleTime + _period;
			nano_t sleepTime = nextTime - Time.Now();
			_stopping.Token.WaitHandle.WaitOne((int)Math.Max(0, Time.ToMilli(sleepTime)));
		}
	}

	public abstract bool Init();
	public abstract void Dispatch(nano_t cycleTime);
}
