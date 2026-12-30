#include "nighthawk/blocks/Pid_block.h"
#include "ctrl_rt/Time.h"
#include <algorithm>
#include <cmath>

template <nighthawk::Pid::Params>
bool nighthawk::Pid::Init(const Inputs&, const Outputs&)
{
	return true;
}

template <nighthawk::Pid::Params param>
void nighthawk::Pid::Run(const Inputs& in, const Outputs& out)
{
	if (!in.Active)
	{
		out.Integral = 0.0f;
		out.Command = 0.0f;
		return;
	}

	const float error = in.Setpoint - in.Measurement;
	float command = param.Kp * error - param.Kd * in.Rate;
	if constexpr (param.Ki != 0.0f)
	{
		const float integral = out.Integral + error * (static_cast<float>(param.Period) / Control::SECOND);
		command += param.Ki * integral;

		//At the limit, only an error that brings the command back counts
		if (std::fabs(command) < param.Limit || param.Ki * error * command < 0.0f)
			out.Integral = integral;
	}
	out.Command = std::clamp(command, -param.Limit, param.Limit);
}

#include "nighthawk/blocks/instances/Pid_block.h"
