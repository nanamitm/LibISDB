/*
  LibISDB
  Copyright(c) 2017-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/

/**
 @file   libisdbtest.cpp
 @brief  ユニットテスト
 @author DBCTRADO
*/


#include "../LibISDB/LibISDB.hpp"

#include <clocale>

#if defined(LIBISDB_WINDOWS) && defined(LIBISDB_WCHAR)
#define LIBISDB_TEST_WMAIN
#endif

#ifndef LIBISDB_TEST_WMAIN
#define CATCH_CONFIG_MAIN
#else
#define CATCH_CONFIG_RUNNER
#endif
#include "../Thirdparty/Catch/catch.hpp"

#include "../LibISDB/Base/DebugDef.hpp"


using namespace LibISDB::Literals;

namespace
{
#ifdef __cpp_char8_t
	typedef char8_t Char8;
#else
	typedef char Char8;
#endif

	const uint8_t * operator"" _b8(const char *str, size_t length) {
		return reinterpret_cast<const uint8_t *>(str);
	}

#ifdef __cpp_char8_t
	const uint8_t * operator"" _b8(const char8_t *str, size_t length) {
		return reinterpret_cast<const uint8_t *>(str);
	}
#endif
}


#include "../LibISDB/Utilities/AlignedAlloc.hpp"

TEST_CASE("AlignedAlloc", "[utility][memory]")
{
	std::uint8_t *buffer = static_cast<std::uint8_t *>(LibISDB::AlignedAlloc(32, 16));
	CHECK((reinterpret_cast<std::uintptr_t>(buffer) & 15) == 0);
	for (size_t i = 0; i < 32; i++)
		buffer[i] = static_cast<std::uint8_t>(i);
	buffer = static_cast<std::uint8_t *>(LibISDB::AlignedRealloc(buffer, 64, 32));
	CHECK((reinterpret_cast<std::uintptr_t>(buffer) & 31) == 0);
	CHECK(
		[buffer]() -> bool {
			for (size_t i = 0; i < 32; i++) {
				if (buffer[i] != i)
					return false;
			}
			return true;
		}());
	buffer = static_cast<std::uint8_t *>(LibISDB::AlignedRealloc(buffer, 16, 32, 5));
	CHECK(((reinterpret_cast<std::uintptr_t>(buffer) + 5) & 31) == 0);
	CHECK(
		[buffer]() -> bool {
			for (size_t i = 0; i < 16; i++) {
				if (buffer[i] != i)
					return false;
			}
			return true;
		}());
	LibISDB::AlignedFree(buffer);

	buffer = static_cast<std::uint8_t *>(LibISDB::AlignedAlloc(16, 16, 15));
	CHECK(((reinterpret_cast<std::uintptr_t>(buffer) + 15) & 15) == 0);
	buffer = static_cast<std::uint8_t *>(LibISDB::AlignedRealloc(buffer, 64, 32, 2));
	CHECK(((reinterpret_cast<std::uintptr_t>(buffer) + 2) & 31) == 0);
	LibISDB::AlignedFree(buffer);
}


#include "../LibISDB/Utilities/CRC.hpp"

TEST_CASE("CRC", "[utility][hash]")
{
	// CRC-16 (IBM)
	{
		CHECK(LibISDB::CRC16::Calc(nullptr, 0) == LibISDB::CRC16::InitialValue);
		CHECK(LibISDB::CRC16::Calc(u8"The quick brown fox jumps over the lazy dog"_b8, 43) == 0x60AE_u16);

		LibISDB::Hasher<LibISDB::CRC16> crc16;

		CHECK(crc16.Get() == LibISDB::CRC16::InitialValue);
		CHECK(crc16.Calc(u8"The quick brown fox "_b8, 20) == 0xD2A3_u16);
		CHECK(crc16.Calc(u8"jumps over the lazy dog"_b8, 23) == 0x60AE_u32);
		CHECK(crc16.Get() == 0x60AE_u32);
	}

	// CRC-16-CCITT
	{
		CHECK(LibISDB::CRC16CCITT::Calc(nullptr, 0) == LibISDB::CRC16CCITT::InitialValue);
		CHECK(LibISDB::CRC16CCITT::Calc(u8"The quick brown fox jumps over the lazy dog"_b8, 43) == 0xF0C8_u16);

		LibISDB::Hasher<LibISDB::CRC16CCITT> crc16;

		CHECK(crc16.Get() == LibISDB::CRC16::InitialValue);
		CHECK(crc16.Calc(u8"The quick brown fox "_b8, 20) == 0x9D25_u16);
		CHECK(crc16.Calc(u8"jumps over the lazy dog"_b8, 23) == 0xF0C8_u16);
		CHECK(crc16.Get() == 0xF0C8_u16);
	}

	// CRC-32
	{
		CHECK(LibISDB::CRC32::Calc(nullptr, 0) == LibISDB::CRC32::InitialValue);
		CHECK(LibISDB::CRC32::Calc(u8"The quick brown fox jumps over the lazy dog"_b8, 43) == 0x414FA339_u32);

		LibISDB::Hasher<LibISDB::CRC32> crc32;

		CHECK(crc32.Get() == LibISDB::CRC32::InitialValue);
		CHECK(crc32.Calc(u8"The quick brown fox "_b8, 20) == 0x88B075E2_u32);
		CHECK(crc32.Calc(u8"jumps over the lazy dog"_b8, 23) == 0x414FA339_u32);
		CHECK(crc32.Get() == 0x414FA339_u32);
	}

	// CRC-32/MPEG-2
	{
		CHECK(LibISDB::CRC32MPEG2::Calc(nullptr, 0) == LibISDB::CRC32MPEG2::InitialValue);
		CHECK(LibISDB::CRC32MPEG2::Calc(u8"The quick brown fox jumps over the lazy dog"_b8, 43) == 0xBA62119E_u32);

		LibISDB::Hasher<LibISDB::CRC32MPEG2> crc32;

		CHECK(crc32.Get() == LibISDB::CRC32MPEG2::InitialValue);
		CHECK(crc32.Calc(u8"The quick brown fox "_b8, 20) == 0xF7E3F54F_u32);
		CHECK(crc32.Calc(u8"jumps over the lazy dog"_b8, 23) == 0xBA62119E_u32);
		CHECK(crc32.Get() == 0xBA62119E_u32);
	}
}


#include "../LibISDB/Utilities/Sort.hpp"

TEST_CASE("Sort", "[utility][sort]")
{
	int list1[] = {6, 3, 1, 2, 4, 0, 5};
	LibISDB::InsertionSort(list1);
	CHECK(
		[&list1]() -> bool {
			for (int i = 0; i < static_cast<int>(std::size(list1)); i++) {
				if (list1[i] != i)
					return false;
			}
			return true;
		}());
	LibISDB::InsertionSort(list1, list1 + std::size(list1), std::greater<int>());
	CHECK(
		[&list1]() -> bool {
			for (int i = 0; i < static_cast<int>(std::size(list1)); i++) {
				if (list1[i] != static_cast<int>(std::size(list1)) - 1 - i)
					return false;
			}
			return true;
		}());

	struct item {
		int value;
		LibISDB::String text;
		bool operator < (const item &rhs) const { return value < rhs.value; }
	};
	item list2[] = {
		{3, LIBISDB_STR("three-1")},
		{2, LIBISDB_STR("two-1")},
		{3, LIBISDB_STR("three-2")},
		{1, LIBISDB_STR("one")},
		{0, LIBISDB_STR("zero")},
		{2, LIBISDB_STR("two-2")},
	};
	const item list2_sorted[] = {
		{0, LIBISDB_STR("zero")},
		{1, LIBISDB_STR("one")},
		{2, LIBISDB_STR("two-1")},
		{2, LIBISDB_STR("two-2")},
		{3, LIBISDB_STR("three-1")},
		{3, LIBISDB_STR("three-2")},
	};
	LibISDB::InsertionSort(list2);
	CHECK((
		[&list2, &list2_sorted]() -> bool {
			for (int i = 0; i < static_cast<int>(std::size(list2)); i++) {
				if ((list2[i].value != list2_sorted[i].value)
						|| (list2[i].text != list2_sorted[i].text))
					return false;
			}
			return true;
		}()));
}


#include "../LibISDB/Utilities/MD5.hpp"

TEST_CASE("MD5", "[utility][hash]")
{
	LibISDB::MD5Value md5;

	static const LibISDB::MD5Value zero_md5 = {
		0xD4, 0x1D, 0x8C, 0xD9, 0x8F, 0x00, 0xB2, 0x04, 0xE9, 0x80, 0x09, 0x98, 0xEC, 0xF8, 0x42, 0x7E
	};
	md5 = LibISDB::CalcMD5(nullptr, 0);
	CHECK(md5 == zero_md5);

	static const LibISDB::MD5Value fox_md5 = {
		0x9E, 0x10, 0x7D, 0x9D, 0x37, 0x2B, 0xB6, 0x82, 0x6B, 0xD8, 0x1D, 0x35, 0x42, 0xA4, 0x19, 0xD6
	};
	md5 = LibISDB::CalcMD5(u8"The quick brown fox jumps over the lazy dog"_b8, 43);
	CHECK(md5 == fox_md5);
}


#include "../LibISDB/Utilities/Utilities.hpp"

TEST_CASE("Load", "[utility][load]")
{
	const Char8 *Data = u8"ABCDE";

	CHECK(LibISDB::Load16(Data) == 0x4142_u16);
	CHECK(LibISDB::Load16(Data + 1) == 0x4243_u16);
	CHECK(LibISDB::Load24(Data) == 0x414243_u32);
	CHECK(LibISDB::Load24(Data + 1) == 0x424344_u32);
	CHECK(LibISDB::Load32(Data) == 0x41424344_u32);
	CHECK(LibISDB::Load32(Data + 1) == 0x42434445_u32);
}


#include "../LibISDB/Base/ARIBString.hpp"

TEST_CASE("ARIBString", "[base][string]")
{
	LibISDB::ARIBStringDecoder decoder;
	LibISDB::String str;

	// "テレビショッピング"
	decoder.Decode("\x1b\x7c\xc6\xec\xd3\xb7\xe7\xc3\xd4\xf3\xb0"_b8, 11, &str);
	CHECK(str.compare(LIBISDB_STR("\u30c6\u30ec\u30d3\u30b7\u30e7\u30c3\u30d4\u30f3\u30b0")) == 0);

	// "番組内容②"
	decoder.Decode("\x48\x56\x41\x48\x46\x62\x4d\x46\x1b\x24\x2a\x3b\x1b\x7d\xfe\xe2"_b8, 16, &str);
	CHECK(str.compare(LIBISDB_STR("\u756a\u7d44\u5185\u5bb9\u2461")) == 0);
}


#include "../LibISDB/Base/DateTime.hpp"

TEST_CASE("DateTime", "[base][time]")
{
	LibISDB::DateTime Time;

	CHECK_FALSE(Time.IsValid());

	Time.Year        = 2000;
	Time.Month       = 12;
	Time.Day         = 31;
	Time.Hour        = 23;
	Time.Minute      = 59;
	Time.Second      = 59;
	Time.Millisecond = 0;

	Time.SetDayOfWeek();
	CHECK(Time.DayOfWeek == 0);

	CHECK(Time.IsValid());

	Time.OffsetSeconds(1);

	CHECK(Time.Year == 2001);
	CHECK(Time.Month == 1);
	CHECK(Time.Day == 1);
	CHECK(Time.DayOfWeek == 1);
	CHECK(Time.Hour == 0);
	CHECK(Time.Minute == 0);
	CHECK(Time.Second == 0);
	CHECK(Time.Millisecond == 0);

	LibISDB::DateTime Time2(Time);

	CHECK(Time2.IsValid());
	CHECK(Time2 == Time);
	CHECK_FALSE(Time2 < Time);
	CHECK(Time2 <= Time);
	CHECK_FALSE(Time2 > Time);
	CHECK(Time2 >= Time);
	CHECK(Time2.Compare(Time) == 0);
	CHECK(Time2.DiffMilliseconds(Time) == 0LL);

	Time2.OffsetMinutes(-30);

	CHECK(Time2.Year == 2000);
	CHECK(Time2.Month == 12);
	CHECK(Time2.Day == 31);
	CHECK(Time2.DayOfWeek == 0);
	CHECK(Time2.Hour == 23);
	CHECK(Time2.Minute == 30);
	CHECK(Time2.Second == 0);
	CHECK(Time2.Millisecond == 0);

	CHECK(Time2 != Time);
	CHECK(Time2 < Time);
	CHECK(Time2 <= Time);
	CHECK(Time > Time2);
	CHECK(Time >= Time2);
	CHECK(Time2.Compare(Time) < 0);
	CHECK(Time.Compare(Time2) > 0);
	CHECK(Time2.Diff(Time) == std::chrono::milliseconds(-30LL * 60LL * 1000LL));
	CHECK(Time2.DiffMilliseconds(Time) == -30LL * 60LL * 1000LL);
	CHECK(Time2.DiffSeconds(Time) == -30LL * 60LL);

	unsigned long long LinearSeconds = Time.GetLinearSeconds();
	Time2.FromLinearSeconds(LinearSeconds);
	CHECK(Time == Time2);

	LinearSeconds += 60;
	Time.FromLinearSeconds(LinearSeconds);
	Time2.OffsetSeconds(60);
	CHECK(Time == Time2);

	Time.Millisecond = 500;
	unsigned long long LinearMilliseconds = Time.GetLinearMilliseconds();
	CHECK(LinearMilliseconds == LinearSeconds * 1000ULL + 500ULL);
	Time2.FromLinearMilliseconds(LinearMilliseconds);
	CHECK(Time == Time2);
}


#include "../LibISDB/Base/BitstreamReader.hpp"

TEST_CASE("BitstreamReader bounds", "[base][bitstream]")
{
	SECTION("Empty and exhausted input") {
		LibISDB::BitstreamReader Empty(nullptr, 0);
		CHECK(Empty.GetUE_V() == -1);
		CHECK(Empty.IsOverrun());
		CHECK(Empty.GetSE_V() == -1);

		const std::uint8_t Data[] = {0x80};
		LibISDB::BitstreamReader Reader(Data, sizeof(Data));
		CHECK(Reader.GetBits(8) == 0x80);
		CHECK(Reader.GetUE_V() == -1);
		CHECK(Reader.IsOverrun());
	}
	SECTION("Truncated and oversized codes") {
		const std::uint8_t Data[] = {0x00, 0x00, 0x00, 0x00, 0x80};
		LibISDB::BitstreamReader Truncated(Data, 1);
		CHECK(Truncated.GetUE_V() == -1);
		CHECK(Truncated.IsOverrun());
		LibISDB::BitstreamReader Oversized(Data, sizeof(Data));
		CHECK(Oversized.GetSE_V() == -1);
		CHECK(Oversized.IsOverrun());
	}
	SECTION("Valid unsigned and signed codes") {
		const std::uint8_t Data[] = {0xA6}; // 1, 010, 011
		LibISDB::BitstreamReader Reader(Data, sizeof(Data));
		CHECK(Reader.GetUE_V() == 0);
		CHECK(Reader.GetSE_V() == 1);
		CHECK(Reader.GetSE_V() == -1);
		CHECK_FALSE(Reader.IsOverrun());
	}
}


#include "../LibISDB/Base/StreamBufferDataStreamer.hpp"
#include "../LibISDB/Base/StreamBuffer.hpp"
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

namespace
{

// Output is written by the streaming thread outside the input lock; this
// one takes a while, so the test can act while a write is in progress
class SlowStreamBufferStreamer
	: public LibISDB::StreamBufferDataStreamer
{
public:
	std::atomic<bool> Entered{false};
	std::atomic<bool> Done{false};
	std::chrono::milliseconds Delay{300};

protected:
	size_t OutputData(const std::uint8_t *pData, size_t DataSize) override
	{
		Entered = true;
		std::this_thread::sleep_for(Delay);
		const size_t Result = StreamBufferDataStreamer::OutputData(pData, DataSize);
		Done = true;
		return Result;
	}

	bool IsOutputValid() const override { return true; }
};

bool StartSlowWrite(SlowStreamBufferStreamer &Streamer)
{
	auto Output = std::make_shared<LibISDB::StreamBuffer>();
	if (!Output->Create(188 * 4, 1, 4)
			|| !Streamer.CreateInputBuffer(188 * 4, 1, 4)
			|| !Streamer.SetOutputBuffer(Output)
			|| !Streamer.AllocateOutputCacheBuffer(188)
			|| !Streamer.Start())
		return false;

	const std::vector<std::uint8_t> Data(188, 0x47);
	if (!Streamer.InputData(Data.data(), Data.size()))
		return false;

	for (int i = 0; (i < 500) && !Streamer.Entered; i++)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	return Streamer.Entered;
}

}

TEST_CASE("DataStreamer output target changes wait for an in-progress write", "[base][streamer]")
{
	SlowStreamBufferStreamer Streamer;
	REQUIRE(StartSlowWrite(Streamer));

	// Used to take only the input lock, so the buffer was freed under the
	// streaming thread while it was still writing to it
	Streamer.FreeOutputBuffer();
	CHECK(Streamer.Done);
	CHECK_FALSE(Streamer.HasOutputBuffer());

	Streamer.Stop();
}

TEST_CASE("DataStreamer Stop waits for a slow output instead of killing the thread", "[base][streamer]")
{
	SlowStreamBufferStreamer Streamer;
	REQUIRE(StartSlowWrite(Streamer));

	// The timeout expires while OutputData() is still running. The thread used
	// to be killed with TerminateThread at this point on Windows
	Streamer.Stop(std::chrono::milliseconds(50));
	CHECK(Streamer.Done);
	CHECK_FALSE(Streamer.IsStarted());
}


#include "../LibISDB/MediaParsers/H264Parser.hpp"

TEST_CASE("H264 SPS rejects truncated Exp-Golomb fields", "[media][h264]")
{
	// Baseline 320x240 SPS followed by an access unit delimiter.
	const std::uint8_t Valid[] = {
		0x00, 0x00, 0x01, 0x67, 0x42, 0x00, 0x1E, 0xDA, 0x05, 0x07, 0xE4,
		0x00, 0x00, 0x01, 0x09, 0xF0};
	LibISDB::H264AccessUnit AccessUnit;
	AccessUnit.SetData(Valid, sizeof(Valid));
	REQUIRE(AccessUnit.ParseHeader());
	CHECK(AccessUnit.GetHorizontalSize() == 320);
	CHECK(AccessUnit.GetVerticalSize() == 240);

	// The SPS ends in the middle of pic_width_in_mbs_minus1.
	const std::uint8_t Truncated[] = {
		0x00, 0x00, 0x01, 0x67, 0x42, 0x00, 0x1E, 0xDA, 0x05,
		0x00, 0x00, 0x01, 0x09, 0xF0};
	LibISDB::H264AccessUnit Broken;
	Broken.SetData(Truncated, sizeof(Truncated));
	CHECK_FALSE(Broken.ParseHeader());
}


#include "../LibISDB/MediaParsers/H265Parser.hpp"

namespace
{

// Writes an H.265 SPS RBSP bit by bit
class H265SPSWriter
{
public:
	void Bits(std::uint64_t Value, int Count)
	{
		for (int i = Count - 1; i >= 0; i--) {
			if ((m_BitPos & 7) == 0)
				m_RBSP.push_back(0);
			if ((Value >> i) & 1)
				m_RBSP.back() |= static_cast<std::uint8_t>(0x80 >> (m_BitPos & 7));
			m_BitPos++;
		}
	}

	void UE(std::uint32_t Value)
	{
		const std::uint64_t CodeNum = static_cast<std::uint64_t>(Value) + 1;
		int Length = 0;
		while ((CodeNum >> (Length + 1)) != 0)
			Length++;
		Bits(0, Length);
		Bits(CodeNum, Length + 1);
	}

	// SPS fields up to num_short_term_ref_pic_sets (1920x1080, one sub-layer)
	void WriteHeader()
	{
		Bits(0, 4);  // sps_video_parameter_set_id
		Bits(0, 3);  // sps_max_sub_layers_minus1
		Bits(1, 1);  // sps_temporal_id_nesting_flag
		Bits(0, 2);  // general_profile_space
		Bits(0, 1);  // general_tier_flag
		Bits(1, 5);  // general_profile_idc (Main)
		Bits(0x60000000, 32); // general_profile_compatibility_flag
		Bits(0x9, 4); // progressive, interlaced, non_packed, frame_only
		Bits(0, 44); // general_reserved_zero_44bits
		Bits(120, 8); // general_level_idc
		UE(0);       // sps_seq_parameter_set_id
		UE(1);       // chroma_format_idc
		UE(1920);    // pic_width_in_luma_samples
		UE(1080);    // pic_height_in_luma_samples
		Bits(0, 1);  // conformance_window_flag
		UE(0);       // bit_depth_luma_minus8
		UE(0);       // bit_depth_chroma_minus8
		UE(4);       // log2_max_pic_order_cnt_lsb_minus4
		Bits(1, 1);  // sps_sub_layer_ordering_info_present_flag
		UE(4);       // sps_max_dec_pic_buffering_minus1
		UE(2);       // sps_max_num_reorder_pics
		UE(0);       // sps_max_latency_increase_plus1
		UE(0);       // log2_min_luma_coding_block_size_minus3
		UE(3);       // log2_diff_max_min_luma_coding_block_size
		UE(0);       // log2_min_luma_transform_block_size_minus2
		UE(3);       // log2_diff_max_min_luma_transform_block_size
		UE(0);       // max_transform_hierarchy_depth_inter
		UE(0);       // max_transform_hierarchy_depth_intra
		Bits(0, 1);  // scaling_list_enabled_flag
		Bits(0, 1);  // amp_enabled_flag
		Bits(0, 1);  // sample_adaptive_offset_enabled_flag
		Bits(0, 1);  // pcm_enabled_flag
		UE(1);       // num_short_term_ref_pic_sets
	}

	// SPS NAL unit (with emulation prevention) followed by an access unit delimiter
	std::vector<std::uint8_t> MakeAccessUnit()
	{
		Bits(1, 1); // rbsp_stop_one_bit
		while ((m_BitPos & 7) != 0)
			Bits(0, 1);

		std::vector<std::uint8_t> Data = {0x00, 0x00, 0x01, 0x42, 0x01};
		int Zeros = 0;
		for (const std::uint8_t Byte : m_RBSP) {
			if ((Zeros == 2) && (Byte <= 0x03)) {
				Data.push_back(0x03);
				Zeros = 0;
			}
			Data.push_back(Byte);
			Zeros = (Byte == 0x00) ? Zeros + 1 : 0;
		}
		for (const std::uint8_t Byte : {0x00, 0x00, 0x01, 0x46, 0x01, 0x50})
			Data.push_back(Byte);
		return Data;
	}

private:
	std::vector<std::uint8_t> m_RBSP;
	int m_BitPos = 0;
};

}

TEST_CASE("H265 SPS bounds the short-term RPS loops", "[media][h265]")
{
	SECTION("Valid SPS") {
		H265SPSWriter Writer;
		Writer.WriteHeader();
		Writer.UE(1);      // num_negative_pics
		Writer.UE(0);      // num_positive_pics
		Writer.UE(0);      // delta_poc_s0_minus1
		Writer.Bits(1, 1); // used_by_curr_pic_s0_flag
		Writer.Bits(0, 1); // long_term_ref_pics_present_flag
		Writer.Bits(0, 1); // sps_temporal_mvp_enabled_flag
		Writer.Bits(0, 1); // strong_intra_smoothing_enabled_flag
		Writer.Bits(0, 1); // vui_parameters_present_flag
		const auto Data = Writer.MakeAccessUnit();

		LibISDB::H265AccessUnit AccessUnit;
		AccessUnit.SetData(Data.data(), Data.size());
		REQUIRE(AccessUnit.ParseHeader());
		CHECK(AccessUnit.GetHorizontalSize() == 1920);
		CHECK(AccessUnit.GetVerticalSize() == 1080);
	}
	SECTION("Huge num_negative_pics is rejected without looping") {
		// Before the fix this looped about 2^31 times
		H265SPSWriter Writer;
		Writer.WriteHeader();
		Writer.UE(0x7FFFFFFE); // num_negative_pics
		Writer.UE(0);          // num_positive_pics
		const auto Data = Writer.MakeAccessUnit();

		LibISDB::H265AccessUnit AccessUnit;
		AccessUnit.SetData(Data.data(), Data.size());
		CHECK_FALSE(AccessUnit.ParseHeader());
	}
	SECTION("Pictures beyond the DPB size are rejected") {
		H265SPSWriter Writer;
		Writer.WriteHeader();
		Writer.UE(10); // num_negative_pics
		Writer.UE(10); // num_positive_pics
		const auto Data = Writer.MakeAccessUnit();

		LibISDB::H265AccessUnit AccessUnit;
		AccessUnit.SetData(Data.data(), Data.size());
		CHECK_FALSE(AccessUnit.ParseHeader());
	}
}


TEST_CASE("Parsing the header leaves the access unit data unchanged", "[media][h264][h265]")
{
	// H264ParserFilter passes the access unit on to the decoder after parsing it,
	// so emulation prevention bytes (00 00 03) must not be removed in place.

	SECTION("H.264") {
		const std::vector<std::uint8_t> Data = {
			0x00, 0x00, 0x01, 0x06, 0x05, 0x00, 0x00, 0x03, 0x01, 0x80,             // SEI with 00 00 03
			0x00, 0x00, 0x01, 0x67, 0x42, 0x00, 0x1E, 0xDA, 0x05, 0x07, 0xE4,       // SPS 320x240
			0x00, 0x00, 0x01, 0x09, 0xF0};                                          // AUD
		LibISDB::H264AccessUnit AccessUnit;
		AccessUnit.SetData(Data.data(), Data.size());
		REQUIRE(AccessUnit.ParseHeader());
		CHECK(AccessUnit.GetHorizontalSize() == 320);
		CHECK(std::equal(Data.begin(), Data.end(), AccessUnit.GetData()));
	}
	SECTION("H.265") {
		H265SPSWriter Writer;
		Writer.WriteHeader();
		Writer.UE(1);      // num_negative_pics
		Writer.UE(0);      // num_positive_pics
		Writer.UE(0);      // delta_poc_s0_minus1
		Writer.Bits(1, 1); // used_by_curr_pic_s0_flag
		Writer.Bits(0, 4); // long_term, temporal_mvp, strong_intra_smoothing, vui flags
		const auto SPS = Writer.MakeAccessUnit(); // the 44 reserved zero bits get 00 00 03

		std::vector<std::uint8_t> Data = {
			0x00, 0x00, 0x01, 0x4E, 0x01, 0x05, 0x00, 0x00, 0x03, 0x01, 0x80}; // prefix SEI with 00 00 03
		Data.insert(Data.end(), SPS.begin(), SPS.end());
		const std::uint8_t EmulationPrevention[] = {0x00, 0x00, 0x03};
		REQUIRE(std::search(SPS.begin(), SPS.end(), std::begin(EmulationPrevention), std::end(EmulationPrevention)) != SPS.end());

		LibISDB::H265AccessUnit AccessUnit;
		AccessUnit.SetData(Data.data(), Data.size());
		REQUIRE(AccessUnit.ParseHeader());
		CHECK(AccessUnit.GetHorizontalSize() == 1920);
		CHECK(std::equal(Data.begin(), Data.end(), AccessUnit.GetData()));
	}
}


#include "../LibISDB/MediaParsers/MPEG2VideoParser.hpp"

TEST_CASE("MPEG-2 sequence header with an intra quantiser matrix", "[media][mpeg2]")
{
	std::vector<std::uint8_t> Data = {
		0x00, 0x00, 0x01, 0xB3,
		0x2D, 0x01, 0xE0, // 720x480
		0x24,             // aspect_ratio_information 2, frame_rate_code 4
		0x48, 0xD1,       // bit_rate_value 0x12345 (bits 17-2)
		0x60,             // bit_rate_value (bits 1-0), marker_bit
		0x03,             // load_intra_quantiser_matrix = 1, first matrix bit = 1
	};
	// intra_quantiser_matrix continues for 63 more bytes; the last bit of the
	// 64th byte is load_non_intra_quantiser_matrix = 0
	Data.insert(Data.end(), 63, 0x21);
	Data.push_back(0x20);
	REQUIRE(Data.size() == 12 + 64);

	// sequence_extension with bit_rate_extension 0x801
	const std::uint8_t Extension[] = {0x00, 0x00, 0x01, 0xB5, 0x14, 0x8A, 0x10, 0x03, 0x00, 0x00};
	Data.insert(Data.end(), std::begin(Extension), std::end(Extension));

	LibISDB::MPEG2Sequence Sequence;
	Sequence.SetData(Data.data(), Data.size());
	REQUIRE(Sequence.ParseHeader());
	CHECK(Sequence.GetHorizontalSize() == 720);
	CHECK(Sequence.GetVerticalSize() == 480);
	CHECK(Sequence.GetLoadIntraQuantiserMatrix());
	CHECK(Sequence.GetBitRate() == ((0x801_u32 << 18) | 0x12345_u32));
}


#include "../LibISDB/MediaParsers/ADTSParser.hpp"

namespace
{

// AAC LC, 48kHz, stereo, protection_absent = 1
std::vector<std::uint8_t> MakeADTSFrame(std::uint8_t SamplingFreqIndex, std::uint16_t FrameLength)
{
	std::vector<std::uint8_t> Frame(FrameLength, 0x00);
	Frame[0] = 0xFF;
	Frame[1] = 0xF1;
	Frame[2] = static_cast<std::uint8_t>((1 << 6) | (SamplingFreqIndex << 2));
	Frame[3] = static_cast<std::uint8_t>((2 << 6) | ((FrameLength >> 11) & 0x03));
	Frame[4] = static_cast<std::uint8_t>(FrameLength >> 3);
	Frame[5] = static_cast<std::uint8_t>(((FrameLength & 0x07) << 5) | 0x1F);
	Frame[6] = 0xFC;
	return Frame;
}

class CountingADTSHandler
	: public LibISDB::ADTSParser::FrameHandler
{
public:
	void OnADTSFrame(const LibISDB::ADTSParser *pParser, const LibISDB::ADTSFrame *pFrame) override
	{
		Lengths.push_back(pFrame->GetFrameLength());
	}

	std::vector<std::uint16_t> Lengths;
};

}

TEST_CASE("ADTSFrame rejects an undefined sampling frequency index", "[media][adts]")
{
	const std::vector<std::uint8_t> Data = MakeADTSFrame(13, 16);
	LibISDB::ADTSFrame Frame;
	Frame.SetData(Data.data(), Data.size());
	CHECK_FALSE(Frame.ParseHeader());
	CHECK(Frame.GetSamplingFreqIndex() == 13);
	CHECK(Frame.GetSamplingFreq() == 0);

	const std::vector<std::uint8_t> Valid = MakeADTSFrame(3, 16);
	Frame.SetData(Valid.data(), Valid.size());
	REQUIRE(Frame.ParseHeader());
	CHECK(Frame.GetSamplingFreq() == 48000);
}

TEST_CASE("ADTSParser syncs on a frame preceded by an extra 0xFF", "[media][adts]")
{
	std::vector<std::uint8_t> Data = {0xFF};
	const std::vector<std::uint8_t> First = MakeADTSFrame(3, 20);
	const std::vector<std::uint8_t> Second = MakeADTSFrame(3, 24);
	Data.insert(Data.end(), First.begin(), First.end());
	Data.insert(Data.end(), Second.begin(), Second.end());

	CountingADTSHandler Handler;
	LibISDB::ADTSParser Parser(&Handler);
	Parser.StoreES(Data.data(), Data.size());
	CHECK(Handler.Lengths == std::vector<std::uint16_t>{20, 24});
}


#include "../LibISDB/TS/TSPacket.hpp"

TEST_CASE("TSPacket payload stays inside the packet", "[ts][packet]")
{
	// adaptation_field_control = 3 (adaptation field + payload)
	const auto MakePacket = [](std::uint8_t AdaptationFieldLength) {
		std::uint8_t Raw[188];
		std::fill(std::begin(Raw), std::end(Raw), 0xFF_u8);
		Raw[0] = 0x47;
		Raw[1] = 0x00;
		Raw[2] = 0x11;
		Raw[3] = 0x30;
		Raw[4] = AdaptationFieldLength;
		Raw[5] = 0x00;
		return std::vector<std::uint8_t>(std::begin(Raw), std::end(Raw));
	};

	SECTION("The longest valid adaptation field leaves one payload byte") {
		const std::vector<std::uint8_t> Raw = MakePacket(182);
		LibISDB::TSPacket Packet;
		REQUIRE(Packet.SetData(Raw.data(), Raw.size()) == Raw.size());
		REQUIRE(Packet.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);
		CHECK(Packet.GetPayloadSize() == 1);
		CHECK(Packet.GetPayloadData() == Packet.GetData() + 187);
	}

	// Such packets are FormatError, but are still passed downstream when
	// TSPacketParserFilter::SetOutputErrorPacket(true) is set
	for (const std::uint8_t Length : {183, 200, 255}) {
		DYNAMIC_SECTION("Invalid adaptation field length " << int(Length)) {
			const std::vector<std::uint8_t> Raw = MakePacket(Length);
			LibISDB::TSPacket Packet;
			REQUIRE(Packet.SetData(Raw.data(), Raw.size()) == Raw.size());
			REQUIRE(Packet.ParsePacket() == LibISDB::TSPacket::ParseResult::FormatError);
			CHECK(Packet.GetPayloadData() == nullptr);
			CHECK(Packet.GetPayloadSize() == 0);
			const LibISDB::TSPacket &ConstPacket = Packet;
			CHECK(ConstPacket.GetPayloadData() == nullptr);
		}
	}
}


#include "../LibISDB/TS/Descriptors.hpp"
#include "../LibISDB/TS/PESPacket.hpp"

namespace
{

// Exposes the parsed contents, which DownloadContentDescriptor has no getters for
class TestDownloadContentDescriptor
	: public LibISDB::DownloadContentDescriptor
{
public:
	using DownloadContentDescriptor::m_Info;
};

}

TEST_CASE("TSPacket copies keep the payload in their own buffer", "[ts][packet]")
{
	std::uint8_t Raw[188];
	for (size_t i = 0; i < std::size(Raw); i++)
		Raw[i] = static_cast<std::uint8_t>(i);
	Raw[0] = 0x47;
	Raw[1] = 0x01;
	Raw[2] = 0x00;
	Raw[3] = 0x10; // payload only

	LibISDB::TSPacket Src;
	REQUIRE(Src.SetData(Raw, sizeof(Raw)) == sizeof(Raw));
	REQUIRE(Src.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);

	const auto CheckCopy = [&](const LibISDB::TSPacket &Copy) {
		REQUIRE(Copy.GetSize() == sizeof(Raw));
		CHECK(std::memcmp(Copy.GetData(), Raw, sizeof(Raw)) == 0);
		CHECK(Copy.GetPID() == 0x0100);
		CHECK(Copy.GetPayloadSize() == 184);
		CHECK(Copy.GetPayloadData() == Copy.GetData() + 4);
	};

	SECTION("Copy construction") {
		auto Copy = std::make_unique<LibISDB::TSPacket>(Src);
		CheckCopy(*Copy);
	}

	SECTION("Copy assignment") {
		auto Copy = std::make_unique<LibISDB::TSPacket>();
		*Copy = Src;
		CheckCopy(*Copy);
	}
}

TEST_CASE("DataComponentDescriptor reads a 16-bit data_component_id", "[ts][descriptor]")
{
	const std::uint8_t Data[] = {0xFD, 0x03, 0x00, 0x08, 0xAB};
	LibISDB::DataComponentDescriptor Descriptor;
	REQUIRE(Descriptor.Parse(Data, sizeof(Data)));
	CHECK(Descriptor.GetDataComponentID() == 0x0008);
	REQUIRE(Descriptor.GetAdditionalDataComponentInfo()->GetSize() == 1);
	CHECK(Descriptor.GetAdditionalDataComponentInfo()->GetData()[0] == 0xAB);

	// data_component_id needs two bytes
	const std::uint8_t Short[] = {0xFD, 0x01, 0x00};
	CHECK_FALSE(Descriptor.Parse(Short, sizeof(Short)));
}

TEST_CASE("DownloadContentDescriptor flags and module list", "[ts][descriptor]")
{
	const std::uint8_t Data[] = {
		0xC9, 0x1B,
		0x90,                         // reboot = 1, module_info_flag = 1, text_info_flag = 0
		0x00, 0x00, 0x10, 0x00,       // component_size
		0x00, 0x00, 0x00, 0x01,       // download_id
		0x00, 0x00, 0x00, 0x02,       // time_out_value_DII
		0x00, 0x00, 0x04,             // leak_rate (22 bits) + reserved
		0x40,                         // component_tag
		0x00, 0x01,                   // num_of_modules
		0x12, 0x34,                   // module_id
		0x00, 0x00, 0x01, 0x00,       // module_size
		0x00,                         // module_info_length
		0x00,                         // private_data_length
	};

	TestDownloadContentDescriptor Descriptor;
	REQUIRE(Descriptor.Parse(Data, sizeof(Data)));
	CHECK(Descriptor.GetReboot());
	CHECK(Descriptor.m_Info.ModuleInfoFlag);
	CHECK_FALSE(Descriptor.m_Info.TextInfoFlag);
	REQUIRE(Descriptor.m_Info.ModuleList.size() == 1);
	CHECK(Descriptor.m_Info.ModuleList[0].ModuleID == 0x1234);
	CHECK(Descriptor.m_Info.ModuleList[0].ModuleSize == 0x0100);
}

TEST_CASE("SIParameterDescriptor keeps the EIT[p/f] table_cycle", "[ts][descriptor]")
{
	const std::uint8_t Data[] = {
		0xD7, 0x09,
		0x01,             // parameter_version
		0xE0, 0x00,       // update_time
		0x4F, 0x01, 0x25, // EIT[p/f other], table_cycle 25
		0x40, 0x01, 0x10, // NIT, table_cycle 10
	};

	LibISDB::SIParameterDescriptor Descriptor;
	REQUIRE(Descriptor.Parse(Data, sizeof(Data)));
	REQUIRE(Descriptor.GetTableCount() == 2);

	LibISDB::SIParameterDescriptor::TableInfo Info;
	REQUIRE(Descriptor.GetTableInfo(0, &Info));
	CHECK(Info.TableID == LibISDB::SIParameterDescriptor::TABLE_ID_EIT_PF_OTHER);
	CHECK(Info.EIT_PF.TableCycle == 25);
	CHECK_FALSE(Info.HMLEIT.Valid);

	REQUIRE(Descriptor.GetTableInfo(1, &Info));
	CHECK(Info.TableID == LibISDB::SIParameterDescriptor::TABLE_ID_NIT);
	CHECK(Info.NIT.TableCycle == 10);
	CHECK_FALSE(Info.HMLEIT.Valid);
}

TEST_CASE("PESPacket has no PTS when the header is too short", "[ts][pes]")
{
	// PTS_DTS_flags = 2, but PES_header_data_length = 0 and no PTS bytes follow
	const std::uint8_t Header[] = {0x00, 0x00, 0x01, 0xE0, 0x00, 0x00, 0x80, 0x80, 0x00};
	LibISDB::PESPacket Packet;
	Packet.SetData(Header, sizeof(Header));
	REQUIRE(Packet.ParseHeader());
	CHECK(Packet.GetPTSCount() == -1);
}


#include "../LibISDB/Filters/AsyncStreamingFilter.hpp"
#include "../LibISDB/Filters/SourceFilter.hpp"
#include <atomic>
#include <chrono>
#include <thread>

namespace
{

// Pull source whose first FetchSource() pushes data into the filter after a
// delay, so that StopStreaming() is called while it is about to do so
class DelayedPullSource
	: public LibISDB::SourceFilter
{
public:
	DelayedPullSource() : SourceFilter(SourceMode::Pull) {}

	const LibISDB::CharType * GetObjectName() const noexcept override { return LIBISDB_STR("DelayedPullSource"); }

	bool OpenSource(const LibISDB::String &Name) override { return true; }
	bool CloseSource() override { return true; }
	bool IsSourceOpen() const override { return true; }
	SourceMode GetAvailableSourceModes() const noexcept override { return SourceMode::Pull; }

	bool FetchSource(size_t RequestSize) override
	{
		if (Entered.exchange(true)) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			return false;
		}

		std::this_thread::sleep_for(std::chrono::milliseconds(300));

		LibISDB::DataBuffer Buffer(188, 0x47);
		LibISDB::SingleDataStream<LibISDB::DataBuffer> Stream(&Buffer);
		pTarget->ReceiveData(&Stream);
		Delivered = true;
		return true;
	}

	LibISDB::AsyncStreamingFilter *pTarget = nullptr;
	std::atomic<bool> Entered{false};
	std::atomic<bool> Delivered{false};
};

}

TEST_CASE("AsyncStreamingFilter stops while the pull source is delivering data", "[filter][async]")
{
	LibISDB::AsyncStreamingFilter Filter;
	DelayedPullSource Source;
	Source.pTarget = &Filter;

	REQUIRE(Filter.CreateBuffer(188 * 16, 1, 4));
	REQUIRE(Filter.SetSourceFilter(&Source));
	REQUIRE(Filter.StartStreaming());

	for (int i = 0; (i < 500) && !Source.Entered; i++)
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	REQUIRE(Source.Entered);

	// Used to hold the filter lock while waiting for the threads, so the pull
	// thread blocked in ReceiveData() until the 10 second timeout killed it
	const auto Start = std::chrono::steady_clock::now();
	Filter.StopStreaming();
	const auto Elapsed = std::chrono::steady_clock::now() - Start;

	CHECK(Source.Delivered);
	CHECK(Elapsed < std::chrono::seconds(3));
}


#include "../LibISDB/TS/CaptionParser.hpp"

namespace
{

void SendCaptionManagement(
	LibISDB::CaptionParser &Parser, const std::vector<std::uint8_t> &Data, std::uint8_t Version = 0)
{
	// Complete PES and CRC-valid caption group, carried in one TS packet.
	std::vector<std::uint8_t> PES(17 + Data.size() + 2, 0);
	PES[2] = 1;
	PES[3] = 0xBD;
	PES[4] = static_cast<std::uint8_t>((PES.size() - 6) >> 8);
	PES[5] = static_cast<std::uint8_t>(PES.size() - 6);
	PES[6] = 0x80;
	PES[9] = 0x80;
	PES[10] = 0xFF;
	PES[12] = Version; // data_group_id 0 (management data)
	PES[15] = static_cast<std::uint8_t>(Data.size() >> 8);
	PES[16] = static_cast<std::uint8_t>(Data.size());
	std::copy(Data.begin(), Data.end(), PES.begin() + 17);
	const auto CRC = LibISDB::CRC16CCITT::Calc(PES.data() + 12, 5 + Data.size());
	PES[PES.size() - 2] = static_cast<std::uint8_t>(CRC >> 8);
	PES.back() = static_cast<std::uint8_t>(CRC);

	std::uint8_t Raw[188] = {};
	Raw[0] = 0x47;
	Raw[1] = 0x40;
	Raw[2] = 0x20;
	Raw[3] = 0x30;
	Raw[4] = static_cast<std::uint8_t>(183 - PES.size());
	std::copy(PES.begin(), PES.end(), Raw + 188 - PES.size());
	LibISDB::TSPacket Packet;
	REQUIRE(Packet.SetData(Raw, sizeof(Raw)) == sizeof(Raw));
	REQUIRE(Packet.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);
	Parser.StorePacket(&Packet);
}

}

TEST_CASE("Caption management bounds", "[ts][caption]")
{
	LibISDB::CaptionParser Parser;
	const std::vector<std::uint8_t> Valid = {
		0, 2, 0x0C, 7, 'j', 'p', 'n', 0x10,
		0x20, 'e', 'n', 'g', 0x10, 0, 0, 0};
	SendCaptionManagement(Parser, Valid);
	REQUIRE(Parser.GetLanguageCount() == 2);
	LibISDB::CaptionParser::LanguageInfo Info{};
	REQUIRE(Parser.GetLanguageInfo(0, &Info));
	CHECK(Info.DC == 7);
	CHECK(Info.LanguageCode == 0x6A706E);
	REQUIRE(Parser.GetLanguageInfo(1, &Info));
	CHECK(Info.DC == 0);
	CHECK(Info.LanguageCode == 0x656E67);

	SECTION("Truncated variable-length entries do not replace languages") {
		std::vector<std::uint8_t> Broken(20, 0);
		Broken[1] = 3;
		Broken[2] = 0x0C;
		Broken[8] = 0x2C;
		Broken[14] = 0x4C;
		SendCaptionManagement(Parser, Broken);
		CHECK(Parser.GetLanguageCount() == 2);
		REQUIRE(Parser.GetLanguageInfo(0, &Info));
		CHECK(Info.LanguageCode == 0x6A706E);
		CHECK(Info.DC == 7);
	}
	SECTION("Truncated OTM and unit loop are rejected") {
		SendCaptionManagement(Parser, {0x80, 0, 0, 0, 0});
		CHECK(Parser.GetLanguageCount() == 2);
		auto Broken = Valid;
		Broken[3] = 9;
		Broken.back() = 1;
		SendCaptionManagement(Parser, Broken);
		REQUIRE(Parser.GetLanguageInfo(0, &Info));
		CHECK(Info.DC == 7);
	}
	SECTION("Invalid data with a new version does not clear languages") {
		SendCaptionManagement(Parser, {0x80, 0, 0, 0, 0}, 1);
		CHECK(Parser.GetLanguageCount() == 2);

		const std::vector<std::uint8_t> Updated = {
			0, 1, 0x20, 'e', 'n', 'g', 0x10, 0, 0, 0};
		SendCaptionManagement(Parser, Updated, 1);
		REQUIRE(Parser.GetLanguageCount() == 1);
		REQUIRE(Parser.GetLanguageInfo(0, &Info));
		CHECK(Info.LanguageCode == 0x656E67);
	}
}


#include "../LibISDB/TS/PIDMap.hpp"
#include "../LibISDB/TS/StreamSelector.hpp"

namespace
{

LibISDB::TSPacket MakeTestPacket(std::uint16_t PID, const std::vector<std::uint8_t> &Payload = {})
{
	std::uint8_t Raw[188];
	std::fill(std::begin(Raw), std::end(Raw), 0xFF);
	Raw[0] = 0x47;
	Raw[1] = static_cast<std::uint8_t>(0x40 | (PID >> 8)); // payload_unit_start_indicator
	Raw[2] = static_cast<std::uint8_t>(PID & 0xFF);
	Raw[3] = 0x10; // payload only
	std::copy(Payload.begin(), Payload.end(), Raw + 4);
	LibISDB::TSPacket Packet;
	Packet.SetData(Raw, sizeof(Raw));
	Packet.ParsePacket();
	return Packet;
}

class CountingTarget : public LibISDB::PIDMapTarget
{
public:
	int StoreCount = 0;
	bool StorePacket(const LibISDB::TSPacket *pPacket) override { StoreCount++; return true; }
};

// Replaces itself from inside StorePacket(), as a PAT handler does when a PMT PID collides
class SelfReplacingTarget : public LibISDB::PIDMapTarget
{
public:
	LibISDB::PIDMapManager *pManager = nullptr;
	LibISDB::PIDMapTarget *pReplacement = nullptr;
	bool InStore = false;
	bool Unmapped = false;
	bool UnmappedWhileStoring = false;

	bool StorePacket(const LibISDB::TSPacket *pPacket) override
	{
		InStore = true;
		pManager->MapTarget(pPacket->GetPID(), pReplacement);
		InStore = false;
		return true;
	}

	void OnPIDUnmapped(std::uint16_t PID) override
	{
		Unmapped = true;
		if (InStore)
			UnmappedWhileStoring = true;
	}
};

}

TEST_CASE("PIDMapManager defers unmapping a target that is storing", "[ts][pidmap]")
{
	CountingTarget Replacement;
	SelfReplacingTarget Target;
	LibISDB::PIDMapManager Manager;
	Target.pManager = &Manager;
	Target.pReplacement = &Replacement;

	REQUIRE(Manager.MapTarget(0x0100, &Target));
	const LibISDB::TSPacket Packet = MakeTestPacket(0x0100);

	CHECK(Manager.StorePacket(&Packet));
	CHECK(Target.Unmapped);
	CHECK_FALSE(Target.UnmappedWhileStoring);
	CHECK(Manager.GetMapTarget(0x0100) == &Replacement);

	// Later packets go to the replacement
	CHECK(Manager.StorePacket(&Packet));
	CHECK(Replacement.StoreCount == 1);
}

TEST_CASE("PAT listing PID 0x0000 as a PMT does not break the PAT table", "[ts][pidmap]")
{
	// PAT: transport_stream_id 0x0001, program 1 -> PMT PID 0x0000, followed by a
	// second copy of the same section in the same packet
	std::vector<std::uint8_t> Section = {
		0x00, 0xB0, 0x0D, 0x00, 0x01, 0xC1, 0x00, 0x00,
		0x00, 0x01, 0xE0, 0x00};
	const std::uint32_t CRC = LibISDB::CRC32MPEG2::Calc(Section.data(), Section.size());
	for (int Shift = 24; Shift >= 0; Shift -= 8)
		Section.push_back(static_cast<std::uint8_t>(CRC >> Shift));

	std::vector<std::uint8_t> Payload = {0x00}; // pointer_field
	Payload.insert(Payload.end(), Section.begin(), Section.end());
	Payload.insert(Payload.end(), Section.begin(), Section.end());

	LibISDB::StreamSelector Selector;
	for (int i = 0; i < 3; i++) {
		LibISDB::TSPacket Packet = MakeTestPacket(LibISDB::PID_PAT, Payload);
		Selector.InputPacket(&Packet);
	}
	// Reaching here without crashing is the check; the PAT handler replaced the PAT
	// table with a PMT table on PID 0x0000 while it was still running.
	SUCCEED();
}


#include "../LibISDB/Base/MemoryStream.hpp"

TEST_CASE("MemoryStream", "[base][stream]")
{
	LibISDB::MemoryStream Stream;

	CHECK(Stream.IsOpen());
	CHECK(Stream.IsEnd());
	CHECK(Stream.GetSize() == 0);
	CHECK(Stream.GetPos() == 0);

	static const std::uint8_t Data[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};

	CHECK(Stream.Write(Data, 4) == 4);
	CHECK(Stream.Write(Data + 4, 4) == 4);
	CHECK(Stream.GetSize() == 8);
	CHECK(Stream.GetPos() == 8);
	CHECK(Stream.IsEnd());
	CHECK(std::memcmp(Stream.GetData(), Data, 8) == 0);

	// 読み込み
	CHECK(Stream.SetPos(0));
	CHECK_FALSE(Stream.IsEnd());

	std::uint8_t Buffer[8] = {};

	CHECK(Stream.Read(Buffer, 3) == 3);
	CHECK(std::memcmp(Buffer, Data, 3) == 0);
	CHECK(Stream.GetPos() == 3);

	// 終端を超える読み込みは読める分だけ読まれる
	CHECK(Stream.Read(Buffer, 8) == 5);
	CHECK(std::memcmp(Buffer, Data + 3, 5) == 0);
	CHECK(Stream.IsEnd());
	CHECK(Stream.Read(Buffer, 1) == 0);

	// シーク
	CHECK(Stream.SetPos(-2, LibISDB::Stream::SetPosType::End));
	CHECK(Stream.GetPos() == 6);
	CHECK(Stream.SetPos(-4, LibISDB::Stream::SetPosType::Current));
	CHECK(Stream.GetPos() == 2);
	CHECK_FALSE(Stream.SetPos(-1));
	CHECK_FALSE(Stream.SetPos(9));
	CHECK(Stream.GetPos() == 2);

	// 途中への上書き
	CHECK(Stream.Write(Data, 2) == 2);
	CHECK(Stream.GetSize() == 8);
	CHECK(Stream.GetData()[2] == 0x01);
	CHECK(Stream.GetData()[3] == 0x02);

	// 最大サイズ
	CHECK(Stream.SetPos(0, LibISDB::Stream::SetPosType::End));
	Stream.SetMaxSize(10);
	CHECK(Stream.Write(Data, 2) == 2);
	CHECK(Stream.Write(Data, 1) == 0);
	CHECK(Stream.GetSize() == 10);

	Stream.SetMaxSize(0);
	Stream.Clear();
	CHECK(Stream.GetSize() == 0);
	CHECK(Stream.GetPos() == 0);

	// バッファの受け渡し
	CHECK(Stream.SetData(Data, sizeof(Data)));
	CHECK(Stream.GetSize() == sizeof(Data));
	CHECK(Stream.GetPos() == 0);

	LibISDB::MemoryStream::BufferType DetachedBuffer = Stream.DetachBuffer();

	CHECK(DetachedBuffer.size() == sizeof(Data));
	CHECK(Stream.GetSize() == 0);
}


#ifdef LIBISDB_WINDOWS

#include "../LibISDB/Windows/Viewer/DirectShow/SourceFilter/RingBuffer.hpp"
#include "../LibISDB/Windows/Viewer/DirectShow/SourceFilter/TSSourceStream.hpp"

TEST_CASE("ChunkedRingBuffer keeps the newest data when shrinking a wrapped buffer", "[windows][ringbuffer]")
{
	LibISDB::DirectShow::ChunkedRingBuffer<std::uint8_t, 1, 4> Buffer;
	REQUIRE(Buffer.Resize(3)); // 12 units in 3 chunks

	std::uint8_t Value = 0;
	for (int i = 0; i < 12; i++, Value++)
		Buffer.Write(&Value);
	std::uint8_t Discard[6];
	REQUIRE(Buffer.Read(Discard, 6) == 6); // 0-5 consumed
	for (int i = 0; i < 6; i++, Value++)
		Buffer.Write(&Value); // 12-17 wrap into the first chunk
	REQUIRE(Buffer.GetUsed() == 12);

	// Shrinking used to drop the first chunk, losing the wrapped newest data
	// while still counting it as used
	REQUIRE(Buffer.Resize(2)); // 8 units
	REQUIRE(Buffer.GetUsed() == 8);
	CHECK(Buffer.GetAllocatedChunkCount() <= 2);

	std::uint8_t Data[8] = {};
	REQUIRE(Buffer.Read(Data, 8) == 8);
	for (int i = 0; i < 8; i++)
		CHECK(Data[i] == 10 + i);
	CHECK(Buffer.IsEmpty());

	// Still usable after the resize
	Value = 100;
	Buffer.Write(&Value);
	std::uint8_t Out = 0;
	REQUIRE(Buffer.Read(&Out, 1) == 1);
	CHECK(Out == 100);
}

TEST_CASE("TSSourceStream remaps the audio PID without changing the input packet", "[windows][sourcestream]")
{
	constexpr std::uint16_t VideoPID = 0x0100, OldAudioPID = 0x0110, NewAudioPID = 0x0111;

	std::uint8_t Raw[188];
	std::fill(std::begin(Raw), std::end(Raw), 0xFF_u8);
	Raw[0] = 0x47;
	Raw[1] = static_cast<std::uint8_t>(NewAudioPID >> 8);
	Raw[2] = static_cast<std::uint8_t>(NewAudioPID);
	Raw[3] = 0x10;
	LibISDB::TSPacket Packet;
	REQUIRE(Packet.SetData(Raw, sizeof(Raw)) == sizeof(Raw));
	REQUIRE(Packet.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);

	const auto Check = [&](LibISDB::DirectShow::TSSourceStream &Stream) {
		REQUIRE(Stream.InputData(&Packet));

		// The packet is shared with other filters (e.g. a recorder behind a
		// TeeFilter), so it must keep its own PID
		CHECK(Packet.GetPID() == NewAudioPID);
		CHECK(std::equal(std::begin(Raw), std::end(Raw), Packet.GetData()));

		std::uint8_t Out[188] = {};
		REQUIRE(Stream.GetData(Out, 1) == 1);
		CHECK(((Out[1] & 0x1F) << 8 | Out[2]) == OldAudioPID);
		CHECK((Out[1] & 0xE0) == (Raw[1] & 0xE0));
		CHECK(std::equal(Raw + 3, Raw + 188, Out + 3));
	};

	SECTION("Main pin") {
		LibISDB::DirectShow::TSSourceStream Stream;
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(VideoPID);
		Stream.MapAudioPID(NewAudioPID, OldAudioPID);
		Check(Stream);
	}
	SECTION("Audio-only pin") {
		LibISDB::DirectShow::TSSourceStream Stream;
		Stream.SetExcludeVideo(true);
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(VideoPID);
		Stream.MapAudioPID(NewAudioPID, OldAudioPID);
		Check(Stream);
	}
}

#include "../LibISDB/Windows/Viewer/DirectShow/SourceFilter/TSSourceFilter.hpp"
#include "../LibISDB/Windows/Viewer/DirectShow/SourceFilter/TSSourcePin.hpp"
#include "../LibISDB/Windows/Utilities/COMUtilities.hpp"
#include <mutex>

namespace
{

constexpr std::uint16_t SourceVideoPID = 0x0100;
constexpr std::uint16_t SourceAudioPID = 0x0110;
constexpr std::uint16_t SourcePMTPID   = 0x01F0;
constexpr std::uint16_t SourcePCRPID   = 0x01FF;

// 末尾 4 バイトに通し番号を入れた TS パケット。PTS >= 0 なら PES ヘッダを付ける
LibISDB::TSPacket MakeSourcePacket(std::uint16_t PID, std::uint32_t Serial, long long PTS = -1)
{
	std::uint8_t Raw[188];
	std::fill(std::begin(Raw), std::end(Raw), 0xFF_u8);
	Raw[0] = 0x47;
	Raw[1] = static_cast<std::uint8_t>((PTS >= 0 ? 0x40 : 0x00) | ((PID >> 8) & 0x1F));
	Raw[2] = static_cast<std::uint8_t>(PID & 0xFF);
	Raw[3] = 0x10;
	if (PTS >= 0) {
		const std::uint8_t PES[] = {
			0x00, 0x00, 0x01, 0xC0, 0x00, 0x00, 0x80, 0x80, 0x05,
			static_cast<std::uint8_t>(0x21 | ((PTS >> 29) & 0x0E)),
			static_cast<std::uint8_t>((PTS >> 22) & 0xFF),
			static_cast<std::uint8_t>(0x01 | ((PTS >> 14) & 0xFE)),
			static_cast<std::uint8_t>((PTS >> 7) & 0xFF),
			static_cast<std::uint8_t>(0x01 | ((PTS << 1) & 0xFE)),
		};
		std::copy(std::begin(PES), std::end(PES), Raw + 4);
	}
	Raw[184] = static_cast<std::uint8_t>(Serial >> 24);
	Raw[185] = static_cast<std::uint8_t>(Serial >> 16);
	Raw[186] = static_cast<std::uint8_t>(Serial >> 8);
	Raw[187] = static_cast<std::uint8_t>(Serial);

	LibISDB::TSPacket Packet;
	Packet.SetData(Raw, sizeof(Raw));
	Packet.ParsePacket();
	return Packet;
}

std::uint32_t GetSerial(const std::uint8_t *pPacket)
{
	return (static_cast<std::uint32_t>(pPacket[184]) << 24) | (static_cast<std::uint32_t>(pPacket[185]) << 16)
		| (static_cast<std::uint32_t>(pPacket[186]) << 8) | pPacket[187];
}

void InputSourcePacket(LibISDB::DirectShow::TSSourceStream &Stream, std::uint16_t PID, std::uint32_t Serial, long long PTS = -1)
{
	LibISDB::TSPacket Packet = MakeSourcePacket(PID, Serial, PTS);
	REQUIRE(Stream.InputData(&Packet));
}

// キューに積まれたパケットの通し番号を順に取り出す
std::vector<std::uint32_t> ReadSerials(LibISDB::DirectShow::TSSourceStream &Stream)
{
	std::vector<std::uint32_t> Serials;
	std::vector<std::uint8_t> Buffer(188 * 64);
	for (;;) {
		const size_t Count = Stream.GetData(Buffer.data(), 64);
		if (Count == 0)
			break;
		for (size_t i = 0; i < Count; i++)
			Serials.push_back(GetSerial(&Buffer[i * 188]));
	}
	return Serials;
}

}	// namespace

TEST_CASE("TSSourceStream main pin leaves the audio PID to the audio pin", "[windows][sourcestream]")
{
	constexpr std::uint16_t OldAudioPID = 0x0111;

	LibISDB::DirectShow::TSSourceStream Stream;

	const auto Input = [&] {
		InputSourcePacket(Stream, SourceVideoPID, 1);
		InputSourcePacket(Stream, SourceAudioPID, 2);
		InputSourcePacket(Stream, LibISDB::PID_PAT, 3);
		InputSourcePacket(Stream, LibISDB::PID_HEIT, 4);
		InputSourcePacket(Stream, SourcePMTPID, 5);
		// 付け替え元の旧音声 PID は新トラックと重複するので積まない
		InputSourcePacket(Stream, OldAudioPID, 6);
		InputSourcePacket(Stream, SourceVideoPID, 7);
	};

	SECTION("Audio excluded (as TSSourceFilter sets up the main pin)") {
		Stream.SetExcludeAudio(true);
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.MapAudioPID(SourceAudioPID, OldAudioPID);
		Input();
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{1, 3, 4, 5, 7});
	}
	SECTION("Audio not excluded") {
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.MapAudioPID(SourceAudioPID, OldAudioPID);
		Input();
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{1, 2, 3, 4, 5, 7});
	}
}

TEST_CASE("TSSourceStream audio-only pin passes only PAT, PMT, PCR and audio", "[windows][sourcestream]")
{
	LibISDB::DirectShow::TSSourceStream Stream;
	Stream.SetExcludeVideo(true);
	REQUIRE(Stream.Initialize());
	Stream.SetVideoPID(SourceVideoPID);
	Stream.SetAudioPID(SourceAudioPID);
	Stream.SetPMTPID(SourcePMTPID);
	Stream.SetPCRPID(SourcePCRPID);

	InputSourcePacket(Stream, SourceVideoPID, 1);
	InputSourcePacket(Stream, LibISDB::PID_PAT, 2);
	InputSourcePacket(Stream, SourcePMTPID, 3);
	InputSourcePacket(Stream, SourcePCRPID, 4);
	InputSourcePacket(Stream, SourceAudioPID, 5);
	InputSourcePacket(Stream, LibISDB::PID_HEIT, 6);
	InputSourcePacket(Stream, 0x0130, 7);	// 字幕など
	InputSourcePacket(Stream, LibISDB::PID_NIT, 8);
	InputSourcePacket(Stream, SourceAudioPID, 9);

	CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{2, 3, 4, 5, 9});

	SECTION("SetAudioPID cancels a previous PID mapping") {
		constexpr std::uint16_t NewAudioPID = 0x0111;
		Stream.MapAudioPID(NewAudioPID, SourceAudioPID);
		Stream.SetAudioPID(NewAudioPID);
		InputSourcePacket(Stream, NewAudioPID, 10);
		InputSourcePacket(Stream, SourceAudioPID, 11);

		std::uint8_t Out[188];
		REQUIRE(Stream.GetData(Out, 1) == 1);
		CHECK(GetSerial(Out) == 10);
		CHECK(((Out[1] & 0x1F) << 8 | Out[2]) == NewAudioPID);
		CHECK(Stream.GetData(Out, 1) == 0);
	}
}

TEST_CASE("TSSourceStream PTS duration for the initial buffering", "[windows][sourcestream]")
{
	LibISDB::DirectShow::TSSourceStream Stream;

	// 3 つ目の PTS から加算が始まる
	const auto InputPTSRun = [&](std::uint16_t PID, std::uint32_t FirstSerial) {
		for (std::uint32_t i = 0; i < 4; i++)
			InputSourcePacket(Stream, PID, FirstSerial + i, 900000 + i * 3000);
	};

	SECTION("Audio-only pin counts the audio PTS") {
		Stream.SetExcludeVideo(true);
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.SetAudioPID(SourceAudioPID);

		InputPTSRun(SourceVideoPID, 1);
		CHECK(Stream.GetPTSDuration() == 0);
		InputPTSRun(SourceAudioPID, 11);
		const long long Duration = Stream.GetPTSDuration();
		CHECK(Duration > 0);

		// PTS が戻っても減らない
		InputSourcePacket(Stream, SourceAudioPID, 20, 0);
		CHECK(Stream.GetPTSDuration() == Duration);

		Stream.Reset();
		CHECK(Stream.GetPTSDuration() == 0);
	}
	SECTION("Video-only main pin counts the video PTS") {
		Stream.SetExcludeAudio(true);
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.SetAudioPID(SourceAudioPID);

		InputPTSRun(SourceAudioPID, 1);
		CHECK(Stream.GetPTSDuration() == 0);
		InputPTSRun(SourceVideoPID, 11);
		CHECK(Stream.GetPTSDuration() > 0);
	}
	SECTION("Combined pin counts only the audio PTS") {
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.SetAudioPID(SourceAudioPID);

		InputPTSRun(SourceVideoPID, 1);
		CHECK(Stream.GetPTSDuration() == 0);
		InputPTSRun(SourceAudioPID, 11);
		CHECK(Stream.GetPTSDuration() > 0);
	}
}

TEST_CASE("TSSourceStream queue size and overflow", "[windows][sourcestream]")
{
	constexpr std::uint16_t OtherPID = 0x0200;

	LibISDB::DirectShow::TSSourceStream Stream;
	REQUIRE(Stream.Initialize());
	CHECK_FALSE(Stream.SetQueueSize(0));
	CHECK_FALSE(Stream.SetPoolSize(0));
	REQUIRE(Stream.SetQueueSize(1024));
	CHECK(Stream.GetQueueSize() == 1024);

	std::uint8_t Out[188];
	CHECK(Stream.GetData(nullptr, 1) == 0);
	CHECK(Stream.GetData(Out, 0) == 0);
	CHECK(Stream.GetData(Out, 1) == 0);
	CHECK_FALSE(Stream.IsDataAvailable());
	CHECK(Stream.GetFillPercentage() == 0);

	for (std::uint32_t i = 0; i < 512; i++)
		InputSourcePacket(Stream, OtherPID, i);
	CHECK(Stream.IsDataAvailable());
	CHECK(Stream.GetFillPercentage() == 50);
	CHECK_FALSE(Stream.IsBufferFull());

	for (std::uint32_t i = 512; i < 1024; i++)
		InputSourcePacket(Stream, OtherPID, i);
	CHECK(Stream.GetFillPercentage() == 100);
	CHECK(Stream.IsBufferFull());
	CHECK(Stream.IsBufferActuallyFull());

	// あふれたら古い方の半分を捨てて新しいパケットを積む
	InputSourcePacket(Stream, OtherPID, 1024);
	const std::vector<std::uint32_t> Serials = ReadSerials(Stream);
	REQUIRE(Serials.size() == 513);
	for (std::uint32_t i = 0; i < Serials.size(); i++)
		CHECK(Serials[i] == 512 + i);
	CHECK_FALSE(Stream.IsDataAvailable());

	InputSourcePacket(Stream, OtherPID, 2000);
	Stream.Reset();
	CHECK_FALSE(Stream.IsDataAvailable());
	CHECK(Stream.GetFillPercentage() == 0);
}

TEST_CASE("TSSourceStream sync holds audio until the video catches up", "[windows][sourcestream][sync]")
{
	LibISDB::DirectShow::TSSourceStream Stream;

	SECTION("Sync enabled") {
		REQUIRE(Stream.EnableSync(true));
		CHECK(Stream.IsSyncEnabled());
		CHECK_FALSE(Stream.IsSyncFor1Seg());
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.SetAudioPID(SourceAudioPID);

		InputSourcePacket(Stream, SourceAudioPID, 1, 90000);	// 映像 PTS が無いうちはそのまま出す
		InputSourcePacket(Stream, SourceVideoPID, 2, 900000);
		InputSourcePacket(Stream, SourceAudioPID, 3, 900000);	// 映像が 0.2 秒先へ進むまで待つ
		InputSourcePacket(Stream, SourceAudioPID, 4);	// PES の続き
		InputSourcePacket(Stream, LibISDB::PID_PAT, 5);	// 映像・音声以外は待たない
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{1, 2, 5});

		InputSourcePacket(Stream, SourceVideoPID, 6, 900000 + 18000);
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{6, 3, 4});

		// 映像 PTS が 5 秒以上飛んだら、待たせていた音声を吐き出して同期をやり直す
		InputSourcePacket(Stream, SourceAudioPID, 7, 936000);
		InputSourcePacket(Stream, SourceVideoPID, 8, 918000 + 900000);
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{7, 8});
		InputSourcePacket(Stream, SourceAudioPID, 9, 1818000);
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{9});
	}
	SECTION("Sync disabled keeps the input order") {
		REQUIRE(Stream.Initialize());
		Stream.SetVideoPID(SourceVideoPID);
		Stream.SetAudioPID(SourceAudioPID);

		InputSourcePacket(Stream, SourceAudioPID, 1, 90000);
		InputSourcePacket(Stream, SourceVideoPID, 2, 900000);
		InputSourcePacket(Stream, SourceAudioPID, 3, 900000);
		InputSourcePacket(Stream, SourceVideoPID, 4, 918000);
		CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{1, 2, 3, 4});
	}
}

TEST_CASE("TSSourceStream 1seg sync holds video until the audio catches up", "[windows][sourcestream][sync]")
{
	LibISDB::DirectShow::TSSourceStream Stream;
	REQUIRE(Stream.EnableSync(true, true));
	CHECK(Stream.IsSyncFor1Seg());
	REQUIRE(Stream.Initialize());
	Stream.SetVideoPID(SourceVideoPID);
	Stream.SetAudioPID(SourceAudioPID);

	InputSourcePacket(Stream, SourceAudioPID, 1, 900000);
	InputSourcePacket(Stream, SourceVideoPID, 2, 1100000);	// 音声より 1 秒以上先なので待つ
	InputSourcePacket(Stream, LibISDB::PID_PAT, 3);
	CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{1, 3});

	InputSourcePacket(Stream, SourceAudioPID, 4, 1020000);
	CHECK(ReadSerials(Stream) == std::vector<std::uint32_t>{4, 2});
}

namespace
{

struct SourceFilterHolder
{
	LibISDB::COMPointer<IBaseFilter> Filter;
	LibISDB::DirectShow::TSSourceFilter *pSource = nullptr;

	SourceFilterHolder()
	{
		HRESULT hr = E_FAIL;
		IBaseFilter *pFilter = LibISDB::DirectShow::TSSourceFilter::CreateInstance(nullptr, &hr);
		REQUIRE(SUCCEEDED(hr));
		REQUIRE(pFilter != nullptr);
		Filter.Attach(pFilter);
		pSource = static_cast<LibISDB::DirectShow::TSSourceFilter *>(pFilter);
	}

	bool Input(std::uint16_t PID, std::uint32_t Serial)
	{
		LibISDB::TSPacket Packet = MakeSourcePacket(PID, Serial);
		return pSource->InputMedia(&Packet);
	}
};

}	// namespace

TEST_CASE("TSSourceFilter pins and filter states", "[windows][sourcefilter]")
{
	const HRESULT hrCOM = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	REQUIRE(SUCCEEDED(hrCOM));

	{
		SourceFilterHolder Holder;
		LibISDB::DirectShow::TSSourceFilter *pSource = Holder.pSource;

		REQUIRE(pSource->GetPinCount() == 2);
		CHECK(pSource->GetPin(2) == nullptr);
		CHECK(pSource->GetPin(-1) == nullptr);
		REQUIRE(static_cast<CBasePin *>(pSource->GetAudioPin()) == pSource->GetPin(1));

		const wchar_t *PinNames[] = {L"TS", L"Audio"};
		for (int i = 0; i < 2; i++) {
			CBasePin *pPin = pSource->GetPin(i);
			REQUIRE(pPin != nullptr);
			PIN_INFO Info;
			REQUIRE(SUCCEEDED(pPin->QueryPinInfo(&Info)));
			CHECK(Info.dir == PINDIR_OUTPUT);
			CHECK(std::wcscmp(Info.achName, PinNames[i]) == 0);
			if (Info.pFilter != nullptr)
				Info.pFilter->Release();

			CMediaType mt;
			REQUIRE(pPin->GetMediaType(0, &mt) == S_OK);
			CHECK(*mt.Type() == MEDIATYPE_Stream);
			CHECK(*mt.Subtype() == MEDIASUBTYPE_MPEG2_TRANSPORT);
			CHECK(mt.GetSampleSize() == 188);
			CHECK(pPin->GetMediaType(1, &mt) == VFW_S_NO_MORE_ITEMS);
			CHECK(pPin->GetMediaType(-1, &mt) == E_INVALIDARG);

			CMediaType Accept;
			pPin->GetMediaType(0, &Accept);
			CHECK(pPin->QueryAccept(&Accept) == S_OK);
			CMediaType Reject;
			Reject.InitMediaType();
			Reject.SetType(&MEDIATYPE_Video);
			CHECK(pPin->QueryAccept(&Reject) == S_FALSE);
		}

		CHECK_FALSE(pSource->SetInitialPoolPercentage(-1));
		CHECK_FALSE(pSource->SetInitialPoolPercentage(101));
		CHECK(pSource->SetInitialPoolPercentage(100));
		CHECK(pSource->SetInitialPoolPercentage(0));
		CHECK(pSource->SetBufferSize(0));

		// PTS 同期は映像ピンのみ
		CHECK_FALSE(pSource->IsSyncEnabled());
		CHECK(pSource->EnableSync(true));
		CHECK(pSource->IsSyncEnabled());
		CHECK(pSource->EnableSync(false));

		pSource->SetVideoPID(SourceVideoPID);
		pSource->SetAudioPID(SourceAudioPID);

		FILTER_STATE State;
		CHECK(pSource->GetState(0, &State) == S_OK);
		CHECK(State == State_Stopped);
		CHECK_FALSE(Holder.Input(SourceVideoPID, 1));

		// 一時停止中は、出力する設定でなければ受け付けない
		REQUIRE(SUCCEEDED(pSource->Pause()));
		CHECK(pSource->GetState(0, &State) == VFW_S_CANT_CUE);
		CHECK(State == State_Paused);
		CHECK_FALSE(Holder.Input(SourceVideoPID, 2));

		pSource->SetOutputWhenPaused(true);
		CHECK(pSource->GetState(0, &State) == S_OK);
		CHECK(pSource->GetBufferFillPercentage() == 0);

		// 音声は音声専用ピンへ行き、メインピンのキューには積まれない
		// (未接続のピンのキューは 1024 パケット)
		for (std::uint32_t i = 0; i < 512; i++)
			CHECK(Holder.Input(SourceAudioPID, i));
		CHECK(pSource->GetBufferFillPercentage() == 0);
		for (std::uint32_t i = 0; i < 512; i++)
			CHECK(Holder.Input(SourceVideoPID, i));
		CHECK(pSource->GetBufferFillPercentage() == 50);

		pSource->Reset();
		CHECK(pSource->GetBufferFillPercentage() == 0);

		REQUIRE(SUCCEEDED(pSource->Run(0)));
		CHECK(pSource->GetState(0, &State) == S_OK);
		CHECK(State == State_Running);
		CHECK(Holder.Input(SourceVideoPID, 1000));

		REQUIRE(SUCCEEDED(pSource->Stop()));
		CHECK_FALSE(Holder.Input(SourceVideoPID, 1001));
	}

	::CoUninitialize();
}

TEST_CASE("TSSourceFilter input wait times out while the queue stays full", "[windows][sourcefilter]")
{
	const HRESULT hrCOM = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	REQUIRE(SUCCEEDED(hrCOM));

	{
		SourceFilterHolder Holder;
		LibISDB::DirectShow::TSSourceFilter *pSource = Holder.pSource;

		REQUIRE(pSource->SetBufferSize(1024));
		REQUIRE(pSource->SetInputWait(100));
		pSource->SetVideoPID(SourceVideoPID);
		pSource->SetAudioPID(SourceAudioPID);
		pSource->SetOutputWhenPaused(true);
		REQUIRE(SUCCEEDED(pSource->Pause()));

		// ピンが未接続で誰も読み出さないので、キューは空かない
		for (std::uint32_t i = 0; i < 1024; i++)
			REQUIRE(Holder.Input(SourceVideoPID, i));
		CHECK(pSource->GetBufferFillPercentage() == 100);

		const DWORD Begin = ::GetTickCount();
		CHECK_FALSE(Holder.Input(SourceVideoPID, 1024));
		CHECK(::GetTickCount() - Begin >= 90);

		// 一度タイムアウトしたら、空くまでは待たずに失敗する
		const DWORD Begin2 = ::GetTickCount();
		CHECK_FALSE(Holder.Input(SourceVideoPID, 1025));
		CHECK(::GetTickCount() - Begin2 < 50);

		pSource->Reset();
		CHECK(Holder.Input(SourceVideoPID, 1026));

		REQUIRE(SUCCEEDED(pSource->Stop()));
	}

	::CoUninitialize();
}

namespace
{

// {6B3D7E1A-2F4C-4E8B-9A51-3C0D2E7F9B14}
constexpr GUID CLSID_TestTSSink = {0x6b3d7e1a, 0x2f4c, 0x4e8b, {0x9a, 0x51, 0x3c, 0x0d, 0x2e, 0x7f, 0x9b, 0x14}};

// 受け取った TS パケットの通し番号と、サンプルごとの Discontinuity を記録するレンダラ
class TestTSSink : public CBaseRenderer
{
public:
	struct SampleInfo {
		size_t FirstPacket;
		bool Discontinuity;
	};

	TestTSSink(HRESULT *phr)
		: CBaseRenderer(CLSID_TestTSSink, TEXT("Test TS Sink"), nullptr, phr)
	{
	}

	HRESULT CheckMediaType(const CMediaType *pmt) override
	{
		return (*pmt->Type() == MEDIATYPE_Stream && *pmt->Subtype() == MEDIASUBTYPE_MPEG2_TRANSPORT) ? S_OK : E_FAIL;
	}

	HRESULT DoRenderSample(IMediaSample *pSample) override
	{
		BYTE *pData = nullptr;
		if (FAILED(pSample->GetPointer(&pData)))
			return E_FAIL;
		const long Length = pSample->GetActualDataLength();

		std::lock_guard<std::mutex> Lock(m_Mutex);
		if (Length % 188 != 0)
			m_BadLength = true;
		m_Samples.push_back({m_Serials.size(), pSample->IsDiscontinuity() == S_OK});
		for (long Pos = 0; Pos + 188 <= Length; Pos += 188)
			m_Serials.push_back(GetSerial(pData + Pos));
		return S_OK;
	}

	size_t GetPacketCount()
	{
		std::lock_guard<std::mutex> Lock(m_Mutex);
		return m_Serials.size();
	}

	bool WaitPackets(size_t Count, DWORD Timeout = 5000)
	{
		const DWORD Begin = ::GetTickCount();
		while (GetPacketCount() < Count) {
			if (::GetTickCount() - Begin >= Timeout)
				return false;
			::Sleep(5);
		}
		return true;
	}

	std::vector<std::uint32_t> GetSerials()
	{
		std::lock_guard<std::mutex> Lock(m_Mutex);
		return m_Serials;
	}

	std::vector<SampleInfo> GetSamples()
	{
		std::lock_guard<std::mutex> Lock(m_Mutex);
		return m_Samples;
	}

	bool HasBadLength()
	{
		std::lock_guard<std::mutex> Lock(m_Mutex);
		return m_BadLength;
	}

private:
	std::mutex m_Mutex;
	std::vector<std::uint32_t> m_Serials;
	std::vector<SampleInfo> m_Samples;
	bool m_BadLength = false;
};

std::vector<std::uint32_t> SerialRange(std::uint32_t First, std::uint32_t Last)
{
	std::vector<std::uint32_t> Serials;
	for (std::uint32_t i = First; i <= Last; i++)
		Serials.push_back(i);
	return Serials;
}

}	// namespace

TEST_CASE("TSSourceFilter delivers queued packets to the connected pin", "[windows][sourcefilter][graph]")
{
	const HRESULT hrCOM = ::CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	REQUIRE(SUCCEEDED(hrCOM));

	{
		SourceFilterHolder Holder;
		LibISDB::DirectShow::TSSourceFilter *pSource = Holder.pSource;
		pSource->SetVideoPID(SourceVideoPID);
		pSource->SetAudioPID(SourceAudioPID);

		HRESULT hr = S_OK;
		TestTSSink *pSink = new TestTSSink(&hr);
		pSink->AddRef();
		LibISDB::COMPointer<IBaseFilter> Sink;
		Sink.Attach(pSink);
		REQUIRE(SUCCEEDED(hr));

		LibISDB::COMPointer<IGraphBuilder> Graph;
		REQUIRE(SUCCEEDED(::CoCreateInstance(
			CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(Graph.GetPP()))));
		REQUIRE(SUCCEEDED(Graph->AddFilter(Holder.Filter.Get(), L"TS Source")));
		REQUIRE(SUCCEEDED(Graph->AddFilter(Sink.Get(), L"Test TS Sink")));
		// 音声専用ピンは未接続のまま (未接続のピンはストリーミングスレッドを起こさない)
		REQUIRE(SUCCEEDED(Graph->ConnectDirect(pSource->GetPin(0), pSink->GetPin(0), nullptr)));

		LibISDB::COMPointer<IMediaControl> Control;
		REQUIRE(SUCCEEDED(Graph->QueryInterface(IID_PPV_ARGS(Control.GetPP()))));

		SECTION("The first sample after starting is a discontinuity") {
			REQUIRE(SUCCEEDED(Control->Run()));

			for (std::uint32_t i = 1; i <= 10; i++) {
				CHECK(Holder.Input(SourceVideoPID, i));
				CHECK(Holder.Input(SourceAudioPID, 100 + i));	// 音声専用ピンへ
			}
			CHECK(Holder.Input(LibISDB::PID_PAT, 11));
			REQUIRE(pSink->WaitPackets(11));
			::Sleep(50);

			CHECK(pSink->GetSerials() == SerialRange(1, 11));
			const std::vector<TestTSSink::SampleInfo> Samples = pSink->GetSamples();
			REQUIRE_FALSE(Samples.empty());
			CHECK(Samples[0].Discontinuity);
			for (size_t i = 1; i < Samples.size(); i++)
				CHECK_FALSE(Samples[i].Discontinuity);
		}

		SECTION("Flush marks the next sample as a discontinuity") {
			REQUIRE(SUCCEEDED(Control->Run()));

			for (std::uint32_t i = 1; i <= 5; i++)
				CHECK(Holder.Input(SourceVideoPID, i));
			REQUIRE(pSink->WaitPackets(5));
			::Sleep(50);

			pSource->Flush();
			for (std::uint32_t i = 6; i <= 10; i++)
				CHECK(Holder.Input(SourceVideoPID, i));
			REQUIRE(pSink->WaitPackets(10));
			::Sleep(50);

			CHECK(pSink->GetSerials() == SerialRange(1, 10));
			bool Found = false;
			for (const TestTSSink::SampleInfo &Sample : pSink->GetSamples()) {
				INFO("sample starting at packet " << Sample.FirstPacket);
				CHECK(Sample.Discontinuity == (Sample.FirstPacket == 0 || Sample.FirstPacket == 5));
				if (Sample.FirstPacket == 5)
					Found = true;
			}
			CHECK(Found);
		}

		SECTION("Flush returns while the renderer holds a sample") {
			// A paused renderer keeps the first sample in Receive(), so the streaming
			// thread is blocked in Deliver() when Flush() is called
			pSource->SetOutputWhenPaused(true);
			REQUIRE(SUCCEEDED(Control->Pause()));
			for (std::uint32_t i = 1; i <= 5; i++)
				CHECK(Holder.Input(SourceVideoPID, i));
			::Sleep(200);
			CHECK(pSink->GetPacketCount() == 0);

			std::thread FlushThread([pSource]() { pSource->Flush(); });
			const DWORD Begin = ::GetTickCount();
			FlushThread.join();
			CHECK(::GetTickCount() - Begin < 2000);

			// Packets queued before the flush are dropped; later ones are delivered
			REQUIRE(SUCCEEDED(Control->Run()));
			for (std::uint32_t i = 6; i <= 10; i++)
				CHECK(Holder.Input(SourceVideoPID, i));
			REQUIRE(pSink->WaitPackets(5));
			::Sleep(50);
			CHECK(pSink->GetSerials() == SerialRange(6, 10));
		}

		SECTION("Initial buffering holds delivery until the queue fills up") {
			// キューは 0x1000 パケットなので 50% は 2048 パケット
			REQUIRE(pSource->SetInitialPoolPercentage(50));
			REQUIRE(SUCCEEDED(Control->Run()));

			std::uint32_t Serial = 1;
			for (; Serial <= 2000; Serial++)
				REQUIRE(Holder.Input(SourceVideoPID, Serial));
			::Sleep(300);
			CHECK(pSink->GetPacketCount() == 0);

			for (; Serial <= 2100; Serial++)
				REQUIRE(Holder.Input(SourceVideoPID, Serial));
			REQUIRE(pSink->WaitPackets(2100));
			CHECK(pSink->GetSerials() == SerialRange(1, 2100));
		}

		CHECK_FALSE(pSink->HasBadLength());
		CHECK(SUCCEEDED(Control->Stop()));
		Control.Release();
		Graph.Release();
	}

	::CoUninitialize();
}

#endif


#include "../LibISDB/EPG/EPGDataSerializer.hpp"

namespace
{

LibISDB::EventInfo MakeTestEvent(std::uint16_t EventID, std::uint64_t UpdatedTime)
{
	LibISDB::EventInfo Event;

	Event.NetworkID = 0x0004;
	Event.TransportStreamID = 0x4010;
	Event.ServiceID = 0x00E4;
	Event.EventID = EventID;
	Event.StartTime.Year = 2026;
	Event.StartTime.Month = 8;
	Event.StartTime.Day = 29;
	Event.StartTime.Hour = 21;
	Event.StartTime.Minute = 30;
	Event.StartTime.Second = 0;
	Event.StartTime.Millisecond = 0;
	Event.StartTime.SetDayOfWeek();
	Event.Duration = 3600;
	Event.RunningStatus = 4;
	Event.FreeCAMode = true;
	Event.EventName = LIBISDB_STR("テスト番組『表題』");
	Event.EventText = LIBISDB_STR("概要のテキスト\r\n2行目");
	Event.Type = LibISDB::EventInfo::TypeFlag::Basic | LibISDB::EventInfo::TypeFlag::Extended;
	Event.UpdatedTime = UpdatedTime;

	Event.ExtendedText.resize(2);
	Event.ExtendedText[0].Description = LIBISDB_STR("出演者");
	Event.ExtendedText[0].Text = LIBISDB_STR("山田太郎、鈴木花子");
	Event.ExtendedText[1].Description = LIBISDB_STR("番組内容");
	Event.ExtendedText[1].Text = LIBISDB_STR("サロゲートペアを含む \U00020BB7 のテキスト");

	Event.VideoList.resize(1);
	Event.VideoList[0].StreamContent = 0x01;
	Event.VideoList[0].ComponentType = 0xB1;
	Event.VideoList[0].ComponentTag = 0x00;
	Event.VideoList[0].LanguageCode = 0x6A706E;
	Event.VideoList[0].Text = LIBISDB_STR("映像");

	Event.AudioList.resize(2);
	Event.AudioList[0].StreamContent = 0x02;
	Event.AudioList[0].ComponentType = 0x03;
	Event.AudioList[0].ComponentTag = 0x10;
	Event.AudioList[0].SimulcastGroupTag = 0xFF;
	Event.AudioList[0].ESMultiLingualFlag = false;
	Event.AudioList[0].MainComponentFlag = true;
	Event.AudioList[0].QualityIndicator = 1;
	Event.AudioList[0].SamplingRate = 7;
	Event.AudioList[0].LanguageCode = 0x6A706E;
	Event.AudioList[0].LanguageCode2 = 0;
	Event.AudioList[0].Text = LIBISDB_STR("主音声");
	Event.AudioList[1] = Event.AudioList[0];
	Event.AudioList[1].ComponentTag = 0x11;
	Event.AudioList[1].ESMultiLingualFlag = true;
	Event.AudioList[1].MainComponentFlag = false;
	Event.AudioList[1].LanguageCode2 = 0x656E67;
	Event.AudioList[1].Text = LIBISDB_STR("副音声");

	Event.ContentNibble.NibbleCount = 2;
	Event.ContentNibble.NibbleList[0].ContentNibbleLevel1 = 0x7;
	Event.ContentNibble.NibbleList[0].ContentNibbleLevel2 = 0x3;
	Event.ContentNibble.NibbleList[0].UserNibble1 = 0xF;
	Event.ContentNibble.NibbleList[0].UserNibble2 = 0xF;
	Event.ContentNibble.NibbleList[1].ContentNibbleLevel1 = 0x1;
	Event.ContentNibble.NibbleList[1].ContentNibbleLevel2 = 0x2;
	Event.ContentNibble.NibbleList[1].UserNibble1 = 0x0;
	Event.ContentNibble.NibbleList[1].UserNibble2 = 0x1;

	Event.EventGroupList.resize(1);
	Event.EventGroupList[0].GroupType = LibISDB::EventGroupDescriptor::GROUP_TYPE_COMMON;
	Event.EventGroupList[0].EventList.resize(2);
	Event.EventGroupList[0].EventList[0] = {0x00E4, 0x1234, 0x0004, 0x4010};
	Event.EventGroupList[0].EventList[1] = {0x00E5, 0x1235, 0x0004, 0x4011};

	return Event;
}

}	// namespace

TEST_CASE("EPGDataSerializer", "[epg][serialize]")
{
	const LibISDB::EPGDatabase::ServiceInfo Service(0x0004, 0x4010, 0x00E4);

	LibISDB::EPGDatabase SrcDatabase;

	{
		LibISDB::EPGDatabase::EventList EventList;

		EventList.push_back(MakeTestEvent(0x1000, 1000));
		EventList.push_back(MakeTestEvent(0x1001, 2000));
		EventList[1].StartTime.OffsetHours(1);
		EventList[1].EventName = LIBISDB_STR("2番目の番組");
		EventList[1].ExtendedText.clear();
		EventList[1].EventGroupList.clear();
		EventList[1].IsCommonEvent = true;
		EventList[1].CommonEvent.ServiceID = 0x00E5;
		EventList[1].CommonEvent.EventID = 0x2001;

		CHECK(SrcDatabase.SetServiceEventList(Service, std::move(EventList)));
	}

	LibISDB::MemoryStream Stream;
	LibISDB::EPGDataSerializer::ServiceHeader Header;

	REQUIRE(LibISDB::EPGDataSerializer::SerializeService(
		SrcDatabase, Service.NetworkID, Service.TransportStreamID, Service.ServiceID,
		Stream, &Header));

	CHECK(Header.NetworkID == Service.NetworkID);
	CHECK(Header.TransportStreamID == Service.TransportStreamID);
	CHECK(Header.ServiceID == Service.ServiceID);
	CHECK(Header.EventCount == 2);
	CHECK(Header.UpdatedTime == 2000);

	// ヘッダのみの取得
	{
		LibISDB::EPGDataSerializer::ServiceHeader PeekedHeader;

		CHECK(LibISDB::EPGDataSerializer::PeekHeader(
			Stream.GetData(), Stream.GetDataSize(), &PeekedHeader));
		CHECK(PeekedHeader.ServiceID == Header.ServiceID);
		CHECK(PeekedHeader.EventCount == Header.EventCount);
		CHECK(PeekedHeader.UpdatedTime == Header.UpdatedTime);

		// 短すぎるデータ / 不正なデータ
		CHECK_FALSE(LibISDB::EPGDataSerializer::PeekHeader(
			Stream.GetData(), LibISDB::EPGDataSerializer::HeaderSize - 1, &PeekedHeader));

		LibISDB::MemoryStream::BufferType Broken(
			Stream.GetData(), Stream.GetData() + LibISDB::EPGDataSerializer::HeaderSize);
		Broken[0] = 'X';
		CHECK_FALSE(LibISDB::EPGDataSerializer::PeekHeader(
			Broken.data(), Broken.size(), &PeekedHeader));
	}

	// 往復
	LibISDB::EPGDatabase DstDatabase;
	LibISDB::EPGDataSerializer::ServiceHeader ReadHeader;

	REQUIRE(Stream.SetPos(0));
	REQUIRE(LibISDB::EPGDataSerializer::DeserializeService(Stream, DstDatabase, &ReadHeader));

	CHECK(ReadHeader.NetworkID == Header.NetworkID);
	CHECK(ReadHeader.TransportStreamID == Header.TransportStreamID);
	CHECK(ReadHeader.ServiceID == Header.ServiceID);
	CHECK(ReadHeader.EventCount == Header.EventCount);
	CHECK(ReadHeader.UpdatedTime == Header.UpdatedTime);

	LibISDB::EPGDatabase::EventList SrcList, DstList;

	REQUIRE(SrcDatabase.GetEventListSortedByTime(
		Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &SrcList));
	REQUIRE(DstDatabase.GetEventListSortedByTime(
		Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &DstList));

	REQUIRE(SrcList.size() == 2);
	REQUIRE(DstList.size() == SrcList.size());

	for (std::size_t i = 0; i < SrcList.size(); i++) {
		// SourceID は転送されないため IsEqual() で比較する
		CHECK(SrcList[i].IsEqual(DstList[i]));
		CHECK(SrcList[i].Type == DstList[i].Type);
		CHECK(SrcList[i].UpdatedTime == DstList[i].UpdatedTime);
	}

	// マージ元として使用できること
	LibISDB::EPGDatabase MergeDatabase;

	CHECK(MergeDatabase.MergeService(
		&DstDatabase, Service.NetworkID, Service.TransportStreamID, Service.ServiceID,
		LibISDB::EPGDatabase::MergeFlag::Database
			| LibISDB::EPGDatabase::MergeFlag::MergeBasicExtended));

	LibISDB::EPGDatabase::EventList MergedList;

	REQUIRE(MergeDatabase.GetEventListSortedByTime(
		Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &MergedList));
	CHECK(MergedList.size() == SrcList.size());

	// SetServiceUpdated を指定していないので更新済みにはならない
	CHECK_FALSE(MergeDatabase.IsServiceUpdated(
		Service.NetworkID, Service.TransportStreamID, Service.ServiceID));

	// 途中で切れたデータを読み込んでも失敗するだけで済むこと
	{
		LibISDB::MemoryStream Truncated;
		LibISDB::EPGDatabase BrokenDatabase;

		CHECK(Truncated.SetData(Stream.GetData(), Stream.GetDataSize() / 2));
		CHECK_FALSE(LibISDB::EPGDataSerializer::DeserializeService(Truncated, BrokenDatabase));
	}
}




TEST_CASE("EPG import validates counts before replacing data", "[epg][serialize]")
{
	const LibISDB::EPGDatabase::ServiceInfo Service(0x0004, 0x4010, 0x00E4);
	LibISDB::EPGDatabase Source, Target;
	LibISDB::EPGDatabase::EventList Events;
	Events.push_back(MakeTestEvent(0x1000, 1000));
	REQUIRE(Source.SetServiceEventList(Service, std::move(Events)));
	Events.clear();
	Events.push_back(MakeTestEvent(0x2000, 2000));
	REQUIRE(Target.SetServiceEventList(Service, std::move(Events)));
	LibISDB::MemoryStream Serialized;
	REQUIRE(LibISDB::EPGDataSerializer::SerializeService(
		Source, Service.NetworkID, Service.TransportStreamID, Service.ServiceID, Serialized));
	auto Data = Serialized.DetachBuffer();

	// Service file layout: 32-byte header (event count at offset 20, little endian),
	// then chunks of a 1-byte tag and a 4-byte little-endian body size.
	constexpr std::size_t HeaderSize = LibISDB::EPGDataSerializer::HeaderSize;
	constexpr std::size_t EventCountOffset = 20;
	constexpr std::uint8_t EndTag = 0x01;
	constexpr std::size_t ChunkSizeLength = 4;
	const std::initializer_list<std::uint8_t> EmptyEndChunk = {EndTag, 0, 0, 0, 0};
	REQUIRE(Data.size() > HeaderSize + std::size(EmptyEndChunk));
	REQUIRE(Data[EventCountOffset] == 1);
	REQUIRE(Data[Data.size() - std::size(EmptyEndChunk)] == EndTag);

	enum class Expect { Rejected, Cleared, Imported };
	Expect Expected = Expect::Rejected;

	SECTION("Declared count is lower than actual") {
		Data[EventCountOffset] = 0;
	}
	SECTION("Declared count is higher than actual") {
		Data[EventCountOffset] = 2;
	}
	SECTION("Early end cannot clear existing events") {
		Data.resize(HeaderSize);
		Data.insert(Data.end(), EmptyEndChunk);
	}
	SECTION("End chunk cannot declare a missing body") {
		Data[Data.size() - ChunkSizeLength] = 1;
	}
	SECTION("An empty service can intentionally clear events") {
		Data.resize(HeaderSize);
		Data[EventCountOffset] = 0;
		Data.insert(Data.end(), EmptyEndChunk);
		Expected = Expect::Cleared;
	}
	SECTION("Unknown chunks remain forward compatible") {
		Data.insert(Data.begin() + HeaderSize, {0xFF, 2, 0, 0, 0, 0x12, 0x34});
		Expected = Expect::Imported;
	}

	LibISDB::MemoryStream Input(std::move(Data));
	CHECK(LibISDB::EPGDataSerializer::DeserializeService(Input, Target) == (Expected != Expect::Rejected));
	LibISDB::EPGDatabase::EventList Result;
	REQUIRE(Target.GetEventListSortedByTime(
		Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &Result));
	switch (Expected) {
	case Expect::Rejected:
		REQUIRE(Result.size() == 1);
		CHECK(Result[0].EventID == 0x2000);
		CHECK(Result[0].UpdatedTime == 2000);
		break;
	case Expect::Cleared:
		CHECK(Result.empty());
		break;
	case Expect::Imported:
		REQUIRE(Result.size() == 1);
		CHECK(Result[0].EventID == 0x1000);
		break;
	}
}


#include "../LibISDB/EPG/EPGDataFile.hpp"
#include <filesystem>
#include <fstream>

namespace
{

LibISDB::String ToLibISDBPath(const std::filesystem::path &Path)
{
#ifdef LIBISDB_WCHAR
	return Path.wstring();
#else
	return Path.string();
#endif
}

}

TEST_CASE("EPGDataFile saves through a temporary file", "[epg][file]")
{
	const std::filesystem::path Path =
		std::filesystem::temp_directory_path() / "libisdbtest_EPGDataFile.dat";
	std::filesystem::path TempPath = Path;
	TempPath += ".tmp";
	std::error_code ec;
	std::filesystem::remove_all(TempPath, ec);
	std::filesystem::remove(Path, ec);

	const LibISDB::EPGDatabase::ServiceInfo Service(0x0004, 0x4010, 0x00E4);
	LibISDB::EPGDatabase Database;
	LibISDB::EPGDatabase::EventList Events;
	Events.push_back(MakeTestEvent(0x1000, 1000));
	REQUIRE(Database.SetServiceEventList(Service, std::move(Events)));

	LibISDB::EPGDataFile File;
	REQUIRE(File.Open(&Database, ToLibISDBPath(Path), LibISDB::EPGDataFile::OpenFlag::Write));
	REQUIRE(File.Save());
	File.Close();
	CHECK(std::filesystem::exists(Path));
	CHECK_FALSE(std::filesystem::exists(TempPath));
	const auto SavedSize = std::filesystem::file_size(Path);

	SECTION("The saved file loads back") {
		LibISDB::EPGDatabase Loaded;
		LibISDB::EPGDataFile Reader;
		REQUIRE(Reader.Open(&Loaded, ToLibISDBPath(Path), LibISDB::EPGDataFile::OpenFlag::Read));
		REQUIRE(Reader.Load());
		LibISDB::EPGDatabase::EventList Result;
		REQUIRE(Loaded.GetEventList(Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &Result));
		REQUIRE(Result.size() == 1);
		CHECK(Result[0].EventID == 0x1000);
	}
	SECTION("A failed save keeps the existing file") {
		// A directory in place of the temporary file makes the save fail
		REQUIRE(std::filesystem::create_directory(TempPath));
		LibISDB::EPGDatabase Empty;
		LibISDB::EPGDataFile Writer;
		REQUIRE(Writer.Open(&Empty, ToLibISDBPath(Path), LibISDB::EPGDataFile::OpenFlag::Write));
		CHECK_FALSE(Writer.Save());
		CHECK(std::filesystem::exists(Path));
		CHECK(std::filesystem::file_size(Path) == SavedSize);
	}

	std::filesystem::remove_all(TempPath, ec);
	std::filesystem::remove(Path, ec);
}


namespace
{

// EIT[p/f actual] section for service 0x00E4 carrying one named event on 2026-08-29
std::vector<std::uint8_t> MakeEITPfSection(std::uint8_t SectionNumber, std::uint16_t EventID, std::uint8_t HourBCD)
{
	std::vector<std::uint8_t> Section = {
		0x4E, 0xF0, 0x24,
		0x00, 0xE4,             // service_id
		0xC1,                   // version_number 0, current_next_indicator 1
		SectionNumber, 0x01,    // section_number, last_section_number
		0x40, 0x10,             // transport_stream_id
		0x00, 0x04,             // original_network_id
		0x01, 0x4E,             // segment_last_section_number, last_table_id
		static_cast<std::uint8_t>(EventID >> 8), static_cast<std::uint8_t>(EventID & 0xFF),
		0xEF, 0x61, HourBCD, 0x30, 0x00, // start_time (MJD 2026-08-29)
		0x01, 0x00, 0x00,       // duration 1:00:00
		0x80, 0x09,             // running_status 4, descriptors_loop_length
		// short_event_descriptor: "jpn", event_name "A" (LS1 + 0x41), no text
		0x4D, 0x07, 0x6A, 0x70, 0x6E, 0x02, 0x0E, 0x41, 0x00,
	};
	const std::uint32_t CRC = LibISDB::CRC32MPEG2::Calc(Section.data(), Section.size());
	for (int Shift = 24; Shift >= 0; Shift -= 8)
		Section.push_back(static_cast<std::uint8_t>(CRC >> Shift));
	return Section;
}

}

TEST_CASE("EIT[p/f] section_number decides present or following", "[epg][database]")
{
	LibISDB::EPGDatabase Database;
	Database.SetNoPastEvents(false); // the test events are in the past
	LibISDB::EITPfScheduleTable Table;
	Table.SetSectionHandler(
		[&](const LibISDB::PSITableBase *pTable, const LibISDB::PSISection *pSection) {
			const LibISDB::EITTable *pEIT = Table.GetLastUpdatedEITTable();
			if (pEIT != nullptr)
				Database.UpdateSection(&Table, pEIT);
		});

	std::vector<std::uint8_t> Payload = {0x00}; // pointer_field
	for (const auto &Section : {MakeEITPfSection(0, 0x2000, 0x21), MakeEITPfSection(1, 0x2001, 0x22)})
		Payload.insert(Payload.end(), Section.begin(), Section.end());
	const LibISDB::TSPacket Packet = MakeTestPacket(LibISDB::PID_HEIT, Payload);
	Table.StorePacket(&Packet);

	LibISDB::EventInfo Present, Following;
	REQUIRE(Database.GetEventInfo(0x0004, 0x4010, 0x00E4, 0x2000, &Present));
	REQUIRE(Database.GetEventInfo(0x0004, 0x4010, 0x00E4, 0x2001, &Following));
	CHECK(!!(Present.Type & LibISDB::EventInfo::TypeFlag::Present));
	CHECK_FALSE(!!(Present.Type & LibISDB::EventInfo::TypeFlag::Following));
	CHECK(!!(Following.Type & LibISDB::EventInfo::TypeFlag::Following));
	CHECK_FALSE(!!(Following.Type & LibISDB::EventInfo::TypeFlag::Present));
}

TEST_CASE("EventInfo end time in UTC", "[epg][event]")
{
	const LibISDB::EventInfo Event = MakeTestEvent(0x1000, 1000); // 2026-08-29 21:30 JST, 1 hour
	LibISDB::DateTime End;
	REQUIRE(Event.GetEndTimeUTC(&End));
	CHECK(End.Year == 2026);
	CHECK(End.Month == 8);
	CHECK(End.Day == 29);
	CHECK(End.Hour == 13);
	CHECK(End.Minute == 30);
}

TEST_CASE("EPGDatabase enumeration and merge edge cases", "[epg][database]")
{
	const LibISDB::EPGDatabase::ServiceInfo Service(0x0004, 0x4010, 0x00E4);
	LibISDB::EPGDatabase Database;
	LibISDB::EPGDatabase::EventList Events;
	Events.push_back(MakeTestEvent(0x1000, 1000));
	REQUIRE(Database.SetServiceEventList(Service, std::move(Events)));

	SECTION("A range whose earliest time is after the latest is empty") {
		LibISDB::DateTime Earliest = MakeTestEvent(0x1000, 1000).StartTime;
		LibISDB::DateTime Latest = Earliest;
		Earliest.OffsetHours(2);
		Latest.OffsetHours(-2);
		int Count = 0;
		CHECK(Database.EnumEventsSortedByTime(
			Service.NetworkID, Service.TransportStreamID, Service.ServiceID, &Earliest, &Latest,
			[&](const LibISDB::EventInfo &) { Count++; return true; }));
		CHECK(Count == 0);
	}

	SECTION("Merging a database into itself is rejected") {
		CHECK_FALSE(Database.Merge(&Database));
		CHECK_FALSE(Database.MergeService(&Database, Service.NetworkID, Service.TransportStreamID, Service.ServiceID));
	}
}

TEST_CASE("EPGDataFile keeps the updated time of events", "[epg][file]")
{
	const std::filesystem::path Path =
		std::filesystem::temp_directory_path() / "libisdbtest_EPGDataFile_UpdatedTime.dat";
	std::error_code ec;
	std::filesystem::remove(Path, ec);

	const LibISDB::EPGDatabase::ServiceInfo Service(0x0004, 0x4010, 0x00E4);
	LibISDB::EPGDatabase Database;
	LibISDB::EPGDatabase::EventList Events;
	Events.push_back(MakeTestEvent(0x1000, 123456789));
	REQUIRE(Database.SetServiceEventList(Service, std::move(Events)));

	{
		LibISDB::EPGDataFile File;
		REQUIRE(File.Open(&Database, ToLibISDBPath(Path), LibISDB::EPGDataFile::OpenFlag::Write));
		REQUIRE(File.Save());
	}

	LibISDB::EPGDatabase Loaded;
	{
		LibISDB::EPGDataFile File;
		REQUIRE(File.Open(&Loaded, ToLibISDBPath(Path), LibISDB::EPGDataFile::OpenFlag::Read));
		REQUIRE(File.Load());
	}
	std::filesystem::remove(Path, ec);

	LibISDB::EventInfo Event;
	REQUIRE(Loaded.GetEventInfo(Service.NetworkID, Service.TransportStreamID, Service.ServiceID, 0x1000, &Event));
	CHECK(Event.UpdatedTime == 123456789);
}


#include "../LibISDB/Utilities/Thread.hpp"
#include <atomic>

namespace
{

class CountingThread : public LibISDB::Thread
{
public:
	std::atomic<int> RunCount{0};

protected:
	const LibISDB::CharType * GetThreadName() const noexcept override { return LIBISDB_STR("CountingThread"); }
	void ThreadMain() override { RunCount++; }
};

}

TEST_CASE("Thread can be restarted after Stop", "[utility][thread]")
{
	CountingThread Thread;

	REQUIRE(Thread.Start());
	CHECK(Thread.IsStarted());
	Thread.Stop();
	CHECK_FALSE(Thread.IsStarted());

	// Used to fail on POSIX because the finished future kept IsStarted() true
	REQUIRE(Thread.Start());
	Thread.Stop();
	CHECK_FALSE(Thread.IsStarted());
	CHECK(Thread.RunCount == 2);
}


#ifdef LIBISDB_WINDOWS
#include "../LibISDB/Windows/Utilities/COMUtilities.hpp"

namespace
{

class CountedUnknown : public IUnknown
{
public:
	ULONG RefCount = 1;

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override
	{
		if (riid == IID_IUnknown) {
			*ppv = static_cast<IUnknown *>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return ++RefCount; }
	ULONG STDMETHODCALLTYPE Release() override { return --RefCount; }
};

}

TEST_CASE("COMPointer move keeps reference counts balanced", "[windows][com]")
{
	CountedUnknown Object; // the test owns the initial reference

	SECTION("Move from a pointer to the same object") {
		{
			LibISDB::COMPointer<IUnknown> A(&Object), B(&Object);
			REQUIRE(Object.RefCount == 3);
			A = std::move(B);
			CHECK_FALSE(B);
			CHECK(A.Get() == &Object);
			CHECK(Object.RefCount == 2);
		}
		CHECK(Object.RefCount == 1);
	}
	SECTION("Self-move keeps the reference") {
		{
			LibISDB::COMPointer<IUnknown> A(&Object);
			LibISDB::COMPointer<IUnknown> &Alias = A;
			A = std::move(Alias);
			CHECK(A.Get() == &Object);
			CHECK(Object.RefCount == 2);
		}
		CHECK(Object.RefCount == 1);
	}
	SECTION("Move from a different object") {
		CountedUnknown Other;
		{
			LibISDB::COMPointer<IUnknown> A(&Object), B(&Other);
			A = std::move(B);
			CHECK(Object.RefCount == 1);
			CHECK(Other.RefCount == 2);
		}
		CHECK(Other.RefCount == 1);
	}
}
#endif


#include "../LibISDB/Filters/AnalyzerFilter.hpp"
#include <chrono>
#include <string>
#include <thread>

namespace
{

// Wraps one PSI section in a single TS packet (payload_unit_start, pointer_field 0)
// after appending a valid CRC_32.
LibISDB::TSPacket MakePSIPacket(std::uint16_t PID, std::vector<std::uint8_t> Section)
{
	const std::uint32_t CRC = LibISDB::CRC32MPEG2::Calc(Section.data(), Section.size());
	Section.push_back(static_cast<std::uint8_t>(CRC >> 24));
	Section.push_back(static_cast<std::uint8_t>(CRC >> 16));
	Section.push_back(static_cast<std::uint8_t>(CRC >> 8));
	Section.push_back(static_cast<std::uint8_t>(CRC));

	std::uint8_t Raw[188];
	std::fill(std::begin(Raw), std::end(Raw), 0xFF_u8);
	Raw[0] = 0x47;
	Raw[1] = static_cast<std::uint8_t>(0x40 | (PID >> 8));
	Raw[2] = static_cast<std::uint8_t>(PID);
	Raw[3] = 0x10;
	Raw[4] = 0x00;
	std::copy(Section.begin(), Section.end(), Raw + 5);

	LibISDB::TSPacket Packet;
	REQUIRE(Packet.SetData(Raw, sizeof(Raw)) == sizeof(Raw));
	REQUIRE(Packet.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);
	return Packet;
}

class LockProbeAnalyzer
	: public LibISDB::AnalyzerFilter
{
public:
	// Tries to take the filter lock from another thread. Returns false if
	// someone (e.g. the thread that is calling a listener) holds it.
	bool CanLockFromOtherThread()
	{
		bool Locked = false;
		std::thread Thread([&]() {
			Locked = m_FilterLock.TryLock(std::chrono::milliseconds(500));
			if (Locked)
				m_FilterLock.Unlock();
		});
		Thread.join();
		return Locked;
	}
};

class CountingSink
	: public LibISDB::SingleInputFilter
{
public:
	const LibISDB::CharType * GetObjectName() const noexcept override { return LIBISDB_STR("CountingSink"); }

	int PacketCount = 0;

protected:
	bool ProcessData(LibISDB::DataStream *pData) override
	{
		PacketCount++;
		return true;
	}
};

class LockProbeListener
	: public LibISDB::AnalyzerFilter::EventListener
{
public:
	LockProbeListener(LockProbeAnalyzer &Analyzer, CountingSink &Sink)
		: m_Analyzer(Analyzer)
		, m_Sink(Sink)
	{
	}

	void OnPATUpdated(LibISDB::AnalyzerFilter *pAnalyzer) override
	{
		Record("PAT");
		TransportStreamID = pAnalyzer->GetTransportStreamID();
	}

	void OnPMTUpdated(LibISDB::AnalyzerFilter *pAnalyzer, std::uint16_t ServiceID) override
	{
		Record("PMT:" + std::to_string(ServiceID));
		PCRPID = pAnalyzer->GetPCRPID(pAnalyzer->GetServiceIndexByID(ServiceID));
	}

	std::vector<std::string> Events;
	std::vector<bool> LockFree;
	std::vector<int> SinkPacketCount;
	std::uint16_t TransportStreamID = LibISDB::TRANSPORT_STREAM_ID_INVALID;
	std::uint16_t PCRPID = LibISDB::PID_INVALID;

private:
	void Record(std::string Name)
	{
		Events.push_back(std::move(Name));
		LockFree.push_back(m_Analyzer.CanLockFromOtherThread());
		SinkPacketCount.push_back(m_Sink.PacketCount);
	}

	LockProbeAnalyzer &m_Analyzer;
	CountingSink &m_Sink;
};

}

TEST_CASE("AnalyzerFilter notifies listeners without holding the filter lock", "[filter][analyzer]")
{
	LockProbeAnalyzer Analyzer;
	CountingSink Sink;
	REQUIRE(Analyzer.SetOutputFilter(&Sink, Sink.GetInputSink()));
	LockProbeListener Listener(Analyzer, Sink);
	REQUIRE(Analyzer.AddEventListener(&Listener));

	// PAT: transport_stream_id 0x1234, program 0x0101 -> PMT PID 0x0100
	LibISDB::TSPacket PAT = MakePSIPacket(0x0000, {
		0x00, 0xB0, 13, 0x12, 0x34, 0xC1, 0x00, 0x00,
		0x01, 0x01, 0xE1, 0x00});
	// PMT: program 0x0101, PCR PID 0x0111, one MPEG-2 video ES on 0x0111
	LibISDB::TSPacket PMT = MakePSIPacket(0x0100, {
		0x02, 0xB0, 18, 0x01, 0x01, 0xC1, 0x00, 0x00,
		0xE1, 0x11, 0xF0, 0x00,
		0x02, 0xE1, 0x11, 0xF0, 0x00});

	LibISDB::SingleDataStream<LibISDB::TSPacket> PATStream(&PAT);
	Analyzer.ReceiveData(&PATStream);
	LibISDB::SingleDataStream<LibISDB::TSPacket> PMTStream(&PMT);
	Analyzer.ReceiveData(&PMTStream);

	REQUIRE(Listener.Events == std::vector<std::string>{"PAT", "PMT:257"});

	// The listener is called after the lock is released, so another thread
	// (e.g. a UI thread holding TSEngine's lock) can take it meanwhile.
	CHECK(Listener.LockFree == std::vector<bool>{true, true});

	// Events are sent after the packet has been fully processed and passed on.
	CHECK(Listener.SinkPacketCount == std::vector<int>{1, 2});

	CHECK(Listener.TransportStreamID == 0x1234);
	CHECK(Listener.PCRPID == 0x0111);

	Analyzer.RemoveEventListener(&Listener);
}

TEST_CASE("AnalyzerFilter service queries and PMT updates", "[filter][analyzer]")
{
	LibISDB::AnalyzerFilter Analyzer;

	SECTION("No 1seg service gives an invalid service ID") {
		CHECK(Analyzer.GetFirst1SegServiceID() == LibISDB::SERVICE_ID_INVALID);
	}

	SECTION("A PMT update without CA descriptors clears the ECM list") {
		LibISDB::TSPacket PAT = MakePSIPacket(0x0000, {
			0x00, 0xB0, 13, 0x12, 0x34, 0xC1, 0x00, 0x00,
			0x01, 0x01, 0xE1, 0x00});
		// version 0: CA_descriptor (CA_system_id 0x0005, ECM PID 0x0030)
		LibISDB::TSPacket PMT0 = MakePSIPacket(0x0100, {
			0x02, 0xB0, 24, 0x01, 0x01, 0xC1, 0x00, 0x00,
			0xE1, 0x11, 0xF0, 0x06,
			0x09, 0x04, 0x00, 0x05, 0xE0, 0x30,
			0x02, 0xE1, 0x11, 0xF0, 0x00});
		// version 1: no CA_descriptor
		LibISDB::TSPacket PMT1 = MakePSIPacket(0x0100, {
			0x02, 0xB0, 18, 0x01, 0x01, 0xC3, 0x00, 0x00,
			0xE1, 0x11, 0xF0, 0x00,
			0x02, 0xE1, 0x11, 0xF0, 0x00});
		PMT1.GetData()[3] = 0x11; // next continuity_counter
		REQUIRE(PMT1.ParsePacket() == LibISDB::TSPacket::ParseResult::OK);

		const auto Input = [&](LibISDB::TSPacket &Packet) {
			LibISDB::SingleDataStream<LibISDB::TSPacket> Stream(&Packet);
			Analyzer.ReceiveData(&Stream);
		};

		Input(PAT);
		Input(PMT0);
		LibISDB::AnalyzerFilter::ServiceInfo Info;
		REQUIRE(Analyzer.GetServiceInfoByID(0x0101, &Info));
		REQUIRE(Info.ECMList.size() == 1);
		CHECK(Info.ECMList[0].CASystemID == 0x0005);
		CHECK(Info.ECMList[0].PID == 0x0030);

		Input(PMT1);
		REQUIRE(Analyzer.GetServiceInfoByID(0x0101, &Info));
		CHECK(Info.ECMList.empty());
	}
}


#include "../LibISDB/Filters/EPGDatabaseFilter.hpp"

namespace
{

class ListenerExposingEPGDatabaseFilter
	: public LibISDB::EPGDatabaseFilter
{
public:
	LibISDB::EPGDatabase::EventListener * GetListener() { return this; }
};

}

TEST_CASE("EPGDatabaseFilter unregisters itself from the database on destruction", "[filter][epg]")
{
	LibISDB::EPGDatabase Database;
	LibISDB::EPGDatabase::EventListener *pListener;

	{
		ListenerExposingEPGDatabaseFilter Filter;
		Filter.SetEPGDatabase(&Database);
		pListener = Filter.GetListener();
	}

	// Only the pointer value is compared; the filter itself is gone
	CHECK_FALSE(Database.RemoveEventListener(pListener));
}


#include "../LibISDB/Engine/FilterGraph.hpp"

TEST_CASE("FilterGraph::WalkGraph from a null filter visits nothing", "[engine][graph]")
{
	LibISDB::FilterGraph Graph;
	int Count = 0;
	Graph.WalkGraph(nullptr, [&](LibISDB::FilterBase *) { Count++; });
	CHECK(Count == 0);
}


#include "../LibISDB/Filters/RecorderFilter.hpp"

namespace
{

class NullStreamWriter
	: public LibISDB::StreamWriter
{
public:
	bool Open(const LibISDB::String &FileName, OpenFlag Flags) override { m_Open = true; return true; }
	bool Reopen(const LibISDB::String &FileName, OpenFlag Flags) override { return true; }
	void Close() override { m_Open = false; }
	bool IsOpen() const override { return m_Open; }
	size_t Write(const void *pBuffer, size_t Size) override { m_Size += Size; return Size; }
	bool GetFileName(LibISDB::String *pFileName) const override { return false; }
	SizeType GetWriteSize() const override { return m_Size; }
	bool IsWriteSizeAvailable() const override { return true; }

private:
	bool m_Open = true;
	SizeType m_Size = 0;
};

}

TEST_CASE("RecorderFilter deletes a task", "[filter][recorder]")
{
	LibISDB::RecorderFilter Recorder;

	// The task takes ownership of the writer
	std::shared_ptr<LibISDB::RecorderFilter::RecordingTask> Task = Recorder.CreateTask(new NullStreamWriter);
	REQUIRE(Task);
	CHECK(Recorder.GetTaskCount() == 1);
	CHECK(Recorder.IsTaskValid(Task));

	std::shared_ptr<LibISDB::RecorderFilter::RecordingTask> Copy = Task;
	CHECK(Recorder.DeleteTask(Task));
	CHECK_FALSE(Task);
	CHECK(Recorder.GetTaskCount() == 0);
	CHECK_FALSE(Recorder.IsTaskValid(Copy));
	CHECK_FALSE(Recorder.DeleteTask(Copy));
}



#include "../LibISDB/Filters/CaptionFilter.hpp"

namespace
{

class TTMLCaptionProbe
	: public LibISDB::CaptionFilter::Handler
{
public:
	struct Document {
		LibISDB::CaptionFilter::TTMLCaptionInfo Info;
		std::string Data;
	};

	std::vector<Document> Documents;

	void OnTTMLCaption(
		LibISDB::CaptionFilter *pFilter, const LibISDB::CaptionFilter::TTMLCaptionInfo &Info,
		const std::uint8_t *pData, std::size_t DataSize) override
	{
		Documents.push_back({Info, std::string(reinterpret_cast<const char *>(pData), DataSize)});
	}
};

void FeedPacket(LibISDB::CaptionFilter &Filter, LibISDB::TSPacket &Packet)
{
	LibISDB::SingleDataStream<LibISDB::TSPacket> Stream(&Packet);
	Filter.ReceiveData(&Stream);
}

// dantto4k の字幕セクション (table_id 0xC1) を作る
std::vector<std::uint8_t> MakeTTMLCaptionSection(
	std::uint16_t Sequence, std::uint8_t SectionNumber, std::uint8_t LastSectionNumber,
	const std::vector<std::uint8_t> &Part)
{
	const std::size_t SectionLength = 5 + Part.size() + 4;
	std::vector<std::uint8_t> Section = {
		0xC1, static_cast<std::uint8_t>(0xF0 | (SectionLength >> 8)), static_cast<std::uint8_t>(SectionLength),
		static_cast<std::uint8_t>(Sequence >> 8), static_cast<std::uint8_t>(Sequence),
		static_cast<std::uint8_t>(0xC1 | ((Sequence & 0x1F) << 1)),
		SectionNumber, LastSectionNumber};
	Section.insert(Section.end(), Part.begin(), Part.end());
	return Section;
}

}

TEST_CASE("CaptionFilter receives TTML captions from the dantto4k D4KA stream", "[filter][caption][ttml]")
{
	LibISDB::CaptionFilter Filter;
	TTMLCaptionProbe Probe;
	Filter.SetCaptionHandler(&Probe);
	REQUIRE(Filter.SetTargetStream(0x0101));

	// PAT: program 0x0101 -> PMT PID 0x0100
	LibISDB::TSPacket PAT = MakePSIPacket(0x0000, {
		0x00, 0xB0, 13, 0x12, 0x34, 0xC1, 0x00, 0x00,
		0x01, 0x01, 0xE1, 0x00});
	// PMT: PCR PID 0x0111、stream_type 0x05 の ES (PID 0x0F00) に registration_descriptor 'D4KA'
	LibISDB::TSPacket PMT = MakePSIPacket(0x0100, {
		0x02, 0xB0, 24, 0x01, 0x01, 0xC1, 0x00, 0x00,
		0xE1, 0x11, 0xF0, 0x00,
		0x05, 0xEF, 0x00, 0xF0, 0x06, 0x05, 0x04, 'D', '4', 'K', 'A'});
	FeedPacket(Filter, PAT);
	FeedPacket(Filter, PMT);
	CHECK(Filter.HasTTMLCaptionStream());

	const std::string Document = R"(<tt xmlns="http://www.w3.org/ns/ttml"><body><div><p>A</p></div></body></tt>)";
	std::vector<std::uint8_t> Body = {
		0x00, 0x30,                   // component_tag
		0x00,                         // data_type (TTML 文書)
		0x02,                         // tmd
		0x80,                         // pts_flag
		0x01, 0x00, 0x01, 0x5F, 0x90, // pts (33ビット目が1)
		0x00, 0x00, 0x00, static_cast<std::uint8_t>(Document.size()),
		15,                           // extension_length
		'j', 'p', 'n', 0x01,          // ISO_639_language_code, resolution
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	Body.insert(Body.end(), Document.begin(), Document.end());

	SECTION("A document split into two sections is passed on once complete") {
		const std::vector<std::uint8_t> First(Body.begin(), Body.begin() + 40);
		const std::vector<std::uint8_t> Second(Body.begin() + 40, Body.end());
		LibISDB::TSPacket Packet1 = MakePSIPacket(0x0F00, MakeTTMLCaptionSection(1, 0, 1, First));
		LibISDB::TSPacket Packet2 = MakePSIPacket(0x0F00, MakeTTMLCaptionSection(1, 1, 1, Second));

		FeedPacket(Filter, Packet1);
		CHECK(Probe.Documents.empty());
		FeedPacket(Filter, Packet2);

		REQUIRE(Probe.Documents.size() == 1);
		const auto &Doc = Probe.Documents[0];
		CHECK(Doc.Info.ComponentTag == 0x30);
		CHECK(Doc.Info.DataType == 0);
		CHECK(Doc.Info.TMD == 0x02);
		CHECK(Doc.Info.PTSValid);
		CHECK(Doc.Info.PTS == 0x10001'5F90_u64);
		CHECK(Doc.Info.LanguageCode == LibISDB::LANGUAGE_CODE_JPN);
		CHECK(Doc.Info.Resolution == 1);
		CHECK(Doc.Data == Document);
	}

	SECTION("Sections of another table_id or a broken header are ignored") {
		std::vector<std::uint8_t> Item = MakeTTMLCaptionSection(2, 0, 0, Body);
		Item[0] = 0xC0;
		LibISDB::TSPacket ItemPacket = MakePSIPacket(0x0F00, Item);
		FeedPacket(Filter, ItemPacket);

		std::vector<std::uint8_t> Broken = Body;
		Broken[13]++; // data_size が合わない
		LibISDB::TSPacket BrokenPacket = MakePSIPacket(0x0F00, MakeTTMLCaptionSection(3, 0, 0, Broken));
		FeedPacket(Filter, BrokenPacket);

		CHECK(Probe.Documents.empty());
	}

	SECTION("Captions of a service that is not selected are not passed on") {
		REQUIRE(Filter.SetTargetStream(0x0102));
		CHECK_FALSE(Filter.HasTTMLCaptionStream());
		LibISDB::TSPacket Packet = MakePSIPacket(0x0F00, MakeTTMLCaptionSection(4, 0, 0, Body));
		FeedPacket(Filter, Packet);
		CHECK(Probe.Documents.empty());
	}

	Filter.SetCaptionHandler(nullptr);
}



namespace
{

// Root of a test graph: plays the part of a source filter's streaming thread,
// which calls OutputData() without holding any filter lock.
class PushSource
	: public LibISDB::SingleOutputFilter
{
public:
	const LibISDB::CharType * GetObjectName() const noexcept override { return LIBISDB_STR("PushSource"); }

	void Push(LibISDB::TSPacket &Packet)
	{
		OutputData(&Packet);
	}
};

// Pass-through filter that, like TSPacketParserFilter, holds its m_FilterLock
// while it outputs data to the downstream filter.
class LockingPassThrough
	: public LibISDB::SingleIOFilter
{
public:
	const LibISDB::CharType * GetObjectName() const noexcept override { return LIBISDB_STR("LockingPassThrough"); }

	bool CanLockFromOtherThread()
	{
		bool Locked = false;
		std::thread Thread([&]() {
			Locked = m_FilterLock.TryLock(std::chrono::milliseconds(500));
			if (Locked)
				m_FilterLock.Unlock();
		});
		Thread.join();
		return Locked;
	}
};

class UpstreamLockProbeListener
	: public LibISDB::AnalyzerFilter::EventListener
{
public:
	UpstreamLockProbeListener(LockingPassThrough &Upstream, LockProbeAnalyzer &Analyzer)
		: m_Upstream(Upstream)
		, m_Analyzer(Analyzer)
	{
	}

	void OnPATUpdated(LibISDB::AnalyzerFilter *pAnalyzer) override { Record("PAT"); }
	void OnPMTUpdated(LibISDB::AnalyzerFilter *pAnalyzer, std::uint16_t ServiceID) override { Record("PMT:" + std::to_string(ServiceID)); }

	std::vector<std::string> Events;
	std::vector<bool> UpstreamLockFree;
	std::vector<bool> AnalyzerLockFree;

private:
	void Record(std::string Name)
	{
		Events.push_back(std::move(Name));
		UpstreamLockFree.push_back(m_Upstream.CanLockFromOtherThread());
		AnalyzerLockFree.push_back(m_Analyzer.CanLockFromOtherThread());
	}

	LockingPassThrough &m_Upstream;
	LockProbeAnalyzer &m_Analyzer;
};

}

TEST_CASE("AnalyzerFilter notifies listeners after upstream filters release their locks", "[filter][analyzer]")
{
	PushSource Source;
	LockingPassThrough Upstream;
	LockProbeAnalyzer Analyzer;
	REQUIRE(Source.SetOutputFilter(&Upstream, Upstream.GetInputSink()));
	REQUIRE(Upstream.SetOutputFilter(&Analyzer, Analyzer.GetInputSink()));

	UpstreamLockProbeListener Listener(Upstream, Analyzer);
	REQUIRE(Analyzer.AddEventListener(&Listener));

	LibISDB::TSPacket PAT = MakePSIPacket(0x0000, {
		0x00, 0xB0, 13, 0x12, 0x34, 0xC1, 0x00, 0x00,
		0x01, 0x01, 0xE1, 0x00});
	LibISDB::TSPacket PMT = MakePSIPacket(0x0100, {
		0x02, 0xB0, 18, 0x01, 0x01, 0xC1, 0x00, 0x00,
		0xE1, 0x11, 0xF0, 0x00,
		0x02, 0xE1, 0x11, 0xF0, 0x00});

	Source.Push(PAT);
	REQUIRE(Listener.Events == std::vector<std::string>{"PAT"});
	Source.Push(PMT);
	REQUIRE(Listener.Events == std::vector<std::string>{"PAT", "PMT:257"});

	// A UI thread that holds TSEngine's lock and then takes an upstream filter's
	// lock (or the analyzer's) must not be blocked by the streaming thread
	// while it is inside the listener.
	CHECK(Listener.UpstreamLockFree == std::vector<bool>{true, true});
	CHECK(Listener.AnalyzerLockFree == std::vector<bool>{true, true});

	Analyzer.RemoveEventListener(&Listener);
}


#include "../LibISDB/Base/DataStreamer.hpp"

namespace
{

class CapturingStreamer : public LibISDB::DataStreamer
{
public:
	const LibISDB::CharType * GetObjectName() const noexcept override { return LIBISDB_STR("CapturingStreamer"); }

	std::vector<std::uint8_t> Output;

protected:
	size_t OutputData(const std::uint8_t *pData, size_t DataSize) override
	{
		Output.insert(Output.end(), pData, pData + DataSize);
		return DataSize;
	}

	bool IsOutputValid() const override { return true; }
};

}

TEST_CASE("DataStreamer write cache keeps data in order", "[base][streamer]")
{
	CapturingStreamer Streamer;
	REQUIRE(Streamer.AllocateOutputCacheBuffer(1024));

	// Sizes chosen so that inputs are appended to a partially filled cache
	// and cross the cache boundary (which used to overwrite data and hang).
	std::vector<std::uint8_t> Expected;
	for (const size_t Size : {600, 600, 300, 2500, 1}) {
		std::vector<std::uint8_t> Chunk(Size);
		for (size_t i = 0; i < Size; i++)
			Chunk[i] = static_cast<std::uint8_t>((Expected.size() + i) % 251);
		CHECK(Streamer.InputData(Chunk.data(), Chunk.size()));
		Expected.insert(Expected.end(), Chunk.begin(), Chunk.end());
	}
	REQUIRE(Streamer.FlushBuffer());

	CHECK(Streamer.Output == Expected);
}


#include "../LibISDB/Base/StreamBuffer.hpp"

namespace
{

// Storage whose writes always fail, like a file storage on a full disk
class FailingDataStorage : public LibISDB::DataStorage
{
public:
	bool Allocate(SizeType Size) override { m_Capacity = Size; return true; }
	void Free() noexcept override { m_Capacity = 0; }
	SizeType GetCapacity() const override { return m_Capacity; }
	SizeType GetDataSize() const override { return 0; }
	size_t Read(void *pData, size_t Size) override { return 0; }
	size_t Write(const void *pData, size_t Size) override { return 0; }
	bool SetPos(SizeType Pos) override { return Pos == 0; }
	SizeType GetPos() const override { return 0; }

private:
	SizeType m_Capacity = 0;
};

class FailingDataStorageManager : public LibISDB::DataStorageManager
{
public:
	LibISDB::DataStorage * CreateDataStorage() override { return new FailingDataStorage; }
};

}

TEST_CASE("StreamBuffer PushBack", "[base][streambuffer]")
{
	SECTION("Data spanning several blocks reads back") {
		auto Buffer = std::make_shared<LibISDB::StreamBuffer>();
		REQUIRE(Buffer->Create(16, 1, 8));
		std::vector<std::uint8_t> Data(40);
		for (size_t i = 0; i < Data.size(); i++)
			Data[i] = static_cast<std::uint8_t>(i);
		CHECK(Buffer->PushBack(Data.data(), Data.size()) == Data.size());

		LibISDB::StreamBuffer::SequentialReader Reader;
		REQUIRE(Reader.Open(Buffer));
		std::vector<std::uint8_t> ReadData(Data.size());
		CHECK(Reader.Read(ReadData.data(), ReadData.size()) == Data.size());
		CHECK(ReadData == Data);
	}
	SECTION("A storage write error does not loop forever") {
		LibISDB::StreamBuffer Buffer;
		REQUIRE(Buffer.Create(16, 0, 4, new FailingDataStorageManager));
		std::vector<std::uint8_t> Data(100, 0x55);
		CHECK(Buffer.PushBack(Data.data(), Data.size()) == 0);
		CHECK(Buffer.PushBack(Data.data(), Data.size()) == 0);
	}
}


#include "../LibISDB/Base/JISKanjiMap.hpp"

TEST_CASE("DataBuffer can append its own data", "[base][databuffer]")
{
	std::vector<std::uint8_t> Expected(4096);
	for (size_t i = 0; i < Expected.size(); i++)
		Expected[i] = static_cast<std::uint8_t>(i * 7);

	LibISDB::DataBuffer Buffer;
	Buffer.SetData(Expected.data(), Expected.size());
	REQUIRE(Buffer.GetBufferSize() == Expected.size());

	// Growing the buffer moves the data the source pointer refers to
	CHECK(Buffer.AddData(Buffer.GetData(), Buffer.GetSize()) == Expected.size() * 2);
	REQUIRE(Buffer.GetSize() == Expected.size() * 2);
	CHECK(std::memcmp(Buffer.GetData(), Expected.data(), Expected.size()) == 0);
	CHECK(std::memcmp(Buffer.GetData() + Expected.size(), Expected.data(), Expected.size()) == 0);
}


#include "../LibISDB/Base/DataStorage.hpp"

TEST_CASE("MemoryDataStorage starts at the beginning after Free", "[base][storage]")
{
	LibISDB::MemoryDataStorage Storage;
	REQUIRE(Storage.Allocate(16));
	CHECK(Storage.Write("ABCDEFGH", 8) == 8);
	CHECK(Storage.GetPos() == 8);

	Storage.Free();
	REQUIRE(Storage.Allocate(16));
	CHECK(Storage.GetPos() == 0);
	CHECK(Storage.Write("XY", 2) == 2);
	CHECK(Storage.GetDataSize() == 2);
}


#include "../LibISDB/Base/ErrorHandler.hpp"

TEST_CASE("ErrorString can be assigned its own string", "[base][error]")
{
	LibISDB::ErrorString Str;
	Str = LIBISDB_STR("Error message");
	Str = Str.c_str();
	REQUIRE(Str.c_str() != nullptr);
	CHECK(LibISDB::StringView(Str.c_str()) == LIBISDB_STR("Error message"));
}


TEST_CASE("ARIBString COL at the end of the data", "[base][string]")
{
	// COL 0x20 needs one more byte; the byte after SrcLength must not be read
	const std::uint8_t Data[] = {0x90, 0x20, 0x41};
	LibISDB::ARIBStringDecoder Decoder;
	LibISDB::String Str;
	CHECK_FALSE(Decoder.Decode(Data, 2, &Str));
}


#include "../LibISDB/Utilities/StringUtilities.hpp"

TEST_CASE("ToUpper and ToLower accept chars above 0x7F", "[utility][string]")
{
	CHECK(LibISDB::ToUpper('a') == 'A');
	CHECK(LibISDB::ToLower('A') == 'a');
	// Negative as char; must not be passed to toupper() as a negative int
	const char High = static_cast<char>(0xE9);
	// The result depends on the locale (0xE9 is e-acute in Windows-1252), so compare
	// with the C library given the value as unsigned char
	CHECK(LibISDB::ToUpper(High) == static_cast<char>(std::toupper(0xE9)));
	CHECK(LibISDB::ToLower(High) == static_cast<char>(std::tolower(0xE9)));
}


TEST_CASE("JIS X 0213 supplementary kanji in UTF-16", "[base][string]")
{
	// Plane 2, row 1 cell 1 is U+20089
	char16_t UTF16[2] = {};
	REQUIRE(LibISDB::JISX0213KanjiToUTF16(2, 0x2121, UTF16, std::size(UTF16)) == 2);
	CHECK(UTF16[0] == 0xD840);
	CHECK(UTF16[1] == 0xDC89);

	char32_t UTF32[2] = {};
	REQUIRE(LibISDB::JISX0213KanjiToUTF32(2, 0x2121, UTF32, std::size(UTF32)) == 1);
	CHECK(UTF32[0] == 0x20089);
}


#if defined(LIBISDB_WINDOWS) && defined(LIBISDB_HAS_FFMPEG_AAC)

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AACDecoder_LATM.hpp"

namespace
{

std::vector<std::uint8_t> MakeSilentLOASFrame(unsigned int FrequencyIndex = 3, unsigned int Channels = 2)
{
	std::vector<std::uint8_t> Body;
	unsigned int BitPos = 0;
	const auto Bits = [&](unsigned int Value, unsigned int Count) {
		for (unsigned int i = Count; i > 0; i--) {
			if (BitPos % 8 == 0)
				Body.push_back(0);
			Body.back() |= ((Value >> (i - 1)) & 1) << (7 - BitPos % 8);
			BitPos++;
		}
	};
	Bits(0, 1); // useSameStreamMux
	Bits(0, 1); // audioMuxVersion
	Bits(1, 1); // allStreamsSameTimeFraming
	Bits(0, 6); // numSubFrames
	Bits(0, 4); // numProgram
	Bits(0, 3); // numLayer
	Bits(2, 5); // AAC LC
	Bits(FrequencyIndex, 4);
	Bits(Channels, 4);
	Bits(0, 3); // GASpecificConfig
	Bits(0, 3); // frameLengthType
	Bits(255, 8); // latmBufferFullness
	Bits(0, 1); // otherDataPresent
	Bits(0, 1); // crcCheckPresent
	if (Channels == 1) {
		Bits(4, 8); // payload length
		Bits(0, 3); // ID_SCE
		Bits(0, 4); // element_instance_tag
		Bits(100, 8); // global_gain
		Bits(0, 1); // ics_reserved_bit
		Bits(0, 2); // ONLY_LONG_SEQUENCE
		Bits(0, 1); // window_shape
		Bits(0, 6); // max_sfb: no spectral bands
		Bits(0, 1); // predictor_data_present
		Bits(0, 3); // pulse, TNS and gain control flags
		Bits(7, 3); // ID_END
	} else {
		Bits(6, 8); // payload length
		// Silent AAC LC channel pair and ID_END.
		for (const std::uint8_t Byte : {0x21, 0x10, 0x04, 0x60, 0x8C, 0x1C})
			Bits(Byte, 8);
	}
	std::vector<std::uint8_t> Frame = {
		0x56, static_cast<std::uint8_t>(0xE0 | (Body.size() >> 8)),
		static_cast<std::uint8_t>(Body.size())};
	Frame.insert(Frame.end(), Body.begin(), Body.end());
	return Frame;
}

}

TEST_CASE("LATM frame consumption", "[windows][audio][latm]")
{
	LibISDB::DirectShow::AACDecoder_LATM Decoder;
	REQUIRE(Decoder.Open());
	const auto Frame = MakeSilentLOASFrame();
	LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
	SECTION("All frames in one input are decoded immediately") {
		std::vector<std::uint8_t> Input;
		for (int i = 0; i < 3; i++)
			Input.insert(Input.end(), Frame.begin(), Frame.end());
		std::size_t Pos = 0;
		int Decoded = 0;
		while (Pos < Input.size()) {
			std::size_t Size = Input.size() - Pos;
			REQUIRE(Decoder.Decode(Input.data() + Pos, &Size, &Info));
			REQUIRE(Size == Frame.size());
			CHECK(Info.SampleCount == 1024);
			CHECK(Info.Info.Frequency == 48000);
			CHECK(Info.Info.ChannelCount == 2);
			Pos += Size;
			Decoded++;
		}
		CHECK(Decoded == 3);
	}
	SECTION("Frame fragments survive input boundaries") {
		for (std::size_t Pos = 0; Pos < Frame.size(); Pos++) {
			std::size_t Size = 1;
			const bool OK = Decoder.Decode(Frame.data() + Pos, &Size, &Info);
			CHECK(Size == 1);
			CHECK(OK == (Pos + 1 == Frame.size()));
		}
		CHECK(Info.SampleCount == 1024);
	}
}

TEST_CASE("LATM input format changes", "[windows][audio][latm]")
{
	LibISDB::DirectShow::AACDecoder_LATM Decoder;
	REQUIRE(Decoder.Open());
	LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
	for (const unsigned int Channels : {2U, 1U, 2U}) {
		for (const unsigned int FrequencyIndex : {3U, 4U, 3U}) {
			const auto Frame = MakeSilentLOASFrame(FrequencyIndex, Channels);
			std::size_t Size = Frame.size();
			REQUIRE(Decoder.Decode(Frame.data(), &Size, &Info));
			CHECK(Size == Frame.size());
			CHECK(Info.SampleCount == 1024);
			CHECK(Info.Info.Frequency == (FrequencyIndex == 3 ? 48000 : 44100));
			// デコーダはダウンミックスせず、入力のチャンネル数のまま返す
			CHECK(Info.Info.ChannelCount == Channels);
			CHECK(Info.Info.OriginalChannelCount == Channels);
		}
	}
}


#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/MpcSpatialAudio.hpp"
#include "../LibISDB/Windows/Viewer/ViewerFilter.hpp"
extern "C" {
#include <libavutil/frame.h>
}

namespace {
class SpatialTestDecoder : public LibISDB::DirectShow::AACDecoder_LATM {
public:
 using AACDecoder_LATM::ConvertFrame;
};
struct DecodedFrame {
 AVFrame* Frame = av_frame_alloc();
 DecodedFrame(int Rate = 48000, bool Reverse = false, int Samples = 256) {
  REQUIRE(Frame != nullptr);
  const AVChannelLayout Canonical = AV_CHANNEL_LAYOUT_22POINT2;
  if (Reverse) {
   REQUIRE(av_channel_layout_custom_init(&Frame->ch_layout, 24) == 0);
   for (int i = 0; i < 24; i++)
    Frame->ch_layout.u.map[i].id = av_channel_layout_channel_from_index(&Canonical, 23-i);
  } else {
   REQUIRE(av_channel_layout_copy(&Frame->ch_layout, &Canonical) == 0);
  }
  Frame->format = AV_SAMPLE_FMT_FLTP;
  Frame->sample_rate = Rate;
  Frame->nb_samples = Samples;
  REQUIRE(av_frame_get_buffer(Frame, 0) == 0);
  for (int i = 0; i < 24; i++) {
   const float Value = float((Reverse ? 23-i : i)+1) / 32.0f;
   std::fill_n(reinterpret_cast<float*>(Frame->extended_data[i]), Samples, Value);
  }
 }
 ~DecodedFrame() { av_frame_free(&Frame); }
};
}

TEST_CASE("MPC spatial canonical channel transport", "[windows][audio][latm][spatial]")
{
 SpatialTestDecoder Decoder;
 REQUIRE(Decoder.Open());
 Decoder.SetMpc22Point2Output(true);
 LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Output;
 SECTION("Custom input order is remapped by speaker identity") {
  DecodedFrame Input(48000, true);
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  REQUIRE(Output.Info.Mpc22Point2);
  REQUIRE(Output.Info.ChannelCount == 24);
  REQUIRE(Output.SampleCount == 256);
  const auto* PCM = reinterpret_cast<const int16_t*>(Output.pData);
  for (size_t n = 0; n < Output.SampleCount; n++)
   for (int ch = 0; ch < 24; ch++) CHECK(PCM[n*24+ch] == (ch+1)*1024);
 }
 SECTION("A switch to stereo clears the 24ch transport flag") {
  DecodedFrame Input;
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  REQUIRE(Output.Info.Mpc22Point2);
  const auto Stereo = MakeSilentLOASFrame();
  size_t Size = Stereo.size();
  REQUIRE(Decoder.Decode(Stereo.data(), &Size, &Output));
  CHECK(Output.Info.ChannelCount == 2);
  CHECK_FALSE(Output.Info.Mpc22Point2);
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  CHECK(Output.Info.Mpc22Point2);
 }
 SECTION("Unspecified speaker identities are never labelled as canonical") {
  DecodedFrame Input(48000, true);
  Input.Frame->ch_layout.u.map[0].id = AV_CHAN_UNKNOWN;
  CHECK_FALSE(Decoder.ConvertFrame(Input.Frame, &Output));
 }
 SECTION("44.1kHz is converted to the renderer's fixed 48kHz") {
  DecodedFrame Input(44100);
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  CHECK(Output.Info.Mpc22Point2);
  CHECK(Output.Info.Frequency == 48000);
  CHECK(Output.SampleCount > 256);
 }
 SECTION("Upsampling allocates beyond the original per-frame sample count") {
  DecodedFrame Input(8000, false, 4096);
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  CHECK(Output.Info.Mpc22Point2);
  CHECK(Output.Info.Frequency == 48000);
  CHECK(Output.SampleCount > 4096);
 }
 SECTION("Null renderer raw output keeps the existing order and rate") {
  Decoder.SetMpc22Point2Output(false);
  DecodedFrame Input(44100, true);
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  CHECK_FALSE(Output.Info.Mpc22Point2);
  CHECK(Output.Info.Frequency == 44100);
  CHECK(reinterpret_cast<const int16_t*>(Output.pData)[0] == 24*1024);
 }
 SECTION("Configured downmix is retained outside the raw transport") {
  REQUIRE(Decoder.SetDownmixChannels(6));
  DecodedFrame Input;
  REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
  CHECK_FALSE(Output.Info.Mpc22Point2);
  CHECK(Output.Info.ChannelCount == 6);
  // Each speaker, including LFE2, top and bottom layers must reach the mix.
  for (int ch = 0; ch < 24; ch++) {
   for (int i = 0; i < 24; i++)
    std::fill_n(reinterpret_cast<float*>(Input.Frame->extended_data[i]), 256, i == ch ? 0.125f : 0.f);
   REQUIRE(Decoder.ConvertFrame(Input.Frame, &Output));
   const auto* PCM = reinterpret_cast<const int16_t*>(Output.pData);
   int Sum = 0;
   for (int out = 0; out < 6; out++) Sum += std::abs(PCM[out]);
   INFO("input speaker " << ch);
   CHECK(Sum > 0);
  }
 }
}

TEST_CASE("MPC spatial renderer auto detection", "[windows][audio][spatial][integration]")
{
 wchar_t Path[32768];
 if (!GetEnvironmentVariableW(L"LIBISDB_TEST_MPC_RENDERER", Path, 32768)) {
  WARN("Set LIBISDB_TEST_MPC_RENDERER to the spatial AX to exercise the actual graph");
  return;
 }
 const HRESULT Com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
 REQUIRE(SUCCEEDED(Com));
 HMODULE Module = LoadLibraryW(Path);
 REQUIRE(Module != nullptr);
 {
  using FactoryProc = HRESULT (STDAPICALLTYPE*)(REFCLSID, REFIID, void**);
  auto Factory = reinterpret_cast<FactoryProc>(GetProcAddress(Module, "DllGetClassObject"));
  REQUIRE(Factory != nullptr);
  const CLSID RendererClass = {0x54c37e17,0xbe59,0x4adb,{0xb3,0x38,0xd2,0xf0,0x4b,0xd2,0xa0,0xa5}};
  LibISDB::COMPointer<IClassFactory> ClassFactory;
  REQUIRE(SUCCEEDED(Factory(RendererClass, IID_PPV_ARGS(ClassFactory.GetPP()))));
  for (int Mode : {0, 1, 2}) {
   const bool Enable = Mode == 0;
   LibISDB::ViewerFilter Viewer;
   LibISDB::ViewerFilter::OpenSettings Settings{};
   Settings.VideoStreamType = LibISDB::STREAM_TYPE_INVALID;
   Settings.EnableMpcSpatialAudio = Enable;
   Settings.UseNullAudioRenderer = Mode == 2;
   REQUIRE(SUCCEEDED(ClassFactory->CreateInstance(nullptr, IID_PPV_ARGS(Settings.AudioRendererFilter.GetPP()))));
   CHECK(LibISDB::DirectShow::MpcSpatialAudio::IsSupported(Settings.AudioRendererFilter.Get()));
   REQUIRE(Viewer.OpenViewer(Settings));
   auto Decoder = Viewer.GetAudioDecoderFilter();
   CHECK(Decoder->GetLatmDownmixChannels() == (Mode != 1 ? 0 : 2));
   CMediaType Type, InputType;
   Type.SetType(&MEDIATYPE_Audio);
   Type.SetSubtype(&LibISDB::DirectShow::MpcSpatialAudio::MediaSubtype);
   Type.SetFormatType(&FORMAT_WaveFormatEx);
   WAVEFORMATEXTENSIBLE W{};
   W.Format = {WAVE_FORMAT_EXTENSIBLE,24,48000,48000*48,48,16,22};
   W.Samples.wValidBitsPerSample = 16;
   W.SubFormat = MEDIASUBTYPE_PCM;
   Type.SetFormat(reinterpret_cast<BYTE*>(&W), sizeof(W));
   CHECK(LibISDB::DirectShow::MpcSpatialAudio::IsMediaType(Type));
   CHECK(Decoder->CheckTransform(&InputType, &Type) == (Enable ? S_OK : VFW_E_TYPE_NOT_ACCEPTED));
   LibISDB::COMPointer<IEnumPins> Pins;
   REQUIRE(SUCCEEDED(Settings.AudioRendererFilter->EnumPins(Pins.GetPP())));
   LibISDB::COMPointer<IPin> Pin;
   REQUIRE(Pins->Next(1, Pin.GetPP(), nullptr) == S_OK);
   CHECK(Pin->QueryAccept(&Type) == S_OK);
   W.dwChannelMask = 3;
   Type.SetFormat(reinterpret_cast<BYTE*>(&W), sizeof(W));
   CHECK_FALSE(LibISDB::DirectShow::MpcSpatialAudio::IsMediaType(Type));
   CHECK(Decoder->CheckTransform(&InputType, &Type) == VFW_E_TYPE_NOT_ACCEPTED);
   Viewer.CloseViewer();
  }
 }
 FreeLibrary(Module);
 CoUninitialize();
}

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/LatmDownmixMatrix.hpp"
#include <fstream>
#include <filesystem>

namespace
{

namespace LatmDownmix = LibISDB::DirectShow::LatmDownmix;

// テスト用のiniファイルを書き出し、スコープを抜けたら消す
class TempPresetFile
{
public:
	explicit TempPresetFile(const char *pText, bool WithBOM = false)
	{
		m_Path = std::filesystem::temp_directory_path()
			/ L"libisdbtest_LatmDownmixPresets.ini";
		std::ofstream File(m_Path, std::ios::binary | std::ios::trunc);
		if (WithBOM)
			File.write("\xEF\xBB\xBF", 3);
		File.write(pText, static_cast<std::streamsize>(std::strlen(pText)));
	}

	~TempPresetFile()
	{
		std::error_code ec;
		std::filesystem::remove(m_Path, ec);
	}

	const wchar_t * Get() const { return m_Path.c_str(); }

private:
	std::filesystem::path m_Path;
};

// 出力チャンネルの並びをチャンネル名で返す
std::vector<std::wstring> OutputChannelNames(const LatmDownmix::Matrix &Matrix)
{
	std::vector<std::wstring> Names;
	for (const auto &Output : Matrix.OutputChannels) {
		const wchar_t *pName = LatmDownmix::NameFromChannel(Output.Channel);
		Names.push_back(pName != nullptr ? pName : L"?");
	}
	return Names;
}

}

TEST_CASE("LATM downmix channel names", "[windows][audio][latm][downmix]")
{
	CHECK(LatmDownmix::ChannelFromName(L"FL") == AV_CHAN_FRONT_LEFT);
	CHECK(LatmDownmix::ChannelFromName(L"LFE2") == AV_CHAN_LOW_FREQUENCY_2);
	CHECK(LatmDownmix::ChannelFromName(L"BFC") == AV_CHAN_BOTTOM_FRONT_CENTER);

	SECTION("Names are matched without regard to case") {
		CHECK(LatmDownmix::ChannelFromName(L"tfl") == AV_CHAN_TOP_FRONT_LEFT);
		CHECK(LatmDownmix::ChannelFromName(L"TfL") == AV_CHAN_TOP_FRONT_LEFT);
	}

	SECTION("Unknown names are rejected") {
		CHECK(LatmDownmix::ChannelFromName(L"") == AV_CHAN_NONE);
		CHECK(LatmDownmix::ChannelFromName(L"FLX") == AV_CHAN_NONE);
		CHECK(LatmDownmix::ChannelFromName(nullptr) == AV_CHAN_NONE);
	}

	SECTION("Every name round trips") {
		for (const wchar_t *pName : {
				L"FL", L"FR", L"FC", L"LFE", L"BL", L"BR", L"FLC", L"FRC",
				L"BC", L"SL", L"SR", L"TC", L"TFL", L"TFC", L"TFR", L"TBL",
				L"TBC", L"TBR", L"LFE2", L"TSL", L"TSR", L"BFL", L"BFC", L"BFR"}) {
			const AVChannel Channel = LatmDownmix::ChannelFromName(pName);
			REQUIRE(Channel != AV_CHAN_NONE);
			CHECK(std::wcscmp(LatmDownmix::NameFromChannel(Channel), pName) == 0);
		}
	}
}

TEST_CASE("LATM downmix builtin presets", "[windows][audio][latm][downmix]")
{
	LatmDownmix::Matrix Matrix;

	SECTION("The output channel count follows the preset name") {
		REQUIRE(LatmDownmix::GetBuiltinPreset(L"7.1ch", &Matrix));
		CHECK(Matrix.OutputChannels.size() == 8);
		CHECK(OutputChannelNames(Matrix) ==
			std::vector<std::wstring>{L"FL", L"FR", L"FC", L"LFE", L"BL", L"BR", L"SL", L"SR"});

		REQUIRE(LatmDownmix::GetBuiltinPreset(L"5.1ch", &Matrix));
		CHECK(Matrix.OutputChannels.size() == 6);
		CHECK(OutputChannelNames(Matrix) ==
			std::vector<std::wstring>{L"FL", L"FR", L"FC", L"LFE", L"BL", L"BR"});

		REQUIRE(LatmDownmix::GetBuiltinPreset(L"2ch", &Matrix));
		CHECK(Matrix.OutputChannels.size() == 2);
		CHECK(OutputChannelNames(Matrix) == std::vector<std::wstring>{L"FL", L"FR"});
	}

	SECTION("Both LFE channels reach the LFE output") {
		REQUIRE(LatmDownmix::GetBuiltinPreset(L"5.1ch", &Matrix));
		const auto &LFE = Matrix.OutputChannels[3];
		REQUIRE(LFE.Channel == AV_CHAN_LOW_FREQUENCY);
		REQUIRE(LFE.Routes.size() == 2);
		CHECK(LFE.Routes[0].InputChannel == AV_CHAN_LOW_FREQUENCY);
		CHECK(LFE.Routes[1].InputChannel == AV_CHAN_LOW_FREQUENCY_2);
	}

	SECTION("An unknown preset name fails") {
		CHECK_FALSE(LatmDownmix::GetBuiltinPreset(L"9.1ch", &Matrix));
	}
}

TEST_CASE("LATM downmix preset file", "[windows][audio][latm][downmix]")
{
	LatmDownmix::Matrix Matrix;

	SECTION("A preset is read from the file") {
		const TempPresetFile File(
			"[Preset:Test2ch]\n"
			"FL=FL:1.0,FC:0.5\n"
			"FR=FR\n");
		REQUIRE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Test2ch", &Matrix));
		REQUIRE(Matrix.OutputChannels.size() == 2);
		REQUIRE(Matrix.OutputChannels[0].Routes.size() == 2);
		CHECK(Matrix.OutputChannels[0].Routes[0].Gain == Approx(1.0f));
		CHECK(Matrix.OutputChannels[0].Routes[1].Gain == Approx(0.5f));
		// ゲインを省略した場合は 1.0
		REQUIRE(Matrix.OutputChannels[1].Routes.size() == 1);
		CHECK(Matrix.OutputChannels[1].Routes[0].Gain == Approx(1.0f));
		// "Gain=" が無ければ既定のヘッドルーム
		CHECK(Matrix.OutputGain == Approx(0.9f));
	}

	SECTION("Gains may be written in decibels") {
		const TempPresetFile File(
			"[Preset:Test2ch]\n"
			"Gain=-6.0206dB\n"
			"FL=FL:-3.0103dB\n"
			"FR=FR:0dB\n");
		REQUIRE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Test2ch", &Matrix));
		CHECK(Matrix.OutputChannels[0].Routes[0].Gain == Approx(0.707107f).epsilon(0.001));
		CHECK(Matrix.OutputChannels[1].Routes[0].Gain == Approx(1.0f).epsilon(0.001));
		CHECK(Matrix.OutputGain == Approx(0.5f).epsilon(0.001));
	}

	SECTION("Comments and a BOM are ignored") {
		const TempPresetFile File(
			"; コメント行\n"
			"[Preset:Test2ch]\n"
			"FL=FL  # 行末のコメント\n"
			"FR=FR\n",
			true);
		REQUIRE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Test2ch", &Matrix));
		CHECK(Matrix.OutputChannels.size() == 2);
	}

	SECTION("Section names are matched without regard to case") {
		const TempPresetFile File(
			"[Preset:MyPreset]\n"
			"FL=FL\n"
			"FR=FR\n");
		CHECK(LatmDownmix::LoadPresetFromFile(File.Get(), L"mypreset", &Matrix));
	}

	SECTION("An incomplete set of output channels is rejected") {
		// 5.1ch とみなされるのに BL/BR が無い
		const TempPresetFile File(
			"[Preset:Broken]\n"
			"FL=FL\n"
			"FR=FR\n"
			"FC=FC\n"
			"LFE=LFE\n");
		CHECK_FALSE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Broken", &Matrix));
	}

	SECTION("Sections that are not presets are ignored") {
		const TempPresetFile File(
			"[Settings]\n"
			"FL=FL\n"
			"FR=FR\n");
		CHECK_FALSE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Settings", &Matrix));
	}

	SECTION("A missing file is not an error for ResolvePreset") {
		const wchar_t *pMissing = L"\\\\?\\X:\\no_such_LatmDownmixPresets.ini";
		CHECK_FALSE(LatmDownmix::LoadPresetFromFile(pMissing, L"5.1ch", &Matrix));
		// 組み込み定義へフォールバックする
		REQUIRE(LatmDownmix::ResolvePreset(pMissing, L"5.1ch", &Matrix));
		CHECK(Matrix.OutputChannels.size() == 6);
	}

	SECTION("A preset built for another channel count is rejected") {
		// 2ch構成のプリセットを5.1chとして使おうとした場合
		const TempPresetFile File(
			"[Preset:5.1ch]\n"
			"FL=FL\n"
			"FR=FR\n");
		LatmDownmix::Matrix Loaded;
		REQUIRE(LatmDownmix::LoadPresetFromFile(File.Get(), L"5.1ch", &Loaded));
		CHECK(Loaded.OutputChannels.size() == 2);
	}

	SECTION("The file takes precedence over the builtin definition") {
		const TempPresetFile File(
			"[Preset:5.1ch]\n"
			"FL=FL\n"
			"FR=FR\n");
		REQUIRE(LatmDownmix::ResolvePreset(File.Get(), L"5.1ch", &Matrix));
		// iniの内容で完全に置き換わるので、2ch構成になる
		CHECK(Matrix.OutputChannels.size() == 2);
	}
}

TEST_CASE("LATM downmix output", "[windows][audio][latm][downmix]")
{
	LibISDB::DirectShow::AACDecoder_LATM Decoder;
	REQUIRE(Decoder.Open());
	LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;

	// 合成できるのはステレオのLATMフレームまでだが、ダウンミックスの
	// 経路そのもの (出力ch数・チャンネルマップ・無音でないこと) は確認できる
	const auto Frame = MakeSilentLOASFrame(3, 2);
	const auto Decode = [&]() {
		std::size_t Size = Frame.size();
		return Decoder.Decode(Frame.data(), &Size, &Info) && (Size == Frame.size());
	};

	SECTION("Only the supported channel counts are accepted") {
		CHECK(Decoder.SetDownmixChannels(0));
		CHECK(Decoder.SetDownmixChannels(2));
		CHECK(Decoder.SetDownmixChannels(6));
		CHECK(Decoder.SetDownmixChannels(8));
		CHECK_FALSE(Decoder.SetDownmixChannels(1));
		CHECK_FALSE(Decoder.SetDownmixChannels(3));
		CHECK_FALSE(Decoder.SetDownmixChannels(24));
	}

	SECTION("The output channel count follows the setting") {
		for (const int Channels : {2, 6, 8, 2, 0}) {
			REQUIRE(Decoder.SetDownmixChannels(Channels));
			REQUIRE(Decode());
			// 0 を指定した場合は入力のチャンネル数のまま
			CHECK(Info.Info.ChannelCount == ((Channels != 0) ? Channels : 2));
			CHECK(Info.Info.OriginalChannelCount == 2);
			CHECK(Info.SampleCount == 1024);
		}
	}

	SECTION("The channel map matches the downmixed layout") {
		int Map[6];
		REQUIRE(Decoder.SetDownmixChannels(6));
		REQUIRE(Decoder.GetChannelMap(6, Map));
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_FL] == 0);
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_FR] == 1);
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_FC] == 2);
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_LFE] == 3);
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_BL] == 4);
		CHECK(Map[LibISDB::DirectShow::AudioDecoder::CHANNEL_6_BR] == 5);
	}

	SECTION("A preset from a file is used") {
		const TempPresetFile File(
			"[Preset:2ch]\n"
			"Gain=1.0\n"
			"FL=FL\n"
			"FR=FR\n");
		REQUIRE(Decoder.SetDownmixChannels(2));
		REQUIRE(Decoder.SetDownmixPreset(File.Get(), nullptr));
		REQUIRE(Decode());
		CHECK(Info.Info.ChannelCount == 2);
	}

	SECTION("A preset naming the wrong channel count falls back") {
		// 2ch用の定義しかないiniを6chで使う -> 組み込みの5.1chに戻る
		const TempPresetFile File(
			"[Preset:5.1ch]\n"
			"FL=FL\n"
			"FR=FR\n");
		REQUIRE(Decoder.SetDownmixChannels(6));
		REQUIRE(Decoder.SetDownmixPreset(File.Get(), nullptr));
		REQUIRE(Decode());
		CHECK(Info.Info.ChannelCount == 6);
	}
}

TEST_CASE("LATM downmix preset changes apply during playback", "[windows][audio][latm][downmix]")
{
	SpatialTestDecoder Decoder;
	REQUIRE(Decoder.Open());
	REQUIRE(Decoder.SetDownmixChannels(2));

	// L = 0.5, R = 0.25 の一定値のステレオフレーム
	AVFrame *pFrame = av_frame_alloc();
	REQUIRE(pFrame != nullptr);
	const AVChannelLayout Stereo = AV_CHANNEL_LAYOUT_STEREO;
	REQUIRE(av_channel_layout_copy(&pFrame->ch_layout, &Stereo) == 0);
	pFrame->format = AV_SAMPLE_FMT_FLTP;
	pFrame->sample_rate = 48000;
	pFrame->nb_samples = 256;
	REQUIRE(av_frame_get_buffer(pFrame, 0) == 0);
	std::fill_n(reinterpret_cast<float *>(pFrame->extended_data[0]), 256, 0.5f);
	std::fill_n(reinterpret_cast<float *>(pFrame->extended_data[1]), 256, 0.25f);

	const auto Convert = [&]() {
		LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
		REQUIRE(Decoder.ConvertFrame(pFrame, &Info));
		REQUIRE(Info.Info.ChannelCount == 2);
		REQUIRE(Info.SampleCount > 0);
		const int16_t *pPCM = reinterpret_cast<const int16_t *>(Info.pData);
		// 変換開始直後を避けて、最後のサンプルを見る
		const size_t Last = (Info.SampleCount - 1) * 2;
		return std::make_pair(int(pPCM[Last]), int(pPCM[Last + 1]));
	};

	{
		const TempPresetFile File(
			"[Preset:2ch]\n"
			"Gain=1.0\n"
			"FL=FL\n"
			"FR=FR\n");
		REQUIRE(Decoder.SetDownmixPreset(File.Get(), nullptr));
		const auto [L, R] = Convert();
		CHECK(std::abs(L - 16384) <= 2);
		CHECK(std::abs(R - 8192) <= 2);
	}

	{
		// 再生中に左右を入れ替えるプリセットへ変更する
		const TempPresetFile File(
			"[Preset:2ch]\n"
			"Gain=1.0\n"
			"FL=FR\n"
			"FR=FL\n");
		REQUIRE(Decoder.SetDownmixPreset(File.Get(), nullptr));
		const auto [L, R] = Convert();
		CHECK(std::abs(L - 8192) <= 2);
		CHECK(std::abs(R - 16384) <= 2);
	}

	av_frame_free(&pFrame);
}

TEST_CASE("LATM marks the frame after a decode error as a discontinuity", "[windows][audio][latm]")
{
	LibISDB::DirectShow::AACDecoder_LATM Decoder;
	REQUIRE(Decoder.Open());
	LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;

	const auto Good = MakeSilentLOASFrame();
	// 正しい LOAS ヘッダだが、中身は前回の設定を使う指定のあと長さ情報が途切れている
	const std::vector<std::uint8_t> Broken = {0x56, 0xE0, 0x08, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

	const auto DecodeGood = [&]() {
		std::size_t Size = Good.size();
		REQUIRE(Decoder.Decode(Good.data(), &Size, &Info));
		REQUIRE(Size == Good.size());
		return Info.Discontinuity;
	};

	CHECK_FALSE(DecodeGood());
	CHECK_FALSE(DecodeGood());

	std::size_t Size = Broken.size();
	CHECK_FALSE(Decoder.Decode(Broken.data(), &Size, &Info));
	CHECK(Size == Broken.size());

	CHECK(DecodeGood());
	CHECK_FALSE(DecodeGood());
}

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AACDecoder_FFmpeg.hpp"

namespace
{

// 無音の AAC LC の ADTS フレームを作る。
// Front / Back はそれぞれ前方・後方の要素が CPE かどうかの並び。
// ChannelConfig が 0 なら先頭の PCE (program_config_element) でチャンネル構成を示し、
// 0 以外ならその channel_configuration とする (要素の並びは規格の構成と合わせること)
std::vector<std::uint8_t> MakeSilentADTSFrame(
	std::initializer_list<bool> Front, std::initializer_list<bool> Back,
	unsigned int ChannelConfig = 0)
{
	std::vector<std::uint8_t> Payload;
	unsigned int BitPos = 0;
	const auto Bits = [&](unsigned int Value, unsigned int Count) {
		for (unsigned int i = Count; i > 0; i--) {
			if (BitPos % 8 == 0)
				Payload.push_back(0);
			Payload.back() |= ((Value >> (i - 1)) & 1) << (7 - BitPos % 8);
			BitPos++;
		}
	};
	const auto ICSInfo = [&]() {
		Bits(0, 1); // ics_reserved_bit
		Bits(0, 2); // ONLY_LONG_SEQUENCE
		Bits(0, 1); // window_shape
		Bits(0, 6); // max_sfb: no spectral bands
		Bits(0, 1); // predictor_data_present
	};
	const auto SCE = [&](unsigned int Tag) {
		Bits(0, 3); // ID_SCE
		Bits(Tag, 4);
		Bits(100, 8); // global_gain
		ICSInfo();
		Bits(0, 3); // pulse, TNS and gain control flags
	};
	const auto CPE = [&](unsigned int Tag) {
		Bits(1, 3); // ID_CPE
		Bits(Tag, 4);
		Bits(1, 1); // common_window
		ICSInfo();
		Bits(0, 2); // ms_mask_present
		for (int ch = 0; ch < 2; ch++) {
			Bits(100, 8); // global_gain
			Bits(0, 3); // pulse, TNS and gain control flags
		}
	};

	// 要素ごとに、SCE と CPE で別々に element_instance_tag を振る
	struct Element { bool IsCPE; unsigned int Tag; };
	std::vector<Element> FrontElements, BackElements;
	unsigned int SCETag = 0, CPETag = 0;
	for (const bool IsCPE : Front)
		FrontElements.push_back({IsCPE, IsCPE ? CPETag++ : SCETag++});
	for (const bool IsCPE : Back)
		BackElements.push_back({IsCPE, IsCPE ? CPETag++ : SCETag++});

	if (ChannelConfig == 0) {
		Bits(5, 3); // ID_PCE
		Bits(0, 4); // element_instance_tag
		Bits(1, 2); // object_type: AAC LC
		Bits(3, 4); // sampling_frequency_index: 48kHz
		Bits(static_cast<unsigned int>(FrontElements.size()), 4);
		Bits(0, 4); // num_side_channel_elements
		Bits(static_cast<unsigned int>(BackElements.size()), 4);
		Bits(0, 2); // num_lfe_channel_elements
		Bits(0, 3); // num_assoc_data_elements
		Bits(0, 4); // num_valid_cc_elements
		Bits(0, 3); // mono / stereo / matrix mixdown present
		for (const Element &e : FrontElements) {
			Bits(e.IsCPE, 1);
			Bits(e.Tag, 4);
		}
		for (const Element &e : BackElements) {
			Bits(e.IsCPE, 1);
			Bits(e.Tag, 4);
		}
		while (BitPos % 8 != 0) // byte_alignment
			Bits(0, 1);
		Bits(0, 8); // comment_field_bytes
	}

	for (const Element &e : FrontElements)
		e.IsCPE ? CPE(e.Tag) : SCE(e.Tag);
	for (const Element &e : BackElements)
		e.IsCPE ? CPE(e.Tag) : SCE(e.Tag);
	Bits(7, 3); // ID_END

	const unsigned int FrameLength = 7 + static_cast<unsigned int>(Payload.size());
	std::vector<std::uint8_t> Frame = {
		0xFF,
		0xF1,                                          // MPEG-4, layer 0, no CRC
		static_cast<std::uint8_t>((1 << 6) | (3 << 2) | (ChannelConfig >> 2)), // LC, 48kHz
		static_cast<std::uint8_t>(((ChannelConfig & 3) << 6) | (FrameLength >> 11)),
		static_cast<std::uint8_t>(FrameLength >> 3),
		static_cast<std::uint8_t>(((FrameLength & 7) << 5) | 0x1F), // buffer fullness 0x7FF
		0xFC,
	};
	Frame.insert(Frame.end(), Payload.begin(), Payload.end());
	return Frame;
}

}

TEST_CASE("FFmpeg AAC 3 to 5 channel output is converted to 5.1ch", "[windows][audio][aac][ffmpeg]")
{
	struct LayoutCase {
		const char *pName;
		std::vector<std::uint8_t> Frame;
		int Channels;
	};
	const LayoutCase Cases[] = {
		{"3/0", MakeSilentADTSFrame({false, true}, {}),      3}, // C, L/R
		{"2/1", MakeSilentADTSFrame({true},        {false}), 3}, // L/R, S
		{"3/1", MakeSilentADTSFrame({false, true}, {false}), 4}, // C, L/R, S
		{"3/2", MakeSilentADTSFrame({false, true}, {true}),  5}, // C, L/R, LS/RS
	};

	for (const LayoutCase &Case : Cases) {
		INFO(Case.pName);

		LibISDB::DirectShow::AACDecoder_FFmpeg Decoder;
		REQUIRE(Decoder.Open());

		const auto &Frame = Case.Frame;
		std::vector<std::uint8_t> Input;
		for (int i = 0; i < 3; i++)
			Input.insert(Input.end(), Frame.begin(), Frame.end());

		LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
		bool Decoded = false;
		std::size_t Pos = 0;
		while (!Decoded && (Pos < Input.size())) {
			std::size_t Size = Input.size() - Pos;
			Decoded = Decoder.Decode(Input.data() + Pos, &Size, &Info);
			REQUIRE(Size > 0);
			Pos += Size;
		}
		REQUIRE(Decoded);

		CHECK(Info.Info.ChannelCount == 6);
		CHECK(Info.Info.OriginalChannelCount == Case.Channels);
		CHECK(Info.Info.Frequency == 48000);
		REQUIRE(Info.SampleCount == 1024);

		const int16_t *pPCM = reinterpret_cast<const int16_t *>(Info.pData);
		CHECK(std::all_of(pPCM, pPCM + Info.SampleCount * 6, [](int16_t s) { return s == 0; }));
	}
}

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AACDecoder_FAAD2.hpp"
#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AACDecoder_FDK.hpp"

TEST_CASE("ADTS channel configurations 3 to 5 reach the decoders", "[windows][audio][aac][adts]")
{
	SECTION("The parser accepts 3/0, 3/1 and 3/2 and still rejects 7") {
		for (const unsigned int Config : {3U, 4U, 5U, 7U}) {
			INFO("channel_configuration " << Config);
			// 7 の要素の並びは使わないので、中身は 5 と同じでよい
			const auto Frame = (Config == 3) ? MakeSilentADTSFrame({false, true}, {}, 3)
			                 : (Config == 4) ? MakeSilentADTSFrame({false, true}, {false}, 4)
			                 : MakeSilentADTSFrame({false, true}, {true}, Config);
			std::vector<std::uint8_t> Input(Frame);
			Input.insert(Input.end(), Frame.begin(), Frame.end());

			LibISDB::ADTSParser Parser(nullptr);
			LibISDB::ADTSFrame *pFrame = nullptr;
			std::size_t Size = Input.size();
			const bool Stored = Parser.StoreES(Input.data(), &Size, &pFrame);
			if (Config == 7) {
				CHECK_FALSE(Stored);
			} else {
				REQUIRE(Stored);
				REQUIRE(pFrame != nullptr);
				CHECK(pFrame->GetChannelConfig() == Config);
			}
		}
	}

	struct LayoutCase {
		const char *pName;
		std::vector<std::uint8_t> Frame;
		int Channels;
	};
	const LayoutCase Cases[] = {
		{"3/0", MakeSilentADTSFrame({false, true}, {},      3), 3},
		{"3/1", MakeSilentADTSFrame({false, true}, {false}, 4), 4},
		{"3/2", MakeSilentADTSFrame({false, true}, {true},  5), 5},
	};

	const auto CheckDecoder = [&](LibISDB::DirectShow::AudioDecoder &Decoder, const LayoutCase &Case) {
		REQUIRE(Decoder.Open());

		std::vector<std::uint8_t> Input;
		for (int i = 0; i < 3; i++)
			Input.insert(Input.end(), Case.Frame.begin(), Case.Frame.end());

		LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
		bool Decoded = false;
		std::size_t Pos = 0;
		while (!Decoded && (Pos < Input.size())) {
			std::size_t Size = Input.size() - Pos;
			Decoded = Decoder.Decode(Input.data() + Pos, &Size, &Info);
			REQUIRE(Size > 0);
			Pos += Size;
		}
		REQUIRE(Decoded);

		CHECK(Info.Info.ChannelCount == 6);
		CHECK(Info.Info.OriginalChannelCount == Case.Channels);
		REQUIRE(Info.SampleCount > 0);
		const int16_t *pPCM = reinterpret_cast<const int16_t *>(Info.pData);
		CHECK(std::all_of(pPCM, pPCM + Info.SampleCount * 6, [](int16_t s) { return s == 0; }));
	};

	for (const LayoutCase &Case : Cases) {
		INFO(Case.pName);
		SECTION(std::string("FAAD2 ") + Case.pName) {
			LibISDB::DirectShow::AACDecoder_FAAD2 Decoder;
			CheckDecoder(Decoder, Case);
		}
		SECTION(std::string("FFmpeg ") + Case.pName) {
			LibISDB::DirectShow::AACDecoder_FFmpeg Decoder;
			CheckDecoder(Decoder, Case);
		}
#ifdef LIBISDB_HAS_FDK_AAC
		SECTION(std::string("FDK ") + Case.pName) {
			LibISDB::DirectShow::AACDecoder_FDK Decoder;
			CheckDecoder(Decoder, Case);
		}
#endif
	}
}

#ifdef LIBISDB_HAS_FDK_AAC

TEST_CASE("FDK AAC 3 to 5 channel output is expanded to the 6ch layout", "[windows][audio][aac][fdk]")
{
	using LibISDB::DirectShow::AACDecoder_FDK;
	using LibISDB::DirectShow::AudioDecoder;

	// FDK_audio.h の AUDIO_CHANNEL_TYPE
	constexpr int Front = 1, Side = 2, Back = 3, LFE = 4, FrontTop = 0x11;

	AACDecoder_FDK Decoder;
	int ChannelMap[6];
	REQUIRE(Decoder.GetChannelMap(6, ChannelMap));
	const int OutFL  = ChannelMap[AudioDecoder::CHANNEL_6_FL];
	const int OutFR  = ChannelMap[AudioDecoder::CHANNEL_6_FR];
	const int OutFC  = ChannelMap[AudioDecoder::CHANNEL_6_FC];
	const int OutLFE = ChannelMap[AudioDecoder::CHANNEL_6_LFE];
	const int OutBL  = ChannelMap[AudioDecoder::CHANNEL_6_BL];
	const int OutBR  = ChannelMap[AudioDecoder::CHANNEL_6_BR];

	SECTION("ARIB 2/1 (aacdecoder_lib.h example)") {
		const int Types[] = {Front, Front, Back};
		const uint8_t Indices[] = {0, 1, 0};
		const int16_t Src[] = {100, 200, 10000};
		int16_t Dst[6];
		REQUIRE(AACDecoder_FDK::ExpandTo6Channels(Src, 3, Types, Indices, 1, Dst));
		CHECK(Dst[OutFL] == 100);
		CHECK(Dst[OutFR] == 200);
		CHECK(Dst[OutBL] == 7070);
		CHECK(Dst[OutBR] == 7070);
		CHECK(Dst[OutFC] == 0);
		CHECK(Dst[OutLFE] == 0);
	}

	SECTION("3/2 in WAV order") {
		const int Types[] = {Front, Front, Front, Back, Back};
		const uint8_t Indices[] = {1, 2, 0, 0, 1};
		const int16_t Src[] = {1, 2, 3, 4, 5, -1, -2, -3, -4, -5};
		int16_t Dst[12];
		REQUIRE(AACDecoder_FDK::ExpandTo6Channels(Src, 5, Types, Indices, 2, Dst));
		for (int i = 0; i < 2; i++) {
			const int Sign = (i == 0) ? 1 : -1;
			const int16_t *p = Dst + i * 6;
			CHECK(p[OutFL] == 1 * Sign);
			CHECK(p[OutFR] == 2 * Sign);
			CHECK(p[OutFC] == 3 * Sign);
			CHECK(p[OutBL] == 4 * Sign);
			CHECK(p[OutBR] == 5 * Sign);
			CHECK(p[OutLFE] == 0);
		}
	}

	SECTION("3/0 and side surrounds") {
		const int Types[] = {Front, Front, Front, Side, Side};
		const uint8_t Indices[] = {1, 2, 0, 0, 1};
		const int16_t Src[] = {1, 2, 3, 4, 5};
		int16_t Dst[6];
		REQUIRE(AACDecoder_FDK::ExpandTo6Channels(Src, 3, Types, Indices, 1, Dst));
		CHECK(Dst[OutFL] == 1);
		CHECK(Dst[OutFR] == 2);
		CHECK(Dst[OutFC] == 3);
		CHECK(Dst[OutBL] == 0);
		REQUIRE(AACDecoder_FDK::ExpandTo6Channels(Src, 5, Types, Indices, 1, Dst));
		CHECK(Dst[OutBL] == 4);
		CHECK(Dst[OutBR] == 5);
	}

	SECTION("2/0 + LFE") {
		const int Types[] = {Front, Front, LFE};
		const uint8_t Indices[] = {0, 1, 0};
		const int16_t Src[] = {7, 8, 9};
		int16_t Dst[6];
		REQUIRE(AACDecoder_FDK::ExpandTo6Channels(Src, 3, Types, Indices, 1, Dst));
		CHECK(Dst[OutFL] == 7);
		CHECK(Dst[OutFR] == 8);
		CHECK(Dst[OutLFE] == 9);
		CHECK(Dst[OutFC] == 0);
	}

	SECTION("Layouts that don't fit are rejected") {
		const int16_t Src[5] = {};
		int16_t Dst[6];
		const int TopTypes[] = {Front, Front, FrontTop};
		const int SideAndBack[] = {Front, Front, Side, Back};
		const int DuplicateTypes[] = {Front, Front, Front};
		const uint8_t Indices3[] = {0, 1, 0};
		const uint8_t Indices4[] = {0, 1, 0, 0};
		const uint8_t DuplicateIndices[] = {0, 0, 1};
		CHECK_FALSE(AACDecoder_FDK::ExpandTo6Channels(Src, 3, TopTypes, Indices3, 1, Dst));
		CHECK_FALSE(AACDecoder_FDK::ExpandTo6Channels(Src, 4, SideAndBack, Indices4, 1, Dst));
		CHECK_FALSE(AACDecoder_FDK::ExpandTo6Channels(Src, 3, DuplicateTypes, DuplicateIndices, 1, Dst));
	}
}

#endif // LIBISDB_HAS_FDK_AAC

TEST_CASE("LATM downmix presets reject non-finite gains", "[windows][audio][latm][downmix]")
{
	const TempPresetFile File(
		"[Preset:Test2ch]\n"
		"Gain=nan\n"
		"FL=FL:inf,FR:0.5\n"
		"FR=FR:1e999,FL:-6dB\n");

	LatmDownmix::Matrix Matrix;
	REQUIRE(LatmDownmix::LoadPresetFromFile(File.Get(), L"Test2ch", &Matrix));
	REQUIRE(Matrix.OutputChannels.size() == 2);

	// 不正な Gain= は無視され、既定値のまま
	CHECK(Matrix.OutputGain == 0.9f);

	// inf / 1e999 の経路は捨てられ、正しい経路だけが残る
	const auto &FL = Matrix.OutputChannels[0].Routes;
	REQUIRE(FL.size() == 1);
	CHECK(FL[0].InputChannel == AV_CHAN_FRONT_RIGHT);
	CHECK(FL[0].Gain == 0.5f);

	const auto &FR = Matrix.OutputChannels[1].Routes;
	REQUIRE(FR.size() == 1);
	CHECK(FR[0].InputChannel == AV_CHAN_FRONT_LEFT);
	CHECK(std::abs(FR[0].Gain - 0.501187f) < 0.0001f);
}

#endif


#ifdef LIBISDB_WINDOWS

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AC3Decoder.hpp"
#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/MPEGAudioDecoder.hpp"

TEST_CASE("AC3 output channels follow the layout a52 actually produced", "[audio][ac3]")
{
	using LibISDB::DirectShow::AC3Decoder;
	using LibISDB::DirectShow::AudioDecoder;

	const auto Map = [](int Flags) {
		int Channels[6] = {-1, -1, -1, -1, -1, -1};
		const int Count = AC3Decoder::GetA52OutputChannelMap(Flags, Channels);
		return std::vector<int>(Channels, Channels + Count);
	};

	// 6ch バッファでの位置は GetChannelMap() と一致していなければならない
	AC3Decoder Decoder;
	int ChannelMap[6];
	REQUIRE(Decoder.GetChannelMap(6, ChannelMap));
	const int LFE = ChannelMap[AudioDecoder::CHANNEL_6_LFE];
	const int L   = ChannelMap[AudioDecoder::CHANNEL_6_FL];
	const int C   = ChannelMap[AudioDecoder::CHANNEL_6_FC];
	const int R   = ChannelMap[AudioDecoder::CHANNEL_6_FR];
	const int LS  = ChannelMap[AudioDecoder::CHANNEL_6_BL];
	const int RS  = ChannelMap[AudioDecoder::CHANNEL_6_BR];

	CHECK(Map(A52_3F2R | A52_LFE) == std::vector<int>{LFE, L, C, R, LS, RS});
	CHECK(Map(A52_3F2R) == std::vector<int>{L, C, R, LS, RS});
	// a52 は 3F2R を要求されても 3/0・2/2・2/0+LFE をそのまま返す
	CHECK(Map(A52_3F) == std::vector<int>{L, C, R});
	CHECK(Map(A52_2F2R) == std::vector<int>{L, R, LS, RS});
	CHECK(Map(A52_STEREO | A52_LFE) == std::vector<int>{LFE, L, R});
	CHECK(Map(A52_DOLBY | A52_LFE) == std::vector<int>{LFE, L, R});
	CHECK(Map(A52_MONO | A52_LFE) == std::vector<int>{LFE, C});
	CHECK(Map(A52_CHANNEL_MASK).empty());
}

TEST_CASE("MPEG audio decodes frames split across input buffers", "[audio][mpeg]")
{
	// MPEG-1 Layer II, 192kbps, 48kHz, stereo, no CRC: 144 * 192000 / 48000 = 576 bytes.
	// ビット割り当てがすべて 0 なので無音のフレームになる
	constexpr size_t FrameSize = 576;
	constexpr int FrameCount = 6;
	std::vector<std::uint8_t> Stream(FrameSize * FrameCount, 0);
	for (int i = 0; i < FrameCount; i++) {
		std::uint8_t *p = &Stream[i * FrameSize];
		p[0] = 0xFF;
		p[1] = 0xFD;
		p[2] = 0xA4;
		p[3] = 0x00;
	}

	LibISDB::DirectShow::MPEGAudioDecoder Decoder;
	REQUIRE(Decoder.Open());

	// フレーム境界と揃わない大きさで渡し、デコーダ内の残りデータの詰め直しを通す
	constexpr size_t ChunkSize = 700;
	int Decoded = 0;
	bool AllSilent = true;

	for (size_t ChunkPos = 0; ChunkPos < Stream.size(); ChunkPos += ChunkSize) {
		const size_t ChunkEnd = std::min(ChunkPos + ChunkSize, Stream.size());
		size_t Pos = ChunkPos;

		while (Pos < ChunkEnd) {
			const size_t Remain = ChunkEnd - Pos;
			size_t Size = Remain;
			LibISDB::DirectShow::AudioDecoder::DecodeFrameInfo Info;
			if (!Decoder.Decode(&Stream[Pos], &Size, &Info)) {
				REQUIRE(Size < Remain);
				Pos += Size;
				continue;
			}
			Pos += Size;
			if (Info.SampleCount == 0)
				continue;

			Decoded++;
			CHECK(Info.SampleCount == 1152);
			CHECK(Info.Info.Frequency == 48000);
			CHECK(Info.Info.ChannelCount == 2);
			const std::int16_t *pPCM = reinterpret_cast<const std::int16_t *>(Info.pData);
			for (size_t i = 0; i < Info.SampleCount * 2; i++) {
				if (pPCM[i] != 0)
					AllSilent = false;
			}
		}
	}

	// libmad は次のフレームのヘッダが見えるまでフレームを確定しないので、最後の 1 つは出ない
	CHECK(Decoded >= FrameCount - 2);
	CHECK(AllSilent);
}

#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AACDecoder_FAAD2.hpp"
#include "../LibISDB/Windows/Viewer/DirectShow/AudioDecoders/AudioDecoderFilter.hpp"

TEST_CASE("FAAD2 3 to 5 channel output is expanded to the 6ch layout", "[audio][aac]")
{
	using LibISDB::DirectShow::AACDecoder_FAAD2;
	using LibISDB::DirectShow::AudioDecoder;

	// neaacdec.h のチャンネル位置
	constexpr uint8_t FC = 1, FL = 2, FR = 3, SL = 4, SR = 5, BL = 6, BR = 7, BC = 8, LFE = 9;

	// 6ch バッファでの位置は GetChannelMap(6) と一致していなければならない
	AACDecoder_FAAD2 Decoder;
	int ChannelMap[6];
	REQUIRE(Decoder.GetChannelMap(6, ChannelMap));
	const int OutFL  = ChannelMap[AudioDecoder::CHANNEL_6_FL];
	const int OutFR  = ChannelMap[AudioDecoder::CHANNEL_6_FR];
	const int OutFC  = ChannelMap[AudioDecoder::CHANNEL_6_FC];
	const int OutLFE = ChannelMap[AudioDecoder::CHANNEL_6_LFE];
	const int OutBL  = ChannelMap[AudioDecoder::CHANNEL_6_BL];
	const int OutBR  = ChannelMap[AudioDecoder::CHANNEL_6_BR];

	SECTION("3/0") {
		const uint8_t Positions[] = {FC, FL, FR};
		const int16_t Src[] = {100, 200, 300, -100, -200, -300};
		int16_t Dst[12];
		REQUIRE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 3, Positions, 2, Dst));
		for (int i = 0; i < 2; i++) {
			const int Sign = (i == 0) ? 1 : -1;
			const int16_t *p = Dst + i * 6;
			CHECK(p[OutFC] == 100 * Sign);
			CHECK(p[OutFL] == 200 * Sign);
			CHECK(p[OutFR] == 300 * Sign);
			CHECK(p[OutBL] == 0);
			CHECK(p[OutBR] == 0);
			CHECK(p[OutLFE] == 0);
		}
	}

	SECTION("3/1 splits the back center into both surrounds at -3dB") {
		const uint8_t Positions[] = {FC, FL, FR, BC};
		const int16_t Src[] = {1, 2, 3, 10000};
		int16_t Dst[6];
		REQUIRE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 4, Positions, 1, Dst));
		CHECK(Dst[OutFC] == 1);
		CHECK(Dst[OutFL] == 2);
		CHECK(Dst[OutFR] == 3);
		CHECK(Dst[OutBL] == 7070);
		CHECK(Dst[OutBR] == 7070);
		CHECK(Dst[OutLFE] == 0);
	}

	SECTION("3/2 with side or back surrounds") {
		const int16_t Src[] = {1, 2, 3, 4, 5};
		const uint8_t SidePositions[] = {FC, FL, FR, SL, SR};
		const uint8_t BackPositions[] = {FC, FL, FR, BL, BR};
		for (const uint8_t *Positions : {SidePositions, BackPositions}) {
			int16_t Dst[6];
			REQUIRE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 5, Positions, 1, Dst));
			CHECK(Dst[OutFC] == 1);
			CHECK(Dst[OutFL] == 2);
			CHECK(Dst[OutFR] == 3);
			CHECK(Dst[OutBL] == 4);
			CHECK(Dst[OutBR] == 5);
			CHECK(Dst[OutLFE] == 0);
		}
	}

	SECTION("2/0 + LFE") {
		const uint8_t Positions[] = {FL, FR, LFE};
		const int16_t Src[] = {7, 8, 9};
		int16_t Dst[6];
		REQUIRE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 3, Positions, 1, Dst));
		CHECK(Dst[OutFL] == 7);
		CHECK(Dst[OutFR] == 8);
		CHECK(Dst[OutLFE] == 9);
		CHECK(Dst[OutFC] == 0);
		CHECK(Dst[OutBL] == 0);
		CHECK(Dst[OutBR] == 0);
	}

	SECTION("unknown or duplicate positions are rejected") {
		const int16_t Src[] = {0, 0, 0};
		int16_t Dst[6];
		const uint8_t Unknown[] = {FC, FL, 0};
		const uint8_t Duplicate[] = {FL, FL, FR};
		CHECK_FALSE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 3, Unknown, 1, Dst));
		CHECK_FALSE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 3, Duplicate, 1, Dst));
		CHECK_FALSE(AACDecoder_FAAD2::ExpandTo6Channels(Src, 7, Unknown, 1, Dst));
	}
}

TEST_CASE("Audio gain control saturates instead of overflowing", "[audio][gain]")
{
	using LibISDB::DirectShow::AudioDecoderFilter;

	SECTION("ordinary gains scale the samples") {
		int16_t Buffer[] = {1000, -1000, 0};
		AudioDecoderFilter::GainControl(Buffer, 3, 0.5f);
		CHECK(Buffer[0] == 500);
		CHECK(Buffer[1] == -500);
		CHECK(Buffer[2] == 0);
	}

	SECTION("gains above 16x clip at full scale") {
		// 32767 * (20 * 0x1000) は int の範囲を超える
		int16_t Buffer[] = {32767, -32768, 1000, -1000};
		AudioDecoderFilter::GainControl(Buffer, 4, 20.0f);
		CHECK(Buffer[0] == 32767);
		CHECK(Buffer[1] == -32768);
		CHECK(Buffer[2] == 20000);
		CHECK(Buffer[3] == -20000);
	}

	SECTION("extreme gains stay saturated") {
		int16_t Buffer[] = {1, -1};
		AudioDecoderFilter::GainControl(Buffer, 2, 1.0e30f);
		CHECK(Buffer[0] == 32767);
		CHECK(Buffer[1] == -32768);

		int16_t Negative[] = {1, -1};
		AudioDecoderFilter::GainControl(Negative, 2, -1.0e30f);
		CHECK(Negative[0] == -32768);
		CHECK(Negative[1] == 32767);
	}
}

#include "../LibISDB/Windows/Viewer/DirectShow/VideoRenderers/VideoRenderer.hpp"

TEST_CASE("Video renderer is removed from the graph when Initialize fails", "[windows][video][renderer]")
{
	using LibISDB::DirectShow::VideoRenderer;

	const HRESULT hrCOM = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	REQUIRE(SUCCEEDED(hrCOM));

	const auto CountFilters = [](IGraphBuilder *pGraph) {
		int Count = 0;
		LibISDB::COMPointer<IEnumFilters> EnumFilters;
		if (SUCCEEDED(pGraph->EnumFilters(EnumFilters.GetPP()))) {
			IBaseFilter *pFilter;
			while (EnumFilters->Next(1, &pFilter, nullptr) == S_OK) {
				pFilter->Release();
				Count++;
			}
		}
		return Count;
	};

	struct RendererCase {
		VideoRenderer::RendererType Type;
		CLSID clsid;
		const char *pName;
	};
	const RendererCase Cases[] = {
		// AddFilter() 後の失敗を RendererGraphGuard で戻す
		{VideoRenderer::RendererType::VMR9, CLSID_VideoMixingRenderer9, "VMR9"},
		// AddFilter() 後の失敗を OnError で戻す
		{VideoRenderer::RendererType::EVR,  CLSID_EnhancedVideoRenderer, "EVR"},
	};

	// EVR は子ウィンドウを作るので、親になる (非表示の) ウィンドウが必要
	const HWND hwndRender = ::CreateWindowExW(
		0, L"STATIC", L"libisdbtest", WS_OVERLAPPEDWINDOW, 0, 0, 320, 240,
		nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr);
	REQUIRE(hwndRender != nullptr);

	for (const RendererCase &Case : Cases) {
		INFO(Case.pName);

		LibISDB::COMPointer<IBaseFilter> Probe;
		if (FAILED(::CoCreateInstance(Case.clsid, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(Probe.GetPP())))) {
			WARN(Case.pName << " is not available on this system");
			continue;
		}
		Probe.Release();

		LibISDB::COMPointer<IGraphBuilder> Graph;
		REQUIRE(SUCCEEDED(::CoCreateInstance(
			CLSID_FilterGraph, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(Graph.GetPP()))));

		{
			std::unique_ptr<VideoRenderer> Renderer(VideoRenderer::CreateRenderer(Case.Type));
			REQUIRE(Renderer);
			// 入力ピンが無いので、レンダラをグラフに追加した後の RenderEx() で失敗する
			CHECK_FALSE(Renderer->Initialize(Graph.Get(), nullptr, hwndRender, hwndRender));
			CHECK(Renderer->GetRendererFilter() == nullptr);
		}

		CHECK(CountFilters(Graph.Get()) == 0);
	}

	::DestroyWindow(hwndRender);
	::CoUninitialize();
}

#endif


#ifdef LIBISDB_TEST_WMAIN

static char * ConvertArg(const wchar_t *arg)
{
	size_t max_length = std::wcslen(arg) * MB_CUR_MAX + 1;
	char *mbs = new char[max_length];

#ifdef _MSC_VER
	size_t dest_length;
	::wcstombs_s(&dest_length, mbs, max_length, arg, max_length);
#else
	std::wcstombs(mbs, arg, max_length);
#endif

	return mbs;
}

static char ** ConvertArgs(int argc, wchar_t **argv)
{
	char **args = new char *[argc + 1];

	for (int i = 0; i < argc; i++) {
		args[i] = ConvertArg(argv[i]);
	}

	args[argc] = nullptr;

	return args;
}

static void FreeArgs(int argc, char **argv)
{
	for (int i = 0; i < argc; i++)
		delete [] argv[i];
	delete [] argv;
}

int wmain(int argc, wchar_t **argv)
{
	std::setlocale(LC_ALL, "");
	char **args = ConvertArgs(argc, argv);
	int result = Catch::Session().run(argc, args);
	FreeArgs(argc, args);

	return result < 0xff ? result : 0xff;
}

#endif
