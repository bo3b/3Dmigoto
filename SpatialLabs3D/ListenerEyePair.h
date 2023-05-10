#pragma once
#include "sr/sense/eyetracker/predictingeyetracker.h"
#include "sr/sense/core/inputstream.h"
class ListenerEyePair : public SR::EyePairListener
{
public:
	// Ensures EyePairStream is cleaned up when Listener object is out of scope
	SR::InputStream<SR::EyePairStream> stream;
};