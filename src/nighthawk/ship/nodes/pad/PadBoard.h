#pragma once

namespace nighthawk::PadBoard
{
	struct Inputs
	{
		bool closed;
	};

	struct Outputs
	{
		bool release;
	};

	bool Init();

	bool Read(Inputs& in);

	bool Write(const Outputs& out);
}
