#include "EncoderProtocol.h"

namespace GreenPigEncoder
{
	uint8_t Crc8(const uint8_t* Data, size_t Len)
	{
		uint8_t Crc = 0;
		for (size_t i = 0; i < Len; ++i)
		{
			Crc ^= Data[i];
			for (int Bit = 0; Bit < 8; ++Bit)
			{
				Crc = (Crc & 0x80) ? static_cast<uint8_t>((Crc << 1) ^ 0x07) : static_cast<uint8_t>(Crc << 1);
			}
		}
		return Crc;
	}

	void Encode(const FSample& Sample, uint8_t (&OutPacket)[kPacketSize])
	{
		// 각도 → 0.01° 정수 (0 ~ 35999로 정규화)
		float Deg = Sample.YawDeg;
		while (Deg < 0.f) Deg += 360.f;
		while (Deg >= 360.f) Deg -= 360.f;
		const uint16_t YawRaw = static_cast<uint16_t>(static_cast<uint32_t>(Deg * 100.f + 0.5f) % kYawRawFullTurn);

		OutPacket[0] = kSync0;
		OutPacket[1] = kSync1;
		OutPacket[2] = static_cast<uint8_t>(YawRaw & 0xFF);
		OutPacket[3] = static_cast<uint8_t>(YawRaw >> 8);
		OutPacket[4] = static_cast<uint8_t>(Sample.McuMicros & 0xFF);
		OutPacket[5] = static_cast<uint8_t>((Sample.McuMicros >> 8) & 0xFF);
		OutPacket[6] = static_cast<uint8_t>((Sample.McuMicros >> 16) & 0xFF);
		OutPacket[7] = static_cast<uint8_t>((Sample.McuMicros >> 24) & 0xFF);
		OutPacket[8] = Sample.Status;
		OutPacket[9] = Crc8(&OutPacket[2], 7);
	}

	uint32_t DeltaMicros(uint32_t Previous, uint32_t Current)
	{
		return Current - Previous;	// unsigned 연산이라 wrap-around 안전
	}

	void FParser::Reset()
	{
		Count = 0;
		bHasSample = false;
		Packets = 0;
		CrcErrors = 0;
		DroppedBytes = 0;
	}

	size_t FParser::Feed(const uint8_t* Data, size_t Len)
	{
		size_t NewSamples = 0;
		for (size_t i = 0; i < Len; ++i)
		{
			PushByte(Data[i], NewSamples);
		}
		return NewSamples;
	}

	void FParser::PushByte(uint8_t Byte, size_t& NewSamples)
	{
		Buffer[Count++] = Byte;

		// 1) 동기 바이트 확인: 어긋나면 맨 앞 바이트를 버리고 다시 찾기
		while (Count > 0 && (Buffer[0] != kSync0 || (Count > 1 && Buffer[1] != kSync1)))
		{
			for (size_t j = 1; j < Count; ++j)
			{
				Buffer[j - 1] = Buffer[j];
			}
			--Count;
			++DroppedBytes;
		}

		// 2) 한 패킷이 다 모이면 CRC 검사
		if (Count < kPacketSize)
		{
			return;
		}

		if (Crc8(&Buffer[2], 7) != Buffer[9])
		{
			// 손상된 패킷: 첫 바이트만 버리고 다음 동기 바이트부터 다시 검사
			++CrcErrors;
			for (size_t j = 1; j < Count; ++j)
			{
				Buffer[j - 1] = Buffer[j];
			}
			--Count;
			++DroppedBytes;
			return;
		}

		const uint16_t YawRaw = static_cast<uint16_t>(Buffer[2] | (Buffer[3] << 8));
		LatestSample.YawDeg = static_cast<float>(YawRaw) / 100.f;
		LatestSample.McuMicros = static_cast<uint32_t>(Buffer[4])
			| (static_cast<uint32_t>(Buffer[5]) << 8)
			| (static_cast<uint32_t>(Buffer[6]) << 16)
			| (static_cast<uint32_t>(Buffer[7]) << 24);
		LatestSample.Status = Buffer[8];
		bHasSample = true;

		++Packets;
		++NewSamples;
		Count = 0;
	}
}
