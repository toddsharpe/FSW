#pragma once

namespace nighthawk::PyroBoard
{
	struct Inputs
	{
		bool continuity;
		float voltage;
	};

	struct Outputs
	{
		bool arm;
		bool fire;
	};

	bool Init();

	bool Read(Inputs& in);

	bool Write(const Outputs& out);
}
