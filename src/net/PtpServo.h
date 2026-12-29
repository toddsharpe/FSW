#pragma once

#include "core/Time.h"
#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace Net
{
	/**
	 * What a clock is given: a step at once, zero for none, and the rate to run at from then on, in parts per billion over its own pace.
	 */
	struct adjustment_t
	{
		nano_t step;

		int32_t rate;
	};

	/**
	 * Holds a clock on its master's time: a PID loop from the clock's offset to its rate.
	 *
	 * It begins with the rate alone: two offsets LEARN_SPAN apart say how fast the clock runs against the master, which the integral starts from. The offset after those, measured at the master's pace, is stepped over. One past MAX_OFFSET later on, as when the master's own time jumps, begins it again.
	 */
	class PtpServo
	{
	public:
		/**
		 * Takes the clock's offset from its master, and the time by the clock when it was measured, and gives what to adjust the clock by.
		 */
		adjustment_t Adjust(const nano_t offset, const nano_t time)
		{
			switch (state)
			{
				case state_t::START:
					return begin(offset, time);

				case state_t::LEARN:
					return learn(offset, time);

				case state_t::STEP:
					return step(offset, time);

				default:
					return std::abs(offset) > MAX_OFFSET ? begin(offset, time) : steer(offset, time);
			}
		}

		/**
		 * The rate for a clock whose master is gone, the one its integral learned. The next offset begins the loop again.
		 */
		int32_t Hold()
		{
			state = state_t::START;
			return static_cast<int32_t>(integral);
		}

	private:
		/**
		 * The gains, in ppb of rate for a nanosecond of offset, for a nanosecond over a second, and for a nanosecond a second of change. They are stable for a master's Sync every 4 s, and for all faster.
		 */
		static constexpr double KP = 0.35;

		static constexpr double KI = 0.03;

		static constexpr double KD = 0.1;

		/**
		 * The most the rate may be, 1.6%. The NUCLEO's clock is its ST-LINK's, and those have measured up to 0.76% off.
		 */
		static constexpr double MAX_RATE = 16'000'000;

		static constexpr nano_t MAX_OFFSET = SECOND / 1000;

		static constexpr nano_t LEARN_SPAN = SECOND;

		enum class state_t
		{
			/**
			 * Has no offset yet.
			 */
			START,

			/**
			 * Has the first offset, and waits for one LEARN_SPAN later.
			 */
			LEARN,

			/**
			 * Has the clock at the master's pace, and steps it onto the master's time.
			 */
			STEP,

			/**
			 * Runs the PID.
			 */
			STEER
		};

		adjustment_t begin(const nano_t offset, const nano_t time)
		{
			state = state_t::LEARN;
			last_offset = offset;
			last_time = time;
			return { 0, static_cast<int32_t>(integral) };
		}

		adjustment_t learn(const nano_t offset, const nano_t time)
		{
			const nano_t span = time - last_time;
			if (span >= LEARN_SPAN)
			{
				integral = limit(integral - (SECOND + integral) * (offset - last_offset) / span);
				state = state_t::STEP;
			}
			return { 0, static_cast<int32_t>(integral) };
		}

		adjustment_t step(const nano_t offset, const nano_t time)
		{
			state = state_t::STEER;
			last_offset = 0;
			last_time = time - offset;
			return { -offset, static_cast<int32_t>(integral) };
		}

		adjustment_t steer(const nano_t offset, const nano_t time)
		{
			const double seconds = static_cast<double>(time - last_time) / SECOND;
			const double change = (offset - last_offset) / seconds;
			integral = limit(integral - KI * offset * seconds);
			last_offset = offset;
			last_time = time;
			return { 0, static_cast<int32_t>(limit(integral - KP * offset - KD * change)) };
		}

		static double limit(const double rate)
		{
			return std::clamp(rate, -MAX_RATE, MAX_RATE);
		}

		state_t state = state_t::START;

		/**
		 * The rate the clock needs to keep the master's pace, in ppb, as learned so far.
		 */
		double integral = 0;

		nano_t last_offset = 0;

		nano_t last_time = 0;
	};
}
