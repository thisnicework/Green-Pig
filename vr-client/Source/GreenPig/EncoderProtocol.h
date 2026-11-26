// MCU 엔코더 → Mac mini UART 패킷 프로토콜 (순수 C++, Unreal 의존성 없음)
//
// 패킷 (10바이트, 전부 리틀엔디언):
//   [0] SYNC0 = 0xA5
//   [1] SYNC1 = 0x5A
//   [2..3] yaw_raw  uint16, 0.01° 단위 (0 ~ 35999)
//   [4..7] ts_us    uint32, MCU 마이크로초 카운터 (2^32에서 wrap)
//   [8]    status   uint8, bit0 = 엔코더 정상, bit1 = 엔코더 오류
//   [9]    crc8     CRC-8/SMBUS (poly 0x07, init 0), 바이트 [2..8] 대상
//
// 전송 속도 921600 baud, MCU는 1kHz로 전송 (10B x 1000 = 10KB/s, 여유 충분)

#pragma once

#include <cstddef>
#include <cstdint>

namespace GreenPigEncoder
{
	constexpr uint8_t kSync0 = 0xA5;
	constexpr uint8_t kSync1 = 0x5A;
	constexpr size_t kPacketSize = 10;
	constexpr uint32_t kBaudRate = 921600;
	constexpr uint16_t kYawRawFullTurn = 36000;	// 360.00° = 36000

	constexpr uint8_t kStatusOk = 0x01;
	constexpr uint8_t kStatusError = 0x02;

	struct FSample
	{
		float YawDeg = 0.f;		// 0 <= Yaw < 360
		uint32_t McuMicros = 0;	// MCU 타임스탬프
		uint8_t Status = 0;
	};

	uint8_t Crc8(const uint8_t* Data, size_t Len);

	/** 샘플 → 패킷 바이트 (테스트와 MCU 펌웨어 참조용) */
	void Encode(const FSample& Sample, uint8_t (&OutPacket)[kPacketSize]);

	/** 두 MCU 타임스탬프의 차이 (uint32 wrap 안전) */
	uint32_t DeltaMicros(uint32_t Previous, uint32_t Current);

	/**
	 * 바이트 스트림 파서. 임의 크기 조각으로 Feed() 가능.
	 * 깨진 바이트는 동기 바이트를 다시 찾아서 건너뜀 (resync).
	 */
	class FParser
	{
	public:
		/** 바이트 스트림을 넣고, 이번 호출에서 얻은 유효 샘플 수를 반환. 마지막 샘플은 Latest()로 확인. */
		size_t Feed(const uint8_t* Data, size_t Len);

		bool HasSample() const { return bHasSample; }
		const FSample& Latest() const { return LatestSample; }

		uint32_t PacketCount() const { return Packets; }
		uint32_t CrcErrorCount() const { return CrcErrors; }
		uint32_t DroppedByteCount() const { return DroppedBytes; }

		void Reset();

	private:
		void PushByte(uint8_t Byte, size_t& NewSamples);

		uint8_t Buffer[kPacketSize] = {};
		size_t Count = 0;

		FSample LatestSample;
		bool bHasSample = false;

		uint32_t Packets = 0;
		uint32_t CrcErrors = 0;
		uint32_t DroppedBytes = 0;
	};
}
