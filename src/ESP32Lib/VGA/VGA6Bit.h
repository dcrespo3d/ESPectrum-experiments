/*
	Author: bitluni 2019
	License: 
	Creative Commons Attribution ShareAlike 4.0
	https://creativecommons.org/licenses/by-sa/4.0/
	
	For further details check out: 
		https://youtube.com/bitlunislab
		https://github.com/bitluni
		http://bitluni.net
*/
#pragma once
#include "VGA.h"
#include "../Graphics/GraphicsR2G2B2S2Swapped.h"

class VGA6Bit : public VGA, public GraphicsR2G2B2S2Swapped
{
  public:

	bool VGA6Bit_useinterrupt;

	VGA6Bit() : VGA(1) { //8 bit based modes only work with I2S1
		interruptStaticChild = &VGA6Bit::interrupt;
	}

	bool init(int mode, const int *redPins, const int *greenPins, const int *bluePins, const int hsyncPin, const int vsyncPin, const int clockPin = -1)	{
		int pinMap[8];
		for (int i = 0; i < 2; i++)
		{
			pinMap[i] = redPins[i];
			pinMap[i + 2] = greenPins[i];
			pinMap[i + 4] = bluePins[i];
		}
		pinMap[6] = hsyncPin;
		pinMap[7] = vsyncPin;			
		return VGA::init(mode, pinMap, 8, clockPin);
	}

	virtual void initSyncBits()	{
		hsyncBitI = vidmodes[mode][vmodeproperties::hSyncPolarity] ? 0x40 : 0;
		vsyncBitI = vidmodes[mode][vmodeproperties::vSyncPolarity] ? 0x80 : 0;
		hsyncBit = hsyncBitI ^ 0x40;
		vsyncBit = vsyncBitI ^ 0x80;
#ifdef CSYNC_HACK
		// For CSYNC hack: vsync pin outputs constant HIGH (0x80)
		SBits = hsyncBitI | 0x80;
#else
		SBits = hsyncBitI | vsyncBitI;
#endif
	}
		
	virtual long syncBits(bool hSync, bool vSync) {
#ifdef CSYNC_HACK
		// Compute electrical signal levels for XNOR
		bool hPin = (hSync ? hsyncBit : hsyncBitI) & 0x40;  // hsync electrical level
		bool vPin = (vSync ? vsyncBit : vsyncBitI) & 0x80;  // vsync electrical level
		// XNOR: output 1 if both same, 0 if different
		bool csync = (hPin && vPin) || (!hPin && !vPin);
		// Output csync on bit 6 (hsync pin), constant HIGH on bit 7 (vsync pin)
		return ((csync ? 0x40 : 0x00) | 0x80) * 0x1010101;
#else
		return ((hSync ? hsyncBit : hsyncBitI) | (vSync ? vsyncBit : vsyncBitI)) * 0x1010101;
#endif
	}

	virtual void propagateResolution(const int xres, const int yres) {
		setResolution(xres, yres);
	}

	virtual Color **allocateFrameBuffer() {
		return (Color **)DMABufferDescriptor::allocateDMABufferArray(yres, vidmodes[mode][vmodeproperties::hRes], true, syncBits(false, false));
	}

	virtual void allocateLineBuffers() {
		VGA::allocateLineBuffers((void **)frameBuffer);
	}

  protected:

	bool useInterrupt()	{ 
		return VGA6Bit_useinterrupt;
	};

	static void interrupt(void *arg);

};
