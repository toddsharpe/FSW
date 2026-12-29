#include "nodes/fc/FcBoard.h"
#include "ctrl_rt/Time.h"
#include "nighthawk/rocket/fc1/fc1.h"
#include "nighthawk/rocket/nodes/fc/imports/fc_const.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

// The rocket flies here, by what fc1 hears from the others: the motor lights when pyro1 reports its igniter fired, and the fins turn it as they hold their positions.
namespace
{
	constexpr float G = 9.81f;

	// The motor's push, in m/s², and how long it burns, in s.
	constexpr float THRUST = 40.0f;
	constexpr float BURN = 2.5f;

	// The parachute's descent rate, in m/s, and how long it takes to open, in s.
	constexpr float CHUTE = -15.0f;
	constexpr float OPENING = 0.5f;

	// The turn a degree of fin gives, in deg/s² per (m/s)² of airspeed.
	constexpr float FIN_GAIN = 0.01f;

	// What the fins have to fight: the motor's misalignment in pitch, in deg/s², the yaw rate the rocket leaves the pad with, in deg/s, and the fins' cant in roll, in deg/s² per (m/s)².
	constexpr float MISALIGNMENT = 3.0f;
	constexpr float TIPOFF = 4.0f;
	constexpr float CANT = 0.0005f;

	// How fast the air damps a turn, per second per m/s.
	constexpr float DAMPING = 0.004f;

	// Each read is a step, one for each of fc1's cycles.
	constexpr float dt = static_cast<float>(nighthawk::fc::Period) / Control::SECOND;

	enum Axis
	{
		PITCH,
		YAW,
		ROLL
	};

	nighthawk::FcBoard::Outputs driven = {};

	bool lit = false;

	float burn = 0.0f;

	float altitude = 0.0f;

	float velocity = 0.0f;

	float rate[3] = {};
}

bool nighthawk::FcBoard::Init()
{
	return true;
}

bool nighthawk::FcBoard::Read(Inputs& in)
{
	const auto& heard = nighthawk::fc1::Node::state;
	if (!lit && heard.pyro1.igniter.fired)
	{
		lit = true;
		burn = BURN;
		rate[YAW] = TIPOFF;
		printf("motor lit\n");
	}

	const bool thrusting = burn > 0.0f;
	const bool flying = thrusting || altitude > 0.0f;
	float accel = 0.0f;
	if (thrusting)
	{
		accel = THRUST - G;
		burn = std::max(burn - dt, 0.0f);
	}
	else if (flying && driven.chute)
	{
		accel = (CHUTE - velocity) / OPENING;
	}
	else if (flying)
	{
		accel = -G;
	}

	velocity += accel * dt;
	altitude += velocity * dt;
	if (altitude <= 0.0f)
	{
		altitude = 0.0f;
		velocity = 0.0f;
	}

	// Fins 1 and 3 face each other across the pitch axis, 2 and 4 across yaw; a pair turned opposite ways pitches or yaws, every fin turned one way rolls.
	const float fin1 = heard.motor1.fin.a.position;
	const float fin3 = heard.motor1.fin.b.position;
	const float fin2 = heard.motor2.fin.a.position;
	const float fin4 = heard.motor2.fin.b.position;
	const float q = velocity * velocity;
	const float fins[3] = { (fin1 - fin3) / 2.0f, (fin2 - fin4) / 2.0f, (fin1 + fin2 + fin3 + fin4) / 4.0f };
	for (int axis = PITCH; axis <= ROLL; axis++)
	{
		if (!flying)
		{
			rate[axis] = 0.0f;
			continue;
		}

		float torque = FIN_GAIN * q * fins[axis] - DAMPING * std::fabs(velocity) * rate[axis];
		if (axis == PITCH && thrusting)
			torque += MISALIGNMENT;
		if (axis == ROLL)
			torque += CANT * q;
		if (driven.chute)
			torque -= rate[axis] / OPENING;
		rate[axis] += torque * dt;
	}

	in.accel = (flying ? accel : 0.0f) + G;
	std::copy(std::begin(rate), std::end(rate), in.gyro);
	in.altitude = altitude;
	return true;
}

bool nighthawk::FcBoard::Write(const Outputs& out)
{
	driven = out;
	return true;
}
