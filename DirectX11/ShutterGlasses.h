#pragma once
#include <windows.h>
#include <vector>
class ShutterGlasses
{
public:
	ShutterGlasses()
		: leftEye(true)
	{
	}

	void toggleEyes()
	{
		leftEye = !leftEye;
	}

	bool isLeftEye() const
	{
		return leftEye;
	}

private:
	bool leftEye;
};

class NvidiaShutterGlasses : public ShutterGlasses
{
public:
	NvidiaShutterGlasses();
	~NvidiaShutterGlasses();

	void toggleEyes(int offset);
	void nextRefreshRate();

private:
	void refresh();

	std::vector<int> validRefreshRates;
	int currentRefreshRate;
	HANDLE pipe0, pipe1;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
