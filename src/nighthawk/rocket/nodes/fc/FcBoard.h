#pragma once

namespace nighthawk::FcBoard
{
	/**
	 * The IMU, in m/s² along the rocket and deg/s in pitch, yaw and roll, and the barometer, in m above the pad.
	 */
	struct Inputs
	{
		float accel;
		float gyro[3];
		float altitude;
	};

	struct Outputs
	{
		bool chute;
	};

	bool Init();

	bool Read(Inputs& in);

	bool Write(const Outputs& out);
}
