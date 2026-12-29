#include "nighthawk/rocket/nodes/fc/blocks/Avionics_block.h"
#include "nodes/fc/FcBoard.h"

bool nighthawk::Avionics::Init(const Inputs&, const Outputs&)
{
	return nighthawk::FcBoard::Init();
}

void nighthawk::Avionics::Run(const Inputs& in, const Outputs& out)
{
	nighthawk::FcBoard::Write({ in.Chute });

	nighthawk::FcBoard::Inputs read = { out.imu.accel, { out.imu.gyro.pitch, out.imu.gyro.yaw, out.imu.gyro.roll }, out.baro.altitude };
	nighthawk::FcBoard::Read(read);
	out.imu.accel = read.accel;
	out.imu.gyro.pitch = read.gyro[0];
	out.imu.gyro.yaw = read.gyro[1];
	out.imu.gyro.roll = read.gyro[2];
	out.baro.altitude = read.altitude;
}
