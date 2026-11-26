// EncoderProtocol 단위 테스트 (Unreal 없이 실행)
// 빌드/실행:
//   g++ -std=c++17 -Wall -Wextra -Werror -I../Source/GreenPig EncoderProtocolTest.cpp ../Source/GreenPig/EncoderProtocol.cpp -o encoder_test && ./encoder_test

#include "EncoderProtocol.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace GreenPigEncoder;

static int gFailures = 0;

#define CHECK(Cond) \
	do { if (!(Cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #Cond); ++gFailures; } } while (0)

static bool NearDeg(float A, float B, float Tol = 0.011f)
{
	return std::fabs(A - B) <= Tol;
}

static void Test_CrcCheckValue()
{
	// CRC-8/SMBUS 표준 검증값: "123456789" -> 0xF4
	const uint8_t Msg[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
	CHECK(Crc8(Msg, sizeof(Msg)) == 0xF4);
}

static void Test_RoundTrip()
{
	const float Yaws[] = { 0.f, 0.01f, 89.99f, 180.f, 270.5f, 359.99f };
	const uint32_t Stamps[] = { 0u, 1u, 12345678u, 0xFFFFFFFFu };

	for (float Yaw : Yaws)
	{
		for (uint32_t Ts : Stamps)
		{
			FSample In;
			In.YawDeg = Yaw;
			In.McuMicros = Ts;
			In.Status = kStatusOk;

			uint8_t Packet[kPacketSize];
			Encode(In, Packet);

			FParser P;
			CHECK(P.Feed(Packet, kPacketSize) == 1);
			CHECK(P.HasSample());
			CHECK(NearDeg(P.Latest().YawDeg, Yaw));
			CHECK(P.Latest().McuMicros == Ts);
			CHECK(P.Latest().Status == kStatusOk);
		}
	}
}

static void Test_YawWrapAround()
{
	// 359.999° 는 0.01° 단위로 360.00 → 0으로 정규화되어야 함
	FSample In;
	In.YawDeg = 359.999f;
	uint8_t Packet[kPacketSize];
	Encode(In, Packet);

	FParser P;
	P.Feed(Packet, kPacketSize);
	CHECK(P.HasSample());
	CHECK(NearDeg(P.Latest().YawDeg, 0.f));
}

static void Test_GarbageAndChunks()
{
	// 앞에 쓰레기 바이트(동기 바이트 A5 포함)를 넣고, 1~7바이트 조각으로 나눠서 넣기
	std::vector<uint8_t> Stream = { 0x00, 0xA5, 0x11, 0xFF, 0x5A, 0xA5 };
	const int N = 20;
	for (int i = 0; i < N; ++i)
	{
		FSample S;
		S.YawDeg = static_cast<float>(i * 17 % 360);
		S.McuMicros = static_cast<uint32_t>(i * 1000);
		S.Status = kStatusOk;
		uint8_t Packet[kPacketSize];
		Encode(S, Packet);
		Stream.insert(Stream.end(), Packet, Packet + kPacketSize);
	}

	for (size_t Chunk = 1; Chunk <= 7; ++Chunk)
	{
		FParser P;
		size_t Total = 0;
		size_t Pos = 0;
		uint32_t LastTs = 0;
		while (Pos < Stream.size())
		{
			const size_t Len = (Pos + Chunk <= Stream.size()) ? Chunk : Stream.size() - Pos;
			Total += P.Feed(&Stream[Pos], Len);
			Pos += Len;
		}
		CHECK(Total == N);
		CHECK(P.PacketCount() == N);
		CHECK(P.CrcErrorCount() == 0);
		LastTs = P.Latest().McuMicros;
		CHECK(LastTs == static_cast<uint32_t>((N - 1) * 1000));
	}
}

static void Test_CorruptedPacketThenRecover()
{
	FSample A; A.YawDeg = 100.f; A.McuMicros = 1000u; A.Status = kStatusOk;
	FSample B; B.YawDeg = 200.f; B.McuMicros = 2000u; B.Status = kStatusOk;

	uint8_t PA[kPacketSize], PB[kPacketSize];
	Encode(A, PA);
	Encode(B, PB);

	PA[3] ^= 0x10;	// 각도 값 손상 → CRC 불일치

	std::vector<uint8_t> Stream(PA, PA + kPacketSize);
	Stream.insert(Stream.end(), PB, PB + kPacketSize);

	FParser P;
	const size_t N = P.Feed(Stream.data(), Stream.size());
	CHECK(N == 1);
	CHECK(P.CrcErrorCount() >= 1);
	CHECK(P.HasSample());
	CHECK(NearDeg(P.Latest().YawDeg, 200.f));
	CHECK(P.Latest().McuMicros == 2000u);
}

static void Test_SyncBytesInsidePayload()
{
	// 각도 raw = 0x5AA5 (= 23205 → 232.05°) → 페이로드 시작 바이트가 [A5 5A] 가 되는 경우
	FSample S;
	S.YawDeg = 232.05f;
	S.McuMicros = 0xA55AA55Au;
	S.Status = kStatusOk;
	uint8_t Packet[kPacketSize];
	Encode(S, Packet);
	CHECK(Packet[2] == 0xA5 && Packet[3] == 0x5A);	// 페이로드 안에 동기 바이트가 있는지 확인

	// 연속 두 패킷 (두 번째 패킷 앞에 첫 패킷의 페이로드가 붙음)
	std::vector<uint8_t> Stream(Packet, Packet + kPacketSize);
	Stream.insert(Stream.end(), Packet, Packet + kPacketSize);

	FParser P;
	CHECK(P.Feed(Stream.data(), Stream.size()) == 2);
	CHECK(P.CrcErrorCount() == 0);
	CHECK(P.Latest().McuMicros == 0xA55AA55Au);
}

static void Test_DeltaMicrosWrap()
{
	CHECK(DeltaMicros(0xFFFFFF00u, 0x00000100u) == 0x200u);
	CHECK(DeltaMicros(100u, 1100u) == 1000u);
}

static void Test_FullDropDoesNotStall()
{
	// 전부 쓰레기만 들어와도 버퍼가 멈추지 않고, 이후 정상 패킷은 읽혀야 함
	std::vector<uint8_t> Junk(500, 0x77);
	FParser P;
	P.Feed(Junk.data(), Junk.size());
	CHECK(!P.HasSample());
	CHECK(P.DroppedByteCount() > 0);

	FSample S; S.YawDeg = 45.f; S.McuMicros = 42u; S.Status = kStatusOk;
	uint8_t Packet[kPacketSize];
	Encode(S, Packet);
	CHECK(P.Feed(Packet, kPacketSize) == 1);
	CHECK(NearDeg(P.Latest().YawDeg, 45.f));
}

int main()
{
	Test_CrcCheckValue();
	Test_RoundTrip();
	Test_YawWrapAround();
	Test_GarbageAndChunks();
	Test_CorruptedPacketThenRecover();
	Test_SyncBytesInsidePayload();
	Test_DeltaMicrosWrap();
	Test_FullDropDoesNotStall();

	if (gFailures == 0)
	{
		std::printf("ALL TESTS PASSED\n");
		return 0;
	}
	std::printf("%d FAILURE(S)\n", gFailures);
	return 1;
}
