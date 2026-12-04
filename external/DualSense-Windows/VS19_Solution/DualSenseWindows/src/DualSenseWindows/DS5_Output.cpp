#include "DS5_Output.h"
#include <cmath>

void __DS5W::Output::createHidOutputBuffer(unsigned char* hidOutBuffer, DS5W::DS5OutputState* ptrOutputState) {
	// Feature mask (valid_flag0 / valid_flag1):
	// When USB 4-channel VCM audio haptics are active, clear bits 0x01 (COMPATIBLE_VIBRATION)
	// and 0x02 (HAPTICS_SELECT) so Sony firmware does NOT lock the VCM coils into 0/0 HID rumble.
	// Also keep audio volume/control bits (0x10..0x80) clear so zeroed bytes 0x04..0x07 never mute VCM DAC gain.
	hidOutBuffer[0x00] = ptrOutputState->useAudioHaptics ? 0x0C : 0x0F;
	hidOutBuffer[0x01] = 0xF5;

	// Rumbel motors
	hidOutBuffer[0x02] = ptrOutputState->rightRumble;
	hidOutBuffer[0x03] = ptrOutputState->leftRumble;

	// Mic led
	hidOutBuffer[0x08] = (unsigned char)ptrOutputState->microphoneLed;

	// Player led
	hidOutBuffer[0x2B] = ptrOutputState->playerLeds.bitmask;
	if (ptrOutputState->playerLeds.playerLedFade) {
		hidOutBuffer[0x2B] &= ~(0x20);
	}
	else {
		hidOutBuffer[0x2B] |= 0x20;
	}

	// Player led brightness
	hidOutBuffer[0x26] = 0x03;
	hidOutBuffer[0x29] = ptrOutputState->disableLeds ? 0x01 : 0x2;
	hidOutBuffer[0x2A] = ptrOutputState->playerLeds.brightness;

	// Lightbar
	hidOutBuffer[0x2C] = ptrOutputState->lightbar.r;
	hidOutBuffer[0x2D] = ptrOutputState->lightbar.g;
	hidOutBuffer[0x2E] = ptrOutputState->lightbar.b;

	// Adaptive Triggers
	processTrigger(&ptrOutputState->leftTriggerEffect, &hidOutBuffer[0x15]);
	processTrigger(&ptrOutputState->rightTriggerEffect, &hidOutBuffer[0x0A]);
}

void __DS5W::Output::processTrigger(DS5W::TriggerEffect* ptrEffect, unsigned char* buffer) {
	// Zero all 11 trigger bytes first so switching modes (e.g. EffectEx -> Weapon/Section -> Off)
	// never leaves stale parameter bytes in the HID output report.
	for (int i = 0; i < 11; ++i) {
		buffer[i] = 0x00;
	}

	// Switch on effect
	switch (ptrEffect->effectType) {
		// Continious
		case DS5W::TriggerEffectType::ContinuousResitance:
			// Mode
			buffer[0x00] = 0x01;
			// Parameters
			buffer[0x01] = ptrEffect->Continuous.startPosition;
			buffer[0x02] = ptrEffect->Continuous.force;

			break;

		// Section / Weapon Break
		case DS5W::TriggerEffectType::SectionResitance: {
			unsigned char forceVal = ptrEffect->Section.force;
			unsigned char startPos = ptrEffect->Section.startPosition;
			unsigned char endPos = ptrEffect->Section.endPosition;

			if (forceVal == 0) {
				buffer[0x00] = 0x00;
				buffer[0x01] = 0x00;
				buffer[0x02] = 0x00;
			} else if (startPos < endPos && endPos <= 8) {
				// Official DualSense Weapon mode (0x25): crisp shotgun trigger break across zones [startPos..endPos]
				// Respect ~85% hardware torque cap on 3-bit register (0..6 out of 7 max)
				unsigned short zones = static_cast<unsigned short>((1u << startPos) | (1u << endPos));
				int strengthIdx = static_cast<int>((static_cast<float>(forceVal) / 255.0f) * 8.0f + 0.5f) - 1;
				if (strengthIdx < 0) strengthIdx = 0;
				if (strengthIdx > 6) strengthIdx = 6;

				buffer[0x00] = 0x25;
				buffer[0x01] = static_cast<unsigned char>(zones & 0xFF);
				buffer[0x02] = static_cast<unsigned char>((zones >> 8) & 0xFF);
				buffer[0x03] = static_cast<unsigned char>(strengthIdx);
			} else {
				buffer[0x00] = 0x02;
				buffer[0x01] = startPos;
				buffer[0x02] = endPos;
				buffer[0x03] = forceVal;
			}
			break;
		}

		// EffectEx (0x26 MultiplePositionVibration)
		case DS5W::TriggerEffectType::EffectEx: {
			unsigned char ampByte = ptrEffect->EffectEx.beginForce;
			if (ampByte == 0) {
				buffer[0x00] = 0x00;
				buffer[0x01] = 0x00;
				buffer[0x02] = 0x00;
				break;
			}

			int startZone = static_cast<int>(ptrEffect->EffectEx.startPosition);
			if (startZone < 0) startZone = 0;
			if (startZone > 8) startZone = 8;

			// Smoothly map 1..210 safety-capped amplitude onto 1.0..6.0 across active zones
			// using fractional per-zone interpolation so 25% -> 26% (and all 1% steps) never
			// jump all 9 zones from level 1 to level 2 at once.
			float norm = static_cast<float>(ampByte) / 210.0f;
			if (norm < 0.0f) norm = 0.0f;
			if (norm > 1.0f) norm = 1.0f;

			const float ampFloat = 1.0f + 5.0f * std::pow(norm, 1.15f);
			int baseAmp = static_cast<int>(std::floor(ampFloat));
			if (baseAmp < 1) baseAmp = 1;
			if (baseAmp > 6) baseAmp = 6;
			const float frac = ampFloat - static_cast<float>(baseAmp);

			const int zoneCount = 10 - startZone;
			int extraZones = static_cast<int>(std::lround(frac * static_cast<float>(zoneCount)));
			if (baseAmp >= 6) extraZones = 0;
			if (extraZones < 0) extraZones = 0;
			if (extraZones > zoneCount) extraZones = zoneCount;

			unsigned short zoneMask = 0;
			unsigned int packedAmps = 0;
			int accum = 0;
			for (int i = 0; i < zoneCount; ++i) {
				const int z = startZone + i;
				int zoneAmp = baseAmp;
				accum += extraZones;
				if (accum >= zoneCount) {
					accum -= zoneCount;
					if (zoneAmp < 6) {
						++zoneAmp;
					}
				}
				zoneMask |= static_cast<unsigned short>(1u << z);
				packedAmps |= (static_cast<unsigned int>(zoneAmp) << (3 * z));
			}

			buffer[0x00] = 0x26;
			buffer[0x01] = static_cast<unsigned char>(zoneMask & 0xFF);
			buffer[0x02] = static_cast<unsigned char>((zoneMask >> 8) & 0xFF);
			buffer[0x03] = static_cast<unsigned char>((packedAmps >> 0) & 0xFF);
			buffer[0x04] = static_cast<unsigned char>((packedAmps >> 8) & 0xFF);
			buffer[0x05] = static_cast<unsigned char>((packedAmps >> 16) & 0xFF);
			buffer[0x06] = static_cast<unsigned char>((packedAmps >> 24) & 0xFF);
			buffer[0x09] = (ptrEffect->EffectEx.frequency >= 1) ? ptrEffect->EffectEx.frequency : 15;
			break;
		}

		// Native 10-Zone Multi-Position Feedback (0x21)
		case DS5W::TriggerEffectType::Feedback:
			buffer[0x00] = 0x21;
			buffer[0x01] = ptrEffect->Feedback.zonesLow;
			buffer[0x02] = ptrEffect->Feedback.zonesHigh & 0x03;
			buffer[0x03] = ptrEffect->Feedback.strengths[0];
			buffer[0x04] = ptrEffect->Feedback.strengths[1];
			buffer[0x05] = ptrEffect->Feedback.strengths[2];
			buffer[0x06] = ptrEffect->Feedback.strengths[3] & 0x3F;
			break;

		// Calibrate
		case DS5W::TriggerEffectType::Calibrate:
			// Mode 
			buffer[0x00] = 0xFC;

			break;

		// No resistance / default
		case DS5W::TriggerEffectType::NoResitance:
		default:
			// All zero
			buffer[0x00] = 0x00;
			buffer[0x01] = 0x00;
			buffer[0x02] = 0x00;

			break;
	}		
}
