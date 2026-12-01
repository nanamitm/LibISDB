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
 @file   AACDecoder_FDK.cpp
 @brief  AAC デコーダ (FDK_AAC)
 @author DBCTRADO
*/


#include "../../../../LibISDBPrivate.hpp"


#ifdef LIBISDB_HAS_FDK_AAC


#include "AACDecoder_FDK.hpp"

// プロジェクトかファイルのプロパティで、追加のインクルードディレクトリを指定した方がいいかも
#pragma include_alias("machine_type.h", "../../../../../Thirdparty/fdk-aac/cpp/libSYS/include/machine_type.h")
#pragma include_alias("FDK_audio.h", "../../../../../Thirdparty/fdk-aac/cpp/libSYS/include/FDK_audio.h")
#pragma include_alias("genericStds.h", "../../../../../Thirdparty/fdk-aac/cpp/libSYS/include/genericStds.h")
#include "../../../../../Thirdparty/fdk-aac/cpp/libAACdec/include/aacdecoder_lib.h"

#include "../../../../Base/DebugDef.hpp"


#pragma comment(lib, "fdk-aac.lib")


namespace LibISDB::DirectShow
{


void AACDecoder_FDK::GetVersion(std::string *pVersion)
{
	LIB_INFO InfoList[FDK_MODULE_LAST];

	::FDKinitLibInfo(InfoList);
	::aacDecoder_GetLibInfo(InfoList);

	for (const LIB_INFO &Info : InfoList) {
		if (Info.module_id == FDK_AACDEC) {
			*pVersion = Info.versionStr;
			return;
		}
	}

	pVersion->clear();
}


AACDecoder_FDK::AACDecoder_FDK() noexcept
	: m_hDecoder(nullptr)
	, m_LastChannelConfig(0xFF)
{
}


AACDecoder_FDK::~AACDecoder_FDK()
{
	Close();
}


bool AACDecoder_FDK::Open()
{
	if (!AACDecoder::Open())
		return false;

	constexpr size_t PCM_BUFFER_SIZE = 6 * sizeof(int16_t) * 4096;
	if (m_PCMBuffer.AllocateBuffer(PCM_BUFFER_SIZE) < PCM_BUFFER_SIZE) {
		Close();
		return false;
	}

	return true;
}


void AACDecoder_FDK::Close()
{
	AACDecoder::Close();

	m_PCMBuffer.FreeBuffer();
}


bool AACDecoder_FDK::IsOpened() const
{
	return m_hDecoder != nullptr;
}


bool AACDecoder_FDK::GetChannelMap(int Channels, int *pMap) const
{
	switch (Channels) {
	case 2:
		pMap[CHANNEL_2_L] = 0;
		pMap[CHANNEL_2_R] = 1;
		break;

	case 6:
		pMap[CHANNEL_6_FL]  = 0;
		pMap[CHANNEL_6_FR]  = 1;
		pMap[CHANNEL_6_FC]  = 2;
		pMap[CHANNEL_6_LFE] = 3;
		pMap[CHANNEL_6_BL]  = 4;
		pMap[CHANNEL_6_BR]  = 5;
		break;

	default:
		return false;
	}

	return true;
}


bool AACDecoder_FDK::ExpandTo6Channels(
	const int16_t *pSrc, int Channels, const int *pTypes, const uint8_t *pIndices,
	size_t Samples, int16_t *pDst)
{
	/*
		FDK AAC はチャンネル構成どおりの数だけ出力する (3/0 なら 3ch) が、
		AudioDecoderFilter が扱えるのは 1/2/6ch なので、GetChannelMap(6) の配置
		(FL, FR, FC, LFE, BL, BR) に並べ替え、存在しないチャンネルは無音にする。
		チャンネルの番号は ISO/IEC 13818-7 8.5.3.2 に従い、前方は中央 (あれば 0 番) から
		L, R の順。後方 (側方) が 1ch だけの場合は -3dB で BL と BR の両方に振り分ける。
	*/
	constexpr int FL = 0, FR = 1, FC = 2, LFE = 3, BL = 4, BR = 5;
	constexpr int BothSurround = -1;
	constexpr int TypeFront = ACT_FRONT, TypeSide = ACT_SIDE, TypeBack = ACT_BACK, TypeLFE = ACT_LFE;

	if ((Channels <= 0) || (Channels > 6))
		return false;

	int FrontCount = 0, SideCount = 0, BackCount = 0, LFECount = 0;
	for (int i = 0; i < Channels; i++) {
		switch (pTypes[i]) {
		case TypeFront: FrontCount++; break;
		case TypeSide:  SideCount++;  break;
		case TypeBack:  BackCount++;  break;
		case TypeLFE:   LFECount++;   break;
		default:
			return false;
		}
	}
	// 側方と後方の両方があるような 6ch に収まらない構成は扱えない
	if ((FrontCount > 3) || (SideCount > 2) || (BackCount > 2) || (LFECount > 1)
			|| ((SideCount > 0) && (BackCount > 0)))
		return false;

	const bool HasCenter = (FrontCount % 2) != 0;
	const int SurroundCount = SideCount + BackCount;
	int Map[6];
	unsigned int UsedMask = 0;

	for (int i = 0; i < Channels; i++) {
		const int Index = pIndices[i];
		int Pos;

		switch (pTypes[i]) {
		case TypeFront:
			if (HasCenter)
				Pos = (Index == 0) ? FC : (Index == 1) ? FL : (Index == 2) ? FR : -2;
			else
				Pos = (Index == 0) ? FL : (Index == 1) ? FR : -2;
			break;
		case TypeSide:
		case TypeBack:
			if (SurroundCount == 1)
				Pos = (Index == 0) ? BothSurround : -2;
			else
				Pos = (Index == 0) ? BL : (Index == 1) ? BR : -2;
			break;
		default: // LFE
			Pos = (Index == 0) ? LFE : -2;
			break;
		}
		if (Pos == -2)
			return false;

		const unsigned int Mask = (Pos == BothSurround) ? ((1U << BL) | (1U << BR)) : (1U << Pos);
		if (UsedMask & Mask)
			return false;
		UsedMask |= Mask;
		Map[i] = Pos;
	}

	std::fill_n(pDst, Samples * 6, int16_t(0));

	for (size_t s = 0; s < Samples; s++) {
		const int16_t *pIn = pSrc + s * Channels;
		int16_t *pOut = pDst + s * 6;

		for (int i = 0; i < Channels; i++) {
			if (Map[i] == BothSurround) {
				// 181 / 256 ≒ 1 / √2
				const int16_t Value = static_cast<int16_t>((static_cast<int>(pIn[i]) * 181) / 256);
				pOut[BL] = Value;
				pOut[BR] = Value;
			} else {
				pOut[Map[i]] = pIn[i];
			}
		}
	}

	return true;
}


bool AACDecoder_FDK::GetDownmixInfo(ReturnArg<DownmixInfo> Info) const
{
	if (!Info)
		return false;

	constexpr double PSQR = 1.0 / 1.4142135623730950488016887242097;

	Info->Center = PSQR;
	Info->Front  = 1.0;
	Info->Rear   = PSQR;
	Info->LFE    = 0.0;

	return true;
}


bool AACDecoder_FDK::OpenDecoder()
{
	CloseDecoder();

	// FDK AAC オープン
	m_hDecoder = ::aacDecoder_Open(TT_MP4_ADTS, 1);
	if (m_hDecoder == nullptr)
		return false;

	// デコーダのパラメータを設定
	::aacDecoder_SetParam(m_hDecoder, AAC_PCM_OUTPUT_CHANNEL_MAPPING, 1);
	::aacDecoder_SetParam(m_hDecoder, AAC_PCM_MAX_OUTPUT_CHANNELS, 6);
	::aacDecoder_SetParam(m_hDecoder, AAC_PCM_LIMITER_ENABLE, 0);

	m_LastChannelConfig = 0xFF;
	m_DecodeError = false;

	return true;
}


void AACDecoder_FDK::CloseDecoder()
{
	// ADK AAC クローズ
	if (m_hDecoder != nullptr) {
		::aacDecoder_Close(m_hDecoder);
		m_hDecoder = nullptr;
	}
}


bool AACDecoder_FDK::DecodeFrame(const ADTSFrame *pFrame, ReturnArg<DecodeFrameInfo> Info)
{
	if (m_hDecoder == nullptr) {
		return false;
	}

	// 初回フレーム解析
	if (pFrame->GetChannelConfig() != m_LastChannelConfig) {
		// チャンネル設定が変化した、デコーダリセット
		LIBISDB_TRACE(
			LIBISDB_STR("AACDecoder_FDK::DecodeFrame() Channel config changed {} -> {}\n"),
			m_LastChannelConfig,
			pFrame->GetChannelConfig());
		if (!ResetDecoder())
			return false;

		m_LastChannelConfig = pFrame->GetChannelConfig();
	}

	// デコード
	bool OK = false;
	UCHAR *p = const_cast<UCHAR *>(pFrame->GetData());
	UINT Avail = static_cast<UINT>(pFrame->GetSize());

	while (Avail > 0) {
		const UINT Size = Avail;
		AAC_DECODER_ERROR Err = ::aacDecoder_Fill(m_hDecoder, &p, &Size, &Avail);
		if (Err != AAC_DEC_OK) {
			LIBISDB_TRACE(
				LIBISDB_STR("aacDecoder_Fill() error {:#X}\n"),
				static_cast<std::underlying_type_t<AAC_DECODER_ERROR>>(Err));
			break;
		}
		p += Size - Avail;

		Err = ::aacDecoder_DecodeFrame(
			m_hDecoder,
			reinterpret_cast<INT_PCM *>(m_PCMBuffer.GetBuffer()),
			static_cast<INT>(m_PCMBuffer.GetBufferSize() / sizeof(int16_t)),
			m_DecodeError ? AACDEC_INTR : 0);
		if (Err == AAC_DEC_TRANSPORT_SYNC_ERROR || Err == AAC_DEC_NOT_ENOUGH_BITS)
			continue;

		if (Err == AAC_DEC_OK) {
			const ::CStreamInfo *pStreamInfo = ::aacDecoder_GetStreamInfo(m_hDecoder);

			const uint8_t *pPCM = m_PCMBuffer.GetBuffer();
			int OutChannels = pStreamInfo->numChannels;

			// 3〜5ch は AudioDecoderFilter が扱える 6ch に並べ替える
			if ((OutChannels >= 3) && (OutChannels <= 5)
					&& (pStreamInfo->pChannelType != nullptr) && (pStreamInfo->pChannelIndices != nullptr)) {
				int Types[5];
				for (int i = 0; i < OutChannels; i++)
					Types[i] = pStreamInfo->pChannelType[i];
				const size_t Samples = static_cast<size_t>(pStreamInfo->frameSize);
				bool Allocated = true;
				try {
					m_ExpandBuffer.resize(Samples * 6);
				} catch (...) {
					Allocated = false;
				}
				if (Allocated
						&& ExpandTo6Channels(
							reinterpret_cast<const int16_t *>(pPCM), OutChannels,
							Types, pStreamInfo->pChannelIndices, Samples, m_ExpandBuffer.data())) {
					pPCM = reinterpret_cast<const uint8_t *>(m_ExpandBuffer.data());
					OutChannels = 6;
				} else {
					LIBISDB_TRACE(LIBISDB_STR("AACDecoder_FDK::DecodeFrame() Unsupported channel layout ({}ch)\n"), OutChannels);
				}
			}

			m_AudioInfo.Frequency = pStreamInfo->sampleRate;
			m_AudioInfo.ChannelCount = OutChannels;
			m_AudioInfo.OriginalChannelCount = pStreamInfo->numChannels;
			m_AudioInfo.DualMono = (pStreamInfo->numChannels == 2) && (m_LastChannelConfig == 0);

			Info->pData = pPCM;
			Info->SampleCount = pStreamInfo->frameSize;
			Info->Info = m_AudioInfo;
			Info->Discontinuity = m_DecodeError;

			OK = true;
			break;
		} else {
			// エラー発生
			LIBISDB_TRACE(
				LIBISDB_STR("aacDecoder_DecodeFrame() error {:#X}\n"),
				static_cast<std::underlying_type_t<AAC_DECODER_ERROR>>(Err));

			// リセットする
			//ResetDecoder();
		}
	}

	return OK;
}


} // namespace LibISDB::DirectShow


#endif // LIBISDB_HAS_FDK_AAC
