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
 @file   TSSourceFilter.cpp
 @brief  TS ソースフィルタ
 @author DBCTRADO
*/


#include "../../../../LibISDBPrivate.hpp"
#include "../../../../LibISDBWindows.hpp"
#include "TSSourceFilter.hpp"
#include "TSSourcePin.hpp"
#include "../../../../Base/DebugDef.hpp"


namespace LibISDB::DirectShow
{


TSSourceFilter::TSSourceFilter(LPUNKNOWN pUnk, HRESULT *phr)
	: CBaseFilter(TEXT("TS Source Filter"), pUnk, &m_cStateLock, __uuidof(TSSourceFilter))
	, m_pSrcPin(nullptr)
	, m_pAudioSrcPin(nullptr)
	, m_OutputWhenPaused(false)
{
	LIBISDB_TRACE(LIBISDB_STR("TSSourceFilter::TSSourceFilter {}\n"), static_cast<void *>(this));

	// ピンの生成でエラーが設定された場合に上書きしないよう、先に S_OK にしておく
	*phr = S_OK;

	// ピンのインスタンス生成
	m_pSrcPin = new TSSourcePin(phr, this, L"TS");
	// 音声専用ピン。メインピン側のキューには音声を重複して積まない。
	m_pSrcPin->SetExcludeAudio(true);
	m_pAudioSrcPin = new TSSourcePin(phr, this, L"Audio");
	m_pAudioSrcPin->SetExcludeVideo(true);
}


TSSourceFilter::~TSSourceFilter()
{
	delete m_pAudioSrcPin;
	delete m_pSrcPin;
}


IBaseFilter * WINAPI TSSourceFilter::CreateInstance(LPUNKNOWN pUnk, HRESULT *phr)
{
	// インスタンスを作成する
	TSSourceFilter *pNewFilter = new TSSourceFilter(pUnk, phr);
	if (FAILED(*phr)) {
		delete pNewFilter;
		return nullptr;
	}

	IBaseFilter *pFilter;
	*phr = pNewFilter->QueryInterface(IID_PPV_ARGS(&pFilter));
	if (FAILED(*phr)) {
		delete pNewFilter;
		return nullptr;
	}

	return pFilter;
}


int TSSourceFilter::GetPinCount()
{
	// ピン数を返す
	return 2;
}


CBasePin * TSSourceFilter::GetPin(int n)
{
	// ピンのインスタンスを返す
	switch (n) {
	case 0: return m_pSrcPin;
	case 1: return m_pAudioSrcPin;
	}
	return nullptr;
}


#ifdef LIBISDB_DEBUG

STDMETHODIMP TSSourceFilter::Run(REFERENCE_TIME tStart)
{
	LIBISDB_TRACE(LIBISDB_STR("■TSSourceFilter::Run()\n"));

	return CBaseFilter::Run(tStart);
}


STDMETHODIMP TSSourceFilter::Pause()
{
	LIBISDB_TRACE(LIBISDB_STR("■TSSourceFilter::Pause()\n"));

	return CBaseFilter::Pause();
}


STDMETHODIMP TSSourceFilter::Stop()
{
	LIBISDB_TRACE(LIBISDB_STR("■TSSourceFilter::Stop()\n"));

	return CBaseFilter::Stop();
}

#endif


STDMETHODIMP TSSourceFilter::GetState(DWORD dw, FILTER_STATE *pState)
{
	*pState = m_State;
	if (m_State == State_Paused && !m_OutputWhenPaused)
		return VFW_S_CANT_CUE;
	return S_OK;
}


bool TSSourceFilter::InputMedia(DataBuffer *pData)
{
	{
		CAutoLock Lock(&m_cStateLock);

		if (!m_pSrcPin
				|| (m_State == State_Stopped)
				|| (m_State == State_Paused && !m_OutputWhenPaused)) {
			return false;
		}
	}

	const bool Result = m_pSrcPin->InputData(pData);
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->InputData(pData);
	return Result;
}


void TSSourceFilter::Reset()
{
	if (m_pSrcPin)
		m_pSrcPin->Reset();
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->Reset();
}


void TSSourceFilter::Flush()
{
	CAutoLock Lock(m_pLock);

	if (m_pSrcPin)
		m_pSrcPin->Flush();
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->Flush();
}


bool TSSourceFilter::EnableSync(bool bEnable,bool b1Seg)
{
	// PTS 同期プール機構は映像 PTS と音声 PTS を両方見て互いを待ち合わせる
	// 単一ストリーム前提の仕組みで、音声専用ピンは早期 return パスを通る
	// ためこの機構に到達しない。音声専用ピンへ転送しても無意味なので
	// 映像ピンのみに適用する。
	if (m_pSrcPin)
		return m_pSrcPin->EnableSync(bEnable, b1Seg);
	return false;
}


bool TSSourceFilter::IsSyncEnabled() const
{
	if (m_pSrcPin)
		return m_pSrcPin->IsSyncEnabled();
	return false;
}


void TSSourceFilter::SetVideoPID(uint16_t PID)
{
	if (m_pSrcPin)
		return m_pSrcPin->SetVideoPID(PID);
}


void TSSourceFilter::SetAudioPID(uint16_t PID)
{
	if (m_pSrcPin)
		m_pSrcPin->SetAudioPID(PID);
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->SetAudioPID(PID);
}


void TSSourceFilter::SetOutputWhenPaused(bool bOutput)
{
	m_OutputWhenPaused=bOutput;
	if (m_pSrcPin)
		m_pSrcPin->SetOutputWhenPaused(bOutput);
}


bool TSSourceFilter::SetBufferSize(size_t Size)
{
	bool Result = true;
	if (m_pSrcPin)
		Result = m_pSrcPin->SetBufferSize(Size) && Result;
	if (m_pAudioSrcPin)
		Result = m_pAudioSrcPin->SetBufferSize(Size) && Result;
	return Result;
}


bool TSSourceFilter::SetInitialPoolPercentage(int Percentage)
{
	// 音声専用ピンもバッファリング率を揃えないと、映像ピンが初期バッファリングで
	// 配信を保留している間に音声ピンだけ即座に配信を始めてしまい、グラフ全体の
	// 基準クロック（音声レンダラー由来）が先行して進んでしまう。これにより、映像の
	// 最初のサンプルが届く頃には基準クロックが既に数秒進んでいて、再生開始直後から
	// 映像が音声に対して数秒遅れて見える原因になっていた。
	bool Result = true;
	if (m_pSrcPin)
		Result = m_pSrcPin->SetInitialPoolPercentage(Percentage) && Result;
	if (m_pAudioSrcPin)
		Result = m_pAudioSrcPin->SetInitialPoolPercentage(Percentage) && Result;
	return Result;
}


int TSSourceFilter::GetBufferFillPercentage() const
{
	if (m_pSrcPin)
		return m_pSrcPin->GetBufferFillPercentage();
	return 0;
}


bool TSSourceFilter::SetInputWait(DWORD Wait)
{
	bool Result = true;
	if (m_pSrcPin)
		Result = m_pSrcPin->SetInputWait(Wait) && Result;
	if (m_pAudioSrcPin)
		Result = m_pAudioSrcPin->SetInputWait(Wait) && Result;
	return Result;
}


void TSSourceFilter::SetAudioPinPMTPID(uint16_t PID)
{
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->SetPMTPID(PID);
}


void TSSourceFilter::SetAudioPinPCRPID(uint16_t PID)
{
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->SetPCRPID(PID);
}


bool TSSourceFilter::MapAudioPID(uint16_t AudioPID, uint16_t MapPID)
{
	bool Result = false;
	if (m_pSrcPin)
		Result = m_pSrcPin->MapAudioPID(AudioPID, MapPID);
	if (m_pAudioSrcPin)
		m_pAudioSrcPin->MapAudioPID(AudioPID, MapPID);
	return Result;
}


} // namespace LibISDB::DirectShow
